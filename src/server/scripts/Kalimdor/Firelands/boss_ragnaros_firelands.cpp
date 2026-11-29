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
#include "firelands.h"
#include "DynamicObject.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Containers.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace RagnarosFirelands
{
enum Texts
{
    SAY_INTRO               = 0,
    SAY_SLAY                = 1,
    SAY_INTERMISSION_1      = 2,
    SAY_INTERMISSION_2      = 3,
    SAY_DEFEAT              = 4,
    SAY_SULFURAS_SMASH      = 5,
    SAY_SUBMERGE_HEROIC     = 6,
    SAY_EMERGE_HEROIC       = 7,
    SAY_BREAK_FREE          = 8,
    EMOTE_EMPOWER_SULFURAS  = 9,
    EMOTE_DREADFLAME        = 10,
    SAY_DEATH_HEROIC        = 11,

    // Cenarius
    SAY_CENARIUS_DRAW_OUT   = 0,

    // Malfurion Stormrage
    SAY_MALFURION_BOUND     = 0,

    // Archdruids, after the heroic kill
    SAY_OUTRO_1             = 1,
    SAY_OUTRO_2             = 2,
    SAY_OUTRO_3             = 3
};

enum Spells
{
    // Ragnaros
    SPELL_SUBMERGE_SELF             = 100312, // before the intro
    SPELL_BASE_VISUAL               = 98860,
    SPELL_BURNING_WOUND             = 99401,
    SPELL_WRATH_OF_RAGNAROS         = 98263,
    SPELL_HAND_OF_RAGNAROS          = 98237,
    SPELL_MAGMA_TRAP                = 98164,
    SPELL_MAGMA_BLAST               = 98313,
    SPELL_SULFURAS_SMASH            = 98710,
    SPELL_SPLITTING_BLOW_SOUTH      = 98951,
    SPELL_SUBMERGE                  = 98982,
    SPELL_INVOKE_SONS               = 99050,
    SPELL_INVOKE_SONS_HIT           = 99051,
    SPELL_MOLTEN_SEED_MISSILE       = 98495,
    SPELL_LIVING_METEOR             = 99268,
    SPELL_RAGE_OF_RAGNAROS          = 101110, // Heart of Flame quest
    SPELL_HEART_OF_RAGNAROS         = 101125,
    SPELL_BERSERK                   = 47008,

    // Sulfuras Smash trigger and lava waves
    SPELL_LAVA_POOL                 = 98712,
    SPELL_LAVA_WAVE                 = 98873,
    SPELL_LAVA_WAVE_SUMMON_NORTH    = 98874,
    SPELL_LAVA_WAVE_SUMMON_EAST     = 98875,
    SPELL_LAVA_WAVE_SUMMON_WEST     = 98876,

    // Magma Trap
    SPELL_MAGMA_TRAP_VISUAL         = 98179,
    SPELL_MAGMA_TRAP_ERUPTION       = 98175,
    SPELL_MAGMA_TRAP_VULNERABILITY  = 100238,

    // Sulfuras, Hand of Ragnaros and Sons of Flame
    SPELL_SULFURAS_AURA             = 100456,
    SPELL_BURNING_SPEED             = 99414,
    SPELL_SUPERNOVA                 = 99112,
    SPELL_PRESPAWN_VISUAL           = 98983,
    SPELL_HIT_ME                    = 100446,

    // Engulfing Flames
    SPELL_ENGULFING_FLAMES_NEAR     = 99216,
    SPELL_ENGULFING_FLAMES_MIDDLE   = 99217,
    SPELL_ENGULFING_FLAMES_FAR      = 99218,
    SPELL_ENGULFING_FLAMES_PERIODIC = 99225,

    // Molten Seed and Molten Elemental
    SPELL_MOLTEN_INFERNO            = 98518,

    // Lava Scion and Blazing Heat
    SPELL_BLAZING_HEAT              = 100460,
    SPELL_BLAZING_HEAT_SUMMON       = 99129,
    SPELL_BLAZING_HEAT_AURA         = 99128,

    // Living Meteor
    SPELL_METEOR_IMPACT             = 99287,
    SPELL_COMBUSTIBLE               = 99296,
    SPELL_LIVING_METEOR_SPEED       = 100278,
    SPELL_LIVING_METEOR_SPEED_BUFF  = 100277,
    SPELL_FLAMING_FIXATE            = 99849,

    // Heroic: Ragnaros leaves the lava
    SPELL_LEGS_HEAL                 = 100346,
    SPELL_TRANSFORM                 = 100420,
    SPELL_SUPERHEATED               = 100593,
    SPELL_SUPERHEATED_DAMAGE        = 100594,
    SPELL_EMPOWER_SULFURAS          = 100604,
    SPELL_DREADFLAME_SUMMON_CONTROL = 100679,
    SPELL_DREADFLAME_MISSILE        = 100675,

    // Archdruids
    SPELL_DRAW_OUT_FIRELORD_MALFURION = 100342,
    SPELL_DRAW_OUT_FIRELORD_HAMUUL  = 100344,
    SPELL_DRAW_OUT_FIRELORD_CENARIUS = 100345,
    SPELL_TRANSFORM_MALFURION       = 100310,
    SPELL_TRANSFORM_HAMUUL          = 100311,
    SPELL_CLOUDBURST_MISSILE        = 100714,
    SPELL_ENTRAPPING_ROOTS_MISSILE  = 100646,
    SPELL_BREADTH_OF_FROST_MISSILE  = 100479,
    SPELL_BREADTH_OF_FROST_AURA     = 100503,

    // Dreadflame and Cloudburst
    SPELL_DREADFLAME_AREA           = 100692,
    SPELL_DREADFLAME_DAMAGE         = 100941,
    SPELL_DELUGE                    = 100713,
    SPELL_DELUGE_EXTINGUISH         = 100757,
    SPELL_CLOUDBURST_VISUAL         = 100758
};

enum Events
{
    // Ragnaros
    EVENT_SULFURAS_SMASH = 1,
    EVENT_SULFURAS_SMASH_CAST,
    EVENT_RESUME_ATTACK,
    EVENT_WRATH_OF_RAGNAROS,
    EVENT_HAND_OF_RAGNAROS,
    EVENT_MAGMA_TRAP,
    EVENT_MAGMA_BLAST,
    EVENT_RAGE_OF_RAGNAROS,
    EVENT_SUBMERGE,
    EVENT_END_INTERMISSION,
    EVENT_ENGULFING_FLAMES,
    EVENT_MOLTEN_SEED,
    EVENT_LIVING_METEOR,
    EVENT_BERSERK,
    EVENT_DEFEATED,
    EVENT_HEROIC_SUBMERGE,
    EVENT_LEGS_HEAL,
    EVENT_FACE_HOME,
    EVENT_EMERGE_HEROIC,
    EVENT_TALK_EMERGE_HEROIC,
    EVENT_BREAK_FREE,
    EVENT_ENGAGE_HEROIC,
    EVENT_SUPERHEATED,
    EVENT_ENTRAPPING_ROOTS,
    EVENT_EMPOWER_SULFURAS,
    EVENT_DREADFLAME,
    EVENT_BREADTH_OF_FROST,

    // Adds
    EVENT_DESPAWN,
    EVENT_LAVA_WAVES,
    EVENT_ARM_TRAP,
    EVENT_EMERGE,
    EVENT_CHECK_SULFURAS,
    EVENT_ENGULF,
    EVENT_MOLTEN_INFERNO,
    EVENT_BLAZING_HEAT,
    EVENT_NEW_TARGET,
    EVENT_COMBUSTIBLE,
    EVENT_CHECK_IMPACT,

    // Archdruids
    EVENT_TRANSFORM,
    EVENT_TALK_DRAW_OUT,
    EVENT_DRAW_OUT_FIRELORD,
    EVENT_SAY_BOUND,
    EVENT_CLOUDBURST,
    EVENT_OUTRO_1,
    EVENT_OUTRO_2,
    EVENT_OUTRO_3,

    // Dreadflame
    EVENT_DREADFLAME_SPREAD,
    EVENT_DREADFLAME_CHECK
};

enum Actions
{
    ACTION_ARCHDRUIDS_ARRIVED   = 1,
    ACTION_RAGNAROS_KILLED      = 2,

    DATA_DREADFLAME_SPAWN       = 1
};

enum Creatures
{
    NPC_SULFURAS_SMASH_TRIGGER  = 53266,
    NPC_BLAZING_HEAT            = 53473,

    // Heroic phase 4 (the archdruids that bind Ragnaros)
    NPC_HEROIC_MALFURION        = 53875,
    NPC_HEROIC_HAMUUL           = 53876
};

enum Phases
{
    PHASE_ONE = 1,
    PHASE_INTERMISSION_1,
    PHASE_TWO,
    PHASE_INTERMISSION_2,
    PHASE_THREE,
    PHASE_DEFEATED,
    PHASE_HEROIC_INTRO,
    PHASE_FOUR
};

uint8 constexpr EngulfingFlamesMaxCount = 18;
uint8 constexpr SonsOfFlameCount = 8;

// Engulfing Flames: near, middle and far rows of the platform
Position const EngulfingFlamesPos[3][EngulfingFlamesMaxCount] =
{
    {
        { 1046.256f, -110.471f, 55.804f, 4.893f }, { 1053.341f, -7.916f, 55.781f, 6.141f }, { 1030.295f, -9.514f, 55.803f, 5.601f },
        { 1017.908f, -23.645f, 55.791f, 5.766f }, { 1009.825f, -40.884f, 55.774f, 5.984f }, { 1003.884f, -59.484f, 55.765f, 0.018f },
        { 1009.150f, -78.064f, 55.770f, 0.147f }, { 1019.707f, -95.570f, 55.809f, 0.300f }, { 1029.262f, -113.527f, 55.802f, 0.756f }
    },
    {
        { 1076.27f, -99.7064f, 55.3409f, 1.51573f }, { 1074.2f, -14.966f, 55.789f, 4.663f }, { 1057.85f, -15.04f, 55.782f, 4.963f },
        { 1040.76f, -23.403f, 55.924f, 5.343f }, { 1029.4f, -38.686f, 55.79f, 5.747f }, { 1025.55f, -57.613f, 55.779f, 6.175f },
        { 1029.92f, -76.6036f, 55.3567f, 0.384757f }, { 1038.03f, -93.194f, 55.923f, 0.393f }, { 1058.22f, -99.8895f, 55.3427f, 1.22513f }
    },
    {
        { 1040.5f, 2.655f, 55.802f, 5.391f }, { 1030.8f, -10.481f, 55.802f, 5.635f }, { 1015.16f, -22.79f, 55.794f, 5.679f },
        { 1002.33f, -38.069f, 55.79f, 5.989f }, { 999.63f, -57.194f, 55.797f, 6.228f }, { 1001.68f, -76.356f, 55.786f, 0.271f },
        { 1012.75f, -93.56f, 55.796f, 0.409f }, { 1035.38f, -124.228f, 55.803f, 1.361f }, { 1028.33f, -105.794f, 55.802f, 0.615f },
        { 1025.5f, 2.655f, 55.802f, 5.391f }, { 1015.8f, -10.481f, 55.802f, 5.635f }, { 1000.16f, -22.79f, 55.794f, 5.679f },
        { 987.328f, -38.069f, 55.79f, 5.989f }, { 984.63f, -57.194f, 55.797f, 6.228f }, { 986.682f, -76.356f, 55.786f, 0.271f },
        { 997.749f, -93.56f, 55.796f, 0.409f }, { 1020.38f, -124.228f, 55.803f, 1.361f }, { 1013.34f, -105.794f, 55.802f, 0.615f }
    }
};

uint8 const EngulfingFlamesCount[3] = { 9, 9, 18 };
uint32 const EngulfingFlamesVisual[3] = { SPELL_ENGULFING_FLAMES_NEAR, SPELL_ENGULFING_FLAMES_MIDDLE, SPELL_ENGULFING_FLAMES_FAR };

// Splitting Blow: where Sulfuras lands (south, middle, north)
Position const SplittingBlowPos[3] =
{
    { 1039.649f, -88.337f, 55.781f, 4.18f },
    { 1028.017f, -58.241f, 55.781f, 3.12f },
    { 1039.866f, -28.044f, 55.781f, 2.21f }
};

// Sons of Flame, one set per Splitting Blow position. The sons nearest to the hammer are left out of each set.
Position const SonsOfFlamePos[3][SonsOfFlameCount] =
{
    {
        { 999.768f, -69.833f, 55.485f, 5.887f }, { 1057.177f, -103.765f, 55.342f, 2.330f }, { 1076.355f, -101.017f, 55.342f, 2.677f },
        { 999.505f, -45.725f, 55.476f, 5.435f }, { 1012.901f, -26.540f, 55.482f, 4.874f }, { 1037.587f, -13.490f, 55.555f, 4.658f },
        { 1055.858f, -11.348f, 55.346f, 3.927f }, { 1074.467f, -12.893f, 55.342f, 3.715f }
    },
    {
        { 1008.976f, -87.395f, 55.452f, 1.030f }, { 1037.130f, -101.037f, 55.544f, 2.130f }, { 1057.177f, -103.765f, 55.342f, 2.330f },
        { 1076.355f, -101.017f, 55.342f, 2.677f }, { 1012.901f, -26.540f, 55.482f, 4.874f }, { 1037.587f, -13.490f, 55.555f, 4.658f },
        { 1055.858f, -11.348f, 55.346f, 3.927f }, { 1074.467f, -12.893f, 55.342f, 3.715f }
    },
    {
        { 999.768f, -69.833f, 55.485f, 5.887f }, { 1008.976f, -87.395f, 55.452f, 1.030f }, { 1037.130f, -101.037f, 55.544f, 2.130f },
        { 1057.177f, -103.765f, 55.342f, 2.330f }, { 1076.355f, -101.017f, 55.342f, 2.677f }, { 999.505f, -45.725f, 55.476f, 5.435f },
        { 1055.858f, -11.348f, 55.346f, 3.927f }, { 1074.467f, -12.893f, 55.342f, 3.715f }
    }
};

Position const LavaScionPos[2] =
{
    { 980.100f, -30.100f, 55.100f, 4.57f },
    { 980.100f, -80.100f, 55.100f, 1.42f }
};

Position const CacheOfTheFirelordPos = { 1016.043f, -57.436f, 55.333f, 3.151f };

// Heroic: Malfurion, Cenarius and Hamuul arrive at the entrance side of the platform
Position const ArchdruidPos[3] =
{
    { 985.100f, -59.000f, 55.800f, 6.20f }, // Malfurion Stormrage
    { 990.000f, -78.000f, 55.800f, 0.15f }, // Cenarius
    { 975.000f, -40.000f, 55.800f, 5.40f }  // Archdruid Hamuul Runetotem
};

uint32 const ArchdruidEntries[3] = { NPC_HEROIC_MALFURION, NPC_CENARIUS, NPC_HEROIC_HAMUUL };

float constexpr PlatformZ = 55.8f;
uint32 constexpr ItemEmpoweredSulfuras = 71036;
float constexpr DreadflameSpacing = 5.0f;
std::size_t constexpr DreadflameMaxCount = 400;

// The Engulfing Flames rows cover the whole platform, so they double as the reference points for "on the platform"
bool IsOnPlatform(Position const& pos)
{
    for (uint8 row = 0; row < 3; ++row)
        for (uint8 i = 0; i < EngulfingFlamesCount[row]; ++i)
            if (EngulfingFlamesPos[row][i].GetExactDist2d(pos) < 15.0f)
                return true;
    return false;
}

Position GetRandomPlatformPosition()
{
    uint8 row = urand(0, 2);
    Position pos = EngulfingFlamesPos[row][urand(0, EngulfingFlamesCount[row] - 1)];
    float angle = frand(0.0f, 2.0f * float(M_PI));
    float dist = frand(0.0f, 4.0f);
    pos.Relocate(pos.GetPositionX() + dist * std::cos(angle), pos.GetPositionY() + dist * std::sin(angle), PlatformZ);
    return pos;
}

// 52409 - Ragnaros
struct boss_ragnaros_firelands : public firelands_bossAI
{
    boss_ragnaros_firelands(Creature* creature) : firelands_bossAI(creature, DATA_RAGNAROS)
    {
        SetCombatMovement(false);
        me->setActive(true);
    }

    void Reset() override
    {
        _Reset();
        _phase = 0;
        _sonsLeft = 0;
        _questHolderPresent = false;
        _dreadflameTick = 0;
        DespawnArchdruids();
        SetCombatMovement(false);
        if (GameObject* platform = instance->GetGameObject(DATA_RAGNAROS_PLATFORM))
            platform->SetDestructibleState(GO_DESTRUCTIBLE_INTACT, nullptr, true);
        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->RemoveAurasDueToSpell(SPELL_SUBMERGE);
        DoCastSelf(_introDone ? SPELL_BASE_VISUAL : SPELL_SUBMERGE_SELF, true);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_introDone && who->IsPlayer() && me->IsWithinDistInMap(who, 40.0f))
        {
            _introDone = true;
            Talk(SAY_INTRO);
            me->RemoveAurasDueToSpell(SPELL_SUBMERGE_SELF);
            DoCastSelf(SPELL_BASE_VISUAL, true);
        }

        firelands_bossAI::MoveInLineOfSight(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        firelands_bossAI::JustEngagedWith(who);
        _introDone = true;
        me->RemoveAurasDueToSpell(SPELL_SUBMERGE_SELF);
        DoCastSelf(SPELL_BASE_VISUAL, true);
        DoCastSelf(SPELL_BURNING_WOUND, true);

        _phase = PHASE_ONE;
        events.ScheduleEvent(EVENT_BERSERK, 18min);
        events.ScheduleEvent(EVENT_RAGE_OF_RAGNAROS, 2500ms);
        events.ScheduleEvent(EVENT_SULFURAS_SMASH, 30s);
        events.ScheduleEvent(EVENT_WRATH_OF_RAGNAROS, 4500ms, 6s);
        events.ScheduleEvent(EVENT_HAND_OF_RAGNAROS, 24s);
        events.ScheduleEvent(EVENT_MAGMA_TRAP, 16s);
        events.ScheduleEvent(EVENT_MAGMA_BLAST, 5s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY, victim);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // He is never killed outright: at 10 percent he retreats into the lava and the encounter is won
        if (_phase == PHASE_DEFEATED)
        {
            damage = 0;
            return;
        }

        // Heroic: at 10 percent the archdruids drag him out of the lava, and he can only die in phase four
        if (IsHeroic())
        {
            if (_phase == PHASE_FOUR)
                return;

            if (damage >= me->GetHealth())
                damage = me->GetHealth() > 1 ? me->GetHealth() - 1 : 0;

            if (_phase == PHASE_THREE && me->HealthBelowPctDamaged(10, damage))
                StartHeroicPhase();
            return;
        }

        if (me->HealthBelowPctDamaged(10, damage))
        {
            damage = std::min<uint32>(damage, me->GetHealth() > 1 ? me->GetHealth() - 1 : 0);
            Defeated();
        }
    }

    void JustSummoned(Creature* summon) override
    {
        switch (summon->GetEntry())
        {
            // The archdruids stay for the outro, so the boss kill must not despawn them with the other summons
            case NPC_HEROIC_MALFURION:
            case NPC_CENARIUS:
            case NPC_HEROIC_HAMUUL:
                _archdruidGUIDs.push_back(summon->GetGUID());
                return;
            default:
                break;
        }

        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_DREADFLAME:
                _dreadflameControllerGUID = summon->GetGUID();
                break;
            case NPC_DREADFLAME_SPAWN:
                // Each Dreadflame missile leaves a spawn; the controller turns it into a fire patch
                if (Creature* controller = ObjectAccessor::GetCreature(*me, _dreadflameControllerGUID))
                    if (controller->IsAIEnabled())
                        controller->AI()->SetGUID(summon->GetGUID(), DATA_DREADFLAME_SPAWN);
                break;
            case NPC_ENTRAPPING_ROOTS:
                if (Creature* hamuul = GetArchdruid(NPC_HEROIC_HAMUUL))
                    hamuul->CastSpell(summon, SPELL_ENTRAPPING_ROOTS_MISSILE, false);
                break;
            case NPC_BREATH_OF_FROST:
                if (Creature* cenarius = GetArchdruid(NPC_CENARIUS))
                    cenarius->CastSpell(summon, SPELL_BREADTH_OF_FROST_MISSILE, false);
                break;
            case NPC_SON_OF_FLAME:
            case NPC_LAVA_SCION:
            case NPC_MOLTEN_ELEMENTAL:
            case NPC_LIVING_METEOR:
                if (me->IsEngaged())
                    DoZoneInCombat(summon);
                break;
            default:
                break;
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        summons.Despawn(summon);

        // The intermission ends early once every Son of Flame is gone
        if (summon->GetEntry() == NPC_SON_OF_FLAME && (_phase == PHASE_INTERMISSION_1 || _phase == PHASE_INTERMISSION_2) && _sonsLeft)
            if (!--_sonsLeft)
                events.RescheduleEvent(EVENT_END_INTERMISSION, 2s);
    }

    void JustDied(Unit* killer) override
    {
        firelands_bossAI::JustDied(killer);

        // Only the heroic kill reaches this point alive; the normal kill was already handled by Defeated()
        if (_phase != PHASE_FOUR)
            return;

        Talk(SAY_DEATH_HEROIC);
        me->RemoveDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
        CleanupHeroicPhase();
        me->SummonGameObject(GO_CACHE_OF_THE_FIRELORD_H, CacheOfTheFirelordPos,
            QuaternionData::fromEulerAnglesZYX(CacheOfTheFirelordPos.GetOrientation(), 0.0f, 0.0f), 7_days, GO_SUMMON_TIMED_DESPAWN);
        if (_questHolderPresent)
            me->SummonCreature(NPC_HEART_OF_RAGNAROS, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 150s);

        for (ObjectGuid const& guid : _archdruidGUIDs)
            if (Creature* archdruid = ObjectAccessor::GetCreature(*me, guid))
                if (archdruid->IsAIEnabled())
                    archdruid->AI()->DoAction(ACTION_RAGNAROS_KILLED);
        _archdruidGUIDs.clear();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_phase == PHASE_HEROIC_INTRO || _phase == PHASE_FOUR)
        {
            CleanupHeroicPhase();
            DespawnArchdruids();
        }

        firelands_bossAI::EnterEvadeMode(why);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && _phase != PHASE_INTERMISSION_1 && _phase != PHASE_INTERMISSION_2 && _phase != PHASE_DEFEATED
            && _phase != PHASE_HEROIC_INTRO)
            return;

        if (_phase == PHASE_ONE && me->HealthBelowPct(70))
            StartIntermission(PHASE_INTERMISSION_1);
        else if (_phase == PHASE_TWO && me->HealthBelowPct(40))
            StartIntermission(PHASE_INTERMISSION_2);

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                case EVENT_RAGE_OF_RAGNAROS:
                    // Heart of Flame: mark the players on the quest, they collect the heart afterwards
                    for (MapReference const& ref : me->GetMap()->GetPlayers())
                    {
                        Player* player = ref.GetSource();
                        if (player->GetQuestStatus(QUEST_HEART_OF_FLAME_A) == QUEST_STATUS_INCOMPLETE
                            || player->GetQuestStatus(QUEST_HEART_OF_FLAME_H) == QUEST_STATUS_INCOMPLETE)
                        {
                            if (!player->HasAura(SPELL_RAGE_OF_RAGNAROS))
                                player->CastSpell(player, SPELL_RAGE_OF_RAGNAROS, true);
                            _questHolderPresent = true;
                        }
                    }
                    break;
                case EVENT_SULFURAS_SMASH:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true))
                    {
                        Talk(SAY_SULFURAS_SMASH);
                        me->AttackStop();
                        Position pos = me->GetPosition();
                        me->MovePosition(pos, 60.0f, me->GetRelativeAngle(target));
                        pos.m_positionZ = 55.8f;
                        if (Creature* smash = me->SummonCreature(NPC_SULFURAS_SMASH_TRIGGER, pos, TEMPSUMMON_TIMED_DESPAWN, 8s))
                        {
                            _smashGUID = smash->GetGUID();
                            me->SetFacingToObject(smash);
                        }
                        events.ScheduleEvent(EVENT_SULFURAS_SMASH_CAST, 1500ms);
                    }
                    events.Repeat(_phase == PHASE_ONE ? 30s : 40s);
                    break;
                case EVENT_SULFURAS_SMASH_CAST:
                    // The missile lands on the trigger (conditions restrict the target to it)
                    if (Creature* smash = ObjectAccessor::GetCreature(*me, _smashGUID))
                    {
                        me->SetFacingToObject(smash);
                        DoCastSelf(SPELL_SULFURAS_SMASH);
                    }
                    events.ScheduleEvent(EVENT_RESUME_ATTACK, 3s);
                    break;
                case EVENT_RESUME_ATTACK:
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    break;
                case EVENT_WRATH_OF_RAGNAROS:
                {
                    std::list<Unit*> targets;
                    SelectTargetList(targets, Is25ManRaid() ? 3 : 1, SelectTargetMethod::Random, 0, 200.0f, true, false);
                    for (Unit* target : targets)
                        DoCast(target, SPELL_WRATH_OF_RAGNAROS);
                    events.Repeat(27s, 33s);
                    break;
                }
                case EVENT_HAND_OF_RAGNAROS:
                    DoCastSelf(SPELL_HAND_OF_RAGNAROS);
                    events.Repeat(23s, 28s);
                    break;
                case EVENT_MAGMA_TRAP:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true, false))
                        DoCast(target, SPELL_MAGMA_TRAP, true);
                    events.Repeat(23s, 29s);
                    break;
                case EVENT_MAGMA_BLAST:
                    // Nobody in melee range: the tank gets blasted. The reference checked a 1 yard range.
                    if (Unit* victim = me->GetVictim())
                        if (!me->IsWithinMeleeRange(victim))
                            DoCast(victim, SPELL_MAGMA_BLAST);
                    events.Repeat(4s, 5s);
                    break;
                case EVENT_SUBMERGE:
                    DoCastSelf(SPELL_SUBMERGE, true);
                    break;
                case EVENT_END_INTERMISSION:
                    EndIntermission();
                    break;
                case EVENT_ENGULFING_FLAMES:
                {
                    uint8 row = urand(0, 2);
                    for (uint8 i = 0; i < EngulfingFlamesCount[row]; ++i)
                        if (Creature* flames = me->SummonCreature(NPC_ENGULFING_FLAMES, EngulfingFlamesPos[row][i], TEMPSUMMON_TIMED_DESPAWN, 12s))
                            flames->CastSpell(flames, EngulfingFlamesVisual[row], true);
                    events.Repeat(_phase == PHASE_TWO ? 30s : 40s);
                    break;
                }
                case EVENT_MOLTEN_SEED:
                {
                    std::list<Unit*> targets;
                    SelectTargetList(targets, Is25ManRaid() ? 20 : 10, SelectTargetMethod::Random, 0, 200.0f, true);
                    for (Unit* target : targets)
                    {
                        DoCast(target, SPELL_MOLTEN_SEED_MISSILE, true);
                        me->SummonCreature(NPC_MOLTEN_SEED, target->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 12s);
                    }
                    events.Repeat(60s);
                    break;
                }
                case EVENT_LIVING_METEOR:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true, false))
                        DoCast(target, SPELL_LIVING_METEOR);
                    events.Repeat(45s);
                    break;
                case EVENT_DEFEATED:
                    // Unlootable corpse: the loot is in the Cache of the Firelord
                    me->KillSelf();
                    me->RemoveDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
                    break;
                case EVENT_HEROIC_SUBMERGE:
                    Talk(SAY_SUBMERGE_HEROIC);
                    DoCastSelf(SPELL_SUBMERGE_SELF, true);
                    for (ObjectGuid const& guid : _archdruidGUIDs)
                        if (Creature* archdruid = ObjectAccessor::GetCreature(*me, guid))
                            if (archdruid->IsAIEnabled())
                                archdruid->AI()->DoAction(ACTION_ARCHDRUIDS_ARRIVED);
                    events.ScheduleEvent(EVENT_LEGS_HEAL, 5500ms);
                    break;
                case EVENT_LEGS_HEAL:
                {
                    // He rises on his legs: healed, new model, standing on the platform
                    DoCastSelf(SPELL_LEGS_HEAL, true);
                    DoCastSelf(SPELL_TRANSFORM, true);
                    Position dest = me->GetPosition();
                    dest.m_positionZ = 56.0f;
                    me->NearTeleportTo(dest);
                    events.ScheduleEvent(EVENT_FACE_HOME, 8s);
                    break;
                }
                case EVENT_FACE_HOME:
                    me->SetFacingTo(me->GetHomePosition().GetOrientation());
                    events.ScheduleEvent(EVENT_EMERGE_HEROIC, 500ms);
                    break;
                case EVENT_EMERGE_HEROIC:
                    if (GameObject* platform = instance->GetGameObject(DATA_RAGNAROS_PLATFORM))
                        platform->SetDestructibleState(GO_DESTRUCTIBLE_DAMAGED);
                    me->RemoveAurasDueToSpell(SPELL_SUBMERGE_SELF);
                    events.ScheduleEvent(EVENT_TALK_EMERGE_HEROIC, 3s);
                    break;
                case EVENT_TALK_EMERGE_HEROIC:
                    Talk(SAY_EMERGE_HEROIC);
                    for (uint32 spellId : { SPELL_DRAW_OUT_FIRELORD_MALFURION, SPELL_DRAW_OUT_FIRELORD_HAMUUL, SPELL_DRAW_OUT_FIRELORD_CENARIUS })
                        me->RemoveAurasDueToSpell(spellId);
                    events.ScheduleEvent(EVENT_BREAK_FREE, 10s);
                    break;
                case EVENT_BREAK_FREE:
                    if (GameObject* platform = instance->GetGameObject(DATA_RAGNAROS_PLATFORM))
                    {
                        platform->SetDestructibleState(GO_DESTRUCTIBLE_DESTROYED);
                        platform->EnableCollision(true); // players keep standing on it
                    }
                    Talk(SAY_BREAK_FREE);
                    DoCastSelf(SPELL_DREADFLAME_SUMMON_CONTROL, true);
                    me->SetDisableGravity(false);
                    _phase = PHASE_FOUR;
                    _dreadflameTick = 1;
                    events.ScheduleEvent(EVENT_ENGAGE_HEROIC, 5s);
                    events.ScheduleEvent(EVENT_SUPERHEATED, 5s);
                    events.ScheduleEvent(EVENT_BREADTH_OF_FROST, 6s);
                    events.ScheduleEvent(EVENT_DREADFLAME, 21s);
                    events.ScheduleEvent(EVENT_ENTRAPPING_ROOTS, 41s);
                    break;
                case EVENT_ENGAGE_HEROIC:
                    me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->SetReactState(REACT_AGGRESSIVE);
                    SetCombatMovement(true);
                    if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat, 0, 0.0f, true))
                        AttackStart(target);
                    break;
                case EVENT_SUPERHEATED:
                    DoCastSelf(SPELL_SUPERHEATED, true);
                    break;
                case EVENT_BREADTH_OF_FROST:
                    // Cenarius freezes a spot: standing in it clears Superheated, Living Meteors are frozen in it
                    me->SummonCreature(NPC_BREATH_OF_FROST, GetRandomPlatformPosition(), TEMPSUMMON_MANUAL_DESPAWN);
                    events.Repeat(46s);
                    break;
                case EVENT_ENTRAPPING_ROOTS:
                    // Hamuul plants roots: Ragnaros is stunned when he walks into them
                    me->SummonCreature(NPC_ENTRAPPING_ROOTS, GetRandomPlatformPosition(), TEMPSUMMON_MANUAL_DESPAWN);
                    events.ScheduleEvent(EVENT_EMPOWER_SULFURAS, 15s);
                    events.Repeat(55s);
                    break;
                case EVENT_EMPOWER_SULFURAS:
                    if (!me->HasUnitState(UNIT_STATE_STUNNED))
                    {
                        Talk(EMOTE_EMPOWER_SULFURAS);
                        DoCastSelf(SPELL_EMPOWER_SULFURAS);
                    }
                    break;
                case EVENT_DREADFLAME:
                {
                    // The casts come faster and faster: every 45 seconds at first, every 5 seconds in the end
                    uint8 count = Is25ManRaid() ? 5 : 2;
                    for (uint8 i = 0; i < count; ++i)
                        me->CastSpell(GetRandomPlatformPosition(), SPELL_DREADFLAME_MISSILE, true);
                    Talk(EMOTE_DREADFLAME);
                    uint32 nextTicks = 9 - std::min<uint32>(_dreadflameTick / 2, 8);
                    _dreadflameTick += nextTicks;
                    events.Repeat(Milliseconds(nextTicks * 5000));
                    break;
                }
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void StartIntermission(uint8 phase)
    {
        _phase = phase;
        Talk(phase == PHASE_INTERMISSION_1 ? SAY_INTERMISSION_1 : SAY_INTERMISSION_2);

        events.CancelEvent(EVENT_SULFURAS_SMASH);
        events.CancelEvent(EVENT_SULFURAS_SMASH_CAST);
        events.CancelEvent(EVENT_RESUME_ATTACK);
        events.CancelEvent(EVENT_WRATH_OF_RAGNAROS);
        events.CancelEvent(EVENT_HAND_OF_RAGNAROS);
        events.CancelEvent(EVENT_MAGMA_TRAP);
        events.CancelEvent(EVENT_MAGMA_BLAST);
        events.CancelEvent(EVENT_ENGULFING_FLAMES);
        events.CancelEvent(EVENT_MOLTEN_SEED);

        me->RemoveAurasDueToSpell(SPELL_BASE_VISUAL);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);

        // Sulfuras is driven into the platform, the Sons of Flame run to it
        uint8 side = urand(0, 2);
        if (Creature* splittingBlow = me->SummonCreature(NPC_SPLITTING_BLOW, SplittingBlowPos[side], TEMPSUMMON_TIMED_DESPAWN, 10s))
        {
            me->SetFacingToObject(splittingBlow);
            DoCast(splittingBlow, SPELL_SPLITTING_BLOW_SOUTH + side);
        }

        _sonsLeft = SonsOfFlameCount;
        for (uint8 i = 0; i < SonsOfFlameCount; ++i)
            if (Creature* son = me->SummonCreature(NPC_SON_OF_FLAME, SonsOfFlamePos[side][i], TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 57500ms))
                DoCast(son, SPELL_INVOKE_SONS, true);

        if (phase == PHASE_INTERMISSION_2)
            for (Position const& pos : LavaScionPos)
                me->SummonCreature(NPC_LAVA_SCION, pos, TEMPSUMMON_CORPSE_DESPAWN, 1s);

        events.ScheduleEvent(EVENT_SUBMERGE, 8s);
        events.ScheduleEvent(EVENT_END_INTERMISSION, 45s);
    }

    void EndIntermission()
    {
        if (_phase != PHASE_INTERMISSION_1 && _phase != PHASE_INTERMISSION_2)
            return;

        _phase = _phase == PHASE_INTERMISSION_1 ? PHASE_TWO : PHASE_THREE;
        _sonsLeft = 0;
        me->RemoveAurasDueToSpell(SPELL_SUBMERGE);
        DoCastSelf(SPELL_BASE_VISUAL, true);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetReactState(REACT_AGGRESSIVE);
        if (Unit* target = SelectTarget(SelectTargetMethod::MinDistance, 0, 80.0f, true))
            AttackStart(target);

        events.ScheduleEvent(EVENT_SULFURAS_SMASH, 15500ms);
        events.ScheduleEvent(EVENT_MAGMA_BLAST, 5s);
        if (_phase == PHASE_TWO)
        {
            events.ScheduleEvent(EVENT_ENGULFING_FLAMES, 30s);
            events.ScheduleEvent(EVENT_MOLTEN_SEED, 18500ms, 24s);
        }
        else
        {
            events.ScheduleEvent(EVENT_ENGULFING_FLAMES, 40s);
            events.ScheduleEvent(EVENT_LIVING_METEOR, 45s);
        }
    }

    void StartHeroicPhase()
    {
        _phase = PHASE_HEROIC_INTRO;
        Milliseconds berserk = events.GetTimeUntilEvent(EVENT_BERSERK);
        events.Reset();
        if (berserk > 0ms && berserk != Milliseconds::max())
            events.ScheduleEvent(EVENT_BERSERK, berserk);

        me->CastStop();
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);

        for (uint8 i = 0; i < 3; ++i)
            me->SummonCreature(ArchdruidEntries[i], ArchdruidPos[i], TEMPSUMMON_MANUAL_DESPAWN);

        events.ScheduleEvent(EVENT_HEROIC_SUBMERGE, 3s);
    }

    void CleanupHeroicPhase()
    {
        // Cloudbursts belong to Malfurion, the rest are Ragnaros' own summons
        std::list<Creature*> clouds;
        me->GetCreatureListWithEntryInGrid(clouds, NPC_CLOUDBURST, 250.0f);
        for (Creature* cloud : clouds)
            cloud->DespawnOrUnsummon();

        for (uint32 entry : { NPC_DREADFLAME, NPC_DREADFLAME_SPAWN, NPC_BREATH_OF_FROST, NPC_ENTRAPPING_ROOTS })
            summons.DespawnEntry(entry);

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DELUGE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SUPERHEATED_DAMAGE);
    }

    void DespawnArchdruids()
    {
        for (ObjectGuid const& guid : _archdruidGUIDs)
            if (Creature* archdruid = ObjectAccessor::GetCreature(*me, guid))
                archdruid->DespawnOrUnsummon();
        _archdruidGUIDs.clear();
    }

    Creature* GetArchdruid(uint32 entry) const
    {
        for (ObjectGuid const& guid : _archdruidGUIDs)
            if (Creature* archdruid = ObjectAccessor::GetCreature(*me, guid))
                if (archdruid->GetEntry() == entry)
                    return archdruid;
        return nullptr;
    }

    void Defeated()
    {
        _phase = PHASE_DEFEATED;
        Talk(SAY_DEFEAT);
        events.Reset();
        me->CastStop();
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->RemoveAllAuras();
        me->HandleEmoteCommand(EMOTE_ONESHOT_SUBMERGE);

        me->SummonGameObject(IsHeroic() ? GO_CACHE_OF_THE_FIRELORD_H : GO_CACHE_OF_THE_FIRELORD, CacheOfTheFirelordPos,
            QuaternionData::fromEulerAnglesZYX(CacheOfTheFirelordPos.GetOrientation(), 0.0f, 0.0f), 7_days, GO_SUMMON_TIMED_DESPAWN);
        if (_questHolderPresent)
            me->SummonCreature(NPC_HEART_OF_RAGNAROS, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 150s);

        events.ScheduleEvent(EVENT_DEFEATED, 2s);
    }

    ObjectGuid _smashGUID;
    ObjectGuid _dreadflameControllerGUID;
    GuidVector _archdruidGUIDs;
    uint32 _dreadflameTick = 0;
    uint8 _phase = 0;
    uint8 _sonsLeft = 0;
    bool _introDone = false;
    bool _questHolderPresent = false;
};

