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
 * Spoils of Pandaria.
 *
 * The Secured Stockpile of Pandaren Spoils (71889) is not a fighting boss: it is the encounter controller. Using the
 * stockpile console (220823) starts the event. The vault has four rooms around the central platform: North and East
 * hold mogu crates, South and West hold mantid crates, and every room has two pandaren relic crates. Breaking a crate
 * (spell 144229) releases its contents; killing them fills the room's energy (lightweight 2, stout 5, massive 10, 50 to
 * fill). A full room lights its Defense System Override lever. Phase one opens North and South; pulling both levers opens
 * West and East; pulling those two completes the encounter and unlocks the Unlocked Stockpile chest. Each phase has a
 * 270 s timer (world states 8381/8431): when it runs out GB-11010 kills everyone and the event resets. Lift Hooks carry
 * players from the rooms back up to the platform.
 */

#include "ScriptMgr.h"
#include "siege_of_orgrimmar.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "DB2Structure.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GridNotifiersImpl.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

enum SpoilsOfPandariaTexts
{
    // Secured Stockpile of Pandaren Spoils (broadcast texts 75750-75766)
    SAY_INTRO_1                         = 0,
    SAY_INTRO_2                         = 1,
    SAY_INTRO_3                         = 2,
    SAY_AGGRO                           = 3,
    SAY_MODULE_1_HALF                   = 4,
    SAY_MODULE_1_DONE                   = 5,
    SAY_MODULE_2_HALF                   = 6,
    SAY_MODULE_2_DONE                   = 7,
    SAY_COMPLETE_1                      = 8,
    SAY_COMPLETE_2                      = 9,
    SAY_COMPLETE_3                      = 10,
    SAY_COMPLETE_4                      = 11,
    SAY_OUT_OF_TIME                     = 12,
    SAY_WIPE                            = 13
};

enum SpoilsOfPandariaSpells
{
    // Encounter controller
    SPELL_GB_11010                      = 145864, // berserk: kills every player in range (implicit target condition)
    SPELL_UNSTABLE_DEFENSE_RAY_CRATE    = 144281, // red ray from the stockpile to the crates of an opened room
    SPELL_UNSTABLE_DEFENSE_PERIODIC     = 145685, // applied by the platform area trigger, ticks the damage below
    SPELL_UNSTABLE_DEFENSE_AREATRIGGER  = 145687, // red zone around the stockpile (areatrigger 1295)
    SPELL_UNSTABLE_DEFENSE_DMG          = 145688,
    SPELL_UNSTABLE_DEFENSE_RAY_LEVER    = 146529, // red ray from a killed crate mob to its room's lever
    SPELL_UNSTABLE_DEFENSE_POWER        = 148505, // alternate power bar on the spoils frames
    SPELL_UNSTABLE_DEFENSE_BEAM         = 149117, // red beam on the lever dummy when the room is full
    SPELL_LIFT_HOOK                     = 142721,

    // Crates
    SPELL_BREAKING                      = 144229,

    // Animated Stone Mogu
    SPELL_HARDEN_FLESH                  = 144922,
    SPELL_HARDEN_FLESH_DMG              = 145218,
    SPELL_EARTHEN_SHARD                 = 144923,

    // Burial Urn and Spark of Life
    SPELL_SPARK_OF_LIFE_PERIODIC        = 142694,
    SPELL_SPARK_OF_LIFE_MISSILE         = 142695,
    SPELL_SPARK_OF_LIFE_VISUAL          = 142676,
    SPELL_PULSATION                     = 142765,
    SPELL_NOVA                          = 142775,

    // Quilen Guardian
    SPELL_CARNIVOROUS_BITE              = 144853,

    // Mogu Shadow Ritualist
    SPELL_FORBIDDEN_MAGIC               = 145230,
    SPELL_TORMENT                       = 142934,
    SPELL_TORMENT_DUMMY                 = 142942,
    SPELL_TORMENT_DMG                   = 142983,
    SPELL_MOGU_RUNE_OF_POWER            = 145461,
    SPELL_MOGU_RUNE_OF_POWER_AT         = 145460,
    SPELL_MOGU_RUNE_OF_POWER_AURA       = 145458,

    // Modified Anima Golem
    SPELL_CRIMSON_RECONSTITUTION        = 142947,
    SPELL_CRIMSON_RECONSTITUTION_AT     = 145270,
    SPELL_CRIMSON_RECONSTITUTION_HEAL   = 145271,
    SPELL_CRIMSON_ACID                  = 149280,
    SPELL_MATTER_SCRAMBLE               = 145288,
    SPELL_MATTER_SCRAMBLE_AOE           = 145369,
    SPELL_MATTER_SCRAMBLE_DMG           = 145393,

    // Jun-Wei, Zu-Yin, Xiang-Lin, Kun-Da
    SPELL_SHADOW_VOLLEY                 = 148515,
    SPELL_SHADOW_VOLLEY_DMG             = 148516,
    SPELL_MOLTEN_FIST                   = 148518,
    SPELL_MOLTEN_FIST_DMG               = 148517,
    SPELL_JADE_TEMPEST                  = 148582,
    SPELL_JADE_TEMPEST_DMG              = 148583,
    SPELL_FRACTURE                      = 148513,
    SPELL_FRACTURE_DMG                  = 148514,
    SPELL_RETURN_TO_STONE               = 145489,
    SPELL_RETURN_TO_STONE_DMG           = 145514,
    SPELL_STRENGTH_OF_THE_STONE         = 145998,

    // Stone Statue
    SPELL_RETURN_TO_STONE_SIT           = 145499,
    SPELL_RETURN_TO_STONE_AWAKEN        = 145483,
    SPELL_ANIMATED_STRIKE               = 145523,

    // Sri'thik Bombardier
    SPELL_GUSTING_BOMB                  = 145712,
    SPELL_GUSTING_BOMB_AT               = 145714,
    SPELL_GUSTING_BOMB_PERIODIC         = 145715,
    SPELL_GUSTING_BOMB_PERIODIC_DMG     = 145716,
    SPELL_GUSTING_BOMB_DMG              = 145718,
    SPELL_THROW_EXPLOSIVES              = 145702,

    // Amber-Encased Kunchong
    SPELL_ENCAPSULATED_PHEROMONES_AT    = 145285,
    SPELL_ENCAPSULATED_PHEROMONES_AURA  = 145747,

    // Kor'thik Warcaller
    SPELL_ENRAGE                        = 145692,

    // Zar'thik Amber Priest
    SPELL_MANTID_SWARM                  = 142539,
    SPELL_MANTID_SWARM_SUMMON           = 145806, // 145807 and 145808 are not in 7.3.5: this one is cast three times
    SPELL_RESIDUE                       = 145786,
    SPELL_RESIDUE_HEAL                  = 145790,

    // Set'thik Wind Wielder
    SPELL_RAGE_OF_THE_EMPRESS           = 145812,
    SPELL_RAGE_OF_THE_EMPRESS_AURA      = 145813,
    SPELL_WINDSTORM_AT                  = 145286,
    SPELL_WINDSTORM_DMG                 = 145817,

    // Mantid commanders
    SPELL_SET_TO_BLOW                   = 145996,
    SPELL_SET_TO_BLOW_OVERRIDE          = 145987, // stacks on a player, overrides an action button with Throw Bomb
    SPELL_SET_TO_BLOW_DMG               = 145993,
    SPELL_SET_TO_BLOW_AT                = 146365,
    SPELL_PHEROMONE_CLOUD               = 148762,
    SPELL_PHEROMONE_CLOUD_DMG           = 148760,

    // Ancient Brewmaster Spirit
    SPELL_KEG_TOSS                      = 146214,
    SPELL_KEG_TOSS_DMG                  = 146217,
    SPELL_BREATH_OF_FIRE                = 146222,
    SPELL_BREATH_OF_FIRE_DMG            = 146226,
    SPELL_BREATH_OF_FIRE_CONFUSE        = 146235,
    SPELL_BLADE_OF_THE_HUNDRED_STEPS    = 146068,
    SPELL_BLADE_OF_THE_HUNDRED_STEPS_DMG = 146081,

    // Wise Mistweaver Spirit
    SPELL_EMINENCE                      = 146189,
    SPELL_EMINENCE_HEAL                 = 146190,
    SPELL_GUSTING_CRANE_KICK            = 146180,
    SPELL_GUSTING_CRANE_KICK_DMG        = 146182,
    SPELL_GUSTING_CRANE_KICK_VISUAL     = 146185,
    SPELL_STAFF_OF_RESONATING_WATER     = 146099,

    // Nameless Windwalker Spirit
    SPELL_PATH_OF_BLOSSOMS_JUMP         = 146256,
    SPELL_PATH_OF_BLOSSOMS_AURA         = 146253,
    SPELL_PATH_OF_BLOSSOMS_AT           = 146255,
    SPELL_PATH_OF_BLOSSOMS_DMG          = 146257,
    SPELL_MASS_PARALYSIS                = 146289,
    SPELL_CLAW_OF_BURNING_ANGER         = 146141,

    // Unstable Spark (heroic and mythic)
    SPELL_UNSTABLE_SPARK_MISSILE        = 146824,
    SPELL_UNSTABLE_SPARK_SUMMON         = 146820,
    SPELL_UNSTABLE_SPARK_VISUAL         = 146696,
    SPELL_SUPERNOVA                     = 146815
};

enum SpoilsOfPandariaCreatures
{
    NPC_SPOILS_LEVER_DUMMY              = 72281, // "Spoils of Pandaria": spawned on each lever, carries the red beam
    NPC_SPOILS_LIFT_HOOK                = 72972,
    NPC_MANTID_SPOILS_1                 = 71512,
    NPC_MOGU_SPOILS_1                   = 73720,
    NPC_MANTID_SPOILS_2                 = 73721,
    NPC_MOGU_SPOILS_2                   = 73722,

    // Lightweight mogu
    NPC_ANIMATED_STONE_MOGU             = 71380,
    NPC_BURIAL_URN                      = 71382,
    NPC_SPARK_OF_LIFE                   = 71433,
    NPC_QUILEN_GUARDIAN                 = 71378,
    NPC_QUILEN_GUARDIANS                = 72223, // summons a pack of four Quilen Guardians and disappears

    // Stout mogu
    NPC_MODIFIED_ANIMA_GOLEM            = 71395,
    NPC_MOGU_SHADOW_RITUALIST           = 71393,

    // Massive mogu
    NPC_JUN_WEI                         = 73723,
    NPC_ZU_YIN                          = 73724,
    NPC_XIANG_LIN                       = 73725,
    NPC_KUN_DA                          = 71408,
    NPC_STONE_STATUE                    = 72535,

    // Lightweight mantid
    NPC_SRITHIK_BOMBARDIER              = 71385,
    NPC_AMBER_ENCASED_KUNCHONG          = 71388,
    NPC_KORTHIK_WARCALLER               = 71383,

    // Stout mantid
    NPC_ZARTHIK_AMBER_PRIEST            = 71397,
    NPC_SETTHIK_WIND_WIELDER            = 71405,

    // Massive mantid
    NPC_COMMANDER_IKTAL                 = 73948,
    NPC_COMMANDER_NAKAZ                 = 73949,
    NPC_COMMANDER_TIK                   = 73951,
    NPC_COMMANDER_ZAKTAL                = 71409,

    // Pandaren relics
    NPC_ANCIENT_BREWMASTER_SPIRIT       = 71427,
    NPC_WISE_MISTWEAVER_SPIRIT          = 71428,
    NPC_NAMELESS_WINDWALKER_SPIRIT      = 71430
};

enum SpoilsOfPandariaRoom : int32
{
    SPOILS_ROOM_NONE                    = -1,
    SPOILS_ROOM_NORTH                   = 0,
    SPOILS_ROOM_WEST                    = 1,
    SPOILS_ROOM_SOUTH                   = 2,
    SPOILS_ROOM_EAST                    = 3,
    MAX_SPOILS_ROOMS                    = 4
};

enum SpoilsOfPandariaCrateType
{
    CRATE_NONE,
    CRATE_LIGHTWEIGHT_MOGU,
    CRATE_STOUT_MOGU,
    CRATE_MASSIVE_MOGU,
    CRATE_LIGHTWEIGHT_MANTID,
    CRATE_STOUT_MANTID,
    CRATE_MASSIVE_MANTID,
    CRATE_PANDAREN
};

enum SpoilsOfPandariaMisc
{
    // Controller actions; ACTION_SPOILS_LEVER + room is sent by the lever gameobjects
    ACTION_SPOILS_START                 = 1,
    ACTION_SPOILS_LEVER                 = 10,

    // Controller SetData: DATA_SPOILS_ADD_ENERGY + room, value = energy
    DATA_SPOILS_ADD_ENERGY              = 100,

