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
#include "Map.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum AshburySpells
{
    SPELL_ASPHYXIATE                = 93423,
    SPELL_ASPHYXIATE_ROOT           = 93422,
    SPELL_PAIN_AND_SUFFERING        = 93581,
    SPELL_PAIN_AND_SUFFERING_DUMMY  = 93605,
    SPELL_STAY_OF_EXECUTION         = 93468, // heroic difficulty data turns it into a channeled self heal
    SPELL_WRACKING_PAIN             = 93720,
    SPELL_DARK_ARCHANGEL_FORM       = 93757,
    SPELL_CALAMITY                  = 93812
};

enum AshburyTexts
{
    SAY_AGGRO                       = 0,
    SAY_ASPHYXIATE                  = 1,
    SAY_ANNOUNCE_STAY_OF_EXECUTION  = 2,
    SAY_STAY_OF_EXECUTION           = 3,
    SAY_ARCHANGEL_FORM              = 4,
    SAY_DEATH                       = 5
};

enum AshburyEvents
{
    EVENT_ASPHYXIATE = 1,
    EVENT_STAY_OF_EXECUTION,
    EVENT_PAIN_AND_SUFFERING,
    EVENT_WRACKING_PAIN,
    EVENT_DARK_ARCHANGEL_FORM
};

struct boss_baron_ashbury : public BossAI
{
    boss_baron_ashbury(Creature* creature) : BossAI(creature, BOSS_BARON_ASHBURY), _phaseTwoTriggered(false) { }

    void Reset() override
    {
        _Reset();
        _phaseTwoTriggered = false;
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        instance->DoUpdateWorldState(WORLD_STATE_PARDON_DENIED, 0);

        events.ScheduleEvent(EVENT_ASPHYXIATE, IsHeroic() ? 20s + 500ms : 15s + 500ms);
        events.ScheduleEvent(EVENT_PAIN_AND_SUFFERING, 6s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WRACKING_PAIN);
        Talk(SAY_DEATH);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WRACKING_PAIN);
        BossAI::EnterEvadeMode(why);
    }

    void HealReceived(Unit* healer, uint32& /*heal*/) override
    {
        // Pardon Denied: fails as soon as the Baron heals himself (heroic Stay of Execution)
        if (healer != me)
            return;

        if (!instance->instance->GetWorldStateValue(WORLD_STATE_PARDON_DENIED))
            instance->DoUpdateWorldState(WORLD_STATE_PARDON_DENIED, 1);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!IsHeroic() || _phaseTwoTriggered || !me->HealthBelowPctDamaged(25, damage))
            return;

        _phaseTwoTriggered = true;
        events.CancelEvent(EVENT_PAIN_AND_SUFFERING);
        events.CancelEvent(EVENT_ASPHYXIATE);
        events.CancelEvent(EVENT_STAY_OF_EXECUTION);
        events.CancelEvent(EVENT_WRACKING_PAIN);
        events.ScheduleEvent(EVENT_DARK_ARCHANGEL_FORM, 1ms);
    }

    void ResumeAfterStayOfExecution()
    {
        me->SetReactState(REACT_AGGRESSIVE);
        me->resetAttackTimer();
        if (!_phaseTwoTriggered)
            events.ScheduleEvent(EVENT_PAIN_AND_SUFFERING, 500ms);
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        // The normal difficulty version is an instant area heal; the heroic one is channeled and handled in OnChannelFinished
        if (spell->Id == SPELL_STAY_OF_EXECUTION && !spell->IsChanneled())
            ResumeAfterStayOfExecution();
    }

    void OnChannelFinished(SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_STAY_OF_EXECUTION)
            ResumeAfterStayOfExecution();
    }

    void OnSpellFailed(SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_STAY_OF_EXECUTION)
            ResumeAfterStayOfExecution();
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
                case EVENT_ASPHYXIATE:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->StopMoving();
                    Talk(SAY_ASPHYXIATE);
                    DoCastSelf(SPELL_ASPHYXIATE);
                    events.CancelEvent(EVENT_PAIN_AND_SUFFERING);
                    events.CancelEvent(EVENT_WRACKING_PAIN);
                    events.ScheduleEvent(EVENT_STAY_OF_EXECUTION, 7s);
                    events.Repeat(47s);
                    break;
                case EVENT_STAY_OF_EXECUTION:
                    Talk(SAY_STAY_OF_EXECUTION);
                    Talk(SAY_ANNOUNCE_STAY_OF_EXECUTION);
                    DoCastSelf(SPELL_STAY_OF_EXECUTION);
                    break;
                case EVENT_PAIN_AND_SUFFERING:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_PAIN_AND_SUFFERING);

                    if (IsHeroic() && events.GetTimeUntilEvent(EVENT_ASPHYXIATE) > 15s)
                        events.ScheduleEvent(EVENT_WRACKING_PAIN, 8s + 100ms);
                    events.Repeat(23s);
                    break;
                case EVENT_WRACKING_PAIN:
                    DoCastAOE(SPELL_WRACKING_PAIN);
                    break;
                case EVENT_DARK_ARCHANGEL_FORM:
                    me->InterruptNonMeleeSpells(false);
                    me->SetReactState(REACT_AGGRESSIVE);
                    Talk(SAY_ARCHANGEL_FORM);
                    DoCastSelf(SPELL_DARK_ARCHANGEL_FORM);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool _phaseTwoTriggered;
};

