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
#include "mogu_shan_vault.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include <array>

enum ElegonSpells
{
    // Elegon
    SPELL_APPARITION_VISUAL             = 127808,   // Elegon Spawn Cosmetic

    // Energy Vortex (the central platform)
    SPELL_TOUCH_OF_THE_TITANS           = 130287,
    SPELL_TOUCH_OF_THE_TITANS_VISUAL    = 117874,   // Celestial Form
    SPELL_OVERCHARGED                   = 117877,   // periodic, triggers SPELL_OVERCHARGED_STACK
    SPELL_OVERCHARGED_STACK             = 117878,

    // Phase 1
    SPELL_CELESTIAL_BREATH              = 117960,
    SPELL_MATERIALIZE_PROTECTOR         = 117954,
    SPELL_GRASPING_ENERGY_TENDRILS      = 127362,
    SPELL_RADIATING_ENERGIES            = 118310,
    SPELL_RADIATING_ENERGIES_VISUAL     = 118992,
    SPELL_RADIATING_OUTSIDE_VORTEX      = 118313,
    SPELL_RADIATING_INSIDE_VORTEX       = 122741,

    // Phase 2
    SPELL_FOCUS_POWER                   = 119358,
    SPELL_DRAW_POWER_SHORT              = 119360,
    SPELL_DRAW_POWER_LONG               = 124967,
    SPELL_DRAW_POWER_DEBUFF             = 119387,

    // Phase 3
    SPELL_UNSTABLE_ENERGY               = 116994,
    SPELL_UNSTABLE_ENERGY_DAMAGE        = 116997,
    SPELL_PHASE_SHIFTED                 = 118921,
    SPELL_OVERLOADED_MISSILE            = 116989,
    SPELL_OVERLOADED                    = 117204,
    SPELL_ENERGY_CASCADE                = 122199,

    // Empyreal Focus
    SPELL_FOCUS_INACTIVE                = 127303,
    SPELL_FOCUS_ACTIVE_STATE            = 127305,
    SPELL_FOCUS_ACTIVATION_VISUAL       = 118794,
    SPELL_FOCUS_LIGHT_CASTBAR           = 116598,
    SPELL_FOCUS_LIGHT_WALL_VISUAL       = 116604,

    // Celestial Protector
    SPELL_TOTAL_ANNIHILATION            = 129711,
    SPELL_TOTAL_ANNIHILATION_DAMAGE     = 117914,
    SPELL_ARCING_ENERGY                 = 117945,
    SPELL_STABILITY_FLUX                = 117911,
    SPELL_PHASING_OUTSIDE               = 117885,
    SPELL_PHASING_INSIDE                = 117886,
    SPELL_CLOSED_CIRCUIT                = 117949,
    SPELL_DESTABILIZING_ENERGIES        = 132222,
    SPELL_CATASTROPHIC_ANOMALY          = 127341,

    // Energy Charge
    SPELL_CORE_BEAM                     = 118430,
    SPELL_DISCHARGE                     = 118299,
    SPELL_HIGH_ENERGY                   = 118118,

    // Infinite Energy (intro)
    SPELL_SPAWN_FLASH_1_PERIODIC        = 127785,
    SPELL_SPAWN_FLASH_2_PERIODIC        = 127783,
    SPELL_SPAWN_FLASH_3_PERIODIC        = 127781
};

enum ElegonCreatures
{
    NPC_ELEGON_COSMIC_SPARK             = 62618
};

enum ElegonPhases
{
    PHASE_ELEGON_ONE                    = 1,    // melee phase on the platform
    PHASE_ELEGON_DRAW_POWER             = 2,    // Draw Power / Energy Charges
    PHASE_ELEGON_VORTEX                 = 3     // platform gone, Empyreal Foci active
};

enum ElegonEvents
{
    // Elegon
    EVENT_ELEGON_CHECK_MELEE            = 1,
    EVENT_ELEGON_CELESTIAL_BREATH,
    EVENT_ELEGON_MATERIALIZE_PROTECTOR,
    EVENT_ELEGON_RADIATING_ENERGIES,
    EVENT_ELEGON_DRAW_POWER,
    EVENT_ELEGON_FOCUS_POWER,
    EVENT_ELEGON_DESPAWN_PLATFORM,
    EVENT_ELEGON_AFTER_DESPAWN_PLATFORM,
    EVENT_ELEGON_ENERGY_CASCADE,
    EVENT_ELEGON_END_OF_VORTEX,
    EVENT_ELEGON_BERSERK,

    // Empyreal Focus
    EVENT_FOCUS_ACTIVATE,
    EVENT_FOCUS_WALL_OF_LIGHTNING,

    // Celestial Protector
    EVENT_PROTECTOR_CHECK_PLATFORM,
    EVENT_PROTECTOR_ARCING_ENERGY,
    EVENT_PROTECTOR_KILLED,

    // Cosmic Spark
    EVENT_SPARK_CHECK_PLATFORM,

    // Infinite Energy
    EVENT_INFINITE_ACTIVATION_WEST,
    EVENT_INFINITE_ACTIVATION_MIDDLE,
    EVENT_INFINITE_ACTIVATION_EAST,
    EVENT_INFINITE_FLASH_SPAWN,
    EVENT_INFINITE_BOSS_INTRO_2,
    EVENT_INFINITE_BOSS_ACTIVATION,
    EVENT_INFINITE_CHECK_AURAS
};

