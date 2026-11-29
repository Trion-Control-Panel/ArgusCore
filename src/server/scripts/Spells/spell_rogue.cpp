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
 * Scripts for spells with SPELLFAMILY_ROGUE and SPELLFAMILY_GENERIC spells used by rogue players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_rog_".
 */

#include "ScriptMgr.h"
#include "Containers.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"

enum RogueSpells
{
    SPELL_ROGUE_ADRENALINE_RUSH                     = 13750,
    SPELL_ROGUE_BETWEEN_THE_EYES                    = 199804,
    SPELL_ROGUE_BLADE_FLURRY                        = 13877,
    SPELL_ROGUE_BLADE_FLURRY_EXTRA_ATTACK           = 22482,
    SPELL_ROGUE_BROADSIDE                           = 193356,
    SPELL_ROGUE_BURIED_TREASURE                     = 199600,
    SPELL_ROGUE_CANNONBALL_BARRAGE                  = 185767,
    SPELL_ROGUE_CANNONBALL_BARRAGE_DAMAGE           = 185779,
    SPELL_ROGUE_CANNONBALL_BARRAGE_SLOW             = 185778,
    SPELL_ROGUE_CHEAT_DEATH_DUMMY                   = 31231,
    SPELL_ROGUE_CHEATED_DEATH                       = 45181,
    SPELL_ROGUE_CHEATING_DEATH                      = 45182,
    SPELL_ROGUE_CRIPPLING_POISON                    = 3408,
    SPELL_ROGUE_CRIPPLING_POISON_DEBUFF             = 3409,
    SPELL_ROGUE_DEADLY_POISON                       = 2823,
    SPELL_ROGUE_DEADLY_POISON_DEBUFF                = 2818,
    SPELL_ROGUE_DEADLY_POISON_INSTANT_DAMAGE        = 113780,
    SPELL_ROGUE_DEATH_FROM_ABOVE                    = 152150,
    SPELL_ROGUE_DEEPENING_SHADOWS                   = 185314,
    SPELL_ROGUE_DEEPER_STRATAGEM                    = 193531,
    SPELL_ROGUE_ALACRITY                            = 193539,
    SPELL_ROGUE_ALACRITY_BUFF                       = 193538,
    SPELL_ROGUE_ENVENOM                             = 32645,
    SPELL_ROGUE_EVISCERATE                          = 196819,
    SPELL_ROGUE_FAN_OF_KNIVES                       = 51723,
    SPELL_ROGUE_GRAND_MELEE                         = 193358,
    SPELL_ROGUE_GRAPPLING_HOOK                      = 195457,
    SPELL_ROGUE_GRAPPLING_HOOK_TRIGGER              = 227180,
    SPELL_ROGUE_KILLING_SPREE                       = 51690,
    SPELL_ROGUE_KILLING_SPREE_TELEPORT              = 57840,
    SPELL_ROGUE_KILLING_SPREE_WEAPON_DMG            = 57841,
    SPELL_ROGUE_KILLING_SPREE_DMG_BUFF              = 61851,
    SPELL_ROGUE_KIDNEY_SHOT                         = 408,
    SPELL_ROGUE_MARKED_FOR_DEATH                    = 137619,
    SPELL_ROGUE_MAIN_GAUCHE                         = 86392,
    SPELL_ROGUE_MASTER_OF_SHADOWS                   = 196976,
    SPELL_ROGUE_MASTER_OF_SHADOWS_ENERGIZE          = 196980,
    SPELL_ROGUE_MASTER_OF_SUBTLETY                  = 31223,
    SPELL_ROGUE_MASTER_OF_SUBTLETY_BUFF             = 31665,
    SPELL_ROGUE_MUTILATE_MAIN_HAND                  = 5374,
    SPELL_ROGUE_MUTILATE_OFF_HAND                   = 27576,
    SPELL_ROGUE_NIGHTBLADE                          = 195452,
    SPELL_ROGUE_NIGHTBLADE_SLOW                     = 206760, // "Night Terrors", the snare Nightblade's own tooltip refers to
    SPELL_ROGUE_NIGHTSTALKER                        = 14062,
    SPELL_ROGUE_NIGHTSTALKER_BUFF                   = 130493,
    SPELL_ROGUE_NUMBING_POISON                      = 5761,
    SPELL_ROGUE_NUMBING_POISON_DEBUFF               = 5760,
    SPELL_ROGUE_PREMEDITATION_PASSIVE               = 196979, // real id "Premeditation" Passive (343160 is a later-expansion remake id)
    SPELL_ROGUE_PREMEDITATION_AURA                  = 235777, // real id, tooltip-linked to 196979 (343173 is a later-expansion remake id)
    SPELL_ROGUE_RELENTLESS_STRIKES                  = 58423,
    SPELL_ROGUE_RELENTLESS_STRIKES_ENERGIZE         = 98440,
    SPELL_ROGUE_RUTHLESS_PRECISION                  = 193357,
    SPELL_ROGUE_SANCTUARY                           = 98877,
    SPELL_ROGUE_SHADOWSTEP_LEAP                     = 36563,
    SPELL_ROGUE_SKULL_AND_CROSSBONES                = 199603,
    SPELL_ROGUE_STRIKE_FROM_THE_SHADOWS             = 196951,
    SPELL_ROGUE_STRIKE_FROM_THE_SHADOWS_SLOW        = 222775,
    SPELL_ROGUE_STRIKE_FROM_THE_SHADOWS_STUN        = 196958,
    SPELL_ROGUE_SHADOW_DANCE                        = 185313,
    SPELL_ROGUE_SHADOW_DANCE_AURA                   = 185422,
    SPELL_ROGUE_SHADOW_FOCUS                        = 108209,
    SPELL_ROGUE_SHADOW_FOCUS_EFFECT                 = 112942,
    SPELL_ROGUE_SHADOWSTRIKE_RANK_2                 = 231718,
    SPELL_ROGUE_SHADOWSTRIKE_STEALTH_BONUS          = 245623,
    SPELL_ROGUE_SHADOW_TECHNIQUES_ENERGIZE          = 196911,
    SPELL_ROGUE_SHURIKEN_STORM_DAMAGE               = 197835,
    SPELL_ROGUE_SHURIKEN_COMBO                      = 245639,
    SPELL_ROGUE_SHURIKEN_COMBO_BUFF                 = 245640,
    SPELL_ROGUE_SHURIKEN_STORM_ENERGIZE             = 212743,
    SPELL_ROGUE_SLICE_AND_DICE                      = 5171,
    SPELL_ROGUE_SPRINT                              = 2983,
    SPELL_ROGUE_STEALTH                             = 1784,
    SPELL_ROGUE_STEALTH_STEALTH_AURA                = 158185,
    SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA             = 158188,
    SPELL_ROGUE_STEALTH_SUBTERFUGE                  = 115191,
    SPELL_ROGUE_SUBTERFUGE                          = 108208,
    SPELL_ROGUE_SUBTERFUGE_AURA                     = 115192,
    SPELL_ROGUE_TRUE_BEARING                        = 193359,
    SPELL_ROGUE_TURN_THE_TABLES_BUFF                = 198027,
    SPELL_ROGUE_VANISH                              = 1856,
    SPELL_ROGUE_VANISH_AURA                         = 11327,
    SPELL_ROGUE_TRICKS_OF_THE_TRADE                 = 57934,
    SPELL_ROGUE_TRICKS_OF_THE_TRADE_PROC            = 59628,
    SPELL_ROGUE_HONOR_AMONG_THIEVES_ENERGIZE        = 51699,
    SPELL_ROGUE_SABER_SLASH                         = 193315,
    SPELL_ROGUE_OPPORTUNITY                         = 195627,
    SPELL_ROGUE_VENOM_RUSH                          = 152152,
    SPELL_ROGUE_VENOMOUS_WOUNDS                     = 79134,
    SPELL_ROGUE_WOUND_POISON                        = 8679,
    SPELL_ROGUE_WOUND_POISON_DEBUFF                 = 8680,
};

