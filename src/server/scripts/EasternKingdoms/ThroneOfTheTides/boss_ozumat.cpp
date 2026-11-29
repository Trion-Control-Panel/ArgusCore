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

/*
 * Neptulon drives the encounter: phase one is a defence against waves of adds while he purifies the water, phase two starts
 * when Ozumat returns and three Faceless Sappers bind Neptulon, and once the sappers are dead every player receives Tidal Surge
 * and Ozumat becomes attackable. Ozumat itself is a static spawn that only casts while the event runs.
 */

#include "ScriptMgr.h"
#include "throne_of_the_tides.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum OzumatTexts
{
    // Neptulon
    SAY_INTRO_1                     = 0,
    SAY_INTRO_2                     = 1,
    SAY_PURIFY_WATERS_1             = 2,
    SAY_PURIFY_WATERS_2             = 3,
    SAY_OZUMAT_RETURNED             = 4,
    SAY_STUNNED                     = 5,
    SAY_WATERS_CLEANSED_1           = 6,
    SAY_WATERS_CLEANSED_2           = 7,
    SAY_ANNOUNCE_OZUMAT_VULNERABLE  = 8
};

enum OzumatSpells
{
    // Neptulon
    SPELL_PURIFY                        = 76952,
    SPELL_PURE_WATER                    = 84037,
    SPELL_TIDAL_SURGE_1                 = 76133,
    SPELL_TIDAL_SURGE_2                 = 76155,

    // Ozumat
    SPELL_OZUMAT_GLOBE_IMPACT_PERIODIC  = 83126,
    SPELL_OZUMAT_RIDE_AURA              = 83119,
    SPELL_BLIGHT_OF_OZUMAT              = 83585,

    // Vicious Mindlasher
    SPELL_SHADOW_BOLT                   = 83914,
    SPELL_BRAIN_SPIKE                   = 83915,
    SPELL_VEIL_OF_SHADOW                = 83926,

    // Unyielding Behemoth
    SPELL_BLIGHT_SPRAY                  = 83985,

    // Faceless Sapper
    SPELL_WATER_EXPLOSION_DOWN          = 83479,
    SPELL_ENTANGLING_GRASP              = 83463,

    // Blight Beast
    SPELL_KITE_ADD_VISUAL               = 83665
};

enum OzumatEvents
{
    // Neptulon
    EVENT_TALK_INTRO_2 = 1,
    EVENT_PURIFY,
    EVENT_TALK_PURIFY_2,
    EVENT_SUMMON_MURLOCS,
    EVENT_SUMMON_MINDLASHER,
    EVENT_SUMMON_BEHEMOTH,
    EVENT_PHASE_TWO,
    EVENT_TALK_OZUMAT_RETURNED,
    EVENT_OZUMAT_RETURNS,
    EVENT_SUMMON_SAPPERS,
    EVENT_SUMMON_BLIGHT_BEAST,
    EVENT_TALK_STUNNED,
    EVENT_TIDAL_SURGE_1,
    EVENT_TIDAL_SURGE_2,
    EVENT_MAKE_OZUMAT_ATTACKABLE,
    EVENT_PURE_WATER,
    EVENT_WIPE_CHECK,

    // Ozumat
    EVENT_BLIGHT_OF_OZUMAT,

    // Vicious Mindlasher
    EVENT_SHADOW_BOLT,
    EVENT_BRAIN_SPIKE,
    EVENT_VEIL_OF_SHADOW,

    // Unyielding Behemoth
    EVENT_BLIGHT_SPRAY,

    // Invaders
    EVENT_ATTACK
};

enum OzumatActions
{
    // Neptulon
    ACTION_COMPLETE_ENCOUNTER   = 1,

    // Ozumat
    ACTION_OZUMAT_PHASE_TWO,
    ACTION_OZUMAT_PHASE_THREE,
    ACTION_OZUMAT_RESET
};

enum OzumatMovePoints
{
    POINT_WINDOW    = 1,
    POINT_GROUND
};

