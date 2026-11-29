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
#include "gate_setting_sun.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

enum RaigonnSpells
{
    SPELL_IMPERVIOUS_CARAPACE       = 107118,
    SPELL_BATTERING_HEADBUTT_EMOTE  = 118685,
    SPELL_BATTERING_HEADBUTT        = 111668,
    SPELL_BROKEN_CARAPACE           = 111742,
    SPELL_BROKEN_CARAPACE_DAMAGE    = 107146,
    SPELL_FIXATE                    = 78617,
    SPELL_STOMP                     = 34716,

    // Krik'thik Protectorate
    SPELL_HIVE_MIND                 = 107314,

    // Krik'thik Engulfer
    SPELL_ENGULFING_WINDS           = 107274,

    // Krik'thik Swarm Bringer
    SPELL_SCREECHING_SWARM          = 111600
};

enum RaigonnEvents
{
    EVENT_CHARGE_STEP               = 1,
    EVENT_SUMMON_PROTECTORATES,
    EVENT_SUMMON_ENGULFERS,
    EVENT_SUMMON_SWARM_BRINGER,
    EVENT_FIXATE,
    EVENT_FIXATE_STOP,
    EVENT_STOMP,

    // Adds
    EVENT_ENGULFING_WINDS,
    EVENT_SCREECHING_SWARM
};

enum RaigonnMisc
{
    GROUP_WEAK_SPOT                 = 1,
    GROUP_VULNERABLE                = 2,

    POINT_GATE                      = 1,
    POINT_BACK                      = 2,

    SEAT_WEAK_SPOT                  = 1
};

// Raigonn rams the courtyard portcullis, then walks back for another run
Position const RaigonnGatePos = { 958.30f, 2241.68f, 296.10f, 0.0f };
Position const RaigonnBackPos = { 958.30f, 2330.15f, 296.18f, 0.0f };

// 56877 - Raigonn
struct boss_raigonn : public BossAI
{
    boss_raigonn(Creature* creature) : BossAI(creature, BOSS_RAIGONN), _vulnerable(false), _chargeStep(0) { }

    void Reset() override
    {
        _Reset();
        _vulnerable = false;
        _chargeStep = 0;

        me->SetReactState(REACT_PASSIVE);
        me->RemoveAurasDueToSpell(SPELL_BROKEN_CARAPACE);
        me->RemoveAurasDueToSpell(SPELL_BROKEN_CARAPACE_DAMAGE);
        me->AddAura(SPELL_IMPERVIOUS_CARAPACE, me);

        events.ScheduleEvent(EVENT_CHARGE_STEP, 1s, GROUP_WEAK_SPOT);

        if (me->IsInWorld())
            PrepareWeakSpot();
    }

