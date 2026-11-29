/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "ScriptMgr.h"
#include "Containers.h"
#include "halls_of_origination.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace HallsOfOrigination::Setesh
{
enum Spells
{
    SPELL_CHAOS_BOLT                    = 77069,
    SPELL_CHAOS_BLAST                   = 76674, // Forces a player to summon the Chaos Blast npc at its position
    SPELL_SEED_OF_CHAOS                 = 76888,
    SPELL_REIGN_OF_CHAOS                = 77023,
    SPELL_CHANNEL_CHAOS_PORTAL          = 76784,

    // Chaos Blast
    SPELL_CHAOS_BLAST_MISSILE           = 76676,
    SPELL_CHAOS_BLAST_AURA              = 76681,

    // Seed of Chaos
    SPELL_SEED_OF_CHAOS_DUMMY           = 76865,
    SPELL_SEED_OF_CHAOS_EXPLOSION       = 76870,

    // Chaos Portal
    SPELL_NIGHTMARE_PORTAL_VISUAL       = 76714,

    // Add Stalker
    SPELL_CHANNEL_SUMMON_ADDS           = 77607
};

enum Texts
{
    SAY_DEATH               = 0,
    SAY_AGGRO               = 1,
    SAY_SPECIAL             = 2,
    SAY_PLAYER_KILL         = 3
};

enum Events
{
    // Setesh
    EVENT_CHAOS_PORTAL = 1,
    EVENT_CHAOS_BLAST,
    EVENT_SEED_OF_CHAOS,
    EVENT_REIGN_OF_CHAOS,

    // Chaos Portal
    EVENT_CAST_VISUAL,
    EVENT_SUMMON_WAVE_1,
    EVENT_SUMMON_WAVE_2,
    EVENT_SUMMON_WAVE_3,
    EVENT_SUMMON_WAVE_RANDOM,
    EVENT_CLOSE_PORTAL
};

enum Actions
{
    ACTION_SETESH_ATTACK = 1,
    ACTION_OPEN_PORTAL
};

enum Phases
{
    PHASE_FIGHT             = 1,
    PHASE_CHAOS_PORTAL      = 2
};

enum Points
{
    POINT_CHANNEL_CHAOS_PORTAL = 1,
    POINT_GROUND
};

enum Misc
{
    MAX_CHAOS_PORTALS = 5
};

float const SEED_TRIGGER_DISTANCE = 7.0f;

// Chaos Portal spawns of the 4.3.4 TDB (map 644). Only used when the world database has no Chaos Portal near Setesh.
Position const ChaosPortalPositions[MAX_CHAOS_PORTALS] =
{
    { -469.127f,  -8.63021f, 343.984f, 2.40855f  },
    { -504.571f, -15.3958f,  344.03f,  1.62316f  },
    { -538.698f,  -8.96875f, 343.989f, 0.523599f },
    { -476.312f,  27.8715f,  343.993f, 3.66519f  },
    { -534.299f,  27.9028f,  343.994f, 5.60251f  }
};

// 39732 - Setesh <Construct of Destruction>
struct boss_setesh : public BossAI
{
    boss_setesh(Creature* creature) : BossAI(creature, BOSS_SETESH), _portalFailsafeTimer(0) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        // Journal: Setesh casts Chaos Bolt at random players instead of performing a melee attack
        me->SetCanMelee(false);
    }

    void Reset() override
    {
        _Reset();
        me->SetReactState(REACT_AGGRESSIVE);
        events.SetPhase(PHASE_FIGHT);
        RespawnPortals();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        if (!me->FindNearestCreature(NPC_SETESH_CHAOS_PORTAL, 100.0f))
            for (Position const& pos : ChaosPortalPositions)
                me->SummonCreature(NPC_SETESH_CHAOS_PORTAL, pos);

        events.SetPhase(PHASE_FIGHT);
        events.ScheduleEvent(EVENT_CHAOS_PORTAL, 5s);
        events.ScheduleEvent(EVENT_CHAOS_BLAST, 15s);
        events.ScheduleEvent(EVENT_SEED_OF_CHAOS, 20s);
        events.ScheduleEvent(EVENT_REIGN_OF_CHAOS, 30s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_PLAYER_KILL);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        CloseAllPortals();
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        CloseAllPortals();
        _JustDied();
        Talk(SAY_DEATH);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        // Portals and seeds must not be pulled into combat; everything else (void creatures) joins the fight
        switch (summon->GetEntry())
        {
            case NPC_SETESH_CHAOS_PORTAL:
            case NPC_SETESH_CHAOS_SEED:
                break;
            default:
                if (me->IsEngaged())
                    DoZoneInCombat(summon);
                break;
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if ((type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE) || pointId != POINT_CHANNEL_CHAOS_PORTAL)
            return;

        if (Creature* portal = ObjectAccessor::GetCreature(*me, _portalGUID))
            DoCast(portal, SPELL_CHANNEL_CHAOS_PORTAL);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_SETESH_ATTACK || !events.IsInPhase(PHASE_CHAOS_PORTAL))
            return;

        ResumeFight();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || !CheckInRoom())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        // While walking to and opening a portal, the fight events stay pending
        if (events.IsInPhase(PHASE_CHAOS_PORTAL))
        {
            // Failsafe: resume the fight if the portal could not be reached or opened
            if (_portalFailsafeTimer <= diff)
                ResumeFight();
            else
                _portalFailsafeTimer -= diff;
            return;
        }

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHAOS_PORTAL:
                    StartChaosPortalPhase();
                    events.Repeat(45s);
                    break;
                case EVENT_CHAOS_BLAST:
                    DoCastAOE(SPELL_CHAOS_BLAST);
                    events.Repeat(20s);
                    break;
                case EVENT_SEED_OF_CHAOS:
                    DoCastSelf(SPELL_SEED_OF_CHAOS);
                    events.Repeat(40s);
                    break;
                case EVENT_REIGN_OF_CHAOS:
                    DoCastSelf(SPELL_REIGN_OF_CHAOS);
                    events.Repeat(20s, 25s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING) || events.IsInPhase(PHASE_CHAOS_PORTAL))
                return;
        }

        if (!me->isAttackReady())
            return;

        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 40.0f, true))
        {
            DoCast(target, SPELL_CHAOS_BOLT);
            me->resetAttackTimer();
        }
    }

