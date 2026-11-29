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
 * Scripts for spells with SPELLFAMILY_MAGE and SPELLFAMILY_GENERIC spells used by mage players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_mage_".
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "DB2Stores.h"
#include "GridNotifiers.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"

enum MageSpells
{
    SPELL_MAGE_ARCANE_BARRAGE                    = 44425,
    SPELL_MAGE_ARCANE_BARRAGE_TRIGGERED          = 241241,
    SPELL_MAGE_ENHANCED_PYROTECHNICS_AURA        = 157644,
    SPELL_MAGE_ARCANE_BLAST                      = 30451,
    SPELL_MAGE_ARCANE_CHARGE                     = 36032,
    SPELL_MAGE_ARCANE_MAGE                       = 137021,
    SPELL_MAGE_ARCANE_MISSILES                   = 5143,
    SPELL_MAGE_ARCANE_MISSILES_DAMAGE            = 7268,
    SPELL_MAGE_ARCANE_MISSILES_POWER             = 208030,
    SPELL_MAGE_ARCANE_MISSILES_CHARGES           = 79683,
    SPELL_MAGE_ARCANE_MISSILES_VISUAL_ONE        = 170571,
    SPELL_MAGE_ARCANE_MISSILES_VISUAL_TWO        = 79808,
    SPELL_MAGE_ARCANE_MISSILES_VISUAL_THREE      = 170572,
    SPELL_MAGE_PRESENCE_OF_MIND                  = 205025,
    SPELL_MAGE_BLAZING_BARRIER                   = 235313,
    SPELL_MAGE_BLAZING_BARRIER_TRIGGER           = 235314,
    SPELL_MAGE_BLAZING_SOUL                      = 235365,
    SPELL_MAGE_BLINK                             = 1953,
    SPELL_MAGE_BLIZZARD_DAMAGE                   = 190357,
    SPELL_MAGE_BLIZZARD_RANK_2                   = 236662,
    SPELL_MAGE_BRAIN_FREEZE                      = 190447,
    SPELL_MAGE_BRAIN_FREEZE_AURA                 = 190446,
    SPELL_MAGE_BRAIN_FREEZE_RANK_2               = 231584,
    SPELL_MAGE_CAUTERIZE_DOT                     = 87023,
    SPELL_MAGE_CAUTERIZED                        = 87024,
    SPELL_MAGE_CHILLED                           = 205708,
    SPELL_MAGE_CINDERSTORM                       = 198929,
    SPELL_MAGE_COMBUSTION                        = 190319,
    SPELL_MAGE_COMET_STORM_DAMAGE                = 153596,
    SPELL_MAGE_COMET_STORM_VISUAL                = 228601,
    SPELL_MAGE_CONE_OF_COLD                      = 120,
    SPELL_MAGE_CONE_OF_COLD_SLOW                 = 212792,
    SPELL_MAGE_CONJURE_REFRESHMENT               = 116136,
    SPELL_MAGE_CONJURE_REFRESHMENT_TABLE         = 167145,
    SPELL_MAGE_CONTROLLED_BURN                   = 205033,
    SPELL_MAGE_DISPLACEMENT_BEACON               = 212799,
    SPELL_MAGE_DRAGONHAWK_FORM                   = 32818,
    SPELL_MAGE_DRAGONS_BREATH                    = 31661,
    SPELL_MAGE_ALEXSTRASZAS_FURY                 = 235870,
    SPELL_MAGE_EROSION_TIMER                     = 210154,
    SPELL_MAGE_EROSION_AURASTATE                 = 210134,
    SPELL_MAGE_FINGERS_OF_FROST                  = 44544,
    SPELL_MAGE_FIRE_BLAST                        = 108853,
    SPELL_MAGE_FIRE_BLAST_RANK_2                 = 231568,
    SPELL_MAGE_FIREBALL                          = 133,
    SPELL_MAGE_FIRESTARTER                       = 205026,
    SPELL_MAGE_FLAME_PATCH_AREATRIGGER           = 205470,
    SPELL_MAGE_FLAME_PATCH_DAMAGE                = 205472,
    SPELL_MAGE_FLAME_PATCH_TALENT                = 205037,
    SPELL_MAGE_FLAMESTRIKE                       = 2120,
    SPELL_MAGE_FLURRY_DAMAGE                     = 228596,
    SPELL_MAGE_FROST_BOMB_AURA                    = 112948,
    SPELL_MAGE_FROST_BOMB_TRIGGERED               = 113092,
    SPELL_MAGE_FROST_NOVA                        = 122,
    SPELL_MAGE_FROZEN_ORB                        = 84714,
    SPELL_MAGE_GIRAFFE_FORM                      = 32816,
    SPELL_MAGE_GLACIAL_INSULATION                = 235297,
    SPELL_MAGE_HEATING_UP                        = 48107,
    SPELL_MAGE_HOT_STREAK                        = 48108,
    SPELL_MAGE_HYPOTHERMIA                       = 41425,
    SPELL_MAGE_ICE_BARRIER                       = 11426,
    SPELL_MAGE_ICE_BLOCK                         = 45438,
    SPELL_MAGE_ICE_FLOES                         = 108839,
    SPELL_MAGE_ICE_LANCE                         = 30455,
    SPELL_MAGE_ICE_NOVA                          = 157997,
    SPELL_MAGE_IGNITE                            = 12654,
    SPELL_MAGE_JOUSTER                           = 214626,
    SPELL_MAGE_JOUSTER_BUFF                      = 195391,
    SPELL_MAGE_FINGERS_OF_FROST_VISUAL_UI        = 126084,
    SPELL_MAGE_INCANTERS_FLOW                    = 116267,
    SPELL_MAGE_PHOENIX_FLAMES                    = 194466,
    SPELL_MAGE_PYROBLAST                         = 11366,
    SPELL_MAGE_PYROBLAST_CLEARCASTING_DRIVER     = 44448,
    SPELL_MAGE_PYROMANIAC                        = 205020,
    SPELL_MAGE_SCORCH                            = 2948,
    SPELL_MAGE_LIVING_BOMB_EXPLOSION             = 44461,
    SPELL_MAGE_LIVING_BOMB_PERIODIC              = 217694,
    SPELL_MAGE_MANA_SURGE                        = 37445,
    SPELL_MAGE_MIRROR_IMAGE_LEFT                 = 58834,
    SPELL_MAGE_MIRROR_IMAGE_RIGHT                = 58833,
    SPELL_MAGE_MIRROR_IMAGE_FRONT                = 58831,
    SPELL_MAGE_RAY_OF_FROST                      = 205021,
    SPELL_MAGE_RAY_OF_FROST_BONUS                = 208141,
    SPELL_MAGE_RAY_OF_FROST_BUFF                 = 208166,
    SPELL_MAGE_RESONANCE                         = 205028,
    SPELL_MAGE_RING_OF_FROST_DUMMY               = 91264,
    SPELL_MAGE_RING_OF_FROST_FREEZE              = 82691,
    SPELL_MAGE_RING_OF_FROST_SUMMON              = 113724,
    SPELL_MAGE_RUNE_OF_POWER_AURA                = 116014,
    SPELL_MAGE_SERPENT_FORM                      = 32817,
    SPELL_MAGE_SHEEP_FORM                        = 32820,
    SPELL_MAGE_SHIMMER                           = 212653,
    SPELL_MAGE_SLOW                              = 31589,
    SPELL_MAGE_SQUIRREL_FORM                     = 32813,
    SPELL_MAGE_SUPERNOVA                         = 157980,
    SPELL_MAGE_UNSTABLE_MAGIC                    = 157976,
    SPELL_MAGE_UNSTABLE_MAGIC_DAMAGE_FIRE        = 157977,
    SPELL_MAGE_UNSTABLE_MAGIC_DAMAGE_FROST       = 157978,
    SPELL_MAGE_UNSTABLE_MAGIC_DAMAGE_ARCANE      = 157979,
    SPELL_MAGE_WORGEN_FORM                       = 32819,
    SPELL_PET_NETHERWINDS_FATIGUED               = 160455,
    SPELL_MAGE_ICE_LANCE_TRIGGER                 = 228598,
    SPELL_MAGE_THERMAL_VOID                      = 155149,
    SPELL_MAGE_ICY_VEINS                         = 12472,
    SPELL_MAGE_CHAIN_REACTION                    = 195419,
    SPELL_MAGE_FROSTBOLT                         = 116,
    SPELL_MAGE_FROSTBOLT_TRIGGER                 = 228597,
    SPELL_MAGE_FROZEN_ORB_DAMAGE                 = 84721,
    SPELL_MAGE_METEOR_DAMAGE                     = 153564,
    SPELL_MAGE_METEOR_TIMER                      = 177345,
    SPELL_MAGE_METEOR_VISUAL                     = 174556,
    SPELL_MAGE_METEOR_BURN                       = 155158,
    SPELL_MAGE_TOUCH_OF_THE_MAGI                 = 210725,
    SPELL_MAGE_TOUCH_OF_THE_MAGI_EXPLODE         = 210833,
    SPELL_MAGE_WATER_JET                         = 135029,
    SPELL_MAGE_WINTERS_CHILL                     = 228358,
    SPELL_MAGE_AEGWYNNS_ASCENDANCE               = 187680,
    SPELL_MAGE_AEGWYNNS_ASCENDANCE_DAMAGE        = 187677,
    SPELL_MAGE_AFTERSHOCKS                       = 194431,
    SPELL_MAGE_AFTERSHOCKS_DAMAGE                = 194432,
    SPELL_MAGE_ALUNETHS_AVARICE                  = 238090,
    SPELL_MAGE_ARCANE_ORB                        = 153626,
    SPELL_MAGE_ARCANE_ORB_DAMAGE                 = 153640,
    SPELL_MAGE_ARCANE_POWER                      = 12042,
    SPELL_MAGE_ARCANE_REBOUND                    = 188006,
    SPELL_MAGE_ARCANE_REBOUND_DAMAGE             = 210817,
    SPELL_MAGE_BLACK_ICE                         = 195615,
    SPELL_MAGE_BONE_CHILLING                     = 205027,
    SPELL_MAGE_CAUTERIZING_BLINK                 = 194318,
    SPELL_MAGE_CAUTERIZING_BLINK_HEAL            = 194316,
    SPELL_MAGE_CHILLED_TO_THE_BONE               = 198126,
    SPELL_MAGE_CHILLED_TO_THE_BONE_DAMAGE        = 198127,
    SPELL_MAGE_CINDERSTORM_DAMAGE                = 198928,
    SPELL_MAGE_CONFLAGRATION                     = 205023,
    SPELL_MAGE_CONFLAGRATION_FLARE_UP            = 205345,
    SPELL_MAGE_DEEP_SHATTER                      = 198123,
    SPELL_MAGE_FIRESTARTER_HONOR_TALENT          = 203283,
    SPELL_MAGE_FLARE_UP                          = 203282,
    SPELL_MAGE_GLACIAL_ERUPTION                  = 238128,
    SPELL_MAGE_GLACIAL_ERUPTION_DAMAGE           = 242851,
    SPELL_MAGE_GLACIAL_SPIKE                     = 199786,
    SPELL_MAGE_GLACIAL_SPIKE_DAMAGE              = 228600,
    SPELL_MAGE_GLACIAL_SPIKE_USABLE              = 199844,
    SPELL_MAGE_ICE_NINE                          = 214664,
    SPELL_MAGE_ICICLE_DAMAGE                     = 148022,
    SPELL_MAGE_ICICLE_PERIODIC                   = 148023,
    SPELL_MAGE_ICICLES_STORED                    = 205473,
    SPELL_MAGE_MANA_SHIELD                       = 235463,
    SPELL_MAGE_MARK_OF_ALUNETH_DAMAGE            = 211088,
    SPELL_MAGE_MARK_OF_ALUNETH_DETONATE          = 211076,
    SPELL_MAGE_NETHER_TEMPEST_DAMAGE             = 114954,
    SPELL_MAGE_OBSIDIAN_LANCE                    = 238056,
    SPELL_MAGE_PHOENIX_FLAMES_SPLASH             = 224637,
    SPELL_MAGE_PHOENIX_REBORN_DAMAGE             = 215775,
    SPELL_MAGE_SCORCHED_EARTH                    = 227481,
    SPELL_MAGE_SCORCHED_EARTH_BUFF               = 227482,
    SPELL_MAGE_SPLITTING_ICE                     = 56377,
    SPELL_MAGE_WORDS_OF_POWER                    = 205035
};

// Alter Time (spell_mage_alter_time_aura/spell_mage_alter_time_active) removed: confirmed via
// web search that Alter Time was removed in patch 7.0.3 - the Legion pre-patch itself - and only
// reintroduced in Shadowlands (9.0.1/9.0.2). It genuinely didn't exist during Legion 7.3.5 at
// all. All four referenced ids (110909, 127140, 342246, 342247) are confirmed completely absent
// from this build (no Spell record at all, local dump or live wago.tools query) - same pattern
// as DK's Death Siphon, also removed in 7.0.3. Neither class was ever bound in the DB.

// Absorb amount shared by the three spec barriers. Their tooltips all read
// "$m1 + $SP * coefficient * (1 + $@versadmg)": 7 for Prismatic Barrier and Blazing Barrier, 10 for Ice Barrier.
static int32 CalculateMageBarrierAmount(Unit const* caster, SpellInfo const* spellInfo, float coefficient)
{
    int32 amount = int32(coefficient * caster->SpellBaseHealingBonusDone(spellInfo->GetSchoolMask()));
    if (Player const* player = caster->ToPlayer())
        AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));

    return amount;
}

// spell_mage_arcane_blast (30451) removed: all it did was take a charge of Presence of Mind (205025) when Arcane
// Blast hit. Presence of Mind is a cast time spell mod with two charges, and the engine already spends one charge
// for every cast that used the mod (spell_proc row of 205025, PROC_ATTR_REQ_SPELLMOD at PROC_SPELL_PHASE_CAST), so
// each Arcane Blast took two and the buff was gone after one cast.

// 235450 - Prismatic Barrier
// This header previously mislabeled the real id as "Arcane Barrier" - confirmed via its own
// tooltip that 235450 is actually named "Prismatic Barrier" (the generic baseline Mage ward, no
// "Arcane Barrier" player spell exists in this build under any id - all name-search candidates
// are unrelated boss/NPC abilities). A duplicate, functionally-identical
// spell_mage_prismatic_barrier class existed further down this file, correctly labeled but never
// bound anywhere in the DB - removed as dead/redundant code now that the real binding
// (spell_script_names -> 235450 -> this class) is confirmed correct and accurately commented.
class spell_mage_arcane_barrier : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;
        if (Unit* caster = GetCaster())
            amount += CalculateMageBarrierAmount(caster, GetSpellInfo(), 7.0f);
    }

    // Mana Shield (235463): "...your mana is drained by $s1% of the damage it absorbs"
    void DrainMana(AuraEffect* /*aurEff*/, DamageInfo& /*dmgInfo*/, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        if (AuraEffect const* manaShield = target->GetAuraEffect(SPELL_MAGE_MANA_SHIELD, EFFECT_0))
            target->ModifyPower(POWER_MANA, -int32(CalculatePct(absorbAmount, manaShield->GetAmount())));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_arcane_barrier::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        AfterEffectAbsorb += AuraEffectAbsorbFn(spell_mage_arcane_barrier::DrainMana, EFFECT_0);
    }
};

