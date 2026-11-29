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
#include "blackwing_descent.h"
#include "CommonPredicates.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GridNotifiers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace BlackwingDescent::Maloriak
{
enum Spells
{
    // Maloriak
    SPELL_ARCANE_STORM                  = 77896,
    SPELL_REMEDY                        = 77912,
    SPELL_THROW_RED_BOTTLE              = 77925,
    SPELL_THROW_BLUE_BOTTLE             = 77932,
    SPELL_THROW_GREEN_BOTTLE            = 77937,
    SPELL_DRINK_RED_BOTTLE              = 88699,
    SPELL_DRINK_BLUE_BOTTLE             = 88700,
    SPELL_DRINK_BLACK_BOTTLE            = 92828,
    SPELL_FIRE_IMBUED                   = 78896,
    SPELL_FROST_IMBUED                  = 78895,
    SPELL_SHADOW_IMBUED                 = 92716,
    SPELL_SLIME_IMBUED                  = 92917,
    SPELL_THROW_RED_BOTTLE_TRIGGERED    = 77928,
    SPELL_THROW_BLUE_BOTTLE_TRIGGERED   = 77934,
    SPELL_THROW_GREEN_BOTTLE_TRIGGERED  = 77938,
    SPELL_RELEASE_ABERRATIONS           = 77569,
    SPELL_RELEASE_ALL_MINIONS           = 77991,
    SPELL_CONSUMING_FLAMES              = 77786,
    SPELL_SCORCHING_BLAST               = 77679,
    SPELL_BITING_CHILL                  = 77760,
    SPELL_FLASH_FREEZE_TARGETING        = 97693,
    SPELL_DRINK_ALL_BOTTLES             = 95662,
    SPELL_UNSTABLE_MIX                  = 95663,
    SPELL_MAGMA_JETS_SCRIPT_EFFECT      = 93022,
    SPELL_MAGMA_JETS_SUMMON             = 78194,
    SPELL_ACID_NOVA                     = 78225,
    SPELL_ABSOLUTE_ZERO                 = 78223,
    SPELL_ENGULFING_DARKNESS            = 92754,
    SPELL_VILE_SWILL                    = 92720,
    SPELL_VILE_SWILL_SUMMON             = 92724,

    // Cauldron Trigger
    SPELL_DEBILITATING_SLIME_CAST       = 77602,
    SPELL_DEBILITATING_SLIME_KNOCKBACK  = 77948,
    SPELL_DEBILITATING_SLIME_DEBUFF     = 77615,

    // Flash Freeze
    SPELL_FLASH_FREEZE_VISUAL           = 77712,
    SPELL_SHATTER                       = 77715,

    // Experiments
    SPELL_DROWNED_STATE                 = 77564,
    SPELL_BOSS_HITTIN_YA                = 91334,
    SPELL_GROWTH_CATALYST               = 77987,

    // Magma Jet
    SPELL_MAGMA_JETS_PERIODIC           = 93018,
    SPELL_MAGMA_JETS_SUMMON_FIRE        = 78094,
    SPELL_MAGMA_JETS_ERUPTION           = 78095,

    // Absolute Zero
    SPELL_ABSOLUTE_ZERO_TRANSFORM       = 78201,
    SPELL_ABSOLUTE_ZERO_EXPLOSION       = 78208,

    // Lord Victor Nefarius
    SPELL_TELEPORT_VISUAL_ONLY          = 41232,
    SPELL_AURA_OF_DREAD                 = 78494,
    SPELL_THROW_BLACK_BOTTLE            = 92831,
    SPELL_THROW_BLACK_BOTTLE_TRIGGERED  = 92837,
    SPELL_MASTER_ADVENTURER_AWARD       = 89798,

    // Vile Swill
    SPELL_DARK_SLUDGE                   = 92929,

    // Player
    SPELL_FLASH_FREEZE_SUMMON           = 77711,
    SPELL_FLASH_FREEZE_DUMMY            = 77716,
    SPELL_FLASH_FREEZE_STUN             = 77699
};

enum Events
{
    // Maloriak
    EVENT_ARCANE_STORM = 1,
    EVENT_REMEDY,
    EVENT_RELEASE_ABERRATIONS,
    EVENT_FACE_TO_CAULDRON,
    EVENT_THROW_VIAL,
    EVENT_MOVE_TO_CAULDRON,
    EVENT_DRINK_BOTTLE,
    EVENT_IMBUED_BUFF,
    EVENT_EXPLODE_CAULDRON,
    EVENT_ATTACK_PLAYERS,
    EVENT_CONSUMING_FLAMES,
    EVENT_SCORCHING_BLAST,
    EVENT_BITING_CHILL,
    EVENT_FLASH_FREEZE,
    EVENT_ENTER_PHASE_TWO,
    EVENT_DRINK_ALL_BOTTLES,
    EVENT_UNSTABLE_MIX,
    EVENT_MAGMA_JETS,
    EVENT_ACID_NOVA,
    EVENT_ABSOLUTE_ZERO,
    EVENT_ENGULFING_DARKNESS,
    EVENT_VILE_SWILL,

    // Experiments
    EVENT_LEAP_OUT_OF_CHAMBER,

    // Lord Victor Nefarius
    EVENT_MOCK_MALORIAK,
    EVENT_THROW_BLACK_BOTTLE,
    EVENT_LAND,
    EVENT_SAY_MALORIAK_DEAD,
    EVENT_MASTER_ADVENTURER_AWARD,
    EVENT_TELEPORT_AWAY,

    // Vile Swill
    EVENT_DARK_SLUDGE
};

enum Phases
{
    PHASE_ONE = 1,
    PHASE_TWO = 2
};

enum Actions
{
    // Maloriak
    ACTION_SCHEDULE_EVENTS_FOR_PHASE    = 1,

    // Experiments
    ACTION_RELEASE_EXPERIMENT           = 1,

    // Lord Victor Nefarius
    ACTION_THROW_BLACK_BOTTLE           = 1,
    ACTION_MALORIAK_DEAD                = 2
};

enum MovePoints
{
    // Maloriak
    POINT_NONE      = 0,
    POINT_CAULDRON  = 1,

    // Experiments
    POINT_GROUND    = 1,

    // Lord Victor Nefarius
    POINT_LAND      = 1
};

enum Texts
{
    // Maloriak
    SAY_AGGRO               = 0,
    SAY_RED_VIAL            = 1,
    SAY_ANNOUNCE_RED_VIAL   = 2,
    SAY_BLUE_VIAL           = 3,
    SAY_ANNOUNCE_BLUE_VIAL  = 4,
    SAY_GREEN_VIAL          = 5,
    SAY_ANNOUNCE_GREEN_VIAL = 6,
    SAY_RELEASE_ABERRATIONS = 7,
    SAY_RELEASE_ALL_MINIONS = 8,
    SAY_SLAY                = 9,
    SAY_DEATH               = 10,

    // Lord Victor Nefarius
    SAY_MOCK_MALORIAK       = 0,
    SAY_THROW_BLACK_BOTTLE  = 1,
    SAY_ANNOUNCE_BLACK_VIAL = 2,
    SAY_MALORIAK_DEAD       = 3
};

enum Vials : uint8
{
    VIAL_RED    = 0,
    VIAL_BLUE   = 1,
    VIAL_GREEN  = 2,
    VIAL_BLACK  = 3,
    MAX_VIALS
};

enum GameObjectCustomAnim
{
    CUSTOM_ANIM_RED_CAULDRON    = 0,
    CUSTOM_ANIM_BLUE_CAULDRON   = 1,
    CUSTOM_ANIM_GREEN_CAULDRON  = 2,
    CUSTOM_ANIM_BLACK_CAULDRON  = 3
};

enum Misc
{
    AI_ANIM_KIT_ID_LORD_VICTOR_NEFARIUS = 1173,
    TITLE_ADVENTURER_AWARD              = 188,
    MAX_RELEASED_ABERRATION_GROUPS      = 6
};

Position const CauldronMovePosition             = { -106.6782f, -475.4438f, 73.45684f };
Position const CauldronTriggerPosition          = { -105.748f, -485.384f, 81.6462f, 1.39626f };
Position const LordVictorNefariusSummonPosition = { -105.9514f, -494.0278f, 89.33157f, 1.605703f };
Position const LordVictorNefariusLandPosition   = { -105.9514f, -494.0278f, 73.44659f };

struct VialData
{
    uint8 SayTextId;
    uint8 AnnounceTextId;
    uint32 ThrowSpellId;
    uint32 DrinkSpellId;
    uint32 ImbuedSpellId;
};

VialData const Vials[MAX_VIALS] =
{
    { SAY_RED_VIAL,     SAY_ANNOUNCE_RED_VIAL,      SPELL_THROW_RED_BOTTLE,     SPELL_DRINK_RED_BOTTLE,     SPELL_FIRE_IMBUED   },
    { SAY_BLUE_VIAL,    SAY_ANNOUNCE_BLUE_VIAL,     SPELL_THROW_BLUE_BOTTLE,    SPELL_DRINK_BLUE_BOTTLE,    SPELL_FROST_IMBUED  },
    { SAY_GREEN_VIAL,   SAY_ANNOUNCE_GREEN_VIAL,    SPELL_THROW_GREEN_BOTTLE,   0,                          SPELL_SLIME_IMBUED  },
    { 0,                0,                          0,                          SPELL_DRINK_BLACK_BOTTLE,   SPELL_SHADOW_IMBUED }
};

struct ExperimentSpawn
{
    uint32 Entry;
    Position Pos;
};

// The experiments floating in the growth chambers (a creature summon group in the 4.3.4 data, not spawned in 7.3.5)
ExperimentSpawn const Experiments[] =
{
    { NPC_ABERRATION,       { -149.401f, -421.208f, 82.8674f, 4.7822f   } },
    { NPC_ABERRATION,       { -143.931f, -418.472f, 94.9965f, 5.20108f  } },
    { NPC_ABERRATION,       { -143.809f, -418.507f, 103.945f, 5.11381f  } },
    { NPC_ABERRATION,       { -144.153f, -418.741f, 85.5198f, 5.58505f  } },
    { NPC_ABERRATION,       { -148.575f, -438.087f, 104.458f, 5.68977f  } },
    { NPC_ABERRATION,       { -151.096f, -426.809f, 83.1099f, 0.174533f } },
    { NPC_ABERRATION,       { -148.835f, -438.078f, 85.2381f, 5.65487f  } },
    { NPC_ABERRATION,       { -149.154f, -438.099f, 94.9475f, 5.67232f  } },
    { NPC_ABERRATION,       { -150.332f, -432.316f, 83.0525f, 5.74213f  } },
    { NPC_ABERRATION,       { -69.3472f, -417.59f,  104.458f, 3.14159f  } },
    { NPC_ABERRATION,       { -69.1615f, -417.741f, 94.9475f, 3.12414f  } },
    { NPC_ABERRATION,       { -69.0035f, -417.688f, 85.2381f, 3.10669f  } },
    { NPC_ABERRATION,       { -63.2465f, -437.377f, 103.945f, 2.68781f  } },
    { NPC_ABERRATION,       { -63.1927f, -437.582f, 94.9965f, 2.77507f  } },
    { NPC_ABERRATION,       { -64.0729f, -420.663f, 83.6404f, 3.42085f  } },
    { NPC_ABERRATION,       { -61.3299f, -425.25f,  83.6979f, 3.80482f  } },
    { NPC_ABERRATION,       { -63.2135f, -437.502f, 85.5198f, 3.15905f  } },
    { NPC_ABERRATION,       { -61.2656f, -431.288f, 83.4554f, 2.70526f  } },
    { NPC_PRIME_SUBJECT,    { -145.46f,  -427.517f, 97.1776f, 0.610865f } },
    { NPC_PRIME_SUBJECT,    { -66.408f,  -426.899f, 97.1776f, 4.18879f  } }
};

struct boss_maloriak : public BossAI
{
    boss_maloriak(Creature* creature) : BossAI(creature, DATA_MALORIAK),
        _currentVial(VIAL_RED), _usedVialsCount(0), _vialsPerCycle(IsHeroic() ? 3 : 2), _releasedAberrationsCount(0) { }

    void Reset() override
    {
        _Reset();
        _currentVial = VIAL_RED;
        _usedVialsCount = 0;
        _releasedAberrationsCount = 0;
        me->ClearUnitState(UNIT_STATE_ROOT);
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        SetupLaboratory();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.SetPhase(PHASE_ONE);
        events.ScheduleEvent(EVENT_FACE_TO_CAULDRON, 15s + 500ms, 0, PHASE_ONE);

        if (IsHeroic())
            DoSummon(NPC_LORD_VICTOR_NEFARIUS_MALORIAK, LordVictorNefariusSummonPosition, 0s, TEMPSUMMON_MANUAL_DESPAWN);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        if (Creature* nefarius = instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_MALORIAK))
            nefarius->DespawnOrUnsummon();
        CleanupEncounter();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        CleanupEncounter();
        _JustDied();

        if (Creature* nefarius = instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_MALORIAK))
            if (nefarius->IsAIEnabled())
                nefarius->AI()->DoAction(ACTION_MALORIAK_DEAD);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY, victim);
    }

    void JustSummoned(Creature* summon) override
    {
        switch (summon->GetEntry())
        {
            // Laboratory creatures are tracked separately so a Reset does not empty the growth chambers
            case NPC_ABERRATION:
            case NPC_PRIME_SUBJECT:
            case NPC_CAULDRON_TRIGGER:
            case NPC_LORD_VICTOR_NEFARIUS_MALORIAK:
                break;
            case NPC_ABSOLUTE_ZERO:
                summon->GetMotionMaster()->MoveRandom(10.0f);
                summon->CastSpell(summon, SPELL_ABSOLUTE_ZERO_TRANSFORM);
                summons.Summon(summon);
                break;
            default:
                summons.Summon(summon);
                break;
        }
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_RELEASE_ABERRATIONS)
        {
            Talk(SAY_RELEASE_ABERRATIONS);
            ++_releasedAberrationsCount;
        }
    }

    void MovementInform(uint32 motionType, uint32 pointId) override
    {
        if (motionType != POINT_MOTION_TYPE && motionType != EFFECT_MOTION_TYPE)
            return;

        if (pointId == POINT_CAULDRON)
            events.ScheduleEvent(EVENT_DRINK_BOTTLE, 1s + 500ms);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_SCHEDULE_EVENTS_FOR_PHASE)
            return;

        if (_currentVial != VIAL_BLACK)
            events.ScheduleEvent(EVENT_ATTACK_PLAYERS, _currentVial != VIAL_GREEN ? 1ms : 4s);
        events.ScheduleEvent(EVENT_FACE_TO_CAULDRON, _currentVial == VIAL_BLACK ? 1min + 30s : 40s, 0, PHASE_ONE);

        switch (_currentVial)
        {
            case VIAL_RED:
                events.ScheduleEvent(EVENT_ARCANE_STORM, 15s + 500ms, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_REMEDY, 20s + 500ms, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_RELEASE_ABERRATIONS, 11s, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_CONSUMING_FLAMES, 7s, 8s, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_SCORCHING_BLAST, 19s, 22s, 0, PHASE_ONE);
                break;
            case VIAL_BLUE:
                events.ScheduleEvent(EVENT_ARCANE_STORM, 6s, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_REMEDY, 21s + 500ms, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_RELEASE_ABERRATIONS, 14s + 500ms, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_BITING_CHILL, 13s, 14s, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_FLASH_FREEZE, 17s, 0, PHASE_ONE);
                break;
            case VIAL_GREEN:
                if (Creature* cauldron = instance->GetCreature(DATA_CAULDRON_TRIGGER))
                {
                    // According to sniffs, the cauldron stalker leaves combat after 8 seconds
                    cauldron->m_Events.AddEventAtOffset([cauldron]()
                    {
                        if (cauldron->IsAIEnabled())
                            cauldron->AI()->EnterEvadeMode();
                    }, 8s);
                    cauldron->CastSpell(cauldron, SPELL_DEBILITATING_SLIME_DEBUFF);
                }

                events.ScheduleEvent(EVENT_ARCANE_STORM, 5s, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_REMEDY, 7s + 500ms, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_RELEASE_ABERRATIONS, 9s, 0, PHASE_ONE);
                break;
            case VIAL_BLACK:
                me->GetMotionMaster()->MovePoint(POINT_NONE, me->GetHomePosition());
                events.ScheduleEvent(EVENT_VILE_SWILL, 2s, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_ENGULFING_DARKNESS, 8s, 0, PHASE_ONE);
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!events.IsInPhase(PHASE_TWO) && me->HealthBelowPctDamaged(25, damage))
        {
            events.SetPhase(PHASE_TWO);
            events.ScheduleEvent(EVENT_ENTER_PHASE_TWO, 1ms, 0, PHASE_TWO);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ARCANE_STORM:
                    DoCastSelf(SPELL_ARCANE_STORM);
                    events.Repeat(15s + 500ms, 17s);
                    break;
                case EVENT_REMEDY:
                    DoCastSelf(SPELL_REMEDY);
                    events.Repeat(24s);
                    break;
                case EVENT_RELEASE_ABERRATIONS:
                    if (_releasedAberrationsCount < MAX_RELEASED_ABERRATION_GROUPS)
                    {
                        DoCastAOE(SPELL_RELEASE_ABERRATIONS);
                        events.Repeat(17s, 18s);
                    }
                    break;
                case EVENT_FACE_TO_CAULDRON:
                    events.Reset();
                    if (Creature* cauldron = instance->GetCreature(DATA_CAULDRON_TRIGGER))
                    {
                        me->AttackStop();
                        me->SetReactState(REACT_PASSIVE);
                        me->ClearUnitState(UNIT_STATE_ROOT);
                        me->SetFacingToObject(cauldron);

                        // Heroic opens with Nefarius' black vial, then red/blue alternate and every cycle ends with green
                        if (!_usedVialsCount && IsHeroic())
                            _currentVial = VIAL_BLACK;
                        else if ((_currentVial == VIAL_BLACK || _currentVial == VIAL_GREEN) && _usedVialsCount < _vialsPerCycle)
                            _currentVial = urand(VIAL_RED, VIAL_BLUE);
                        else if (_usedVialsCount == _vialsPerCycle)
                            _currentVial = VIAL_GREEN;
                        else
                            _currentVial = _currentVial == VIAL_BLUE ? VIAL_RED : VIAL_BLUE;

                        if (_currentVial != VIAL_BLACK)
                            Talk(Vials[_currentVial].SayTextId);
                        else if (Creature* nefarius = instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_MALORIAK))
                            if (nefarius->IsAIEnabled())
                                nefarius->AI()->DoAction(ACTION_THROW_BLACK_BOTTLE);

                        _usedVialsCount = _usedVialsCount < _vialsPerCycle ? _usedVialsCount + 1 : 0;
                        events.ScheduleEvent(EVENT_THROW_VIAL, 1s + 300ms, 0, PHASE_ONE);
                    }
                    break;
                case EVENT_THROW_VIAL:
                    if (_currentVial != VIAL_BLACK)
                    {
                        DoCastSelf(Vials[_currentVial].ThrowSpellId);
                        Talk(Vials[_currentVial].AnnounceTextId);
                    }
                    events.ScheduleEvent(EVENT_MOVE_TO_CAULDRON, 1s, 0, PHASE_ONE);
                    break;
                case EVENT_MOVE_TO_CAULDRON:
                    me->GetMotionMaster()->MovePoint(POINT_CAULDRON, CauldronMovePosition);
                    break;
                case EVENT_DRINK_BOTTLE:
                    if (uint32 drinkSpellId = Vials[_currentVial].DrinkSpellId)
                        DoCastSelf(drinkSpellId);
                    events.ScheduleEvent(EVENT_IMBUED_BUFF, 2s + 500ms, 0, PHASE_ONE);

                    if (_currentVial == VIAL_GREEN)
                        events.ScheduleEvent(EVENT_EXPLODE_CAULDRON, 1s, 0, PHASE_ONE);
                    break;
                case EVENT_IMBUED_BUFF:
                    DoCastSelf(Vials[_currentVial].ImbuedSpellId);
                    DoAction(ACTION_SCHEDULE_EVENTS_FOR_PHASE);
                    break;
                case EVENT_EXPLODE_CAULDRON:
                    if (Creature* cauldron = instance->GetCreature(DATA_CAULDRON_TRIGGER))
                    {
                        cauldron->CastSpell(cauldron, SPELL_DEBILITATING_SLIME_CAST);
                        cauldron->CastSpell(cauldron, SPELL_DEBILITATING_SLIME_KNOCKBACK);
                    }
                    break;
                case EVENT_ATTACK_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_CONSUMING_FLAMES:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 60.0f, true))
                        DoCast(target, SPELL_CONSUMING_FLAMES);
                    events.Repeat(14s + 500ms);
                    break;
                case EVENT_SCORCHING_BLAST:
                    DoCastVictim(SPELL_SCORCHING_BLAST);
                    events.Repeat(17s);
                    break;
                case EVENT_BITING_CHILL:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 60.0f, true))
                        DoCast(target, SPELL_BITING_CHILL);
                    events.Repeat(11s);
                    break;
                case EVENT_FLASH_FREEZE:
                    DoCastAOE(SPELL_FLASH_FREEZE_TARGETING);
                    events.Repeat(19s);
                    break;
                case EVENT_ENTER_PHASE_TWO:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    Talk(SAY_RELEASE_ALL_MINIONS);
                    DoCastSelf(SPELL_RELEASE_ALL_MINIONS);
                    events.ScheduleEvent(EVENT_DRINK_ALL_BOTTLES, 5s, 0, PHASE_TWO);
                    break;
                case EVENT_DRINK_ALL_BOTTLES:
                    for (uint8 i = 0; i < VIAL_BLACK; ++i)
                        me->RemoveAurasDueToSpell(Vials[i].ImbuedSpellId);
                    me->RemoveAurasDueToSpell(Vials[VIAL_BLACK].ImbuedSpellId);

                    DoCastSelf(SPELL_DRINK_ALL_BOTTLES);
                    events.ScheduleEvent(EVENT_UNSTABLE_MIX, 2s + 300ms, 0, PHASE_TWO);
                    break;
                case EVENT_UNSTABLE_MIX:
                    DoCastSelf(SPELL_UNSTABLE_MIX);
                    me->ClearUnitState(UNIT_STATE_ROOT);
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_MAGMA_JETS, 3s + 500ms, 0, PHASE_TWO);
                    events.ScheduleEvent(EVENT_ACID_NOVA, 8s + 400ms, 0, PHASE_TWO);
                    events.ScheduleEvent(EVENT_ABSOLUTE_ZERO, 8s + 400ms, 0, PHASE_TWO);
                    break;
                case EVENT_MAGMA_JETS:
                    DoCastAOE(SPELL_MAGMA_JETS_SCRIPT_EFFECT);
                    events.Repeat(6s);
                    break;
                case EVENT_ACID_NOVA:
                    DoCastAOE(SPELL_ACID_NOVA);
                    events.Repeat(20s);
                    break;
                case EVENT_ABSOLUTE_ZERO:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 60.0f, true))
                        DoCast(target, SPELL_ABSOLUTE_ZERO);
                    events.Repeat(7s);
                    break;
                case EVENT_ENGULFING_DARKNESS:
                    if (me->GetReactState() == REACT_PASSIVE)
                    {
                        me->AddUnitState(UNIT_STATE_ROOT);
                        me->SetReactState(REACT_AGGRESSIVE);
                    }
                    DoCastSelf(SPELL_ENGULFING_DARKNESS);
                    events.Repeat(12s + 500ms);
                    break;
                case EVENT_VILE_SWILL:
                    DoCastSelf(SPELL_VILE_SWILL);
                    break;
                default:
                    break;
            }
        }
    }