// Passive helper NPCs: no melee, no movement, no threat
struct npc_ragnaros_passive_helperAI : public ScriptedAI
{
    npc_ragnaros_passive_helperAI(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
            ExecuteEvent(eventId);
    }

    virtual void ExecuteEvent(uint32 /*eventId*/) { }

protected:
    EventMap _events;
};

// 53266 - Sulfuras Smash
struct npc_ragnaros_sulfuras_smash_trigger : public npc_ragnaros_passive_helperAI
{
    npc_ragnaros_sulfuras_smash_trigger(Creature* creature) : npc_ragnaros_passive_helperAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_LAVA_POOL, true);
        _events.ScheduleEvent(EVENT_LAVA_WAVES, 5s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_LAVA_WAVES)
            return;

        // Three lava waves roll out from the impact
        for (uint32 spellId : { SPELL_LAVA_WAVE_SUMMON_NORTH, SPELL_LAVA_WAVE_SUMMON_EAST, SPELL_LAVA_WAVE_SUMMON_WEST })
            DoCastSelf(spellId, true);
        me->RemoveAurasDueToSpell(SPELL_LAVA_POOL);
    }
};

// 53363 - Lava Wave
struct npc_ragnaros_lava_wave : public npc_ragnaros_passive_helperAI
{
    npc_ragnaros_lava_wave(Creature* creature) : npc_ragnaros_passive_helperAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_LAVA_WAVE, true);
        Position pos = me->GetPosition();
        me->MovePosition(pos, 200.0f, 0.0f);
        me->GetMotionMaster()->MovePoint(1, pos, false);
        _events.ScheduleEvent(EVENT_DESPAWN, 15s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == 1)
            me->DespawnOrUnsummon();
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId == EVENT_DESPAWN)
            me->DespawnOrUnsummon();
    }
};