    // Creature SetData / GetData / SetGUID
    DATA_LIFT_HOOK_ROOM                 = 1,
    DATA_STONE_STATUE_COUNT             = 2,
    DATA_QUILEN_GROUP                   = 3,
    DATA_MATTER_SCRAMBLE_COUNT          = 4,
    DATA_MATTER_SCRAMBLE_TARGET         = 5,
    DATA_SPELL_PATH_TARGET              = 6,

    SPOILS_MAX_ENERGY                   = 50,
    SPOILS_LIGHTWEIGHT_ENERGY           = 2,
    SPOILS_STOUT_ENERGY                 = 5,
    SPOILS_MASSIVE_ENERGY               = 10
};

enum SpoilsOfPandariaEvents
{
    // Controller
    EVENT_INIT_VAULT                    = 1,
    EVENT_CHECK_EVADE,
    EVENT_BERSERK,
    EVENT_UPDATE_TIMER,
    EVENT_TALK_INTRO_2,
    EVENT_TALK_INTRO_3,
    EVENT_TALK_AGGRO,
    EVENT_TALK_COMPLETE_1,
    EVENT_TALK_COMPLETE_2,
    EVENT_TALK_COMPLETE_3,
    EVENT_TALK_COMPLETE_4,

    // Lift Hook, Unstable Spark, Stone Statue
    EVENT_LIFT_HOOK_READY,
    EVENT_SUPERNOVA,
    EVENT_STATUE_AWAKEN,
    EVENT_ANIMATED_STRIKE,

    // Crate mobs
    EVENT_HARDEN_FLESH,
    EVENT_EARTHEN_SHARD,
    EVENT_CARNIVOROUS_BITE,
    EVENT_FORBIDDEN_MAGIC,
    EVENT_TORMENT,
    EVENT_MOGU_RUNE_OF_POWER,
    EVENT_CRIMSON_RECONSTITUTION,
    EVENT_CRIMSON_ACID,
    EVENT_MATTER_SCRAMBLE,
    EVENT_MASSIVE_MOGU_AOE,
    EVENT_RETURN_TO_STONE,
    EVENT_GUSTING_BOMB,
    EVENT_THROW_EXPLOSIVES,
    EVENT_ENCAPSULATED_PHEROMONES,
    EVENT_ENRAGE,
    EVENT_MANTID_SWARM,
    EVENT_RESIDUE,
    EVENT_RAGE_OF_THE_EMPRESS,
    EVENT_WINDSTORM,
    EVENT_SET_TO_BLOW,
    EVENT_PHEROMONE_CLOUD,
    EVENT_KEG_TOSS,
    EVENT_BREATH_OF_FIRE,
    EVENT_GUSTING_CRANE_KICK,
    EVENT_PATH_OF_BLOSSOMS
};

namespace
{
// The vault: the stockpile on the central platform, the four rooms one level below it
Position const SpoilsCenterPos = { 1631.799f, -5125.967f, -271.027f, 5.315065f };

constexpr float SPOILS_ROOMS_X_MIN = 1528.39f;
constexpr float SPOILS_ROOMS_X_MAX = 1735.57f;
constexpr float SPOILS_ROOMS_Y_MIN = -5226.14f;
constexpr float SPOILS_ROOMS_Y_MAX = -5018.64f;
constexpr float SPOILS_ROOMS_Z_MIN = -293.0f;
constexpr float SPOILS_ROOMS_Z_MAX = -280.0f;

constexpr uint8 SPOILS_LIFT_HOOK_COUNT = 8;

// Two hooks per room; the reference spawns only the second of each pair outside 25-man raids
Position const LiftHookPos[SPOILS_LIFT_HOOK_COUNT] =
{
    { 1667.83f, -5122.12f, -290.00f, 2.26f }, // north 1
    { 1671.60f, -5125.71f, -289.97f, 3.46f }, // north 2
    { 1647.28f, -5087.84f, -289.97f, 2.17f }, // west 1
    { 1651.51f, -5093.90f, -289.96f, 2.24f }, // west 2
    { 1599.73f, -5124.61f, -290.08f, 0.51f }, // south 1
    { 1602.56f, -5129.56f, -290.08f, 0.50f }, // south 2
    { 1615.20f, -5155.27f, -290.02f, 5.29f }, // east 1
    { 1611.73f, -5157.54f, -289.95f, 5.29f }  // east 2
};

SpoilsOfPandariaRoom const LiftHookRoom[SPOILS_LIFT_HOOK_COUNT] =
{
    SPOILS_ROOM_NORTH, SPOILS_ROOM_NORTH, SPOILS_ROOM_WEST, SPOILS_ROOM_WEST,
    SPOILS_ROOM_SOUTH, SPOILS_ROOM_SOUTH, SPOILS_ROOM_EAST, SPOILS_ROOM_EAST
};

// Where a Lift Hook drops its passenger, on the platform above each room
Position const LiftEndPos[MAX_SPOILS_ROOMS] =
{
    { 1649.12f, -5132.58f, -271.01f, 2.16f }, // north
    { 1631.69f, -5107.25f, -271.01f, 5.22f }, // west
    { 1613.90f, -5119.49f, -271.01f, 5.34f }, // south
    { 1631.22f, -5146.79f, -270.98f, 2.12f }  // east
};

Position const UnstableSparkPos[MAX_SPOILS_ROOMS] =
{
    { 1693.60f, -5134.22f, -289.91f, 2.53f }, // north
    { 1650.74f, -5065.91f, -289.91f, 3.82f }, // west
    { 1569.24f, -5114.05f, -289.91f, 5.26f }, // south
    { 1617.72f, -5193.00f, -289.88f, 2.09f }  // east
};

std::array<uint32, 6> const SpoilsGateData =
{
    DATA_SPOILS_OF_PANDARIA_GATE_NORTH, DATA_SPOILS_OF_PANDARIA_GATE_WEST, DATA_SPOILS_OF_PANDARIA_GATE_SOUTH,
    DATA_SPOILS_OF_PANDARIA_GATE_EAST, DATA_SPOILS_OF_PANDARIA_GATE_NORTH_WEST, DATA_SPOILS_OF_PANDARIA_GATE_SOUTH_EAST
};

std::array<uint32, MAX_SPOILS_ROOMS> const SpoilsLeverData =
{
    DATA_SPOILS_OF_PANDARIA_LEVER_NORTH, DATA_SPOILS_OF_PANDARIA_LEVER_WEST,
    DATA_SPOILS_OF_PANDARIA_LEVER_SOUTH, DATA_SPOILS_OF_PANDARIA_LEVER_EAST
};

bool IsInAnySpoilsRoom(WorldObject const* object)
{
    return object->GetPositionX() >= SPOILS_ROOMS_X_MIN && object->GetPositionX() <= SPOILS_ROOMS_X_MAX
        && object->GetPositionY() >= SPOILS_ROOMS_Y_MIN && object->GetPositionY() <= SPOILS_ROOMS_Y_MAX
        && object->GetPositionZ() >= SPOILS_ROOMS_Z_MIN && object->GetPositionZ() <= SPOILS_ROOMS_Z_MAX;
}

// The room is the quarter around the platform the object stands in, measured by the angle from the object to the centre
SpoilsOfPandariaRoom GetSpoilsRoom(WorldObject const* object)
{
    if (object->GetPositionZ() < SPOILS_ROOMS_Z_MIN || object->GetPositionZ() > SPOILS_ROOMS_Z_MAX)
        return SPOILS_ROOM_NONE;

    if (object->GetDistance2d(SpoilsCenterPos.GetPositionX(), SpoilsCenterPos.GetPositionY()) >= 150.0f)
        return SPOILS_ROOM_NONE;

    float angle = object->GetAbsoluteAngle(SpoilsCenterPos);
    if (angle >= 0.6f && angle < 2.17f)
        return SPOILS_ROOM_EAST;
    if (angle >= 2.17f && angle < 3.74f)
        return SPOILS_ROOM_NORTH;
    if (angle >= 3.74f && angle < 5.31f)
        return SPOILS_ROOM_WEST;
    return SPOILS_ROOM_SOUTH;
}

bool IsInSpoilsRoom(WorldObject const* object, SpoilsOfPandariaRoom room)
{
    return room != SPOILS_ROOM_NONE && IsInAnySpoilsRoom(object) && GetSpoilsRoom(object) == room;
}

SpoilsOfPandariaRoom GetOtherSpoilsRoom(SpoilsOfPandariaRoom room)
{
    switch (room)
    {
        case SPOILS_ROOM_NORTH: return SPOILS_ROOM_SOUTH;
        case SPOILS_ROOM_SOUTH: return SPOILS_ROOM_NORTH;
        case SPOILS_ROOM_WEST:  return SPOILS_ROOM_EAST;
        case SPOILS_ROOM_EAST:  return SPOILS_ROOM_WEST;
        default:                return SPOILS_ROOM_NONE;
    }
}

bool IsFirstPhaseRoom(SpoilsOfPandariaRoom room)
{
    return room == SPOILS_ROOM_NORTH || room == SPOILS_ROOM_SOUTH;
}

// Crate gameobject entries (the shared header no longer lists them)
SpoilsOfPandariaCrateType GetCrateType(uint32 entry)
{
    switch (entry)
    {
        case 221807: case 221832: case 221833: case 221835: case 221836: case 221837:
        case 221839: case 221840: case 221841: case 221842: case 221843: case 221844:
        case 221845: case 221846: case 221847: case 221848: case 221851: case 221852:
        case 221882: case 221883: case 221884: case 221886: case 221894: case 221896:
        case 221898: case 221900: case 221901: case 221902: case 221903: case 221904:
        case 221905: case 221906: case 221907: case 221908: case 221909: case 221910:
            return CRATE_LIGHTWEIGHT_MOGU;
        case 221805: case 221830: case 221834: case 221838: case 221849: case 221850:
        case 221887: case 221888: case 221889: case 221890: case 221892: case 221893:
            return CRATE_STOUT_MOGU;
        case 221803: case 221831: case 221885: case 221891:
            return CRATE_MASSIVE_MOGU;
        case 221806: case 221808: case 221809: case 221810: case 221812: case 221813:
        case 221814: case 221815: case 221818: case 221819: case 221822: case 221823:
        case 221824: case 221826: case 221827: case 221828: case 221829: case 221854:
        case 221856: case 221858: case 221861: case 221862: case 221863: case 221864:
        case 221865: case 221866: case 221868: case 221869: case 221870: case 221871:
        case 221872: case 221873: case 221876: case 221877: case 223224: case 223245:
            return CRATE_LIGHTWEIGHT_MANTID;
        case 221802: case 221811: case 221816: case 221817: case 221820: case 221821:
        case 221853: case 221857: case 221860: case 221867: case 221874: case 221875:
            return CRATE_STOUT_MANTID;
        case 221804: case 221825: case 221855: case 221859:
            return CRATE_MASSIVE_MANTID;
        case 221878: case 221879: case 221880: case 221881: case 222691: case 222692: case 222693: case 222694:
            return CRATE_PANDAREN;
        default:
            return CRATE_NONE;
    }
}

uint32 GetRandomCrateMob(SpoilsOfPandariaCrateType type)
{
    switch (type)
    {
        case CRATE_LIGHTWEIGHT_MOGU:
            return Trinity::Containers::SelectRandomContainerElement(std::array<uint32, 3>{ NPC_ANIMATED_STONE_MOGU, NPC_BURIAL_URN,
                NPC_QUILEN_GUARDIANS });
        case CRATE_STOUT_MOGU:
            return Trinity::Containers::SelectRandomContainerElement(std::array<uint32, 2>{ NPC_MODIFIED_ANIMA_GOLEM, NPC_MOGU_SHADOW_RITUALIST });
        case CRATE_MASSIVE_MOGU:
            return Trinity::Containers::SelectRandomContainerElement(std::array<uint32, 4>{ NPC_JUN_WEI, NPC_ZU_YIN, NPC_XIANG_LIN, NPC_KUN_DA });
        case CRATE_LIGHTWEIGHT_MANTID:
            return Trinity::Containers::SelectRandomContainerElement(std::array<uint32, 3>{ NPC_SRITHIK_BOMBARDIER, NPC_AMBER_ENCASED_KUNCHONG,
                NPC_KORTHIK_WARCALLER });
        case CRATE_STOUT_MANTID:
            return Trinity::Containers::SelectRandomContainerElement(std::array<uint32, 2>{ NPC_ZARTHIK_AMBER_PRIEST, NPC_SETTHIK_WIND_WIELDER });
        case CRATE_MASSIVE_MANTID:
            return Trinity::Containers::SelectRandomContainerElement(std::array<uint32, 4>{ NPC_COMMANDER_IKTAL, NPC_COMMANDER_NAKAZ,
                NPC_COMMANDER_TIK, NPC_COMMANDER_ZAKTAL });
        case CRATE_PANDAREN:
            return Trinity::Containers::SelectRandomContainerElement(std::array<uint32, 3>{ NPC_ANCIENT_BREWMASTER_SPIRIT, NPC_WISE_MISTWEAVER_SPIRIT,
                NPC_NAMELESS_WINDWALKER_SPIRIT });
        default:
            return 0;
    }
}

int32 GetEnergyForMob(uint32 entry)
{
    switch (entry)
    {
        case NPC_ANIMATED_STONE_MOGU:
        case NPC_BURIAL_URN:
        case NPC_QUILEN_GUARDIAN:
        case NPC_SRITHIK_BOMBARDIER:
        case NPC_AMBER_ENCASED_KUNCHONG:
        case NPC_KORTHIK_WARCALLER:
            return SPOILS_LIGHTWEIGHT_ENERGY;
        case NPC_MODIFIED_ANIMA_GOLEM:
        case NPC_MOGU_SHADOW_RITUALIST:
        case NPC_ZARTHIK_AMBER_PRIEST:
        case NPC_SETTHIK_WIND_WIELDER:
            return SPOILS_STOUT_ENERGY;
        case NPC_JUN_WEI:
        case NPC_ZU_YIN:
        case NPC_XIANG_LIN:
        case NPC_KUN_DA:
        case NPC_COMMANDER_IKTAL:
        case NPC_COMMANDER_NAKAZ:
        case NPC_COMMANDER_TIK:
        case NPC_COMMANDER_ZAKTAL:
            return SPOILS_MASSIVE_ENERGY;
        default:
            return 0; // pandaren relics fill nothing
    }
}

Creature* GetSpoilsController(WorldObject const* searcher)
{
    if (InstanceScript* instance = searcher->GetInstanceScript())
        return instance->GetCreature(DATA_SPOILS_OF_PANDARIA);
    return nullptr;
}

bool IsSpoilsInProgress(WorldObject const* searcher)
{
    InstanceScript* instance = searcher->GetInstanceScript();
    return instance && instance->GetBossState(DATA_SPOILS_OF_PANDARIA) == IN_PROGRESS;
}

// The levers are matched to their room by where they stand; the entry names in the header are the fallback
SpoilsOfPandariaRoom GetLeverRoom(GameObject const* lever)
{
    SpoilsOfPandariaRoom room = GetSpoilsRoom(lever);
    if (room != SPOILS_ROOM_NONE)
        return room;

    switch (lever->GetEntry())
    {
        case GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_NORTH: return SPOILS_ROOM_NORTH;
        case GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_WEST:  return SPOILS_ROOM_WEST;
        case GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_SOUTH: return SPOILS_ROOM_SOUTH;
        case GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_EAST:  return SPOILS_ROOM_EAST;
        default:                                     return SPOILS_ROOM_NONE;
    }
}

GameObject* GetSpoilsLever(WorldObject const* searcher, SpoilsOfPandariaRoom room)
{
    InstanceScript* instance = searcher->GetInstanceScript();
    if (!instance || room == SPOILS_ROOM_NONE)
        return nullptr;

    for (uint32 data : SpoilsLeverData)
        if (GameObject* lever = instance->GetGameObject(data))
            if (GetLeverRoom(lever) == room)
                return lever;

    return nullptr;
}

bool HasSpecRole(Player const* player, ChrSpecializationRole role)
{
    ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry();
    return spec && spec->GetRole() == role;
}

// Threat-list predicate: a player in the given room, optionally within (distance > 0) or beyond (distance < 0) a range
struct PlayerInSpoilsRoomCheck
{
    PlayerInSpoilsRoomCheck(Unit const* source, float distance, SpoilsOfPandariaRoom room, Unit const* skip = nullptr)
        : _source(source), _distance(distance), _room(room), _skip(skip) { }

