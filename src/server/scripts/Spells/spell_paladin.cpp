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
 * Scripts for spells with SPELLFAMILY_PALADIN and SPELLFAMILY_GENERIC spells used by paladin players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_pal_".
 */

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "CommonPredicates.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "Group.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Random.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"

enum PaladinSpells
{
    SPELL_PALADIN_ARDENT_DEFENDER                = 31850,
    SPELL_PALADIN_ARDENT_DEFENDER_HEAL           = 66235,
    SPELL_PALADIN_AURA_MASTERY                   = 31821,
    SPELL_PALADIN_AURA_OF_SACRIFICE              = 183416,
    SPELL_PALADIN_AURA_OF_SACRIFICE_ALLY         = 210372,
    SPELL_PALADIN_AURA_OF_SACRIFICE_DAMAGE       = 210380,
    SPELL_PALADIN_AVENGERS_SHIELD                = 31935,
    SPELL_PALADIN_AVENGING_WRATH                 = 31884,
    SPELL_PALADIN_AVENGING_WRATH_HOLY            = 31842,
    SPELL_PALADIN_BEACON_OF_FAITH                = 156910,
    SPELL_PALADIN_BEACON_OF_FAITH_PROC_AURA      = 177173,
    SPELL_PALADIN_BEACON_OF_LIGHT                = 53563,
    SPELL_PALADIN_BEACON_OF_LIGHT_HEAL           = 53652,
    SPELL_PALADIN_BEACON_OF_LIGHT_PROC_AURA      = 53651,
    SPELL_PALADIN_BEACON_OF_VIRTUE               = 200025,
    SPELL_PALADIN_BLADE_OF_JUSTICE               = 184575,
    SPELL_PALADIN_BLESSED_HAMMER                 = 204019,
    SPELL_PALADIN_BLESSING_OF_FREEDOM            = 1044,
    SPELL_PALADIN_BLINDING_LIGHT_EFFECT          = 105421,
    SPELL_PALADIN_CONCENTRACTION_AURA            = 19746,
    SPELL_PALADIN_CONSECRATED_GROUND_PASSIVE     = 204054,
    SPELL_PALADIN_CONSECRATED_HAMMER             = 203785,
    SPELL_PALADIN_CONSECRATED_GROUND_SLOW        = 204242,
    SPELL_PALADIN_CONSECRATION                   = 26573,
    SPELL_PALADIN_CONSECRATION_DAMAGE            = 81297,
    SPELL_PALADIN_CONSECRATION_PROTECTION_AURA   = 188370,
    SPELL_PALADIN_CRUSADER_STRIKE                = 35395,
    SPELL_PALADIN_CRUSADERS_JUDGMENT             = 204023,
    SPELL_PALADIN_DIVINE_HAMMER                  = 198034,
    SPELL_PALADIN_DIVINE_INTERVENTION_HEAL       = 184250,
    SPELL_PALADIN_DIVINE_PURPOSE_HOLY_SHOCK      = 216411,
    SPELL_PALADIN_DIVINE_PURPOSE_LIGHT_OF_DAWN   = 216413,
    SPELL_PALADIN_DIVINE_PURPOSE_TRIGGERED       = 223819,
    SPELL_PALADIN_DIVINE_SHIELD                  = 642,
    SPELL_PALADIN_DIVINE_STEED_HUMAN             = 221883,
    SPELL_PALADIN_DIVINE_STEED_DRAENEI           = 221887,
    SPELL_PALADIN_DIVINE_STEED_BLOODELF          = 221886,
    SPELL_PALADIN_DIVINE_STEED_TAUREN            = 221885,
    SPELL_PALADIN_DIVINE_STORM_DAMAGE            = 224239,
    SPELL_PALADIN_ENDURING_LIGHT                 = 40471,
    SPELL_PALADIN_ENDURING_JUDGEMENT             = 40472,
    SPELL_PALADIN_EYE_FOR_AN_EYE_TRIGGERED       = 205202,
    SPELL_PALADIN_FERVENT_MARTYR_BUFF            = 223316,
    SPELL_PALADIN_FINAL_STAND                    = 204077,
    SPELL_PALADIN_FLASH_OF_LIGHT                 = 19750,
    SPELL_PALADIN_FINAL_STAND_EFFECT             = 204079,
    SPELL_PALADIN_FIRST_AVENGER                  = 203776,
    SPELL_PALADIN_FIST_OF_JUSTICE                = 198054,
    SPELL_PALADIN_FORBEARANCE                    = 25771,
    SPELL_PALADIN_GRAND_CRUSADER_BUFF            = 85416,
    SPELL_PALADIN_GREATER_BLESSING_OF_KINGS      = 203538,
    SPELL_PALADIN_GUARDIAN_OF_ANCIENT_KINGS      = 86659,
    SPELL_PALADIN_HAMMER_OF_JUSTICE              = 853,
    SPELL_PALADIN_HAMMER_OF_THE_RIGHTEOUS        = 53595,
    SPELL_PALADIN_HAMMER_OF_THE_RIGHTEOUS_AOE    = 88263,
    SPELL_PALADIN_HAND_OF_SACRIFICE              = 6940,
    SPELL_PALADIN_HAND_OF_THE_PROTECTOR          = 213652,
    SPELL_PALADIN_HOLY_MENDING                   = 64891,
    SPELL_PALADIN_HOLY_POWER_ARMOR               = 28790,
    SPELL_PALADIN_HOLY_POWER_ATTACK_POWER        = 28791,
    SPELL_PALADIN_HOLY_POWER_SPELL_POWER         = 28793,
    SPELL_PALADIN_HOLY_POWER_MP5                 = 28795,
    SPELL_PALADIN_HOLY_PRISM_AREA_BEAM_VISUAL    = 121551,
    SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY         = 114871,
    SPELL_PALADIN_HOLY_PRISM_TARGET_ENEMY        = 114852,
    SPELL_PALADIN_HOLY_PRISM_TARGET_BEAM_VISUAL  = 114862,
    SPELL_PALADIN_HOLY_SHOCK                     = 20473,
    SPELL_PALADIN_HOLY_SHOCK_DAMAGE              = 25912,
    SPELL_PALADIN_HOLY_SHOCK_HEALING             = 25914,
    SPELL_PALADIN_HOLY_LIGHT                     = 82326,
    SPELL_PALADIN_IMMUNE_SHIELD_MARKER           = 61988, // Serverside
    SPELL_PALADIN_ITEM_HEALING_TRANCE            = 37706,
    SPELL_PALADIN_JUDGMENT                       = 20271,
    SPELL_PALADIN_JUDGMENT_HOLY_R2               = 231644,
    SPELL_PALADIN_JUDGMENT_HOLY_R2_DEBUFF        = 214222,
    SPELL_PALADIN_JUDGMENT_OF_LIGHT_HEAL         = 183811,
    SPELL_PALADIN_JUDGMENT_PROT_R2               = 231657,
    SPELL_PALADIN_JUDGMENT_RET_DEBUFF            = 197277,
    SPELL_PALADIN_JUDGMENT_RET_R3                = 231663,
    SPELL_PALADIN_LIGHT_OF_DAWN                  = 85222,
    SPELL_PALADIN_LIGHT_OF_DAWN_HEAL             = 225311,
    SPELL_PALADIN_LIGHT_HAMMER_COSMETIC          = 122257,
    SPELL_PALADIN_LIGHT_OF_THE_MARTYR            = 183998,
    SPELL_PALADIN_LIGHT_OF_THE_MARTYR_DAMAGE     = 196917,
    SPELL_PALADIN_LIGHT_OF_THE_MARTYR_PASSIVE    = 219562,
    SPELL_PALADIN_LIGHT_OF_THE_PROTECTOR         = 184092,
    SPELL_PALADIN_LIGHT_HAMMER_DAMAGE            = 114919,
    SPELL_PALADIN_LIGHT_HAMMER_HEALING           = 119952,
    SPELL_PALADIN_LIGHT_HAMMER_PERIODIC          = 114918,
    SPELL_PALADIN_MASTERY_DIVINE_JUDGMENT        = 76672,
    SPELL_PALADIN_RETRIBUTION_AURA_DAMAGE        = 204011,
    SPELL_PALADIN_RETRIBUTION_BUFF               = 183436,
    SPELL_PALADIN_RIGHTEOUS_DEFENSE_TAUNT        = 31790,
    SPELL_PALADIN_RIGHTEOUS_VERDICT_AURA         = 238996,
    SPELL_PALADIN_SEAL_OF_RIGHTEOUSNESS          = 25742,
    SPELL_PALADIN_SERAPHIM                       = 152262,
    SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS        = 53600,
    SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS_ARMOR  = 132403,
    SPELL_PALADIN_SHIELD_OF_VENGEANCE_DAMAGE     = 184689,
    SPELL_PALADIN_TEMPLAR_VERDICT_DAMAGE         = 224266,
    SPELL_PALADIN_AEGIS_OF_LIGHT                 = 204150,
    SPELL_PALADIN_AEGIS_OF_LIGHT_BUFF            = 204335,
    SPELL_PALADIN_ASHES_TO_ASHES                 = 179546,
    SPELL_PALADIN_AVENGERS_SHIELD_R2             = 231665,
    SPELL_PALADIN_AVENGING_CRUSADER              = 216331,
    SPELL_PALADIN_AVENGING_CRUSADER_HEAL         = 216371,
    SPELL_PALADIN_AVENGING_CRUSADER_HEAL_SELF    = 216372,
    SPELL_PALADIN_AVENGING_LIGHT_DAMAGE          = 199443,
    SPELL_PALADIN_BEACON_OF_LIGHT_R2             = 231642,
    SPELL_PALADIN_BEACON_OF_LIGHT_MANA_REFUND    = 88852,
    SPELL_PALADIN_BLESSED_HAMMER_DAMAGE          = 204301,
    SPELL_PALADIN_DARKEST_BEFORE_THE_DAWN_BUFF   = 210391,
    SPELL_PALADIN_DEFENDER_OF_TRUTH              = 238097,
    SPELL_PALADIN_DEFENDER_OF_TRUTH_ABSORB       = 240059,
    SPELL_PALADIN_DEVOTION_AURA                  = 183425,
    SPELL_PALADIN_DEVOTION_AURA_BUFF             = 210320,
    SPELL_PALADIN_DIVINE_PUNISHER_ENERGIZE       = 216762,
    SPELL_PALADIN_GREATER_JUDGMENT               = 218178,
    SPELL_PALADIN_HEALING_STORM                  = 193058,
    SPELL_PALADIN_HEALING_STORM_HEAL             = 215257,
    SPELL_PALADIN_JUDGMENT_RET_R2                = 231661,
    SPELL_PALADIN_KNIGHT_OF_THE_SILVER_HAND_BUFF = 211422,
    SPELL_PALADIN_LAWBRINGER                     = 246806,
    SPELL_PALADIN_LAWBRINGER_DEBUFF              = 246807,
    SPELL_PALADIN_LAWBRINGER_DAMAGE              = 246867,
    SPELL_PALADIN_LUMINESCENCE_HEAL              = 199435,
    SPELL_PALADIN_SACRED_DAWN                    = 238132,
    SPELL_PALADIN_SACRED_DAWN_BUFF               = 243174,
    SPELL_PALADIN_SCATTER_THE_SHADOWS            = 209223,
    SPELL_PALADIN_SHIELD_OF_VIRTUE               = 215652,
    SPELL_PALADIN_SHIELD_OF_VIRTUE_SILENCE       = 217824,
    SPELL_PALADIN_TYRS_DELIVERANCE_HEAL          = 200654,
    SPELL_PALADIN_ULTIMATE_SACRIFICE_DAMAGE      = 199450,
    SPELL_PALADIN_WAKE_OF_ASHES_ENERGIZE         = 218001,
    SPELL_PALADIN_WAKE_OF_ASHES_STUN             = 205290,
    SPELL_PALADIN_WORD_OF_GLORY                  = 210191
};

enum PaladinSpellVisualKit
{
    PALADIN_VISUAL_KIT_DIVINE_STORM              = 73892
};

enum PaladinMisc
{
    // minimum time between two enemy counts of Last Defender caused by damage taken
    PALADIN_LAST_DEFENDER_RECOUNT_INTERVAL_MS    = 1000
};

enum PaladinSpellVisual
{
    PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE       = 83731,
    PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE_CRIT  = 83881,
    PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL         = 83732,
    PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL_CRIT    = 83880
};

// Spell scripts also run on partitioned continent maps, where another unit can be owned by a different partition worker
// than the unit the script runs for. Casts, auras applied by casts and damage are guarded by the engine, a direct change of
// another unit is not: the action runs now when the executing thread may touch the unit, and otherwise at the map's serial
// barrier with the unit resolved again by GUID. The action must capture GUIDs only, never pointers.
template <typename Action>
static void RunOnPaladinUnitWhenSafe(Unit* unit, Action&& action)
{
    Map* map = unit->GetMap();
    if (!map->IsUnsafeForCurrentThreadToTouch(unit))
    {
        action(unit);
        return;
    }

    map->AddFarSpellCallback([unitGuid = unit->GetGUID(), action = std::forward<Action>(action)](Map* callbackMap) mutable
    {
        Unit* resolved = ObjectAccessor::GetUnit(callbackMap, unitGuid);
        if (resolved && resolved->IsInWorld())
            action(resolved);
    });
}

// 31850 - Ardent Defender
// EFFECT_0 is a script driven SPELL_AURA_SCHOOL_ABSORB whose base points are the damage reduction percent,
// EFFECT_1 holds the health percent the paladin is brought to by the attack that would otherwise kill him.
class spell_pal_ardent_defender : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_ARDENT_DEFENDER_HEAL, SPELL_PALADIN_DEFENDER_OF_TRUTH_ABSORB })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        // absorb amount is not limited, it is calculated for every hit in HandleAbsorb
        amount = -1;
    }

    // Defender of Truth (238097): "Ardent Defender grants an absorb shield for $s1% of maximum health when it fades."
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            return;

        Unit* target = GetTarget();
        if (AuraEffect const* defenderOfTruth = target->GetAuraEffect(SPELL_PALADIN_DEFENDER_OF_TRUTH, EFFECT_0))
            target->CastSpell(target, SPELL_PALADIN_DEFENDER_OF_TRUTH_ABSORB, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_BASE_POINT0, int32(target->CountPctFromMaxHealth(defenderOfTruth->GetAmount()))));
    }

    void HandleAbsorb(AuraEffect* aurEff, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        uint32 damage = dmgInfo.GetDamage();

        absorbAmount = CalculatePct(damage, GetEffectInfo(EFFECT_0).CalcValue(GetCaster()));
        if (uint64(damage - absorbAmount) < target->GetHealth())
            return;

        // this attack would kill: leave the paladin at the health percent of EFFECT_1 and consume the aura
        uint64 targetHealth = target->CountPctFromMaxHealth(GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));
        if (target->GetHealth() > targetHealth)
            absorbAmount = damage - uint32(target->GetHealth() - targetHealth);
        else
        {
            absorbAmount = damage;
            if (target->GetHealth() < targetHealth)
                target->CastSpell(target, SPELL_PALADIN_ARDENT_DEFENDER_HEAL,
                    CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, int32(targetHealth - target->GetHealth())));
        }

        Remove();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_ardent_defender::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pal_ardent_defender::HandleAbsorb, EFFECT_0);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_ardent_defender::HandleRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 31935 - Avenger's Shield
