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
#include "Containers.h"
#include "halls_of_origination.h"
#include "InstanceScript.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

namespace HallsOfOrigination::Ammunae
{
enum Spells
{
    // Ammunae
    SPELL_ZERO_ENERGY_ZERO_REGEN                = 72242,
    SPELL_WITHER                                = 76043,
    SPELL_CONSUME_LIFE_ENERGY                   = 75725,
    SPELL_CONSUME_LIFE_ENERGY_ENERGIZE          = 75665,
    SPELL_CONSUME_LIFE_ENERGY_BURN_MANA         = 75718,
    SPELL_CONSUME_LIFE_ENERGY_BURN_ENERGY       = 79766,
    SPELL_CONSUME_LIFE_ENERGY_BURN_RAGE         = 79767,
    SPELL_CONSUME_LIFE_ENERGY_BURN_RUNIC_POWER  = 79768,
    SPELL_CONSUME_LIFE_ENERGY_BURN_FOCUS        = 80968,
    SPELL_RAMPANT_GROWTH                        = 75790,
    SPELL_SUMMON_BLOODPETAL_BLOSSOM             = 75774,

    // Seedling Pod
    SPELL_ENERGIZE                              = 75657,
    SPELL_ENERGIZING_GROWTH                     = 75624,
    SPELL_SEEDLING_POD_VISUAL                   = 75687,

    // Bloodpetal Blossom / Sprout
    SPELL_SUBMERGE                              = 76486,
    SPELL_EMERGE                                = 76485,
    SPELL_BLOODPETAL_BLOSSOM                    = 75768,
    SPELL_THORN_SLASH                           = 76044,
    SPELL_SUMMON_BLOODPETAL_SPROUT              = 75795,
    SPELL_BLOODPETAL_BLOOM_STATE                = 75770,
    SPELL_FIXATE                                = 73686,

    // Spore
    SPELL_SPORE_CLOUD                           = 75701
};

enum Texts
{
    SAY_AGGRO               = 0,
    SAY_RAMPANT_GROWTH      = 1,
    SAY_DEATH               = 2,
    SAY_SLAY                = 3
};

enum Events
{
    // Ammunae
    EVENT_WITHER = 1,
    EVENT_CONSUME_LIFE_ENERGY,
    EVENT_RAMPANT_GROWTH,
    EVENT_SUMMON_SEEDLING_POD,
    EVENT_SUMMON_BLOODPETAL_BLOSSOM,
    EVENT_SUMMON_SPORE,

    // Bloodpetal Blossom / Sprout
    EVENT_ENGAGE_PLAYERS,
    EVENT_TRANSFORM,
    EVENT_EMERGE,
    EVENT_THORN_SLASH,
    EVENT_FIXATE
};

enum Misc
{
    // 4.3.4 serverside summon spells 75621 (Seedling Pod) and 75695 (Spore, at the caster) do not exist in the 7.3.5
    // client data; they are replaced by plain summons. The encounter journal places the pods 14 yards from Ammunae.
    SEEDLING_POD_SUMMON_RADIUS = 14
};

bool IsSeedlingPod(WorldObject const* target)
{
    return target->GetEntry() == NPC_SEEDLING_POD || target->GetEntry() == NPC_SEEDLING_POD_2;
}

// The 4.3.4 serverside spells 75771 / 75791 summoned a Bloodpetal Blossom / Sprout at the pod's position. Ammunae summons
// them directly so they join its summon list and despawn with the encounter.
void SummonFromPod(Unit* ammunae, Creature* pod, uint32 entry, Milliseconds podDespawnDelay)
{
    if (!ammunae || !pod)
        return;

    ammunae->SummonCreature(entry, pod->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s);
    pod->DespawnOrUnsummon(podDespawnDelay);
}

// 39731 - Ammunae
struct boss_ammunae : public BossAI
{
    boss_ammunae(Creature* creature) : BossAI(creature, BOSS_AMMUNAE), _firstDrainLifeEnergyCycle(true) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        PrepareEnergy();
    }

