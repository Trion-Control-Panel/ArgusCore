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

#ifndef TERRACE_OF_ENDLESS_SPRING_H
#define TERRACE_OF_ENDLESS_SPRING_H

#include "CreatureAIImpl.h"

constexpr char const* ToESScriptName = "instance_terrace_of_endless_spring";
constexpr char const* ToESDataHeader = "TOES";

constexpr uint32 const ToESEncounterCount = 4;

enum ToESDataTypes
{
    // Encounters, in raid order
    DATA_PROTECTORS     = 0,
    DATA_TSULONG        = 1,
    DATA_LEI_SHI        = 2,
    DATA_SHA_OF_FEAR    = 3,

    // Instance values (Set/GetData), all saved with the instance; values are NOT_STARTED or DONE
    DATA_INTRO_DONE     = 10,   // the Protectors' intro (Springtender Ashani's apparitions) is over: the Protectors can be fought
    DATA_LEI_INTRO      = 11,   // Lei Shi's intro was played (set by the instance once Tsulong is dead and the Corrupted Protectors are cleared)
    DATA_LEIS_HOPE      = 12    // Lei's Hope was granted (Sha of Fear): the instance keeps the buff on every player
};

enum ToESSharedSpells
{
    SPELL_RITUAL_OF_PURIFICATION    = 126848,
    SPELL_LEIS_HOPE                 = 129368,
    SPELL_TOES_BERSERK              = 26662
};

enum ToESActions
{
    ACTION_START_TSULONG_WAYPOINT               = 1,
    ACTION_INTRO_FINISHED                       = 2,
    ACTION_LEISHI_INTRO                         = 4,
    ACTION_ACTIVATE_ANIMATED_PROTECTORS_FINAL   = 5,
    ACTION_SHA_INTRO                            = 8
};

enum ToESCreatureIds
{
    // Protectors of the Endless
    NPC_ANCIENT_ASANI               = 60586,
    NPC_ANCIENT_REGAIL              = 60585,
    NPC_PROTECTOR_KAOLAN            = 60583,
    NPC_DEFILED_GROUND              = 60906,
    NPC_COALESCED_CORRUPTION        = 60886,
    NPC_MINION_OF_FEAR_CONTROLLER   = 60957,
    NPC_MINION_OF_FEAR              = 60885,

    // Tsulong
    NPC_TSULONG                     = 62442,
    NPC_EMBODIED_TERROR             = 62969,

    // Lei Shi
    NPC_LEI_SHI                     = 62983,
    NPC_ANIMATED_PROTECTOR          = 62995,
    NPC_LEI_SHI_HIDDEN              = 63099,
    NPC_REFLECTION_OF_LEI_SHI       = 71095,

    // Sha of Fear
    NPC_SHA_OF_FEAR                 = 60999,
    NPC_PURE_LIGHT_TERRACE          = 60788,
    NPC_TERROR_SPAWN                = 61034,
    NPC_RETURN_TO_TERRACE           = 65736,

    // Trash
    NPC_APPARITION_OF_FEAR          = 64368,
    NPC_APPARITION_OF_TERROR        = 66100,
    NPC_NIGHT_TERRORS               = 64390,
    NPC_NIGHT_TERROR_SUMMON         = 64393,
    NPC_CORRUPTED_PROTECTOR         = 63275
};

enum ToESGameObjectIds
{
    GOB_WALL_OF_COUNCILS_VORTEX     = 214854,
    GOB_COUNCILS_VORTEX             = 214853,

    GOB_WALL_OF_LEI_SHI             = 214852,
    GOB_LEI_SHIS_VORTEX             = 214851,

    GO_SHA_VORTEX                   = 214850,
    GO_SHA_VORTEX_WALL              = 214849,

    // Loot chests, respawned by the instance when the boss dies
    GOB_CACHE_OF_TSULONG            = 212922,
    GOB_LEI_SHI_CHEST_1             = 213074,
    GOB_LEI_SHI_CHEST_HEROIC        = 213075,
    GOB_LEI_SHI_CHEST_NORMAL        = 213076
};

template <class AI, class T>
inline AI* GetTerraceOfEndlessSpringAI(T* obj)
{
    return GetInstanceAI<AI>(obj, ToESScriptName);
}

#define RegisterTerraceOfEndlessSpringCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetTerraceOfEndlessSpringAI)
#define RegisterTerraceOfEndlessSpringGameObjectAI(ai_name) RegisterGameObjectAIWithFactory(ai_name, GetTerraceOfEndlessSpringAI)

#endif // TERRACE_OF_ENDLESS_SPRING_H
