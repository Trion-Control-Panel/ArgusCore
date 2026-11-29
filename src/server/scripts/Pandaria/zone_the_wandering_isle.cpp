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

#include "CellImpl.h"
#include "Containers.h"
#include "CrossPartitionGuard.h"
#include "CreatureAI.h"
#include "CreatureAIImpl.h" // for RAND()
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GridNotifiersImpl.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "ThreatManager.h"
#include "Vehicle.h"
#include <array>

// Runs `action` now, or at the map's serial barrier when `a` and `b` belong to different partitions
template <typename Action>
static void WanderingIsleDoWithPair(WorldObject* a, WorldObject* b, Action action)
{
    if (!Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair(a->GetMap(), a, b, false, action))
        action(a, b);
}

enum TraineeMisc
{
    SAY_FINISH_FIGHT                    = 0,

    SPELL_BLACKOUT_KICK                 = 109080,

    QUEST_29524_KILLCREDIT              = 54586,

    POINT_DESPAWN                       = 0,

    NPC_HUOJIN_TRAINEE_MALE             = 54586,
    NPC_HUOJIN_TRAINEE_FEMALE           = 65470,
    NPC_TUSHUI_TRAINEE_MALE             = 54587,
    NPC_TUSHUI_TRAINEE_FEMALE           = 65471,
};

Position const TraineeEndpoints[] = {
    { 1465.3872f, 3283.8604f, 137.69096f },
    { 1431.401f, 3264.001f, 136.02579f },
    { 1397.2067f, 3276.5618f, 133.84508f },
    { 1441.566f, 3232.8013f, 135.01802f },
    { 1403.632f, 3229.1094f, 132.14877f },
    { 1347.1927f, 3286.5842f, 131.94803f },
    { 1365.1865f, 3338.9502f, 128.57233f },
    { 1349.6024f, 3315.0574f, 130.97443f },
    { 1335.4618f, 3344.019f, 130.42047f },
    { 1360.1198f, 3378.02f, 127.34183f },
    { 1435.8524f, 3355.6423f, 173.77744f },
    { 1432.7031f, 3385.1572f, 184.4187f },
    { 1452.6094f, 3373.3315f, 187.0402f },
    { 1426.7778f, 3364.7517f, 184.39569f },
    { 1450.3646f, 3361.264f, 184.42484f },
};

Emote constexpr TraineeEmotes[5] =
{
    EMOTE_ONESHOT_MONKOFFENSE_ATTACKUNARMED,
    EMOTE_ONESHOT_MONKOFFENSE_SPECIALUNARMED,
    EMOTE_ONESHOT_MONKOFFENSE_PARRYUNARMED,
    EMOTE_ONESHOT_PALMSTRIKE,
    EMOTE_ONESHOT_MONKOFFENSE_ATTACKUNARMEDOFF,
};

// 54586 - Huojin Trainee
// 65470 - Huojin Trainee
// 54587 - Tushui Trainee
// 65471 - Tushui Trainee
struct npc_tushui_huojin_trainee : public ScriptedAI
{
    npc_tushui_huojin_trainee(Creature* creature) : ScriptedAI(creature), _defeated(false) { }

    Emote PlayRandomEmote() const
    {
        Emote emote = Trinity::Containers::SelectRandomContainerElement(TraineeEmotes);
        me->HandleEmoteCommand(emote);
        return emote;
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (me->HealthBelowPctDamaged(20, damage))
        {
            damage = 0;
            if (_defeated)
                return;

            _defeated = true;
            if (attacker)
            {
                if (Player* player = attacker->ToPlayer())
                    player->KilledMonsterCredit(QUEST_29524_KILLCREDIT);
            }

            me->SetEmoteState(EMOTE_ONESHOT_NONE);
            me->SetImmuneToPC(true);
            me->CombatStop();

            _scheduler.Schedule(1s, [this](TaskContext /*task*/)
            {
                Talk(SAY_FINISH_FIGHT);
            });

            _scheduler.Schedule(3s, [this](TaskContext /*task*/)
            {
                Position currentPosition;
                float currentDist = 1000.0f;
                for (Position const& pos : TraineeEndpoints)
                {
                    float dist = pos.GetExactDist(me);
                    if (dist >= currentDist)
                        continue;

                    currentPosition = pos;
                    currentDist = dist;
                }
                me->GetMotionMaster()->MovePoint(POINT_DESPAWN, currentPosition);
            });
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id != POINT_DESPAWN)
            return;

        me->DespawnOrUnsummon();
    }

    void JustEngagedWith(Unit* /*attacker*/) override
    {
        _scheduler.Schedule(4s, [this](TaskContext task)
        {
            if (me->GetVictim())
                DoCastVictim(SPELL_BLACKOUT_KICK);

            task.Repeat(8s);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (!UpdateVictim())
            return;
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (!_defeated)
            ScriptedAI::EnterEvadeMode(why);
    }

protected:
    TaskScheduler _scheduler;
    bool _defeated;
};

enum HuojinTraineeMisc
{
    ACTION_PARTNER_ENTERED_COMBAT = 1,
};

class HuojinTraineePartnerSearch
{
public:
    HuojinTraineePartnerSearch(Creature* partner) : _partner(partner), _minDist(10.0f) { }

    bool operator()(Creature const* target)
    {
        if (target->GetEntry() != NPC_HUOJIN_TRAINEE_MALE && target->GetEntry() != NPC_HUOJIN_TRAINEE_FEMALE)
            return false;
        if (target == _partner)
            return false;
        if (target->IsInCombat())
            return false;
        if (target->IsInEvadeMode())
            return false;
        if (target->isDead())
            return false;

        float dist = target->GetDistance(_partner);
        if (dist >= _minDist)
            return false;

        _minDist = dist;
        return true;
    }

private:
    Unit* _partner;
    float _minDist;
};

// 54586 - Huojin Trainee
// 65470 - Huojin Trainee
struct npc_huojin_trainee : public npc_tushui_huojin_trainee
{
    npc_huojin_trainee(Creature* creature) : npc_tushui_huojin_trainee(creature) { }

    void JustEngagedWith(Unit* attacker) override
    {
        _scheduler.CancelAll();
        npc_tushui_huojin_trainee::JustEngagedWith(attacker);

        Creature* partner = ObjectAccessor::GetCreature(*me, _partnerGuid);
        if (!partner)
            return;

        if (partner->AI())
            partner->AI()->DoAction(ACTION_PARTNER_ENTERED_COMBAT);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_PARTNER_ENTERED_COMBAT)
        {
            _scheduler.CancelAll();

            me->SetEmoteState(EMOTE_ONESHOT_NONE);
            _scheduler.Schedule(1s, [this](TaskContext /*task*/ )
            {
                me->HandleEmoteCommand(EMOTE_ONESHOT_BOW);
            });
        }
    }

    void BeginSparring(ObjectGuid guid)
    {
        _partnerGuid = guid;
        me->SetEmoteState(EMOTE_ONESHOT_NONE);
        me->HandleEmoteCommand(EMOTE_ONESHOT_BOW);

        _scheduler.Schedule(1s, [this](TaskContext /*task*/)
        {
            me->SetEmoteState(EMOTE_STATE_MONKOFFENSE_READYUNARMED);
        });

        _scheduler.Schedule(4s, [this](TaskContext task)
        {
            PlayRandomEmote();
            task.Repeat(4s);
        });
    }

    Creature* GetNewPartner() const
    {
        Creature* partner = nullptr;
        HuojinTraineePartnerSearch check(me);
        Trinity::CreatureLastSearcher<HuojinTraineePartnerSearch> searcher(me, partner, check);
        Cell::VisitGridObjects(me, searcher, 10.0f);
        return partner;
    }

    void BeginSparringDelayed(ObjectGuid partnerGuid)
    {
        _partnerGuid = partnerGuid;
        _scheduler.Schedule(1s, [this, partnerGuid](TaskContext /*task*/)
        {
            BeginSparring(partnerGuid);
        });
    }

    void InitiateSparring()
    {
        Creature* partner = GetNewPartner();

        if (!partner)
            return;

        BeginSparring(partner->GetGUID());
        if (Creature* partner = ObjectAccessor::GetCreature(*me, _partnerGuid))
        {
            if (npc_huojin_trainee* ai = CAST_AI(npc_huojin_trainee, partner->GetAI()))
                ai->BeginSparringDelayed(me->GetGUID());
        }
    }

    void JustReachedHome() override
    {
        InitiateSparring();
    }

    void JustAppeared() override
    {
        // partner is already assigned, sparring start is delayed
        if (!ObjectAccessor::GetCreature(*me, _partnerGuid))
            InitiateSparring();
    }
private:
    ObjectGuid _partnerGuid;
};

class TushuiTraineeSearch
{
public:
    TushuiTraineeSearch(Creature* leader, float maxDist) : _leader(leader), _maxDist(maxDist) { }

