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

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "ScriptMgr.h"
#include "Containers.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"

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

    // baseline and talents, second pass
    SPELL_ROGUE_AMBUSH                              = 8676,
    SPELL_ROGUE_BACKSTAB                            = 53,
    SPELL_ROGUE_CHEAP_SHOT                          = 1833,
    SPELL_ROGUE_CLOAK_OF_SHADOWS                    = 31224,
    SPELL_ROGUE_CRIMSON_VIAL                        = 185311,
    SPELL_ROGUE_DEATH_FROM_ABOVE_BUFF               = 163786,
    SPELL_ROGUE_DEATH_FROM_ABOVE_STRIKE             = 178070,
    SPELL_ROGUE_EVASION                             = 5277,
    SPELL_ROGUE_FEINT                               = 1966,
    SPELL_ROGUE_GARROTE                             = 703,
    SPELL_ROGUE_GARROTE_RANK_2                      = 231719,
    SPELL_ROGUE_GARROTE_SILENCE                     = 1330,
    SPELL_ROGUE_GHOSTLY_STRIKE                      = 196937,
    SPELL_ROGUE_GLOOMBLADE                          = 200758,
    SPELL_ROGUE_INTERNAL_BLEEDING                   = 154904,
    SPELL_ROGUE_INTERNAL_BLEEDING_DOT               = 154953,
    SPELL_ROGUE_PISTOL_SHOT                         = 185763,
    SPELL_ROGUE_RIPOSTE                             = 199754,
    SPELL_ROGUE_ROLL_THE_BONES                      = 193316,
    SPELL_ROGUE_RUN_THROUGH                         = 2098,
    SPELL_ROGUE_RUPTURE                             = 1943,
    SPELL_ROGUE_SABER_SLASH_EXTRA_STRIKE            = 197834,
    SPELL_ROGUE_SHADOWSTRIKE                        = 185438,
    SPELL_ROGUE_SPRINT_WATER_WALK                   = 245756,
    SPELL_ROGUE_THUGGEE                             = 196861,
    SPELL_ROGUE_VENDETTA                            = 79140,

    // artifact traits
    SPELL_ROGUE_AKAARIS_SOUL_SOUL_RIP               = 220893,
    SPELL_ROGUE_BAG_OF_TRICKS_AREATRIGGER           = 192661,
    SPELL_ROGUE_BAG_OF_TRICKS_DAMAGE                = 192660,
    SPELL_ROGUE_BLUNDERBUSS                         = 202897,
    SPELL_ROGUE_BLUNDERBUSS_OVERRIDE                = 202848,
    SPELL_ROGUE_BLUNDERBUSS_SHOT                    = 202895,
    SPELL_ROGUE_BLURRED_TIME                        = 202769,
    SPELL_ROGUE_BLURRED_TIME_BUFF                   = 202776,
    SPELL_ROGUE_CURSE_OF_THE_DREADBLADES_DAMAGE     = 202669,
    SPELL_ROGUE_EMBRACE_OF_DARKNESS_SHIELD          = 197603,
    SPELL_ROGUE_FORTUNES_BITE                       = 197369,
    SPELL_ROGUE_FROM_THE_SHADOWS                    = 192428,
    SPELL_ROGUE_FROM_THE_SHADOWS_AURA               = 192432,
    SPELL_ROGUE_FROM_THE_SHADOWS_DAMAGE             = 192434,
    SPELL_ROGUE_GOREMAWS_BITE_MAIN_HAND             = 209783,
    SPELL_ROGUE_GREED                               = 202820,
    SPELL_ROGUE_GREED_DAMAGE                        = 202822,
    SPELL_ROGUE_GREED_HEAL                          = 202824,
    SPELL_ROGUE_HIDDEN_BLADE_BUFF                   = 202754,
    SPELL_ROGUE_KINGSBANE                           = 192759,
    SPELL_ROGUE_KINGSBANE_MAIN_HAND                 = 222062,
    SPELL_ROGUE_KINGSBANE_OFF_HAND                  = 192760,
    SPELL_ROGUE_LOADED_DICE                         = 238139,
    SPELL_ROGUE_LOADED_DICE_BUFF                    = 240837,
    SPELL_ROGUE_SHADOW_SWIFTNESS                    = 192422,
    SPELL_ROGUE_SHADOWS_WHISPER                     = 242707,
    SPELL_ROGUE_SURGE_OF_TOXINS_DEBUFF              = 192425,
    SPELL_ROGUE_URGE_TO_KILL                        = 192384,
    SPELL_ROGUE_URGE_TO_KILL_ENERGIZE               = 242164,

    // honor talents
    SPELL_ROGUE_CHEAP_TRICKS                        = 212035,
    SPELL_ROGUE_CHEAP_TRICKS_MISS                   = 212150,
    SPELL_ROGUE_COLD_BLOOD_DAMAGE                   = 213983,
    SPELL_ROGUE_CREEPING_VENOM                      = 198092,
    SPELL_ROGUE_CREEPING_VENOM_DOT                  = 198097,
    SPELL_ROGUE_DEADLY_BREW                         = 197044,
    SPELL_ROGUE_DEADLY_BREW_DEBUFF                  = 197046,
    SPELL_ROGUE_FLYING_DAGGERS                      = 198128,
    SPELL_ROGUE_INTENT_TO_KILL                      = 197007,
    SPELL_ROGUE_MANEUVERABILITY                     = 197000,
    SPELL_ROGUE_MANEUVERABILITY_BUFF                = 197003,
    SPELL_ROGUE_MIND_NUMBING_POISON                 = 197050,
    SPELL_ROGUE_MIND_NUMBING_POISON_DEBUFF          = 197051,
    SPELL_ROGUE_MIND_NUMBING_POISON_DAMAGE          = 197062,
    SPELL_ROGUE_SILHOUETTE                          = 197899,
    SPELL_ROGUE_SYSTEM_SHOCK                        = 198145,
    SPELL_ROGUE_SYSTEM_SHOCK_DAMAGE                 = 198222,
    SPELL_ROGUE_THICK_AS_THIEVES                    = 221622,
    SPELL_ROGUE_THICK_AS_THIEVES_BUFF               = 221630,
    SPELL_ROGUE_UNFAIR_ADVANTAGE_BUFF               = 209417,
    SPELL_ROGUE_VEIL_OF_MIDNIGHT                    = 198952,
    SPELL_ROGUE_VEIL_OF_MIDNIGHT_BUFF               = 199027,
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
            // 22482 chains from the rogue to every enemy around, the enemy that was struck must not be one of them
            if (Unit* victim = eventInfo.GetProcTarget())
                args.SetCustomArg(victim->GetGUID());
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