// 53086 - Magma Trap
struct npc_ragnaros_magma_trap : public npc_ragnaros_passive_helperAI
{
    npc_ragnaros_magma_trap(Creature* creature) : npc_ragnaros_passive_helperAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_MAGMA_TRAP_VISUAL, true);
        _events.ScheduleEvent(EVENT_ARM_TRAP, 1s);
        _events.ScheduleEvent(EVENT_DESPAWN, 70s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_ARM_TRAP:
                // Stepping on it erupts it for the whole raid
                if (me->SelectNearestPlayer(5.0f))
                {
                    DoCastSelf(SPELL_MAGMA_TRAP_ERUPTION, true);
                    DoCastSelf(SPELL_MAGMA_TRAP_VULNERABILITY, true);
                    me->RemoveAurasDueToSpell(SPELL_MAGMA_TRAP_VISUAL);
                    me->DespawnOrUnsummon(1s);
                    _events.Reset();
                    break;
                }
                _events.Repeat(500ms);
                break;
            case EVENT_DESPAWN:
                me->DespawnOrUnsummon();
                break;
            default:
                break;
        }
    }
};

// 53393 - Splitting Blow
struct npc_ragnaros_splitting_blow : public npc_ragnaros_passive_helperAI
{
    npc_ragnaros_splitting_blow(Creature* creature) : npc_ragnaros_passive_helperAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        // Sulfuras stays in the platform for the whole intermission
        if (Creature* ragnaros = summoner->ToCreature())
            ragnaros->SummonCreature(NPC_SULFURAS, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 50s);
    }
};