    void Reset() override
    {
        _Reset();
        _firstDrainLifeEnergyCycle = true;
        PrepareEnergy();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_SUMMON_SEEDLING_POD, 7s);
        events.ScheduleEvent(EVENT_SUMMON_SEEDLING_POD, 14s, 15s);
        events.ScheduleEvent(EVENT_WITHER, 7s, 9s);
        events.ScheduleEvent(EVENT_CONSUME_LIFE_ENERGY, 21s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _JustDied();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY, victim);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || !CheckInRoom())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_WITHER:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_WITHER);
                    break;
                case EVENT_CONSUME_LIFE_ENERGY:
                    DoCastAOE(SPELL_CONSUME_LIFE_ENERGY);
                    events.Repeat(20s);
                    events.ScheduleEvent(EVENT_SUMMON_SEEDLING_POD, 6s);
                    events.ScheduleEvent(EVENT_RAMPANT_GROWTH, 6s);
                    // Alternates between a Bloodpetal Blossom and a Spore
                    if (_firstDrainLifeEnergyCycle)
                        events.ScheduleEvent(EVENT_SUMMON_BLOODPETAL_BLOSSOM, 6s);
                    else
                        events.ScheduleEvent(EVENT_SUMMON_SPORE, 7s);
                    _firstDrainLifeEnergyCycle = !_firstDrainLifeEnergyCycle;
                    events.ScheduleEvent(EVENT_SUMMON_SEEDLING_POD, 14s, 15s);
                    events.ScheduleEvent(EVENT_WITHER, 7s, 8s);
                    break;
                case EVENT_RAMPANT_GROWTH:
                    if (me->GetPower(POWER_ENERGY) >= me->GetMaxPower(POWER_ENERGY))
                    {
                        Talk(SAY_RAMPANT_GROWTH);
                        DoCastAOE(SPELL_RAMPANT_GROWTH);
                        events.RescheduleEvent(EVENT_SUMMON_SEEDLING_POD, 11s);
                        events.RescheduleEvent(EVENT_WITHER, 3s);
                    }
                    break;
                case EVENT_SUMMON_SEEDLING_POD:
                {
                    Position pos = me->GetPosition();
                    me->MovePositionToFirstCollision(pos, float(SEEDLING_POD_SUMMON_RADIUS), frand(0.0f, float(2 * M_PI)));
                    me->SummonCreature(NPC_SEEDLING_POD, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 2s);
                    break;
                }
                case EVENT_SUMMON_BLOODPETAL_BLOSSOM:
                    DoCastAOE(SPELL_SUMMON_BLOODPETAL_BLOSSOM);
                    break;
                case EVENT_SUMMON_SPORE:
                    me->SummonCreature(NPC_AMMUNAE_SPORE, me->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 31s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    // Ammunae only gains energy from the Seedling Pods
    void PrepareEnergy()
    {
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->SetPower(POWER_ENERGY, 0);
        if (!me->HasAura(SPELL_ZERO_ENERGY_ZERO_REGEN))
            DoCastSelf(SPELL_ZERO_ENERGY_ZERO_REGEN, true);
    }

    bool _firstDrainLifeEnergyCycle;
};

// 40550 - Seedling Pod
struct npc_ammunae_seedling_pod : public NullCreatureAI
{
    npc_ammunae_seedling_pod(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        // Short-lived visual pod (4.3.4 serverside spell 75688)
        if (Creature* visual = me->SummonCreature(NPC_SEEDLING_POD_VISUAL, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 2600ms))
            visual->CastSpell(visual, SPELL_SEEDLING_POD_VISUAL, true);

        DoCastSelf(SPELL_ENERGIZING_GROWTH, true);
        DoCastSelf(SPELL_ENERGIZE, true);
        me->SetUninteractible(false);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(1200ms);
    }
};

