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
#include "well_of_eternity.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum MannorothTexts
{
    SAY_MANNOROTH_AGGRO         = 0,
    SAY_MANNOROTH_SARGERAS      = 1,
    SAY_MANNOROTH_SWORD         = 2,
    SAY_MANNOROTH_EVENT         = 3,
    SAY_MANNOROTH_KILL          = 4,
    SAY_MANNOROTH_DEATH         = 5,

    SAY_VAROTHEN_AGGRO          = 0,
    SAY_VAROTHEN_DEATH          = 1,

    SAY_ILLIDAN_INTRO_1         = 0,
    SAY_ILLIDAN_INTRO_2         = 1,
    SAY_ILLIDAN_INTRO_3         = 2,
    SAY_ILLIDAN_DEMONS          = 3,
    SAY_ILLIDAN_ELEMENTAL_1     = 4,
    SAY_ILLIDAN_ELEMENTAL_2     = 5,
    SAY_ILLIDAN_ELEMENTAL_3     = 6,
    SAY_ILLIDAN_ELEMENTAL_4     = 7,
    SAY_ILLIDAN_VAROTHEN        = 8,
    SAY_ILLIDAN_SWORD           = 9,
    SAY_ILLIDAN_SPELL           = 10,
    SAY_ILLIDAN_BUFF_1          = 11,
    SAY_ILLIDAN_BUFF_2          = 12,
    SAY_ILLIDAN_BUFF_3          = 13,

    SAY_TYRANDE_INTRO_1         = 0,
    SAY_TYRANDE_INTRO_2         = 1,
    SAY_TYRANDE_ELEMENTAL       = 2,
    SAY_TYRANDE_DEMONS          = 3,
    SAY_TYRANDE_ELUNE           = 4,
    SAY_TYRANDE_CONTINUE        = 5,
    SAY_TYRANDE_ARROWS          = 6,
    SAY_TYRANDE_NO_1            = 7,
    SAY_TYRANDE_NO_2            = 8,
    SAY_TYRANDE_MANY_DEMONS     = 9,
    SAY_TYRANDE_END             = 10,

    SAY_MALFURION_INTRO_1       = 0,
    SAY_MALFURION_INTRO_2       = 1
};

enum MannorothSpells
{
    // Mannoroth
    SPELL_EMBEDDED_BLADE        = 109542,
    SPELL_EMBEDDED_BLADE_DUMMY  = 104823,
    SPELL_FEL_DRAIN             = 104961,

    // Captain Varo'then
    SPELL_MAGNISTRIKE           = 103669,

    // Dreadlord Debilitator
    SPELL_DEBILITATING_FLAY     = 104678,

    // Abyssal Doombringer
    SPELL_ABYSSAL_FLAMES        = 103992,

    // Illidan Stormrage
    SPELL_WATERS_OF_ETERNITY    = 103952,
    SPELL_GIFT_OF_SARGERAS      = 104998,
    SPELL_GIFT_OF_SARGERAS_AOE  = 105009,

    // Tyrande Whisperwind
    SPELL_BLESSING_OF_ELUNE     = 103917,
    SPELL_HAND_OF_ELUNE         = 105072,
    SPELL_WRATH_OF_ELUNE        = 105075,
    SPELL_LUNAR_SHOT            = 104688
};

enum MannorothNpcs
{
    NPC_FELHOUND                = 56001,
    NPC_FELGUARD                = 56002,
    NPC_DOOMGUARD_DEVASTATOR    = 57410
};

enum MannorothEvents
{
    EVENT_MANNOROTH_AGGRO       = 1,
    EVENT_CHECK_PLAYERS,
    EVENT_SUMMON_DEBILITATORS,
    EVENT_SUMMON_DEVASTATOR,
    EVENT_SUMMON_FELHOUND,
    EVENT_SUMMON_FELGUARD,
    EVENT_SUMMON_DOOMGUARD,
    EVENT_EMBEDDED_BLADE,
    EVENT_EMBEDDED_BLADE_ILLIDAN,
    EVENT_SARGERAS_ILLIDAN,
    EVENT_SARGERAS_TYRANDE,
    EVENT_INFERNO_TYRANDE,
    EVENT_GIFT_OF_SARGERAS_1,
    EVENT_GIFT_OF_SARGERAS_2,
    EVENT_GIFT_OF_SARGERAS_3,
    EVENT_GIFT_OF_SARGERAS_4,
    EVENT_GIFT_OF_SARGERAS_5,
    EVENT_DESPAWN,

    // Captain Varo'then
    EVENT_MAGNISTRIKE,

    // Dreadlord Debilitator
    EVENT_DEBILITATING_FLAY,

    // Abyssal Doombringer
    EVENT_ABYSSAL_FLAMES,

