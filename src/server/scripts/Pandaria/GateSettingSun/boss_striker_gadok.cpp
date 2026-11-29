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
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <set>

enum GadokSpells
{
    SPELL_PREY_TIME                 = 106933,
    SPELL_IMPALING_STRIKE           = 107047,
    SPELL_STRAFING_RUN              = 107342,
    SPELL_STRAFING_RUN_DAMAGE       = 116298,
    SPELL_RIDE_VEHICLE              = 46598,

    // Krik'thik Disruptor
    SPELL_ACID_BOMB                 = 115110,

    // Flak Cannon
    SPELL_FIRE_FLAK_CANNON          = 116554,
    SPELL_FIRE_FLAK                 = 116553
};

enum GadokEvents
{
    EVENT_PREY_TIME                 = 1,
    EVENT_IMPALING_STRIKE,
    EVENT_STRAFE_RUN,

    // Krik'thik
    EVENT_CIRCLE_MOVE,
    EVENT_DISRUPTOR_BOMB
};

enum GadokMovePoints
{
    POINT_STRAFE_BEGIN              = 1,
    POINT_STRAFE_END,
    POINT_STRAFE_OUTSIDE,
    POINT_STRAFE_BEGIN_OUTSIDE,
    POINT_KRIKTHIK_CIRCLE
};

enum GadokMisc
{
    DATA_STRAFE_AXIS                = 1,
    STRAFE_AXIS_NONE                = 0,
    STRAFE_AXIS_NORTH_SOUTH         = 1,
    STRAFE_AXIS_WEST_EAST           = 2,

    STRAFE_NORTH_TO_SOUTH           = 0,
    STRAFE_SOUTH_TO_NORTH           = 1,
    STRAFE_WEST_TO_EAST             = 2,
    STRAFE_EAST_TO_WEST             = 3,

    ACTION_STRIKER_ATTACK           = 1,

    DISRUPTOR_COUNT                 = 5,
    STRIKER_COUNT                   = 10,
    STRIKERS_PER_STRAFE             = 2,
    FLAK_TARGETS                    = 5
};

struct StrafePath
{
    Position BeginOutside;
    Position Begin;
    Position End;
    Position Outside;
};

// One straight run across the courtyard, along one of its two axes
StrafePath const StrafePaths[4] =
{
    { { 1258.0f, 2304.644f, 438.0f }, { 1238.007f, 2304.644f, 435.0f }, { 1153.398f, 2304.578f, 435.0f }, { 1133.4f, 2304.578f, 438.0f } }, // North -> South
    { { 1133.4f, 2304.578f, 438.0f }, { 1153.398f, 2304.578f, 435.0f }, { 1238.007f, 2304.644f, 435.0f }, { 1258.0f, 2304.644f, 438.0f } }, // South -> North
    { { 1195.3f, 2366.941f, 438.0f }, { 1195.299f, 2348.941f, 435.0f }, { 1195.392f, 2263.441f, 435.0f }, { 1195.4f, 2243.441f, 438.0f } }, // West -> East
    { { 1195.4f, 2243.441f, 438.0f }, { 1195.392f, 2263.441f, 435.0f }, { 1195.299f, 2348.941f, 435.0f }, { 1195.3f, 2366.941f, 438.0f } }  // East -> West
};

// The Krik'thik fliers circle this point while Ga'dok is alive
Position const KrikthikCircleCenter = { 1195.0f, 2304.0f, 438.0f, 0.0f };
constexpr float KrikthikCircleRadius = 100.0f;

// 56589 - Striker Ga'dok
struct boss_striker_gadok : public BossAI
{
    boss_striker_gadok(Creature* creature) : BossAI(creature, BOSS_GADOK), _strafing(false), _secondRun(false), _strafesDone(0),
        _strafe(STRAFE_NORTH_TO_SOUTH) { }

    void Reset() override
    {
        _Reset();
        _strafing = false;
        _secondRun = false;
        _strafesDone = 0;
        _strafe = STRAFE_NORTH_TO_SOUTH;
        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveAurasDueToSpell(SPELL_STRAFING_RUN);
    }

    void JustAppeared() override
    {
        SummonKrikthik();
    }

