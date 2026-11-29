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
#include "GameObject.h"
#include "InstanceScript.h"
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
    SAY_SULFURAS_SMASH      = 5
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
    SPELL_FLAMING_FIXATE            = 99849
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
    EVENT_CHECK_IMPACT
};

enum Creatures
{
    NPC_SULFURAS_SMASH_TRIGGER  = 53266,
    NPC_BLAZING_HEAT            = 53473
};

enum Phases
{
    PHASE_ONE = 1,
    PHASE_INTERMISSION_1,
    PHASE_TWO,
    PHASE_INTERMISSION_2,
    PHASE_THREE,
    PHASE_DEFEATED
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

        if (me->HealthBelowPctDamaged(10, damage))
        {
            damage = std::min<uint32>(damage, me->GetHealth() > 1 ? me->GetHealth() - 1 : 0);
            Defeated();
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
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

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && _phase != PHASE_INTERMISSION_1 && _phase != PHASE_INTERMISSION_2 && _phase != PHASE_DEFEATED)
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
}