    void JustAppeared() override
    {
        PrepareWeakSpot();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (me->IsEngaged() || !instance || instance->GetBossState(BOSS_RIMOK) != DONE)
            return;

        Player* player = who->ToPlayer();
        if (!player || player->IsGameMaster() || !player->IsAlive() || !me->IsWithinDistInMap(player, 30.0f))
            return;

        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        events.ScheduleEvent(EVENT_SUMMON_PROTECTORATES, 15s, 30s, GROUP_WEAK_SPOT);
        events.ScheduleEvent(EVENT_SUMMON_ENGULFERS, 15s, 30s, GROUP_WEAK_SPOT);
        events.ScheduleEvent(EVENT_SUMMON_SWARM_BRINGER, 15s, 30s, GROUP_WEAK_SPOT);

        if (Creature* weakSpot = GetWeakSpot())
        {
            weakSpot->SetFaction(FACTION_MONSTER_2);
            instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, weakSpot);
        }
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);

        if (Creature* weakSpot = GetWeakSpot())
            weakSpot->DespawnOrUnsummon();
    }

    void JustSummoned(Creature* summon) override
    {
        // The weak spot belongs to Raigonn for his whole life, the summon list only holds the adds
        if (summon->GetEntry() == NPC_WEAK_SPOT)
            return;

        BossAI::JustSummoned(summon);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE)
            return;

        if (id == POINT_GATE || id == POINT_BACK)
            DoChargeStep();
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_WEAK_SPOT_DEAD || _vulnerable)
            return;

        // The weak spot is gone: Raigonn turns on the players
        _vulnerable = true;
        events.CancelEventGroup(GROUP_WEAK_SPOT);

        me->CastStop();
        me->GetMotionMaster()->Clear();
        me->RemoveAurasDueToSpell(SPELL_IMPERVIOUS_CARAPACE);
        DoCastSelf(SPELL_BROKEN_CARAPACE, true);
        DoCastSelf(SPELL_BROKEN_CARAPACE_DAMAGE, true);
        me->SetReactState(REACT_AGGRESSIVE);

        events.ScheduleEvent(EVENT_FIXATE, 30s, GROUP_VULNERABLE);
        events.ScheduleEvent(EVENT_STOMP, 16s, GROUP_VULNERABLE);

        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
            AttackStart(target);
    }

    void UpdateAI(uint32 diff) override
    {
        // He keeps ramming the portcullis even before the players arrive
        if (me->IsEngaged() && !UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_CHARGE_STEP:
                DoChargeStep();
                break;
            case EVENT_SUMMON_PROTECTORATES:
                for (uint8 i = 0; i < 8; ++i)
                    me->SummonCreature(NPC_KRIKTHIK_PROTECTORATE, frand(941.0f, 974.0f), 2374.85f, 296.67f, 4.73f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
                events.ScheduleEvent(EVENT_SUMMON_PROTECTORATES, 30s, 45s, GROUP_WEAK_SPOT);
                break;
            case EVENT_SUMMON_ENGULFERS:
                for (uint8 i = 0; i < 3; ++i)
                    me->SummonCreature(NPC_KRIKTHIK_ENGULFER, frand(941.0f, 974.0f), me->GetPositionY(), me->GetPositionZ() + 30.0f, 4.73f,
                        TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
                events.ScheduleEvent(EVENT_SUMMON_ENGULFERS, 95s, 105s, GROUP_WEAK_SPOT);
                break;
            case EVENT_SUMMON_SWARM_BRINGER:
                me->SummonCreature(NPC_KRIKTHIK_SWARM_BRINGER, frand(941.0f, 974.0f), 2374.85f, 296.67f, 4.73f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
                events.ScheduleEvent(EVENT_SUMMON_SWARM_BRINGER, 35s, 50s, GROUP_WEAK_SPOT);
                break;
            case EVENT_FIXATE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true))
                {
                    DoCast(target, SPELL_FIXATE, true);
                    me->GetThreatManager().FixateTarget(target);
                }
                events.ScheduleEvent(EVENT_FIXATE_STOP, 15s, GROUP_VULNERABLE);
                break;
            case EVENT_FIXATE_STOP:
                me->GetThreatManager().ClearFixate();
                events.ScheduleEvent(EVENT_FIXATE, 30s, GROUP_VULNERABLE);
                break;
            case EVENT_STOMP:
                DoCastSelf(SPELL_STOMP);
                events.ScheduleEvent(EVENT_STOMP, 30s, GROUP_VULNERABLE);
                break;
            default:
                break;
        }
    }

private:
    Creature* GetWeakSpot() const
    {
        return ObjectAccessor::GetCreature(*me, _weakSpotGUID);
    }

    // The weak spot rides on Raigonn's back; players are launched onto it by the artillery
    void PrepareWeakSpot()
    {
        if (!me->IsAlive())
            return;

        if (Creature* weakSpot = GetWeakSpot())
        {
            if (weakSpot->IsAlive() && weakSpot->GetVehicleBase() == me)
            {
                if (Vehicle* vehicle = weakSpot->GetVehicleKit())
                    vehicle->RemoveAllPassengers();

                weakSpot->SetFaction(FACTION_FRIENDLY);
                weakSpot->SetFullHealth();
                if (instance)
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, weakSpot);
                return;
            }

            weakSpot->DespawnOrUnsummon();
        }

        if (TempSummon* weakSpot = me->SummonCreature(NPC_WEAK_SPOT, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
        {
            _weakSpotGUID = weakSpot->GetGUID();
            weakSpot->SetFaction(FACTION_FRIENDLY);
            weakSpot->EnterVehicle(me, SEAT_WEAK_SPOT);
        }
    }

    // Players riding the weak spot are thrown off when Raigonn hits the portcullis
    void ThrowOffPassengers()
    {
        Creature* weakSpot = GetWeakSpot();
        if (!weakSpot)
            return;

        Vehicle* vehicle = weakSpot->GetVehicleKit();
        if (!vehicle)
            return;

        std::vector<ObjectGuid> passengers;
        for (auto const& [seatId, seat] : vehicle->Seats)
            if (!seat.Passenger.Guid.IsEmpty())
                passengers.push_back(seat.Passenger.Guid);

        vehicle->RemoveAllPassengers();

        for (ObjectGuid const& guid : passengers)
            if (Unit* passenger = ObjectAccessor::GetUnit(*me, guid))
                passenger->GetMotionMaster()->MoveJumpTo(urand(0, 1) ? float(M_PI) / 4.0f : 3.0f * float(M_PI) / 4.0f, 20.0f, 10.0f);
    }

    void DoChargeStep()
    {
        if (_vulnerable)
            return;

        switch (_chargeStep)
        {
            case 0:
                // Only the emote of this spell is wanted, the cast is cut short before its effects
                DoCastSelf(SPELL_BATTERING_HEADBUTT_EMOTE);
                events.ScheduleEvent(EVENT_CHARGE_STEP, 1750ms, GROUP_WEAK_SPOT);
                ++_chargeStep;
                break;
            case 1:
                me->CastStop();
                me->GetMotionMaster()->MoveCharge(RaigonnGatePos.GetPositionX(), RaigonnGatePos.GetPositionY(), RaigonnGatePos.GetPositionZ(),
                    84.0f, POINT_GATE);
                ++_chargeStep;
                break;
            case 2:
                ThrowOffPassengers();
                DoCastSelf(SPELL_BATTERING_HEADBUTT, true);
                events.ScheduleEvent(EVENT_CHARGE_STEP, 3s, GROUP_WEAK_SPOT);
                ++_chargeStep;
                break;
            default:
                // Back off to the starting point, still facing the portcullis
                _chargeStep = 0;
                me->GetMotionMaster()->LaunchMoveSpline([](Movement::MoveSplineInit& init)
                {
                    init.MoveTo(RaigonnBackPos.GetPositionX(), RaigonnBackPos.GetPositionY(), RaigonnBackPos.GetPositionZ(), false);
                    init.SetWalk(true);
                    init.SetBackward();
                    init.SetOrientationFixed(true);
                }, POINT_BACK, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
                break;
        }
    }

    ObjectGuid _weakSpotGUID;
    bool _vulnerable;
    uint8 _chargeStep;
};

// 56895 - Weak Spot
struct npc_raigonn_weak_spot : public ScriptedAI
{
    npc_raigonn_weak_spot(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        if (Creature* raigonn = _instance ? _instance->GetCreature(BOSS_RAIGONN) : nullptr)
            if (raigonn->IsAIEnabled())
                raigonn->AI()->DoAction(ACTION_WEAK_SPOT_DEAD);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        UpdateVictim();
    }

private:
    InstanceScript* _instance;
};

// 56929 - Krik'thik Protectorate
struct npc_krikthik_protectorate : public ScriptedAI
{
    npc_krikthik_protectorate(Creature* creature) : ScriptedAI(creature), _hiveMind(false) { }

    void Reset() override
    {
        _hiveMind = false;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_hiveMind && me->HealthBelowPctDamaged(20, damage))
        {
            _hiveMind = true;
            DoCastSelf(SPELL_HIVE_MIND, true);
        }
    }

private:
    bool _hiveMind;
};

// 56912 - Krik'thik Engulfer: hovers over the courtyard and blasts the players
struct npc_krikthik_engulfer : public ScriptedAI
{
    npc_krikthik_engulfer(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        me->GetMotionMaster()->MoveRandom(25.0f);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ENGULFING_WINDS, 10s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_ENGULFING_WINDS)
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true))
                DoCast(target, SPELL_ENGULFING_WINDS);
            _events.ScheduleEvent(EVENT_ENGULFING_WINDS, 7500ms, 12500ms);
        }
    }