// 22482 - Blade Flurry
// The copy hits its target and chains from the rogue (SPELL_ATTR2_CHAIN_FROM_CASTER, 100 chain targets). The enemy
// that took the original attack is around the rogue too and would be struck a second time.
class spell_rog_blade_flurry_damage : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        if (ObjectGuid const* victim = std::any_cast<ObjectGuid>(&GetSpell()->m_customArg))
            targets.remove_if([victim](WorldObject const* target) { return target->GetGUID() == *victim; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_rog_blade_flurry_damage::FilterTargets, EFFECT_0, TARGET_UNIT_TARGET_ENEMY);
    }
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
        return ValidateSpellInfo({ SPELL_ROGUE_DEADLY_POISON_INSTANT_DAMAGE, SPELL_ROGUE_DEADLY_BREW_DEBUFF, SPELL_ROGUE_MIND_NUMBING_POISON_DEBUFF });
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

    // Deadly Brew: "Deadly Poison also causes Wound Poison's reduced healing received effect"
    // Mind-numbing Poison: "Deadly Poison will also infect the target with Mind-numbing Poison"
    void HandleAfterHit() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !target->IsAlive())
            return;

        if (caster->HasAura(SPELL_ROGUE_DEADLY_BREW))
            caster->CastSpell(target, SPELL_ROGUE_DEADLY_BREW_DEBUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
            });

        if (caster->HasAura(SPELL_ROGUE_MIND_NUMBING_POISON))
            caster->CastSpell(target, SPELL_ROGUE_MIND_NUMBING_POISON_DEBUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
            });
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_rog_deadly_poison::HandleInstantDamage, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
        AfterHit += SpellHitFn(spell_rog_deadly_poison::HandleAfterHit);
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
        return ValidateSpellEffect({ { SPELL_ROGUE_SHADOW_TECHNIQUES_ENERGIZE, EFFECT_1 } });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && !eventInfo.GetSpellInfo() && damageInfo->GetAttackType() == BASE_ATTACK && roll_chance_i(40);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        CastSpellExtraArgs args(aurEff);

        // Fortune's Bite: "Shadow Techniques has a $m1% chance to generate 2 combo points"
        if (AuraEffect const* fortunesBite = target->GetAuraEffect(SPELL_ROGUE_FORTUNES_BITE, EFFECT_0))
            if (roll_chance_i(fortunesBite->GetAmount()))
                args.AddSpellMod(SPELLVALUE_BASE_POINT0, 2);

        // Shadow's Whisper: "Shadow Techniques also grants you $s1 Energy" (the second, empty effect of 196911)
        if (AuraEffect const* shadowsWhisper = target->GetAuraEffect(SPELL_ROGUE_SHADOWS_WHISPER, EFFECT_0))
            args.AddSpellMod(SPELLVALUE_BASE_POINT1, shadowsWhisper->GetAmount());

        target->CastSpell(target, SPELL_ROGUE_SHADOW_TECHNIQUES_ENERGIZE, args);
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

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_CREEPING_VENOM_DOT, SPELL_ROGUE_SYSTEM_SHOCK_DAMAGE });
    }

    // 1 point: 2 sec ... 5 points: 6 sec, 6 points: 7 sec
    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (target == caster)
        {
            if (Aura* aura = GetHitAura())
                SetFinishingMoveDuration(GetSpell(), aura, GetSpellInfo()->GetDuration(), IN_MILLISECONDS);
            return;
        }

        if (!target || !target->IsAlive())
            return;

        // Creeping Venom (honor talent)
        if (caster->HasAura(SPELL_ROGUE_CREEPING_VENOM))
            caster->CastSpell(target, SPELL_ROGUE_CREEPING_VENOM_DOT, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });

        // System Shock (honor talent): Envenom with at least $s1 combo points on a target afflicted by the rogue's
        // Garrote, Rupture and lethal poison
        if (AuraEffect const* systemShock = caster->GetAuraEffect(SPELL_ROGUE_SYSTEM_SHOCK, EFFECT_0))
        {
            ObjectGuid casterGuid = caster->GetGUID();
            if (GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0) >= systemShock->GetAmount()
                && target->HasAura(SPELL_ROGUE_GARROTE, casterGuid) && target->HasAura(SPELL_ROGUE_RUPTURE, casterGuid)
                && (target->HasAura(SPELL_ROGUE_DEADLY_POISON_DEBUFF, casterGuid) || target->HasAura(SPELL_ROGUE_WOUND_POISON_DEBUFF, casterGuid)))
                caster->CastSpell(target, SPELL_ROGUE_SYSTEM_SHOCK_DAMAGE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                    .TriggeringSpell = GetSpell()
                });
        }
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

