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
#include "blackwing_descent.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace BlackwingDescent::Chimaeron
{
enum Spells
{
    // Chimaeron
    SPELL_CAUSTIC_SLIME_TARGETING   = 82871,
    SPELL_BREAK                     = 82881,
    SPELL_MASSACRE                  = 82848,
    SPELL_DOUBLE_ATTACK             = 88826,
    SPELL_DOUBLE_ATTACK_TRIGGERED   = 82882,
    SPELL_MORTALITY_1               = 82890,
    SPELL_MORTALITY_2               = 82934,
    SPELL_FEUD                      = 88872,

    // Bile-O-Tron 800
    SPELL_FINKLES_MIXTURE           = 82705,
    SPELL_FINKLES_MIXTURE_VISUAL    = 91106,
    SPELL_SYSTEM_FAILURE            = 88853,
    SPELL_REROUTE_POWER             = 88861,
    SPELL_SHUT_DOWN                 = 90405
};

enum Texts
{
    // Chimaeron
    SAY_WAKE_UP_1               = 0,
    SAY_WAKE_UP_2               = 1,
    SAY_WAKE_UP_3               = 2,
    SAY_ANNOUNCE_MASSACRE       = 3,

    // Finkle Einhorn
    SAY_CALL_FOR_HELP           = 0,
    SAY_BILE_O_TRON_KNOCKED_OUT = 1,
    SAY_CHIMAERON_DEAD          = 2,

    // Bile-O-Tron 800
    SAY_ACTIVATED               = 0,
    SAY_KNOCKED_OUT             = 1,
    SAY_ONLINE                  = 2,
    SAY_SHUT_DOWN               = 3
};

enum Phases
{
    PHASE_ASLEEP    = 1,
    PHASE_1         = 2,
    PHASE_2         = 3
};

enum Events
{
    // Chimaeron
    EVENT_CAUSTIC_SLIME = 1,
    EVENT_BREAK,
    EVENT_MASSACRE,
    EVENT_DOUBLE_ATTACK,
    EVENT_SNORT,
    EVENT_GRUNT,
    EVENT_WAKE_UP,

    // Finkle Einhorn
    EVENT_CALL_FOR_HELP,
    EVENT_TALK_SEARCH_FOR_KEY,

    // Bile-O-Tron 800
    EVENT_SHUT_DOWN
};

enum Actions
{
    // Chimaeron
    ACTION_WAKE_UP_CHIMAERON        = 1,
    ACTION_START_FEUD               = 2,
    ACTION_END_FEUD                 = 3,

    // Finkle Einhorn
    ACTION_CHIMAERON_DIED           = 1,
    ACTION_ENCOUNTER_STARTED        = 5,

    // Bile-O-Tron 800
    ACTION_ACTIVATE_BILE_O_TRON     = 1,
    ACTION_KNOCK_OUT_BILE_O_TRON    = 2,
    ACTION_BILE_O_TRON_BACK_ONLINE  = 3,
    ACTION_SHUT_DOWN                = 4,

    // Lord Victor Nefarius (blackwing_descent.cpp)
    ACTION_STOP_FEUD                = 1,
    ACTION_ENTER_PHASE_2            = 2,
    ACTION_CHIMAERON_DEFEATED       = 3
};

enum MovePoints
{
    POINT_PATROL_FIRST = 1  // POINT_PATROL_FIRST + n is patrol point n
};

Position const LordVictorNefariusSummonPosition = { -113.8229f, 45.86111f, 80.36481f, 4.817109f };

// Bile-O-Tron 800 patrol around Chimaeron's cage (4.3.4 waypoint path)
std::array<Position, 27> const BileOTronPatrolPath =
{ {
    { -126.622f,   20.7118f,  72.1003f },
    { -135.899f,   12.0382f,  73.5047f },
    { -136.198f,   1.73958f,  73.1648f },
    { -131.767f,  -14.5503f,  72.9588f },
    { -123.844f,  -19.9307f,  72.7913f },
    { -110.821f,  -16.3247f,  72.8081f },
    { -96.4878f,  -16.0f,     72.8345f },
    { -85.7031f,  -18.2309f,  71.7592f },
    { -76.9306f,  -22.2986f,  73.1033f },
    { -71.5243f,  -18.0816f,  73.144f  },
    { -73.1354f,  -5.3941f,   73.1295f },
    { -79.0052f,   5.94618f,  73.1148f },
    { -85.842f,    15.7413f,  72.2988f },
    { -83.4479f,   23.9514f,  73.1475f },
    { -76.0087f,   29.8594f,  73.1865f },
    { -83.0729f,   43.0f,     72.0733f },
    { -93.9722f,   33.9375f,  72.0576f },
    { -90.7865f,   20.9705f,  72.1472f },
    { -87.0035f,   12.2726f,  72.24f   },
    { -92.2083f,   6.27083f,  72.0735f },
    { -89.2569f,  -7.35764f,  73.1456f },
    { -94.1528f,  -10.7153f,  72.916f  },
    { -126.377f,  -4.33507f,  73.1208f },
    { -131.174f,  -8.60069f,  73.202f  },
    { -126.979f,  -14.5972f,  72.936f  },
    { -128.924f,  -6.59965f,  73.1315f },
    { -119.054f,   36.191f,   72.0576f }
} };

// 43296 - Chimaeron
struct boss_chimaeron : public BossAI
{
    boss_chimaeron(Creature* creature) : BossAI(creature, DATA_CHIMAERON), _knockOutChance(40), _killedPlayerCount(0), _isInFeud(false) { }

    void Reset() override
    {
        _Reset();
        me->SetReactState(REACT_PASSIVE);
        _knockOutChance = 40;
        _killedPlayerCount = 0;
        _isInFeud = false;
        events.SetPhase(PHASE_ASLEEP);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        instance->DoUpdateWorldState(WORLD_STATE_ID_FULL_OF_SOUND_AND_FURY, 0);
        me->SetReactState(REACT_AGGRESSIVE);

        events.SetPhase(PHASE_1);
        events.ScheduleEvent(EVENT_CAUSTIC_SLIME, 5s, 0, PHASE_1);
        events.ScheduleEvent(EVENT_BREAK, 5s, 0, PHASE_1);
        events.ScheduleEvent(EVENT_DOUBLE_ATTACK, 5s, 0, PHASE_1);
        events.ScheduleEvent(EVENT_MASSACRE, 26s, 0, PHASE_1);

        if (IsHeroic())
            DoSummon(NPC_LORD_VICTOR_NEFARIUS_GENERIC, LordVictorNefariusSummonPosition, 0s, TEMPSUMMON_MANUAL_DESPAWN);

        if (Creature* finkle = instance->GetCreature(DATA_FINKLE_EINHORN))
            if (finkle->IsAIEnabled())
                finkle->AI()->DoAction(ACTION_ENCOUNTER_STARTED);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        me->RemoveAllAuras();

        // Finkle and his robot come back with Chimaeron
        if (Creature* bileOTron = instance->GetCreature(DATA_BILE_O_TRON_800))
            bileOTron->DespawnOrUnsummon(0s, 30s);
        if (Creature* finkle = instance->GetCreature(DATA_FINKLE_EINHORN))
            finkle->DespawnOrUnsummon(0s, 30s);
        if (IsHeroic())
            if (Creature* nefarius = instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_GENERIC))
                if (nefarius->IsSummon())
                    nefarius->DespawnOrUnsummon();

        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        me->RemoveAllAuras();

        if (Creature* bileOTron = instance->GetCreature(DATA_BILE_O_TRON_800))
            if (bileOTron->IsAIEnabled())
                bileOTron->AI()->DoAction(ACTION_SHUT_DOWN);

        if (Creature* finkle = instance->GetCreature(DATA_FINKLE_EINHORN))
            if (finkle->IsAIEnabled())
                finkle->AI()->DoAction(ACTION_CHIMAERON_DIED);

        if (IsHeroic())
            if (Creature* nefarius = instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_GENERIC))
                if (nefarius->IsAIEnabled())
                    nefarius->AI()->DoAction(ACTION_CHIMAERON_DEFEATED);
    }

    void KilledUnit(Unit* victim) override
    {
        // Full of Sound and Fury fails once a third player dies
        if (victim->GetTypeId() != TYPEID_PLAYER)
            return;

        if (++_killedPlayerCount == 3)
            instance->DoUpdateWorldState(WORLD_STATE_ID_FULL_OF_SOUND_AND_FURY, 1);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!events.IsInPhase(PHASE_1) || !me->HealthBelowPctDamaged(20, damage))
            return;

        events.SetPhase(PHASE_2);
        events.ScheduleEvent(EVENT_DOUBLE_ATTACK, 1ms, 0, PHASE_2);
        DoCastAOE(SPELL_MORTALITY_1, true);
        DoCastSelf(SPELL_MORTALITY_2, true);

        if (IsHeroic())
            if (Creature* nefarius = instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_GENERIC))
                if (nefarius->IsAIEnabled())
                    nefarius->AI()->DoAction(ACTION_ENTER_PHASE_2);
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_MASSACRE)
            return;

        // Chimaeron resets his melee attack cycle after each Massacre and loses Double Attack
        me->RemoveAurasDueToSpell(SPELL_DOUBLE_ATTACK);
        me->resetAttackTimer();

        Creature* bileOTron = instance->GetCreature(DATA_BILE_O_TRON_800);
        if (!bileOTron || !bileOTron->HasAura(SPELL_FINKLES_MIXTURE_VISUAL))
            return;

        // The Bile-O-Tron gets harder to knock offline again in quick succession
        if (roll_chance_i(_knockOutChance))
        {
            if (bileOTron->IsAIEnabled())
                bileOTron->AI()->DoAction(ACTION_KNOCK_OUT_BILE_O_TRON);

            if (Creature* finkle = instance->GetCreature(DATA_FINKLE_EINHORN))
                if (finkle->IsAIEnabled())
                    finkle->AI()->Talk(SAY_BILE_O_TRON_KNOCKED_OUT, me);

            me->StopMoving();
            DoCastSelf(SPELL_FEUD);
            _knockOutChance = 40;
        }
        else
            _knockOutChance += 20;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_WAKE_UP_CHIMAERON:
                if (events.IsInPhase(PHASE_ASLEEP))
                    events.ScheduleEvent(EVENT_SNORT, 6s, 0, PHASE_ASLEEP);
                break;
            case ACTION_START_FEUD:
                _isInFeud = true;
                if (IsHeroic())
                    if (Creature* nefarius = instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_GENERIC))
                        if (nefarius->IsAIEnabled())
                            nefarius->AI()->DoAction(ACTION_STOP_FEUD);
                break;
            case ACTION_END_FEUD:
                _isInFeud = false;
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        // Lord Victor Nefarius leaves on his own after the encounter
        if (summon->GetEntry() != NPC_LORD_VICTOR_NEFARIUS_GENERIC)
            summons.Summon(summon);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !events.IsInPhase(PHASE_ASLEEP) && !_isInFeud)
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING) && !_isInFeud)
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CAUSTIC_SLIME:
                    if (SelectTarget(SelectTargetMethod::Random, 0, NonTankTargetSelector(me)))
                        DoCastAOE(SPELL_CAUSTIC_SLIME_TARGETING, true);
                    events.Repeat(5s);
                    break;
                case EVENT_BREAK:
                    DoCastVictim(SPELL_BREAK);
                    events.Repeat(15s);
                    break;
                case EVENT_MASSACRE:
                    Talk(SAY_ANNOUNCE_MASSACRE);
                    me->InterruptNonMeleeSpells(true);
                    DoCastAOE(SPELL_MASSACRE);
                    events.Repeat(30s);
                    events.RescheduleEvent(EVENT_CAUSTIC_SLIME, 19s, 0, PHASE_1);
                    events.RescheduleEvent(EVENT_BREAK, 11s, 0, PHASE_1);
                    events.RescheduleEvent(EVENT_DOUBLE_ATTACK, 11s, 0, PHASE_1);
                    break;
                case EVENT_DOUBLE_ATTACK:
                    DoCastSelf(SPELL_DOUBLE_ATTACK, true);
                    events.Repeat(15s);
                    break;
                case EVENT_SNORT:
                    Talk(SAY_WAKE_UP_1);
                    events.ScheduleEvent(EVENT_GRUNT, 6s, 0, PHASE_ASLEEP);
                    break;
                case EVENT_GRUNT:
                    Talk(SAY_WAKE_UP_2);
                    events.ScheduleEvent(EVENT_WAKE_UP, 11s, 0, PHASE_ASLEEP);
                    break;
                case EVENT_WAKE_UP:
                    Talk(SAY_WAKE_UP_3);
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Player* player = me->SelectNearestPlayer(70.0f))
                        AttackStart(player);
                    break;
                default:
                    break;
            }
        }
    }