private:
    void StartChaosPortalPhase()
    {
        std::list<Creature*> portals;
        me->GetCreatureListWithEntryInGrid(portals, NPC_SETESH_CHAOS_PORTAL, 100.0f);
        portals.remove_if([](Creature* portal) { return !portal->IsAlive() || portal->HasAura(SPELL_NIGHTMARE_PORTAL_VISUAL); });
        if (portals.empty())
            return;

        Creature* portal = Trinity::Containers::SelectRandomContainerElement(portals);
        _portalGUID = portal->GetGUID();

        events.SetPhase(PHASE_CHAOS_PORTAL);
        _portalFailsafeTimer = 15 * IN_MILLISECONDS;

        me->SetReactState(REACT_PASSIVE);
        me->InterruptNonMeleeSpells(true);
        me->AttackStop();

        Talk(SAY_SPECIAL);
        me->GetMotionMaster()->MoveCloserAndStop(POINT_CHANNEL_CHAOS_PORTAL, portal, 18.0f);
    }

    void ResumeFight()
    {
        events.SetPhase(PHASE_FIGHT);
        me->SetReactState(REACT_AGGRESSIVE);
        if (Unit* victim = me->GetVictim())
            AttackStart(victim);
    }

    void CloseAllPortals()
    {
        std::list<Creature*> portals;
        me->GetCreatureListWithEntryInGrid(portals, NPC_SETESH_CHAOS_PORTAL, 100.0f);
        for (Creature* portal : portals)
            if (portal->IsAlive() && portal->IsAIEnabled())
                portal->AI()->EnterEvadeMode();
    }

    void RespawnPortals()
    {
        std::list<Creature*> portals;
        me->GetCreatureListWithEntryInGrid(portals, NPC_SETESH_CHAOS_PORTAL, 100.0f);
        for (Creature* portal : portals)
            if (!portal->IsAlive() && !portal->IsSummon())
                portal->Respawn(true);
    }

    ObjectGuid _portalGUID;
    uint32 _portalFailsafeTimer;
};

