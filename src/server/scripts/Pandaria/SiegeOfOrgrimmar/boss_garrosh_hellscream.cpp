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
#include "Containers.h"
#include "DB2Stores.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Random.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

#include <array>
#include <set>

enum GarroshTexts
{
    SAY_GARROSH_DEATH               = 1,
    SAY_GARROSH_DEATH_MYTHIC        = 2,
    SAY_GARROSH_YSHAARJ             = 7,
    SAY_GARROSH_PHASE_3             = 8,
    SAY_GARROSH_PHASE_4_1           = 9,
    SAY_GARROSH_PHASE_4_2           = 10,
    SAY_GARROSH_INTRO_1             = 11,
    SAY_GARROSH_INTRO_2             = 12,
    SAY_GARROSH_INTRO_3             = 13,
    SAY_GARROSH_INTRO_4             = 14,
    SAY_GARROSH_INTRO_5             = 15,
    SAY_GARROSH_AGGRO               = 16,
    SAY_GARROSH_KILL                = 17,
    SAY_GARROSH_IRON_STAR           = 19,
    SAY_GARROSH_WARBRINGERS         = 21,
    SAY_GARROSH_FARSEER             = 22
};

enum GarroshThrallTexts
{
    SAY_THRALL_INTRO_1              = 0,
    SAY_THRALL_INTRO_2              = 1,
    SAY_THRALL_INTRO_3              = 2
};

enum GarroshSpells
{
    // Thrall, intro
    SPELL_CALL_OF_THE_ELEMENTS                  = 147815,
    SPELL_EXHAUSTED                             = 147861,
    SPELL_ATTACK_GARROSH                        = 147892,

    // Garrosh, intro
    SPELL_DEFEND_AGAINST_THRALL                 = 147899,
    SPELL_ATTACK_THRALL                         = 147831,

    // Finale, cast by each player on himself
    SPELL_GARROSH_FINALE_HORDE_MOVIE            = 149978,
    SPELL_GARROSH_FINALE_ALLIANCE_MOVIE         = 149979,

    // Garrosh, general
    SPELL_ZERO_ENERGY                           = 72242,
    SPELL_BERSERK                               = 26662,

    // Stage One: The True Horde
    SPELL_HELLSCREAMS_WARSONG                   = 144821,
    SPELL_DESECRATE_AOE                         = 144745,
    SPELL_DESECRATE_MISSILE                     = 144748,
    SPELL_DESECRATED_WEAPON_VISUAL              = 144760, // areatrigger 1091
    SPELL_DESECRATED_WEAPON_2                   = 145880,
    SPELL_DESECRATED_DMG                        = 144762,

    // Transitions
    SPELL_THROW_AXE_AT_HEART                    = 145235,
    SPELL_TRANSITION_VISUAL_AURA                = 146756,
    SPELL_TRANSITION_VISUAL                     = 144852, // cast by the Heart of Y'Shaarj, triggers 144842
    SPELL_PHASE_TWO_TRANSFORM                   = 144842,
    SPELL_TRANSITION_VISUAL_AURA_2              = 146845,
    SPELL_TRANSITION_VISUAL_2                   = 145222, // cast by the Heart of Y'Shaarj, triggers 145246
    SPELL_PHASE_THREE_TRANSFORM                 = 145246,
    SPELL_PHASE_THREE_TRANSFORM_2               = 145598, // applies all empowered weapon buffs

    // Intermission: Realm of Y'Shaarj
    SPELL_ENTER_THE_REALM_OF_YSHAARJ            = 144867,
    SPELL_TELEPORT_RED_CRANE_AOE                = 144880,
    SPELL_TELEPORT_RED_CRANE                    = 144881,
    SPELL_TELEPORT_JADE_SERPENT_AOE             = 144883,
    SPELL_TELEPORT_JADE_SERPENT                 = 144884,
    SPELL_TELEPORT_TERRACE_AOE                  = 144885,
    SPELL_TELEPORT_TERRACE                      = 144886,
    SPELL_REALM_OF_YSHAARJ                      = 144954,
    SPELL_REALM_OF_YSHAARJ_SELF                 = 144958,
    SPELL_REALM_OF_YSHAARJ_REMOVE               = 145647,
    SPELL_YSHAARJ_PROTECTION                    = 144945,
    SPELL_ABSORB_ENERGY                         = 144946,
    SPELL_GARROSH_ENERGY                        = 145801,
    SPELL_ANNIHILATION                          = 144969,

    // Stage Two: Power of Y'Shaarj
    SPELL_WHIRLING_CORRUPTION                   = 144985,
    SPELL_WHIRLING_CORRUPTION_ADDITIONAL_MISSILE = 144994,
    SPELL_EMPOWERED_WHIRLING_CORRUPTION_AURA    = 145833,
    SPELL_EMPOWERED_WHIRLING_CORRUPTION         = 145037,
    SPELL_EMPOWERED_WHIRLING_CORRUPTION_MISSILE = 145023,
    SPELL_TOUCH_OF_YSHAARJ_AOE                  = 145065,
    SPELL_TOUCH_OF_YSHAARJ_SINGLE               = 145071,
    SPELL_EMPOWERED_TOUCH_OF_YSHAARJ_AURA       = 145832,
    SPELL_EMPOWERED_TOUCH_OF_YSHAARJ_AOE        = 145171,
    SPELL_EMPOWERED_TOUCH_OF_YSHAARJ_SINGLE     = 145175,
    SPELL_EMPOWERED_DESECRATE_AURA              = 145829,
    SPELL_DESECRATED_DMG_2                      = 144817,
    SPELL_POWER_OF_THE_OLD_GOD                  = 144819,
    SPELL_EMPOWERED_DESECRATE_MISSILE           = 144749,
    SPELL_EMPOWERED_DESECRATED_WEAPON_VISUAL    = 144818, // areatrigger 1093
    SPELL_GRIPPING_DESPAIR                      = 145183,
    SPELL_EMPOWERED_GRIPPING_DESPAIR_AURA       = 145831,
    SPELL_EMPOWERED_GRIPPING_DESPAIR            = 145195,
    SPELL_EXPLOSIVE_DESPAIR_DEBUFF              = 145213,
    SPELL_EXPLOSIVE_DESPAIR_DMG                 = 145199,
    SPELL_WEAK_MINDED                           = 148440,

    // Heroic and mythic: Stage Four
    SPELL_PHASE_THREE_DE_TRANSFORM_PERIODIC     = 147608,
    SPELL_PHASE_FOUR_TRANSFORM                  = 146987,
    SPELL_ENTER_REALM_OF_GARROSH                = 146984,
    SPELL_CALL_GUNSHIP                          = 147187,
    SPELL_CALL_BOMBARDMENT                      = 147120,
    SPELL_BOMBARDMENT_MISSILE                   = 147133,
    SPELL_NAPALM                                = 147136,
    SPELL_FIRE_IRON_STAR                        = 147053,
    SPELL_FIRE_UNSTABLE_IRON_STAR_MISSILE       = 147047,
    SPELL_FIXATE                                = 147665,
    SPELL_UNSTABLE_IRON_STAR_AURA               = 147148, // areatriggers 1278 and 1300
    SPELL_UNSTABLE_IRON_STAR_DMG                = 147173,
    SPELL_UNSTABLE_IRON_STAR_STUN               = 147177,
    SPELL_MALICE                                = 147209,
    SPELL_MALICIOUS_BLAST                       = 147235,
    SPELL_MALICIOUS_ENERGY                      = 147236,
    SPELL_MANIFEST_RAGE                         = 147011,
    SPELL_MANIFESTATION_OF_RAGE_MISSILE         = 147035,

    // Kor'kron Warbringer
    SPELL_HAMSTRING                             = 144582,
    SPELL_BLOOD_FRENZY                          = 147300,

    // Farseer Wolf Rider
    SPELL_ANCESTRAL_CHAIN_HEAL                  = 144583,
    SPELL_CHAIN_LIGHTNING                       = 144584,
    SPELL_ANCESTRAL_FURY                        = 144585,

    // Siege Engineer
    SPELL_POWER_IRON_STAR                       = 144616,

    // Kor'kron Iron Star
    SPELL_IRON_STAR_IMPACT                      = 144645, // areatrigger 1089
    SPELL_IRON_STAR_IMPACT_2                    = 149468, // areatrigger 1369
    SPELL_IRON_STAR_IMPACT_PLAYER               = 144650,
    SPELL_IRON_STAR_IMPACT_CREATURE             = 144653,
    SPELL_EXPLODING_IRON_STAR                   = 144798,

    // Embodied Despair
    SPELL_CONSUMED_HOPE                         = 149032,
    SPELL_HOPE_MISSILE                          = 149002,
    SPELL_HOPE_AURA                             = 149004,
    SPELL_ULTIMATE_DESPAIR                      = 147341,
    SPELL_EMBODIED_DESPAIR                      = 145276,

    // Embodied Doubt
    SPELL_CONSUMED_FAITH                        = 149033,
    SPELL_FAITH_AURA                            = 148994,
    SPELL_EMBODIED_DOUBT_MYTHIC                 = 149347,
    SPELL_EMBODIED_DOUBT                        = 145275,

    // Embodied Fear
    SPELL_REDUCE_CRITICAL_STRIKE_CHANCE         = 64481,
    SPELL_CONSUMED_COURAGE                      = 149011,
    SPELL_COURAGE_AURA                          = 148983,
    SPELL_CRUSHING_FEAR_PERIODIC                = 147327,
    SPELL_CRUSHING_FEAR_MISSILE                 = 147326,

    // Minion of Y'Shaarj
    SPELL_EMPOWERED                             = 145050,
    SPELL_EMPOWERING_CORRUPTION                 = 145043  // the proc of 145050
};

enum GarroshCreatures
{
    NPC_THRALL_INTRO                = 73483,
    NPC_HEART_OF_YSHAARJ            = 72215, // at the center of the room
    NPC_HEART_OF_YSHAARJ_REALM      = 72228, // at the Red Crane, the Jade Serpent and the Terrace
    NPC_KORKRON_WARBRINGER          = 71979,
    NPC_FARSEER_WOLF_RIDER          = 71983,
    NPC_DESECRATED_WEAPON           = 72154,
    NPC_SIEGE_ENGINEER              = 71984,
    NPC_KORKRON_IRON_STAR           = 71985,
    NPC_EMBODIED_DESPAIR            = 72238,
    NPC_EMBODIED_DOUBT              = 72236,
    NPC_EMBODIED_FEAR               = 72237,
    NPC_MINION_OF_YSHAARJ           = 72272,
    NPC_EMPOWERED_DESECRATED_WEAPON = 72198,
    NPC_CLUMP                       = 73278,
    NPC_UNSTABLE_IRON_STAR          = 73059,
    NPC_MANIFESTATION_OF_RAGE       = 73253,
    NPC_GUNSHIP_MAIN_CANNON         = 73258,

    // Finale
    NPC_THRALL_FINALE               = 73591,
    NPC_TARAN_ZHU                   = 73593,
    NPC_LOREWALKER_CHO_FINALE       = 73318,
    NPC_KING_VARIAN_WRYNN           = 73592,
    NPC_LADY_JAINA_PROUDMOORE       = 73598,
    NPC_ANDUIN_WRYNN                = 73607,
    NPC_TYRANDE_WHISPERWIND         = 74216,
    NPC_MOIRA_THAURISSAN            = 70279,
    NPC_HIGH_TINKER_MEKKATORQUE     = 74217,
    NPC_IRONFORGE_GUARD             = 74218,
    NPC_DARNASSUS_SENTINEL          = 74219,
    NPC_STORMWIND_ROYAL_GUARD       = 73600,
    NPC_LADY_SYLVANAS_WINDRUNNER    = 73606,
    NPC_LORTHEMAR_THERON            = 73605,
    NPC_VOLJIN                      = 73597,
    NPC_TRADE_PRINCE_GALLYWIX       = 73604,
    NPC_BAINE_BLOODHOOF             = 73603,
    NPC_ORGRIMMAR_GRUNT             = 73602
};

enum GarroshEvents
{
    // Garrosh, combat abilities
    EVENT_BERSERK                   = 1,
    EVENT_HELLSCREAMS_WARSONG,
    EVENT_DESECRATE,
    EVENT_KORKRON_WARBRINGERS,
    EVENT_FARSEER_WOLF_RIDER,
    EVENT_SIEGE_ENGINEER,
    EVENT_REALM_OF_YSHAARJ,
    EVENT_ANNIHILATION,
    EVENT_WHIRLING_CORRUPTION,
    EVENT_TOUCH_OF_YSHAARJ,
    EVENT_BOMBARDMENT,
    EVENT_MALICE,

