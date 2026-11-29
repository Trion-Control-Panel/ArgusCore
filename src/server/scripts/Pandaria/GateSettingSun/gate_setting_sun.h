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

#ifndef _GateSettingSun_h__
#define _GateSettingSun_h__

#include "CreatureAIImpl.h"

constexpr char const* GSSScriptName = "instance_gate_setting_sun";
constexpr char const* DataHeader = "GSS";

constexpr uint32 const EncounterCount = 4;

enum GSSDataTypes
{
    // Encounters
    BOSS_KIPTILAK                   = 0,
    BOSS_GADOK                      = 1,
    BOSS_RIMOK                      = 2,
    BOSS_RAIGONN                    = 3,

    // SetData / GetData
    DATA_OPEN_FIRST_DOOR,

    // GetGuidData
    DATA_RANDOM_BOMBARDER,
    DATA_RANDOM_BOMB_STALKER
};

enum GSSCreatureIds
{
    // Bosses
    NPC_KIPTILAK                    = 56906,
    NPC_GADOK                       = 56589,
    NPC_RIMOK                       = 56636,
    NPC_RAIGONN                     = 56877,

    // Wall walk
    NPC_KRIKTHIK_BOMBARDER          = 56706,
    NPC_BOMB_STALKER                = 56709,
    NPC_SERPENT_SPINE_DEFENDER      = 65337,

    // Saboteur Kip'tilak
    NPC_STABLE_MUNITION             = 56917,
    NPC_EXPLOSION_BUNNY_N_M         = 56911,
    NPC_EXPLOSION_BUNNY_S_M         = 56918,
    NPC_EXPLOSION_BUNNY_E_M         = 56919,
    NPC_EXPLOSION_BUNNY_W_M         = 56920,
    NPC_EXPLOSION_BUNNY_N_P         = 59205,
    NPC_EXPLOSION_BUNNY_S_P         = 59206,
    NPC_EXPLOSION_BUNNY_E_P         = 59207,
    NPC_EXPLOSION_BUNNY_W_P         = 59208,

    // Striker Ga'dok
    NPC_STALKER_NORTH_SOUTH         = 56932,
    NPC_STALKER_WEST_EAST           = 56913,
    NPC_KRIKTHIK_STRIKER            = 59778,
    NPC_KRIKTHIK_DISRUPTOR          = 59794,

    // Commander Ri'mok
    NPC_ADD_GENERATOR               = 59834,

    // Raigonn
    NPC_WEAK_SPOT                   = 56895,
    NPC_KRIKTHIK_PROTECTORATE       = 56929,
    NPC_KRIKTHIK_ENGULFER           = 56912,
    NPC_KRIKTHIK_SWARM_BRINGER      = 56930,
    NPC_ARTILLERY                   = 59819
};

enum GSSGameObjectIds
{
    GO_KIPTILAK_ENTRANCE_DOOR       = 212982,
    GO_KIPTILAK_WALLS               = 214629,
    GO_KIPTILAK_EXIT_DOOR           = 212983,
    GO_RIMOK_DOOR                   = 212985,
    GO_RAIGONN_DOOR                 = 212986,
    GO_RAIGONN_AFTER_DOOR           = 214261,
    GO_GREAT_DOOR_SECOND_DOOR       = 214888
};

enum GSSActions
{
    ACTION_GENERATOR_START          = 1,
    ACTION_GENERATOR_START_SABOTEUR = 2,
    ACTION_GENERATOR_STOP           = 3,
    ACTION_GENERATOR_RESET          = 4,
    ACTION_WEAK_SPOT_DEAD           = 5
};

template <class AI, class T>
inline AI* GetGateSettingSunAI(T* obj)
{
    return GetInstanceAI<AI>(obj, GSSScriptName);
}

#define RegisterGateSettingSunCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetGateSettingSunAI)
#define RegisterGateSettingSunGameObjectAI(ai_name) RegisterGameObjectAIWithFactory(ai_name, GetGateSettingSunAI)

#endif // _GateSettingSun_h__