// 41041 - Chaos Blast (summoned by the targeted player)
struct npc_setesh_chaos_blast : public ScriptedAI
{
    npc_setesh_chaos_blast(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* setesh = instance->GetCreature(BOSS_SETESH))
                setesh->CastSpell(me, SPELL_CHAOS_BLAST_MISSILE, true);
        me->DespawnOrUnsummon(20s);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_CHAOS_BLAST_MISSILE)
            DoCastSelf(SPELL_CHAOS_BLAST_AURA, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 41126 - Chaos Seed
struct npc_setesh_chaos_seed : public ScriptedAI
{
    npc_setesh_chaos_seed(Creature* creature) : ScriptedAI(creature), _armed(false), _exploded(false) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_SEED_OF_CHAOS_DUMMY, true);

        // The seed drops to the floor before it can be triggered
        float ground = me->GetMap()->GetWaterOrGroundLevel(me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        if (me->GetPositionZ() - ground > 1.0f)
        {
            me->SetDisableGravity(true);
            me->GetMotionMaster()->MovePoint(POINT_GROUND, me->GetPositionX(), me->GetPositionY(), ground, false);
        }
        else
            _armed = true;
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || pointId != POINT_GROUND)
            return;

        me->SetDisableGravity(false);
        _armed = true;
    }

    void MoveInLineOfSight(Unit* who) override
    {
        // Moving close to the seed makes it explode
        if (!_armed || _exploded || !who->IsCharmedOwnedByPlayerOrPlayer() || !who->IsAlive() || !me->IsWithinDistInMap(who, SEED_TRIGGER_DISTANCE))
            return;

        _exploded = true;
        DoCastSelf(SPELL_SEED_OF_CHAOS_EXPLOSION, true);
        me->RemoveAurasDueToSpell(SPELL_SEED_OF_CHAOS_DUMMY);
        me->SetUninteractible(true);
        me->DespawnOrUnsummon(5s);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    bool _armed;
    bool _exploded;
};

// 41055 - Chaos Portal
//  - Normal: 1) 2x Void Wurm  2) Void Seeker  3) Void Sentinel, then closes
//  - Heroic: 1) Void Sentinel 2) 2x Void Wurm 3) Void Seeker, then every 15 seconds a Void Seeker or 2x Void Wurm until destroyed
struct npc_setesh_chaos_portal : public ScriptedAI
{
    npc_setesh_chaos_portal(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetFaction(FACTION_MONSTER);
        me->SetUninteractible(true);
        me->RemoveAurasDueToSpell(SPELL_NIGHTMARE_PORTAL_VISUAL);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        Reset();
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (!caster || spellInfo->Id != SPELL_CHANNEL_CHAOS_PORTAL || !_events.Empty())
            return;

        if (Unit* unitCaster = caster->ToUnit())
            unitCaster->InterruptNonMeleeSpells(true, SPELL_CHANNEL_CHAOS_PORTAL);

        _events.ScheduleEvent(EVENT_CAST_VISUAL, 1s);
    }

