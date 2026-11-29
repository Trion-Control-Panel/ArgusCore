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
 * Gilneas City (map 654, zone 4755): the worgen starting zone up to the move to Duskhaven.
 *
 * Map 654 is an open-world map, so it can be partitioned: every touch of an object other than `me`
 * (a player's quest credit, another creature's talk or spell) goes through DoWithPair below. Combat
 * (AttackStart) and vehicle seats are guarded by the engine itself. Quest accept/reward hooks run from
 * a packet handler, which never overlaps a map update, so they act directly.
 *
 * Phases are driven by spell_area (59073 -> 72870 -> 72872 -> 76642), not by the scripts.
 */

#include "ScriptMgr.h"
#include "CharmInfo.h"
#include "CombatAI.h"
#include "Containers.h"
#include "CrossPartitionGuard.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WaypointDefines.h"
#include <array>
#include <unordered_set>

// Map Partitioning (map 654 can be partitioned): `action(a, b)` runs at once when this thread may touch both objects,
// otherwise at the serial barrier with both found again by GUID (dropped if either has left the world by then). The
// action captures values only.
template <typename Action>
static void DoWithPair(WorldObject* a, WorldObject* b, Action action)
{
    if (!Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair(a->GetMap(), a, b, false, action))
        action(a, b);
}

static void CreditPlayerFrom(WorldObject* from, Player* player, uint32 credit)
{
    DoWithPair(from, player, [credit](WorldObject* /*from*/, WorldObject* target)
    {
        target->ToPlayer()->KilledMonsterCredit(credit);
    });
}

// The player behind a spell: the caster itself, its charmer/owner, or the player riding the casting vehicle
static Player* GetPlayerBehindCaster(WorldObject* caster)
{
    if (!caster)
        return nullptr;

    if (Player* player = caster->GetCharmerOrOwnerPlayerOrPlayerItself())
        return player;

    if (Unit* unit = caster->ToUnit())
        if (Vehicle* vehicle = unit->GetVehicleKit())
            for (auto const& [seatId, seat] : vehicle->Seats)
                if (Player* player = ObjectAccessor::GetPlayer(*unit, seat.Passenger.Guid))
                    return player;

    return nullptr;
}

enum GilneasCityMisc
{
    // Shared by the worgen
    SPELL_ENRAGE                        = 8599,
    SAY_ENRAGE                          = 0,

    // Quest 14098 - Evacuate the Merchant Square
    QUEST_EVACUATE_THE_MERCHANT_SQUARE  = 14098,
    NPC_FRIGHTENED_CITIZEN              = 34981,
    NPC_FRIGHTENED_CITIZEN_CHASED       = 35836,
    NPC_RAMPAGING_WORGEN_DOOR           = 35660,
    NPC_EVACUATION_MARKER_FIRST         = 35830,
    NPC_EVACUATION_MARKER_NEAR          = 35010,
    NPC_EVACUATION_MARKER_FAR           = 35011,
    SAY_FRIGHTENED_CITIZEN              = 0,

    // Quest 14154 - By the Skin of His Teeth
    QUEST_BY_THE_SKIN_OF_HIS_TEETH      = 14154,
    SPELL_GILNEAS_PRISON_FORCECAST      = 66914,
    SPELL_DEMORALIZING_SHOUT            = 61044,
    SPELL_LEFT_HOOK                     = 67825,
    SPELL_SNAP_KICK                     = 67827,
    NPC_WORGEN_RUNT_1                   = 35188,
    NPC_WORGEN_RUNT_2                   = 35456,
    NPC_WORGEN_ALPHA_1                  = 35170,
    NPC_WORGEN_ALPHA_2                  = 35167,
    NPC_LORD_DARIUS_CROWLEY_PRISON      = 35077,

    // Class practice quests
    NPC_SPELL_PRACTICE_CREDIT           = 44175,

    // Quest 14159 - The Rebel Lord's Arsenal (reward spell 67352 summons Josiah 35370 and the trigger 50415)
    NPC_LORNA_CROWLEY                   = 35378,
    NPC_GENERIC_TRIGGER_LAB             = 35374,
    PHASE_GILNEAS_170                   = 170,
    PHASE_GILNEAS_171                   = 171,
    SPELL_COSMETIC_ATTACK               = 42880,
    SPELL_PULL_TO                       = 67357,
    SPELL_SHOOT_INSTAKILL               = 67593,
    SAY_JOSIAH_TRIGGER_BITTEN           = 0,

    // Quest 14204 - From the Shadows
    QUEST_FROM_THE_SHADOWS              = 14204,
    SPELL_SUMMON_GILNEAN_MASTIFF        = 67807,
    SPELL_ATTACK_LURKER                 = 67805,
    SPELL_SHADOWSTALKER_STEALTH         = 5916,
    SAY_LORNA_MASTIFF                   = 0,

    // Quest 14293 - Save Krennan Aranas
    QUEST_SAVE_KRENNAN_ARANAS           = 14293,
    SPELL_FORCECAST_GREYMANES_HORSE     = 68232,
    SPELL_RIDE_VEHICLE_HARDCODED        = 46598,
    NPC_KRENNAN_ARANAS_TREE             = 35753,
    NPC_KRENNAN_ARANAS_RESCUED          = 35907,
    NPC_GREYMANES_HORSE                 = 35905,
    SAY_KING_GREYMANE_BARRICADES        = 0,
    SAY_HORSE_RESCUE_KRENNAN            = 0,
    SAY_KRENNAN_HELP                    = 0,
    SAY_KRENNAN_THANKS                  = 0,
    SAY_GODFREY_FIRE_AT_WILL            = 0,

    // Quest 14212 - Sacrifices
    QUEST_SACRIFICES                    = 14212,
    NPC_CROWLEYS_HORSE_FIRST            = 35231,
    NPC_CROWLEYS_HORSE_SECOND           = 44428,
    NPC_BLOODFANG_STALKER_CREDIT        = 35582,
    SPELL_THROW_TORCH                   = 67063,
    SAY_CROWLEY_ROUND_UP                = 0,
    SAY_CROWLEY_MONGRELS                = 1,