// 44425 - Arcane Barrage
// Rank 3 mana-refund removed: confirmed Shadowlands 9.0.2 content, didn't exist in Legion 7.3.5.
// In 7.3.5 EFFECT_1 (the "$s2% damage to the additional targets" value) is a SPELL_EFFECT_DUMMY without implicit
// targets, so it never gets a launch target: the primary target is the explicit target of the cast.
class spell_mage_arcane_barrage : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RESONANCE, SPELL_MAGE_ARCANE_REBOUND, SPELL_MAGE_ARCANE_REBOUND_DAMAGE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void ConsumeArcaneCharges()
    {
        Unit* caster = GetCaster();

        // Consume all arcane charges
        caster->ModifyPower(POWER_ARCANE_CHARGES, -caster->GetMaxPower(POWER_ARCANE_CHARGES), false);
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/)
    {
        int32 damage = GetHitDamage();
        if (GetHitUnit() != GetExplTargetUnit())
            damage = CalculatePct(damage, GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));

        // Resonance: increased damage per target hit
        if (AuraEffect const* resonance = GetCaster()->GetAuraEffect(SPELL_MAGE_RESONANCE, EFFECT_0))
            AddPct(damage, resonance->GetAmount() * int32(GetUnitTargetCountForEffect(EFFECT_0)));

        SetHitDamage(damage);

        // Arcane Rebound: "When Arcane Barrage hits more than two targets, it explodes for $210817s1 additional
        // Arcane damage to all enemies within $210817A1 yds of the primary target."
        if (GetHitUnit() == GetExplTargetUnit() && GetUnitTargetCountForEffect(EFFECT_0) > 2 && GetCaster()->HasAura(SPELL_MAGE_ARCANE_REBOUND))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_ARCANE_REBOUND_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_barrage::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_mage_arcane_barrage::ConsumeArcaneCharges);
    }
};

// 235711 - Chrono Shift
class spell_mage_chrono_shift : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_MAGE_ARCANE_BARRAGE || spellInfo->Id == SPELL_MAGE_ARCANE_BARRAGE_TRIGGERED);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_chrono_shift::CheckProc);
    }
};

// 195302 - Arcane Charge
class spell_mage_arcane_charge_clear : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ARCANE_CHARGE });
    }

    void RemoveArcaneCharge(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_CHARGE);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_charge_clear::RemoveArcaneCharge, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1449 - Arcane Explosion
class spell_mage_arcane_explosion : public SpellScript
{
    // real Arcane Explosion (1449) only has 2 effects (EFFECT_0 SCHOOL_DAMAGE, EFFECT_1 ENERGIZE)
    // - Validate() was checking the wrong index for SCHOOL_DAMAGE, and Reverberate
    // (281482) is confirmed absent from this build's Spell.db2 under any
    // id or name - a Dragonflight Arcane Mage talent, not Legion content. Removed the whole
    // HandleReverberate proc-chance branch; the real baseline "3+ targets + Arcane Mage talent"
    // energize gate (CheckRequiredAuraForBaselineEnergize) is genuine and kept, rebound to EFFECT_1.
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ARCANE_MAGE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && spellInfo->GetEffect(EFFECT_0).IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    // "Generates 1 Arcane Charge if any targets are hit": the targets that count are those of the damage effect,
    // the energize effect itself always targets the caster.
    void CheckRequiredAuraForBaselineEnergize(SpellEffIndex effIndex)
    {
        if (!GetUnitTargetCountForEffect(EFFECT_0) || !GetCaster()->HasAura(SPELL_MAGE_ARCANE_MAGE))
            PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_explosion::CheckRequiredAuraForBaselineEnergize, EFFECT_1, SPELL_EFFECT_ENERGIZE);
    }
};

// 5143 - Arcane Missiles
// Each missile volley fired during the channel (the periodic trigger effect) grants the caster
// Arcane Power's damage-per-missile buff and consumes one stack of the Arcane Missiles Charges
// aura, swapping the stack-count visual down to match.
class spell_mage_arcane_missiles : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            SPELL_MAGE_ARCANE_MISSILES_POWER, SPELL_MAGE_ARCANE_MISSILES_CHARGES,
            SPELL_MAGE_ARCANE_MISSILES_VISUAL_ONE, SPELL_MAGE_ARCANE_MISSILES_VISUAL_TWO,
            SPELL_MAGE_ARCANE_MISSILES_VISUAL_THREE
        });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_MAGE_ARCANE_MISSILES_POWER, true);

        if (Aura* charges = caster->GetAura(SPELL_MAGE_ARCANE_MISSILES_CHARGES))
        {
            switch (charges->GetStackAmount())
            {
                case 1:
                    caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_MISSILES_VISUAL_ONE);
                    break;
                case 2:
                    caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_MISSILES_VISUAL_TWO);
                    caster->CastSpell(caster, SPELL_MAGE_ARCANE_MISSILES_VISUAL_ONE, true);
                    break;
                case 3:
                    caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_MISSILES_VISUAL_THREE);
                    caster->CastSpell(caster, SPELL_MAGE_ARCANE_MISSILES_VISUAL_TWO, true);
                    break;
            }
            charges->ModStackAmount(-1);
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_arcane_missiles::OnApply, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 7268 - Arcane Missiles (damage)
class spell_mage_arcane_missiles_damage : public SpellScript
{
    void FilterSelf(WorldObject*& target) const
    {
        if (target == GetCaster())
            target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mage_arcane_missiles_damage::FilterSelf, EFFECT_0, TARGET_UNIT_CHANNEL_TARGET);
    }
};

// 79684 - Arcane Missiles (proc)
// "Each damaging spell cast has a $79684s1% chance to activate Arcane Missiles. Chance doubled for Arcane Blast."
// (tooltip of 5143). The aura itself carries a proc chance of 100, the real chance is the amount of its effect, so
// it is rolled here. Arcane Missiles' own cast and damage are left out, they would feed themselves.
// Words of Power (205035): "Grants $s1% increased chance to trigger Arcane Missiles per $s2% of your mana you have
// unspent."
class spell_mage_arcane_missiles_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ARCANE_BLAST, SPELL_MAGE_ARCANE_ORB })
            && ValidateSpellEffect({ { SPELL_MAGE_WORDS_OF_POWER, EFFECT_1 } });
    }

    static bool IsDamagingSpell(SpellInfo const* spellInfo)
    {
        return spellInfo->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || spellInfo->HasAura(SPELL_AURA_PERIODIC_DAMAGE)
            || spellInfo->Id == SPELL_MAGE_ARCANE_ORB;
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || spellInfo->Id == SPELL_MAGE_ARCANE_MISSILES || spellInfo->Id == SPELL_MAGE_ARCANE_MISSILES_DAMAGE)
            return false;

        if (!IsDamagingSpell(spellInfo))
            return false;

        Unit const* mage = GetTarget();
        int32 chance = aurEff->GetAmount();

        AuraEffect const* wordsOfPowerChance = mage->GetAuraEffect(SPELL_MAGE_WORDS_OF_POWER, EFFECT_0);
        AuraEffect const* wordsOfPowerStep = mage->GetAuraEffect(SPELL_MAGE_WORDS_OF_POWER, EFFECT_1);
        if (wordsOfPowerChance && wordsOfPowerStep && wordsOfPowerStep->GetAmount() > 0)
            chance += wordsOfPowerChance->GetAmount() * (int32(mage->GetPowerPct(POWER_MANA)) / wordsOfPowerStep->GetAmount());

        if (spellInfo->Id == SPELL_MAGE_ARCANE_BLAST)
            chance *= 2;

        return roll_chance_i(chance);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_arcane_missiles_proc::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 79683 - Arcane Missiles Charges
// The stacking resource pool (max 3) that Arcane Missiles' channel consumes one-by-one; each
// stack gained here swaps the cosmetic charge-count visual up to match.
class spell_mage_arcane_missiles_charges : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            SPELL_MAGE_ARCANE_MISSILES_VISUAL_ONE, SPELL_MAGE_ARCANE_MISSILES_VISUAL_TWO,
            SPELL_MAGE_ARCANE_MISSILES_VISUAL_THREE
        });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (Aura* charges = caster->GetAura(SPELL_MAGE_ARCANE_MISSILES_CHARGES))
        {
            switch (charges->GetStackAmount())
            {
                case 1:
                    caster->CastSpell(caster, SPELL_MAGE_ARCANE_MISSILES_VISUAL_ONE, true);
                    break;
                case 2:
                    caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_MISSILES_VISUAL_ONE);
                    caster->CastSpell(caster, SPELL_MAGE_ARCANE_MISSILES_VISUAL_TWO, true);
                    break;
                case 3:
                    caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_MISSILES_VISUAL_TWO);
                    caster->CastSpell(caster, SPELL_MAGE_ARCANE_MISSILES_VISUAL_THREE, true);
                    break;
            }
        }
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (!caster->HasAura(SPELL_MAGE_ARCANE_MISSILES_CHARGES))
        {
            caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_MISSILES_VISUAL_ONE);
            caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_MISSILES_VISUAL_TWO);
            caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_MISSILES_VISUAL_THREE);
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_arcane_missiles_charges::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_arcane_missiles_charges::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 153626 - Arcane Orb
// AreaTrigger Create Properties - 1612
// "Launches an Arcane Orb forward from your position, traveling up to 40 yards, dealing $153640s1 Arcane damage to
// enemies it passes through. Grants 1 Arcane Charge when cast and every time it deals damage." The charge is the
// second effect of 153640. The 7.3.5 path is a straight line of 40 yards; it is plotted here so that it ends at
// the first obstacle, at the speed of the create properties.
struct at_mage_arcane_orb : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    static constexpr float TRAVEL_DISTANCE = 40.0f;

    void OnInitialize() override
    {
        Position destination = at->GetPosition();
        at->MovePositionToFirstCollision(destination, TRAVEL_DISTANCE, 0.0f);
        if (at->GetExactDist(&destination) < 1.0f)
            return;

        std::vector<G3D::Vector3> path;
        path.emplace_back(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
        path.emplace_back(destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ());
        at->InitSplines(path);
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_MAGE_ARCANE_ORB_DAMAGE, true);
    }
};

// 12051 - Evocation
// Aegwynn's Ascendance (187680): "When Evocation completes, it explodes for Arcane damage equal to $s1% of the
// mana it restored."
class spell_mage_evocation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_AEGWYNNS_ASCENDANCE, SPELL_MAGE_AEGWYNNS_ASCENDANCE_DAMAGE });
    }

    void RememberMana(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _manaAtStart = GetTarget()->GetPower(POWER_MANA);
    }

    void Explode(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        AuraEffect const* aegwynnsAscendance = target->GetAuraEffect(SPELL_MAGE_AEGWYNNS_ASCENDANCE, EFFECT_0);
        int32 restored = target->GetPower(POWER_MANA) - _manaAtStart;
        if (!aegwynnsAscendance || restored <= 0)
            return;

        target->CastSpell(target, SPELL_MAGE_AEGWYNNS_ASCENDANCE_DAMAGE,
            CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, CalculatePct(restored, aegwynnsAscendance->GetAmount())));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_evocation::RememberMana, EFFECT_0, SPELL_AURA_OBS_MOD_POWER, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_evocation::Explode, EFFECT_0, SPELL_AURA_OBS_MOD_POWER, AURA_EFFECT_HANDLE_REAL);
    }

    int32 _manaAtStart = 0;
};

// 224968 - Mark of Aluneth
// "...inflicting ${$211088s1*6} Arcane damage over $d to all enemies within $211088A1 yds, and then detonating for
// Arcane damage equal to $s1% of your maximum mana." The aura only carries a periodic dummy: the pulses (211088)
// and the detonation (211076) have to be cast from it.
class spell_mage_mark_of_aluneth : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_MARK_OF_ALUNETH_DAMAGE, SPELL_MAGE_MARK_OF_ALUNETH_DETONATE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget()->GetPosition(), SPELL_MAGE_MARK_OF_ALUNETH_DAMAGE, aurEff);
    }

    void Detonate(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(GetTarget()->GetPosition(), SPELL_MAGE_MARK_OF_ALUNETH_DETONATE,
            CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, caster->CountPctFromMaxPower(POWER_MANA, aurEff->GetAmount())));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_mark_of_aluneth::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_mark_of_aluneth::Detonate, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 211076 - Mark of Aluneth (detonation)
// Aluneth's Avarice (238090): "Mark of Aluneth restores $211076s2% maximum mana when it detonates." Without the
// trait the detonation restores nothing.
class spell_mage_mark_of_aluneth_detonate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ALUNETHS_AVARICE });
    }

    void HandleEnergize(SpellEffIndex effIndex)
    {
        if (!GetCaster()->HasAura(SPELL_MAGE_ALUNETHS_AVARICE))
            PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_mark_of_aluneth_detonate::HandleEnergize, EFFECT_1, SPELL_EFFECT_ENERGIZE_PCT);
    }
};

// 114923 - Nether Tempest
// "...deals $114923o1 Arcane damage over $114923d to the target and ${$114954m1*12/$t1} to all enemies within 10
// yards. Damage increased by $36032s1% per Arcane Charge." The periodic effect triggers nothing, so the area spell
// (114954) is cast from each tick. The Arcane Charge aura (36032) has no spell mod for either spell: the charges
// the mage holds when Nether Tempest is applied or refreshed count for all of its ticks.
class spell_mage_nether_tempest : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_NETHER_TEMPEST_DAMAGE }) && ValidateSpellEffect({ { SPELL_MAGE_ARCANE_CHARGE, EFFECT_0 } });
    }

    void SnapshotArcaneCharges(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _damageBonus = 0;
        if (Unit const* caster = GetCaster())
            _damageBonus = caster->GetPower(POWER_ARCANE_CHARGES)
                * sSpellMgr->AssertSpellInfo(SPELL_MAGE_ARCANE_CHARGE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(caster);
    }

    void CalcDamage(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        AddPct(pctMod, _damageBonus);
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_MAGE_NETHER_TEMPEST_DAMAGE, CastSpellExtraArgs(aurEff).SetCustomArg(_damageBonus));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_nether_tempest::SnapshotArcaneCharges, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE,
            AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_mage_nether_tempest::CalcDamage, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_nether_tempest::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }

    int32 _damageBonus = 0;
};

// 114954 - Nether Tempest (area damage)
// The target of Nether Tempest itself takes the periodic damage, the area spell is for the enemies around it.
class spell_mage_nether_tempest_damage : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetUnit());
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (int32 const* damageBonus = std::any_cast<int32>(&GetSpell()->m_customArg))
            AddPct(pctMod, *damageBonus);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_nether_tempest_damage::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_mage_nether_tempest_damage::CalculateDamage);
    }
};

// 210805 - Time Anomaly (honor talent)
// "Every $t1 sec you have a $h% random chance to gain $m2 Arcane Charges and Arcane Power for $m1 sec regardless
// of its current cooldown."
class spell_mage_time_anomaly : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ARCANE_POWER }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (!roll_chance_i(int32(GetSpellInfo()->ProcChance)))
            return;

        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_MAGE_ARCANE_POWER, CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_DURATION, aurEff->GetAmount() * IN_MILLISECONDS));
        target->ModifyPower(POWER_ARCANE_CHARGES, GetEffectInfo(EFFECT_1).CalcValue(target));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_time_anomaly::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 236788 - Dampened Magic (honor talent)
// "Magical damage over time effects deal $s2% less damage to you." EFFECT_0 is an absorb aura without a real
// amount: it takes $s2% of every periodic magic hit and never runs out.
class spell_mage_dampened_magic : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = 0;
        if (dmgInfo.GetDamageType() == DOT)
            absorbAmount = CalculatePct(dmgInfo.GetDamage(), GetEffectInfo(EFFECT_1).CalcValue());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_dampened_magic::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_mage_dampened_magic::Absorb, EFFECT_0);
    }
};