    bool operator()(Creature const* target) const
    {
        if (target->GetEntry() != NPC_TUSHUI_TRAINEE_MALE && target->GetEntry() != NPC_TUSHUI_TRAINEE_FEMALE)
            return false;
        if (target->IsInCombat())
            return false;
        if (target->IsInEvadeMode())
            return false;
        if (target->GetDistance(_leader) >= _maxDist)
            return false;
        if (target->isDead())
            return false;

        return true;
    }

private:
    Creature* _leader;
    float _maxDist;
};

void HandleEmoteNearbyTushuiTrainees(Creature* leader, Emote emote)
{
    std::list<Creature*> traineeList;
    TushuiTraineeSearch check(leader, 10.0f);
    Trinity::CreatureListSearcher<TushuiTraineeSearch> searcher(leader, traineeList, check);
    Cell::VisitGridObjects(leader, searcher, 10.0f);

    for (Creature* trainee : traineeList)
        trainee->HandleEmoteCommand(emote);
}

// 54587 - Tushui Trainee
// 65471 - Tushui Trainee
struct npc_tushui_leading_trainee : public npc_tushui_huojin_trainee
{
    npc_tushui_leading_trainee(Creature* creature) : npc_tushui_huojin_trainee(creature) { }

    void ScheduleEmoteExecution()
    {
        _scheduler.Schedule(1s, [this](TaskContext task)
        {
            Emote emote = PlayRandomEmote();
            HandleEmoteNearbyTushuiTrainees(me, emote);
            task.Repeat(6s);
        });
    }

    void JustReachedHome() override
    {
        ScheduleEmoteExecution();
    }

    void JustAppeared() override
    {
        ScheduleEmoteExecution();
    }

    void JustEngagedWith(Unit* attacker) override
    {
        _scheduler.CancelAll();
        npc_tushui_huojin_trainee::JustEngagedWith(attacker);
    }
};

// 61411 - Instructor Zhi
struct npc_instructor_zhi : public ScriptedAI
{
    npc_instructor_zhi(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        _scheduler.Schedule(6s, [this](TaskContext task)
        {
            Emote emote = Trinity::Containers::SelectRandomContainerElement(TraineeEmotes);
            me->HandleEmoteCommand(emote);

            task.Schedule(1s, [this, emote](TaskContext /*task*/)
            {
                HandleEmoteNearbyTushuiTrainees(me, emote);
            });
            task.Repeat(6s);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 210986 - Edict of Temperance
struct go_edict_of_temperance : public GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool OnGossipHello(Player* /*player*/) override
    {
        me->DespawnOrUnsummon(1ms);
        return false;
    }
};

enum JaominRoMisc
{
    // Spells
    SPELL_CSA_AREATRIGGER_DUMMY      = 88811,
    SPELL_HAWK_DIVING_TO_EARTH       = 108955,
    SPELL_HAWK_DIVING_TO_EARTH_DMG   = 108935,
    SPELL_BABY_ELEPHANT_TAKES_A_BATH = 108938,
    SPELL_FORCE_SUMMONER_TO_RIDE     = 108583,
    SPELL_EJECT_ALL_PASSENGERS       = 50630,
    SPELL_DIZZY                      = 108959,
    SPELL_RIDE_DRAKE                 = 108582,
    SPELL_SERVERSIDE_KILL_CREDIT     = 109837,
    SPELL_FULL_HEALTH                = 17683,

    // Texts
    SAY_INTRO                        = 0,
    SAY_DEFEATED                     = 1,

    // Movement
    POINT_RANDOM_DEST                = 0,

    // Events
    EVENT_RANDOM_SPELL               = 1,
    EVENT_MOVE,
    EVENT_HEAL,
    EVENT_MOVE_HOME
};

// 54611 - Jaomin Ro
struct npc_jaomin_ro : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_RANDOM_SPELL, 4s, 6s);
    }

    void JustReachedHome() override
    {
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE_2);
        me->InitializeReactState();
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_CSA_AREATRIGGER_DUMMY && target->GetTypeId() == TYPEID_PLAYER && !me->IsInCombat())
        {
            Talk(SAY_INTRO, target);
            me->SetOrientation(1.67690026f);
            me->SetStandState(UNIT_STAND_STATE_STAND);
            me->SetEmoteState(EMOTE_STATE_READY_UNARMED);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING) || me->HasUnitState(UNIT_STATE_STUNNED) || me->HasAura(SPELL_RIDE_DRAKE))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_RANDOM_SPELL:
            {
                uint32 spellId = RAND(SPELL_BABY_ELEPHANT_TAKES_A_BATH, SPELL_HAWK_DIVING_TO_EARTH);
                DoCast(spellId);
                _events.ScheduleEvent(EVENT_RANDOM_SPELL, 4s, 6s);
                break;
            }
            case EVENT_HEAL:
            {
                DoCastSelf(SPELL_FULL_HEALTH);
                me->SetUninteractible(false);
                break;
            }
            case EVENT_MOVE_HOME:
            {
                EnterEvadeMode();
                break;
            }
            default:
                break;
        }
    }

    void OnHealthDepleted(Unit* attacker, bool /*isKill*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->RemoveAllAuras();
        me->InterruptNonMeleeSpells(true);
        _events.Reset();
        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE_2);
        me->SetEmoteState(EMOTE_ONESHOT_NONE);
        DoCast(SPELL_SERVERSIDE_KILL_CREDIT);
        Talk(SAY_DEFEATED, attacker);

        _events.ScheduleEvent(EVENT_HEAL, 5s);
        _events.ScheduleEvent(EVENT_MOVE_HOME, 6s);
    }

private:
    EventMap _events;
};

// 57750 - Jaomin Ro (Hawk)
struct npc_jaomin_ro_hawk : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetSpeedRate(MOVE_RUN, 2.5f);
    }

    void IsSummonedBy(WorldObject* summonerWO) override
    {
        Unit* summoner = summonerWO->ToUnit();
        if (!summoner)
            return;
        Unit* victim = summoner->GetVictim();
        if (!victim)
            return;

        DoCast(SPELL_FORCE_SUMMONER_TO_RIDE);
        _scheduler.Schedule(1s, [this, orientation = me->GetAbsoluteAngle(victim) - me->GetOrientation()](TaskContext /*context*/)
        {
            me->GetMotionMaster()->MovePoint(POINT_RANDOM_DEST, me->GetFirstCollisionPosition(40.0f, orientation));
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_HAWK_DIVING_TO_EARTH_DMG && target->GetTypeId() == TYPEID_PLAYER)
        {
            DoCast(SPELL_EJECT_ALL_PASSENGERS);
            me->DespawnOrUnsummon();
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_RANDOM_DEST:
            {
                DoCast(SPELL_EJECT_ALL_PASSENGERS);
                me->DespawnOrUnsummon();
                break;
            }
            default:
                break;
        }
    }

private:
    TaskScheduler _scheduler;
};

// 108583 - Force Summoner to Ride Vehicle
class spell_force_summoner_to_ride_vehicle : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        GetHitUnit()->CastSpell(GetCaster(), GetEffectValue(), TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_force_summoner_to_ride_vehicle::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 108582 - Ride Drake
class spell_ride_drake : public AuraScript
{
    void OnRemoveVehicle(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_DIZZY, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_ride_drake::OnRemoveVehicle, EFFECT_0, SPELL_AURA_CONTROL_VEHICLE, AURA_EFFECT_HANDLE_REAL);
    }
};

// Quest 29419 - The Missing Driver
enum TheMissingDriverMisc
{
    // Spells
    SPELL_SERVERSIDE_DRIVER_CREDIT  = 106231,
    SPELL_FORCE_SUMMON_CART_DRIVER  = 106206,
    SPELL_SUMMON_CART_DRIVER        = 106205,

    // Texts
    SAY_MIN_DIMWIND_TEXT_0          = 0,
    SAY_MIN_DIMWIND_TEXT_1          = 1,
    SAY_MIN_DIMWIND_TEXT_2          = 2,
    SAY_MIN_DIMWIND_TEXT_3          = 3,

    SAY_AMBERLEAF_SCAMP_0           = 0,
    SAY_AMBERLEAF_SCAMP_1           = 1,

    // Waypoint
    PATH_MOVE_RUN                   = 5650300,
    PATH_MOVE_WALK                  = 5650301,

    WAYPOINT_TALK_0                 = 0,
    WAYPOINT_TALK_1                 = 3,
    WAYPOINT_MOVE_WALK              = 11,

    WAYPOINT_DESPAWN                = 3,

    POINT_MOVE_RANDOM               = 0,

    // Quests
    QUEST_THE_MISSING_DRIVER        = 29419
};

constexpr Position amberleafPos[5] =
{
    { 1410.2014f, 3598.6494f, 89.59319f },
    { 1456.201f,  3568.265f,  88.39075f },
    { 1383.158f,  3595.447f,  90.3155f  },
    { 1367.333f,  3594.927f,  88.89806f },
    { 1350.278f,  3588.938f,  89.17908f }
};