// Shared submerge / emerge behaviour of the Bloodpetal Blossom (40620) and Bloodpetal Sprout (40630)
struct npc_ammunae_bloodpetal_base : public ScriptedAI
{
    npc_ammunae_bloodpetal_base(Creature* creature) : ScriptedAI(creature) { }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(2s);
    }

    void JustSummoned(Creature* summon) override
    {
        summon->CastSpell(summon, SPELL_BLOODPETAL_BLOOM_STATE, true);
        summon->DespawnOrUnsummon(2600ms);
    }

protected:
    // 4.3.4 serverside spell 75769 summoned this blossom visual on the add
    void SummonBloomVisual()
    {
        me->SummonCreature(NPC_BLOODPETAL_BLOSSOM_VISUAL, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 3s);
    }

    void Emerge()
    {
        me->RemoveAurasDueToSpell(SPELL_SUBMERGE);
        DoCastSelf(SPELL_EMERGE);
        me->SetUninteractible(false);
    }

    EventMap _events;
};

// 40620 - Bloodpetal Blossom
struct npc_ammunae_bloodpetal_blossom : public npc_ammunae_bloodpetal_base
{
    npc_ammunae_bloodpetal_blossom(Creature* creature) : npc_ammunae_bloodpetal_base(creature) { }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_SUBMERGE, true);
        _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        UpdateVictim();

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENGAGE_PLAYERS:
                    DoZoneInCombat();
                    _events.ScheduleEvent(EVENT_TRANSFORM, 1s);
                    break;
                case EVENT_TRANSFORM:
                    DoCastSelf(SPELL_BLOODPETAL_BLOSSOM);
                    SummonBloomVisual();
                    _events.ScheduleEvent(EVENT_EMERGE, 4900ms);
                    break;
                case EVENT_EMERGE:
                    Emerge();
                    _events.ScheduleEvent(EVENT_THORN_SLASH, 3s);
                    break;
                case EVENT_THORN_SLASH:
                    DoCastVictim(SPELL_THORN_SLASH);
                    _events.Repeat(8s);
                    break;
                default:
                    break;
            }
        }
    }
};

// 40630 - Bloodpetal Sprout
struct npc_ammunae_bloodpetal_sprout : public npc_ammunae_bloodpetal_base
{
    npc_ammunae_bloodpetal_sprout(Creature* creature) : npc_ammunae_bloodpetal_base(creature) { }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_SUBMERGE, true);
        _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 400ms);
    }

    void UpdateAI(uint32 diff) override
    {
        UpdateVictim();

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENGAGE_PLAYERS:
                    DoZoneInCombat();
                    _events.ScheduleEvent(EVENT_TRANSFORM, 1200ms);
                    break;
                case EVENT_TRANSFORM:
                    DoCastSelf(SPELL_SUMMON_BLOODPETAL_SPROUT);
                    SummonBloomVisual();
                    _events.ScheduleEvent(EVENT_EMERGE, 5s);
                    break;
                case EVENT_EMERGE:
                    Emerge();
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true))
                        DoCast(target, SPELL_FIXATE);
                    _events.ScheduleEvent(EVENT_FIXATE, 5s);
                    break;
                case EVENT_FIXATE:
                    DoCastVictim(SPELL_FIXATE);
                    _events.Repeat(5s);
                    break;
                default:
                    break;
            }
        }
    }
};

// 40585 - Spore
struct npc_ammunae_spore : public ScriptedAI
{
    npc_ammunae_spore(Creature* creature) : ScriptedAI(creature), _cloudReleased(false) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 1s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        // The spore leaves a Spore Cloud behind when it "dies"; it stays as an untargetable cloud for 30 seconds
        if (damage < me->GetHealth())
            return;

        damage = me->GetHealth() - 1;
        if (_cloudReleased)
            return;

        _cloudReleased = true;
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->StopMoving();
        me->SetUninteractible(true);
        DoCastSelf(SPELL_SPORE_CLOUD, true);
        me->DespawnOrUnsummon(30s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_cloudReleased)
            return;

        UpdateVictim();

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENGAGE_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoZoneInCombat();
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _cloudReleased;
};