private:
    // Fills the growth chambers and places the cauldron stalker, closing any chamber opened by an earlier attempt
    void SetupLaboratory()
    {
        DespawnLaboratory();

        if (!instance->GetCreature(DATA_CAULDRON_TRIGGER))
            if (TempSummon* cauldron = me->SummonCreature(NPC_CAULDRON_TRIGGER, CauldronTriggerPosition, TEMPSUMMON_MANUAL_DESPAWN))
                _laboratoryGUIDs.push_back(cauldron->GetGUID());

        for (ExperimentSpawn const& spawn : Experiments)
            if (TempSummon* experiment = me->SummonCreature(spawn.Entry, spawn.Pos, TEMPSUMMON_MANUAL_DESPAWN))
                _laboratoryGUIDs.push_back(experiment->GetGUID());

        for (uint32 entry : { GO_GROWTH_CHAMBER, GO_LARGE_GROWTH_CHAMBER })
        {
            std::list<GameObject*> chambers;
            me->GetGameObjectListWithEntryInGrid(chambers, entry, 150.0f);
            for (GameObject* chamber : chambers)
            {
                chamber->RemoveFlag(GO_FLAG_IN_USE);
                chamber->SetGoState(GO_STATE_READY);
            }
        }
    }

    void DespawnLaboratory()
    {
        for (ObjectGuid const& guid : _laboratoryGUIDs)
            if (Creature* creature = ObjectAccessor::GetCreature(*me, guid))
                creature->DespawnOrUnsummon();
        _laboratoryGUIDs.clear();
    }

    void CleanupEncounter()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FLASH_FREEZE_STUN);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BITING_CHILL);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CONSUMING_FLAMES);
        DespawnLaboratory();
        summons.DespawnAll();
    }

    uint8 _currentVial;
    uint8 _usedVialsCount;
    uint8 _vialsPerCycle;
    uint8 _releasedAberrationsCount;
    GuidVector _laboratoryGUIDs;
};