Position const OzumatAddSpawnerPositions[] =
{
    { -103.066f, 910.313f, 263.1674f, 2.164208f },
    { -65.9722f, 1031.8f,  257.2863f, 3.926991f }
};

Position const WindowChargePositions[] =
{
    { -127.332f, 930.429f, 253.371f },
    { -95.2135f, 1014.13f, 253.908f }
};

Position const GroundJumpPositions[] =
{
    { -137.7711f, 952.5314f, 231.0441f },
    { -122.5607f, 1001.56f,  230.2997f }
};

Position const FacelessSapperPositions[] =
{
    { -168.227f, 963.314f, 306.8248f, 0.4886922f },
    { -125.307f, 1004.49f, 306.9727f, 3.892084f },
    { -166.064f, 1005.38f, 307.5078f, 5.393067f }
};

constexpr uint8 MURLOCS_PER_SPAWNER = 3;

struct npc_ozumat_neptulon : public ScriptedAI
{
    npc_ozumat_neptulon(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(me),
        _deadSappers(0), _introDone(false), _inProgress(false) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        _deadSappers = 0;
        _inProgress = false;
        me->SetReactState(REACT_PASSIVE);

        if (_instance->GetBossState(BOSS_OZUMAT) == DONE)
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        else
            me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    void AttackStart(Unit* /*who*/) override { }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        // Neptulon never leaves his platform; failing is handled by the wipe check
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_introDone || !who->IsPlayer() || !me->IsWithinDistInMap(who, 30.0f) || _instance->GetBossState(BOSS_OZUMAT) == DONE)
            return;

        _introDone = true;
        Talk(SAY_INTRO_1);
        _events.ScheduleEvent(EVENT_TALK_INTRO_2, 7s);
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        CloseGossipMenuFor(player);

        if (gossipListId != 0 || _inProgress || _instance->GetBossState(BOSS_OZUMAT) == DONE)
            return true;