enum ElegonActions
{
    // Elegon
    ACTION_ELEGON_REVEAL                = 100,
    ACTION_ELEGON_INTRO_2,
    ACTION_ELEGON_ACTIVATE,
    ACTION_ELEGON_SPAWN_ENERGY_CHARGES,
    ACTION_ELEGON_CHARGE_REACHED_FOCUS,
    ACTION_ELEGON_FOCUS_DISCHARGED,

    // Empyreal Focus
    ACTION_FOCUS_ACTIVATE,
    ACTION_FOCUS_RESET,

    // Infinite Energy
    ACTION_INFINITE_START_INTRO,
    ACTION_INFINITE_SPAWN_PLATFORM,
    ACTION_INFINITE_SPAWN_BOSS,
    ACTION_INFINITE_STOP,
    ACTION_INFINITE_RESET
};

enum ElegonMisc
{
    DATA_ELEGON_CHARGE_FOCUS            = 1,

    POINT_CHARGE_FOCUS                  = 1,
    POINT_INFINITE_DOWN                 = 2,
    POINT_INFINITE_HOME                 = 3,

    DISPLAY_INVISIBLE                   = 11686,

    TALK_CHO_ELEGON_AGGRO               = 27,
    TALK_CHO_ELEGON_DEATH               = 28
};

enum ElegonTexts
{
    TALK_INTRO                          = 0,
    TALK_INTRO_2                        = 1,
    TALK_AGGRO                          = 2,
    TALK_DEATH                          = 3,
    TALK_A_TO_B_1                       = 4,
    TALK_A_TO_B_2                       = 5,
    TALK_B_TO_C_1                       = 6,
    TALK_C_TO_A_1                       = 7,
    TALK_C_TO_A_2                       = 8,
    TALK_C_TO_A_3                       = 9,
    TALK_ENRAGE_HARD                    = 10,
    TALK_ENRAGE_SOFT                    = 11,
    TALK_SLAY                           = 12
};

Position const ElegonMiddlePos      = { 4023.15f, 1907.60f, 358.872f, 0.0f };
Position const InfiniteEnergyLowPos = { 4023.45f, 1907.60f, 365.0f, 0.0f };

float const VortexRadius            = 38.5f;    // players and adds inside this distance of the middle stand in the Energy Vortex
float const VortexInnerRadius       = 36.0f;

// Empyreal Focus spawn points; the Energy Charge at index i starts in front of Elegon and travels to the focus at index i
std::array<Position, 6> const EmpyrealFocusPositions =
{ {
    { 4054.24f, 1938.86f, 358.872f, 0.785398f },
    { 4067.13f, 1907.75f, 358.872f, 0.000000f },
    { 4054.24f, 1876.64f, 358.872f, 5.497790f },
    { 3992.02f, 1876.64f, 358.872f, 3.926990f },
    { 3979.13f, 1907.75f, 358.872f, 3.141590f },
    { 3992.02f, 1938.86f, 358.872f, 2.356190f }
} };

std::array<Position, 6> const EnergyChargePositions =
{ {
    { 4029.58f, 1914.03f, 360.83f, 0.788954f },
    { 4032.21f, 1907.66f, 360.83f, 0.002521f },
    { 4029.58f, 1901.30f, 360.83f, 5.497790f },
    { 4016.85f, 1901.30f, 360.83f, 3.923430f },
    { 4014.21f, 1907.66f, 360.83f, 3.139080f },
    { 4016.85f, 1914.03f, 360.83f, 2.356190f }
} };

// Pairs of foci (indexes into EmpyrealFocusPositions) woken up one after the other by the Infinite Energy
std::array<std::pair<uint8, uint8>, 3> const EmpyrealFocusPairs = { { { 5, 0 }, { 4, 1 }, { 3, 2 } } };

std::array<uint32, 5> const ElegonPlayerAuras =
{
    SPELL_TOUCH_OF_THE_TITANS, SPELL_TOUCH_OF_THE_TITANS_VISUAL, SPELL_OVERCHARGED, SPELL_OVERCHARGED_STACK, SPELL_CLOSED_CIRCUIT
};

// Elegon and Lorewalker Cho have no creature_text rows in the reference data: only talk once rows exist
static void TalkIfExists(Creature* creature, uint8 group)
{
    if (creature && creature->IsAIEnabled() && sCreatureTextMgr->TextExist(creature->GetEntry(), group))
        creature->AI()->Talk(group);
}

static Creature* GetElegon(WorldObject const* searcher)
{
    if (InstanceScript* instance = searcher->GetInstanceScript())
        return instance->GetCreature(DATA_ELEGON);
    return nullptr;
}

static void ElegonDoAction(WorldObject const* searcher, int32 action)
{
    if (Creature* elegon = GetElegon(searcher))
        if (elegon->IsAIEnabled())
            elegon->AI()->DoAction(action);
}

// The six Empyreal Foci, indexed like EmpyrealFocusPositions (missing ones are nullptr)
static std::array<Creature*, 6> FindEmpyrealFoci(WorldObject const* searcher)
{
    std::array<Creature*, 6> foci = { };
    std::list<Creature*> focusList;
    searcher->GetCreatureListWithEntryInGrid(focusList, NPC_EMPYREAL_FOCUS, 150.0f);

    for (Creature* focus : focusList)
    {
        for (size_t i = 0; i < EmpyrealFocusPositions.size(); ++i)
        {
            if (focus->GetHomePosition().GetExactDist2d(EmpyrealFocusPositions[i]) <= 4.0f)
            {
                foci[i] = focus;
                break;
            }
        }
    }

    return foci;
}

