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

#include "ScriptMgr.h"
#include "siege_of_orgrimmar.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "AreaTriggerDataStore.h"
#include "CellImpl.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "GridNotifiersImpl.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "MovementTypedefs.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SceneMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

#include <array>
#include <vector>

// No creature_text exists for 71504 in any source: these groups stay unbound (see the SQL fragment)
enum BlackfuseTexts
{
    SAY_BLACKFUSE_AGGRO                 = 0,
    SAY_BLACKFUSE_DEATH                 = 1,
    SAY_BLACKFUSE_WEAPON_DESTROYED      = 4,
    SAY_BLACKFUSE_SHREDDER              = 11,
    SAY_BLACKFUSE_KILL                  = 16,
    SAY_BLACKFUSE_OVERCHARGED_LASER     = 19,
    SAY_BLACKFUSE_OVERCHARGED_MAGNET    = 20,
    SAY_BLACKFUSE_OVERCHARGED_MISSILE   = 23,
    SAY_BLACKFUSE_CONVEYOR_EMOTE        = 24,
    SAY_BLACKFUSE_SHREDDER_EMOTE        = 25
};

enum BlackfuseSpells
{
    // Pipes
    SPELL_PIPE_TRANSFER_TRANSITION      = 143758, // teleport onto the conveyor (DEST_NEARBY_ENTRY), forces Pattern Recognition
    SPELL_PIPE_TRANSFER_EJECTION        = 143797, // teleport off the conveyor (DEST_NEARBY_ENTRY)
    SPELL_PIPE_TRANSFER_TO_ENTRANCE     = 145223, // teleport into the Siegeworks (DEST_NEARBY_DB)
    SPELL_PIPE_TRANSFER_TO_EXIT         = 145237, // teleport out of the Siegeworks (DEST_NEARBY_DB)
    SPELL_PIPE_TRANSFER_JUMP            = 143798, // rejection jump (DEST_NEARBY_ENTRY)
    SPELL_PATTERN_RECOGNITION           = 144236,

    // Siegecrafter Blackfuse
    SPELL_LOAD_SAWBLADE                 = 143264,
    SPELL_LAUNCH_SAWBLADE               = 143265,
    SPELL_LAUNCH_SAWBLADE_JUMP          = 143266, // jump, casts 144028 on arrival
    SPELL_LAUNCH_SAWBLADE_AOE           = 143291,
    SPELL_LAUNCH_SAWBLADE_AURA          = 143329, // areatrigger aura of the flying sawblade
    SPELL_SERRATED_SLASH_DMG            = 143328, // periodic damage on Automated Shredders
    SPELL_SERRATED_SLASH_KNOCKBACK      = 143327, // damage + knockback on players
    SPELL_PROTECTIVE_FRENZY             = 145365,
    SPELL_ELECTROSTATIC_CHARGE          = 143385,
    SPELL_AUTOMATIC_REPAIR_BEAM_HEAL    = 144213,
    SPELL_ENERGIZED_DEFENSIVE_MATRIX    = 148990,

    // Laser Array Bunny
    SPELL_CONVEYOR_DEATH_BEAM_DUMMY     = 144284,
    SPELL_CONVEYOR_DEATH_BEAM_AT        = 144282,
    SPELL_MATTER_PURIFICATION_BEAM      = 144335,

    // Steam Vent Bunny
    SPELL_STEAM_VENT                    = 145209,

    // Conveyor
    SPELL_ON_PLATFORM                   = 145480,
    SPELL_ON_CONVEYOR                   = 144287,

    // Deactivated weapons
    SPELL_TURRET_EXPLOSION              = 144510,
    SPELL_ELECTROMAGNETIC_BARRIER_DUMMY = 146663,
    SPELL_ELECTROMAGNETIC_BARRIER       = 145154,

    // Automated Shredder
    SPELL_REACTIVE_ARMOR                = 143387,
    SPELL_DEATH_FROM_ABOVE              = 144208,
    SPELL_DEATH_FROM_ABOVE_DMG          = 144210,
    SPELL_OVERLOAD                      = 145444,

    // Laser Turret
    SPELL_LOCKED_ON                     = 143828,
    SPELL_LASER_GROUND_EFFECT_PERIODIC  = 143829,
    SPELL_LASER_TURRET_TARGETTING_FORCE = 145906,
    SPELL_LASER_TURRET_TARGETTING_SUMMON = 143838,
    SPELL_DISINTEGRATION_LASER          = 143867,
    SPELL_SUPERHEATED_AURA              = 144040,
    SPELL_SUPERHEATED_DMG               = 143856,

    // Crawler Mine
    SPELL_BREAK_IN_PERIOD               = 145269,
    SPELL_READY_TO_GO                   = 145580,
    SPELL_CRAWLER_MINE_JUMP             = 144008, // jump, casts 144009 on arrival
    SPELL_CRAWLER_MINE_FIXATE_TARGETTING = 144009,
    SPELL_CRAWLER_MINE_FIXATE           = 144010,
    SPELL_DETONATE                      = 144026,

    // Electromagnet
    SPELL_MAGNETIC_CRUSH                = 143487, // normal: periodic 143357 + areatrigger 1038
    SPELL_MAGNETIC_CRUSH_DMG            = 144466,
    SPELL_MAGNETIC_PULSE                = 143357,
    SPELL_MAGNETIC_CRUSH_PULL           = 147369, // overcharged: forces 147458 + areatrigger 1038
    SPELL_MAGNETIC_CRUSH_PUSH           = 147370, // overcharged: forces 147380 + areatrigger 1286
    SPELL_MAGNETIC_PULSE_PULL           = 147458,
    SPELL_MAGNETIC_PULSE_PUSH           = 147380,

    // Shockwave Missile Turret
    SPELL_SHOCKWAVE_MISSILE_MISSILE     = 143640, // -> 143641, summons 72052
    SPELL_SHOCKWAVE_MISSILE_MISSILE_2   = 146153, // -> 146152, summons 72832
    SPELL_SHOCKWAVE_MISSILE_DMG_10      = 144658,
    SPELL_SHOCKWAVE_MISSILE_DMG_25      = 144660,
    SPELL_SHOCKWAVE_MISSILE_DMG_45      = 144661,
    SPELL_SHOCKWAVE_MISSILE_DMG_65      = 144662,
    SPELL_SHOCKWAVE_MISSILE_DMG_85      = 144663,
    SPELL_SHOCKWAVE_MISSILE_DMG_105     = 144664,
    SPELL_SHOCKWAVE_MISSILE_VISUAL_1    = 144647,
    SPELL_SHOCKWAVE_MISSILE_VISUAL_2    = 146155
};

enum BlackfuseCreatures
{
    NPC_BLACKFUSE_GOBLIN                = 72694, // the goblin riding the Siegecrafter's mech
    NPC_SAWBLADE                        = 71532,
    NPC_AUTOMATED_SHREDDER              = 71591,
    NPC_LASER_ARRAY_BUNNY               = 71910,

    NPC_DEACTIVATED_TURRET_VEHICLE      = 71614, // invisible carrier of the first conveyor
    NPC_DEACTIVATED_MISSILE_TURRET      = 71606,
    NPC_DISASSEMBLED_CRAWLER_MINES      = 71790,
    NPC_DEACTIVATED_LASER_TURRET        = 71751,
    NPC_DEACTIVATED_ELECTROMAGNET       = 71694,

    NPC_ACTIVATED_TURRET_VEHICLE        = 71637, // invisible carrier of the second conveyor
    NPC_ACTIVATED_TURRET_PLACEHOLDER    = 71639, // takes the slot of the weapon destroyed on the first conveyor
    NPC_ACTIVATED_MISSILE_TURRET_BASE   = 72027,
    NPC_ACTIVATED_MISSILE_TURRET        = 71638,
    NPC_SHOCKWAVE_MISSILE               = 72052,
    NPC_CRAWLER_MINE                    = 71788,
    NPC_ACTIVATED_ELECTROMAGNET         = 71696,
    NPC_ACTIVATED_LASER_TURRET_BASE     = 72015,
    NPC_ACTIVATED_LASER_TURRET          = 71752,
    NPC_LASER_TARGET_BUNNY              = 71740,

    NPC_OVERCHARGED_MISSILE_TURRET      = 72831,
    NPC_OVERCHARGED_SHOCKWAVE_MISSILE   = 72832,
    NPC_OVERCHARGED_CRAWLER_MINE        = 72668,
    NPC_OVERCHARGED_LASER_TURRET        = 72773,
    NPC_OVERCHARGED_ELECTROMAGNET       = 73387
};

enum BlackfuseEvents
{
    EVENT_BF_ELECTROSTATIC_CHARGE       = 1,
    EVENT_BF_LAUNCH_SAWBLADE,
    EVENT_BF_AUTOMATED_SHREDDER,
    EVENT_BF_SHREDDER_REPAIR,
    EVENT_BF_SPAWN_DEACTIVATED_WEAPONS,
    EVENT_BF_SPAWN_ACTIVATED_WEAPONS,

    EVENT_BF_OVERLOAD,
    EVENT_BF_DEATH_FROM_ABOVE,

    EVENT_BF_LASER_TURRET,
    EVENT_BF_LASER_TARGET_RETARGET,
    EVENT_BF_LASER_TARGET_STOP,

    EVENT_BF_CRAWLER_MINE_JUMP,
    EVENT_BF_CRAWLER_MINE_START,
    EVENT_BF_CRAWLER_MINE_READY_TO_GO,
    EVENT_BF_CRAWLER_MINE_CHECK,

    EVENT_BF_ELECTROMAGNET,
    EVENT_BF_ELECTROMAGNET_SWITCH,
    EVENT_BF_ELECTROMAGNET_REFRESH,

    EVENT_BF_SHOCKWAVE_MISSILE_TURRET,
    EVENT_BF_SHOCKWAVE_MISSILE
};

enum BlackfuseData
{
    DATA_BF_DESTROYED_WEAPON            = 1,
    DATA_BF_CRAWLER_MINE_INDEX,
    DATA_BF_CRAWLER_MINE_FIXATE,
    DATA_BF_SAWBLADE_ON_GROUND,
    DATA_BF_SAWBLADE_PULLED,
    DATA_BF_SAWBLADE_PUSHED
};

enum BlackfuseActions
{
    ACTION_BF_END_OF_FIRST_CONVEYOR     = 1,
    ACTION_BF_WEAPONS_READY,
    ACTION_BF_CRAWLER_MINE_START
};

enum BlackfuseMisc
{
    SEAT_SAWBLADE                       = 0,
    SEAT_BLACKFUSE                      = 1,

    POINT_END_OF_CONVEYOR               = 1,
    POINT_SAWBLADE_MAGNET               = 2,
    POINT_LASER_CIRCLE                  = 3,