// 41576 - Flash Freeze
struct npc_maloriak_flash_freeze : public NullCreatureAI
{
    npc_maloriak_flash_freeze(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        me->ApplySpellImmune(0, IMMUNITY_ID, SPELL_GROWTH_CATALYST, true);
        DoCastSelf(SPELL_FLASH_FREEZE_VISUAL);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        Creature* creature = me;
        me->m_Events.AddEventAtOffset([creature]() { creature->RemoveUnitFlag(UNIT_FLAG_UNINTERACTIBLE); }, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        // The frozen player is released once none of his ice blocks is left
        if (TempSummon* summon = me->ToTempSummon())
            if (Unit* owner = summon->GetSummonerUnit())
                owner->CastSpell(owner, SPELL_FLASH_FREEZE_DUMMY, true);

        DoCastAOE(SPELL_SHATTER, true);
        me->DespawnOrUnsummon(4s);
    }
};

// 41440 - Aberration, 41841 - Prime Subject
struct npc_maloriak_experiment : public ScriptedAI
{
    npc_maloriak_experiment(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        me->SetImmuneToPC(true);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        DoCastSelf(SPELL_DROWNED_STATE, true);
        DoCastSelf(SPELL_BOSS_HITTIN_YA, true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(5s);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_RELEASE_EXPERIMENT || !me->HasAura(SPELL_DROWNED_STATE))
            return;

        me->RemoveAurasDueToSpell(SPELL_DROWNED_STATE);
        me->RemoveUnitFlag(UNIT_FLAG_UNINTERACTIBLE);

        // Open the chamber the experiment floats in. The chambers have odd spawn points: an aberration's chamber is the
        // one right below it, a prime subject floats a few yards away from the centre of its large chamber.
        bool const aberration = me->GetEntry() == NPC_ABERRATION;
        std::list<GameObject*> chambers;
        me->GetGameObjectListWithEntryInGrid(chambers, aberration ? GO_GROWTH_CHAMBER : GO_LARGE_GROWTH_CHAMBER, aberration ? 2.0f : 5.0f);

        if (aberration)
        {
            float const z = me->GetPositionZ();
            chambers.remove_if([z](GameObject const* go)
            {
                return go->GetPositionZ() > z || std::abs(go->GetPositionZ() - z) > 7.0f;
            });
        }

        for (GameObject* chamber : chambers)
        {
            chamber->SetFlag(GO_FLAG_IN_USE);
            chamber->SetGoState(GO_STATE_DESTROYED);
        }

        _events.ScheduleEvent(EVENT_LEAP_OUT_OF_CHAMBER, 1s + 700ms);
    }