    // Garrosh, phase changes (run while he is passive)
    EVENT_SECOND_PHASE_PREPARE,
    EVENT_SECOND_PHASE_START,
    EVENT_THIRD_PHASE_PREPARE,
    EVENT_THIRD_PHASE_START,
    EVENT_FOURTH_PHASE_PREPARE,
    EVENT_REALM_OF_GARROSH_PREPARE,
    EVENT_REALM_OF_GARROSH_TELEPORT,
    EVENT_FOURTH_PHASE_START,
    EVENT_REALM_OF_YSHAARJ_TELEPORT,
    EVENT_REALM_OF_YSHAARJ_SPAWN,
    EVENT_REALM_OF_YSHAARJ_ACTIVATE,
    EVENT_REALM_OF_YSHAARJ_TELEPORT_OUT,
    EVENT_REALM_OF_YSHAARJ_TELEPORT_OUT_END,

    // Thrall, intro
    EVENT_INTRO_MOVE_TO_BALCONY,
    EVENT_INTRO_JUMP_INTO_ROOM,
    EVENT_INTRO_GARROSH_1,
    EVENT_INTRO_GARROSH_2,
    EVENT_INTRO_GARROSH_3,
    EVENT_INTRO_THRALL_2,
    EVENT_INTRO_CALL_OF_THE_ELEMENTS,
    EVENT_INTRO_GARROSH_4,
    EVENT_INTRO_THRALL_3,
    EVENT_INTRO_GARROSH_5,
    EVENT_INTRO_MOVE_TO_FIGHT,
    EVENT_INTRO_FIGHT,
    EVENT_INTRO_HIT_BY_GARROSH,
    EVENT_INTRO_EXHAUSTED,

    // Orcs
    EVENT_HAMSTRING,
    EVENT_RESUME_FIGHT,
    EVENT_ANCESTRAL_CHAIN_HEAL,
    EVENT_CHAIN_LIGHTNING,

    // Embodied adds
    EVENT_EMBODIED_SPELL,
    EVENT_EMBODIED_DOUBT_MYTHIC
};

enum GarroshActions
{
    ACTION_GARROSH_FIGHT            = 1, // Thrall's intro is over, Garrosh can be attacked
    ACTION_POWER_IRON_STAR,
    ACTION_PAUSE_FIGHT,
    ACTION_RESUME_FIGHT,
    ACTION_CLUMP_CHECK
};

enum GarroshData
{
    DATA_IRON_STAR_WARBRINGERS      = 1  // the most Kor'kron Warbringers hit by one Iron Star
};

enum GarroshPhases : uint8
{
    PHASE_1 = 0,            // Stage One: The True Horde
    PHASE_1_INTERMISSION,   // transition to stage two
    PHASE_2,                // Stage Two: Power of Y'Shaarj
    PHASE_2_YSHAARJ,        // Intermission: Realm of Y'Shaarj
    PHASE_2_INTERMISSION,   // transition to stage three
    PHASE_3,                // Stage Three: MY WORLD
    PHASE_3_INTERMISSION,   // transition to stage four (heroic and mythic)
    PHASE_4                 // Stage Four: Stormwind (heroic and mythic)
};

enum GarroshPoints
{
    POINT_ORC                       = 1,
    POINT_ORC_CENTER,
    POINT_ENGINEER,
    POINT_IRON_STAR
};

enum GarroshIntermissions : int8
{
    INTERMISSION_NONE               = -1,
    INTERMISSION_RED_CRANE          = 0,
    INTERMISSION_JADE_SERPENT       = 1,
    INTERMISSION_TERRACE            = 2,
    INTERMISSION_COUNT              = 3
};

enum GarroshMisc
{
    // "Strike!" (achievement 8537): criteria 35060 needs this world state at 1 when Garrosh dies
    WORLD_STATE_STRIKE_ELIGIBLE     = 8473,
    STRIKE_WARBRINGERS_NEEDED       = 18,

    // Map::Is25ManRaid() is never true on the 7.3.5 raid difficulties, so the 10-player values apply.
    CLUMP_CHECK_TARGETS_10          = 4,
    CLUMP_CHECK_TARGETS_25          = 7,
    MALICE_TARGETS_10               = 2,
    MALICE_TARGETS_25               = 5,

    GARROSH_MAX_ENERGY              = 100,
    TOUCH_OF_YSHAARJ_MIN_HEALTH     = 10000
};

namespace
{
Position const CenterOfRoomPos          = { 1073.27f, -5639.64f, -317.37f, 3.01f };
Position const GarroshFightPos          = { 1028.82f, -5634.50f, -317.67f, 6.16f };
Position const ThrallFightPos           = { 1034.93f, -5635.62f, -317.67f, 3.03f };
Position const ThrallKnockBackPos       = { 1098.70f, -5646.42f, -317.67f, 2.94f };
Position const ThrallBalconyPos         = { 1125.45f, -5644.99f, -291.32f, 3.04f };
Position const HeartOfYshaarjPos        = { 1073.01f, -5639.33f, -266.15f, 0.0f };

Position const HeartOfYshaarjRealmPos[INTERMISSION_COUNT] =
{
    { 1056.184f, -5818.878f, -357.39f,   6.024623f }, // Red Crane
    { 1104.589f, -5328.837f, -339.1655f, 5.295208f }, // Jade Serpent
    {  800.019f, -5602.043f, -383.0974f, 5.295208f }  // Terrace
};

Position const GarroshRealmPos[INTERMISSION_COUNT] =
{
    { 1056.40f, -5831.44f, -368.66f, 1.43f }, // Red Crane
    { 1104.03f, -5343.33f, -349.77f, 1.45f }, // Jade Serpent
    {  813.93f, -5603.03f, -397.69f, 2.92f }  // Terrace
};

// Heroic and mythic: Stormwind
Position const GarroshStormwindPos      = { -8497.64f, 1086.49f, 17.95f, 1.52f };
Position const PlayerStormwindPos       = { -8490.92f, 1143.54f, 18.05f, 4.66f };

uint32 constexpr KORKRON_WARBRINGERS_COUNT = 6;
Position const KorkronWarbringerSpawnPos[KORKRON_WARBRINGERS_COUNT] =
{
    { 997.1441f, -5554.838f, -309.3391f, 5.471175f },
    { 997.2309f, -5561.731f, -309.8141f, 6.111355f },
    { 997.7778f, -5567.394f, -310.4835f, 0.5425754f },
    { 983.4496f, -5692.309f, -309.7805f, 6.035443f },
    { 982.0851f, -5699.490f, -309.4232f, 6.231002f },
    { 980.5538f, -5706.045f, -308.9297f, 5.76421f }
};

Position const KorkronWarbringerEntryPos[KORKRON_WARBRINGERS_COUNT] =
{
    { 1042.230713f, -5557.982422f, -317.687988f, 6.132235f },
    { 1040.899292f, -5566.559570f, -317.687988f, 6.129180f },
    { 1039.511475f, -5575.500000f, -317.687988f, 6.129180f },
    { 1026.006104f, -5696.662109f, -317.688568f, 6.217761f },
    { 1025.486694f, -5704.590332f, -317.688568f, 6.217761f },
    { 1024.931763f, -5713.059570f, -317.688568f, 6.217761f }
};

Position const FarseerWolfRiderSpawnPos[2] =
{
    { 992.38620f, -5560.95700f, -307.51330f, 0.0f },
    { 976.20450f, -5698.73200f, -306.50940f, 0.0f }
};

Position const SiegeEngineerPos[2][2] =
{
    { { 1085.70400f, -5515.16800f, -304.40250f, 0.0f }, { 1083.83300f, -5537.22100f, -304.43910f, 0.0f } }, // start, end
    { { 1059.86700f, -5764.31400f, -301.94540f, 0.0f }, { 1062.20000f, -5742.86800f, -304.46870f, 0.0f } }
};

uint32 constexpr KORKRON_IRON_STARS_COUNT = 2;
Position const KorkronIronStarSpawnPos[KORKRON_IRON_STARS_COUNT] =
{
    { 1087.052f, -5758.288f, -317.5687f, 1.459921f },
    { 1059.924f, -5520.203f, -317.5687f, 4.647993f }
};

Position const KorkronIronStarEndPos[KORKRON_IRON_STARS_COUNT] =
{
    { 1037.21f, -5726.54f, -317.46f, 4.62f },
    { 1108.39f, -5552.89f, -317.46f, 1.56f }
};

// Area hit by a rolling Kor'kron Iron Star, relative to the star and rotated by its orientation
std::array<std::pair<float, float>, 4> const IronStarVertices =
{ {
    {  29.0f, -17.0f },
    { -54.0f, -17.0f },
    { -54.0f,  17.0f },
    {  29.0f,  17.0f }
} };

float constexpr IRON_STAR_DAMAGE_RANGE = 70.0f;

Position const EmbodiedDoubtPos[] =
{
    // Entrance - left pack
    { 1075.60f, -5435.83f, -355.10f, 5.904884f },
    { 1072.99f, -5432.08f, -355.10f, 6.175061f },
    { 1077.09f, -5430.16f, -355.10f, 5.581300f },
    // Entrance - right pack
    { 1112.34f, -5433.23f, -355.10f, 3.666526f },
    { 1116.57f, -5435.78f, -355.10f, 3.350792f },
    { 1112.84f, -5439.66f, -355.10f, 3.350792f },
    // Middle pack
    { 1093.15f, -5406.77f, -349.80f, 4.616044f },
    { 1098.19f, -5402.27f, -349.80f, 4.601921f },
    { 1101.53f, -5407.40f, -349.80f, 4.596415f },
    // Final room - left pack
    { 1080.00f, -5362.76f, -350.50f, 0.129081f },
    { 1075.04f, -5357.84f, -350.50f, 6.196280f },
    { 1080.82f, -5353.70f, -350.50f, 6.121659f },
    // Final room - right pack
    { 1125.23f, -5358.33f, -350.30f, 3.360995f },
    { 1129.58f, -5363.71f, -350.50f, 3.035054f },
    { 1123.94f, -5368.10f, -350.50f, 2.980077f }
};

Position const EmbodiedDespairPos[] =
{
    { 1067.46f, -5877.48f, -360.27f, 1.79192f },
    { 1036.38f, -5874.01f, -360.35f, 1.18423f }
};

Position const EmbodiedFearPos[] =
{
    // Entrance - left pack of 4
    { 1058.67f, -5643.02f, -423.70f, 0.542238f },
    { 1056.69f, -5649.16f, -423.70f, 0.531266f },
    { 1052.79f, -5641.00f, -423.70f, 0.301930f },
    { 1050.75f, -5646.90f, -423.70f, 0.400896f },
    // Entrance - right pack of 4
    { 1056.36f, -5615.39f, -423.70f, 5.736331f },
    { 1063.05f, -5614.16f, -423.70f, 5.776928f },
    { 1053.63f, -5608.94f, -423.70f, 5.776928f },
    { 1061.39f, -5607.75f, -423.70f, 5.714340f },
    // Entrance - middle pack of 3
    { 1041.51f, -5628.75f, -423.70f, 6.183964f },
    { 1042.53f, -5624.01f, -423.70f, 6.162547f },
    { 1037.80f, -5625.97f, -424.90f, 6.203388f },
    // Hall - middle pack of 3
    { 1023.78f, -5627.09f, -423.90f, 6.131130f },
    { 1024.42f, -5622.90f, -423.90f, 6.131130f },
    { 1019.52f, -5624.53f, -423.90f, 6.131130f },
    // Middle platform - pack of 4
    {  951.53f, -5620.36f, -416.40f, 6.233232f },
    {  952.19f, -5614.01f, -416.40f, 0.019162f },
    {  942.55f, -5619.50f, -416.40f, 0.025445f },
    {  943.01f, -5613.14f, -416.40f, 6.211241f },
    // Final hall - left pack of 3
    {  875.61f, -5619.27f, -398.10f, 1.491785f },
    {  870.37f, -5623.31f, -398.00f, 1.582891f },
    {  867.07f, -5618.60f, -398.10f, 1.491785f },
    // Final hall - right pack of 3
    {  877.17f, -5598.14f, -398.10f, 4.693069f },
    {  873.56f, -5594.62f, -398.00f, 4.693069f },
    {  868.70f, -5598.00f, -398.10f, 4.652226f }
};

struct GarroshFinaleNpc
{
    uint32 Entry;
    Position Pos;
};

// Thrall, the Pandaren and the faction leaders that enter the room after Garrosh's death
GarroshFinaleNpc const GarroshFinaleNpcs[] =
{
    { NPC_THRALL_FINALE,            { 1110.557f, -5709.077f, -317.6185f, 2.382352f } },
    { NPC_TARAN_ZHU,                { 1120.260f, -5647.049f, -290.4517f, 2.831381f } },
    { NPC_LOREWALKER_CHO_FINALE,    { 1120.625f, -5641.347f, -290.4517f, 3.023815f } },

    { NPC_KING_VARIAN_WRYNN,        { 1126.637f, -5576.927f, -317.6219f, 3.639089f } },
    { NPC_LADY_JAINA_PROUDMOORE,    { 1129.066f, -5571.287f, -317.6252f, 3.562440f } },
    { NPC_ANDUIN_WRYNN,             { 1131.083f, -5580.971f, -317.6332f, 3.519089f } },
    { NPC_TYRANDE_WHISPERWIND,      { 1132.441f, -5583.607f, -317.6338f, 2.819433f } },
    { NPC_MOIRA_THAURISSAN,         { 1128.094f, -5568.636f, -317.6224f, 3.513577f } },
    { NPC_HIGH_TINKER_MEKKATORQUE,  { 1132.447f, -5586.413f, -317.6154f, 3.674960f } },
    { NPC_IRONFORGE_GUARD,          { 1128.246f, -5564.490f, -317.4998f, 3.450823f } },
    { NPC_DARNASSUS_SENTINEL,       { 1133.392f, -5582.204f, -317.6385f, 3.589290f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1134.354f, -5579.366f, -317.6278f, 4.625327f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1134.248f, -5577.130f, -317.6265f, 4.333719f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1135.563f, -5578.410f, -317.6320f, 4.821605f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1133.700f, -5574.863f, -317.6237f, 4.015383f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1135.767f, -5576.627f, -317.6319f, 4.821605f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1132.384f, -5572.779f, -317.6552f, 3.900164f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1136.116f, -5574.278f, -317.6321f, 4.821605f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1132.266f, -5570.249f, -317.6196f, 3.749310f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1135.535f, -5571.986f, -317.6292f, 3.391848f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1131.254f, -5568.151f, -317.6176f, 3.447176f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1134.950f, -5569.868f, -317.6263f, 3.219107f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1130.806f, -5565.510f, -317.6219f, 3.388714f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1134.028f, -5567.306f, -317.6219f, 3.204831f } },
    { NPC_STORMWIND_ROYAL_GUARD,    { 1133.092f, -5564.960f, -317.3969f, 3.168675f } },

    { NPC_LADY_SYLVANAS_WINDRUNNER, { 1115.558f, -5707.972f, -317.6222f, 2.229297f } },
    { NPC_LORTHEMAR_THERON,         { 1096.680f, -5722.994f, -317.6445f, 2.457345f } },
    { NPC_VOLJIN,                   { 1106.379f, -5713.292f, -317.6158f, 2.419480f } },
    { NPC_TRADE_PRINCE_GALLYWIX,    { 1119.940f, -5705.496f, -317.6732f, 2.317593f } },
    { NPC_BAINE_BLOODHOOF,          { 1101.683f, -5718.464f, -317.6143f, 2.362022f } },
    { NPC_ORGRIMMAR_GRUNT,          { 1126.476f, -5710.087f, -317.6386f, 2.340839f } },
    { NPC_ORGRIMMAR_GRUNT,          { 1125.665f, -5713.617f, -317.6606f, 2.796912f } },
    { NPC_ORGRIMMAR_GRUNT,          { 1125.898f, -5718.382f, -317.6386f, 2.907503f } },
    { NPC_ORGRIMMAR_GRUNT,          { 1124.993f, -5721.679f, -317.6386f, 3.168255f } }
};

Creature* GetGarrosh(WorldObject const* searcher)
{
    if (InstanceScript* instance = searcher->GetInstanceScript())
        return instance->GetCreature(DATA_GARROSH_HELLSCREAM);

    return nullptr;
}

// The reference's heroic-only mechanics (the Stormwind stage among them): heroic and mythic, as in the other Siege of Orgrimmar
// bosses (the 7.3.5 data for them sits on the mythic rows)
bool IsHeroicMode(WorldObject const* obj)
{
    return obj->GetMap()->IsHeroicOrHigher();
}

bool IsTank(Player const* player)
{
    ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry();
    return spec && spec->GetRole() == ChrSpecializationRole::Tank;
}

// The areatrigger auras need server-side create properties that no 7.3.5 dump provides; skip them instead of
// logging an error for every cast when they are missing.
bool HasAreaTriggerData(uint32 createPropertiesId)
{
    return sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ .Id = createPropertiesId, .IsCustom = false }) != nullptr;
}

