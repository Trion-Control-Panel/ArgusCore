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

#ifndef SIEGE_OF_ORGRIMMAR_H_
#define SIEGE_OF_ORGRIMMAR_H_

#include "CreatureAIImpl.h"
#include "Position.h"

#include <list>

class Creature;
class Unit;

constexpr char const* SOOScriptName = "instance_siege_of_orgrimmar";
constexpr char const* DataHeader = "SOO";

constexpr uint32 const MAX_FALLEN_PROTECTORS = 3;
constexpr uint32 const MAX_KORKRON_DARK_SHAMANS = 2;
constexpr uint32 const MAX_PARAGONS_OF_THE_KLAXXI = 9;

enum SOODataTypes
{
    // Encounters: Vale of Eternal Sorrows
    DATA_IMMERSEUS              = 0,
    DATA_FALLEN_PROTECTORS      = 1,
    DATA_NORUSHEN               = 2,
    DATA_SHA_OF_PRIDE           = 3,

    // Gates of Retribution
    DATA_GALAKRAS               = 4,
    DATA_IRON_JUGGERNAUT        = 5,
    DATA_KORKRON_DARK_SHAMANS   = 6,
    DATA_GENERAL_NAZGRIM        = 7,

    // The Underhold
    DATA_MALKOROK               = 8,
    DATA_SPOILS_OF_PANDARIA     = 9,
    DATA_THOK_THE_BLOODTHIRSTY  = 10,

    // Downfall
    DATA_SIEGECRAFTER_BLACKFUSE = 11,
    DATA_PARAGONS_OF_THE_KLAXXI = 12,
    DATA_GARROSH_HELLSCREAM     = 13,

    DATA_MAX_BOSS_DATA          = 14,

    DATA_SWIRL_TARGET,

    DATA_LOREWALKER_CHO_1,
    DATA_LOREWALKER_CHO_2,
    DATA_LOREWALKER_CHO_INTRO,
    DATA_LOREWALKER_CHO_INTRO_IMMERSEUS,

    DATA_ROOK_STONETOE,
    DATA_HE_SOFTFOOT,
    DATA_SUN_TENDERHEART,

    DATA_VANITY,
    DATA_ARROGANCE,
    DATA_ZEAL,

    DATA_PRESSURE_PLATE_EVENT,

    DATA_TEARS_OF_THE_VALE,

    DATA_AMALGAM_OF_CORRUPTION,

    DATA_LIGHT_CONTAINMENT_1,
    DATA_LIGHT_CONTAINMENT_2,
    DATA_LIGHT_CONTAINMENT_3,
    DATA_LIGHT_CONTAINMENT_4,
    DATA_LIGHT_CONTAINMENT_TOP,
    DATA_LIGHT_CONTAINMENT_BOTTOM,

    DATA_WEST_SHADOW_PRISON,
    DATA_WEST_SHADOW_PRISON_A,
    DATA_WEST_SHADOW_PRISON_B,
    DATA_WEST_SHADOW_PRISON_C,

    DATA_NORTH_SHADOW_PRISON,
    DATA_NORTH_SHADOW_PRISON_A,
    DATA_NORTH_SHADOW_PRISON_B,
    DATA_NORTH_SHADOW_PRISON_C,

    DATA_EAST_SHADOW_PRISON,
    DATA_EAST_SHADOW_PRISON_A,
    DATA_EAST_SHADOW_PRISON_B,
    DATA_EAST_SHADOW_PRISON_C,

    DATA_SOUTH_SHADOW_PRISON,
    DATA_SOUTH_SHADOW_PRISON_A,
    DATA_SOUTH_SHADOW_PRISON_B,
    DATA_SOUTH_SHADOW_PRISON_C,

    DATA_SHA_OF_PRIDE_NORUSHEN,

    DATA_VAULT_OF_FORBIDDEN_TREASURES,

    DATA_BEACH_CAPTURED,

    DATA_TEAM_IN_INSTANCE,

    DATA_FIRST_GALAKRAS_INTRO,
    DATA_KORKRON_CANNON_DESTROYED,
    DATA_START_GALAKRAS,
    DATA_RESET_GALAKRAS,
    DATA_WARLORD_ZAELA,