    bool operator()(Unit const* target) const
    {
        if (target == _skip || !target->IsPlayer() || !target->IsInCombat())
            return false;

        if (_distance > 0.0f && !_source->IsWithinCombatRange(target, _distance))
            return false;

        if (_distance < 0.0f && _source->IsWithinCombatRange(target, -_distance))
            return false;

        return IsInSpoilsRoom(target, _room);
    }

private:
    Unit const* _source;
    float _distance;
    SpoilsOfPandariaRoom _room;
    Unit const* _skip;
};

Unit* SelectSpoilsRoomTarget(Creature* creature, float distance = 0.0f, Unit const* skip = nullptr)
{
    if (!creature->IsAIEnabled())
        return nullptr;

    return creature->AI()->SelectTarget(SelectTargetMethod::Random, 0, PlayerInSpoilsRoomCheck(creature, distance, GetSpoilsRoom(creature), skip));
}

// Spawns a line of area triggers from the owner towards a target, one every 100 ms and 2.5 yards
class SpoilsSpellPath
{
public:
    void Start(Unit const* owner, Unit const* target, uint32 spellId)
    {
        if (!_path.empty())
            return;

        float maxDistance = owner->GetDistance(target);
        float angle = owner->GetAbsoluteAngle(target);
        for (float dist = 0.0f; dist <= maxDistance; dist += 2.5f)
        {
            float x = owner->GetPositionX() + (owner->GetCombatReach() + dist) * std::cos(angle);
            float y = owner->GetPositionY() + (owner->GetCombatReach() + dist) * std::sin(angle);
            _path.emplace_back(x, y, owner->GetPositionZ());
        }

        _next = 0;
        _timer = 100ms;
        _spellId = spellId;
    }

    void Update(Unit* owner, uint32 diff)
    {
        if (_next >= _path.size())
        {
            _path.clear();
            return;
        }

        _timer -= Milliseconds(diff);
        if (_timer > 0ms)
            return;

        _timer = 100ms;
        owner->CastSpell(_path[_next++], _spellId, true);
    }

    void Clear()
    {
        _path.clear();
        _next = 0;
    }

private:
    std::vector<Position> _path;
    std::size_t _next = 0;
    Milliseconds _timer = 100ms;
    uint32 _spellId = 0;
};
}

// 71889 - Secured Stockpile of Pandaren Spoils (encounter controller)
struct npc_secured_stockpile_of_pandaren_spoils : public ScriptedAI
{
    npc_secured_stockpile_of_pandaren_spoils(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(creature)
    {
        me->setActive(true);
        ResetVaultState();
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();

        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetImmuneToPC(true);

        // The crates and gates are not necessarily loaded yet
        _events.ScheduleEvent(EVENT_INIT_VAULT, 5s);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_SPOILS_START)
        {
            StartEncounter();
            return;
        }

        if (action >= ACTION_SPOILS_LEVER && action < int32(ACTION_SPOILS_LEVER) + int32(MAX_SPOILS_ROOMS))
            UseLever(SpoilsOfPandariaRoom(action - ACTION_SPOILS_LEVER));
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type >= DATA_SPOILS_ADD_ENERGY && type < uint32(DATA_SPOILS_ADD_ENERGY) + uint32(MAX_SPOILS_ROOMS))
            AddEnergy(SpoilsOfPandariaRoom(type - DATA_SPOILS_ADD_ENERGY), int32(data));
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_INIT_VAULT:
                    CollectCrates();
                    if (!IsSpoilsInProgress(me))
                    {
                        CloseAllGates();
                        DisableAllCrates();
                    }
                    break;
                case EVENT_CHECK_EVADE:
                    if (!IsAnyPlayerInRooms())
                    {
                        ResetEncounter(true);
                        return;
                    }
                    _events.Repeat(30s);
                    break;
                case EVENT_UPDATE_TIMER:
                    UpdateTimerWorldStates();
                    _events.Repeat(1s);
                    break;
                case EVENT_BERSERK:
                    Talk(SAY_OUT_OF_TIME);
                    DoCastSelf(SPELL_GB_11010, true);
                    ResetEncounter(false);
                    return;
                case EVENT_TALK_INTRO_2:
                    Talk(SAY_INTRO_2);
                    break;
                case EVENT_TALK_INTRO_3:
                    Talk(SAY_INTRO_3);
                    break;
                case EVENT_TALK_AGGRO:
                    Talk(SAY_AGGRO);
                    break;
                case EVENT_TALK_COMPLETE_1:
                    Talk(SAY_COMPLETE_1);
                    break;
                case EVENT_TALK_COMPLETE_2:
                    Talk(SAY_COMPLETE_2);
                    break;
                case EVENT_TALK_COMPLETE_3:
                    Talk(SAY_COMPLETE_3);
                    break;
                case EVENT_TALK_COMPLETE_4:
                    Talk(SAY_COMPLETE_4);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void ResetVaultState()
    {
        _phaseTwo = false;
        _energy.fill(0);
        _leverUsed.fill(false);
        _frameGuids.fill(ObjectGuid::Empty);
        _leverDummyGuids.fill(ObjectGuid::Empty);
    }

    void StartEncounter()
    {
        if (!_instance)
            return;

        EncounterState state = _instance->GetBossState(DATA_SPOILS_OF_PANDARIA);
        if (state == IN_PROGRESS || state == DONE)
            return;

        if (!_instance->SetBossState(DATA_SPOILS_OF_PANDARIA, IN_PROGRESS))
            return;

        ResetVaultState();

        // The mechanics start at once; the announcer lines follow each other
        Talk(SAY_INTRO_1);
        _events.ScheduleEvent(EVENT_TALK_INTRO_2, 5s);
        _events.ScheduleEvent(EVENT_TALK_INTRO_3, 9s);
        _events.ScheduleEvent(EVENT_TALK_AGGRO, 13s);

        DoCastSelf(SPELL_UNSTABLE_DEFENSE_AREATRIGGER, true);

        CollectCrates();
        SpawnFramesAndLeverDummies();
        SpawnLiftHooks();

        // Phase one: North and South
        OpenGate(DATA_SPOILS_OF_PANDARIA_GATE_NORTH);
        OpenGate(DATA_SPOILS_OF_PANDARIA_GATE_SOUTH);
        EnableCrates(SPOILS_ROOM_NORTH);
        EnableCrates(SPOILS_ROOM_SOUTH);
        SetFrameEngaged(SPOILS_ROOM_NORTH, true);
        SetFrameEngaged(SPOILS_ROOM_SOUTH, true);

        StartBerserk();
        _events.ScheduleEvent(EVENT_CHECK_EVADE, 30s);
    }

    void StartPhaseTwo()
    {
        Talk(SAY_MODULE_1_DONE);

        _phaseTwo = true;

        OpenGate(DATA_SPOILS_OF_PANDARIA_GATE_WEST);
        OpenGate(DATA_SPOILS_OF_PANDARIA_GATE_NORTH_WEST);
        OpenGate(DATA_SPOILS_OF_PANDARIA_GATE_EAST);
        OpenGate(DATA_SPOILS_OF_PANDARIA_GATE_SOUTH_EAST);
        EnableCrates(SPOILS_ROOM_WEST);
        EnableCrates(SPOILS_ROOM_EAST);
        SetFrameEngaged(SPOILS_ROOM_NORTH, false);
        SetFrameEngaged(SPOILS_ROOM_SOUTH, false);
        SetFrameEngaged(SPOILS_ROOM_WEST, true);
        SetFrameEngaged(SPOILS_ROOM_EAST, true);

        StartBerserk();
    }

    void CompleteEncounter()
    {
        Talk(SAY_MODULE_2_DONE);

        ClearEncounterState();

        if (_instance)
        {
            ObjectGuid chestGuid = _instance->GetGuidData(DATA_UNLOCKED_STOCKPILE);
            if (!chestGuid.IsEmpty())
                _instance->DoRespawnGameObject(chestGuid, 24h);

            _instance->SetBossState(DATA_SPOILS_OF_PANDARIA, DONE);
        }

        _events.ScheduleEvent(EVENT_TALK_COMPLETE_1, 4s);
        _events.ScheduleEvent(EVENT_TALK_COMPLETE_2, 8s);
        _events.ScheduleEvent(EVENT_TALK_COMPLETE_3, 12s);
        _events.ScheduleEvent(EVENT_TALK_COMPLETE_4, 16s);
    }

    void ResetEncounter(bool wipeText)
    {
        if (wipeText)
            Talk(SAY_WIPE);

        ClearEncounterState();

        if (_instance)
            _instance->SetBossState(DATA_SPOILS_OF_PANDARIA, NOT_STARTED);
    }

