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

/*
 * Odyn, first encounter of the Trial of Valor.
 *
 * Stage 1: the raid fights Hymdall and Hyrja while Odyn watches from his throne and casts Draw Power.
 * Stage 2: once both are at 25% health they withdraw and Odyn leaps into the room.
 * Stage 3: at 55% health Odyn drops the Spear of Light for the storm abilities.
 * The encounter ends at 10% health; Odyn does not die.
 *
 * Spell ids, effects, durations and radii are from the 7.3.5 client data. Timers, the jump and summon positions and
 * the rune colour pairing are taken from the DestinyCore reference script and are NOT verified against retail.
 *
 * Not implemented, see ARGUSCORE_FIXES.md:
 *  - Hymdall and Hyrja rejoining the fight in turn during stage 2
 *  - Cleansing Flame (stage 3): the areatrigger shapes of most of its variants are unknown
 *  - Mythic only: Runic Brand / Radiant Smite
 *  - the loot chest and the way down to Helheim after the encounter
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "CreatureAI.h"
#include "CreatureAIImpl.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "trial_of_valor.h"

enum OdynSpells
{
    // Odyn
    SPELL_DRAW_POWER                    = 227503,
    SPELL_UNERRING_BLAST                = 227629,
    SPELL_UNERRING_BLAST_MISSILE        = 230989, // triggers 230990
    SPELL_ODYNS_TEST                    = 227626,
    SPELL_SPEAR_OF_LIGHT                = 228870, // missile, triggers 227712 (damage + summons 114467)
    SPELL_SHATTER                       = 231016,
    SPELL_GLOWING_FRAGMENT_AT           = 227782,
    SPELL_GLOWING_FRAGMENT              = 227781,
    SPELL_ARCING_STORM                  = 229254,
    SPELL_ARCING_STORM_DAMAGE           = 229255,
    SPELL_ARCING_STORM_STACK            = 229256,
    SPELL_STORMFORGED_SPEAR             = 228914,
    SPELL_STORMFORGED_SPEAR_DEBUFF      = 228932,
    SPELL_STORM_OF_JUSTICE              = 227807,
    SPELL_RAGING_TEMPEST_AT             = 227804,
    SPELL_RAGING_TEMPEST                = 227811,

    // Valarjar Runebearer
    SPELL_RUNEBEARER_SPAWN              = 230415,

    // Hymdall
    SPELL_DANCING_BLADE                 = 228003, // missile, triggers 228004 (damage + summons 114560)
    SPELL_DANCING_BLADE_AT              = 228006,
    SPELL_DANCING_BLADE_PERIODIC        = 228007,
    SPELL_HORN_OF_VALOR                 = 228012,
    SPELL_HORN_OF_VALOR_RESONANCE       = 228874,

    // Hyrja
    SPELL_EXPEL_LIGHT                   = 228029,
    SPELL_EXPEL_LIGHT_DAMAGE            = 228030,
    SPELL_SHIELD_OF_LIGHT               = 228162,

    // Hymdall and Hyrja
    SPELL_VALARJARS_BOND                = 228018,
    SPELL_REVIVIFY                      = 228171
};

enum OdynEvents
{
    // Odyn
    EVENT_DRAW_POWER = 1,
    EVENT_SPEAR_OF_LIGHT,
    EVENT_SHATTER,
    EVENT_STORMFORGED_SPEAR,
    EVENT_STORM_OF_JUSTICE,
    EVENT_CLEAR_DRAW_POWER,

    // Hymdall
    EVENT_DANCING_BLADE,
    EVENT_HORN_OF_VALOR,

    // Hyrja
    EVENT_EXPEL_LIGHT,
    EVENT_SHIELD_OF_LIGHT,

    // Hymdall and Hyrja
    EVENT_CHECK_BOND,

    // Valarjar Runebearer
    EVENT_CHECK_RUNE
};

enum OdynTexts
{
    // Odyn
    SAY_ODYN_STAGE_2                = 0, // Well done... so far! But I will judge for myself whether you are worthy!
    SAY_ODYN_STAGE_3                = 1, // It seems I have been too gentle. Have at thee!
    SAY_ODYN_UNERRING_BLAST         = 2, // A shocking weakness!
    SAY_ODYN_STORMFORGED_SPEAR      = 3, // Odyn targets you with a Stormforged Spear!
    SAY_ODYN_STORM_OF_JUSTICE       = 4, // Feel the fury of the storm!
    SAY_ODYN_DEFEATED               = 5, // ENOUGH! Your worth is proven! ...

    // Hymdall
    SAY_HYMDALL_HORN_ANNOUNCE       = 0,
    SAY_HYMDALL_HORN                = 1, // Only cowards fear the call of battle!

    // Hyrja
    SAY_HYRJA_AGGRO                 = 0, // Fall in line!
    SAY_HYRJA_SHIELD_ANNOUNCE       = 1
};

enum OdynActions
{
    ACTION_LIEUTENANT_ENGAGED = 1,  // Hymdall or Hyrja -> Odyn
    ACTION_LIEUTENANT_EVADED,       // Hymdall or Hyrja -> Odyn
    ACTION_LIEUTENANT_SUBDUED,      // Hymdall or Hyrja -> Odyn, sent when one of them drops to 25% health
    ACTION_DRAW_POWER_ENDED,        // Draw Power aura -> Odyn
    ACTION_UNERRING_BLAST_CAST,     // Unerring Blast -> Odyn
    ACTION_WITHDRAW,                // Odyn -> Hymdall and Hyrja
    ACTION_ENCOUNTER_RESET,         // Odyn -> Hymdall and Hyrja
    ACTION_ENCOUNTER_DONE           // Odyn -> Hymdall and Hyrja
};

enum OdynMisc
{
    POINT_LEAP_INTO_BATTLE  = 1,
    POINT_WITHDRAW          = 2,

    DATA_RUNE_INDEX         = 1,
    DATA_SUBDUED            = 2,

    STAGE_NOT_STARTED       = 0,
    STAGE_VALARJAR          = 1,
    STAGE_ODYN              = 2,
    STAGE_STORM             = 3,
    STAGE_DONE              = 4
};

uint32 const RuneCount = 5;

struct RuneData
{
    uint32 GameObjectData;
    uint32 RunicShieldSpell;
    uint32 BrandedSpell;
    uint32 DrawPowerSpell;
};

// Colour pairing taken from the reference script: green, blue, yellow, orange, purple
RuneData const Runes[RuneCount] =
{
    { DATA_VALARJAR_RUNE_GREEN,  227594, 227500, 227976 },
    { DATA_VALARJAR_RUNE_BLUE,   227595, 227499, 227975 },
    { DATA_VALARJAR_RUNE_YELLOW, 227596, 227498, 227974 },
    { DATA_VALARJAR_RUNE_ORANGE, 227597, 227491, 227973 },
    { DATA_VALARJAR_RUNE_PURPLE, 227598, 227490, 227961 }
};

Position const RunebearerPositions[RuneCount] =
{
    { 2466.094f, 573.3021f, 749.0782f },
    { 2496.595f, 501.7517f, 749.0782f },
    { 2465.967f, 484.0451f, 749.0782f },
    { 2409.269f, 572.1702f, 749.0782f },
    { 2409.139f, 485.3073f, 749.0782f }
};

Position const OdynLeapPosition     = { 2399.73f,  528.816f, 748.997f, 0.0f };
Position const HymdallWithdrawPos   = { 2402.68f,  477.41f,  772.893f, 0.0f };
Position const HyrjaWithdrawPos     = { 2403.665f, 582.083f, 772.89f,  0.0f };

float const ValarjarsBondRange      = 35.0f; // 228018 effect 1
float const RuneRadius              = 4.0f;
int32 const LieutenantSubduedPct    = 25;
int32 const OdynStormPct            = 55;
int32 const OdynDefeatedPct         = 10;

namespace
{
void GetAlivePlayers(Creature const* me, std::vector<Player*>& players)
{
    me->GetMap()->DoOnPlayers([&](Player* player)
    {
        if (player->IsAlive() && !player->IsGameMaster() && me->IsWithinDist(player, 200.0f))
            players.push_back(player);
    });
}
}

// 114263 - Odyn
struct boss_odyn_tov : public BossAI
{
    boss_odyn_tov(Creature* creature) : BossAI(creature, DATA_ODYN), _stage(STAGE_NOT_STARTED), _defeated(false), _runeActive() { }

    void JustAppeared() override
    {
        me->SetMaxPower(POWER_ENERGY, 100); // power is set to 0 in Creature::UpdateMaxPower
        me->SetReactState(REACT_PASSIVE);
        me->SetFaction(FACTION_FRIENDLY);
        _defeated = false;
        _lastMeleeTarget.Clear();

        if (instance->GetBossState(DATA_ODYN) == DONE)
            _stage = STAGE_DONE;
        else
        {
            _stage = STAGE_NOT_STARTED;
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_LIEUTENANT_ENGAGED:
                if (_stage == STAGE_NOT_STARTED)
                    StartEncounter();
                break;
            case ACTION_LIEUTENANT_EVADED:
                if (_stage == STAGE_VALARJAR)
                    ResetEncounter();
                break;
            case ACTION_LIEUTENANT_SUBDUED:
            {
                if (_stage != STAGE_VALARJAR)
                    break;

                // both have to be held at 25% health at the same time
                Creature* hymdall = instance->GetCreature(DATA_HYMDALL);
                Creature* hyrja = instance->GetCreature(DATA_HYRJA);
                if (hymdall && hyrja && hymdall->AI()->GetData(DATA_SUBDUED) && hyrja->AI()->GetData(DATA_SUBDUED))
                    StartStageTwo();
                break;
            }
            case ACTION_DRAW_POWER_ENDED:
                if (_stage != STAGE_VALARJAR && _stage != STAGE_ODYN)
                    break;
                for (uint32 i = 0; i < RuneCount; ++i)
                    if (_runeActive[i])
                        DoCastSelf(Runes[i].DrawPowerSpell, true);
                Talk(SAY_ODYN_UNERRING_BLAST);
                DoCastSelf(SPELL_UNERRING_BLAST);
                break;
            case ACTION_UNERRING_BLAST_CAST:
                // the damage of each missile is calculated when it lands, keep the rune bonus until then
                events.ScheduleEvent(EVENT_CLEAR_DRAW_POWER, 5s);
                break;
            default:
                break;
        }
    }

    void StartEncounter()
    {
        _stage = STAGE_VALARJAR;
        me->setActive(true);
        instance->SetBossState(DATA_ODYN, IN_PROGRESS);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);

        events.Reset();
        events.ScheduleEvent(EVENT_DRAW_POWER, 35s);
    }

    void StartStageTwo()
    {
        _stage = STAGE_ODYN;

        for (uint32 data : { DATA_HYMDALL, DATA_HYRJA })
            if (Creature* lieutenant = instance->GetCreature(data))
                lieutenant->AI()->DoAction(ACTION_WITHDRAW);

        Talk(SAY_ODYN_STAGE_2);
        me->SetFaction(FACTION_MONSTER_2);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->GetMotionMaster()->MoveJump(OdynLeapPosition, 25.0f, 10.0f, POINT_LEAP_INTO_BATTLE);
    }

    void StartStageThree()
    {
        _stage = STAGE_STORM;
        Talk(SAY_ODYN_STAGE_3);

        events.CancelEvent(EVENT_DRAW_POWER);
        events.CancelEvent(EVENT_SPEAR_OF_LIGHT);
        events.CancelEvent(EVENT_SHATTER);
        me->RemoveAurasDueToSpell(SPELL_DRAW_POWER);
        ClearDrawPower();

        DoCastSelf(SPELL_ARCING_STORM, true);
        events.ScheduleEvent(EVENT_STORM_OF_JUSTICE, 15s);
        events.ScheduleEvent(EVENT_STORMFORGED_SPEAR, 18s);
    }

    void FinishEncounter()
    {
        _stage = STAGE_DONE;
        events.Reset();
        ClearDrawPower();
        summons.DespawnAll();

        me->RemoveAllAuras();
        me->SetFaction(FACTION_FRIENDLY);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->CombatStop(true);

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_STORMFORGED_SPEAR_DEBUFF);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_STORM_OF_JUSTICE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->SetBossState(DATA_ODYN, DONE);

        for (uint32 data : { DATA_HYMDALL, DATA_HYRJA })
            if (Creature* lieutenant = instance->GetCreature(data))
                lieutenant->AI()->DoAction(ACTION_ENCOUNTER_DONE);

        Talk(SAY_ODYN_DEFEATED);
    }

    void ResetEncounter()
    {
        if (_stage == STAGE_NOT_STARTED || _stage == STAGE_DONE)
            return;

        _stage = STAGE_NOT_STARTED;
        events.Reset();
        ClearDrawPower();
        summons.DespawnAll();

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_STORMFORGED_SPEAR_DEBUFF);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_STORM_OF_JUSTICE);

        for (uint32 data : { DATA_HYMDALL, DATA_HYRJA })
            if (Creature* lieutenant = instance->GetCreature(data))
                lieutenant->AI()->DoAction(ACTION_ENCOUNTER_RESET);

        _DespawnAtEvade();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (_stage == STAGE_DONE)
            return;

        if (_stage == STAGE_ODYN || _stage == STAGE_STORM)
            ResetEncounter();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE || pointId != POINT_LEAP_INTO_BATTLE || _stage != STAGE_ODYN)
            return;

        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();
        events.ScheduleEvent(EVENT_SPEAR_OF_LIGHT, 5s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (_stage == STAGE_ODYN && me->HealthBelowPctDamaged(OdynStormPct, damage))
            StartStageThree();

        if (_stage == STAGE_DONE || _defeated)
            damage = 0;
        else if (_stage == STAGE_STORM && me->HealthBelowPctDamaged(OdynDefeatedPct, damage))
        {
            uint64 floor = me->CountPctFromMaxHealth(OdynDefeatedPct);
            damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;
            _defeated = true; // the encounter is closed on the next update, not from inside the damage calculation
        }
    }

    // Odyn's Test: every consecutive melee attack against the same target speeds Odyn up
    void DamageDealt(Unit* victim, uint32& /*damage*/, DamageEffectType damageType) override
    {
        if (damageType != DIRECT_DAMAGE || (_stage != STAGE_ODYN && _stage != STAGE_STORM))
            return;

        if (victim->GetGUID() == _lastMeleeTarget)
            DoCastSelf(SPELL_ODYNS_TEST, true);
        else
        {
            me->RemoveAurasDueToSpell(SPELL_ODYNS_TEST);
            _lastMeleeTarget = victim->GetGUID();
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_VALARJAR_RUNEBEARER)
            return;

        uint32 runeIndex = summon->AI()->GetData(DATA_RUNE_INDEX);
        if (runeIndex < RuneCount)
            SetRuneActive(runeIndex, false);
    }

    void SetRuneActive(uint32 runeIndex, bool active)
    {
        _runeActive[runeIndex] = active;
        if (GameObject* rune = instance->GetGameObject(Runes[runeIndex].GameObjectData))
            rune->SetGoState(active ? GO_STATE_ACTIVE : GO_STATE_READY);
    }

    void ClearDrawPower()
    {
        for (uint32 i = 0; i < RuneCount; ++i)
        {
            SetRuneActive(i, false);
            me->RemoveAurasDueToSpell(Runes[i].DrawPowerSpell);
        }

        summons.DespawnEntry(NPC_VALARJAR_RUNEBEARER);
        me->SetPower(POWER_ENERGY, 0);
    }

    void DrawPower()
    {
        std::vector<Player*> players;
        GetAlivePlayers(me, players);
        if (players.empty())
            return;

        Trinity::Containers::RandomShuffle(players);

        for (uint32 i = 0; i < RuneCount; ++i)
        {
            SetRuneActive(i, true);

            TempSummon* runebearer = me->SummonCreature(NPC_VALARJAR_RUNEBEARER, RunebearerPositions[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3s);
            if (!runebearer)
                continue;

            runebearer->AI()->SetData(DATA_RUNE_INDEX, i);
            runebearer->AI()->SetGUID(players[i % players.size()]->GetGUID(), DATA_RUNE_INDEX);
        }

        DoCastSelf(SPELL_DRAW_POWER);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_stage == STAGE_NOT_STARTED || _stage == STAGE_DONE)
            return;

        if (_defeated)
        {
            FinishEncounter();
            return;
        }

        // Odyn is not in combat himself while Hymdall and Hyrja are fighting
        if (_stage != STAGE_VALARJAR && me->HasReactState(REACT_AGGRESSIVE) && !UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_DRAW_POWER:
                DrawPower();
                events.ScheduleEvent(EVENT_DRAW_POWER, 65s);
                break;
            case EVENT_CLEAR_DRAW_POWER:
                ClearDrawPower();
                break;
            case EVENT_SPEAR_OF_LIGHT:
            {
                std::vector<Player*> players;
                GetAlivePlayers(me, players);
                Trinity::Containers::RandomResize(players, IsLFR() ? 3 : 5); // 227712 effect 3
                for (Player* player : players)
                    me->CastSpell(player->GetPosition(), SPELL_SPEAR_OF_LIGHT, true);

                events.ScheduleEvent(EVENT_SHATTER, 5s);
                events.ScheduleEvent(EVENT_SPEAR_OF_LIGHT, 12s, 15s);
                break;
            }
            case EVENT_SHATTER:
            {
                std::vector<Creature*> spears;
                for (ObjectGuid const& guid : summons)
                    if (Creature* summon = ObjectAccessor::GetCreature(*me, guid))
                        if (summon->GetEntry() == NPC_SPEAR_OF_LIGHT)
                            spears.push_back(summon);

                if (spears.empty())
                    break;

                DoCastAOE(SPELL_SHATTER, true);
                for (Creature* spear : spears)
                {
                    // 231016 effect 1: five fragments for each spear
                    for (uint32 i = 0; i < 5; ++i)
                        me->CastSpell(spear->GetRandomPoint(spear->GetPosition(), 20.0f), SPELL_GLOWING_FRAGMENT_AT, true);

                    spear->DespawnOrUnsummon();
                }
                break;
            }
            case EVENT_STORM_OF_JUSTICE:
                Talk(SAY_ODYN_STORM_OF_JUSTICE);
                DoCastAOE(SPELL_STORM_OF_JUSTICE, true);
                events.ScheduleEvent(EVENT_STORM_OF_JUSTICE, 12s);
                break;
            case EVENT_STORMFORGED_SPEAR:
                if (Unit* victim = me->GetVictim())
                {
                    Talk(SAY_ODYN_STORMFORGED_SPEAR, victim);
                    DoCast(victim, SPELL_STORMFORGED_SPEAR);
                }
                events.ScheduleEvent(EVENT_STORMFORGED_SPEAR, 16s);
                break;
            default:
                break;
        }
    }