private:
    uint8 _knockOutChance;
    uint8 _killedPlayerCount;
    bool _isInFeud;
};

// 44202 - Finkle Einhorn
struct npc_chimaeron_finkle_einhorn : public ScriptedAI
{
    npc_chimaeron_finkle_einhorn(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _bileOTronActivated(false) { }

    bool OnGossipHello(Player* player) override
    {
        // The 4.3.4 gossip menus (11812, 11837) are not in the 7.3.5 data: talking to Finkle starts the event directly
        CloseGossipMenuFor(player);
        if (_bileOTronActivated || _instance->GetBossState(DATA_CHIMAERON) == DONE)
            return true;

        _events.Reset();
        if (Creature* bileOTron = _instance->GetCreature(DATA_BILE_O_TRON_800))
            if (bileOTron->IsAIEnabled())
                bileOTron->AI()->DoAction(ACTION_ACTIVATE_BILE_O_TRON);

        if (Creature* chimaeron = _instance->GetCreature(DATA_CHIMAERON))
            if (chimaeron->IsAIEnabled())
                chimaeron->AI()->DoAction(ACTION_WAKE_UP_CHIMAERON);

        _bileOTronActivated = true;
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        return true;
    }

    void Reset() override
    {
        _events.Reset();
        if (_instance->GetBossState(DATA_CHIMAERON) == DONE)
            me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        else
            _events.ScheduleEvent(EVENT_CALL_FOR_HELP, 14s, 22s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_CHIMAERON_DIED:
                _events.ScheduleEvent(EVENT_TALK_SEARCH_FOR_KEY, 6s);
                break;
            case ACTION_ENCOUNTER_STARTED:
                _events.Reset();
                me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CALL_FOR_HELP:
                    if (me->SelectNearestPlayer(60.0f))
                        Talk(SAY_CALL_FOR_HELP);
                    _events.Repeat(14s, 22s);
                    break;
                case EVENT_TALK_SEARCH_FOR_KEY:
                    Talk(SAY_CHIMAERON_DEAD);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
    bool _bileOTronActivated;
};

// 44418 - Bile-O-Tron 800
struct npc_chimaeron_bile_o_tron : public ScriptedAI
{
    npc_chimaeron_bile_o_tron(Creature* creature) : ScriptedAI(creature), _patrolling(false) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ACTIVATE_BILE_O_TRON:
                // 7.3.5 template data gives the robot Shut Down while it waits for Finkle
                me->RemoveAurasDueToSpell(SPELL_SHUT_DOWN);
                Talk(SAY_ACTIVATED);
                ApplyMixture();
                DoCastSelf(SPELL_FINKLES_MIXTURE_VISUAL, true);
                _patrolling = true;
                me->GetMotionMaster()->MovePoint(POINT_PATROL_FIRST, BileOTronPatrolPath[0]);
                break;
            case ACTION_KNOCK_OUT_BILE_O_TRON:
                me->RemoveAllAuras();
                me->InterruptNonMeleeSpells(true);
                DoCastSelf(SPELL_SYSTEM_FAILURE, true);
                DoCastSelf(SPELL_REROUTE_POWER, true);
                Talk(SAY_KNOCKED_OUT);
                break;
            case ACTION_BILE_O_TRON_BACK_ONLINE:
                me->RemoveAurasDueToSpell(SPELL_SYSTEM_FAILURE);
                ApplyMixture();
                Talk(SAY_ONLINE);
                break;
            case ACTION_SHUT_DOWN:
                _events.ScheduleEvent(EVENT_SHUT_DOWN, 6s);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || pointId < POINT_PATROL_FIRST || !_patrolling)
            return;

        uint32 const next = (pointId - POINT_PATROL_FIRST + 1) % BileOTronPatrolPath.size();
        me->GetMotionMaster()->MovePoint(POINT_PATROL_FIRST + next, BileOTronPatrolPath[next]);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHUT_DOWN:
                    _patrolling = false;
                    me->GetMotionMaster()->Clear();
                    me->StopMoving();
                    me->RemoveAllAuras();
                    me->InterruptNonMeleeSpells(true);
                    me->SetUninteractible(true);
                    DoCastSelf(SPELL_SHUT_DOWN, true);
                    Talk(SAY_SHUT_DOWN);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void ApplyMixture()
    {
        // The mixture is an area aura around the robot; its player-only attribute can keep the cast from applying it to the robot itself
        DoCastSelf(SPELL_FINKLES_MIXTURE, true);
        if (!me->HasAura(SPELL_FINKLES_MIXTURE))
            me->AddAura(SPELL_FINKLES_MIXTURE, me);
    }

    EventMap _events;
    bool _patrolling;
};

// 82871 - Caustic Slime Targeting
class spell_chimaeron_caustic_slime_targeting : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        // Never the tank: two targets on 10-player, four on 25-player
        Unit* victim = GetCaster()->GetVictim();
        targets.remove_if([victim](WorldObject const* target) { return target == victim; });
        uint32 const size = GetCaster()->GetMap()->Is25ManRaid() ? 4 : 2;
        if (targets.size() > size)
            Trinity::Containers::RandomResize(targets, size);
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_chimaeron_caustic_slime_targeting::FilterTargets, EFFECT_0,
            TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_chimaeron_caustic_slime_targeting::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 82935 - Caustic Slime
class spell_chimaeron_caustic_slime : public SpellScript
{
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = uint32(targets.size());
    }

    void SplitDamage()
    {
        // The damage is split between everyone standing in the slime
        if (_targetCount > 1)
            SetHitDamage(GetHitDamage() / int32(_targetCount));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_chimaeron_caustic_slime::CountTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnHit += SpellHitFn(spell_chimaeron_caustic_slime::SplitDamage);
    }

    uint32 _targetCount = 0;
};

// 88826 - Double Attack
class spell_chimaeron_double_attack : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DOUBLE_ATTACK_TRIGGERED });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        if (Unit* target = eventInfo.GetProcTarget())
            GetTarget()->CastSpell(target, SPELL_DOUBLE_ATTACK_TRIGGERED, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_chimaeron_double_attack::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 82705 - Finkle's Mixture
class spell_chimaeron_finkles_mixture : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_FINKLES_MIXTURE_VISUAL }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleMixtureDuration(AuraEffect const* /*aurEff*/)
    {
        // The mixture only lasts while the Bile-O-Tron is pumping it out
        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_FINKLES_MIXTURE_VISUAL))
            Remove();
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        // A lethal hit leaves the target at 1 health as long as it was above the threshold before the hit
        Unit* target = GetTarget();
        uint32 const healthThreshold = uint32(GetSpellInfo()->GetEffect(EFFECT_0).CalcValue());
        if (dmgInfo.GetDamage() >= target->GetHealth() && target->GetHealth() > healthThreshold)
            absorbAmount = dmgInfo.GetDamage() - target->GetHealth() + 1;
        else
            absorbAmount = 0;
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_chimaeron_finkles_mixture::HandleMixtureDuration, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_chimaeron_finkles_mixture::CalculateAmount, EFFECT_1, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_chimaeron_finkles_mixture::Absorb, EFFECT_1);
    }
};