// 53420 - Sulfuras, Hand of Ragnaros
struct npc_ragnaros_sulfuras : public npc_ragnaros_passive_helperAI
{
    npc_ragnaros_sulfuras(Creature* creature) : npc_ragnaros_passive_helperAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_SULFURAS_AURA, true);
    }
};

// 53140 - Son of Flame
struct npc_ragnaros_son_of_flame : public ScriptedAI
{
    npc_ragnaros_son_of_flame(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        DoCastSelf(SPELL_PRESPAWN_VISUAL, true);
        // Emerges when the Invoke Sons missile hits it, or after 20 seconds at the latest
        _events.ScheduleEvent(EVENT_EMERGE, 20s);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_INVOKE_SONS_HIT && !_emerged)
            _events.RescheduleEvent(EVENT_EMERGE, 100ms);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // Burning Speed: one stack per 5 percent of health above half, gone below half
        if (!_emerged)
            return;

        float pct = (float(me->GetHealth()) - float(damage)) * 100.0f / float(me->GetMaxHealth());
        if (pct <= 50.0f)
            me->RemoveAurasDueToSpell(SPELL_BURNING_SPEED);
        else if (Aura* speed = me->GetAura(SPELL_BURNING_SPEED))
            speed->SetStackAmount(uint8(std::ceil((pct - 50.0f) / 5.0f)));
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_EMERGE:
                    _emerged = true;
                    me->RemoveAurasDueToSpell(SPELL_PRESPAWN_VISUAL);
                    me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->SetUninteractible(false);
                    me->SetAuraStack(SPELL_BURNING_SPEED, me, 10);
                    DoCastSelf(SPELL_HIT_ME, true);
                    if (Creature* sulfuras = me->FindNearestCreature(NPC_SULFURAS, 150.0f))
                        me->GetMotionMaster()->MoveFollow(sulfuras, 0.0f, 0.0f);
                    _events.ScheduleEvent(EVENT_CHECK_SULFURAS, 500ms);
                    break;
                case EVENT_CHECK_SULFURAS:
                    // Reaching the hammer: Supernova on the whole raid
                    if (me->FindNearestCreature(NPC_SULFURAS, 3.0f))
                    {
                        DoCastSelf(SPELL_SUPERNOVA, true);
                        me->DespawnOrUnsummon(500ms);
                        break;
                    }
                    _events.Repeat(500ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _emerged = false;
};

// 53485 - Engulfing Flames
struct npc_ragnaros_engulfing_flames : public npc_ragnaros_passive_helperAI
{
    npc_ragnaros_engulfing_flames(Creature* creature) : npc_ragnaros_passive_helperAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // 3 seconds of warning (the cast time of 99172), then the flames burn for 8 seconds
        _events.ScheduleEvent(EVENT_ENGULF, 3s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId == EVENT_ENGULF)
            DoCastSelf(SPELL_ENGULFING_FLAMES_PERIODIC, true);
    }
};

