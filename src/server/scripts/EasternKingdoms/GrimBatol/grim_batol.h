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

#ifndef _Grim_Batol_h__
#define _Grim_Batol_h__

#include "CreatureAIImpl.h"

constexpr char const* DataHeader = "GB";
constexpr char const* GBTScriptName = "instance_grim_batol";

constexpr uint32 const EncounterCount = 4;

enum GBDataTypes
{
    // Encounters
    BOSS_GENERAL_UMBRISS        = 0,
    BOSS_FORGEMASTER_THRONGUS   = 1,
    BOSS_DRAHGA_SHADOWBURNER    = 2,
    BOSS_ERUDAX                 = 3,

    // Additional data
    DATA_VALIONA
};

enum GBCreatureIds
{
    // Bosses
    NPC_GENERAL_UMBRISS         = 39625,
    NPC_FORGEMASTER_THRONGUS    = 40177,
    NPC_DRAHGA_SHADOWBURNER     = 40319,
    NPC_ERUDAX                  = 40484,

    // General Umbriss
    NPC_BLITZ_STALKER           = 40040,
    NPC_GROUND_SIEGE_STALKER    = 40030,
    NPC_MALIGNANT_TROGG         = 39984,
    NPC_TROGG_DWELLER           = 45467,

    // Forgemaster Throngus
    NPC_CAVE_IN_STALKER         = 40228,
    NPC_FIXATE_STALKER          = 40255,

    // Drahga Shadowburner
    NPC_INVOCATION_OF_FLAME_STALKER = 40355,
    NPC_INVOKED_FLAMING_SPIRIT  = 40357,
    NPC_SEEPING_TWILIGHT        = 40365,
    NPC_DEVOURING_FLAMES        = 48798,
    NPC_VALIONA                 = 40320,

    // Erudax
    NPC_ALEXSTRASZAS_EGG        = 40486,
    NPC_SHADOW_GALE_STALKER     = 40567,
    NPC_FACELESS_CORRUPTOR_1    = 40600,
    NPC_FACELESS_CORRUPTOR_2    = 48844,
    NPC_TWILIGHT_HATCHLING      = 39388
};

enum GBWorldStates
{
    WORLD_STATE_DONT_NEED_TO_BREAK_EGGS = 5117 // Eligibility of "Don't Need to Break Eggs to Make an Omelet", must stay 0
};

template <class AI, class T>
inline AI* GetGrimBatolAI(T* obj)
{
    return GetInstanceAI<AI>(obj, GBTScriptName);
}

#define RegisterGrimBatolCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetGrimBatolAI)

#endif // _Grim_Batol_h__
