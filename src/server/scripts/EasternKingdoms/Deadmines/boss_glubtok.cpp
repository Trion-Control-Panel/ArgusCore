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
#include "deadmines.h"
#include "Containers.h"
#include "GridNotifiers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellScript.h"
#include "Vehicle.h"

enum GlubtokSpells
{
    SPELL_FIRE_BLOSSOM              = 88129,
    SPELL_FIRE_BLOSSOM_VISUAL       = 88164,
    SPELL_FROST_BLOSSOM             = 88169,
    SPELL_FROST_BLOSSOM_VISUAL      = 88165,
    SPELL_TELEPORT_VISUAL           = 88002,
    SPELL_ARCANE_POWER              = 88009,
    SPELL_FISTS_OF_FLAME            = 87859,
    SPELL_FISTS_OF_FROST            = 87861,
    SPELL_BLINK                     = 87925,
    SPELL_ARCANE_FIRE_BEAM          = 88072,
    SPELL_ARCANE_FROST_BEAM         = 88093,
    SPELL_TRIGGER_FIRE_WALL         = 91398,
    SPELL_FIRE_WALL                 = 91397,
    SPELL_ARCANE_OVERLOAD_INITIAL   = 88183,
    SPELL_PERMANENT_FEIGN_DEATH     = 70628,
    SPELL_ARCANE_OVERLOAD_SUICIDE   = 88185,
    SPELL_ARCANE_OVERLOAD_BOOM      = 90520
};

enum GlubtokEvents
{
    EVENT_ELEMENTAL_FISTS           = 1,
    EVENT_BLINK,
    EVENT_TRANSITION_SAY_1,
    EVENT_TRANSITION_SAY_2,
    EVENT_TRANSITION_CAST,
    EVENT_SAY_FIRE_WALL,
    EVENT_SUMMON_BLOSSOM,
    EVENT_FALL_GROUND,

    // Firewall platter
    EVENT_START_PART_1,
    EVENT_START_PART_2,
    EVENT_START_PART_3,
    EVENT_TURN
};

enum GlubtokActions
{
    ACTION_START_FIRE_WALL          = 1,
    ACTION_STOP_FIRE_WALL
};

enum GlubtokMisc
{
    POINT_FALL_GROUND               = 1
};

enum GlubtokTexts
{
    SAY_AGGRO                       = 0,
    SAY_DEATH                       = 1,
    SAY_KILL                        = 2,
    SAY_FISTS_OF_FROST              = 3,
    SAY_FISTS_OF_FLAME              = 4,
    SAY_TRANSITION_1                = 5,
    SAY_TRANSITION_2                = 6,
    SAY_ARCANE_POWER                = 7,
    SAY_SUMMON_FIRE_WALL            = 8
};

Position const GlubtokPhase2Pos = { -193.368f, -441.828f, 53.5931f, 1.692970f };

static void SendFireWallAction(Creature* platter, int32 action)
{
    if (platter && platter->IsAIEnabled())
        platter->AI()->DoAction(action);
}

// 47162 - Glubtok
struct boss_glubtok : public BossAI
{
    boss_glubtok(Creature* creature) : BossAI(creature, BOSS_GLUBTOK), _phase2(false), _dying(false), _transitionDone(false), _nextIsFrost(false)
    {
        me->SetCanDualWield(true);
    }

