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

#ifndef _Dragon_Soul_h__
#define _Dragon_Soul_h__

#include "CreatureAIImpl.h"
#include "Position.h"

constexpr char const* DataHeader = "DS";
constexpr char const* DSScriptName = "instance_dragon_soul";

constexpr uint32 const EncounterCount = 8;

enum DSDataTypes
{
    // Encounters
    BOSS_MORCHOK                = 0,
    BOSS_WARLORD_ZONOZZ         = 1,
    BOSS_YORSAHJ_THE_UNSLEEPING = 2,
    BOSS_HAGARA_THE_STORMBINDER = 3,
    BOSS_ULTRAXION              = 4,
    BOSS_WARMASTER_BLACKHORN    = 5,
    BOSS_SPINE_OF_DEATHWING     = 6,
    BOSS_MADNESS_OF_DEATHWING   = 7,

    // Tracked creatures
    DATA_KOHCROM,
    DATA_DEATHWING,
    DATA_SKY_CAPTAIN_SWAYZE,
    DATA_KAANU_REEVS,
    DATA_ALEXSTRASZA_DRAGON,
    DATA_NOZDORMU_DRAGON,
    DATA_YSERA_DRAGON,
    DATA_KALECGOS_DRAGON,
    DATA_THRALL_MAELSTROM,
    DATA_TRAVEL_TO_DECK,
    DATA_TRAVEL_TO_MAELSTROM,

    // Tracked gameobjects
    DATA_ALLIANCE_SHIP,
    DATA_BACK_PLATE_1,
    DATA_BACK_PLATE_2,
    DATA_BACK_PLATE_3,

    // Values
    DATA_HAGARA_EVENT,          // trash before Hagara cleared
    DATA_ALL_HEROIC             // every encounter so far was killed on heroic
};

enum DSMapObjIds
{
    // Spine of Deathwing
    /*
    * Data Values:
    * 1, 0, 60,  0, 0, 0  -- Talk
    * 1, 0, 213, 0, 0, 0  -- Scream in Agony
    */
    MAP_OBJ_ID_SPINE_OF_DEATHWING_HEAD  = 6574436,

    // Warmaster Blackhorn
    /*
    * Data Values:
    * 1, 1, [(0 - 100)], 0, 0, 0 -- Skybox cloud speed
    */
    MAP_OBJ_ID_SKYFIRE_SKYBOX           = 6858573
};

enum DSCreatureIds
{
    // Bosses
    NPC_MORCHOK                     = 55265,
    NPC_KOHCROM                     = 57773,
    NPC_YORSAHJ                     = 55312,
    NPC_ZONOZZ                      = 55308,
    NPC_HAGARA                      = 55689,
    NPC_ULTRAXION                   = 55294,
    NPC_BLACKHORN                   = 56427,
    NPC_GORIONA                     = 56781,
    NPC_SPINE_OF_DEATHWING          = 53879,
    NPC_DEATHWING                   = 56173,    // Madness of Deathwing

    // Warmaster Blackhorn
    NPC_SKYFIRE                     = 56598,
    NPC_TWILIGHT_ASSAULT_DRAKE_1    = 56855,
    NPC_TWILIGHT_ASSAULT_DRAKE_2    = 56587,
    NPC_TWILIGHT_ELITE_DREADBLADE   = 56854,
    NPC_TWILIGHT_ELITE_SLAYER       = 56848,
    NPC_TWILIGHT_INFILTRATOR        = 56922,
    NPC_TWILIGHT_SAPPER             = 56923,
    NPC_TWILIGHT_FLAMES             = 57268,
    NPC_MASSIVE_EXPLOSION           = 57297,

    // Spine of Deathwing
    NPC_SPINE_SPAWNER               = 53888,
    NPC_SPINE_CORRUPTED_BLOOD       = 53889,
    NPC_SPINE_HIDEOUS_AMALGAMATION  = 53890,
    NPC_SPINE_CORRUPTION            = 53891,
    NPC_SPINE_BURNING_TENDONS_LEFT  = 56341,
    NPC_SPINE_BURNING_TENDONS_RIGHT = 56575,

    // Wyrmrest Accord siege
    NPC_TARGET_DUMMY                = 56126,
    NPC_HARBRINGER_OF_TWILIGHT      = 55969,
    NPC_HARBRINGER_OF_DESTRUCTION   = 55967,
    NPC_FORCE_OF_DESTRUCTION        = 56143,
    NPC_PORTENT_OF_TWILIGHT         = 56144,
    NPC_ARCANE_WARDEN               = 56141,
    NPC_CHAMPION_OF_LIFE            = 55911,
    NPC_CHAMPION_OF_MAGIC           = 55912,
    NPC_CHAMPION_OF_TIME            = 55913,
    NPC_CHAMPION_OF_EMERALD_DREAM   = 55914,
    NPC_DEATHWING_TOWER             = 55971,

