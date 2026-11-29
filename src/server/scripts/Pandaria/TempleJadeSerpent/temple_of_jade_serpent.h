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

#ifndef _TempleOfJadeSerpent_h__
#define _TempleOfJadeSerpent_h__

#include "CreatureAIImpl.h"
#include "Position.h"

constexpr char const* TJSScriptName = "instance_temple_of_jade_serpent";
constexpr char const* DataHeader = "TJS";

constexpr uint32 const EncounterCount = 4;

enum TJSDataTypes
{
    // Encounters
    BOSS_WISE_MARI              = 0,
    BOSS_LOREWALKER_STONESTEP   = 1,
    BOSS_LIU_FLAMEHEART         = 2,
    BOSS_SHA_OF_DOUBT           = 3,

    // Tracked creatures (the bosses are tracked under their encounter id)
    DATA_CORRUPTED_SCROLL,
    DATA_ZAO_SUNSEEKER
};

enum TJSCreatureIds
{
    // Bosses
    NPC_WISE_MARI                   = 56448,
    NPC_LOREWALKER_STONESTEP        = 56843,
    NPC_LIU_FLAMEHEART              = 56732,
    NPC_SHA_OF_DOUBT                = 56439,

    // Wise Mari
    NPC_FOUNTAIN_STALKER            = 56586,
    NPC_SPLASH_STALKER              = 56542,
    NPC_CORRUPT_DROPLET             = 62358,

    // Lorewalker Stonestep
    NPC_CORRUPTED_SCROLL            = 57080,
    NPC_SUN                         = 56915,
    NPC_SUN_TRIGGER                 = 56861,
    NPC_ZAO_SUNSEEKER               = 58826,
    NPC_HAUNTING_SHA                = 58856,
    NPC_SWIRLING_SUNFIRE            = 58815,
    NPC_STRIFE                      = 59051,
    NPC_PERIL                       = 59726,

    // Liu Flameheart
    NPC_MINION_OF_DOUBT             = 57109,
    NPC_YU_LON                      = 56762,
    NPC_DRAGON_WAVE                 = 56789,
    NPC_JADE_FIRE                   = 56893,

    // Sha of Doubt
    NPC_FIGMENT_OF_DOUBT            = 56792
};

enum TJSGameObjectIds
{
    GO_WISE_MARI_EXIT_DOOR          = 213550,
    GO_LOREWALKER_EXIT_DOOR         = 213549,
    GO_SHA_OF_DOUBT_DOOR            = 213548,
    GO_COURTYARD_DOOR               = 213544
};

enum TJSActions
{
    ACTION_LOREWALKER_SUNS          = 1,
    ACTION_LOREWALKER_TRIAL,
    ACTION_LOREWALKER_TALK_AFTER_ZAO,
    ACTION_LOREWALKER_RESET,
    ACTION_SUN_ACTIVATE,
    ACTION_ZAO_START,
    ACTION_ZAO_CORRUPT,
    ACTION_HAUNTING_SHA_TO_ZAO,
    ACTION_DRAGON_WAVE_JADE,
    ACTION_LIU_CLEANSED
};

Position const LiuFlameheartSpawnPos   = { 929.787f, -2561.016f, 185.07f, 0.0f };
Position const CorruptedScrollPos      = { 846.196f, -2455.66f, 175.044f, 2.775f };

template <class AI, class T>
inline AI* GetTempleOfJadeSerpentAI(T* obj)
{
    return GetInstanceAI<AI>(obj, TJSScriptName);
}

#define RegisterTempleOfJadeSerpentCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetTempleOfJadeSerpentAI)

#endif // _TempleOfJadeSerpent_h__