// 53186 - Molten Seed Caster
struct npc_ragnaros_molten_seed : public npc_ragnaros_passive_helperAI
{
    npc_ragnaros_molten_seed(Creature* creature) : npc_ragnaros_passive_helperAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _summonerGUID = summoner->GetGUID();
        _events.ScheduleEvent(EVENT_MOLTEN_INFERNO, 10s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_MOLTEN_INFERNO)
            return;

        // The seed bursts and leaves a Molten Elemental. Summoned by Ragnaros so it despawns with the encounter.
        DoCastSelf(SPELL_MOLTEN_INFERNO, true);
        if (Creature* ragnaros = ObjectAccessor::GetCreature(*me, _summonerGUID))
            ragnaros->SummonCreature(NPC_MOLTEN_ELEMENTAL, me->GetPosition(), TEMPSUMMON_CORPSE_DESPAWN, 1s);
        me->DespawnOrUnsummon(1s);
    }

private:
    ObjectGuid _summonerGUID;
};

// 53189 - Molten Elemental
struct npc_ragnaros_molten_elemental : public ScriptedAI
{
    npc_ragnaros_molten_elemental(Creature* creature) : ScriptedAI(creature)
    {
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        // Picks one player and stays on it
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true))
        {
            ResetThreatList();
            AddThreat(target, 1000000.0f);
            AttackStart(target);
        }
    }
};