static constexpr std::array<std::pair<uint32 /*poisonAura*/, uint32 /*triggeredPoisonSpell*/>, 4> PoisonAuraToDebuff
{{
    { SPELL_ROGUE_WOUND_POISON,      SPELL_ROGUE_WOUND_POISON_DEBUFF      },
    { SPELL_ROGUE_DEADLY_POISON,     SPELL_ROGUE_DEADLY_POISON_DEBUFF     },
    { SPELL_ROGUE_CRIPPLING_POISON,  SPELL_ROGUE_CRIPPLING_POISON_DEBUFF  },
    { SPELL_ROGUE_NUMBING_POISON,    SPELL_ROGUE_NUMBING_POISON_DEBUFF    }
}};

/* Returns true if the spell is a finishing move.
 * A finishing move is a spell that cost combo points */
Optional<int32> GetFinishingMoveCPCost(Spell const* spell)
{
    if (!spell)
        return { };

    return spell->GetPowerTypeCostAmount(POWER_COMBO_POINTS);
}

/* Return true if the spell is a finishing move.
 * A finishing move is a spell that cost combo points */
bool IsFinishingMove(Spell const* spell)
{
    return GetFinishingMoveCPCost(spell).has_value();
}

/* The engine spreads the [Duration, MaxDuration] range of a finishing move over its base combo point cost (5).
 * Kidney Shot, Envenom and Nightblade store the 6 combo point (Deeper Stratagem) value as MaxDuration, so that
 * rule makes each of their combo points worth too much (Kidney Shot: 7 sec at 5 points, tooltip says 6 sec).
 * Rescales the aura that was just applied to the tooltip duration and keeps whatever was applied on top of the
 * engine value (diminishing returns, duration mods, refresh carry-over). */
static void SetFinishingMoveDuration(Spell const* spell, Aura* aura, int32 baseDuration, int32 durationPerComboPoint)
{
    int32 comboPoints = spell->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
    int32 engineDuration = spell->GetCaster()->CalcSpellDuration(aura->GetSpellInfo(), &spell->GetPowerCost());
    if (comboPoints <= 0 || engineDuration <= 0 || aura->GetDuration() <= 0)
        return;

    int32 duration = int32(int64(aura->GetDuration()) * (baseDuration + durationPerComboPoint * comboPoints) / engineDuration);
    aura->SetMaxDuration(duration);
    aura->SetDuration(duration);
}

static bool IsStealthedOrShadowDancing(Unit const* rogue)
{
    return rogue->HasAuraType(SPELL_AURA_MOD_STEALTH) || rogue->HasAura(SPELL_ROGUE_SHADOW_DANCE);
}

/* Talents that are active "while Stealth or Shadow Dance is active": the passives are dummies, the server has
 * to apply and remove the real auras. Called when Stealth (1784, 115191) or Shadow Dance (185313) is applied. */
static void ApplyStealthTalentAuras(Unit* rogue, AuraEffect const* aurEff)
{
    CastSpellExtraArgs args(aurEff);
    args.TriggerFlags = TRIGGERED_FULL_MASK;

    // Master of Subtlety: lasts until 31223's amount seconds after leaving stealth
    if (rogue->HasAura(SPELL_ROGUE_MASTER_OF_SUBTLETY))
        rogue->CastSpell(rogue, SPELL_ROGUE_MASTER_OF_SUBTLETY_BUFF, args);

    if (rogue->HasAura(SPELL_ROGUE_NIGHTSTALKER))
        rogue->CastSpell(rogue, SPELL_ROGUE_NIGHTSTALKER_BUFF, args);

    // Master of Shadows: 196980 holds both the instant and the periodic part of the Energy gain
    if (rogue->HasAura(SPELL_ROGUE_MASTER_OF_SHADOWS))
        rogue->CastSpell(rogue, SPELL_ROGUE_MASTER_OF_SHADOWS_ENERGIZE, args);
}

// Called after Stealth or Shadow Dance was removed
static void RemoveStealthTalentAuras(Unit* rogue)
{
    if (IsStealthedOrShadowDancing(rogue))
        return;

    rogue->RemoveAurasDueToSpell(SPELL_ROGUE_NIGHTSTALKER_BUFF);

    if (Aura* masterOfSubtlety = rogue->GetAura(SPELL_ROGUE_MASTER_OF_SUBTLETY_BUFF))
    {
        if (AuraEffect const* talent = rogue->GetAuraEffect(SPELL_ROGUE_MASTER_OF_SUBTLETY, EFFECT_0))
        {
            masterOfSubtlety->SetMaxDuration(talent->GetAmount() * IN_MILLISECONDS);
            masterOfSubtlety->SetDuration(talent->GetAmount() * IN_MILLISECONDS);
        }
        else
            masterOfSubtlety->Remove();
    }
}

// 53 - Backstab
class spell_rog_backstab : public SpellScript
{
    // EFFECT_3 is a dummy holding the "damage increased by $s4% when you are behind your target" value (20)
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void HandleHitDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* hitUnit = GetHitUnit();
        if (!hitUnit)
            return;

        Unit* caster = GetCaster();
        if (hitUnit->isInBack(caster))
        {
            float currDamage = float(GetHitDamage());
            float newDamage = AddPct(currDamage, float(GetEffectInfo(EFFECT_3).CalcValue(caster)));
            SetHitDamage(newDamage);
        }
    }

    void Register() override
    {
        // real Backstab (53) EFFECT_1 is SPELL_EFFECT_WEAPON_PERCENT_DAMAGE, not SCHOOL_DAMAGE
        OnEffectHitTarget += SpellEffectFn(spell_rog_backstab::HandleHitDamage, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 13877, 33735, (check 51211, 65956) - Blade Flurry
class spell_rog_blade_flurry : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_BLADE_FLURRY_EXTRA_ATTACK })
            && (spellInfo->Id != SPELL_ROGUE_BLADE_FLURRY || ValidateSpellEffect({ { SPELL_ROGUE_BLADE_FLURRY, EFFECT_2 } }));
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        // the copied damage must not copy itself
        if (SpellInfo const* spellInfo = eventInfo.GetSpellInfo())
            if (spellInfo->Id == SPELL_ROGUE_BLADE_FLURRY_EXTRA_ATTACK)
                return false;

        _procTarget = GetTarget()->SelectNearbyTarget(eventInfo.GetProcTarget());
        return _procTarget && eventInfo.GetDamageInfo();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        if (DamageInfo* damageInfo = eventInfo.GetDamageInfo())
        {
            int32 damage = damageInfo->GetDamage();
            // 13877: nearby enemies are struck for $s3% of the damage (EFFECT_2, 30)
            if (GetId() == SPELL_ROGUE_BLADE_FLURRY)
                damage = CalculatePct(damage, GetEffectInfo(EFFECT_2).CalcValue(GetTarget()));

            CastSpellExtraArgs args(aurEff);
            args.AddSpellBP0(damage);
            GetTarget()->CastSpell(_procTarget, SPELL_ROGUE_BLADE_FLURRY_EXTRA_ATTACK, args);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_blade_flurry::CheckProc);
        if (m_scriptSpellId == SPELL_ROGUE_BLADE_FLURRY)
            OnEffectProc += AuraEffectProcFn(spell_rog_blade_flurry::HandleProc, EFFECT_0, SPELL_AURA_MOD_POWER_REGEN_PERCENT);
        else
            OnEffectProc += AuraEffectProcFn(spell_rog_blade_flurry::HandleProc, EFFECT_0, SPELL_AURA_MOD_MELEE_HASTE);
    }

    Unit* _procTarget = nullptr;
};

