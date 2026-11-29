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
#include "blackrock_caverns.h"
#include "InstanceScript.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"

enum Text
{
    YELL_AGGRO                     = 0,
    YELL_KILL                      = 1,
    YELL_SWITCHING_SHADOWS         = 2,
    YELL_DEATH                     = 3,
    EMOTE_SWITCHING_SHADOWS        = 4
};

enum Spells
{
    // Ascendant Lord Obsidius
    SPELL_STONE_BLOW               = 76185,
    SPELL_THUNDERCLAP              = 76186,
    SPELL_TWILIGHT_CORRUPTION      = 76188,
    SPELL_TRANSFORMATION           = 76196,

    // Shadow of Obsidius
    SPELL_SHADOWY_CORRUPTION       = 75054
};

enum Events
{
    EVENT_STONE_BLOW               = 1,
    EVENT_TWILIGHT_CORRUPTION      = 2,
    EVENT_THUNDERCLAP              = 3
};

enum Misc
{
    SPELL_VISUAL_KIT_SPOTTED       = 14893
};

Position const ShadowOfObsidiusPositions[] =
{
    { 331.6267f, 563.5573f, 66.08982f, 3.141593f },
    { 332.2361f, 544.75f,   66.08982f, 3.141593f },
    { 324.6545f, 554.1979f, 66.10867f, 3.141593f } // Heroic only
};

struct boss_ascendant_lord_obsidius : public BossAI
{
    boss_ascendant_lord_obsidius(Creature* creature) : BossAI(creature, DATA_ASCENDANT_LORD_OBSIDIUS), _transformationCount(0) { }

    void Reset() override
    {
        _Reset();
        _transformationCount = 0;

        // Shadowy Corruption holds Obsidius until Raz reaches him; that escort is not scripted, so he is released at once
        me->RemoveAurasDueToSpell(SPELL_SHADOWY_CORRUPTION);
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();

        // The shadows are not spawned by the world database: two in normal, three in heroic
        if (!me->FindNearestCreature(NPC_SHADOW_OF_OBSIDIUS, 50.0f))
            for (uint8 i = 0; i < (IsHeroic() ? 3 : 2); ++i)
                if (Creature* shadow = DoSummon(NPC_SHADOW_OF_OBSIDIUS, ShadowOfObsidiusPositions[i], 0s, TEMPSUMMON_MANUAL_DESPAWN))
                    shadow->RemoveAurasDueToSpell(SPELL_SHADOWY_CORRUPTION);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(YELL_AGGRO);
        me->RemoveAurasDueToSpell(SPELL_SHADOWY_CORRUPTION);

        events.ScheduleEvent(EVENT_STONE_BLOW, 8s);
        events.ScheduleEvent(EVENT_TWILIGHT_CORRUPTION, 12s);
        if (IsHeroic())
            events.ScheduleEvent(EVENT_THUNDERCLAP, 15s + 600ms);

        for (ObjectGuid const& guid : summons)
        {
            if (Creature* shadow = ObjectAccessor::GetCreature(*me, guid))
            {
                shadow->RemoveAurasDueToSpell(SPELL_SHADOWY_CORRUPTION);
                if (shadow->IsAlive() && shadow->IsAIEnabled())
                    shadow->AI()->DoZoneInCombat();
            }
        }
    }

    void KilledUnit(Unit* who) override
    {
        if (who->GetTypeId() == TYPEID_PLAYER)
            Talk(YELL_KILL);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TWILIGHT_CORRUPTION);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        Talk(YELL_DEATH);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TWILIGHT_CORRUPTION);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage >= me->GetHealth())
            return;

        if ((_transformationCount == 0 && me->HealthBelowPctDamaged(69, damage))
            || (_transformationCount == 1 && me->HealthBelowPctDamaged(34, damage)))
        {
            Talk(YELL_SWITCHING_SHADOWS);
            Talk(EMOTE_SWITCHING_SHADOWS);
            DoCastAOE(SPELL_TRANSFORMATION, true);
            ++_transformationCount;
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
                case EVENT_STONE_BLOW:
                    DoCastVictim(SPELL_STONE_BLOW);
                    events.Repeat(12s);
                    break;
                case EVENT_TWILIGHT_CORRUPTION:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true, true, -SPELL_TWILIGHT_CORRUPTION))
                        DoCast(target, SPELL_TWILIGHT_CORRUPTION);
                    events.Repeat(12s);
                    break;
                case EVENT_THUNDERCLAP:
                    DoCastAOE(SPELL_THUNDERCLAP);
                    events.Repeat(23s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    uint8 _transformationCount;
};

// 76167 - Twitchy: a shadow turns on whoever hits it
class spell_obsidius_twitchy : public AuraScript
{
    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo* damage = eventInfo.GetDamageInfo();
        if (!damage)
            return;

        Unit* attacker = damage->GetAttacker();
        Unit* target = GetTarget();
        if (!attacker || attacker == target || !target->CanHaveThreatList())
            return;

        target->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_SPOTTED, 0, 0);
        target->GetThreatManager().ResetAllThreat();
        target->GetThreatManager().AddThreat(attacker, 100000000.0f);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_obsidius_twitchy::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 76196 - Transformation: Obsidius applies the scale, untargetable and stun auras of this spell's effect values to a shadow
class spell_obsidius_transformation : public SpellScript
{
    void HandleEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        for (SpellEffectInfo const& effect : GetSpellInfo()->GetEffects())
            if (uint32 spellId = uint32(effect.BasePoints))
                if (sSpellMgr->GetSpellInfo(spellId, caster->GetMap()->GetDifficultyID()))
                    caster->CastSpell(target, spellId, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_obsidius_transformation::HandleEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 76242 - Transformation: when the untargetable phase ends, Obsidius and the shadow trade places
class spell_obsidius_transformation_not_selectable : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || caster == target || !caster->IsAlive() || !target->IsAlive())
            return;

        Position const targetPos = target->GetPosition();
        Position const casterPos = caster->GetPosition();
        caster->NearTeleportTo(targetPos);
        target->NearTeleportTo(casterPos);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_obsidius_transformation_not_selectable::AfterRemove, EFFECT_0, SPELL_AURA_MOD_UNATTACKABLE,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 76200 - Transformation: the first tick casts the follow-up spell stored in the effect value and ends the aura
class spell_obsidius_transformation_scale : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        if (uint32 spellId = uint32(aurEff->GetSpellEffectInfo().BasePoints))
            if (sSpellMgr->GetSpellInfo(spellId, target->GetMap()->GetDifficultyID()))
                target->CastSpell(target, spellId, true);

        Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_obsidius_transformation_scale::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 76164 - Shadow of Obsidius: the shadows cannot be damaged
class spell_obsidius_shadow_of_obsidius : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = dmgInfo.GetDamage();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_obsidius_shadow_of_obsidius::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_obsidius_shadow_of_obsidius::Absorb, EFFECT_0);
    }
};

void AddSC_boss_ascendant_lord_obsidius()
{
    RegisterBlackrockCavernsCreatureAI(boss_ascendant_lord_obsidius);
    RegisterSpellScript(spell_obsidius_twitchy);
    RegisterSpellScript(spell_obsidius_transformation);
    RegisterSpellScript(spell_obsidius_transformation_not_selectable);
    RegisterSpellScript(spell_obsidius_transformation_scale);
    RegisterSpellScript(spell_obsidius_shadow_of_obsidius);
}