    // Quest 14222 - Last Stand
    QUEST_LAST_STAND                    = 14222,
    SPELL_FORCE_WORGEN_ALTERED_FORM     = 98274,
    SPELL_CURSE_OF_THE_WORGEN           = 68630,
    SPELL_LAST_STAND_COMPLETE           = 72799
};

enum GilneasCityPoints
{
    POINT_CITIZEN_OUT                   = 1,
    POINT_CITIZEN_MARKER                = 2,
    POINT_CITIZEN_AWAY                  = 3,
    POINT_RUNT_LEDGE                    = 4,
    POINT_RUNT_LANDED                   = 5,
    POINT_JOSIAH_JUMP                   = 6,
    POINT_HORSE_TREE                    = 7,
    POINT_HORSE_BARRICADE_1             = 8,
    POINT_HORSE_BARRICADE_2             = 9,

    PATH_GREYMANES_HORSE_TREE           = 1,
    PATH_GREYMANES_HORSE_BACK           = 2,
    PATH_CROWLEYS_HORSE_1               = 3,
    PATH_CROWLEYS_HORSE_2               = 4,
    PATH_CROWLEYS_HORSE_3               = 5
};

// Shared worgen behaviour: Enrage (and its emote, when the creature has one) once below 30% health
struct GilneasEnragingWorgenAI : public ScriptedAI
{
    GilneasEnragingWorgenAI(Creature* creature, bool enrageEmote) : ScriptedAI(creature), _enrageEmote(enrageEmote), _enraged(false) { }

    void Reset() override
    {
        _enraged = false;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_enraged || !me->HealthBelowPctDamaged(30, damage))
            return;

        _enraged = true;
        DoCastSelf(SPELL_ENRAGE, true);
        if (_enrageEmote)
            Talk(SAY_ENRAGE);
    }

private:
    bool _enrageEmote;
    bool _enraged;
};

/*######
## Quest 14098 - Evacuate the Merchant Square
######*/

// 195327 - Merchant Square Door
struct go_gilneas_merchant_square_door : public GameObjectAI
{
    go_gilneas_merchant_square_door(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        // The door stays open for a while after use; only the knock that opens it evacuates a home
        if (me->GetGoState() != GO_STATE_READY || player->GetQuestStatus(QUEST_EVACUATE_THE_MERCHANT_SQUARE) != QUEST_STATUS_INCOMPLETE)
            return false;

        Position const citizenPos = me->GetNearPosition(1.0f, float(M_PI));
        Position const worgenPos = me->GetNearPosition(3.0f, float(M_PI) * 0.75f);
        bool const chased = roll_chance_i(50);

        // The door is used from the player's spell, which may run on another partition than the door
        DoWithPair(me, player, [citizenPos, worgenPos, chased](WorldObject* /*door*/, WorldObject* target)
        {
            Player* opener = target->ToPlayer();
            opener->SummonCreature(chased ? NPC_FRIGHTENED_CITIZEN_CHASED : NPC_FRIGHTENED_CITIZEN, citizenPos, TEMPSUMMON_TIMED_DESPAWN, 30s);
            if (chased)
                opener->SummonCreature(NPC_RAMPAGING_WORGEN_DOOR, worgenPos, TEMPSUMMON_TIMED_DESPAWN, 30s);
            opener->KilledMonsterCredit(NPC_EVACUATION_MARKER_FIRST);
        });
        return false;
    }
};

// 34981, 35836 - Frightened Citizen
struct npc_gilneas_frightened_citizen : public ScriptedAI
{
    npc_gilneas_frightened_citizen(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->GetTypeId() != TYPEID_PLAYER)
            return;

        _playerGuid = summoner->GetGUID();
        _events.ScheduleEvent(EVENT_CITIZEN_RUN_OUT, 1s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_CITIZEN_OUT:
                _events.ScheduleEvent(EVENT_CITIZEN_TALK, 500ms);
                break;
            case POINT_CITIZEN_MARKER:
                _events.ScheduleEvent(EVENT_CITIZEN_RUN_AWAY, 100ms);
                break;
            case POINT_CITIZEN_AWAY:
                me->DespawnOrUnsummon();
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
                case EVENT_CITIZEN_RUN_OUT:
                    if (Creature* marker = me->FindNearestCreature(NPC_EVACUATION_MARKER_FIRST, 20.0f))
                        me->GetMotionMaster()->MovePoint(POINT_CITIZEN_OUT, marker->GetPosition());
                    else
                        me->GetMotionMaster()->MovePoint(POINT_CITIZEN_OUT, me->GetNearPosition(4.0f, 0.0f));
                    break;
                case EVENT_CITIZEN_TALK:
                    Talk(SAY_FRIGHTENED_CITIZEN, ObjectAccessor::GetPlayer(*me, _playerGuid));
                    _events.ScheduleEvent(EVENT_CITIZEN_RUN_MARKER, 2s);
                    break;
                case EVENT_CITIZEN_RUN_MARKER:
                    if (Creature* marker = me->FindNearestCreature(NPC_EVACUATION_MARKER_FAR, 50.0f))
                        me->GetMotionMaster()->MovePoint(POINT_CITIZEN_AWAY, marker->GetPosition());
                    else if (Creature* nearMarker = me->FindNearestCreature(NPC_EVACUATION_MARKER_NEAR, 100.0f))
                        me->GetMotionMaster()->MovePoint(POINT_CITIZEN_MARKER, nearMarker->GetPosition());
                    else
                        me->GetMotionMaster()->MovePoint(POINT_CITIZEN_AWAY, me->GetNearPosition(15.0f, 0.0f));
                    break;
                case EVENT_CITIZEN_RUN_AWAY:
                    if (Creature* marker = me->FindNearestCreature(NPC_EVACUATION_MARKER_FAR, 500.0f))
                        me->GetMotionMaster()->MovePoint(POINT_CITIZEN_AWAY, marker->GetPosition());
                    else
                        me->DespawnOrUnsummon();
                    break;
                default:
                    break;
            }
        }
    }

