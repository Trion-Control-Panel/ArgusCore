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
#include "heart_of_fear.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementInfo.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "Vehicle.h"

enum TayakSpells
{
    SPELL_TAYAK_INTRO_VISUAL        = 128788,
    SPELL_TAYAK_TEMPEST_SLASH_AURA  = 122854,   // Tornado: periodic trigger of 122853 (damage + knock back, 3 yd)
    SPELL_TAYAK_WIND_STEP_BLEED     = 123180,   // Bleed on the enemies near the Wind Step target
    SPELL_TAYAK_WIND_STEP_TP_BACK   = 123460,   // Teleport back behind the tank
    SPELL_TAYAK_INTENSIFY_NORMAL    = 123470,   // Periodic trigger of Intensify (123471) every 60 s
    SPELL_TAYAK_INTENSIFY_TORNADO   = 132254,   // Periodic trigger of Intensify (123471) every 10 s
    SPELL_TAYAK_BLADE_TEMPEST       = 125310,   // Heroic: 3 s cast, 6 s aura dealing 125312 every 0.5 s
    SPELL_TAYAK_STORM_UNLEASHED_VIS = 123814,   // Boss visual during Storm Unleashed
    SPELL_TAYAK_SU_RIDE_PERIODIC    = 123598,   // Tornado: periodic trigger of 124258 every 0.1 s
    SPELL_TAYAK_SU_RIDE_VEHICLE     = 123599,   // Control vehicle, cast by the player on the tornado
    SPELL_TAYAK_SU_TORNADO_VIS      = 124024,   // Tornado visual
    SPELL_TAYAK_SU_DAMAGE_PERIODIC  = 124785,   // Boss: periodic trigger of 124783 every 1 s
    SPELL_TAYAK_SU_GALE_WINDS       = 123633,   // Gale Winds Stalker visual (periodic trigger aura without a spell)
    SPELL_TAYAK_SU_STALKER_DUMMY    = 123616    // Boss -> stalker dummy when a wind lane activates
};

enum TayakTexts
{
    SAY_TAYAK_AGGRO                 = 0,
    SAY_TAYAK_DEATH                 = 1,
    SAY_TAYAK_KILL_TRASH            = 2,
    SAY_TAYAK_INTRO                 = 3,
    SAY_TAYAK_SLAY                  = 4,
    SAY_TAYAK_STORM_UNLEASHED       = 5,
    EMOTE_TAYAK_UNSEEN_STRIKE       = 6,
    SAY_TAYAK_ENTER_ROOM            = 7
};

enum TayakEvents
{
    EVENT_TAYAK_TEMPEST_SLASH       = 1,
    EVENT_TAYAK_UNSEEN_STRIKE,
    EVENT_TAYAK_UNSEEN_STRIKE_RETURN,
    EVENT_TAYAK_WIND_STEP,
    EVENT_TAYAK_WIND_STEP_RETURN,
    EVENT_TAYAK_OVERWHELMING_ASSAULT,
    EVENT_TAYAK_BLADE_TEMPEST,
    EVENT_TAYAK_STORM_UNLEASHED,
    EVENT_TAYAK_SUMMON_TORNADOES,
    EVENT_TAYAK_BERSERK,

    // Summons
    EVENT_TAYAK_TORNADO_MOVE,
    EVENT_TAYAK_TORNADO_CIRCLE,
    EVENT_TAYAK_TORNADO_REMOVE
};

enum TayakPhases
{
    PHASE_TAYAK_NORMAL              = 1,
    PHASE_TAYAK_STORM_UNLEASHED     = 2
};

enum TayakCreatures
{
    NPC_TAYAK_TEMPEST_SLASH_TORNADO = 62908,
    NPC_TAYAK_SU_TORNADO            = 63278,
    NPC_TAYAK_GALE_WINDS_STALKER    = 63292,
    NPC_SETTHIK_TEMPEST             = 64358
};

enum TayakActions
{
    ACTION_TAYAK_WIND_STORM_1       = 20,
    ACTION_TAYAK_WIND_STORM_2       = 21,
    ACTION_TAYAK_STOP_WIND          = 22,
    ACTION_TAYAK_TORNADO_EJECT      = 23
};