// 235313 - Blazing Barrier
class spell_mage_blazing_barrier : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_BLAZING_BARRIER_TRIGGER });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        if (Unit* caster = GetCaster())
            amount = CalculateMageBarrierAmount(caster, GetSpellInfo(), 7.0f);
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo)
            return;

        Unit* caster = damageInfo->GetVictim();
        Unit* target = damageInfo->GetAttacker();

        if (caster && target)
            caster->CastSpell(target, SPELL_MAGE_BLAZING_BARRIER_TRIGGER, true);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_blazing_barrier::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectProc += AuraEffectProcFn(spell_mage_blazing_barrier::HandleProc, EFFECT_1, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 235365 - Blazing Soul (Fire artifact trait)
// Melee/spell hits landed within range refund a portion of the damage dealt as bonus absorb onto
// Blazing Barrier's shield, capped at the same maximum the shield itself uses.
class spell_mage_blazing_soul : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_BLAZING_BARRIER, SPELL_MAGE_BLAZING_SOUL });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        Unit* caster = GetCaster();
        Unit* victim = eventInfo.GetActionTarget();
        if (!caster || !victim || !eventInfo.GetDamageInfo())
            return;

        int32 dist = aurEff->GetBase()->GetEffect(EFFECT_1) ? aurEff->GetBase()->GetEffect(EFFECT_1)->GetAmount() : 0;
        if (caster->GetDistance(victim) > dist)
            return;

        if (AuraEffect* barrier = caster->GetAuraEffect(SPELL_MAGE_BLAZING_BARRIER, EFFECT_0))
        {
            int32 bonus = int32(eventInfo.GetDamageInfo()->GetDamage()) * aurEff->GetAmount() / 100;
            int32 maxAmount = barrier->GetBaseAmount() + CalculateMageBarrierAmount(caster, barrier->GetSpellInfo(), 7.0f);
            barrier->ChangeAmount(std::min(barrier->GetAmount() + bonus, maxAmount));
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_blazing_soul::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 190356 - Blizzard
// 4658 - AreaTrigger Create Properties
struct areatrigger_mage_blizzard : AreaTriggerAI
{
    areatrigger_mage_blizzard(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _tickTimer(TICK_PERIOD) { }

    static constexpr Milliseconds TICK_PERIOD = Milliseconds(1000);

    void OnUpdate(uint32 diff) override
    {
        _tickTimer -= Milliseconds(diff);

        while (_tickTimer <= 0s)
        {
            if (Unit* caster = at->GetCaster())
                caster->CastSpell(at->GetPosition(), SPELL_MAGE_BLIZZARD_DAMAGE);

            _tickTimer += TICK_PERIOD;
        }
    }

private:
    Milliseconds _tickTimer;
};

// 190357 - Blizzard (Damage)
// The slow named by the Blizzard tooltip is Chilled (205708), not the old 12486.
class spell_mage_blizzard_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CHILLED, SPELL_MAGE_FROZEN_ORB }) && ValidateSpellEffect({ { SPELL_MAGE_BLIZZARD_RANK_2, EFFECT_0 } });
    }

    void HandleSlow(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), SPELL_MAGE_CHILLED, TRIGGERED_IGNORE_CAST_IN_PROGRESS);

        // Blizzard (Rank 2): each time Blizzard deals damage, the cooldown of Frozen Orb is reduced by ${$s1/100} sec
        if (AuraEffect const* rank2 = caster->GetAuraEffect(SPELL_MAGE_BLIZZARD_RANK_2, EFFECT_0))
            caster->GetSpellHistory()->ModifyCooldown(SPELL_MAGE_FROZEN_ORB, -Milliseconds(rank2->GetAmount() * 10));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_blizzard_damage::HandleSlow, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 198063 - Burning Determination
class spell_mage_burning_determination : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (SpellInfo const* spellInfo = eventInfo.GetSpellInfo())
            if (spellInfo->GetAllEffectsMechanicMask() & ((1 << MECHANIC_INTERRUPT) | (1 << MECHANIC_SILENCE)))
                return true;

        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_burning_determination::CheckProc);
    }
};

// 190447 - Brain Freeze
// "Frostbolt has a $m1% chance to empower your next Flurry to be instant cast and deal $190446s2% increased
// damage": the buff (190446) is a pair of spell mods on Flurry, so the instant cast, the damage bonus and its
// consumption are data driven. Ice Lance has nothing to do with it in 7.3.5. The Winter's Chill half (rank 2,
// 231584) is in spell_mage_flurry. Procs from the Frostbolt damage spell, matched by id (see spell_proc).
class spell_mage_brain_freeze : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_BRAIN_FREEZE_AURA });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_MAGE_FROSTBOLT_TRIGGER && roll_chance_i(aurEff->GetAmount());
    }

    void Trigger(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_MAGE_BRAIN_FREEZE_AURA, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_brain_freeze::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectProc += AuraEffectProcFn(spell_mage_brain_freeze::Trigger, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 86949 - Cauterize
class spell_mage_cauterize : public SpellScript
{
    void SuppressSpeedBuff(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_mage_cauterize::SuppressSpeedBuff, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

class spell_mage_cauterize_AuraScript : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } }) && ValidateSpellInfo
        ({
            SPELL_MAGE_CAUTERIZE_DOT,
            SPELL_MAGE_CAUTERIZED,
            spellInfo->GetEffect(EFFECT_2).TriggerSpell
        });
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& /*absorbAmount*/)
    {
        AuraEffect const* effect1 = GetEffect(EFFECT_1);
        if (!effect1 ||
            !GetTargetApplication()->HasEffect(EFFECT_1) ||
            dmgInfo.GetDamage() < GetTarget()->GetHealth() ||
            dmgInfo.GetDamage() > GetTarget()->GetMaxHealth() * 2 ||
            GetTarget()->HasAura(SPELL_MAGE_CAUTERIZED))
        {
            PreventDefaultAction();
            return;
        }

        GetTarget()->SetHealth(GetTarget()->CountPctFromMaxHealth(effect1->GetAmount()));
        GetTarget()->CastSpell(GetTarget(), GetEffectInfo(EFFECT_2).TriggerSpell, TRIGGERED_FULL_MASK);
        GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_CAUTERIZE_DOT, TRIGGERED_FULL_MASK);
        GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_CAUTERIZED, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_mage_cauterize_AuraScript::HandleAbsorb, EFFECT_0);
    }
};

// 195419 - Chain Reaction
// Legion's Chain Reaction is a self-stacking passive: Frostbolt casts build stacks of this
// aura, whose own (DB2-defined) effects apply the Ice Lance damage bonus per stack. The script's
// only job is restricting which spells are allowed to add a stack.
// NOTE: ArgusCore previously used spell 278310 for "Chain Reaction", cast explicitly from
// spell_mage_ice_lance on a frozen-target hit gated behind a separate "dummy" marker aura
// (278309) - that ID and structure match modern retail's redesigned version of this talent, not
// Legion 7.3.5's. Corrected to the Legion-era spell id (195419, confirmed against an
// independent Legion 7.3.5 reference) and the self-sufficient aura structure it actually uses
// there; the explicit
// cast-from-Ice-Lance code and the now-unused dummy marker were removed accordingly.
class spell_mage_chain_reaction : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() &&
            (eventInfo.GetSpellInfo()->Id == SPELL_MAGE_FROSTBOLT || eventInfo.GetSpellInfo()->Id == SPELL_MAGE_FROSTBOLT_TRIGGER);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_chain_reaction::CheckProc);
    }
};

// 195345 - Frozen Veins (Frost artifact trait): Frostbolt casts reduce Icy Veins' cooldown.
// Confirmed via two independent reference sources. `SpellHistory::ModifyCooldown` needs a
// `Milliseconds` argument (documented gotcha in this project's own CLAUDE.md) - the
// reference's raw `aurEff->GetAmount()` int would fail to compile without the wrap.
class spell_mage_frozen_veins : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ICY_VEINS });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() &&
            (eventInfo.GetSpellInfo()->Id == SPELL_MAGE_FROSTBOLT || eventInfo.GetSpellInfo()->Id == SPELL_MAGE_FROSTBOLT_TRIGGER);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        // the effect has no trigger spell, the default handler would only log about it
        PreventDefaultAction();

        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (caster->GetSpellHistory()->HasCooldown(SPELL_MAGE_ICY_VEINS))
            caster->GetSpellHistory()->ModifyCooldown(SPELL_MAGE_ICY_VEINS, Milliseconds(aurEff->GetAmount()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_frozen_veins::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_frozen_veins::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 235219 - Cold Snap
class spell_mage_cold_snap : public SpellScript
{
    static uint32 constexpr SpellsToReset[] =
    {
        SPELL_MAGE_CONE_OF_COLD,
        SPELL_MAGE_ICE_BARRIER,
        SPELL_MAGE_ICE_BLOCK,
    };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(SpellsToReset) && ValidateSpellInfo({ SPELL_MAGE_FROST_NOVA });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        for (uint32 spellId : SpellsToReset)
            GetCaster()->GetSpellHistory()->ResetCooldown(spellId, true);

        GetCaster()->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FROST_NOVA, GetCastDifficulty())->ChargeCategoryId);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_mage_cold_snap::HandleDummy, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class CometStormEvent : public BasicEvent
{
public:
    CometStormEvent(Unit* caster, ObjectGuid originalCastId, Position const& dest) : _caster(caster), _originalCastId(originalCastId), _dest(dest), _count(0) { }

    bool Execute(uint64 time, uint32 /*diff*/) override
    {
        Position destPosition = {_dest.GetPositionX() + frand(-3.0f, 3.0f), _dest.GetPositionY() + frand(-3.0f, 3.0f), _dest.GetPositionZ()};
        _caster->CastSpell(destPosition, SPELL_MAGE_COMET_STORM_VISUAL,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetOriginalCastId(_originalCastId));
        ++_count;

        if (_count >= 7)
            return true;

        _caster->m_Events.AddEvent(this, Milliseconds(time) + randtime(100ms, 275ms));
        return false;
    }

private:
    Unit* _caster;
    ObjectGuid _originalCastId;
    Position _dest;
    uint8 _count;
};

// 190319 - Combustion
// "...granting you Mastery equal to $s3% your Critical Strike stat": EFFECT_1 is the mastery rating aura and
// EFFECT_2 carries the percentage (50), so the bonus is half of the critical strike rating, not all of it.
class spell_mage_combustion : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;

        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!caster)
            return;

        int32 critRating = int32(caster->GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + AsUnderlyingType(CR_CRIT_SPELL)));
        amount += CalculatePct(critRating, GetEffectInfo(EFFECT_2).CalcValue(caster));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_combustion::CalcAmount, EFFECT_1, SPELL_AURA_MOD_RATING);
    }
};

// 153595 - Comet Storm (launch)
class spell_mage_comet_storm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_COMET_STORM_VISUAL });
    }

    void EffectHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->m_Events.AddEventAtOffset(new CometStormEvent(GetCaster(), GetSpell()->m_castId, *GetHitDest()), randtime(100ms, 275ms));
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_mage_comet_storm::EffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 228601 - Comet Storm (damage)
class spell_mage_comet_storm_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_COMET_STORM_DAMAGE });
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(*GetHitDest(), SPELL_MAGE_COMET_STORM_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetOriginalCastId(GetSpell()->m_originalCastId));
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_mage_comet_storm_damage::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 120 - Cone of Cold
class spell_mage_cone_of_cold : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CONE_OF_COLD_SLOW });
    }

    void HandleSlow(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_CONE_OF_COLD_SLOW, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_cone_of_cold::HandleSlow, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 190336 - Conjure Refreshment
class spell_mage_conjure_refreshment : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_MAGE_CONJURE_REFRESHMENT,
            SPELL_MAGE_CONJURE_REFRESHMENT_TABLE
        });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Player* caster = GetCaster()->ToPlayer())
        {
            Group* group = caster->GetGroup();
            if (group)
                caster->CastSpell(caster, SPELL_MAGE_CONJURE_REFRESHMENT_TABLE, true);
            else
                caster->CastSpell(caster, SPELL_MAGE_CONJURE_REFRESHMENT, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_conjure_refreshment::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 195676 - Displacement
// A one-button toggle: if a Displacement Beacon is already on the ground, teleport to it and
// remove it (short-circuiting the cast) instead of the normal cast flow placing a new one - the
// beacon's own placement is handled entirely by this spell's own DB2 effect data, no script
// needed for that half.
class spell_mage_displacement : public SpellScript
{
    void HandleBeforeCast() const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (AreaTrigger* beacon = caster->GetAreaTrigger(SPELL_MAGE_DISPLACEMENT_BEACON))
        {
            caster->NearTeleportTo(beacon->GetPosition());
            caster->RemoveAura(SPELL_MAGE_DISPLACEMENT_BEACON);

            // "...and resets the cooldown on Blink"
            caster->GetSpellHistory()->ResetCooldown(SPELL_MAGE_BLINK, true);
        }
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_mage_displacement::HandleBeforeCast);
    }
};

// Grants one charge of Fingers of Frost (44544); the second aura only drives the UI for the second charge.
static void GrantFingersOfFrost(Unit* mage)
{
    if (mage->HasAura(SPELL_MAGE_FINGERS_OF_FROST))
        mage->CastSpell(mage, SPELL_MAGE_FINGERS_OF_FROST_VISUAL_UI, true);

    mage->CastSpell(mage, SPELL_MAGE_FINGERS_OF_FROST, true);
}

// 112965 - Fingers of Frost
// "Frostbolt and Frozen Orb damage have a $s1% chance to grant a charge of Fingers of Frost." Both sources are
// matched by the id of their damage spell (228597 / 84721): the family flags this script used to test are not
// the 7.3.5 ones, so it never procced. EFFECT_1 has no chance of its own in this build (base points 0), the
// tooltip uses $s1 for both. Frozen Touch raises $s1 through its own spell mod.
// Water Jet (135029): the owner's Frostbolts that hit a target being blasted by the Water Elemental always grant
// a charge.
class spell_mage_fingers_of_frost : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FINGERS_OF_FROST, SPELL_MAGE_FINGERS_OF_FROST_VISUAL_UI, SPELL_MAGE_WATER_JET });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        switch (spellInfo->Id)
        {
            case SPELL_MAGE_FROSTBOLT_TRIGGER:
                if (Unit const* victim = eventInfo.GetActionTarget())
                    if (Guardian const* pet = GetTarget()->GetGuardianPet())
                        if (victim->HasAura(SPELL_MAGE_WATER_JET, pet->GetGUID()))
                            return true;
                [[fallthrough]];
            case SPELL_MAGE_FROZEN_ORB_DAMAGE:
                return roll_chance_i(aurEff->GetAmount());
            default:
                return false;
        }
    }

    void Trigger(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        GrantFingersOfFrost(GetTarget());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_fingers_of_frost::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectProc += AuraEffectProcFn(spell_mage_fingers_of_frost::Trigger, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 133 - Fireball
// 11366 - Pyroblast
class spell_mage_firestarter : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FIRESTARTER });
    }

    void CalcCritChance(Unit const* victim, float& critChance)
    {
        if (AuraEffect const* aurEff = GetCaster()->GetAuraEffect(SPELL_MAGE_FIRESTARTER, EFFECT_0))
            if (victim->GetHealthPct() >= aurEff->GetAmount())
                critChance = 100.0f;
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_firestarter::CalcCritChance);
    }
};