private:
    enum
    {
        EVENT_CITIZEN_RUN_OUT = 1,
        EVENT_CITIZEN_TALK,
        EVENT_CITIZEN_RUN_MARKER,
        EVENT_CITIZEN_RUN_AWAY
    };

    EventMap _events;
    ObjectGuid _playerGuid;
};

// 35660 - Rampaging Worgen (the one behind a Merchant Square door)
struct npc_gilneas_rampaging_worgen : public GilneasEnragingWorgenAI
{
    npc_gilneas_rampaging_worgen(Creature* creature) : GilneasEnragingWorgenAI(creature, true) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->GetTypeId() != TYPEID_PLAYER)
            return;

        _playerGuid = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        _attackTimer = 2000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_attackTimer)
        {
            if (_attackTimer <= diff)
            {
                _attackTimer = 0;
                me->SetReactState(REACT_AGGRESSIVE);
                if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
                    if (player->IsAlive() && me->IsWithinDist(player, 40.0f))
                        AttackStart(player);
            }
            else
                _attackTimer -= diff;
        }

        UpdateVictim();
    }

private:
    ObjectGuid _playerGuid;
    uint32 _attackTimer = 0;
};

/*######
## Quest 14154 - By the Skin of His Teeth
######*/

Position const PrisonCathedralSpawnPos = { -1610.39f, 1507.16f, 74.99f, 3.94f };
Position const PrisonRoofSpawnPos = { -1718.01f, 1516.81f, 55.40f, 4.6f };
Position const PrisonRoofLedgePos = { -1717.73f, 1486.27f, 57.23f, 5.45f };

std::array<Position, 3> const PrisonCathedralLedgePos =
{ {
    { -1643.91f, 1482.96f, 63.22f, 3.95f },
    { -1638.83f, 1478.07f, 65.36f, 3.84f },
    { -1631.49f, 1475.02f, 65.64f, 3.84f }
} };

std::array<Position, 3> const PrisonCathedralLandingPos =
{ {
    { -1677.39f, 1455.52f, 52.29f, 4.06f },
    { -1671.89f, 1449.27f, 52.29f, 3.84f },
    { -1664.82f, 1443.62f, 52.29f, 3.84f }
} };

std::array<Position, 4> const PrisonRoofLandingPos =
{ {
    { -1704.93f, 1469.07f, 52.29f, 5.34f },
    { -1698.90f, 1472.92f, 52.29f, 5.41f },
    { -1703.37f, 1470.66f, 52.29f, 5.49f },
    { -1700.37f, 1473.32f, 52.29f, 5.41f }
} };

std::array<uint32, 4> const PrisonWorgenEntries = { NPC_WORGEN_RUNT_1, NPC_WORGEN_RUNT_2, NPC_WORGEN_ALPHA_1, NPC_WORGEN_ALPHA_2 };

// 35077 - Lord Darius Crowley (prison roof)
struct npc_gilneas_lord_darius_crowley_prison : public ScriptedAI
{
    npc_gilneas_lord_darius_crowley_prison(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_BY_THE_SKIN_OF_HIS_TEETH)
            return;

        // The forcecast starts the prison periodic on the player, which completes the quest when it runs out
        DoCast(player, SPELL_GILNEAS_PRISON_FORCECAST, true);

        // One assault for everybody on the roof; a new accept keeps it going two more minutes
        if (!_assaultActive)
        {
            _assaultActive = true;
            _events.ScheduleEvent(EVENT_SUMMON_WAVE, 1s);
        }
        _events.RescheduleEvent(EVENT_END_ASSAULT, 2min);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoCastSelf(SPELL_DEMORALIZING_SHOUT);
        _combatEvents.Reset();
        _combatEvents.ScheduleEvent(EVENT_DEMORALIZING_SHOUT, 20s, 25s);
        _combatEvents.ScheduleEvent(EVENT_LEFT_HOOK, 6s, 9s);
        _combatEvents.ScheduleEvent(EVENT_SNAP_KICK, 15s, 18s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SUMMON_WAVE:
                    for (uint8 i = 0; i < 2; ++i)
                    {
                        me->SummonCreature(Trinity::Containers::SelectRandomContainerElement(PrisonWorgenEntries), PrisonCathedralSpawnPos,
                            TEMPSUMMON_TIMED_DESPAWN, 2min);
                        me->SummonCreature(Trinity::Containers::SelectRandomContainerElement(PrisonWorgenEntries), PrisonRoofSpawnPos,
                            TEMPSUMMON_TIMED_DESPAWN, 2min);
                    }
                    _events.ScheduleEvent(EVENT_SUMMON_WAVE, 15s);
                    break;
                case EVENT_END_ASSAULT:
                    _assaultActive = false;
                    _events.CancelEvent(EVENT_SUMMON_WAVE);
                    break;
                default:
                    break;
            }
        }

        if (!UpdateVictim())
        {
            // Crowley holds his spot on the roof and swings at whatever lands next to him
            if (_assaultActive)
            {
                for (uint32 entry : PrisonWorgenEntries)
                {
                    if (Creature* worgen = me->FindNearestCreature(entry, 6.0f))
                    {
                        AttackStart(worgen);
                        break;
                    }
                }
            }
            return;
        }

        _combatEvents.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _combatEvents.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_DEMORALIZING_SHOUT:
                    DoCastSelf(SPELL_DEMORALIZING_SHOUT);
                    _combatEvents.Repeat(20s, 25s);
                    break;
                case EVENT_LEFT_HOOK:
                    DoCastVictim(SPELL_LEFT_HOOK);
                    _combatEvents.Repeat(6s, 9s);
                    break;
                case EVENT_SNAP_KICK:
                    DoCastVictim(SPELL_SNAP_KICK);
                    _combatEvents.Repeat(15s, 18s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    enum
    {
        EVENT_SUMMON_WAVE = 1,
        EVENT_END_ASSAULT,
        EVENT_DEMORALIZING_SHOUT,
        EVENT_LEFT_HOOK,
        EVENT_SNAP_KICK
    };

    EventMap _events;
    EventMap _combatEvents;
    bool _assaultActive = false;
};