    // Illidan Stormrage
    EVENT_MALFURION_INTRO_1,
    EVENT_MALFURION_INTRO_2,
    EVENT_ILLIDAN_INTRO_2,
    EVENT_TYRANDE_INTRO_1,
    EVENT_ILLIDAN_INTRO_3,
    EVENT_TYRANDE_INTRO_2,
    EVENT_ILLIDAN_START_MOVING,
    EVENT_ILLIDAN_NEXT_POINT,
    EVENT_ILLIDAN_ELEMENTAL_1,
    EVENT_ILLIDAN_ELEMENTAL_2,
    EVENT_TYRANDE_ELEMENTAL,
    EVENT_ILLIDAN_ELEMENTAL_3,
    EVENT_ILLIDAN_WATERS,
    EVENT_ILLIDAN_ELEMENTAL_4,
    EVENT_ILLIDAN_ATTACK_ELEMENTAL,
    EVENT_ILLIDAN_TO_VAROTHEN,

    // Tyrande Whisperwind
    EVENT_TYRANDE_NEXT_POINT,
    EVENT_TYRANDE_SHOT,
    EVENT_HAND_OF_ELUNE
};

enum MannorothMisc
{
    ACTION_TYRANDE_FOLLOW_1     = 100,
    ACTION_TYRANDE_FOLLOW_2,

    POINT_ILLIDAN_PATH          = 1,
    POINT_ILLIDAN_MANNOROTH,
    POINT_TYRANDE_PATH,
    POINT_TYRANDE_MANNOROTH,

    DATA_DEBILITATORS_DOWN      = 1
};

constexpr uint8 DebilitatorCount = 2;

Position const VarothenPos = { 3319.670f, -5716.470f, 16.18f, 2.68f };

Position const DebilitatorPos[DebilitatorCount] =
{
    { 3295.440f, -5687.230f, 14.19f, 5.74f },
    { 3324.480f, -5694.270f, 13.97f, 3.17f }
};

// Demons pouring out of the portal behind Mannoroth
Position const DemonPos[] =
{
    { 3302.873f, -5676.764f, 12.53f, 4.74f },
    { 3326.123f, -5690.420f, 13.14f, 3.81f },
    { 3316.755f, -5686.554f, 14.03f, 4.26f }
};

Position const IllidanMannorothPath[] =
{
    { 3159.835f, -5572.990f, 18.29207f, 0.0f },
    { 3168.385f, -5581.996f, 18.05561f, 0.0f },
    { 3177.702f, -5598.211f, 17.12199f, 0.0f },
    { 3184.542f, -5616.823f, 17.96914f, 0.0f },
    { 3192.840f, -5638.349f, 18.08539f, 0.0f },
    { 3205.318f, -5666.366f, 18.08339f, 0.0f },  // waits before the Abyssal Doombringer
    { 3219.282f, -5683.890f, 18.11115f, 0.0f },  // attacks it
    { 3259.732f, -5703.202f, 17.23f,    6.15f }, // past it
    { 3281.667f, -5706.658f, 16.42f,    6.09f }, // facing Varo'then
    { 3339.286f, -5730.858f, 15.23f,    5.64f }  // at Mannoroth's side
};

constexpr uint8 IllidanElementalPoint = 5;
constexpr uint8 IllidanAttackElementalPoint = 6;
constexpr uint8 IllidanVarothenPoint = 8;
constexpr uint8 IllidanMannorothPoint = 9;
// Tyrande follows Illidan along the same path
constexpr uint8 TyrandeFirstStopPoint = 4;
constexpr uint8 TyrandeSecondStopPoint = 7;

Position const TyrandeMannorothPos = { 3310.191f, -5691.714f, 14.78f, 1.78f };

// 54969 - Mannoroth
struct boss_mannoroth : public BossAI
{
    boss_mannoroth(Creature* creature) : BossAI(creature, BOSS_MANNOROTH), _phase(0), _debilitatorsKilled(0),
        _felDrainDone(false), _bladeDone(false), _encounterDone(false) { }

    void Reset() override
    {
        _Reset();
        _phase = 0;
        _debilitatorsKilled = 0;
        _felDrainDone = false;
        _bladeDone = false;
        _encounterDone = false;

        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        // Out of reach until Illidan has fought his way to him
        me->SetImmuneToPC(instance->GetData(DATA_EVENT_ILLIDAN_2) != DONE);

        if (me->IsInWorld())
            EnsureVarothen();
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        EnsureVarothen();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        if (Creature* varothen = instance->GetCreature(DATA_VAROTHEN))
            if (varothen->IsAlive() && !varothen->IsEngaged())
                DoZoneInCombat(varothen);

        if (Creature* illidan = instance->GetCreature(DATA_ILLIDAN_2))
            illidan->AI()->DoAction(ACTION_MANNOROTH_AGGRO);
        if (Creature* tyrande = instance->GetCreature(DATA_TYRANDE))
            tyrande->AI()->DoAction(ACTION_MANNOROTH_AGGRO);

        events.ScheduleEvent(EVENT_MANNOROTH_AGGRO, 5s);
        events.ScheduleEvent(EVENT_CHECK_PLAYERS, 3s);
        events.ScheduleEvent(EVENT_SUMMON_DEBILITATORS, 65s);
        events.ScheduleEvent(EVENT_SUMMON_DEVASTATOR, 5s, 8s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_MANNOROTH_KILL);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_encounterDone)
            return;