// spell_mage_firestarter_dots removed: Firestarter (205026) reads "Your Fireball and Pyroblast spells always deal
// a critical strike when the target is above $s1% health". The class came from a later expansion where Pyroblast
// has a periodic effect (321712, absent from 7.3.5) and had been rebound to Ignite (12654), which the talent does
// not cover.

// 108853 - Fire Blast
// "Always deals a critical strike" is Fire Blast (Rank 2, 231568), not the base spell: without the rank Fire
// Blast crits normally.
class spell_mage_fire_blast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FIRE_BLAST_RANK_2, SPELL_MAGE_FLARE_UP, SPELL_MAGE_IGNITE });
    }

    void CalcCritChance(Unit const* /*victim*/, float& critChance)
    {
        if (GetCaster()->HasAura(SPELL_MAGE_FIRE_BLAST_RANK_2))
            critChance = 100.0f;
    }

    // Flare Up (honor talent, 203282): "Using Fire Blast on a target not afflicted by your Ignite will refund a
    // charge." Checked at launch, before this Fire Blast applies its own Ignite.
    void HandleFlareUp(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_MAGE_FLARE_UP) && !GetHitUnit()->HasAura(SPELL_MAGE_IGNITE, caster->GetGUID()))
            caster->GetSpellHistory()->RestoreCharge(GetSpellInfo()->ChargeCategoryId);
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_fire_blast::CalcCritChance);
        OnEffectLaunchTarget += SpellEffectFn(spell_mage_fire_blast::HandleFlareUp, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 133 - Fireball
// Firestarter (honor talent, 203283): "Your Fireball reduces the cooldown of your Combustion by $m1 sec."
class spell_mage_fireball : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FIRESTARTER_HONOR_TALENT, SPELL_MAGE_COMBUSTION });
    }

    void HandleFirestarter() const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* firestarter = caster->GetAuraEffect(SPELL_MAGE_FIRESTARTER_HONOR_TALENT, EFFECT_0))
            caster->GetSpellHistory()->ModifyCooldown(SPELL_MAGE_COMBUSTION, -Seconds(firestarter->GetAmount()));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_fireball::HandleFirestarter);
    }
};

// 205023 - Conflagration
class spell_mage_conflagration : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_MAGE_FIREBALL;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_conflagration::CheckProc);
    }
};

// 157642 - Enhanced Pyrotechnics
// Fireball crits remove the Enhanced Pyrotechnics buff instead of consuming a normal proc chance
// roll, preventing the buff from being wasted on a hit that didn't need its crit-chance bonus.
class spell_mage_enhanced_pyrotechnics : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_ENHANCED_PYROTECHNICS_AURA });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Unit* caster = GetCaster();
        if (!caster || !eventInfo.GetSpellInfo() || eventInfo.GetSpellInfo()->Id != SPELL_MAGE_FIREBALL)
            return false;

        if (eventInfo.GetHitMask() & PROC_HIT_CRITICAL)
        {
            if (caster->HasAura(SPELL_MAGE_ENHANCED_PYROTECHNICS_AURA))
                caster->RemoveAurasDueToSpell(SPELL_MAGE_ENHANCED_PYROTECHNICS_AURA);
            return false;
        }

        return true;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_enhanced_pyrotechnics::CheckProc);
    }
};

// 205029 - Flame On
class spell_mage_flame_on : public AuraScript
{
   bool Validate(SpellInfo const* spellInfo) override
   {
       return ValidateSpellInfo({ SPELL_MAGE_FIRE_BLAST })
           && sSpellCategoryStore.HasRecord(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId)
           && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
   }

   void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
   {
       canBeRecalculated = false;
       amount = -GetPctOf(GetEffectInfo(EFFECT_2).CalcValue() * IN_MILLISECONDS, sSpellCategoryStore.AssertEntry(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId)->ChargeRecoveryTime);
   }

   void Register() override
   {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_flame_on::CalculateAmount, EFFECT_1, SPELL_AURA_CHARGE_RECOVERY_MULTIPLIER);
   }
};

// 205037 - Flame Patch (attached to 2120 - Flamestrike)
class spell_mage_flame_patch : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FLAME_PATCH_TALENT, SPELL_MAGE_FLAME_PATCH_AREATRIGGER });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MAGE_FLAME_PATCH_TALENT);
    }

    void HandleFlamePatch() const
    {
        GetCaster()->CastSpell(GetExplTargetDest()->GetPosition(), SPELL_MAGE_FLAME_PATCH_AREATRIGGER, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_flame_patch::HandleFlamePatch);
    }
};

// 205470 - Flame Patch
// Id - 6122
struct at_mage_flame_patch : public AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        _scheduler.Schedule(1s, [this](TaskContext task)
        {
            if (Unit* caster = at->GetCaster())
                caster->CastSpell(at->GetPosition(), SPELL_MAGE_FLAME_PATCH_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
            task.Repeat(1s);
        });
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 44614 - Flurry
// "While Brain Freeze is active, Flurry applies Winter's Chill" - and only with Brain Freeze (Rank 2, 231584).
// Brain Freeze is a charge of spell mods consumed by this very cast, so its presence is sampled before the cast
// and carried to the later volleys.
class spell_mage_flurry : public SpellScript
{
    class FlurryEvent : public BasicEvent
    {
    public:
        FlurryEvent(Unit* caster, ObjectGuid const& target, ObjectGuid const& originalCastId, int32 count, bool wintersChill)
            : _caster(caster), _target(target), _originalCastId(originalCastId), _count(count), _wintersChill(wintersChill) { }

        bool Execute(uint64 time, uint32 /*diff*/) override
        {
            Unit* target = ObjectAccessor::GetUnit(*_caster, _target);

            if (!target || _count <= 0)
                return true;

            _caster->CastSpell(target, SPELL_MAGE_FLURRY_DAMAGE, CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetOriginalCastId(_originalCastId));
            if (_wintersChill)
                _caster->CastSpell(target, SPELL_MAGE_WINTERS_CHILL, true);

            if (!--_count)
                return true;

            _caster->m_Events.AddEvent(this, Milliseconds(time) + randtime(300ms, 400ms));
            return false;
        }

    private:
        Unit* _caster;
        ObjectGuid _target;
        ObjectGuid _originalCastId;
        int32 _count;
        bool _wintersChill;
    };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FLURRY_DAMAGE, SPELL_MAGE_WINTERS_CHILL, SPELL_MAGE_BRAIN_FREEZE_AURA, SPELL_MAGE_BRAIN_FREEZE_RANK_2 });
    }

    void CheckBrainFreeze()
    {
        Unit* caster = GetCaster();
        _wintersChill = caster->HasAura(SPELL_MAGE_BRAIN_FREEZE_AURA) && caster->HasAura(SPELL_MAGE_BRAIN_FREEZE_RANK_2);
    }

    void EffectHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (_wintersChill)
            caster->CastSpell(target, SPELL_MAGE_WINTERS_CHILL, true);

        if (GetEffectValue() > 1)
            caster->m_Events.AddEventAtOffset(new FlurryEvent(caster, target->GetGUID(), GetSpell()->m_castId, GetEffectValue() - 1, _wintersChill),
                randtime(300ms, 400ms));
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_mage_flurry::CheckBrainFreeze);
        OnEffectHitTarget += SpellEffectFn(spell_mage_flurry::EffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    bool _wintersChill = false;
};

// spell_mage_flurry_damage (228354) removed: it applied Winter's Chill on every Flurry hit, with or without Brain
// Freeze. The debuff is now applied by spell_mage_flurry above.

// 116 - Frostbolt
class spell_mage_frostbolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CHILLED });
    }

    void HandleChilled()
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_MAGE_CHILLED, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_mage_frostbolt::HandleChilled);
    }
};

// 84714 - Frozen Orb
// AreaTrigger Create Properties - 8661
// The orb itself: travels up to $s1 yards forward and pulses its damage spell (84721) twice a second ("up to
// ${20*$84721s2} damage" over its 10 sec). "Grants 1 charge of Fingers of Frost when it first damages an enemy",
// after which it slows down. The travel times (40 yards in 4 sec, 8 sec once it has found a target) are those
// both reference cores use.
struct at_mage_frozen_orb : AreaTriggerAI
{
    at_mage_frozen_orb(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _tickTimer(TICK_PERIOD), _firstDamageDone(false) { }

    static constexpr Milliseconds TICK_PERIOD = Milliseconds(500);

    void OnInitialize() override
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(at->GetSpellId(), DIFFICULTY_NONE);
        Unit* caster = at->GetCaster();
        if (!spellInfo || !caster)
            return;

        float distance = float(spellInfo->GetEffect(EFFECT_0).CalcValue(caster));
        if (distance <= 0.0f)
            return;

        Position destination = at->GetPosition();
        at->MovePositionToFirstCollision(destination, distance, 0.0f);
        _destination = destination;
        MoveToDestination(distance / 4.0f);
    }

    void OnUpdate(uint32 diff) override
    {
        _tickTimer -= Milliseconds(diff);

        while (_tickTimer <= 0s)
        {
            _tickTimer += TICK_PERIOD;

            Unit* caster = at->GetCaster();
            if (!caster)
                return;

            if (!_firstDamageDone)
            {
                for (ObjectGuid const& guid : at->GetInsideUnits())
                {
                    Unit* unit = ObjectAccessor::GetUnit(*caster, guid);
                    if (!unit || !caster->IsValidAttackTarget(unit))
                        continue;

                    _firstDamageDone = true;
                    GrantFingersOfFrost(caster);
                    if (_destination)
                        MoveToDestination(at->GetExactDist(*_destination) / 8.0f);
                    break;
                }
            }

            caster->CastSpell(at->GetPosition(), SPELL_MAGE_FROZEN_ORB_DAMAGE, true);
        }
    }

private:
    void MoveToDestination(float speed)
    {
        if (!_destination || speed <= 0.0f || at->GetExactDist(*_destination) < 1.0f)
            return;

        std::vector<G3D::Vector3> path;
        path.emplace_back(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
        path.emplace_back(_destination->GetPositionX(), _destination->GetPositionY(), _destination->GetPositionZ());
        at->InitSplines(path, speed);
    }

    Milliseconds _tickTimer;
    bool _firstDamageDone;
    Optional<Position> _destination;
};

// 84721 - Frozen Orb (damage)
// Fingers of Frost's own proc (spell_mage_fingers_of_frost) matches this spell by id, so this only needs to
// apply the Chilled slow - no explicit Fingers of Frost cast needed here.
class spell_mage_frozen_orb : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CHILLED });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* caster = GetCaster())
            if (Unit* target = GetHitUnit())
                caster->CastSpell(target, SPELL_MAGE_CHILLED, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_frozen_orb::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 153561 - Meteor
class spell_mage_meteor : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_METEOR_TIMER });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        WorldLocation const* dest = GetExplTargetDest();
        if (!caster || !dest)
            return;

        caster->CastSpell(*dest, SPELL_MAGE_METEOR_TIMER, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_meteor::HandleAfterCast);
    }
};

// 153564 - Meteor (damage)
class spell_mage_meteor_damage : public SpellScript
{
    void CountTargets(std::list<WorldObject*> const& targets)
    {
        _targets = int32(targets.size());
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (_targets > 0)
            SetHitDamage(GetHitDamage() / _targets);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_meteor_damage::CountTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_mage_meteor_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

private:
    int32 _targets = 1;
};

// 177345 - Meteor (timer)
// AreaTriggerId - 3467
// Drives Meteor's delayed impact: shows the falling-meteor visual immediately on create, then
// casts the actual damage once the timer's own duration expires.
struct at_mage_meteor_timer : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        if (Unit* caster = at->GetCaster())
            caster->CastSpell(at->GetPosition(), SPELL_MAGE_METEOR_VISUAL, true);
    }

    void OnRemove() override
    {
        if (Unit* caster = at->GetCaster())
            caster->CastSpell(at->GetPosition(), SPELL_MAGE_METEOR_DAMAGE, true);
    }
};

// 155158 - Meteor (burn)
// AreaTriggerId - 1712
// The lingering burning crater Meteor leaves behind on impact.
struct at_mage_meteor_burn : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !unit)
            return;

        if (caster->IsValidAttackTarget(unit))
            caster->CastSpell(unit, SPELL_MAGE_METEOR_BURN, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !unit)
            return;

        if (Aura* burn = unit->GetAura(SPELL_MAGE_METEOR_BURN, caster->GetGUID()))
            burn->SetDuration(0);
    }
};

// spell_mage_hyper_impact (386737) removed: the spell does not exist in 7.3.5 (a later expansion's talent) and the
// class was never bound.

// 45438 - Ice Block: applies Hypothermia on activation (long-standing anti-spam debuff,
// relevant since Cold Snap above can reset Ice Block's cooldown), and converts into Ice
// Barrier on removal if the Glacial Insulation talent is active. Confirmed via two independent
// reference sources (identical implementations). Neither reference implements any explicit
// cast-blocking check for Hypothermia itself - relies on the debuff's own DB2 data, matching
// this project's established pattern of data-driven mechanics needing no script at all.
class spell_mage_ice_block : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_HYPOTHERMIA, SPELL_MAGE_GLACIAL_INSULATION, SPELL_MAGE_ICE_BARRIER });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_HYPOTHERMIA, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTarget()->HasAura(SPELL_MAGE_GLACIAL_INSULATION))
            GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_ICE_BARRIER, true);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_mage_ice_block::OnApply, EFFECT_2, SPELL_AURA_SCHOOL_IMMUNITY, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_mage_ice_block::OnRemove, EFFECT_2, SPELL_AURA_SCHOOL_IMMUNITY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 11426 - Ice Barrier
