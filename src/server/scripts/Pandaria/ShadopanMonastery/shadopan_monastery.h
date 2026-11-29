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

#ifndef _ShadopanMonastery_h__
#define _ShadopanMonastery_h__

#include "CreatureAIImpl.h"
#include "Position.h"

constexpr char const* SPMScriptName = "instance_shadopan_monastery";
constexpr char const* DataHeader = "SPM";

constexpr uint32 const EncounterCount = 4;

enum SPMDataTypes
{
    // Encounters
    BOSS_GU_CLOUDSTRIKE         = 0,
    BOSS_MASTER_SNOWDRIFT       = 1,
    BOSS_SHA_OF_VIOLENCE        = 2,
    BOSS_TARAN_ZHU              = 3,

    // Tracked objects (the bosses are tracked under their encounter id)
    DATA_AZURE_SERPENT,
    DATA_SNOWDRIFT_POSSESSIONS,
    DATA_TARAN_ZHU_STASH,

    // Which archery range is currently shooting (see SPMArcheryState)
    DATA_ARCHERY
};

enum SPMCreatureIds
{
    // Bosses
    NPC_GU_CLOUDSTRIKE              = 56747,
    NPC_MASTER_SNOWDRIFT            = 56541,
    NPC_SHA_OF_VIOLENCE             = 56719,
    NPC_TARAN_ZHU                   = 56884,

    // Gu Cloudstrike
    NPC_AZURE_SERPENT               = 56754,
    NPC_SHADO_PAN_GUARDIAN          = 59741,

    // Master Snowdrift
    NPC_SHADO_PAN_NOVICE            = 56395,
    NPC_SNOWDRIFT_POSITION          = 56397,
    NPC_FRAGRANT_LOTUS              = 56472,
    NPC_FLYING_SNOW                 = 56473,
    NPC_SNOWDRIFT_CLONE             = 56713,
    NPC_BALL_OF_FIRE                = 59225,

    // Taran Zhu
    NPC_GRIPPING_HATRED             = 59804,

    // Trash
    NPC_SHADO_PAN_ICE_ARCHER        = 64549,
    NPC_SHADO_PAN_FIRE_ARCHER       = 56767,
    NPC_ICE_ARROW_TARGET            = 64550,
    NPC_RESIDUAL_HATRED             = 58803,
    NPC_VESTIGE_OF_HATRED           = 58807,
    NPC_FRAGMENT_OF_HATRED          = 58810
};

enum SPMGameObjectIds
{
    GO_CLOUDSTRIKE_ENTRANCE         = 210863,
    GO_CLOUDSTRIKE_EXIT             = 210864,
    GO_SNOWDRIFT_ENTRANCE           = 213194,
    GO_SNOWDRIFT_EXIT               = 210862,
    GO_SNOWDRIFT_POSSESSIONS        = 214519,
    GO_SHA_ENTRANCE                 = 210867,
    GO_SHA_EXIT                     = 210866,
    GO_TARAN_ZHU_STASH              = 213888
};

enum SPMSharedSpells
{
    // Taran Zhu: the Hatred bar and its consequences, handled by the instance and by spell scripts
    SPELL_HATRED                    = 107085,
    SPELL_HAZE_OF_HATE              = 107087,
    SPELL_HAZE_OF_HATE_VISUAL       = 107217
};

enum SPMActions
{
    ACTION_GU_INTRO                 = 1,
    ACTION_GU_PHASE_THREE,
    ACTION_AZURE_SERPENT_ENGAGE,
    ACTION_AZURE_SERPENT_PHASE_TWO,
    ACTION_AZURE_SERPENT_RESET,
    ACTION_SNOWDRIFT_NOVICE_DEFEATED,
    ACTION_SNOWDRIFT_MINIBOSS_DEFEATED
};

enum SPMArcheryState
{
    ARCHERY_NONE                    = 0,
    ARCHERY_ICE_ARCHERS             = 1,
    ARCHERY_FIRE_ARCHERS            = 2
};

// Center of the Snowdrift training court, the defeated pupils face it
Position const SnowdriftCourtCenter = { 3659.08f, 3015.38f, 804.74f, 0.0f };

template <class AI, class T>
inline AI* GetShadopanMonasteryAI(T* obj)
{
    return GetInstanceAI<AI>(obj, SPMScriptName);
}

#define RegisterShadopanMonasteryCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetShadopanMonasteryAI)

#endif // _ShadopanMonastery_h__