        if (Creature* illidan = instance->GetCreature(DATA_ILLIDAN_2))
            illidan->AI()->DoAction(ACTION_MANNOROTH_RESET);
        if (Creature* tyrande = instance->GetCreature(DATA_TYRANDE))
            tyrande->AI()->DoAction(ACTION_MANNOROTH_RESET);

        BossAI::EnterEvadeMode(why);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_VAROTHEN_DIED && me->IsEngaged() && !_bladeDone && !_encounterDone)
        {
            _bladeDone = true;
            events.ScheduleEvent(EVENT_EMBEDDED_BLADE, 5s);
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_DEBILITATORS_DOWN)
            return _debilitatorsKilled >= DebilitatorCount ? 1 : 0;
        return 0;
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);

        switch (summon->GetEntry())
        {
            case NPC_FELHOUND:
            case NPC_FELGUARD:
            case NPC_DOOMGUARD_DEVASTATOR:
                if (me->IsEngaged())
                    DoZoneInCombat(summon);
                break;
            default:
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_DREADLORD_DEBILITATOR || _debilitatorsKilled >= DebilitatorCount)
            return;

        // Tyrande is free again once both dreadlords are dead
        if (++_debilitatorsKilled >= DebilitatorCount)
            if (Creature* tyrande = instance->GetCreature(DATA_TYRANDE))
                tyrande->AI()->DoAction(ACTION_DEBILITATOR_DIED);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // He cannot be pushed below 88% while the Dreadlord Debilitators hold Tyrande, and he never dies:
        // the encounter ends when the portal collapses at 25%
        uint32 floorPct = _debilitatorsKilled >= DebilitatorCount ? 25 : 88;
        uint32 floorHealth = me->CountPctFromMaxHealth(floorPct);
        if (me->GetHealth() <= floorHealth)
            damage = 0;
        else if (me->GetHealth() - damage < floorHealth)
            damage = me->GetHealth() - floorHealth;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_encounterDone)
        {
            events.Update(diff);
            if (events.ExecuteEvent() == EVENT_DESPAWN)
                me->DespawnOrUnsummon();
            return;
        }

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (CheckHealthPhases())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MANNOROTH_AGGRO:
                    Talk(SAY_MANNOROTH_AGGRO);
                    break;
                case EVENT_CHECK_PLAYERS:
                    if (!SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                    {
                        EnterEvadeMode(EvadeReason::NoHostiles);
                        return;
                    }
                    events.Repeat(3s);
                    break;
                case EVENT_SUMMON_DEBILITATORS:
                    for (Position const& pos : DebilitatorPos)
                        me->SummonCreature(NPC_DREADLORD_DEBILITATOR, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
                    break;
                case EVENT_SUMMON_DEVASTATOR:
                    SummonDemon(NPC_DOOMGUARD_DEVASTATOR);
                    events.Repeat(5s, 8s);
                    break;
                case EVENT_SUMMON_FELHOUND:
                    SummonDemon(NPC_FELHOUND);
                    events.Repeat(3s);
                    break;
                case EVENT_SUMMON_FELGUARD:
                    SummonDemon(NPC_FELGUARD);
                    events.Repeat(4s);
                    break;
                case EVENT_SUMMON_DOOMGUARD:
                    SummonDemon(NPC_DOOMGUARD_DEVASTATOR);
                    events.Repeat(5s);
                    break;
                case EVENT_EMBEDDED_BLADE:
                    Talk(SAY_MANNOROTH_SWORD);
                    DoCastSelf(SPELL_EMBEDDED_BLADE, true);
                    DoCastSelf(SPELL_EMBEDDED_BLADE_DUMMY, true);
                    events.ScheduleEvent(EVENT_EMBEDDED_BLADE_ILLIDAN, 3s);
                    break;
                case EVENT_EMBEDDED_BLADE_ILLIDAN:
                    if (Creature* illidan = instance->GetCreature(DATA_ILLIDAN_2))
                        illidan->AI()->Talk(SAY_ILLIDAN_SWORD);
                    break;
                case EVENT_SARGERAS_ILLIDAN:
                    if (Creature* illidan = instance->GetCreature(DATA_ILLIDAN_2))
                        illidan->AI()->Talk(SAY_ILLIDAN_SPELL);
                    events.ScheduleEvent(EVENT_SUMMON_FELHOUND, 3s);
                    break;
                case EVENT_SARGERAS_TYRANDE:
                    if (Creature* tyrande = instance->GetCreature(DATA_TYRANDE))
                    {
                        tyrande->AI()->Talk(SAY_TYRANDE_ARROWS);
                        tyrande->AI()->DoAction(ACTION_MANNOROTH_SARGERAS);
                    }
                    break;
                case EVENT_INFERNO_TYRANDE:
                    if (Creature* tyrande = instance->GetCreature(DATA_TYRANDE))
                    {
                        tyrande->AI()->Talk(SAY_TYRANDE_MANY_DEMONS);
                        tyrande->AI()->DoAction(ACTION_MANNOROTH_INFERNO);
                    }
                    events.ScheduleEvent(EVENT_GIFT_OF_SARGERAS_1, 5s);
                    break;
                case EVENT_GIFT_OF_SARGERAS_1:
                    if (Creature* illidan = instance->GetCreature(DATA_ILLIDAN_2))
                    {
                        illidan->AI()->Talk(SAY_ILLIDAN_BUFF_1);
                        illidan->CastSpell(illidan, SPELL_GIFT_OF_SARGERAS);
                    }
                    events.ScheduleEvent(EVENT_GIFT_OF_SARGERAS_2, 8s);
                    break;
                case EVENT_GIFT_OF_SARGERAS_2:
                    if (Creature* tyrande = instance->GetCreature(DATA_TYRANDE))
                        tyrande->AI()->Talk(SAY_TYRANDE_NO_1);
                    events.ScheduleEvent(EVENT_GIFT_OF_SARGERAS_3, 2s);
                    break;
                case EVENT_GIFT_OF_SARGERAS_3:
                    if (Creature* illidan = instance->GetCreature(DATA_ILLIDAN_2))
                        illidan->AI()->Talk(SAY_ILLIDAN_BUFF_2);
                    events.ScheduleEvent(EVENT_GIFT_OF_SARGERAS_4, 8s);
                    break;
                case EVENT_GIFT_OF_SARGERAS_4:
                    if (Creature* tyrande = instance->GetCreature(DATA_TYRANDE))
                        tyrande->AI()->Talk(SAY_TYRANDE_NO_2);
                    events.ScheduleEvent(EVENT_GIFT_OF_SARGERAS_5, 2s);
                    break;
                case EVENT_GIFT_OF_SARGERAS_5:
                    if (Creature* illidan = instance->GetCreature(DATA_ILLIDAN_2))
                        illidan->AI()->Talk(SAY_ILLIDAN_BUFF_3);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void EnsureVarothen()
    {
        // Captain Varo'then fights at his side; bring a new one after a wipe if the spawned one died
        Creature* varothen = instance->GetCreature(DATA_VAROTHEN);
        if (!varothen || !varothen->IsAlive())
            me->SummonCreature(NPC_VAROTHEN, VarothenPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
    }

    void SummonDemon(uint32 entry)
    {
        me->SummonCreature(entry, Trinity::Containers::SelectRandomContainerElement(DemonPos), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
    }

    bool CheckHealthPhases()
    {
        // Drains Varo'then if he is still alive when the fight turns against him
        if (!_felDrainDone && me->HealthBelowPct(90))
        {
            _felDrainDone = true;
            if (Creature* varothen = instance->GetCreature(DATA_VAROTHEN))
                if (varothen->IsAlive())
                {
                    DoCastAOE(SPELL_FEL_DRAIN);
                    return true;
                }
        }

        switch (_phase)
        {
            case 0:
                if (!me->HealthBelowPct(85))
                    return false;
                _phase = 1;
                events.CancelEvent(EVENT_SUMMON_DEVASTATOR);
                Talk(SAY_MANNOROTH_SARGERAS);
                events.ScheduleEvent(EVENT_SARGERAS_ILLIDAN, 15s);
                events.ScheduleEvent(EVENT_SARGERAS_TYRANDE, 23s);
                return true;
            case 1:
                if (!me->HealthBelowPct(70))
                    return false;
                _phase = 2;
                events.ScheduleEvent(EVENT_SUMMON_FELGUARD, 1s);
                return false;
            case 2:
                if (!me->HealthBelowPct(60))
                    return false;
                _phase = 3;
                events.ScheduleEvent(EVENT_SUMMON_DOOMGUARD, 1s);
                return false;
            case 3:
                if (!me->HealthBelowPct(50))
                    return false;
                _phase = 4;
                // The flood of demons ends; Tyrande calls down Elune's wrath on the rest
                events.CancelEvent(EVENT_SUMMON_FELHOUND);
                events.CancelEvent(EVENT_SUMMON_FELGUARD);
                events.CancelEvent(EVENT_SUMMON_DOOMGUARD);
                Talk(SAY_MANNOROTH_EVENT);
                events.ScheduleEvent(EVENT_INFERNO_TYRANDE, 20s);
                return true;
            case 4:
                if (!me->HealthBelowPct(26))
                    return false;
                _phase = 5;
                CompleteEncounter();
                return true;
            default:
                return false;
        }
    }

    void CompleteEncounter()
    {
        _encounterDone = true;
        Talk(SAY_MANNOROTH_DEATH);
        events.Reset();
        summons.DespawnAll();
        me->InterruptNonMeleeSpells(true);

        instance->SetBossState(BOSS_MANNOROTH, DONE);
        me->CombatStop(true);

        if (Creature* illidan = instance->GetCreature(DATA_ILLIDAN_2))
            illidan->AI()->DoAction(ACTION_MANNOROTH_END);
        if (Creature* tyrande = instance->GetCreature(DATA_TYRANDE))
            tyrande->AI()->DoAction(ACTION_MANNOROTH_END);

        events.ScheduleEvent(EVENT_DESPAWN, 5s);
    }

    uint8 _phase;
    uint8 _debilitatorsKilled;
    bool _felDrainDone;
    bool _bladeDone;
    bool _encounterDone;
};

// 55419 - Captain Varo'then
struct npc_mannoroth_varothen : public ScriptedAI
{
    npc_mannoroth_varothen(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
        me->SetImmuneToPC(_instance->GetData(DATA_EVENT_ILLIDAN_2) != DONE);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        Talk(SAY_VAROTHEN_AGGRO);
        _events.ScheduleEvent(EVENT_MAGNISTRIKE, 3s, 7s);

        if (Creature* mannoroth = _instance->GetCreature(BOSS_MANNOROTH))
            if (mannoroth->IsAlive() && !mannoroth->IsEngaged())
                DoZoneInCombat(mannoroth);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_VAROTHEN_DEATH);
        if (Creature* mannoroth = _instance->GetCreature(BOSS_MANNOROTH))
            mannoroth->AI()->DoAction(ACTION_VAROTHEN_DIED);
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
            if (eventId == EVENT_MAGNISTRIKE)
            {
                DoCastVictim(SPELL_MAGNISTRIKE);
                _events.Repeat(10s, 15s);
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

// 55762 - Dreadlord Debilitator
struct npc_mannoroth_dreadlord_debilitator : public ScriptedAI
{
    npc_mannoroth_dreadlord_debilitator(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_DEBILITATING_FLAY, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_DEBILITATING_FLAY)
            DoCastAOE(SPELL_DEBILITATING_FLAY);
    }

private:
    EventMap _events;
};

// 55519 - Doomguard Annihilator
struct npc_well_of_eternity_doomguard_annihilator : public ScriptedAI
{
    npc_well_of_eternity_doomguard_annihilator(Creature* creature) : ScriptedAI(creature) { }

    void JustEngagedWith(Unit* who) override
    {
        // The whole pack answers
        std::list<Creature*> doomguards;
        me->GetCreatureListWithEntryInGrid(doomguards, me->GetEntry(), 100.0f);
        for (Creature* doomguard : doomguards)
            if (doomguard != me && doomguard->IsAlive() && !doomguard->IsEngaged())
                doomguard->AI()->AttackStart(who);
    }
};

// 55510 - Abyssal Doombringer
struct npc_well_of_eternity_abyssal_doombringer : public ScriptedAI
{
    npc_well_of_eternity_abyssal_doombringer(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ABYSSAL_FLAMES, 5s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(3s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_ABYSSAL_FLAMES)
        {
            DoCastAOE(SPELL_ABYSSAL_FLAMES);
            _events.ScheduleEvent(EVENT_ABYSSAL_FLAMES, 3s);
        }
    }

private:
    EventMap _events;
};

enum IllidanMannorothStage
{
    STAGE_WAITING           = 0,
    STAGE_INTRO,
    STAGE_DEMONS,
    STAGE_TO_ELEMENTAL,
    STAGE_ELEMENTAL,
    STAGE_TO_VAROTHEN,
    STAGE_DONE
};

// 55532 - Illidan Stormrage (Mannoroth)
struct npc_well_of_eternity_illidan_2 : public ScriptedAI
{
    npc_well_of_eternity_illidan_2(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()),
        _stage(STAGE_WAITING), _pathPoint(0) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        if (_instance->GetData(DATA_EVENT_ILLIDAN_2) == DONE)
            _stage = STAGE_DONE;
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_stage != STAGE_WAITING || !who->IsPlayer() || who->ToPlayer()->IsGameMaster() || !me->IsWithinDistInMap(who, 10.0f))
            return;

        if (_instance->GetBossState(BOSS_MANNOROTH) == DONE)
            return;

        _stage = STAGE_INTRO;
        Talk(SAY_ILLIDAN_INTRO_1);
        _events.ScheduleEvent(EVENT_MALFURION_INTRO_1, 7s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id == POINT_ILLIDAN_PATH)
        {
            switch (_pathPoint)
            {
                case IllidanElementalPoint:
                    _stage = STAGE_ELEMENTAL;
                    // The doombringer may already be dead
                    if (!FindDoombringer())
                    {
                        AdvanceToVarothen(1s);
                        break;
                    }
                    _events.ScheduleEvent(EVENT_ILLIDAN_ELEMENTAL_1, 3s);
                    break;
                case IllidanAttackElementalPoint:
                    break;
                case IllidanVarothenPoint:
                    ReachVarothen();
                    break;
                default:
                    ++_pathPoint;
                    _events.ScheduleEvent(EVENT_ILLIDAN_NEXT_POINT, 100ms);
                    if (_pathPoint == 1)
                        if (Creature* tyrande = _instance->GetCreature(DATA_TYRANDE))
                            tyrande->AI()->DoAction(ACTION_TYRANDE_FOLLOW_1);
                    break;
            }
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_DOOMGUARD_DIED:
                if (_stage == STAGE_DEMONS && !me->FindNearestCreature(NPC_DOOMGUARD_ANNIHILATOR, 150.0f))
                    StartMoving();
                break;
            case ACTION_DOOMBRINGER_DIED:
                if (_stage == STAGE_ELEMENTAL && !FindDoombringer())
                    AdvanceToVarothen(5s);
                break;
            case ACTION_MANNOROTH_AGGRO:
                me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_MANNOROTH, IllidanMannorothPath[IllidanMannorothPoint]);
                break;
            case ACTION_MANNOROTH_RESET:
            case ACTION_MANNOROTH_END:
                me->RemoveAllAuras();
                me->InterruptNonMeleeSpells(false);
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
                case EVENT_MALFURION_INTRO_1:
                    if (Creature* malfurion = me->FindNearestCreature(NPC_MALFURION, 100.0f))
                        malfurion->AI()->Talk(SAY_MALFURION_INTRO_1);
                    _events.ScheduleEvent(EVENT_MALFURION_INTRO_2, 7s);
                    break;
                case EVENT_MALFURION_INTRO_2:
                    if (Creature* malfurion = me->FindNearestCreature(NPC_MALFURION, 100.0f))
                        malfurion->AI()->Talk(SAY_MALFURION_INTRO_2);
                    _events.ScheduleEvent(EVENT_ILLIDAN_INTRO_2, 7s);
                    break;
                case EVENT_ILLIDAN_INTRO_2:
                    Talk(SAY_ILLIDAN_INTRO_2);
                    _events.ScheduleEvent(EVENT_TYRANDE_INTRO_1, 7s);
                    break;
                case EVENT_TYRANDE_INTRO_1:
                    if (Creature* tyrande = _instance->GetCreature(DATA_TYRANDE))
                        tyrande->AI()->Talk(SAY_TYRANDE_INTRO_1);
                    _events.ScheduleEvent(EVENT_ILLIDAN_INTRO_3, 9s);
                    break;
                case EVENT_ILLIDAN_INTRO_3:
                    Talk(SAY_ILLIDAN_INTRO_3);
                    _events.ScheduleEvent(EVENT_TYRANDE_INTRO_2, 5s);
                    break;
                case EVENT_TYRANDE_INTRO_2:
                    if (Creature* tyrande = _instance->GetCreature(DATA_TYRANDE))
                    {
                        tyrande->AI()->Talk(SAY_TYRANDE_INTRO_2);
                        tyrande->CastSpell(tyrande, SPELL_BLESSING_OF_ELUNE);
                    }
                    _stage = STAGE_DEMONS;
                    // The Doomguard Annihilators may already be dead
                    if (!me->FindNearestCreature(NPC_DOOMGUARD_ANNIHILATOR, 150.0f))
                        StartMoving();
                    break;
                case EVENT_ILLIDAN_START_MOVING:
                    if (Creature* tyrande = _instance->GetCreature(DATA_TYRANDE))
                        tyrande->RemoveAurasDueToSpell(SPELL_BLESSING_OF_ELUNE);
                    Talk(SAY_ILLIDAN_DEMONS);
                    _pathPoint = 0;
                    me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_PATH, IllidanMannorothPath[_pathPoint]);
                    break;
                case EVENT_ILLIDAN_NEXT_POINT:
                    me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_PATH, IllidanMannorothPath[_pathPoint]);
                    break;
                case EVENT_ILLIDAN_ELEMENTAL_1:
                    Talk(SAY_ILLIDAN_ELEMENTAL_1);
                    _events.ScheduleEvent(EVENT_ILLIDAN_ELEMENTAL_2, 5s);
                    break;
                case EVENT_ILLIDAN_ELEMENTAL_2:
                    Talk(SAY_ILLIDAN_ELEMENTAL_2);
                    _events.ScheduleEvent(EVENT_TYRANDE_ELEMENTAL, 5s);
                    break;
                case EVENT_TYRANDE_ELEMENTAL:
                    if (Creature* tyrande = _instance->GetCreature(DATA_TYRANDE))
                        tyrande->AI()->Talk(SAY_TYRANDE_ELEMENTAL);
                    _events.ScheduleEvent(EVENT_ILLIDAN_ELEMENTAL_3, 7s);
                    break;
                case EVENT_ILLIDAN_ELEMENTAL_3:
                    Talk(SAY_ILLIDAN_ELEMENTAL_3);
                    _events.ScheduleEvent(EVENT_ILLIDAN_WATERS, 5s);
                    break;
                case EVENT_ILLIDAN_WATERS:
                    // Shields the group from the doombringer's flames
                    DoCastSelf(SPELL_WATERS_OF_ETERNITY);
                    _events.ScheduleEvent(EVENT_ILLIDAN_ELEMENTAL_4, 5s);
                    break;
                case EVENT_ILLIDAN_ELEMENTAL_4:
                    Talk(SAY_ILLIDAN_ELEMENTAL_4);
                    _events.ScheduleEvent(EVENT_ILLIDAN_ATTACK_ELEMENTAL, 14s);
                    break;
                case EVENT_ILLIDAN_ATTACK_ELEMENTAL:
                    if (Creature* doombringer = FindDoombringer())
                        doombringer->SetImmuneToPC(false);
                    _pathPoint = IllidanAttackElementalPoint;
                    me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_PATH, IllidanMannorothPath[_pathPoint]);
                    break;
                case EVENT_ILLIDAN_TO_VAROTHEN:
                    if (Creature* tyrande = _instance->GetCreature(DATA_TYRANDE))
                        tyrande->AI()->DoAction(ACTION_TYRANDE_FOLLOW_2);
                    _pathPoint = IllidanAttackElementalPoint + 1;
                    me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_PATH, IllidanMannorothPath[_pathPoint]);
                    break;
                default:
                    break;
            }
        }
    }