// 154953 - Internal Bleeding
// "Kidney Shot also deals $154953o1 Bleed damage per combo point": the periodic damage is the amount for one point
class spell_rog_internal_bleeding : public AuraScript
{
    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= _comboPoints;
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_rog_internal_bleeding::CalculateDamage, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }

    int32 _comboPoints = 1;

public:
    void SetComboPoints(int32 comboPoints) { _comboPoints = comboPoints; }
};

// 408 - Kidney Shot
// 1 point: 2 sec ... 5 points: 6 sec, 6 points: 7 sec
class spell_rog_kidney_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_INTERNAL_BLEEDING_DOT });
    }

    void HandleAfterHit()
    {
        Aura* aura = GetHitAura();
        if (!aura)
            return;

        SetFinishingMoveDuration(GetSpell(), aura, GetSpellInfo()->GetDuration(), IN_MILLISECONDS);

        // Internal Bleeding
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        int32 comboPoints = GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
        if (comboPoints <= 0 || !caster->HasAura(SPELL_ROGUE_INTERNAL_BLEEDING))
            return;

        caster->CastSpell(target, SPELL_ROGUE_INTERNAL_BLEEDING_DOT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        if (Aura* internalBleeding = target->GetAura(SPELL_ROGUE_INTERNAL_BLEEDING_DOT, caster->GetGUID()))
            if (spell_rog_internal_bleeding* script = internalBleeding->GetScript<spell_rog_internal_bleeding>())
                script->SetComboPoints(comboPoints);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_kidney_shot::HandleAfterHit);
    }
};

// 199804 - Between the Eyes
// Damage per combo point. The stun (1 sec per combo point, SpellDuration [0, 5000]) is WorldObject::CalcSpellDuration's.
class spell_rog_between_the_eyes : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_rog_between_the_eyes::CalculateDamage);
    }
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
        // Loaded Dice (artifact trait, 240837): "your next Roll the Bones will grant at least two matches"
        bool loadedDice = caster->HasAura(SPELL_ROGUE_LOADED_DICE_BUFF);
        caster->RemoveAurasDueToSpell(SPELL_ROGUE_LOADED_DICE_BUFF);

        uint32 const sides = uint32(std::size(Spells));
        uint8 rolls[std::size(Spells)] = { };
        uint8 highestRoll = 0;
        for (uint32 attempt = 0; attempt < 100; ++attempt)
        {
            std::fill(std::begin(rolls), std::end(rolls), uint8(0));
            for (uint32 i = 0; i < sides; ++i)
                ++rolls[urand(0, sides - 1)];

            highestRoll = 0;
            for (uint8 roll : rolls)
                highestRoll = std::max(highestRoll, roll);

            if (!loadedDice || std::count(std::begin(rolls), std::end(rolls), highestRoll) >= 2)
                break;
        }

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

    // Flying Daggers (honor talent): "deals $s1% more damage when it strikes $s2 or more targets"
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Aura const* flyingDaggers = GetCaster()->GetAura(SPELL_ROGUE_FLYING_DAGGERS);
        if (!flyingDaggers)
            return;

        AuraEffect const* bonus = flyingDaggers->GetEffect(EFFECT_0);
        AuraEffect const* targets = flyingDaggers->GetEffect(EFFECT_1);
        if (bonus && targets && GetUnitTargetCountForEffect(EFFECT_0) >= targets->GetAmount())
            AddPct(pctMod, bonus->GetAmount());
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_rog_fan_of_knives::HandleOnCast);
        CalcDamage += SpellCalcDamageFn(spell_rog_fan_of_knives::CalculateDamage);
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
        return ValidateSpellInfo({ SPELL_ROGUE_SABER_SLASH, SPELL_ROGUE_OPPORTUNITY, SPELL_ROGUE_SKULL_AND_CROSSBONES,
                SPELL_ROGUE_SABER_SLASH_EXTRA_STRIKE, SPELL_ROGUE_BLUNDERBUSS_OVERRIDE })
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

        // Hidden Blade (artifact trait): "your next Saber Slash has 100% chance to strike a second time"
        bool hiddenBlade = caster->HasAura(SPELL_ROGUE_HIDDEN_BLADE_BUFF);
        if (!hiddenBlade && !roll_chance_i(chance))
            return;

        caster->RemoveAurasDueToSpell(SPELL_ROGUE_HIDDEN_BLADE_BUFF);
        caster->CastSpell(caster, SPELL_ROGUE_OPPORTUNITY, true);

        // the additional strike is its own spell: weapon damage and one more combo point
        caster->CastSpell(target, SPELL_ROGUE_SABER_SLASH_EXTRA_STRIKE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        // Blunderbuss (artifact trait): "$s2% chance that your next Pistol Shot will be replaced with Blunderbuss"
        if (AuraEffect const* blunderbuss = caster->GetAuraEffect(SPELL_ROGUE_BLUNDERBUSS, EFFECT_1))
            if (roll_chance_i(blunderbuss->GetAmount()))
                caster->CastSpell(caster, SPELL_ROGUE_BLUNDERBUSS_OVERRIDE, true);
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
            SPELL_ROGUE_SUBTERFUGE_AURA,
            SPELL_ROGUE_VEIL_OF_MIDNIGHT_BUFF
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

        // Veil of Midnight (honor talent): "you remain enveloped by the shadows for $199027d after Stealth or Vanish fades"
        if (target->HasAura(SPELL_ROGUE_VEIL_OF_MIDNIGHT))
            target->CastSpell(target, SPELL_ROGUE_VEIL_OF_MIDNIGHT_BUFF, CastSpellExtraArgsInit{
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
        return ValidateSpellInfo({ SPELL_ROGUE_TRICKS_OF_THE_TRADE_PROC, SPELL_ROGUE_THICK_AS_THIEVES_BUFF });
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
        if (Unit* redirectTarget = ObjectAccessor::GetUnit(*rogue, _redirectTarget))
        {
            rogue->CastSpell(rogue, SPELL_ROGUE_TRICKS_OF_THE_TRADE_PROC, aurEff);

            // Thick as Thieves (honor talent): "now increases your and the friendly target's damage"
            if (rogue->HasAura(SPELL_ROGUE_THICK_AS_THIEVES))
            {
                rogue->CastSpell(rogue, SPELL_ROGUE_THICK_AS_THIEVES_BUFF, aurEff);
                rogue->CastSpell(redirectTarget, SPELL_ROGUE_THICK_AS_THIEVES_BUFF, aurEff);
            }
        }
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

        switch (spellInfo->Id)
        {
            // the two strikes of Mutilate (1329) and of Kingsbane (192759) are separate triggered spells, the combo
            // points are on the spell that triggers them
            case SPELL_ROGUE_MUTILATE_MAIN_HAND:
            case SPELL_ROGUE_MUTILATE_OFF_HAND:
            case SPELL_ROGUE_KINGSBANE_MAIN_HAND:
            case SPELL_ROGUE_KINGSBANE_OFF_HAND:
            // Fan of Knives awards its combo point through a dummy effect ("Awards $s2 combo points")
            case SPELL_ROGUE_FAN_OF_KNIVES:
                return true;
            default:
                break;
        }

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

// 703 - Garrote, 1943 - Rupture, 154953 - Internal Bleeding
// Exsanguinate (200806) makes the rogue's Bleed effects "bleed out $s1% faster": the same damage in less time.
// The rate is applied to the period once; a refresh of the Bleed recalculates the period at the normal rate.
class spell_rog_bleed : public AuraScript
{
    void CalcPeriodic(AuraEffect const* /*aurEff*/, bool& /*isPeriodic*/, int32& amplitude)
    {
        if (_exsanguinateRate <= 1.0f)
            return;

        amplitude = std::max(int32(amplitude / _exsanguinateRate), 1);
        _exsanguinateRate = 1.0f;
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_rog_bleed::CalcPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }

    float _exsanguinateRate = 1.0f;

public:
    void Exsanguinate(Unit* caster, int32 fasterPct)
    {
        AuraEffect* bleed = GetEffect(EFFECT_0);
        if (!bleed || fasterPct <= 0)
            return;

        float rate = 1.0f + float(fasterPct) / 100.0f;
        int32 timer = bleed->GetPeriodicTimer();

        _exsanguinateRate = rate;
        bleed->CalculatePeriodic(caster, false, false);
        bleed->SetPeriodicTimer(int32(timer / rate));

        Aura* aura = GetAura();
        aura->SetDuration(int32(aura->GetDuration() / rate));
    }
};

// 200806 - Exsanguinate
class spell_rog_exsanguinate : public SpellScript
{
    static uint32 constexpr Bleeds[] = { SPELL_ROGUE_GARROTE, SPELL_ROGUE_RUPTURE, SPELL_ROGUE_INTERNAL_BLEEDING_DOT };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(Bleeds);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        for (uint32 spellId : Bleeds)
            if (Aura* bleed = GetHitUnit()->GetAura(spellId, caster->GetGUID()))
                if (spell_rog_bleed* script = bleed->GetScript<spell_rog_bleed>())
                    script->Exsanguinate(caster, GetEffectValue());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_exsanguinate::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 703 - Garrote
class spell_rog_garrote : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_GARROTE_RANK_2, SPELL_ROGUE_GARROTE_SILENCE });
    }

    SpellCastResult HandleCheckCast()
    {
        // Stealth is gone by the time Garrote lands
        _stealthed = _stealthed || GetCaster()->HasAuraType(SPELL_AURA_MOD_STEALTH);
        return SPELL_CAST_OK;
    }

    // Garrote (Rank 2): "silences the target for $1330d when used from Stealth"
    void HandleAfterHit()
    {
        if (_stealthed && GetHitAura() && GetCaster()->HasAura(SPELL_ROGUE_GARROTE_RANK_2))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_ROGUE_GARROTE_SILENCE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_rog_garrote::HandleCheckCast);
        AfterHit += SpellHitFn(spell_rog_garrote::HandleAfterHit);
    }

    bool _stealthed = false;
};