// 6958 - Areatrigger
class at_min_dimwind_captured : public AreaTriggerScript
{
    public:
        at_min_dimwind_captured() : AreaTriggerScript("at_min_dimwind_captured") { }

        bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
        {
            if (!player->isDead() && player->GetQuestStatus(QUEST_THE_MISSING_DRIVER) == QUEST_STATUS_INCOMPLETE)
            {
                Creature* minDimwind = player->FindNearestCreatureWithOptions(20.0f, { .StringId = "npc_min_dimwind" });

                if (!minDimwind)
                    return false;

                minDimwind->CastSpell(player, SPELL_FORCE_SUMMON_CART_DRIVER, TRIGGERED_FULL_MASK);
                player->CastSpell(player, SPELL_SERVERSIDE_DRIVER_CREDIT, TRIGGERED_FULL_MASK);
                PhasingHandler::OnConditionChange(player); // phase 630 is added when kill credit but immediately is removed to be added again when Min Dimwind reaches final waypoint
            }

            return false;
        }
};

// 56503 - Min Dimwind (Summon)
struct npc_min_dimwind_summon : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (!summoner->IsPlayer())
            return;

        Creature* amberleafScamp1 = me->FindNearestCreatureWithOptions(20.0f, { .StringId = "npc_amberleaf_scamp_1" });
        Creature* amberleafScamp2 = me->FindNearestCreatureWithOptions(20.0f, { .StringId = "npc_amberleaf_scamp_2" });
        Creature* amberleafScamp3 = me->FindNearestCreatureWithOptions(20.0f, { .StringId = "npc_amberleaf_scamp_3" });
        Creature* amberleafScamp5 = me->FindNearestCreatureWithOptions(20.0f, { .StringId = "npc_amberleaf_scamp_5" });

        if (!amberleafScamp1 || !amberleafScamp2 || !amberleafScamp3 || !amberleafScamp5)
            return;

        amberleafScamp1->AI()->Talk(SAY_AMBERLEAF_SCAMP_0);
        amberleafScamp1->GetMotionMaster()->MovePoint(0, amberleafPos[0]);

        amberleafScamp2->GetMotionMaster()->MovePoint(0, amberleafPos[1]);

        amberleafScamp3->GetMotionMaster()->MovePoint(0, amberleafPos[2]);

        amberleafScamp5->GetMotionMaster()->MovePoint(0, amberleafPos[4]);

        _scheduler.Schedule(2s, [this](TaskContext /*task*/)
        {
            Creature* amberleafScamp4 = me->FindNearestCreatureWithOptions(20.0f, { .StringId = "npc_amberleaf_scamp_4" });

            if (!amberleafScamp4)
                return;

            amberleafScamp4->AI()->Talk(SAY_AMBERLEAF_SCAMP_1);
            amberleafScamp4->GetMotionMaster()->MovePoint(0, amberleafPos[3]);
        });

        _scheduler.Schedule(5s, [this](TaskContext task)
        {
            Unit* summoner = me->ToTempSummon()->GetSummonerUnit();

            if (!summoner)
                return;

            me->SetFacingToObject(summoner);
            Talk(SAY_MIN_DIMWIND_TEXT_0, summoner);

            task.Schedule(4s, [this](TaskContext task)
            {
                Talk(SAY_MIN_DIMWIND_TEXT_1);

                task.Schedule(4s, [this](TaskContext /*task*/)
                {
                    me->GetMotionMaster()->MovePath(PATH_MOVE_RUN, false);
                });
            });
        });
    }

    void WaypointReached(uint32 waypointId, uint32 pathId) override
    {
        if (pathId == PATH_MOVE_RUN)
        {
            switch (waypointId)
            {
                case WAYPOINT_TALK_0:
                case WAYPOINT_TALK_1:
                {
                    Talk(SAY_MIN_DIMWIND_TEXT_2);
                    break;
                }
                case WAYPOINT_MOVE_WALK:
                {
                    Talk(SAY_MIN_DIMWIND_TEXT_3);
                    me->GetMotionMaster()->MovePath(PATH_MOVE_WALK, false);
                    break;
                }
            }
        }
        else if (pathId == PATH_MOVE_WALK)
        {
            if (waypointId == WAYPOINT_DESPAWN)
            {
                me->SetFacingTo(0.575958f);
                me->DespawnOrUnsummon(2s);

                _scheduler.Schedule(1s, [this](TaskContext /*task*/)
                {
                    if (me->IsSummon())
                    {
                        Unit* summoner = me->ToTempSummon()->GetSummonerUnit();

                        if (!summoner)
                            return;

                        summoner->RemoveAurasDueToSpell(SPELL_SUMMON_CART_DRIVER);
                        PhasingHandler::OnConditionChange(summoner);
                    }
                });
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 54130 - Amberleaf Scamp
struct npc_amberleaf_scamp : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_MOVE_RANDOM && !me->IsInCombat())
        {
            me->GetMotionMaster()->MoveRandom(10.0f);

            _scheduler.Schedule(10s, [this](TaskContext /*task*/)
            {
                if (!me->IsInCombat())
                    me->GetMotionMaster()->MoveTargetedHome();
            });
        }
    }

    void JustReachedHome() override
    {
        me->GetMotionMaster()->InitializeDefault();
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// Quest 29414 - The Way of the Tushui
enum AysaCloudsingerMisc
{
    // Texts
    SAY_GO_CAVE              = 0,

    // Waypoints
    POINT_JUMP               = 1,
    PATH_CAVE_OF_MEDITATION  = 5965200
};

constexpr Position aysaJumpPos[3] =
{
    { 1196.72f,   3492.85f,   90.9836f  },
    { 1192.29f,   3478.69f,   108.788f  },
    { 1197.99f,   3460.63f,   103.04f   }
};

// 59652 - Aysa Cloudsinger (summon)
struct npc_aysa_cloudsinger_summon : public ScriptedAI
{
    npc_aysa_cloudsinger_summon(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (!summoner->IsPlayer())
            return;

        Talk(SAY_GO_CAVE, summoner);

        _scheduler.Schedule(3s, [this](TaskContext task)
        {
            me->GetMotionMaster()->MoveJumpWithGravity(aysaJumpPos[0], 12.0f, 17.4735f);

            task.Schedule(1700ms, [this](TaskContext task)
            {
                me->GetMotionMaster()->MoveJumpWithGravity(aysaJumpPos[1], 12.0f, 10.7163f);

                task.Schedule(2s, [this](TaskContext /*task*/)
                {
                    me->GetMotionMaster()->MoveJumpWithGravity(aysaJumpPos[2], 12.0f, 14.6923f, POINT_JUMP);
                });
            });
        });
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        if (pointId == POINT_JUMP)
            me->GetMotionMaster()->MovePath(PATH_CAVE_OF_MEDITATION, false);
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_CAVE_OF_MEDITATION)
            me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

enum CaveOfMeditationMisc
{
    // Quest
    QUEST_THE_WAY_OF_THE_TUSHUI     = 29414,

    // Spells
    SPELL_MEDITATION_TIMER_BAR      = 116421,
    SPELL_CAVE_OF_SCROLLS_CREDIT    = 102447,
    SPELL_AYSA_CAVE_OF_SCROLLS_COMP = 128598,
    SPELL_SUMMON_MASTER_LI_FEI      = 102445,
    SPELL_SUMMON_AMBERLEAF_TROUBLEMAKER = 114710,

    // Actions
    ACTION_START_MEDITATION  = 1,
    ACTION_FINISH_MEDITATION = 2,
    ACTION_FINISH_EVENT      = 3,

    // Events
    EVENT_SUMMON_AMBERLEAF = 1,

    // Texts
    SAY_AYSA_HELP                   = 0,
    SAY_AYSA_FINISH_MEDITATION      = 1
};

// 59642 - Aysa Cloudsinger (Cave of Meditation)
struct npc_aysa_cloudsinger_cave_of_meditation : public ScriptedAI
{
    npc_aysa_cloudsinger_cave_of_meditation(Creature* creature) : ScriptedAI(creature), _finishEvent(false) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_MEDITATION:
            {
                _finishEvent = false;
                events.ScheduleEvent(EVENT_SUMMON_AMBERLEAF, 1s);
                break;
            }
            case ACTION_FINISH_MEDITATION:
            {
                events.CancelEvent(EVENT_SUMMON_AMBERLEAF);
                break;
            }
            case ACTION_FINISH_EVENT:
            {
                if (_finishEvent)
                    return;

                Creature* aysa = me->FindNearestCreatureWithOptions(40.0f, { .StringId = "npc_aysa_after_quest_29414", .IgnorePhases = true });

                if (!aysa)
                    return;

                aysa->AI()->Talk(SAY_AYSA_FINISH_MEDITATION);
                _finishEvent = true;
                break;
            }
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SUMMON_AMBERLEAF:
                {
                    DoCastSelf(SPELL_SUMMON_AMBERLEAF_TROUBLEMAKER);
                    events.Repeat(11s);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap events;
    bool _finishEvent;
};

enum MasterLiFeiMisc
{
    // Waypoint
    PATH_MASTER_LI = 5485600,

    // Texts
    SAY_TEXT_0 = 0,
    SAY_TEXT_1 = 1,
    SAY_TEXT_2 = 2,
    SAY_TEXT_3 = 3,
    SAY_TEXT_4 = 4,
    SAY_TEXT_5 = 5,
    SAY_TEXT_6 = 6,
    SAY_TEXT_7 = 7,

    // Spells
    SPELL_UPDATE_PHASE_SHIFT_DEMON_CREATOR = 84034
};

// 54856 - Master Li Fei (Summon)
struct npc_master_li_fei_summon : public ScriptedAI
{
    npc_master_li_fei_summon(Creature* creature) : ScriptedAI(creature) { }

    void FaceToPlayer()
    {
        if (me->IsSummon())
        {
            Unit* summoner = me->ToTempSummon()->GetSummonerUnit();

            if (!summoner)
                return;

            me->SetFacingToObject(summoner);
        }
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (!summoner->IsPlayer())
            return;

        me->GetMotionMaster()->MovePath(PATH_MASTER_LI, false);

        Seconds delay = 23s;

        _scheduler.Schedule(delay, [this](TaskContext)
        {
            FaceToPlayer();
        });

        delay += 2s;

        _scheduler.Schedule(delay, [this](TaskContext)
        {
            Talk(SAY_TEXT_0);
        });

        delay += 10s;

        _scheduler.Schedule(delay, [this](TaskContext)
        {
            Talk(SAY_TEXT_1);
        });

        delay += 12s;

        _scheduler.Schedule(delay, [this](TaskContext)
        {
            Talk(SAY_TEXT_2);
        });

        delay += 11s;

        _scheduler.Schedule(delay, [this](TaskContext)
        {
            FaceToPlayer();
            Talk(SAY_TEXT_3);
        });

        delay += 11s;

        _scheduler.Schedule(delay, [this](TaskContext)
        {
            Talk(SAY_TEXT_4);
        });

        delay += 9s;

        _scheduler.Schedule(delay, [this](TaskContext)
        {
            FaceToPlayer();
        });

        delay += 2s;

        _scheduler.Schedule(delay, [this](TaskContext)
        {
            Talk(SAY_TEXT_5);
        });

        delay += 6s;

        _scheduler.Schedule(delay, [this](TaskContext)
        {
            Creature* aysa = me->FindNearestCreatureWithOptions(40.0f, { .StringId = "npc_aysa_quest_29414" });

            if (!aysa)
                return;

            aysa->AI()->DoAction(ACTION_FINISH_MEDITATION);
            DoCastSelf(SPELL_UPDATE_PHASE_SHIFT_DEMON_CREATOR);
            Talk(SAY_TEXT_6);
            me->DespawnOrUnsummon(200ms);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 7756 - Areatrigger
class at_cave_of_meditation : public AreaTriggerScript
{
public:
    at_cave_of_meditation() : AreaTriggerScript("at_cave_of_meditation") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (player->IsAlive() && player->GetQuestStatus(QUEST_THE_WAY_OF_THE_TUSHUI) == QUEST_STATUS_INCOMPLETE)
        {
            if (!player->HasAura(SPELL_MEDITATION_TIMER_BAR))
                player->CastSpell(player, SPELL_MEDITATION_TIMER_BAR, TRIGGERED_FULL_MASK);

            return true;
        }
        return false;
    }

    bool OnExit(Player* player, AreaTriggerEntry const* /*trigger*/) override
    {
        player->RemoveAura(SPELL_MEDITATION_TIMER_BAR);
        return true;
    }
};

// 7645 - Areatrigger
class at_inside_of_cave_of_meditation : public AreaTriggerScript
{
public:
    at_inside_of_cave_of_meditation() : AreaTriggerScript("at_inside_of_cave_of_meditation") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (player->IsAlive() && player->GetQuestStatus(QUEST_THE_WAY_OF_THE_TUSHUI) == QUEST_STATUS_INCOMPLETE)
        {
            if (!player->HasAura(SPELL_SUMMON_MASTER_LI_FEI))
            {
                Creature* aysa = player->FindNearestCreatureWithOptions(40.0f, { .StringId = "npc_aysa_quest_29414" });

                if (!aysa)
                    return false;

                aysa->AI()->Talk(SAY_AYSA_HELP, player);
                aysa->AI()->DoAction(ACTION_START_MEDITATION);
                player->CastSpell(player, SPELL_SUMMON_MASTER_LI_FEI, TRIGGERED_FULL_MASK);
            }

            return true;
        }
        return false;
    }

    bool OnExit(Player* player, AreaTriggerEntry const* /*trigger*/) override
    {
        if (player->IsAlive() && player->GetQuestStatus(QUEST_THE_WAY_OF_THE_TUSHUI) == QUEST_STATUS_COMPLETE)
        {
            if (Creature* aysa = player->FindNearestCreatureWithOptions(40.0f, { .StringId = "npc_aysa_quest_29414", .IgnorePhases = true }))
                aysa->AI()->DoAction(ACTION_FINISH_EVENT);
        }

        return true;
    }
};

// 116421 - Meditation Timer Bar
class spell_meditation_timer_bar : public AuraScript
{
    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* target = GetTarget())
        {
            target->ModifyPower(POWER_ALTERNATE_POWER, 1);

            if (target->GetPowerPct(POWER_ALTERNATE_POWER) == 100)
            {
                target->CastSpell(GetTarget(), SPELL_CAVE_OF_SCROLLS_CREDIT, TRIGGERED_FULL_MASK);
                target->CastSpell(GetTarget(), SPELL_AYSA_CAVE_OF_SCROLLS_COMP, TRIGGERED_FULL_MASK);
                Remove();
            }
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_meditation_timer_bar::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

enum FlameSpoutSpell
{
    SPELL_FLAME_SPOUT_VISUAL = 114686
};

// 114684 - Flame Spout
class spell_flame_spout : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FLAME_SPOUT_VISUAL });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_FLAME_SPOUT_VISUAL);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_flame_spout::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 29414 - The Way of the Tushui: abandoning the quest drops the meditation bar and the quest phases
class quest_the_way_of_the_tushui : public QuestScript
{
public:
    quest_the_way_of_the_tushui() : QuestScript("quest_the_way_of_the_tushui") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus != QUEST_STATUS_NONE)
            return;

        player->RemoveAurasDueToSpell(SPELL_MEDITATION_TIMER_BAR);
        PhasingHandler::OnConditionChange(player);
    }
};

// 29421 - Only the Worthy Shall Pass: abandoning the quest leaves the Li Fei fight phase
class quest_only_the_worthy_shall_pass : public QuestScript
{
public:
    quest_only_the_worthy_shall_pass() : QuestScript("quest_only_the_worthy_shall_pass") { }

    static constexpr uint32 SPELL_CANCEL_FIRE_CRASH_PHASE = 108153;

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus != QUEST_STATUS_NONE)
            return;

        player->CastSpell(player, SPELL_CANCEL_FIRE_CRASH_PHASE, true);
        PhasingHandler::OnConditionChange(player);
    }
};