    // AreaTriggerCreateProperties ids, from the misc values of the areatrigger effects
    AT_LAUNCH_SAWBLADE                  = 1021,
    AT_LASER_GROUND_EFFECT              = 1046,
    AT_CONVEYOR_DEATH_BEAM              = 1059,

    // SceneScriptPackage ids
    SCENE_PACKAGE_PIPE_TRANSITION       = 476, // player enters the conveyor
    SCENE_PACKAGE_PIPE_EJECTION         = 478, // player leaves the conveyor
    SCENE_PACKAGE_PIPE_REJECTION        = 497, // player cannot enter the conveyor / leave the Siegeworks
    SCENE_PACKAGE_PIPE_ENTRANCE         = 508, // player enters the Siegeworks
    SCENE_PACKAGE_PIPE_EXIT             = 509, // player leaves the Siegeworks
    SCENE_PACKAGE_ENTRANCE_REJECTION    = 569, // player cannot enter the Siegeworks

    // Eligibility world states of the "Lasers and Magnets and Drills! Oh My!" criteria (Criteria.db2): a criteria only
    // counts the kill while its world state is 0, so destroying a deactivated weapon of that type sets it to 1
    WORLD_STATE_LASER_DESTROYED         = 8437, // criteria 23772
    WORLD_STATE_MAGNET_DESTROYED        = 8435, // criteria 23773
    WORLD_STATE_MISSILE_DESTROYED       = 8438, // criteria 23774
    WORLD_STATE_MINES_DESTROYED         = 8434  // criteria 23775
};

enum BlackfuseWeaponTypes : uint8
{
    WEAPON_SHOCKWAVE_MISSILE_TURRET     = 0,
    WEAPON_LASER_TURRET,
    WEAPON_ELECTROMAGNET,
    WEAPON_CRAWLER_MINE,
    WEAPON_COUNT,

    WEAPON_NONE                         = WEAPON_COUNT
};

constexpr uint8 WEAPON_SEQUENCE_COUNT = 12;
constexpr uint8 WEAPONS_PER_LINE = 3;
constexpr uint8 CRAWLER_MINES_PER_SLOT = 3;
constexpr uint8 LASER_ARRAY_LINES = 5;
constexpr uint8 LASER_ARRAY_POINTS = 5;
constexpr uint8 SHOCKWAVE_MISSILE_POS_COUNT = 21;
constexpr uint8 SAWBLADE_PULL_POS_COUNT = 3;
constexpr uint8 SAWBLADE_PUSH_POS_COUNT = 9;

constexpr float SERRATED_SLASH_RANGE = 4.25f;
constexpr float LASER_GROUND_EFFECT_RANGE = 3.0f;
constexpr float ARENA_LEASH_RANGE = 65.0f;
constexpr float SHREDDER_REPAIR_RANGE = 30.0f;
constexpr float MAGNETIC_CRUSH_RANGE = 150.0f;
constexpr float MAGNETIC_CRUSH_MAGNITUDE = 2.0f;
// The weapons no longer ride vehicle seats (no 7.3.5 source has the carriers' VehicleId): they move one after another
constexpr float CONVEYOR_SLOT_SPACING = 10.0f;
constexpr float CONVEYOR_MINE_SPACING = 3.0f;
constexpr float CONVEYOR_SPEED = 8.0f;

BlackfuseWeaponTypes const WeaponSequences[WEAPON_SEQUENCE_COUNT][WEAPONS_PER_LINE] =
{
    { WEAPON_SHOCKWAVE_MISSILE_TURRET, WEAPON_CRAWLER_MINE, WEAPON_LASER_TURRET },
    { WEAPON_CRAWLER_MINE, WEAPON_LASER_TURRET, WEAPON_SHOCKWAVE_MISSILE_TURRET },
    { WEAPON_LASER_TURRET, WEAPON_ELECTROMAGNET, WEAPON_SHOCKWAVE_MISSILE_TURRET },
    { WEAPON_LASER_TURRET, WEAPON_SHOCKWAVE_MISSILE_TURRET, WEAPON_CRAWLER_MINE },
    { WEAPON_SHOCKWAVE_MISSILE_TURRET, WEAPON_ELECTROMAGNET, WEAPON_CRAWLER_MINE },
    { WEAPON_LASER_TURRET, WEAPON_CRAWLER_MINE, WEAPON_CRAWLER_MINE },
    { WEAPON_CRAWLER_MINE, WEAPON_LASER_TURRET, WEAPON_SHOCKWAVE_MISSILE_TURRET },
    { WEAPON_SHOCKWAVE_MISSILE_TURRET, WEAPON_ELECTROMAGNET, WEAPON_CRAWLER_MINE },
    { WEAPON_LASER_TURRET, WEAPON_CRAWLER_MINE, WEAPON_LASER_TURRET },
    { WEAPON_SHOCKWAVE_MISSILE_TURRET, WEAPON_LASER_TURRET, WEAPON_CRAWLER_MINE },
    { WEAPON_SHOCKWAVE_MISSILE_TURRET, WEAPON_ELECTROMAGNET, WEAPON_SHOCKWAVE_MISSILE_TURRET },
    { WEAPON_CRAWLER_MINE, WEAPON_ELECTROMAGNET, WEAPON_LASER_TURRET }
};

// Laser Array Bunnies over the first conveyor, from north-west to south-east
Position const LaserArrayPos[LASER_ARRAY_LINES][LASER_ARRAY_POINTS] =
{
    {
        { 1970.609f, -5494.204f, -303.2739f, 5.283258f },
        { 1976.499f, -5490.422f, -303.2739f, 5.283258f },
        { 1982.389f, -5486.639f, -303.2739f, 5.283258f },
        { 1988.279f, -5482.856f, -303.2739f, 5.283258f },
        { 1994.169f, -5479.074f, -303.2739f, 5.283258f }
    },
    {
        { 1999.539f, -5537.805f, -302.9146f, 5.283258f },
        { 2005.429f, -5534.022f, -302.9146f, 5.283258f },
        { 2011.319f, -5530.24f,  -302.9146f, 5.283258f },
        { 2017.209f, -5526.457f, -302.9146f, 5.283258f },
        { 2023.099f, -5522.675f, -302.9146f, 5.283258f }
    },
    {
        { 2017.534f, -5563.981f, -303.5679f, 5.283258f },
        { 2023.424f, -5560.199f, -303.5679f, 5.283258f },
        { 2029.314f, -5556.417f, -303.5679f, 5.283258f },
        { 2035.204f, -5552.634f, -303.5679f, 5.283258f },
        { 2041.094f, -5548.852f, -303.5679f, 5.283258f }
    },
    {
        { 2056.919f, -5572.532f, -303.2581f, 5.283258f },
        { 2051.029f, -5576.314f, -303.2581f, 5.283258f },
        { 2045.139f, -5580.097f, -303.2581f, 5.283258f },
        { 2039.249f, -5583.88f,  -303.2581f, 5.283258f },
        { 2033.359f, -5587.662f, -303.2581f, 5.283258f }
    },
    {
        { 2076.56f,  -5601.192f, -302.9146f, 5.283258f },
        { 2070.67f,  -5604.974f, -302.9146f, 5.283258f },
        { 2064.78f,  -5608.757f, -302.9146f, 5.283258f },
        { 2058.889f, -5612.54f,  -302.9146f, 5.283258f },
        { 2053.0f,   -5616.322f, -302.9146f, 5.283258f }
    }
};

Position const ShockwaveMissilePos[SHOCKWAVE_MISSILE_POS_COUNT] =
{
    { 1926.40f,    -5653.87f,    -309.31f },
    { 1957.464844f, -5557.352051f, -309.31f },
    { 1965.199951f, -5559.879395f, -309.31f },
    { 1973.733398f, -5565.924316f, -309.31f },
    { 1980.425049f, -5571.562012f, -309.31f },
    { 1988.175903f, -5578.030762f, -309.31f },
    { 1997.459106f, -5585.757324f, -309.31f },
    { 1991.042236f, -5595.712402f, -309.31f },
    { 1981.834106f, -5597.989746f, -309.31f },
    { 1970.801147f, -5592.247559f, -309.31f },
    { 1963.507813f, -5587.413086f, -309.31f },
    { 1957.432861f, -5582.482422f, -309.31f },
    { 1953.587158f, -5578.071777f, -309.31f },
    { 1950.186768f, -5569.683594f, -309.31f },
    { 1950.400879f, -5560.945313f, -309.31f },
    { 1953.021851f, -5553.578125f, -309.31f },
    { 1959.958862f, -5549.662109f, -309.08f },
    { 1964.802490f, -5549.130371f, -308.31f },
    { 1972.494873f, -5551.299316f, -308.31f },
    { 1977.761230f, -5554.484375f, -309.31f },
    { 1981.235840f, -5556.780273f, -309.31f }
};

Position const SawbladePullPos[SAWBLADE_PULL_POS_COUNT] =
{
    { 1892.182861f, -5618.150391f, -308.321320f },
    { 1899.715576f, -5637.610352f, -308.321320f },
    { 1914.891357f, -5657.220215f, -308.321320f }
};

Position const SawbladePushPos[SAWBLADE_PUSH_POS_COUNT] =
{
    { 2020.556274f, -5611.636719f, -308.320587f },
    { 2020.556274f, -5611.636719f, -308.320587f },
    { 2019.040649f, -5603.019043f, -308.320587f },
    { 2013.899170f, -5584.634277f, -308.320587f },
    { 2005.456787f, -5570.866699f, -308.320587f },
    { 1998.943481f, -5563.477539f, -308.320587f },
    { 1990.494751f, -5557.254395f, -308.320587f },
    { 1986.861328f, -5555.219727f, -308.320587f },
    { 1973.175659f, -5549.339844f, -308.320587f }
};

Position const FirstConveyorStartPos    = { 1962.337f, -5452.712f, -303.0483f, 5.305801f };
Position const FirstConveyorEndPos      = { 2095.06f,  -5652.94f,  -302.87f,   2.15f };
Position const SecondConveyorStartPos   = { 1935.752f, -5739.543f, -302.988f,  5.305801f };
Position const SecondConveyorEndPos     = { 1855.05f,  -5618.66f,  -302.87f,   2.23f };
Position const AutomatedShredderPos     = { 1975.13f,  -5637.32f,  -309.31f,   2.18f };
Position const CrawlerMineJumpPos       = { 1911.91f,  -5634.93f,  -309.31f,   0.53f };
Position const ArenaCenterPos           = { 1956.14f,  -5608.56f,  -309.32f,   2.14f };