// First Avenger (203776) boosts the damage dealt to the first target hit.
// EFFECT_1 (interrupt) and EFFECT_2 (silence) only reach the main target, and only belong to Avenger's Shield (Rank 2,
// 231665): "interrupting and silencing the non-Player target".
// Shield of Virtue (215652): "your next Avenger's Shield will interrupt and silence all enemies within $m1 yards of the
// target" (217824).
class spell_pal_avengers_shield : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_FIRST_AVENGER, SPELL_PALADIN_GRAND_CRUSADER_BUFF, SPELL_PALADIN_SHIELD_OF_VIRTUE_SILENCE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool CanSilence(Unit const* target) const
    {
        return target->GetTypeId() != TYPEID_PLAYER && GetCaster()->HasAura(SPELL_PALADIN_AVENGERS_SHIELD_R2);
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (GetExplTargetUnit() != GetHitUnit())
            return;

        if (AuraEffect const* firstAvenger = caster->GetAuraEffect(SPELL_PALADIN_FIRST_AVENGER, EFFECT_0))
        {
            int32 damage = GetHitDamage();
            AddPct(damage, firstAvenger->GetAmount());
            SetHitDamage(damage);
        }

        if (caster->HasAura(SPELL_PALADIN_SHIELD_OF_VIRTUE))
        {
            caster->CastSpell(GetHitUnit(), SPELL_PALADIN_SHIELD_OF_VIRTUE_SILENCE, GetSpell());
            caster->RemoveAurasDueToSpell(SPELL_PALADIN_SHIELD_OF_VIRTUE);
        }
    }

    void HandleInterrupt(SpellEffIndex effIndex)
    {
        if (!CanSilence(GetHitUnit()))
            PreventHitDefaultEffect(effIndex);
    }

    void HandleSilence(SpellEffIndex effIndex)
    {
        if (CanSilence(GetHitUnit()))
            return;

        PreventHitDefaultEffect(effIndex);
        PreventHitAura();
    }

    void RemoveGrandCrusader()
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_PALADIN_GRAND_CRUSADER_BUFF);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_avengers_shield::HandleOnHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectLaunchTarget += SpellEffectFn(spell_pal_avengers_shield::HandleInterrupt, EFFECT_1, SPELL_EFFECT_INTERRUPT_CAST);
        OnEffectHitTarget += SpellEffectFn(spell_pal_avengers_shield::HandleSilence, EFFECT_2, SPELL_EFFECT_APPLY_AURA);
        AfterCast += SpellCastFn(spell_pal_avengers_shield::RemoveGrandCrusader);
    }
};

// 248033 - Awakening (The Topless Tower)
// Light of Dawn has a chance (EFFECT_0) to grant Avenging Wrath for EFFECT_1 seconds.
class spell_pal_awakening : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AVENGING_WRATH_HOLY, SPELL_PALADIN_LIGHT_OF_DAWN })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || spellInfo->Id != SPELL_PALADIN_LIGHT_OF_DAWN)
            return false;

        return roll_chance_i(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Milliseconds extraDuration = 0ms;
        if (AuraEffect const* durationEffect = GetEffect(EFFECT_1))
            extraDuration = Seconds(durationEffect->GetAmount());

        // Holy uses its own Avenging Wrath (31842), 31884 is the Protection/Retribution one
        if (Aura* avengingWrath = GetTarget()->GetAura(SPELL_PALADIN_AVENGING_WRATH_HOLY))
        {
            avengingWrath->SetDuration(avengingWrath->GetDuration() + extraDuration.count());
            avengingWrath->SetMaxDuration(avengingWrath->GetMaxDuration() + extraDuration.count());
        }
        else
            GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_AVENGING_WRATH_HOLY,
                CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD)
                    .SetTriggeringSpell(eventInfo.GetProcSpell())
                    .AddSpellMod(SPELLVALUE_DURATION, extraDuration.count()));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_awakening::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_awakening::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1022 - Blessing of Protection
// 204018 - Blessing of Spellwarding
class spell_pal_blessing_of_protection : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_FORBEARANCE,
            SPELL_PALADIN_IMMUNE_SHIELD_MARKER
        }) && spellInfo->ExcludeTargetAuraSpell == SPELL_PALADIN_IMMUNE_SHIELD_MARKER;
    }

    void TriggerForbearance() const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_FORBEARANCE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_blessing_of_protection::TriggerForbearance);
    }
};

// 115750 - Blinding Light
class spell_pal_blinding_light : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BLINDING_LIGHT_EFFECT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_BLINDING_LIGHT_EFFECT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        // real Blinding Light (115750) EFFECT_0 is SPELL_EFFECT_APPLY_AURA, not DUMMY
        OnEffectHitTarget += SpellEffectFn(spell_pal_blinding_light::HandleDummy, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 26573 - Consecration
// 205228 - Consecration (Retribution talent)
class spell_pal_consecration : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_CONSECRATION_DAMAGE,
            // validate for areatrigger_pal_consecration
            SPELL_PALADIN_CONSECRATION_PROTECTION_AURA,
            SPELL_PALADIN_CONSECRATED_GROUND_PASSIVE,
            SPELL_PALADIN_CONSECRATED_GROUND_SLOW
        });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        // 205228 (Retribution talent) creates its own areatrigger
        if (AreaTrigger* at = GetTarget()->GetAreaTrigger(GetId()))
            GetTarget()->CastSpell(at->GetPosition(), SPELL_PALADIN_CONSECRATION_DAMAGE);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_consecration::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 26573 - Consecration
//  9228 - AreaTriggerId
struct areatrigger_pal_consecration : AreaTriggerAI
{
    areatrigger_pal_consecration(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            // 243597 is also being cast as protection, but CreateObject is not sent, either serverside areatrigger for this aura or unused - also no visual is seen
            if (unit == caster && caster->IsPlayer() && caster->ToPlayer()->GetPrimarySpecialization() == ChrSpecialization::PaladinProtection)
                caster->CastSpell(caster, SPELL_PALADIN_CONSECRATION_PROTECTION_AURA);

            if (caster->IsValidAttackTarget(unit))
                if (caster->HasAura(SPELL_PALADIN_CONSECRATED_GROUND_PASSIVE))
                    caster->CastSpell(unit, SPELL_PALADIN_CONSECRATED_GROUND_SLOW);
        }
    }

    void OnUnitExit(Unit* unit) override
    {
        if (at->GetCasterGuid() == unit->GetGUID())
            unit->RemoveAurasDueToSpell(SPELL_PALADIN_CONSECRATION_PROTECTION_AURA, at->GetCasterGuid());

        unit->RemoveAurasDueToSpell(SPELL_PALADIN_CONSECRATED_GROUND_SLOW, at->GetCasterGuid());
    }
};

// 231895 - Crusade
// Retribution's Avenging Wrath replacement: starts at a small damage/haste bonus and grows by
// 1 stack per Holy Power spent while active. DB2 stores the per-effect amount at 10x scale so it
// can be stacked in fine increments; both modified effects are rescaled down to their real value.
class spell_pal_crusade : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount /= 10;
    }

    void HandleEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return;

        if (Optional<int32> holyPowerCost = procSpell->GetPowerTypeCostAmount(POWER_HOLY_POWER))
            GetAura()->ModStackAmount(*holyPowerCost, AURA_REMOVE_BY_DEFAULT, false);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_crusade::CalculateAmount, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_crusade::CalculateAmount, EFFECT_2, SPELL_AURA_MELEE_SLOW);
        OnEffectProc += AuraEffectProcFn(spell_pal_crusade::HandleEffectProc, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
    }
};

// 196926 - Crusader's Might
// Crusader Strike reduces the cooldown of Holy Shock and Light of Dawn.
class spell_pal_crusader_might : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_HOLY_SHOCK, SPELL_PALADIN_LIGHT_OF_DAWN });
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        SpellHistory* spellHistory = GetTarget()->GetSpellHistory();
        spellHistory->ModifyCooldown(SPELL_PALADIN_HOLY_SHOCK, Milliseconds(aurEff->GetAmount()));
        spellHistory->ModifyCooldown(SPELL_PALADIN_LIGHT_OF_DAWN, Milliseconds(aurEff->GetAmount()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_crusader_might::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 203316 - The Fires of Justice
// The talent is a SPELL_AURA_PROC_TRIGGER_SPELL (209785, the "next Holy Power spender costs 1 less" buff) with its
// own proc chance: this only gates it to Crusader Strike. The buff itself is consumed through its spell_proc row
// (one charge, dropped by the spender that used the cost modifier). The Crusader Strike cooldown reduction is
// EFFECT_1/EFFECT_2 of the talent (charge category modifiers) and needs no script.
class spell_pal_the_fires_of_justice : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_CRUSADER_STRIKE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_PALADIN_CRUSADER_STRIKE;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_the_fires_of_justice::CheckProc);
    }
};

// 223817 - Divine Purpose
// SPELL_AURA_PROC_TRIGGER_SPELL (223819) with its own proc chance in SpellAuraOptions (EFFECT_0 has no base points):
// only restrict it to Holy Power spenders, the engine rolls the chance and triggers the buff.
class spell_pal_divine_purpose : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        return procSpell && procSpell->HasPowerTypeCost(POWER_HOLY_POWER);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_divine_purpose::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 197646 - Divine Purpose (Holy)
// Light of Dawn and Holy Shock have a chance to not start their cooldown and to make their next cast free.
class spell_pal_divine_purpose_holy : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_HOLY_SHOCK,
            SPELL_PALADIN_LIGHT_OF_DAWN,
            SPELL_PALADIN_DIVINE_PURPOSE_HOLY_SHOCK,
            SPELL_PALADIN_DIVINE_PURPOSE_LIGHT_OF_DAWN
        });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_PALADIN_HOLY_SHOCK || spellInfo->Id == SPELL_PALADIN_LIGHT_OF_DAWN);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        Unit* target = GetTarget();
        bool holyShock = eventInfo.GetSpellInfo()->Id == SPELL_PALADIN_HOLY_SHOCK;

        target->CastSpell(target, holyShock ? SPELL_PALADIN_DIVINE_PURPOSE_HOLY_SHOCK : SPELL_PALADIN_DIVINE_PURPOSE_LIGHT_OF_DAWN, aurEff);
        target->GetSpellHistory()->ResetCooldown(holyShock ? SPELL_PALADIN_HOLY_SHOCK : SPELL_PALADIN_LIGHT_OF_DAWN, true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_divine_purpose_holy::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_divine_purpose_holy::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 216860 - Judgement of the Pure
// Gates its own (DB2-driven) effect to only trigger off Judgment.
class spell_pal_judgement_of_the_pure : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_PALADIN_JUDGMENT;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_judgement_of_the_pure::CheckProc);
    }
};

// 152261 - Holy Shield
class spell_pal_holy_shield : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return (eventInfo.GetHitMask() & PROC_HIT_BLOCK) != 0;
    }

    // EFFECT_2 is a script driven absorb (placeholder base points). It must not absorb anything by itself, and it
    // must not be 0 either: an absorb effect whose amount reaches 0 removes its whole aura on the next hit, which
    // would strip this passive talent. -1 keeps the effect and absorbs nothing without a handler.
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_holy_shield::CheckProc);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_holy_shield::CalculateAmount, EFFECT_2, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 204035 - Bastion of Light
class spell_pal_bastion_of_light : public SpellScript
{
    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            caster->GetSpellHistory()->ResetCharges(sSpellMgr->AssertSpellInfo(SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS, DIFFICULTY_NONE)->ChargeCategoryId);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_bastion_of_light::HandleOnHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 213313 - Divine Intervention
// Any attack that would kill the paladin instead leaves him at EFFECT_1 percent health and triggers Divine Shield.
// Cannot occur while Divine Shield is on cooldown or Forbearance is active.
class spell_pal_divine_intervention : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_DIVINE_INTERVENTION_HEAL, SPELL_PALADIN_FORBEARANCE, SPELL_PALADIN_DIVINE_SHIELD })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Absorb(AuraEffect* aurEff, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        if (dmgInfo.GetDamage() < target->GetHealth())
            return;

        if (target->HasAura(SPELL_PALADIN_FORBEARANCE) || target->GetSpellHistory()->HasCooldown(SPELL_PALADIN_DIVINE_SHIELD))
            return;

        // prevent the killing blow
        absorbAmount = dmgInfo.GetDamage();

        // Divine Shield must start its own cooldown (and applies Forbearance from its script), otherwise this could
        // occur again as soon as Forbearance expires
        target->CastSpell(target, SPELL_PALADIN_DIVINE_SHIELD, CastSpellExtraArgs(aurEff)
            .SetTriggerFlags(TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD)));

        uint64 targetHealth = target->CountPctFromMaxHealth(GetEffectInfo(EFFECT_1).CalcValue());
        if (target->GetHealth() < targetHealth)
            target->CastSpell(target, SPELL_PALADIN_DIVINE_INTERVENTION_HEAL,
                CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, int32(targetHealth - target->GetHealth())));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_divine_intervention::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pal_divine_intervention::Absorb, EFFECT_0);
    }
};

// 231832 - Blade of Wrath (proc)
class spell_pal_blade_of_wrath_proc : public AuraScript
{
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        if (Unit* caster = GetCaster())
            caster->GetSpellHistory()->ResetCooldown(SPELL_PALADIN_BLADE_OF_JUSTICE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_blade_of_wrath_proc::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 152262 - Seraphim
// Consumes all available Shield of the Righteous charges to extend Seraphim's own buff duration
// by one full duration per charge spent.
class spell_pal_seraphim : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SERAPHIM, SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS });
    }

    SpellCastResult CheckCast()
    {
        uint32 chargeCategoryId = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS, DIFFICULTY_NONE)->ChargeCategoryId;
        if (!GetCaster()->GetSpellHistory()->HasCharge(chargeCategoryId))
            return SPELL_FAILED_NO_POWER;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        uint32 chargeCategoryId = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS, DIFFICULTY_NONE)->ChargeCategoryId;
        SpellHistory* spellHistory = GetCaster()->GetSpellHistory();

        int32 maxCharges = int32(GetEffectInfo(effIndex).CalcValue());
        int32 usedCharges = 0;
        while (usedCharges < maxCharges && spellHistory->HasCharge(chargeCategoryId))
        {
            spellHistory->ConsumeCharge(chargeCategoryId);
            ++usedCharges;
        }

        if (Aura* seraphimAura = GetCaster()->GetAura(SPELL_PALADIN_SERAPHIM))
            seraphimAura->SetDuration(GetSpellInfo()->GetMaxDuration() * usedCharges);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_pal_seraphim::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_pal_seraphim::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 203538 - Greater Blessing of Kings