enum GarroshAreaTriggers
{
    AT_DESECRATED_WEAPON            = 1091,
    AT_EMPOWERED_DESECRATED_WEAPON  = 1093,
    AT_IRON_STAR_IMPACT             = 1089,
    AT_IRON_STAR_IMPACT_2           = 1369,
    AT_UNSTABLE_IRON_STAR           = 1278
};
}

// 71865 - Garrosh Hellscream
struct boss_garrosh_hellscream : public BossAI
{
    boss_garrosh_hellscream(Creature* creature) : BossAI(creature, DATA_GARROSH_HELLSCREAM), _phase(PHASE_1),
        _intermission(INTERMISSION_NONE), _firstRealm(true), _realmAddsLeft(0), _ironStarWarbringers(0), _canFireIronStar(false),
        _energyRegen(false), _energyTimer(900), _storedEnergy(-1)
    {
        me->setActive(true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SILENCE, true);

        // Thrall's intro makes him attackable (ACTION_GARROSH_FIGHT)
        if (instance->GetData(DATA_GARROSH_HELLSCREAM_INTRO) != DONE)
        {
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetImmuneToPC(true);
        }
    }

    void Reset() override
    {
        _Reset();
        _phaseEvents.Reset();

        me->SetBoundingRadius(1.085f);
        me->SetCombatReach(6.3f);
        me->SetReactState(REACT_DEFENSIVE);

        ClearEncounterAuras();
        InitPowers();

        _phase = PHASE_1;
        _intermission = INTERMISSION_NONE;
        _firstRealm = true;
        _realmAddsLeft = 0;
        _ironStarWarbringers = 0;
        _canFireIronStar = false;
        _energyRegen = false;
        _energyTimer = 900;
        _storedEnergy = -1;
        _heartGuid.Clear();
        _realmHeartGuid.Clear();

        instance->DoUpdateWorldState(WORLD_STATE_STRIKE_ELIGIBLE, 0);
        StoreEnergy();
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        if (instance->GetBossState(DATA_GARROSH_HELLSCREAM) != IN_PROGRESS) // evaded: required bosses not done
            return;

        Talk(SAY_GARROSH_AGGRO);

        if (Creature* heart = me->SummonCreature(NPC_HEART_OF_YSHAARJ, HeartOfYshaarjPos))
            _heartGuid = heart->GetGUID();

        events.ScheduleEvent(EVENT_HELLSCREAMS_WARSONG, 22s);
        events.ScheduleEvent(EVENT_DESECRATE, 11s);
        events.ScheduleEvent(EVENT_KORKRON_WARBRINGERS, 2s);
        events.ScheduleEvent(EVENT_FARSEER_WOLF_RIDER, 30s);
        events.ScheduleEvent(EVENT_SIEGE_ENGINEER, 20s);
        events.ScheduleEvent(EVENT_BERSERK, 18min);
    }

