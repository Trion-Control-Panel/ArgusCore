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

#ifndef _Well_of_Eternity_h__
#define _Well_of_Eternity_h__

#include "CreatureAIImpl.h"

constexpr char const* DataHeader = "WOE";
constexpr char const* WoEScriptName = "instance_well_of_eternity";

constexpr uint32 const EncounterCount = 3;

enum WoEDataTypes
{
    // Encounters
    BOSS_PEROTHARN              = 0,
    BOSS_QUEEN_AZSHARA          = 1,
    BOSS_MANNOROTH              = 2,

    // Events (NOT_STARTED / IN_PROGRESS / DONE)
    DATA_EVENT_NOZDORMU         = 3,    // Nozdormu greeted the group at the entrance
    DATA_EVENT_DEMON            = 4,    // Legion Demon guarding the courtyard door is dead
    DATA_EVENT_ILLIDAN_1        = 5,    // Illidan led the group to Peroth'arn
    DATA_EVENT_ILLIDAN_2        = 6,    // Illidan reached Mannoroth

    // Guids
    DATA_ILLIDAN_2              = 7,
    DATA_TYRANDE                = 8,
    DATA_VAROTHEN               = 9,
    DATA_ROYAL_CACHE            = 10,
    DATA_MINOR_CACHE            = 11
};

enum WoECreatureIds
{
    // Bosses
    NPC_PEROTHARN               = 55085,
    NPC_QUEEN_AZSHARA           = 54853,
    NPC_MANNOROTH               = 54969,

    // Event
    NPC_NOZDORMU                = 55624,
    NPC_LEGION_DEMON            = 55503,
    NPC_ILLIDAN_1               = 55500,
    NPC_ILLIDAN_2               = 55532,
    NPC_TYRANDE                 = 55524,
    NPC_MALFURION               = 55570,
    NPC_DOOMGUARD_ANNIHILATOR   = 55519,
    NPC_ABYSSAL_DOOMBRINGER     = 55510,
    NPC_VAROTHEN                = 55419,
    NPC_DREADLORD_DEBILITATOR   = 55762
};

enum WoEGameObjectIds
{
    GO_COURTYARD_DOOR           = 210084,
    GO_LARGE_FIREWALL_DOOR      = 210234,
    GO_SMALL_FIREWALL_DOOR      = 210130,
    GO_INVISIBLE_FIREWALL_DOOR  = 210097,
    GO_ROYAL_CACHE              = 210025,
    GO_MINOR_CACHE_OF_THE_ASPECTS = 209541
};

enum WoESharedActions
{
    // Illidan Stormrage (Peroth'arn)
    ACTION_PEROTHARN_DEAD       = 1,
    // Peroth'arn
    ACTION_PEROTHARN_START,
    // Illidan Stormrage (Mannoroth)
    ACTION_DOOMGUARD_DIED,
    ACTION_DOOMBRINGER_DIED,
    // Illidan Stormrage and Tyrande Whisperwind (Mannoroth)
    ACTION_MANNOROTH_AGGRO,
    ACTION_MANNOROTH_RESET,
    ACTION_MANNOROTH_SARGERAS,
    ACTION_MANNOROTH_INFERNO,
    ACTION_MANNOROTH_END,
    // Mannoroth
    ACTION_VAROTHEN_DIED,
    ACTION_DEBILITATOR_DIED
};

template <class AI, class T>
inline AI* GetWellOfEternityAI(T* obj)
{
    return GetInstanceAI<AI>(obj, WoEScriptName);
}

#define RegisterWellOfEternityCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetWellOfEternityAI)
#define RegisterWellOfEternityGameObjectAI(ai_name) RegisterGameObjectAIWithFactory(ai_name, GetWellOfEternityAI)

#endif // _Well_of_Eternity_h__