// 29423 - The Passion of Shen-zin Su: abandoning the quest dismisses the spirit of fire Huo
class quest_the_passion_of_shen_zin_su : public QuestScript
{
public:
    quest_the_passion_of_shen_zin_su() : QuestScript("quest_the_passion_of_shen_zin_su") { }

    static constexpr uint32 SPELL_DESPAWN_FIRE_SPIRIT = 109178;
    static constexpr uint32 SPELL_SUMMON_FIRE_SPIRIT = 128700;
    static constexpr uint32 SPELL_SUMMON_FIRE_SPIRIT_AFTER_RELOG = 102632;

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus != QUEST_STATUS_NONE)
            return;

        player->CastSpell(player, SPELL_DESPAWN_FIRE_SPIRIT, true);
        player->RemoveAurasDueToSpell(SPELL_SUMMON_FIRE_SPIRIT);
        player->RemoveAurasDueToSpell(SPELL_SUMMON_FIRE_SPIRIT_AFTER_RELOG);
        PhasingHandler::OnConditionChange(player);
    }
};

// The Singing Pools: every pool curses whoever wades into it
enum SingingPoolsMisc
{
    SPELL_CURSE_OF_THE_FROG             = 102938,
    SPELL_CURSE_OF_THE_SKUNK            = 102939,
    SPELL_CURSE_OF_THE_TURTLE           = 102940,
    SPELL_CURSE_OF_THE_CRANE            = 102941,
    SPELL_CURSE_OF_THE_CROCODILE        = 102942,
    SPELL_RIDE_VEHICLE_POLE             = 102717,
    SPELL_TRAINING_BELL_RIDE_VEHICLE    = 107049,
    SPELL_TRAINING_BELL_FORCECAST_RIDE  = 107050,
    SPELL_TRAINING_BELL_EXCLUSION_AURA  = 133381,