    bool CanAIAttack(Unit const* who) const override
    {
        // Players under Touch of Y'Shaarj are left to their friends
        return !who->IsCharmed();
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        if (me->IsEngaged() && (summon->GetEntry() == NPC_MINION_OF_YSHAARJ || summon->GetEntry() == NPC_MANIFESTATION_OF_RAGE))
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDies(Creature* summon, Unit* killer) override
    {
        BossAI::SummonedCreatureDies(summon, killer);

        if (_phase != PHASE_2_YSHAARJ)
            return;

        switch (summon->GetEntry())
        {
            case NPC_EMBODIED_DESPAIR:
            case NPC_EMBODIED_DOUBT:
            case NPC_EMBODIED_FEAR:
                if (_realmAddsLeft && !--_realmAddsLeft)
                {
                    // Garrosh is vulnerable once his realm is cleared
                    me->RemoveAurasDueToSpell(SPELL_ABSORB_ENERGY);
                    me->RemoveAurasDueToSpell(SPELL_YSHAARJ_PROTECTION);
                    me->RemoveAurasDueToSpell(SPELL_CRUSHING_FEAR_PERIODIC);
                    _phaseEvents.ScheduleEvent(EVENT_REALM_OF_YSHAARJ_ACTIVATE, 2s);
                }
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_GARROSH_FIGHT:
                me->SetHomePosition(GarroshFightPos);
                me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                me->SetImmuneToPC(false);
                break;
            case ACTION_CLUMP_CHECK:
                ClumpCheck();
                break;
            default:
                break;
        }
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type != DATA_IRON_STAR_WARBRINGERS || data <= _ironStarWarbringers)
            return;

        _ironStarWarbringers = data;
        if (_ironStarWarbringers >= STRIKE_WARBRINGERS_NEEDED)
            instance->DoUpdateWorldState(WORLD_STATE_STRIKE_ELIGIBLE, 1);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_IRON_STAR_WARBRINGERS ? _ironStarWarbringers : 0;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_phase != (IsHeroicMode(me) ? PHASE_4 : PHASE_3))
            CheckPhases(damage);
    }

    void DamageDealt(Unit* victim, uint32& /*damage*/, DamageEffectType damageType) override
    {
        // Gripping Despair stacks on melee hits during stages two and three
        if (damageType != DIRECT_DAMAGE || (_phase != PHASE_2 && _phase != PHASE_3) || !urand(0, 1))
            return;

        DoCast(victim, me->HasAura(SPELL_EMPOWERED_GRIPPING_DESPAIR_AURA) ? SPELL_EMPOWERED_GRIPPING_DESPAIR : SPELL_GRIPPING_DESPAIR, true);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_GARROSH_KILL);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        // He may be in a realm of Y'Shaarj or in Stormwind
        if (_phase != PHASE_1)
            me->NearTeleportTo(me->GetHomePosition());

        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        ClearEncounterAuras();

        Talk(IsHeroicMode(me) ? SAY_GARROSH_DEATH_MYTHIC : SAY_GARROSH_DEATH);

        CompleteEncounter();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
            return;

        _phaseEvents.Update(diff);
        UpdateEnergy(diff);
        StoreEnergy();

        if (!me->HasUnitState(UNIT_STATE_CASTING))
        {
            while (uint32 eventId = _phaseEvents.ExecuteEvent())
            {
                ExecutePhaseEvent(eventId);
                if (me->HasUnitState(UNIT_STATE_CASTING))
                    break;
            }
        }

        events.Update(diff);

        // No target selection (nor evade) while he is passive between two stages
        if (IsTransition())
            return;

        if (!UpdateVictim())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool IsTransition() const
    {
        return _phase == PHASE_1_INTERMISSION || _phase == PHASE_2_INTERMISSION || _phase == PHASE_3_INTERMISSION;
    }

    Creature* GetHeart() const
    {
        return ObjectAccessor::GetCreature(*me, _heartGuid);
    }

    void InitPowers()
    {
        me->AddAura(SPELL_ZERO_ENERGY, me);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, GARROSH_MAX_ENERGY);
        me->SetPower(POWER_ENERGY, 0);
    }

    // The instance keeps the value for the players' energy bar (145801)
    void StoreEnergy()
    {
        int32 energy = me->GetPower(POWER_ENERGY);
        if (energy == _storedEnergy)
            return;

        _storedEnergy = energy;
        instance->SetData(DATA_GARROSH_HELLSCREAM_ENERGY, uint32(energy));
    }

    // Stage four: one energy point every 0.9 seconds, Manifest Rage at full energy
    void UpdateEnergy(uint32 diff)
    {
        if (!_energyRegen)
            return;

        if (_energyTimer > diff)
        {
            _energyTimer -= diff;
            return;
        }

        _energyTimer = 900;

        int32 energy = me->GetPower(POWER_ENERGY);
        if (energy < GARROSH_MAX_ENERGY)
        {
            me->SetPower(POWER_ENERGY, energy + 1);
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        DoCastSelf(SPELL_MANIFEST_RAGE);
        me->SetPower(POWER_ENERGY, 0);
        _energyTimer = 4000;
    }

    void ClearEncounterAuras()
    {
        for (uint32 spellId : { SPELL_GARROSH_ENERGY, SPELL_TOUCH_OF_YSHAARJ_AOE, SPELL_TOUCH_OF_YSHAARJ_SINGLE, SPELL_EMPOWERED_TOUCH_OF_YSHAARJ_AOE,
            SPELL_EMPOWERED_TOUCH_OF_YSHAARJ_SINGLE, SPELL_EXPLOSIVE_DESPAIR_DEBUFF, SPELL_DESECRATED_DMG, SPELL_DESECRATED_DMG_2, SPELL_REALM_OF_YSHAARJ,
            SPELL_HOPE_AURA, SPELL_FAITH_AURA, SPELL_COURAGE_AURA, SPELL_WEAK_MINDED, SPELL_NAPALM, SPELL_GRIPPING_DESPAIR, SPELL_EMPOWERED_GRIPPING_DESPAIR })
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
    }

    void CompleteEncounter()
    {
        uint32 movieSpell = instance->GetData(DATA_TEAM_IN_INSTANCE) == ALLIANCE ? SPELL_GARROSH_FINALE_ALLIANCE_MOVIE : SPELL_GARROSH_FINALE_HORDE_MOVIE;
        instance->instance->DoOnPlayers([movieSpell](Player* player)
        {
            player->CastSpell(player, movieSpell, true);
        });

        for (GarroshFinaleNpc const& npc : GarroshFinaleNpcs)
            instance->instance->SummonCreature(npc.Entry, npc.Pos);
    }

    void PauseOrcs(int32 action)
    {
        summons.DoAction(action, EntryCheckPredicate(NPC_KORKRON_WARBRINGER));
        summons.DoAction(action, EntryCheckPredicate(NPC_FARSEER_WOLF_RIDER));
    }

    void StopForTransition()
    {
        me->CastStop();
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->Clear();
    }

    void ExecuteEvent(uint32 eventId)
    {
        switch (eventId)
        {
            case EVENT_BERSERK:
                DoCastSelf(SPELL_BERSERK, true);
                break;
            case EVENT_HELLSCREAMS_WARSONG:
                DoCastAOE(SPELL_HELLSCREAMS_WARSONG);
                events.Repeat(43s);
                break;
            case EVENT_DESECRATE:
                DoCastAOE(SPELL_DESECRATE_AOE);
                if (_phase == PHASE_1)
                    events.Repeat(41s);
                else if (_phase == PHASE_2)
                    events.Repeat(35s);
                else
                    events.Repeat(25s);
                break;
            case EVENT_KORKRON_WARBRINGERS:
                Talk(SAY_GARROSH_WARBRINGERS);
                SpawnKorkronWarbringers();
                events.Repeat(40s);
                break;
            case EVENT_FARSEER_WOLF_RIDER:
                Talk(SAY_GARROSH_FARSEER);
                SpawnFarseerWolfRider();
                events.Repeat(50s);
                break;
            case EVENT_SIEGE_ENGINEER:
                SpawnSiegeEngineers();
                events.Repeat(42s);
                break;
            case EVENT_REALM_OF_YSHAARJ:
                EnterRealmOfYShaarj();
                break;
            case EVENT_ANNIHILATION:
                DoAnnihilation();
                events.Repeat(3500ms);
                break;
            case EVENT_WHIRLING_CORRUPTION:
                DoCastSelf(me->HasAura(SPELL_EMPOWERED_WHIRLING_CORRUPTION_AURA) ? SPELL_EMPOWERED_WHIRLING_CORRUPTION : SPELL_WHIRLING_CORRUPTION);
                events.Repeat(50s);
                break;
            case EVENT_TOUCH_OF_YSHAARJ:
                DoCastAOE(me->HasAura(SPELL_EMPOWERED_TOUCH_OF_YSHAARJ_AURA) ? SPELL_EMPOWERED_TOUCH_OF_YSHAARJ_AOE : SPELL_TOUCH_OF_YSHAARJ_AOE);
                events.Repeat(45s);
                break;
            case EVENT_BOMBARDMENT:
                DoCastSelf(SPELL_CALL_BOMBARDMENT);
                _canFireIronStar = true;
                events.Repeat(55s);
                break;
            case EVENT_MALICE:
                DoCastAOE(SPELL_MALICE);
                events.Repeat(29500ms);
                break;
            default:
                break;
        }
    }

    void ExecutePhaseEvent(uint32 eventId)
    {
        switch (eventId)
        {
            case EVENT_SECOND_PHASE_PREPARE:
                DoCastSelf(SPELL_TRANSITION_VISUAL_AURA);
                if (Creature* heart = GetHeart())
                    heart->CastSpell(me, SPELL_TRANSITION_VISUAL, true);
                me->SetFullHealth();
                _phaseEvents.ScheduleEvent(EVENT_SECOND_PHASE_START, 9s);
                break;
            case EVENT_SECOND_PHASE_START:
                // The transform is triggered by the Heart's visual at its end; do not depend on it
                if (!me->HasAura(SPELL_PHASE_TWO_TRANSFORM))
                    DoCastSelf(SPELL_PHASE_TWO_TRANSFORM, true);
                me->SetReactState(REACT_AGGRESSIVE);
                summons.DespawnEntry(NPC_SIEGE_ENGINEER);
                summons.DespawnEntry(NPC_KORKRON_IRON_STAR);
                StartSecondPhase();
                events.ScheduleEvent(EVENT_REALM_OF_YSHAARJ, 16s);
                break;
            case EVENT_REALM_OF_YSHAARJ_TELEPORT:
                TeleportToRealmOfYShaarj();
                break;
            case EVENT_REALM_OF_YSHAARJ_SPAWN:
                CreateRealmOfYShaarj();
                break;
            case EVENT_REALM_OF_YSHAARJ_ACTIVATE:
                events.ScheduleEvent(EVENT_ANNIHILATION, 3500ms);
                break;
            case EVENT_REALM_OF_YSHAARJ_TELEPORT_OUT:
                TeleportOutOfRealmOfYShaarj();
                break;
            case EVENT_REALM_OF_YSHAARJ_TELEPORT_OUT_END:
                me->SetReactState(REACT_AGGRESSIVE);
                PauseOrcs(ACTION_RESUME_FIGHT);
                StartSecondPhase();
                events.ScheduleEvent(EVENT_WHIRLING_CORRUPTION, 30s);
                events.ScheduleEvent(EVENT_TOUCH_OF_YSHAARJ, 15s);
                events.ScheduleEvent(EVENT_DESECRATE, 10s);
                events.ScheduleEvent(EVENT_REALM_OF_YSHAARJ, 146s);
                break;
            case EVENT_THIRD_PHASE_PREPARE:
                DoCastSelf(SPELL_TRANSITION_VISUAL_AURA_2);
                if (Creature* heart = GetHeart())
                    heart->CastSpell(me, SPELL_TRANSITION_VISUAL_2, true);
                me->RemoveAurasDueToSpell(SPELL_PHASE_TWO_TRANSFORM);
                DoCastSelf(SPELL_PHASE_THREE_TRANSFORM_2, true);
                me->SetHealth(std::min<uint64>(me->GetMaxHealth(), me->GetHealth() + me->CountPctFromMaxHealth(20)));
                _phaseEvents.ScheduleEvent(EVENT_THIRD_PHASE_START, 18s);
                break;
            case EVENT_THIRD_PHASE_START:
                if (!me->HasAura(SPELL_PHASE_THREE_TRANSFORM))
                    DoCastSelf(SPELL_PHASE_THREE_TRANSFORM, true);
                Talk(SAY_GARROSH_PHASE_3);
                me->SetReactState(REACT_AGGRESSIVE);
                _phase = PHASE_3;
                CalculateEmpoweredAuras();
                events.ScheduleEvent(EVENT_WHIRLING_CORRUPTION, 30s);
                events.ScheduleEvent(EVENT_TOUCH_OF_YSHAARJ, 30s);
                events.ScheduleEvent(EVENT_DESECRATE, 21s);
                break;
            case EVENT_FOURTH_PHASE_PREPARE:
                Talk(SAY_GARROSH_PHASE_4_1);
                DoCastSelf(SPELL_PHASE_THREE_DE_TRANSFORM_PERIODIC);
                _phaseEvents.ScheduleEvent(EVENT_REALM_OF_GARROSH_PREPARE, 23s);
                break;
            case EVENT_REALM_OF_GARROSH_PREPARE:
                DoCastSelf(SPELL_ENTER_REALM_OF_GARROSH);
                _phaseEvents.ScheduleEvent(EVENT_REALM_OF_GARROSH_TELEPORT, 2s);
                break;
            case EVENT_REALM_OF_GARROSH_TELEPORT:
                TeleportToStormwind();
                _phaseEvents.ScheduleEvent(EVENT_FOURTH_PHASE_START, 16s);
                break;
            case EVENT_FOURTH_PHASE_START:
                Talk(SAY_GARROSH_PHASE_4_2);
                me->SetReactState(REACT_AGGRESSIVE);
                _phase = PHASE_4;
                DoCastSelf(SPELL_CALL_GUNSHIP, true);
                events.ScheduleEvent(EVENT_BOMBARDMENT, 50s);
                events.ScheduleEvent(EVENT_MALICE, 11s);
                me->SetPower(POWER_ENERGY, 0);
                _energyTimer = 900;
                _energyRegen = true;
                break;
            default:
                break;
        }
    }

    void CheckPhases(uint32& damage)
    {
        bool lethal = me->GetHealth() <= damage;

        switch (_phase)
        {
            case PHASE_1:
                if (lethal || me->HealthBelowPctDamaged(10, damage))
                {
                    damage = lethal ? uint32(me->GetHealth() - 1) : damage;
                    _phase = PHASE_1_INTERMISSION;
                    EndFirstPhase();
                }
                break;
            case PHASE_2:
                if (lethal || me->HealthBelowPctDamaged(10, damage))
                {
                    damage = lethal ? uint32(me->GetHealth() - 1) : damage;
                    _phase = PHASE_2_INTERMISSION;
                    EndSecondPhase();
                }
                break;
            case PHASE_2_YSHAARJ:
                // He cannot leave stage two from his realm
                if (me->HealthBelowPctDamaged(10, damage))
                    damage = 0;
                break;
            case PHASE_3:
                if (lethal || me->HealthBelowPctDamaged(2, damage))
                {
                    damage = lethal ? uint32(me->GetHealth() - 1) : damage;
                    _phase = PHASE_3_INTERMISSION;
                    EndThirdPhase();
                }
                break;
            case PHASE_1_INTERMISSION:
            case PHASE_2_INTERMISSION:
            case PHASE_3_INTERMISSION:
                damage = 0;
                break;
            default:
                break;
        }
    }

    void EndFirstPhase()
    {
        events.CancelEvent(EVENT_HELLSCREAMS_WARSONG);
        events.CancelEvent(EVENT_DESECRATE);
        events.CancelEvent(EVENT_KORKRON_WARBRINGERS);
        events.CancelEvent(EVENT_FARSEER_WOLF_RIDER);
        events.CancelEvent(EVENT_SIEGE_ENGINEER);

        StopForTransition();
        if (Creature* heart = GetHeart())
            DoCast(heart, SPELL_THROW_AXE_AT_HEART, true);
        me->NearTeleportTo(CenterOfRoomPos);

        _phaseEvents.ScheduleEvent(EVENT_SECOND_PHASE_PREPARE, 2s);
    }

    void EndSecondPhase()
    {
        events.CancelEvent(EVENT_REALM_OF_YSHAARJ);
        events.CancelEvent(EVENT_WHIRLING_CORRUPTION);
        events.CancelEvent(EVENT_TOUCH_OF_YSHAARJ);
        events.CancelEvent(EVENT_DESECRATE);

        StopForTransition();
        if (Creature* heart = GetHeart())
            DoCast(heart, SPELL_THROW_AXE_AT_HEART, true);
        me->NearTeleportTo(CenterOfRoomPos);

        _phaseEvents.ScheduleEvent(EVENT_THIRD_PHASE_PREPARE, 2s);
    }

    void EndThirdPhase()
    {
        events.CancelEvent(EVENT_WHIRLING_CORRUPTION);
        events.CancelEvent(EVENT_TOUCH_OF_YSHAARJ);
        events.CancelEvent(EVENT_DESECRATE);

        StopForTransition();

        _phaseEvents.ScheduleEvent(EVENT_FOURTH_PHASE_PREPARE, 2s);
    }

    void StartSecondPhase()
    {
        _phase = PHASE_2;
        CalculateEmpoweredAuras();
    }

    // Energy gathered in the realms of Y'Shaarj empowers his abilities
    void CalculateEmpoweredAuras()
    {
        int32 energy = me->GetPower(POWER_ENERGY);

        if (energy >= 100)
            me->AddAura(SPELL_EMPOWERED_GRIPPING_DESPAIR_AURA, me);
        if (energy >= 75)
            me->AddAura(SPELL_EMPOWERED_DESECRATE_AURA, me);
        if (energy >= 50)
            me->AddAura(SPELL_EMPOWERED_TOUCH_OF_YSHAARJ_AURA, me);
        if (energy >= 25)
            me->AddAura(SPELL_EMPOWERED_WHIRLING_CORRUPTION_AURA, me);
    }

    void EnterRealmOfYShaarj()
    {
        _phase = PHASE_2_YSHAARJ;

        PauseOrcs(ACTION_PAUSE_FIGHT);

        events.CancelEvent(EVENT_WHIRLING_CORRUPTION);
        events.CancelEvent(EVENT_TOUCH_OF_YSHAARJ);
        events.CancelEvent(EVENT_DESECRATE);

        me->CastStop();
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);

        // Cast by Garrosh, not by the friendly Heart (faction 35): effect 0 throws the players (enemies) up into the Heart,
        // effect 1 (conditioned to Garrosh) throws Garrosh himself
        DoCastSelf(SPELL_ENTER_THE_REALM_OF_YSHAARJ, true);

        _phaseEvents.ScheduleEvent(EVENT_REALM_OF_YSHAARJ_TELEPORT, 3s);
    }

    void TeleportToRealmOfYShaarj()
    {
        // Heroic and mythic visit the three realms in turn, the other difficulties pick one at random
        if (IsHeroicMode(me))
        {
            switch (_intermission)
            {
                case INTERMISSION_JADE_SERPENT:
                    _intermission = INTERMISSION_TERRACE;
                    break;
                case INTERMISSION_TERRACE:
                    _intermission = INTERMISSION_RED_CRANE;
                    break;
                default:
                    _intermission = INTERMISSION_JADE_SERPENT;
                    break;
            }
        }
        else
            _intermission = GarroshIntermissions(urand(INTERMISSION_RED_CRANE, INTERMISSION_TERRACE));

        uint32 spellId = SPELL_TELEPORT_RED_CRANE_AOE;
        if (_intermission == INTERMISSION_JADE_SERPENT)
            spellId = SPELL_TELEPORT_JADE_SERPENT_AOE;
        else if (_intermission == INTERMISSION_TERRACE)
            spellId = SPELL_TELEPORT_TERRACE_AOE;

        // Cast by Garrosh rather than by the friendly Heart (faction 35), which cannot pick the players as enemies
        DoCastAOE(spellId, true);

        me->GetMotionMaster()->Clear();
        me->NearTeleportTo(GarroshRealmPos[_intermission]);

        _phaseEvents.ScheduleEvent(EVENT_REALM_OF_YSHAARJ_SPAWN, 1s);
    }

    void CreateRealmOfYShaarj()
    {
        if (_intermission == INTERMISSION_NONE)
            return;

        if (Creature* heart = me->SummonCreature(NPC_HEART_OF_YSHAARJ_REALM, HeartOfYshaarjRealmPos[_intermission]))
        {
            _realmHeartGuid = heart->GetGUID();
            heart->CastSpell(me, SPELL_ABSORB_ENERGY, true);
        }

        _realmAddsLeft = 0;
        switch (_intermission)
        {
            case INTERMISSION_RED_CRANE:
                for (Position const& pos : EmbodiedDespairPos)
                    if (me->SummonCreature(NPC_EMBODIED_DESPAIR, pos))
                        ++_realmAddsLeft;
                break;
            case INTERMISSION_JADE_SERPENT:
                for (Position const& pos : EmbodiedDoubtPos)
                    if (me->SummonCreature(NPC_EMBODIED_DOUBT, pos))
                        ++_realmAddsLeft;
                break;
            case INTERMISSION_TERRACE:
                for (Position const& pos : EmbodiedFearPos)
                    if (me->SummonCreature(NPC_EMBODIED_FEAR, pos))
                        ++_realmAddsLeft;
                break;
            default:
                break;
        }

        DoCastSelf(SPELL_REALM_OF_YSHAARJ, true);
        DoCastSelf(SPELL_REALM_OF_YSHAARJ_SELF, true);

        // The first realm does not heal him (effect 2 of Y'Shaarj's Protection)
        CastSpellExtraArgs args(true);
        if (_firstRealm)
            args.AddSpellMod(SPELLVALUE_BASE_POINT2, 0);
        DoCastSelf(SPELL_YSHAARJ_PROTECTION, args);
        _firstRealm = false;

        if (IsHeroicMode(me) && _intermission == INTERMISSION_TERRACE)
            DoCastSelf(SPELL_CRUSHING_FEAR_PERIODIC, true);

        Talk(SAY_GARROSH_YSHAARJ);

        instance->instance->DoOnPlayers([this](Player* player)
        {
            if (!player->HasAura(SPELL_GARROSH_ENERGY))
                me->AddAura(SPELL_GARROSH_ENERGY, player);
        });

        _phaseEvents.ScheduleEvent(EVENT_REALM_OF_YSHAARJ_TELEPORT_OUT, 61s);
    }

    void TeleportOutOfRealmOfYShaarj()
    {
        me->CastStop();
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->Clear();

        DoCastSelf(SPELL_REALM_OF_YSHAARJ_REMOVE, true);
        me->RemoveAurasDueToSpell(SPELL_REALM_OF_YSHAARJ_SELF);
        me->RemoveAurasDueToSpell(SPELL_ABSORB_ENERGY);
        me->RemoveAurasDueToSpell(SPELL_YSHAARJ_PROTECTION);
        me->RemoveAurasDueToSpell(SPELL_CRUSHING_FEAR_PERIODIC);

        events.CancelEvent(EVENT_ANNIHILATION);
        _phaseEvents.CancelEvent(EVENT_REALM_OF_YSHAARJ_ACTIVATE);

        summons.DespawnEntry(NPC_EMBODIED_FEAR);
        summons.DespawnEntry(NPC_EMBODIED_DESPAIR);
        summons.DespawnEntry(NPC_EMBODIED_DOUBT);
        summons.DespawnEntry(NPC_HEART_OF_YSHAARJ_REALM);
        _realmHeartGuid.Clear();
        _realmAddsLeft = 0;

        me->NearTeleportTo(CenterOfRoomPos);

        Position outPos = CenterOfRoomPos;
        outPos.m_positionZ += 10.0f;

        for (uint32 spellId : { SPELL_GARROSH_ENERGY, SPELL_HOPE_AURA, SPELL_FAITH_AURA, SPELL_COURAGE_AURA })
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);

        instance->instance->DoOnPlayers([outPos](Player* player)
        {
            if (player->IsAlive())
                player->NearTeleportTo(outPos);
        });

        _phaseEvents.ScheduleEvent(EVENT_REALM_OF_YSHAARJ_TELEPORT_OUT_END, 2s);
    }

    void TeleportToStormwind()
    {
        me->RemoveAurasDueToSpell(SPELL_PHASE_TWO_TRANSFORM);
        me->RemoveAurasDueToSpell(SPELL_PHASE_THREE_TRANSFORM);
        me->RemoveAurasDueToSpell(SPELL_PHASE_THREE_TRANSFORM_2);

        DoCastSelf(SPELL_PHASE_FOUR_TRANSFORM, true);
        me->SetHealth(me->CountPctFromMaxHealth(60));

        instance->instance->DoOnPlayers([this](Player* player)
        {
            if (!player->IsAlive())
                return;

            me->AddAura(SPELL_WEAK_MINDED, player);
            player->NearTeleportTo(PlayerStormwindPos);
        });

        me->GetMotionMaster()->Clear();
        me->NearTeleportTo(GarroshStormwindPos);
    }

    void SpawnKorkronWarbringers()
    {
        for (uint32 i = 0; i < KORKRON_WARBRINGERS_COUNT; ++i)
        {
            if (Creature* warbringer = me->SummonCreature(NPC_KORKRON_WARBRINGER, KorkronWarbringerSpawnPos[i]))
            {
                Position const& pos = KorkronWarbringerEntryPos[i];
                warbringer->SetHomePosition(pos);
                warbringer->GetMotionMaster()->MoveCharge(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), 20.0f, POINT_ORC);
            }
        }
    }

    void SpawnFarseerWolfRider()
    {
        // The reference's waypoint paths (719830, 719831) are in no dump: the rider goes to the center like the warbringers
        Position const& pos = FarseerWolfRiderSpawnPos[urand(0, 1)];
        if (Creature* farseer = me->SummonCreature(NPC_FARSEER_WOLF_RIDER, pos))
            farseer->GetMotionMaster()->MovePoint(POINT_ORC_CENTER, CenterOfRoomPos);
    }

    void SpawnSiegeEngineers()
    {
        // The previous wave is gone
        summons.DespawnEntry(NPC_SIEGE_ENGINEER);
        summons.DespawnEntry(NPC_KORKRON_IRON_STAR);

        for (uint32 i = 0; i < KORKRON_IRON_STARS_COUNT; ++i)
            me->SummonCreature(NPC_KORKRON_IRON_STAR, KorkronIronStarSpawnPos[i]);

        for (auto const& path : SiegeEngineerPos)
            if (Creature* engineer = me->SummonCreature(NPC_SIEGE_ENGINEER, path[0], TEMPSUMMON_TIMED_DESPAWN, 17s))
                engineer->GetMotionMaster()->MovePoint(POINT_ENGINEER, path[1], false);
    }

    void DoAnnihilation()
    {
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 20.0f, true))
        {
            me->StopMoving();
            me->GetMotionMaster()->Clear();
            me->SetFacingToObject(target);
            DoCast(target, SPELL_ANNIHILATION);
        }
        else if (!me->isMoving())
        {
            if (Unit* nearest = SelectTarget(SelectTargetMethod::MinDistance, 0, 0.0f, true))
                me->GetMotionMaster()->MoveFollow(nearest, 0.0f);
        }
    }

    // Bombardment: an Iron Star is fired at the first group of players standing together
    void ClumpCheck()
    {
        if (!_canFireIronStar)
            return;

        uint32 needed = me->GetMap()->Is25ManRaid() ? CLUMP_CHECK_TARGETS_25 : CLUMP_CHECK_TARGETS_10;
        Unit* target = SelectTarget(SelectTargetMethod::Random, 0, [needed](Unit* unit)
        {
            if (!unit->IsPlayer())
                return false;

            std::list<Player*> players;
            unit->GetPlayerListInGrid(players, 8.0f);
            return players.size() >= needed;
        });

        if (!target)
            return;

        if (Creature* clump = me->SummonCreature(NPC_CLUMP, target->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 10s))
        {
            clump->CastSpell(clump, SPELL_FIRE_IRON_STAR, true);
            _canFireIronStar = false;
        }
    }

    EventMap _phaseEvents;
    GarroshPhases _phase;
    GarroshIntermissions _intermission;
    bool _firstRealm;
    uint32 _realmAddsLeft;
    uint32 _ironStarWarbringers;
    bool _canFireIronStar;
    bool _energyRegen;
    uint32 _energyTimer;
    int32 _storedEnergy;
    ObjectGuid _heartGuid;
    ObjectGuid _realmHeartGuid;
};