namespace
{
    Creature* GetBlackfuse(WorldObject const* searcher)
    {
        if (InstanceScript* instance = searcher->GetInstanceScript())
            return instance->GetCreature(DATA_SIEGECRAFTER_BLACKFUSE);

        return nullptr;
    }

    bool IsOnConveyor(Unit const* unit)
    {
        return unit->HasAura(SPELL_ON_CONVEYOR);
    }

    bool HasAreaTriggerData(uint32 createPropertiesId)
    {
        return sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ .Id = createPropertiesId, .IsCustom = false }) != nullptr;
    }

    // The pipe teleports and jumps aim at DB positions or at creatures picked by conditions; no 7.3.5 source has either,
    // and without them the engine would teleport the player onto whatever unit is nearest. Only cast them once the data exists.
    bool HasPipeDestination(uint32 spellId)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!spellInfo)
            return false;

        SpellEffectInfo const& effect = spellInfo->GetEffect(EFFECT_0);
        for (Targets target : { effect.TargetA.GetTarget(), effect.TargetB.GetTarget() })
        {
            switch (target)
            {
                case TARGET_DEST_NEARBY_DB:
                {
                    auto positions = sSpellMgr->GetSpellTargetPositions(spellId, EFFECT_0);
                    if (positions.begin() == positions.end())
                        return false;
                    break;
                }
                case TARGET_DEST_NEARBY_ENTRY:
                    if (!effect.ImplicitTargetConditions || effect.ImplicitTargetConditions->empty())
                        return false;
                    break;
                default:
                    break;
            }
        }

        return true;
    }

    uint32 GetDeactivatedEntry(BlackfuseWeaponTypes type)
    {
        switch (type)
        {
            case WEAPON_SHOCKWAVE_MISSILE_TURRET:   return NPC_DEACTIVATED_MISSILE_TURRET;
            case WEAPON_LASER_TURRET:               return NPC_DEACTIVATED_LASER_TURRET;
            case WEAPON_ELECTROMAGNET:              return NPC_DEACTIVATED_ELECTROMAGNET;
            case WEAPON_CRAWLER_MINE:               return NPC_DISASSEMBLED_CRAWLER_MINES;
            default:                                return 0;
        }
    }

    BlackfuseWeaponTypes GetWeaponTypeByEntry(uint32 entry)
    {
        switch (entry)
        {
            case NPC_DEACTIVATED_MISSILE_TURRET:
            case NPC_ACTIVATED_MISSILE_TURRET:
            case NPC_OVERCHARGED_MISSILE_TURRET:
                return WEAPON_SHOCKWAVE_MISSILE_TURRET;
            case NPC_DEACTIVATED_LASER_TURRET:
            case NPC_ACTIVATED_LASER_TURRET:
            case NPC_OVERCHARGED_LASER_TURRET:
                return WEAPON_LASER_TURRET;
            case NPC_DEACTIVATED_ELECTROMAGNET:
            case NPC_ACTIVATED_ELECTROMAGNET:
            case NPC_OVERCHARGED_ELECTROMAGNET:
                return WEAPON_ELECTROMAGNET;
            case NPC_DISASSEMBLED_CRAWLER_MINES:
            case NPC_CRAWLER_MINE:
            case NPC_OVERCHARGED_CRAWLER_MINE:
                return WEAPON_CRAWLER_MINE;
            default:
                return WEAPON_NONE;
        }
    }

    int32 GetDestroyedWorldState(BlackfuseWeaponTypes type)
    {
        switch (type)
        {
            case WEAPON_SHOCKWAVE_MISSILE_TURRET:   return WORLD_STATE_MISSILE_DESTROYED;
            case WEAPON_LASER_TURRET:               return WORLD_STATE_LASER_DESTROYED;
            case WEAPON_ELECTROMAGNET:              return WORLD_STATE_MAGNET_DESTROYED;
            case WEAPON_CRAWLER_MINE:               return WORLD_STATE_MINES_DESTROYED;
            default:                                return 0;
        }
    }

    bool IsOverchargedEntry(uint32 entry)
    {
        switch (entry)
        {
            case NPC_OVERCHARGED_MISSILE_TURRET:
            case NPC_OVERCHARGED_SHOCKWAVE_MISSILE:
            case NPC_OVERCHARGED_LASER_TURRET:
            case NPC_OVERCHARGED_ELECTROMAGNET:
            case NPC_OVERCHARGED_CRAWLER_MINE:
                return true;
            default:
                return false;
        }
    }

    bool IsActivatedWeaponEntry(uint32 entry)
    {
        switch (entry)
        {
            case NPC_ACTIVATED_ELECTROMAGNET:
            case NPC_CRAWLER_MINE:
            case NPC_ACTIVATED_MISSILE_TURRET:
            case NPC_ACTIVATED_LASER_TURRET:
            case NPC_OVERCHARGED_ELECTROMAGNET:
            case NPC_OVERCHARGED_CRAWLER_MINE:
            case NPC_OVERCHARGED_MISSILE_TURRET:
            case NPC_OVERCHARGED_LASER_TURRET:
                return true;
            default:
                return false;
        }
    }

    // Position of a weapon on a conveyor: the slots follow one another along the belt, the crawler mines of a slot side by side
    Position GetConveyorPos(Position const& start, Position const& end, Position const& origin, uint8 slot, int8 lateral)
    {
        float const angle = start.GetAbsoluteAngle(end);
        float const back = CONVEYOR_SLOT_SPACING * slot;
        float const side = CONVEYOR_MINE_SPACING * lateral;
        return
        {
            origin.GetPositionX() - back * std::cos(angle) + side * std::cos(angle + float(M_PI) / 2.0f),
            origin.GetPositionY() - back * std::sin(angle) + side * std::sin(angle + float(M_PI) / 2.0f),
            origin.GetPositionZ(),
            angle
        };
    }

    Position const& GetNearestPullPosition(Unit const* magnet)
    {
        uint8 index = 0;
        for (uint8 i = 1; i < SAWBLADE_PULL_POS_COUNT; ++i)
            if (magnet->GetDistance(SawbladePullPos[i]) < magnet->GetDistance(SawbladePullPos[index]))
                index = i;

        return SawbladePullPos[index];
    }

    void SetPassiveVisual(Creature* creature, bool selectable)
    {
        creature->SetReactState(REACT_PASSIVE);
        creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        creature->SetImmuneToPC(true);
        if (!selectable)
            creature->SetUninteractible(true);
    }
}

// 71504 - Siegecrafter Blackfuse
struct boss_siegecrafter_blackfuse : public BossAI
{
    boss_siegecrafter_blackfuse(Creature* creature) : BossAI(creature, DATA_SIEGECRAFTER_BLACKFUSE), _weaponSequence(0),
        _lastDestroyedWeapon(WEAPON_NONE), _anyWeaponDestroyed(false), _overchargedWeapon(WEAPON_NONE)
    {
        me->setActive(true);
        me->SetBoundingRadius(6.0f);
        me->SetCombatReach(6.0f);
    }

    void Reset() override
    {
        _Reset();
        ClearEncounter();

        _weaponSequence = 0;
        _lastDestroyedWeapon = WEAPON_NONE;
        _anyWeaponDestroyed = false;
        _overchargedWeapon = WEAPON_NONE;
        _deactivatedLine.clear();
        _activatedLine.clear();

        for (uint8 i = 0; i < WEAPON_COUNT; ++i)
            instance->DoUpdateWorldState(GetDestroyedWorldState(BlackfuseWeaponTypes(i)), 0);

        LoadPassengers();

        me->SetReactState(REACT_DEFENSIVE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_BLACKFUSE_AGGRO);

        SummonLaserArrays();

        events.ScheduleEvent(EVENT_BF_SPAWN_DEACTIVATED_WEAPONS, 2s);
        events.ScheduleEvent(EVENT_BF_ELECTROSTATIC_CHARGE, 250ms);
        events.ScheduleEvent(EVENT_BF_LAUNCH_SAWBLADE, 10s);
        events.ScheduleEvent(EVENT_BF_AUTOMATED_SHREDDER, 35s);
        events.ScheduleEvent(EVENT_BF_SHREDDER_REPAIR, 3s);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        DoZoneInCombat();
    }

