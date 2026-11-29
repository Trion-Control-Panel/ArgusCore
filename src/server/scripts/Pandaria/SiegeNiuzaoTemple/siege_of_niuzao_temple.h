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

#ifndef _SiegeOfNiuzaoTemple_h__
#define _SiegeOfNiuzaoTemple_h__

#include "CreatureAIImpl.h"

constexpr char const* SNTScriptName = "instance_siege_of_niuzao_temple";
constexpr char const* DataHeader = "SNT";

constexpr uint32 const EncounterCount = 4;

enum SNTDataTypes
{
    // Encounters
    BOSS_VIZIER_JINBAK              = 0,
    BOSS_COMMANDER_VOJAK            = 1,
    BOSS_GENERAL_PAVALAK            = 2,
    BOSS_WING_LEADER_NERONOK        = 3,

    // Tracked creatures
    DATA_SAP_PUDDLE,
    DATA_YANG_IRONCLAW
};

enum SNTCreatureIds
{
    // Bosses
    NPC_VIZIER_JINBAK               = 61567,
    NPC_COMMANDER_VOJAK             = 61634,
    NPC_GENERAL_PAVALAK             = 61485,
    NPC_WING_LEADER_NERONOK         = 62205,

    // Vizier Jin'bak
    NPC_SAP_PUDDLE                  = 61613,
    NPC_SAP_GLOBULE                 = 61623,

    // Commander Vo'jak
    NPC_YANG_IRONCLAW               = 61620,
    NPC_LI_CHU                      = 61812,
    NPC_LO_CHU                      = 62794,
    NPC_SIKTHIK_WARDEN              = 62795,
    NPC_SIKTHIK_SWARMER             = 63106,
    NPC_SIKTHIK_DEMOLISHER          = 61670,
    NPC_SIKTHIK_WARRIOR             = 61701,
    NPC_SIKTHIK_AMBERWING           = 61699,
    NPC_MAKESHIFT_CHARGE            = 65168
};

enum SNTGameObjectIds
{
    GO_VOJAK_PATH_WALL              = 210097,
    GO_VOJAK_GATE                   = 212921
};

enum SNTActions
{
    ACTION_START_INTRO              = 1,
    ACTION_START_VOJAK,
    ACTION_START_OUTRO,
    ACTION_EVENT_FAILED,
    ACTION_MOVE_STAIRS,
    ACTION_WAVE_ADD_DIED
};

template <class AI, class T>
inline AI* GetSiegeOfNiuzaoTempleAI(T* obj)
{
    return GetInstanceAI<AI>(obj, SNTScriptName);
}

#define RegisterSiegeOfNiuzaoTempleCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetSiegeOfNiuzaoTempleAI)

#endif // _SiegeOfNiuzaoTemple_h__