static void FociDoAction(WorldObject const* searcher, int32 action)
{
    for (Creature* focus : FindEmpyrealFoci(searcher))
        if (focus && focus->IsAIEnabled())
            focus->AI()->DoAction(action);
}

// Energy platform, the three titan rings below it and the mogu runes along the shaft
static void SetVortexObjectsState(WorldObject const* searcher, GOState ringState, GOState runeState)
{
    InstanceScript* instance = searcher->GetInstanceScript();
    if (!instance)
        return;

    if (GameObject* platform = searcher->GetMap()->GetGameObject(instance->GetGuidData(GOB_ENERGY_PLATFORM)))
        platform->SetGoState(ringState);

    for (uint32 entry : { GOB_ENERGY_TITAN_CIRCLE_1, GOB_ENERGY_TITAN_CIRCLE_2, GOB_ENERGY_TITAN_CIRCLE_3 })
    {
        std::list<GameObject*> rings;
        searcher->GetGameObjectListWithEntryInGrid(rings, entry, 150.0f);
        for (GameObject* ring : rings)
            ring->SetGoState(ringState);
    }

    // The runes go down to ~265 yards below the platform
    for (uint32 entry = GOB_MOGU_RUNE_FIRST; entry <= GOB_MOGU_RUNE_END; ++entry)
    {
        std::list<GameObject*> runes;
        searcher->GetGameObjectListWithEntryInGrid(runes, entry, 300.0f);
        for (GameObject* rune : runes)
            rune->SetGoState(runeState);
    }
}

static void SetTitanDiskState(WorldObject const* searcher, GOState state)
{
    if (InstanceScript* instance = searcher->GetInstanceScript())
        if (GameObject* disk = searcher->GetMap()->GetGameObject(instance->GetGuidData(GOB_ENERGY_TITAN_DISK)))
            disk->SetGoState(state);
}

static void RemoveElegonPlayerAuras(InstanceScript* instance)
{
    if (!instance)
        return;

    for (uint32 spellId : ElegonPlayerAuras)
        instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
}

// 60410 - Elegon
struct boss_elegon : public BossAI
{
    boss_elegon(Creature* creature) : BossAI(creature, DATA_ELEGON)
    {
        Initialize();
        SetCombatMovement(false);
    }

    void Initialize()
    {
        _phase = PHASE_ELEGON_ONE;
        _nextPhaseHealthPct = 85;
        _drawPowerCount = 0;
        _fociDischarged = 0;
    }

    void Reset() override
    {
        _Reset();
        Initialize();

        // Hidden until the Celestial Control Console intro reveals him
        me->SetDisplayId(DISPLAY_INVISIBLE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetImmuneToPC(true);
        me->SetUninteractible(true);
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetCanMelee(true);

        for (uint32 spellId : { SPELL_UNSTABLE_ENERGY, SPELL_PHASE_SHIFTED, SPELL_OVERLOADED, SPELL_RADIATING_ENERGIES, SPELL_RADIATING_ENERGIES_VISUAL,
            SPELL_DRAW_POWER_DEBUFF })
            me->RemoveAurasDueToSpell(spellId);

        me->AddAura(SPELL_APPARITION_VISUAL, me);

        RemoveElegonPlayerAuras(instance);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        FociDoAction(me, ACTION_FOCUS_RESET);
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        if (instance->GetBossState(DATA_ELEGON) != IN_PROGRESS)
            return;

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        me->RemoveAurasDueToSpell(SPELL_APPARITION_VISUAL);

        TalkIfExists(me, TALK_AGGRO);

        if (Creature* cho = me->FindNearestCreature(NPC_LOREWALKER_CHO, 100.0f))
        {
            TalkIfExists(cho, TALK_CHO_ELEGON_AGGRO);
            if (cho->IsAIEnabled())
                cho->AI()->DoAction(ACTION_CONTINUE_ESCORT);
        }

        events.ScheduleEvent(EVENT_ELEGON_CHECK_MELEE, 2500ms);
        events.ScheduleEvent(EVENT_ELEGON_CELESTIAL_BREATH, 10s);
        events.ScheduleEvent(EVENT_ELEGON_MATERIALIZE_PROTECTOR, 35s, 40s);
        events.ScheduleEvent(EVENT_ELEGON_BERSERK, 9min + 30s);
    }

    void MoveInLineOfSight(Unit* /*who*/) override
    {
        // Never aggroes on sight: the raid starts the encounter by attacking him
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (me->IsInEvadeMode() || !me->IsAlive())
            return;

        if (instance->GetBossState(DATA_ELEGON) == IN_PROGRESS)
        {
            // The instance puts the vortex objects back to READY on FAIL; a wipe instead returns them to their pre-intro state
            instance->SetBossState(DATA_ELEGON, FAIL);
            SetTitanDiskState(me, GO_STATE_ACTIVE);
            SetVortexObjectsState(me, GO_STATE_ACTIVE, GO_STATE_DESTROYED);

            if (Creature* infiniteEnergy = me->GetMap()->GetCreature(instance->GetGuidData(NPC_INFINITE_ENERGY)))
                if (infiniteEnergy->IsAIEnabled())
                    infiniteEnergy->AI()->DoAction(ACTION_INFINITE_RESET);
        }

        BossAI::EnterEvadeMode(why);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ELEGON_REVEAL:
                me->RestoreDisplayId();
                TalkIfExists(me, TALK_INTRO);
                break;
            case ACTION_ELEGON_INTRO_2:
                TalkIfExists(me, TALK_INTRO_2);
                break;
            case ACTION_ELEGON_ACTIVATE:
                me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                me->SetImmuneToPC(false);
                me->SetUninteractible(false);
                break;
            case ACTION_ELEGON_SPAWN_ENERGY_CHARGES:
                SpawnEnergyCharges();
                break;
            case ACTION_ELEGON_CHARGE_REACHED_FOCUS:
                if (_phase == PHASE_ELEGON_DRAW_POWER)
                    StartVortexPhase();
                break;
            case ACTION_ELEGON_FOCUS_DISCHARGED:
                if (_phase != PHASE_ELEGON_VORTEX || ++_fociDischarged < EmpyrealFocusPositions.size())
                    break;
                _fociDischarged = 0;
                TalkIfExists(me, TALK_A_TO_B_1);
                events.ScheduleEvent(EVENT_ELEGON_END_OF_VORTEX, 6s);
                break;
            default:
                break;
        }
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            TalkIfExists(me, TALK_SLAY);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_phase != PHASE_ELEGON_ONE || !_nextPhaseHealthPct || !me->HealthBelowPctDamaged(_nextPhaseHealthPct, damage))
            return;