    // Teleporters and event npcs
    NPC_NETHESTRASZ                 = 57287,
    NPC_EIENDORMI                   = 57288,
    NPC_VALEERA                     = 57289,
    NPC_TRAVEL_TO_WYRMREST_TEMPLE   = 57328,
    NPC_TRAVEL_TO_WYRMREST_BASE     = 57882,
    NPC_TRAVEL_TO_WYRMREST_SUMMIT   = 57379,
    NPC_TRAVEL_TO_EYE_OF_ETERNITY   = 57377,
    NPC_TRAVEL_TO_MAELSTORM         = 57443,
    NPC_TRAVEL_TO_DECK              = 57378,
    NPC_SKY_CAPTAIN_SWAYZE          = 55870,
    NPC_KAANU_REEVS                 = 55891,
    NPC_YSERA_THE_AWAKENED          = 56665,
    NPC_ALEXTRASZA_THE_LIFE_BINDER  = 56630,
    NPC_KALECGOS                    = 56664,
    NPC_THRALL_1                    = 56667,    // Wyrmrest Summit
    NPC_NOZDORMU_THE_TIMELESS_ONE   = 56666,
    NPC_THE_DRAGON_SOUL             = 56668,
    NPC_THRALL_2                    = 56103,    // The Maelstrom
    NPC_THE_DRAGON_SOUL_2           = 56694,
    NPC_ALEXSTRASZA_DRAGON          = 56099,
    NPC_NOZDORMU_DRAGON             = 56102,
    NPC_YSERA_DRAGON                = 56100,
    NPC_KALECGOS_DRAGON             = 56101,
    NPC_AGGRA                       = 58211,
    NPC_THRALL_3                    = 58232,
    NPC_KALECGOS_2                  = 58210,
    NPC_NOZDORMU_2                  = 58208,
    NPC_ALEXSTRASZA_2               = 58207,
    NPC_YSERA_2                     = 58209
};

enum DSGameObjectIds
{
    GO_INNER_WALL                       = 209596,
    GO_THE_FOCUSING_IRIS                = 210132,
    GO_ALLIANCE_SHIP                    = 210210,
    GO_DEATHWING_BACK_PLATE_1           = 209623,
    GO_DEATHWING_BACK_PLATE_2           = 209631,
    GO_DEATHWING_BACK_PLATE_3           = 209632,
    GO_GREATER_CACHE_OF_THE_ASPECTS_10N = 209894,
    GO_GREATER_CACHE_OF_THE_ASPECTS_25N = 209895,
    GO_GREATER_CACHE_OF_THE_ASPECTS_10H = 209896,
    GO_GREATER_CACHE_OF_THE_ASPECTS_25H = 209897,
    GO_ELEMENTIUM_FRAGMENT_10N          = 210217,
    GO_ELEMENTIUM_FRAGMENT_25N          = 210218,
    GO_ELEMENTIUM_FRAGMENT_10H          = 210219,
    GO_ELEMENTIUM_FRAGMENT_25H          = 210220
};

enum DSSharedSpells
{
    SPELL_MORCHOK_SIEGE_MISSILE_1               = 107541,
    SPELL_MORCHOK_SIEGE_MISSILE_2               = 110307,

    SPELL_TELEPORT_VISUAL_ACTIVE                = 108203,
    SPELL_TELEPORT_VISUAL_DISABLED              = 108227,

    SPELL_CHARGING_UP_LIFE                      = 108490,
    SPELL_CHARGING_UP_MAGIC                     = 108491,
    SPELL_CHARGING_UP_EARTH                     = 108492,
    SPELL_CHARGING_UP_TIME                      = 108493,
    SPELL_CHARGING_UP_DREAMS                    = 108494,
    SPELL_WARD_OF_TIME                          = 108160,
    SPELL_WARD_OF_EARTH                         = 108161,
    SPELL_WARD_OF_MAGIC                         = 108162,
    SPELL_WARD_OF_LIFE                          = 108163,
    SPELL_WARD_OF_DREAMS                        = 108164,

    SPELL_TELEPORT_SINGLE_TO_DEATHWINGS_BACK    = 106054,
    SPELL_DRAGON_SOUL_PARATROOPER_KIT_1         = 104953,
    SPELL_DRAGON_SOUL_PARATROOPER_KIT_2         = 105008,
    SPELL_PARACHUTE                             = 110660,
    SPELL_PLAY_MOVIE_DEATHWING_2                = 106085
};

enum DSSharedActions
{
    ACTION_START_WYRMREST_EVENT = 1,
    ACTION_DEATHWING_ATTACK     = 2,
    ACTION_RESET_BATTLE         = 3,
    ACTION_START_ULTRAXION      = 4,
    ACTION_START_SPINE          = 5
};

Position const DSTeleportPos[6] =
{
    { -1779.503662f, -2393.439941f,   45.61f, 3.20f },  // Wyrmrest Temple/Base
    { -1854.233154f, -3068.658691f, -178.34f, 0.46f },  // Yor'sahj The Unsleeping
    { -1743.647827f, -1835.132568f, -220.51f, 4.53f },  // Warlord Zon'ozz
    { -1781.188477f, -2375.122559f,  341.35f, 4.43f },  // Wyrmrest Summit
    { 13629.356445f, 13612.099609f,  123.49f, 3.14f },  // Hagara
    { -13854.668945f, -13666.967773f, 275.0f, 1.60f }   // Spine
};

Position const DSUltraxionPos[2] =
{
    { -1689.47f, -2388.03f, 250.083f,    3.28122f },    // spawn
    { -1699.47f, -2388.03f, 355.192993f, 3.21552f }     // move to
};

Position const DSMorchokPos         = { -1997.53f, -2408.27f, 70.18f, 0.0f };
Position const DSSkyfirePos         = { 13444.9f, -12133.3f, 151.21f, 0.0f };
Position const DSSpineDeathwingPos  = { -13852.5f, -13665.38f, 297.3786f, 1.53589f };
Position const DSMadnessDeathwingPos = { -12081.390625f, 12160.050781f, 30.60f, 6.03f };

class Map;

// Teleports every player of the instance (used when an encounter is pulled out of order)
void DSTeleportAllPlayers(Map* map, Position const& pos);

template <class AI, class T>
inline AI* GetDragonSoulAI(T* obj)
{
    return GetInstanceAI<AI>(obj, DSScriptName);
}

#define RegisterDragonSoulCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetDragonSoulAI)
#define RegisterDragonSoulGameObjectAI(ai_name) RegisterGameObjectAIWithFactory(ai_name, GetDragonSoulAI)

#endif // _Dragon_Soul_h__