    DATA_VOLJIN_1,
    DATA_BAINE_BLOODHOOF_1,
    DATA_IRON_JUGGERNAUT_START,
    DATA_IRON_JUGGERNAUT_DEAD,

    DATA_EARTHBREAKER_HAROMM,
    DATA_WAVEBINDER_KARDRIS,
    DATA_AYSA_CLOUDSINGER,
    DATA_JI_FIREPAW,
    DATA_OVERSEER_KOMAK,

    DATA_UNLOCKED_STOCKPILE,
    DATA_SPOILS_OF_PANDARIA_GATE_NORTH,
    DATA_SPOILS_OF_PANDARIA_GATE_WEST,
    DATA_SPOILS_OF_PANDARIA_GATE_SOUTH,
    DATA_SPOILS_OF_PANDARIA_GATE_EAST,
    DATA_SPOILS_OF_PANDARIA_GATE_NORTH_WEST,
    DATA_SPOILS_OF_PANDARIA_GATE_SOUTH_EAST,
    DATA_SPOILS_OF_PANDARIA_LEVER_NORTH,
    DATA_SPOILS_OF_PANDARIA_LEVER_WEST,
    DATA_SPOILS_OF_PANDARIA_LEVER_SOUTH,
    DATA_SPOILS_OF_PANDARIA_LEVER_EAST,

    DATA_THOK_THE_BLOODTHRISTY_INTRO,
    DATA_ENRAGED_MUSHAN_BEAST,
    DATA_STARVED_YETTI,
    DATA_SAUROK_PRISON_1,
    DATA_SAUROK_PRISON_2,
    DATA_YAUNGOL_PRISON_1,
    DATA_YAUNGOL_PRISON_2,
    DATA_JINYU_PRISON_1,
    DATA_JINYU_PRISON_2,

    DATA_BLACKFUSE_INTRO,

    DATA_GARROSH_HELLSCREAM_INTRO,
    DATA_GARROSH_HELLSCREAM_ENERGY
};

enum SOOCreatureIds
{
    NPC_LOREWALKER_CHO_1                = 73330, // near the entrance and Immerseus
    NPC_LOREWALKER_CHO_2                = 72872, // near the Sha of Pride

    NPC_VANITY                          = 72662,
    NPC_ARROGANCE                       = 72663,
    NPC_ZEAL                            = 72661,
    NPC_PRESSURE_PLATE                  = 73124,

    // Immerseus
    NPC_IMMERSEUS                       = 71543,
    NPC_SWIRL_TARGET                    = 71550,

    // Fallen Protectors
    NPC_ROOK_STONETOE                   = 71475,
    NPC_HE_SOFTFOOT                     = 71479,
    NPC_SUN_TENDERHEART                 = 71480,

    // Norushen
    NPC_NORUSHEN                        = 71967,
    NPC_AMALGAM_OF_CORRUPTION           = 72276,
    NPC_SUN_TENDERHEART_1               = 72000, // in the healer's test

    // Sha of Pride
    NPC_SHA_OF_PRIDE                    = 71734,
    NPC_NORUSHEN_1                      = 71965, // near the Sha of Pride, not a boss
    NPC_LINGERING_CORRUPTION            = 72791, // trash that triggers the Sha of Pride

    NPC_LORTHEMAR_THERON_1              = 73605, // after the Sha's death
    NPC_JAINA_PROUDMOORE_1              = 73598, // after the Sha's death
    NPC_PORTAL_TO_ORGRIMMAR_1           = 73535,
    NPC_PORTAL_TO_ORGRIMMAR_2           = 73536,

    // Galakras
    NPC_GALAKRAS                        = 72249,
    NPC_WARLORD_ZAELA                   = 72248,
    NPC_JAINA_PROUDMOORE_2              = 72302,
    NPC_KING_VARIAN_WRYNN_2             = 72311,
    NPC_SYLVANAS_WINDRUNNER_2           = 72561,
    NPC_LORTHEMAR_THERON_2              = 72560,
    NPC_AETHAS_SUNREAVER                = 73909,