    void ClearEncounterState()
    {
        _events.Reset();

        // Stone Statues belong to the massive mogu that raised them and outlive them
        std::list<Creature*> statues;
        me->GetCreatureListWithEntryInGrid(statues, NPC_STONE_STATUE, 200.0f);
        for (Creature* statue : statues)
            statue->DespawnOrUnsummon();

        if (_instance)
        {
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CLAW_OF_BURNING_ANGER);
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_STAFF_OF_RESONATING_WATER);
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLADE_OF_THE_HUNDRED_STEPS);
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GUSTING_BOMB_PERIODIC);
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SET_TO_BLOW_OVERRIDE);
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_UNSTABLE_DEFENSE_PERIODIC);
        }

        CloseAllGates();
        DisableAllCrates();

        for (uint8 room = 0; room < MAX_SPOILS_ROOMS; ++room)
            SetFrameEngaged(SpoilsOfPandariaRoom(room), false);

        _summons.DespawnAll();
        me->RemoveAllAreaTriggers();
        me->CombatStop(true);

        ResetVaultState();
        UpdateTimerWorldStates();
    }

    void StartBerserk()
    {
        _events.CancelEvent(EVENT_BERSERK);
        _events.CancelEvent(EVENT_UPDATE_TIMER);
        _events.ScheduleEvent(EVENT_BERSERK, 270s);
        _events.ScheduleEvent(EVENT_UPDATE_TIMER, 1s);
        UpdateTimerWorldStates();
    }

    void UpdateTimerWorldStates()
    {
        if (!_instance)
            return;

        Milliseconds left = _events.GetTimeUntilEvent(EVENT_BERSERK);
        if (left == Milliseconds::max())
        {
            _instance->DoUpdateWorldState(WORLDSTATE_SPOILS_OF_PANDARIA_TIMER, 0);
            _instance->DoUpdateWorldState(WORLDSTATE_SPOILS_OF_PANDARIA_TIMER_VISUAL, 0);
            return;
        }

        _instance->DoUpdateWorldState(WORLDSTATE_SPOILS_OF_PANDARIA_TIMER, int32(std::chrono::duration_cast<Seconds>(left).count()));
        _instance->DoUpdateWorldState(WORLDSTATE_SPOILS_OF_PANDARIA_TIMER_VISUAL, 1);
    }

    bool IsAnyPlayerInRooms() const
    {
        bool found = false;
        me->GetMap()->DoOnPlayers([&found](Player const* player)
        {
            if (!found && player->IsAlive() && !player->IsGameMaster() && IsInAnySpoilsRoom(player))
                found = true;
        });
        return found;
    }

    void CollectCrates()
    {
        for (GuidVector& crates : _crates)
            crates.clear();

        std::list<GameObject*> gameObjects;
        Trinity::AllGameObjectsWithEntryInRange check(me, 0, 200.0f);
        Trinity::GameObjectListSearcher<Trinity::AllGameObjectsWithEntryInRange> searcher(me, gameObjects, check);
        Cell::VisitGridObjects(me, searcher, 200.0f);

        for (GameObject* go : gameObjects)
        {
            if (GetCrateType(go->GetEntry()) == CRATE_NONE)
                continue;

            SpoilsOfPandariaRoom room = GetSpoilsRoom(go);
            if (room != SPOILS_ROOM_NONE)
                _crates[room].push_back(go->GetGUID());
        }
    }

    void EnableCrates(SpoilsOfPandariaRoom room)
    {
        for (ObjectGuid const& guid : _crates[room])
        {
            if (GameObject* crate = me->GetMap()->GetGameObject(guid))
            {
                me->CastSpell(crate->GetPosition(), SPELL_UNSTABLE_DEFENSE_RAY_CRATE, true);
                crate->RemoveFlag(GO_FLAG_INTERACT_COND);
            }
        }
    }

    void DisableAllCrates()
    {
        for (GuidVector const& crates : _crates)
        {
            for (ObjectGuid const& guid : crates)
            {
                if (GameObject* crate = me->GetMap()->GetGameObject(guid))
                {
                    crate->SetFlag(GO_FLAG_INTERACT_COND);
                    crate->RemoveFlag(GO_FLAG_IN_USE);
                    crate->SetLootState(GO_READY);
                    crate->SetGoState(GO_STATE_READY);
                }
            }
        }
    }

    void OpenGate(uint32 data)
    {
        if (_instance)
            if (GameObject* gate = _instance->GetGameObject(data))
                gate->SetGoState(GO_STATE_ACTIVE);
    }

    void CloseAllGates()
    {
        if (!_instance)
            return;

        for (uint32 data : SpoilsGateData)
            if (GameObject* gate = _instance->GetGameObject(data))
                gate->SetGoState(GO_STATE_READY);
    }

    void SpawnFramesAndLeverDummies()
    {
        // North and East are the mogu rooms, South and West the mantid rooms
        std::array<uint32, MAX_SPOILS_ROOMS> const frameEntries = { NPC_MOGU_SPOILS_1, NPC_MANTID_SPOILS_2, NPC_MANTID_SPOILS_1, NPC_MOGU_SPOILS_2 };

        for (uint8 i = 0; i < MAX_SPOILS_ROOMS; ++i)
        {
            if (Creature* frame = me->SummonCreature(frameEntries[i], me->GetPosition()))
            {
                frame->SetReactState(REACT_PASSIVE);
                frame->AddAura(SPELL_UNSTABLE_DEFENSE_POWER, frame);
                frame->SetPower(POWER_ALTERNATE_POWER, 0);
                _frameGuids[i] = frame->GetGUID();
            }

            if (GameObject* lever = GetSpoilsLever(me, SpoilsOfPandariaRoom(i)))
                if (Creature* dummy = me->SummonCreature(NPC_SPOILS_LEVER_DUMMY, lever->GetPosition()))
                    _leverDummyGuids[i] = dummy->GetGUID();
        }
    }

    void SpawnLiftHooks()
    {
        bool allHooks = me->GetMap()->Is25ManRaid();
        for (uint8 i = 0; i < SPOILS_LIFT_HOOK_COUNT; ++i)
        {
            if (i % 2 == 0 && !allHooks)
                continue;

            if (Creature* hook = me->SummonCreature(NPC_SPOILS_LIFT_HOOK, LiftHookPos[i]))
                hook->AI()->SetData(DATA_LIFT_HOOK_ROOM, uint32(LiftHookRoom[i]));
        }
    }

    void SetFrameEngaged(SpoilsOfPandariaRoom room, bool engage)
    {
        if (!_instance)
            return;

        if (Creature* frame = ObjectAccessor::GetCreature(*me, _frameGuids[room]))
            _instance->SendEncounterUnit(engage ? ENCOUNTER_FRAME_ENGAGE : ENCOUNTER_FRAME_DISENGAGE, frame);
    }

    void AddEnergy(SpoilsOfPandariaRoom room, int32 energy)
    {
        if (!IsSpoilsInProgress(me) || energy <= 0 || _energy[room] >= SPOILS_MAX_ENERGY)
            return;

        _energy[room] = std::min<int32>(_energy[room] + energy, SPOILS_MAX_ENERGY);

        if (Creature* frame = ObjectAccessor::GetCreature(*me, _frameGuids[room]))
            frame->SetPower(POWER_ALTERNATE_POWER, _energy[room]);

        if (_energy[room] >= SPOILS_MAX_ENERGY)
            if (Creature* dummy = ObjectAccessor::GetCreature(*me, _leverDummyGuids[room]))
                dummy->CastSpell(dummy, SPELL_UNSTABLE_DEFENSE_BEAM, true);
    }

    void UseLever(SpoilsOfPandariaRoom room)
    {
        if (!IsSpoilsInProgress(me) || _leverUsed[room] || _energy[room] < SPOILS_MAX_ENERGY)
            return;

        // Only the levers of the rooms of the current phase count
        if (IsFirstPhaseRoom(room) == _phaseTwo)
            return;

        _leverUsed[room] = true;

        if (Creature* dummy = ObjectAccessor::GetCreature(*me, _leverDummyGuids[room]))
            dummy->RemoveAurasDueToSpell(SPELL_UNSTABLE_DEFENSE_BEAM);

        if (IsFirstPhaseRoom(room))
        {
            if (_leverUsed[SPOILS_ROOM_NORTH] && _leverUsed[SPOILS_ROOM_SOUTH])
                StartPhaseTwo();
            else
                Talk(SAY_MODULE_1_HALF);
        }
        else
        {
            if (_leverUsed[SPOILS_ROOM_WEST] && _leverUsed[SPOILS_ROOM_EAST])
                CompleteEncounter();
            else
                Talk(SAY_MODULE_2_HALF);
        }
    }

    InstanceScript* _instance;
    EventMap _events;
    SummonList _summons;
    bool _phaseTwo;
    std::array<int32, MAX_SPOILS_ROOMS> _energy;
    std::array<bool, MAX_SPOILS_ROOMS> _leverUsed;
    std::array<ObjectGuid, MAX_SPOILS_ROOMS> _frameGuids;
    std::array<ObjectGuid, MAX_SPOILS_ROOMS> _leverDummyGuids;
    std::array<GuidVector, MAX_SPOILS_ROOMS> _crates;
};

// 72972 - Lift Hook: carries a player from its room back to the platform
struct npc_spoils_of_pandaria_lift_hook : public ScriptedAI
{
    npc_spoils_of_pandaria_lift_hook(Creature* creature) : ScriptedAI(creature), _room(SPOILS_ROOM_NONE), _ready(true)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        me->AddAura(SPELL_LIFT_HOOK, me);
        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_LIFT_HOOK_ROOM && data < MAX_SPOILS_ROOMS)
            _room = SpoilsOfPandariaRoom(data);
    }

    bool OnGossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);

        if (!_ready || _room == SPOILS_ROOM_NONE)
            return true;

        _ready = false;
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        player->NearTeleportTo(LiftEndPos[_room]);
        _events.ScheduleEvent(EVENT_LIFT_HOOK_READY, 10s);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_LIFT_HOOK_READY)
        {
            _ready = true;
            me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        }
    }

private:
    EventMap _events;
    SpoilsOfPandariaRoom _room;
    bool _ready;
};

// 73104 - Unstable Spark (heroic and mythic): sent to the other room when a crate mob dies, casts Supernova
struct npc_spoils_of_pandaria_unstable_spark : public ScriptedAI
{
    npc_spoils_of_pandaria_unstable_spark(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void Reset() override
    {
        DoCastSelf(SPELL_UNSTABLE_SPARK_VISUAL, true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_SUPERNOVA, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        me->DespawnOrUnsummon(2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_SUPERNOVA)
            DoCastSelf(SPELL_SUPERNOVA);
    }

private:
    EventMap _events;
};

// Common AI of everything released from a crate: two seconds passive, then engages the players of its own room only.
// On death it sends a ray to its room's lever, fills the room's energy and, in heroic, sends an Unstable Spark to the
// opposite room.
struct npc_spoils_of_pandaria_mobAI : public ScriptedAI
{
    explicit npc_spoils_of_pandaria_mobAI(Creature* creature) : ScriptedAI(creature), _summons(creature), _room(SPOILS_ROOM_NONE),
        _aggroDone(false), _aggroTimer(2s)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        _aggroDone = false;
        _aggroTimer = 2s;
        me->SetReactState(REACT_PASSIVE);

        if (_room == SPOILS_ROOM_NONE)
            _room = GetSpoilsRoom(me);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _room = GetSpoilsRoom(me);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return IsInSpoilsRoom(target, _room);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        if (me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        _summons.DespawnAll();
        me->RemoveAllAreaTriggers();

        if (CanIncreaseEnergy())
        {
            SendRayToLever();
            IncreaseEnergy();

            if (me->GetMap()->IsHeroicOrHigher())
                SendUnstableSpark();
        }

        me->DespawnOrUnsummon(10s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_aggroDone)
        {
            UpdateAggro(diff);
            return;
        }

        UpdateExtra(diff);

        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    virtual void ScheduleEvents() { }
    virtual void ExecuteEvent(uint32 /*eventId*/) { }
    virtual void UpdateExtra(uint32 /*diff*/) { }
    virtual bool CanIncreaseEnergy() const { return true; }

    SpoilsOfPandariaRoom GetRoom() const { return _room; }

    // A random player of the room farther than minDistance if there is one, else any player of the room
    Unit* SelectFarRoomTarget(float minDistance)
    {
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, PlayerInSpoilsRoomCheck(me, -minDistance, _room)))
            return target;
        return SelectTarget(SelectTargetMethod::Random, 0, PlayerInSpoilsRoomCheck(me, 0.0f, _room));
    }

    void CastOnRoomPlayersWithRole(uint32 spellId, ChrSpecializationRole role)
    {
        std::vector<Player*> players;
        me->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (player->IsAlive() && IsInSpoilsRoom(player, _room) && HasSpecRole(player, role))
                players.push_back(player);
        });

        for (Player* player : players)
            DoCast(player, spellId, true);
    }

    EventMap _events;
    SummonList _summons;