class spell_mage_ice_barrier : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CHILLED }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    // "absorbing ${$m1+$SPFR*10*$m2*(1+$@versadmg)} damage" ($m1 = 0, $m2 = 1). A percentage of maximum health is
    // how a later expansion sizes this shield, it is not the 7.3.5 formula.
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;
        if (Unit const* caster = GetCaster())
            amount += CalculateMageBarrierAmount(caster, GetSpellInfo(), 10.0f * GetEffectInfo(EFFECT_1).CalcValue(caster));
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo)
            return;

        Unit* caster = damageInfo->GetVictim();
        Unit* target = damageInfo->GetAttacker();

        if (caster && target)
            caster->CastSpell(target, SPELL_MAGE_CHILLED, true);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_ice_barrier::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectProc += AuraEffectProcFn(spell_mage_ice_barrier::HandleProc, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 157997 - Ice Nova
// Doubles damage against the unit that was the explicit cast target. (Supernova/157980
// has its own dedicated spell_mage_supernova script below, reading its bonus from the
// spell's own effect data instead of a hardcoded multiplier - this class used to also be
// registered under "spell_mage_supernova", which crashed ScriptMgr::AddScript with a
// duplicate-registration abort against that other script; removed the duplicate rather
// than the more idiomatic one.)
class spell_mage_nova_talent : public SpellScript
{
    void HandleOnCast()
    {
        if (Unit* target = GetExplTargetUnit())
            _explicitTargetGUID = target->GetGUID();
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        if (target->GetGUID() == _explicitTargetGUID && !target->IsFriendlyTo(caster))
            SetHitDamage(GetHitDamage() * 2);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_mage_nova_talent::HandleOnCast);
        OnEffectHitTarget += SpellEffectFn(spell_mage_nova_talent::HandleDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    ObjectGuid _explicitTargetGUID;
};

// Mastery: Icicles (76613)
// "When you damage enemies with Frostbolt, $m1% of the damage done is stored as an Icicle for $148012d. Casting Ice
// Lance causes any Icicles stored to begin launching at the target. Up to $s2 Icicles can be stored. Excess Icicles
// will automatically be launched."
// Each of the five slots has an aura holding the stored damage (148012 - 148016), which triggers the aura of the
// icicle floating around the mage (214130 - 214124), and a launch visual (148017 - 148021). 205473 counts the
// stored icicles for the client, 199844 allows Glacial Spike once all five are held.
static constexpr uint32 MAX_ICICLES = 5;
static constexpr uint32 IcicleStorageSpells[MAX_ICICLES] = { 148012, 148013, 148014, 148015, 148016 };
static constexpr uint32 IcicleVisualAuras[MAX_ICICLES] = { 214130, 214127, 214126, 214125, 214124 };
static constexpr uint32 IcicleLaunchVisuals[MAX_ICICLES] = { 148017, 148018, 148019, 148020, 148021 };

static uint32 CountStoredIcicles(Unit const* mage)
{
    uint32 count = 0;
    for (uint32 storageSpell : IcicleStorageSpells)
        if (mage->HasAura(storageSpell))
            ++count;

    return count;
}

// Slot of the stored icicle that runs out first (the oldest one), MAX_ICICLES if none is stored.
static uint32 GetOldestIcicle(Unit const* mage)
{
    uint32 oldest = MAX_ICICLES;
    int32 minDuration = 0;
    for (uint32 slot = 0; slot < MAX_ICICLES; ++slot)
    {
        Aura const* icicle = mage->GetAura(IcicleStorageSpells[slot]);
        if (icicle && (oldest == MAX_ICICLES || icicle->GetDuration() < minDuration))
        {
            oldest = slot;
            minDuration = icicle->GetDuration();
        }
    }

    return oldest;
}

// Brings the counter aura and the "Glacial Spike!" aura in line with the icicles that are stored.
static void UpdateIcicleCounter(Unit* mage)
{
    uint32 count = CountStoredIcicles(mage);
    if (!count)
        mage->RemoveAurasDueToSpell(SPELL_MAGE_ICICLES_STORED);
    else
    {
        if (!mage->HasAura(SPELL_MAGE_ICICLES_STORED))
            mage->CastSpell(mage, SPELL_MAGE_ICICLES_STORED, true);

        if (Aura* counter = mage->GetAura(SPELL_MAGE_ICICLES_STORED))
        {
            if (counter->GetStackAmount() != count)
                counter->SetStackAmount(uint8(count));

            counter->RefreshDuration();
        }
    }

    if (count >= MAX_ICICLES && mage->HasSpell(SPELL_MAGE_GLACIAL_SPIKE))
    {
        if (!mage->HasAura(SPELL_MAGE_GLACIAL_SPIKE_USABLE))
            mage->CastSpell(mage, SPELL_MAGE_GLACIAL_SPIKE_USABLE, true);
    }
    else
        mage->RemoveAurasDueToSpell(SPELL_MAGE_GLACIAL_SPIKE_USABLE);
}

// Removes the icicle of a slot and returns the damage it held.
static int32 TakeIcicle(Unit* mage, uint32 slot)
{
    AuraEffect const* stored = mage->GetAuraEffect(IcicleStorageSpells[slot], EFFECT_0);
    int32 damage = stored ? stored->GetAmount() : 0;
    mage->RemoveAurasDueToSpell(IcicleStorageSpells[slot]);
    return damage;
}

// Black Ice (Frost artifact trait, 195615): "Ebonchill has a chance to empower Icicles, increasing damage done by
// $s1%." The chance is not in the client data; 20% is what both reference cores use.
static void LaunchIcicle(Unit* mage, Unit* target, uint32 slot)
{
    int32 damage = TakeIcicle(mage, slot);
    if (damage <= 0)
        return;

    if (AuraEffect const* blackIce = mage->GetAuraEffect(SPELL_MAGE_BLACK_ICE, EFFECT_0))
        if (roll_chance_i(20))
            AddPct(damage, blackIce->GetAmount());

    mage->CastSpell(target, IcicleLaunchVisuals[slot], true);
    mage->CastSpell(target, SPELL_MAGE_ICICLE_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, damage));
}

static void StoreIcicle(Unit* mage, Unit* target, int32 damage)
{
    uint32 slot = 0;
    while (slot < MAX_ICICLES && mage->HasAura(IcicleStorageSpells[slot]))
        ++slot;

    // all five are held: the oldest one is launched to make room
    if (slot == MAX_ICICLES)
    {
        slot = GetOldestIcicle(mage);
        if (slot == MAX_ICICLES)
            return;

        LaunchIcicle(mage, target, slot);
    }

    mage->CastSpell(mage, IcicleStorageSpells[slot], CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, damage));
}

// 76613 - Mastery: Icicles
// Ice Nine (Frost artifact trait, 214664): "Frostbolt has a chance to generate $s1 Icicles." As for Black Ice, the
// chance is not in the client data and 20% is what both reference cores use.
class spell_mage_mastery_icicles : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(IcicleStorageSpells) && ValidateSpellInfo(IcicleVisualAuras) && ValidateSpellInfo(IcicleLaunchVisuals)
            && ValidateSpellInfo({ SPELL_MAGE_ICICLE_DAMAGE, SPELL_MAGE_ICICLES_STORED, SPELL_MAGE_GLACIAL_SPIKE_USABLE, SPELL_MAGE_FROSTBOLT_TRIGGER });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return spellInfo && spellInfo->Id == SPELL_MAGE_FROSTBOLT_TRIGGER && damageInfo && eventInfo.GetActionTarget()
            && damageInfo->GetDamage() + damageInfo->GetAbsorb() > 0;
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* mage = GetTarget();
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();

        // $m1 is the mastery value scaled by the coefficient of EFFECT_0; the aura effect only keeps its integer part
        float pct = 0.0f;
        if (AuraEffect const* mastery = GetEffect(EFFECT_0))
            pct = float(mastery->GetAmount());
        if (Player const* player = mage->ToPlayer())
            if (GetEffectInfo(EFFECT_0).BonusCoefficient > 0.0f)
                pct = player->GetFloatValue(PLAYER_MASTERY) * GetEffectInfo(EFFECT_0).BonusCoefficient;

        int32 damage = int32(CalculatePct(float(damageInfo->GetDamage() + damageInfo->GetAbsorb()), pct));
        if (damage <= 0)
            return;

        int32 icicles = 1;
        if (AuraEffect const* iceNine = mage->GetAuraEffect(SPELL_MAGE_ICE_NINE, EFFECT_0))
            if (roll_chance_i(20))
                icicles = std::max(iceNine->GetAmount(), 1);

        for (int32 i = 0; i < icicles; ++i)
            StoreIcicle(mage, eventInfo.GetActionTarget(), damage);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_mastery_icicles::CheckProc);
        OnProc += AuraProcFn(spell_mage_mastery_icicles::HandleProc);
    }
};

// 148012, 148013, 148014, 148015, 148016 - Icicle (stored damage)
class spell_mage_icicle_storage : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        UpdateIcicleCounter(GetTarget());
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        for (uint32 slot = 0; slot < MAX_ICICLES; ++slot)
            if (IcicleStorageSpells[slot] == GetId())
                GetTarget()->RemoveAurasDueToSpell(IcicleVisualAuras[slot]);

        UpdateIcicleCounter(GetTarget());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mage_icicle_storage::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_icicle_storage::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 148023 - Icicle (periodic launch)
// "Launching an Icicle every $t1 sec.", oldest first, at the target of the Ice Lance that started it.
class spell_mage_icicle_periodic : public AuraScript
{
public:
    void SetIcicleTarget(ObjectGuid const& target) { _target = target; }

private:
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* mage = GetTarget();
        Unit* target = ObjectAccessor::GetUnit(*mage, _target);
        uint32 slot = GetOldestIcicle(mage);
        if (!target || !target->IsAlive() || slot == MAX_ICICLES || !mage->IsValidAttackTarget(target))
        {
            Remove();
            return;
        }

        LaunchIcicle(mage, target, slot);

        if (!CountStoredIcicles(mage))
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_icicle_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    ObjectGuid _target;
};

// Splitting Ice (56377): "Your Ice Lance and Icicles ... hit a second nearby target for $s2% of their damage. Your
// Glacial Spike also hits a second nearby target for $s2% of its damage." The extra target is a spell mod of the
// talent; $s2 is its EFFECT_1, a plain dummy effect.
static int32 GetSplittingIceDamagePct(Unit const* mage)
{
    if (!mage->HasAura(SPELL_MAGE_SPLITTING_ICE))
        return 100;

    return sSpellMgr->AssertSpellInfo(SPELL_MAGE_SPLITTING_ICE, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(mage);
}

// 148022 - Icicle (damage)
class spell_mage_icicle_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MAGE_SPLITTING_ICE, EFFECT_1 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (GetHitUnit() != GetExplTargetUnit())
            SetHitDamage(CalculatePct(GetHitDamage(), GetSplittingIceDamagePct(GetCaster())));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_icicle_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

struct GlacialSpikeDamage
{
    int32 IcicleDamage = 0;
    bool SecondaryTarget = false;
};

// 199786 - Glacial Spike
// "Conjures a massive spike of ice, and merges your current Icicles into it. It impales your target, dealing
// $228600s1 damage plus the damage stored in your Icicles..." The spell itself is a dummy: the icicles are taken
// when the cast goes off and the damage spell (228600) is cast on each target the spike reaches.
class spell_mage_glacial_spike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_GLACIAL_SPIKE_DAMAGE, SPELL_MAGE_GLACIAL_SPIKE_USABLE, SPELL_MAGE_ICICLES_STORED });
    }

    void MergeIcicles()
    {
        Unit* caster = GetCaster();
        for (uint32 slot = 0; slot < MAX_ICICLES; ++slot)
            _icicleDamage += TakeIcicle(caster, slot);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GlacialSpikeDamage damage;
        damage.IcicleDamage = _icicleDamage;
        damage.SecondaryTarget = GetHitUnit() != GetExplTargetUnit();
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_GLACIAL_SPIKE_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(damage));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_glacial_spike::MergeIcicles);
        OnEffectHitTarget += SpellEffectFn(spell_mage_glacial_spike::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    int32 _icicleDamage = 0;
};

// 228600 - Glacial Spike (damage)
class spell_mage_glacial_spike_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MAGE_SPLITTING_ICE, EFFECT_1 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        GlacialSpikeDamage const* glacialSpike = std::any_cast<GlacialSpikeDamage>(&GetSpell()->m_customArg);
        if (!glacialSpike)
            return;

        int32 damage = GetHitDamage() + glacialSpike->IcicleDamage;
        if (glacialSpike->SecondaryTarget)
            damage = CalculatePct(damage, GetSplittingIceDamagePct(GetCaster()));

        SetHitDamage(damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_glacial_spike_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 30455 - Ice Lance
// Fingers of Frost (44544) makes the cast count as against a frozen target and is spent by it, one charge per
// cast. The charge is taken once the last target has been resolved, so every damage spell of this cast (two with
// Splitting Ice) is still calculated with the charge up.
class spell_mage_ice_lance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_MAGE_ICE_LANCE_TRIGGER,
            SPELL_MAGE_THERMAL_VOID,
            SPELL_MAGE_ICY_VEINS,
            SPELL_MAGE_FINGERS_OF_FROST,
            SPELL_MAGE_FINGERS_OF_FROST_VISUAL_UI,
            SPELL_MAGE_FROST_BOMB_AURA,
            SPELL_MAGE_FROST_BOMB_TRIGGERED,
            SPELL_MAGE_ICICLE_PERIODIC
        });
    }

    void IndexTarget(SpellEffIndex /*effIndex*/)
    {
        _orderedTargets.push_back(GetHitUnit()->GetGUID());
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        std::ptrdiff_t index = std::distance(_orderedTargets.begin(), std::find(_orderedTargets.begin(), _orderedTargets.end(), target->GetGUID()));

        // only primary target triggers these benefits
        if (index == 0 && (target->HasAuraState(AURA_STATE_FROZEN, GetSpellInfo(), caster) || caster->HasAura(SPELL_MAGE_FINGERS_OF_FROST)))
        {
            // Thermal Void
            if (Aura const* thermalVoid = caster->GetAura(SPELL_MAGE_THERMAL_VOID))
                if (!thermalVoid->GetSpellInfo()->GetEffects().empty())
                    if (Aura* icyVeins = caster->GetAura(SPELL_MAGE_ICY_VEINS))
                        icyVeins->SetDuration(icyVeins->GetDuration() + thermalVoid->GetSpellInfo()->GetEffect(EFFECT_0).CalcValue(caster) * IN_MILLISECONDS);

            // Chain Reaction is handled entirely by its own self-sufficient generic proc/stack
            // data (see spell_mage_chain_reaction below) - Ice Lance no longer casts it directly.

            // Frost Bomb: "Your Ice Lances that benefit from Shatter will trigger the release of a wave of freezing ice"
            if (target->HasAura(SPELL_MAGE_FROST_BOMB_AURA, caster->GetGUID()))
                caster->CastSpell(target, SPELL_MAGE_FROST_BOMB_TRIGGERED, true);
        }

        // Mastery: Icicles: "Casting Ice Lance causes any Icicles stored to begin launching at the target."
        // Glacial Spike: "Ice Lance no longer launches Icicles."
        if (index == 0 && CountStoredIcicles(caster) && !caster->HasSpell(SPELL_MAGE_GLACIAL_SPIKE))
        {
            caster->CastSpell(caster, SPELL_MAGE_ICICLE_PERIODIC, true);
            if (Aura* launching = caster->GetAura(SPELL_MAGE_ICICLE_PERIODIC))
                if (spell_mage_icicle_periodic* script = launching->GetScript<spell_mage_icicle_periodic>())
                    script->SetIcicleTarget(target->GetGUID());
        }

        // put target index for chain value multiplier into EFFECT_1 base points, otherwise triggered spell doesn't know which damage multiplier to apply
        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_FULL_MASK;
        args.AddSpellMod(SPELLVALUE_BASE_POINT1, index);
        caster->CastSpell(target, SPELL_MAGE_ICE_LANCE_TRIGGER, args);

        if (index + 1 >= std::ptrdiff_t(_orderedTargets.size()))
            ConsumeFingersOfFrost(caster);
    }

    void ConsumeFingersOfFrost(Unit* caster)
    {
        if (_fingersOfFrostConsumed)
            return;

        _fingersOfFrostConsumed = true;

        if (Aura* fingersOfFrost = caster->GetAura(SPELL_MAGE_FINGERS_OF_FROST))
        {
            if (fingersOfFrost->GetStackAmount() <= 2)
                caster->RemoveAurasDueToSpell(SPELL_MAGE_FINGERS_OF_FROST_VISUAL_UI);

            fingersOfFrost->ModStackAmount(-1);
        }
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_mage_ice_lance::IndexTarget, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnEffectHitTarget += SpellEffectFn(spell_mage_ice_lance::HandleOnHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }

    std::vector<ObjectGuid> _orderedTargets;
    bool _fingersOfFrostConsumed = false;
};

// 113092 - Frost Bomb (damage): explicit target takes more damage than the splash targets.
// The exact 1.84275/1.15128 spell-power ratios are ported verbatim from the reference -
// unlike most hardcoded-formula cases this project is cautious about, these match to 5
// decimal places across two independently-written reference cores, which is corroboration
// for genuine data rather than a shared guess.
class spell_mage_frost_bomb_damage : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        Unit* explicitTarget = GetExplTargetUnit();
        if (!caster || !target || !explicitTarget)
            return;

        float multiplier = target == explicitTarget ? 1.84275f : 1.15128f;
        SetHitDamage(int32(caster->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SPELL) * multiplier));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_frost_bomb_damage::HandleDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 205027 - Bone Chilling
