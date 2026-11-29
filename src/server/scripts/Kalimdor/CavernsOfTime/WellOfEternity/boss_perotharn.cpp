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
#include "well_of_eternity.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum PerotharnTexts
{
    SAY_PEROTHARN_INTRO             = 0,
    SAY_PEROTHARN_AGGRO             = 1,
    SAY_PEROTHARN_DRAIN_ESSENCE     = 2,
    SAY_PEROTHARN_CAMOUFLAGE        = 3,
    SAY_PEROTHARN_HUNT              = 4,
    SAY_PEROTHARN_HUNT_TAUNT        = 5,
    SAY_PEROTHARN_FOUND             = 6,
    SAY_PEROTHARN_HUNT_FAILED       = 7,
    SAY_PEROTHARN_DEATH             = 8
};

enum IllidanPerotharnTexts
{
    SAY_ILLIDAN_INTRO               = 0,
    SAY_ILLIDAN_MOVE                = 1,
    SAY_ILLIDAN_NEAR                = 2,
    SAY_ILLIDAN_AGGRO               = 3,
    SAY_ILLIDAN_SPELL               = 4,
    SAY_ILLIDAN_HIDE                = 5,
    SAY_ILLIDAN_OUTRO_1             = 6,
    SAY_ILLIDAN_OUTRO_2             = 7
};

enum PerotharnSpells
{
    SPELL_CORRUPTING_TOUCH          = 108101,
    SPELL_FEL_FLAMES                = 108141,
    SPELL_FEL_FLAMES_AURA           = 108214,
    SPELL_FEL_DECAY                 = 105544,
    SPELL_DRAIN_ESSENCE             = 104905,
    SPELL_FEL_ADDLED                = 105545,
    SPELL_CAMOUFLAGE                = 105341,
    SPELL_CAMOUFLAGE_END            = 105541,
    SPELL_HUNTING_CHANNEL           = 105353,
    SPELL_TRACKED_LOCK_ON_PLAYER    = 105496,
    SPELL_EASY_PREY                 = 105493,
    SPELL_ATTACK_ME_PEROTHARN       = 105509,
    SPELL_ENFEEBLED                 = 105442,
    SPELL_ENDLESS_FRENZY            = 105521,
    SPELL_PUNISHING_FLAMES          = 107532,

    // Illidan Stormrage
    SPELL_ABSORB_FEL_ENERGY         = 105543,
    SPELL_CONSUME_ESSENCE           = 104738
};

enum PerotharnNpcs
{
    NPC_HUNTING_SUMMON_STALKER      = 56248,
    NPC_HUNTING_SUMMON_CIRCLE       = 56182,
    NPC_EYE_OF_PEROTHARN            = 55868
};

enum PerotharnEvents
{
    EVENT_ILLIDAN_AGGRO             = 1,
    EVENT_CORRUPTING_TOUCH,
    EVENT_FEL_FLAMES,
    EVENT_FEL_DECAY,
    EVENT_FEL_ADDLED,
    EVENT_CAMOUFLAGE,
    EVENT_ILLIDAN_HIDE,
    EVENT_HUNTING,
    EVENT_HUNT_TAUNT,
    EVENT_EASY_PREY,
    EVENT_END_HUNT,

    // Eye of Peroth'arn
    EVENT_EYE_MOVE,
    EVENT_EYE_SEARCH,

    // Illidan Stormrage
    EVENT_ILLIDAN_NEXT_POINT,
    EVENT_ILLIDAN_NEAR,
    EVENT_ILLIDAN_START_FIGHT,
    EVENT_ILLIDAN_OUTRO_1,
    EVENT_ILLIDAN_OUTRO_2,
    EVENT_ILLIDAN_LEAVE
};

enum PerotharnPhases
{
    PHASE_FIGHT                     = 0,
    PHASE_DRAIN,
    PHASE_HUNTING,
    PHASE_AFTER_HUNT
};

enum PerotharnMisc
{
    ACTION_EASY_PREY                = 100,

    POINT_EYE                       = 1,

    POINT_ILLIDAN_GOSSIP            = 1,
    POINT_ILLIDAN_PATH              = 2,
    POINT_ILLIDAN_LEAVE             = 3,

