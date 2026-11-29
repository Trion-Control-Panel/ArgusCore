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

#ifndef _Deadmines_h__
#define _Deadmines_h__

#include "CreatureAIImpl.h"
#include "Position.h"

constexpr char const* DMScriptName = "instance_deadmines";
constexpr char const* DataHeader = "DM";

constexpr uint32 const EncounterCount = 6;

enum DMDataTypes
{
    // Encounters
    BOSS_GLUBTOK                = 0,
    BOSS_HELIX_GEARBREAKER      = 1,
    BOSS_FOE_REAPER_5000        = 2,
    BOSS_ADMIRAL_RIPSNARL       = 3,
    BOSS_CAPTAIN_COOKIE         = 4,
    BOSS_VANESSA_VANCLEEF       = 5,

    // Vanessa's Nightmare (heroic): the stages that open doors and the nightmare as a whole
    DATA_NIGHTMARE_HELIX,
    DATA_NIGHTMARE_MECHANICAL,
    DATA_VANESSA_NIGHTMARE,

    // Vision of the Past (quest scene, phase 231)
    DATA_VISION_OF_THE_PAST,
    DATA_ALLIANCE_WARRIOR,
    DATA_ALLIANCE_ROGUE,
    DATA_ALLIANCE_PRIEST,
    DATA_ALLIANCE_HUNTER,
    DATA_ALLIANCE_MAGE,
    DATA_EDWIN_VANCLEEF,
    DATA_VANESSA_VANCLEEF_VISION,

    // Tracked creatures
    DATA_GLUBTOK_FIREWALL_PLATTER,
    DATA_LUMBERING_OAF,
    DATA_VANESSA_NOTE,
    DATA_VANESSA_INTRO,
    DATA_VANESSA_NIGHTMARE_NPC,
    DATA_VANESSA_ANCHOR_BUNNY,

    // Tracked gameobjects
    DATA_IRON_CLAD_DOOR,
    DATA_FOUNDRY_DOOR,
    DATA_MAST_ROOM_DOOR
};

enum DMCreatureIds
{
    // Bosses
    NPC_GLUBTOK                         = 47162,
    NPC_HELIX_GEARBREAKER               = 47296,
    NPC_FOE_REAPER_5000                 = 43778,
    NPC_ADMIRAL_RIPSNARL                = 47626,
    NPC_CAPTAIN_COOKIE                  = 47739,
    NPC_VANESSA_VAN_CLEEF               = 49541,

    // Encounter related
    NPC_GENERAL_PURPOSE_BUNNY_JMF       = 45979,
    NPC_GENERAL_PURPOSE_BUNNY_L2        = 47242,
    NPC_GLUBTOK_FIREWALL_PLATTER        = 48974,
    NPC_FIRE_BLOSSOM_BUNNY              = 47282,
    NPC_FROST_BLOSSOM_BUNNY             = 47284,
    NPC_LUMBERING_OAF                   = 47297,
    NPC_HELIX_CREW                      = 49136,
    NPC_MINE_RAT                        = 51462,
    NPC_DEFIAS_REAPER                   = 47403,
    NPC_DEFIAS_WATCHER                  = 47404,
    NPC_FOE_REAPER_TARGETING_BUNNY      = 47468,
    NPC_PROTOTYPE_REAPER                = 49208,
    NPC_VAPOR                           = 47714,
    NPC_COOKIES_CAULDRON                = 47754,
    NPC_SCORCH_MARK_BUNNY_JMF           = 48446,
    NPC_OGRE_HENCHMAN                   = 48230,
    NPC_DEFIAS_PIRATE                   = 48522,
    NPC_GOBLIN_ENGINEER                 = 48439,
    NPC_GOBLIN_CRAFTSMAN                = 48280,
    NPC_DEFIAS_SHADOWGUARD              = 48505,
    NPC_DEFIAS_ENFORCER                 = 48502,
    NPC_DEFIAS_BLOODWIZARD              = 48417,

    // Vanessa VanCleef (heroic)
    NPC_A_NOTE_FROM_VANESSA             = 49564,
    NPC_VANESSA_VAN_CLEEF_INTRO         = 49429,
    NPC_VANESSAS_TRAP_BUNNY             = 49454,
    NPC_STEAM_VALVE                     = 49457,
    NPC_VANESSA_ANCHOR_BUNNY_JMF        = 51624,
    NPC_ROPE                            = 49550,
    NPC_VANESSAS_ROPE_ANCHOR            = 49552,
    NPC_VANESSA_VAN_CLEEF_NIGHTMARE     = 49671,
    NPC_GLUBTOK_NIGHTMARE               = 49670,
    NPC_GLUBTOK_NIGHTMARE_FIRE_BUNNY    = 51594,
    NPC_HELIX_GEARBREAKER_NIGHTMARE     = 49674,
    NPC_NIGHTMARE_SKITTERLING           = 49493,
    NPC_DARKWEB_DEVOURER                = 49494,
    NPC_FOE_REAPER_5000_NIGHTMARE       = 49681,
    NPC_RIPSNARL_NIGHTMARE              = 49682,
    NPC_VANESSA_LIGHTNING_PLATTER       = 49520,
    NPC_VANESSA_LIGHTNING_STALKER       = 49521,
    NPC_ENRAGED_WORGEN                  = 49532,
    NPC_EMME_HARRINGTON                 = 49534,
    NPC_ERIK_HARRINGTON                 = 49535,
    NPC_JAMES_HARRINGTON                = 49539,

    // Vision of the Past
    NPC_VISION_OF_THE_PAST              = 42693,
    NPC_EDWIN_VANCLEEF                  = 42697,
    NPC_VANESSA_VAN_CLEEF_VISION        = 42371,
    NPC_DEFIAS_BLACKGUARD               = 42698,
    NPC_ALLIANCE_WARRIOR                = 42699,
    NPC_ALLIANCE_ROGUE                  = 42700,
    NPC_ALLIANCE_HUNTER                 = 42701,
    NPC_ALLIANCE_MAGE                   = 42702,
    NPC_ALLIANCE_PRIEST                 = 42703
};

enum DMGameObjectIds
{
    GO_FACTORY_DOOR     = 13965,
    GO_IRON_CLAD_DOOR   = 16397,
    GO_DEFIAS_CANNON    = 16398,
    GO_DOOR_LEVER       = 101833,
    GO_MAST_ROOM_DOOR   = 16400,
    GO_HEAVY_DOOR       = 17153,
    GO_HEAVY_DOOR_2     = 17154,
    GO_FOUNDRY_DOOR     = 16399
};

enum DMSharedSpells
{
    SPELL_NIGHTMARE_ELIXIR      = 92113,
    SPELL_OFF_LINE              = 88348,
    SPELL_NIGHTMARE_AURA        = 92563,
    SPELL_ROOT_SELF             = 18373
};

enum DMActions
{
    ACTION_VISION_START_FIGHT   = 1
};

Position const CaptainCookieSpawnPos   = { -88.1319f, -819.33f, 39.23453f, 0.0f };
Position const VanessaNoteSpawnPos     = { -74.36111f, -820.0139f, 40.67145f, 4.014257f };

template <class AI, class T>
inline AI* GetDeadminesAI(T* obj)
{
    return GetInstanceAI<AI>(obj, DMScriptName);
}

#define RegisterDeadminesCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetDeadminesAI)
#define RegisterDeadminesGameObjectAI(ai_name) RegisterGameObjectAIWithFactory(ai_name, GetDeadminesAI)

#endif // _Deadmines_h__