// 53231 - Lava Scion
struct npc_ragnaros_lava_scion : public ScriptedAI
{
    npc_ragnaros_lava_scion(Creature* creature) : ScriptedAI(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_BLAZING_HEAT, 12s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_BLAZING_HEAT)
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                DoCast(target, SPELL_BLAZING_HEAT);
            _events.ScheduleEvent(EVENT_BLAZING_HEAT, 15s, 25s);
        }
    }

private:
    EventMap _events;
};

// 53473 - Blazing Heat
struct npc_ragnaros_blazing_heat : public npc_ragnaros_passive_helperAI
{
    npc_ragnaros_blazing_heat(Creature* creature) : npc_ragnaros_passive_helperAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_BLAZING_HEAT_AURA, true);
    }
};

// 53500 - Living Meteor
struct npc_ragnaros_living_meteor : public ScriptedAI
{
    npc_ragnaros_living_meteor(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_LIVING_METEOR_SPEED, true);
        DoCastSelf(SPELL_COMBUSTIBLE, true);
        _events.ScheduleEvent(EVENT_NEW_TARGET, 2s);
        _events.ScheduleEvent(EVENT_CHECK_IMPACT, 3s);
    }

    void DamageTaken(Unit* attacker, uint32& /*damage*/, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!attacker || !me->HasAura(SPELL_COMBUSTIBLE))
            return;

        // Combustion (100249) is not in the 7.3.5 data: the knock back away from the attacker is done here
        me->RemoveAurasDueToSpell(SPELL_COMBUSTIBLE);
        me->RemoveAurasDueToSpell(SPELL_LIVING_METEOR_SPEED_BUFF);
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveKnockbackFrom(attacker->GetPosition(), 20.0f, 5.0f);
        _events.RescheduleEvent(EVENT_NEW_TARGET, 2s);
        _events.RescheduleEvent(EVENT_COMBUSTIBLE, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_NEW_TARGET:
                    ChaseNewTarget();
                    break;
                case EVENT_COMBUSTIBLE:
                    DoCastSelf(SPELL_COMBUSTIBLE, true);
                    break;
                case EVENT_CHECK_IMPACT:
                    if (me->SelectNearestPlayer(4.0f))
                        DoCastSelf(SPELL_METEOR_IMPACT, true);
                    _events.Repeat(2s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void ChaseNewTarget()
    {
        InstanceScript* instance = me->GetInstanceScript();
        Creature* ragnaros = instance ? instance->GetCreature(DATA_RAGNAROS) : nullptr;
        Unit* tank = ragnaros ? ragnaros->GetVictim() : nullptr;

        Unit* target = nullptr;
        if (ragnaros && ragnaros->IsAIEnabled())
            target = ragnaros->AI()->SelectTarget(SelectTargetMethod::Random, 0, [tank](Unit* unit) { return unit->IsPlayer() && unit != tank; });
        if (!target)
        {
            _events.ScheduleEvent(EVENT_NEW_TARGET, 2s);
            return;
        }

        DoCast(target, SPELL_FLAMING_FIXATE, true);
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveFollow(target, 0.0f, 0.0f);
    }

    EventMap _events;
};

// 54293 - Heart of Ragnaros
struct npc_ragnaros_heart_of_ragnaros : public npc_ragnaros_passive_helperAI
{
    npc_ragnaros_heart_of_ragnaros(Creature* creature) : npc_ragnaros_passive_helperAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_DESPAWN, 1s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_DESPAWN)
            return;

        // Heart of Flame: a player marked by Rage of Ragnaros picks up the heart
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 6.0f);
        for (Player* player : players)
        {
            if (!player->HasAura(SPELL_RAGE_OF_RAGNAROS))
                continue;

            player->RemoveAurasDueToSpell(SPELL_RAGE_OF_RAGNAROS);
            player->CastSpell(player, SPELL_HEART_OF_RAGNAROS, true);
        }
        _events.Repeat(1s);
    }
};