enum TayakMisc
{
    POINT_TAYAK_ROOM_CENTER         = 1,
    POINT_TAYAK_STORM_EDGE          = 2,
    POINT_TAYAK_TORNADO             = 3,

    DATA_TAYAK_STORM_POINT          = 3
};

// Where Ta'yak stands during Storm Unleashed: 20% - 10%, then 10% - 0%
Position const TayakStormPoints[2] =
{
    { -2119.072f, 184.985f, 422.162f, 1.585f },
    { -2119.072f, 379.372f, 422.162f, 4.703f }
};

// Players are teleported here when Storm Unleashed starts
Position const TayakPlayerTelePos = { -2124.063f, 281.056f, 420.901f, 0.053f };

// Tornado lanes on the 20% side, then on the 10% side
Position const TayakTornadoStorm1[3] =
{
    { -2123.702f, 198.023f, 420.910f, 1.561f },
    { -2119.503f, 198.023f, 420.910f, 1.561f },
    { -2114.113f, 198.023f, 420.910f, 1.561f }
};

Position const TayakTornadoStorm2[3] =
{
    { -2114.113f, 363.058f, 420.910f, 4.710f },
    { -2119.503f, 363.058f, 420.910f, 4.710f },
    { -2123.702f, 363.058f, 420.910f, 4.710f }
};

// Training Quarters trash that must be dead before Ta'yak can be engaged
uint32 const TayakTrashEntries[] =
{
    NPC_SETTHIK_GALESLICER, NPC_KORTHIK_SILENTWING, NPC_KORTHIK_SWARMER, NPC_SETTHIK_TEMPEST,
    NPC_INSTRUCTOR_KLITHAK, NPC_INSTRUCTOR_TAKTHOK, NPC_INSTRUCTOR_MALTIK, NPC_INSTRUCTOR_ZARIK
};

float constexpr TayakMoveSpeed = 60.0f;                 // Storm Unleashed repositioning, yd/s
float constexpr TayakGalePushMagnitude = -7.0f;         // Gale Winds push away from Ta'yak
float constexpr TayakBladeTempestPullMagnitude = 3.0f;  // Blade Tempest pull towards Ta'yak

// 62543 - Blade Lord Ta'yak
struct boss_tayak : public BossAI
{
    boss_tayak(Creature* creature) : BossAI(creature, DATA_TAYAK), _entranceDone(false), _introDone(false), _introPlayerNear(false),
        _introCheckTimer(0), _phase(PHASE_TAYAK_NORMAL), _storm2(false), _stormSetupDone(false), _unseenActive(false) { }