    AT_POOL_FROG_1                      = 6986,
    AT_POOL_FROG_2                      = 6987,
    AT_POOL_SKUNK_1                     = 6988,
    AT_POOL_SKUNK_2                     = 6989,
    AT_POOL_CROCODILE                   = 6990,
    AT_POOL_CRANE_1                     = 6991,
    AT_POOL_CRANE_2                     = 6992,
    AT_POOL_TURTLE_1                    = 7011,
    AT_POOL_TURTLE_2                    = 7012
};

struct SingingPool
{
    uint32 FirstTrigger;
    uint32 SecondTrigger;
    uint32 CurseSpell;
};

SingingPool const SingingPools[] =
{
    { AT_POOL_FROG_1,    AT_POOL_FROG_2,    SPELL_CURSE_OF_THE_FROG },
    { AT_POOL_SKUNK_1,   AT_POOL_SKUNK_2,   SPELL_CURSE_OF_THE_SKUNK },
    { AT_POOL_CROCODILE, AT_POOL_CROCODILE, SPELL_CURSE_OF_THE_CROCODILE },
    { AT_POOL_CRANE_1,   AT_POOL_CRANE_2,   SPELL_CURSE_OF_THE_CRANE },
    { AT_POOL_TURTLE_1,  AT_POOL_TURTLE_2,  SPELL_CURSE_OF_THE_TURTLE }
};

// 6986, 6987, 6988, 6989, 6990, 6991, 6992, 7011, 7012 - Areatrigger
class at_singing_pools_transform : public AreaTriggerScript
{
public:
    at_singing_pools_transform() : AreaTriggerScript("at_singing_pools_transform") { }

    static SingingPool const* FindPool(uint32 triggerId)
    {
        for (SingingPool const& pool : SingingPools)
            if (pool.FirstTrigger == triggerId || pool.SecondTrigger == triggerId)
                return &pool;
        return nullptr;
    }

    bool OnTrigger(Player* player, AreaTriggerEntry const* areaTrigger) override
    {
        if (!player->IsAlive() || player->HasAura(SPELL_RIDE_VEHICLE_POLE))
            return false;

        SingingPool const* pool = FindPool(areaTrigger->ID);
        if (!pool)
            return false;

        if (!player->HasAura(pool->CurseSpell))
            player->CastSpell(player, pool->CurseSpell, TRIGGERED_FULL_MASK);

        // falling off the poles into the frog pool ends the pole exclusion
        if (pool->CurseSpell == SPELL_CURSE_OF_THE_FROG)
            player->RemoveAurasDueToSpell(SPELL_TRAINING_BELL_EXCLUSION_AURA);
        return true;
    }

    bool OnExit(Player* player, AreaTriggerEntry const* areaTrigger) override
    {
        SingingPool const* pool = FindPool(areaTrigger->ID);
        if (!pool)
            return false;

        // two overlapping boxes form one pool: only lift the curse when the player left both
        uint32 otherTrigger = pool->FirstTrigger == areaTrigger->ID ? pool->SecondTrigger : pool->FirstTrigger;
        if (otherTrigger != areaTrigger->ID)
            if (AreaTriggerEntry const* other = sAreaTriggerStore.LookupEntry(otherTrigger))
                if (player->IsInAreaTrigger(other))
                    return true;

        player->RemoveAurasDueToSpell(pool->CurseSpell);
        return true;
    }
};

// 8628 - Areatrigger (Training Bell pole)
class at_singing_pools_training_bell : public AreaTriggerScript
{
public:
    at_singing_pools_training_bell() : AreaTriggerScript("at_singing_pools_training_bell") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (!player->IsAlive())
            return false;

        player->CastSpell(player, SPELL_TRAINING_BELL_EXCLUSION_AURA, TRIGGERED_FULL_MASK);
        return true;
    }

    bool OnExit(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        player->RemoveAurasDueToSpell(SPELL_TRAINING_BELL_EXCLUSION_AURA);
        return true;
    }
};

enum BalancePoleMisc
{
    NPC_BALANCE_POLE_1              = 54993,
    NPC_BALANCE_POLE_2              = 57431,
    NPC_TRAINING_BELL_BALANCE_POLE  = 55083,
    NPC_CURSED_POOL_CONTROLLER      = 55123,

    SPELL_MONK_RIDE_POLE            = 103030,
    SPELL_FORCECAST_RIDE_POLE       = 103031,
    SPELL_THROW_ROCK                = 109308,

    EVENT_POLE_CURSE_PASSENGER      = 1,

    EVENT_MONK_THROW_ROCK           = 1,
    EVENT_MONK_SWITCH_POLE          = 2,
    EVENT_MONK_LEAVE                = 3,

    POINT_MONK_LEAVE                = 1
};

// 54993, 57431 - Balance Pole
// 55083 - Balance Pole (Training Bell)
struct npc_balance_pole : public ScriptedAI
{
    npc_balance_pole(Creature* creature) : ScriptedAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger->IsPlayer())
            return;

        if (apply)
        {
            if (me->GetEntry() == NPC_TRAINING_BELL_BALANCE_POLE)
                DoCast(passenger, SPELL_TRAINING_BELL_FORCECAST_RIDE, true);
            return;
        }

        _passengerGUID = passenger->GetGUID();
        _events.ScheduleEvent(EVENT_POLE_CURSE_PASSENGER, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_POLE_CURSE_PASSENGER)
                continue;

            // the frog curse only applies when the passenger dropped into the frog pool below the poles
            Player* passenger = ObjectAccessor::GetPlayer(*me, _passengerGUID);
            if (!passenger || passenger->GetPositionZ() <= 116.0f)
                continue;

            WanderingIsleDoWithPair(me, passenger, [](WorldObject* /*pole*/, WorldObject* target)
            {
                Player* player = target->ToPlayer();
                if (player->HasAura(SPELL_TRAINING_BELL_RIDE_VEHICLE) || player->HasAura(SPELL_RIDE_VEHICLE_POLE))
                    return;

                player->CastSpell(player, SPELL_CURSE_OF_THE_FROG, TRIGGERED_FULL_MASK);
                player->RemoveAurasDueToSpell(SPELL_TRAINING_BELL_EXCLUSION_AURA);
            });
        }
    }

private:
    EventMap _events;
    ObjectGuid _passengerGUID;
};

// 55019, 65468 - Tushui Monk (on a balance pole)
struct npc_tushui_monk_on_pole : public ScriptedAI
{
    npc_tushui_monk_on_pole(Creature* creature) : ScriptedAI(creature), _defeated(false) { }

    void Reset() override
    {
        _events.Reset();
        _defeated = false;
        me->RestoreFaction();
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_DEFENSIVE);
        _events.ScheduleEvent(EVENT_MONK_SWITCH_POLE, 1s);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_FORCECAST_RIDE_POLE)
            if (Unit* pole = caster->ToUnit())
                DoCast(pole, SPELL_MONK_RIDE_POLE, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.CancelEvent(EVENT_MONK_SWITCH_POLE);
        _events.ScheduleEvent(EVENT_MONK_THROW_ROCK, 1s);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage < me->GetHealth())
            return;

        damage = me->GetHealth() - 1;
        if (_defeated)
            return;

        _defeated = true;
        _events.Reset();
        me->RemoveAllAuras();
        me->SetFaction(FACTION_FRIENDLY);
        me->SetImmuneToPC(true);
        me->CombatStop(true);
        me->ExitVehicle();

        if (Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr)
            WanderingIsleDoWithPair(me, player, [](WorldObject* /*monk*/, WorldObject* target)
            {
                target->ToPlayer()->KilledMonsterCredit(NPC_MONK_ON_POLE);
            });

        _events.ScheduleEvent(EVENT_MONK_LEAVE, 1s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_MONK_LEAVE)
            me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MONK_THROW_ROCK:
                    if (Unit* victim = me->GetVictim())
                        if (!me->IsWithinMeleeRange(victim))
                            DoCast(victim, SPELL_THROW_ROCK);
                    _events.Repeat(2500ms);
                    break;
                case EVENT_MONK_SWITCH_POLE:
                    if (!me->IsInCombat())
                        SwitchPole();
                    _events.Repeat(15s, 30s);
                    break;
                case EVENT_MONK_LEAVE:
                {
                    // only the frog pool curses the loser
                    if (me->FindNearestCreature(NPC_CURSED_POOL_CONTROLLER, 71.0f, true))
                        DoCastSelf(SPELL_CURSE_OF_THE_FROG, true);

                    float x = me->GetPositionX() + 10.0f * std::cos(me->GetOrientation());
                    float y = me->GetPositionY() + 10.0f * std::sin(me->GetOrientation());
                    float z = me->GetPositionZ();
                    me->UpdateGroundPositionZ(x, y, z);
                    me->SetWalk(true);
                    me->GetMotionMaster()->MovePoint(POINT_MONK_LEAVE, x, y, z);
                    me->DespawnOrUnsummon(4s);
                    break;
                }
                default:
                    break;
            }
        }

        if (!UpdateVictim())
            return;
    }