    void JustSummoned(Creature* summon) override
    {
        // Hand the void creatures to Setesh, so they join the encounter and despawn with it
        if (Creature* setesh = GetSetesh())
            if (setesh->IsAIEnabled())
                setesh->AI()->JustSummoned(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_events.Empty())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CAST_VISUAL:
                    DoCastSelf(SPELL_NIGHTMARE_PORTAL_VISUAL, true);
                    if (IsHeroic())
                        me->SetUninteractible(false);
                    _events.ScheduleEvent(EVENT_SUMMON_WAVE_1, 4s);
                    break;
                case EVENT_SUMMON_WAVE_1:
                    if (Creature* setesh = GetSetesh())
                        if (setesh->IsAIEnabled())
                            setesh->AI()->DoAction(ACTION_SETESH_ATTACK);
                    if (!IsHeroic())
                        SummonVoidWurms();
                    else
                        SummonAdd(NPC_VOID_SENTINEL);
                    _events.ScheduleEvent(EVENT_SUMMON_WAVE_2, IsHeroic() ? 6s : 12s);
                    break;
                case EVENT_SUMMON_WAVE_2:
                    if (!IsHeroic())
                        SummonAdd(NPC_VOID_SEEKER);
                    else
                        SummonVoidWurms();
                    _events.ScheduleEvent(EVENT_SUMMON_WAVE_3, IsHeroic() ? 10s : 15s);
                    break;
                case EVENT_SUMMON_WAVE_3:
                    if (!IsHeroic())
                    {
                        SummonAdd(NPC_VOID_SENTINEL);
                        _events.ScheduleEvent(EVENT_CLOSE_PORTAL, 5s);
                    }
                    else
                    {
                        SummonAdd(NPC_VOID_SEEKER);
                        _events.ScheduleEvent(EVENT_SUMMON_WAVE_RANDOM, 15s);
                    }
                    break;
                case EVENT_SUMMON_WAVE_RANDOM:
                    if (urand(0, 1))
                        SummonAdd(NPC_VOID_SEEKER);
                    else
                        SummonVoidWurms();
                    _events.Repeat(15s);
                    break;
                case EVENT_CLOSE_PORTAL:
                    Reset();
                    break;
                default:
                    break;
            }
        }
    }

private:
    Creature* GetSetesh() const
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            return instance->GetCreature(BOSS_SETESH);
        return nullptr;
    }

    void SummonAreaDamage()
    {
        if (Creature* stalker = me->FindNearestCreature(NPC_SETESH_ADD_STALKER, 100.0f))
            stalker->CastSpell(me, SPELL_CHANNEL_SUMMON_ADDS, true);
    }

    // The 4.3.4 serverside summon spells 77242 / 77271 / 77272 / 79439 do not exist in the 7.3.5 data
    void SummonAdd(uint32 entry)
    {
        SummonAreaDamage();
        me->SummonCreature(entry, me->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
    }

    void SummonVoidWurms()
    {
        SummonAreaDamage();
        for (uint8 i = 0; i < 2; ++i)
            me->SummonCreature(NPC_VOID_WURM, me->GetRandomNearPosition(3.0f), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
    }

    EventMap _events;
};

// 76674 - Chaos Blast: targets a random player at least 15 yards away
class spell_setesh_chaos_blast : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        Unit* caster = GetCaster();
        std::list<WorldObject*> farTargets = targets;
        farTargets.remove_if([caster](WorldObject* target) { return caster->IsWithinDist(target, 15.0f); });

        // Fall back to any player when everyone stands close to Setesh
        if (!farTargets.empty())
            targets.swap(farTargets);

        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_setesh_chaos_blast::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};
}

void AddSC_boss_setesh()
{
    using namespace HallsOfOrigination::Setesh;
    RegisterHallsOfOriginationCreatureAI(boss_setesh);
    RegisterHallsOfOriginationCreatureAI(npc_setesh_chaos_blast);
    RegisterHallsOfOriginationCreatureAI(npc_setesh_chaos_seed);
    RegisterHallsOfOriginationCreatureAI(npc_setesh_chaos_portal);
    RegisterSpellScript(spell_setesh_chaos_blast);
}