// 35188, 35456 - Worgen Runt, 35170, 35167 - Worgen Alpha
struct npc_gilneas_worgen_runt : public GilneasEnragingWorgenAI
{
    npc_gilneas_worgen_runt(Creature* creature) : GilneasEnragingWorgenAI(creature,
        creature->GetEntry() == NPC_WORGEN_RUNT_2 || creature->GetEntry() == NPC_WORGEN_ALPHA_2) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->GetEntry() != NPC_LORD_DARIUS_CROWLEY_PRISON)
            return;

        me->SetReactState(REACT_PASSIVE);
        _fromCathedral = me->IsWithinDist2d(&PrisonCathedralSpawnPos, 10.0f);
        _landingIndex = urand(0, uint32(_fromCathedral ? PrisonCathedralLandingPos.size() : PrisonRoofLandingPos.size()) - 1);
        _events.ScheduleEvent(EVENT_RUNT_TO_LEDGE, 500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_RUNT_LEDGE)
            _events.ScheduleEvent(EVENT_RUNT_JUMP, 100ms);
        else if (type == EFFECT_MOTION_TYPE && id == POINT_RUNT_LANDED)
            _events.ScheduleEvent(EVENT_RUNT_ATTACK, 500ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (me->IsSummon())
            me->DespawnOrUnsummon(5s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_RUNT_TO_LEDGE:
                    me->GetMotionMaster()->MovePoint(POINT_RUNT_LEDGE,
                        _fromCathedral ? PrisonCathedralLedgePos[_landingIndex] : PrisonRoofLedgePos, false);
                    break;
                case EVENT_RUNT_JUMP:
                    me->GetMotionMaster()->MoveJump(_fromCathedral ? PrisonCathedralLandingPos[_landingIndex] : PrisonRoofLandingPos[_landingIndex],
                        frand(20.0f, 25.0f), frand(15.0f, 20.0f), POINT_RUNT_LANDED);
                    break;
                case EVENT_RUNT_ATTACK:
                    me->SetHomePosition(me->GetPosition());
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Player* player = me->SelectNearestPlayer(40.0f))
                        AttackStart(player);
                    break;
                default:
                    break;
            }
        }

        UpdateVictim();
    }

private:
    enum
    {
        EVENT_RUNT_TO_LEDGE = 1,
        EVENT_RUNT_JUMP,
        EVENT_RUNT_ATTACK
    };

    EventMap _events;
    bool _fromCathedral = false;
    std::size_t _landingIndex = 0;
};

/*######
## Class practice quests (Charge, Eviscerate, Corruption, Steady Shot, Shadow Word: Pain, Frost Nova, Moonfire)
######*/

std::array<uint32, 7> const GilneasPracticeQuests = { 14266, 14272, 14274, 14276, 14279, 14281, 14283 };

// 35118 - Bloodfang Worgen
struct npc_gilneas_bloodfang_worgen : public GilneasEnragingWorgenAI
{
    npc_gilneas_bloodfang_worgen(Creature* creature) : GilneasEnragingWorgenAI(creature, true) { }

    // The spell to practise is the quest's own "learn spell" objective, so the quest data decides which spell counts
    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        Player* player = caster->ToPlayer();
        if (!player)
            return;

        for (uint32 questId : GilneasPracticeQuests)
        {
            if (player->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
                continue;

            Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
            if (!quest)
                continue;

            for (QuestObjective const& objective : quest->GetObjectives())
            {
                if (objective.Type == QUEST_OBJECTIVE_LEARNSPELL && uint32(objective.ObjectID) == spellInfo->Id)
                {
                    CreditPlayerFrom(me, player, NPC_SPELL_PRACTICE_CREDIT);
                    return;
                }
            }
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        UpdateVictim();
    }
};

/*######
## Quest 14159 - The Rebel Lord's Arsenal
######*/

Position const JosiahJumpPos = { -1796.63f, 1427.73f, 12.4624f };

// 35370 - Josiah Avery (worgen form, summoned by the quest reward spell)
struct npc_gilneas_josiah_avery_worgen : public ScriptedAI
{
    npc_gilneas_josiah_avery_worgen(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->GetTypeId() != TYPEID_PLAYER)
            return;

