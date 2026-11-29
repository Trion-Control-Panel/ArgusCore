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
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace HallsOfOrigination::Rajh
{
enum Spells
{
    // Rajh
    SPELL_SOLAR_WINDS_DUMMY     = 74104,
    SPELL_SOLAR_WINDS_SUMMON    = 74106,
    SPELL_SUMMON_SUN_ORB        = 80352,
    SPELL_SUN_STRIKE            = 73872,
    SPELL_BLESSING_OF_THE_SUN   = 76352,
    SPELL_INFERNO_LEAP_DUMMY    = 87650,
    SPELL_INFERNO_LEAP_VEHICLE  = 87653,

    // Solar Winds
    SPELL_SOLAR_WINDS_PERIODIC  = 74107,

    // Orb of the Sun
    SPELL_SUMMON_METEOR         = 76375,
    SPELL_RIDE_VEHICLE          = 43671,

    // Blazing Inferno
    SPELL_BLAZING_INFERNO       = 76195
};

enum Texts
{
    SAY_AGGRO                   = 0,
    SAY_BLESSING_OF_THE_SUN     = 1,
    SAY_SLAY                    = 2,
    SAY_DEATH                   = 3
};

enum Events
{
    // Rajh
    EVENT_SOLAR_WINDS = 1,
    EVENT_SUMMON_SOLAR_WINDS,
    EVENT_SUMMON_SUN_ORB,
    EVENT_SUN_STRIKE,
    EVENT_INFERNO_LEAP,
    EVENT_INFERNO_LEAP_CAST,
    EVENT_MOVE_TO_MIDDLE,
    EVENT_BLESSING_OF_THE_SUN,
    EVENT_TALK_BLESSING,
    EVENT_REENGAGE,

    // Solar Winds
    EVENT_GROW,
    EVENT_START_MOVING,
    EVENT_MOVE_AROUND,

    // Orb of the Sun
    EVENT_SUMMON_BLAZING_INFERNO,
    EVENT_RIDE_VEHICLE,
    EVENT_BLAZING_INFERNO
};

enum MovePoints
{
    POINT_NONE = 0,
    POINT_RAJH_CENTER
};

enum Misc
{
    SUN_ENERGY_RECHARGE_THRESHOLD = 10
};

Position const RajhMiddlePos = { -318.5936f, 192.8621f, 343.9443f };

// 39378 - Rajh <Construct of Sun>
struct boss_rajh : public BossAI
{
    boss_rajh(Creature* creature) : BossAI(creature, BOSS_RAJH), _energized(true), _randomTimerCase(0) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        PrepareEnergy();
    }

    void Reset() override
    {
        _Reset();
        _energized = true;
        me->SetEmoteState(EMOTE_ONESHOT_NONE);
        PrepareEnergy();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        instance->DoUpdateWorldState(WORLD_STATE_ID_SUN_OF_A, 0);
        me->SetReactState(REACT_AGGRESSIVE);
        ScheduleCombatEvents();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        Talk(SAY_DEATH);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_RAJH_CENTER)
            events.ScheduleEvent(EVENT_BLESSING_OF_THE_SUN, 1ms);
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);

        if (summon->GetEntry() == NPC_INFERNO_LEAP)
            events.ScheduleEvent(EVENT_INFERNO_LEAP_CAST, 1ms);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        // Out of Sun Energy: walk to the middle of the room and recharge with Blessing of the Sun
        if (_energized && me->GetPower(POWER_ENERGY) <= SUN_ENERGY_RECHARGE_THRESHOLD)
        {
            _energized = false;
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();
            events.CancelEvent(EVENT_SOLAR_WINDS);
            events.CancelEvent(EVENT_SUMMON_SOLAR_WINDS);
            events.CancelEvent(EVENT_SUMMON_SUN_ORB);
            events.CancelEvent(EVENT_SUN_STRIKE);
            events.CancelEvent(EVENT_INFERNO_LEAP);
            events.ScheduleEvent(EVENT_MOVE_TO_MIDDLE, 2s);
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SOLAR_WINDS:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    {
                        me->StopMoving();
                        DoCast(target, SPELL_SOLAR_WINDS_DUMMY);
                        events.ScheduleEvent(EVENT_SUMMON_SOLAR_WINDS, 1s);
                    }
                    events.Repeat(15s, 23s);
                    break;
                case EVENT_SUMMON_SOLAR_WINDS:
                    DoCastSelf(SPELL_SOLAR_WINDS_SUMMON);
                    break;
                case EVENT_SUMMON_SUN_ORB:
                    me->StopMoving();
                    DoCastSelf(SPELL_SUMMON_SUN_ORB);
                    if (_randomTimerCase == 0)
                        events.Repeat(35s, 36s);
                    else
                        events.Repeat(31s, 37s);
                    break;
                case EVENT_SUN_STRIKE:
                    if (Unit* target = me->GetVictim())
                        me->CastSpell(target, SPELL_SUN_STRIKE, TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_POWER_COST));
                    events.Repeat(_randomTimerCase == 0 ? 35s : 27s);
                    break;
                case EVENT_MOVE_TO_MIDDLE:
                    if (me->GetVehicle())
                        events.Repeat(1s);
                    else
                        me->GetMotionMaster()->MovePoint(POINT_RAJH_CENTER, RajhMiddlePos, true);
                    break;
                case EVENT_BLESSING_OF_THE_SUN:
                    DoCastSelf(SPELL_BLESSING_OF_THE_SUN);
                    events.ScheduleEvent(EVENT_TALK_BLESSING, 1500ms);
                    events.ScheduleEvent(EVENT_REENGAGE, 21s);
                    me->SetFacingTo(3.124139f);
                    break;
                case EVENT_TALK_BLESSING:
                    Talk(SAY_BLESSING_OF_THE_SUN);
                    me->SetEmoteState(EMOTE_STATE_READY_SPELL_OMNI);
                    break;
                case EVENT_REENGAGE:
                    // A full recharge fails "Sun of a...."
                    instance->DoUpdateWorldState(WORLD_STATE_ID_SUN_OF_A, 1);
                    _energized = true;
                    me->SetEmoteState(EMOTE_ONESHOT_NONE);
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    ScheduleCombatEvents();
                    break;
                case EVENT_INFERNO_LEAP:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_INFERNO_LEAP_DUMMY, true);
                    events.Repeat(59s, 60s);
                    break;
                case EVENT_INFERNO_LEAP_CAST:
                    DoCastAOE(SPELL_INFERNO_LEAP_VEHICLE);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ScheduleCombatEvents()
    {
        _randomTimerCase = urand(0, 1);
        events.ScheduleEvent(EVENT_SOLAR_WINDS, 5s);
        events.ScheduleEvent(EVENT_SUMMON_SUN_ORB, _randomTimerCase == 0 ? 10s : 25s);
        events.ScheduleEvent(EVENT_SUN_STRIKE, _randomTimerCase == 0 ? 20s : 8s);
        events.ScheduleEvent(EVENT_INFERNO_LEAP, 14s);
    }

    // Rajh starts with 100 Sun Energy, spends it on his spells and only regains it through Blessing of the Sun
    void PrepareEnergy()
    {
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->SetPower(POWER_ENERGY, me->GetMaxPower(POWER_ENERGY));
    }

    bool _energized;
    uint8 _randomTimerCase;
};