private:
    uint8 _stage;
    bool _defeated;
    std::array<bool, RuneCount> _runeActive;
    ObjectGuid _lastMeleeTarget;
};

// 114361 - Hymdall
// 114360 - Hyrja
struct npc_valarjar_lieutenant_tov : public ScriptedAI
{
    npc_valarjar_lieutenant_tov(Creature* creature, uint32 partnerData, Position const& withdrawPosition) : ScriptedAI(creature),
        _instance(creature->GetInstanceScript()), _partnerData(partnerData), _withdrawPosition(withdrawPosition),
        _subdued(false), _pendingSubdue(false), _withdrawn(false) { }

    void JustAppeared() override
    {
        _events.Reset();
        _subdued = false;
        _pendingSubdue = false;

        // the template faction is the friendly one they have before and after the encounter
        if (_instance->GetBossState(DATA_ODYN) == DONE)
        {
            me->SetReactState(REACT_PASSIVE);
            _withdrawn = true;
        }
        else
        {
            _withdrawn = false;
            me->SetFaction(FACTION_MONSTER_2);
            me->SetReactState(REACT_AGGRESSIVE);
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        }
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 2);
        me->setActive(true);
        DoZoneInCombat();

        if (Creature* partner = _instance->GetCreature(_partnerData))
            if (!partner->IsEngaged())
                DoZoneInCombat(partner);