private:
    EventMap _events;
};

// 56930 - Krik'thik Swarm Bringer
struct npc_krikthik_swarm_bringer : public ScriptedAI
{
    npc_krikthik_swarm_bringer(Creature* creature) : ScriptedAI(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SCREECHING_SWARM, 10s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_SCREECHING_SWARM)
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true))
                DoCast(target, SPELL_SCREECHING_SWARM);
            _events.ScheduleEvent(EVENT_SCREECHING_SWARM, 17500ms, 22500ms);
        }
    }

private:
    EventMap _events;
};

// 59819 - Artillery: fires the player who boards it onto Raigonn's weak spot
struct npc_gss_artillery : public ScriptedAI
{
    npc_gss_artillery(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!apply || !passenger->IsPlayer())
            return;

        _passengerGUID = passenger->GetGUID();
        _scheduler.Schedule(2500ms, [this](TaskContext /*task*/)
        {
            LaunchPassenger();
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    void LaunchPassenger()
    {
        Unit* passenger = ObjectAccessor::GetUnit(*me, _passengerGUID);
        _passengerGUID.Clear();
        if (!passenger || passenger->GetVehicleBase() != me)
            return;

        passenger->ExitVehicle();

        Creature* raigonn = _instance ? _instance->GetCreature(BOSS_RAIGONN) : nullptr;
        if (!raigonn || !raigonn->IsAlive() || !raigonn->GetVehicleKit())
            return;

        Unit* weakSpot = raigonn->GetVehicleKit()->GetPassenger(SEAT_WEAK_SPOT);
        if (!weakSpot || !weakSpot->IsAlive() || !weakSpot->GetVehicleKit() || !weakSpot->GetVehicleKit()->GetAvailableSeatCount())
            return;

        passenger->EnterVehicle(weakSpot);
    }

    InstanceScript* _instance;
    ObjectGuid _passengerGUID;
    TaskScheduler _scheduler;
};

// 66904 - Artillery: shortcut that fires the player who boards it onto the wall
struct npc_gss_artillery_to_wall : public ScriptedAI
{
    npc_gss_artillery_to_wall(Creature* creature) : ScriptedAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!apply || !passenger->IsPlayer())
            return;

        ObjectGuid passengerGUID = passenger->GetGUID();
        _scheduler.Schedule(2500ms, [this, passengerGUID](TaskContext /*task*/)
        {
            Unit* rider = ObjectAccessor::GetUnit(*me, passengerGUID);
            if (!rider || rider->GetVehicleBase() != me)
                return;

            rider->ExitVehicle();
            rider->GetMotionMaster()->MoveJump(1100.90f, 2304.58f, 381.23f, 30.0f, 50.0f);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

void AddSC_boss_raigonn()
{
    RegisterGateSettingSunCreatureAI(boss_raigonn);
    RegisterGateSettingSunCreatureAI(npc_raigonn_weak_spot);
    RegisterGateSettingSunCreatureAI(npc_krikthik_protectorate);
    RegisterGateSettingSunCreatureAI(npc_krikthik_engulfer);
    RegisterGateSettingSunCreatureAI(npc_krikthik_swarm_bringer);
    RegisterGateSettingSunCreatureAI(npc_gss_artillery);
    RegisterGateSettingSunCreatureAI(npc_gss_artillery_to_wall);
}