// 703 - Garrote
// Thuggee: "resets the remaining cooldown on Garrote when a target dies with your Garrote active"
class spell_rog_garrote_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_THUGGEE });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_ROGUE_THUGGEE))
                caster->GetSpellHistory()->ResetCooldown(GetId(), true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_garrote_aura::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 137619 - Marked for Death
// "Cooldown reset if the target dies within $d"
class spell_rog_marked_for_death : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        if (Unit* caster = GetCaster())
            caster->GetSpellHistory()->ResetCooldown(GetId(), true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_marked_for_death::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 152150 - Death from Above
// The whirl (EFFECT_1) is the spell's own damage. The second part is the rogue's finishing move, used on the
// target when the one second of 152150's own aura is over, with the combo points Death from Above spent and
// under 163786 (the "$163786s2% stronger effect"). The finishing move is a triggered cast, so the combo points
// are only lent to it for the cost calculation and nothing procs a second time.
class spell_rog_death_from_above_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_DEATH_FROM_ABOVE_STRIKE });
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || _comboPoints <= 0)
            return;

        Unit* rogue = GetTarget();
        if (Unit* target = ObjectAccessor::GetUnit(*rogue, _target))
            rogue->CastSpell(target, SPELL_ROGUE_DEATH_FROM_ABOVE_STRIKE, CastSpellExtraArgs(aurEff).SetCustomArg(_comboPoints));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_death_from_above_aura::HandleRemove,
            EFFECT_3, SPELL_AURA_IGNORE_HIT_DIRECTION, AURA_EFFECT_HANDLE_REAL);
    }

    ObjectGuid _target;
    int32 _comboPoints = 0;