// 75725 - Consume Life Energy
class spell_ammunae_consume_life_energy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_CONSUME_LIFE_ENERGY_BURN_MANA,
            SPELL_CONSUME_LIFE_ENERGY_BURN_RAGE,
            SPELL_CONSUME_LIFE_ENERGY_BURN_RUNIC_POWER,
            SPELL_CONSUME_LIFE_ENERGY_BURN_FOCUS,
            SPELL_CONSUME_LIFE_ENERGY_BURN_ENERGY,
            SPELL_CONSUME_LIFE_ENERGY_ENERGIZE
        });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_CONSUME_LIFE_ENERGY_ENERGIZE, true);

        Player* player = GetHitPlayer();
        if (!player)
            return;

        // The drained resource follows the player's current power type (covers druid forms and Legion classes)
        uint32 spellId = SPELL_CONSUME_LIFE_ENERGY_BURN_MANA;
        switch (player->GetPowerType())
        {
            case POWER_RAGE:
                spellId = SPELL_CONSUME_LIFE_ENERGY_BURN_RAGE;
                break;
            case POWER_FOCUS:
                spellId = SPELL_CONSUME_LIFE_ENERGY_BURN_FOCUS;
                break;
            case POWER_ENERGY:
                spellId = SPELL_CONSUME_LIFE_ENERGY_BURN_ENERGY;
                break;
            case POWER_RUNIC_POWER:
                spellId = SPELL_CONSUME_LIFE_ENERGY_BURN_RUNIC_POWER;
                break;
            default:
                break;
        }

        caster->CastSpell(player, spellId, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ammunae_consume_life_energy::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_ammunae_consume_life_energy::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 75774 - Summon Bloodpetal Blossom: one Seedling Pod turns into a Bloodpetal Blossom
class spell_ammunae_summon_bloodpetal_blossom : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !IsSeedlingPod(target); });
        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleForceCast(SpellEffIndex effIndex)
    {
        // The forced spell (75771) is serverside-only in 4.3.4 and missing from the 7.3.5 data
        PreventHitDefaultEffect(effIndex);
        SummonFromPod(GetCaster(), GetHitCreature(), NPC_BLOODPETAL_BLOSSOM, 1200ms);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ammunae_summon_bloodpetal_blossom::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_ammunae_summon_bloodpetal_blossom::HandleForceCast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

// 75790 - Rampant Growth: every Seedling Pod turns into a Bloodpetal Sprout
class spell_ammunae_rampant_growth : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !IsSeedlingPod(target); });
    }

    void HandleForceCast(SpellEffIndex effIndex)
    {
        // The forced spell (75791) is serverside-only in 4.3.4 and missing from the 7.3.5 data
        PreventHitDefaultEffect(effIndex);
        SummonFromPod(GetCaster(), GetHitCreature(), NPC_BLOODPETAL_SPROUT, 1600ms);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ammunae_rampant_growth::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_ammunae_rampant_growth::HandleForceCast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

// 73686 - Fixate
class spell_ammunae_fixate : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            GetHitUnit()->CastSpell(caster, uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ammunae_fixate::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};
}

void AddSC_boss_ammunae()
{
    using namespace HallsOfOrigination::Ammunae;
    RegisterHallsOfOriginationCreatureAI(boss_ammunae);
    RegisterHallsOfOriginationCreatureAI(npc_ammunae_seedling_pod);
    RegisterHallsOfOriginationCreatureAI(npc_ammunae_bloodpetal_blossom);
    RegisterHallsOfOriginationCreatureAI(npc_ammunae_bloodpetal_sprout);
    RegisterHallsOfOriginationCreatureAI(npc_ammunae_spore);
    RegisterSpellScript(spell_ammunae_consume_life_energy);
    RegisterSpellScript(spell_ammunae_summon_bloodpetal_blossom);
    RegisterSpellScript(spell_ammunae_rampant_growth);
    RegisterSpellScript(spell_ammunae_fixate);
}