    void MovementInform(uint32 motionType, uint32 pointId) override
    {
        if (motionType != EFFECT_MOTION_TYPE || pointId != POINT_GROUND)
            return;

        me->SetDisableGravity(false);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();
        DoCastSelf(SPELL_GROWTH_CATALYST);
    }

    void UpdateAI(uint32 diff) override
    {
        // No return here: Maloriak despawns the experiments himself
        UpdateVictim();

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_LEAP_OUT_OF_CHAMBER)
            {
                Position pos = me->GetPosition();
                pos.m_positionX += std::cos(me->GetOrientation()) * 11.64f;
                pos.m_positionY += std::sin(me->GetOrientation()) * 11.64f;
                pos.m_positionZ = me->GetMapHeight(pos.GetPositionX(), pos.GetPositionY(), me->GetPositionZ());
                me->GetMotionMaster()->MoveJump(pos, 21.0f, 15.0f, POINT_GROUND);
            }
        }
    }

private:
    EventMap _events;
};

// 50030 - Magma Jet
struct npc_maloriak_magma_jet : public NullCreatureAI
{
    npc_maloriak_magma_jet(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_MAGMA_JETS_PERIODIC, true);
        me->DespawnOrUnsummon(30s);
    }

    void JustSummoned(Creature* summon) override
    {
        summon->CastSpell(summon, SPELL_MAGMA_JETS_ERUPTION);
        summon->DespawnOrUnsummon(30s);
    }
};