    // Iron Juggernaut
    NPC_IRON_JUGGERNAUT                 = 71466,
    NPC_VOLJIN_1                        = 73942, // before the boss
    NPC_BAINE_BLOODHOOF_1               = 73941, // before the boss

    // Kor'kron Dark Shamans
    NPC_EARTHBREAKER_HAROMM             = 71859,
    NPC_WAVEBINDER_KARDRIS              = 71858,
    NPC_AYSA_CLOUDSINGER                = 72438,
    NPC_JI_FIREPAW                      = 72454,
    NPC_OVERSEER_KOMAK                  = 72455,

    // General Nazgrim
    NPC_GENERAL_NAZGRIM                 = 71515,

    // Malkorok
    NPC_MALKOROK                        = 71454,

    // Spoils of Pandaria
    NPC_SECURED_STOCKPILE_OF_PANDAREN_SPOILS = 71889,

    // Thok the Bloodthirsty
    NPC_THOK_THE_BLOODTHIRSTY           = 71529,

    // Siegecrafter Blackfuse
    NPC_SIEGECRAFTER_BLACKFUSE          = 71504,

    // Paragons of the Klaxxi
    NPC_KLAXXI_PARAGONS                 = 71592, // controller
    NPC_KILRUK_THE_WIND_REAVER          = 71161,
    NPC_XARIL_THE_POISONED_MIND         = 71157,
    NPC_KAZTIK_THE_MANIPULATOR          = 71156,
    NPC_KORVEN_THE_PRIME                = 71155,
    NPC_IYYOKUK_THE_LUCID               = 71160,
    NPC_KAROZ_THE_LOCUST                = 71154,
    NPC_SKEER_THE_BLOODSEEKER           = 71152,
    NPC_RIKKAL_THE_DISSECTOR            = 71158,
    NPC_HISEK_THE_SWARMKEEPER           = 71153,

    // Garrosh Hellscream
    NPC_GARROSH_HELLSCREAM              = 71865
};

enum SOOGameObjectIds
{
    GO_PRESSURE_PLATE_DOOR              = 221663,
    GO_IMMERSEUS_DOOR                   = 221245,
    GO_SHA_ENERGY_WALL                  = 221602, // Fallen Protectors
    GO_MYSTERIOUS_ORNATE_DOOR           = 221620,

    // Immerseus chest: one entry per pre-6.0 difficulty in the reference; 232092/232093/233028 are not in the 7.3.5 data
    GO_TEARS_OF_THE_VALE_10N            = 221776,
    GO_TEARS_OF_THE_VALE_25N            = 223236,
    GO_TEARS_OF_THE_VALE_10H            = 223237,
    GO_TEARS_OF_THE_VALE_25H            = 223238,

    GO_NORUSHEN_EXIT                    = 221447,

    GO_LIGHT_CONTAINMENT_1              = 223142,
    GO_LIGHT_CONTAINMENT_2              = 223143,
    GO_LIGHT_CONTAINMENT_3              = 223144,
    GO_LIGHT_CONTAINMENT_4              = 223145,
    GO_LIGHT_CONTAINMENT_TOP            = 223146,
    GO_LIGHT_CONTAINMENT_BOTTOM         = 223147,

    GO_PRIDE_ENTRANCE                   = 221446,

    GO_WEST_SHADOW_PRISON               = 221676,
    GO_NORTH_SHADOW_PRISON              = 221677,
    GO_EAST_SHADOW_PRISON               = 221678,
    GO_SOUTH_SHADOW_PRISON              = 221679,

    GO_WEST_SHADOW_PRISON_A             = 221758,
    GO_WEST_SHADOW_PRISON_B             = 221759,
    GO_WEST_SHADOW_PRISON_C             = 221757,

    GO_NORTH_SHADOW_PRISON_A            = 221755,
    GO_NORTH_SHADOW_PRISON_B            = 221750,
    GO_NORTH_SHADOW_PRISON_C            = 221754,

    GO_EAST_SHADOW_PRISON_A             = 221753,
    GO_EAST_SHADOW_PRISON_B             = 221751,
    GO_EAST_SHADOW_PRISON_C             = 221752,