private:
    void UpdateAggro(uint32 diff)
    {
        _aggroTimer -= Milliseconds(diff);
        if (_aggroTimer > 0ms)
            return;

        // Nobody to fight in the room: wait instead of engaging the whole map and evading at once
        _aggroTimer = 2s;
        if (!IsAnyPlayerInMyRoom())
            return;

        _aggroDone = true;
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();
        ScheduleEvents();
    }

    bool IsAnyPlayerInMyRoom() const
    {
        bool found = false;
        SpoilsOfPandariaRoom room = _room;
        me->GetMap()->DoOnPlayers([&found, room](Player const* player)
        {
            if (!found && player->IsAlive() && !player->IsGameMaster() && IsInSpoilsRoom(player, room))
                found = true;
        });
        return found;
    }

    void IncreaseEnergy()
    {
        int32 energy = GetEnergyForMob(me->GetEntry());
        if (energy <= 0 || _room == SPOILS_ROOM_NONE)
            return;

        if (Creature* controller = GetSpoilsController(me))
            controller->AI()->SetData(uint32(DATA_SPOILS_ADD_ENERGY) + uint32(_room), uint32(energy));
    }

    void SendRayToLever()
    {
        if (GameObject* lever = GetSpoilsLever(me, _room))
            me->CastSpell(lever->GetPosition(), SPELL_UNSTABLE_DEFENSE_RAY_LEVER, true);
    }

    void SendUnstableSpark()
    {
        SpoilsOfPandariaRoom otherRoom = GetOtherSpoilsRoom(_room);
        if (otherRoom == SPOILS_ROOM_NONE)
            return;

        me->CastSpell(UnstableSparkPos[otherRoom], SPELL_UNSTABLE_SPARK_MISSILE, true);
    }

    SpoilsOfPandariaRoom _room;
    bool _aggroDone;
    Milliseconds _aggroTimer;
};

// 71380 - Animated Stone Mogu
struct npc_spoils_of_pandaria_animated_stone_mogu : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_animated_stone_mogu(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_HARDEN_FLESH, 3s, 7s);
        _events.ScheduleEvent(EVENT_EARTHEN_SHARD, 1s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_HARDEN_FLESH:
                DoCastSelf(SPELL_HARDEN_FLESH);
                _events.Repeat(3s, 7s);
                break;
            case EVENT_EARTHEN_SHARD:
                if (Unit* target = SelectFarRoomTarget(10.0f))
                    DoCast(target, SPELL_EARTHEN_SHARD);
                _events.Repeat(9s, 12s);
                break;
            default:
                break;
        }
    }
};

// 71382 - Burial Urn: does not move, keeps releasing Sparks of Life
struct npc_spoils_of_pandaria_burial_urn : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_burial_urn(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature)
    {
        SetCombatMovement(false);
    }

    void ScheduleEvents() override
    {
        DoCastSelf(SPELL_SPARK_OF_LIFE_PERIODIC, true);
    }
};

// 71433 - Spark of Life
struct npc_spoils_of_pandaria_spark_of_life : public ScriptedAI
{
    npc_spoils_of_pandaria_spark_of_life(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->AddAura(SPELL_SPARK_OF_LIFE_VISUAL, me);
        me->AddAura(SPELL_PULSATION, me);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(SPELL_NOVA, true);
        me->DespawnOrUnsummon(100ms);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71378 - Quilen Guardian: a pack of four fills the room's energy once, when the last one dies
struct npc_spoils_of_pandaria_quilen_guardian : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_quilen_guardian(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_QUILEN_GROUP && guid != me->GetGUID())
            _packGuids.push_back(guid);
    }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_CARNIVOROUS_BITE, 2s, 5s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId == EVENT_CARNIVOROUS_BITE)
        {
            DoCastVictim(SPELL_CARNIVOROUS_BITE);
            _events.Repeat(6s, 10s);
        }
    }

    bool CanIncreaseEnergy() const override
    {
        for (ObjectGuid const& guid : _packGuids)
            if (Creature* quilen = ObjectAccessor::GetCreature(*me, guid))
                if (quilen->IsAlive())
                    return false;
        return true;
    }

private:
    GuidVector _packGuids;
};

// 72223 - Quilen Guardians: what a lightweight mogu crate may hold, replaced at once by a pack of four Quilen Guardians
struct npc_spoils_of_pandaria_quilen_guardians : public ScriptedAI
{
    npc_spoils_of_pandaria_quilen_guardians(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetUninteractible(true);
        me->DespawnOrUnsummon(1s);

        Creature* controller = GetSpoilsController(me);
        if (!controller)
            return;

        float orientation = frand(0.0f, 2.0f * float(M_PI));
        std::array<Position, 4> const positions =
        {
            Position(me->GetPositionX() + 1.0f, me->GetPositionY() + 1.0f, me->GetPositionZ(), orientation),
            Position(me->GetPositionX() - 1.0f, me->GetPositionY() + 1.0f, me->GetPositionZ(), orientation),
            Position(me->GetPositionX() + 1.0f, me->GetPositionY() - 1.0f, me->GetPositionZ(), orientation),
            Position(me->GetPositionX() - 1.0f, me->GetPositionY() - 1.0f, me->GetPositionZ(), orientation)
        };

        std::vector<Creature*> pack;
        for (Position const& pos : positions)
            if (Creature* quilen = controller->SummonCreature(NPC_QUILEN_GUARDIAN, pos))
                pack.push_back(quilen);

        for (Creature* quilen : pack)
            for (Creature* other : pack)
                quilen->AI()->SetGUID(other->GetGUID(), DATA_QUILEN_GROUP);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71393 - Mogu Shadow Ritualist
struct npc_spoils_of_pandaria_mogu_shadow_ritualist : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_mogu_shadow_ritualist(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_FORBIDDEN_MAGIC, 5s);
        _events.ScheduleEvent(EVENT_TORMENT, 3s);
        _events.ScheduleEvent(EVENT_MOGU_RUNE_OF_POWER, 8s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_FORBIDDEN_MAGIC:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, PlayerInSpoilsRoomCheck(me, 8.0f, GetRoom())))
                    DoCast(target, SPELL_FORBIDDEN_MAGIC);
                _events.Repeat(10s);
                break;
            case EVENT_TORMENT:
                DoCastSelf(SPELL_TORMENT);
                break;
            case EVENT_MOGU_RUNE_OF_POWER:
                DoCastSelf(SPELL_MOGU_RUNE_OF_POWER);
                _events.Repeat(25s);
                break;
            default:
                break;
        }
    }
};

// 71395 - Modified Anima Golem
struct npc_spoils_of_pandaria_modified_anima_golem : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_modified_anima_golem(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature), _scrambleCount(0) { }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_MATTER_SCRAMBLE_COUNT)
        {
            _scrambleCount = data;
            _scrambleTargets.clear();
            _scrambleResolved = 0;
        }
    }

    // One call per Matter Scramble location; an empty guid means nobody stood there
    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != DATA_MATTER_SCRAMBLE_TARGET || !_scrambleCount)
            return;

        if (!guid.IsEmpty())
            _scrambleTargets.push_back(guid);

        if (++_scrambleResolved < _scrambleCount)
            return;

        // The players standing in the locations swap places
        std::vector<std::pair<Unit*, Position>> targets;
        for (ObjectGuid const& targetGuid : _scrambleTargets)
            if (Unit* target = ObjectAccessor::GetUnit(*me, targetGuid))
                if (target->IsInCombat())
                    targets.emplace_back(target, target->GetPosition());

        if (targets.size() > 1)
            for (std::size_t i = 0; i < targets.size(); ++i)
                targets[i].first->NearTeleportTo(targets[(i + 1) % targets.size()].second);

        _scrambleCount = 0;
        _scrambleResolved = 0;
        _scrambleTargets.clear();
    }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_CRIMSON_RECONSTITUTION, 4s);
        _events.ScheduleEvent(EVENT_CRIMSON_ACID, 20s);
        _events.ScheduleEvent(EVENT_MATTER_SCRAMBLE, 8s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_CRIMSON_RECONSTITUTION:
                DoCastSelf(SPELL_CRIMSON_RECONSTITUTION);
                _events.Repeat(25s);
                break;
            case EVENT_CRIMSON_ACID:
                DoCastSelf(SPELL_CRIMSON_ACID);
                _events.Repeat(20s);
                break;
            case EVENT_MATTER_SCRAMBLE:
                DoCastSelf(SPELL_MATTER_SCRAMBLE);
                _events.Repeat(25s);
                break;
            default:
                break;
        }
    }

private:
    uint32 _scrambleCount;
    uint32 _scrambleResolved = 0;
    GuidVector _scrambleTargets;
};

// 73723 Jun-Wei, 73724 Zu-Yin, 73725 Xiang-Lin, 71408 Kun-Da - massive mogu: one room-wide attack each, plus Return to Stone
struct npc_spoils_of_pandaria_massive_mogu : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_massive_mogu(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_STONE_STATUE)
        {
            npc_spoils_of_pandaria_mobAI::JustSummoned(summon);
            return;
        }

        // Statues are not despawned with their summoner; the controller clears them at the end of the event
        _statueGuids.push_back(summon->GetGUID());
        if (!me->HasAura(SPELL_STRENGTH_OF_THE_STONE))
            me->AddAura(SPELL_STRENGTH_OF_THE_STONE, me);

        if (me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_STONE_STATUE)
            RemoveStatue(summon->GetGUID());
        else
            npc_spoils_of_pandaria_mobAI::SummonedCreatureDespawn(summon);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() == NPC_STONE_STATUE)
            RemoveStatue(summon->GetGUID());
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_STONE_STATUE_COUNT)
            return uint32(_statueGuids.size());
        return 0;
    }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_MASSIVE_MOGU_AOE, me->GetEntry() == NPC_JUN_WEI ? 7s : 5s);
        _events.ScheduleEvent(EVENT_RETURN_TO_STONE, 4s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_MASSIVE_MOGU_AOE:
                DoCastSelf(GetRoomAttackSpell());
                _events.Repeat(15s);
                break;
            case EVENT_RETURN_TO_STONE:
                DoCastSelf(SPELL_RETURN_TO_STONE);
                _events.Repeat(15s);
                break;
            default:
                break;
        }
    }

private:
    uint32 GetRoomAttackSpell() const
    {
        switch (me->GetEntry())
        {
            case NPC_JUN_WEI:   return SPELL_SHADOW_VOLLEY;
            case NPC_ZU_YIN:    return SPELL_MOLTEN_FIST;
            case NPC_XIANG_LIN: return SPELL_JADE_TEMPEST;
            default:            return SPELL_FRACTURE;
        }
    }

    void RemoveStatue(ObjectGuid const& guid)
    {
        _statueGuids.erase(std::remove(_statueGuids.begin(), _statueGuids.end(), guid), _statueGuids.end());
    }

    GuidVector _statueGuids;
};

// 72535 - Stone Statue (Return to Stone)
struct npc_spoils_of_pandaria_stone_statue : public ScriptedAI
{
    npc_spoils_of_pandaria_stone_statue(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->AddAura(SPELL_RETURN_TO_STONE_SIT, me);
        _events.ScheduleEvent(EVENT_STATUE_AWAKEN, 1s);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ANIMATED_STRIKE, 3s, 7s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_STATUE_AWAKEN:
                    me->RemoveAurasDueToSpell(SPELL_RETURN_TO_STONE_SIT);
                    DoCastSelf(SPELL_RETURN_TO_STONE_AWAKEN);
                    break;
                case EVENT_ANIMATED_STRIKE:
                    if (me->IsInCombat())
                    {
                        // A frontal strike in a random direction
                        float orientation = frand(0.0f, 2.0f * float(M_PI));
                        me->SetFacingTo(orientation);
                        DoCastSelf(SPELL_ANIMATED_STRIKE);
                    }
                    _events.Repeat(10s, 20s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 71385 - Sri'thik Bombardier
struct npc_spoils_of_pandaria_srithik_bombardier : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_srithik_bombardier(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void Reset() override
    {
        npc_spoils_of_pandaria_mobAI::Reset();
        _bombPath.Clear();
    }

    // Gusting Bomb: a trail of wind from the bombardier to its target
    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == DATA_SPELL_PATH_TARGET)
            if (Unit* target = ObjectAccessor::GetUnit(*me, guid))
                _bombPath.Start(me, target, SPELL_GUSTING_BOMB_AT);
    }

    void JustDied(Unit* killer) override
    {
        npc_spoils_of_pandaria_mobAI::JustDied(killer);
        _bombPath.Clear();

        if (InstanceScript* instance = me->GetInstanceScript())
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GUSTING_BOMB_PERIODIC);
    }

    void UpdateExtra(uint32 diff) override
    {
        _bombPath.Update(me, diff);
    }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_GUSTING_BOMB, 4s);
        _events.ScheduleEvent(EVENT_THROW_EXPLOSIVES, 7s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_GUSTING_BOMB:
                DoCastSelf(SPELL_GUSTING_BOMB);
                _events.Repeat(10s);
                break;
            case EVENT_THROW_EXPLOSIVES:
                if (Unit* target = SelectFarRoomTarget(15.0f))
                    DoCast(target, SPELL_THROW_EXPLOSIVES);
                _events.Repeat(15s);
                break;
            default:
                break;
        }
    }