        StartEncounter();
        return true;
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_COMPLETE_ENCOUNTER)
            return;

        _inProgress = false;
        _events.Reset();
        _summons.DespawnAll();
        RemoveTidalSurge();
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        me->RemoveAllAuras();
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    void JustDied(Unit* /*killer*/) override
    {
        FailEncounter();
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_ENTANGLING_GRASP)
            return;

        me->RemoveAurasDueToSpell(SPELL_PURIFY);
        _events.RescheduleEvent(EVENT_TALK_STUNNED, 3s);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_FACELESS_SAPPER:
                // Drop from above and bind Neptulon
                summon->SetReactState(REACT_PASSIVE);
                summon->CastSpell(summon, SPELL_WATER_EXPLOSION_DOWN);
                summon->SetCorpseDelay(4);
                summon->GetMotionMaster()->MoveFall();
                if (summon->IsAIEnabled())
                    summon->AI()->DoZoneInCombat();
                summon->m_Events.AddEventAtOffset([summon, neptulonGUID = me->GetGUID()]()
                {
                    if (Creature* neptulon = ObjectAccessor::GetCreature(*summon, neptulonGUID))
                        summon->CastSpell(neptulon, SPELL_ENTANGLING_GRASP);
                }, 3s);
                break;
            case NPC_BLIGHT_BEAST:
                summon->CastSpell(summon, SPELL_KITE_ADD_VISUAL, true);
                break;
            default:
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_FACELESS_SAPPER)
            return;

        if (++_deadSappers != 3)
            return;

        // Neptulon is free: no more adds, the water is cleansed and Ozumat becomes vulnerable
        _events.CancelEvent(EVENT_SUMMON_MURLOCS);
        _events.CancelEvent(EVENT_SUMMON_MINDLASHER);
        _events.CancelEvent(EVENT_SUMMON_BLIGHT_BEAST);
        _events.ScheduleEvent(EVENT_TIDAL_SURGE_1, 2s + 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_INTRO_2:
                    Talk(SAY_INTRO_2);
                    break;
                case EVENT_PURIFY:
                    Talk(SAY_PURIFY_WATERS_1);
                    DoCastSelf(SPELL_PURIFY);
                    _events.ScheduleEvent(EVENT_TALK_PURIFY_2, 46s);
                    break;
                case EVENT_TALK_PURIFY_2:
                    Talk(SAY_PURIFY_WATERS_2);
                    break;
                case EVENT_SUMMON_MURLOCS:
                    for (uint8 side = 0; side < 2; ++side)
                        for (uint8 i = 0; i < MURLOCS_PER_SPAWNER; ++i)
                            SummonInvader(NPC_DEEP_MURLOC_INVADER, side);
                    _events.Repeat(30s);
                    break;
                case EVENT_SUMMON_MINDLASHER:
                    SummonInvader(NPC_VICIOUS_MINDLASHER, urand(0, 1));
                    _events.Repeat(35s);
                    break;
                case EVENT_SUMMON_BEHEMOTH:
                    SummonInvader(NPC_UNYIELDING_BEHEMOTH, urand(0, 1));
                    break;
                case EVENT_PHASE_TWO:
                    _events.ScheduleEvent(EVENT_TALK_OZUMAT_RETURNED, 200ms);
                    _events.ScheduleEvent(EVENT_OZUMAT_RETURNS, 3s);
                    _events.ScheduleEvent(EVENT_SUMMON_SAPPERS, 4s + 500ms);
                    _events.ScheduleEvent(EVENT_SUMMON_BLIGHT_BEAST, 9s);
                    break;
                case EVENT_TALK_OZUMAT_RETURNED:
                    Talk(SAY_OZUMAT_RETURNED);
                    break;
                case EVENT_OZUMAT_RETURNS:
                    if (Creature* ozumat = _instance->GetCreature(DATA_OZUMAT))
                        if (ozumat->IsAIEnabled())
                            ozumat->AI()->DoAction(ACTION_OZUMAT_PHASE_TWO);
                    break;
                case EVENT_SUMMON_SAPPERS:
                    for (Position const& pos : FacelessSapperPositions)
                        DoSummon(NPC_FACELESS_SAPPER, pos, 4s);
                    break;
                case EVENT_SUMMON_BLIGHT_BEAST:
                    SummonInvader(NPC_BLIGHT_BEAST, urand(0, 1));
                    _events.Repeat(20s);
                    break;
                case EVENT_TALK_STUNNED:
                    Talk(SAY_STUNNED);
                    break;
                case EVENT_TIDAL_SURGE_1:
                    Talk(SAY_WATERS_CLEANSED_1);
                    DoCastAOE(SPELL_TIDAL_SURGE_1);
                    _events.ScheduleEvent(EVENT_TIDAL_SURGE_2, 3s + 200ms);
                    break;
                case EVENT_TIDAL_SURGE_2:
                    _instance->DoCastSpellOnPlayers(SPELL_TIDAL_SURGE_2);
                    _events.ScheduleEvent(EVENT_MAKE_OZUMAT_ATTACKABLE, 5s + 500ms);
                    break;
                case EVENT_MAKE_OZUMAT_ATTACKABLE:
                    Talk(SAY_WATERS_CLEANSED_2);
                    Talk(SAY_ANNOUNCE_OZUMAT_VULNERABLE);
                    if (Creature* ozumat = _instance->GetCreature(DATA_OZUMAT))
                        if (ozumat->IsAIEnabled())
                            ozumat->AI()->DoAction(ACTION_OZUMAT_PHASE_THREE);
                    _events.ScheduleEvent(EVENT_PURE_WATER, 1ms);
                    break;
                case EVENT_PURE_WATER:
                    DoCastAOE(SPELL_PURE_WATER);
                    _events.Repeat(2s + 500ms);
                    break;
                case EVENT_WIPE_CHECK:
                    if (!IsAnyPlayerAlive())
                    {
                        FailEncounter();
                        return;
                    }
                    _events.Repeat(2s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void StartEncounter()
    {
        _inProgress = true;
        _deadSappers = 0;
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->SetFacingTo(0.1396263f);

        _instance->SetBossState(BOSS_OZUMAT, IN_PROGRESS);
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);

        _events.CancelEvent(EVENT_TALK_INTRO_2);
        _events.ScheduleEvent(EVENT_PURIFY, 1s);
        _events.ScheduleEvent(EVENT_SUMMON_MURLOCS, 1s);
        _events.ScheduleEvent(EVENT_SUMMON_MINDLASHER, 5s);
        _events.ScheduleEvent(EVENT_SUMMON_BEHEMOTH, 20s, 22s);
        _events.ScheduleEvent(EVENT_PHASE_TWO, 1min + 36s);
        _events.ScheduleEvent(EVENT_WIPE_CHECK, 2s);
    }

    void FailEncounter()
    {
        if (!_inProgress)
            return;

        _inProgress = false;
        _events.Reset();
        _summons.DespawnAll();
        RemoveTidalSurge();
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _instance->SetBossState(BOSS_OZUMAT, FAIL);

        if (Creature* ozumat = _instance->GetCreature(DATA_OZUMAT))
            if (ozumat->IsAIEnabled())
                ozumat->AI()->DoAction(ACTION_OZUMAT_RESET);

        me->DespawnOrUnsummon(me->IsAlive() ? 0s : 5s, 30s);
    }

    void SummonInvader(uint32 entry, uint8 side)
    {
        if (Creature* invader = DoSummon(entry, OzumatAddSpawnerPositions[side], 4s))
        {
            // Invaders enter through the window above their spawner, then jump down to the platform
            invader->SetReactState(REACT_PASSIVE);
            invader->SetDisableGravity(true);
            invader->m_Events.AddEventAtOffset([invader, side]()
            {
                invader->GetMotionMaster()->MoveJump(WindowChargePositions[side], 20.0f, 5.0f, POINT_WINDOW);
            }, entry == NPC_BLIGHT_BEAST ? 2400ms : 2s);
        }
    }

    bool IsAnyPlayerAlive() const
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && !player->IsGameMaster())
                    return true;
        return false;
    }

    void RemoveTidalSurge()
    {
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TIDAL_SURGE_1);
        _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TIDAL_SURGE_2);
    }

    InstanceScript* _instance;
    SummonList _summons;
    EventMap _events;
    uint8 _deadSappers;
    bool _introDone;
    bool _inProgress;
};