        if (Creature* odyn = _instance->GetCreature(DATA_ODYN))
            odyn->AI()->DoAction(ACTION_LIEUTENANT_ENGAGED);

        _events.ScheduleEvent(EVENT_CHECK_BOND, 1s);
        ScheduleAbilities();
    }

    virtual void ScheduleAbilities() = 0;
    virtual void ExecuteAbility(uint32 eventId) = 0;

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (_withdrawn)
            return;

        if (Creature* odyn = _instance->GetCreature(DATA_ODYN))
            odyn->AI()->DoAction(ACTION_LIEUTENANT_EVADED);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_WITHDRAW:
            case ACTION_ENCOUNTER_DONE:
                if (action == ACTION_ENCOUNTER_DONE)
                    me->SetFaction(FACTION_FRIENDLY);

                if (_withdrawn)
                    break;

                _withdrawn = true;
                _events.Reset();
                _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                me->InterruptNonMeleeSpells(true);
                me->RemoveAurasDueToSpell(SPELL_VALARJARS_BOND);
                me->SetReactState(REACT_PASSIVE);
                me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                me->AttackStop();
                me->CombatStop(true);
                me->GetMotionMaster()->MoveJump(_withdrawPosition, 25.0f, 10.0f, POINT_WITHDRAW);
                break;
            case ACTION_ENCOUNTER_RESET:
                _events.Reset();
                _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                me->DespawnOrUnsummon(0s, 30s);
                break;
            default:
                break;
        }
    }

    // At 25% health they stop taking damage and try to heal themselves with Revivify
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (_withdrawn || _subdued)
        {
            damage = 0;
            return;
        }

        if (!me->HealthBelowPctDamaged(LieutenantSubduedPct, damage))
            return;

        uint64 floor = me->CountPctFromMaxHealth(LieutenantSubduedPct);
        damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;

        _subdued = true;
        _pendingSubdue = true; // handled on the next update, not from inside the damage calculation
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_SUBDUED ? uint32(_subdued) : 0;
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        // Revivify went through: the other one was not brought down in time
        if (spellInfo->Id == SPELL_REVIVIFY)
            _subdued = false;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_withdrawn || !UpdateVictim())
            return;

        if (_pendingSubdue)
        {
            _pendingSubdue = false;
            me->InterruptNonMeleeSpells(true);
            DoCastSelf(SPELL_REVIVIFY);

            if (Creature* odyn = _instance->GetCreature(DATA_ODYN))
                odyn->AI()->DoAction(ACTION_LIEUTENANT_SUBDUED);

            return;
        }

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        // Revivify was stopped before it finished: they stay at 25% health and keep trying
        if (_subdued)
        {
            DoCastSelf(SPELL_REVIVIFY);
            return;
        }

        switch (uint32 eventId = _events.ExecuteEvent())
        {
            case 0:
                break;
            case EVENT_CHECK_BOND:
            {
                Creature* partner = _instance->GetCreature(_partnerData);
                if (partner && partner->IsAlive() && me->IsWithinDist2d(partner, ValarjarsBondRange))
                {
                    if (!me->HasAura(SPELL_VALARJARS_BOND))
                        DoCastSelf(SPELL_VALARJARS_BOND, true);
                }
                else
                    me->RemoveAurasDueToSpell(SPELL_VALARJARS_BOND);

                _events.ScheduleEvent(EVENT_CHECK_BOND, 1s);
                break;
            }
            default:
                ExecuteAbility(eventId);
                break;
        }
    }