// 53875 - Malfurion Stormrage, 53872 - Cenarius, 53876 - Archdruid Hamuul Runetotem (heroic phase four)
struct npc_ragnaros_archdruid : public ScriptedAI
{
    npc_ragnaros_archdruid(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        me->setActive(true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // Malfurion and Hamuul arrive in their travel form
        if (me->GetEntry() != NPC_CENARIUS)
            _events.ScheduleEvent(EVENT_TRANSFORM, 1s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ARCHDRUIDS_ARRIVED:
                if (me->GetEntry() == NPC_CENARIUS)
                    _events.ScheduleEvent(EVENT_TALK_DRAW_OUT, 3600ms);
                _events.ScheduleEvent(EVENT_DRAW_OUT_FIRELORD, me->GetEntry() == NPC_HEROIC_HAMUUL ? 7s : (me->GetEntry() == NPC_HEROIC_MALFURION ? 8s : 9s));
                break;
            case ACTION_RAGNAROS_KILLED:
                _events.Reset();
                me->InterruptNonMeleeSpells(false);
                switch (me->GetEntry())
                {
                    case NPC_HEROIC_MALFURION:
                        _events.ScheduleEvent(EVENT_OUTRO_1, 5500ms);
                        _events.ScheduleEvent(EVENT_OUTRO_2, 12500ms);
                        break;
                    case NPC_HEROIC_HAMUUL:
                        _events.ScheduleEvent(EVENT_OUTRO_1, 32s);
                        break;
                    case NPC_CENARIUS:
                        _events.ScheduleEvent(EVENT_OUTRO_1, 9s);
                        _events.ScheduleEvent(EVENT_OUTRO_2, 18500ms);
                        _events.ScheduleEvent(EVENT_OUTRO_3, 45500ms);
                        break;
                    default:
                        break;
                }
                me->DespawnOrUnsummon(2min);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TRANSFORM:
                    DoCastSelf(me->GetEntry() == NPC_HEROIC_HAMUUL ? SPELL_TRANSFORM_HAMUUL : SPELL_TRANSFORM_MALFURION, true);
                    break;
                case EVENT_TALK_DRAW_OUT:
                    Talk(SAY_CENARIUS_DRAW_OUT);
                    break;
                case EVENT_DRAW_OUT_FIRELORD:
                    // The channel lands on Ragnaros through its spell conditions
                    if (me->GetEntry() == NPC_HEROIC_MALFURION)
                    {
                        DoCastAOE(SPELL_DRAW_OUT_FIRELORD_MALFURION);
                        _events.ScheduleEvent(EVENT_SAY_BOUND, 14s);
                        _events.ScheduleEvent(EVENT_CLOUDBURST, 27s);
                    }
                    else
                        DoCastAOE(me->GetEntry() == NPC_HEROIC_HAMUUL ? SPELL_DRAW_OUT_FIRELORD_HAMUUL : SPELL_DRAW_OUT_FIRELORD_CENARIUS);
                    break;
                case EVENT_SAY_BOUND:
                    Talk(SAY_MALFURION_BOUND);
                    break;
                case EVENT_CLOUDBURST:
                    // Clicking the cloud grants Deluge, which puts out Dreadflame
                    me->CastSpell(GetRandomPlatformPosition(), SPELL_CLOUDBURST_MISSILE, false);
                    break;
                case EVENT_OUTRO_1:
                    Talk(SAY_OUTRO_1);
                    break;
                case EVENT_OUTRO_2:
                    Talk(SAY_OUTRO_2);
                    break;
                case EVENT_OUTRO_3:
                    Talk(SAY_OUTRO_3);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 54127 - Dreadflame: owns every Dreadflame fire patch, spreads them, burns the players standing in them
struct npc_ragnaros_dreadflame : public npc_ragnaros_passive_helperAI
{
    npc_ragnaros_dreadflame(Creature* creature) : npc_ragnaros_passive_helperAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // Periods of the controller auras 100695 (spread) and 100696 (damage)
        _events.ScheduleEvent(EVENT_DREADFLAME_SPREAD, 3500ms);
        _events.ScheduleEvent(EVENT_DREADFLAME_CHECK, 250ms);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != DATA_DREADFLAME_SPAWN)
            return;

        if (Creature* spawn = ObjectAccessor::GetCreature(*me, guid))
        {
            Position pos = spawn->GetPosition();
            pos.m_positionZ = PlatformZ;
            AddFlame(pos);
            spawn->DespawnOrUnsummon();
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_DREADFLAME_SPREAD:
                Spread();
                _events.Repeat(3500ms);
                break;
            case EVENT_DREADFLAME_CHECK:
                CheckPlayers();
                _events.Repeat(250ms);
                break;
            default:
                break;
        }
    }

private:
    bool IsOccupied(Position const& pos) const
    {
        for (DynamicObject* flame : me->GetDynObjects(SPELL_DREADFLAME_AREA))
            if (flame->GetExactDist2d(pos) < DreadflameSpacing - 1.0f)
                return true;
        return false;
    }

    void AddFlame(Position const& pos)
    {
        if (me->GetDynObjects(SPELL_DREADFLAME_AREA).size() >= DreadflameMaxCount || IsOccupied(pos))
            return;

        me->CastSpell(pos, SPELL_DREADFLAME_AREA, true);
    }

    void Spread()
    {
        std::vector<DynamicObject*> flames = me->GetDynObjects(SPELL_DREADFLAME_AREA);
        if (flames.empty())
            return;

        // Every patch may grow one step along the grid, half as many new patches as there are now
        std::vector<Position> candidates;
        for (DynamicObject const* flame : flames)
        {
            for (std::pair<float, float> offset : { std::make_pair(DreadflameSpacing, 0.0f), std::make_pair(-DreadflameSpacing, 0.0f),
                std::make_pair(0.0f, DreadflameSpacing), std::make_pair(0.0f, -DreadflameSpacing) })
            {
                Position pos(flame->GetPositionX() + offset.first, flame->GetPositionY() + offset.second, PlatformZ);
                if (IsOnPlatform(pos) && !IsOccupied(pos))
                    candidates.push_back(pos);
            }
        }

        Trinity::Containers::RandomShuffle(candidates);
        std::size_t count = (flames.size() + 1) / 2;
        for (Position const& pos : candidates)
        {
            if (!count)
                break;

            if (IsOccupied(pos))
                continue;

            AddFlame(pos);
            --count;
        }
    }

    void CheckPlayers()
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (!player->IsAlive() || !player->HasAura(SPELL_DREADFLAME_AREA, me->GetGUID()))
                continue;

            if (!player->HasAura(SPELL_DELUGE))
            {
                me->CastSpell(player, SPELL_DREADFLAME_DAMAGE, true);
                continue;
            }

            // Deluge puts out the patches the player walks through
            for (DynamicObject* flame : me->GetDynObjects(SPELL_DREADFLAME_AREA))
            {
                if (flame->GetExactDist2d(player) > DreadflameSpacing / 2.0f)
                    continue;

                me->CastSpell(flame->GetPosition(), SPELL_DELUGE_EXTINGUISH, true);
                flame->Remove();
            }
        }
    }
};