        _phase = PHASE_ELEGON_DRAW_POWER;
        _drawPowerCount = 0;
        me->SetCanMelee(false);
        TalkIfExists(me, TALK_B_TO_C_1);

        if (_nextPhaseHealthPct == 85)
            _nextPhaseHealthPct = 50;
        else
        {
            // Last Draw Power phase: Radiating Energies start once he is back in phase one
            _nextPhaseHealthPct = 0;
            events.ScheduleEvent(EVENT_ELEGON_RADIATING_ENERGIES, 1s);
        }

        events.ScheduleEvent(EVENT_ELEGON_DRAW_POWER, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        RemoveElegonPlayerAuras(instance);
        TalkIfExists(me, TALK_DEATH);

        if (Creature* cho = me->FindNearestCreature(NPC_LOREWALKER_CHO, 200.0f))
        {
            TalkIfExists(cho, TALK_CHO_ELEGON_DEATH);
            if (cho->IsAIEnabled())
                cho->AI()->DoAction(ACTION_CONTINUE_ESCORT);
        }

        if (Creature* infiniteEnergy = me->GetMap()->GetCreature(instance->GetGuidData(NPC_INFINITE_ENERGY)))
            if (infiniteEnergy->IsAIEnabled())
                infiniteEnergy->AI()->DoAction(ACTION_INFINITE_STOP);

        // Cache of Pure Energy, the encounter loot
        if (!me->FindNearestGameObject(GOB_ELEGON_CHEST, 100.0f))
            me->SummonGameObject(GOB_ELEGON_CHEST, ElegonMiddlePos, QuaternionData::fromEulerAnglesZYX(ElegonMiddlePos.GetOrientation(), 0.0f, 0.0f),
                Seconds(WEEK), GO_SUMMON_TIMED_DESPAWN);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_ELEGON_CHECK_MELEE:
                if (_phase != PHASE_ELEGON_ONE)
                    break;
                if (Unit* victim = me->GetVictim())
                    if (!me->IsWithinMeleeRange(victim))
                        DoCastSelf(SPELL_GRASPING_ENERGY_TENDRILS);
                events.Repeat(2500ms);
                break;
            case EVENT_ELEGON_CELESTIAL_BREATH:
                if (_phase == PHASE_ELEGON_ONE)
                    DoCastVictim(SPELL_CELESTIAL_BREATH);
                events.Repeat(10s);
                break;
            case EVENT_ELEGON_MATERIALIZE_PROTECTOR:
                if (_phase == PHASE_ELEGON_ONE && _nextPhaseHealthPct)
                    DoCastSelf(SPELL_MATERIALIZE_PROTECTOR);
                events.Repeat(35s, 40s);
                break;
            case EVENT_ELEGON_RADIATING_ENERGIES:
                if (me->HasAura(SPELL_RADIATING_ENERGIES))
                    break;
                if (_phase != PHASE_ELEGON_ONE)
                {
                    events.Repeat(1s);
                    break;
                }
                DoCastSelf(SPELL_RADIATING_ENERGIES, true);
                DoCastSelf(SPELL_RADIATING_ENERGIES_VISUAL, true);
                TalkIfExists(me, TALK_ENRAGE_SOFT);
                break;
            case EVENT_ELEGON_DRAW_POWER:
                // The Draw Power aura spawns the Energy Charges when it expires (spell_elegon_draw_power)
                if (_phase != PHASE_ELEGON_DRAW_POWER)
                    break;
                DoCastSelf(_drawPowerCount ? SPELL_DRAW_POWER_SHORT : SPELL_DRAW_POWER_LONG);
                ++_drawPowerCount;
                break;
            case EVENT_ELEGON_FOCUS_POWER:
                if (_phase != PHASE_ELEGON_DRAW_POWER)
                    break;
                if (summons.HasEntry(NPC_ENERGY_CHARGE))
                    DoCastSelf(SPELL_FOCUS_POWER);
                // Runs once the Focus Power cast is over
                events.ScheduleEvent(EVENT_ELEGON_DRAW_POWER, 100ms);
                break;
            case EVENT_ELEGON_DESPAWN_PLATFORM:
                if (_phase != PHASE_ELEGON_VORTEX)
                    break;
                TalkIfExists(me, TALK_C_TO_A_2);
                SetVortexObjectsState(me, GO_STATE_ACTIVE, GO_STATE_ACTIVE);
                events.ScheduleEvent(EVENT_ELEGON_AFTER_DESPAWN_PLATFORM, 2s);
                break;
            case EVENT_ELEGON_AFTER_DESPAWN_PLATFORM:
                if (_phase == PHASE_ELEGON_VORTEX)
                    TalkIfExists(me, TALK_C_TO_A_3);
                break;
            case EVENT_ELEGON_ENERGY_CASCADE:
                if (_phase != PHASE_ELEGON_VORTEX)
                    break;
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_ENERGY_CASCADE);
                events.Repeat(5s);
                break;
            case EVENT_ELEGON_END_OF_VORTEX:
                if (_phase != PHASE_ELEGON_VORTEX)
                    break;
                TalkIfExists(me, TALK_A_TO_B_2);
                SetVortexObjectsState(me, GO_STATE_READY, GO_STATE_READY);
                _phase = PHASE_ELEGON_ONE;
                me->SetCanMelee(true);
                me->RemoveAurasDueToSpell(SPELL_UNSTABLE_ENERGY);
                me->RemoveAurasDueToSpell(SPELL_PHASE_SHIFTED);
                me->RemoveAurasDueToSpell(SPELL_OVERLOADED);
                events.ScheduleEvent(EVENT_ELEGON_CHECK_MELEE, 5s);
                break;
            case EVENT_ELEGON_BERSERK:
                DoCastSelf(SPELL_MSV_BERSERK, true);
                TalkIfExists(me, TALK_ENRAGE_HARD);
                break;
            default:
                break;
        }
    }