// 31230 - Cheat Death
class spell_rog_cheat_death : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_CHEAT_DEATH_DUMMY, SPELL_ROGUE_CHEATED_DEATH, SPELL_ROGUE_CHEATING_DEATH });
    }

    void HandleAbsorb(AuraEffect const* /*aurEff*/, DamageInfo const& /*dmgInfo*/, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_ROGUE_CHEATED_DEATH))
        {
            absorbAmount = 0;
            return;
        }

        PreventDefaultAction();

        target->CastSpell(target, SPELL_ROGUE_CHEAT_DEATH_DUMMY, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        target->CastSpell(target, SPELL_ROGUE_CHEATED_DEATH, TRIGGERED_DONT_REPORT_CAST_ERROR);
        target->CastSpell(target, SPELL_ROGUE_CHEATING_DEATH, TRIGGERED_DONT_REPORT_CAST_ERROR);

        // real Cheat Death (31230) only has 1 effect (the absorb itself) - the "reduced to 7% of
        // max health" figure is a flat literal in its own tooltip text, not read from any effect
        target->SetHealth(target->CountPctFromMaxHealth(7));
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_rog_cheat_death::HandleAbsorb, EFFECT_0);
    }
};

// 2818 - Deadly Poison
class spell_rog_deadly_poison : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_DEADLY_POISON_INSTANT_DAMAGE });
    }

    void HandleInstantDamage(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (target->HasAura(GetSpellInfo()->Id, caster->GetGUID()))
            caster->CastSpell(target, SPELL_ROGUE_DEADLY_POISON_INSTANT_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
            });
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_rog_deadly_poison::HandleInstantDamage, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 185314 - Deepening Shadows
class spell_rog_deepening_shadows : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SHADOW_DANCE });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& procEvent)
    {
        if (Spell const* procSpell = procEvent.GetProcSpell())
            return procSpell->GetPowerTypeCostAmount(POWER_COMBO_POINTS) > 0;

        return false;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& procInfo) const
    {
        Milliseconds amount = -Seconds(aurEff->GetAmount()) * *procInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS);
        uint32 chargeCategoryId = sSpellMgr->AssertSpellInfo(SPELL_ROGUE_SHADOW_DANCE, GetCastDifficulty())->ChargeCategoryId;
        GetTarget()->GetSpellHistory()->ModifyChargeRecoveryTime(chargeCategoryId, amount / 10);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_deepening_shadows::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_deepening_shadows::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 185313 - Shadow Dance
class spell_rog_shadow_dance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SHADOW_DANCE_AURA });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_ROGUE_SHADOW_DANCE_AURA, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_rog_shadow_dance::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 185313 - Shadow Dance
class spell_rog_shadow_dance_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_ROGUE_MASTER_OF_SHADOWS_ENERGIZE,
            SPELL_ROGUE_MASTER_OF_SUBTLETY_BUFF,
            SPELL_ROGUE_NIGHTSTALKER_BUFF
        });
    }

    void HandleEffectApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        ApplyStealthTalentAuras(GetTarget(), aurEff);
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        RemoveStealthTalentAuras(GetTarget());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_shadow_dance_aura::HandleEffectApply, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_shadow_dance_aura::HandleEffectRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 196912 - Shadow Techniques
// "Your auto attacks have a chance to generate a combo point". The client data holds no chance at all (the
// dummy effect is 0 and the aura's proc chance is 100), so the 40% on main hand swings of the reference
// implementation is used.
class spell_rog_shadow_techniques : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SHADOW_TECHNIQUES_ENERGIZE });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && !eventInfo.GetSpellInfo() && damageInfo->GetAttackType() == BASE_ATTACK && roll_chance_i(40);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_SHADOW_TECHNIQUES_ENERGIZE, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_shadow_techniques::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_shadow_techniques::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 32645 - Envenom
class spell_rog_envenom : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
    }

    // 1 point: 2 sec ... 5 points: 6 sec, 6 points: 7 sec
    void HandleAfterHit()
    {
        if (GetHitUnit() == GetCaster())
            if (Aura* aura = GetHitAura())
                SetFinishingMoveDuration(GetSpell(), aura, GetSpellInfo()->GetDuration(), IN_MILLISECONDS);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_rog_envenom::CalculateDamage);
        AfterHit += SpellHitFn(spell_rog_envenom::HandleAfterHit);
    }
};

// 2098 - Run Through
// 196819 - Eviscerate
class spell_rog_eviscerate : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
    }

    // Shuriken Combo (245640) only empowers the next Eviscerate; it has neither charges nor a proc to consume it
    void HandleAfterCast()
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_ROGUE_SHURIKEN_COMBO_BUFF);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_rog_eviscerate::CalculateDamage);
        if (m_scriptSpellId == SPELL_ROGUE_EVISCERATE)
            AfterCast += SpellCastFn(spell_rog_eviscerate::HandleAfterCast);
    }
};

// Removed spell_rog_grand_melee (193358): implemented a "extend Slice and Dice per combo point
// spent" proc mechanic that doesn't match this build's real spell at all - real Grand Melee's
// own tooltip is "Increases your attack speed by X% and your Leech by Y% for the duration of
// Roll the Bones" (confirmed via Spell.db2 and SpellEffect data: 2 plain stat-modifier aura
// effects, MOD_MELEE_HASTE_3/MOD_LEECH, no DUMMY/proc effect anywhere). The base engine's own
// aura handling already applies both stat effects with no script needed; spell_rog_roll_the_bones
// already grants this buff correctly as one of its 6 possible outcomes.