    GOSSIP_MENU_ILLIDAN             = 13163
};

Position const PerotharnCenterPos = { 3335.07f, -4891.54f, 181.16f, 0.0f };

// 55085 - Peroth'arn
struct boss_perotharn : public BossAI
{
    boss_perotharn(Creature* creature) : BossAI(creature, BOSS_PEROTHARN), _phase(PHASE_FIGHT) { }

    void Reset() override
    {
        _Reset();
        _phase = PHASE_FIGHT;
        _preyGUID.Clear();
        me->SetUninteractible(false);

        // Hidden in the shadows until Illidan has led the group to him
        if (instance->GetData(DATA_EVENT_ILLIDAN_1) == SPECIAL)
        {
            me->SetReactState(REACT_AGGRESSIVE);
            me->SetImmuneToPC(false);
            me->RemoveAurasDueToSpell(SPELL_CAMOUFLAGE);
        }
        else
        {
            me->SetReactState(REACT_PASSIVE);
            me->SetImmuneToPC(true);
            DoCastSelf(SPELL_CAMOUFLAGE, true);
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_PEROTHARN_START:
                if (me->IsEngaged() || instance->GetData(DATA_EVENT_ILLIDAN_1) == SPECIAL)
                    break;
                instance->SetData(DATA_EVENT_ILLIDAN_1, SPECIAL);
                me->SetReactState(REACT_AGGRESSIVE);
                me->SetImmuneToPC(false);
                DoCastSelf(SPELL_CAMOUFLAGE_END, true);
                break;
            case ACTION_EASY_PREY:
                if (_phase != PHASE_HUNTING)
                    break;
                _phase = PHASE_AFTER_HUNT;
                EndHunt();
                Talk(SAY_PEROTHARN_FOUND);
                events.CancelEvent(EVENT_END_HUNT);
                events.CancelEvent(EVENT_HUNT_TAUNT);
                events.ScheduleEvent(EVENT_EASY_PREY, 2s);
                break;
            default:
                break;
        }
    }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        _preyGUID = guid;
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_PEROTHARN_AGGRO);

        events.ScheduleEvent(EVENT_ILLIDAN_AGGRO, 6s);
        ScheduleFightEvents(0s);

        // Anyone leaving the arena burns
        if (Creature* stalker = me->SummonCreature(NPC_HUNTING_SUMMON_STALKER, PerotharnCenterPos))
        {
            stalker->SetReactState(REACT_PASSIVE);
            stalker->SetUninteractible(true);
            stalker->CastSpell(stalker, SPELL_PUNISHING_FLAMES, true);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_PEROTHARN_DEATH);
        instance->SetData(DATA_EVENT_ILLIDAN_1, DONE);

        if (Creature* illidan = me->FindNearestCreature(NPC_ILLIDAN_1, 150.0f))
            illidan->AI()->DoAction(ACTION_PEROTHARN_DEAD);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        me->SetUninteractible(false);
        BossAI::EnterEvadeMode(why);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (_phase == PHASE_FIGHT && me->HealthBelowPct(60))
        {
            StartDrainEssence();
            return;
        }

        if (_phase != PHASE_HUNTING && me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ILLIDAN_AGGRO:
                    if (Creature* illidan = me->FindNearestCreature(NPC_ILLIDAN_1, 150.0f))
                        illidan->AI()->Talk(SAY_ILLIDAN_AGGRO);
                    break;
                case EVENT_CORRUPTING_TOUCH:
                    DoCastVictim(SPELL_CORRUPTING_TOUCH);
                    events.Repeat(13s, 17s);
                    break;
                case EVENT_FEL_FLAMES:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_FEL_FLAMES);
                    events.Repeat(20s, 30s);
                    break;
                case EVENT_FEL_DECAY:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true))
                        DoCast(target, SPELL_FEL_DECAY);
                    events.Repeat(20s, 30s);
                    break;
                case EVENT_FEL_ADDLED:
                    DoCastAOE(SPELL_FEL_ADDLED, true);
                    if (Creature* illidan = me->FindNearestCreature(NPC_ILLIDAN_1, 150.0f))
                    {
                        illidan->AI()->Talk(SAY_ILLIDAN_SPELL);
                        illidan->CastSpell(illidan, SPELL_CONSUME_ESSENCE, true);
                        illidan->CastSpell(me, SPELL_ABSORB_FEL_ENERGY, false);
                    }
                    events.ScheduleEvent(EVENT_CAMOUFLAGE, 6s);
                    break;
                case EVENT_CAMOUFLAGE:
                    Talk(SAY_PEROTHARN_CAMOUFLAGE);
                    DoCastSelf(SPELL_CAMOUFLAGE, true);
                    events.ScheduleEvent(EVENT_ILLIDAN_HIDE, 5s);
                    break;
                case EVENT_ILLIDAN_HIDE:
                    if (Creature* illidan = me->FindNearestCreature(NPC_ILLIDAN_1, 150.0f))
                        illidan->AI()->Talk(SAY_ILLIDAN_HIDE);
                    events.ScheduleEvent(EVENT_HUNTING, 2s);
                    break;
                case EVENT_HUNTING:
                    StartHunt();
                    break;
                case EVENT_HUNT_TAUNT:
                    Talk(SAY_PEROTHARN_HUNT_TAUNT);
                    events.Repeat(10s, 12s);
                    break;
                case EVENT_EASY_PREY:
                    if (Player* prey = ObjectAccessor::GetPlayer(*me, _preyGUID))
                    {
                        prey->CastSpell(prey, SPELL_ATTACK_ME_PEROTHARN, true);
                        DoCast(prey, SPELL_TRACKED_LOCK_ON_PLAYER, true);
                    }
                    // Finding someone drives him into a frenzy
                    DoCastSelf(SPELL_ENDLESS_FRENZY, true);
                    ScheduleFightEvents(0s);
                    break;
                case EVENT_END_HUNT:
                    _phase = PHASE_AFTER_HUNT;
                    EndHunt();
                    events.CancelEvent(EVENT_HUNT_TAUNT);
                    Talk(SAY_PEROTHARN_HUNT_FAILED);
                    // Nobody was found: he comes out of hiding weakened
                    DoCastSelf(SPELL_ENFEEBLED, true);
                    ScheduleFightEvents(15s);
                    break;
                default:
                    break;
            }

            if (_phase != PHASE_HUNTING && me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ScheduleFightEvents(Milliseconds delay)
    {
        events.ScheduleEvent(EVENT_CORRUPTING_TOUCH, delay + 5s);
        events.ScheduleEvent(EVENT_FEL_FLAMES, delay + 10s, delay + 12s);
        events.ScheduleEvent(EVENT_FEL_DECAY, delay + 12s, delay + 15s);
    }

    void StartDrainEssence()
    {
        _phase = PHASE_DRAIN;
        events.CancelEvent(EVENT_CORRUPTING_TOUCH);
        events.CancelEvent(EVENT_FEL_FLAMES);
        events.CancelEvent(EVENT_FEL_DECAY);

        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->InterruptNonMeleeSpells(false);
        me->SetUninteractible(true);
        Talk(SAY_PEROTHARN_DRAIN_ESSENCE);
        DoCastAOE(SPELL_DRAIN_ESSENCE);
        events.ScheduleEvent(EVENT_FEL_ADDLED, 4s);
    }

    void StartHunt()
    {
        _phase = PHASE_HUNTING;
        Talk(SAY_PEROTHARN_HUNT);

        for (uint8 i = 0; i < 8; ++i)
        {
            Position pos = me->GetNearPosition(5.0f, float(M_PI) / 4.0f * i);
            me->SummonCreature(NPC_HUNTING_SUMMON_CIRCLE, pos, TEMPSUMMON_TIMED_DESPAWN, 45s);
            me->SummonCreature(NPC_EYE_OF_PEROTHARN, pos, TEMPSUMMON_TIMED_DESPAWN, 45s);
        }

        DoCastSelf(SPELL_HUNTING_CHANNEL);
        events.ScheduleEvent(EVENT_HUNT_TAUNT, 8s);
        events.ScheduleEvent(EVENT_END_HUNT, 40s);
    }

    void EndHunt()
    {
        summons.DespawnEntry(NPC_EYE_OF_PEROTHARN);
        summons.DespawnEntry(NPC_HUNTING_SUMMON_CIRCLE);
        me->RemoveAurasDueToSpell(SPELL_HUNTING_CHANNEL);
        DoCastSelf(SPELL_CAMOUFLAGE_END, true);
        me->SetUninteractible(false);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    uint8 _phase;
    ObjectGuid _preyGUID;
};

// 55868 - Eye of Peroth'arn
struct npc_perotharn_eye_of_perotharn : public ScriptedAI
{
    npc_perotharn_eye_of_perotharn(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _spotted(false) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetSpeedRate(MOVE_RUN, 0.5f);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_EYE_MOVE, 500ms, 2s);
        _events.ScheduleEvent(EVENT_EYE_SEARCH, 500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_EYE)
            _events.RescheduleEvent(EVENT_EYE_MOVE, 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_EYE_MOVE:
                {
                    // Either sweep the arena or drift towards someone
                    Position dest = me->GetRandomPoint(PerotharnCenterPos, 30.0f);
                    if (urand(0, 1))
                    {
                        std::list<Player*> players;
                        me->GetPlayerListInGrid(players, 60.0f);
                        players.remove_if([](Player const* player) { return player->IsGameMaster(); });
                        if (!players.empty())
                            dest = Trinity::Containers::SelectRandomContainerElement(players)->GetPosition();
                    }
                    me->GetMotionMaster()->MovePoint(POINT_EYE, dest);
                    _events.Repeat(7s, 10s);
                    break;
                }
                case EVENT_EYE_SEARCH:
                    if (_spotted)
                        break;
                    if (Player* player = me->SelectNearestPlayer(1.0f))
                    {
                        if (!player->IsGameMaster())
                        {
                            _spotted = true;
                            if (Creature* perotharn = _instance->GetCreature(BOSS_PEROTHARN))
                            {
                                player->CastSpell(player, SPELL_EASY_PREY, true);
                                perotharn->AI()->SetGUID(player->GetGUID(), 0);
                                perotharn->AI()->DoAction(ACTION_EASY_PREY);
                            }
                            break;
                        }
                    }
                    _events.Repeat(500ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _spotted;
};

// 57329 - Fel Flames Stalker
struct npc_perotharn_fel_flames : public ScriptedAI
{
    npc_perotharn_fel_flames(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_FEL_FLAMES_AURA, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

Position const IllidanPerotharnPath[] =
{
    { 3191.901f, -4890.239f, 194.3573f, 0.0f }, // waits here for the group
    { 3217.060f, -4902.322f, 194.1793f, 0.0f },
    { 3242.291f, -4901.905f, 180.9807f, 0.0f },
    { 3286.567f, -4898.600f, 181.0774f, 0.0f },
    { 3327.890f, -4892.302f, 181.0777f, 0.0f }, // in front of Peroth'arn
    { 3362.441f, -4934.356f, 181.0777f, 0.0f }  // leaves towards the palace
};

constexpr uint8 IllidanPerotharnLastPathPoint = 4;
constexpr uint8 IllidanPerotharnLeavePoint = 5;

// 55500 - Illidan Stormrage (Peroth'arn)
struct npc_well_of_eternity_illidan_1 : public ScriptedAI
{
    npc_well_of_eternity_illidan_1(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()),
        _introDone(false), _escortStarted(false), _pathPoint(0) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_introDone || !who->IsPlayer() || who->ToPlayer()->IsGameMaster() || !me->IsWithinDistInMap(who, 40.0f))
            return;

        _introDone = true;
        Talk(SAY_ILLIDAN_INTRO, who);
        me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_GOSSIP, IllidanPerotharnPath[0]);
    }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 /*gossipListId*/) override
    {
        // gossip_menu_option 13163 holds the single "Let's go!" option
        if (menuId != GOSSIP_MENU_ILLIDAN)
            return false;

        CloseGossipMenuFor(player);
        if (_escortStarted)
            return true;

        _escortStarted = true;
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        Talk(SAY_ILLIDAN_MOVE, player);
        if (_instance->GetData(DATA_EVENT_ILLIDAN_1) == NOT_STARTED)
            _instance->SetData(DATA_EVENT_ILLIDAN_1, IN_PROGRESS);

        _pathPoint = 1;
        me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_PATH, IllidanPerotharnPath[_pathPoint]);
        return true;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_ILLIDAN_GOSSIP:
                me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                break;
            case POINT_ILLIDAN_PATH:
                if (_pathPoint < IllidanPerotharnLastPathPoint)
                {
                    ++_pathPoint;
                    _events.ScheduleEvent(EVENT_ILLIDAN_NEXT_POINT, 100ms);
                    break;
                }

                if (Creature* perotharn = _instance->GetCreature(BOSS_PEROTHARN))
                    if (perotharn->IsAlive() && !perotharn->IsEngaged())
                        perotharn->AI()->Talk(SAY_PEROTHARN_INTRO);
                _events.ScheduleEvent(EVENT_ILLIDAN_NEAR, 10s);
                break;
            case POINT_ILLIDAN_LEAVE:
                me->DespawnOrUnsummon(500ms);
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_PEROTHARN_DEAD)
        {
            _events.Reset();
            _events.ScheduleEvent(EVENT_ILLIDAN_OUTRO_1, 6s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ILLIDAN_NEXT_POINT:
                    me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_PATH, IllidanPerotharnPath[_pathPoint]);
                    break;
                case EVENT_ILLIDAN_NEAR:
                    Talk(SAY_ILLIDAN_NEAR);
                    _events.ScheduleEvent(EVENT_ILLIDAN_START_FIGHT, 8s);
                    break;
                case EVENT_ILLIDAN_START_FIGHT:
                    if (Creature* perotharn = _instance->GetCreature(BOSS_PEROTHARN))
                        perotharn->AI()->DoAction(ACTION_PEROTHARN_START);
                    break;
                case EVENT_ILLIDAN_OUTRO_1:
                    Talk(SAY_ILLIDAN_OUTRO_1);
                    _events.ScheduleEvent(EVENT_ILLIDAN_OUTRO_2, 5s);
                    break;
                case EVENT_ILLIDAN_OUTRO_2:
                    Talk(SAY_ILLIDAN_OUTRO_2);
                    _events.ScheduleEvent(EVENT_ILLIDAN_LEAVE, 2s);
                    break;
                case EVENT_ILLIDAN_LEAVE:
                    me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_LEAVE, IllidanPerotharnPath[IllidanPerotharnLeavePoint]);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _introDone;
    bool _escortStarted;
    uint8 _pathPoint;
};