private:
    SpoilsSpellPath _bombPath;
};

// 71388 - Amber-Encased Kunchong: does not move
struct npc_spoils_of_pandaria_amber_encased_kunchong : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_amber_encased_kunchong(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature)
    {
        SetCombatMovement(false);
    }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_ENCAPSULATED_PHEROMONES, 4s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId == EVENT_ENCAPSULATED_PHEROMONES)
        {
            if (Unit* target = SelectFarRoomTarget(15.0f))
                DoCast(target, SPELL_ENCAPSULATED_PHEROMONES_AT);
            _events.Repeat(4s);
        }
    }
};

// 71383 - Kor'thik Warcaller
struct npc_spoils_of_pandaria_korthik_warcaller : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_korthik_warcaller(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_ENRAGE, 4s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId == EVENT_ENRAGE)
        {
            DoCastSelf(SPELL_ENRAGE);
            _events.Repeat(10s);
        }
    }
};

// 71397 - Zar'thik Amber Priest
struct npc_spoils_of_pandaria_zarthik_amber_priest : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_zarthik_amber_priest(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_MANTID_SWARM, 8s);
        _events.ScheduleEvent(EVENT_RESIDUE, 5s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_MANTID_SWARM:
                DoCastSelf(SPELL_MANTID_SWARM);
                _events.Repeat(35s);
                break;
            case EVENT_RESIDUE:
                DoCastSelf(SPELL_RESIDUE);
                _events.Repeat(18s);
                break;
            default:
                break;
        }
    }
};

// 71405 - Set'thik Wind Wielder
struct npc_spoils_of_pandaria_setthik_wind_wielder : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_setthik_wind_wielder(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_RAGE_OF_THE_EMPRESS, 3s);
        _events.ScheduleEvent(EVENT_WINDSTORM, 6s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_RAGE_OF_THE_EMPRESS:
                DoCastSelf(SPELL_RAGE_OF_THE_EMPRESS);
                _events.Repeat(18s);
                break;
            case EVENT_WINDSTORM:
                DoCastSelf(SPELL_WINDSTORM_AT);
                _events.Repeat(34s);
                break;
            default:
                break;
        }
    }
};

// 73948 Commander Ik'tal, 73949 Commander Na'kaz, 73951 Commander Tik, 71409 Commander Zak'tar - massive mantid
struct npc_spoils_of_pandaria_mantid_commander : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_mantid_commander(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_SET_TO_BLOW, 5s);
        _events.ScheduleEvent(EVENT_PHEROMONE_CLOUD, 5s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SET_TO_BLOW:
                DoCastSelf(SPELL_SET_TO_BLOW);
                _events.Repeat(28s);
                break;
            case EVENT_PHEROMONE_CLOUD:
                DoCastSelf(SPELL_PHEROMONE_CLOUD);
                break;
            default:
                break;
        }
    }
};

// 71427 - Ancient Brewmaster Spirit: its death arms the tanks of the room with Blade of the Hundred Steps
struct npc_spoils_of_pandaria_ancient_brewmaster_spirit : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_ancient_brewmaster_spirit(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void JustDied(Unit* killer) override
    {
        npc_spoils_of_pandaria_mobAI::JustDied(killer);
        CastOnRoomPlayersWithRole(SPELL_BLADE_OF_THE_HUNDRED_STEPS, ChrSpecializationRole::Tank);
    }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_KEG_TOSS, 5s);
        _events.ScheduleEvent(EVENT_BREATH_OF_FIRE, 9s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_KEG_TOSS:
                if (Unit* target = SelectFarRoomTarget(15.0f))
                    DoCast(target, SPELL_KEG_TOSS);
                _events.Repeat(10s);
                break;
            case EVENT_BREATH_OF_FIRE:
                DoCastVictim(SPELL_BREATH_OF_FIRE);
                _events.Repeat(18s);
                break;
            default:
                break;
        }
    }
};

// 71428 - Wise Mistweaver Spirit: its death arms the healers of the room with Staff of Resonating Water
struct npc_spoils_of_pandaria_wise_mistweaver_spirit : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_wise_mistweaver_spirit(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void Reset() override
    {
        npc_spoils_of_pandaria_mobAI::Reset();
        me->AddAura(SPELL_EMINENCE, me);
    }

    void JustDied(Unit* killer) override
    {
        npc_spoils_of_pandaria_mobAI::JustDied(killer);
        CastOnRoomPlayersWithRole(SPELL_STAFF_OF_RESONATING_WATER, ChrSpecializationRole::Healer);
    }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_GUSTING_CRANE_KICK, 8s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId == EVENT_GUSTING_CRANE_KICK)
        {
            PullRoomPlayers();
            DoCastSelf(SPELL_GUSTING_CRANE_KICK);
            _events.Repeat(25s);
        }
    }

private:
    // Gusting Crane Kick draws the players of the room in before the spin
    void PullRoomPlayers()
    {
        std::vector<Player*> players;
        SpoilsOfPandariaRoom room = GetRoom();
        me->GetMap()->DoOnPlayers([&players, room](Player* player)
        {
            if (player->IsAlive() && !player->IsGameMaster() && IsInSpoilsRoom(player, room))
                players.push_back(player);
        });

        for (Player* player : players)
        {
            float distance = me->GetExactDist2d(player);
            if (distance > 1.0f)
                player->GetMotionMaster()->MoveJump(me->GetPosition(), distance, 10.0f);
        }
    }
};

// 71430 - Nameless Windwalker Spirit: its death arms the damage dealers of the room with Claw of Burning Anger
struct npc_spoils_of_pandaria_nameless_windwalker_spirit : public npc_spoils_of_pandaria_mobAI
{
    npc_spoils_of_pandaria_nameless_windwalker_spirit(Creature* creature) : npc_spoils_of_pandaria_mobAI(creature) { }

    void Reset() override
    {
        npc_spoils_of_pandaria_mobAI::Reset();
        _blossomPath.Clear();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != EVENT_JUMP)
            return;

        // Landed at the end of Path of Blossoms
        me->SetReactState(REACT_AGGRESSIVE);
        DoCastAOE(SPELL_MASS_PARALYSIS, true);
    }

    void JustDied(Unit* killer) override
    {
        npc_spoils_of_pandaria_mobAI::JustDied(killer);
        _blossomPath.Clear();
        CastOnRoomPlayersWithRole(SPELL_CLAW_OF_BURNING_ANGER, ChrSpecializationRole::Dps);
    }

    void UpdateExtra(uint32 diff) override
    {
        _blossomPath.Update(me, diff);
    }

    void ScheduleEvents() override
    {
        _events.ScheduleEvent(EVENT_PATH_OF_BLOSSOMS, 8s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_PATH_OF_BLOSSOMS)
            return;

        _events.Repeat(25s);

        Unit* target = SelectFarRoomTarget(15.0f);
        if (!target)
            return;

        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        _blossomPath.Start(me, target, SPELL_PATH_OF_BLOSSOMS_AT);
        me->AddAura(SPELL_PATH_OF_BLOSSOMS_AURA, me);
        DoCast(target, SPELL_PATH_OF_BLOSSOMS_JUMP);
    }

private:
    SpoilsSpellPath _blossomPath;
};

// 220823 - Secured Stockpile of Pandaren Spoils (the console that starts the event)
struct go_spoils_of_pandaria_stockpile : public GameObjectAI
{
    go_spoils_of_pandaria_stockpile(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* /*player*/) override
    {
        if (!CanStart())
            return true;

        // Gossip menu 15814 is in no 7.3.5 dump: without it, using the console starts the event
        auto bounds = sObjectMgr->GetGossipMenuItemsMapBounds(me->GetGOInfo()->GetGossipMenuId());
        if (bounds.begin() != bounds.end())
            return false;

        Start();
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 /*gossipListId*/) override
    {
        CloseGossipMenuFor(player);
        if (CanStart())
            Start();
        return true;
    }

private:
    bool CanStart() const
    {
        InstanceScript* instance = me->GetInstanceScript();
        if (!instance)
            return false;

        EncounterState state = instance->GetBossState(DATA_SPOILS_OF_PANDARIA);
        return state != IN_PROGRESS && state != DONE;
    }

    void Start()
    {
        if (Creature* controller = GetSpoilsController(me))
            controller->AI()->DoAction(ACTION_SPOILS_START);
    }
};

// 221771, 221772, 221773, 221774 - Defense System Override levers
struct go_spoils_of_pandaria_lever : public GameObjectAI
{
    go_spoils_of_pandaria_lever(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* /*player*/) override
    {
        SpoilsOfPandariaRoom room = GetLeverRoom(me);
        if (room != SPOILS_ROOM_NONE)
            if (Creature* controller = GetSpoilsController(me))
                controller->AI()->DoAction(int32(ACTION_SPOILS_LEVER) + int32(room));

        // Let the lever play its use animation
        return false;
    }
};

// 144229 - Breaking (opening a crate)
class spell_spoils_of_pandaria_breaking : public SpellScript
{
    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        if (Player* player = caster->ToPlayer())
            if (player->IsGameMaster())
                return SPELL_CAST_OK;

        return IsSpoilsInProgress(caster) ? SPELL_CAST_OK : SPELL_FAILED_DONT_REPORT;
    }

    void HandleActivate(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        GameObject* crate = GetHitGObj();
        if (!crate || crate->GetGoState() == GO_STATE_ACTIVE)
            return;

        uint32 mobEntry = GetRandomCrateMob(GetCrateType(crate->GetEntry()));
        if (!mobEntry || GetSpoilsRoom(crate) == SPOILS_ROOM_NONE)
            return;

        Creature* controller = GetSpoilsController(GetCaster());
        if (!controller)
            return;

        crate->SetLootState(GO_ACTIVATED);
        crate->SetFlag(GO_FLAG_IN_USE);
        crate->SetGoState(GO_STATE_ACTIVE);

        controller->SummonCreature(mobEntry, crate->GetPosition());
    }

    void HandleOpenLock(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_spoils_of_pandaria_breaking::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_breaking::HandleActivate, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_breaking::HandleOpenLock, EFFECT_1, SPELL_EFFECT_OPEN_LOCK);
    }
};

// 145685 - Unstable Defense Systems (periodic)
class spell_spoils_of_pandaria_unstable_defense_systems : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNSTABLE_DEFENSE_DMG });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_UNSTABLE_DEFENSE_DMG, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_spoils_of_pandaria_unstable_defense_systems::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 142539 - Mantid Swarm
class spell_spoils_of_pandaria_mantid_swarm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MANTID_SWARM_SUMMON });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        for (uint8 i = 0; i < 3; ++i)
            caster->CastSpell(caster, SPELL_MANTID_SWARM_SUMMON, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_mantid_swarm::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 145786 - Residue, 145812 - Rage of the Empress: the dummy hits the allies around, the triggered spell does the work
class spell_spoils_of_pandaria_ally_dummy : public SpellScript
{
public:
    explicit spell_spoils_of_pandaria_ally_dummy(uint32 triggeredSpellId) : _triggeredSpellId(triggeredSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _triggeredSpellId });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), _triggeredSpellId, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_ally_dummy::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    uint32 _triggeredSpellId;
};

// 145996 - Set to Blow: puts the bombs (as many stacks as the effect value) on a random player of the room
class spell_spoils_of_pandaria_set_to_blow : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SET_TO_BLOW_OVERRIDE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster)
            return;

        if (Unit* target = SelectSpoilsRoomTarget(caster))
            caster->CastSpell(target, SPELL_SET_TO_BLOW_OVERRIDE, CastSpellExtraArgs(true).AddSpellMod(SPELLVALUE_AURA_STACK,
                std::max<int32>(GetEffectValue(), 1)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_set_to_blow::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 145987 - Set to Blow (on the player): the bombs left when it expires explode on the player
class spell_spoils_of_pandaria_set_to_blow_override : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SET_TO_BLOW_DMG });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        SpellInfo const* damageInfo = sSpellMgr->GetSpellInfo(SPELL_SET_TO_BLOW_DMG, target->GetMap()->GetDifficultyID());
        if (!damageInfo)
            return;

        int32 damage = damageInfo->GetEffect(EFFECT_0).CalcValue(target) * int32(GetStackAmount());
        target->CastSpell(target, SPELL_SET_TO_BLOW_DMG, CastSpellExtraArgs(true).AddSpellBP0(damage));
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_spoils_of_pandaria_set_to_blow_override::HandleRemove, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 146364 - Throw Bomb (granted by Set to Blow): places one bomb on the ground
class spell_spoils_of_pandaria_throw_bomb : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SET_TO_BLOW_OVERRIDE, SPELL_SET_TO_BLOW_AT });
    }

    void HandleBeforeCast()
    {
        GetCaster()->RemoveAuraFromStack(SPELL_SET_TO_BLOW_OVERRIDE);
    }

    void HandleMissile(SpellEffIndex effIndex)
    {
        // The triggered spell (145994) is not in 7.3.5: place the bomb area trigger directly
        PreventHitDefaultEffect(effIndex);

        if (WorldLocation const* dest = GetHitDest())
            GetCaster()->CastSpell(*dest, SPELL_SET_TO_BLOW_AT, true);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_spoils_of_pandaria_throw_bomb::HandleBeforeCast);
        OnEffectHit += SpellEffectFn(spell_spoils_of_pandaria_throw_bomb::HandleMissile, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }
};