// "Whenever you attempt to chill a target, you gain Bone Chilling..." The chilling effects are Chilled (205708:
// Frostbolt, Frozen Orb, Blizzard, Ice Barrier) and the slow of Cone of Cold (212792); both are triggered casts
// (see spell_proc). The buff is the aura's own trigger spell.
// 198120 - Frostbite (honor talent)
// "Gives your Chill effects a $h% chance to freeze the target for $198121d." Same events; chance and trigger spell
// are the aura's own.
class spell_mage_bone_chilling : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_MAGE_CHILLED || spellInfo->Id == SPELL_MAGE_CONE_OF_COLD_SLOW);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_bone_chilling::CheckProc);
    }
};

// 205766 - Bone Chilling (buff)
// "...increasing Frost damage you deal by ${$m1/10}.1%..., stacking up to $205766u times": half a percent per
// stack ($m1 of the talent is 5), while the buff's own points are 1 per stack. An aura amount is a whole number,
// so the total is set to half the stack count, rounded up.
class spell_mage_bone_chilling_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MAGE_BONE_CHILLING, EFFECT_0 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& /*amount*/, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        int32 tenthsPerStack = sSpellMgr->AssertSpellInfo(SPELL_MAGE_BONE_CHILLING, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(GetCaster());
        if (AuraEffect* damageBonus = GetEffect(EFFECT_0))
            damageBonus->ChangeAmount((GetStackAmount() * tenthsPerStack + 5) / 10);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_bone_chilling_buff::CalculateAmount, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
        AfterEffectApply += AuraEffectApplyFn(spell_mage_bone_chilling_buff::HandleApply, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE,
            AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 206431 - Burst of Cold (honor talent)
// "Your Frost Nova instantly resets the cooldown of your Cone of Cold and increases its damage by $206432m1% for
// $206432d." The damage buff is the aura's trigger spell.
class spell_mage_burst_of_cold : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FROST_NOVA, SPELL_MAGE_CONE_OF_COLD });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_MAGE_FROST_NOVA;
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->GetSpellHistory()->ResetCooldown(SPELL_MAGE_CONE_OF_COLD, true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_burst_of_cold::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_burst_of_cold::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 198064 - Prismatic Cloak (honor talent)
// "After you Blink / Shimmer, you take $198065s1% less magical damage for $198065d." The buff is the aura's
// trigger spell.
class spell_mage_prismatic_cloak : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_MAGE_BLINK || spellInfo->Id == SPELL_MAGE_SHIMMER);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_prismatic_cloak::CheckProc);
    }
};

// 122 - Frost Nova
// 33395 - Freeze (Water Elemental)
// Chilled to the Bone (honor talent, 198126): "Your Frost Nova and your Water Elemental's Freeze deals $198127m1
// Frost damage when the effect ends. Damage is doubled if Frost Nova or Freeze are dispelled."
class spell_mage_chilled_to_the_bone : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CHILLED_TO_THE_BONE, SPELL_MAGE_CHILLED_TO_THE_BONE_DAMAGE });
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode == AURA_REMOVE_BY_DEATH)
            return;

        Unit* caster = GetCaster();
        Unit* mage = caster ? caster->GetCharmerOrOwnerOrSelf() : nullptr;
        if (!mage || !mage->HasAura(SPELL_MAGE_CHILLED_TO_THE_BONE))
            return;

        mage->CastSpell(GetTarget(), SPELL_MAGE_CHILLED_TO_THE_BONE_DAMAGE, CastSpellExtraArgs(aurEff).SetCustomArg(removeMode == AURA_REMOVE_BY_ENEMY_SPELL));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_chilled_to_the_bone::HandleRemove, EFFECT_FIRST_FOUND, SPELL_AURA_MOD_ROOT_2,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 198127 - Chilled to the Bone (damage)
class spell_mage_chilled_to_the_bone_damage : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        bool const* dispelled = std::any_cast<bool>(&GetSpell()->m_customArg);
        if (dispelled && *dispelled)
            pctMod *= 2.0f;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_mage_chilled_to_the_bone_damage::CalculateDamage);
    }
};

// 228597 - Frostbolt (damage)
// Deep Shatter (honor talent, 198123): "Your Frostbolt deals $m1% additional damage to Frozen targets."
class spell_mage_deep_shatter : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_DEEP_SHATTER });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* deepShatter = caster->GetAuraEffect(SPELL_MAGE_DEEP_SHATTER, EFFECT_0))
            if (victim->HasAuraState(AURA_STATE_FROZEN, GetSpellInfo(), caster))
                AddPct(pctMod, deepShatter->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_mage_deep_shatter::CalculateDamage);
    }
};

// 214634 - Ebonbolt (Frost artifact ability)
// "Deals $228599s1 Shadowfrost damage and causes Brain Freeze."
class spell_mage_ebonbolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_BRAIN_FREEZE_AURA });
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_MAGE_BRAIN_FREEZE_AURA, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_ebonbolt::HandleAfterCast);
    }
};

// 228599 - Ebonbolt (damage)
// Glacial Eruption (Frost artifact trait, 238128): "When Ebonbolt damages a target, a pillar of ice bursts from the
// ground at that location after $s1 sec, dealing $242851s1 Shadowfrost damage."
class spell_mage_ebonbolt_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_GLACIAL_ERUPTION, SPELL_MAGE_GLACIAL_ERUPTION_DAMAGE });
    }

    void HandleGlacialEruption(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        AuraEffect const* glacialEruption = caster->GetAuraEffect(SPELL_MAGE_GLACIAL_ERUPTION, EFFECT_0);
        if (!glacialEruption)
            return;

        caster->m_Events.AddEventAtOffset([caster, position = GetHitUnit()->GetPosition()]()
        {
            caster->CastSpell(position, SPELL_MAGE_GLACIAL_ERUPTION_DAMAGE, true);
        }, Seconds(glacialEruption->GetAmount()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_ebonbolt_damage::HandleGlacialEruption, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 195448 - Chilled to the Core
class spell_mage_chilled_to_the_core : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_MAGE_ICY_VEINS;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_chilled_to_the_core::CheckProc);
    }
};

// 228598 - Ice Lance
// Winter's Chill (228358, "Taking damage from the Mage's spells as if frozen") needs nothing here: Unit::HasAuraState
// reports the target as frozen to that mage, so the damage calculation triples Ice Lance and Shatter applies.
class spell_mage_ice_lance_damage : public SpellScript
{
    void ApplyDamageMultiplier(SpellEffIndex /*effIndex*/)
    {
        SpellValue const* spellValue = GetSpellValue();
        if (spellValue->CustomBasePointsMask & (1 << EFFECT_1))
        {
            int32 originalDamage = GetHitDamage();
            float targetIndex = float(spellValue->EffectBasePoints[EFFECT_1]);
            float multiplier = std::pow(GetEffectInfo().CalcDamageMultiplier(GetCaster(), GetSpell()), targetIndex);
            SetHitDamage(int32(originalDamage * multiplier));
        }
    }

    // Obsidian Lance (Frost artifact trait, 238056): "Increases the damage of Ice Lance against frozen targets by
    // $s1%." Fingers of Frost makes the target count as frozen and is still up while the damage spells of the
    // cast are calculated.
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* obsidianLance = caster->GetAuraEffect(SPELL_MAGE_OBSIDIAN_LANCE, EFFECT_0))
            if (victim->HasAuraState(AURA_STATE_FROZEN, GetSpellInfo(), caster) || caster->HasAura(SPELL_MAGE_FINGERS_OF_FROST))
                AddPct(pctMod, obsidianLance->GetAmount());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_ice_lance_damage::ApplyDamageMultiplier, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        CalcDamage += SpellCalcDamageFn(spell_mage_ice_lance_damage::CalculateDamage);
    }
};

// 214626 - Jouster (Frost artifact trait)
// "When Ice Lance deals damage, you take ${$s1/-1}% less damage for $195391d." The trait is a plain dummy aura:
// nothing casts the buff (195391) unless the script does.
class spell_mage_jouster : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_JOUSTER_BUFF });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_MAGE_ICE_LANCE || spellInfo->Id == SPELL_MAGE_ICE_LANCE_TRIGGER);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_JOUSTER_BUFF, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_jouster::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_jouster::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 195391 - Jouster (damage-taken reduction buff)
class spell_mage_jouster_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_JOUSTER });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/) const
    {
        if (Unit* caster = GetCaster())
            if (AuraEffect const* jousterRank = caster->GetAuraEffect(SPELL_MAGE_JOUSTER, EFFECT_0))
                amount = jousterRank->GetAmount();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_jouster_buff::CalculateAmount, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN);
    }
};

// 155148 - Kindling
class spell_mage_kindling : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_MAGE_FIREBALL || spellInfo->Id == SPELL_MAGE_FIRE_BLAST || spellInfo->Id == SPELL_MAGE_PYROBLAST);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        if (Unit* caster = GetCaster())
            caster->GetSpellHistory()->ModifyCooldown(SPELL_MAGE_COMBUSTION, -Seconds(aurEff->GetAmount()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_kindling::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_kindling::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 198929 - Cinderstorm
// AreaTrigger Create Properties - 5487, 5489, 5490, 5491, 5492, 5493 (one per cinder)
// "Throws a spread of 6 cinders that travel in an arc, each dealing $198928s1 Fire damage to enemies it hits."
struct at_mage_cinderstorm : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_MAGE_CINDERSTORM_DAMAGE, true);
    }
};

// 198928 - Cinderstorm (damage)
// "Damage increased by $s1% if the target is affected by your Ignite": $s1 belongs to the talent spell (198929),
// EFFECT_0 of this damage spell is the damage itself.
class spell_mage_cinderstorm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_IGNITE }) && ValidateSpellEffect({ { SPELL_MAGE_CINDERSTORM, EFFECT_0 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target || !target->HasAura(SPELL_MAGE_IGNITE, caster->GetGUID()))
            return;

        int32 damage = GetHitDamage();
        AddPct(damage, sSpellMgr->AssertSpellInfo(SPELL_MAGE_CINDERSTORM, GetCastDifficulty())->GetEffect(EFFECT_0).CalcValue(caster));
        SetHitDamage(damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_cinderstorm::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Tag put on a Pyroblast or Flamestrike cast that spent Hot Streak (Spell::m_customArg), read back by the Ignite
// proc of that cast.
struct HotStreakCast { };

// Conflagration (205023): "Enemies affected by either Conflagration or Ignite have a $s1% chance to flare up and
// deal $205345s1 Fire damage to nearby enemies." Rolled on each tick of either effect.
// 12654 - Ignite
// 226757 - Conflagration
class spell_mage_conflagration_flare_up : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CONFLAGRATION, SPELL_MAGE_CONFLAGRATION_FLARE_UP });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        AuraEffect const* conflagration = caster->GetAuraEffect(SPELL_MAGE_CONFLAGRATION, EFFECT_0);
        if (conflagration && roll_chance_i(conflagration->GetAmount()))
            caster->CastSpell(GetTarget(), SPELL_MAGE_CONFLAGRATION_FLARE_UP, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_conflagration_flare_up::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 12846 - Ignite
class spell_mage_ignite : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_IGNITE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetProcTarget() != nullptr && eventInfo.GetDamageInfo() != nullptr;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        SpellInfo const* igniteDot = sSpellMgr->AssertSpellInfo(SPELL_MAGE_IGNITE, GetCastDifficulty());
        int32 pct = aurEff->GetAmount();

        // Hot Streak: "...your next Pyroblast or Flamestrike spell [is] instant cast, and cause[s] double the normal
        // Ignite damage"
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            if (std::any_cast<HotStreakCast>(&procSpell->m_customArg))
                pct *= 2;

        ASSERT(igniteDot->GetMaxTicks() > 0);
        int32 amount = int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), pct) / igniteDot->GetMaxTicks());

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, amount);
        GetTarget()->CastSpell(eventInfo.GetProcTarget(), SPELL_MAGE_IGNITE, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_ignite::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_ignite::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 44448 - Pyroblast! (Hot Streak driver)
// Two consecutive crits from a qualifying Fire spell grant Hot Streak (instant, free Pyroblast/
// Flamestrike); an intervening non-crit resets progress back to no stacks.
class spell_mage_pyroblast_clearcasting_driver : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_MAGE_SCORCH,
            SPELL_MAGE_FIREBALL,
            SPELL_MAGE_FIRE_BLAST,
            SPELL_MAGE_FLAMESTRIKE,
            SPELL_MAGE_PYROBLAST,
            SPELL_MAGE_PHOENIX_FLAMES,
            SPELL_MAGE_DRAGONS_BREATH,
            SPELL_MAGE_HEATING_UP,
            SPELL_MAGE_HOT_STREAK,
            SPELL_MAGE_ALEXSTRASZAS_FURY,
            SPELL_MAGE_CONTROLLED_BURN
        });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        switch (spellInfo->Id)
        {
            case SPELL_MAGE_SCORCH:
            case SPELL_MAGE_FIREBALL:
            case SPELL_MAGE_FIRE_BLAST:
            case SPELL_MAGE_FLAMESTRIKE:
            case SPELL_MAGE_PYROBLAST:
            case SPELL_MAGE_PHOENIX_FLAMES:
                return true;
            case SPELL_MAGE_DRAGONS_BREATH:
                // Only procs from Dragon's Breath while talented into Alexstrasza's Fury
                return GetTarget()->HasAura(SPELL_MAGE_ALEXSTRASZAS_FURY);
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // A non-critical qualifying hit resets Heating Up progress.
        if (eventInfo.GetHitMask() & PROC_HIT_NORMAL)
        {
            caster->RemoveAurasDueToSpell(SPELL_MAGE_HEATING_UP);
            return;
        }

        if (!caster->HasAura(SPELL_MAGE_HEATING_UP) && !caster->HasAura(SPELL_MAGE_HOT_STREAK))
        {
            // Controlled Burn: "When you gain Heating Up, you have a $s1% chance to instantly activate Hot Streak"
            AuraEffect const* controlledBurn = caster->GetAuraEffect(SPELL_MAGE_CONTROLLED_BURN, EFFECT_0);
            if (controlledBurn && roll_chance_i(controlledBurn->GetAmount()))
                caster->CastSpell(caster, SPELL_MAGE_HOT_STREAK, true);
            else
                caster->CastSpell(caster, SPELL_MAGE_HEATING_UP, true);
        }
        else if (caster->HasAura(SPELL_MAGE_HEATING_UP) && !caster->HasAura(SPELL_MAGE_HOT_STREAK))
        {
            caster->RemoveAurasDueToSpell(SPELL_MAGE_HEATING_UP);
            caster->CastSpell(caster, SPELL_MAGE_HOT_STREAK, true);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_pyroblast_clearcasting_driver::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_pyroblast_clearcasting_driver::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Spends Hot Streak for a Pyroblast or Flamestrike cast.
// Pyromaniac: "Casting Pyroblast or Flamestrike while Hot Streak is active has a $s1% chance to instantly
// reactivate Hot Streak."
static void ConsumeHotStreak(Spell* spell, Unit* caster)
{
    if (!caster->HasAura(SPELL_MAGE_HOT_STREAK))
        return;

    caster->RemoveAurasDueToSpell(SPELL_MAGE_HOT_STREAK);
    if (!spell->m_customArg.has_value())
        spell->m_customArg = HotStreakCast();

    AuraEffect const* pyromaniac = caster->GetAuraEffect(SPELL_MAGE_PYROMANIAC, EFFECT_0);
    if (pyromaniac && roll_chance_i(pyromaniac->GetAmount()))
    {
        caster->RemoveAurasDueToSpell(SPELL_MAGE_HEATING_UP);
        caster->CastSpell(caster, SPELL_MAGE_HOT_STREAK, true);
    }
}

// 11366 - Pyroblast
// Spends Hot Streak when the cast goes off. It used to be spent when the missile landed, which left the buff up
// for a second instant Pyroblast while the first was still in the air.
class spell_mage_pyroblast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_HOT_STREAK, SPELL_MAGE_HEATING_UP, SPELL_MAGE_PYROMANIAC });
    }

    void HandleHotStreak()
    {
        ConsumeHotStreak(GetSpell(), GetCaster());
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_mage_pyroblast::HandleHotStreak);
    }
};