protected:
    InstanceScript* _instance;
    EventMap _events;

private:
    uint32 _partnerData;
    Position _withdrawPosition;
    bool _subdued;
    bool _pendingSubdue;
    bool _withdrawn;
};

// 114361 - Hymdall
struct npc_hymdall_tov : public npc_valarjar_lieutenant_tov
{
    npc_hymdall_tov(Creature* creature) : npc_valarjar_lieutenant_tov(creature, DATA_HYRJA, HymdallWithdrawPos) { }

    void ScheduleAbilities() override
    {
        _events.ScheduleEvent(EVENT_DANCING_BLADE, 20s);
        _events.ScheduleEvent(EVENT_HORN_OF_VALOR, 75s);
    }

    void ExecuteAbility(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_DANCING_BLADE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_DANCING_BLADE);
                _events.ScheduleEvent(EVENT_DANCING_BLADE, 20s);
                break;
            case EVENT_HORN_OF_VALOR:
                Talk(SAY_HYMDALL_HORN_ANNOUNCE);
                Talk(SAY_HYMDALL_HORN);
                DoCastAOE(SPELL_HORN_OF_VALOR);
                _events.ScheduleEvent(EVENT_HORN_OF_VALOR, 75s);
                break;
            default:
                break;
        }
    }
};