struct boss_ozumat : public BossAI
{
    boss_ozumat(Creature* creature) : BossAI(creature, BOSS_OZUMAT) { }

    void Reset() override
    {
        events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        // Ozumat cannot reach anyone from his perch; Neptulon resets him when the event fails
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_OZUMAT_PHASE_TWO:
                DoCastSelf(SPELL_OZUMAT_GLOBE_IMPACT_PERIODIC, true);
                if (Creature* vehicle = instance->GetCreature(DATA_OZUMAT_VEHICLE))
                    DoCast(vehicle, SPELL_OZUMAT_RIDE_AURA, true);
                events.ScheduleEvent(EVENT_BLIGHT_OF_OZUMAT, 1s);
                break;
            case ACTION_OZUMAT_PHASE_THREE:
                events.Reset();
                me->RemoveAurasDueToSpell(SPELL_BLIGHT_OF_OZUMAT);
                me->SetImmuneToPC(false);
                DoZoneInCombat();
                break;
            case ACTION_OZUMAT_RESET:
                me->DespawnOrUnsummon(0s, 30s);
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        if (Creature* neptulon = instance->GetCreature(DATA_NEPTULON))
            if (neptulon->IsAIEnabled())
                neptulon->AI()->DoAction(ACTION_COMPLETE_ENCOUNTER);
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        if (events.ExecuteEvent() == EVENT_BLIGHT_OF_OZUMAT)
            DoCastSelf(SPELL_BLIGHT_OF_OZUMAT, true);

        UpdateVictim();
    }
};