    void Reset() override
    {
        _Reset();

        _unseenTank.Clear();
        _windStepTank.Clear();
        _stormPlayers.clear();
        _phase = PHASE_TAYAK_NORMAL;
        _storm2 = false;
        _stormSetupDone = false;
        _unseenActive = false;

        me->SetReactState(REACT_AGGRESSIVE);
        me->SetCanMelee(true);
        me->SetVirtualItem(0, EQUIP_TAYAK_MELJARAK);

        if (!_introDone)
            DoCastSelf(SPELL_TAYAK_INTRO_VISUAL, true);

        if (me->IsInWorld())
            StopGaleWinds();
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_TAYAK_TALK_TRASH)
            Talk(SAY_TAYAK_KILL_TRASH);
    }

    bool IsTrashAlive() const
    {
        for (uint32 entry : TayakTrashEntries)
            if (me->FindNearestCreature(entry, 100.0f, true))
                return true;

        return false;
    }

    void MoveInLineOfSight(Unit* who) override
    {
        // No proximity aggro (as in the reference): Ta'yak meditates until pulled
        if (!who->IsPlayer() || IsEngaged())
            return;

        if (!_entranceDone && me->IsWithinDistInMap(who, 50.0f))
        {
            Talk(SAY_TAYAK_ENTER_ROOM);
            _entranceDone = true;
        }

        if (_entranceDone && !_introDone && me->IsWithinDistInMap(who, 30.0f))
            _introPlayerNear = true;
    }

    void JustEngagedWith(Unit* who) override
    {
        if (IsTrashAlive())
        {
            EnterEvadeMode(EvadeReason::SequenceBreak);
            return;
        }

        BossAI::JustEngagedWith(who);
        if (instance->GetBossState(DATA_TAYAK) != IN_PROGRESS)
            return;

        Talk(SAY_TAYAK_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        _introDone = true;
        me->RemoveAurasDueToSpell(SPELL_TAYAK_INTRO_VISUAL);
        DoCastSelf(SPELL_TAYAK_INTENSIFY_NORMAL, true);

        events.ScheduleEvent(EVENT_TAYAK_TEMPEST_SLASH, 9500ms, 11s);
        events.ScheduleEvent(EVENT_TAYAK_UNSEEN_STRIKE, 29500ms, 31500ms);
        events.ScheduleEvent(EVENT_TAYAK_WIND_STEP, 19500ms, 21500ms);
        events.ScheduleEvent(EVENT_TAYAK_OVERWHELMING_ASSAULT, 14500ms, 16500ms);
        if (IsHeroic())
            events.ScheduleEvent(EVENT_TAYAK_BLADE_TEMPEST, 60s);
        events.ScheduleEvent(EVENT_TAYAK_BERSERK, 490s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_TAYAK_SLAY);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        StopGaleWinds();
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_TAYAK_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        StopGaleWinds();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_phase == PHASE_TAYAK_NORMAL)
        {
            if (me->HealthBelowPctDamaged(20, damage))
                StartStormUnleashed();
            return;
        }

        // Second Storm Unleashed, only once the first one is fully set up
        if (!_storm2 && _stormSetupDone && me->HealthBelowPctDamaged(10, damage))
        {
            _storm2 = true;
            Talk(SAY_TAYAK_STORM_UNLEASHED);

            events.CancelEvent(EVENT_TAYAK_SUMMON_TORNADOES);
            summons.DoAction(ACTION_TAYAK_TORNADO_EJECT, EntryCheckPredicate(NPC_TAYAK_SU_TORNADO));
            ActivateGaleWinds();

            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MovePoint(POINT_TAYAK_STORM_EDGE, TayakStormPoints[1], true, {}, TayakMoveSpeed);
        }
    }

    void StartStormUnleashed()
    {
        _phase = PHASE_TAYAK_STORM_UNLEASHED;
        Talk(SAY_TAYAK_STORM_UNLEASHED);

        events.CancelEvent(EVENT_TAYAK_TEMPEST_SLASH);
        events.CancelEvent(EVENT_TAYAK_UNSEEN_STRIKE);
        events.CancelEvent(EVENT_TAYAK_UNSEEN_STRIKE_RETURN);
        events.CancelEvent(EVENT_TAYAK_WIND_STEP);
        events.CancelEvent(EVENT_TAYAK_WIND_STEP_RETURN);
        events.CancelEvent(EVENT_TAYAK_OVERWHELMING_ASSAULT);
        events.CancelEvent(EVENT_TAYAK_BLADE_TEMPEST);
        _unseenActive = false;

        me->InterruptNonMeleeSpells(false);
        me->RemoveAurasDueToSpell(SPELL_UNSEEN_STRIKE_TR);
        me->RemoveAurasDueToSpell(SPELL_TAYAK_BLADE_TEMPEST);
        me->RemoveAurasDueToSpell(SPELL_TAYAK_INTENSIFY_NORMAL);
        DoCastSelf(SPELL_TAYAK_INTENSIFY_TORNADO, true);

        // The Tempest Slash tornadoes do not survive the phase change
        summons.DespawnEntry(NPC_TAYAK_TEMPEST_SLASH_TORNADO);

        // No melee and no target for the rest of the fight
        me->SetReactState(REACT_PASSIVE);
        me->SetCanMelee(false);
        me->AttackStop();

        DoCastSelf(SPELL_TAYAK_STORM_UNLEASHED_VIS, true);
        DoCastSelf(SPELL_TAYAK_SU_DAMAGE_PERIODIC, true);

        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(POINT_TAYAK_ROOM_CENTER, TayakPlayerTelePos, true, {}, TayakMoveSpeed);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_TAYAK_ROOM_CENTER:
                // Every living player is brought to the centre of the room and gets a tornado
                _stormPlayers.clear();
                me->GetMap()->DoOnPlayers([this](Player* player)
                {
                    if (!player->IsAlive() || player->IsGameMaster())
                        return;

                    player->NearTeleportTo(TayakPlayerTelePos);
                    _stormPlayers.push_back(player->GetGUID());
                });

                events.ScheduleEvent(EVENT_TAYAK_STORM_UNLEASHED, 500ms);
                me->GetMotionMaster()->MovePoint(POINT_TAYAK_STORM_EDGE, TayakStormPoints[0], true, {}, TayakMoveSpeed);
                break;
            case POINT_TAYAK_STORM_EDGE:
                events.ScheduleEvent(EVENT_TAYAK_SUMMON_TORNADOES, 1s);
                break;
            default:
                break;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_TAYAK_TEMPEST_SLASH:
                DoCastSelf(SPELL_TEMPEST_SLASH);
                events.Repeat(14500ms, 16500ms);
                break;
            case EVENT_TAYAK_UNSEEN_STRIKE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                {
                    _unseenTank = me->GetVictim() ? me->GetVictim()->GetGUID() : ObjectGuid::Empty;
                    _unseenActive = true;

                    Talk(EMOTE_TAYAK_UNSEEN_STRIKE, target);
                    // Marks the target (123017) and fires the cone (122994) 5 seconds later
                    me->CastSpell(target, SPELL_UNSEEN_STRIKE_TR, true);

                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    me->GetMotionMaster()->MoveChase(target);
                    events.ScheduleEvent(EVENT_TAYAK_UNSEEN_STRIKE_RETURN, 5500ms);
                }
                events.Repeat(53s, 61s);
                break;
            case EVENT_TAYAK_UNSEEN_STRIKE_RETURN:
            {
                _unseenActive = false;
                me->SetReactState(REACT_AGGRESSIVE);

                Unit* tank = ObjectAccessor::GetUnit(*me, _unseenTank);
                _unseenTank.Clear();
                if (tank && tank->IsAlive() && me->IsValidAttackTarget(tank))
                    AttackStart(tank);
                else if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat, 0))
                    AttackStart(target);
                break;
            }
            case EVENT_TAYAK_WIND_STEP:
                // Do not break the Unseen Strike chase with a teleport
                if (_unseenActive)
                {
                    events.Repeat(1s);
                    break;
                }

                if (Unit* target = SelectTarget(SelectTargetMethod::MaxDistance, 0, 50.0f, true))
                {
                    _windStepTank = me->GetVictim() ? me->GetVictim()->GetGUID() : ObjectGuid::Empty;
                    DoCast(target, SPELL_WIND_STEP_TP);
                    events.ScheduleEvent(EVENT_TAYAK_WIND_STEP_RETURN, 1s);
                }
                events.Repeat(24s, 26s);
                break;
            case EVENT_TAYAK_WIND_STEP_RETURN:
            {
                Unit* tank = ObjectAccessor::GetUnit(*me, _windStepTank);
                _windStepTank.Clear();
                if (tank && tank->IsAlive())
                    DoCast(tank, SPELL_TAYAK_WIND_STEP_TP_BACK);
                break;
            }
            case EVENT_TAYAK_OVERWHELMING_ASSAULT:
                DoCastVictim(SPELL_OVERWHELMING_ASS);
                events.Repeat(20500ms, 35500ms);
                break;
            case EVENT_TAYAK_BLADE_TEMPEST:
                // The pull towards Ta'yak is handled by spell_tayak_blade_tempest
                DoCastSelf(SPELL_TAYAK_BLADE_TEMPEST);
                events.Repeat(60s);
                break;
            case EVENT_TAYAK_STORM_UNLEASHED:
            {
                // One tornado per teleported player, one every 100 ms
                if (_stormPlayers.empty())
                {
                    _stormSetupDone = true;
                    ActivateGaleWinds();
                    break;
                }

                ObjectGuid const guid = _stormPlayers.front();
                _stormPlayers.pop_front();

                Player* player = ObjectAccessor::GetPlayer(*me, guid);
                if (player && player->IsAlive())
                    if (Creature* tornado = me->SummonCreature(NPC_TAYAK_SU_TORNADO, TayakPlayerTelePos))
                        tornado->AI()->SetData(DATA_TAYAK_STORM_POINT, 1);

                events.Repeat(100ms);
                break;
            }
            case EVENT_TAYAK_SUMMON_TORNADOES:
            {
                uint32 const lane = urand(0, 2);
                Position const& pos = _storm2 ? TayakTornadoStorm2[lane] : TayakTornadoStorm1[lane];
                if (Creature* tornado = me->SummonCreature(NPC_TAYAK_SU_TORNADO, pos))
                    tornado->AI()->SetData(DATA_TAYAK_STORM_POINT, (_storm2 ? 3 : 0) + lane);

                events.Repeat(3s);
                break;
            }
            case EVENT_TAYAK_BERSERK:
                DoCastSelf(SPELL_HOF_BERSERK, true);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
        {
            // Out of combat: the intro plays once the Training Quarters are cleared and a player comes close
            if (_introPlayerNear && !_introDone)
            {
                if (_introCheckTimer <= diff)
                {
                    _introCheckTimer = 1000;
                    if (!IsTrashAlive())
                    {
                        _introDone = true;
                        Talk(SAY_TAYAK_INTRO);
                        me->RemoveAurasDueToSpell(SPELL_TAYAK_INTRO_VISUAL);
                    }
                }
                else
                    _introCheckTimer -= diff;
            }
            return;
        }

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

    void ActivateGaleWinds()
    {
        std::list<Creature*> stalkers;
        GetCreatureListWithEntryInGrid(stalkers, me, NPC_TAYAK_GALE_WINDS_STALKER, 300.0f);
        for (Creature* stalker : stalkers)
            if (CreatureAI* ai = stalker->AI())
                ai->DoAction(_storm2 ? ACTION_TAYAK_WIND_STORM_2 : ACTION_TAYAK_WIND_STORM_1);
    }

    void StopGaleWinds()
    {
        std::list<Creature*> stalkers;
        GetCreatureListWithEntryInGrid(stalkers, me, NPC_TAYAK_GALE_WINDS_STALKER, 300.0f);
        for (Creature* stalker : stalkers)
            if (CreatureAI* ai = stalker->AI())
                ai->DoAction(ACTION_TAYAK_STOP_WIND);
    }