// 49799 - Lord Victor Nefarius (heroic)
struct npc_maloriak_lord_victor_nefarius : public NullCreatureAI
{
    npc_maloriak_lord_victor_nefarius(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        me->SetDisableGravity(true);
        DoCastSelf(SPELL_AURA_OF_DREAD, true);
        DoCastSelf(SPELL_TELEPORT_VISUAL_ONLY);
        _events.ScheduleEvent(EVENT_MOCK_MALORIAK, 7s + 200ms);
    }

    void MovementInform(uint32 motionType, uint32 pointId) override
    {
        if (motionType != POINT_MOTION_TYPE && motionType != EFFECT_MOTION_TYPE)
            return;

        if (pointId == POINT_LAND)
        {
            me->SetDisableGravity(false);
            _events.ScheduleEvent(EVENT_SAY_MALORIAK_DEAD, 2s);
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_THROW_BLACK_BOTTLE:
                Talk(SAY_THROW_BLACK_BOTTLE);
                _events.ScheduleEvent(EVENT_THROW_BLACK_BOTTLE, 2s + 400ms);
                break;
            case ACTION_MALORIAK_DEAD:
                me->SetAIAnimKitId(AI_ANIM_KIT_ID_LORD_VICTOR_NEFARIUS);
                _events.Reset();
                _events.ScheduleEvent(EVENT_LAND, 3s);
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
                case EVENT_MOCK_MALORIAK:
                    Talk(SAY_MOCK_MALORIAK);
                    break;
                case EVENT_THROW_BLACK_BOTTLE:
                    Talk(SAY_ANNOUNCE_BLACK_VIAL);
                    DoCastAOE(SPELL_THROW_BLACK_BOTTLE, true);
                    break;
                case EVENT_LAND:
                    me->GetMotionMaster()->MoveLand(POINT_LAND, LordVictorNefariusLandPosition);
                    break;
                case EVENT_SAY_MALORIAK_DEAD:
                    Talk(SAY_MALORIAK_DEAD);
                    _events.ScheduleEvent(EVENT_MASTER_ADVENTURER_AWARD, 7s);
                    break;
                case EVENT_MASTER_ADVENTURER_AWARD:
                    DoCastAOE(SPELL_MASTER_ADVENTURER_AWARD);
                    _events.ScheduleEvent(EVENT_TELEPORT_AWAY, 2s + 500ms);
                    break;
                case EVENT_TELEPORT_AWAY:
                    DoCastSelf(SPELL_TELEPORT_VISUAL_ONLY);
                    me->DespawnOrUnsummon(1s + 200ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 49811 - Vile Swill
struct npc_maloriak_vile_swill : public ScriptedAI
{
    npc_maloriak_vile_swill(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        DoZoneInCombat();
        me->ApplySpellImmune(0, IMMUNITY_ID, SPELL_GROWTH_CATALYST, true);
        _events.ScheduleEvent(EVENT_DARK_SLUDGE, 6s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(5s);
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
            if (eventId == EVENT_DARK_SLUDGE)
            {
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 60.0f, true))
                    DoCast(target, SPELL_DARK_SLUDGE);
                _events.Repeat(6s);
            }
        }
    }

private:
    EventMap _events;
};

// 77925, 77932, 77937, 92831 - Throw Red/Blue/Green/Black Bottle
class spell_maloriak_throw_bottle : public SpellScript
{
    void HandleDummyEffect(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).CalcValue()), true);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_maloriak_throw_bottle::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 77928, 77934, 77938, 92837 - Throw Red/Blue/Green/Black Bottle (triggered)
class spell_maloriak_throw_bottle_triggered : public SpellScript
{
    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        InstanceScript* instance = GetHitUnit()->GetInstanceScript();
        if (!instance)
            return;