    void Reset() override
    {
        _Reset();
        _phase2 = false;
        _dying = false;
        _transitionDone = false;
        _nextIsFrost = false;
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetCanMelee(true);
        me->SetDisableGravity(false);
        me->SetImmuneToPC(false);
        StopFireWall();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_ELEMENTAL_FISTS, 5s);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        StopFireWall();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_KILL);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        StopFireWall();
        BossAI::EnterEvadeMode(why);
    }

    void JustSummoned(Creature* summon) override
    {
        // Only beam bunnies and the fallback firewall platter are summoned, none of them fight
        summons.Summon(summon);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_dying)
        {
            // Arcane Overload finishes him, players must not kill him while he falls
            if (damage >= me->GetHealth())
                damage = me->GetHealth() - 1;
            return;
        }

        if (!_phase2 && me->HealthBelowPctDamaged(50, damage))
        {
            _phase2 = true;
            events.Reset();
            me->InterruptNonMeleeSpells(false);
            me->SetReactState(REACT_PASSIVE);
            me->SetCanMelee(false);
            me->AttackStop();
            me->GetMotionMaster()->Clear();
            me->NearTeleportTo(GlubtokPhase2Pos);
            DoCastSelf(SPELL_TELEPORT_VISUAL, true);
            ResetThreatList();
            events.ScheduleEvent(EVENT_TRANSITION_SAY_1, 4s);
            events.ScheduleEvent(EVENT_TRANSITION_SAY_2, 6s);
            events.ScheduleEvent(EVENT_TRANSITION_CAST, 8s);
            return;
        }

        if (_transitionDone && me->HealthBelowPctDamaged(1, damage))
        {
            _dying = true;
            if (damage >= me->GetHealth())
                damage = me->GetHealth() - 1;

            StopFireWall();
            events.Reset();
            DoCastSelf(SPELL_ARCANE_OVERLOAD_INITIAL, true);
            SummonBeams();
            Talk(SAY_DEATH);
            events.ScheduleEvent(EVENT_FALL_GROUND, 5s);
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != POINT_FALL_GROUND)
            return;

        me->SetImmuneToPC(true);
        DoCastSelf(SPELL_PERMANENT_FEIGN_DEATH, true);

        me->m_Events.AddEventAtOffset([this]()
        {
            DoCastSelf(SPELL_ARCANE_OVERLOAD_BOOM, true);
        }, 1s);

        me->m_Events.AddEventAtOffset([this]()
        {
            DoCastSelf(SPELL_ARCANE_OVERLOAD_SUICIDE, true);
        }, 2s);
    }

    void AttackStart(Unit* victim) override
    {
        if (me->HasUnitState(UNIT_STATE_CASTING))
            AttackStartNoMove(victim);
        else
            BossAI::AttackStart(victim);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_ELEMENTAL_FISTS:
                if (_nextIsFrost)
                {
                    DoCastSelf(SPELL_FISTS_OF_FROST);
                    Talk(SAY_FISTS_OF_FROST);
                }
                else
                {
                    DoCastSelf(SPELL_FISTS_OF_FLAME);
                    Talk(SAY_FISTS_OF_FLAME);
                }
                _nextIsFrost = !_nextIsFrost;
                me->SetReactState(REACT_AGGRESSIVE);
                if (Unit* victim = me->SelectVictim())
                    AttackStart(victim);
                events.ScheduleEvent(EVENT_BLINK, 12s);
                break;
            case EVENT_BLINK:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                {
                    DoCast(target, SPELL_BLINK);
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    me->SetFacingToObject(target);
                    if (IsHeroic())
                        ResetThreatList();
                }
                events.ScheduleEvent(EVENT_ELEMENTAL_FISTS, 1s);
                break;
            case EVENT_TRANSITION_SAY_1:
                Talk(SAY_TRANSITION_1);
                break;
            case EVENT_TRANSITION_SAY_2:
                Talk(SAY_TRANSITION_2);
                break;
            case EVENT_TRANSITION_CAST:
            {
                Talk(SAY_ARCANE_POWER);
                DoCastSelf(SPELL_ARCANE_POWER);
                SummonBeams();

                me->SetDisableGravity(true);
                Position hover = me->GetPosition();
                hover.m_positionZ += 2.0f;
                me->GetMotionMaster()->LaunchMoveSpline([hover](Movement::MoveSplineInit& init)
                {
                    init.MoveTo(hover.GetPositionX(), hover.GetPositionY(), hover.GetPositionZ(), false);
                    init.SetVelocity(1.5f);
                }, 0, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);

                _transitionDone = true;

                if (IsHeroic())
                {
                    Creature* platter = GetFireWallPlatter();
                    SendFireWallAction(platter, ACTION_STOP_FIRE_WALL);
                    SendFireWallAction(platter, ACTION_START_FIRE_WALL);
                    events.ScheduleEvent(EVENT_SAY_FIRE_WALL, 3500ms);
                }
                events.ScheduleEvent(EVENT_SUMMON_BLOSSOM, 4s);
                break;
            }
            case EVENT_SUMMON_BLOSSOM:
            {
                events.ScheduleEvent(EVENT_SUMMON_BLOSSOM, 0ms, 2500ms);

                bool frost = roll_chance_i(50);
                uint32 targetEntry = frost ? NPC_FROST_BLOSSOM_BUNNY : NPC_FIRE_BLOSSOM_BUNNY;
                uint32 targetSpellId = frost ? SPELL_FROST_BLOSSOM : SPELL_FIRE_BLOSSOM;
                uint32 indicatorSpellId = frost ? SPELL_FROST_BLOSSOM_VISUAL : SPELL_FIRE_BLOSSOM_VISUAL;

                std::list<Creature*> bunnies;
                me->GetCreatureListWithEntryInGrid(bunnies, targetEntry, 100.0f);
                bunnies.remove_if(Trinity::UnitAuraCheck(true, indicatorSpellId));
                if (bunnies.empty())
                    break;

                Creature* target = Trinity::Containers::SelectRandomContainerElement(bunnies);
                target->CastSpell(target, indicatorSpellId, true);
                me->CastSpell(target, targetSpellId, false);
                break;
            }
            case EVENT_SAY_FIRE_WALL:
                Talk(SAY_SUMMON_FIRE_WALL);
                break;
            case EVENT_FALL_GROUND:
                me->SetDisableGravity(false);
                me->GetMotionMaster()->MoveFall(POINT_FALL_GROUND);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        // Arcane Power is channeled; blossoms are thrown while channeling
        if (me->HasUnitState(UNIT_STATE_CASTING) && !me->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            return;

        while (uint32 eventId = events.ExecuteEvent())
            ExecuteEvent(eventId);
    }

private:
    Creature* GetFireWallPlatter()
    {
        if (Creature* platter = instance->GetCreature(DATA_GLUBTOK_FIREWALL_PLATTER))
            return platter;

        // No static platter in this world database: use a temporary one
        return me->SummonCreature(NPC_GLUBTOK_FIREWALL_PLATTER, GlubtokPhase2Pos.GetPositionX(), GlubtokPhase2Pos.GetPositionY(),
            GlubtokPhase2Pos.GetPositionZ() + 2.0f, GlubtokPhase2Pos.GetOrientation());
    }

    void StopFireWall()
    {
        SendFireWallAction(instance->GetCreature(DATA_GLUBTOK_FIREWALL_PLATTER), ACTION_STOP_FIRE_WALL);
    }

    Position GenerateBeamBunnyPoint(bool left)
    {
        Position pos;
        for (uint8 i = 0; i < 8; ++i)
        {
            float angle;
            if (left)
                angle = me->GetOrientation() - float(M_PI) / 2.0f + frand(-float(M_PI) / 3.0f, float(M_PI) / 6.0f);
            else
                angle = me->GetOrientation() + float(M_PI) / 2.0f + frand(-float(M_PI) / 6.0f, float(M_PI) / 3.0f);

            float x, y;
            float z = me->GetPositionZ() + frand(4.0f, 23.0f);
            me->GetNearPoint2D(nullptr, x, y, 25.0f, angle);
            me->GetMap()->getObjectHitPos(me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 0.5f,
                x, y, z + 0.5f, x, y, z, -1.5f);
            pos.Relocate(x, y, z);

            if (me->GetExactDist2d(x, y) >= 7.5f)
                break;
        }
        return pos;
    }

    void SummonBeams()
    {
        for (uint8 i = 0; i < 8; ++i)
        {
            bool left = i < 4;
            Position pos1 = GenerateBeamBunnyPoint(left);
            Position pos2 = GenerateBeamBunnyPoint(left);
            Position pos3 = GenerateBeamBunnyPoint(left);

            Creature* bunny = me->SummonCreature(NPC_GENERAL_PURPOSE_BUNNY_L2, pos1, TEMPSUMMON_TIMED_DESPAWN, 7s);
            if (!bunny)
                continue;

            bunny->SetDisableGravity(true);
            bunny->CastSpell(me, left ? SPELL_ARCANE_FIRE_BEAM : SPELL_ARCANE_FROST_BEAM, true);
            bunny->GetMotionMaster()->LaunchMoveSpline([pos1, pos2, pos3](Movement::MoveSplineInit& init)
            {
                Movement::PointsArray path;
                path.emplace_back(pos1.GetPositionX(), pos1.GetPositionY(), pos1.GetPositionZ());
                path.emplace_back(pos2.GetPositionX(), pos2.GetPositionY(), pos2.GetPositionZ());
                path.emplace_back(pos3.GetPositionX(), pos3.GetPositionY(), pos3.GetPositionZ());
                init.MovebyPath(path);
                init.SetVelocity(1.5f);
                init.SetFly();
                init.SetCyclic();
            });
        }
    }

    bool _phase2;
    bool _dying;
    bool _transitionDone;
    bool _nextIsFrost;
};