private:
    static constexpr uint32 NPC_MONK_ON_POLE = 55019;

    // jump to a free pole next to the current one
    void SwitchPole()
    {
        std::list<Creature*> poles;
        me->GetCreatureListWithEntryInGrid(poles, NPC_BALANCE_POLE_1, 7.5f);
        me->GetCreatureListWithEntryInGrid(poles, NPC_BALANCE_POLE_2, 7.5f);

        std::vector<Creature*> freePoles;
        for (Creature* pole : poles)
            if (!pole->HasAura(SPELL_MONK_RIDE_POLE) && !pole->HasAura(SPELL_RIDE_VEHICLE_POLE)
                && pole->GetVehicleKit() && pole->GetVehicleKit()->HasEmptySeat(0))
                freePoles.push_back(pole);

        if (freePoles.empty())
            return;

        Creature* pole = Trinity::Containers::SelectRandomContainerElement(freePoles);
        WanderingIsleDoWithPair(me, pole, [](WorldObject* monk, WorldObject* target)
        {
            target->ToCreature()->CastSpell(monk->ToUnit(), SPELL_FORCECAST_RIDE_POLE, true);
        });
    }

    EventMap _events;
    bool _defeated;
};

// 103069 - Rock Jump A
class spell_rock_jump_a : public SpellScript
{
    void HandleJumpDest(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* caster = GetCaster();
        float speedXY = float(GetEffectInfo().MiscValue);
        if (caster->GetPositionZ() > 92.0f)
        {
            caster->GetMotionMaster()->MoveJump({ 1077.019f, 2844.103f, 95.27103f }, speedXY, 10.0f);
            return;
        }

        if (GameObject* stone = caster->FindNearestGameObject(GO_STEPPING_STONE, 8.0f))
            caster->GetMotionMaster()->MoveJump(stone->GetPosition(), speedXY, 10.0f);
    }

    void Register() override
    {
        // the engine performs jumps at launch, so the default jump must be replaced there too
        OnEffectLaunch += SpellEffectFn(spell_rock_jump_a::HandleJumpDest, EFFECT_0, SPELL_EFFECT_JUMP_DEST);
    }

    static constexpr uint32 GO_STEPPING_STONE = 209576;
};

// Quest 29679 - A New Friend
enum ShuPlayingMisc
{
    SPELL_JUMP_FRONT_RIGHT          = 117033,
    SPELL_JUMP_FRONT_LEFT           = 117034,
    SPELL_JUMP_BACK_RIGHT           = 117035,
    SPELL_JUMP_BACK_LEFT            = 117036,
    SPELL_WATER_SPOUT               = 117063,
    NPC_WATER_SPOUT_BUNNY           = 60488,

    SPELL_WATER_SPOUT_WARNING       = 116695,
    SPELL_WATER_SPOUT_GEYSER        = 117057,
    SPELL_WATER_SPOUT_BURST         = 116696,

    SPELL_AYSA_CONGRATS_TIMER       = 128589,
    SPELL_SUMMON_SPIRIT_OF_WATER    = 103538,

    QUEST_A_NEW_FRIEND              = 29679,
    NPC_AYSA_CLOUDSINGER_POOL       = 54975,

    SAY_AYSA_LOOKED_FUN             = 0,
    SAY_AYSA_NEW_FRIEND             = 1,

    EVENT_SHU_JUMP                  = 1,
    EVENT_SHU_FACE                  = 2,
    EVENT_SHU_SPOUT                 = 3
};

uint32 const ShuJumpSpells[4] = { SPELL_JUMP_FRONT_RIGHT, SPELL_JUMP_FRONT_LEFT, SPELL_JUMP_BACK_RIGHT, SPELL_JUMP_BACK_LEFT };
float const ShuJumpFacing[4] = { 1.32645f, 5.654867f, 2.338741f, 4.34587f };

// spout spots around each of the four stones Shu jumps to
Position const WaterSpoutPositions[4][7] =
{
    {
        { 1117.516f, 2848.437f, 92.14017f }, { 1105.92f, 2853.432f, 92.14017f }, { 1105.231f, 2847.766f, 92.14017f },
        { 1114.819f, 2844.094f, 92.14017f }, { 1110.618f, 2856.7f, 92.14017f }, { 1109.559f, 2843.255f, 92.14017f },
        { 1116.04f, 2854.104f, 92.14017f }
    },
    {
        { 1106.743f, 2879.544f, 92.14017f }, { 1105.793f, 2885.37f, 92.14017f }, { 1098.16f, 2874.628f, 92.14017f },
        { 1104.28f, 2875.759f, 92.14017f }, { 1095.38f, 2885.097f, 92.14017f }, { 1100.078f, 2888.365f, 92.14017f },
        { 1094.693f, 2879.431f, 92.14017f }
    },
    {
        { 1132.911f, 2864.381f, 92.14017f }, { 1125.672f, 2851.84f, 92.14017f }, { 1121.057f, 2856.08f, 92.14017f },
        { 1134.373f, 2858.654f, 92.14017f }, { 1126.556f, 2867.097f, 92.14017f }, { 1120.064f, 2863.003f, 92.14017f },
        { 1131.856f, 2852.781f, 92.14017f }
    },
    {
        { 1118.22f, 2875.427f, 92.14017f }, { 1113.274f, 2879.232f, 92.14017f }, { 1125.439f, 2887.632f, 92.14017f },
        { 1118.766f, 2890.419f, 92.14017f }, { 1113.783f, 2886.404f, 92.14017f }, { 1123.7f, 2876.575f, 92.14017f },
        { 1126.358f, 2881.005f, 92.14017f }
    }
};

// 65493 - Shu (playing in the Pool of Reflection)
struct npc_shu_playing : public ScriptedAI
{
    npc_shu_playing(Creature* creature) : ScriptedAI(creature), _stone(1) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SHU_JUMP, 1s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == EVENT_JUMP)
            _events.ScheduleEvent(EVENT_SHU_FACE, 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHU_JUMP:
                {
                    uint8 stone = urand(0, 3);
                    if (stone == _stone)
                    {
                        _events.ScheduleEvent(EVENT_SHU_SPOUT, 1500ms);
                        break;
                    }
                    _stone = stone;
                    DoCastSelf(ShuJumpSpells[_stone]);
                    break;
                }
                case EVENT_SHU_FACE:
                    me->SetFacingTo(ShuJumpFacing[_stone]);
                    _events.ScheduleEvent(EVENT_SHU_SPOUT, 1500ms);
                    break;
                case EVENT_SHU_SPOUT:
                    // 116810 Summon Water Spout targets spell_target_position rows that do not exist: summon directly instead
                    me->SummonCreature(NPC_WATER_SPOUT_BUNNY, WaterSpoutPositions[_stone][urand(0, 6)], TEMPSUMMON_TIMED_DESPAWN, 10s);
                    DoCastSelf(SPELL_WATER_SPOUT);
                    _events.ScheduleEvent(EVENT_SHU_JUMP, 6s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    uint8 _stone;
};

// 117033, 117034, 117035, 117036 - Trigger Jump to (Front/Back) (Right/Left)
class spell_shu_jump_to_rock : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Position jumpPos;
        switch (GetSpellInfo()->Id)
        {
            case SPELL_JUMP_FRONT_RIGHT: jumpPos = { 1111.13f, 2850.21f, 94.6873f }; break;
            case SPELL_JUMP_FRONT_LEFT:  jumpPos = { 1100.83f, 2881.36f, 94.0386f }; break;
            case SPELL_JUMP_BACK_RIGHT:  jumpPos = { 1127.26f, 2859.8f, 97.2817f };  break;
            case SPELL_JUMP_BACK_LEFT:   jumpPos = { 1120.16f, 2882.66f, 96.345f };  break;
            default:
                return;
        }

        GetCaster()->GetMotionMaster()->MoveJump(jumpPos, 12.0f, 15.0f);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_shu_jump_to_rock::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 60488 - Water Spout Bunny
struct npc_water_spout_bunny : public ScriptedAI
{
    npc_water_spout_bunny(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_WATER_SPOUT_WARNING, true);

        _scheduler.Schedule(5s, [this](TaskContext task)
        {
            DoCastSelf(SPELL_WATER_SPOUT_GEYSER, true);
            DoCastSelf(SPELL_WATER_SPOUT_BURST, true);
            me->RemoveAurasDueToSpell(SPELL_WATER_SPOUT_WARNING);

            task.Schedule(3s, [this](TaskContext /*task*/)
            {
                me->DespawnOrUnsummon();
            });
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 117054 - Water Spout Quest Credit
class spell_water_spout_quest_credit : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_AYSA_CONGRATS_TIMER, SPELL_SUMMON_SPIRIT_OF_WATER });
    }

    void HandleAfterHit()
    {
        Player* player = GetHitPlayer();
        if (!player || player->GetQuestStatus(QUEST_A_NEW_FRIEND) != QUEST_STATUS_COMPLETE)
            return;

        if (player->HasAura(SPELL_AYSA_CONGRATS_TIMER))
            return;

        player->CastSpell(player, SPELL_AYSA_CONGRATS_TIMER, TRIGGERED_FULL_MASK);
        player->CastSpell(player, SPELL_SUMMON_SPIRIT_OF_WATER, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_water_spout_quest_credit::HandleAfterHit);
    }
};