// 73483 - Thrall (intro)
struct npc_garrosh_hellscream_thrall : public ScriptedAI
{
    npc_garrosh_hellscream_thrall(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _introStarted(false)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_GARROSH_HELLSCREAM_INTRO || _introStarted)
            return;

        _introStarted = true;
        Talk(SAY_THRALL_INTRO_1);

        _events.ScheduleEvent(EVENT_INTRO_MOVE_TO_BALCONY, 1s);
        _events.ScheduleEvent(EVENT_INTRO_JUMP_INTO_ROOM, 5s);
        _events.ScheduleEvent(EVENT_INTRO_GARROSH_1, 13s);
        _events.ScheduleEvent(EVENT_INTRO_GARROSH_2, 34s);
        _events.ScheduleEvent(EVENT_INTRO_GARROSH_3, 47s);
        _events.ScheduleEvent(EVENT_INTRO_THRALL_2, 65s);
        _events.ScheduleEvent(EVENT_INTRO_CALL_OF_THE_ELEMENTS, 75s);
        _events.ScheduleEvent(EVENT_INTRO_GARROSH_4, 82s);
        _events.ScheduleEvent(EVENT_INTRO_THRALL_3, 103s);
        _events.ScheduleEvent(EVENT_INTRO_GARROSH_5, 110s);
        _events.ScheduleEvent(EVENT_INTRO_MOVE_TO_FIGHT, 114s);
        _events.ScheduleEvent(EVENT_INTRO_FIGHT, 119s);
        _events.ScheduleEvent(EVENT_INTRO_HIT_BY_GARROSH, 122s);
        _events.ScheduleEvent(EVENT_INTRO_EXHAUSTED, 124s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            Creature* garrosh = _instance ? _instance->GetCreature(DATA_GARROSH_HELLSCREAM) : nullptr;
            if (garrosh && !garrosh->IsAlive())
                garrosh = nullptr;

            switch (eventId)
            {
                case EVENT_INTRO_MOVE_TO_BALCONY:
                    me->GetMotionMaster()->MovePoint(0, ThrallBalconyPos);
                    break;
                case EVENT_INTRO_JUMP_INTO_ROOM:
                    me->GetMotionMaster()->MoveJump(CenterOfRoomPos, 20.0f, 20.0f);
                    break;
                case EVENT_INTRO_GARROSH_1:
                    GarroshTalk(garrosh, SAY_GARROSH_INTRO_1);
                    break;
                case EVENT_INTRO_GARROSH_2:
                    GarroshTalk(garrosh, SAY_GARROSH_INTRO_2);
                    break;
                case EVENT_INTRO_GARROSH_3:
                    GarroshTalk(garrosh, SAY_GARROSH_INTRO_3);
                    break;
                case EVENT_INTRO_THRALL_2:
                    Talk(SAY_THRALL_INTRO_2);
                    break;
                case EVENT_INTRO_CALL_OF_THE_ELEMENTS:
                    DoCastSelf(SPELL_CALL_OF_THE_ELEMENTS);
                    break;
                case EVENT_INTRO_GARROSH_4:
                    GarroshTalk(garrosh, SAY_GARROSH_INTRO_4);
                    break;
                case EVENT_INTRO_THRALL_3:
                    Talk(SAY_THRALL_INTRO_3);
                    break;
                case EVENT_INTRO_GARROSH_5:
                    GarroshTalk(garrosh, SAY_GARROSH_INTRO_5);
                    break;
                case EVENT_INTRO_MOVE_TO_FIGHT:
                    me->GetMotionMaster()->MovePoint(0, ThrallFightPos);
                    if (garrosh && !garrosh->IsEngaged())
                        garrosh->GetMotionMaster()->MovePoint(0, GarroshFightPos);
                    break;
                case EVENT_INTRO_FIGHT:
                    DoCastSelf(SPELL_ATTACK_GARROSH);
                    if (garrosh)
                    {
                        if (!garrosh->IsEngaged())
                            garrosh->CastSpell(garrosh, SPELL_DEFEND_AGAINST_THRALL);
                        if (garrosh->IsAIEnabled())
                            garrosh->AI()->DoAction(ACTION_GARROSH_FIGHT);
                    }
                    break;
                case EVENT_INTRO_HIT_BY_GARROSH:
                    me->RemoveAurasDueToSpell(SPELL_ATTACK_GARROSH);
                    if (garrosh)
                    {
                        garrosh->RemoveAurasDueToSpell(SPELL_DEFEND_AGAINST_THRALL);
                        if (!garrosh->IsEngaged())
                            garrosh->CastSpell(me, SPELL_ATTACK_THRALL, true);
                    }
                    break;
                case EVENT_INTRO_EXHAUSTED:
                    DoCastSelf(SPELL_EXHAUSTED);
                    break;
                default:
                    break;
            }
        }
    }