private:
    void SpawnEnergyCharges()
    {
        if (_phase != PHASE_ELEGON_DRAW_POWER)
            return;

        DoCastSelf(SPELL_DRAW_POWER_DEBUFF, true);

        // Every Draw Power after the first one makes the charges 20% faster
        uint32 highEnergyStacks = std::min<uint32>(_drawPowerCount > 0 ? _drawPowerCount - 1 : 0, 10);
        std::array<Creature*, 6> foci = FindEmpyrealFoci(me);

        for (size_t i = 0; i < EnergyChargePositions.size(); ++i)
        {
            if (!foci[i])
                continue;

            Creature* charge = me->SummonCreature(NPC_ENERGY_CHARGE, EnergyChargePositions[i], TEMPSUMMON_CORPSE_DESPAWN);
            if (!charge)
                continue;

            if (highEnergyStacks)
                me->SetAuraStack(SPELL_HIGH_ENERGY, charge, highEnergyStacks);

            if (charge->IsAIEnabled())
                charge->AI()->SetGUID(foci[i]->GetGUID(), DATA_ELEGON_CHARGE_FOCUS);
        }

        events.ScheduleEvent(EVENT_ELEGON_FOCUS_POWER, 1s);
    }

    // An Energy Charge reached its focus: the foci light up and the platform goes away
    void StartVortexPhase()
    {
        _phase = PHASE_ELEGON_VORTEX;
        _fociDischarged = 0;

        events.CancelEvent(EVENT_ELEGON_DRAW_POWER);
        events.CancelEvent(EVENT_ELEGON_FOCUS_POWER);
        me->InterruptNonMeleeSpells(false);
        me->RemoveAurasDueToSpell(SPELL_DRAW_POWER_SHORT);
        me->RemoveAurasDueToSpell(SPELL_DRAW_POWER_LONG);
        summons.DespawnEntry(NPC_ENERGY_CHARGE);

        TalkIfExists(me, TALK_C_TO_A_1);
        me->AddAura(SPELL_UNSTABLE_ENERGY, me);
        me->AddAura(SPELL_PHASE_SHIFTED, me);

        FociDoAction(me, ACTION_FOCUS_ACTIVATE);

        events.ScheduleEvent(EVENT_ELEGON_DESPAWN_PLATFORM, 6s);
        events.ScheduleEvent(EVENT_ELEGON_ENERGY_CASCADE, 6s);
    }

    uint8 _phase;
    int32 _nextPhaseHealthPct;
    uint32 _drawPowerCount;
    uint32 _fociDischarged;
};

// 60776 - Empyreal Focus
struct npc_elegon_empyreal_focus : public ScriptedAI
{
    npc_elegon_empyreal_focus(Creature* creature) : ScriptedAI(creature), _activated(false), _wallUp(false) { }

    void Reset() override
    {
        _events.Reset();
        _activated = false;
        _wallUp = false;
        me->SetReactState(REACT_PASSIVE);
        SetInactive();
        me->AddAura(SPELL_FOCUS_INACTIVE, me);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_FOCUS_ACTIVATE:
                if (_activated)
                    break;
                _activated = true;
                DoCastSelf(SPELL_FOCUS_ACTIVATION_VISUAL, true);
                _events.ScheduleEvent(EVENT_FOCUS_ACTIVATE, 3s);
                break;
            case ACTION_FOCUS_RESET:
                _events.Reset();
                _activated = false;
                _wallUp = false;
                SetInactive();
                me->AddAura(SPELL_FOCUS_INACTIVE, me);
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage < me->GetHealth())
            return;

        // The focus never dies: it discharges into Elegon and goes back to rest
        damage = 0;
        if (!_wallUp)
            return;