    void JustReachedHome() override
    {
        BossAI::JustReachedHome();
        SummonKrikthik();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        ScheduleMainEvents(10s, 19s);
    }

    uint32 GetData(uint32 type) const override
    {
        if (type != DATA_STRAFE_AXIS || !_strafing)
            return STRAFE_AXIS_NONE;

        return _strafe <= STRAFE_SOUTH_TO_NORTH ? STRAFE_AXIS_NORTH_SOUTH : STRAFE_AXIS_WEST_EAST;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // Ga'dok cannot die in the middle of a strafing run
        if (_strafing)
        {
            if (damage >= me->GetHealth())
                damage = me->GetHealth() - 1;
            return;
        }

        if (_strafesDone >= 2 || damage >= me->GetHealth())
            return;

        if (me->HealthBelowPctDamaged(_strafesDone == 0 ? 70 : 30, damage))
        {
            ++_strafesDone;
            StartStrafing();
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || !_strafing)
            return;

        switch (id)
        {
            case POINT_STRAFE_BEGIN:
                // A short pause before the first run, the second one follows straight on
                events.ScheduleEvent(EVENT_STRAFE_RUN, _secondRun ? 100ms : 2s);
                break;
            case POINT_STRAFE_END:
                me->RemoveAurasDueToSpell(SPELL_STRAFING_RUN);
                if (_secondRun)
                    EndStrafing();
                else
                {
                    _secondRun = true;
                    me->GetMotionMaster()->MovePoint(POINT_STRAFE_OUTSIDE, StrafePaths[_strafe].Outside, false);
                }
                break;
            case POINT_STRAFE_OUTSIDE:
                _strafe = NextStrafe(_strafe);
                me->GetMotionMaster()->MovePoint(POINT_STRAFE_BEGIN_OUTSIDE, StrafePaths[_strafe].BeginOutside, false);
                break;
            case POINT_STRAFE_BEGIN_OUTSIDE:
                me->GetMotionMaster()->MovePoint(POINT_STRAFE_BEGIN, StrafePaths[_strafe].Begin, false);
                break;
            default:
                break;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_PREY_TIME:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true))
                    DoCast(target, SPELL_PREY_TIME);
                events.ScheduleEvent(EVENT_PREY_TIME, 10s);
                break;
            case EVENT_IMPALING_STRIKE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true))
                    DoCast(target, SPELL_IMPALING_STRIKE);
                events.ScheduleEvent(EVENT_IMPALING_STRIKE, 19s);
                break;
            case EVENT_STRAFE_RUN:
                DoCastSelf(SPELL_STRAFING_RUN, true);
                me->GetMotionMaster()->MovePoint(POINT_STRAFE_END, StrafePaths[_strafe].End, false, {}, me->GetSpeed(MOVE_FLIGHT) * 2.0f);
                break;
            default:
                break;
        }
    }