private:
    static void GarroshTalk(Creature* garrosh, uint8 text)
    {
        if (garrosh && garrosh->IsAIEnabled())
            garrosh->AI()->Talk(text);
    }

    InstanceScript* _instance;
    EventMap _events;
    bool _introStarted;
};

// 72215, 72228 - Heart of Y'Shaarj
struct npc_garrosh_hellscream_heart_of_yshaarj : public ScriptedAI
{
    npc_garrosh_hellscream_heart_of_yshaarj(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        SetCombatMovement(false);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 72154 - Desecrated Weapon, 72198 - Empowered Desecrated Weapon
struct npc_garrosh_hellscream_desecrated_weapon : public ScriptedAI
{
    npc_garrosh_hellscream_desecrated_weapon(Creature* creature) : ScriptedAI(creature), _scaleTimer(1000), _oldScale(1.0f)
    {
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK_DEST, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetBoundingRadius(6.0f);
        me->SetCombatReach(6.0f);

        // The pool around the weapon is an areatrigger
        if (HasAreaTriggerData(IsEmpowered() ? AT_EMPOWERED_DESECRATED_WEAPON : AT_DESECRATED_WEAPON))
            me->AddAura(IsEmpowered() ? SPELL_EMPOWERED_DESECRATED_WEAPON_VISUAL : SPELL_DESECRATED_WEAPON_VISUAL, me);
        me->AddAura(SPELL_DESECRATED_WEAPON_2, me);

        if (IsEmpowered())
            me->AddAura(SPELL_POWER_OF_THE_OLD_GOD, me);

        _scaleTimer = 1000;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // The empowered weapon cannot be destroyed
        if (IsEmpowered() && me->GetHealth() <= damage)
            damage = uint32(me->GetHealth() - 1);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_scaleTimer > diff)
        {
            _scaleTimer -= diff;
            return;
        }

        _scaleTimer = 1000;

        // The weapon (and its pool, which has no scale curve here) shrinks with its health
        float scale = std::max(0.1f, me->GetHealthPct() / 100.0f);
        if (std::abs(scale - _oldScale) < 0.01f)
            return;

        me->SetObjectScale(scale);
        _oldScale = scale;
    }

private:
    bool IsEmpowered() const
    {
        return me->GetEntry() == NPC_EMPOWERED_DESECRATED_WEAPON;
    }

    uint32 _scaleTimer;
    float _oldScale;
};

// Kor'kron Warbringer and Farseer Wolf Rider: run to the center, then fight; paused during the realms of Y'Shaarj
struct npc_garrosh_hellscream_orc_base : public ScriptedAI
{
    npc_garrosh_hellscream_orc_base(Creature* creature) : ScriptedAI(creature), _atEndPoint(false)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetRegenerateHealth(false);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id == POINT_ORC)
            me->GetMotionMaster()->MoveCharge(CenterOfRoomPos.GetPositionX(), CenterOfRoomPos.GetPositionY(), CenterOfRoomPos.GetPositionZ(),
                20.0f, POINT_ORC_CENTER);
        else if (id == POINT_ORC_CENTER)
            ReachEndPoint();
    }

    void DamageTaken(Unit* attacker, uint32& /*damage*/, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_atEndPoint || !attacker || !attacker->IsPlayer())
            return;

        me->GetMotionMaster()->Clear();
        ReachEndPoint();
        AttackStart(attacker);
    }

    void AttackStart(Unit* victim) override
    {
        if (!_atEndPoint)
            return;

        ScriptedAI::AttackStart(victim);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_PAUSE_FIGHT:
                _events.Reset();
                me->CastStop();
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                break;
            case ACTION_RESUME_FIGHT:
                _events.ScheduleEvent(EVENT_RESUME_FIGHT, 5s);
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        me->DespawnOrUnsummon(3s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        // The resume event must run while the orc is passive and has no victim
        if (_events.GetTimeUntilEvent(EVENT_RESUME_FIGHT) <= Milliseconds::zero())
        {
            _events.CancelEvent(EVENT_RESUME_FIGHT);
            me->SetReactState(REACT_AGGRESSIVE);
            ScheduleFightEvents(true);
        }

        if (!UpdateVictim())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    virtual void OnEndPoint() { }
    virtual void ScheduleFightEvents(bool resumed) = 0;
    virtual void ExecuteEvent(uint32 eventId) = 0;

    EventMap _events;

private:
    void ReachEndPoint()
    {
        if (_atEndPoint)
            return;

        _atEndPoint = true;
        me->SetReactState(REACT_AGGRESSIVE);
        OnEndPoint();
        DoZoneInCombat();
        ScheduleFightEvents(false);
    }

    bool _atEndPoint;
};

// 71979 - Kor'kron Warbringer
struct npc_garrosh_hellscream_korkron_warbringer : public npc_garrosh_hellscream_orc_base
{
    npc_garrosh_hellscream_korkron_warbringer(Creature* creature) : npc_garrosh_hellscream_orc_base(creature)
    {
        if (IsHeroicMode(me))
        {
            me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
            me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
        }
    }

protected:
    void OnEndPoint() override
    {
        if (IsHeroicMode(me))
            me->AddAura(SPELL_BLOOD_FRENZY, me);
    }

    void ScheduleFightEvents(bool /*resumed*/) override
    {
        _events.ScheduleEvent(EVENT_HAMSTRING, 10s, 25s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_HAMSTRING)
            return;

        DoCastVictim(SPELL_HAMSTRING);
        _events.Repeat(15s, 35s);
    }
};

// 71983 - Farseer Wolf Rider
struct npc_garrosh_hellscream_farseer_wolf_rider : public npc_garrosh_hellscream_orc_base
{
    npc_garrosh_hellscream_farseer_wolf_rider(Creature* creature) : npc_garrosh_hellscream_orc_base(creature)
    {
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_INTERRUPT, false);
    }

    void Reset() override
    {
        npc_garrosh_hellscream_orc_base::Reset();
        me->SetMountDisplayId(50726);
        me->AddAura(SPELL_ANCESTRAL_FURY, me);
    }

protected:
    void ScheduleFightEvents(bool resumed) override
    {
        _events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, resumed ? 2500ms : 7s);
        _events.ScheduleEvent(EVENT_ANCESTRAL_CHAIN_HEAL, resumed ? 25s : 10s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_CHAIN_LIGHTNING:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_CHAIN_LIGHTNING);
                _events.Repeat(2500ms);
                break;
            case EVENT_ANCESTRAL_CHAIN_HEAL:
                DoCastSelf(SPELL_ANCESTRAL_CHAIN_HEAL);
                _events.Repeat(25s);
                break;
            default:
                break;
        }
    }
};

// 71984 - Siege Engineer
struct npc_garrosh_hellscream_siege_engineer : public ScriptedAI
{
    npc_garrosh_hellscream_siege_engineer(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_ENGINEER)
            return;

        // Power Iron Star is a channel on the nearest Kor'kron Iron Star
        if (Creature* ironStar = me->FindNearestCreature(NPC_KORKRON_IRON_STAR, 60.0f))
            DoCast(ironStar, SPELL_POWER_IRON_STAR);
    }

    void AttackStart(Unit* /*victim*/) override { }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71985 - Kor'kron Iron Star
struct npc_garrosh_hellscream_korkron_iron_star : public ScriptedAI
{
    npc_garrosh_hellscream_korkron_iron_star(Creature* creature) : ScriptedAI(creature), _powered(false), _targetsTimer(1000),
        _warbringersHit(0)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        me->SetSheath(SHEATH_STATE_MELEE);
        SetCombatMovement(false);

        // The star rolls from its side of the room to the other: index 1 of the end points for the southern star
        _endPoint = me->GetPositionY() < -5640.0f ? 1 : 0;

        float orientation = Position::NormalizeOrientation(me->GetOrientation() + float(M_PI) / 2.0f);
        float angleSin = std::sin(orientation);
        float angleCos = std::cos(orientation);

        for (std::size_t i = 0; i < IronStarVertices.size(); ++i)
        {
            float x = IronStarVertices[i].first;
            float y = IronStarVertices[i].second;
            _vertices[i] = { x * angleCos - y * angleSin, y * angleCos + x * angleSin };
        }
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_POWER_IRON_STAR || _powered)
            return;

        _powered = true;

        if (HasAreaTriggerData(AT_IRON_STAR_IMPACT))
            me->AddAura(SPELL_IRON_STAR_IMPACT, me);
        if (HasAreaTriggerData(AT_IRON_STAR_IMPACT_2))
            me->AddAura(SPELL_IRON_STAR_IMPACT_2, me);

        me->GetMotionMaster()->MovePoint(POINT_IRON_STAR, KorkronIronStarEndPos[_endPoint], false);

        if (Creature* garrosh = GetGarrosh(me))
            if (garrosh->IsAIEnabled())
                garrosh->AI()->Talk(SAY_GARROSH_IRON_STAR);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_IRON_STAR)
            return;

        _powered = false;
        DoCastSelf(SPELL_EXPLODING_IRON_STAR, true);
        me->KillSelf();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _powered = false;
        me->DespawnOrUnsummon(3s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_powered)
            return;

        if (_targetsTimer > diff)
        {
            _targetsTimer -= diff;
            return;
        }

        _targetsTimer = 1000;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, IRON_STAR_DAMAGE_RANGE);
        for (Player* player : players)
            if (IsInPath(player))
                me->CastSpell(player, SPELL_IRON_STAR_IMPACT_PLAYER, true);

        DamageOrcs();
    }

