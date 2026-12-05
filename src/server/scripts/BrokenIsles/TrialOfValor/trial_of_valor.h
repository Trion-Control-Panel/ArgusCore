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

#ifndef DEF_AZURE_VAULT_H_
#define DEF_AZURE_VAULT_H_

#include "CreatureAIImpl.h"

#define DataHeader "TrialOfValor"
#define TOVScriptName "instance_trial_of_valor"

uint32 const EncounterCount = 3;

enum TOVDataTypes
{
    // Encounters
    DATA_ODYN                       = 0,
    DATA_GUARM,
    DATA_HELYA,

    // Odyn
    DATA_HYMDALL,
    DATA_HYRJA,
    DATA_VALARJAR_RUNE_GREEN,
    DATA_VALARJAR_RUNE_BLUE,
    DATA_VALARJAR_RUNE_YELLOW,
    DATA_VALARJAR_RUNE_ORANGE,
    DATA_VALARJAR_RUNE_PURPLE,
};

enum TOVCreatureIds
{
    // Bosses
    BOSS_ODYN                       = 114263,
    BOSS_GUARM                      = 114323,
    BOSS_HELYA                      = 114537,

    // Odyn
    NPC_HYMDALL                     = 114361,
    NPC_HYRJA                       = 114360,
    NPC_VALARJAR_RUNEBEARER         = 114996,
    NPC_SPEAR_OF_LIGHT              = 114467,
    NPC_DANCING_BLADE               = 114560,
    NPC_RAGING_TEMPEST              = 114485,

    // Helya
    NPC_ORB_OF_CORRUPTION           = 114523,
    NPC_ORB_OF_CORROSION            = 114566,
    NPC_BILEWATER_SLIME             = 114553,
    NPC_STRIKING_TENTACLE           = 114881,
    NPC_GRIPPING_TENTACLE           = 114900,
    NPC_GRIPPING_TENTACLE_BASE_1    = 114901,
    NPC_GRIPPING_TENTACLE_BASE_2    = 114905,
    NPC_GRIMELORD                   = 114709,
    NPC_NIGHT_WATCH_MARINER         = 114809,
    NPC_DECAYING_MINION             = 114568,
    NPC_KVALDIR_LONGBOAT            = 115941,
    NPC_HELARJAR_MISTWATCHER        = 116335,
};

enum TOVGameObjectIds
{
    GO_ODYN_BOSS_DOOR               = 246145,
    GO_ODYN_SPOILS                  = 260526,
    GO_VALARJAR_RUNE_GREEN          = 245699,
    GO_VALARJAR_RUNE_BLUE           = 245696,
    GO_VALARJAR_RUNE_YELLOW         = 245695,
    GO_VALARJAR_RUNE_ORANGE         = 245697,
    GO_VALARJAR_RUNE_PURPLE         = 245698,

    GO_GUARM_BOSS_DOOR_ENTRANCE     = 266532,
    GO_GUARM_BOSS_DOOR_EXIT         = 266533,
};

template <class AI, class T>
inline AI* GetTrialOfValorAI(T* obj)
{
    return GetInstanceAI<AI>(obj, TOVScriptName);
}

#define RegisterTrialOfValorCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetTrialOfValorAI)

#endif