    void JustSummoned(Creature* summon) override
    {
        // The conveyor weapons, bunnies and sawblades must not be zoned into combat: only the Shredders fight
        summons.Summon(summon);

        if (summon->GetEntry() == NPC_AUTOMATED_SHREDDER && me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        BossAI::SummonedCreatureDespawn(summon);

        switch (summon->GetEntry())
        {
            case NPC_ACTIVATED_ELECTROMAGNET:
            case NPC_OVERCHARGED_ELECTROMAGNET:
                ReleaseMagnetVictims(summon->GetGUID());
                if (me->IsEngaged())
                    DespawnUsedSawblades();
                break;
            default:
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() == NPC_AUTOMATED_SHREDDER)
            DoCastSelf(SPELL_PROTECTIVE_FRENZY, true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_BLACKFUSE_DEATH);
        ClearEncounter();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_BLACKFUSE_KILL);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_BF_END_OF_FIRST_CONVEYOR:
                DespawnDeactivatedLine();
                events.ScheduleEvent(EVENT_BF_SPAWN_ACTIVATED_WEAPONS, 3s);
                break;
            case ACTION_BF_WEAPONS_READY:
                ActivateWeapons();
                break;
            default:
                break;
        }
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type == DATA_BF_DESTROYED_WEAPON && value < WEAPON_COUNT)
            HandleDestroyedWeapon(BlackfuseWeaponTypes(value));
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (me->GetDistance(me->GetHomePosition()) >= ARENA_LEASH_RANGE)
        {
            EnterEvadeMode(EvadeReason::Boundary);
            return;
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BF_ELECTROSTATIC_CHARGE:
                    DoCastVictim(SPELL_ELECTROSTATIC_CHARGE);
                    events.Repeat(17s);
                    break;
                case EVENT_BF_LAUNCH_SAWBLADE:
                    me->AddAura(SPELL_LOAD_SAWBLADE, me);
                    DoCastAOE(SPELL_LAUNCH_SAWBLADE_AOE);
                    events.Repeat(15s);
                    break;
                case EVENT_BF_AUTOMATED_SHREDDER:
                    Talk(SAY_BLACKFUSE_SHREDDER_EMOTE);
                    Talk(SAY_BLACKFUSE_SHREDDER);
                    me->SummonCreature(NPC_AUTOMATED_SHREDDER, AutomatedShredderPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
                    events.Repeat(60s);
                    break;
                case EVENT_BF_SHREDDER_REPAIR:
                    RepairAutomatedShredders();
                    events.Repeat(3s);
                    break;
                case EVENT_BF_SPAWN_DEACTIVATED_WEAPONS:
                    Talk(SAY_BLACKFUSE_CONVEYOR_EMOTE);
                    SpawnDeactivatedLine();
                    events.Repeat(65s);
                    break;
                case EVENT_BF_SPAWN_ACTIVATED_WEAPONS:
                    SpawnActivatedLine();
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    // The mech carries the goblin and a loaded sawblade on vehicle 2895 in the 5.4.8 data; the 7.3.5 template has no
    // VehicleId, so the passengers are only summoned when the boss has a vehicle kit
    void LoadPassengers()
    {
        if (!me->GetVehicleKit())
            return;

        if (Creature* goblin = me->SummonCreature(NPC_BLACKFUSE_GOBLIN, me->GetPosition()))
            goblin->EnterVehicle(me, SEAT_BLACKFUSE);

        if (Creature* sawblade = me->SummonCreature(NPC_SAWBLADE, me->GetPosition()))
            sawblade->EnterVehicle(me, SEAT_SAWBLADE);
    }

    // Two random beams of each middle row stay off so the conveyor can be crossed
    void SummonLaserArrays()
    {
        for (uint8 line = 0; line < LASER_ARRAY_LINES; ++line)
        {
            uint8 const skip1 = urand(0, 1);
            uint8 const skip2 = urand(2, LASER_ARRAY_POINTS - 1);

            for (uint8 point = 0; point < LASER_ARRAY_POINTS; ++point)
            {
                if (line > 0 && line < LASER_ARRAY_LINES - 1 && (point == skip1 || point == skip2))
                    continue;

                me->SummonCreature(NPC_LASER_ARRAY_BUNNY, LaserArrayPos[line][point]);
            }
        }
    }

    void ClearEncounter()
    {
        // Laser targets, missiles and mines are summoned by the weapons or by spells, not by the boss
        for (uint32 entry : { NPC_LASER_TARGET_BUNNY, NPC_SHOCKWAVE_MISSILE, NPC_OVERCHARGED_SHOCKWAVE_MISSILE, NPC_CRAWLER_MINE,
            NPC_OVERCHARGED_CRAWLER_MINE })
        {
            std::list<Creature*> creatures;
            me->GetCreatureListWithEntryInGrid(creatures, entry, 250.0f);
            for (Creature* creature : creatures)
                creature->DespawnOrUnsummon();
        }

        for (uint32 spellId : { SPELL_ELECTROSTATIC_CHARGE, SPELL_MAGNETIC_CRUSH_DMG, SPELL_SUPERHEATED_AURA, SPELL_LOCKED_ON,
            SPELL_CRAWLER_MINE_FIXATE, SPELL_PATTERN_RECOGNITION })
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
    }

    void RepairAutomatedShredders()
    {
        std::list<Creature*> shredders;
        me->GetCreatureListWithEntryInGrid(shredders, NPC_AUTOMATED_SHREDDER, 100.0f);
        for (Creature* shredder : shredders)
        {
            if (!shredder->IsAlive())
                continue;

            bool const inRange = me->GetDistance(shredder) <= SHREDDER_REPAIR_RANGE;
            if (inRange && !shredder->HasAura(SPELL_AUTOMATIC_REPAIR_BEAM_HEAL))
                DoCast(shredder, SPELL_AUTOMATIC_REPAIR_BEAM_HEAL, true);
            else if (!inRange)
                shredder->RemoveAurasDueToSpell(SPELL_AUTOMATIC_REPAIR_BEAM_HEAL);
        }
    }

    Creature* SummonOnConveyor(uint32 entry, Position const& start, Position const& end, uint8 slot, int8 lateral)
    {
        Creature* creature = me->SummonCreature(entry, GetConveyorPos(start, end, start, slot, lateral));
        if (!creature)
            return nullptr;

        creature->SetDisableGravity(true);
        creature->GetMotionMaster()->MovePoint(POINT_END_OF_CONVEYOR, GetConveyorPos(start, end, end, slot, lateral), false, {}, CONVEYOR_SPEED);
        return creature;
    }

    void SpawnDeactivatedLine()
    {
        if (_weaponSequence >= WEAPON_SEQUENCE_COUNT)
            _weaponSequence = 0;

        DespawnDeactivatedLine();

        // The carrier tells the boss when the line reaches the end of the belt
        if (Creature* carrier = SummonOnConveyor(NPC_DEACTIVATED_TURRET_VEHICLE, FirstConveyorStartPos, FirstConveyorEndPos, 0, 0))
            _deactivatedLine.push_back(carrier->GetGUID());

        for (uint8 slot = 0; slot < WEAPONS_PER_LINE; ++slot)
            if (Creature* weapon = SummonOnConveyor(GetDeactivatedEntry(WeaponSequences[_weaponSequence][slot]), FirstConveyorStartPos,
                FirstConveyorEndPos, slot, 0))
                _deactivatedLine.push_back(weapon->GetGUID());
    }

    void DespawnDeactivatedLine()
    {
        for (ObjectGuid const& guid : _deactivatedLine)
            if (Creature* creature = ObjectAccessor::GetCreature(*me, guid))
                creature->DespawnOrUnsummon();

        _deactivatedLine.clear();
    }

    void SpawnActivatedLine()
    {
        if (_weaponSequence >= WEAPON_SEQUENCE_COUNT)
            _weaponSequence = 0;

        // The previous line leaves; crawler mines that already jumped off stay until they explode
        for (ObjectGuid const& guid : _activatedLine)
            if (Creature* creature = ObjectAccessor::GetCreature(*me, guid))
                if (GetWeaponTypeByEntry(creature->GetEntry()) != WEAPON_CRAWLER_MINE || IsOnConveyor(creature) ||
                    (!creature->HasAura(SPELL_BREAK_IN_PERIOD) && !creature->HasAura(SPELL_READY_TO_GO)))
                    creature->DespawnOrUnsummon();

        _activatedLine.clear();
        _anyWeaponDestroyed = false;

        UpdateOverchargedWeapon();

        if (Creature* carrier = SummonOnConveyor(NPC_ACTIVATED_TURRET_VEHICLE, SecondConveyorStartPos, SecondConveyorEndPos, 0, 0))
            _activatedLine.push_back(carrier->GetGUID());

        for (uint8 slot = 0; slot < WEAPONS_PER_LINE; ++slot)
        {
            BlackfuseWeaponTypes const type = WeaponSequences[_weaponSequence][slot];
            bool const overcharged = type == _overchargedWeapon;
            std::vector<uint32> entries;

            if (type == _lastDestroyedWeapon)
            {
                entries.push_back(NPC_ACTIVATED_TURRET_PLACEHOLDER);
                _anyWeaponDestroyed = true;
            }
            else
            {
                switch (type)
                {
                    case WEAPON_SHOCKWAVE_MISSILE_TURRET:
                        entries = { NPC_ACTIVATED_MISSILE_TURRET_BASE, uint32(overcharged ? NPC_OVERCHARGED_MISSILE_TURRET : NPC_ACTIVATED_MISSILE_TURRET) };
                        break;
                    case WEAPON_LASER_TURRET:
                        entries = { NPC_ACTIVATED_LASER_TURRET_BASE, uint32(overcharged ? NPC_OVERCHARGED_LASER_TURRET : NPC_ACTIVATED_LASER_TURRET) };
                        break;
                    case WEAPON_ELECTROMAGNET:
                        entries = { uint32(overcharged ? NPC_OVERCHARGED_ELECTROMAGNET : NPC_ACTIVATED_ELECTROMAGNET) };
                        break;
                    case WEAPON_CRAWLER_MINE:
                    {
                        uint32 const mineEntry = overcharged ? NPC_OVERCHARGED_CRAWLER_MINE : NPC_CRAWLER_MINE;
                        for (uint8 i = 0; i < CRAWLER_MINES_PER_SLOT; ++i)
                        {
                            if (Creature* mine = SummonOnConveyor(mineEntry, SecondConveyorStartPos, SecondConveyorEndPos, slot, int8(i) - 1))
                            {
                                if (mine->IsAIEnabled())
                                    mine->AI()->SetData(DATA_BF_CRAWLER_MINE_INDEX, i);
                                _activatedLine.push_back(mine->GetGUID());
                            }
                        }
                        break;
                    }
                    default:
                        break;
                }
            }

            for (uint32 entry : entries)
                if (Creature* creature = SummonOnConveyor(entry, SecondConveyorStartPos, SecondConveyorEndPos, slot, 0))
                    _activatedLine.push_back(creature->GetGUID());
        }

        _lastDestroyedWeapon = WEAPON_NONE;
        ++_weaponSequence;
    }

    // Heroic and above: one weapon of each new line is overcharged, never the same type twice in a row
    void UpdateOverchargedWeapon()
    {
        if (!me->GetMap()->IsHeroicOrHigher())
            return;

        std::vector<BlackfuseWeaponTypes> candidates;
        for (uint8 slot = 0; slot < WEAPONS_PER_LINE; ++slot)
        {
            BlackfuseWeaponTypes const type = WeaponSequences[_weaponSequence][slot];
            if (type == _lastDestroyedWeapon || type == _overchargedWeapon)
                continue;

            candidates.push_back(type);
        }

        _overchargedWeapon = candidates.empty() ? WEAPON_ELECTROMAGNET : Trinity::Containers::SelectRandomContainerElement(candidates);
    }

    void ActivateWeapons()
    {
        for (ObjectGuid const& guid : _activatedLine)
            if (Creature* weapon = ObjectAccessor::GetCreature(*me, guid))
                if (IsActivatedWeaponEntry(weapon->GetEntry()) && weapon->IsAIEnabled())
                    weapon->AI()->DoAction(ACTION_BF_WEAPONS_READY);

        if (!_anyWeaponDestroyed)
            DoCastSelf(SPELL_ENERGIZED_DEFENSIVE_MATRIX, true);
    }

    void HandleDestroyedWeapon(BlackfuseWeaponTypes type)
    {
        Talk(SAY_BLACKFUSE_WEAPON_DESTROYED);

        _lastDestroyedWeapon = type;
        instance->DoUpdateWorldState(GetDestroyedWorldState(type), 1);

        // Only one weapon of a line can be destroyed: the barrier protects the others
        for (ObjectGuid const& guid : _deactivatedLine)
            if (Creature* weapon = ObjectAccessor::GetCreature(*me, guid))
                if (weapon->IsAlive() && GetWeaponTypeByEntry(weapon->GetEntry()) != WEAPON_NONE)
                    me->AddAura(SPELL_ELECTROMAGNETIC_BARRIER, weapon);
    }

    void ReleaseMagnetVictims(ObjectGuid magnetGuid)
    {
        me->GetMap()->DoOnPlayers([magnetGuid](Player* player)
        {
            player->RemoveMovementForce(magnetGuid);
            player->RemoveAurasDueToSpell(SPELL_MAGNETIC_CRUSH_DMG, magnetGuid);
        });
    }

    void DespawnUsedSawblades()
    {
        std::vector<Creature*> used;
        for (ObjectGuid const& guid : summons)
            if (guid.GetEntry() == NPC_SAWBLADE)
                if (Creature* sawblade = ObjectAccessor::GetCreature(*me, guid))
                    if (sawblade->IsAIEnabled() && (sawblade->AI()->GetData(DATA_BF_SAWBLADE_PULLED) || sawblade->AI()->GetData(DATA_BF_SAWBLADE_PUSHED)))
                        used.push_back(sawblade);

        for (Creature* sawblade : used)
            sawblade->DespawnOrUnsummon();
    }

    GuidVector _deactivatedLine;
    GuidVector _activatedLine;
    uint8 _weaponSequence;
    BlackfuseWeaponTypes _lastDestroyedWeapon;
    bool _anyWeaponDestroyed;
    BlackfuseWeaponTypes _overchargedWeapon;
};

// 72694 - Siegecrafter Blackfuse (the goblin riding the mech)
struct npc_siegecrafter_blackfuse_goblin : public ScriptedAI
{
    npc_siegecrafter_blackfuse_goblin(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
        SetPassiveVisual(me, false);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71532 - Sawblade
struct npc_siegecrafter_blackfuse_sawblade : public ScriptedAI
{
    npc_siegecrafter_blackfuse_sawblade(Creature* creature) : ScriptedAI(creature), _landed(false), _pulled(false), _pushed(false),
        _checkTimer(500)
    {
        SetPassiveVisual(me, false);
        me->SetDisableGravity(true);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        // 143266 removes its own aura on arrival (144028); the blade then rolls on the ground
        if (type == EFFECT_MOTION_TYPE && id == EVENT_JUMP && !_landed)
            _landed = true;
    }

    uint32 GetData(uint32 type) const override
    {
        switch (type)
        {
            case DATA_BF_SAWBLADE_ON_GROUND:    return _landed ? 1 : 0;
            case DATA_BF_SAWBLADE_PULLED:       return _pulled ? 1 : 0;
            case DATA_BF_SAWBLADE_PUSHED:       return _pushed ? 1 : 0;
            default:                            return 0;
        }
    }

    void SetData(uint32 type, uint32 /*value*/) override
    {
        if (type == DATA_BF_SAWBLADE_PULLED)
        {
            _pulled = true;
            _pushed = false;
        }
        else if (type == DATA_BF_SAWBLADE_PUSHED)
        {
            _pushed = true;
            _pulled = false;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_landed)
            return;

        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }
        _checkTimer = 1000;

        // The blade's areatrigger (1021) is in no 7.3.5 dump: hit what stands in it every second
        std::list<Unit*> targets;
        Trinity::AnyUnitInObjectRangeCheck check(me, SERRATED_SLASH_RANGE);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(me, targets, check);
        Cell::VisitAllObjects(me, searcher, SERRATED_SLASH_RANGE);

        GuidUnorderedSet inRange;
        for (Unit* target : targets)
        {
            if (!target->IsAlive() || IsOnConveyor(target) || me->GetExactDist2d(target) > SERRATED_SLASH_RANGE)
                continue;

            if (target->IsPlayer())
                target->CastSpell(target, SPELL_SERRATED_SLASH_KNOCKBACK, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(me->GetGUID()));
            else if (target->GetEntry() == NPC_AUTOMATED_SHREDDER)
            {
                inRange.insert(target->GetGUID());
                if (!target->HasAura(SPELL_SERRATED_SLASH_DMG, me->GetGUID()))
                    target->CastSpell(target, SPELL_SERRATED_SLASH_DMG, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(me->GetGUID()));
            }
        }

        // The Shredder damage aura has no duration: take it off the Shredders that left the blade
        for (ObjectGuid const& guid : _slashedShredders)
            if (!inRange.count(guid))
                if (Creature* shredder = ObjectAccessor::GetCreature(*me, guid))
                    shredder->RemoveAurasDueToSpell(SPELL_SERRATED_SLASH_DMG, me->GetGUID());

        _slashedShredders = std::move(inRange);
    }

private:
    bool _landed;
    bool _pulled;
    bool _pushed;
    uint32 _checkTimer;
    GuidUnorderedSet _slashedShredders;
};

// 71591 - Automated Shredder
struct npc_siegecrafter_blackfuse_automated_shredder : public ScriptedAI
{
    npc_siegecrafter_blackfuse_automated_shredder(Creature* creature) : ScriptedAI(creature)
    {
        // Electrostatic Charge raises the tank's damage against targets in this aura state (misc value of 143385 effect 2)
        me->ModifyAuraState(AURA_STATE_RAID_ENCOUNTER_2, true);
    }

    void Reset() override
    {
        _events.Reset();
        me->AddAura(SPELL_REACTIVE_ARMOR, me);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_BF_OVERLOAD, 10s);
        _events.ScheduleEvent(EVENT_BF_DEATH_FROM_ABOVE, 18s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        // Landing of the Death From Above knockback
        if (type == EFFECT_MOTION_TYPE && id == 0 && me->IsAlive())
        {
            DoCastAOE(SPELL_DEATH_FROM_ABOVE_DMG, true);
            me->SetReactState(REACT_AGGRESSIVE);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == EFFECT_MOTION_TYPE)
            return;

        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BF_OVERLOAD:
                    DoCastAOE(SPELL_OVERLOAD);
                    _events.Repeat(10s);
                    break;
                case EVENT_BF_DEATH_FROM_ABOVE:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    DoCastSelf(SPELL_DEATH_FROM_ABOVE);
                    _events.Repeat(40s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 71614 - Deactivated Turret Vehicle, 71637 - Activated Turret Vehicle: invisible lead of a conveyor line
struct npc_siegecrafter_blackfuse_conveyor_carrier : public ScriptedAI
{
    npc_siegecrafter_blackfuse_conveyor_carrier(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
        SetPassiveVisual(me, false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_END_OF_CONVEYOR)
            return;

        if (Creature* blackfuse = GetBlackfuse(me))
            if (blackfuse->IsAIEnabled())
                blackfuse->AI()->DoAction(me->GetEntry() == NPC_DEACTIVATED_TURRET_VEHICLE ? ACTION_BF_END_OF_FIRST_CONVEYOR : ACTION_BF_WEAPONS_READY);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71606 - Deactivated Missile Turret, 71790 - Disassembled Crawler Mines, 71751 - Deactivated Laser Turret,
// 71694 - Deactivated Electromagnet
struct npc_siegecrafter_blackfuse_deactivated_weapon : public ScriptedAI
{
    npc_siegecrafter_blackfuse_deactivated_weapon(Creature* creature) : ScriptedAI(creature),
        _weaponType(GetWeaponTypeByEntry(creature->GetEntry()))
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (_weaponType == WEAPON_NONE)
            return;

        DoCastSelf(SPELL_TURRET_EXPLOSION, true);

        if (Creature* blackfuse = GetBlackfuse(me))
            if (blackfuse->IsAIEnabled())
                blackfuse->AI()->SetData(DATA_BF_DESTROYED_WEAPON, _weaponType);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    BlackfuseWeaponTypes _weaponType;
};

// 71639 - Activated Turret Placeholder, 72027 - Activated Missile Turret Base, 72015 - Activated Laser Turret Base
struct npc_siegecrafter_blackfuse_activated_weapon_base : public ScriptedAI
{
    npc_siegecrafter_blackfuse_activated_weapon_base(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
        SetPassiveVisual(me, false);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// Common part of the activated weapons: they wake up when their line reaches the end of the second conveyor
struct npc_siegecrafter_blackfuse_activated_weaponAI : public ScriptedAI
{
    npc_siegecrafter_blackfuse_activated_weaponAI(Creature* creature) : ScriptedAI(creature), _activated(false)
    {
        me->setActive(true);
        SetPassiveVisual(me, true);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_BF_WEAPONS_READY || _activated)
            return;

        _activated = true;
        DoActivateWeapon();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
            ExecuteEvent(eventId);
    }

protected:
    bool IsOvercharged() const { return IsOverchargedEntry(me->GetEntry()); }

    void TalkBlackfuse(uint8 textId)
    {
        if (Creature* blackfuse = GetBlackfuse(me))
            if (blackfuse->IsAIEnabled())
                blackfuse->AI()->Talk(textId);
    }

    virtual void DoActivateWeapon() { }
    virtual void ExecuteEvent(uint32 /*eventId*/) { }

    EventMap _events;
    bool _activated;
};

// 71752 - Activated Laser Turret, 72773 - Overcharged Laser Turret
struct npc_siegecrafter_blackfuse_laser_turret : public npc_siegecrafter_blackfuse_activated_weaponAI
{
    npc_siegecrafter_blackfuse_laser_turret(Creature* creature) : npc_siegecrafter_blackfuse_activated_weaponAI(creature) { }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_LASER_TARGET_BUNNY)
            DoCast(summon, SPELL_DISINTEGRATION_LASER, true);
    }

private:
    void DoActivateWeapon() override
    {
        _events.ScheduleEvent(EVENT_BF_LASER_TURRET, 1s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_BF_LASER_TURRET)
            return;

        if (IsOvercharged())
        {
            TalkBlackfuse(SAY_BLACKFUSE_OVERCHARGED_LASER);
            SummonLaserCircle(20.0f, 2.0f * float(M_PI));
            SummonLaserCircle(40.0f, float(M_PI) / 2.0f);
            SummonLaserCircle(60.0f, 3.0f * float(M_PI) / 2.0f);
        }
        else
            DoCastSelf(SPELL_LASER_TURRET_TARGETTING_FORCE);
    }

    // Overcharged: three lasers sweep circles around the platform, each with a gap at a different angle
    void SummonLaserCircle(float radius, float startAngle)
    {
        constexpr uint8 sectors = 32;
        float const step = -float(M_PI) / (sectors / 2);

        std::vector<G3D::Vector3> points;
        float angle = startAngle;
        for (uint8 i = 0; i < sectors - 1; ++i, angle += step)
            points.emplace_back(ArenaCenterPos.GetPositionX() + radius * std::cos(angle), ArenaCenterPos.GetPositionY() + radius * std::sin(angle),
                ArenaCenterPos.GetPositionZ());

        Creature* laser = me->SummonCreature(NPC_LASER_TARGET_BUNNY, points[0].x, points[0].y, points[0].z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 2min);
        if (!laser)
            return;

        laser->AddAura(SPELL_LASER_GROUND_EFFECT_PERIODIC, laser);
        laser->GetMotionMaster()->LaunchMoveSpline([points = std::move(points)](Movement::MoveSplineInit& init)
        {
            for (G3D::Vector3 const& point : points)
                init.Path().push_back(point);

            init.SetWalk(false);
            init.SetSmooth();
            init.SetVelocity(10.0f);
        }, POINT_LASER_CIRCLE);
    }
};

// 71740 - Laser Target Bunny
struct npc_siegecrafter_blackfuse_laser_target : public ScriptedAI
{
    npc_siegecrafter_blackfuse_laser_target(Creature* creature) : ScriptedAI(creature), _overcharged(false)
    {
        SetPassiveVisual(me, false);
        me->SetSpeedRate(MOVE_RUN, 0.7857143f);
        me->SetSpeedRate(MOVE_WALK, 2.2f);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _overcharged = summoner && summoner->GetEntry() == NPC_OVERCHARGED_LASER_TURRET;
        if (_overcharged)
            return;

        // 15 s on a first target, 15 s on a second one, then the trail stays for 50 s
        _events.ScheduleEvent(EVENT_BF_LASER_TARGET_RETARGET, 2s);
        _events.ScheduleEvent(EVENT_BF_LASER_TARGET_RETARGET, 16s);
        _events.ScheduleEvent(EVENT_BF_LASER_TARGET_STOP, 31s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (_overcharged && type == EFFECT_MOTION_TYPE && id == POINT_LASER_CIRCLE)
        {
            me->RemoveAurasDueToSpell(SPELL_DISINTEGRATION_LASER);
            me->RemoveAurasDueToSpell(SPELL_LASER_GROUND_EFFECT_PERIODIC);
            me->DespawnOrUnsummon(50s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BF_LASER_TARGET_RETARGET:
                    SelectNextTarget();
                    break;
                case EVENT_BF_LASER_TARGET_STOP:
                    ClearTarget();
                    me->RemoveAurasDueToSpell(SPELL_DISINTEGRATION_LASER);
                    me->DespawnOrUnsummon(50s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    // The bunny has no threat list: pick the nearest living player on the platform
    void SelectNextTarget()
    {
        ClearTarget();

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 150.0f);
        players.remove_if([](Player const* player) { return player->IsGameMaster() || IsOnConveyor(player); });
        if (players.empty())
            return;

        players.sort(Trinity::ObjectDistanceOrderPred(me));
        Player* target = players.front();

        if (!me->HasAura(SPELL_LASER_GROUND_EFFECT_PERIODIC))
            me->AddAura(SPELL_LASER_GROUND_EFFECT_PERIODIC, me);

        DoCast(target, SPELL_LOCKED_ON, true);
        me->GetMotionMaster()->MoveFollow(target, 0.0f);
        _targetGuid = target->GetGUID();
    }

    void ClearTarget()
    {
        me->GetMotionMaster()->Clear();
        me->StopMoving();
        me->RemoveAurasDueToSpell(SPELL_LASER_GROUND_EFFECT_PERIODIC);

        if (Unit* oldTarget = ObjectAccessor::GetUnit(*me, _targetGuid))
            oldTarget->RemoveAurasDueToSpell(SPELL_LOCKED_ON, me->GetGUID());

        _targetGuid.Clear();
    }

    EventMap _events;
    ObjectGuid _targetGuid;
    bool _overcharged;
};

// 71788 - Crawler Mine, 72668 - Overcharged Crawler Mine
struct npc_siegecrafter_blackfuse_crawler_mine : public npc_siegecrafter_blackfuse_activated_weaponAI
{
    npc_siegecrafter_blackfuse_crawler_mine(Creature* creature) : npc_siegecrafter_blackfuse_activated_weaponAI(creature), _index(0),
        _exploded(false), _moving(false)
    {
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type == DATA_BF_CRAWLER_MINE_INDEX)
            _index = uint8(value);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != DATA_BF_CRAWLER_MINE_FIXATE || _exploded)
            return;

        _fixateGuid = guid;
        if (Unit* target = ObjectAccessor::GetUnit(*me, _fixateGuid))
        {
            DoCast(target, SPELL_CRAWLER_MINE_FIXATE, true);
            me->GetMotionMaster()->MoveFollow(target, 0.0f);
        }
    }

    void DoAction(int32 action) override
    {
        npc_siegecrafter_blackfuse_activated_weaponAI::DoAction(action);

        // Spawned by an Overcharged Crawler Mine
        if (action == ACTION_BF_CRAWLER_MINE_START)
        {
            ReleaseMine();
            _events.ScheduleEvent(EVENT_BF_CRAWLER_MINE_START, 1s);
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        // 144008 casts the fixate targetting (144009) on arrival
        if (type == EFFECT_MOTION_TYPE && id == EVENT_JUMP)
            StartMoving(false);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (!_exploded && IsOvercharged())
            SplitMine();

        me->DespawnOrUnsummon(2s);
    }

private:
    void DoActivateWeapon() override
    {
        _events.ScheduleEvent(EVENT_BF_CRAWLER_MINE_JUMP, _index == 0 ? 2s : Seconds(_index * 5));
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (_exploded)
            return;

        switch (eventId)
        {
            case EVENT_BF_CRAWLER_MINE_JUMP:
                ReleaseMine();
                DoCastSelf(SPELL_CRAWLER_MINE_JUMP, true);
                break;
            case EVENT_BF_CRAWLER_MINE_START:
                StartMoving(true);
                break;
            case EVENT_BF_CRAWLER_MINE_READY_TO_GO:
                me->RemoveAurasDueToSpell(SPELL_BREAK_IN_PERIOD);
                me->AddAura(SPELL_READY_TO_GO, me);
                ApplyMineImmunities(true);
                break;
            case EVENT_BF_CRAWLER_MINE_CHECK:
                CheckFixateTarget();
                _events.Repeat(500ms);
                break;
            default:
                break;
        }
    }

    void ReleaseMine()
    {
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetImmuneToPC(false);
        me->SetDisableGravity(false);
        me->SetSpeedRate(MOVE_RUN, 0.8571429f);
        me->SetSpeedRate(MOVE_WALK, 1.6f);
        ApplyMineImmunities(false);
    }

    void ApplyMineImmunities(bool apply)
    {
        for (Mechanics mechanic : { MECHANIC_SNARE, MECHANIC_STUN, MECHANIC_ROOT, MECHANIC_FREEZE })
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, mechanic, apply);
    }

    void StartMoving(bool withTargetting)
    {
        if (_moving)
            return;

        _moving = true;
        me->AddAura(SPELL_BREAK_IN_PERIOD, me);

        if (withTargetting)
            DoCastAOE(SPELL_CRAWLER_MINE_FIXATE_TARGETTING, true);

        _events.ScheduleEvent(EVENT_BF_CRAWLER_MINE_READY_TO_GO, 60s);
        _events.ScheduleEvent(EVENT_BF_CRAWLER_MINE_CHECK, 1s);
    }

    void CheckFixateTarget()
    {
        Unit* target = ObjectAccessor::GetUnit(*me, _fixateGuid);
        if (!target || !target->IsAlive())
        {
            // The fixated player died or left: pick another one
            _fixateGuid.Clear();
            DoCastAOE(SPELL_CRAWLER_MINE_FIXATE_TARGETTING, true);
            return;
        }

        if (me->GetDistance(target) <= 1.0f)
            Explode(target);
    }

    void Explode(Unit* target)
    {
        _exploded = true;
        _events.Reset();

        DoCastSelf(SPELL_DETONATE, true);
        me->GetMotionMaster()->Clear();
        me->StopMoving();
        target->RemoveAurasDueToSpell(SPELL_CRAWLER_MINE_FIXATE, me->GetGUID());

        if (IsOvercharged())
            SplitMine();

        me->DespawnOrUnsummon(2s);
    }

    // An Overcharged Crawler Mine leaves two normal mines; they are the boss' summons so they despawn with the encounter
    void SplitMine()
    {
        Creature* blackfuse = GetBlackfuse(me);
        if (!blackfuse)
            return;

        for (uint8 i = 0; i < 2; ++i)
            if (Creature* mine = blackfuse->SummonCreature(NPC_CRAWLER_MINE, me->GetPosition()))
                if (mine->IsAIEnabled())
                    mine->AI()->DoAction(ACTION_BF_CRAWLER_MINE_START);
    }

    ObjectGuid _fixateGuid;
    uint8 _index;
    bool _exploded;
    bool _moving;
};

// 71696 - Activated Electromagnet, 73387 - Overcharged Electromagnet
struct npc_siegecrafter_blackfuse_electromagnet : public npc_siegecrafter_blackfuse_activated_weaponAI
{
    npc_siegecrafter_blackfuse_electromagnet(Creature* creature) : npc_siegecrafter_blackfuse_activated_weaponAI(creature), _pulling(true) { }

private:
    void DoActivateWeapon() override
    {
        _events.ScheduleEvent(EVENT_BF_ELECTROMAGNET, 2s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_BF_ELECTROMAGNET:
                if (IsOvercharged())
                {
                    TalkBlackfuse(SAY_BLACKFUSE_OVERCHARGED_MAGNET);
                    DoCastSelf(SPELL_MAGNETIC_CRUSH_PULL);
                    _events.ScheduleEvent(EVENT_BF_ELECTROMAGNET_SWITCH, 5s);
                }
                else
                    DoCastSelf(SPELL_MAGNETIC_CRUSH);
                ApplyCrush();
                _events.ScheduleEvent(EVENT_BF_ELECTROMAGNET_REFRESH, 1s);
                break;
            case EVENT_BF_ELECTROMAGNET_SWITCH:
                // The two overcharged spells would trigger each other only after their own duration: alternate them here
                _pulling = !_pulling;
                DoCastSelf(_pulling ? SPELL_MAGNETIC_CRUSH_PULL : SPELL_MAGNETIC_CRUSH_PUSH);
                RemoveForces();
                ApplyCrush();
                _events.Repeat(5s);
                break;
            case EVENT_BF_ELECTROMAGNET_REFRESH:
                ApplyCrush();
                _events.Repeat(1s);
                break;
            default:
                break;
        }
    }

    // The crush areatriggers (1038 pull, 1286 push) are in no 7.3.5 dump: pull (or push) the players on the platform and
    // apply the Magnetic Crush damage. The boss removes both when the magnet despawns.
    void ApplyCrush()
    {
        ObjectGuid const id = me->GetGUID();
        float const magnitude = _pulling ? MAGNETIC_CRUSH_MAGNITUDE : -MAGNETIC_CRUSH_MAGNITUDE;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, MAGNETIC_CRUSH_RANGE);
        for (Player* player : players)
        {
            if (player->IsGameMaster() || IsOnConveyor(player))
            {
                player->RemoveMovementForce(id);
                player->RemoveAurasDueToSpell(SPELL_MAGNETIC_CRUSH_DMG, id);
                continue;
            }

            if (!player->HasAura(SPELL_MAGNETIC_CRUSH_DMG, id))
                me->AddAura(SPELL_MAGNETIC_CRUSH_DMG, player);

            player->ApplyMovementForce(id, me->GetPosition(), magnitude, MovementForceType::Gravity);
        }
    }

    void RemoveForces()
    {
        ObjectGuid const id = me->GetGUID();
        me->GetMap()->DoOnPlayers([id](Player* player)
        {
            player->RemoveMovementForce(id);
        });
    }

    bool _pulling;
};

// 71638 - Activated Missile Turret, 72831 - Overcharged Missile Turret
struct npc_siegecrafter_blackfuse_shockwave_missile_turret : public npc_siegecrafter_blackfuse_activated_weaponAI
{
    npc_siegecrafter_blackfuse_shockwave_missile_turret(Creature* creature) : npc_siegecrafter_blackfuse_activated_weaponAI(creature),
        _positionIndex(0), _missileCount(0)
    {
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        // Every Overcharged Shockwave Missile killed brings the next one, three in total
        if (summon->GetEntry() == NPC_OVERCHARGED_SHOCKWAVE_MISSILE && _missileCount < 3)
        {
            _positionIndex = (_positionIndex + 1) % SHOCKWAVE_MISSILE_POS_COUNT;
            LaunchMissile();
        }
    }

private:
    void DoActivateWeapon() override
    {
        _events.ScheduleEvent(EVENT_BF_SHOCKWAVE_MISSILE_TURRET, 2s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_BF_SHOCKWAVE_MISSILE_TURRET)
            return;

        if (IsOvercharged())
            TalkBlackfuse(SAY_BLACKFUSE_OVERCHARGED_MISSILE);

        _positionIndex = urand(0, SHOCKWAVE_MISSILE_POS_COUNT - 1);
        LaunchMissile();
    }

    void LaunchMissile()
    {
        me->CastSpell(ShockwaveMissilePos[_positionIndex], IsOvercharged() ? SPELL_SHOCKWAVE_MISSILE_MISSILE_2 : SPELL_SHOCKWAVE_MISSILE_MISSILE, true);
        ++_missileCount;
    }

    uint8 _positionIndex;
    uint8 _missileCount;
};

// 72052 - Shockwave Missile, 72832 - Overcharged Shockwave Missile
struct npc_siegecrafter_blackfuse_shockwave_missile : public ScriptedAI
{
    npc_siegecrafter_blackfuse_shockwave_missile(Creature* creature) : ScriptedAI(creature), _waveCount(0)
    {
        me->SetReactState(REACT_PASSIVE);
        if (!IsOverchargedEntry(me->GetEntry()))
        {
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetImmuneToPC(true);
        }
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(IsOverchargedEntry(me->GetEntry()) ? SPELL_SHOCKWAVE_MISSILE_VISUAL_2 : SPELL_SHOCKWAVE_MISSILE_VISUAL_1, true);
        me->SetFacingToPoint(ArenaCenterPos);
        _events.ScheduleEvent(EVENT_BF_SHOCKWAVE_MISSILE, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_BF_SHOCKWAVE_MISSILE)
                continue;

            // Six expanding rings; the overcharged missile keeps pulsing until it is killed
            static constexpr std::array<uint32, 6> Waves =
            {
                SPELL_SHOCKWAVE_MISSILE_DMG_10, SPELL_SHOCKWAVE_MISSILE_DMG_25, SPELL_SHOCKWAVE_MISSILE_DMG_45,
                SPELL_SHOCKWAVE_MISSILE_DMG_65, SPELL_SHOCKWAVE_MISSILE_DMG_85, SPELL_SHOCKWAVE_MISSILE_DMG_105
            };

            if (_waveCount >= Waves.size())
            {
                me->DespawnOrUnsummon(500ms);
                continue;
            }

            DoCastSelf(Waves[_waveCount]);
            ++_waveCount;

            if (IsOverchargedEntry(me->GetEntry()) && _waveCount >= Waves.size())
                _waveCount = 0;

            _events.Repeat(4s);
        }
    }

private:
    EventMap _events;
    uint8 _waveCount;
};

// 71910 - Laser Array Bunny
struct npc_siegecrafter_blackfuse_laser_array : public ScriptedAI
{
    npc_siegecrafter_blackfuse_laser_array(Creature* creature) : ScriptedAI(creature)
    {
        SetPassiveVisual(me, false);
        SetCombatMovement(false);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();

        me->AddAura(SPELL_CONVEYOR_DEATH_BEAM_DUMMY, me);
        if (HasAreaTriggerData(AT_CONVEYOR_DEATH_BEAM))
            DoCastSelf(SPELL_CONVEYOR_DEATH_BEAM_AT, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 72345 - Steam Vent Bunny (static spawns)
struct npc_siegecrafter_blackfuse_steam_vent : public ScriptedAI
{
    npc_siegecrafter_blackfuse_steam_vent(Creature* creature) : ScriptedAI(creature)
    {
        SetPassiveVisual(me, false);
        SetCombatMovement(false);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        me->AddAura(SPELL_STEAM_VENT, me);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 145154 - Electromagnetic Barrier
class spell_siegecrafter_blackfuse_electromagnetic_barrier : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ELECTROMAGNETIC_BARRIER_DUMMY });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_ELECTROMAGNETIC_BARRIER_DUMMY, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_ELECTROMAGNETIC_BARRIER_DUMMY);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_siegecrafter_blackfuse_electromagnetic_barrier::HandleApply, EFFECT_0,
            SPELL_AURA_DAMAGE_IMMUNITY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_siegecrafter_blackfuse_electromagnetic_barrier::HandleRemove, EFFECT_0,
            SPELL_AURA_DAMAGE_IMMUNITY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 143833 - Laser Turret Targetting
class spell_siegecrafter_blackfuse_laser_turret_targetting : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LASER_TURRET_TARGETTING_SUMMON });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target)
        {
            return !target->IsPlayer() || IsOnConveyor(target->ToUnit());
        });

        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_LASER_TURRET_TARGETTING_SUMMON, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siegecrafter_blackfuse_laser_turret_targetting::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_siegecrafter_blackfuse_laser_turret_targetting::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143829 - Laser Ground Effect Periodic
class spell_siegecrafter_blackfuse_laser_ground_effect : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUPERHEATED_DMG });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* laser = GetTarget();

        if (HasAreaTriggerData(AT_LASER_GROUND_EFFECT))
        {
            // Lay a new patch of the trail only where none is left yet
            for (AreaTrigger const* areaTrigger : laser->GetAreaTriggers(GetSpellInfo()->GetEffect(EFFECT_0).TriggerSpell))
                if (laser->GetExactDist2d(areaTrigger) < LASER_GROUND_EFFECT_RANGE)
                {
                    PreventDefaultAction();
                    break;
                }
            return;
        }

        // Without the trail's areatrigger (1046) burn the players the laser runs over
        PreventDefaultAction();

        std::list<Player*> players;
        laser->GetPlayerListInGrid(players, LASER_GROUND_EFFECT_RANGE);
        for (Player* player : players)
            if (!player->IsGameMaster() && !IsOnConveyor(player) && !player->HasAura(SPELL_SUPERHEATED_DMG))
                player->CastSpell(player, SPELL_SUPERHEATED_DMG, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(laser->GetGUID()));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_siegecrafter_blackfuse_laser_ground_effect::HandlePeriodic, EFFECT_0,
            SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 144008 - Crawler Mine Jump
class spell_siegecrafter_blackfuse_crawler_mine_jump : public SpellScript
{
    // The jump target is a creature picked by conditions no source has: land on the reference's spot on the platform
    void SetDest(SpellDestination& dest)
    {
        dest.Relocate(CrawlerMineJumpPos);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_siegecrafter_blackfuse_crawler_mine_jump::SetDest, EFFECT_0,
            TARGET_DEST_NEARBY_ENTRY);
    }
};

// 144009 - Crawler Mine Fixate Targetting
class spell_siegecrafter_blackfuse_crawler_mine_targetting : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target)
        {
            return !target->IsPlayer() || IsOnConveyor(target->ToUnit());
        });

        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* mine = GetCaster()->ToCreature())
            if (mine->IsAIEnabled())
                mine->AI()->SetGUID(GetHitUnit()->GetGUID(), DATA_BF_CRAWLER_MINE_FIXATE);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siegecrafter_blackfuse_crawler_mine_targetting::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_siegecrafter_blackfuse_crawler_mine_targetting::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143357 - Magnetic Pulse, 147458 - Magnetic Pulse (pull), 147380 - Magnetic Pulse (push)