    GO_SOUTH_SHADOW_PRISON_A            = 221761,
    GO_SOUTH_SHADOW_PRISON_B            = 221760,
    GO_SOUTH_SHADOW_PRISON_C            = 221756,

    GO_VAULT_OF_FORBIDDEN_TREASURES_10  = 221739,
    GO_VAULT_OF_FORBIDDEN_TREASURES_25  = 221740,
    GO_VAULT_OF_FORBIDDEN_TREASURES_10H = 221741,
    GO_VAULT_OF_FORBIDDEN_TREASURES_25H = 221742,

    GO_MINOR_PORTAL                     = 221522,

    GO_WIND_DOOR                        = 223219, // Iron Juggernaut entrance

    GO_ORGRIMMAR_FRONT_GATE             = 223120, // Iron Juggernaut exit
    GO_GATES_OF_ORGRIMMAR               = 223739, // Iron Juggernaut exit
    GO_OGRAID_FRONT_GATE_BACK           = 223814, // before the Dark Shamans
    GO_RUSTED_IRON_PORTCULLIS           = 223231, // after the Dark Shamans
    GO_NAZGRIM_ENTRY_DOOR               = 223276, // General Nazgrim entrance

    GO_MASSIVE_IRONBOUND_DOOR_1         = 221793, // General Nazgrim exit

    GO_ORGRIMMAR_ELEVATOR               = 220364, // after General Nazgrim

    GO_MASSIVE_IRONBOUND_DOOR_4         = 221622, // after Malkorok
    GO_MASSIVE_IRONBOUND_DOOR_5         = 221911, // after Malkorok
    GO_MASSIVE_IRONBOUND_DOOR_2         = 223056, // Spoils of Pandaria entrance

    // Spoils of Pandaria
    GO_IRON_GATE_NORTH                  = 221798,
    GO_IRON_GATE_EAST                   = 221800,
    GO_IRON_GATE_WEST                   = 221799,
    GO_IRON_GATE_SOUTH                  = 221801,
    GO_IRON_GATE_NORTH_WEST             = 223032,
    GO_IRON_GATE_SOUTH_EAST             = 223033,
    GO_IRON_GATE_OUT_1                  = 221796,
    GO_IRON_GATE_OUT_2                  = 221797,
    GO_IRON_GATE_OUT_3                  = 221795,
    GO_IRON_GATE_OUT_4                  = 221794,

    GO_UNLOCKED_STOCKPILE_OF_PANDAREN_SPOILS_10  = 222749,
    GO_UNLOCKED_STOCKPILE_OF_PANDAREN_SPOILS_25  = 222750,
    GO_UNLOCKED_STOCKPILE_OF_PANDAREN_SPOILS_10H = 222751,
    GO_UNLOCKED_STOCKPILE_OF_PANDAREN_SPOILS_25H = 222752,

    GO_SECURED_STOCKPILE                    = 220823,
    GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_NORTH  = 221771,
    GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_WEST   = 221773,
    GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_SOUTH  = 221772,
    GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_EAST   = 221774,

    GO_MASSIVE_IRONBOUND_DOOR_3         = 223058, // Spoils of Pandaria exit

    GO_OGRAID_LARGE_DOOR                = 223805, // Thok the Bloodthirsty entrance/exit
    GO_TREX_DOOR                        = 223222, // Thok's cage
    GO_SAUROK_PRISON_1                  = 222046,
    GO_SAUROK_PRISON_2                  = 222047,
    GO_YAUNGOL_PRISON_1                 = 223005,
    GO_YAUNGOL_PRISON_2                 = 223006,
    GO_JINYU_PRISON_1                   = 222010,
    GO_JINYU_PRISON_2                   = 222011,

    GO_MASSIVE_IRONBOUND_DOOR_6         = 223057, // Siegeworks entrance
    GO_MASSIVE_IRONBOUND_DOOR_7         = 221912, // to the Paragons after Blackfuse
    GO_MASSIVE_IRONBOUND_DOOR_8         = 223235, // after the Paragons

    GO_SANCTUM_DOOR                     = 221792,