// 88861 - Reroute Power
class spell_chimaeron_reroute_power : public AuraScript
{
    void HandleActivation(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* target = GetTarget()->ToCreature())
            if (target->IsAIEnabled())
                target->AI()->DoAction(ACTION_BILE_O_TRON_BACK_ONLINE);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_chimaeron_reroute_power::HandleActivation, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 88872 - Feud
class spell_chimaeron_feud : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* target = GetTarget()->ToCreature())
            if (target->IsAIEnabled())
                target->AI()->DoAction(ACTION_START_FEUD);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* target = GetTarget()->ToCreature())
            if (target->IsAIEnabled())
                target->AI()->DoAction(ACTION_END_FEUD);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_chimaeron_feud::HandleApply, EFFECT_0, SPELL_AURA_MOD_PACIFY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_chimaeron_feud::HandleRemove, EFFECT_0, SPELL_AURA_MOD_PACIFY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 91304 - Shadow Whip
class spell_chimaeron_shadow_whip : public SpellScript
{
    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        // Lord Victor Nefarius whips Chimaeron out of Feud
        GetHitUnit()->InterruptNonMeleeSpells(true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_chimaeron_shadow_whip::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_boss_chimaeron()
{
    using namespace BlackwingDescent;
    using namespace BlackwingDescent::Chimaeron;
    RegisterBlackwingDescentCreatureAI(boss_chimaeron);
    RegisterBlackwingDescentCreatureAI(npc_chimaeron_finkle_einhorn);
    RegisterBlackwingDescentCreatureAI(npc_chimaeron_bile_o_tron);
    RegisterSpellScript(spell_chimaeron_caustic_slime_targeting);
    RegisterSpellScript(spell_chimaeron_caustic_slime);
    RegisterSpellScript(spell_chimaeron_double_attack);
    RegisterSpellScript(spell_chimaeron_finkles_mixture);
    RegisterSpellScript(spell_chimaeron_reroute_power);
    RegisterSpellScript(spell_chimaeron_feud);
    RegisterSpellScript(spell_chimaeron_shadow_whip);
}