        _events.Reset();
        _activated = false;
        _wallUp = false;
        SetInactive();

        if (Creature* elegon = GetElegon(me))
        {
            DoCast(elegon, SPELL_OVERLOADED_MISSILE, true);
            if (elegon->IsAIEnabled())
                elegon->AI()->DoAction(ACTION_ELEGON_FOCUS_DISCHARGED);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FOCUS_ACTIVATE:
                    DoCastSelf(SPELL_FOCUS_ACTIVE_STATE, true);
                    _events.ScheduleEvent(EVENT_FOCUS_WALL_OF_LIGHTNING, 3s);
                    break;
                case EVENT_FOCUS_WALL_OF_LIGHTNING:
                    // The Energy Conduit wall itself is an areatrigger (116546) without create properties: only the focus side is done
                    DoCastSelf(SPELL_FOCUS_LIGHT_CASTBAR, true);
                    me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->SetUninteractible(false);
                    _wallUp = true;
                    break;
                default:
                    break;
            }
        }
    }

private:
    void SetInactive()
    {
        me->RemoveAurasDueToSpell(SPELL_FOCUS_ACTIVE_STATE);
        me->RemoveAurasDueToSpell(SPELL_FOCUS_LIGHT_WALL_VISUAL);
        me->RemoveAurasDueToSpell(SPELL_FOCUS_LIGHT_CASTBAR);
        me->SetFullHealth();
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    EventMap _events;
    bool _activated;
    bool _wallUp;
};

// 60793 - Celestial Protector
struct npc_elegon_celestial_protector : public ScriptedAI
{
    npc_elegon_celestial_protector(Creature* creature) : ScriptedAI(creature), _stabilityFluxCast(false), _totalAnnihilationCast(false) { }

    void Reset() override
    {
        _events.Reset();
        _stabilityFluxCast = false;
        _totalAnnihilationCast = false;
        _events.ScheduleEvent(EVENT_PROTECTOR_ARCING_ENERGY, 10s);
        _events.ScheduleEvent(EVENT_PROTECTOR_CHECK_PLATFORM, 1s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_stabilityFluxCast && me->HealthBelowPctDamaged(25, damage))
        {
            _stabilityFluxCast = true;
            DoCastSelf(SPELL_STABILITY_FLUX);
        }

        if (damage < me->GetHealth())
            return;

        // Stays at low health while Total Annihilation goes off, then dies
        damage = 0;
        if (_totalAnnihilationCast)
            return;

        _totalAnnihilationCast = true;
        me->InterruptNonMeleeSpells(false);
        DoCastSelf(SPELL_TOTAL_ANNIHILATION);
        _events.ScheduleEvent(EVENT_PROTECTOR_KILLED, 4500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_PROTECTOR_CHECK_PLATFORM:
                {
                    bool inVortex = me->GetDistance(ElegonMiddlePos) <= VortexInnerRadius;
                    if (me->GetHealthPct() > 25.0f)
                    {
                        me->AddAura(inVortex ? SPELL_PHASING_INSIDE : SPELL_PHASING_OUTSIDE, me);
                        me->RemoveAurasDueToSpell(inVortex ? SPELL_PHASING_OUTSIDE : SPELL_PHASING_INSIDE);
                    }
                    else
                    {
                        me->RemoveAurasDueToSpell(SPELL_PHASING_OUTSIDE);
                        me->RemoveAurasDueToSpell(SPELL_PHASING_INSIDE);
                    }

                    if (inVortex)
                        DoCastSelf(SPELL_TOUCH_OF_THE_TITANS, true);
                    else
                        me->RemoveAurasDueToSpell(SPELL_TOUCH_OF_THE_TITANS);

                    _events.Repeat(1s);
                    break;
                }
                case EVENT_PROTECTOR_ARCING_ENERGY:
                    if (!me->HasUnitState(UNIT_STATE_CASTING))
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                            DoCast(target, SPELL_ARCING_ENERGY);
                    _events.Repeat(30s);
                    break;
                case EVENT_PROTECTOR_KILLED:
                    me->KillSelf();
                    return;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _stabilityFluxCast;
    bool _totalAnnihilationCast;
};

// 62618 - Cosmic Spark
struct npc_elegon_cosmic_spark : public ScriptedAI
{
    npc_elegon_cosmic_spark(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SPARK_CHECK_PLATFORM, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_SPARK_CHECK_PLATFORM)
            {
                if (me->GetDistance(ElegonMiddlePos) <= VortexRadius)
                    DoCastSelf(SPELL_TOUCH_OF_THE_TITANS, true);
                else
                    me->RemoveAurasDueToSpell(SPELL_TOUCH_OF_THE_TITANS);
                _events.Repeat(1s);
            }
        }

        UpdateVictim();
    }

private:
    EventMap _events;
};

// 60913 - Energy Charge
struct npc_elegon_energy_charge : public ScriptedAI
{
    npc_elegon_energy_charge(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != DATA_ELEGON_CHARGE_FOCUS)
            return;

        Creature* focus = ObjectAccessor::GetCreature(*me, guid);
        if (!focus)
            return;

        DoCast(focus, SPELL_CORE_BEAM, true);
        me->GetMotionMaster()->MovePoint(POINT_CHARGE_FOCUS, focus->GetPosition(), false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_CHARGE_FOCUS)
            return;