private:
    ObjectGuid _unseenTank;
    ObjectGuid _windStepTank;
    std::list<ObjectGuid> _stormPlayers;
    bool _entranceDone;
    bool _introDone;
    bool _introPlayerNear;
    uint32 _introCheckTimer;
    uint8 _phase;
    bool _storm2;
    bool _stormSetupDone;
    bool _unseenActive;
};

// 62908 - Heart of Fear - Armsmaster Ta'yak Tempest Stalker (LTD), summoned by Tempest Slash
struct npc_tayak_tempest_slash_tornado : public ScriptedAI
{
    npc_tayak_tempest_slash_tornado(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->SetImmuneToAll(true);

        // Random direction to one side of Ta'yak
        float const baseOrientation = summoner ? summoner->GetOrientation() : me->GetOrientation();
        float const orientation = Position::NormalizeOrientation(baseOrientation +
            (urand(0, 1) ? 1.0f : -1.0f) * frand(float(M_PI) / 3.0f, float(M_PI) / 2.0f));
        me->SetFacingTo(orientation);
        me->SetOrientation(orientation);

        DoCastSelf(SPELL_TAYAK_TEMPEST_SLASH_AURA, true);
        _events.ScheduleEvent(EVENT_TAYAK_TORNADO_MOVE, 500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_TAYAK_TORNADO)
            _events.ScheduleEvent(EVENT_TAYAK_TORNADO_CIRCLE, 1ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TAYAK_TORNADO_MOVE:
                    me->GetMotionMaster()->MovePoint(POINT_TAYAK_TORNADO, me->GetNearPosition(frand(5.0f, 30.0f), 0.0f));
                    break;
                case EVENT_TAYAK_TORNADO_CIRCLE:
                    // Keeps spinning in a small circle where it stopped
                    me->GetMotionMaster()->MoveCirclePath(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 2.0f, true, 16);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 63278 - Heart of Fear - Armsmaster Ta'yak - Storm Unleashed West 1 Tornado (LTD)
struct npc_tayak_storm_unleashed_tornado : public ScriptedAI
{
    npc_tayak_storm_unleashed_tornado(Creature* creature) : ScriptedAI(creature), _storm1(true) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->SetSpeedRate(MOVE_WALK, 1.1f);
        me->SetSpeedRate(MOVE_RUN, 1.1f);

        DoCastSelf(SPELL_TAYAK_SU_TORNADO_VIS, true);
        _events.ScheduleEvent(EVENT_TAYAK_TORNADO_REMOVE, 24s);
    }

    // value 0-2: lane of the 20% side, 3-5: lane of the 10% side. Each tornado crosses to the opposite end of its lane.
    void SetData(uint32 type, uint32 value) override
    {
        if (type != DATA_TAYAK_STORM_POINT || value > 5)
            return;

        _storm1 = value < 3;
        _destination = _storm1 ? TayakTornadoStorm2[2 - value] : TayakTornadoStorm1[5 - value];
        _events.ScheduleEvent(EVENT_TAYAK_TORNADO_MOVE, 500ms);
    }

    void DoAction(int32 action) override
    {
        // The second Storm Unleashed removes the tornadoes of the first one
        if (action == ACTION_TAYAK_TORNADO_EJECT && _storm1)
            _events.RescheduleEvent(EVENT_TAYAK_TORNADO_REMOVE, 1ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_TAYAK_TORNADO)
            _events.RescheduleEvent(EVENT_TAYAK_TORNADO_REMOVE, 1ms);
    }

    void Eject()
    {
        if (Vehicle* vehicle = me->GetVehicleKit())
            vehicle->RemoveAllPassengers();

        me->RemoveAurasDueToSpell(SPELL_TAYAK_SU_RIDE_PERIODIC);
        me->RemoveAurasDueToSpell(SPELL_TAYAK_SU_TORNADO_VIS);
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TAYAK_TORNADO_MOVE:
                    // Picks up the players it touches (124258)
                    DoCastSelf(SPELL_TAYAK_SU_RIDE_PERIODIC, true);
                    me->GetMotionMaster()->MovePoint(POINT_TAYAK_TORNADO, _destination);
                    break;
                case EVENT_TAYAK_TORNADO_REMOVE:
                    Eject();
                    return;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    Position _destination;
    bool _storm1;
};

// 63292 - Gale Winds Stalker
struct npc_tayak_gale_winds_stalker : public ScriptedAI
{
    npc_tayak_gale_winds_stalker(Creature* creature) : ScriptedAI(creature), _active(false), _checkTimer(0) { }

    void Reset() override
    {
        _active = false;
        _checkTimer = 0;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_TAYAK_WIND_STORM_1:
            case ACTION_TAYAK_WIND_STORM_2:
            {
                bool const storm2 = action == ACTION_TAYAK_WIND_STORM_2;
                RemoveForces();
                me->RemoveAurasDueToSpell(SPELL_TAYAK_SU_GALE_WINDS);

                // Stalkers facing north blow during the second storm, the others during the first one
                _active = storm2 == (me->GetOrientation() < 3.0f);
                if (!_active)
                    break;

                // The wind blows away from where Ta'yak stands for this storm
                _origin = TayakStormPoints[storm2 ? 1 : 0];
                _checkTimer = 0;
                DoCastSelf(SPELL_TAYAK_SU_GALE_WINDS, true);
                if (Creature* tayak = me->GetInstanceScript() ? me->GetInstanceScript()->GetCreature(DATA_TAYAK) : nullptr)
                    tayak->CastSpell(me, SPELL_TAYAK_SU_STALKER_DUMMY, true);
                break;
            }
            case ACTION_TAYAK_STOP_WIND:
                _active = false;
                me->RemoveAurasDueToSpell(SPELL_TAYAK_SU_GALE_WINDS);
                RemoveForces();
                break;
            default:
                break;
        }
    }

    void RemoveForces()
    {
        ObjectGuid const id = me->GetGUID();
        me->GetMap()->DoOnPlayers([id](Player* player)
        {
            player->RemoveMovementForce(id);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_active)
            return;

        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }
        _checkTimer = 250;

        ObjectGuid const id = me->GetGUID();
        std::list<Player*> players;
        GetPlayerListInGrid(players, me, 20.0f, false);
        for (Player* player : players)
        {
            // Only the sides of the room are swept by the wind
            bool const inWind = player->GetPositionX() > -2109.51f || player->GetPositionX() < -2129.05f;
            if (inWind && player->IsAlive())
                player->ApplyMovementForce(id, _origin, TayakGalePushMagnitude, MovementForceType::Gravity);
            else
                player->RemoveMovementForce(id);
        }
    }

private:
    Position _origin;
    bool _active;
    uint32 _checkTimer;
};

// 123175 - Wind Step
class spell_tayak_wind_step : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TAYAK_WIND_STEP_BLEED });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        std::list<Player*> players;
        GetPlayerListInGrid(players, caster, 8.0f);
        for (Player* player : players)
            if (!player->IsGameMaster())
                caster->AddAura(SPELL_TAYAK_WIND_STEP_BLEED, player);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_tayak_wind_step::HandleAfterCast);
    }
};