// 198031 - Honor Among Thieves
/// 7.1.5
class spell_rog_honor_among_thieves : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_HONOR_AMONG_THIEVES_ENERGIZE });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_ROGUE_HONOR_AMONG_THIEVES_ENERGIZE, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_rog_honor_among_thieves::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 51690 - Killing Spree
class spell_rog_killing_spree_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_ROGUE_KILLING_SPREE_TELEPORT,
            SPELL_ROGUE_KILLING_SPREE_WEAPON_DMG,
            SPELL_ROGUE_KILLING_SPREE_DMG_BUFF
        });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_KILLING_SPREE_DMG_BUFF, true);
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        while (!_targets.empty())
        {
            ObjectGuid guid = Trinity::Containers::SelectRandomContainerElement(_targets);
            if (Unit* target = ObjectAccessor::GetUnit(*GetTarget(), guid))
            {
                GetTarget()->CastSpell(target, SPELL_ROGUE_KILLING_SPREE_TELEPORT, true);
                GetTarget()->CastSpell(target, SPELL_ROGUE_KILLING_SPREE_WEAPON_DMG, true);
                break;
            }
            else
                _targets.remove(guid);
        }
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_ROGUE_KILLING_SPREE_DMG_BUFF);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_killing_spree_aura::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_killing_spree_aura::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_killing_spree_aura::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

public:
    void AddTarget(Unit* target)
    {
        _targets.push_back(target->GetGUID());
    }

private:
    GuidList _targets;
};

class spell_rog_killing_spree : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty() || GetCaster()->GetVehicleBase())
            FinishCast(SPELL_FAILED_OUT_OF_RANGE);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Aura* aura = GetCaster()->GetAura(SPELL_ROGUE_KILLING_SPREE))
            if (spell_rog_killing_spree_aura* script = aura->GetScript<spell_rog_killing_spree_aura>())
                script->AddTarget(GetHitUnit());
    }

    void Register() override
    {
        // real Killing Spree (51690) EFFECT_2 is the DUMMY effect targeting TARGET_UNIT_DEST_AREA_ENEMY;
        // EFFECT_1 is a separate DUMMY effect with a different (non-area) implicit target
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rog_killing_spree::FilterTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_rog_killing_spree::HandleDummy, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 408 - Kidney Shot
// 1 point: 2 sec ... 5 points: 6 sec, 6 points: 7 sec
class spell_rog_kidney_shot : public SpellScript
{
    void HandleAfterHit()
    {
        if (Aura* aura = GetHitAura())
            SetFinishingMoveDuration(GetSpell(), aura, GetSpellInfo()->GetDuration(), IN_MILLISECONDS);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_kidney_shot::HandleAfterHit);
    }
};

// 199804 - Between the Eyes
// Damage and stun duration (1 sec) per combo point. SpellDuration is [0, 5000] and WorldObject::CalcSpellDuration
// returns a 0 minimum as is, so the aura arrives with no duration and gets it here, with the same diminishing
// returns and duration mods the spell would have applied.
class spell_rog_between_the_eyes : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
    }

    void HandleBeforeHit(SpellMissInfo missInfo)
    {
        if (missInfo != SPELL_MISS_NONE)
            return;

        // the level the spell itself reads right after this hook, before the hit raises it
        if (Unit* target = GetExplTargetUnit())
            if (DiminishingGroup group = GetSpellInfo()->GetDiminishingReturnsGroupForSpell())
                _diminishLevel = target->GetDiminishing(group);
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        Aura* aura = target->GetAura(SPELL_ROGUE_BETWEEN_THE_EYES, caster->GetGUID());
        if (!aura)
            return;

        int32 duration = GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0) * IN_MILLISECONDS;
        // diminishing returns are tracked for players only (Spell::PreprocessSpellHit)
        if (target->GetTypeId() == TYPEID_PLAYER && !target->ApplyDiminishingToDuration(GetSpellInfo(), duration, caster, _diminishLevel))
            duration = 0;

        if (duration > 0)
            duration = caster->ModSpellDuration(GetSpellInfo(), target, duration, false, aura->GetEffectMask());

        if (duration <= 0)
        {
            aura->Remove();
            return;
        }

        aura->SetMaxDuration(duration);
        aura->SetDuration(duration);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_rog_between_the_eyes::CalculateDamage);
        BeforeHit += BeforeSpellHitFn(spell_rog_between_the_eyes::HandleBeforeHit);
        AfterHit += SpellHitFn(spell_rog_between_the_eyes::HandleAfterHit);
    }

    DiminishingLevels _diminishLevel = DIMINISHING_LEVEL_1;
};

// 195457 - Grappling Hook
class spell_rog_grappling_hook : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_GRAPPLING_HOOK_TRIGGER });
    }

    void HandleOnCast()
    {
        Unit* caster = GetCaster();
        WorldLocation const* dest = GetExplTargetDest();
        if (!caster || !dest)
            return;

        caster->CastSpell(*dest, SPELL_ROGUE_GRAPPLING_HOOK_TRIGGER, true);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_rog_grappling_hook::HandleOnCast);
    }
};

// 58423 - Relentless Strikes
// Finishing moves generate $98440s1 Energy per combo point spent
class spell_rog_relentless_strikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_ROGUE_RELENTLESS_STRIKES_ENERGIZE, EFFECT_0 } });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& procEvent)
    {
        if (Spell const* procSpell = procEvent.GetProcSpell())
            return procSpell->GetPowerTypeCostAmount(POWER_COMBO_POINTS) > 0;

        return false;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& procInfo)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        int32 comboPoints = *procInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS);
        SpellInfo const* energize = sSpellMgr->AssertSpellInfo(SPELL_ROGUE_RELENTLESS_STRIKES_ENERGIZE, GetCastDifficulty());
        int32 energyPerComboPoint = energize->GetEffect(EFFECT_0).CalcValue(target);

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(energyPerComboPoint * comboPoints);
        target->CastSpell(target, SPELL_ROGUE_RELENTLESS_STRIKES_ENERGIZE, args);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_relentless_strikes::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_relentless_strikes::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 193539 - Alacrity
// Finishing moves have a $s2% chance per combo point spent to grant 193538 (stacking Haste)
class spell_rog_alacrity : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_ALACRITY_BUFF }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& procEvent)
    {
        if (Spell const* procSpell = procEvent.GetProcSpell())
            return procSpell->GetPowerTypeCostAmount(POWER_COMBO_POINTS) > 0;

        return false;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& procInfo)
    {
        PreventDefaultAction();

        int32 comboPoints = *procInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS);
        if (roll_chance_i(GetEffect(EFFECT_1)->GetAmount() * comboPoints))
            GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_ALACRITY_BUFF, true);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_alacrity::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_alacrity::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 185767 - Cannonball Barrage