        // Elegon despawns every charge when the vortex phase starts
        if (Creature* elegon = GetElegon(me))
        {
            if (elegon->IsAIEnabled())
                elegon->AI()->DoAction(ACTION_ELEGON_CHARGE_REACHED_FOCUS);
        }
        else
            me->DespawnOrUnsummon();
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(SPELL_DISCHARGE, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 65293 - Infinite Energy
struct npc_elegon_infinite_energy : public ScriptedAI
{
    npc_elegon_infinite_energy(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _introStarted(false) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_INFINITE_START_INTRO:
                if (_introStarted)
                    break;
                _introStarted = true;
                SetTitanDiskState(me, GO_STATE_READY);
                me->GetMotionMaster()->MovePoint(POINT_INFINITE_DOWN, InfiniteEnergyLowPos, false);
                _events.ScheduleEvent(EVENT_INFINITE_ACTIVATION_WEST, 3s);
                break;
            case ACTION_INFINITE_SPAWN_PLATFORM:
                SetVortexObjectsState(me, GO_STATE_READY, GO_STATE_READY);
                _events.ScheduleEvent(EVENT_INFINITE_CHECK_AURAS, 500ms);
                break;
            case ACTION_INFINITE_SPAWN_BOSS:
                ElegonDoAction(me, ACTION_ELEGON_REVEAL);
                _events.ScheduleEvent(EVENT_INFINITE_BOSS_INTRO_2, 5s);
                _events.ScheduleEvent(EVENT_INFINITE_BOSS_ACTIVATION, 8s);
                break;
            case ACTION_INFINITE_STOP:
                _events.Reset();
                break;
            case ACTION_INFINITE_RESET:
                // A wipe replays the whole intro on the next use of the console
                _events.Reset();
                _introStarted = false;
                me->RemoveAurasDueToSpell(SPELL_SPAWN_FLASH_1_PERIODIC);
                me->RemoveAurasDueToSpell(SPELL_SPAWN_FLASH_2_PERIODIC);
                me->RemoveAurasDueToSpell(SPELL_SPAWN_FLASH_3_PERIODIC);
                me->RestoreDisplayId();
                me->GetMotionMaster()->MovePoint(POINT_INFINITE_HOME, me->GetHomePosition(), false);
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
                case EVENT_INFINITE_ACTIVATION_WEST:
                    WakeFocusPair(0);
                    _events.ScheduleEvent(EVENT_INFINITE_ACTIVATION_MIDDLE, 1s);
                    break;
                case EVENT_INFINITE_ACTIVATION_MIDDLE:
                    WakeFocusPair(1);
                    _events.ScheduleEvent(EVENT_INFINITE_ACTIVATION_EAST, 1s);
                    break;
                case EVENT_INFINITE_ACTIVATION_EAST:
                    WakeFocusPair(2);
                    _events.ScheduleEvent(EVENT_INFINITE_FLASH_SPAWN, 1s);
                    break;
                case EVENT_INFINITE_FLASH_SPAWN:
                    // Spawn Flash 1 -> 2 -> 3 chain, see spell_elegon_spawn_flash
                    DoCastSelf(SPELL_SPAWN_FLASH_1_PERIODIC, true);
                    break;
                case EVENT_INFINITE_BOSS_INTRO_2:
                    ElegonDoAction(me, ACTION_ELEGON_INTRO_2);
                    break;
                case EVENT_INFINITE_BOSS_ACTIVATION:
                    ElegonDoAction(me, ACTION_ELEGON_ACTIVATE);
                    break;
                case EVENT_INFINITE_CHECK_AURAS:
                    UpdateVortexAuras();
                    _events.Repeat(500ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void WakeFocusPair(uint8 pairIndex)
    {
        std::array<Creature*, 6> foci = FindEmpyrealFoci(me);
        for (uint8 index : { EmpyrealFocusPairs[pairIndex].first, EmpyrealFocusPairs[pairIndex].second })
            if (foci[index])
                foci[index]->RemoveAurasDueToSpell(SPELL_FOCUS_INACTIVE);
    }

    // Touch of the Titans and Overcharged for the players standing in the Energy Vortex during the encounter
    void UpdateVortexAuras()
    {
        bool encounterActive = _instance && _instance->GetBossState(DATA_ELEGON) == IN_PROGRESS;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 100.0f);
        for (Player* player : players)
        {
            if (encounterActive && player->GetDistance(ElegonMiddlePos) <= VortexRadius)
            {
                if (!player->HasAura(SPELL_OVERCHARGED))
                    me->AddAura(SPELL_OVERCHARGED, player);

                if (!player->HasAura(SPELL_TOUCH_OF_THE_TITANS))
                {
                    me->AddAura(SPELL_TOUCH_OF_THE_TITANS_VISUAL, player);
                    me->AddAura(SPELL_TOUCH_OF_THE_TITANS, player);
                }
            }
            else
            {
                player->RemoveAurasDueToSpell(SPELL_OVERCHARGED);
                player->RemoveAurasDueToSpell(SPELL_OVERCHARGED_STACK);
                player->RemoveAurasDueToSpell(SPELL_TOUCH_OF_THE_TITANS_VISUAL);
                player->RemoveAurasDueToSpell(SPELL_TOUCH_OF_THE_TITANS);
            }
        }
    }

    EventMap _events;
    InstanceScript* _instance;
    bool _introStarted;
};

// 211650 - Celestial Control Console
struct go_elegon_celestial_control_console : public GameObjectAI
{
    go_elegon_celestial_control_console(GameObject* go) : GameObjectAI(go), _instance(go->GetInstanceScript()) { }

    bool OnGossipHello(Player* /*player*/) override
    {
        if (!_instance || _instance->GetBossState(DATA_SPIRIT_KINGS) != DONE)
            return true;

        EncounterState state = _instance->GetBossState(DATA_ELEGON);
        if (state == DONE || state == IN_PROGRESS)
            return true;

        if (Creature* infiniteEnergy = me->GetMap()->GetCreature(_instance->GetGuidData(NPC_INFINITE_ENERGY)))
            if (infiniteEnergy->IsAIEnabled())
                infiniteEnergy->AI()->DoAction(ACTION_INFINITE_START_INTRO);

        // Let the console animate normally
        return false;
    }

private:
    InstanceScript* _instance;
};

// 127785 - Spawn Flash 1 Periodic
// 127783 - Spawn Flash 2 Periodic
// 127781 - Spawn Flash 3 Periodic
class spell_elegon_spawn_flash : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SPAWN_FLASH_2_PERIODIC, SPELL_SPAWN_FLASH_3_PERIODIC });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Creature* infiniteEnergy = GetTarget()->ToCreature();
        if (!infiniteEnergy || !infiniteEnergy->IsAIEnabled())
            return;