// 114360 - Hyrja
struct npc_hyrja_tov : public npc_valarjar_lieutenant_tov
{
    npc_hyrja_tov(Creature* creature) : npc_valarjar_lieutenant_tov(creature, DATA_HYMDALL, HyrjaWithdrawPos), _expelLightCount(0) { }

    void ScheduleAbilities() override
    {
        Talk(SAY_HYRJA_AGGRO);
        _expelLightCount = 0;
        _events.ScheduleEvent(EVENT_EXPEL_LIGHT, 20s);
        _events.ScheduleEvent(EVENT_SHIELD_OF_LIGHT, 30s);
    }

    void ExecuteAbility(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_EXPEL_LIGHT:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_EXPEL_LIGHT);
                // two casts 20 seconds apart, then a longer pause
                _events.ScheduleEvent(EVENT_EXPEL_LIGHT, (++_expelLightCount % 2) ? 20s : 55s);
                break;
            case EVENT_SHIELD_OF_LIGHT:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                {
                    Talk(SAY_HYRJA_SHIELD_ANNOUNCE, target);
                    me->SetFacingToObject(target);
                    DoCast(target, SPELL_SHIELD_OF_LIGHT);
                }
                _events.ScheduleEvent(EVENT_SHIELD_OF_LIGHT, 35s);
                break;
            default:
                break;
        }
    }