class spell_siegecrafter_blackfuse_magnetic_pulse : public SpellScript
{
    bool IsPush() const { return GetSpellInfo()->Id == SPELL_MAGNETIC_PULSE_PUSH; }

    // Only the sawblades lying on the ground that this pulse has not moved yet
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        bool const push = IsPush();
        targets.remove_if([push](WorldObject const* target)
        {
            Creature const* creature = target->ToCreature();
            if (!creature || creature->GetEntry() != NPC_SAWBLADE || !creature->IsAIEnabled())
                return true;

            CreatureAI* ai = creature->AI();
            return !ai->GetData(DATA_BF_SAWBLADE_ON_GROUND) || ai->GetData(push ? DATA_BF_SAWBLADE_PUSHED : DATA_BF_SAWBLADE_PULLED);
        });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Creature* sawblade = GetHitCreature();
        if (!sawblade || !sawblade->IsAIEnabled())
            return;

        bool const push = IsPush();
        sawblade->GetMotionMaster()->Clear();
        sawblade->StopMoving();
        sawblade->AI()->SetData(push ? DATA_BF_SAWBLADE_PUSHED : DATA_BF_SAWBLADE_PULLED, 1);

        Position const& dest = push ? SawbladePushPos[urand(0, SAWBLADE_PUSH_POS_COUNT - 1)] : GetNearestPullPosition(GetCaster());
        sawblade->GetMotionMaster()->MoveCharge(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), SPEED_CHARGE, POINT_SAWBLADE_MAGNET);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siegecrafter_blackfuse_magnetic_pulse::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_siegecrafter_blackfuse_magnetic_pulse::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 144658, 144660, 144661, 144662, 144663, 144664 - Shockwave Missile: each wave only hits a 20 yard wide ring