        GameObject* cauldron = instance->GetGameObject(DATA_CAULDRON);
        if (!cauldron)
            return;

        switch (GetSpellInfo()->Id)
        {
            case SPELL_THROW_RED_BOTTLE_TRIGGERED:
                cauldron->SendCustomAnim(CUSTOM_ANIM_RED_CAULDRON);
                break;
            case SPELL_THROW_BLUE_BOTTLE_TRIGGERED:
                cauldron->SendCustomAnim(CUSTOM_ANIM_BLUE_CAULDRON);
                break;
            case SPELL_THROW_GREEN_BOTTLE_TRIGGERED:
                cauldron->SendCustomAnim(CUSTOM_ANIM_GREEN_CAULDRON);
                break;
            case SPELL_THROW_BLACK_BOTTLE_TRIGGERED:
                cauldron->SendCustomAnim(CUSTOM_ANIM_BLACK_CAULDRON);
                break;
            default:
                break;
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_maloriak_throw_bottle_triggered::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 77786 - Consuming Flames
class spell_maloriak_consuming_flames : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || spellInfo->DmgClass != SPELL_DAMAGE_CLASS_MAGIC || spellInfo->Id == GetId())
            return false;

        return eventInfo.GetDamageInfo() != nullptr;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        // Half of the magic damage the target takes is added to the burn
        aurEff->ChangeAmount(aurEff->GetAmount() + int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), 50)));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_maloriak_consuming_flames::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_maloriak_consuming_flames::HandleProc, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 97693 - Flash Freeze Targeting