private:
    uint8 _expelLightCount;
};

// 114996 - Valarjar Runebearer
struct npc_valarjar_runebearer_tov : public ScriptedAI
{
    npc_valarjar_runebearer_tov(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _runeIndex(RuneCount) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER_2);
        DoCastSelf(SPELL_RUNEBEARER_SPAWN, true);
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type != DATA_RUNE_INDEX || value >= RuneCount)
            return;

        _runeIndex = value;
        DoCastSelf(Runes[_runeIndex].RunicShieldSpell, true);
        _events.ScheduleEvent(EVENT_CHECK_RUNE, 500ms);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_RUNE_INDEX ? _runeIndex : 0;
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type != DATA_RUNE_INDEX || _runeIndex >= RuneCount)
            return;

        Player* target = ObjectAccessor::GetPlayer(*me, guid);
        if (!target)
            return;

        _targetGuid = guid;
        AttackStart(target);
        // Branded: the Runebearer fixates the player it is cast on
        DoCast(target, Runes[_runeIndex].BrandedSpell, true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        RemoveBrand();
    }

    void OnDespawn() override
    {
        RemoveBrand();
    }

    void RemoveBrand()
    {
        if (_runeIndex >= RuneCount)
            return;

        if (Player* target = ObjectAccessor::GetPlayer(*me, _targetGuid))
            target->RemoveAurasDueToSpell(Runes[_runeIndex].BrandedSpell, me->GetGUID());
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_CHECK_RUNE)
        {
            // the Runic Shield only drops while the Runebearer stands in the rune of its own colour
            GameObject* rune = _instance->GetGameObject(Runes[_runeIndex].GameObjectData);
            if (rune && me->IsWithinDist2d(rune, RuneRadius))
                me->RemoveAurasDueToSpell(Runes[_runeIndex].RunicShieldSpell);
            else if (!me->HasAura(Runes[_runeIndex].RunicShieldSpell))
                DoCastSelf(Runes[_runeIndex].RunicShieldSpell, true);

            _events.ScheduleEvent(EVENT_CHECK_RUNE, 500ms);
        }

        UpdateVictim();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    uint32 _runeIndex;
    ObjectGuid _targetGuid;
};

