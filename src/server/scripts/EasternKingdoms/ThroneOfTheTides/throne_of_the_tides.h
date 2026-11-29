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

#ifndef _Throne_of_the_Tides_h__
#define _Throne_of_the_Tides_h__

#include "CreatureAIImpl.h"

constexpr char const* DataHeader = "TOTT";
constexpr char const* TotTScriptName = "instance_throne_of_the_tides";

constexpr uint32 const EncounterCount = 4;

enum TotTDataTypes
{
    // Encounters
    BOSS_LADY_NAZJAR        = 0,
    BOSS_COMMANDER_ULTHOK   = 1,
    BOSS_MINDBENDER_GURSHA  = 2,
    BOSS_OZUMAT             = 3,

    /*Ozumat*/
    DATA_OZUMAT,

    // Additional data
    DATA_ERUNAK_STONESPEAKER,
    DATA_NEPTULON,
    DATA_OZUMAT_VEHICLE,
    DATA_NEPTULONS_CACHE_NORMAL,
    DATA_NEPTULONS_CACHE_HEROIC
};

enum TotTCreatureIds
{
    // Bosses
    NPC_LADY_NAZJAR         = 40586,
    NPC_COMMANDER_ULTHOK    = 40765,
    NPC_MINDBENDER_GURSHA   = 40788,
    NPC_OZUMAT              = 44566,

    // Lady Naz'jar
    NPC_GEYSER              = 40597,
    NPC_NAZJAR_HONOR_GUARD  = 40633,
    NPC_NAZJAR_TEMPEST_WITCH = 44404,
    NPC_WATERSPOUT          = 48571,

    // Commander Ulthok
    NPC_DARK_FISSURE        = 40784,

    // Erunak Stonespeaker and Mindbender Ghur'sha
    NPC_ERUNAK_STONESPEAKER = 40825,
    NPC_EARTH_SHARDS        = 45469,
    NPC_MIND_FOG            = 40861,

    // Ozumat
    NPC_NEPTULON            = 40792,
    NPC_OZUMAT_VEHICLE      = 44581,
    NPC_DEEP_MURLOC_INVADER = 44658,
    NPC_VICIOUS_MINDLASHER  = 44715,
    NPC_UNYIELDING_BEHEMOTH = 44648,
    NPC_FACELESS_SAPPER     = 44752,
    NPC_BLIGHT_BEAST        = 44841
};

enum TotTGameObjectIds
{
    GO_DOODAD_ABYSSAL_MAW_DOOR_1    = 204338,
    GO_DOODAD_ABYSSAL_MAW_DOOR_2    = 204339,
    GO_DOODAD_ABYSSAL_MAW_DOOR_4    = 204341,
    GO_NEPTULONS_CACHE_NORMAL       = 205216,
    GO_NEPTULONS_CACHE_HEROIC       = 207973
};

enum TotTActions
{
    ACTION_ULTHOK_ARRIVE    = 1
};

template <class AI, class T>
inline AI* GetThroneOfTheTidesAI(T* obj)
{
    return GetInstanceAI<AI>(obj, TotTScriptName);
}

#define RegisterThroneOfTheTidesCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetThroneOfTheTidesAI)

#endif // _Throne_of_the_Tides_h__