// Aysa Cloudsinger (54975) at the Pool of Reflection comments on the player through two timer auras
template <uint8 TextGroup>
class spell_aysa_congrats_aura : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        Creature* aysa = target->FindNearestCreature(NPC_AYSA_CLOUDSINGER_POOL, target->GetVisibilityRange(), true);
        if (!aysa)
            return;

        WanderingIsleDoWithPair(target, aysa, [](WorldObject* player, WorldObject* creature)
        {
            if (CreatureAI* ai = creature->ToCreature()->AI())
                ai->Talk(TextGroup, player);
        });
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_aysa_congrats_aura::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 104126 - Monkey Wisdom Text
class spell_monkey_wisdom_text : public SpellScript
{
    static constexpr uint32 TEXT_MONKEY_WISDOM_FIRST = 54073;
    static constexpr uint32 TEXT_MONKEY_WISDOM_LAST  = 54080;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        for (uint32 textId = TEXT_MONKEY_WISDOM_FIRST; textId <= TEXT_MONKEY_WISDOM_LAST; ++textId)
            if (!sBroadcastTextStore.LookupEntry(textId))
                return false;
        return true;
    }

    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Player* target = GetHitPlayer())
            GetCaster()->Talk(urand(TEXT_MONKEY_WISDOM_FIRST, TEXT_MONKEY_WISDOM_LAST), CHAT_MSG_RAID_BOSS_WHISPER, 0.0f, target);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monkey_wisdom_text::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Quest 29780 - Do No Evil
enum RukRukMisc
{
    SPELL_AIM                       = 125609,
    SPELL_OOKSPLOSIONS              = 125699,
    SPELL_OOKSPLOSIONS_TRIGGERED    = 125885,
    SPELL_RUK_RUK_ROCKET            = 125612,
    SPELL_ROCKET_EXPLOSION          = 125619,

    EVENT_RUK_RUK_AIM               = 1,
    EVENT_RUK_RUK_OOKSPLOSIONS      = 2,

    POINT_ROCKET_TARGET             = 1
};

// 55634 - Ruk-Ruk
struct npc_ruk_ruk : public ScriptedAI
{
    npc_ruk_ruk(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_RUK_RUK_AIM, 10s);
        _events.ScheduleEvent(EVENT_RUK_RUK_OOKSPLOSIONS, 30s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_RUK_RUK_AIM:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0))
                    {
                        // the rocket is summoned in front of Ruk-Ruk and flies straight ahead
                        me->SetFacingToObject(target);
                        DoCast(target, SPELL_AIM);
                    }
                    _events.Repeat(15s, 25s);
                    break;
                case EVENT_RUK_RUK_OOKSPLOSIONS:
                    DoCastSelf(SPELL_OOKSPLOSIONS);
                    _events.Repeat(25s, 35s);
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

// 64322 - Ruk-Ruk's Rocket
struct npc_ruk_ruk_rocket : public ScriptedAI
{
    npc_ruk_ruk_rocket(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);

        float x = me->GetPositionX() + 30.0f * std::cos(me->GetOrientation());
        float y = me->GetPositionY() + 30.0f * std::sin(me->GetOrientation());
        float z = me->GetPositionZ();
        me->UpdateGroundPositionZ(x, y, z);
        _target.Relocate(x, y, z);

        _scheduler.Schedule(500ms, [this](TaskContext /*task*/)
        {
            me->GetMotionMaster()->MovePoint(POINT_ROCKET_TARGET, _target);
        });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_ROCKET_TARGET)
            return;

        DoCastSelf(SPELL_RUK_RUK_ROCKET, true);
        DoCastSelf(SPELL_ROCKET_EXPLOSION, true);
        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    Position _target;
};

// 125699 - Ooksplosions
class spell_ruk_ruk_ooksplosions : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_OOKSPLOSIONS_TRIGGERED });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Position dest = caster->GetRandomNearPosition(3.0f);
        caster->CastSpell(dest, SPELL_OOKSPLOSIONS_TRIGGERED, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_ruk_ruk_ooksplosions::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// Quest 29798 - An Ancient Evil
enum VordrakaMisc
{
    SPELL_TEMPERED_FURY             = 117275,
    SPELL_COMBAT_ROLL               = 117312,
    SPELL_DEEP_SEA_SMASH            = 117287,
    SPELL_DEEP_SEA_RUPTURE          = 117456,
    SPELL_DEATH_INVIS               = 117555,
    SPELL_SEE_DEATH_INVIS           = 117491,

    NPC_AYSA_CLOUDSINGER_VORDRAKA   = 56416,
    NPC_VORDRAKA                    = 56009,
    NPC_DEEPSCALE_AGGRESSOR         = 60685,

    QUEST_AN_ANCIENT_EVIL           = 29798,

    SAY_AYSA_INTRO                  = 0,
    SAY_AYSA_SMASH                  = 1,
    SAY_AYSA_REINFORCEMENTS         = 2,
    SAY_AYSA_VORDRAKA_DEATH         = 4,

    ACTION_AYSA_INTRO               = 1,
    ACTION_AYSA_SMASH               = 2,
    ACTION_AYSA_REINFORCEMENTS      = 3,
    ACTION_AYSA_VORDRAKA_DEATH      = 4,

    EVENT_AYSA_TEMPERED_FURY        = 1,
    EVENT_AYSA_COMBAT_ROLL          = 2,

    EVENT_VORDRAKA_SMASH            = 1,
    EVENT_VORDRAKA_RUPTURE          = 2
};

std::array<Position, 15> const DeepscaleAggressorPositions =
{ {
    { 313.9983f, 3973.418f, 86.55342f }, { 249.4063f, 3972.389f, 75.72471f }, { 316.1406f, 3979.06f, 85.13287f },
    { 252.6632f, 4008.125f, 78.23856f }, { 266.5712f, 4014.581f, 79.36336f }, { 269.8854f, 4017.54f, 79.76926f },
    { 271.9392f, 4018.929f, 79.99733f }, { 309.474f, 3964.438f, 87.50405f }, { 247.1337f, 3968.642f, 75.44573f },
    { 292.3837f, 3925.203f, 87.69834f }, { 254.1892f, 3982.678f, 71.8816f }, { 276.5608f, 4034.241f, 75.90926f },
    { 287.4236f, 3935.447f, 85.55875f }, { 256.0226f, 3963.012f, 74.87388f }, { 301.6267f, 3923.195f, 87.80573f }
} };

// 56416 - Aysa Cloudsinger (Wreck of the Skyseeker)
struct npc_aysa_vordraka_fight : public ScriptedAI
{
    npc_aysa_vordraka_fight(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_DEFENSIVE);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!who->IsPlayer() || me->IsInCombat())
            return;

        if (Creature* vordraka = me->FindNearestCreature(NPC_VORDRAKA, me->GetVisibilityRange(), true))
            AttackStart(vordraka);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_AYSA_TEMPERED_FURY, 2s, 4s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // Aysa holds the line for the player and never drops below 85%
        if (me->HealthBelowPctDamaged(85, damage))
            damage = 0;
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_DEEP_SEA_SMASH)
            return;

        _events.CancelEvent(EVENT_AYSA_TEMPERED_FURY);
        _events.ScheduleEvent(EVENT_AYSA_COMBAT_ROLL, 1s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_AYSA_INTRO:
                Talk(SAY_AYSA_INTRO);
                break;
            case ACTION_AYSA_SMASH:
                Talk(SAY_AYSA_SMASH);
                break;
            case ACTION_AYSA_REINFORCEMENTS:
                Talk(SAY_AYSA_REINFORCEMENTS);
                break;
            case ACTION_AYSA_VORDRAKA_DEATH:
                Talk(SAY_AYSA_VORDRAKA_DEATH);
                _events.Reset();
                EnterEvadeMode(EvadeReason::Other);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_AYSA_TEMPERED_FURY:
                    DoCastVictim(SPELL_TEMPERED_FURY);
                    _events.Repeat(2s, 4s);
                    break;
                case EVENT_AYSA_COMBAT_ROLL:
                    DoCastVictim(SPELL_COMBAT_ROLL);
                    _events.ScheduleEvent(EVENT_AYSA_TEMPERED_FURY, 5s, 7s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 117275 - Tempered Fury
class spell_tempered_fury : public SpellScript
{
    void HandleJumpDest(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (WorldLocation const* dest = GetHitDest())
            GetCaster()->GetMotionMaster()->MoveJump(*dest, 20.0f, 0.0f);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_tempered_fury::HandleJumpDest, EFFECT_0, SPELL_EFFECT_JUMP_DEST);
    }
};

// 56009 - Vordraka, the Deep Sea Nightmare
struct npc_vordraka : public ScriptedAI
{
    npc_vordraka(Creature* creature) : ScriptedAI(creature), _playerParticipating(false), _smashCount(0), _aggressorWaves(0) { }

    void Reset() override
    {
        _events.Reset();
        _playerParticipating = false;
        _smashCount = 0;
        _aggressorWaves = 0;
        me->SetReactState(REACT_PASSIVE);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_VORDRAKA_SMASH, 8s);
        _events.ScheduleEvent(EVENT_VORDRAKA_RUPTURE, 12s, 16s);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!attacker)
            return;

        // Aysa only keeps him busy: the kill is the player's
        if (attacker->GetEntry() == NPC_AYSA_CLOUDSINGER_VORDRAKA)
        {
            damage = me->HealthBelowPctDamaged(85, damage) ? 0 : std::min<uint32>(damage, 2);
            return;
        }

        if (!_playerParticipating && attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            _playerParticipating = true;
            me->SetReactState(REACT_AGGRESSIVE);
            DoActionOnAysa(ACTION_AYSA_INTRO);
        }

        if (damage >= me->GetHealth())
            CreditParticipants();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        _summons.DespawnAll();
        DoActionOnAysa(ACTION_AYSA_VORDRAKA_DEATH);

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, me->GetVisibilityRange());
        for (Player* player : players)
            WanderingIsleDoWithPair(me, player, [](WorldObject* /*vordraka*/, WorldObject* target)
            {
                target->ToPlayer()->CastSpell(target, SPELL_SEE_DEATH_INVIS, true);
            });

        DoCastSelf(SPELL_DEATH_INVIS, true);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        Unit* victim = me->GetVictim();
        if (!victim)
            return;

        WanderingIsleDoWithPair(summon, victim, [](WorldObject* aggressor, WorldObject* target)
        {
            if (CreatureAI* ai = aggressor->ToCreature()->AI())
                ai->AttackStart(target->ToUnit());
        });
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if ((_aggressorWaves == 0 && HealthBelowPct(60)) || (_aggressorWaves == 1 && HealthBelowPct(30)))
        {
            if (_aggressorWaves == 0)
                DoActionOnAysa(ACTION_AYSA_REINFORCEMENTS);
            ++_aggressorWaves;
            // 117400 Summon Deep Sea Aggressor targets spell_target_position rows that do not exist: summon directly instead
            for (uint8 i = 0; i < 2; ++i)
                me->SummonCreature(NPC_DEEPSCALE_AGGRESSOR, Trinity::Containers::SelectRandomContainerElement(DeepscaleAggressorPositions),
                    TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_VORDRAKA_SMASH:
                    DoCastVictim(SPELL_DEEP_SEA_SMASH);
                    // Aysa warns about the second smash once a player joined the fight
                    if (_playerParticipating && ++_smashCount == 2)
                        DoActionOnAysa(ACTION_AYSA_SMASH);
                    _events.Repeat(12s);
                    break;
                case EVENT_VORDRAKA_RUPTURE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1))
                        DoCast(target, SPELL_DEEP_SEA_RUPTURE);
                    else
                        DoCastVictim(SPELL_DEEP_SEA_RUPTURE);
                    _events.Repeat(12s, 16s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void DoActionOnAysa(int32 action)
    {
        Creature* aysa = me->FindNearestCreature(NPC_AYSA_CLOUDSINGER_VORDRAKA, me->GetVisibilityRange(), true);
        if (!aysa)
            return;

        WanderingIsleDoWithPair(me, aysa, [action](WorldObject* /*vordraka*/, WorldObject* target)
        {
            if (CreatureAI* ai = target->ToCreature()->AI())
                ai->DoAction(action);
        });
    }

    // every player on the threat list gets the kill, not only the tapping group
    void CreditParticipants()
    {
        for (ThreatReference const* ref : me->GetThreatManager().GetUnsortedThreatList())
        {
            Player* player = ref->GetVictim()->ToPlayer();
            if (!player || player->GetQuestStatus(QUEST_AN_ANCIENT_EVIL) != QUEST_STATUS_INCOMPLETE)
                continue;

            WanderingIsleDoWithPair(me, player, [](WorldObject* /*vordraka*/, WorldObject* target)
            {
                target->ToPlayer()->KilledMonsterCredit(NPC_VORDRAKA);
            });
        }
    }

    EventMap _events;
    SummonList _summons{ me };
    bool _playerParticipating;
    uint8 _smashCount;
    uint8 _aggressorWaves;
};