public:
    void SetStrike(ObjectGuid target, int32 comboPoints)
    {
        _target = target;
        _comboPoints = comboPoints;
    }
};

class spell_rog_death_from_above : public SpellScript
{
    void HandleAfterCast()
    {
        Unit* target = GetExplTargetUnit();
        Aura* aura = GetCaster()->GetAura(GetSpellInfo()->Id);
        if (!target || !aura)
            return;

        if (spell_rog_death_from_above_aura* script = aura->GetScript<spell_rog_death_from_above_aura>())
            script->SetStrike(target->GetGUID(), GetSpell()->GetPowerTypeCostAmount(POWER_COMBO_POINTS).value_or(0));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_death_from_above::HandleAfterCast);
    }
};

// 178070 - Death from Above
class spell_rog_death_from_above_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_DEATH_FROM_ABOVE_BUFF, SPELL_ROGUE_ENVENOM, SPELL_ROGUE_RUN_THROUGH, SPELL_ROGUE_EVISCERATE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        int32 const* comboPoints = std::any_cast<int32>(&GetSpell()->m_customArg);
        if (!comboPoints || *comboPoints <= 0)
            return;

        // "$?s32645[Envenom]?s2098[Run Through][Eviscerate] your target on the way back down"
        Unit* caster = GetCaster();
        uint32 finishingMove = SPELL_ROGUE_EVISCERATE;
        if (caster->HasSpell(SPELL_ROGUE_ENVENOM))
            finishingMove = SPELL_ROGUE_ENVENOM;
        else if (caster->HasSpell(SPELL_ROGUE_RUN_THROUGH))
            finishingMove = SPELL_ROGUE_RUN_THROUGH;

        caster->CastSpell(caster, SPELL_ROGUE_DEATH_FROM_ABOVE_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        int32 currentComboPoints = caster->GetPower(POWER_COMBO_POINTS);
        caster->SetPower(POWER_COMBO_POINTS, *comboPoints);
        caster->CastSpell(GetHitUnit(), finishingMove, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        caster->SetPower(POWER_COMBO_POINTS, currentComboPoints);

        caster->RemoveAurasDueToSpell(SPELL_ROGUE_DEATH_FROM_ABOVE_BUFF);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_death_from_above_strike::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 2983 - Sprint
// Maneuverability (honor talent): "Sprint suppresses all movement-impairing effects for $197003d when used"
class spell_rog_sprint : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_MANEUVERABILITY_BUFF });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_ROGUE_MANEUVERABILITY))
            caster->CastSpell(caster, SPELL_ROGUE_MANEUVERABILITY_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_sprint::HandleAfterCast);
    }
};

// 245752 - Sprint
// Sprint (Rank 2, 245751): "Sprint now allows you to run over water". 245751 casts this aura when Sprint is used;
// it holds the water walking aura 245756 for as long as Sprint lasts.
class spell_rog_sprint_water_walk : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SPRINT, SPELL_ROGUE_SPRINT_WATER_WALK });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        if (!target->HasAura(SPELL_ROGUE_SPRINT))
            Remove();
        else if (!target->HasAura(SPELL_ROGUE_SPRINT_WATER_WALK))
            target->CastSpell(target, SPELL_ROGUE_SPRINT_WATER_WALK, aurEff);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_ROGUE_SPRINT_WATER_WALK);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_sprint_water_walk::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_sprint_water_walk::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 36554 - Shadowstep
class spell_rog_shadowstep : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_EVASION });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();

        // Shadow Swiftness (artifact trait): "activating Shadowstep grants you Evasion for $s1 sec"
        if (AuraEffect const* shadowSwiftness = caster->GetAuraEffect(SPELL_ROGUE_SHADOW_SWIFTNESS, EFFECT_0))
            if (!caster->HasAura(SPELL_ROGUE_EVASION))
                caster->CastSpell(caster, SPELL_ROGUE_EVASION, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .AddSpellMod(SPELLVALUE_DURATION, shadowSwiftness->GetAmount() * IN_MILLISECONDS));

        // Intent to Kill / Silhouette (honor talents): the cooldown is reduced by $s1% when Shadowstep is used on
        // the rogue's Vendetta target / on a friendly target
        Unit* target = GetExplTargetUnit();
        if (!target)
            return;

        int32 reductionPct = 0;
        if (AuraEffect const* intentToKill = caster->GetAuraEffect(SPELL_ROGUE_INTENT_TO_KILL, EFFECT_0))
            if (target->HasAura(SPELL_ROGUE_VENDETTA, caster->GetGUID()))
                reductionPct = intentToKill->GetAmount();

        if (AuraEffect const* silhouette = caster->GetAuraEffect(SPELL_ROGUE_SILHOUETTE, EFFECT_0))
            if (caster->IsFriendlyTo(target))
                reductionPct = std::max(reductionPct, silhouette->GetAmount());

        if (reductionPct <= 0)
            return;

        uint32 chargeCategoryId = GetSpellInfo()->ChargeCategoryId;
        SpellHistory* history = caster->GetSpellHistory();
        Milliseconds reduction(CalculatePct(history->GetChargeRecoveryTime(chargeCategoryId), reductionPct));
        history->ModifyChargeRecoveryTime(chargeCategoryId, -reduction);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_shadowstep::HandleAfterCast);
    }
};