        // The player leaves phase 170 for 171 with this very reward, Josiah has to be seen in both
        PhasingHandler::AddPhase(me, PHASE_GILNEAS_170, false);
        PhasingHandler::AddPhase(me, PHASE_GILNEAS_171, true);
        me->SetReactState(REACT_PASSIVE);
        _playerGuid = summoner->GetGUID();
        _events.ScheduleEvent(EVENT_JOSIAH_BITE, 500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == POINT_JOSIAH_JUMP)
            _events.ScheduleEvent(EVENT_JOSIAH_SHOT, 500ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(5s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_JOSIAH_BITE:
                {
                    Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
                    if (!player)
                    {
                        me->DespawnOrUnsummon();
                        break;
                    }

                    DoCast(player, SPELL_COSMETIC_ATTACK);

                    // Lorna's trigger pulls the player away from Josiah
                    if (Creature* trigger = FindLornaTrigger())
                    {
                        DoWithPair(me, trigger, [playerGuid = _playerGuid](WorldObject* /*josiah*/, WorldObject* target)
                        {
                            Creature* labTrigger = target->ToCreature();
                            if (Player* pulled = ObjectAccessor::GetPlayer(*labTrigger, playerGuid))
                                labTrigger->CastSpell(pulled, SPELL_PULL_TO, true);
                        });
                    }
                    _events.ScheduleEvent(EVENT_JOSIAH_JUMP, 1s);
                    break;
                }
                case EVENT_JOSIAH_JUMP:
                    me->GetMotionMaster()->MoveJump(JosiahJumpPos, 10.0f, 14.18636f, POINT_JOSIAH_JUMP);
                    break;
                case EVENT_JOSIAH_SHOT:
                    if (Creature* lorna = me->FindNearestCreature(NPC_LORNA_CROWLEY, 30.0f))
                    {
                        DoWithPair(me, lorna, [](WorldObject* josiah, WorldObject* target)
                        {
                            target->ToCreature()->CastSpell(josiah->ToCreature(), SPELL_SHOOT_INSTAKILL, true);
                        });
                    }
                    else
                        me->DespawnOrUnsummon(2s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    enum
    {
        EVENT_JOSIAH_BITE = 1,
        EVENT_JOSIAH_JUMP,
        EVENT_JOSIAH_SHOT
    };

    // The lab trigger standing next to Lorna (Lorna and the trigger are in different phases, Josiah sees both)
    Creature* FindLornaTrigger() const
    {
        Creature* lorna = me->FindNearestCreature(NPC_LORNA_CROWLEY, 40.0f);
        if (!lorna)
            return nullptr;

        std::vector<Creature*> triggers;
        me->GetCreatureListWithEntryInGrid(triggers, NPC_GENERIC_TRIGGER_LAB, 60.0f);
        for (Creature* trigger : triggers)
            if (trigger->IsWithinDist(lorna, 5.0f))
                return trigger;

        return nullptr;
    }

    EventMap _events;
    ObjectGuid _playerGuid;
};

// 50415 - Josiah Event Trigger
struct npc_gilneas_josiah_event_trigger : public ScriptedAI
{
    npc_gilneas_josiah_event_trigger(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->GetTypeId() != TYPEID_PLAYER)
            return;

        PhasingHandler::AddPhase(me, PHASE_GILNEAS_171, true);
        _playerGuid = summoner->GetGUID();
        _talkTimer = 2000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_talkTimer)
            return;

        if (_talkTimer > diff)
        {
            _talkTimer -= diff;
            return;
        }

        _talkTimer = 0;
        if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
            Talk(SAY_JOSIAH_TRIGGER_BITTEN, player);
    }

private:
    ObjectGuid _playerGuid;
    uint32 _talkTimer = 0;
};

/*######
## Quest 14204 - From the Shadows
######*/

// 35378 - Lorna Crowley
struct npc_gilneas_lorna_crowley : public ScriptedAI
{
    npc_gilneas_lorna_crowley(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_FROM_THE_SHADOWS)
            return;

        Talk(SAY_LORNA_MASTIFF, player);
        player->CastSpell(player, SPELL_SUMMON_GILNEAN_MASTIFF, true);
    }
};

// 35631 - Gilnean Mastiff
struct npc_gilneas_gilnean_mastiff : public ScriptedAI
{
    npc_gilneas_gilnean_mastiff(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        if (CharmInfo* charmInfo = me->GetCharmInfo())
        {
            charmInfo->InitEmptyActionBar(false);
            charmInfo->SetActionBar(0, SPELL_ATTACK_LURKER, ACT_PASSIVE);
            charmInfo->SetIsFollowing(true);
        }
        me->SetReactState(REACT_DEFENSIVE);
        _checkTimer = 10000;
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->GetTypeId() == TYPEID_PLAYER)
            _playerGuid = summoner->GetGUID();
    }

    // Attack Lurker leaps onto a hidden worgen; the lurker drops its stealth itself (npc_gilneas_bloodfang_lurker)
    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_ATTACK_LURKER)
            return;

        if (Unit* lurker = target->ToUnit())
            AttackStart(lurker);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_checkTimer <= diff)
        {
            _checkTimer = 10000;
            Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
            if (!player || player->GetQuestStatus(QUEST_FROM_THE_SHADOWS) != QUEST_STATUS_INCOMPLETE)
            {
                me->DespawnOrUnsummon();
                return;
            }
        }
        else
            _checkTimer -= diff;

        UpdateVictim();
    }

private:
    ObjectGuid _playerGuid;
    uint32 _checkTimer = 10000;
};

// 35463 - Bloodfang Lurker
struct npc_gilneas_bloodfang_lurker : public GilneasEnragingWorgenAI
{
    npc_gilneas_bloodfang_lurker(Creature* creature) : GilneasEnragingWorgenAI(creature, true) { }

    void Reset() override
    {
        GilneasEnragingWorgenAI::Reset();
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_SHADOWSTALKER_STEALTH, true);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_ATTACK_LURKER)
            return;

        me->RemoveAurasDueToSpell(SPELL_SHADOWSTALKER_STEALTH);
        me->SetReactState(REACT_AGGRESSIVE);
        if (Unit* mastiff = caster->ToUnit())
            AttackStart(mastiff);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        me->RemoveAurasDueToSpell(SPELL_SHADOWSTALKER_STEALTH);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        UpdateVictim();
    }
};

/*######
## Quest 14293 - Save Krennan Aranas
######*/

WaypointPath const GreymanesHorseTreePath =
{
    PATH_GREYMANES_HORSE_TREE,
    {
        { 0, -1797.425f, 1396.941f, 20.07336f },
        { 1, -1788.675f, 1378.441f, 20.07336f },
        { 2, -1780.925f, 1368.941f, 20.07336f },
        { 3, -1767.425f, 1358.191f, 19.82336f },
        { 4, -1746.425f, 1358.691f, 20.07336f },
        { 5, -1726.175f, 1354.191f, 19.82336f },
        { 6, -1709.064f, 1348.535f, 19.78232f }
    },
    WaypointMoveType::Run,
    WaypointPathFlags::ExactSplinePath
};

WaypointPath const GreymanesHorseBackPath =
{
    PATH_GREYMANES_HORSE_BACK,
    {
        { 0, -1664.807f, 1345.011f, 15.48499f },
        { 1, -1662.807f, 1354.511f, 15.48499f },
        { 2, -1667.307f, 1362.511f, 15.48499f },
        { 3, -1674.307f, 1363.761f, 15.48499f },
        { 4, -1686.057f, 1355.011f, 15.48499f },
        { 5, -1691.057f, 1347.261f, 15.48499f },
        { 6, -1705.807f, 1350.011f, 19.98499f },
        { 7, -1731.307f, 1360.011f, 19.98499f },
        { 8, -1744.807f, 1370.511f, 20.23499f },
        { 9, -1758.807f, 1389.511f, 19.98499f },
        { 10, -1768.307f, 1410.011f, 19.98499f },
        { 11, -1771.557f, 1423.011f, 19.98499f },
        { 12, -1770.955f, 1430.332f, 19.83506f }
    },
    WaypointMoveType::Run,
    WaypointPathFlags::ExactSplinePath
};