// 146222 - Breath of Fire: burns the target, and disorients it when it is soaked by Keg Toss
class spell_spoils_of_pandaria_breath_of_fire : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BREATH_OF_FIRE_DMG, SPELL_BREATH_OF_FIRE_CONFUSE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        caster->CastSpell(target, SPELL_BREATH_OF_FIRE_DMG, true);
        if (target->HasAura(SPELL_KEG_TOSS_DMG))
            caster->CastSpell(target, SPELL_BREATH_OF_FIRE_CONFUSE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_breath_of_fire::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 146189 - Eminence: the Mistweaver heals itself for 150% of the damage it deals
class spell_spoils_of_pandaria_eminence : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EMINENCE_HEAL });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* actor = eventInfo.GetActor();
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!actor || !damageInfo || !damageInfo->GetDamage())
            return;

        actor->CastSpell(actor, SPELL_EMINENCE_HEAL, CastSpellExtraArgs(true).AddSpellBP0(int32(damageInfo->GetDamage() * 3 / 2)));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_spoils_of_pandaria_eminence::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 148515 - Shadow Volley, 148518 - Molten Fist, 148582 - Jade Tempest, 148513 - Fracture: the damage spell hits every
// player of the caster's room within 50 yards for the value of the dummy effect
class spell_spoils_of_pandaria_massive_mogu_aoe : public SpellScript
{
public:
    explicit spell_spoils_of_pandaria_massive_mogu_aoe(uint32 damageSpellId) : _damageSpellId(damageSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _damageSpellId });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        SpoilsOfPandariaRoom room = GetSpoilsRoom(caster);
        int32 damage = GetEffectValue();

        std::list<Player*> players;
        caster->GetPlayerListInGrid(players, 50.0f);
        for (Player* player : players)
            if (!player->IsGameMaster() && IsInSpoilsRoom(player, room))
                caster->CastSpell(player, _damageSpellId, CastSpellExtraArgs(true).AddSpellBP0(damage));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_massive_mogu_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    uint32 _damageSpellId;
};

// 146824 - Unstable Spark (missile to the other room): the stockpile summons the spark where it lands
class spell_spoils_of_pandaria_unstable_spark : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNSTABLE_SPARK_SUMMON });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        WorldLocation const* dest = GetHitDest();
        if (!dest)
            return;

        if (Creature* controller = GetSpoilsController(GetCaster()))
            controller->CastSpell(*dest, SPELL_UNSTABLE_SPARK_SUMMON, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_spoils_of_pandaria_unstable_spark::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 146068 - Blade of the Hundred Steps
class spell_spoils_of_pandaria_blade_of_the_hundred_steps : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BLADE_OF_THE_HUNDRED_STEPS_DMG });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* actor = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();
        if (actor && target)
            actor->CastSpell(target, SPELL_BLADE_OF_THE_HUNDRED_STEPS_DMG, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_spoils_of_pandaria_blade_of_the_hundred_steps::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 145712 - Gusting Bomb: hits a random player of the room and lays a trail of wind towards it
class spell_spoils_of_pandaria_gusting_bomb : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GUSTING_BOMB_DMG, SPELL_GUSTING_BOMB_AT });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster)
            return;

        if (Unit* target = SelectSpoilsRoomTarget(caster))
        {
            caster->CastSpell(target, SPELL_GUSTING_BOMB_DMG, true);
            caster->AI()->SetGUID(target->GetGUID(), DATA_SPELL_PATH_TARGET);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_gusting_bomb::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 145715 - Gusting Bomb (standing in the trail)
class spell_spoils_of_pandaria_gusting_bomb_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GUSTING_BOMB_PERIODIC_DMG });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_GUSTING_BOMB_PERIODIC_DMG, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_spoils_of_pandaria_gusting_bomb_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 142694 - Spark of Life (Burial Urn): throws a spark at a random point 5 yards around
class spell_spoils_of_pandaria_spark_of_life_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SPARK_OF_LIFE_MISSILE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        Unit* owner = GetTarget();
        float angle = frand(0.0f, 2.0f * float(M_PI));
        float dist = owner->GetCombatReach() + 5.0f;
        Position pos(owner->GetPositionX() + dist * std::cos(angle), owner->GetPositionY() + dist * std::sin(angle), owner->GetPositionZ());
        owner->CastSpell(pos, SPELL_SPARK_OF_LIFE_MISSILE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_spoils_of_pandaria_spark_of_life_periodic::HandlePeriodic, EFFECT_0,
            SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 142695 - Spark of Life (missile): its triggered spell (142696) is not in 7.3.5, summon the spark directly
class spell_spoils_of_pandaria_spark_of_life_missile : public SpellScript
{
    void HandleMissile(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* caster = GetCaster();
        WorldLocation const* dest = GetHitDest();
        if (!dest || !caster->IsInCombat())
            return;

        caster->SummonCreature(NPC_SPARK_OF_LIFE, *dest, TEMPSUMMON_CORPSE_DESPAWN);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_spoils_of_pandaria_spark_of_life_missile::HandleMissile, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }
};

// 144922 - Harden Flesh, 142934 - Torment, 145489 - Return to Stone: a self-cast dummy that hits a random player of the room
class spell_spoils_of_pandaria_random_room_player : public SpellScript
{
public:
    explicit spell_spoils_of_pandaria_random_room_player(uint32 triggeredSpellId) : _triggeredSpellId(triggeredSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _triggeredSpellId });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster)
            return;

        if (Unit* target = SelectSpoilsRoomTarget(caster))
            caster->CastSpell(target, _triggeredSpellId, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_random_room_player::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    uint32 _triggeredSpellId;
};

// 142942 - Torment (jump): the Ritualist applies the damage aura on the target
class spell_spoils_of_pandaria_torment_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TORMENT_DMG });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* originalCaster = GetOriginalCaster())
            originalCaster->CastSpell(GetHitUnit(), SPELL_TORMENT_DMG, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_torment_dummy::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 142983 - Torment: damage grows with every tick; dispelling it makes it jump to another player of the room
class spell_spoils_of_pandaria_torment_damage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TORMENT_DUMMY });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !caster->IsInCombat() || !target->IsInCombat())
        {
            Remove();
            return;
        }

        SpellNonMeleeDamage damageInfo(caster, target, GetSpellInfo(), GetAura()->GetSpellVisual(), GetSpellInfo()->SchoolMask, GetAura()->GetCastId());
        damageInfo.periodicLog = true;
        damageInfo.damage = uint32(std::max<int32>(aurEff->GetAmount(), 0)) * aurEff->GetTickNumber();
        caster->DealSpellDamage(&damageInfo, false);
        caster->SendSpellNonMeleeDamageLog(&damageInfo);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_ENEMY_SPELL)
            return;

        Unit* target = GetTarget();
        Creature* caster = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (!caster || !caster->IsAlive() || !caster->IsInCombat())
            return;

        if (Unit* newTarget = SelectSpoilsRoomTarget(caster, 0.0f, target))
            target->CastSpell(newTarget, SPELL_TORMENT_DUMMY, CastSpellExtraArgs(true).SetOriginalCaster(caster->GetGUID()));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_spoils_of_pandaria_torment_damage::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectRemove += AuraEffectRemoveFn(spell_spoils_of_pandaria_torment_damage::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 145461 - Mogu Rune of Power, 142947 - Crimson Reconstitution: placed under one ally of the same room (the caster if alone)
class spell_spoils_of_pandaria_room_ally_areatrigger : public SpellScript
{
public:
    explicit spell_spoils_of_pandaria_room_ally_areatrigger(uint32 areaTriggerSpellId) : _areaTriggerSpellId(areaTriggerSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _areaTriggerSpellId });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        SpoilsOfPandariaRoom room = GetSpoilsRoom(caster);
        targets.remove_if([caster, room](WorldObject const* target)
        {
            return target == caster || GetSpoilsRoom(target) != room;
        });

        if (targets.empty())
            targets.push_back(caster);
        else
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), _areaTriggerSpellId, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_spoils_of_pandaria_room_ally_areatrigger::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_room_ally_areatrigger::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    uint32 _areaTriggerSpellId;
};

// 145288 - Matter Scramble: on expiry two locations at players of the room scramble; a location without a player explodes
class spell_spoils_of_pandaria_matter_scramble : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MATTER_SCRAMBLE_AOE, SPELL_MATTER_SCRAMBLE_DMG });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Creature* golem = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (!golem || !golem->IsAlive() || !golem->IsInCombat())
            return;

        uint32 const locations = 2;
        std::list<Unit*> targets;
        golem->AI()->SelectTargetList(targets, locations, SelectTargetMethod::Random, 0, PlayerInSpoilsRoomCheck(golem, 0.0f, GetSpoilsRoom(golem)));

        golem->AI()->SetData(DATA_MATTER_SCRAMBLE_COUNT, uint32(targets.size()));
        for (Unit* target : targets)
            golem->CastSpell(target, SPELL_MATTER_SCRAMBLE_AOE, true);

        for (std::size_t i = targets.size(); i < locations; ++i)
            golem->CastSpell(golem, SPELL_MATTER_SCRAMBLE_DMG, true);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_spoils_of_pandaria_matter_scramble::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 145369 - Matter Scramble (location): reports the player standing in it to the golem, explodes when nobody does
class spell_spoils_of_pandaria_matter_scramble_location : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MATTER_SCRAMBLE_DMG });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
        if (targets.empty())
            _noTarget = true;
        else
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* caster = GetCaster()->ToCreature())
            caster->AI()->SetGUID(GetHitUnit()->GetGUID(), DATA_MATTER_SCRAMBLE_TARGET);
    }

    void HandleAfterCast()
    {
        if (!_noTarget)
            return;

        Unit* caster = GetCaster();
        if (WorldLocation const* dest = GetExplTargetDest())
            caster->CastSpell(*dest, SPELL_MATTER_SCRAMBLE_DMG, true);

        if (Creature* creature = caster->ToCreature())
            creature->AI()->SetGUID(ObjectGuid::Empty, DATA_MATTER_SCRAMBLE_TARGET);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_spoils_of_pandaria_matter_scramble_location::FilterTargets, EFFECT_0,
            TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_matter_scramble_location::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_spoils_of_pandaria_matter_scramble_location::HandleAfterCast);
    }

    bool _noTarget = false;
};