// Slows the initial target on cast; the actual bombardment damage ticks periodically from a
// DynamicObject the cast itself spawns (SPELL_EFFECT_PERSISTENT_AREA_AURA via this spell's own
// DB2 data), matching the modern DB2-driven idiom already used elsewhere in this codebase
// rather than a manually-tracked AreaTrigger.
class spell_rog_cannonball_barrage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_CANNONBALL_BARRAGE_SLOW });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_ROGUE_CANNONBALL_BARRAGE_SLOW, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_cannonball_barrage::HandleHit, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 185767 - Cannonball Barrage (periodic bombardment damage)
class spell_rog_cannonball_barrage_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_CANNONBALL_BARRAGE, SPELL_ROGUE_CANNONBALL_BARRAGE_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        DynamicObject* barrage = caster->GetDynObject(SPELL_ROGUE_CANNONBALL_BARRAGE);
        if (!barrage)
            return;

        caster->CastSpell(barrage->GetPosition(), SPELL_ROGUE_CANNONBALL_BARRAGE_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_cannonball_barrage_aura::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 192759 - Kingsbane
class spell_rog_kingsbane : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& procInfo)
    {
        Unit* target = procInfo.GetActionTarget();
        return target && target->HasAura(GetId(), GetCasterGUID());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_kingsbane::CheckProc, EFFECT_4, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 76806 - Mastery: Main Gauche
// "Your main-hand attacks have a $m1% chance to trigger an attack with your off-hand": the chance is the
// mastery-scaled amount of EFFECT_0, the aura's own proc chance is 100.
class spell_rog_mastery_main_gauche : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_MAIN_GAUCHE });
    }

    bool HandleCheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetVictim() && damageInfo->GetAttackType() == BASE_ATTACK && roll_chance_i(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(procInfo.GetDamageInfo()->GetVictim(), SPELL_ROGUE_MAIN_GAUCHE, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_mastery_main_gauche::HandleCheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_mastery_main_gauche::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 195452 - Nightblade
// 1 point: 8 sec, +2 sec per combo point
class spell_rog_nightblade : public SpellScript
{
    void HandleAfterHit()
    {
        if (Aura* aura = GetHitAura())
            SetFinishingMoveDuration(GetSpell(), aura, GetSpellInfo()->GetDuration(), 2 * IN_MILLISECONDS);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_nightblade::HandleAfterHit);
    }
};

// 195452 - Nightblade
// "...causing attacks against the target to reduce movement speed by $206760s1% for $206760d"
class spell_rog_nightblade_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_NIGHTBLADE_SLOW });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_ROGUE_NIGHTBLADE_SLOW, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_rog_nightblade_aura::HandleProc, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 921 - Pick Pocket
class spell_rog_pickpocket : public SpellScript
{
    SpellCastResult CheckCast()
    {
        if (!GetExplTargetUnit() || !GetCaster()->IsValidAttackTarget(GetExplTargetUnit(), GetSpellInfo()))
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_rog_pickpocket::CheckCast);
    }
};

// 185565 - Poisoned Knife
class spell_rog_poisoned_knife : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_ROGUE_WOUND_POISON,
            SPELL_ROGUE_WOUND_POISON_DEBUFF,
            SPELL_ROGUE_DEADLY_POISON,
            SPELL_ROGUE_DEADLY_POISON_DEBUFF,
            SPELL_ROGUE_CRIPPLING_POISON,
            SPELL_ROGUE_CRIPPLING_POISON_DEBUFF,
            SPELL_ROGUE_NUMBING_POISON,
            SPELL_ROGUE_NUMBING_POISON_DEBUFF
        });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        for (auto const& [poisonAura, debuffSpellId] : PoisonAuraToDebuff)
            if (caster->HasAura(poisonAura))
                caster->CastSpell(GetHitUnit(), debuffSpellId, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                    .TriggeringSpell = GetSpell()
                });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_poisoned_knife::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Called by 1784 - Stealth
class spell_rog_premeditation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_PREMEDITATION_PASSIVE, SPELL_ROGUE_PREMEDITATION_AURA });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_PREMEDITATION_PASSIVE);
    }

    void HandleEffectApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_ROGUE_PREMEDITATION_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_premeditation::HandleEffectApply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 79096 - Restless Blades
// 193359 - True Bearing
class spell_rog_restless_blades : public AuraScript
{
    static uint32 constexpr Spells[] = { SPELL_ROGUE_ADRENALINE_RUSH, SPELL_ROGUE_BETWEEN_THE_EYES, SPELL_ROGUE_SPRINT,
        SPELL_ROGUE_GRAPPLING_HOOK, SPELL_ROGUE_CANNONBALL_BARRAGE, SPELL_ROGUE_KILLING_SPREE, SPELL_ROGUE_MARKED_FOR_DEATH,
        SPELL_ROGUE_DEATH_FROM_ABOVE, SPELL_ROGUE_VANISH };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(Spells);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        PreventDefaultAction();