class spell_siegecrafter_blackfuse_shockwave_missile_dmg : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        float const maxRadius = GetSpellInfo()->GetEffect(EFFECT_1).CalcRadius(caster);
        float const minRadius = maxRadius - 20.0f;

        targets.remove_if([caster, minRadius, maxRadius](WorldObject const* target)
        {
            float const dist = caster->GetExactDist(target);
            return dist >= maxRadius || dist <= minRadius;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siegecrafter_blackfuse_shockwave_missile_dmg::FilterTargets, EFFECT_1,
            TARGET_UNIT_DEST_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siegecrafter_blackfuse_shockwave_missile_dmg::FilterTargets, EFFECT_2,
            TARGET_UNIT_DEST_AREA_ENTRY);

        if (m_scriptSpellId == SPELL_SHOCKWAVE_MISSILE_DMG_10)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siegecrafter_blackfuse_shockwave_missile_dmg::FilterTargets, EFFECT_3,
                TARGET_UNIT_SRC_AREA_ENEMY);
        else
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siegecrafter_blackfuse_shockwave_missile_dmg::FilterTargets, EFFECT_3,
                TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 143291 - Launch Sawblade (targetting)
class spell_siegecrafter_blackfuse_launch_sawblade_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LAUNCH_SAWBLADE });
    }

    // One random player on the platform: the effect is an area-entry target without conditions
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target)
        {
            Player const* player = target->ToPlayer();
            return !player || player->IsGameMaster() || !player->IsAlive() || IsOnConveyor(player);
        });

        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_LAUNCH_SAWBLADE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siegecrafter_blackfuse_launch_sawblade_aoe::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_siegecrafter_blackfuse_launch_sawblade_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143265 - Launch Sawblade