// "It absorbs up to $<shield> damage, and will be refreshed to full strength every $t1 sec, even if fully consumed."
// $shield = 2.7 * $SPH. The aura text shows "Absorbs the next ${$w2-1} damage": the absorb effect holds one point more
// than the shield, so it never reaches 0 and the engine never removes the aura when the shield is used up.
class spell_pal_greater_blessing_of_kings : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool Load() override
    {
        Unit* caster = GetCaster();
        return caster && caster->IsPlayer();
    }

    void UpdateShield()
    {
        // the paladin may be out of reach when the shield is refreshed: keep the last known value then
        if (Unit* caster = GetCaster())
            _shield = int32(2.7f * caster->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY));
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        UpdateShield();
        if (AuraEffect* absorb = GetEffect(EFFECT_1))
            absorb->ChangeAmount(_shield + 1);
    }

    void CalculatePeriodicAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        UpdateShield();
        amount = _shield;
    }

    void CalculateAbsorbAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        UpdateShield();
        amount = _shield + 1;
    }

    void Absorb(AuraEffect* aurEff, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = std::min(dmgInfo.GetDamage(), uint32(std::max(aurEff->GetAmount() - 1, 0)));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_greater_blessing_of_kings::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_greater_blessing_of_kings::CalculatePeriodicAmount, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_greater_blessing_of_kings::CalculateAbsorbAmount, EFFECT_1, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pal_greater_blessing_of_kings::Absorb, EFFECT_1);
    }

    int32 _shield = 0;
};

// 183998 - Light of the Martyr
// Heals the target, then deals self-damage equal to a percent (219562 EFFECT_0) of the healing done.
class spell_pal_light_of_the_martyr : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_LIGHT_OF_THE_MARTYR_DAMAGE })
            && ValidateSpellEffect({ { SPELL_PALADIN_LIGHT_OF_THE_MARTYR_PASSIVE, EFFECT_0 } });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        int32 damagePct = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_LIGHT_OF_THE_MARTYR_PASSIVE, GetCastDifficulty())->GetEffect(EFFECT_0).CalcValue(caster);
        int32 dmg = CalculatePct(GetHitHeal(), damagePct);
        if (dmg > 0)
            caster->CastSpell(caster, SPELL_PALADIN_LIGHT_OF_THE_MARTYR_DAMAGE,
                CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()).AddSpellMod(SPELLVALUE_BASE_POINT0, dmg));

        caster->RemoveAurasDueToSpell(SPELL_PALADIN_FERVENT_MARTYR_BUFF);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_light_of_the_martyr::HandleOnHit, EFFECT_0, SPELL_EFFECT_HEAL);
    }
};

// 196923 - Fervent Martyr
// Grants the stacking buff (223316) that spell_pal_light_of_the_martyr above already consumes -
// this file previously had the consuming half but never the granting half. Gates its own
// (DB2-driven, stacking) buff application to only trigger off Holy Light/Flash of Light casts,
// matching this file's established DB2-carries-the-numeric-effect pattern.
class spell_pal_fervent_martyr : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_HOLY_LIGHT, SPELL_PALADIN_FLASH_OF_LIGHT, SPELL_PALADIN_FERVENT_MARTYR_BUFF });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_PALADIN_HOLY_LIGHT || spellInfo->Id == SPELL_PALADIN_FLASH_OF_LIGHT);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_PALADIN_FERVENT_MARTYR_BUFF, true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_fervent_martyr::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_fervent_martyr::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 184092 - Light of the Protector, 213652 - Hand of the Protector
// Heal for a percent (EFFECT_0) of the missing health of the healed unit: the paladin himself for Light of the
// Protector, the friendly target for Hand of the Protector.
class spell_pal_light_of_the_protector : public SpellScript
{
    void HandleLaunchTarget(SpellEffIndex effIndex)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        int64 healthMissing = int64(target->GetMaxHealth()) - int64(target->GetHealth());
        if (healthMissing <= 0)
            return;

        int32 heal = int32(CalculatePct(healthMissing, GetEffectInfo(effIndex).CalcValue(GetCaster())));

        // Scatter the Shadows (209223): "Increases healing done by Light of the Protector by $s1%." (dummy aura)
        if (AuraEffect const* scatterTheShadows = GetCaster()->GetAuraEffect(SPELL_PALADIN_SCATTER_THE_SHADOWS, EFFECT_0))
            AddPct(heal, scatterTheShadows->GetAmount());

        SetEffectValue(heal);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_pal_light_of_the_protector::HandleLaunchTarget, EFFECT_0, SPELL_EFFECT_HEAL);
    }
};

// 85222 - Light of Dawn
// EFFECT_0 selects the allies in the frontal cone (base points = maximum number of targets, "injured allies"),
// the healing itself is 225311, cast on each of them.
class spell_pal_light_of_dawn : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_LIGHT_OF_DAWN_HEAL, SPELL_PALADIN_SACRED_DAWN_BUFF });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Sacred Dawn (238132): "All allies inside your Light of Dawn receive $243174s1% increased healing from your
        // spells": every ally in the cone, not only the injured ones that are healed
        if (GetCaster()->HasAura(SPELL_PALADIN_SACRED_DAWN))
            for (WorldObject* target : targets)
                if (target->ToUnit())
                    _alliesInCone.push_back(target->GetGUID());

        targets.remove_if([](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || unit->IsFullHealth();
        });

        uint32 const maxTargets = uint32(std::max(GetEffectInfo(EFFECT_0).CalcValue(GetCaster()), 0));
        if (targets.size() > maxTargets)
        {
            targets.sort(Trinity::Predicates::HealthPctOrderPred());
            targets.resize(maxTargets);
        }
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_LIGHT_OF_DAWN_HEAL, GetSpell());
    }

    void HandleSacredDawn()
    {
        Unit* caster = GetCaster();
        for (ObjectGuid const& guid : _alliesInCone)
            if (Unit* ally = ObjectAccessor::GetUnit(*caster, guid))
                caster->CastSpell(ally, SPELL_PALADIN_SACRED_DAWN_BUFF, GetSpell());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_light_of_dawn::FilterTargets, EFFECT_0, TARGET_UNIT_CONE_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_light_of_dawn::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_pal_light_of_dawn::HandleSacredDawn);
    }

    GuidVector _alliesInCone;
};

// 198034 - Divine Hammer
class spell_pal_divine_hammer : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        // "Generates $s2 Holy Power."
        GetCaster()->ModifyPower(POWER_HOLY_POWER, GetEffectValue());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_divine_hammer::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 642 - Divine Shield
class spell_pal_divine_shield : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_FINAL_STAND,
            SPELL_PALADIN_FINAL_STAND_EFFECT,
            SPELL_PALADIN_FORBEARANCE,
            SPELL_PALADIN_IMMUNE_SHIELD_MARKER
        }) && spellInfo->ExcludeCasterAuraSpell == SPELL_PALADIN_IMMUNE_SHIELD_MARKER;
    }

    void HandleFinalStand()
    {
        if (GetCaster()->HasAura(SPELL_PALADIN_FINAL_STAND))
            GetCaster()->CastSpell(nullptr, SPELL_PALADIN_FINAL_STAND_EFFECT, true);
    }

    void TriggerForbearance() const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_FORBEARANCE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_divine_shield::HandleFinalStand);
        AfterHit += SpellHitFn(spell_pal_divine_shield::TriggerForbearance);
    }
};

// 190784 - Divine Steed
class spell_pal_divine_steed : public SpellScript
{
    // There is no Dwarf specific steed in this build (276111 was added later): dwarves use the Human charger.
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_DIVINE_STEED_HUMAN,
            SPELL_PALADIN_DIVINE_STEED_DRAENEI,
            SPELL_PALADIN_DIVINE_STEED_BLOODELF,
            SPELL_PALADIN_DIVINE_STEED_TAUREN
        });
    }

    void HandleOnCast()
    {
        Unit* caster = GetCaster();

        uint32 spellId = SPELL_PALADIN_DIVINE_STEED_HUMAN;
        switch (caster->GetRace())
        {
            case RACE_HUMAN:
                spellId = SPELL_PALADIN_DIVINE_STEED_HUMAN;
                break;
            case RACE_DWARF:
                spellId = SPELL_PALADIN_DIVINE_STEED_HUMAN;
                break;
            case RACE_DRAENEI:
            case RACE_LIGHTFORGED_DRAENEI:
                spellId = SPELL_PALADIN_DIVINE_STEED_DRAENEI;
                break;
            case RACE_BLOODELF:
                spellId = SPELL_PALADIN_DIVINE_STEED_BLOODELF;
                break;
            case RACE_TAUREN:
                spellId = SPELL_PALADIN_DIVINE_STEED_TAUREN;
                break;
            default:
                break;
        }

        caster->CastSpell(caster, spellId, true);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_pal_divine_steed::HandleOnCast);
    }
};

// 221883, 221885, 221886, 221887 - Divine Steed (race specific mount auras)
// The mounted speed effect (EFFECT_1) has no base points in client data, the real value ("increasing movement
// speed by $s4%") is carried by the SPELL_EFFECT_SCRIPT_EFFECT at EFFECT_3.
class spell_pal_divine_steed_mount : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = GetEffectInfo(EFFECT_3).CalcValue(GetCaster());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_divine_steed_mount::CalculateAmount, EFFECT_1, SPELL_AURA_MOD_MOUNTED_SPEED_NOT_STACK);
    }
};

// 53385 - Divine Storm
// EFFECT_0 only selects the enemies around the paladin, the damage is dealt by 224239.
// EFFECT_1 selects the allies around the paladin for Healing Storm (193058): "Divine Storm also heals up to $s1 nearby
// allied players for $215257s3."
class spell_pal_divine_storm : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_DIVINE_STORM_DAMAGE, SPELL_PALADIN_HEALING_STORM_HEAL })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void FilterAllies(std::list<WorldObject*>& targets)
    {
        AuraEffect const* healingStorm = GetCaster()->GetAuraEffect(SPELL_PALADIN_HEALING_STORM, EFFECT_0);
        if (!healingStorm)
        {
            targets.clear();
            return;
        }

        targets.remove_if([](WorldObject* target)
        {
            return target->GetTypeId() != TYPEID_PLAYER;
        });

        uint32 const maxTargets = uint32(std::max(healingStorm->GetAmount(), 0));
        if (targets.size() > maxTargets)
        {
            targets.sort(Trinity::Predicates::HealthPctOrderPred());
            targets.resize(maxTargets);
        }
    }

    void HandleHealingStorm(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_HEALING_STORM_HEAL, GetSpell());
    }

    void HandleOnCast()
    {
        if (sSpellVisualKitStore.HasRecord(PALADIN_VISUAL_KIT_DIVINE_STORM))
            GetCaster()->SendPlaySpellVisualKit(PALADIN_VISUAL_KIT_DIVINE_STORM, 0, 0);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_DIVINE_STORM_DAMAGE, GetSpell());
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_pal_divine_storm::HandleOnCast);
        OnEffectHitTarget += SpellEffectFn(spell_pal_divine_storm::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_divine_storm::FilterAllies, EFFECT_1, TARGET_UNIT_SRC_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_divine_storm::HandleHealingStorm, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 205191 - Eye for an Eye
class spell_pal_eye_for_an_eye : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_EYE_FOR_AN_EYE_TRIGGERED });
    }

    void HandleEffectProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        GetTarget()->CastSpell(eventInfo.GetActor(), SPELL_PALADIN_EYE_FOR_AN_EYE_TRIGGERED, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_eye_for_an_eye::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 234299 - Fist of Justice
// "Each Holy Power spent reduces the remaining cooldown on Hammer of Justice by ${$m1/10}.1 sec."
class spell_pal_fist_of_justice : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_HAMMER_OF_JUSTICE });
    }

    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            return procSpell->HasPowerTypeCost(POWER_HOLY_POWER);

        return false;
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        int32 holyPowerSpent = eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_HOLY_POWER).value_or(0);
        if (holyPowerSpent <= 0)
            return;

        // the amount is stored in tenths of a second
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_PALADIN_HAMMER_OF_JUSTICE, -Milliseconds(aurEff->GetAmount() * 100 * holyPowerSpent));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_fist_of_justice::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_fist_of_justice::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 85043 - Grand Crusader
// "When you avoid a melee attack or use Hammer of the Righteous, you have a $h% chance to reset the remaining
// cooldown on Avenger's Shield." Crusader's Judgment (204023) additionally grants a charge of Judgment.
class spell_pal_grand_crusader : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_AVENGERS_SHIELD,
            SPELL_PALADIN_GRAND_CRUSADER_BUFF,
            SPELL_PALADIN_JUDGMENT,
            SPELL_PALADIN_CRUSADERS_JUDGMENT
        });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (GetTarget()->GetTypeId() != TYPEID_PLAYER)
            return false;

        // attack taken: only when it was avoided
        if (eventInfo.GetTypeMask() & TAKEN_HIT_PROC_FLAG_MASK)
            return (eventInfo.GetHitMask() & (PROC_HIT_DODGE | PROC_HIT_PARRY)) != 0;

        // ability used: Hammer of the Righteous, or Blessed Hammer which replaces it
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_PALADIN_HAMMER_OF_THE_RIGHTEOUS || spellInfo->Id == SPELL_PALADIN_BLESSED_HAMMER);
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        Unit* target = GetTarget();
        SpellHistory* spellHistory = target->GetSpellHistory();

        spellHistory->ResetCooldown(SPELL_PALADIN_AVENGERS_SHIELD, true);
        target->CastSpell(target, SPELL_PALADIN_GRAND_CRUSADER_BUFF, aurEff);

        if (target->HasAura(SPELL_PALADIN_CRUSADERS_JUDGMENT))
            spellHistory->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_PALADIN_JUDGMENT, DIFFICULTY_NONE)->ChargeCategoryId);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_grand_crusader::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_grand_crusader::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 54968 - Glyph of Holy Light
