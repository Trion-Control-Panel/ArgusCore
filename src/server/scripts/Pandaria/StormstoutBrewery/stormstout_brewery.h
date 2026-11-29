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

#ifndef _StormstoutBrewery_h__
#define _StormstoutBrewery_h__

#include "CreatureAIImpl.h"
#include "Position.h"

constexpr char const* SBScriptName = "instance_stormstout_brewery";
constexpr char const* SBDataHeader = "SB";

constexpr uint32 const SBEncounterCount = 3;

enum SBDataTypes
{
    // Encounters
    BOSS_OOK_OOK                = 0,
    BOSS_HOPTALLUS              = 1,
    BOSS_YAN_ZHU                = 2,

    // Tracked creatures (the bosses are tracked under their encounter id)
    DATA_UNCLE_GAO,
    DATA_NIBBLER,

    // Instance values
    DATA_HOZEN_SLAIN,           // hozen killed for the Hozen Party (Banana Bar)
    DATA_BREW_LIGHT,            // which light brew Yan-Zhu and the small alementals use (BREW_CHOICE_*)
    DATA_BREW_DARK              // which dark brew Yan-Zhu and the large alementals use (BREW_CHOICE_*)
};

enum SBCreatureIds
{
    // Bosses
    NPC_OOK_OOK                 = 56637,
    NPC_HOPTALLUS               = 56717,
    NPC_YAN_ZHU                 = 59479,

    // Ook-Ook
    NPC_HOZEN_HOLLERER          = 56783,
    NPC_ROLLING_BARREL          = 56682,
    NPC_BARREL_TOSS_BUNNY       = 45979,

    // Hozen Party
    NPC_HOZEN_PARTY_ANIMAL_1    = 59684,
    NPC_HOZEN_PARTY_ANIMAL_2    = 57097,
    NPC_HOZEN_PARTY_ANIMAL_3    = 56927,
    NPC_DRUNKEN_HOZEN_BRAWLER   = 56862,
    NPC_SLEEPY_HOZEN_BRAWLER    = 56863,
    NPC_INFLAMED_HOZEN_BRAWLER  = 56924,
    NPC_SODDEN_HOZEN_BRAWLER    = 59605,
    NPC_HABANERO_BREW           = 56731,

    // Hoptallus
    NPC_NIBBLER                 = 65392,
    NPC_TRACKING_CARROT         = 59018,
    NPC_BIG_OL_HAMMER           = 59539,
    NPC_EXPLOSIVE_HOPPER        = 56718,
    NPC_BOPPER_SUMMONED         = 59426,
    NPC_BOPPER                  = 59551,
    NPC_HOPPER                  = 59464,
    NPC_HOPLING_1               = 59461,
    NPC_HOPLING_2               = 56631,
    NPC_HOPLING_3               = 59459,
    NPC_HOPLING_4               = 59458,
    NPC_HOPLING_5               = 59460,
    NPC_HOPLING_STATIC          = 60208,

    // Yan-Zhu the Uncasked
    NPC_UNCLE_GAO               = 59074,
    NPC_YEASTY_BREW_ALEMENTAL   = 59494,
    NPC_BUBBLING_BREW_ALEMENTAL = 59521,
    NPC_FIZZY_BREW_ALEMENTAL    = 59520,
    NPC_BLOATED_BREW_ALEMENTAL  = 59518,
    NPC_STOUT_BREW_ALEMENTAL    = 59519,
    NPC_BUBBLE_SHIELD           = 65522,
    NPC_FIZZY_BUBBLE            = 59799,
    NPC_BLOATED_STALKER         = 59482
};

enum SBGameObjectIds
{
    GO_OOK_OOK_EXIT_DOOR        = 211132,
    GO_HOPTALLUS_ENTRANCE       = 211133,
    GO_YAN_ZHU_ENTRANCE         = 211136,
    GO_SHAKING_KEG              = 211138
};

enum SBSharedSpells
{
    SPELL_BANANA_BAR            = 107297,
    SPELL_HOPPER_ANIM_REPLACEMENT = 114284,

    // Brews of Yan-Zhu
    SPELL_BLOATING_BREW         = 114929,
    SPELL_BLACKOUT_BREW         = 114930,
    SPELL_BUBBLING_BREW         = 114931,
    SPELL_YEASTY_BREW           = 114932,
    SPELL_FIZZY_BREW            = 114934
};

enum SBActions
{
    ACTION_OOK_OOK_INTRO        = 1,
    ACTION_PARTY_OVER,
    ACTION_NIBBLER_RUN
};

enum SBMisc
{
    HOZEN_SLAIN_FOR_OOK_OOK     = 40,

    // DATA_BREW_LIGHT / DATA_BREW_DARK values; 0 means not rolled yet
    BREW_CHOICE_FIRST           = 1,    // Yeasty / Bloating
    BREW_CHOICE_SECOND          = 2     // Bubbling / Blackout
};

template <class AI, class T>
inline AI* GetStormstoutBreweryAI(T* obj)
{
    return GetInstanceAI<AI>(obj, SBScriptName);
}

#define RegisterStormstoutBreweryCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetStormstoutBreweryAI)

#endif // _StormstoutBrewery_h__
