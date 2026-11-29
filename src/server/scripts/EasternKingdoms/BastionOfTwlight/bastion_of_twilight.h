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

#ifndef _Bastion_of_Twilight_h__
#define _Bastion_of_Twilight_h__

#include "CreatureAIImpl.h"

constexpr char const* DataHeader = "BOT";
constexpr char const* BotScriptName = "instance_bastion_of_twilight";

constexpr uint32 const EncounterCount = 5;

enum BotDataTypes
{
    // Encounters
    BOSS_HALFUS_WYRMBREAKER                 = 0,
    BOSS_THERALION_AND_VALIONA              = 1,
    BOSS_ASCENDANT_COUNCIL                  = 2,
    BOSS_CHOGALL                            = 3,
    BOSS_SINESTRA                           = 4,

    // Creatures
    DATA_PROTO_BEHEMOTH                     = 5,
    DATA_THERALION                          = 6,
    DATA_VALIONA                            = 7,
    DATA_IGNACIOUS                          = 8,
    DATA_FELUDIUS                           = 9,
    DATA_TERRASTRA                          = 10,
    DATA_ARION                              = 11,
    DATA_ELEMENTIUM_MONSTROSITY             = 12,
    DATA_ASCENDANT_COUNCIL_CONTROLLER       = 13,
    DATA_CORRUPTION                         = 14,
    DATA_CHOGALL_EVENT                      = 15,
    DATA_SLATE_DRAGON                       = 16,
    DATA_NETHER_SCION                       = 17,
    DATA_STORM_RIDER                        = 18,
    DATA_TIME_WARDEN                        = 19,

    // Gameobjects
    DATA_GRIM_BATOL_RAID_TRAP_DOOR          = 20,
    DATA_WHELP_CAGE                         = 21,

    // Area triggers
    DATA_AT_HALFUS_WYRMBREAKER_INTRO        = 22,
    DATA_AT_THERALION_AND_VALIONA_INTRO     = 23,
    DATA_AT_ASCENDANT_COUNCIL_INTRO_1       = 24,
    DATA_AT_ASCENDANT_COUNCIL_INTRO_2       = 25,
    DATA_AT_ASCENDANT_COUNCIL_INTRO_3       = 26,
    DATA_AT_CHOGALL_INTRO                   = 27,

    // Encounter related
    DATA_ACTIVE_DRAGON_FLAGS                = 28,
    DATA_RANDOM_VALIONA_DUMMY               = 29,
    DATA_COLLAPSING_TWILIGHT_PORTAL_COUNT   = 30,
    DATA_VALIONA_AURA_DUMMY                 = 31,
    DATA_RESPAWN_COUNCILLORS                = 32
};

enum BotCreatureIds
{
    // Bosses
    NPC_HALFUS_WYRMBREAKER              = 44600,
    NPC_THERALION                       = 45993,
    NPC_VALIONA                         = 45992,
    NPC_IGNACIOUS                       = 43686,
    NPC_FELUDIUS                        = 43687,
    NPC_TERRASTRA                       = 43689,
    NPC_ARION                           = 43688,
    NPC_ELEMENTIUM_MONSTROSITY          = 43735,
    NPC_CHOGALL                         = 43324,
    NPC_SINESTRA                        = 45213,

    // Halfus Wyrmbreaker
    NPC_PROTO_BEHEMOTH                  = 44687,
    NPC_NETHER_SCION                    = 44645,
    NPC_NETHER_SCION_ENCOUNTER          = 44828,
    NPC_SLATE_DRAGON                    = 44652,
    NPC_SLATE_DRAGON_ENCOUNTER          = 44829,
    NPC_STORM_RIDER                     = 44650,
    NPC_STORM_RIDER_ENCOUNTER           = 44826,
    NPC_TIME_WARDEN                     = 44797,
    NPC_TIME_WARDEN_ENCOUNTER           = 44653,
    NPC_ORPHANED_EMERALD_WHELP          = 44641,

    // Theralion and Valiona
    NPC_THERALION_FLIGHT_TARGET_STALKER = 46364,
    NPC_CONVECTIVE_FLAMES               = 46588,
    NPC_DAZZLING_DESTRUCTION_STALKER    = 46374,
    NPC_FABULOUS_FLAMES                 = 46448,
    NPC_COLLAPSING_TWILIGHT_PORTAL      = 46301,
    NPC_VALIONA_DUMMY                   = 46147,
    NPC_UNSTABLE_TWILIGHT               = 46304,
    NPC_TWILIGHT_SENTRY                 = 50008,
    NPC_TWILIGHT_RIFT                   = 50014,