class spell_siegecrafter_blackfuse_launch_sawblade : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LAUNCH_SAWBLADE_JUMP, SPELL_LAUNCH_SAWBLADE_AURA });
    }

    // The passenger sawblade cannot be used without the mech's vehicle data: throw a new one at the target
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        Creature* sawblade = caster->SummonCreature(NPC_SAWBLADE, caster->GetPosition());
        if (!sawblade)
            return;

        if (HasAreaTriggerData(AT_LAUNCH_SAWBLADE))
            sawblade->AddAura(SPELL_LAUNCH_SAWBLADE_AURA, sawblade);

        Position dest = target->GetPosition();
        dest.m_positionZ += 0.4f;
        sawblade->CastSpell(dest, SPELL_LAUNCH_SAWBLADE_JUMP, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_siegecrafter_blackfuse_launch_sawblade::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 144208 - Death From Above
class spell_siegecrafter_blackfuse_death_from_above : public SpellScript
{
    // The Shredder lands where it took off and deals 144210 itself (npc AI): skip the triggered missile, it has no destination
    void PreventMissile(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_siegecrafter_blackfuse_death_from_above::PreventMissile, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 1046 - Laser Ground Effect (143830)
struct at_siegecrafter_blackfuse_laser_ground_effect : AreaTriggerAI
{
    at_siegecrafter_blackfuse_laser_ground_effect(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        at->SetDuration(50000);
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !unit->IsPlayer() || IsOnConveyor(unit))
            return;

        if (!unit->HasAura(SPELL_SUPERHEATED_AURA, caster->GetGUID()))
            caster->AddAura(SPELL_SUPERHEATED_AURA, unit);
    }

    // Superheated has no duration of its own: it must end when the player leaves the trail
    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_SUPERHEATED_AURA, at->GetCasterGuid());
    }
};