// 122994 - Unseen Strike (damage is split between the targets in the cone)
class spell_tayak_unseen_strike_dmg : public SpellScript
{
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = uint32(targets.size());
    }

    void SplitDamage(SpellEffIndex /*effIndex*/)
    {
        if (_targetCount > 1)
            SetHitDamage(GetHitDamage() / int32(_targetCount));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tayak_unseen_strike_dmg::CountTargets, EFFECT_0, TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_tayak_unseen_strike_dmg::SplitDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    uint32 _targetCount = 0;
};

// 124258 - Storm Unleashed Ride Me
class spell_tayak_storm_unleashed_ride_me : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TAYAK_SU_RIDE_VEHICLE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        Vehicle* vehicle = caster->GetVehicleKit();
        if (!vehicle || !vehicle->GetAvailableSeatCount())
        {
            targets.clear();
            return;
        }

        // The tornado picks up the nearest player it touches that is not in a tornado already
        WorldObject* nearest = nullptr;
        for (WorldObject* target : targets)
        {
            Player* player = target->ToPlayer();
            if (!player || !player->IsAlive() || player->GetVehicle() || player->IsGameMaster())
                continue;

            if (!nearest || caster->GetExactDistSq(player) < caster->GetExactDistSq(nearest))
                nearest = player;
        }

        targets.clear();
        if (nearest)
            targets.push_back(nearest);
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetCaster(), SPELL_TAYAK_SU_RIDE_VEHICLE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tayak_storm_unleashed_ride_me::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_tayak_storm_unleashed_ride_me::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 124783 - Storm Unleashed (only hits the players carried by a tornado)
class spell_tayak_storm_unleashed_dmg : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Player* player = target->ToPlayer();
            return !player || !player->GetVehicle();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tayak_storm_unleashed_dmg::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 123633 - Gale Winds (visual: the periodic effect has no triggered spell)