// 53953 - Breadth of Frost
struct npc_ragnaros_breadth_of_frost : public ScriptedAI
{
    npc_ragnaros_breadth_of_frost(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        // The protection aura 100503 goes to the caster's allies; the template faction is hostile to players
        me->SetFaction(FACTION_FRIENDLY);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 54074 - Entrapping Roots
struct npc_ragnaros_entrapping_roots : public ScriptedAI
{
    npc_ragnaros_entrapping_roots(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 54147 - Cloudburst
struct npc_ragnaros_cloudburst : public ScriptedAI
{
    npc_ragnaros_cloudburst(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // No npc_spellclick_spells row: the number of clicks is limited here
        _clicksLeft = Is25ManRaid() ? 3 : 1;
        me->SetUninteractible(false);
        me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        DoCastSelf(SPELL_CLOUDBURST_VISUAL, true);
    }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        if (!_clicksLeft || !clicker->IsPlayer() || clicker->HasAura(SPELL_DELUGE) || !me->IsWithinDistInMap(clicker, 10.0f))
            return;

        clicker->CastSpell(clicker, SPELL_DELUGE, true);
        if (!--_clicksLeft)
            me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    uint8 _clicksLeft = 0;
};

// 100594 - Superheated: Breadth of Frost protects from it
class spell_ragnaros_superheated : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || unit->HasAura(SPELL_BREADTH_OF_FROST_AURA);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ragnaros_superheated::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ragnaros_superheated::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 100503 - Breadth of Frost: clears the Superheated stacks
class spell_ragnaros_breadth_of_frost : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUPERHEATED_DAMAGE });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->RemoveAurasDueToSpell(SPELL_SUPERHEATED_DAMAGE);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ragnaros_breadth_of_frost::HandleScript, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 100653 - Entrapping Roots: the roots are used up once they hold Ragnaros
class spell_ragnaros_entrapping_roots : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Creature* roots = Object::ToCreature(GetCaster()))
        {
            roots->RemoveAllAuras();
            roots->DespawnOrUnsummon(2500ms);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ragnaros_entrapping_roots::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 100628 - Empowered Sulfuras: Ragnaros wields the burning Sulfuras while it lasts
class spell_ragnaros_empowered_sulfuras : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->SetVirtualItem(0, ItemEmpoweredSulfuras);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* target = GetTarget()->ToCreature())
            target->LoadEquipment(1, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_ragnaros_empowered_sulfuras::HandleApply, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_ragnaros_empowered_sulfuras::HandleRemove,
            EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 99125 - Blazing Heat: every tick leaves a patch of Blazing Heat under the player
class spell_ragnaros_blazing_heat : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BLAZING_HEAT_SUMMON });
    }

    void HandleAfterCast()
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_BLAZING_HEAT_SUMMON, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_ragnaros_blazing_heat::HandleAfterCast);
    }
};

// 98518 - Molten Inferno: the damage drops with distance from the seed
class spell_ragnaros_molten_inferno : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        float constexpr maxDist = 100.0f;
        float distance = GetCaster()->GetExactDist2d(GetHitUnit());
        if (distance < maxDist)
            SetHitDamage(int32(GetHitDamage() * (1.0f - distance / maxDist)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ragnaros_molten_inferno::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};
} // namespace RagnarosFirelands

void AddSC_boss_ragnaros_firelands()
{
    using namespace RagnarosFirelands;
    RegisterFirelandsAI(boss_ragnaros_firelands);
    RegisterFirelandsAI(npc_ragnaros_sulfuras_smash_trigger);
    RegisterFirelandsAI(npc_ragnaros_lava_wave);
    RegisterFirelandsAI(npc_ragnaros_magma_trap);
    RegisterFirelandsAI(npc_ragnaros_splitting_blow);
    RegisterFirelandsAI(npc_ragnaros_sulfuras);
    RegisterFirelandsAI(npc_ragnaros_son_of_flame);
    RegisterFirelandsAI(npc_ragnaros_engulfing_flames);
    RegisterFirelandsAI(npc_ragnaros_molten_seed);
    RegisterFirelandsAI(npc_ragnaros_molten_elemental);
    RegisterFirelandsAI(npc_ragnaros_lava_scion);
    RegisterFirelandsAI(npc_ragnaros_blazing_heat);
    RegisterFirelandsAI(npc_ragnaros_living_meteor);
    RegisterFirelandsAI(npc_ragnaros_heart_of_ragnaros);
    RegisterSpellScript(spell_ragnaros_blazing_heat);
    RegisterSpellScript(spell_ragnaros_molten_inferno);
    RegisterFirelandsAI(npc_ragnaros_archdruid);
    RegisterFirelandsAI(npc_ragnaros_dreadflame);
    RegisterFirelandsAI(npc_ragnaros_breadth_of_frost);
    RegisterFirelandsAI(npc_ragnaros_entrapping_roots);
    RegisterFirelandsAI(npc_ragnaros_cloudburst);
    RegisterSpellScript(spell_ragnaros_superheated);
    RegisterSpellScript(spell_ragnaros_breadth_of_frost);
    RegisterSpellScript(spell_ragnaros_entrapping_roots);
    RegisterSpellScript(spell_ragnaros_empowered_sulfuras);
}