class spell_maloriak_flash_freeze_targeting : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FLASH_FREEZE_SUMMON });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() <= 1)
            return;

        // Never the tank or a player tanking an aberration, if anyone else is left
        std::list<WorldObject*> copy = targets;
        targets.remove_if(Trinity::Predicates::IsVictimOf(GetCaster()));
        targets.remove_if([](WorldObject* obj)
        {
            Unit const* target = obj->ToUnit();
            if (!target)
                return true;

            for (Unit* attacker : target->getAttackers())
                if (attacker->GetEntry() == NPC_ABERRATION && attacker->GetVictim() == target)
                    return true;

            return false;
        });

        if (targets.empty())
            targets = copy;

        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummyEffect(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
        {
            caster->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).CalcValue()), true);
            GetHitUnit()->CastSpell(GetHitUnit(), SPELL_FLASH_FREEZE_SUMMON, true);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_maloriak_flash_freeze_targeting::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_maloriak_flash_freeze_targeting::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 77716 - Flash Freeze
class spell_maloriak_flash_freeze_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FLASH_FREEZE_STUN });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Keep the player frozen while any of his own ice blocks still stands
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* obj)
        {
            Unit* target = obj->ToUnit();
            if (!target || target->isDead())
                return true;

            TempSummon* summon = target->ToTempSummon();
            return !summon || summon->GetSummonerGUID() != caster->GetGUID();
        });

        if (targets.empty())
            caster->RemoveAurasDueToSpell(SPELL_FLASH_FREEZE_STUN);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_maloriak_flash_freeze_dummy::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 77569 - Release Aberrations, 77991 - Release All Minions
class spell_maloriak_release_experiments : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Only experiments still sleeping in their chambers; Release Aberrations wakes three at a time
        targets.remove_if(Trinity::UnitAuraCheck(false, SPELL_DROWNED_STATE));

        if (m_scriptSpellId == SPELL_RELEASE_ABERRATIONS)
            Trinity::Containers::RandomResize(targets, 3);
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        if (Creature* target = GetHitCreature())
            if (target->IsAIEnabled())
                target->AI()->DoAction(ACTION_RELEASE_EXPERIMENT);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_maloriak_release_experiments::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_maloriak_release_experiments::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
        if (m_scriptSpellId == SPELL_RELEASE_ALL_MINIONS)
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_maloriak_release_experiments::FilterTargets, EFFECT_1,
                TARGET_UNIT_SRC_AREA_ENTRY);
            OnEffectHitTarget += SpellEffectFn(spell_maloriak_release_experiments::HandleDummyEffect, EFFECT_1, SPELL_EFFECT_DUMMY);
        }
    }
};