// 2120 - Flamestrike
// Same Hot Streak consumption as Pyroblast above.
// Aftershocks (194431): "Flamestrike calls down $m1 additional pillar of fire each time it is cast." The pillar
// (194432) carries a cast time of its own, used here as the delay after the Flamestrike.
class spell_mage_flamestrike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_HOT_STREAK, SPELL_MAGE_HEATING_UP, SPELL_MAGE_PYROMANIAC,
            SPELL_MAGE_AFTERSHOCKS, SPELL_MAGE_AFTERSHOCKS_DAMAGE });
    }

    void HandleHotStreak()
    {
        ConsumeHotStreak(GetSpell(), GetCaster());
    }

    void HandleAftershocks() const
    {
        Unit* caster = GetCaster();
        WorldLocation const* dest = GetExplTargetDest();
        AuraEffect const* aftershocks = caster->GetAuraEffect(SPELL_MAGE_AFTERSHOCKS, EFFECT_0);
        if (!dest || !aftershocks)
            return;

        Milliseconds delay(sSpellMgr->AssertSpellInfo(SPELL_MAGE_AFTERSHOCKS_DAMAGE, GetCastDifficulty())->CalcCastTime());
        for (int32 i = 0; i < aftershocks->GetAmount(); ++i)
        {
            caster->m_Events.AddEventAtOffset([caster, position = dest->GetPosition()]()
            {
                caster->CastSpell(position, SPELL_MAGE_AFTERSHOCKS_DAMAGE, true);
            }, delay);
        }
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_mage_flamestrike::HandleHotStreak);
        AfterCast += SpellCastFn(spell_mage_flamestrike::HandleAftershocks);
    }
};

// 203286 - Greater Pyroblast (honor talent)
// "Hurls an immense fiery boulder that causes $s3% of the target's total health in Fire damage."
class spell_mage_greater_pyroblast : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        SetHitDamage(int32(GetHitUnit()->CountPctFromMaxHealth(GetEffectInfo(EFFECT_2).CalcValue(GetCaster()))));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_greater_pyroblast::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 194466 - Phoenix's Flames
// "...causes $s1 Fire damage to the target and splashes $224637s2 Fire damage to other nearby enemies. This damage
// is always a critical strike." Nothing casts the splash (224637) unless the script effect does.
class spell_mage_phoenixs_flames : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_PHOENIX_FLAMES_SPLASH });
    }

    void HandleSplash(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_PHOENIX_FLAMES_SPLASH, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void CalcCritChance(Unit const* /*victim*/, float& critChance)
    {
        critChance = 100.0f;
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_phoenixs_flames::HandleSplash, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_phoenixs_flames::CalcCritChance);
    }
};

// 224637 - Phoenix's Flames (splash)
class spell_mage_phoenixs_flames_splash : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetUnit());
    }

    void CalcCritChance(Unit const* /*victim*/, float& critChance)
    {
        critChance = 100.0f;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_phoenixs_flames_splash::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_phoenixs_flames_splash::CalcCritChance);
    }
};

// 215773 - Phoenix Reborn (Fire artifact trait)
// "Targets affected by your Ignite have a chance to erupt in flame, taking $215775m1 additional Fire damage and
// reducing the remaining cooldown on Phoenix's Flames by $s1 sec." Chance and internal cooldown are the aura's own
// proc data; the proc comes from Ignite's ticks (see spell_proc).
class spell_mage_phoenix_reborn : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_IGNITE, SPELL_MAGE_PHOENIX_REBORN_DAMAGE, SPELL_MAGE_PHOENIX_FLAMES });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_MAGE_IGNITE && eventInfo.GetActionTarget();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* mage = GetTarget();
        mage->CastSpell(eventInfo.GetActionTarget(), SPELL_MAGE_PHOENIX_REBORN_DAMAGE, aurEff);
        mage->GetSpellHistory()->ModifyChargeRecoveryTime(sSpellMgr->AssertSpellInfo(SPELL_MAGE_PHOENIX_FLAMES, DIFFICULTY_NONE)->ChargeCategoryId,
            -Seconds(aurEff->GetAmount()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_phoenix_reborn::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_mage_phoenix_reborn::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 238091 - Warmth of the Phoenix (Fire artifact trait)
// "Phoenix's Flames has a $h% chance to grant $240671s1 Critical Strike..." The trigger and its chance are in the
// aura, the script only limits it to Phoenix's Flames.
class spell_mage_warmth_of_the_phoenix : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_MAGE_PHOENIX_FLAMES;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_warmth_of_the_phoenix::CheckProc);
    }
};

// 2948 - Scorch
// Scorched Earth (Fire artifact trait, 227481): "Casting Scorch grants you $s1% movement speed, stacking up to
// $227482u times."
class spell_mage_scorched_earth : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_SCORCHED_EARTH, SPELL_MAGE_SCORCHED_EARTH_BUFF });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_MAGE_SCORCHED_EARTH))
            caster->CastSpell(caster, SPELL_MAGE_SCORCHED_EARTH_BUFF, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_scorched_earth::HandleAfterCast);
    }
};

// 1953 - Blink
// 212653 - Shimmer
// Cauterizing Blink (Fire artifact trait, 194318): "Activating Blink heals you for ${$m1*6}% of your maximum health
// over $194316d." 194316 is a flat periodic heal with six ticks, so each tick is $m1% of maximum health.
class spell_mage_cauterizing_blink : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_CAUTERIZING_BLINK, SPELL_MAGE_CAUTERIZING_BLINK_HEAL });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* cauterizingBlink = caster->GetAuraEffect(SPELL_MAGE_CAUTERIZING_BLINK, EFFECT_0))
            caster->CastSpell(caster, SPELL_MAGE_CAUTERIZING_BLINK_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_BASE_POINT0, int32(caster->CountPctFromMaxHealth(cauterizingBlink->GetAmount()))));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_mage_cauterizing_blink::HandleAfterCast);
    }
};

// 37447 - Improved Mana Gems
// 61062 - Improved Mana Gems
class spell_mage_imp_mana_gems : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_MANA_SURGE });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        eventInfo.GetActor()->CastSpell(nullptr, SPELL_MAGE_MANA_SURGE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_imp_mana_gems::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 205039 - Erosion
class spell_mage_erosion : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_EROSION_TIMER });
    }

    void OnProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        Unit* caster = GetCaster();
        Unit* target = eventInfo.GetActionTarget();
        if (!caster || !target)
            return;

        if (Aura* erosionTimer = target->GetAura(SPELL_MAGE_EROSION_TIMER, caster->GetGUID()))
            erosionTimer->RefreshDuration(false);
        else
            caster->AddAura(SPELL_MAGE_EROSION_TIMER, target);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_erosion::OnProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 210154 - Erosion (timer)
// Each application drives one stack of the Erosion Aurastate debuff (210134); when a timer
// instance expires, it removes one stack rather than the whole debuff.
class spell_mage_erosion_timer : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_EROSION_AURASTATE });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target)
            return;

        if (Aura* aurastate = target->GetAura(SPELL_MAGE_EROSION_AURASTATE, caster->GetGUID()))
            aurastate->ModStackAmount(-1);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_erosion_timer::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 236058 - Frenetic Speed
class spell_mage_frenetic_speed : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_MAGE_SCORCH;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_frenetic_speed::CheckProc);
    }
};

// 108839 - Ice Floes
// "Makes your next Mage spell with a cast time ... castable while moving." One stack is spent per such cast. The
// aura is a stack of up to three with a single proc charge, so the stack has to be what the proc consumes
// (PROC_ATTR_USE_STACKS_FOR_CHARGES in spell_proc): spending the charge would drop all three at once. This check
// only keeps instant casts, and Scorch (always castable while moving), from taking a stack.
class spell_mage_ice_floes : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->CalcCastTime() && spellInfo->Id != SPELL_MAGE_SCORCH;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_mage_ice_floes::CheckProc);
    }
};

// 1463 - Incanter's Flow
class spell_mage_incanters_flow : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_INCANTERS_FLOW });
    }

    void HandlePeriodicTick(AuraEffect const* /*aurEff*/)
    {
        // Incanter's flow should not cycle out of combat
        if (!GetTarget()->IsInCombat())
            return;

        if (Aura* aura = GetTarget()->GetAura(SPELL_MAGE_INCANTERS_FLOW))
        {
            uint32 stacks = aura->GetStackAmount();

            // Force always to values between 1 and 5
            if ((modifier == -1 && stacks == 1) || (modifier == 1 && stacks == 5))
            {
                modifier *= -1;
                return;
            }

            aura->ModStackAmount(modifier);
        }
        else
            GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_INCANTERS_FLOW, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_incanters_flow::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

private:
    int8 modifier = 1;
};

// 55342 - Mirror Image
// Summons the three cosmetic clone images positioned around the caster.
class spell_mage_mirror_image_summon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_MIRROR_IMAGE_LEFT, SPELL_MAGE_MIRROR_IMAGE_FRONT, SPELL_MAGE_MIRROR_IMAGE_RIGHT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* caster = GetCaster())
        {
            caster->CastSpell(caster, SPELL_MAGE_MIRROR_IMAGE_LEFT, true);
            caster->CastSpell(caster, SPELL_MAGE_MIRROR_IMAGE_FRONT, true);
            caster->CastSpell(caster, SPELL_MAGE_MIRROR_IMAGE_RIGHT, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_mirror_image_summon::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 44457 - Living Bomb
class spell_mage_living_bomb : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_LIVING_BOMB_PERIODIC });
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        // EFFECT_1 of the periodic aura (217694) is the "can still spread" marker read back on expiry
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_LIVING_BOMB_PERIODIC, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT1, 1));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_living_bomb::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 44461 - Living Bomb (explosion)
// "...exploding to deal an additional $44461s2 Fire damage to the target and all other enemies within $44461A2
// yards. Other enemies hit by this explosion also become a Living Bomb, but this effect cannot spread further."
// In 7.3.5 the area damage is EFFECT_1 and includes the bomb's own target; only the other enemies are infected.
class spell_mage_living_bomb_explosion : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return spellInfo->NeedsExplicitUnitTarget() && ValidateSpellInfo({ SPELL_MAGE_LIVING_BOMB_PERIODIC });
    }

    void HandleSpread(SpellEffIndex /*effIndex*/)
    {
        if (GetSpellValue()->EffectBasePoints[EFFECT_0] > 0 && GetHitUnit() != GetExplTargetUnit())
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_LIVING_BOMB_PERIODIC,
                CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT1, 0));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_living_bomb_explosion::HandleSpread, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 217694 - Living Bomb
class spell_mage_living_bomb_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_LIVING_BOMB_EXPLOSION });
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_MAGE_LIVING_BOMB_EXPLOSION, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, aurEff->GetAmount()));
    }

    void Register() override
    {
        // real Living Bomb Periodic (217694) only has 2 effects - the DUMMY is at EFFECT_1, not EFFECT_2
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_living_bomb_periodic::AfterRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

enum SilvermoonPolymorph
{
    NPC_AUROSALIA       = 18744
};

/// @todo move out of here and rename - not a mage spell
// 32826 - Polymorph (Visual)
class spell_mage_polymorph_visual : public SpellScript
{
    static const uint32 PolymorhForms[6];

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(PolymorhForms);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetCaster()->FindNearestCreature(NPC_AUROSALIA, 30.0f))
            if (target->GetTypeId() == TYPEID_UNIT)
                target->CastSpell(target, PolymorhForms[urand(0, 5)], true);
    }

    void Register() override
    {
        // add dummy effect spell handler to Polymorph visual
        OnEffectHitTarget += SpellEffectFn(spell_mage_polymorph_visual::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

uint32 const spell_mage_polymorph_visual::PolymorhForms[6] =
{
    SPELL_MAGE_SQUIRREL_FORM,
    SPELL_MAGE_GIRAFFE_FORM,
    SPELL_MAGE_SERPENT_FORM,
    SPELL_MAGE_DRAGONHAWK_FORM,
    SPELL_MAGE_WORGEN_FORM,
    SPELL_MAGE_SHEEP_FORM
};

// spell_mage_prismatic_barrier removed: an exact functional duplicate of spell_mage_arcane_barrier
// above (same id, 235450, same CalculateAmount formula) that was never bound anywhere in the DB.
// See the comment on spell_mage_arcane_barrier for the full explanation.

// Radiant Spark (spell_mage_radiant_spark, ids 376103/376105) removed: confirmed Dragonflight
// (patch 10.0.0) content via web search, removed again in patch 11.0.0 - didn't exist in Legion
// 7.3.5 at all. Both ids confirmed completely absent from this build, and the class was never
// bound in the DB, so nothing to unbind.

// 116011 - Rune of Power
// AreaTrigger Create Properties - 304
// "...increases your spell damage by $116014s1% while you stand within 8 yds": the rune only empowers its owner.
struct at_mage_rune_of_power : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->GetGUID() == at->GetCasterGuid())
            unit->CastSpell(unit, SPELL_MAGE_RUNE_OF_POWER_AURA, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        if (unit->GetGUID() == at->GetCasterGuid())
            unit->RemoveAurasDueToSpell(SPELL_MAGE_RUNE_OF_POWER_AURA);
    }
};