    GO_ENTRANCE_1                       = 221438, // Garrosh's room
    GO_ENTRANCE_2                       = 221441, // Garrosh's room
    GO_SOUTH_EAST_DOOR                  = 221439, // Garrosh's room
    GO_SOUTH_WEST_DOOR                  = 221440  // Garrosh's room
};

enum SOOShadowPrisons : uint8
{
    SHADOW_PRISON_WEST  = 0,
    SHADOW_PRISON_NORTH = 1,
    SHADOW_PRISON_EAST  = 2,
    SHADOW_PRISON_SOUTH = 3,

    MAX_SHADOW_PRISONS  = 4
};

enum SOOShadowPrisonTraps : uint8
{
    SHADOW_PRISON_TRAP_A    = 0,
    SHADOW_PRISON_TRAP_B    = 1,
    SHADOW_PRISON_TRAP_C    = 2,

    MAX_SHADOW_PRISON_TRAPS = 3
};

enum SOOInstanceSpells
{
    SPELL_GOREHOWL                      = 146058, // the weapon on the floor after the Sha of Pride's death

    SPELL_MINOR_PORTAL                  = 145531,
    SPELL_MINOR_PORTAL_TELEPORT_PLAYER  = 145524, // teleports players to the docks
    SPELL_TELEPORT_TO_DOCKS             = 149563, // for npcs
    SPELL_MINOR_PORTAL_TELEPORT_NPC     = 149564, // for npcs

    SPELL_PRESSURE_PLATE                = 147626
};

enum SOOInstanceEvents
{
    EVENT_SPAWN_NPC_SHA_OF_PRIDE    = 100,
    EVENT_FIRST_GALAKRAS_INTRO,
    EVENT_SECOND_GALAKRAS_INTRO,
    EVENT_START_GALAKRAS,
    EVENT_PRESSURE_PLATE            = 37642
};

enum SOOInstanceActions
{
    ACTION_SHA_OF_PRIDE_JAINA = 100,
    ACTION_SHA_OF_PRIDE_LORTHEMAR,

    ACTION_FIRST_INTRO_GALAKRAS,
    ACTION_SECOND_INTRO_GALAKRAS,
    ACTION_START_GALAKRAS,
    ACTION_RESET_GALAKRAS,
    ACTION_END_GALAKRAS,

    ACTION_IRON_JUGGERNAUT_INTRO,
    ACTION_IRON_JUGGERNAUT_START,
    ACTION_IRON_JUGGERNAUT_DEAD,

    ACTION_THOK_THE_BLOODTHIRSTY_INTRO,

    ACTION_GARROSH_HELLSCREAM_INTRO
};

enum SOOInstanceWorldStates
{
    WORLDSTATE_SPOILS_OF_PANDARIA_TIMER         = 8381,
    WORLDSTATE_SPOILS_OF_PANDARIA_TIMER_VISUAL  = 8431
};

namespace SiegeOfOrgrimmar
{
    // Casts (isAura false) or adds (isAura true) spellId on every player within range of searcher.
    void ApplySpellToPlayersInRange(Unit* searcher, uint32 spellId, float range, bool isAura);

    // Keeps a set of auras applied on everything on the owner's threat list while it is in combat (refreshed every 10 seconds).
    class CombatAuraHelper
    {
        public:
            explicit CombatAuraHelper(Creature* owner);

            void RegisterCombatAura(uint32 spellId);
            void UnregisterCombatAura(uint32 spellId);
            void UpdateCombatAuras(uint32 diff);

        private:
            Creature* _owner;
            uint32 _combatAurasTimer;
            std::list<uint32> _combatAuras;
    };
}

template <class AI, class T>
inline AI* GetSiegeOfOrgrimmarAI(T* obj)
{
    return GetInstanceAI<AI>(obj, SOOScriptName);
}

#define RegisterSiegeOfOrgrimmarCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetSiegeOfOrgrimmarAI)
#define RegisterSiegeOfOrgrimmarGameObjectAI(ai_name) RegisterGameObjectAIWithFactory(ai_name, GetSiegeOfOrgrimmarAI)

#endif // SIEGE_OF_ORGRIMMAR_H_