// 93423 - Asphyxiate
class spell_ashbury_asphyxiate : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_ASPHYXIATE_ROOT }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleTriggerSpell(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // Every tick removes an even share of the maximum health, but never kills the target
        Unit* target = GetTarget();
        uint32 totalTicks = std::max<uint32>(aurEff->GetTotalTicks(), 1);
        uint64 damage = target->GetMaxHealth() / totalTicks;
        if (damage >= target->GetHealth())
            damage = target->GetHealth() > 1 ? target->GetHealth() - 1 : 0;

        if (!target->HasAura(SPELL_ASPHYXIATE_ROOT))
            target->CastSpell(target, SPELL_ASPHYXIATE_ROOT, true);

        if (!damage)
            return;

        target->CastSpell(target, aurEff->GetSpellEffectInfo().TriggerSpell, CastSpellExtraArgs(aurEff)
            .SetOriginalCaster(caster->GetGUID())
            .AddSpellBP0(int32(damage)));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_ashbury_asphyxiate::HandleTriggerSpell, EFFECT_2, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 93581 - Pain and Suffering
class spell_ashbury_pain_and_suffering : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PAIN_AND_SUFFERING_DUMMY });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
            GetTarget()->CastSpell(caster, SPELL_PAIN_AND_SUFFERING_DUMMY, true);

        // The damage grows with every tick
        if (aurEff->GetTickNumber() <= 1)
            _baseDamage = aurEff->GetAmount();

        if (AuraEffect* effect = GetEffect(EFFECT_0))
            effect->ChangeAmount(_baseDamage * int32(aurEff->GetTickNumber()));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_ashbury_pain_and_suffering::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }

    int32 _baseDamage = 0;
};

// 93757 - Dark Archangel Form
class spell_ashbury_dark_archangel_form : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_CALAMITY }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ uint32(spellInfo->GetEffect(EFFECT_0).BasePoints) });
    }

    void AfterApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, uint32(aurEff->GetSpellEffectInfo().BasePoints), true);
        target->CastSpell(target, SPELL_CALAMITY, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_ashbury_dark_archangel_form::AfterApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_baron_ashbury()
{
    RegisterShadowfangKeepCreatureAI(boss_baron_ashbury);
    RegisterSpellScript(spell_ashbury_asphyxiate);
    RegisterSpellScript(spell_ashbury_pain_and_suffering);
    RegisterSpellScript(spell_ashbury_dark_archangel_form);
}