    // Ascendant Council
    NPC_ASCENDANT_COUNCIL_CONTROLLER    = 43691,
    NPC_WATER_BOMB                      = 44201,
    NPC_INFERNO_RUSH                    = 47501,
    NPC_FROZEN_ORB_SPAWNER              = 49517,
    NPC_FROZEN_ORB                      = 49518,
    NPC_LIQUID_ICE                      = 45452,
    NPC_GRAVITY_CRUSH                   = 45476,
    NPC_FLAME_STRIKE                    = 49432,

    // Cho'gall
    NPC_FIRE_PORTAL                     = 43393,
    NPC_FIRE_ELEMENTAL                  = 43406,
    NPC_CORRUPTION                      = 43999,
    NPC_MALFORMATION                    = 43888,
    NPC_SPIKED_TENTACLE_TRIGGER         = 50265,
    NPC_CHOGALL_EVENT                   = 46965,

    // Sinestra
    NPC_PULSING_TWILIGHT_EGG            = 46842,
    NPC_SHADOW_ORB                      = 49863,
    NPC_TWILIGHT_WHELP                  = 48050,
    NPC_TWILIGHT_ESSENCE                = 48018,
    NPC_CALEN                           = 46277,
    NPC_LASER_TARGET                    = 46288,
    NPC_TWILIGHT_SPITECALLER            = 48415,
    NPC_TWILIGHT_DRAKE                  = 55636,

    // Generic
    NPC_INVISIBLE_STALKER               = 42098
};

enum BotGameObjectIds
{
    GO_HALFUS_ENTRANCE                  = 205222,
    GO_HALFUS_EXIT                      = 205223,
    GO_DRAGON_SIBLINGS_DOOR_ENTRANCE    = 205224,
    GO_DRAGON_SIBLINGS_DOOR_EXIT        = 205225,
    GO_ASCENDANT_COUNCIL_ENTRANCE       = 205226,
    GO_ASCENDANT_COUNCIL_EXIT           = 205227,
    GO_CHOGALL_ENTRANCE                 = 205228,
    GO_WHELP_CAGE                       = 205087,
    GO_GRIM_BATOL_RAID_TRAP_DOOR        = 205898
};

enum BotSharedActions
{
    // Halfus Wyrmbreaker
    ACTION_DRAGON_FREED                     = 0,

    // Theralion and Valiona
    ACTION_START_ARGUMENT_INTRO             = 1,

    // Cho'gall (event npc)
    ACTION_TALK_HALFUS_WYRMBREAKER_INTRO    = 1,
    ACTION_TALK_HALFUS_WYRMBREAKER_DEAD     = 2,

    // Cho'gall (boss)
    ACTION_TALK_THERALION_AND_VALIONA_INTRO = 1,
    ACTION_TALK_THERALION_AND_VALIONA_DEAD  = 2,
    ACTION_TALK_ASCENDANT_COUNCIL_INTRO_1   = 3,
    ACTION_TALK_ASCENDANT_COUNCIL_INTRO_2   = 4,
    ACTION_TALK_ASCENDANT_COUNCIL_INTRO_3   = 5,
    ACTION_TALK_CHOGALL_INTRO               = 6
};

enum BotSharedSpells
{
    SPELL_DANCING_FLAMES_VISUAL = 83962,
    SPELL_BERSERK               = 26662
};

enum BotWorldStates
{
    WORLD_STATE_ID_THE_ONLY_ESCAPE                      = 5607,
    WORLD_STATE_ID_ELEMENTARY                           = 5621,
    WORLD_STATE_ID_THE_ABYSS_WILL_GAZE_BACK_INTO_YOU    = 5659
};

enum BotHalfusDragonFlags : uint8
{
    DRAGON_FLAG_NETHER_SCION    = 0x01,
    DRAGON_FLAG_SLATE_DRAGON    = 0x02,
    DRAGON_FLAG_STORM_RIDER     = 0x04,
    DRAGON_FLAG_TIME_WARDEN     = 0x08,
    DRAGON_FLAG_EMERALD_WHELPS  = 0x10,

    DRAGON_FLAG_ALL_ACTIVE      = DRAGON_FLAG_NETHER_SCION | DRAGON_FLAG_SLATE_DRAGON | DRAGON_FLAG_STORM_RIDER | DRAGON_FLAG_TIME_WARDEN
                                | DRAGON_FLAG_EMERALD_WHELPS
};

enum BotPhases
{
    PHASE_ID_TWILIGHT_SHIFT = 290
};

template <class AI, class T>
inline AI* GetBastionOfTwilightAI(T* obj)
{
    return GetInstanceAI<AI>(obj, BotScriptName);
}

#define RegisterBastionOfTwilightCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetBastionOfTwilightAI)
#define RegisterBastionOfTwilightGameObjectAI(ai_name) RegisterGameObjectAIWithFactory(ai_name, GetBastionOfTwilightAI)

#endif // _Bastion_of_Twilight_h__