class spell_pal_glyph_of_holy_light : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        uint32 const maxTargets = GetSpellInfo()->MaxAffectedTargets;

        if (targets.size() > maxTargets)
        {
            targets.sort(Trinity::Predicates::HealthPctOrderPred());
            targets.resize(maxTargets);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_glyph_of_holy_light::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 53595 - Hammer of the Righteous
struct spell_pal_hammer_of_the_righteous : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_CONSECRATION_PROTECTION_AURA,
            SPELL_PALADIN_CONSECRATED_HAMMER,
            SPELL_PALADIN_HAMMER_OF_THE_RIGHTEOUS_AOE
        });
    }

    void HandleAoEHit(SpellEffIndex /*effIndex*/)
    {
        // the wave of light needs the paladin to stand in his Consecration, unless he has Consecrated Hammer
        // ("... now always gain the benefit of Consecration")
        if (GetCaster()->HasAura(SPELL_PALADIN_CONSECRATION_PROTECTION_AURA) || GetCaster()->HasAura(SPELL_PALADIN_CONSECRATED_HAMMER))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_HAMMER_OF_THE_RIGHTEOUS_AOE);
    }

    void Register() override
    {
        // real Hammer of the Righteous (53595) EFFECT_0 is SPELL_EFFECT_WEAPON_PERCENT_DAMAGE, not SCHOOL_DAMAGE
        OnEffectHitTarget += SpellEffectFn(spell_pal_hammer_of_the_righteous::HandleAoEHit, EFFECT_0, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 6940 - Blessing of Sacrifice
// "... transferring $s1% of damage taken to you for $d, or until transferred damage would cause you to fall below
// $s3% health."
class spell_pal_hand_of_sacrifice : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void Split(AuraEffect* /*aurEff*/, DamageInfo& /*dmgInfo*/, uint32& splitAmount)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (caster->HealthBelowPctDamaged(GetEffectInfo(EFFECT_2).CalcValue(caster), splitAmount))
        {
            splitAmount = 0;
            Remove();
        }
    }

    // EFFECT_1 is a placeholder absorb applied to the paladin (50000000 base points): it must not absorb anything,
    // and -1 (instead of 0) keeps the aura from being removed by the first hit the paladin takes.
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Register() override
    {
        OnEffectSplit += AuraEffectSplitFn(spell_pal_hand_of_sacrifice::Split, EFFECT_0);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_hand_of_sacrifice::CalculateAmount, EFFECT_1, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 54149 - Infusion of Light needs no script: both effects are class mask restricted spell modifiers (Holy Light cast
// time, Flash of Light healing) that the engine applies and consumes. The buff is granted by the passive 53576
// (SPELL_AURA_PROC_TRIGGER_SPELL -> 54149), restricted to Holy Shock critical strikes by its spell_proc row.

// Marks the Judgment casts on the additional targets, see spell_pal_judgment
struct PaladinJudgmentExtraTarget { };

// 20271 - Judgment
// "Judges the target$?s218178[ and up to ${$231661s1+$218178s2} other nearby enemies]?s231661[ and $231661m1 other nearby
// enemy][] ...". The spell has a single target effect without chain targets and both sources of additional targets are
// dummy auras, so the additional targets are judged by separate triggered casts of the same spell.
class spell_pal_judgment : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_JUDGMENT_RET_DEBUFF,
            SPELL_PALADIN_JUDGMENT_HOLY_R2_DEBUFF,
            SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS,
            SPELL_PALADIN_HAMMER_OF_JUSTICE,
            SPELL_PALADIN_LAWBRINGER_DEBUFF,
            SPELL_PALADIN_LAWBRINGER_DAMAGE
        }) && ValidateSpellEffect({ { SPELL_PALADIN_GREATER_JUDGMENT, EFFECT_1 } });
    }

    bool IsExtraTargetCast() const
    {
        return GetSpell()->m_customArg.type() == typeid(PaladinJudgmentExtraTarget);
    }

    // Greater Judgment (218178): "... always deals a critical strike against targets above $s1% health."
    void CalcCritChance(Unit const* victim, float& critChance)
    {
        if (AuraEffect const* greaterJudgment = GetCaster()->GetAuraEffect(SPELL_PALADIN_GREATER_JUDGMENT, EFFECT_0))
            if (victim->HealthAbovePct(greaterJudgment->GetAmount()))
                critChance = 100.0f;
    }

    void JudgeAdditionalTargets(Unit* caster, Unit* mainTarget)
    {
        int32 additionalTargets = 0;
        if (AuraEffect const* judgmentRank2 = caster->GetAuraEffect(SPELL_PALADIN_JUDGMENT_RET_R2, EFFECT_0))
            additionalTargets += judgmentRank2->GetAmount();
        if (AuraEffect const* greaterJudgment = caster->GetAuraEffect(SPELL_PALADIN_GREATER_JUDGMENT, EFFECT_1))
            additionalTargets += greaterJudgment->GetAmount();

        if (additionalTargets <= 0)
            return;

        // "nearby" has no radius in client data: the distance the engine uses for the jumps of a chain spell of the same
        // damage class (Spell::SearchChainTargets)
        float jumpRadius = 10.0f;
        switch (GetSpellInfo()->DmgClass)
        {
            case SPELL_DAMAGE_CLASS_RANGED:
                jumpRadius = 7.5f;
                break;
            case SPELL_DAMAGE_CLASS_MELEE:
                jumpRadius = 5.0f;
                break;
            default:
                break;
        }

        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck checker(mainTarget, caster, jumpRadius);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(mainTarget, enemies, checker);
        Cell::VisitAllObjects(mainTarget, searcher, jumpRadius);

        enemies.remove_if([caster, mainTarget](Unit* enemy)
        {
            return enemy == mainTarget || !caster->IsValidAttackTarget(enemy) || enemy->HasBreakableByDamageCrowdControlAura()
                || !caster->IsWithinLOSInMap(enemy);
        });

        if (enemies.size() > size_t(additionalTargets))
        {
            enemies.sort(Trinity::ObjectDistanceOrderPred(mainTarget));
            enemies.resize(size_t(additionalTargets));
        }

        for (Unit* enemy : enemies)
            caster->CastSpell(enemy, SPELL_PALADIN_JUDGMENT, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .SetTriggeringSpell(GetSpell())
                .SetCustomArg(PaladinJudgmentExtraTarget()));
    }

    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        SpellHistory* spellHistory = caster->GetSpellHistory();

        // Retribution - Mastery: Divine Judgment / Judgment (Rank 3): damage taken from Holy Power spenders
        if (caster->HasSpell(SPELL_PALADIN_MASTERY_DIVINE_JUDGMENT) || caster->HasAura(SPELL_PALADIN_JUDGMENT_RET_R3))
            caster->CastSpell(target, SPELL_PALADIN_JUDGMENT_RET_DEBUFF, GetSpell());

        // Holy - Judgment (Rank 2): damage taken from Crusader Strike and Holy Shock
        if (caster->HasSpell(SPELL_PALADIN_JUDGMENT_HOLY_R2))
            caster->CastSpell(target, SPELL_PALADIN_JUDGMENT_HOLY_R2_DEBUFF, GetSpell());

        // Lawbringer (246806): "Judgment now applies Lawbringer to initial targets hit"
        if (caster->HasAura(SPELL_PALADIN_LAWBRINGER))
            caster->CastSpell(target, SPELL_PALADIN_LAWBRINGER_DEBUFF, GetSpell());

        // everything below happens once per Judgment, not once per target
        if (IsExtraTargetCast())
            return;

        // Protection - Judgment (Rank 2): reduces the remaining cooldown of Shield of the Righteous, twice on a crit
        if (AuraEffect const* judgmentProt = caster->GetAuraEffect(SPELL_PALADIN_JUDGMENT_PROT_R2, EFFECT_0))
        {
            int32 seconds = judgmentProt->GetAmount();
            if (IsHitCrit())
                seconds *= 2;

            uint32 chargeCategoryId = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS, DIFFICULTY_NONE)->ChargeCategoryId;
            spellHistory->ModifyChargeRecoveryTime(chargeCategoryId, -Seconds(seconds));
        }

        // Fist of Justice (198054): Judgment reduces the remaining cooldown on Hammer of Justice
        if (AuraEffect const* fistOfJustice = caster->GetAuraEffect(SPELL_PALADIN_FIST_OF_JUSTICE, EFFECT_0))
            spellHistory->ModifyCooldown(SPELL_PALADIN_HAMMER_OF_JUSTICE, -Seconds(fistOfJustice->GetAmount()));

        JudgeAdditionalTargets(caster, target);
    }

    // Lawbringer (246806): "Casting Judgment causes all enemies with your Lawbringer effect to suffer $216527s1% of their
    // total health in Holy damage." The targets are picked by spell_pal_lawbringer_damage.
    void HandleLawbringer()
    {
        if (!IsExtraTargetCast() && GetCaster()->HasAura(SPELL_PALADIN_LAWBRINGER))
            GetCaster()->CastSpell(GetCaster(), SPELL_PALADIN_LAWBRINGER_DAMAGE, GetSpell());
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_pal_judgment::CalcCritChance);
        OnHit += SpellHitFn(spell_pal_judgment::HandleOnHit);
        AfterCast += SpellCastFn(spell_pal_judgment::HandleLawbringer);
    }
};

// 246867 - Lawbringer (damage)
// Selected around the paladin: only the enemies carrying his Lawbringer (246807) suffer EFFECT_0 percent of their
// total health.
class spell_pal_lawbringer_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_LAWBRINGER_DEBUFF });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        ObjectGuid casterGuid = GetCaster()->GetGUID();
        targets.remove_if([casterGuid](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || !unit->HasAura(SPELL_PALADIN_LAWBRINGER_DEBUFF, casterGuid);
        });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        SetHitDamage(int32(GetHitUnit()->CountPctFromMaxHealth(GetEffectValue())));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_lawbringer_damage::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_lawbringer_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 183778 - Judgment of Light
// Gates its own (DB2-driven) triggered effect to only apply the 196941 debuff off Judgment casts.
class spell_pal_judgment_of_light : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_PALADIN_JUDGMENT;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_judgment_of_light::CheckProc);
    }
};

// 196941 - Judgment of Light (debuff applied to the judged target)
// "... causing the next $196941N successful attacks against the target to heal the attacker for $183811s1."
// The heal is cast by the attacker on himself with the paladin as original caster, so it scales with the paladin.
class spell_pal_judgment_of_light_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_JUDGMENT_OF_LIGHT_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Unit* attacker = eventInfo.GetActor();
        return attacker && attacker != GetTarget();
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        // the default trigger would make the judged enemy the caster of the heal
        PreventDefaultAction();

        Unit* attacker = eventInfo.GetActor();
        attacker->CastSpell(attacker, SPELL_PALADIN_JUDGMENT_OF_LIGHT_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .OriginalCaster = GetCasterGUID()
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_judgment_of_light_proc::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_judgment_of_light_proc::HandleEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 215661 - Justicar's Vengeance
class spell_pal_justicars_vengeance : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (victim->HasUnitState(UNIT_STATE_STUNNED))
            AddPct(pctMod, GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_pal_justicars_vengeance::HandleDamage);
    }
};

// 114165 - Holy Prism
class spell_pal_holy_prism : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY, SPELL_PALADIN_HOLY_PRISM_TARGET_ENEMY, SPELL_PALADIN_HOLY_PRISM_TARGET_BEAM_VISUAL });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (GetCaster()->IsFriendlyTo(GetHitUnit()))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY, true);
        else
            GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_HOLY_PRISM_TARGET_ENEMY , true);

        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_HOLY_PRISM_TARGET_BEAM_VISUAL, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_prism::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 114852 - Holy Prism (Damage)
// 114871 - Holy Prism (Heal)
class spell_pal_holy_prism_selector : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY, SPELL_PALADIN_HOLY_PRISM_AREA_BEAM_VISUAL });
    }

    void SaveTargetGuid(SpellEffIndex /*effIndex*/)
    {
        _targetGUID = GetHitUnit()->GetGUID();
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        uint8 const maxTargets = 5;

        if (targets.size() > maxTargets)
        {
            if (GetSpellInfo()->Id == SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY)
            {
                targets.sort(Trinity::Predicates::HealthPctOrderPred());
                targets.resize(maxTargets);
            }
            else
                Trinity::Containers::RandomResize(targets, maxTargets);
        }

        _sharedTargets = targets;
    }

    void ShareTargets(std::list<WorldObject*>& targets)
    {
        targets = _sharedTargets;
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* initialTarget = ObjectAccessor::GetUnit(*GetCaster(), _targetGUID))
            initialTarget->CastSpell(GetHitUnit(), SPELL_PALADIN_HOLY_PRISM_AREA_BEAM_VISUAL, true);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_PALADIN_HOLY_PRISM_TARGET_ENEMY)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_holy_prism_selector::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
        else if (m_scriptSpellId == SPELL_PALADIN_HOLY_PRISM_TARGET_ALLY)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_holy_prism_selector::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);

        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_holy_prism_selector::ShareTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ENTRY);

        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_prism_selector::SaveTargetGuid, EFFECT_0, SPELL_EFFECT_ANY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_prism_selector::HandleScript, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }

private:
    std::list<WorldObject*> _sharedTargets;
    ObjectGuid _targetGUID;
};

// 20473 - Holy Shock
class spell_pal_holy_shock : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_HOLY_SHOCK,
            SPELL_PALADIN_HOLY_SHOCK_HEALING,
            SPELL_PALADIN_HOLY_SHOCK_DAMAGE
        });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();

        if (Unit* target = GetExplTargetUnit())
        {
            if (!caster->IsFriendlyTo(target))
            {
                if (!caster->IsValidAttackTarget(target))
                    return SPELL_FAILED_BAD_TARGETS;

                if (!caster->isInFront(target))
                    return SPELL_FAILED_UNIT_NOT_INFRONT;
            }
        }
        else
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        if (Unit* unitTarget = GetHitUnit())
        {
            if (caster->IsFriendlyTo(unitTarget))
                caster->CastSpell(unitTarget, SPELL_PALADIN_HOLY_SHOCK_HEALING, GetSpell());
            else
                caster->CastSpell(unitTarget, SPELL_PALADIN_HOLY_SHOCK_DAMAGE, GetSpell());
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_pal_holy_shock::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_shock::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 25912 - Holy Shock
// FIXME: PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE/_CRIT (83731/83881) are confirmed absent from
// this build's SpellVisual.db2 (spot-checked 83731), so Validate() always fails and this
// purely-cosmetic hit-visual script never attaches - not present in either reference core to
// cross-check real ids against, and SpellVisual.db2 has no name field to search by. Real Holy
// Shock damage/healing is unaffected (handled elsewhere); only the crit-specific visual effect is
// missing. Left unresolved rather than guess at replacement visual kit ids.
class spell_pal_holy_shock_damage_visual : public SpellScript
{
    bool Validate(SpellInfo const*) override
    {
        return sSpellVisualStore.HasRecord(PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE)
            && sSpellVisualStore.HasRecord(PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE_CRIT);
    }

    void PlayVisual()
    {
        GetCaster()->SendPlaySpellVisual(GetHitUnit(), IsHitCrit() ? PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE_CRIT : PALADIN_VISUAL_SPELL_HOLY_SHOCK_DAMAGE, 0, 0, 0.0f, false);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_holy_shock_damage_visual::PlayVisual);
    }
};

// 25914 - Holy Shock
// FIXME: same issue as spell_pal_holy_shock_damage_visual above - PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL/_CRIT
// (83732/83880) need verified replacement SpellVisual ids for this build.
class spell_pal_holy_shock_heal_visual : public SpellScript
{
    bool Validate(SpellInfo const*) override
    {
        return sSpellVisualStore.HasRecord(PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL)
            && sSpellVisualStore.HasRecord(PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL_CRIT);
    }