        switch (GetId())
        {
            case SPELL_SPAWN_FLASH_1_PERIODIC:
                infiniteEnergy->CastSpell(infiniteEnergy, SPELL_SPAWN_FLASH_2_PERIODIC, true);
                infiniteEnergy->SetDisplayId(DISPLAY_INVISIBLE);
                break;
            case SPELL_SPAWN_FLASH_2_PERIODIC:
                infiniteEnergy->CastSpell(infiniteEnergy, SPELL_SPAWN_FLASH_3_PERIODIC, true);
                infiniteEnergy->AI()->DoAction(ACTION_INFINITE_SPAWN_PLATFORM);
                break;
            case SPELL_SPAWN_FLASH_3_PERIODIC:
                infiniteEnergy->AI()->DoAction(ACTION_INFINITE_SPAWN_BOSS);
                break;
            default:
                break;
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_elegon_spawn_flash::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 118313 - Radiating Energies (outside the vortex)
// 122741 - Radiating Energies (inside the vortex)
class spell_elegon_radiating_energies : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        bool inside = GetSpellInfo()->Id == SPELL_RADIATING_INSIDE_VORTEX;
        targets.remove_if([caster, inside](WorldObject* target)
        {
            if (!target->IsPlayer())
                return true;

            float dist = target->GetExactDist2d(caster);
            return inside ? dist > VortexInnerRadius : dist < VortexInnerRadius;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_elegon_radiating_energies::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 119360 - Draw Power
// 124967 - Draw Power
class spell_elegon_draw_power : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Creature* elegon = GetTarget()->ToCreature())
            if (elegon->IsAIEnabled())
                elegon->AI()->DoAction(ACTION_ELEGON_SPAWN_ENERGY_CHARGES);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_elegon_draw_power::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 116994 - Unstable Energy
class spell_elegon_unstable_energy : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNSTABLE_ENERGY_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_UNSTABLE_ENERGY_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_elegon_unstable_energy::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 129711 - Total Annihilation
class spell_elegon_total_annihilation : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOTAL_ANNIHILATION_DAMAGE });
    }

    void HandleAfterCast()
    {
        // Normal difficulties trigger the damage from the spell data; the heroic version only carries a dummy effect
        if (GetSpellInfo()->GetEffect(EFFECT_0).IsEffect(SPELL_EFFECT_DUMMY))
            GetCaster()->CastSpell(GetCaster(), SPELL_TOTAL_ANNIHILATION_DAMAGE, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_elegon_total_annihilation::HandleAfterCast);
    }
};

// 117914 - Total Annihilation
class spell_elegon_total_annihilation_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CATASTROPHIC_ANOMALY });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !target->IsPlayer(); });
        _noTargets = targets.empty();
    }

    void HandleAfterCast()
    {
        // Heroic: with nobody to absorb the blast, the Engine of Nalak'sha explodes
        if (_noTargets && GetCaster()->GetMap()->IsHeroic())
            GetCaster()->CastSpell(GetCaster(), SPELL_CATASTROPHIC_ANOMALY, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_elegon_total_annihilation_damage::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        AfterCast += SpellCastFn(spell_elegon_total_annihilation_damage::HandleAfterCast);
    }

    bool _noTargets = false;
};

void AddSC_boss_elegon()
{
    RegisterMogushanVaultCreatureAI(boss_elegon);
    RegisterMogushanVaultCreatureAI(npc_elegon_empyreal_focus);
    RegisterMogushanVaultCreatureAI(npc_elegon_celestial_protector);
    RegisterMogushanVaultCreatureAI(npc_elegon_cosmic_spark);
    RegisterMogushanVaultCreatureAI(npc_elegon_energy_charge);
    RegisterMogushanVaultCreatureAI(npc_elegon_infinite_energy);
    RegisterMogushanVaultGameObjectAI(go_elegon_celestial_control_console);
    RegisterSpellScript(spell_elegon_spawn_flash);
    RegisterSpellScript(spell_elegon_radiating_energies);
    RegisterSpellScript(spell_elegon_draw_power);
    RegisterSpellScript(spell_elegon_unstable_energy);
    RegisterSpellScript(spell_elegon_total_annihilation);
    RegisterSpellScript(spell_elegon_total_annihilation_damage);
}