        if (Optional<int32> spentCP = GetFinishingMoveCPCost(procInfo.GetProcSpell()))
        {
            // the amount is in tenths of a second per combo point
            Milliseconds cooldownMod = -Milliseconds(aurEff->GetAmount() * *spentCP * 100);

            SpellHistory* history = GetTarget()->GetSpellHistory();
            for (uint32 spellId : Spells)
                history->ModifyCooldown(spellId, cooldownMod, true);
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_rog_restless_blades::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 193316 - Roll the Bones
class spell_rog_roll_the_bones : public SpellScript
{
    static uint32 constexpr Spells[] = { SPELL_ROGUE_SKULL_AND_CROSSBONES, SPELL_ROGUE_GRAND_MELEE, SPELL_ROGUE_RUTHLESS_PRECISION,
        SPELL_ROGUE_TRUE_BEARING, SPELL_ROGUE_BURIED_TREASURE, SPELL_ROGUE_BROADSIDE };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(Spells);
    }

    void HandleAfterHit()
    {
        // the buffs last "for the duration of Roll the Bones": 12 sec at 1 combo point, +6 sec per point
        Aura* rollTheBones = GetHitAura();
        if (!rollTheBones)
            return;

        Unit* caster = GetCaster();
        for (uint32 spellId : Spells)
            caster->RemoveAurasDueToSpell(spellId);

        // Six dice are rolled, each side stands for one buff. The side that comes up most often is the buff
        // granted, ties grant every tied buff (so six different sides grant all six).
        uint32 const sides = uint32(std::size(Spells));
        uint8 rolls[std::size(Spells)] = { };
        for (uint32 i = 0; i < sides; ++i)
            ++rolls[urand(0, sides - 1)];

        uint8 highestRoll = 0;
        for (uint8 roll : rolls)
            highestRoll = std::max(highestRoll, roll);

        for (uint32 i = 0; i < sides; ++i)
        {
            if (rolls[i] != highestRoll)
                continue;

            CastSpellExtraArgs args;
            args.TriggerFlags = TRIGGERED_FULL_MASK;
            args.AddSpellMod(SPELLVALUE_DURATION, rollTheBones->GetDuration());
            caster->CastSpell(caster, Spells[i], args);
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_roll_the_bones::HandleAfterHit);
    }
};

// 1943 - Rupture
class spell_rog_rupture : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_VENOMOUS_WOUNDS });
    }

    void OnEffectRemoved(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        Aura* aura = GetAura();
        Unit* caster = aura->GetCaster();
        if (!caster)
            return;

        Aura* auraVenomousWounds = caster->GetAura(SPELL_ROGUE_VENOMOUS_WOUNDS);
        if (!auraVenomousWounds)
            return;

        // Venomous Wounds: if unit dies while being affected by rupture, regain energy based on remaining duration
        Optional<SpellPowerCost> cost = GetSpellInfo()->CalcPowerCost(POWER_ENERGY, false, caster, GetSpellInfo()->GetSchoolMask(), nullptr);
        if (!cost)
            return;

        float pct = float(aura->GetDuration()) / float(aura->GetMaxDuration());
        int32 extraAmount = float(cost->Amount) * pct;
        caster->ModifyPower(POWER_ENERGY, extraAmount);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_rog_rupture::OnEffectRemoved, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 14161 - Ruthlessness
class spell_rog_ruthlessness : public AuraScript
{
    void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        Unit* target = GetTarget();

        if (Optional<int32> cost = GetFinishingMoveCPCost(procInfo.GetProcSpell()))
            if (roll_chance_i(aurEff->GetSpellEffectInfo().PointsPerResource * (*cost)))
                target->ModifyPower(POWER_COMBO_POINTS, 1);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_rog_ruthlessness::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 185438 - Shadowstrike
class spell_rog_shadowstrike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_PREMEDITATION_AURA, SPELL_ROGUE_SLICE_AND_DICE, SPELL_ROGUE_PREMEDITATION_PASSIVE,
                SPELL_ROGUE_SHADOWSTEP_LEAP, SPELL_ROGUE_STRIKE_FROM_THE_SHADOWS_SLOW, SPELL_ROGUE_STRIKE_FROM_THE_SHADOWS_STUN })
            && ValidateSpellEffect({ { SPELL_ROGUE_PREMEDITATION_PASSIVE, EFFECT_0 } });
    }

    SpellCastResult HandleCheckCast()
    {
        // Because the premeditation aura is removed when we're out of stealth,
        // when we reach HandleEnergize the aura won't be there, even if it was when player launched the spell
        _hasPremeditationAura = GetCaster()->HasAura(SPELL_ROGUE_PREMEDITATION_AURA);
        return SPELL_FAILED_SUCCESS;
    }

    // "While Stealth is active, you strike through the shadows and appear behind your target": the range and
    // damage part is 245623, which spell_rog_stealth keeps up while stealthed for rogues that know rank 2
    void HandleLeapBehind()
    {
        if (!GetCaster()->HasAura(SPELL_ROGUE_SHADOWSTRIKE_STEALTH_BONUS))
            return;

        if (Unit* target = GetExplTargetUnit())
            GetCaster()->CastSpell(target, SPELL_ROGUE_SHADOWSTEP_LEAP, true);
    }

    void HandleEnergize(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (_hasPremeditationAura)
        {
            if (caster->HasAura(SPELL_ROGUE_SLICE_AND_DICE))
                if (Aura* premeditationPassive = caster->GetAura(SPELL_ROGUE_PREMEDITATION_PASSIVE))
                    if (AuraEffect const* auraEff = premeditationPassive->GetEffect(EFFECT_1))
                        SetHitDamage(GetHitDamage() + auraEff->GetAmount());

            // Grant 10 seconds of slice and dice
            int32 duration = sSpellMgr->AssertSpellInfo(SPELL_ROGUE_PREMEDITATION_PASSIVE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(GetCaster());

            CastSpellExtraArgs args;
            args.TriggerFlags = TRIGGERED_FULL_MASK;
            args.AddSpellMod(SPELLVALUE_DURATION, duration * IN_MILLISECONDS);
            caster->CastSpell(caster, SPELL_ROGUE_SLICE_AND_DICE, args);
        }
    }

    // Strike from the Shadows: stuns the target, players are dazed instead
    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        if (caster->HasAura(SPELL_ROGUE_STRIKE_FROM_THE_SHADOWS))
        {
            if (target->GetTypeId() == TYPEID_PLAYER)
                caster->CastSpell(target, SPELL_ROGUE_STRIKE_FROM_THE_SHADOWS_SLOW, true);
            else
                caster->CastSpell(target, SPELL_ROGUE_STRIKE_FROM_THE_SHADOWS_STUN, true);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_rog_shadowstrike::HandleCheckCast);
        BeforeCast += SpellCastFn(spell_rog_shadowstrike::HandleLeapBehind);
        OnEffectHitTarget += SpellEffectFn(spell_rog_shadowstrike::HandleEnergize, EFFECT_2, SPELL_EFFECT_ENERGIZE);
        OnEffectHitTarget += SpellEffectFn(spell_rog_shadowstrike::HandleHitTarget, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }

private:
    bool _hasPremeditationAura = false;
};

// Called by 1784 - Stealth and 185313 - Shadow Dance
class spell_rog_shadow_focus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SHADOW_FOCUS, SPELL_ROGUE_SHADOW_FOCUS_EFFECT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_ROGUE_SHADOW_FOCUS);
    }

    void HandleEffectApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_SHADOW_FOCUS_EFFECT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_ROGUE_SHADOW_FOCUS_EFFECT);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_shadow_focus::HandleEffectApply, EFFECT_1, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_shadow_focus::HandleEffectRemove, EFFECT_1, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 197835 - Shuriken Storm
class spell_rog_shuriken_storm : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SHURIKEN_STORM_ENERGIZE, SPELL_ROGUE_SHURIKEN_COMBO_BUFF })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    SpellCastResult HandleCheckCast()
    {
        // Stealth is gone by the time the shurikens land
        _stealthed = IsStealthedOrShadowDancing(GetCaster());
        return SPELL_CAST_OK;
    }

    // "Damage increased by $s3% while Stealth or Shadow Dance is active"
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (_stealthed)
            AddPct(pctMod, GetEffectInfo(EFFECT_2).CalcValue(GetCaster()));
    }

    void HandleEnergize(SpellEffIndex effIndex) const
    {
        Unit* caster = GetCaster();
        int32 targets = static_cast<int32>(GetUnitTargetCountForEffect(effIndex));

        caster->CastSpell(caster, SPELL_ROGUE_SHURIKEN_STORM_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, targets } }
        });

        // Shuriken Combo: one stack of 245640 for each enemy hit beyond the first
        if (targets > 1 && caster->HasAura(SPELL_ROGUE_SHURIKEN_COMBO))
            caster->CastSpell(caster, SPELL_ROGUE_SHURIKEN_COMBO_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell(),
                .SpellValueOverrides = { { SPELLVALUE_AURA_STACK, targets - 1 } }
            });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_rog_shuriken_storm::HandleCheckCast);
        CalcDamage += SpellCalcDamageFn(spell_rog_shuriken_storm::CalculateDamage);
        OnEffectHit += SpellEffectFn(spell_rog_shuriken_storm::HandleEnergize, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    bool _stealthed = false;
};

// 51723 - Fan of Knives
// Assassination's AoE builder - generates 1 combo point per cast (not per target hit).
// The reference source also clears old Killing Spree debuffs by hardcoded id on this cast,
// which looks like stale drift from a much older Killing Spree shape - dropped rather than
// ported.
class spell_rog_fan_of_knives : public SpellScript
{
    void HandleOnCast()
    {
        GetCaster()->ModifyPower(POWER_COMBO_POINTS, 1);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_rog_fan_of_knives::HandleOnCast);
    }
};