    void PlayVisual()
    {
        GetCaster()->SendPlaySpellVisual(GetHitUnit(), IsHitCrit() ? PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL_CRIT : PALADIN_VISUAL_SPELL_HOLY_SHOCK_HEAL, 0, 0, 0.0f, false);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_holy_shock_heal_visual::PlayVisual);
    }
};

// 25912 - Holy Shock (damage)
// 25914 - Holy Shock (heal)
// "Holy Shock has double the normal critical strike chance."
class spell_pal_holy_shock_crit : public SpellScript
{
    void CalcCritChance(Unit const* /*victim*/, float& critChance)
    {
        critChance *= 2.0f;
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_pal_holy_shock_crit::CalcCritChance);
    }
};

// 210220 - Holy Wrath
// "Deals $s3% of your missing health in Holy damage to $s2 nearby enemies, up to ${$s3*$s5/100}% of your maximum
// health. Deals $s4% of missing health against enemy players."
class spell_pal_holy_wrath : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 } });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        int64 healthMissing = int64(caster->GetMaxHealth()) - int64(caster->GetHealth());
        if (healthMissing <= 0)
        {
            SetHitDamage(0);
            return;
        }

        int32 missingHealthPct = GetEffectInfo(EFFECT_2).CalcValue(caster);
        int32 maxHealthPct = missingHealthPct * GetEffectInfo(EFFECT_4).CalcValue(caster) / 100;

        SpellEffIndex pctEffect = target->GetTypeId() == TYPEID_PLAYER ? EFFECT_3 : EFFECT_2;
        int64 damage = CalculatePct(healthMissing, GetEffectInfo(pctEffect).CalcValue(caster));
        int64 maxDamage = CalculatePct(int64(caster->GetMaxHealth()), maxHealthPct);

        SetHitDamage(int32(std::min(damage, maxDamage)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_holy_wrath::HandleOnHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 37705 - Healing Discount
class spell_pal_item_healing_discount : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_ITEM_HEALING_TRANCE });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_ITEM_HEALING_TRANCE, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_item_healing_discount::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 40470 - Paladin Tier 6 Trinket
class spell_pal_item_t6_trinket : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_ENDURING_LIGHT,
            SPELL_PALADIN_ENDURING_JUDGEMENT
        });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return;

        uint32 spellId;
        int32 chance;

        // Holy Light & Flash of Light
        if (spellInfo->SpellFamilyFlags[0] & 0xC0000000)
        {
            spellId = SPELL_PALADIN_ENDURING_LIGHT;
            chance = 15;
        }
        // Judgements
        else if (spellInfo->SpellFamilyFlags[0] & 0x00800000)
        {
            spellId = SPELL_PALADIN_ENDURING_JUDGEMENT;
            chance = 50;
        }
        else
            return;

        if (roll_chance_i(chance))
            eventInfo.GetActor()->CastSpell(eventInfo.GetProcTarget(), spellId, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_item_t6_trinket::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 633 - Lay on Hands
// 471195 - Lay on Hands (from 387791 - Empyreal Ward)
class spell_pal_lay_on_hands : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_FORBEARANCE })
            && spellInfo->ExcludeTargetAuraSpell == SPELL_PALADIN_IMMUNE_SHIELD_MARKER;
    }

    void TriggerForbearance() const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_FORBEARANCE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pal_lay_on_hands::TriggerForbearance);
    }
};

// Returns the unit carrying the single target beacon (Beacon of Light or Beacon of Faith) cast by this paladin
static Unit* GetPaladinBeaconTarget(Unit const* paladin, uint32 beaconSpellId)
{
    for (Aura* aura : paladin->GetSingleCastAuras())
    {
        if (aura->GetId() != beaconSpellId)
            continue;

        std::vector<AuraApplication*> applications;
        aura->GetApplicationVector(applications);
        return applications.empty() ? nullptr : applications.front()->GetTarget();
    }

    return nullptr;
}

// The heal copied to a beacon never transfers again, and Light of the Martyr "does not cause your Beacon of Light
// to be healed".
static bool CanPaladinHealTransferToBeacon(ProcEventInfo const& eventInfo)
{
    SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
    if (!eventInfo.GetActionTarget() || !spellInfo)
        return false;

    return spellInfo->Id != SPELL_PALADIN_BEACON_OF_LIGHT_HEAL && spellInfo->Id != SPELL_PALADIN_LIGHT_OF_THE_MARTYR;
}

// 53651 - Light's Beacon - Beacon of Light, Beacon of Virtue
class spell_pal_light_s_beacon : public AuraScript
{
public:
    // Beacon of Virtue has no single target aura to look up: its cast hands over the units it was applied to
    void SetVirtueTargets(GuidVector&& targets)
    {
        _virtueTargets = std::move(targets);
    }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BEACON_OF_LIGHT, SPELL_PALADIN_BEACON_OF_LIGHT_HEAL, SPELL_PALADIN_LIGHT_OF_THE_MARTYR })
            && ValidateSpellEffect({ { SPELL_PALADIN_BEACON_OF_FAITH, EFFECT_3 }, { SPELL_PALADIN_BEACON_OF_VIRTUE, EFFECT_2 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return CanPaladinHealTransferToBeacon(eventInfo);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        HealInfo* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal())
            return;

        Unit* paladin = GetTarget();
        Unit* healTarget = eventInfo.GetActionTarget();

        if (Unit* beaconTarget = GetPaladinBeaconTarget(paladin, SPELL_PALADIN_BEACON_OF_LIGHT))
        {
            if (beaconTarget == healTarget)
                return;

            int32 pct = aurEff->GetAmount();
            // Beacon of Faith: "Your heals will now heal both of your Beacons, but at $s4% reduced effectiveness."
            if (GetPaladinBeaconTarget(paladin, SPELL_PALADIN_BEACON_OF_FAITH))
            {
                SpellInfo const* beaconOfFaith = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_BEACON_OF_FAITH, GetCastDifficulty());
                pct = CalculatePct(pct, 100 - beaconOfFaith->GetEffect(EFFECT_3).CalcValue(paladin));
            }

            paladin->CastSpell(beaconTarget, SPELL_PALADIN_BEACON_OF_LIGHT_HEAL,
                CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, int32(CalculatePct(healInfo->GetHeal(), pct))));
            return;
        }

        if (_virtueTargets.empty())
            return;

        // Beacon of Virtue: "Your heals will heal all of them for $s3% of the amount healed."
        int32 virtuePct = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_BEACON_OF_VIRTUE, GetCastDifficulty())->GetEffect(EFFECT_2).CalcValue(paladin);
        int32 heal = int32(CalculatePct(healInfo->GetHeal(), virtuePct));
        for (ObjectGuid const& guid : _virtueTargets)
        {
            if (guid == healTarget->GetGUID())
                continue;

            if (Unit* beaconTarget = ObjectAccessor::GetUnit(*paladin, guid))
                paladin->CastSpell(beaconTarget, SPELL_PALADIN_BEACON_OF_LIGHT_HEAL, CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, heal));
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_light_s_beacon::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_light_s_beacon::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    GuidVector _virtueTargets;
};

// 177173 - Light's Beacon - Beacon of Faith
// Same heal copy as Light's Beacon above, for the unit carrying Beacon of Faith. Beacon of Faith mimics Beacon of
// Light (its transfer percent) and both beacons are healed at $156910s4% reduced effectiveness.
class spell_pal_beacon_of_faith_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BEACON_OF_LIGHT_HEAL, SPELL_PALADIN_LIGHT_OF_THE_MARTYR })
            && ValidateSpellEffect({ { SPELL_PALADIN_BEACON_OF_FAITH, EFFECT_3 }, { SPELL_PALADIN_BEACON_OF_LIGHT_PROC_AURA, EFFECT_0 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return CanPaladinHealTransferToBeacon(eventInfo);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        HealInfo* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal())
            return;

        Unit* paladin = GetTarget();
        Unit* beaconTarget = GetPaladinBeaconTarget(paladin, SPELL_PALADIN_BEACON_OF_FAITH);
        if (!beaconTarget || beaconTarget == eventInfo.GetActionTarget())
            return;

        int32 pct = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_BEACON_OF_LIGHT_PROC_AURA, GetCastDifficulty())->GetEffect(EFFECT_0).CalcValue(paladin);
        pct = CalculatePct(pct, 100 - sSpellMgr->AssertSpellInfo(SPELL_PALADIN_BEACON_OF_FAITH, GetCastDifficulty())->GetEffect(EFFECT_3).CalcValue(paladin));

        paladin->CastSpell(beaconTarget, SPELL_PALADIN_BEACON_OF_LIGHT_HEAL,
            CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, int32(CalculatePct(healInfo->GetHeal(), pct))));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_beacon_of_faith_proc::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_beacon_of_faith_proc::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 53563 - Beacon of Light, 156910 - Beacon of Faith
// Prevents a paladin from placing his Beacon of Light and his Beacon of Faith on the same target.
class spell_pal_beacon_of_light : public SpellScript
{
    SpellCastResult CheckCast()
    {
        Unit* target = GetExplTargetUnit();
        if (!target)
            return SPELL_FAILED_DONT_REPORT;

        uint32 otherBeacon = GetSpellInfo()->Id == SPELL_PALADIN_BEACON_OF_LIGHT ? SPELL_PALADIN_BEACON_OF_FAITH : SPELL_PALADIN_BEACON_OF_LIGHT;
        if (target->HasAura(otherBeacon, GetCaster()->GetGUID()))
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_pal_beacon_of_light::CheckCast);
    }
};

// 53563 - Beacon of Light, 156910 - Beacon of Faith, 200025 - Beacon of Virtue
// Applies/removes the correct heal-echo proc aura depending on which Beacon spell was cast.
class spell_pal_beacon_of_light_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BEACON_OF_LIGHT_PROC_AURA, SPELL_PALADIN_BEACON_OF_FAITH_PROC_AURA });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (GetSpellInfo()->Id == SPELL_PALADIN_BEACON_OF_LIGHT || GetSpellInfo()->Id == SPELL_PALADIN_BEACON_OF_VIRTUE)
            caster->CastSpell(caster, SPELL_PALADIN_BEACON_OF_LIGHT_PROC_AURA, true);
        else
            caster->CastSpell(caster, SPELL_PALADIN_BEACON_OF_FAITH_PROC_AURA, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (GetSpellInfo()->Id == SPELL_PALADIN_BEACON_OF_LIGHT || GetSpellInfo()->Id == SPELL_PALADIN_BEACON_OF_VIRTUE)
            caster->RemoveAura(SPELL_PALADIN_BEACON_OF_LIGHT_PROC_AURA);
        else
            caster->RemoveAura(SPELL_PALADIN_BEACON_OF_FAITH_PROC_AURA);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_pal_beacon_of_light_aura::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_pal_beacon_of_light_aura::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 200025 - Beacon of Virtue
// "Apply a Beacon of Light to your target and $s2 injured allies within $A2 yards": limits the area effects (both
// have the same implicit targets and are selected together) to the most injured allies and tells Light's Beacon who
// carries a beacon.
class spell_pal_beacon_of_virtue : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BEACON_OF_LIGHT_PROC_AURA })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* explicitTarget = GetExplTargetUnit();
        bool hasExplicitTarget = false;

        targets.remove_if([&](WorldObject* target)
        {
            if (target == explicitTarget)
            {
                hasExplicitTarget = true;
                return true;
            }

            Unit* unit = target->ToUnit();
            return !unit || unit->IsFullHealth();
        });

        uint32 const maxTargets = uint32(std::max(GetEffectInfo(EFFECT_1).CalcValue(GetCaster()), 0));
        if (targets.size() > maxTargets)
        {
            targets.sort(Trinity::Predicates::HealthPctOrderPred());
            targets.resize(maxTargets);
        }

        if (hasExplicitTarget)
            targets.push_front(explicitTarget);
    }

    void RememberTarget()
    {
        _beaconTargets.push_back(GetHitUnit()->GetGUID());
    }

    void StoreTargets()
    {
        if (Aura* lightsBeacon = GetCaster()->GetAura(SPELL_PALADIN_BEACON_OF_LIGHT_PROC_AURA, GetCaster()->GetGUID()))
            if (spell_pal_light_s_beacon* script = lightsBeacon->GetScript<spell_pal_light_s_beacon>())
                script->SetVirtueTargets(std::move(_beaconTargets));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_beacon_of_virtue::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_beacon_of_virtue::FilterTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ALLY);
        AfterHit += SpellHitFn(spell_pal_beacon_of_virtue::RememberTarget);
        AfterCast += SpellCastFn(spell_pal_beacon_of_virtue::StoreTargets);
    }

    GuidVector _beaconTargets;
};

// 122773 - Light's Hammer
class spell_pal_light_hammer_init_summon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_LIGHT_HAMMER_COSMETIC,
            SPELL_PALADIN_LIGHT_HAMMER_PERIODIC
        });
    }

    void InitSummon()
    {
         for (SpellLogEffectGenericVictimParams const& summonedObject : GetSpell()->GetExecuteLogEffectTargets(SPELL_EFFECT_SUMMON, &SpellLogEffect::GenericVictimTargets))
         {
             if (Unit* hammer = ObjectAccessor::GetUnit(*GetCaster(), summonedObject.Victim))
             {
                 hammer->CastSpell(hammer, SPELL_PALADIN_LIGHT_HAMMER_COSMETIC,
                     CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetTriggeringSpell(GetSpell()));
                 hammer->CastSpell(hammer, SPELL_PALADIN_LIGHT_HAMMER_PERIODIC,
                     CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetTriggeringSpell(GetSpell()));
             }
         }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_light_hammer_init_summon::InitSummon);
    }
};

// 114918 - Light's Hammer (Periodic)
class spell_pal_light_hammer_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PALADIN_LIGHT_HAMMER_HEALING,
            SPELL_PALADIN_LIGHT_HAMMER_DAMAGE
        });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* lightHammer = GetTarget();
        if (Unit* originalCaster = lightHammer->GetOwner())
        {
            originalCaster->CastSpell(lightHammer->GetPosition(), SPELL_PALADIN_LIGHT_HAMMER_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
            originalCaster->CastSpell(lightHammer->GetPosition(), SPELL_PALADIN_LIGHT_HAMMER_HEALING, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_light_hammer_periodic::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 204074 - Righteous Protector
// "Shield of the Righteous reduces the remaining cooldown on Light of the Protector and Avenging Wrath by $s1 sec."
class spell_pal_righteous_protector : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS,
            SPELL_PALADIN_AVENGING_WRATH,
            SPELL_PALADIN_LIGHT_OF_THE_PROTECTOR,
            SPELL_PALADIN_HAND_OF_THE_PROTECTOR
        });
    }

    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS;
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        Seconds reduction = Seconds(aurEff->GetAmount());
        SpellHistory* spellHistory = GetTarget()->GetSpellHistory();

        // Light of the Protector, its talent replacement Hand of the Protector and Avenging Wrath all recover as charges
        for (uint32 spellId : { SPELL_PALADIN_LIGHT_OF_THE_PROTECTOR, SPELL_PALADIN_HAND_OF_THE_PROTECTOR, SPELL_PALADIN_AVENGING_WRATH })
            if (uint32 chargeCategoryId = sSpellMgr->AssertSpellInfo(spellId, DIFFICULTY_NONE)->ChargeCategoryId)
                spellHistory->ModifyChargeRecoveryTime(chargeCategoryId, -reduction);

        spellHistory->ModifyCooldown(SPELL_PALADIN_AVENGING_WRATH, -reduction);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_righteous_protector::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_righteous_protector::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 238062 - Righteous Verdict