class spell_tayak_gale_winds : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_tayak_gale_winds::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 125310 - Blade Tempest (heroic): pulls the raid towards Ta'yak while he spins
class spell_tayak_blade_tempest : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* tayak = GetTarget();
        ObjectGuid const id = tayak->GetGUID();
        Position const origin = tayak->GetPosition();

        std::list<Player*> players;
        GetPlayerListInGrid(players, tayak, 200.0f);
        for (Player* player : players)
            if (!player->IsGameMaster())
                player->ApplyMovementForce(id, origin, TayakBladeTempestPullMagnitude, MovementForceType::Gravity);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        ObjectGuid const id = GetTarget()->GetGUID();
        GetTarget()->GetMap()->DoOnPlayers([id](Player* player)
        {
            player->RemoveMovementForce(id);
        });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_tayak_blade_tempest::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_tayak_blade_tempest::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_tayak()
{
    RegisterHeartOfFearCreatureAI(boss_tayak);
    RegisterHeartOfFearCreatureAI(npc_tayak_tempest_slash_tornado);
    RegisterHeartOfFearCreatureAI(npc_tayak_storm_unleashed_tornado);
    RegisterHeartOfFearCreatureAI(npc_tayak_gale_winds_stalker);
    RegisterSpellScript(spell_tayak_wind_step);
    RegisterSpellScript(spell_tayak_unseen_strike_dmg);
    RegisterSpellScript(spell_tayak_storm_unleashed_ride_me);
    RegisterSpellScript(spell_tayak_storm_unleashed_dmg);
    RegisterSpellScript(spell_tayak_gale_winds);
    RegisterSpellScript(spell_tayak_blade_tempest);
}