// 1059 - Conveyor Death Beam (144282)
struct at_siegecrafter_blackfuse_conveyor_death_beam : AreaTriggerAI
{
    at_siegecrafter_blackfuse_conveyor_death_beam(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !unit->IsPlayer() || !unit->IsHostileTo(caster))
            return;

        unit->CastSpell(unit, SPELL_MATTER_PURIFICATION_BEAM, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(caster->GetGUID()));
    }
};

namespace
{
    bool CanTriggerPipeTransfer(Player* player)
    {
        // Not while still flying up out of a previous pipe
        if (player->GetMotionMaster()->GetCurrentMovementGeneratorType() == EFFECT_MOTION_TYPE)
        {
            float x, y, z;
            if (player->GetMotionMaster()->GetDestination(x, y, z) && player->GetPositionZ() < z)
                return false;
        }

        return !player->HasAura(SPELL_PIPE_TRANSFER_TO_EXIT) && !player->HasAura(SPELL_PIPE_TRANSFER_TO_ENTRANCE) &&
            !player->HasAura(SPELL_PIPE_TRANSFER_EJECTION);
    }

    void UsePipe(Player* player, uint32 scenePackageId, uint32 spellId)
    {
        if (!CanTriggerPipeTransfer(player) || !HasPipeDestination(spellId))
            return;

        player->GetSceneMgr().PlaySceneByPackageId(scenePackageId, SceneFlag::None);
        player->CastSpell(player, spellId, true);
    }

    bool IsBlackfuseInProgress(Player const* player)
    {
        InstanceScript* instance = player->GetInstanceScript();
        return instance && instance->GetBossState(DATA_SIEGECRAFTER_BLACKFUSE) == IN_PROGRESS;
    }
}

// 9250, 9251, 9252 - pipes into the Siegeworks
class at_siegecrafter_blackfuse_pipe_entrance : public AreaTriggerScript
{
public:
    at_siegecrafter_blackfuse_pipe_entrance() : AreaTriggerScript("at_siegecrafter_blackfuse_pipe_entrance") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        UsePipe(player, SCENE_PACKAGE_PIPE_ENTRANCE, SPELL_PIPE_TRANSFER_TO_ENTRANCE);
        return true;
    }
};

// 9253, 9254, 9255, 9256, 9257, 9371 - pipes out of the Siegeworks, closed during the encounter
class at_siegecrafter_blackfuse_pipe_exit : public AreaTriggerScript
{
public:
    at_siegecrafter_blackfuse_pipe_exit() : AreaTriggerScript("at_siegecrafter_blackfuse_pipe_exit") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (IsBlackfuseInProgress(player))
            UsePipe(player, SCENE_PACKAGE_PIPE_REJECTION, SPELL_PIPE_TRANSFER_JUMP);
        else
            UsePipe(player, SCENE_PACKAGE_PIPE_EXIT, SPELL_PIPE_TRANSFER_TO_EXIT);
        return true;
    }
};

// 9189, 9190, 9236, 9240, 9241 - pipes onto the conveyor, open during the encounter and once per Pattern Recognition
class at_siegecrafter_blackfuse_pipe_transition : public AreaTriggerScript
{
public:
    at_siegecrafter_blackfuse_pipe_transition() : AreaTriggerScript("at_siegecrafter_blackfuse_pipe_transition") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (IsBlackfuseInProgress(player) && !player->HasAura(SPELL_PATTERN_RECOGNITION))
            UsePipe(player, SCENE_PACKAGE_PIPE_TRANSITION, SPELL_PIPE_TRANSFER_TRANSITION);
        else
            UsePipe(player, SCENE_PACKAGE_PIPE_REJECTION, SPELL_PIPE_TRANSFER_JUMP);
        return true;
    }
};

// 9194, 9216, 9238, 9239 - pipes off the conveyor
class at_siegecrafter_blackfuse_pipe_ejection : public AreaTriggerScript
{
public:
    at_siegecrafter_blackfuse_pipe_ejection() : AreaTriggerScript("at_siegecrafter_blackfuse_pipe_ejection") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        UsePipe(player, SCENE_PACKAGE_PIPE_EJECTION, SPELL_PIPE_TRANSFER_EJECTION);
        return true;
    }
};

// 9264 - the platform
class at_siegecrafter_blackfuse_platform : public AreaTriggerScript
{
public:
    at_siegecrafter_blackfuse_platform() : AreaTriggerScript("at_siegecrafter_blackfuse_platform") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (!player->HasAura(SPELL_ON_PLATFORM))
            player->AddAura(SPELL_ON_PLATFORM, player);
        return true;
    }

    bool OnExit(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        player->RemoveAurasDueToSpell(SPELL_ON_PLATFORM);
        return true;
    }
};

// 9179 - the first conveyor
class at_siegecrafter_blackfuse_conveyor : public AreaTriggerScript
{
public:
    at_siegecrafter_blackfuse_conveyor() : AreaTriggerScript("at_siegecrafter_blackfuse_conveyor") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (Aura* aura = player->GetAura(SPELL_ON_CONVEYOR))
            aura->SetDuration(aura->GetMaxDuration());
        else
            player->AddAura(SPELL_ON_CONVEYOR, player);
        return true;
    }

    // A jump leaves the box for a moment: keep the aura 4 seconds, landing on the belt refreshes it
    bool OnExit(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        if (Aura* aura = player->GetAura(SPELL_ON_CONVEYOR))
        {
            aura->SetMaxDuration(4000);
            aura->SetDuration(4000);
        }
        return true;
    }
};

void AddSC_boss_siegecrafter_blackfuse()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_siegecrafter_blackfuse);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_goblin);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_sawblade);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_automated_shredder);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_conveyor_carrier);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_deactivated_weapon);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_activated_weapon_base);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_laser_turret);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_laser_target);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_crawler_mine);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_electromagnet);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_shockwave_missile_turret);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_shockwave_missile);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_laser_array);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siegecrafter_blackfuse_steam_vent);

    RegisterSpellScript(spell_siegecrafter_blackfuse_electromagnetic_barrier);
    RegisterSpellScript(spell_siegecrafter_blackfuse_laser_turret_targetting);
    RegisterSpellScript(spell_siegecrafter_blackfuse_laser_ground_effect);
    RegisterSpellScript(spell_siegecrafter_blackfuse_crawler_mine_jump);
    RegisterSpellScript(spell_siegecrafter_blackfuse_crawler_mine_targetting);
    RegisterSpellScript(spell_siegecrafter_blackfuse_magnetic_pulse);
    RegisterSpellScript(spell_siegecrafter_blackfuse_shockwave_missile_dmg);
    RegisterSpellScript(spell_siegecrafter_blackfuse_launch_sawblade_aoe);
    RegisterSpellScript(spell_siegecrafter_blackfuse_launch_sawblade);
    RegisterSpellScript(spell_siegecrafter_blackfuse_death_from_above);

    RegisterAreaTriggerAI(at_siegecrafter_blackfuse_laser_ground_effect);
    RegisterAreaTriggerAI(at_siegecrafter_blackfuse_conveyor_death_beam);

    new at_siegecrafter_blackfuse_pipe_entrance();
    new at_siegecrafter_blackfuse_pipe_exit();
    new at_siegecrafter_blackfuse_pipe_transition();
    new at_siegecrafter_blackfuse_pipe_ejection();
    new at_siegecrafter_blackfuse_platform();
    new at_siegecrafter_blackfuse_conveyor();
}