// 193315 - Saber Slash (Outlaw's basic builder)
// Was previously mislabeled in this file as "Sinister Strike" and carried a Burning Crusade
// Tier 5 2-piece set bonus check (37169) that has no place in Legion at all - same dead-content
// pattern found and removed from Envenom/Eviscerate above. Confirmed via three independent
// reference lineages that 193315 is actually Saber Slash: a chance to strike again for free,
// granting the Opportunity buff (which lets the next Pistol Shot be cast free) and an extra
// combo point, with the chance boosted by the Skull and Crossbones buff (one of Roll the Bones'
// possible rolls, already implemented elsewhere in this file).
class spell_rog_saber_slash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SABER_SLASH, SPELL_ROGUE_OPPORTUNITY, SPELL_ROGUE_SKULL_AND_CROSSBONES })
            && ValidateSpellEffect({ { SPELL_ROGUE_SABER_SLASH, EFFECT_4 } });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        SpellInfo const* saberSlash = sSpellMgr->AssertSpellInfo(SPELL_ROGUE_SABER_SLASH, GetCastDifficulty());
        int32 chance = saberSlash->GetEffect(EFFECT_4).CalcValue(caster);

        if (AuraEffect const* skullAndCrossbones = caster->GetAuraEffect(SPELL_ROGUE_SKULL_AND_CROSSBONES, EFFECT_0))
            chance += skullAndCrossbones->GetAmount();

        if (!roll_chance_i(chance))
            return;

        caster->CastSpell(caster, SPELL_ROGUE_OPPORTUNITY, true);

        SpellNonMeleeDamage log(caster, target, GetSpellInfo(), GetSpell()->m_SpellVisual, GetSpellInfo()->SchoolMask);
        log.damage = GetHitDamage();
        caster->DealSpellDamage(&log, false);
        caster->SendSpellNonMeleeDamageLog(&log);

        caster->ModifyPower(POWER_COMBO_POINTS, 1);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_saber_slash::HandleHit, EFFECT_2, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 193537 - Weaponmaster
// "Your abilities have a $h% chance to hit the target twice each time they deal damage". EFFECT_0 is
// SPELL_AURA_PROC_TRIGGER_SPELL_COPY, which has no engine handler, so the second hit is dealt here. The chance
// (6%) and the 0.5 sec internal cooldown are the aura's own proc data and are rolled by the proc system.
class spell_rog_weaponmaster : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() && eventInfo.GetSpellInfo() && eventInfo.GetActionTarget();
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();
        Unit* target = eventInfo.GetActionTarget();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();

        SpellNonMeleeDamage log(caster, target, spellInfo, { spellInfo->GetSpellXSpellVisualId(caster), 0 }, spellInfo->SchoolMask);
        log.damage = eventInfo.GetDamageInfo()->GetDamage();
        log.cleanDamage = log.damage;
        caster->DealSpellDamage(&log, false);
        caster->SendSpellNonMeleeDamageLog(&log);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_weaponmaster::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_rog_weaponmaster::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL_COPY);
    }
};

// 1784 - Stealth
// 115191 - Stealth (replaces 1784 for rogues with Subterfuge)
class spell_rog_stealth : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_ROGUE_SANCTUARY,
            SPELL_ROGUE_STEALTH_STEALTH_AURA,
            SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA,
            SPELL_ROGUE_MASTER_OF_SHADOWS_ENERGIZE,
            SPELL_ROGUE_MASTER_OF_SUBTLETY_BUFF,
            SPELL_ROGUE_NIGHTSTALKER_BUFF,
            SPELL_ROGUE_SHADOWSTRIKE_STEALTH_BONUS,
            SPELL_ROGUE_SUBTERFUGE_AURA
        });
    }

    void HandleEffectApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();

        // the Subterfuge grace period ends when stealth is entered again
        target->RemoveAurasDueToSpell(SPELL_ROGUE_SUBTERFUGE_AURA);

        target->CastSpell(target, SPELL_ROGUE_SANCTUARY, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
        target->CastSpell(target, SPELL_ROGUE_STEALTH_STEALTH_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
        target->CastSpell(target, SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });

        // Shadowstrike (Rank 2): more range and damage, and the leap behind the target, while Stealth is active
        if (target->HasAura(SPELL_ROGUE_SHADOWSTRIKE_RANK_2))
            target->CastSpell(target, SPELL_ROGUE_SHADOWSTRIKE_STEALTH_BONUS, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff
            });

        ApplyStealthTalentAuras(target, aurEff);
    }

    void HandleEffectRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();

        target->RemoveAurasDueToSpell(SPELL_ROGUE_STEALTH_STEALTH_AURA);
        target->RemoveAurasDueToSpell(SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA);
        target->RemoveAurasDueToSpell(SPELL_ROGUE_SHADOWSTRIKE_STEALTH_BONUS);

        RemoveStealthTalentAuras(target);

        // Subterfuge: abilities requiring Stealth stay usable for 115192's duration after Stealth breaks
        if (target->HasAura(SPELL_ROGUE_SUBTERFUGE))
            target->CastSpell(target, SPELL_ROGUE_SUBTERFUGE_AURA, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff
            });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_stealth::HandleEffectApply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_stealth::HandleEffectRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 115192 - Subterfuge
class spell_rog_subterfuge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA });
    }

    void HandleEffectApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        // the stealth "stance" is what the client and the cast checks look at for abilities requiring Stealth
        GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Stealth or Vanish took over in the meantime and owns the stance now
        Unit* target = GetTarget();
        if (!target->HasAuraType(SPELL_AURA_MOD_STEALTH))
            target->RemoveAurasDueToSpell(SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_rog_subterfuge::HandleEffectApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_subterfuge::HandleEffectRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 57934 - Tricks of the Trade
class spell_rog_tricks_of_the_trade_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_TRICKS_OF_THE_TRADE_PROC });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEFAULT || !GetTarget()->HasAura(SPELL_ROGUE_TRICKS_OF_THE_TRADE_PROC))
            GetTarget()->GetThreatManager().UnregisterRedirectThreat(SPELL_ROGUE_TRICKS_OF_THE_TRADE);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* rogue = GetTarget();
        if (ObjectAccessor::GetUnit(*rogue, _redirectTarget))
            rogue->CastSpell(rogue, SPELL_ROGUE_TRICKS_OF_THE_TRADE_PROC, aurEff);
        Remove(AURA_REMOVE_BY_DEFAULT);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_tricks_of_the_trade_aura::OnRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectProc += AuraEffectProcFn(spell_rog_tricks_of_the_trade_aura::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }

    ObjectGuid _redirectTarget;
public:
    void SetRedirectTarget(ObjectGuid guid) { _redirectTarget = guid; }
};

// 57934 - Tricks of the Trade
class spell_rog_tricks_of_the_trade : public SpellScript
{
    void DoAfterHit()
    {
        if (Aura* aura = GetHitAura())
            if (spell_rog_tricks_of_the_trade_aura* script = aura->GetScript<spell_rog_tricks_of_the_trade_aura>())
            {
                if (Unit* explTarget = GetExplTargetUnit())
                    script->SetRedirectTarget(explTarget->GetGUID());
                else
                    script->SetRedirectTarget(ObjectGuid::Empty);
            }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_tricks_of_the_trade::DoAfterHit);
    }
};