// 114560 - Dancing Blade
// 114485 - Raging Tempest
template<uint32 AreaTriggerSpellId>
struct npc_tov_areatrigger_holder : public NullCreatureAI
{
    npc_tov_areatrigger_holder(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->CastSpell(me, AreaTriggerSpellId, true);

        // summoned by Hymdall or by a player's aura; Odyn removes them when the encounter stops
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* odyn = instance->GetCreature(DATA_ODYN))
                if (odyn->IsAIEnabled())
                    odyn->AI()->JustSummoned(me);
    }
};

// 114467 - Spear of Light
struct npc_spear_of_light_tov : public NullCreatureAI
{
    npc_spear_of_light_tov(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
    }
};

// 227503 - Draw Power
class spell_odyn_draw_power : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // Odyn reaches 100 energy when the aura ends
        int32 totalTicks = std::max<int32>(1, aurEff->GetTotalTicks());
        GetTarget()->SetPower(POWER_ENERGY, std::min<int32>(100, int32(aurEff->GetTickNumber()) * 100 / totalTicks));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Creature* odyn = GetTarget()->ToCreature())
            if (odyn->IsAIEnabled())
                odyn->AI()->DoAction(ACTION_DRAW_POWER_ENDED);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_odyn_draw_power::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_odyn_draw_power::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 227629 - Unerring Blast
class spell_odyn_unerring_blast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNERRING_BLAST_MISSILE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_UNERRING_BLAST_MISSILE, true);
    }

    void HandleAfterCast()
    {
        if (Creature* odyn = GetCaster()->ToCreature())
            if (odyn->IsAIEnabled())
                odyn->AI()->DoAction(ACTION_UNERRING_BLAST_CAST);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_odyn_unerring_blast::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_odyn_unerring_blast::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_odyn_unerring_blast::HandleAfterCast);
    }
};