// Shared entrance of the adds that come in through the windows of Neptulon's Rise
struct npc_ozumat_invader : public ScriptedAI
{
    npc_ozumat_invader(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        if (id == POINT_WINDOW)
        {
            uint8 side = me->GetExactDist2d(WindowChargePositions[0]) < me->GetExactDist2d(WindowChargePositions[1]) ? 0 : 1;
            me->GetMotionMaster()->MoveJump(GroundJumpPositions[side], 20.0f, 10.0f, POINT_GROUND);
        }
        else if (id == POINT_GROUND)
        {
            me->SetDisableGravity(false);
            _entranceEvents.ScheduleEvent(EVENT_ATTACK, 500ms);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _entranceEvents.Update(diff);
        if (_entranceEvents.ExecuteEvent() == EVENT_ATTACK)
        {
            me->SetReactState(REACT_AGGRESSIVE);

            // Murlocs go for Neptulon, everything else for the players
            Creature* neptulon = _instance->GetCreature(DATA_NEPTULON);
            if (me->GetEntry() == NPC_DEEP_MURLOC_INVADER && neptulon && neptulon->IsAlive())
                AttackStart(neptulon);
            else
                DoZoneInCombat();
        }

        if (!UpdateVictim())
            return;

        UpdateCombat(diff);
    }

protected:
    virtual void UpdateCombat(uint32 /*diff*/)
    {
    }

    InstanceScript* _instance;
    EventMap _entranceEvents;
};

struct npc_ozumat_vicious_mindlasher : public npc_ozumat_invader
{
    npc_ozumat_vicious_mindlasher(Creature* creature) : npc_ozumat_invader(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SHADOW_BOLT, 1ms);
        _events.ScheduleEvent(EVENT_VEIL_OF_SHADOW, 8s, 9s);
        _events.ScheduleEvent(EVENT_BRAIN_SPIKE, 44s, 45s);
    }

protected:
    void UpdateCombat(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHADOW_BOLT:
                    DoCastVictim(SPELL_SHADOW_BOLT);
                    _events.Repeat(2s + 500ms);
                    break;
                case EVENT_VEIL_OF_SHADOW:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_VEIL_OF_SHADOW);
                    _events.Repeat(8s, 9s);
                    break;
                case EVENT_BRAIN_SPIKE:
                    DoCastAOE(SPELL_BRAIN_SPIKE);
                    _events.Repeat(44s, 45s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

struct npc_ozumat_unyielding_behemoth : public npc_ozumat_invader
{
    npc_ozumat_unyielding_behemoth(Creature* creature) : npc_ozumat_invader(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_BLIGHT_SPRAY, 3s);
    }

protected:
    void UpdateCombat(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_BLIGHT_SPRAY)
        {
            DoCastVictim(SPELL_BLIGHT_SPRAY);
            _events.Repeat(15s, 20s);
        }
    }

private:
    EventMap _events;
};

// 83518 - Blight of Ozumat
class spell_ozumat_blight_of_ozumat : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ uint32(spellInfo->GetEffect(EFFECT_0).BasePoints) });
    }

    void HandleScript(SpellEffIndex effIndex)
    {
        // Every player gets a blight puddle thrown at them
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ozumat_blight_of_ozumat::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 76953 - Purify
class spell_ozumat_purify : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Only the water triggers high above Neptulon's Rise are purified
        targets.remove_if([](WorldObject const* obj) { return obj->GetPositionZ() < 265.42f; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ozumat_purify::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

void AddSC_boss_ozumat()
{
    RegisterThroneOfTheTidesCreatureAI(npc_ozumat_neptulon);
    RegisterThroneOfTheTidesCreatureAI(boss_ozumat);
    RegisterThroneOfTheTidesCreatureAI(npc_ozumat_invader);
    RegisterThroneOfTheTidesCreatureAI(npc_ozumat_vicious_mindlasher);
    RegisterThroneOfTheTidesCreatureAI(npc_ozumat_unyielding_behemoth);
    RegisterSpellScript(spell_ozumat_blight_of_ozumat);
    RegisterSpellScript(spell_ozumat_purify);
}