private:
    Creature* FindDoombringer()
    {
        if (Creature* doombringer = ObjectAccessor::GetCreature(*me, _doombringerGUID))
            return doombringer->IsAlive() ? doombringer : nullptr;

        Creature* doombringer = me->FindNearestCreature(NPC_ABYSSAL_DOOMBRINGER, 60.0f);
        if (doombringer)
            _doombringerGUID = doombringer->GetGUID();
        return doombringer;
    }

    void StartMoving()
    {
        _stage = STAGE_TO_ELEMENTAL;
        _events.ScheduleEvent(EVENT_ILLIDAN_START_MOVING, 5s);
    }

    void AdvanceToVarothen(Milliseconds delay)
    {
        _stage = STAGE_TO_VAROTHEN;
        _events.Reset();
        me->RemoveAurasDueToSpell(SPELL_WATERS_OF_ETERNITY);
        _events.ScheduleEvent(EVENT_ILLIDAN_TO_VAROTHEN, delay);
    }

    void ReachVarothen()
    {
        _stage = STAGE_DONE;
        _instance->SetData(DATA_EVENT_ILLIDAN_2, DONE);

        if (Creature* varothen = _instance->GetCreature(DATA_VAROTHEN))
            varothen->SetImmuneToPC(false);
        if (Creature* mannoroth = _instance->GetCreature(BOSS_MANNOROTH))
            mannoroth->SetImmuneToPC(false);

        Talk(SAY_ILLIDAN_VAROTHEN);
    }

    InstanceScript* _instance;
    EventMap _events;
    ObjectGuid _doombringerGUID;
    uint8 _stage;
    uint8 _pathPoint;
};