// 79140 - Vendetta
class spell_rog_vendetta : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_URGE_TO_KILL_ENERGIZE, SPELL_ROGUE_FROM_THE_SHADOWS_AURA });
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        if (!GetHitAura())
            return;

        // Urge to Kill (artifact trait): "activating Vendetta grants $242164s1 energy plus an additional ... over $242164d"
        if (caster->HasAura(SPELL_ROGUE_URGE_TO_KILL))
            caster->CastSpell(caster, SPELL_ROGUE_URGE_TO_KILL_ENERGIZE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        // From the Shadows (artifact trait): "declaring your Vendetta unleashes a barrage of poisoned daggers at the target"
        if (caster->HasAura(SPELL_ROGUE_FROM_THE_SHADOWS))
            caster->CastSpell(GetHitUnit(), SPELL_ROGUE_FROM_THE_SHADOWS_AURA, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rog_vendetta::HandleAfterHit);
    }
};

// 192432 - From the Shadows
// "${20*$192434s1*$m1} Nature damage over $192432d": every tick throws as many daggers as the trait's amount
class spell_rog_from_the_shadows : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_FROM_THE_SHADOWS_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 daggers = 1;
        if (AuraEffect const* trait = caster->GetAuraEffect(SPELL_ROGUE_FROM_THE_SHADOWS, EFFECT_0))
            daggers = std::max(trait->GetAmount(), 1);

        for (int32 i = 0; i < daggers; ++i)
            caster->CastSpell(GetTarget(), SPELL_ROGUE_FROM_THE_SHADOWS_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_from_the_shadows::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 13750 - Adrenaline Rush
class spell_rog_adrenaline_rush : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_BLURRED_TIME_BUFF, SPELL_ROGUE_LOADED_DICE_BUFF });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();

        // Blurred Time (artifact trait): "while Adrenaline Rush is active, your ability cooldowns recover $202776s1% faster"
        if (caster->HasAura(SPELL_ROGUE_BLURRED_TIME))
            caster->CastSpell(caster, SPELL_ROGUE_BLURRED_TIME_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        // Loaded Dice (artifact trait): "activating Adrenaline Rush causes your next Roll the Bones to grant at least two matches"
        if (caster->HasAura(SPELL_ROGUE_LOADED_DICE))
            caster->CastSpell(caster, SPELL_ROGUE_LOADED_DICE_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_adrenaline_rush::HandleAfterCast);
    }
};

// 202895 - Blunderbuss
// 202848 replaces Pistol Shot with Blunderbuss for one shot; it has no charges to drop on its own
class spell_rog_blunderbuss : public SpellScript
{
    void HandleAfterCast()
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_ROGUE_BLUNDERBUSS_OVERRIDE);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_rog_blunderbuss::HandleAfterCast);
    }
};

// Passives whose client data names the proc flags and the triggered spell, but not the ability that is meant
// ("Rupture has a chance...", "activating Sprint..."). Their triggered spell is cast for the listed abilities only.
// Registered without a spell it never procs: for the passives whose flags do not fit the damage class of their
// ability, so that the ability's own script has to cast the triggered spell.
class spell_rog_proc_from_spells : public AuraScript
{
public:
    explicit spell_rog_proc_from_spells(uint32 spellId1 = 0, uint32 spellId2 = 0, uint32 spellId3 = 0, uint32 spellId4 = 0)
        : _spellIds{ { spellId1, spellId2, spellId3, spellId4 } } { }

private:
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && std::find(_spellIds.begin(), _spellIds.end(), spellInfo->Id) != _spellIds.end();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_proc_from_spells::CheckProc);
    }

    std::array<uint32, 4> _spellIds;
};