// 205021 - Ray of Frost
class spell_mage_ray_of_frost_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_MAGE_RAY_OF_FROST_BONUS, SPELL_MAGE_RAY_OF_FROST_BUFF });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            if (!caster->HasAura(SPELL_MAGE_RAY_OF_FROST_BUFF))
                caster->CastSpell(caster, SPELL_MAGE_RAY_OF_FROST_BUFF, true);
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
        {
            if (aurEff->GetTickNumber() > 1) // First tick should deal base damage
               caster->CastSpell(caster, SPELL_MAGE_RAY_OF_FROST_BONUS, true);
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_mage_ray_of_frost_aura::HandleApply, EFFECT_0, SPELL_AURA_MOD_DECREASE_SPEED, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_ray_of_frost_aura::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 208166 - Ray of Frost (Buff)
// Suppresses Ray of Frost's own cooldown for the duration of the channel (so the channel itself
// isn't blocked by its post-cast cooldown), then restores the normal cooldown and force-ends the
// channel once the buff falls off - covers both a natural channel finish and an early interrupt.
class spell_mage_ray_of_frost_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RAY_OF_FROST });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->GetSpellHistory()->ResetCooldown(SPELL_MAGE_RAY_OF_FROST, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (SpellInfo const* rayOfFrostInfo = sSpellMgr->GetSpellInfo(SPELL_MAGE_RAY_OF_FROST, DIFFICULTY_NONE))
            GetTarget()->GetSpellHistory()->StartCooldown(rayOfFrostInfo, 0);

        if (GetTarget()->GetChannelSpellId() == SPELL_MAGE_RAY_OF_FROST)
            GetTarget()->FinishSpell(CURRENT_CHANNELED_SPELL);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_mage_ray_of_frost_buff::HandleApply, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_mage_ray_of_frost_buff::HandleRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 157976 - Unstable Magic (legendary ring proc)
// Shared script bound under three separate ScriptNames to Arcane Blast (30451), Fireball (133),
// and the Frostbolt damage trigger (228597) - reads the equipped ring's passive Unstable Magic
// aura for the caster's spec-specific proc chance/damage percent, then splashes bonus damage of
// the matching school onto the same target.
class spell_mage_unstable_magic : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        Aura* unstableMagic = player->GetAura(SPELL_MAGE_UNSTABLE_MAGIC);
        if (!unstableMagic)
            return;

        int32 chance = 0;
        switch (player->GetPrimarySpecialization())
        {
            case ChrSpecialization::MageArcane:
                chance = unstableMagic->GetEffect(EFFECT_0) ? unstableMagic->GetEffect(EFFECT_0)->GetAmount() : 0;
                break;
            case ChrSpecialization::MageFrost:
                chance = unstableMagic->GetEffect(EFFECT_1) ? unstableMagic->GetEffect(EFFECT_1)->GetAmount() : 0;
                break;
            case ChrSpecialization::MageFire:
                chance = unstableMagic->GetEffect(EFFECT_2) ? unstableMagic->GetEffect(EFFECT_2)->GetAmount() : 0;
                break;
            default:
                break;
        }

        if (!chance || !roll_chance_i(chance))
            return;

        Unit* target = GetHitUnit();
        if (!target)
            return;

        int32 pct = unstableMagic->GetEffect(EFFECT_3) ? unstableMagic->GetEffect(EFFECT_3)->GetAmount() : 0;
        int32 basePoints = CalculatePct(GetHitDamage(), pct);

        switch (GetSpellInfo()->Id)
        {
            case SPELL_MAGE_ARCANE_BLAST:
                player->CastSpell(target, SPELL_MAGE_UNSTABLE_MAGIC_DAMAGE_ARCANE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, basePoints));
                break;
            case SPELL_MAGE_FROSTBOLT_TRIGGER:
                player->CastSpell(target, SPELL_MAGE_UNSTABLE_MAGIC_DAMAGE_FROST, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, basePoints));
                break;
            case SPELL_MAGE_FIREBALL:
                player->CastSpell(target, SPELL_MAGE_UNSTABLE_MAGIC_DAMAGE_FIRE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, basePoints));
                break;
            default:
                break;
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_unstable_magic::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 136511 - Ring of Frost
class spell_mage_ring_of_frost : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RING_OF_FROST_SUMMON, SPELL_MAGE_RING_OF_FROST_FREEZE })
            && ValidateSpellEffect({ { SPELL_MAGE_RING_OF_FROST_SUMMON, EFFECT_0 } });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        if (TempSummon* ringOfFrost = GetRingOfFrostMinion())
            GetTarget()->CastSpell(ringOfFrost->GetPosition(), SPELL_MAGE_RING_OF_FROST_FREEZE, true);
    }

    void Apply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        std::list<TempSummon*> minions;
        GetTarget()->GetAllMinionsByEntry(minions, sSpellMgr->AssertSpellInfo(SPELL_MAGE_RING_OF_FROST_SUMMON, GetCastDifficulty())->GetEffect(EFFECT_0).MiscValue);

        // Get the last summoned RoF, save it and despawn older ones
        for (TempSummon* summon : minions)
        {
            if (TempSummon* ringOfFrost = GetRingOfFrostMinion())
            {
                if (summon->GetTimer() > ringOfFrost->GetTimer())
                {
                    ringOfFrost->DespawnOrUnsummon();
                    _ringOfFrostGUID = summon->GetGUID();
                }
                else
                    summon->DespawnOrUnsummon();
            }
            else
                _ringOfFrostGUID = summon->GetGUID();
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_ring_of_frost::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        OnEffectApply += AuraEffectApplyFn(spell_mage_ring_of_frost::Apply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }

private:
    TempSummon* GetRingOfFrostMinion() const
    {
        if (Creature* creature = ObjectAccessor::GetCreature(*GetOwner(), _ringOfFrostGUID))
            return creature->ToTempSummon();
        return nullptr;
    }

    ObjectGuid _ringOfFrostGUID;
};

// 82691 - Ring of Frost (freeze efect)
class spell_mage_ring_of_frost_freeze : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RING_OF_FROST_SUMMON, SPELL_MAGE_RING_OF_FROST_FREEZE })
            && ValidateSpellEffect({ { SPELL_MAGE_RING_OF_FROST_SUMMON, EFFECT_0 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        WorldLocation const* dest = GetExplTargetDest();
        float outRadius = sSpellMgr->AssertSpellInfo(SPELL_MAGE_RING_OF_FROST_SUMMON, GetCastDifficulty())->GetEffect(EFFECT_0).CalcRadius(nullptr, SpellTargetIndex::TargetB);
        float inRadius = 6.5f;

        targets.remove_if([dest, outRadius, inRadius](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            if (!unit)
                return true;
            return unit->HasAura(SPELL_MAGE_RING_OF_FROST_DUMMY) || unit->HasAura(SPELL_MAGE_RING_OF_FROST_FREEZE) || unit->GetExactDist(dest) > outRadius || unit->GetExactDist(dest) < inRadius;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_ring_of_frost_freeze::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

class spell_mage_ring_of_frost_freeze_AuraScript : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_RING_OF_FROST_DUMMY });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            if (GetCaster())
                GetCaster()->CastSpell(GetTarget(), SPELL_MAGE_RING_OF_FROST_DUMMY, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_ring_of_frost_freeze_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 157980 - Supernova
class spell_mage_supernova : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (GetExplTargetUnit() == GetHitUnit())
        {
            uint32 damage = GetHitDamage();
            AddPct(damage, GetEffectInfo(EFFECT_0).CalcValue());
            SetHitDamage(damage);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_mage_supernova::HandleDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Tempest Barrier (spell_mage_tempest_barrier, ids 382289/382290) removed: confirmed Dragonflight
// (patch 10.0.0) content via web search, removed again in patch 12.0.0 - didn't exist in Legion
// 7.3.5 at all. Both ids confirmed completely absent from this build, and the class was never
// bound in the DB, so nothing to unbind.

// 210824 - Touch of the Magi (Aura)
class spell_mage_touch_of_the_magi_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_TOUCH_OF_THE_MAGI_EXPLODE }) && ValidateSpellEffect({ { SPELL_MAGE_TOUCH_OF_THE_MAGI, EFFECT_0 } });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (damageInfo)
        {
            if (damageInfo->GetAttacker() == GetCaster() && damageInfo->GetVictim() == GetTarget())
            {
                // "accumulating $s1% of the damage you deal to the target" - $s1 of the trait (210725)
                int32 pct = sSpellMgr->AssertSpellInfo(SPELL_MAGE_TOUCH_OF_THE_MAGI, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(GetCaster());
                uint32 extra = CalculatePct(damageInfo->GetDamage(), pct);
                if (extra > 0)
                    aurEff->ChangeAmount(aurEff->GetAmount() + extra);
            }
        }
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        int32 amount = aurEff->GetAmount();
        if (!amount || GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_MAGE_TOUCH_OF_THE_MAGI_EXPLODE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, amount));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_mage_touch_of_the_magi_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mage_touch_of_the_magi_aura::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 33395 Water Elemental's Freeze
class spell_mage_water_elemental_freeze : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGE_FINGERS_OF_FROST, SPELL_MAGE_FINGERS_OF_FROST_VISUAL_UI });
    }

    void HandleImprovedFreeze()
    {
        Unit* owner = GetCaster()->GetOwner();
        if (!owner)
            return;

        GrantFingersOfFrost(owner);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_mage_water_elemental_freeze::HandleImprovedFreeze);
    }
};

void AddSC_mage_spell_scripts()
{
    RegisterSpellScript(spell_mage_arcane_barrage);
    RegisterSpellScript(spell_mage_chrono_shift);
    RegisterSpellScript(spell_mage_arcane_barrier);
    RegisterSpellScript(spell_mage_arcane_missiles);
    RegisterSpellScript(spell_mage_arcane_missiles_damage);
    RegisterSpellScript(spell_mage_arcane_missiles_proc);
    RegisterSpellScript(spell_mage_arcane_missiles_charges);
    RegisterSpellScript(spell_mage_arcane_charge_clear);
    RegisterSpellScript(spell_mage_arcane_explosion);
    RegisterSpellScript(spell_mage_blazing_barrier);
    RegisterSpellScript(spell_mage_blazing_soul);
    RegisterAreaTriggerAI(areatrigger_mage_blizzard);
    RegisterSpellScript(spell_mage_blizzard_damage);
    RegisterSpellScript(spell_mage_brain_freeze);
    RegisterSpellScript(spell_mage_burning_determination);
    RegisterSpellAndAuraScriptPair(spell_mage_cauterize, spell_mage_cauterize_AuraScript);
    RegisterSpellScript(spell_mage_chain_reaction);
    RegisterSpellScript(spell_mage_cold_snap);
    RegisterSpellScript(spell_mage_frozen_veins);
    RegisterSpellScript(spell_mage_combustion);
    RegisterSpellScript(spell_mage_comet_storm);
    RegisterSpellScript(spell_mage_comet_storm_damage);
    RegisterSpellScript(spell_mage_cone_of_cold);
    RegisterSpellScript(spell_mage_conjure_refreshment);
    RegisterSpellScript(spell_mage_displacement);
    RegisterSpellScript(spell_mage_fingers_of_frost);
    RegisterSpellScript(spell_mage_firestarter);
    RegisterSpellScript(spell_mage_fire_blast);
    RegisterSpellScript(spell_mage_conflagration);
    RegisterSpellScript(spell_mage_enhanced_pyrotechnics);
    RegisterSpellScript(spell_mage_flame_on);
    RegisterSpellScript(spell_mage_flame_patch);
    RegisterAreaTriggerAI(at_mage_flame_patch);
    RegisterSpellScript(spell_mage_flamestrike);
    RegisterSpellScript(spell_mage_flurry);
    RegisterSpellScript(spell_mage_frostbolt);
    RegisterAreaTriggerAI(at_mage_frozen_orb);
    RegisterSpellScript(spell_mage_frozen_orb);
    RegisterSpellScript(spell_mage_meteor);
    RegisterSpellScript(spell_mage_meteor_damage);
    RegisterAreaTriggerAI(at_mage_meteor_timer);
    RegisterAreaTriggerAI(at_mage_meteor_burn);
    RegisterSpellScript(spell_mage_ice_barrier);
    RegisterSpellScript(spell_mage_ice_block);
    RegisterSpellScriptWithArgs(spell_mage_nova_talent, "spell_mage_ice_nova");
    RegisterSpellScript(spell_mage_chilled_to_the_core);
    RegisterSpellScript(spell_mage_ice_lance);
    RegisterSpellScript(spell_mage_frost_bomb_damage);
    RegisterSpellScript(spell_mage_ice_lance_damage);
    RegisterSpellScript(spell_mage_jouster);
    RegisterSpellScript(spell_mage_jouster_buff);
    RegisterSpellScript(spell_mage_kindling);
    RegisterSpellScript(spell_mage_cinderstorm);
    RegisterSpellScript(spell_mage_ignite);
    RegisterSpellScript(spell_mage_erosion);
    RegisterSpellScript(spell_mage_erosion_timer);
    RegisterSpellScript(spell_mage_frenetic_speed);
    RegisterSpellScript(spell_mage_ice_floes);
    RegisterSpellScript(spell_mage_imp_mana_gems);
    RegisterSpellScript(spell_mage_incanters_flow);
    RegisterSpellScript(spell_mage_living_bomb);
    RegisterSpellScript(spell_mage_living_bomb_explosion);
    RegisterSpellScript(spell_mage_living_bomb_periodic);
    RegisterSpellScript(spell_mage_mirror_image_summon);
    RegisterSpellScript(spell_mage_polymorph_visual);
    RegisterSpellScript(spell_mage_pyroblast);
    RegisterSpellScript(spell_mage_pyroblast_clearcasting_driver);
    RegisterAreaTriggerAI(at_mage_rune_of_power);
    RegisterSpellScript(spell_mage_ray_of_frost_aura);
    RegisterSpellScript(spell_mage_ray_of_frost_buff);
    RegisterSpellScriptWithArgs(spell_mage_unstable_magic, "spell_mage_unstable_magic_arcane_blast");
    RegisterSpellScriptWithArgs(spell_mage_unstable_magic, "spell_mage_unstable_magic_fireball");
    RegisterSpellScriptWithArgs(spell_mage_unstable_magic, "spell_mage_unstable_magic_frostbolt");
    RegisterSpellScript(spell_mage_ring_of_frost);
    RegisterSpellAndAuraScriptPair(spell_mage_ring_of_frost_freeze, spell_mage_ring_of_frost_freeze_AuraScript);
    RegisterSpellScript(spell_mage_supernova);
    RegisterSpellScript(spell_mage_touch_of_the_magi_aura);
    RegisterSpellScript(spell_mage_water_elemental_freeze);
    RegisterAreaTriggerAI(at_mage_arcane_orb);
    RegisterAreaTriggerAI(at_mage_cinderstorm);
    RegisterSpellScript(spell_mage_bone_chilling);
    RegisterSpellScript(spell_mage_bone_chilling_buff);
    RegisterSpellScript(spell_mage_burst_of_cold);
    RegisterSpellScript(spell_mage_cauterizing_blink);
    RegisterSpellScript(spell_mage_chilled_to_the_bone);
    RegisterSpellScript(spell_mage_chilled_to_the_bone_damage);
    RegisterSpellScript(spell_mage_conflagration_flare_up);
    RegisterSpellScript(spell_mage_dampened_magic);
    RegisterSpellScript(spell_mage_deep_shatter);
    RegisterSpellScript(spell_mage_ebonbolt);
    RegisterSpellScript(spell_mage_ebonbolt_damage);
    RegisterSpellScript(spell_mage_evocation);
    RegisterSpellScript(spell_mage_fireball);
    RegisterSpellScriptWithArgs(spell_mage_bone_chilling, "spell_mage_frostbite");
    RegisterSpellScript(spell_mage_glacial_spike);
    RegisterSpellScript(spell_mage_glacial_spike_damage);
    RegisterSpellScript(spell_mage_greater_pyroblast);
    RegisterSpellScript(spell_mage_icicle_damage);
    RegisterSpellScript(spell_mage_icicle_periodic);
    RegisterSpellScript(spell_mage_icicle_storage);
    RegisterSpellScript(spell_mage_mark_of_aluneth);
    RegisterSpellScript(spell_mage_mark_of_aluneth_detonate);
    RegisterSpellScript(spell_mage_mastery_icicles);
    RegisterSpellScript(spell_mage_nether_tempest);
    RegisterSpellScript(spell_mage_nether_tempest_damage);
    RegisterSpellScript(spell_mage_phoenix_reborn);
    RegisterSpellScript(spell_mage_phoenixs_flames);
    RegisterSpellScript(spell_mage_phoenixs_flames_splash);
    RegisterSpellScript(spell_mage_prismatic_cloak);
    RegisterSpellScript(spell_mage_scorched_earth);
    RegisterSpellScript(spell_mage_time_anomaly);
    RegisterSpellScript(spell_mage_warmth_of_the_phoenix);
}
