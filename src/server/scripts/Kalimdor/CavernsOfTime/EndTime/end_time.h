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

#ifndef _End_Time_h__
#define _End_Time_h__

#include "CreatureAIImpl.h"

constexpr char const* DataHeader = "ET";
constexpr char const* ETScriptName = "instance_end_time";

constexpr uint32 const EncounterCount = 5;

// Two of the four echoes are chosen at random for each instance
constexpr uint32 const EchoCount = 4;
constexpr uint32 const EchoesPerRun = 2;

// Infinite Wardens and Suppressors guarding the Bronze Dragonshrine
constexpr uint32 const MurozondTrashCount = 8;

// Fragments of Jaina's Staff to collect before Echo of Jaina appears
constexpr uint32 const JainaStaffFragmentCount = 16;

enum ETWDataTypes
{
    // Encounters
    BOSS_ECHO_OF_BAINE      = 0,
    BOSS_ECHO_OF_SYLVANAS   = 1,
    BOSS_ECHO_OF_JAINA      = 2,
    BOSS_ECHO_OF_TYRANDE    = 3,
    BOSS_MUROZOND           = 4,

    // Additional data
    DATA_ECHO_CHOSEN,                   // GetData(DATA_ECHO_CHOSEN + bossId) -> 1 if that echo is part of this run
    DATA_ECHOES_DEFEATED        = DATA_ECHO_CHOSEN + EchoCount,
    DATA_MUROZOND_TRASH_KILLED,
    DATA_JAINA_STAFF_FRAGMENT,
    DATA_HOURGLASS_OF_TIME,
    DATA_NOZDORMU_BRONZE_SHRINE,
    DATA_MUROZOND_CACHE
};

enum ETCreatureIds
{
    // Bosses
    NPC_ECHO_OF_BAINE               = 54431,
    NPC_ECHO_OF_SYLVANAS            = 54123,
    NPC_ECHO_OF_JAINA               = 54445,
    NPC_ECHO_OF_TYRANDE             = 54544,
    NPC_MUROZOND                    = 54432,

    // Murozond
    NPC_INFINITE_SUPPRESSOR         = 54920,
    NPC_INFINITE_WARDEN             = 54923,
    NPC_NOZDORMU_DRAGONSHRINE       = 54751,
    NPC_MIRROR_IMAGE                = 54435,

    // Echo of Baine
    NPC_BAINES_TOTEM                = 54434,

    // Echo of Jaina
    NPC_FROST_BLADE                 = 54494,
    NPC_BLINK_TARGET                = 54542,
    NPC_FLARECORE_EMBER             = 54446,

    // Echo of Sylvanas
    NPC_GHOUL_SUMMONER              = 54197,
    NPC_RISEN_GHOUL                 = 54191,
    NPC_BLIGHTED_ARROWS             = 54403,

    // Echo of Tyrande
    NPC_MOONLANCE                   = 54574,
    NPC_MOONLANCE_FORK_1            = 54580,
    NPC_MOONLANCE_FORK_2            = 54582,
    NPC_MOONLANCE_FORK_3            = 54581,
    NPC_EYE_OF_ELUNE_1              = 54594,
    NPC_EYE_OF_ELUNE_2              = 54597
};

enum ETGameObjectIds
{
    GO_HOURGLASS_OF_TIME            = 209249,
    GO_MUROZONDS_TEMPORAL_CACHE     = 209547,
    GO_FRAGMENT_OF_JAINAS_STAFF     = 209318
};

enum ETSharedSpells
{
    SPELL_SANDS_OF_THE_HOURGLASS    = 102668
};

enum ETSharedActions
{
    ACTION_MUROZOND_INTRO_1         = 1,
    ACTION_MUROZOND_INTRO_2,
    ACTION_REWIND_TIME,
    ACTION_JAINA_APPEAR,
    ACTION_NOZDORMU_INTRO,
    ACTION_NOZDORMU_OUTRO
};

template <class AI, class T>
inline AI* GetEndTimeAI(T* obj)
{
    return GetInstanceAI<AI>(obj, ETScriptName);
}

#define RegisterEndTimeCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetEndTimeAI)
#define RegisterEndTimeGameObjectAI(ai_name) RegisterGameObjectAIWithFactory(ai_name, GetEndTimeAI)

#endif // _End_Time_h__