// 192424 - Surge of Toxins
// "Finishing moves increase Poison damage you deal to the target"
class spell_rog_surge_of_toxins : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_SURGE_OF_TOXINS_DEBUFF });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetProcTarget();
        return target && target != GetTarget() && GetFinishingMoveCPCost(eventInfo.GetProcSpell()).value_or(0) > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(eventInfo.GetProcTarget(), SPELL_ROGUE_SURGE_OF_TOXINS_DEBUFF, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_surge_of_toxins::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_surge_of_toxins::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 192657 - Bag of Tricks
// "Envenom and Rupture have a ${$s1/10}.1% chance per combo point spent to smash a vial of poison at the target's location"
class spell_rog_bag_of_tricks : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_BAG_OF_TRICKS_AREATRIGGER });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        Unit* target = eventInfo.GetProcTarget();
        if (!spellInfo || !target || target == GetTarget())
            return false;

        if (spellInfo->Id != SPELL_ROGUE_ENVENOM && spellInfo->Id != SPELL_ROGUE_RUPTURE)
            return false;

        int32 comboPoints = GetFinishingMoveCPCost(eventInfo.GetProcSpell()).value_or(0);
        return comboPoints > 0 && roll_chance_f(float(aurEff->GetAmount()) / 10.0f * float(comboPoints));
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(eventInfo.GetProcTarget(), SPELL_ROGUE_BAG_OF_TRICKS_AREATRIGGER, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_bag_of_tricks::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_bag_of_tricks::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 192661 - Bag of Tricks (areatrigger, spell misc 4928)
// "...creating a pool of acidic death that deals ${$192660s1*6} Nature damage over $192661d to all enemies within it":
// six hits of 192660 spread over the three seconds the pool lasts
struct areatrigger_rog_bag_of_tricks : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        _scheduler.Schedule(0ms, [this](TaskContext task)
        {
            if (Unit* caster = at->GetCaster())
                caster->CastSpell(at->GetPosition(), SPELL_ROGUE_BAG_OF_TRICKS_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);

            if (task.GetRepeatCounter() < 5)
                task.Repeat(500ms);
        });
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 238138 - Sinister Circulation
// "Successful Lethal Poison applications reduce the cooldown of Kingsbane by ${$s1/100} sec"
class spell_rog_sinister_circulation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_KINGSBANE });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_ROGUE_DEADLY_POISON_DEBUFF || spellInfo->Id == SPELL_ROGUE_WOUND_POISON_DEBUFF);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_ROGUE_KINGSBANE, -Milliseconds(aurEff->GetAmount() * 10));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_sinister_circulation::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_sinister_circulation::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 202665 - Curse of the Dreadblades
// "Each Saber Slash, Ghostly Strike, Ambush, or Pistol Shot [fills] your combo points. However, the Dreadblades
// will consume $202669s1% of your current health when you use a finishing move"
class spell_rog_curse_of_the_dreadblades : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_ROGUE_CURSE_OF_THE_DREADBLADES_DAMAGE, EFFECT_0 } });
    }

    static bool IsComboPointFiller(SpellInfo const* spellInfo)
    {
        switch (spellInfo->Id)
        {
            case SPELL_ROGUE_SABER_SLASH:
            case SPELL_ROGUE_SABER_SLASH_EXTRA_STRIKE:
            case SPELL_ROGUE_GHOSTLY_STRIKE:
            case SPELL_ROGUE_AMBUSH:
            case SPELL_ROGUE_PISTOL_SHOT:
            case SPELL_ROGUE_BLUNDERBUSS_SHOT:
                return true;
            default:
                return false;
        }
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        return IsComboPointFiller(spellInfo) || GetFinishingMoveCPCost(eventInfo.GetProcSpell()).value_or(0) > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        if (IsComboPointFiller(eventInfo.GetSpellInfo()))
            return;

        PreventDefaultAction();

        Unit* target = GetTarget();
        SpellInfo const* damage = sSpellMgr->AssertSpellInfo(SPELL_ROGUE_CURSE_OF_THE_DREADBLADES_DAMAGE, GetCastDifficulty());
        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(int32(target->CountPctFromCurHealth(damage->GetEffect(EFFECT_0).CalcValue(target))));
        target->CastSpell(target, SPELL_ROGUE_CURSE_OF_THE_DREADBLADES_DAMAGE, args);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_curse_of_the_dreadblades::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
        OnEffectProc += AuraEffectProcFn(spell_rog_curse_of_the_dreadblades::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 202755 - Deception
// "Activating Sprint causes Feint to activate for no Energy cost"
class spell_rog_deception : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_FEINT });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_ROGUE_SPRINT;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_FEINT, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_deception::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_deception::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 202820 - Greed
// "Run Through occasionally awakens The Dreadblades, unleashing a sweeping attack against all nearby enemies"
class spell_rog_greed : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_GREED_DAMAGE });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_ROGUE_RUN_THROUGH;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_GREED_DAMAGE, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_greed::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_greed::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 202822 - Greed
// "...and healing you for ${$MHP*.05} per target hit": the percentage is the amount of the trait 202820
class spell_rog_greed_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_GREED_HEAL });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        AuraEffect const* greed = caster->GetAuraEffect(SPELL_ROGUE_GREED, EFFECT_0);
        if (!greed)
            return;

        caster->CastSpell(caster, SPELL_ROGUE_GREED_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellBP0(int32(caster->CountPctFromMaxHealth(greed->GetAmount()))));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rog_greed_damage::HandleHit, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 197604 - Embrace of Darkness
// "When you enter Stealth or Shadow Dance, you gain an absorb shield for $AP damage"
class spell_rog_embrace_of_darkness : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_EMBRACE_OF_DARKNESS_SHIELD });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_ROGUE_STEALTH || spellInfo->Id == SPELL_ROGUE_STEALTH_SUBTERFUGE
            || spellInfo->Id == SPELL_ROGUE_SHADOW_DANCE);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(int32(target->GetTotalAttackPowerValue(BASE_ATTACK)));
        target->CastSpell(target, SPELL_ROGUE_EMBRACE_OF_DARKNESS_SHIELD, args);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_embrace_of_darkness::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_embrace_of_darkness::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 209781 - Shadow Nova
// "After using Shadowstrike or Cheap Shot or using Shuriken Storm while Shadow Dance is active, you explode"
class spell_rog_shadow_nova : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        switch (spellInfo->Id)
        {
            case SPELL_ROGUE_SHADOWSTRIKE:
            case SPELL_ROGUE_CHEAP_SHOT:
                return true;
            case SPELL_ROGUE_SHURIKEN_STORM_DAMAGE:
                return GetTarget()->HasAura(SPELL_ROGUE_SHADOW_DANCE);
            default:
                return false;
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_shadow_nova::CheckProc);
    }
};

// 209835 - Akaari's Soul
// "After using Shadowstrike or Cheap Shot, Akaari's Soul appears $m1 sec later and Soul Rips your target".
// Only the delayed Soul Rip is done; the soul itself (summon 197701) is a visual that needs its creature.
class spell_rog_akaaris_soul : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_AKAARIS_SOUL_SOUL_RIP });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && eventInfo.GetProcTarget() && (spellInfo->Id == SPELL_ROGUE_SHADOWSTRIKE || spellInfo->Id == SPELL_ROGUE_CHEAP_SHOT);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* rogue = GetTarget();
        ObjectGuid targetGuid = eventInfo.GetProcTarget()->GetGUID();
        rogue->m_Events.AddEventAtOffset([rogue, targetGuid]()
        {
            if (Unit* target = ObjectAccessor::GetUnit(*rogue, targetGuid))
                rogue->CastSpell(target, SPELL_ROGUE_AKAARIS_SOUL_SOUL_RIP, true);
        }, Seconds(std::max(aurEff->GetAmount(), 0)));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_akaaris_soul::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_akaaris_soul::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 213981 - Cold Blood (honor talent)