private:
    void ScheduleMainEvents(Milliseconds preyTime, Milliseconds impalingStrike)
    {
        events.ScheduleEvent(EVENT_PREY_TIME, preyTime);
        events.ScheduleEvent(EVENT_IMPALING_STRIKE, impalingStrike);
    }

    void SummonKrikthik()
    {
        if (!me->IsAlive())
            return;

        for (uint8 i = 0; i < DISRUPTOR_COUNT; ++i)
            SummonOnCircle(NPC_KRIKTHIK_DISRUPTOR);

        for (uint8 i = 0; i < STRIKER_COUNT; ++i)
            SummonOnCircle(NPC_KRIKTHIK_STRIKER);
    }

    Creature* SummonOnCircle(uint32 entry)
    {
        float angle = frand(0.0f, 2.0f * float(M_PI));
        float x = KrikthikCircleCenter.GetPositionX() + KrikthikCircleRadius * std::cos(angle);
        float y = KrikthikCircleCenter.GetPositionY() + KrikthikCircleRadius * std::sin(angle);
        return me->SummonCreature(entry, x, y, KrikthikCircleCenter.GetPositionZ(), 0.0f, TEMPSUMMON_DEAD_DESPAWN);
    }

    void StartStrafing()
    {
        _strafing = true;
        _secondRun = false;
        events.Reset();

        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();

        _strafe = urand(STRAFE_NORTH_TO_SOUTH, STRAFE_EAST_TO_WEST);
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(POINT_STRAFE_BEGIN, StrafePaths[_strafe].Begin, false);

        // Two strikers leave the circle and dive at the group
        for (uint8 i = 0; i < STRIKERS_PER_STRAFE; ++i)
            if (Creature* striker = SummonOnCircle(NPC_KRIKTHIK_STRIKER))
                if (striker->IsAIEnabled())
                    striker->AI()->DoAction(ACTION_STRIKER_ATTACK);
    }

    void EndStrafing()
    {
        _strafing = false;
        _secondRun = false;
        me->SetReactState(REACT_AGGRESSIVE);

        if (Unit* victim = me->GetVictim())
            me->GetMotionMaster()->MoveChase(victim);
        else if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat, 0, 0.0f, true))
            AttackStart(target);

        ScheduleMainEvents(5s, 9s);
    }

    // After a run Ga'dok turns ninety degrees for the second one
    static uint8 NextStrafe(uint8 strafe)
    {
        switch (strafe)
        {
            case STRAFE_NORTH_TO_SOUTH: return STRAFE_WEST_TO_EAST;
            case STRAFE_SOUTH_TO_NORTH: return STRAFE_EAST_TO_WEST;
            case STRAFE_WEST_TO_EAST:   return STRAFE_NORTH_TO_SOUTH;
            case STRAFE_EAST_TO_WEST:   return STRAFE_SOUTH_TO_NORTH;
            default:                    return STRAFE_NORTH_TO_SOUTH;
        }
    }

    bool _strafing;
    bool _secondRun;
    uint8 _strafesDone;
    uint8 _strafe;
};

// Base for the Krik'thik fliers that circle the courtyard
struct npc_gadok_krikthik : public ScriptedAI
{
    npc_gadok_krikthik(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _angle(0.0f), _circleZ(435.0f),
        _clockwise(false) { }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        _clockwise = urand(0, 1) == 1;
        _circleZ = _clockwise ? 435.0f : 440.0f;
        StartCircling();
    }

    void JustReachedHome() override
    {
        StartCircling();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_KRIKTHIK_CIRCLE)
            _events.ScheduleEvent(EVENT_CIRCLE_MOVE, 50ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_CIRCLE_MOVE)
                MoveToNextWaypoint();
            else
                ExecuteEvent(eventId);
        }

        UpdateVictim();
    }

protected:
    virtual void ExecuteEvent(uint32 /*eventId*/) { }

    void StartCircling()
    {
        _angle = KrikthikCircleCenter.GetAbsoluteAngle(me);
        _events.ScheduleEvent(EVENT_CIRCLE_MOVE, 50ms);
    }

    void MoveToNextWaypoint()
    {
        if (me->IsEngaged())
            return;

        _angle += _clockwise ? -float(M_PI) / 8.0f : float(M_PI) / 8.0f;
        float radius = KrikthikCircleRadius + me->GetCombatReach();
        float x = KrikthikCircleCenter.GetPositionX() + radius * std::cos(_angle);
        float y = KrikthikCircleCenter.GetPositionY() + radius * std::sin(_angle);
        me->GetMotionMaster()->MovePoint(POINT_KRIKTHIK_CIRCLE, x, y, _circleZ, false);
    }

    static Player* SelectRandomPlayer(Map* map)
    {
        std::vector<Player*> players;
        map->DoOnPlayers([&players](Player* player)
        {
            if (player->IsAlive() && !player->IsGameMaster())
                players.push_back(player);
        });

        return players.empty() ? nullptr : Trinity::Containers::SelectRandomContainerElement(players);
    }

    InstanceScript* _instance;
    EventMap _events;
    float _angle;
    float _circleZ;
    bool _clockwise;
};

// 59778 - Krik'thik Striker
struct npc_krikthik_striker : public npc_gadok_krikthik
{
    npc_krikthik_striker(Creature* creature) : npc_gadok_krikthik(creature) { }