Position const GreymanesHorseJumpPos = { -1676.16f, 1346.19f, 15.1349f };

// 35550 - King Genn Greymane (Military District barricades)
struct npc_gilneas_king_genn_greymane_barricades : public ScriptedAI
{
    npc_gilneas_king_genn_greymane_barricades(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _talkTimer = urand(19000, 20000);
    }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        // Forces the player to summon and mount King Greymane's Horse (35905)
        if (quest->GetQuestId() == QUEST_SAVE_KRENNAN_ARANAS)
            DoCast(player, SPELL_FORCECAST_GREYMANES_HORSE, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_talkTimer <= diff)
        {
            Talk(SAY_KING_GREYMANE_BARRICADES);
            _talkTimer = 70000;
        }
        else
            _talkTimer -= diff;

        UpdateVictim();
    }

private:
    uint32 _talkTimer = 20000;
};

// 35905 - King Greymane's Horse
struct npc_gilneas_greymanes_horse : public VehicleAI
{
    npc_gilneas_greymanes_horse(Creature* creature) : VehicleAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!apply)
            return;

        if (passenger->GetTypeId() == TYPEID_PLAYER && _playerGuid.IsEmpty())
        {
            _playerGuid = passenger->GetGUID();
            _events.ScheduleEvent(EVENT_HORSE_TO_TREE, 1s);
            _events.ScheduleEvent(EVENT_HORSE_FAILSAFE, 3min);
        }
        else if (passenger->GetEntry() == NPC_KRENNAN_ARANAS_RESCUED && _krennanGuid.IsEmpty())
        {
            _krennanGuid = passenger->GetGUID();
            _events.ScheduleEvent(EVENT_HORSE_BACK, 1s);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        // Rescue Krennan (68228) summons him from the horse; its own kill credit effect only hits the casting horse
        if (summon->GetEntry() != NPC_KRENNAN_ARANAS_RESCUED)
            return;

        if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
            CreditPlayerFrom(me, player, NPC_KRENNAN_ARANAS_TREE);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == POINT_HORSE_TREE)
            _events.ScheduleEvent(EVENT_HORSE_ANNOUNCE, 500ms);
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_GREYMANES_HORSE_TREE)
            _events.ScheduleEvent(EVENT_HORSE_JUMP, 100ms);
        else if (pathId == PATH_GREYMANES_HORSE_BACK)
            _events.ScheduleEvent(EVENT_HORSE_DISMOUNT, 100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_HORSE_TO_TREE:
                    me->GetMotionMaster()->MovePath(GreymanesHorseTreePath, false);
                    break;
                case EVENT_HORSE_JUMP:
                    me->GetMotionMaster()->MoveJump(GreymanesHorseJumpPos, 16.0f, 14.00968f, POINT_HORSE_TREE);
                    break;
                case EVENT_HORSE_ANNOUNCE:
                {
                    me->SetControlled(true, UNIT_STATE_ROOT);
                    Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
                    if (!player)
                        break;

                    Talk(SAY_HORSE_RESCUE_KRENNAN, player);
                    if (Creature* krennan = me->FindNearestCreature(NPC_KRENNAN_ARANAS_TREE, 30.0f))
                    {
                        DoWithPair(me, krennan, [playerGuid = _playerGuid](WorldObject* /*horse*/, WorldObject* target)
                        {
                            Creature* trapped = target->ToCreature();
                            if (trapped->IsAIEnabled())
                                trapped->AI()->Talk(SAY_KRENNAN_HELP, ObjectAccessor::GetPlayer(*trapped, playerGuid));
                        });
                    }
                    break;
                }
                case EVENT_HORSE_BACK:
                    me->SetControlled(false, UNIT_STATE_ROOT);
                    me->GetMotionMaster()->MovePath(GreymanesHorseBackPath, false);
                    break;
                case EVENT_HORSE_DISMOUNT:
                {
                    Creature* krennan = ObjectAccessor::GetCreature(*me, _krennanGuid);
                    if (Vehicle* vehicle = me->GetVehicleKit())
                        vehicle->RemoveAllPassengers();
                    if (krennan)
                    {
                        DoWithPair(me, krennan, [](WorldObject* /*horse*/, WorldObject* target)
                        {
                            Creature* rescued = target->ToCreature();
                            if (rescued->IsAIEnabled())
                                rescued->AI()->Talk(SAY_KRENNAN_THANKS);
                            rescued->DespawnOrUnsummon(7s);
                        });
                    }
                    me->DespawnOrUnsummon(1s);
                    break;
                }
                case EVENT_HORSE_FAILSAFE:
                    if (Vehicle* vehicle = me->GetVehicleKit())
                        vehicle->RemoveAllPassengers();
                    me->DespawnOrUnsummon(1s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    enum
    {
        EVENT_HORSE_TO_TREE = 1,
        EVENT_HORSE_JUMP,
        EVENT_HORSE_ANNOUNCE,
        EVENT_HORSE_BACK,
        EVENT_HORSE_DISMOUNT,
        EVENT_HORSE_FAILSAFE
    };

    EventMap _events;
    ObjectGuid _playerGuid;
    ObjectGuid _krennanGuid;
};

// 35907 - Krennan Aranas (rescued, rides back on the horse)
struct npc_gilneas_krennan_aranas_rescued : public ScriptedAI
{
    npc_gilneas_krennan_aranas_rescued(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    // Summoned by the horse's Rescue Krennan; should the rider be the caster instead, board the rider's horse
    void IsSummonedBy(WorldObject* summoner) override
    {
        Unit* horse = summoner->ToUnit();
        if (horse && horse->GetTypeId() == TYPEID_PLAYER)
            horse = horse->GetVehicleBase();

        if (horse && horse->GetEntry() == NPC_GREYMANES_HORSE)
            DoCast(horse, SPELL_RIDE_VEHICLE_HARDCODED, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 35906 - Lord Godfrey
struct npc_gilneas_lord_godfrey_krennan : public ScriptedAI
{
    npc_gilneas_lord_godfrey_krennan(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
    {
        // The reward spell itself (93555) shows the cannon camera
        if (quest->GetQuestId() == QUEST_SAVE_KRENNAN_ARANAS)
            Talk(SAY_GODFREY_FIRE_AT_WILL, player);
    }
};

/*######
## Quest 14212 - Sacrifices
######*/

WaypointPath const CrowleysHorsePath1 =
{
    PATH_CROWLEYS_HORSE_1,
    {
        { 0, -1686.12f, 1655.64f, 20.6106f },
        { 1, -1668.16f, 1639.43f, 20.6106f },
        { 2, -1666.63f, 1628.86f, 20.5327f },
        { 3, -1670.76f, 1617.43f, 20.6106f },
        { 4, -1693.65f, 1592.64f, 20.6106f },
        { 5, -1708.02f, 1590.55f, 20.6104f },
        { 6, -1719.37f, 1595.65f, 20.6104f },
        { 7, -1720.57f, 1610.14f, 20.6074f },
        { 8, -1711.9f, 1629.7f, 20.6074f },
        { 9, -1698.15f, 1656.48f, 20.6106f },
        { 10, -1696.42f, 1682.01f, 20.5262f },
        { 11, -1684.68f, 1700.12f, 20.4648f },
        { 12, -1658.31f, 1710.31f, 20.5898f },
        { 13, -1625.48f, 1712.3f, 21.8051f },
        { 14, -1592.09f, 1710.71f, 20.5899f }
    },
    WaypointMoveType::Run,
    WaypointPathFlags::ExactSplinePath
};

WaypointPath const CrowleysHorsePath2 =
{
    PATH_CROWLEYS_HORSE_2,
    {
        { 0, -1545.08f, 1684.23f, 20.6099f },
        { 1, -1542.79f, 1656.08f, 20.6099f },
        { 2, -1543.0f, 1640.54f, 20.6099f },
        { 3, -1520.73f, 1618.1f, 20.6105f },
        { 4, -1498.79f, 1621.74f, 20.6105f },
        { 5, -1468.36f, 1630.78f, 20.6105f },
        { 6, -1441.65f, 1627.67f, 20.6105f },
        { 7, -1429.84f, 1616.63f, 20.5898f },
        { 8, -1417.99f, 1586.55f, 20.5898f },
        { 9, -1429.18f, 1548.78f, 20.8485f },
        { 10, -1447.42f, 1532.79f, 20.601f },
        { 11, -1463.1f, 1535.03f, 20.6105f },
        { 12, -1483.04f, 1544.15f, 20.6105f },
        { 13, -1505.16f, 1568.61f, 20.6105f },
        { 14, -1531.6f, 1581.87f, 26.5387f },
        { 15, -1540.59f, 1574.43f, 29.2067f }
    },
    WaypointMoveType::Run,
    WaypointPathFlags::ExactSplinePath
};

WaypointPath const CrowleysHorsePath3 =
{
    PATH_CROWLEYS_HORSE_3,
    {
        { 0, -1512.36f, 1570.78f, 24.0671f },
        { 1, -1498.71f, 1565.43f, 20.8781f },
        { 2, -1487.86f, 1557.16f, 20.85f },
        { 3, -1474.18f, 1542.68f, 20.6105f },
        { 4, -1457.6f, 1532.64f, 20.601f },
        { 5, -1438.01f, 1525.31f, 20.8762f },
        { 6, -1424.2f, 1545.7f, 20.4657f },
        { 7, -1411.29f, 1556.16f, 20.557f },
        { 8, -1414.19f, 1577.65f, 20.5898f },
        { 9, -1427.47f, 1617.3f, 20.5898f },
        { 10, -1445.54f, 1633.9f, 20.6105f },
        { 11, -1470.71f, 1658.21f, 20.6105f },
        { 12, -1491.05f, 1658.74f, 20.6105f },
        { 13, -1515.33f, 1641.18f, 20.6099f },
        { 14, -1526.75f, 1630.37f, 20.6105f },
        { 15, -1528.42f, 1610.71f, 20.6105f },
        { 16, -1532.39f, 1585.36f, 26.538f }
    },
    WaypointMoveType::Run,
    WaypointPathFlags::ExactSplinePath
};

Position const CrowleysHorseJumpPos1 = { -1714.762f, 1673.16f, 20.49182f };
Position const CrowleysHorseJumpPos2 = { -1566.71f, 1708.04f, 20.4849f };

// 35231 - Crowley's Horse (from the Greymane Court), 44428 - Crowley's Horse (second ride from the rebel camp)
struct npc_gilneas_crowleys_horse : public VehicleAI
{
    npc_gilneas_crowleys_horse(Creature* creature) : VehicleAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!apply || passenger->GetTypeId() != TYPEID_PLAYER || _started)
            return;

        _started = true;
        me->SetControlled(true, UNIT_STATE_ROOT);
        _events.ScheduleEvent(me->GetEntry() == NPC_CROWLEYS_HORSE_FIRST ? EVENT_HORSE_JUMP_1 : EVENT_HORSE_PATH_3, 2s);
        _events.ScheduleEvent(EVENT_HORSE_FAILSAFE, 4min);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        if (id == POINT_HORSE_BARRICADE_1)
            _events.ScheduleEvent(EVENT_HORSE_PATH_1, 500ms);
        else if (id == POINT_HORSE_BARRICADE_2)
            _events.ScheduleEvent(EVENT_HORSE_PATH_2, 500ms);
    }

    void WaypointPathEnded(uint32 /*nodeId*/, uint32 pathId) override
    {
        if (pathId == PATH_CROWLEYS_HORSE_1)
            _events.ScheduleEvent(EVENT_HORSE_JUMP_2, 1s);
        else if (pathId == PATH_CROWLEYS_HORSE_2 || pathId == PATH_CROWLEYS_HORSE_3)
            _events.ScheduleEvent(EVENT_HORSE_DISMOUNT, 100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_HORSE_JUMP_1:
                    me->SetControlled(false, UNIT_STATE_ROOT);
                    me->GetMotionMaster()->MoveJump(CrowleysHorseJumpPos1, 16.0f, 18.56182f, POINT_HORSE_BARRICADE_1);
                    break;
                case EVENT_HORSE_PATH_1:
                    me->GetMotionMaster()->MovePath(CrowleysHorsePath1, false);
                    break;
                case EVENT_HORSE_JUMP_2:
                    me->GetMotionMaster()->MoveJump(CrowleysHorseJumpPos2, 16.0f, 18.56182f, POINT_HORSE_BARRICADE_2);
                    break;
                case EVENT_HORSE_PATH_2:
                    me->GetMotionMaster()->MovePath(CrowleysHorsePath2, false);
                    break;
                case EVENT_HORSE_PATH_3:
                    me->SetControlled(false, UNIT_STATE_ROOT);
                    me->GetMotionMaster()->MovePath(CrowleysHorsePath3, false);
                    break;
                case EVENT_HORSE_DISMOUNT:
                case EVENT_HORSE_FAILSAFE:
                    _events.Reset();
                    if (Vehicle* vehicle = me->GetVehicleKit())
                        vehicle->RemoveAllPassengers();
                    me->DespawnOrUnsummon(5s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    enum
    {
        EVENT_HORSE_JUMP_1 = 1,
        EVENT_HORSE_PATH_1,
        EVENT_HORSE_JUMP_2,
        EVENT_HORSE_PATH_2,
        EVENT_HORSE_PATH_3,
        EVENT_HORSE_DISMOUNT,
        EVENT_HORSE_FAILSAFE
    };

    EventMap _events;
    bool _started = false;
};

// 35230 - Lord Darius Crowley (riding Crowley's Horse)
struct npc_gilneas_crowley_rider : public ScriptedAI
{
    npc_gilneas_crowley_rider(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_CROWLEY_ROUND_UP, 7s);
        _events.ScheduleEvent(EVENT_CROWLEY_MONGRELS, 39s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CROWLEY_ROUND_UP:
                    Talk(SAY_CROWLEY_ROUND_UP);
                    break;
                case EVENT_CROWLEY_MONGRELS:
                    Talk(SAY_CROWLEY_MONGRELS);
                    break;
                default:
                    break;
            }
        }
    }

private:
    enum
    {
        EVENT_CROWLEY_ROUND_UP = 1,
        EVENT_CROWLEY_MONGRELS
    };

    EventMap _events;
};

// 35229 - Bloodfang Stalker
struct npc_gilneas_bloodfang_stalker : public GilneasEnragingWorgenAI
{
    npc_gilneas_bloodfang_stalker(Creature* creature) : GilneasEnragingWorgenAI(creature, true) { }

    void Reset() override
    {
        GilneasEnragingWorgenAI::Reset();
        _roundedUpBy.clear();
    }

    // Throw Torch is cast by the horse, the credit goes to its rider, once per stalker
    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_THROW_TORCH)
            return;

        Player* player = GetPlayerBehindCaster(caster);
        if (!player || player->GetQuestStatus(QUEST_SACRIFICES) != QUEST_STATUS_INCOMPLETE)
            return;

        if (_roundedUpBy.insert(player->GetGUID()).second)
            CreditPlayerFrom(me, player, NPC_BLOODFANG_STALKER_CREDIT);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        UpdateVictim();
    }

private:
    std::unordered_set<ObjectGuid> _roundedUpBy;
};

/*######
## Quest 14222 - Last Stand
######*/

// 35566 - Lord Darius Crowley (Light's Dawn Cathedral)
struct npc_gilneas_lord_darius_crowley_last_stand : public ScriptedAI
{
    npc_gilneas_lord_darius_crowley_last_stand(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() != QUEST_LAST_STAND)
            return;

        // The quest's own reward spell (93477) plays the transformation movie; this sends the player on to Duskhaven
        player->CastSpell(player, SPELL_FORCE_WORGEN_ALTERED_FORM, true);
        player->CastSpell(player, SPELL_CURSE_OF_THE_WORGEN, true);
        player->CastSpell(player, SPELL_LAST_STAND_COMPLETE, true);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        UpdateVictim();
    }
};

void AddSC_zone_gilneas_city()
{
    RegisterGameObjectAI(go_gilneas_merchant_square_door);
    RegisterCreatureAI(npc_gilneas_frightened_citizen);
    RegisterCreatureAI(npc_gilneas_rampaging_worgen);
    RegisterCreatureAI(npc_gilneas_lord_darius_crowley_prison);
    RegisterCreatureAI(npc_gilneas_worgen_runt);
    RegisterCreatureAI(npc_gilneas_bloodfang_worgen);
    RegisterCreatureAI(npc_gilneas_josiah_avery_worgen);
    RegisterCreatureAI(npc_gilneas_josiah_event_trigger);
    RegisterCreatureAI(npc_gilneas_lorna_crowley);
    RegisterCreatureAI(npc_gilneas_gilnean_mastiff);
    RegisterCreatureAI(npc_gilneas_bloodfang_lurker);
    RegisterCreatureAI(npc_gilneas_king_genn_greymane_barricades);
    RegisterCreatureAI(npc_gilneas_greymanes_horse);
    RegisterCreatureAI(npc_gilneas_krennan_aranas_rescued);
    RegisterCreatureAI(npc_gilneas_lord_godfrey_krennan);
    RegisterCreatureAI(npc_gilneas_crowleys_horse);
    RegisterCreatureAI(npc_gilneas_crowley_rider);
    RegisterCreatureAI(npc_gilneas_bloodfang_stalker);
    RegisterCreatureAI(npc_gilneas_lord_darius_crowley_last_stand);
}