// 229254 - Arcing Storm
class spell_odyn_arcing_storm : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ARCING_STORM_DAMAGE, SPELL_ARCING_STORM_STACK });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Creature* odyn = GetTarget()->ToCreature();
        if (!odyn || !odyn->IsAIEnabled())
            return;

        if (Unit* target = odyn->AI()->SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
            odyn->CastSpell(target, SPELL_ARCING_STORM_DAMAGE, true);

        // the bolts hit harder the longer the stage lasts
        odyn->CastSpell(odyn, SPELL_ARCING_STORM_STACK, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_odyn_arcing_storm::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 227808 - Storm of Justice
// 228030 - Expel Light
// These hit "every unit" by client data and rely on server-side conditions to mean "every player"
template<Targets Target, bool ExcludeCaster>
class spell_tov_players_only : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target) { return !target->IsPlayer() || (ExcludeCaster && target == caster); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tov_players_only::FilterTargets, EFFECT_0, Target);
    }
};

// 228012 - Horn of Valor
class spell_hymdall_horn_of_valor : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HORN_OF_VALOR_RESONANCE });
    }

    // every player resonates and damages the players standing next to them
    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        caster->GetMap()->DoOnPlayers([caster](Player* player)
        {
            if (player->IsAlive() && !player->IsGameMaster() && caster->IsWithinDist(player, 300.0f))
                player->CastSpell(player->GetPosition(), SPELL_HORN_OF_VALOR_RESONANCE,
                    CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(caster->GetGUID()));
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hymdall_horn_of_valor::HandleAfterCast);
    }
};

// 228029 - Expel Light
class spell_hyrja_expel_light : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EXPEL_LIGHT_DAMAGE });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget()->GetPosition(), SPELL_EXPEL_LIGHT_DAMAGE, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_hyrja_expel_light::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 227782 - Glowing Fragment
struct at_odyn_glowing_fragment : AreaTriggerAI
{
    at_odyn_glowing_fragment(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        // 227781 targets its caster
        unit->CastSpell(unit, SPELL_GLOWING_FRAGMENT, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(at->GetCasterGuid()));
        at->Remove();
    }
};

// 228006 - Dancing Blade
struct at_hymdall_dancing_blade : AreaTriggerAI
{
    at_hymdall_dancing_blade(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->IsPlayer())
            unit->CastSpell(unit, SPELL_DANCING_BLADE_PERIODIC, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(at->GetCasterGuid()));
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_DANCING_BLADE_PERIODIC);
    }
};

// 227804 - Raging Tempest
struct at_odyn_raging_tempest : AreaTriggerAI
{
    at_odyn_raging_tempest(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->IsPlayer())
            unit->CastSpell(unit, SPELL_RAGING_TEMPEST, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(at->GetCasterGuid()));
    }
};

void AddSC_boss_odyn_tov()
{
    RegisterTrialOfValorCreatureAI(boss_odyn_tov);
    RegisterTrialOfValorCreatureAI(npc_hymdall_tov);
    RegisterTrialOfValorCreatureAI(npc_hyrja_tov);
    RegisterTrialOfValorCreatureAI(npc_valarjar_runebearer_tov);
    RegisterTrialOfValorCreatureAI(npc_spear_of_light_tov);
    new GenericCreatureScript<npc_tov_areatrigger_holder<SPELL_DANCING_BLADE_AT>>("npc_dancing_blade_tov");
    new GenericCreatureScript<npc_tov_areatrigger_holder<SPELL_RAGING_TEMPEST_AT>>("npc_raging_tempest_tov");
    RegisterSpellScript(spell_odyn_draw_power);
    RegisterSpellScript(spell_odyn_unerring_blast);
    RegisterSpellScript(spell_odyn_arcing_storm);
    RegisterSpellScriptWithArgs((spell_tov_players_only<TARGET_UNIT_DEST_AREA_ENTRY, false>), "spell_tov_players_only");
    RegisterSpellScriptWithArgs((spell_tov_players_only<TARGET_UNIT_DEST_AREA_ENTRY, true>), "spell_tov_other_players_only");
    RegisterSpellScript(spell_hymdall_horn_of_valor);
    RegisterSpellScript(spell_hyrja_expel_light);
    RegisterAreaTriggerAI(at_odyn_glowing_fragment);
    RegisterAreaTriggerAI(at_hymdall_dancing_blade);
    RegisterAreaTriggerAI(at_odyn_raging_tempest);
}