// Quest 29799 - The Healing of Shen-zin Su
enum HealingOfShenZinSu
{
    SPELL_HEAL_SHEN_ZIN_SU_CREDIT   = 108898
};

// 117783 - The Healing of Shen-zin Su
class spell_healing_of_shen_zin_su : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HEAL_SHEN_ZIN_SU_CREDIT });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        target->ModifyPower(POWER_ALTERNATE_POWER, 700);

        if (target->GetPowerPct(POWER_ALTERNATE_POWER) < 100.0f)
            return;

        target->CastSpell(target, SPELL_HEAL_SHEN_ZIN_SU_CREDIT, true);
        Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_healing_of_shen_zin_su::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 108897 - Pandaren Faction Choice
class spell_pandaren_faction_choice : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetHitPlayer();
        if (!player || player->GetRace() != RACE_PANDAREN_NEUTRAL)
            return;

        player->SendDirectMessage(WorldPackets::Misc::ShowNeutralPlayerFactionSelectUI().Write());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pandaren_faction_choice::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 113244 - Faction Choice Trigger Spell: Alliance
// 113245 - Faction Choice Trigger Spell: Horde
class spell_faction_choice_trigger : public AuraScript
{
    void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        // base points of the screen effect hold the bind and teleport spell of the chosen capital
        int32 teleportSpell = int32(aurEff->GetSpellEffectInfo().BasePoints);
        if (teleportSpell <= 0 || !sSpellMgr->GetSpellInfo(uint32(teleportSpell), DIFFICULTY_NONE))
            return;

        Unit* target = GetTarget();
        target->CastSpell(target, uint32(teleportSpell), true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_faction_choice_trigger::OnRemove, EFFECT_0, SPELL_AURA_SCREEN_EFFECT, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_zone_the_wandering_isle()
{
    RegisterCreatureAI(npc_tushui_huojin_trainee);
    RegisterCreatureAI(npc_huojin_trainee);
    RegisterCreatureAI(npc_tushui_leading_trainee);
    RegisterCreatureAI(npc_instructor_zhi);
    RegisterGameObjectAI(go_edict_of_temperance);
    RegisterCreatureAI(npc_jaomin_ro);
    RegisterCreatureAI(npc_jaomin_ro_hawk);
    RegisterCreatureAI(npc_min_dimwind_summon);
    RegisterCreatureAI(npc_amberleaf_scamp);
    RegisterCreatureAI(npc_aysa_cloudsinger_summon);
    RegisterCreatureAI(npc_aysa_cloudsinger_cave_of_meditation);
    RegisterCreatureAI(npc_master_li_fei_summon);
    RegisterCreatureAI(npc_balance_pole);
    RegisterCreatureAI(npc_tushui_monk_on_pole);
    RegisterCreatureAI(npc_shu_playing);
    RegisterCreatureAI(npc_water_spout_bunny);
    RegisterCreatureAI(npc_ruk_ruk);
    RegisterCreatureAI(npc_ruk_ruk_rocket);
    RegisterCreatureAI(npc_aysa_vordraka_fight);
    RegisterCreatureAI(npc_vordraka);

    RegisterSpellScript(spell_force_summoner_to_ride_vehicle);
    RegisterSpellScript(spell_ride_drake);
    RegisterSpellScript(spell_meditation_timer_bar);
    RegisterSpellScript(spell_flame_spout);
    RegisterSpellScript(spell_rock_jump_a);
    RegisterSpellScript(spell_shu_jump_to_rock);
    RegisterSpellScript(spell_water_spout_quest_credit);
    RegisterSpellScriptWithArgs(spell_aysa_congrats_aura<SAY_AYSA_LOOKED_FUN>, "spell_aysa_congrats_timer");
    RegisterSpellScriptWithArgs(spell_aysa_congrats_aura<SAY_AYSA_NEW_FRIEND>, "spell_aysa_congrats_trigger_aura");
    RegisterSpellScript(spell_monkey_wisdom_text);
    RegisterSpellScript(spell_ruk_ruk_ooksplosions);
    RegisterSpellScript(spell_tempered_fury);
    RegisterSpellScript(spell_healing_of_shen_zin_su);
    RegisterSpellScript(spell_pandaren_faction_choice);
    RegisterSpellScript(spell_faction_choice_trigger);

    new at_min_dimwind_captured();
    new at_cave_of_meditation();
    new at_inside_of_cave_of_meditation();
    new at_singing_pools_transform();
    new at_singing_pools_training_bell();
    new quest_the_way_of_the_tushui();
    new quest_only_the_worthy_shall_pass();
    new quest_the_passion_of_shen_zin_su();
}