// 48974 - Glubtok Firewall Platter
struct npc_glubtok_main_platter : public ScriptedAI
{
    npc_glubtok_main_platter(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetDisableGravity(true);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        if (apply)
            who->SetDisableGravity(true);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_STOP_FIRE_WALL:
                for (int8 seat = 0; seat < 8; ++seat)
                    SendToSeat(seat, ACTION_STOP_FIRE_WALL);
                _events.Reset();
                break;
            case ACTION_START_FIRE_WALL:
                _events.ScheduleEvent(EVENT_START_PART_1, 4s);
                _events.ScheduleEvent(EVENT_START_PART_2, 8s);
                _events.ScheduleEvent(EVENT_START_PART_3, 12s);
                _events.ScheduleEvent(EVENT_TURN, 100ms);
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
                case EVENT_START_PART_1:
                    SendToSeat(0, ACTION_START_FIRE_WALL);
                    SendToSeat(4, ACTION_START_FIRE_WALL);
                    break;
                case EVENT_START_PART_2:
                    SendToSeat(1, ACTION_START_FIRE_WALL);
                    SendToSeat(5, ACTION_START_FIRE_WALL);
                    break;
                case EVENT_START_PART_3:
                    SendToSeat(2, ACTION_START_FIRE_WALL);
                    SendToSeat(6, ACTION_START_FIRE_WALL);
                    SendToSeat(3, ACTION_START_FIRE_WALL);
                    SendToSeat(7, ACTION_START_FIRE_WALL);
                    break;
                case EVENT_TURN:
                    // The platter slowly spins while the firewall is up, sweeping the walls around the room
                    me->SetFacingTo(Position::NormalizeOrientation(me->GetOrientation() - float(M_PI) / 150.0f));
                    _events.Repeat(100ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void SendToSeat(int8 seat, int32 action)
    {
        Vehicle* vehicle = me->GetVehicleKit();
        if (!vehicle)
            return;

        if (Unit* passenger = vehicle->GetPassenger(seat))
            if (Creature* creature = passenger->ToCreature())
                if (creature->IsAIEnabled())
                    creature->AI()->DoAction(action);
    }

    EventMap _events;
};

// 48975, 49039, 49040 - Glubtok Firewall Platter Creature Level 1a/1b/1c
struct npc_glubtok_secondary_platter : public ScriptedAI
{
    npc_glubtok_secondary_platter(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void UpdateAI(uint32 /*diff*/) override { }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        if (apply)
            who->SetDisableGravity(true);
    }

    void DoAction(int32 action) override
    {
        Vehicle* vehicle = me->GetVehicleKit();
        if (!vehicle)
            return;

        for (int8 seat = 0; seat < 8; ++seat)
        {
            Unit* passenger = vehicle->GetPassenger(seat);
            if (!passenger)
                continue;

            switch (action)
            {
                case ACTION_START_FIRE_WALL:
                    passenger->CastSpell(passenger, SPELL_TRIGGER_FIRE_WALL, TRIGGERED_IGNORE_CASTER_MOUNTED_OR_ON_VEHICLE);
                    break;
                case ACTION_STOP_FIRE_WALL:
                {
                    passenger->RemoveAllAuras();
                    passenger->CastStop();
                    Position offset(passenger->GetTransOffsetX(), passenger->GetTransOffsetY(), passenger->GetTransOffsetZ());
                    passenger->GetMotionMaster()->LaunchMoveSpline([offset](Movement::MoveSplineInit& init)
                    {
                        init.DisableTransportPathTransformations();
                        init.MoveTo(offset.GetPositionX(), offset.GetPositionY(), offset.GetPositionZ(), false);
                        init.SetFacing(0.0f);
                    });
                    break;
                }
                default:
                    break;
            }
        }
    }
};

// 87897 - Fists of Flame
// 87900 - Fists of Frost
class spell_glubtok_generic_proc : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        // Each fist proc can only fire once every 4 seconds
        if (GetTarget()->GetSpellHistory()->HasCooldown(GetId()))
            return false;

        GetTarget()->GetSpellHistory()->AddCooldown(GetId(), 0, 4s);
        return true;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_glubtok_generic_proc::CheckProc);
    }
};

// 91397 - Fire Wall
class spell_glubtok_firewall_targetting : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            if (!unit || !caster || !caster->IsValidAttackTarget(unit))
                return true;

            // A unit standing in the wall is only burned once per second
            if (unit->GetSpellHistory()->HasCooldown(SPELL_FIRE_WALL))
                return true;

            unit->GetSpellHistory()->AddCooldown(SPELL_FIRE_WALL, 0, 1s);
            return false;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_glubtok_firewall_targetting::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};

void AddSC_boss_glubtok()
{
    RegisterDeadminesCreatureAI(boss_glubtok);
    RegisterDeadminesCreatureAI(npc_glubtok_main_platter);
    RegisterDeadminesCreatureAI(npc_glubtok_secondary_platter);
    RegisterSpellScript(spell_glubtok_generic_proc);
    RegisterSpellScript(spell_glubtok_firewall_targetting);
}