// 59628 - Tricks of the Trade (Proc)
class spell_rog_tricks_of_the_trade_proc : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->GetThreatManager().UnregisterRedirectThreat(SPELL_ROGUE_TRICKS_OF_THE_TRADE);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_tricks_of_the_trade_proc::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 198020 - Turn the Tables (PvP Talent)
class spell_rog_turn_the_tables : public AuraScript
{
    bool CheckForStun(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        return eventInfo.GetProcSpell() && eventInfo.GetProcSpell()->GetSpellInfo()->HasAura(SPELL_AURA_MOD_STUN);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_turn_the_tables::CheckForStun, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 198023 - Turn the Tables (periodic)
class spell_rog_turn_the_tables_periodic_check : public AuraScript
{
    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_TURN_THE_TABLES_BUFF });
    }

    void CheckForStun(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        if (!target->HasAuraType(SPELL_AURA_MOD_STUN))
        {
            target->CastSpell(target, SPELL_ROGUE_TURN_THE_TABLES_BUFF, aurEff);
            PreventDefaultAction();
            Remove();
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_turn_the_tables_periodic_check::CheckForStun, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1856 - Vanish - SPELL_ROGUE_VANISH
class spell_rog_vanish : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_VANISH_AURA, SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA });
    }

    void OnLaunchTarget(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* target = GetHitUnit();

        target->RemoveAurasByType(SPELL_AURA_MOD_STALKED);
        if (target->GetTypeId() != TYPEID_PLAYER)
            return;

        if (target->HasAura(SPELL_ROGUE_VANISH_AURA))
            return;

        target->CastSpell(target, SPELL_ROGUE_VANISH_AURA, TRIGGERED_FULL_MASK);
        target->CastSpell(target, SPELL_ROGUE_STEALTH_SHAPESHIFT_AURA, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_rog_vanish::OnLaunchTarget, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 11327 - Vanish
class spell_rog_vanish_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_STEALTH, SPELL_ROGUE_STEALTH_SUBTERFUGE });
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        // Subterfuge replaces Stealth with 115191
        target->CastSpell(target, target->HasAura(SPELL_ROGUE_SUBTERFUGE) ? SPELL_ROGUE_STEALTH_SUBTERFUGE : SPELL_ROGUE_STEALTH, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_vanish_aura::HandleEffectRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 79134 - Venomous Wounds
class spell_rog_venomous_wounds : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_ROGUE_VENOM_RUSH, EFFECT_0 } });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        int32 extraEnergy = aurEff->GetAmount();
        // Venom Rush: Venomous Wounds grants $s1 additional Energy
        if (AuraEffect const* venomRush = GetTarget()->GetAuraEffect(SPELL_ROGUE_VENOM_RUSH, EFFECT_0))
            extraEnergy += venomRush->GetAmount();

        GetTarget()->ModifyPower(POWER_ENERGY, extraEnergy);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_rog_venomous_wounds::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 35551 - Combat Potency
// "Your off-hand attacks have a $s1% chance to generate $35546s1 Energy": the chance is the amount of the
// trigger effect, the aura's own proc chance is 100.
class spell_rog_combat_potency : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetAttackType() == OFF_ATTACK && roll_chance_i(aurEff->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_combat_potency::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 193640 - Elaborate Planning
// "Your finishing moves grant..." - the trigger effect carries no spell class mask to restrict it itself
class spell_rog_elaborate_planning : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        return GetFinishingMoveCPCost(eventInfo.GetProcSpell()).value_or(0) > 0;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_elaborate_planning::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 14190 - Seal Fate
// "When you critically strike with a melee attack that generates combo points, you gain an additional combo
// point per critical strike". The critical strike requirement is the spell_proc HitMask.
class spell_rog_seal_fate : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        // the two strikes of Mutilate (1329) are separate triggered spells, the combo points are on 1329 itself
        if (spellInfo->Id == SPELL_ROGUE_MUTILATE_MAIN_HAND || spellInfo->Id == SPELL_ROGUE_MUTILATE_OFF_HAND)
            return true;

        for (SpellEffectInfo const& spellEffectInfo : spellInfo->GetEffects())
            if (spellEffectInfo.IsEffect(SPELL_EFFECT_ENERGIZE) && spellEffectInfo.MiscValue == POWER_COMBO_POINTS)
                return true;

        return false;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_seal_fate::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

void AddSC_rogue_spell_scripts()
{
    RegisterSpellScript(spell_rog_backstab);
    RegisterSpellScript(spell_rog_blade_flurry);
    RegisterSpellScript(spell_rog_alacrity);
    RegisterSpellAndAuraScriptPair(spell_rog_cannonball_barrage, spell_rog_cannonball_barrage_aura);
    RegisterSpellScript(spell_rog_cheat_death);
    RegisterSpellScript(spell_rog_combat_potency);
    RegisterSpellScript(spell_rog_deadly_poison);
    RegisterSpellScript(spell_rog_deepening_shadows);
    RegisterSpellScript(spell_rog_elaborate_planning);
    RegisterSpellScript(spell_rog_envenom);
    RegisterSpellScript(spell_rog_eviscerate);
    RegisterSpellScript(spell_rog_grappling_hook);
    RegisterSpellScript(spell_rog_relentless_strikes);
    RegisterSpellScript(spell_rog_honor_among_thieves);
    RegisterSpellAndAuraScriptPair(spell_rog_killing_spree, spell_rog_killing_spree_aura);
    RegisterSpellScript(spell_rog_kidney_shot);
    RegisterSpellScript(spell_rog_between_the_eyes);
    RegisterSpellScript(spell_rog_kingsbane);
    RegisterSpellScript(spell_rog_mastery_main_gauche);
    RegisterSpellAndAuraScriptPair(spell_rog_nightblade, spell_rog_nightblade_aura);
    RegisterSpellScript(spell_rog_pickpocket);
    RegisterSpellScript(spell_rog_poisoned_knife);
    RegisterSpellScript(spell_rog_premeditation);
    RegisterSpellScript(spell_rog_restless_blades);
    RegisterSpellScript(spell_rog_roll_the_bones);
    RegisterSpellScript(spell_rog_rupture);
    RegisterSpellScript(spell_rog_ruthlessness);
    RegisterSpellAndAuraScriptPair(spell_rog_shadow_dance, spell_rog_shadow_dance_aura);
    RegisterSpellScript(spell_rog_shadow_techniques);
    RegisterSpellScript(spell_rog_fan_of_knives);
    RegisterSpellScript(spell_rog_shadowstrike);
    RegisterSpellScript(spell_rog_shadow_focus);
    RegisterSpellScript(spell_rog_shuriken_storm);
    RegisterSpellScript(spell_rog_saber_slash);
    RegisterSpellScript(spell_rog_seal_fate);
    RegisterSpellScript(spell_rog_stealth);
    RegisterSpellScript(spell_rog_subterfuge);
    RegisterSpellScript(spell_rog_weaponmaster);
    RegisterSpellAndAuraScriptPair(spell_rog_tricks_of_the_trade, spell_rog_tricks_of_the_trade_aura);
    RegisterSpellScript(spell_rog_tricks_of_the_trade_proc);
    RegisterSpellScript(spell_rog_turn_the_tables);
    RegisterSpellScript(spell_rog_turn_the_tables_periodic_check);
    RegisterSpellScript(spell_rog_vanish);
    RegisterSpellScript(spell_rog_vanish_aura);
    RegisterSpellScript(spell_rog_venomous_wounds);
}