// 39635 - Solar Winds
struct npc_rajh_solar_winds : public ScriptedAI
{
    npc_rajh_solar_winds(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(true);
        _events.ScheduleEvent(EVENT_GROW, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GROW:
                    me->SetObjectScale(1.0f);
                    _events.ScheduleEvent(EVENT_START_MOVING, 2s);
                    break;
                case EVENT_START_MOVING:
                    DoCastSelf(SPELL_SOLAR_WINDS_PERIODIC, true);
                    _events.ScheduleEvent(EVENT_MOVE_AROUND, 1ms);
                    break;
                case EVENT_MOVE_AROUND:
                {
                    Position pos = RajhMiddlePos;
                    pos.m_positionZ += 5.0f;
                    me->MovePositionToFirstCollision(pos, 60.0f, frand(0.0f, float(2 * M_PI)));
                    me->GetMotionMaster()->MovePoint(POINT_NONE, pos, true);
                    _events.Repeat(7s);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 40835 - Orb of the Sun
struct npc_rajh_orb_of_the_sun : public ScriptedAI
{
    npc_rajh_orb_of_the_sun(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.ScheduleEvent(EVENT_GROW, 1s);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_BLAZING_INFERNO)
            return;

        _infernoGUID = summon->GetGUID();

        // Let the inferno despawn with the encounter
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* rajh = instance->GetCreature(BOSS_RAJH))
                if (rajh->IsAIEnabled())
                    rajh->AI()->JustSummoned(summon);
    }

    void SpellHitTarget(WorldObject* /*target*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_RIDE_VEHICLE)
            _events.ScheduleEvent(EVENT_BLAZING_INFERNO, 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GROW:
                    me->SetObjectScale(1.0f);
                    _events.ScheduleEvent(EVENT_SUMMON_BLAZING_INFERNO, 1s);
                    break;
                case EVENT_SUMMON_BLAZING_INFERNO:
                    DoCastSelf(SPELL_SUMMON_METEOR);
                    _events.ScheduleEvent(EVENT_RIDE_VEHICLE, 2s);
                    break;
                case EVENT_RIDE_VEHICLE:
                    if (Creature* inferno = ObjectAccessor::GetCreature(*me, _infernoGUID))
                        DoCast(inferno, SPELL_RIDE_VEHICLE, true);
                    break;
                case EVENT_BLAZING_INFERNO:
                    if (Creature* inferno = me->GetVehicleCreatureBase())
                        inferno->CastSpell(me, SPELL_BLAZING_INFERNO);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _infernoGUID;
};

// 76375 - Summon Meteor: one random player is marked, the Blazing Inferno appears at its position
class spell_rajh_summon_meteor : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleForceCast(SpellEffIndex effIndex)
    {
        // The forced spell (76374) is serverside-only in 4.3.4 and missing from the 7.3.5 data
        PreventHitDefaultEffect(effIndex);

        Unit* target = GetHitUnit();
        if (Unit* caster = GetCaster())
            caster->SummonCreature(NPC_BLAZING_INFERNO, target->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 15s);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rajh_summon_meteor::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_rajh_summon_meteor::HandleForceCast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

// 76338 - Summon Sun Orb: the orb appears high above Rajh
class spell_rajh_summon_sun_orb : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        dest.RelocateOffset({ 0.0f, 0.0f, 15.0f, 0.0f });
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_rajh_summon_sun_orb::SetDest, EFFECT_0, TARGET_DEST_CASTER_FRONT_RIGHT);
    }
};

// 80352 - Summon Sun Orb: the periodic summon pays its Sun Energy cost
class spell_rajh_summon_sun_orb_power_cost : public AuraScript
{
    void HandlePeriodicTick(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), aurEff->GetSpellEffectInfo().TriggerSpell, TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_POWER_COST));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rajh_summon_sun_orb_power_cost::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};
}

void AddSC_boss_rajh()
{
    using namespace HallsOfOrigination::Rajh;
    RegisterHallsOfOriginationCreatureAI(boss_rajh);
    RegisterHallsOfOriginationCreatureAI(npc_rajh_solar_winds);
    RegisterHallsOfOriginationCreatureAI(npc_rajh_orb_of_the_sun);
    RegisterSpellScript(spell_rajh_summon_meteor);
    RegisterSpellScript(spell_rajh_summon_sun_orb);
    RegisterSpellScript(spell_rajh_summon_sun_orb_power_cost);
}