    void DoAction(int32 action) override
    {
        if (action != ACTION_STRIKER_ATTACK)
            return;

        if (Player* target = SelectRandomPlayer(me->GetMap()))
            AttackStart(target);
    }
};

// 59794 - Krik'thik Disruptor: drops acid bombs on the group while Ga'dok fights
struct npc_krikthik_disruptor : public npc_gadok_krikthik
{
    npc_krikthik_disruptor(Creature* creature) : npc_gadok_krikthik(creature) { }

    void JustAppeared() override
    {
        npc_gadok_krikthik::JustAppeared();
        _events.ScheduleEvent(EVENT_DISRUPTOR_BOMB, 5s, 20s);
    }

protected:
    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_DISRUPTOR_BOMB)
            return;

        if (_instance && _instance->GetBossState(BOSS_GADOK) == IN_PROGRESS)
            if (Player* target = SelectRandomPlayer(me->GetMap()))
                DoCast(target, SPELL_ACID_BOMB, true); // triggered: the pillars must not block the bombs

        _events.ScheduleEvent(EVENT_DISRUPTOR_BOMB, 5s, 20s);
    }
};

// 60415 - Flak Cannon: once Ga'dok is dead, players can shoot down the Krik'thik Bombardiers
struct npc_flak_cannon : public ScriptedAI
{
    npc_flak_cannon(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_FIRE_FLAK_CANNON || !_instance || _instance->GetBossState(BOSS_GADOK) != DONE)
            return;

        std::set<ObjectGuid> shot;
        for (uint8 i = 0; i < FLAK_TARGETS; ++i)
        {
            ObjectGuid guid = _instance->GetGuidData(DATA_RANDOM_BOMBARDER);
            if (guid.IsEmpty() || !shot.insert(guid).second)
                continue;

            if (Creature* bombardier = ObjectAccessor::GetCreature(*me, guid))
            {
                if (!bombardier->IsAlive())
                    continue;

                DoCast(bombardier, SPELL_FIRE_FLAK, true);
                bombardier->GetMotionMaster()->MoveFall();
                bombardier->DespawnOrUnsummon(2s);
            }
        }
    }

private:
    InstanceScript* _instance;
};

// 107343 - Strafing Run (triggered every 100 ms by the Strafing Run aura)
// The stalkers under Ga'dok's flight line burst into flames
class spell_gadok_strafing : public SpellScript
{
    PrepareSpellScript(spell_gadok_strafing);

    void HandleBeforeCast()
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        uint32 axis = caster->AI()->GetData(DATA_STRAFE_AXIS);
        if (axis == STRAFE_AXIS_NONE)
            return;

        std::list<Creature*> stalkers;
        caster->GetCreatureListWithEntryInGrid(stalkers, axis == STRAFE_AXIS_NORTH_SOUTH ? NPC_STALKER_NORTH_SOUTH : NPC_STALKER_WEST_EAST, 10.0f);
        for (Creature* stalker : stalkers)
            if (!stalker->HasAura(SPELL_STRAFING_RUN_DAMAGE))
                stalker->CastSpell(stalker, SPELL_STRAFING_RUN_DAMAGE, true);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_gadok_strafing::HandleBeforeCast);
    }
};

// 106933 - Prey Time: Ga'dok carries his prey away while it lasts
class spell_gadok_prey_time : public AuraScript
{
    PrepareAuraScript(spell_gadok_prey_time);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RIDE_VEHICLE });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            GetTarget()->CastSpell(caster, SPELL_RIDE_VEHICLE, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            caster->RemoveAurasDueToSpell(SPELL_RIDE_VEHICLE, GetTarget()->GetGUID());
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_gadok_prey_time::OnApply, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_gadok_prey_time::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_striker_gadok()
{
    RegisterGateSettingSunCreatureAI(boss_striker_gadok);
    RegisterGateSettingSunCreatureAI(npc_krikthik_striker);
    RegisterGateSettingSunCreatureAI(npc_krikthik_disruptor);
    RegisterGateSettingSunCreatureAI(npc_flak_cannon);
    RegisterSpellScript(spell_gadok_strafing);
    RegisterSpellScript(spell_gadok_prey_time);
}