private:
    bool IsInPath(WorldObject const* target) const
    {
        if (std::abs(target->GetPositionZ() - me->GetPositionZ()) > 1.0f)
            return false;

        // Point in polygon, by ray casting
        float testX = target->GetPositionX();
        float testY = target->GetPositionY();
        bool inside = false;

        for (std::size_t i = 0, j = _vertices.size() - 1; i < _vertices.size(); j = i++)
        {
            float xi = me->GetPositionX() + _vertices[i].first;
            float yi = me->GetPositionY() + _vertices[i].second;
            float xj = me->GetPositionX() + _vertices[j].first;
            float yj = me->GetPositionY() + _vertices[j].second;

            if ((yi > testY) != (yj > testY) && testX < (xj - xi) * (testY - yi) / (yj - yi) + xi)
                inside = !inside;
        }

        return inside;
    }

    void DamageOrcs()
    {
        std::list<Creature*> orcs;
        me->GetCreatureListWithEntryInGrid(orcs, NPC_KORKRON_WARBRINGER, IRON_STAR_DAMAGE_RANGE);
        me->GetCreatureListWithEntryInGrid(orcs, NPC_FARSEER_WOLF_RIDER, IRON_STAR_DAMAGE_RANGE);

        uint32 newWarbringers = 0;
        for (Creature* orc : orcs)
        {
            // Each orc is hit once by a star
            if (!orc->IsAlive() || !IsInPath(orc) || !_hitOrcs.insert(orc->GetGUID()).second)
                continue;

            if (orc->GetEntry() == NPC_KORKRON_WARBRINGER)
                ++newWarbringers;

            orc->CastSpell(orc, SPELL_IRON_STAR_IMPACT_CREATURE, true);
        }

        if (!newWarbringers)
            return;

        _warbringersHit += newWarbringers;
        if (Creature* garrosh = GetGarrosh(me))
            if (garrosh->IsAIEnabled())
                garrosh->AI()->SetData(DATA_IRON_STAR_WARBRINGERS, _warbringersHit);
    }

    bool _powered;
    uint32 _targetsTimer;
    uint32 _warbringersHit;
    std::size_t _endPoint;
    std::array<std::pair<float, float>, 4> _vertices;
    std::set<ObjectGuid> _hitOrcs;
};

// 72236 - Embodied Doubt, 72237 - Embodied Fear, 72238 - Embodied Despair
struct npc_garrosh_hellscream_embodied : public ScriptedAI
{
    npc_garrosh_hellscream_embodied(Creature* creature) : ScriptedAI(creature), _consumedSpellId(0)
    {
        switch (me->GetEntry())
        {
            case NPC_EMBODIED_DESPAIR:
                _consumedSpellId = SPELL_CONSUMED_HOPE;
                break;
            case NPC_EMBODIED_DOUBT:
                _consumedSpellId = SPELL_CONSUMED_FAITH;
                break;
            case NPC_EMBODIED_FEAR:
                _consumedSpellId = SPELL_CONSUMED_COURAGE;
                break;
            default:
                break;
        }
    }

    void Reset() override
    {
        _events.Reset();

        me->AddAura(SPELL_REDUCE_CRITICAL_STRIKE_CHANCE, me);
        if (_consumedSpellId)
            me->AddAura(_consumedSpellId, me);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        switch (me->GetEntry())
        {
            case NPC_EMBODIED_DOUBT:
                _events.ScheduleEvent(EVENT_EMBODIED_SPELL, 5s, 8s);
                if (IsHeroicMode(me))
                    _events.ScheduleEvent(EVENT_EMBODIED_DOUBT_MYTHIC, 5s, 7s);
                break;
            case NPC_EMBODIED_DESPAIR:
                _events.ScheduleEvent(EVENT_EMBODIED_SPELL, 5s, 8s);
                // The two Despairs are pulled together
                for (Creature* despair : GetOtherDespairs())
                    if (!despair->IsEngaged())
                        DoZoneInCombat(despair);
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();

        if (me->GetEntry() != NPC_EMBODIED_DESPAIR || !IsHeroicMode(me))
            return;

        for (Creature* despair : GetOtherDespairs())
        {
            despair->AttackStop();
            despair->StopMoving();
            despair->CastSpell(despair, SPELL_ULTIMATE_DESPAIR);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_EMBODIED_SPELL:
                    DoCastVictim(me->GetEntry() == NPC_EMBODIED_DESPAIR ? SPELL_EMBODIED_DESPAIR : SPELL_EMBODIED_DOUBT);
                    _events.Repeat(12s, 15s);
                    break;
                case EVENT_EMBODIED_DOUBT_MYTHIC:
                    DoCastSelf(SPELL_EMBODIED_DOUBT_MYTHIC);
                    _events.Repeat(5s, 7s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    std::list<Creature*> GetOtherDespairs() const
    {
        std::list<Creature*> despairs;
        me->GetCreatureListWithEntryInGrid(despairs, NPC_EMBODIED_DESPAIR, 30.0f);
        despairs.remove_if([this](Creature const* despair) { return despair == me || !despair->IsAlive(); });
        return despairs;
    }

    EventMap _events;
    uint32 _consumedSpellId;
};

// 72272 - Minion of Y'Shaarj
struct npc_garrosh_hellscream_minion_of_yshaarj : public ScriptedAI
{
    npc_garrosh_hellscream_minion_of_yshaarj(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->AddAura(SPELL_ZERO_ENERGY, me);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, 100);
        me->SetPower(POWER_ENERGY, 0);

        DoCastSelf(SPELL_EMPOWERED, true);
    }

    void DamageDealt(Unit* /*victim*/, uint32& /*damage*/, DamageEffectType damageType) override
    {
        // Heroic and mythic: each melee hit fills the minion, Empowering Corruption at full energy
        if (damageType != DIRECT_DAMAGE || !IsHeroicMode(me))
            return;

        me->ModifyPower(POWER_ENERGY, 10);
        if (me->GetPower(POWER_ENERGY) < 100)
            return;

        DoCastAOE(SPELL_EMPOWERING_CORRUPTION, true);
        me->SetPower(POWER_ENERGY, 0);
    }
};

// 73262 - Gunship Small Cannon, 73258 - Gunship Main Cannon
struct npc_garrosh_hellscream_gunship_cannon : public ScriptedAI
{
    npc_garrosh_hellscream_gunship_cannon(Creature* creature) : ScriptedAI(creature)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        SetCombatMovement(false);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 73059 - Unstable Iron Star (heroic and mythic)
struct npc_garrosh_hellscream_unstable_iron_star : public ScriptedAI
{
    npc_garrosh_hellscream_unstable_iron_star(Creature* creature) : ScriptedAI(creature), _moving(false), _exploded(false),
        _fixateTimer(2000), _explodeCheckTimer(500)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
    }

    void Reset() override
    {
        if (HasAreaTriggerData(AT_UNSTABLE_IRON_STAR))
            me->AddAura(SPELL_UNSTABLE_IRON_STAR_AURA, me);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // In combat with the raid so that it can pick its targets
        if (Creature* garrosh = GetGarrosh(me))
            if (garrosh->IsInCombat())
                DoZoneInCombat();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_exploded)
            return;

        Creature* garrosh = GetGarrosh(me);
        if (!garrosh || !garrosh->IsInCombat())
        {
            _exploded = true;
            me->DespawnOrUnsummon();
            return;
        }

        if (_fixateTimer <= diff)
        {
            _fixateTimer = 12000;
            _moving = true;

            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true))
            {
                DoCast(target, SPELL_FIXATE, true);
                me->GetMotionMaster()->Clear();
                me->GetMotionMaster()->MoveFollow(target, 0.0f);
            }
        }
        else
            _fixateTimer -= diff;

        if (!_moving)
            return;

        if (_explodeCheckTimer > diff)
        {
            _explodeCheckTimer -= diff;
            return;
        }

        _explodeCheckTimer = 500;

        if (me->SelectNearestPlayer(5.0f))
            Explode(false);
        else if (garrosh->GetDistance(me) <= 5.0f)
            Explode(true);
    }

private:
    void Explode(bool hitGarrosh)
    {
        _exploded = true;

        me->StopMoving();
        me->GetMotionMaster()->Clear();

        DoCastAOE(SPELL_UNSTABLE_IRON_STAR_DMG, true);
        if (hitGarrosh)
            if (Creature* garrosh = GetGarrosh(me))
                DoCast(garrosh, SPELL_UNSTABLE_IRON_STAR_STUN, true);

        me->KillSelf();
        me->DespawnOrUnsummon(500ms);
    }

    bool _moving;
    bool _exploded;
    uint32 _fixateTimer;
    uint32 _explodeCheckTimer;
};

// 147831 - Attack Thrall
class spell_garrosh_hellscream_attack_thrall : public SpellScript
{
    void HandleKnockBack(SpellEffIndex effIndex)
    {
        // Thrall is thrown back to the middle of the room
        PreventHitDefaultEffect(effIndex);
        GetHitUnit()->GetMotionMaster()->MoveJump(ThrallKnockBackPos, 40.0f, 10.0f);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_garrosh_hellscream_attack_thrall::HandleKnockBack, EFFECT_0, SPELL_EFFECT_KNOCK_BACK);
    }
};

// 144745 - Desecrate
class spell_garrosh_hellscream_desecrate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DESECRATE_MISSILE, SPELL_EMPOWERED_DESECRATE_MISSILE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // One player, preferably at least 15 yards away
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });

        std::list<WorldObject*> farTargets;
        for (WorldObject* target : targets)
            if (GetCaster()->GetDistance(target) >= 15.0f)
                farTargets.push_back(target);

        if (!farTargets.empty())
            targets.swap(farTargets);

        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), caster->HasAura(SPELL_EMPOWERED_DESECRATE_AURA) ? SPELL_EMPOWERED_DESECRATE_MISSILE : SPELL_DESECRATE_MISSILE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garrosh_hellscream_desecrate::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_garrosh_hellscream_desecrate::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 144585 - Ancestral Fury
class spell_garrosh_hellscream_ancestral_fury : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        // Fury stacks when the Farseer's casts are interrupted
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->HasEffect(SPELL_EFFECT_INTERRUPT_CAST);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_garrosh_hellscream_ancestral_fury::CheckProc);
    }
};

// 144616 - Power Iron Star
class spell_garrosh_hellscream_power_iron_star : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // The channel has to be completed: killing the engineer saves the raid from the star
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Creature* ironStar = GetTarget()->ToCreature())
            if (ironStar->IsAIEnabled())
                ironStar->AI()->DoAction(ACTION_POWER_IRON_STAR);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_garrosh_hellscream_power_iron_star::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 144798 - Exploding Iron Star
class spell_garrosh_hellscream_exploding_iron_star : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        // Full damage next to the star, down to a fifth far away
        int32 maxDamage = GetHitDamage();
        int32 minDamage = maxDamage / 5;
        float dist = std::max(GetHitUnit()->GetDistance2d(GetCaster()), 1.0f);
        SetHitDamage(int32(minDamage + (maxDamage - minDamage) / dist));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_garrosh_hellscream_exploding_iron_star::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 144880, 144883, 144885 - Teleport (to the Red Crane, the Jade Serpent, the Terrace)
class spell_garrosh_hellscream_teleport_aoe : public SpellScript
{
public:
    explicit spell_garrosh_hellscream_teleport_aoe(uint32 teleportSpellId) : _teleportSpellId(teleportSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _teleportSpellId });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), _teleportSpellId, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garrosh_hellscream_teleport_aoe::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_garrosh_hellscream_teleport_aoe::HandleHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }

    uint32 _teleportSpellId;
};

// 144969 - Annihilate
class spell_garrosh_hellscream_annihilation : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target)
        {
            return !target->IsPlayer() || !caster->isInFront(target, float(M_PI) / 4.5f);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garrosh_hellscream_annihilation::FilterTargets, EFFECT_0,
            TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
    }
};