// 55524 - Tyrande Whisperwind (Mannoroth)
struct npc_well_of_eternity_tyrande : public ScriptedAI
{
    npc_well_of_eternity_tyrande(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()),
        _flayed(false), _pathPoint(0), _pathEnd(0) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_DEBILITATING_FLAY || _flayed)
            return;

        // Held by the dreadlords: she can only protect the group until they are dead
        _flayed = true;
        _events.CancelEvent(EVENT_TYRANDE_SHOT);
        me->InterruptNonMeleeSpells(false);
        Talk(SAY_TYRANDE_ELUNE);
        DoCastSelf(SPELL_BLESSING_OF_ELUNE);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_TYRANDE_FOLLOW_1:
                _pathPoint = 0;
                _pathEnd = TyrandeFirstStopPoint;
                _events.ScheduleEvent(EVENT_TYRANDE_NEXT_POINT, 100ms);
                break;
            case ACTION_TYRANDE_FOLLOW_2:
                _pathPoint = IllidanElementalPoint;
                _pathEnd = TyrandeSecondStopPoint;
                _events.ScheduleEvent(EVENT_TYRANDE_NEXT_POINT, 100ms);
                break;
            case ACTION_MANNOROTH_AGGRO:
                me->GetMotionMaster()->MovePoint(POINT_TYRANDE_MANNOROTH, TyrandeMannorothPos);
                break;
            case ACTION_DEBILITATOR_DIED:
                if (_flayed)
                {
                    _flayed = false;
                    me->RemoveAurasDueToSpell(SPELL_BLESSING_OF_ELUNE);
                    Talk(SAY_TYRANDE_CONTINUE);
                    _events.ScheduleEvent(EVENT_TYRANDE_SHOT, 1s);
                }
                break;
            case ACTION_MANNOROTH_SARGERAS:
                _events.CancelEvent(EVENT_TYRANDE_SHOT);
                _events.ScheduleEvent(EVENT_HAND_OF_ELUNE, 1s);
                break;
            case ACTION_MANNOROTH_INFERNO:
                _events.CancelEvent(EVENT_TYRANDE_SHOT);
                _events.CancelEvent(EVENT_HAND_OF_ELUNE);
                me->RemoveAurasDueToSpell(SPELL_HAND_OF_ELUNE);
                DoCastAOE(SPELL_WRATH_OF_ELUNE, true);
                break;
            case ACTION_MANNOROTH_RESET:
                ResetFight();
                break;
            case ACTION_MANNOROTH_END:
                ResetFight();
                Talk(SAY_TYRANDE_END);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_TYRANDE_PATH:
                if (_pathPoint < _pathEnd)
                {
                    ++_pathPoint;
                    _events.ScheduleEvent(EVENT_TYRANDE_NEXT_POINT, 100ms);
                }
                break;
            case POINT_TYRANDE_MANNOROTH:
                if (Creature* mannoroth = _instance->GetCreature(BOSS_MANNOROTH))
                {
                    if (!mannoroth->IsEngaged())
                        break;
                    // Both dreadlords may already have fallen while she was on her way
                    if (mannoroth->AI()->GetData(DATA_DEBILITATORS_DOWN))
                        _flayed = false;
                }
                Talk(SAY_TYRANDE_DEMONS);
                if (!_flayed)
                    _events.ScheduleEvent(EVENT_TYRANDE_SHOT, 3s);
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
                case EVENT_TYRANDE_NEXT_POINT:
                    me->GetMotionMaster()->MovePoint(POINT_TYRANDE_PATH, IllidanMannorothPath[_pathPoint]);
                    break;
                case EVENT_TYRANDE_SHOT:
                    DoCastAOE(SPELL_LUNAR_SHOT);
                    _events.Repeat(3s);
                    break;
                case EVENT_HAND_OF_ELUNE:
                    if (_flayed)
                        _events.Repeat(1s);
                    else
                        DoCastSelf(SPELL_HAND_OF_ELUNE);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void ResetFight()
    {
        _events.CancelEvent(EVENT_TYRANDE_SHOT);
        _events.CancelEvent(EVENT_HAND_OF_ELUNE);
        me->RemoveAllAuras();
        me->InterruptNonMeleeSpells(false);
        _flayed = false;
    }

    InstanceScript* _instance;
    EventMap _events;
    bool _flayed;
    uint8 _pathPoint;
    uint8 _pathEnd;
};

// 104998 - Gift of Sargeras
class spell_mannoroth_gift_of_sargeras : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GIFT_OF_SARGERAS_AOE });
    }

    void HandleAfterHit()
    {
        // Illidan shares the power with the group around him
        GetCaster()->CastSpell(GetCaster(), SPELL_GIFT_OF_SARGERAS_AOE, true);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_mannoroth_gift_of_sargeras::HandleAfterHit);
    }
};

void AddSC_boss_mannoroth()
{
    RegisterWellOfEternityCreatureAI(boss_mannoroth);
    RegisterWellOfEternityCreatureAI(npc_mannoroth_varothen);
    RegisterWellOfEternityCreatureAI(npc_mannoroth_dreadlord_debilitator);
    RegisterWellOfEternityCreatureAI(npc_well_of_eternity_doomguard_annihilator);
    RegisterWellOfEternityCreatureAI(npc_well_of_eternity_abyssal_doombringer);
    RegisterWellOfEternityCreatureAI(npc_well_of_eternity_illidan_2);
    RegisterWellOfEternityCreatureAI(npc_well_of_eternity_tyrande);
    RegisterSpellScript(spell_mannoroth_gift_of_sargeras);
}
