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
#include "shadowfang_keep.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum WaldenTexts
{
    SAY_AGGRO   = 0,
    SAY_SLAY    = 1,
    SAY_DEATH   = 2
};

enum WaldenSpells
{
    // Lord Walden
    SPELL_ICE_SHARDS                = 93527,
    SPELL_CONJURE_FROST_MIXTURE     = 93505,
    SPELL_CONJURE_POISONOUS_MIXTURE = 93697,
    SPELL_CONJURE_MYSTERY_TOXIN     = 93695,

    // Mystery Toxin
    SPELL_TOXIC_COAGULANT           = 93572,
    SPELL_TOXIC_COAGULANT_STACK     = 93617,
    SPELL_FULLY_COAGULATED          = 93660,
    SPELL_TOXIC_CATALYST            = 93573,
    SPELL_TOXIC_CATALYST_AOE        = 93689
};

enum WaldenEvents
{
    EVENT_ICE_SHARDS = 1,
    EVENT_CONJURE_FROST_MIXTURE,
    EVENT_CONJURE_POISONOUS_MIXTURE,
    EVENT_CONJURE_MYSTERY_TOXIN
};

struct boss_lord_walden : public BossAI
{
    boss_lord_walden(Creature* creature) : BossAI(creature, BOSS_LORD_WALDEN) { }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        me->SetEmoteState(EMOTE_ONESHOT_NONE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        events.ScheduleEvent(EVENT_CONJURE_FROST_MIXTURE, 8s);
        events.ScheduleEvent(EVENT_CONJURE_POISONOUS_MIXTURE, 31s);
        if (IsHeroic())
            events.ScheduleEvent(EVENT_CONJURE_MYSTERY_TOXIN, 10s);
        else
            events.ScheduleEvent(EVENT_ICE_SHARDS, 22s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEATH);
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void KilledUnit(Unit* target) override
    {
        if (target->IsPlayer())
            Talk(SAY_SLAY);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        if (summon->GetEntry() != NPC_MYSTERY_TOXIN)
            return;

        // Above 35% the toxin is green (coagulant, punishes standing still), below it turns red (catalyst, punishes moving)
        summon->SetReactState(REACT_PASSIVE);
        if (me->GetHealthPct() > 35.0f)
            summon->CastSpell(summon, SPELL_TOXIC_COAGULANT);
        else
        {
            summon->CastSpell(summon, SPELL_TOXIC_CATALYST);
            summon->m_Events.AddEventAtOffset([summon]()
            {
                summon->CastSpell(summon, SPELL_TOXIC_CATALYST_AOE);
            }, 2s + 400ms);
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
                case EVENT_CONJURE_FROST_MIXTURE:
                    DoCastAOE(SPELL_CONJURE_FROST_MIXTURE);
                    events.Repeat(11s);
                    break;
                case EVENT_ICE_SHARDS:
                    me->StopMoving();
                    DoCastSelf(SPELL_ICE_SHARDS);
                    if (!IsHeroic())
                        events.Repeat(45s);
                    break;
                case EVENT_CONJURE_POISONOUS_MIXTURE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_CONJURE_POISONOUS_MIXTURE);
                    events.Repeat(31s);
                    break;
                case EVENT_CONJURE_MYSTERY_TOXIN:
                    events.RescheduleEvent(EVENT_CONJURE_FROST_MIXTURE, 18s);
                    events.ScheduleEvent(EVENT_ICE_SHARDS, 12s);
                    me->StopMoving();
                    DoCastSelf(SPELL_CONJURE_MYSTERY_TOXIN);
                    events.Repeat(45s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }
};

// 93617 - Toxic Coagulant
class spell_walden_toxic_coagulant : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FULLY_COAGULATED });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Movement keeps the toxin from setting
        Unit* target = GetTarget();
        if (GetStackAmount() < GetSpellInfo()->StackAmount || target->isMoving())
            return;

        target->CastSpell(target, SPELL_FULLY_COAGULATED, true);
        Remove();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_walden_toxic_coagulant::AfterApply,
            EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 93543 - Ice Shards
class spell_walden_ice_shards : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // Every tick throws a shard at a random player instead of the aura holder's current target
        PreventDefaultAction();
        Creature* caster = GetTarget()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        if (Unit* target = caster->AI()->SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
            caster->CastSpell(target, aurEff->GetSpellEffectInfo().TriggerSpell, CastSpellExtraArgs(aurEff));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_walden_ice_shards::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 93695 - Conjure Mystery Toxin
class spell_walden_conjure_mystery_toxin : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        // The toxin floats above Lord Walden's head
        dest.RelocateOffset({ 0.0f, 0.0f, 4.58f, 0.0f });
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_walden_conjure_mystery_toxin::SetDest, EFFECT_0, TARGET_DEST_CASTER);
    }
};

// 93689 - Toxic Catalyst
class spell_walden_toxic_catalyst : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* obj)
        {
            Unit* target = obj->ToUnit();
            return !target || !target->isMoving();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_walden_toxic_catalyst::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

void AddSC_boss_lord_walden()
{
    RegisterShadowfangKeepCreatureAI(boss_lord_walden);
    RegisterSpellScript(spell_walden_toxic_coagulant);
    RegisterSpellScript(spell_walden_ice_shards);
    RegisterSpellScript(spell_walden_conjure_mystery_toxin);
    RegisterSpellScript(spell_walden_toxic_catalyst);
}