// 148762 - Pheromone Cloud
class spell_spoils_of_pandaria_pheromone_cloud : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PHEROMONE_CLOUD_DMG });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Creature* owner = GetTarget()->ToCreature();
        if (!owner || !owner->IsInCombat())
            return;

        std::list<Unit*> targets;
        owner->AI()->SelectTargetList(targets, 25, SelectTargetMethod::Random, 0, PlayerInSpoilsRoomCheck(owner, 0.0f, GetSpoilsRoom(owner)));
        for (Unit* target : targets)
            owner->CastSpell(target, SPELL_PHEROMONE_CLOUD_DMG, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_spoils_of_pandaria_pheromone_cloud::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 145514 - Return to Stone: raises a Stone Statue where it hits
class spell_spoils_of_pandaria_return_to_stone_damage : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->SummonCreature(NPC_STONE_STATUE, GetHitUnit()->GetPosition());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_spoils_of_pandaria_return_to_stone_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 145998 - Strength of the Stone: damage bonus per living Stone Statue of the caster
class spell_spoils_of_pandaria_strength_of_the_stone : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Creature* owner = GetTarget()->ToCreature();
        if (!owner || !owner->IsAIEnabled())
            return;

        uint32 statues = owner->AI()->GetData(DATA_STONE_STATUE_COUNT);
        if (!statues)
        {
            Remove();
            return;
        }

        if (AuraEffect* bonus = GetEffect(EFFECT_0))
        {
            int32 amount = bonus->GetBaseAmount() * int32(statues);
            if (bonus->GetAmount() != amount)
                bonus->ChangeAmount(amount);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_spoils_of_pandaria_strength_of_the_stone::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 145687 - Unstable Defense Systems (areatrigger 1295 around the stockpile)
struct at_spoils_of_pandaria_unstable_defense_systems : public AreaTriggerAI
{
    explicit at_spoils_of_pandaria_unstable_defense_systems(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (unit->IsPlayer())
                caster->AddAura(SPELL_UNSTABLE_DEFENSE_PERIODIC, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_UNSTABLE_DEFENSE_PERIODIC);
    }
};

// Area triggers that arm after a delay: units already inside when they arm are handled too (the reference only reacted
// to units entering after the delay).
struct at_spoils_of_pandaria_delayed : public AreaTriggerAI
{
    at_spoils_of_pandaria_delayed(AreaTrigger* areatrigger, uint32 armDelay) : AreaTriggerAI(areatrigger), _armDelay(armDelay), _armed(false) { }

    void OnUpdate(uint32 /*diff*/) override
    {
        if (_armed || at->GetTimeSinceCreated() < _armDelay)
            return;

        _armed = true;

        std::vector<Unit*> inside;
        for (ObjectGuid const& guid : at->GetInsideUnits())
            if (Unit* unit = ObjectAccessor::GetUnit(*at, guid))
                inside.push_back(unit);

        for (Unit* unit : inside)
        {
            if (at->GetDuration() <= 0)
                break;
            OnArmedUnitInside(unit);
        }
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (_armed && at->GetDuration() > 0)
            OnArmedUnitInside(unit);
    }

protected:
    virtual void OnArmedUnitInside(Unit* unit) = 0;

private:
    uint32 _armDelay;
    bool _armed;
};

// 146255 - Path of Blossoms (areatrigger 1225): explodes under the first enemy after 2 seconds
struct at_spoils_of_pandaria_path_of_blossoms : public at_spoils_of_pandaria_delayed
{
    explicit at_spoils_of_pandaria_path_of_blossoms(AreaTrigger* areatrigger) : at_spoils_of_pandaria_delayed(areatrigger, 2000) { }

    void OnArmedUnitInside(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsValidAttackTarget(unit))
            return;

        caster->CastSpell(at->GetPosition(), SPELL_PATH_OF_BLOSSOMS_DMG, true);
        at->SetDuration(0);
    }
};

// 146365 - Set to Blow bomb (areatrigger 1228): a player stepping on it after 3 seconds sets it off; an exploding bomb
// sets off the others within 9 yards
struct at_spoils_of_pandaria_set_to_blow : public at_spoils_of_pandaria_delayed
{
    explicit at_spoils_of_pandaria_set_to_blow(AreaTrigger* areatrigger) : at_spoils_of_pandaria_delayed(areatrigger, 3000) { }

    void OnArmedUnitInside(Unit* unit) override
    {
        // The explosion itself is in OnRemove (the reference exploded twice: on contact and on removal)
        if (unit->IsPlayer())
            at->SetDuration(0);
    }

    void OnRemove() override
    {
        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        caster->CastSpell(at->GetPosition(), SPELL_SET_TO_BLOW_DMG, true);

        std::list<AreaTrigger*> bombs;
        BombCheck check(at);
        Trinity::AreaTriggerListSearcher<BombCheck> searcher(at, bombs, check);
        Cell::VisitAllObjects(at, searcher, 9.0f);
        for (AreaTrigger* bomb : bombs)
            bomb->SetDuration(0);
    }

private:
    struct BombCheck
    {
        explicit BombCheck(AreaTrigger const* source) : _source(source) { }

        bool operator()(AreaTrigger const* other) const
        {
            return other != _source && other->GetSpellId() == SPELL_SET_TO_BLOW_AT && other->GetDuration() > 0
                && _source->IsWithinDist(other, 9.0f);
        }

    private:
        AreaTrigger const* _source;
    };
};

// 145286 - Windstorm (areatrigger 1204): hurts enemies inside once it has formed (3 seconds)
struct at_spoils_of_pandaria_windstorm : public at_spoils_of_pandaria_delayed
{
    explicit at_spoils_of_pandaria_windstorm(AreaTrigger* areatrigger) : at_spoils_of_pandaria_delayed(areatrigger, 3000) { }

    void OnArmedUnitInside(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_WINDSTORM_DMG, true);
    }
};

// 146180 - Gusting Crane Kick (areatrigger 1222): the Mistweaver spins, hitting every second
struct at_spoils_of_pandaria_gusting_crane_kick : public AreaTriggerAI
{
    explicit at_spoils_of_pandaria_gusting_crane_kick(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _timer(100ms) { }

    void OnUpdate(uint32 diff) override
    {
        _timer -= Milliseconds(diff);
        if (_timer > 0ms)
            return;

        _timer = 1s;
        if (Unit* caster = at->GetCaster())
        {
            caster->CastSpell(caster, SPELL_GUSTING_CRANE_KICK_DMG, true);
            caster->CastSpell(caster, SPELL_GUSTING_CRANE_KICK_VISUAL, true);
        }
    }

private:
    Milliseconds _timer;
};

// Area triggers that keep an aura on the units inside: 145285 Encapsulated Pheromones (1314), 145714 Gusting Bomb (1201),
// 145460 Mogu Rune of Power (1158), 145270 Crimson Reconstitution (1163)
struct at_spoils_of_pandaria_aura_zone : public AreaTriggerAI
{
    at_spoils_of_pandaria_aura_zone(AreaTrigger* areatrigger, uint32 auraId) : AreaTriggerAI(areatrigger), _auraId(auraId) { }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (caster && Accepts(caster, unit))
            caster->AddAura(_auraId, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(_auraId, at->GetCasterGuid());
    }

protected:
    virtual bool Accepts(Unit* caster, Unit* unit) const = 0;

private:
    uint32 _auraId;
};

struct at_spoils_of_pandaria_encapsulated_pheromones : public at_spoils_of_pandaria_aura_zone
{
    explicit at_spoils_of_pandaria_encapsulated_pheromones(AreaTrigger* areatrigger)
        : at_spoils_of_pandaria_aura_zone(areatrigger, SPELL_ENCAPSULATED_PHEROMONES_AURA) { }

    bool Accepts(Unit* caster, Unit* unit) const override { return caster->IsValidAttackTarget(unit); }
};

struct at_spoils_of_pandaria_gusting_bomb : public at_spoils_of_pandaria_aura_zone
{
    explicit at_spoils_of_pandaria_gusting_bomb(AreaTrigger* areatrigger) : at_spoils_of_pandaria_aura_zone(areatrigger, SPELL_GUSTING_BOMB_PERIODIC) { }

    bool Accepts(Unit* /*caster*/, Unit* unit) const override { return unit->IsPlayer(); }
};

struct at_spoils_of_pandaria_mogu_rune_of_power : public at_spoils_of_pandaria_aura_zone
{
    explicit at_spoils_of_pandaria_mogu_rune_of_power(AreaTrigger* areatrigger)
        : at_spoils_of_pandaria_aura_zone(areatrigger, SPELL_MOGU_RUNE_OF_POWER_AURA) { }

    bool Accepts(Unit* caster, Unit* unit) const override { return caster->IsInCombat() && !unit->IsPlayer(); }
};

struct at_spoils_of_pandaria_crimson_reconstitution : public at_spoils_of_pandaria_aura_zone
{
    explicit at_spoils_of_pandaria_crimson_reconstitution(AreaTrigger* areatrigger)
        : at_spoils_of_pandaria_aura_zone(areatrigger, SPELL_CRIMSON_RECONSTITUTION_HEAL) { }

    bool Accepts(Unit* caster, Unit* unit) const override { return caster->IsInCombat() && caster->IsFriendlyTo(unit); }
};

void AddSC_boss_spoils_of_pandaria()
{
    // Encounter
    RegisterSiegeOfOrgrimmarCreatureAI(npc_secured_stockpile_of_pandaren_spoils);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_lift_hook);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_unstable_spark);
    RegisterSiegeOfOrgrimmarGameObjectAI(go_spoils_of_pandaria_stockpile);
    RegisterSiegeOfOrgrimmarGameObjectAI(go_spoils_of_pandaria_lever);
    RegisterSpellScript(spell_spoils_of_pandaria_breaking);
    RegisterSpellScript(spell_spoils_of_pandaria_unstable_defense_systems);
    RegisterSpellScript(spell_spoils_of_pandaria_unstable_spark);
    RegisterAreaTriggerAI(at_spoils_of_pandaria_unstable_defense_systems);

    // Mogu crates
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_animated_stone_mogu);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_burial_urn);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_spark_of_life);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_quilen_guardian);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_quilen_guardians);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_mogu_shadow_ritualist);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_modified_anima_golem);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_massive_mogu);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_stone_statue);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_random_room_player, "spell_spoils_of_pandaria_harden_flesh", SPELL_HARDEN_FLESH_DMG);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_random_room_player, "spell_spoils_of_pandaria_torment", SPELL_TORMENT_DUMMY);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_random_room_player, "spell_spoils_of_pandaria_return_to_stone", SPELL_RETURN_TO_STONE_DMG);
    RegisterSpellScript(spell_spoils_of_pandaria_spark_of_life_periodic);
    RegisterSpellScript(spell_spoils_of_pandaria_spark_of_life_missile);
    RegisterSpellScript(spell_spoils_of_pandaria_torment_dummy);
    RegisterSpellScript(spell_spoils_of_pandaria_torment_damage);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_room_ally_areatrigger, "spell_spoils_of_pandaria_mogu_rune_of_power",
        SPELL_MOGU_RUNE_OF_POWER_AT);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_room_ally_areatrigger, "spell_spoils_of_pandaria_crimson_reconstitution",
        SPELL_CRIMSON_RECONSTITUTION_AT);
    RegisterSpellScript(spell_spoils_of_pandaria_matter_scramble);
    RegisterSpellScript(spell_spoils_of_pandaria_matter_scramble_location);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_massive_mogu_aoe, "spell_spoils_of_pandaria_shadow_volley", SPELL_SHADOW_VOLLEY_DMG);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_massive_mogu_aoe, "spell_spoils_of_pandaria_molten_fist", SPELL_MOLTEN_FIST_DMG);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_massive_mogu_aoe, "spell_spoils_of_pandaria_jade_tempest", SPELL_JADE_TEMPEST_DMG);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_massive_mogu_aoe, "spell_spoils_of_pandaria_fracture", SPELL_FRACTURE_DMG);
    RegisterSpellScript(spell_spoils_of_pandaria_return_to_stone_damage);
    RegisterSpellScript(spell_spoils_of_pandaria_strength_of_the_stone);
    RegisterAreaTriggerAI(at_spoils_of_pandaria_mogu_rune_of_power);
    RegisterAreaTriggerAI(at_spoils_of_pandaria_crimson_reconstitution);

    // Mantid crates
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_srithik_bombardier);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_amber_encased_kunchong);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_korthik_warcaller);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_zarthik_amber_priest);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_setthik_wind_wielder);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_mantid_commander);
    RegisterSpellScript(spell_spoils_of_pandaria_mantid_swarm);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_ally_dummy, "spell_spoils_of_pandaria_residue", SPELL_RESIDUE_HEAL);
    RegisterSpellScriptWithArgs(spell_spoils_of_pandaria_ally_dummy, "spell_spoils_of_pandaria_rage_of_the_empress", SPELL_RAGE_OF_THE_EMPRESS_AURA);
    RegisterSpellScript(spell_spoils_of_pandaria_set_to_blow);
    RegisterSpellScript(spell_spoils_of_pandaria_set_to_blow_override);
    RegisterSpellScript(spell_spoils_of_pandaria_throw_bomb);
    RegisterSpellScript(spell_spoils_of_pandaria_gusting_bomb);
    RegisterSpellScript(spell_spoils_of_pandaria_gusting_bomb_periodic);
    RegisterSpellScript(spell_spoils_of_pandaria_pheromone_cloud);
    RegisterAreaTriggerAI(at_spoils_of_pandaria_set_to_blow);
    RegisterAreaTriggerAI(at_spoils_of_pandaria_windstorm);
    RegisterAreaTriggerAI(at_spoils_of_pandaria_encapsulated_pheromones);
    RegisterAreaTriggerAI(at_spoils_of_pandaria_gusting_bomb);

    // Pandaren relics
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_ancient_brewmaster_spirit);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_wise_mistweaver_spirit);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_spoils_of_pandaria_nameless_windwalker_spirit);
    RegisterSpellScript(spell_spoils_of_pandaria_breath_of_fire);
    RegisterSpellScript(spell_spoils_of_pandaria_eminence);
    RegisterSpellScript(spell_spoils_of_pandaria_blade_of_the_hundred_steps);
    RegisterAreaTriggerAI(at_spoils_of_pandaria_path_of_blossoms);
    RegisterAreaTriggerAI(at_spoils_of_pandaria_gusting_crane_kick);
}
