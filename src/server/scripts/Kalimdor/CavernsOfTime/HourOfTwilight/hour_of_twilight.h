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

#ifndef _Hour_of_Twilight_h__
#define _Hour_of_Twilight_h__

#include "CreatureAIImpl.h"

constexpr char const* DataHeader = "HOT";
constexpr char const* HoTScriptName = "instance_hour_of_twilight";

constexpr uint32 const EncounterCount = 3;

enum HoTDataTypes
{
    // Encounters
    BOSS_ARCURION               = 0,
    BOSS_ASIRA_DAWNSLAYER       = 1,
    BOSS_ARCHBISHOP_BENEDICTUS  = 2,

    // Thrall travels with the group: one spawn per part of the dungeon
    DATA_THRALL_ENTRANCE,
    DATA_THRALL_ARCURION,
    DATA_THRALL_ASIRA,
    DATA_THRALL_CORRIDOR,
    DATA_THRALL_BENEDICTUS,
    DATA_HOLY_SHIELD
};

enum HoTCreatureIds
{
    // Bosses
    NPC_ARCURION                    = 54590,
    NPC_ASIRA_DAWNSLAYER            = 54968,
    NPC_ARCHBISHOP_BENEDICTUS       = 54938,

    // Thrall
    NPC_THRALL_ENTRANCE             = 54548,
    NPC_THRALL_ARCURION             = 55779,
    NPC_THRALL_ASIRA                = 54972,
    NPC_THRALL_CORRIDOR             = 54634,
    NPC_THRALL_BENEDICTUS           = 54971,

    // Arcurion
    NPC_FROZEN_SERVITOR_ARCURION    = 54600,
    NPC_ICY_TOMB                    = 54995,

    // Asira Dawnslayer
    NPC_RISING_FIRE_TOTEM           = 55474,

    // Archbishop Benedictus
    NPC_HOLY_SHIELD                 = 54955,
    NPC_PURIFYING_LIGHT             = 55377,
    NPC_PURIFYING_BLAST             = 55427,
    NPC_CORRUPTING_TWILIGHT         = 55467,
    NPC_TWILIGHT_BLAST              = 55468,
    NPC_WAVE_OF_VIRTUE              = 55441,
    NPC_WAVE_OF_TWILIGHT            = 55469,
    NPC_WATER_SHELL                 = 55447
};

enum HoTGameObjectIds
{
    GO_ICEWALL_ENTRANCE             = 210049,   // closes Arcurion's valley during the encounter
    GO_ICEWALL_EXIT                 = 210048    // opens once Arcurion is defeated
};

enum HoTSharedActions
{
    // Bosses -> Thrall
    ACTION_THRALL_ENCOUNTER_START   = 1,
    ACTION_THRALL_ENCOUNTER_RESET,
    ACTION_THRALL_ENCOUNTER_DONE,
    ACTION_THRALL_ARCURION_TORRENT,
    ACTION_THRALL_WAVE_OF_VIRTUE,
    ACTION_THRALL_TWILIGHT_EPIPHANY,
    // Instance -> Thrall
    ACTION_THRALL_REFRESH,
    // Thrall -> bosses
    ACTION_BOSS_REVEAL
};

template <class AI, class T>
inline AI* GetHourOfTwilightAI(T* obj)
{
    return GetInstanceAI<AI>(obj, HoTScriptName);
}

#define RegisterHourOfTwilightAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetHourOfTwilightAI)

#endif // _Hour_of_Twilight_h__