// 149032 - Consumed Hope
class spell_garrosh_hellscream_consumed_hope : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HOPE_MISSILE });
    }

    // Unlike Consumed Faith and Consumed Courage this aura only has a dummy effect: five Hope orbs on proc
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        for (uint8 i = 0; i < 5; ++i)
            GetTarget()->CastSpell(GetTarget(), SPELL_HOPE_MISSILE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_garrosh_hellscream_consumed_hope::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 144989 - Whirling Corruption
class spell_garrosh_hellscream_whirling_corruption_damage : public SpellScript
{
    static constexpr float MAX_DAMAGE_RANGE = 30.0f;

    void HandleCast()
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WHIRLING_CORRUPTION_ADDITIONAL_MISSILE, true);
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        // Full damage next to Garrosh, down to a quarter at 30 yards
        float dist = std::clamp(GetCaster()->GetDistance(GetHitUnit()), 1.0f, MAX_DAMAGE_RANGE);
        int32 damage = GetHitDamage();
        int32 minDamage = damage / 4;
        int32 reduced = damage - int32(dist * float(damage - minDamage) / MAX_DAMAGE_RANGE);
        SetHitDamage(std::max(reduced, minDamage));
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_garrosh_hellscream_whirling_corruption_damage::HandleCast);
        OnEffectHitTarget += SpellEffectFn(spell_garrosh_hellscream_whirling_corruption_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 145037 - Empowered Whirling Corruption
class spell_garrosh_hellscream_empowered_whirling_corruption : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // Every third tick (1.5 seconds) a missile spawns a Minion of Y'Shaarj
        if (aurEff->GetTickNumber() % 3 != 1)
            return;

        Creature* garrosh = GetTarget()->ToCreature();
        if (!garrosh || !garrosh->IsAIEnabled())
            return;

        if (Unit* target = garrosh->AI()->SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
            garrosh->CastSpell(target, SPELL_EMPOWERED_WHIRLING_CORRUPTION_MISSILE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_garrosh_hellscream_empowered_whirling_corruption::HandlePeriodic, EFFECT_0,
            SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 145065 - Touch of Y'Shaarj, 145171 - Empowered Touch of Y'Shaarj
class spell_garrosh_hellscream_touch_of_yshaarj : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Neither his victim nor a tank, nor someone already under his control
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target)
        {
            Player const* player = target->ToPlayer();
            return !player || player == caster->GetVictim() || IsTank(player) || player->IsCharmed();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garrosh_hellscream_touch_of_yshaarj::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 145065, 145071, 145171, 145175 - (Empowered) Touch of Y'Shaarj
class spell_garrosh_hellscream_touch_of_yshaarj_aura : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    // The mind-controlled player cannot be killed by the raid
    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* attacker = dmgInfo.GetAttacker();
        if (!attacker || !attacker->IsCharmedOwnedByPlayerOrPlayer())
            return;

        uint64 health = GetTarget()->GetHealth();
        uint32 damage = dmgInfo.GetDamage();

        if (health <= TOUCH_OF_YSHAARJ_MIN_HEALTH)
            absorbAmount = damage;
        else if (health - TOUCH_OF_YSHAARJ_MIN_HEALTH < damage)
            absorbAmount = uint32(damage - (health - TOUCH_OF_YSHAARJ_MIN_HEALTH));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_garrosh_hellscream_touch_of_yshaarj_aura::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_garrosh_hellscream_touch_of_yshaarj_aura::HandleAbsorb, EFFECT_0);
    }
};

// 145599 - Touch of Y'Shaarj (cast by a mind-controlled player on another)
class spell_garrosh_hellscream_touch_of_yshaarj_player : public SpellScript
{
    void HandleHit()
    {
        Player* target = GetHitPlayer();
        if (!target)
            return;

        if (Creature* garrosh = GetGarrosh(GetCaster()))
            garrosh->AddAura(garrosh->HasAura(SPELL_EMPOWERED_TOUCH_OF_YSHAARJ_AURA) ? SPELL_EMPOWERED_TOUCH_OF_YSHAARJ_SINGLE : SPELL_TOUCH_OF_YSHAARJ_SINGLE,
                target);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_garrosh_hellscream_touch_of_yshaarj_player::HandleHit);
    }
};

// 145195 - Empowered Gripping Despair
class spell_garrosh_hellscream_empowered_gripping_despair : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EXPLOSIVE_DESPAIR_DMG, SPELL_EXPLOSIVE_DESPAIR_DEBUFF });
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        // Explodes on the raid when it expires or is dispelled, not when the encounter clears it
        AuraRemoveMode mode = GetTargetApplication()->GetRemoveMode();
        if (mode != AURA_REMOVE_BY_EXPIRE && mode != AURA_REMOVE_BY_ENEMY_SPELL)
            return;

        Unit* target = GetTarget();

        CastSpellExtraArgs damageArgs(aurEff);
        damageArgs.AddSpellBP0(aurEff->GetAmount());
        target->CastSpell(target, SPELL_EXPLOSIVE_DESPAIR_DMG, damageArgs);

        CastSpellExtraArgs debuffArgs(aurEff);
        debuffArgs.AddSpellMod(SPELLVALUE_AURA_STACK, GetStackAmount());
        target->CastSpell(target, SPELL_EXPLOSIVE_DESPAIR_DEBUFF, debuffArgs);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_garrosh_hellscream_empowered_gripping_despair::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 147325 - Crushing Fear
class spell_garrosh_hellscream_crushing_fear : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_CRUSHING_FEAR_MISSILE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garrosh_hellscream_crushing_fear::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_garrosh_hellscream_crushing_fear::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 147011 - Manifest Rage
class spell_garrosh_hellscream_manifest_rage : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // A Manifestation of Rage lands 10 to 30 yards away every second
        Unit* caster = GetTarget();
        float dist = frand(10.0f, 30.0f);
        float angle = frand(0.0f, 2.0f * float(M_PI));
        Position dest(caster->GetPositionX() + dist * std::cos(angle), caster->GetPositionY() + dist * std::sin(angle), caster->GetPositionZ());
        caster->CastSpell(dest, SPELL_MANIFESTATION_OF_RAGE_MISSILE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_garrosh_hellscream_manifest_rage::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 147209 - Malice
class spell_garrosh_hellscream_malice : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Never on his victim
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target) { return target == caster->GetVictim(); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garrosh_hellscream_malice::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 147229 - Malice (periodic, around the player with Malice)
class spell_garrosh_hellscream_malice_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MALICIOUS_BLAST, SPELL_MALICIOUS_ENERGY });
    }

    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = uint32(targets.size());
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Creature* garrosh = GetGarrosh(GetCaster()))
            garrosh->CastSpell(GetHitUnit(), SPELL_MALICIOUS_BLAST, true);
    }

    void HandleAfterCast()
    {
        // Every missing player gives Garrosh energy (Malicious Energy)
        Unit* caster = GetCaster();
        uint32 needed = caster->GetMap()->Is25ManRaid() ? MALICE_TARGETS_25 : MALICE_TARGETS_10;
        for (uint32 i = _targetCount; i < needed; ++i)
            caster->CastSpell(caster, SPELL_MALICIOUS_ENERGY, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garrosh_hellscream_malice_aoe::CountTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_garrosh_hellscream_malice_aoe::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_garrosh_hellscream_malice_aoe::HandleAfterCast);
    }

    uint32 _targetCount = 0;
};

// 147120 - Call Bombardment
class spell_garrosh_hellscream_call_bombardment : public AuraScript
{
    void HandleClumpCheck(AuraEffect const* /*aurEff*/)
    {
        // Garrosh looks for a group of players himself instead of the Clump Check summon
        PreventDefaultAction();

        if (Creature* garrosh = GetTarget()->ToCreature())
            if (garrosh->IsAIEnabled())
                garrosh->AI()->DoAction(ACTION_CLUMP_CHECK);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_garrosh_hellscream_call_bombardment::HandleClumpCheck, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 147132 - Bombardment
class spell_garrosh_hellscream_bombardment : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_BOMBARDMENT_MISSILE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garrosh_hellscream_bombardment::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_garrosh_hellscream_bombardment::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 147053 - Fire Iron Star
class spell_garrosh_hellscream_fire_iron_star : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The gunship's main cannon fires at the Clump
        targets.remove_if([](WorldObject const* target) { return target->GetEntry() != NPC_GUNSHIP_MAIN_CANNON; });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetCaster(), SPELL_FIRE_UNSTABLE_IRON_STAR_MISSILE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_garrosh_hellscream_fire_iron_star::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_garrosh_hellscream_fire_iron_star::HandleHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 149003 - Hope, 148992 - Faith, 148982 - Courage (areatriggers 1350, 1349, 1347): the orb is taken by the first player
struct at_garrosh_hellscream_embodied_orb : public AreaTriggerAI
{
    explicit at_garrosh_hellscream_embodied_orb(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        uint32 auraId = GetOrbAura();
        if (!auraId || !unit->IsPlayer() || at->GetDuration() <= 0 || unit->HasAura(auraId))
            return;

        unit->CastSpell(unit, auraId, true);
        at->SetDuration(0);
    }

private:
    uint32 GetOrbAura() const
    {
        switch (at->GetSpellId())
        {
            case 149003:
                return SPELL_HOPE_AURA;
            case 148992:
                return SPELL_FAITH_AURA;
            case 148982:
                return SPELL_COURAGE_AURA;
            default:
                return 0;
        }
    }
};

// 144760 - Desecrated Weapon, 144818 - Empowered Desecrated Weapon (areatriggers 1091, 1093)
struct at_garrosh_hellscream_desecrated : public AreaTriggerAI
{
    explicit at_garrosh_hellscream_desecrated(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        if (Unit* caster = at->GetCaster())
            caster->AddAura(GetDamageAura(caster), unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            unit->RemoveAurasDueToSpell(GetDamageAura(caster), caster->GetGUID());
    }

private:
    static uint32 GetDamageAura(Unit const* caster)
    {
        return caster->GetEntry() == NPC_EMPOWERED_DESECRATED_WEAPON ? SPELL_DESECRATED_DMG_2 : SPELL_DESECRATED_DMG;
    }
};

// 147135 - Bombardment (areatrigger 1275)
struct at_garrosh_hellscream_bombardment : public AreaTriggerAI
{
    explicit at_garrosh_hellscream_bombardment(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        if (Unit* caster = at->GetCaster())
            caster->AddAura(SPELL_NAPALM, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_NAPALM);
    }
};

// 9374 - Garrosh Hellscream's room: Thrall's intro
class at_garrosh_hellscream_intro : public AreaTriggerScript
{
public:
    at_garrosh_hellscream_intro() : AreaTriggerScript("at_garrosh_hellscream_intro") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        InstanceScript* instance = player->GetInstanceScript();
        if (!instance || instance->GetBossState(DATA_GARROSH_HELLSCREAM) == DONE || instance->GetData(DATA_GARROSH_HELLSCREAM_INTRO) == DONE)
            return true;

        instance->SetData(DATA_GARROSH_HELLSCREAM_INTRO, DONE);
        return true;
    }
};

void AddSC_boss_garrosh_hellscream()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_garrosh_hellscream);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_thrall);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_heart_of_yshaarj);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_desecrated_weapon);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_korkron_warbringer);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_farseer_wolf_rider);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_siege_engineer);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_korkron_iron_star);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_embodied);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_minion_of_yshaarj);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_gunship_cannon);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_garrosh_hellscream_unstable_iron_star);

    RegisterSpellScript(spell_garrosh_hellscream_attack_thrall);
    RegisterSpellScript(spell_garrosh_hellscream_desecrate);
    RegisterSpellScript(spell_garrosh_hellscream_ancestral_fury);
    RegisterSpellScript(spell_garrosh_hellscream_power_iron_star);
    RegisterSpellScript(spell_garrosh_hellscream_exploding_iron_star);
    RegisterSpellScriptWithArgs(spell_garrosh_hellscream_teleport_aoe, "spell_garrosh_hellscream_teleport_red_crane_aoe", SPELL_TELEPORT_RED_CRANE);
    RegisterSpellScriptWithArgs(spell_garrosh_hellscream_teleport_aoe, "spell_garrosh_hellscream_teleport_jade_serpent_aoe", SPELL_TELEPORT_JADE_SERPENT);
    RegisterSpellScriptWithArgs(spell_garrosh_hellscream_teleport_aoe, "spell_garrosh_hellscream_teleport_terrace_aoe", SPELL_TELEPORT_TERRACE);
    RegisterSpellScript(spell_garrosh_hellscream_annihilation);
    RegisterSpellScript(spell_garrosh_hellscream_consumed_hope);
    RegisterSpellScript(spell_garrosh_hellscream_whirling_corruption_damage);
    RegisterSpellScript(spell_garrosh_hellscream_empowered_whirling_corruption);
    RegisterSpellScript(spell_garrosh_hellscream_touch_of_yshaarj);
    RegisterSpellScript(spell_garrosh_hellscream_touch_of_yshaarj_aura);
    RegisterSpellScript(spell_garrosh_hellscream_touch_of_yshaarj_player);
    RegisterSpellScript(spell_garrosh_hellscream_empowered_gripping_despair);
    RegisterSpellScript(spell_garrosh_hellscream_crushing_fear);
    RegisterSpellScript(spell_garrosh_hellscream_manifest_rage);
    RegisterSpellScript(spell_garrosh_hellscream_malice);
    RegisterSpellScript(spell_garrosh_hellscream_malice_aoe);
    RegisterSpellScript(spell_garrosh_hellscream_call_bombardment);
    RegisterSpellScript(spell_garrosh_hellscream_bombardment);
    RegisterSpellScript(spell_garrosh_hellscream_fire_iron_star);

    RegisterAreaTriggerAI(at_garrosh_hellscream_embodied_orb);
    RegisterAreaTriggerAI(at_garrosh_hellscream_desecrated);
    RegisterAreaTriggerAI(at_garrosh_hellscream_bombardment);

    new at_garrosh_hellscream_intro();
}