// "Your Holy Power spending abilities increase the damage of your next Blade of Justice by $s1%."
// The buff (238996) has no base points of its own, the value comes from this aura.
class spell_pal_righteous_verdict : public AuraScript
{
    bool Validate(SpellInfo const* /*spellEntry*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_RIGHTEOUS_VERDICT_AURA });
    }

    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            return procSpell->HasPowerTypeCost(POWER_HOLY_POWER);

        return false;
    }

    void HandleEffectProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
    {
        procInfo.GetActor()->CastSpell(procInfo.GetActor(), SPELL_PALADIN_RIGHTEOUS_VERDICT_AURA,
            CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, aurEff->GetAmount()));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_righteous_verdict::CheckEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_pal_righteous_verdict::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 85804 - Selfless Healer
class spell_pal_selfless_healer : public AuraScript
{
    bool CheckEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            return procSpell->HasPowerTypeCost(POWER_HOLY_POWER);

        return false;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_selfless_healer::CheckEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 53600 - Shield of the Righteous
class spell_pal_shield_of_the_righteous : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS_ARMOR });
    }

    void HandleArmor()
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_PALADIN_SHIELD_OF_THE_RIGHTEOUS_ARMOR, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pal_shield_of_the_righteous::HandleArmor);
    }
};

// 184662 - Shield of Vengeance
// "Creates a barrier of holy light that absorbs ${$AP*$s2} damage for $d. When the barrier is consumed, all damage
// absorbed is dealt as Holy damage divided across all enemies within $184689A1 yds."
class spell_pal_shield_of_vengeance : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_SHIELD_OF_VENGEANCE_DAMAGE }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;

        amount = int32(GetUnitOwner()->GetTotalAttackPowerValue(BASE_ATTACK) * GetEffectInfo(EFFECT_1).CalcValue());
        if (Player const* player = GetUnitOwner()->ToPlayer())
            AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));

        _initialAmount = amount;
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        int32 absorbed = _initialAmount - std::max(aurEff->GetAmount(), 0);
        if (absorbed <= 0)
            return;

        GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_SHIELD_OF_VENGEANCE_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, absorbed));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_shield_of_vengeance::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectRemove += AuraEffectRemoveFn(spell_pal_shield_of_vengeance::HandleRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }

    int32 _initialAmount = 0;
};

// 184689 - Shield of Vengeance (damage)
// The absorbed damage is divided across all enemies hit.
class spell_pal_shield_of_vengeance_damage : public SpellScript
{
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = int32(targets.size());
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (_targetCount > 1)
            SetHitDamage(GetHitDamage() / _targetCount);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_shield_of_vengeance_damage::CountTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_shield_of_vengeance_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    int32 _targetCount = 0;
};

// 183416 - Aura of Sacrifice (EFFECT_4)
// The passive carries a script driven SPELL_AURA_SCHOOL_ABSORB with placeholder base points. Left alone the effect is a
// real absorb shield (50000000 damage on the paladin). -1 makes it absorb nothing and never expire.
class spell_pal_scripted_absorb : public AuraScript
{
public:
    explicit spell_pal_scripted_absorb(SpellEffIndex effIndex) : _effIndex(effIndex) { }

private:
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, _effIndex } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_scripted_absorb::CalculateAmount, _effIndex, SPELL_AURA_SCHOOL_ABSORB);
    }

    SpellEffIndex _effIndex;
};

// 183416 - Aura of Sacrifice
// 6777 - AreaTrigger Create Properties
// Real 183416 EFFECT_0 (confirmed via build-pinned 7.3.5.26972 SpellEffect.db2) is
// SPELL_AURA_AREA_TRIGGER with EffectMiscValue_0 = 6777 - a native engine-handled aura type
// (AuraEffect::HandleCreateAreaTrigger, SpellAuraEffects.cpp) that spawns a personal AreaTrigger
// bound to the caster with zero AuraScript involvement; no periodic-tick effect exists anywhere
// on this spell (all 5 real effects have EffectAuraPeriod = 0), so the previous
// OnEffectPeriodic/PERIODIC_DUMMY-based "scan for nearby allies" approach could never fire
// regardless of index - it wasn't a simple hook rebind, the whole mechanic needed to move to the
// AreaTrigger's own OnUnitEnter/OnUnitExit. DestinyCore/AshamaneCore (byte-identical to each
// other here) independently confirm the same enter/exit + same-raid-check shape, though both use
// a made-up "custom" AreaTrigger id (100102) rather than this build's real MiscValue (6777).
// The radius is the base value of 183416 EFFECT_1 ("allies within $s2 yds", 10): see the
// areatrigger_create_properties row.
struct areatrigger_pal_aura_of_sacrifice : AreaTriggerAI
{
    areatrigger_pal_aura_of_sacrifice(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || caster == unit || !caster->IsPlayer() || !unit->IsPlayer())
            return;

        if (caster->ToPlayer()->IsInSameRaidWith(unit->ToPlayer()))
            caster->CastSpell(unit, SPELL_PALADIN_AURA_OF_SACRIFICE_ALLY, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_PALADIN_AURA_OF_SACRIFICE_ALLY, at->GetCasterGuid());
    }
};

// 210372 - Aura of Sacrifice (ally redirect-absorb buff)
// Redirects a percentage of damage taken by the ally back onto the paladin as damage, gated
// on the paladin's own health being above the talent's own threshold - both percentages read
// from Aura of Sacrifice's (183416) own DB2 effect data rather than hardcoded.
class spell_pal_aura_of_sacrifice_ally : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AURA_OF_SACRIFICE, SPELL_PALADIN_AURA_OF_SACRIFICE_DAMAGE });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->IsAlive())
        {
            absorbAmount = 0;
            return;
        }

        SpellInfo const* auraOfSacrificeInfo = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_AURA_OF_SACRIFICE, GetCastDifficulty());

        if (caster->GetHealthPct() < auraOfSacrificeInfo->GetEffect(EFFECT_2).CalcValue(caster))
        {
            absorbAmount = 0;
            return;
        }

        absorbAmount = CalculatePct(dmgInfo.GetDamage(), auraOfSacrificeInfo->GetEffect(EFFECT_0).CalcValue(caster));
        GetTarget()->CastSpell(caster, SPELL_PALADIN_AURA_OF_SACRIFICE_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, int32(absorbAmount)));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_aura_of_sacrifice_ally::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pal_aura_of_sacrifice_ally::Absorb, EFFECT_0);
    }
};

// 85256 - Templar's Verdict
class spell_pal_templar_s_verdict : public SpellScript
{
    bool Validate(SpellInfo const* /*spellEntry*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_TEMPLAR_VERDICT_DAMAGE });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_TEMPLAR_VERDICT_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_templar_s_verdict::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 210191 - Word of Glory
// "Heal yourself and up to $s2 friendly targets within $A1 yards for $s1."
// The spell has no MaxTargets in SpellTargetRestrictions: the limit is the base value of EFFECT_1.
class spell_pal_word_of_glory : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        bool hasCaster = false;

        targets.remove_if([&](WorldObject* target)
        {
            if (target == caster)
            {
                hasCaster = true;
                return true;
            }

            return !target->ToUnit();
        });

        uint32 const maxTargets = uint32(std::max(GetEffectInfo(EFFECT_1).CalcValue(caster), 0));
        if (targets.size() > maxTargets)
        {
            targets.sort(Trinity::Predicates::HealthPctOrderPred());
            targets.resize(maxTargets);
        }

        if (hasCaster)
            targets.push_front(caster);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_word_of_glory::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 28789 - Holy Power
class spell_pal_t3_6p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_PALADIN_HOLY_POWER_ARMOR,
            SPELL_PALADIN_HOLY_POWER_ATTACK_POWER,
            SPELL_PALADIN_HOLY_POWER_SPELL_POWER,
            SPELL_PALADIN_HOLY_POWER_MP5
        });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        uint32 spellId;
        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetProcTarget();

        switch (target->GetClass())
        {
            case CLASS_PALADIN:
            case CLASS_PRIEST:
            case CLASS_SHAMAN:
            case CLASS_DRUID:
                spellId = SPELL_PALADIN_HOLY_POWER_MP5;
                break;
            case CLASS_MAGE:
            case CLASS_WARLOCK:
                spellId = SPELL_PALADIN_HOLY_POWER_SPELL_POWER;
                break;
            case CLASS_HUNTER:
            case CLASS_ROGUE:
                spellId = SPELL_PALADIN_HOLY_POWER_ATTACK_POWER;
                break;
            case CLASS_WARRIOR:
                spellId = SPELL_PALADIN_HOLY_POWER_ARMOR;
                break;
            default:
                return;
        }

        caster->CastSpell(target, spellId, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_t3_6p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 64890 - Item - Paladin T8 Holy 2P Bonus
class spell_pal_t8_2p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_HOLY_MENDING });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        HealInfo* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal())
            return;

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetProcTarget();

        SpellInfo const* spellInfo = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_HOLY_MENDING, GetCastDifficulty());
        int32 amount = CalculatePct(static_cast<int32>(healInfo->GetHeal()), aurEff->GetAmount());

        ASSERT(spellInfo->GetMaxTicks() > 0);
        amount /= spellInfo->GetMaxTicks();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(amount);
        caster->CastSpell(target, SPELL_PALADIN_HOLY_MENDING, args);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pal_t8_2p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 217020 - Zeal
// The chain to additional targets is the stacking aura of EFFECT_3 (chain target modifier):
// "Each jump deals $s6% less damage."
class spell_pal_zeal : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_5 } });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        int32 damage = GetHitDamage();
        int32 reductionPct = GetEffectInfo(EFFECT_5).CalcValue(GetCaster());
        for (uint32 i = 0; i < _jumps; ++i)
            ApplyPct(damage, 100 - reductionPct);

        SetHitDamage(damage);
        ++_jumps;
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_zeal::HandleHit, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }

    uint32 _jumps = 0;
};

// 210291 - Aura of Mercy
// "Restores health to $210291s2 injured allies ... While Aura Mastery is active, heals all allies in the aura."
class spell_pal_aura_of_mercy : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AURA_MASTERY }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (GetCaster()->HasAura(SPELL_PALADIN_AURA_MASTERY))
            return;

        targets.remove_if([](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || unit->IsFullHealth();
        });

        uint32 const maxTargets = uint32(std::max(GetEffectInfo(EFFECT_1).CalcValue(GetCaster()), 0));
        if (targets.size() > maxTargets)
        {
            targets.sort(Trinity::Predicates::HealthPctOrderPred());
            targets.resize(maxTargets);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_aura_of_mercy::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 203797 - Retribution Aura
// "... an aura that deals $204011s1 Holy damage when melee attacked." The damage is cast by the attacked unit with
// the paladin as original caster.
class spell_pal_retribution_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_RETRIBUTION_AURA_DAMAGE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (!(eventInfo.GetTypeMask() & (PROC_FLAG_TAKE_MELEE_SWING | PROC_FLAG_TAKE_MELEE_ABILITY)))
            return false;

        Unit* attacker = eventInfo.GetActor();
        return attacker && attacker != GetTarget();
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        GetTarget()->CastSpell(eventInfo.GetActor(), SPELL_PALADIN_RETRIBUTION_AURA_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .OriginalCaster = GetCasterGUID()
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_retribution_aura::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_retribution_aura::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 183435 - Retribution
// "When any party or raid member within $a1 yards dies, you gain $183436s1% increased damage done and $183436s2%
// reduced damage taken." The area aura sits on every ally in range, the paladin is its caster.
class spell_pal_retribution : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_RETRIBUTION_BUFF });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (!(eventInfo.GetTypeMask() & PROC_FLAG_DEATH))
            return false;

        // the death of an ally, not of the paladin himself
        return GetTarget()->GetGUID() != GetCasterGUID();
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_PALADIN_RETRIBUTION_BUFF, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_retribution::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_retribution::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 203791 - Last Defender
// "Each enemy within $s1 yards reduces the damage that you take and increases the damage that you deal by $s2%. This
// effect has diminishing returns."
// EFFECT_3 is the script driven absorb for the damage taken, EFFECT_4 (SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, no base
// points) carries the damage dealt. The enemies are counted by the script on every heartbeat and, at most once per
// second, when damage is taken, so the talent does not depend on its areatrigger (EFFECT_2).
// The diminishing returns are not in client data: each enemy is applied multiplicatively (1 - (1 - $s2%)^enemies).
class spell_pal_last_defender : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 } });
    }

    void CountEnemies()
    {
        Unit* target = GetUnitOwner();
        if (!target->IsInWorld())
            return;

        _lastCountTime = GameTime::GetGameTimeMS();

        float range = float(GetEffectInfo(EFFECT_0).CalcValue(target));

        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck checker(target, target, range);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(target, enemies, checker);
        Cell::VisitAllObjects(target, searcher, range);

        // enemies only: neutral creatures count once they fight the paladin
        int32 enemyCount = int32(std::count_if(enemies.begin(), enemies.end(), [target](Unit const* enemy)
        {
            return target->IsValidAttackTarget(enemy) && (target->IsHostileTo(enemy) || enemy->IsInCombatWith(target));
        }));

        float perEnemy = float(GetEffectInfo(EFFECT_1).CalcValue(target)) / 100.0f;
        _bonusPct = (1.0f - std::pow(1.0f - perEnemy, float(enemyCount))) * 100.0f;

        if (AuraEffect* damageDone = GetEffect(EFFECT_4))
            if (damageDone->GetAmount() != int32(_bonusPct))
                damageDone->ChangeAmount(int32(_bonusPct));
    }

    void CalculateAbsorbAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        // the absorb is calculated for every hit, see spell_pal_holy_shield for the reason behind -1
        amount = -1;
    }

    void CalculateDamageDone(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = int32(_bonusPct);
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        CountEnemies();
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        if (getMSTimeDiff(_lastCountTime, GameTime::GetGameTimeMS()) >= PALADIN_LAST_DEFENDER_RECOUNT_INTERVAL_MS)
            CountEnemies();

        absorbAmount = uint32(CalculatePct(float(dmgInfo.GetDamage()), _bonusPct));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_last_defender::CalculateAbsorbAmount, EFFECT_3, SPELL_AURA_SCHOOL_ABSORB);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_last_defender::CalculateDamageDone, EFFECT_4, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
        AfterEffectApply += AuraEffectApplyFn(spell_pal_last_defender::HandleApply, EFFECT_4, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pal_last_defender::HandleAbsorb, EFFECT_3);
        OnHeartbeat += AuraHeartbeatFn(spell_pal_last_defender::CountEnemies);
    }

    float _bonusPct = 0.0f;
    uint32 _lastCountTime = 0;
};

// 229976 - Blessed Hammer (passive of the talent)
// "... causing them to deal $204301s2% less damage to you on their next auto attack." EFFECT_0 is the script driven
// absorb that takes that share off the next auto attack of an enemy carrying the paladin's Blessed Hammer (204301),
// which is then used up.
class spell_pal_blessed_hammer_absorb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_BLESSED_HAMMER_DAMAGE, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        // see spell_pal_holy_shield for the reason behind -1
        amount = -1;
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* attacker = dmgInfo.GetAttacker();
        if (!attacker || dmgInfo.GetSpellInfo() || dmgInfo.GetDamageType() != DIRECT_DAMAGE)
            return;

        ObjectGuid paladinGuid = GetTarget()->GetGUID();
        AuraEffect const* weakened = attacker->GetAuraEffect(SPELL_PALADIN_BLESSED_HAMMER_DAMAGE, EFFECT_1, paladinGuid);
        if (!weakened)
            return;

        absorbAmount = CalculatePct(dmgInfo.GetDamage(), weakened->GetAmount());

        RunOnPaladinUnitWhenSafe(attacker, [paladinGuid](Unit* unit)
        {
            unit->RemoveAurasDueToSpell(SPELL_PALADIN_BLESSED_HAMMER_DAMAGE, paladinGuid);
        });
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_blessed_hammer_absorb::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pal_blessed_hammer_absorb::HandleAbsorb, EFFECT_0);
    }
};

// 204019 - Blessed Hammer
// 6006 - AreaTrigger Create Properties
// "Throws a Blessed Hammer that spirals outward, dealing $204301s1 Holy damage to enemies that it hits". The hammer hits
// what enters its sphere. Its spiral movement is not in the reference data: it stays where it was thrown.
struct areatrigger_pal_blessed_hammer : AreaTriggerAI
{
    areatrigger_pal_blessed_hammer(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (caster && caster->IsValidAttackTarget(unit))
            caster->CastSpell(unit, SPELL_PALADIN_BLESSED_HAMMER_DAMAGE, true);
    }
};

// 183425 - Devotion Aura
// "Allies within $s2 yards take $s1% reduced damage, split over the number of allies in the aura. While Aura Mastery is
// active, all affected allies gain the full damage reduction." The reduction is 210320, with the share as its value.
// The talent is an areatrigger aura (EFFECT_0) whose shape is not in the reference data, so the allies are looked up
// from the paladin instead: when the talent is applied and on every heartbeat. An ally that left the aura drops the
// buff on its own heartbeat (spell_pal_devotion_aura_buff).
class spell_pal_devotion_aura : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_DEVOTION_AURA_BUFF, SPELL_PALADIN_AURA_MASTERY })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void UpdateAllies()
    {
        Unit* paladin = GetUnitOwner();
        if (!paladin->IsInWorld())
            return;

        float radius = float(GetEffectInfo(EFFECT_1).CalcValue(paladin));

        std::list<Unit*> allies;
        Trinity::AnyGroupedUnitInObjectRangeCheck checker(paladin, paladin, radius, true, true, false, false);
        Trinity::UnitListSearcher<Trinity::AnyGroupedUnitInObjectRangeCheck> searcher(paladin, allies, checker);
        Cell::VisitAllObjects(paladin, searcher, radius);
        if (allies.empty())
            return;

        int32 reduction = GetEffectInfo(EFFECT_0).CalcValue(paladin);
        if (!paladin->HasAura(SPELL_PALADIN_AURA_MASTERY))
            reduction = int32(std::lround(float(reduction) / float(allies.size())));

        ObjectGuid paladinGuid = paladin->GetGUID();
        for (Unit* ally : allies)
        {
            AuraEffect const* current = ally->GetAuraEffect(SPELL_PALADIN_DEVOTION_AURA_BUFF, EFFECT_0, paladinGuid);
            if (current && current->GetAmount() == reduction)
                continue;

            paladin->CastSpell(ally, SPELL_PALADIN_DEVOTION_AURA_BUFF,
                CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, reduction));
        }
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        UpdateAllies();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pal_devotion_aura::HandleApply, EFFECT_0, SPELL_AURA_AREA_TRIGGER, AURA_EFFECT_HANDLE_REAL);
        OnHeartbeat += AuraHeartbeatFn(spell_pal_devotion_aura::UpdateAllies);
    }
};

// 210320 - Devotion Aura (damage reduction on the allies in the aura)
class spell_pal_devotion_aura_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_DEVOTION_AURA, EFFECT_1 } });
    }

    void HandleHeartbeat()
    {
        Unit* paladin = GetCaster();
        if (paladin && paladin->IsAlive() && paladin->HasAura(SPELL_PALADIN_DEVOTION_AURA))
        {
            float radius = float(sSpellMgr->AssertSpellInfo(SPELL_PALADIN_DEVOTION_AURA, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(paladin));
            if (paladin == GetUnitOwner() || (GetUnitOwner()->IsWithinDist(paladin, radius, false) && GetUnitOwner()->IsInRaidWith(paladin)))
                return;
        }

        Remove();
    }

    void Register() override
    {
        OnHeartbeat += AuraHeartbeatFn(spell_pal_devotion_aura_buff::HandleHeartbeat);
    }
};

// 204150 - Aegis of Light
// "Channels an Aegis of Light that protects you and all allies standing within 10 yards behind you for $d, reducing
// all damage taken by $s1%." The reduction is 204335. The talent is an areatrigger aura whose shape is not in the
// reference data: the allies behind the paladin are picked when the channel starts (the paladin cannot move or turn
// while channeling) and again on a heartbeat, and lose the reduction when the channel ends.
class spell_pal_aegis_of_light : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AEGIS_OF_LIGHT_BUFF });
    }

    void ProtectAllies()
    {
        Unit* paladin = GetUnitOwner();
        if (!paladin->IsInWorld())
            return;

        std::list<Unit*> allies;
        Trinity::AnyGroupedUnitInObjectRangeCheck checker(paladin, paladin, AEGIS_OF_LIGHT_RANGE, true, true, false, false);
        Trinity::UnitListSearcher<Trinity::AnyGroupedUnitInObjectRangeCheck> searcher(paladin, allies, checker);
        Cell::VisitAllObjects(paladin, searcher, AEGIS_OF_LIGHT_RANGE);

        ObjectGuid paladinGuid = paladin->GetGUID();
        for (Unit* ally : allies)
        {
            if (ally != paladin && !paladin->isInBack(ally))
                continue;

            if (ally->HasAura(SPELL_PALADIN_AEGIS_OF_LIGHT_BUFF, paladinGuid))
                continue;

            paladin->CastSpell(ally, SPELL_PALADIN_AEGIS_OF_LIGHT_BUFF, true);
            _protected.insert(ally->GetGUID());
        }
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        ProtectAllies();
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* paladin = GetTarget();
        ObjectGuid paladinGuid = paladin->GetGUID();
        for (ObjectGuid const& guid : _protected)
        {
            if (Unit* ally = ObjectAccessor::GetUnit(*paladin, guid))
            {
                RunOnPaladinUnitWhenSafe(ally, [paladinGuid](Unit* unit)
                {
                    unit->RemoveAurasDueToSpell(SPELL_PALADIN_AEGIS_OF_LIGHT_BUFF, paladinGuid);
                });
            }
        }

        _protected.clear();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pal_aegis_of_light::HandleApply, EFFECT_0, SPELL_AURA_AREA_TRIGGER, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pal_aegis_of_light::HandleRemove, EFFECT_0, SPELL_AURA_AREA_TRIGGER, AURA_EFFECT_HANDLE_REAL);
        OnHeartbeat += AuraHeartbeatFn(spell_pal_aegis_of_light::ProtectAllies);
    }

    // "within 10 yards behind you": the distance is only in the tooltip text
    static constexpr float AEGIS_OF_LIGHT_RANGE = 10.0f;

    GuidUnorderedSet _protected;
};

// 204335 - Aegis of Light (damage reduction on the protected allies)
// Has no duration of its own: an ally the paladin could not reach when his channel ended drops it here.
class spell_pal_aegis_of_light_buff : public AuraScript
{
    void HandleHeartbeat()
    {
        Unit* paladin = GetCaster();
        if (!paladin || !paladin->HasAura(SPELL_PALADIN_AEGIS_OF_LIGHT))
            Remove();
    }

    void Register() override
    {
        OnHeartbeat += AuraHeartbeatFn(spell_pal_aegis_of_light_buff::HandleHeartbeat);
    }
};

// 199448 - Blessing of Sacrifice (Ultimate Sacrifice, 199452)
// "Your Blessing of Sacrifice now transfers $m2% of all damage to you into a damage over time effect". EFFECT_0 holds
// the percent, EFFECT_2 is the script driven absorb on the ally, the damage over time on the paladin is 199450. Damage
// transferred while it is still running is added to what is left of it.
class spell_pal_ultimate_sacrifice : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_ULTIMATE_SACRIFICE_DAMAGE }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        // see spell_pal_holy_shield for the reason behind -1
        amount = -1;
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* paladin = GetCaster();
        if (!paladin || !paladin->IsAlive() || paladin == GetTarget())
            return;

        uint32 const ticks = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_ULTIMATE_SACRIFICE_DAMAGE, GetCastDifficulty())->GetMaxTicks();
        if (!ticks)
            return;

        absorbAmount = CalculatePct(dmgInfo.GetDamage(), GetEffectInfo(EFFECT_0).CalcValue(paladin));
        if (!absorbAmount)
            return;

        int64 total = int64(absorbAmount);
        if (AuraEffect const* running = paladin->GetAuraEffect(SPELL_PALADIN_ULTIMATE_SACRIFICE_DAMAGE, EFFECT_0, paladin->GetGUID()))
            total += int64(running->GetAmount()) * int64(running->GetRemainingTicks());

        int32 perTick = int32(std::min<int64>(total / int64(ticks), std::numeric_limits<int32>::max()));
        paladin->CastSpell(paladin, SPELL_PALADIN_ULTIMATE_SACRIFICE_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, perTick));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pal_ultimate_sacrifice::CalculateAmount, EFFECT_2, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pal_ultimate_sacrifice::HandleAbsorb, EFFECT_2);
    }
};

// 19750 - Flash of Light, 82326 - Holy Light
// Beacon of Light (Rank 2, 231642): "Your Flash of Light and Holy Light on your Beacon of Light target will refund
// $88852s1% of their Mana cost." Beacon of Faith mimics Beacon of Light, Beacon of Virtue names the refund itself.
class spell_pal_beacon_mana_refund : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_BEACON_OF_LIGHT, SPELL_PALADIN_BEACON_OF_FAITH, SPELL_PALADIN_BEACON_OF_VIRTUE })
            && ValidateSpellEffect({ { SPELL_PALADIN_BEACON_OF_LIGHT_MANA_REFUND, EFFECT_0 } });
    }

    void HandleHeal(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster->HasAura(SPELL_PALADIN_BEACON_OF_LIGHT_R2))
            return;

        ObjectGuid casterGuid = caster->GetGUID();
        if (!target->HasAura(SPELL_PALADIN_BEACON_OF_LIGHT, casterGuid) && !target->HasAura(SPELL_PALADIN_BEACON_OF_FAITH, casterGuid)
            && !target->HasAura(SPELL_PALADIN_BEACON_OF_VIRTUE, casterGuid))
            return;

        int32 manaCost = GetSpell()->GetPowerTypeCostAmount(POWER_MANA).value_or(0);
        int32 refundPct = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_BEACON_OF_LIGHT_MANA_REFUND, GetCastDifficulty())->GetEffect(EFFECT_0).CalcValue(caster);
        int32 refund = CalculatePct(manaCost, refundPct);
        if (refund > 0)
            caster->CastSpell(caster, SPELL_PALADIN_BEACON_OF_LIGHT_MANA_REFUND,
                CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()).AddSpellMod(SPELLVALUE_BASE_POINT0, refund));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_beacon_mana_refund::HandleHeal, EFFECT_0, SPELL_EFFECT_HEAL);
    }
};

// 205273 - Wake of Ashes
// "Demon and Undead enemies are stunned for $205290d if struck by the Wake of Ashes."
// Ashes to Ashes (179546): "Wake of Ashes also generates $218001s1 Holy Power and causes all enemies hit to burn":
// the periodic damage of EFFECT_2 belongs to that trait only.
class spell_pal_wake_of_ashes : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_WAKE_OF_ASHES_STUN, SPELL_PALADIN_WAKE_OF_ASHES_ENERGIZE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (GetHitUnit()->GetCreatureTypeMask() & CREATURE_TYPEMASK_DEMON_OR_UNDEAD)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_WAKE_OF_ASHES_STUN, GetSpell());
    }

    void HandlePeriodicDamage(SpellEffIndex effIndex)
    {
        if (!GetCaster()->HasAura(SPELL_PALADIN_ASHES_TO_ASHES))
            PreventHitDefaultEffect(effIndex);
    }

    void HandleAfterCast()
    {
        if (GetCaster()->HasAura(SPELL_PALADIN_ASHES_TO_ASHES))
            GetCaster()->CastSpell(GetCaster(), SPELL_PALADIN_WAKE_OF_ASHES_ENERGIZE, GetSpell());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_wake_of_ashes::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectHitTarget += SpellEffectFn(spell_pal_wake_of_ashes::HandlePeriodicDamage, EFFECT_2, SPELL_EFFECT_APPLY_AURA);
        AfterCast += SpellCastFn(spell_pal_wake_of_ashes::HandleAfterCast);
    }
};

// 210256 - Blessing of Sanctuary
// "Instantly removes all stun, silence, fear and horror effects from the friendly target" (EFFECT_0), the other
// effects shorten the duration of the same four mechanics.
class spell_pal_blessing_of_sanctuary : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->RemoveAurasWithMechanic((1 << MECHANIC_STUN) | (1 << MECHANIC_SILENCE) | (1 << MECHANIC_FEAR) | (1 << MECHANIC_HORROR));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pal_blessing_of_sanctuary::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 210378 - Darkest before the Dawn
// "Every $t1 sec the healing done by your next Light of Dawn is increased by $m1%. ... This effect does not occur
// while Light of Dawn is on cooldown."
class spell_pal_darkest_before_the_dawn : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_DARKEST_BEFORE_THE_DAWN_BUFF, SPELL_PALADIN_LIGHT_OF_DAWN });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        if (!target->GetSpellHistory()->HasCooldown(SPELL_PALADIN_LIGHT_OF_DAWN))
            target->CastSpell(target, SPELL_PALADIN_DARKEST_BEFORE_THE_DAWN_BUFF, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pal_darkest_before_the_dawn::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 199428 - Luminescence
// "When you are healed by an ally, all nearby allies within $199435A1 yards are also healed for $m1% of the amount."
class spell_pal_luminescence : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_LUMINESCENCE_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetEffectiveHeal())
            return false;

        if (eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_PALADIN_LUMINESCENCE_HEAL)
            return false;

        return eventInfo.GetActor() && eventInfo.GetActor() != GetTarget();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        int32 heal = int32(CalculatePct(eventInfo.GetHealInfo()->GetEffectiveHeal(), aurEff->GetAmount()));
        if (heal > 0)
            GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_LUMINESCENCE_HEAL, CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, heal));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_luminescence::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_luminescence::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 199435 - Luminescence (heal)
// The paladin was healed already: only the allies around him receive the share.
class spell_pal_luminescence_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove(GetCaster());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_luminescence_heal::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 199441 - Avenging Light
// "When you heal with Holy Light, all enemies within $199443A1 yards of the target take Holy damage equal to $m1% of
// the amount healed."
class spell_pal_avenging_light : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AVENGING_LIGHT_DAMAGE, SPELL_PALADIN_HOLY_LIGHT });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        return healInfo && healInfo->GetEffectiveHeal() && eventInfo.GetProcTarget()
            && eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_PALADIN_HOLY_LIGHT;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        int32 damage = int32(CalculatePct(eventInfo.GetHealInfo()->GetEffectiveHeal(), aurEff->GetAmount()));
        if (damage > 0)
            GetTarget()->CastSpell(eventInfo.GetProcTarget(), SPELL_PALADIN_AVENGING_LIGHT_DAMAGE,
                CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, damage));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_avenging_light::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_avenging_light::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 216331 - Avenging Crusader
// "... when you deal damage with those abilities [Crusader Strike, Judgment], you and the nearest $m2 injured allies
// will be healed for $m1% of the damage done." 216372 heals the paladin, 216371 the allies.
class spell_pal_avenging_crusader : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_AVENGING_CRUSADER_HEAL, SPELL_PALADIN_AVENGING_CRUSADER_HEAL_SELF,
            SPELL_PALADIN_CRUSADER_STRIKE, SPELL_PALADIN_JUDGMENT });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!damageInfo || !damageInfo->GetDamage() || !spellInfo)
            return false;

        return spellInfo->Id == SPELL_PALADIN_CRUSADER_STRIKE || spellInfo->Id == SPELL_PALADIN_JUDGMENT;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        int32 heal = int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()));
        if (heal <= 0)
            return;

        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_PALADIN_AVENGING_CRUSADER_HEAL_SELF, CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, heal));
        target->CastSpell(target, SPELL_PALADIN_AVENGING_CRUSADER_HEAL, CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, heal));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_avenging_crusader::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_avenging_crusader::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 216371 - Avenging Crusader (heal of the allies)
// "the nearest $216331m2 injured allies": the paladin himself is healed by 216372.
class spell_pal_avenging_crusader_heal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PALADIN_AVENGING_CRUSADER, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || unit == caster || unit->IsFullHealth();
        });

        int32 maxTargets = sSpellMgr->AssertSpellInfo(SPELL_PALADIN_AVENGING_CRUSADER, GetCastDifficulty())->GetEffect(EFFECT_1).CalcValue(caster);
        if (targets.size() > size_t(std::max(maxTargets, 0)))
        {
            targets.sort(Trinity::ObjectDistanceOrderPred(caster));
            targets.resize(size_t(std::max(maxTargets, 0)));
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_avenging_crusader_heal::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 204914 - Divine Punisher
// "Casting two consecutive Judgments on the same enemy will generate $216762m1 Holy Power."
class spell_pal_divine_punisher : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_DIVINE_PUNISHER_ENERGIZE, SPELL_PALADIN_JUDGMENT });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetProcTarget() && eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_PALADIN_JUDGMENT;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        ObjectGuid targetGuid = eventInfo.GetProcTarget()->GetGUID();
        if (targetGuid != _lastJudgedTarget)
        {
            _lastJudgedTarget = targetGuid;
            return;
        }

        _lastJudgedTarget.Clear();
        GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_DIVINE_PUNISHER_ENERGIZE, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_divine_punisher::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_divine_punisher::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    ObjectGuid _lastJudgedTarget;
};

// 200302 - Knight of the Silver Hand
// "After Judgment strikes an enemy, all damage you take for the next $211422d is reduced by $s1%."
class spell_pal_knight_of_the_silver_hand : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_KNIGHT_OF_THE_SILVER_HAND_BUFF, SPELL_PALADIN_JUDGMENT });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_PALADIN_JUDGMENT;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_KNIGHT_OF_THE_SILVER_HAND_BUFF,
            CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, aurEff->GetAmount()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_knight_of_the_silver_hand::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pal_knight_of_the_silver_hand::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 200482 - Second Sunrise
// "Light of Dawn has a $s1% chance to cast a second time for no additional mana cost." The effect is a
// SPELL_AURA_PROC_TRIGGER_SPELL without a triggered spell.
class spell_pal_second_sunrise : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_LIGHT_OF_DAWN });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        if (!eventInfo.GetSpellInfo() || eventInfo.GetSpellInfo()->Id != SPELL_PALADIN_LIGHT_OF_DAWN)
            return false;

        return roll_chance_i(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_PALADIN_LIGHT_OF_DAWN, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pal_second_sunrise::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
        OnEffectProc += AuraEffectProcFn(spell_pal_second_sunrise::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 200653 - Tyr's Deliverance (target selection of the periodic 200652)
// "... healing an injured ally within $200653A1 yds for $200654s1 every $t sec."
class spell_pal_tyrs_deliverance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PALADIN_TYRS_DELIVERANCE_HEAL });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || unit->IsFullHealth();
        });

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PALADIN_TYRS_DELIVERANCE_HEAL, GetSpell());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pal_tyrs_deliverance::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_pal_tyrs_deliverance::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Passives whose proc belongs to one ability (or to an ability and the talent replacing it) but that carry no class
// mask in client data to say so:
// 209341 - Painful Truths (Ardent Defender), 209539 - Light of the Titans (Light / Hand of the Protector),
// 209474 - Tyr's Enforcer (Avenger's Shield), 238133 - Blessed Stalwart (Judgment), 200373 - Vindicator (Avenging
// Wrath), 200430 - Protection of Tyr (Aura Mastery), 216855 - Guarded by the Light (Flash of Light)
class spell_pal_proc_from_ability : public AuraScript
{
public:
    explicit spell_pal_proc_from_ability(uint32 spellId, uint32 replacementSpellId) : _spellId(spellId), _replacementSpellId(replacementSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _spellId }) && (!_replacementSpellId || ValidateSpellInfo({ _replacementSpellId }));
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == _spellId || (_replacementSpellId && spellInfo->Id == _replacementSpellId));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pal_proc_from_ability::CheckProc);
    }

    uint32 _spellId;
    uint32 _replacementSpellId;
};

void AddSC_paladin_spell_scripts()
{
    RegisterSpellScript(spell_pal_ardent_defender);
    RegisterSpellScript(spell_pal_avengers_shield);
    RegisterSpellScript(spell_pal_awakening);
    RegisterSpellScript(spell_pal_blessing_of_protection);
    RegisterSpellScript(spell_pal_blinding_light);
    RegisterSpellScript(spell_pal_crusade);
    RegisterSpellScript(spell_pal_crusader_might);
    RegisterSpellScript(spell_pal_the_fires_of_justice);
    RegisterSpellScript(spell_pal_consecration);
    RegisterAreaTriggerAI(areatrigger_pal_consecration);
    RegisterSpellScript(spell_pal_divine_purpose);
    RegisterSpellScript(spell_pal_divine_purpose_holy);
    RegisterSpellScript(spell_pal_judgement_of_the_pure);
    RegisterSpellScript(spell_pal_holy_shield);
    RegisterSpellScript(spell_pal_bastion_of_light);
    RegisterSpellScript(spell_pal_divine_intervention);
    RegisterSpellScript(spell_pal_blade_of_wrath_proc);
    RegisterSpellScript(spell_pal_seraphim);
    RegisterSpellScript(spell_pal_greater_blessing_of_kings);
    RegisterSpellScript(spell_pal_light_of_the_martyr);
    RegisterSpellScript(spell_pal_fervent_martyr);
    RegisterSpellScript(spell_pal_light_of_the_protector);
    RegisterSpellScriptWithArgs(spell_pal_light_of_the_protector, "spell_pal_hand_of_the_protector");
    RegisterSpellScript(spell_pal_light_of_dawn);
    RegisterSpellScript(spell_pal_divine_hammer);
    RegisterSpellScript(spell_pal_divine_shield);
    RegisterSpellScript(spell_pal_divine_steed);
    RegisterSpellScript(spell_pal_divine_steed_mount);
    RegisterSpellScript(spell_pal_divine_storm);
    RegisterSpellScript(spell_pal_eye_for_an_eye);
    RegisterSpellScript(spell_pal_fist_of_justice);
    RegisterSpellScript(spell_pal_glyph_of_holy_light);
    RegisterSpellScript(spell_pal_grand_crusader);
    RegisterSpellScript(spell_pal_hammer_of_the_righteous);
    RegisterSpellScript(spell_pal_hand_of_sacrifice);
    RegisterSpellScript(spell_pal_judgment);
    RegisterSpellScript(spell_pal_judgment_of_light);
    RegisterSpellScript(spell_pal_judgment_of_light_proc);
    RegisterSpellScript(spell_pal_justicars_vengeance);
    RegisterSpellScript(spell_pal_holy_prism);
    RegisterSpellScript(spell_pal_holy_prism_selector);
    RegisterSpellScript(spell_pal_holy_shock);
    RegisterSpellScript(spell_pal_holy_shock_damage_visual);
    RegisterSpellScript(spell_pal_holy_shock_heal_visual);
    RegisterSpellScript(spell_pal_holy_shock_crit);
    RegisterSpellScript(spell_pal_holy_wrath);
    RegisterSpellScript(spell_pal_item_healing_discount);
    RegisterSpellScript(spell_pal_item_t6_trinket);
    RegisterSpellScript(spell_pal_lay_on_hands);
    RegisterSpellScript(spell_pal_light_s_beacon);
    RegisterSpellScript(spell_pal_beacon_of_faith_proc);
    RegisterSpellScript(spell_pal_beacon_of_light);
    RegisterSpellScriptWithArgs(spell_pal_beacon_of_light, "spell_pal_beacon_of_faith_check_cast");
    RegisterSpellScript(spell_pal_beacon_of_light_aura);
    RegisterSpellScriptWithArgs(spell_pal_beacon_of_light_aura, "spell_pal_beacon_of_faith_aura");
    RegisterSpellScriptWithArgs(spell_pal_beacon_of_light_aura, "spell_pal_beacon_of_virtue_aura");
    RegisterSpellScript(spell_pal_beacon_of_virtue);
    RegisterSpellScript(spell_pal_light_hammer_init_summon);
    RegisterSpellScript(spell_pal_light_hammer_periodic);
    RegisterSpellScript(spell_pal_righteous_protector);
    RegisterSpellScript(spell_pal_righteous_verdict);
    RegisterSpellScript(spell_pal_selfless_healer);
    RegisterSpellScript(spell_pal_shield_of_the_righteous);
    RegisterSpellScript(spell_pal_shield_of_vengeance);
    RegisterSpellScript(spell_pal_shield_of_vengeance_damage);
    RegisterSpellScriptWithArgs(spell_pal_scripted_absorb, "spell_pal_aura_of_sacrifice", EFFECT_4);
    RegisterAreaTriggerAI(areatrigger_pal_aura_of_sacrifice);
    RegisterSpellScript(spell_pal_aura_of_sacrifice_ally);
    RegisterSpellScript(spell_pal_templar_s_verdict);
    RegisterSpellScript(spell_pal_word_of_glory);
    RegisterSpellScript(spell_pal_t3_6p_bonus);
    RegisterSpellScript(spell_pal_t8_2p_bonus);
    RegisterSpellScript(spell_pal_zeal);
    RegisterSpellScript(spell_pal_aura_of_mercy);
    RegisterSpellScript(spell_pal_retribution_aura);
    RegisterSpellScript(spell_pal_retribution);
    RegisterSpellScript(spell_pal_lawbringer_damage);
    RegisterSpellScript(spell_pal_last_defender);
    RegisterSpellScript(spell_pal_blessed_hammer_absorb);
    RegisterAreaTriggerAI(areatrigger_pal_blessed_hammer);
    RegisterSpellScript(spell_pal_devotion_aura);
    RegisterSpellScript(spell_pal_devotion_aura_buff);
    RegisterSpellScript(spell_pal_aegis_of_light);
    RegisterSpellScript(spell_pal_aegis_of_light_buff);
    RegisterSpellScript(spell_pal_ultimate_sacrifice);
    RegisterSpellScript(spell_pal_beacon_mana_refund);
    RegisterSpellScript(spell_pal_wake_of_ashes);
    RegisterSpellScript(spell_pal_blessing_of_sanctuary);
    RegisterSpellScript(spell_pal_darkest_before_the_dawn);
    RegisterSpellScript(spell_pal_luminescence);
    RegisterSpellScript(spell_pal_luminescence_heal);
    RegisterSpellScript(spell_pal_avenging_light);
    RegisterSpellScript(spell_pal_avenging_crusader);
    RegisterSpellScript(spell_pal_avenging_crusader_heal);
    RegisterSpellScript(spell_pal_divine_punisher);
    RegisterSpellScript(spell_pal_knight_of_the_silver_hand);
    RegisterSpellScript(spell_pal_second_sunrise);
    RegisterSpellScript(spell_pal_tyrs_deliverance);
    RegisterSpellScriptWithArgs(spell_pal_proc_from_ability, "spell_pal_painful_truths", uint32(SPELL_PALADIN_ARDENT_DEFENDER), uint32(0));
    RegisterSpellScriptWithArgs(spell_pal_proc_from_ability, "spell_pal_light_of_the_titans",
        uint32(SPELL_PALADIN_LIGHT_OF_THE_PROTECTOR), uint32(SPELL_PALADIN_HAND_OF_THE_PROTECTOR));
    RegisterSpellScriptWithArgs(spell_pal_proc_from_ability, "spell_pal_tyrs_enforcer", uint32(SPELL_PALADIN_AVENGERS_SHIELD), uint32(0));
    RegisterSpellScriptWithArgs(spell_pal_proc_from_ability, "spell_pal_blessed_stalwart", uint32(SPELL_PALADIN_JUDGMENT), uint32(0));
    RegisterSpellScriptWithArgs(spell_pal_proc_from_ability, "spell_pal_vindicator", uint32(SPELL_PALADIN_AVENGING_WRATH_HOLY), uint32(0));
    RegisterSpellScriptWithArgs(spell_pal_proc_from_ability, "spell_pal_protection_of_tyr", uint32(SPELL_PALADIN_AURA_MASTERY), uint32(0));
    RegisterSpellScriptWithArgs(spell_pal_proc_from_ability, "spell_pal_guarded_by_the_light", uint32(SPELL_PALADIN_FLASH_OF_LIGHT), uint32(0));
}