// 104905 - Drain Essence
class spell_perotharn_drain_essence : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->SetControlled(true, UNIT_STATE_STUNNED);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->SetControlled(false, UNIT_STATE_STUNNED);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_perotharn_drain_essence::AfterApply, EFFECT_0, SPELL_AURA_MOD_PACIFY_SILENCE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_perotharn_drain_essence::AfterRemove, EFFECT_0, SPELL_AURA_MOD_PACIFY_SILENCE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 104906 - Drain Essence (triggered): its damage is a server-side value (0 base points in the 7.3.5 SpellEffect data) that no
// reference confirms, so no amount is forced here; see ARGUSCORE_FIXES.md "Legacy dungeons".

// 107536 - Punishing Flames
class spell_perotharn_punishing_flames : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Only those who left the arena are punished
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target) { return caster->GetDistance(target) < 80.0f; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_perotharn_punishing_flames::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

void AddSC_boss_perotharn()
{
    RegisterWellOfEternityCreatureAI(boss_perotharn);
    RegisterWellOfEternityCreatureAI(npc_perotharn_eye_of_perotharn);
    RegisterWellOfEternityCreatureAI(npc_perotharn_fel_flames);
    RegisterWellOfEternityCreatureAI(npc_well_of_eternity_illidan_1);
    RegisterSpellScript(spell_perotharn_drain_essence);
    RegisterSpellScript(spell_perotharn_punishing_flames);
}