// 93022 - Magma Jets
class spell_maloriak_magma_jets_script : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGMA_JETS_SUMMON });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || target != caster->GetVictim())
            return;

        // The jets erupt in a line towards the tank
        caster->SetOrientation(caster->GetAbsoluteAngle(target));
        caster->SetFacingToObject(target);
        caster->CastSpell(target, SPELL_MAGMA_JETS_SUMMON);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_maloriak_magma_jets_script::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 93018 - Magma Jets
class spell_maloriak_magma_jets_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGMA_JETS_SUMMON_FIRE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();

        float const dist = 3.0f * aurEff->GetTickNumber();
        float const x = target->GetPositionX() + std::cos(target->GetOrientation()) * dist;
        float const y = target->GetPositionY() + std::sin(target->GetOrientation()) * dist;
        float const z = target->GetMapHeight(x, y, target->GetPositionZ() + 5.0f);
        if (target->IsWithinLOS(x, y, z))
            target->CastSpell(Position(x, y, z), SPELL_MAGMA_JETS_SUMMON_FIRE, true);
        else
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_maloriak_magma_jets_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 78206 - Absolute Zero
class spell_maloriak_absolute_zero : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ABSOLUTE_ZERO_EXPLOSION });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        // A player came too close: the orb explodes once and vanishes
        Unit* caster = GetCaster();
        caster->RemoveAllAuras();
        caster->CastSpell(caster, SPELL_ABSOLUTE_ZERO_EXPLOSION);
        if (Creature* creature = caster->ToCreature())
            creature->DespawnOrUnsummon(3s);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_maloriak_absolute_zero::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 92720 - Vile Swill
class spell_maloriak_vile_swill : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VILE_SWILL_SUMMON });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        Position const destination = target->GetRandomPoint(target->GetPosition(), 11.0f);
        target->CastSpell(destination, SPELL_VILE_SWILL_SUMMON, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_maloriak_vile_swill::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 92737 - Vile Swill
class spell_maloriak_vile_swill_summon : public AuraScript
{
    void AfterApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        uint32 const summonSpellId = aurEff->GetSpellEffectInfo().TriggerSpell;
        Creature* target = GetTarget()->ToCreature();
        if (!target || !summonSpellId)
            return;

        target->m_Events.AddEventAtOffset([target, summonSpellId]()
        {
            target->CastSpell(target, summonSpellId, true);
            target->SetObjectScale(0.1f);
            target->m_Events.AddEventAtOffset([target]()
            {
                target->RemoveAllAuras();
                target->DespawnOrUnsummon(4s + 300ms);
            }, 1s + 200ms);
        }, 2s);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_maloriak_vile_swill_summon::AfterApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 89798 - Master Adventurer Award
class spell_maloriak_master_adventurer_award : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;

        CharTitlesEntry const* titleInfo = sCharTitlesStore.LookupEntry(TITLE_ADVENTURER_AWARD);
        if (!titleInfo)
            return;

        player->SetTitle(titleInfo);
        player->SetUInt32Value(PLAYER_CHOSEN_TITLE, titleInfo->MaskID);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;

        CharTitlesEntry const* titleInfo = sCharTitlesStore.LookupEntry(TITLE_ADVENTURER_AWARD);
        if (!titleInfo)
            return;

        player->SetTitle(titleInfo, true);

        if (!player->HasTitle(player->GetUInt32Value(PLAYER_CHOSEN_TITLE)))
            player->SetUInt32Value(PLAYER_CHOSEN_TITLE, 0);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_maloriak_master_adventurer_award::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_maloriak_master_adventurer_award::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY,
            AURA_EFFECT_HANDLE_REAL);
    }
};
}

void AddSC_boss_maloriak()
{
    using namespace BlackwingDescent;
    using namespace BlackwingDescent::Maloriak;
    RegisterBlackwingDescentCreatureAI(boss_maloriak);
    RegisterBlackwingDescentCreatureAI(npc_maloriak_flash_freeze);
    RegisterBlackwingDescentCreatureAI(npc_maloriak_experiment);
    RegisterBlackwingDescentCreatureAI(npc_maloriak_magma_jet);
    RegisterBlackwingDescentCreatureAI(npc_maloriak_lord_victor_nefarius);
    RegisterBlackwingDescentCreatureAI(npc_maloriak_vile_swill);
    RegisterSpellScript(spell_maloriak_throw_bottle);
    RegisterSpellScript(spell_maloriak_throw_bottle_triggered);
    RegisterSpellScript(spell_maloriak_consuming_flames);
    RegisterSpellScript(spell_maloriak_flash_freeze_targeting);
    RegisterSpellScript(spell_maloriak_flash_freeze_dummy);
    RegisterSpellScript(spell_maloriak_release_experiments);
    RegisterSpellScript(spell_maloriak_magma_jets_script);
    RegisterSpellScript(spell_maloriak_magma_jets_periodic);
    RegisterSpellScript(spell_maloriak_absolute_zero);
    RegisterSpellScript(spell_maloriak_vile_swill);
    RegisterSpellScript(spell_maloriak_vile_swill_summon);
    RegisterSpellScript(spell_maloriak_master_adventurer_award);
}
