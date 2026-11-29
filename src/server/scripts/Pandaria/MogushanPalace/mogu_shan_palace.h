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

#ifndef _MogushanPalace_h__
#define _MogushanPalace_h__

#include "CreatureAIImpl.h"
#include "Position.h"

constexpr char const* MSPScriptName = "instance_mogu_shan_palace";
constexpr char const* DataHeader = "MSP";

constexpr uint32 const EncounterCount = 3;

enum MSPDataTypes
{
    // Encounters
    BOSS_TRIAL_OF_THE_KING          = 0,
    BOSS_GEKKAN                     = 1,
    BOSS_XIN_THE_WEAPONMASTER       = 2,

    // Tracked creatures
    DATA_MING_THE_CUNNING,
    DATA_KUAI_THE_BRUTE,
    DATA_HAIYAN_THE_UNSTOPPABLE,
    DATA_XIN_TRIGGER,
    DATA_GLINTROK_IRONHIDE,
    DATA_GLINTROK_SKULKER,
    DATA_GLINTROK_ORACLE,
    DATA_GLINTROK_HEXXER,

    // Trial of the King controller (SetData)
    DATA_TRIAL_START,               // Xin's image saw the group: close the door, Ming's intro
    DATA_TRIAL_NEXT_CHAMPION,       // send the next clan leader into the arena
    DATA_TRIAL_CHAMPION_DEFEATED,   // data = TrialStage of the defeated champion
    DATA_TRIAL_WIPE,                // an active champion evaded

    // Xin the Weaponmaster (SetData)
    DATA_XIN_ANIMATED_STAFF,        // wake one random Animated Staff
    DATA_XIN_ANIMATED_AXES,         // data = 1 spin all axes, 0 stop them
    DATA_XIN_BLADE_LAUNCHERS        // data = 1 two diagonal launchers fire, 0 all stop
};

enum MSPTrialStage
{
    TRIAL_STAGE_NONE                = 0,
    TRIAL_STAGE_MING                = 1,
    TRIAL_STAGE_KUAI                = 2,
    TRIAL_STAGE_HAIYAN              = 3,
    TRIAL_STAGE_FINISHED            = 4
};

enum MSPCreatureIds
{
    // Trial of the King
    NPC_KUAI_THE_BRUTE              = 61442,
    NPC_MING_THE_CUNNING            = 61444,
    NPC_HAIYAN_THE_UNSTOPPABLE      = 61445,
    NPC_XIN_TRIGGER                 = 61884,
    NPC_GURTHAN_SCRAPPER            = 61447,
    NPC_HARTHAK_ADEPT               = 61449,
    NPC_KARGESH_GRUNT               = 61450,
    NPC_MU_SHIBA                    = 61453,
    NPC_WHIRLING_DERVISH            = 61626,

    // Gekkan
    NPC_GEKKAN                      = 61243,
    NPC_GLINTROK_IRONHIDE           = 61337,
    NPC_GLINTROK_SKULKER            = 61338,
    NPC_GLINTROK_ORACLE             = 61339,
    NPC_GLINTROK_HEXXER             = 61340,

    // Xin the Weaponmaster
    NPC_XIN_THE_WEAPONMASTER        = 61398,
    NPC_ANIMATED_STAFF              = 61433,
    NPC_ANIMATED_AXE                = 61451,
    NPC_RING_OF_FIRE                = 61499,
    NPC_BLADE_LAUNCHER              = 63808     // "Faintly Glowing Gem" in the 7.3.5 data, one in each corner of Xin's hall
};

enum MSPGameObjectIds
{
    GO_DOOR_BEFORE_TRIAL            = 213594,
    GO_DOOR_AFTER_TRIAL             = 213593,
    GO_DOOR_BEFORE_XIN              = 213596,
    GO_LEGACY_OF_THE_CLAN_LEADERS   = 214520
};

enum MSPSharedSpells
{
    SPELL_PERMANENT_FEIGN_DEATH     = 130966
};

enum MSPSharedActions
{
    // Trial champions
    ACTION_TRIAL_ATTACK             = 1,
    ACTION_TRIAL_RESET              = 2,
    ACTION_TRIAL_OUTRO_1            = 3,
    ACTION_TRIAL_OUTRO_2            = 4,
    ACTION_TRIAL_INTRO              = 11,

    // Trial crowd
    ACTION_CROWD_ENCOURAGE          = 5,
    ACTION_CROWD_RETIRE             = 6,
    ACTION_CROWD_RESET              = 7,

    // Xin's image
    ACTION_XIN_TRIGGER_RESET        = 8,

    // Gekkan
    ACTION_ENTOURAGE_DIED           = 9,

    // Animated Staff
    ACTION_STAFF_ACTIVATE           = 10
};

template <class AI, class T>
inline AI* GetMogushanPalaceAI(T* obj)
{
    return GetInstanceAI<AI>(obj, MSPScriptName);
}

#define RegisterMogushanPalaceCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetMogushanPalaceAI)

#endif // _MogushanPalace_h__