// "Your next Cheap Shot or Shadowstrike will deal $m1% of the target's total health in Shadow damage"
class spell_rog_cold_blood : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_COLD_BLOOD_DAMAGE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && eventInfo.GetProcTarget() && (spellInfo->Id == SPELL_ROGUE_SHADOWSTRIKE || spellInfo->Id == SPELL_ROGUE_CHEAP_SHOT);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* target = eventInfo.GetProcTarget();
        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(int32(target->CountPctFromMaxHealth(aurEff->GetAmount())));
        GetTarget()->CastSpell(target, SPELL_ROGUE_COLD_BLOOD_DAMAGE, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_rog_cold_blood::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_rog_cold_blood::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 206317 - Unfair Advantage (honor talent)
// "Ability critical strikes on targets with a lower health percentage than you increases your critical strike damage"
class spell_rog_unfair_advantage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_UNFAIR_ADVANTAGE_BUFF });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetProcTarget();
        return target && eventInfo.GetSpellInfo() && (eventInfo.GetHitMask() & PROC_HIT_CRITICAL)
            && target->GetHealthPct() < GetTarget()->GetHealthPct();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_ROGUE_UNFAIR_ADVANTAGE_BUFF, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_rog_unfair_advantage::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_rog_unfair_advantage::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 197051 - Mind-numbing Poison (honor talent)
// "Casting spells while under the effects of Mind-numbing Poison will cause you to take $197062s1 Nature damage"
class spell_rog_mind_numbing_poison : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_MIND_NUMBING_POISON_DAMAGE });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_ROGUE_MIND_NUMBING_POISON_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_rog_mind_numbing_poison::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 198097 - Creeping Venom (honor talent)
// "Creeping Venom's duration is refreshed when the target moves"
class spell_rog_creeping_venom : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (GetTarget()->isMoving())
            RefreshDuration();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_rog_creeping_venom::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 2094 - Blind
// 199743 - Parley
// Cheap Tricks (honor talent): "After coming out of Blind / Parley, the target's chance to miss attacks is increased"
class spell_rog_cheap_tricks : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROGUE_CHEAP_TRICKS_MISS });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            return;

        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_ROGUE_CHEAP_TRICKS))
                caster->CastSpell(GetTarget(), SPELL_ROGUE_CHEAP_TRICKS_MISS, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_rog_cheap_tricks::HandleRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_rogue_spell_scripts()
{
    RegisterSpellScript(spell_rog_adrenaline_rush);
    RegisterSpellScript(spell_rog_akaaris_soul);
    RegisterAreaTriggerAI(areatrigger_rog_bag_of_tricks);
    RegisterSpellScript(spell_rog_bag_of_tricks);
    RegisterSpellScript(spell_rog_blade_flurry_damage);
    RegisterSpellScript(spell_rog_bleed);
    RegisterSpellScript(spell_rog_blunderbuss);
    RegisterSpellScript(spell_rog_cheap_tricks);
    RegisterSpellScript(spell_rog_cold_blood);
    RegisterSpellScript(spell_rog_creeping_venom);
    RegisterSpellScript(spell_rog_curse_of_the_dreadblades);
    RegisterSpellAndAuraScriptPair(spell_rog_death_from_above, spell_rog_death_from_above_aura);
    RegisterSpellScript(spell_rog_death_from_above_strike);
    RegisterSpellScript(spell_rog_deception);
    RegisterSpellScript(spell_rog_embrace_of_darkness);
    RegisterSpellScript(spell_rog_exsanguinate);
    RegisterSpellScript(spell_rog_from_the_shadows);
    RegisterSpellAndAuraScriptPair(spell_rog_garrote, spell_rog_garrote_aura);
    RegisterSpellScript(spell_rog_greed);
    RegisterSpellScript(spell_rog_greed_damage);
    RegisterSpellScript(spell_rog_internal_bleeding);
    RegisterSpellScript(spell_rog_marked_for_death);
    RegisterSpellScript(spell_rog_mind_numbing_poison);
    RegisterSpellScript(spell_rog_shadow_nova);
    RegisterSpellScript(spell_rog_shadowstep);
    RegisterSpellScript(spell_rog_sinister_circulation);
    RegisterSpellScript(spell_rog_sprint);
    RegisterSpellScript(spell_rog_sprint_water_walk);
    RegisterSpellScript(spell_rog_surge_of_toxins);
    RegisterSpellScript(spell_rog_unfair_advantage);
    RegisterSpellScript(spell_rog_vendetta);

    // passives that only need to know which abilities trigger them
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_blademaster", SPELL_ROGUE_RIPOSTE);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_blood_of_the_assassinated", SPELL_ROGUE_RUPTURE);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_boarding_party", SPELL_ROGUE_BETWEEN_THE_EYES);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_cheap_tricks_pistol_shot", SPELL_ROGUE_BETWEEN_THE_EYES);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_dense_concoction", SPELL_ROGUE_CRIMSON_VIAL);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_energetic_stabbing", SPELL_ROGUE_BACKSTAB, SPELL_ROGUE_GLOOMBLADE,
        SPELL_ROGUE_SHADOWSTRIKE, SPELL_ROGUE_CHEAP_SHOT);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_feeding_frenzy", SPELL_ROGUE_GOREMAWS_BITE_MAIN_HAND);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_ghostly_shell", SPELL_ROGUE_CLOAK_OF_SHADOWS);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_hidden_blade", SPELL_ROGUE_AMBUSH);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_second_shuriken", SPELL_ROGUE_SHURIKEN_STORM_DAMAGE);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_sprint_rank_2", SPELL_ROGUE_SPRINT);
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_take_your_cut", SPELL_ROGUE_ROLL_THE_BONES, SPELL_ROGUE_SLICE_AND_DICE);
    // cast by spell_rog_vendetta / spell_rog_adrenaline_rush
    RegisterSpellScriptWithArgs(spell_rog_proc_from_spells, "spell_rog_no_proc");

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
