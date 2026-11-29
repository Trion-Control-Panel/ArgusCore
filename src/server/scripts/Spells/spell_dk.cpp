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
 * Scripts for spells with SPELLFAMILY_DEATHKNIGHT and SPELLFAMILY_GENERIC spells used by deathknight players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_dk_".
 */

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "Creature.h"
#include "DynamicObject.h"
#include "GridNotifiersImpl.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include <array>
#include <numeric>

enum DeathKnightSpells
{
    SPELL_DK_ANTI_MAGIC_BARRIER                 = 205727,
    SPELL_DK_ANTI_MAGIC_BARRIER_BUFF            = 205725,
    SPELL_DK_ARMY_FLESH_BEAST_TRANSFORM         = 127533,
    SPELL_DK_ARMY_GEIST_TRANSFORM               = 127534,
    SPELL_DK_ARMY_NORTHREND_SKELETON_TRANSFORM  = 127528,
    SPELL_DK_ARMY_SKELETON_TRANSFORM            = 127527,
    SPELL_DK_ARMY_SPIKED_GHOUL_TRANSFORM        = 127525,
    SPELL_DK_ARMY_SUPER_ZOMBIE_TRANSFORM        = 127526,
    SPELL_DK_BLOOD                              = 137008,
    SPELL_DK_BLOOD_PLAGUE                       = 55078,
    SPELL_DK_BLOOD_SHIELD_ABSORB                = 77535,
    SPELL_DK_BLOOD_SHIELD_MASTERY               = 77513,
    SPELL_DK_BLOOD_MIRROR                       = 206977,
    SPELL_DK_BLOOD_MIRROR_DAMAGE                = 221847,
    SPELL_DK_GLACIAL_ADVANCE                    = 194913,
    SPELL_DK_GLACIAL_ADVANCE_DAMAGE             = 195975,
    SPELL_DK_BONE_SHIELD                        = 195181,
    SPELL_DK_BONESTORM_HEAL                     = 196545,
    SPELL_DK_BREATH_OF_SINDRAGOSA               = 152279,
    SPELL_DK_CHAINS_OF_ICE_ROOT                  = 53534,
    SPELL_DK_CHILBLAINS                          = 50041,
    SPELL_DK_CORPSE_EXPLOSION_TRIGGERED         = 43999,
    SPELL_DK_CRIMSON_SCOURGE_BUFF               = 81141,
    SPELL_DK_DARK_SIMULACRUM_BUFF               = 77616,
    SPELL_DK_DARK_SIMULACRUM_SPELLPOWER_BUFF    = 94984,
    SPELL_DK_DEATH_AND_DECAY                    = 43265,
    SPELL_DK_DEATH_AND_DECAY_DAMAGE             = 52212,
    SPELL_DK_DEATH_COIL                         = 47541,
    SPELL_DK_DEATH_COIL_DAMAGE                  = 47632,
    SPELL_DK_DEATH_GRIP_DUMMY                   = 243912,
    SPELL_DK_DEATH_GRIP_JUMP                    = 49575,
    SPELL_DK_DEATH_GRIP_TAUNT                   = 51399,
    SPELL_DK_DEATH_STRIKE                       = 49998,
    SPELL_DK_DEATH_STRIKE_ENABLER               = 89832, // Server Side
    SPELL_DK_DEATH_STRIKE_HEAL                  = 45470,
    SPELL_DK_DEATH_STRIKE_OFFHAND               = 66188,
    SPELL_DK_DEFILE_DAMAGE                      = 156000,
    SPELL_DK_DEFILE_DUMMY                       = 156004,
    SPELL_DK_DEFILE_MASTERY                     = 218100,
    SPELL_DK_FESTERING_WOUND                    = 194310,
    SPELL_DK_FROST                              = 137006,
    SPELL_DK_FROST_FEVER                        = 55095,
    SPELL_DK_FROST_SCYTHE                       = 207230,
    SPELL_DK_FROST_SHIELD                       = 207203,
    SPELL_DK_GLYPH_OF_FOUL_MENAGERIE            = 58642,
    SPELL_DK_GLYPH_OF_THE_GEIST                 = 58640,
    SPELL_DK_GLYPH_OF_THE_SKELETON              = 146652,
    SPELL_DK_GOREFIENDS_GRASP                   = 108199,
    SPELL_DK_HEARTBREAKER_ENERGIZE              = 210738,
    SPELL_DK_HEARTBREAKER_TALENT                = 221536,
    SPELL_DK_ICY_TALONS                         = 194878,
    SPELL_DK_ICY_TALONS_BUFF                    = 194879,
    SPELL_DK_KILLING_MACHINE_PROC               = 51124,
    SPELL_DK_MARK_OF_BLOOD_HEAL                 = 206945,
    SPELL_DK_NECROSIS_EFFECT                    = 216974,
    SPELL_DK_PILLAR_OF_FROST                    = 51271,
    SPELL_DK_RAISE_DEAD_SUMMON                  = 52150,
    SPELL_DK_RECENTLY_USED_DEATH_STRIKE         = 180612,
    SPELL_DK_RUNIC_EMPOWERMENT                  = 81229,
    SPELL_DK_RUNIC_CORRUPTION                   = 51460,
    SPELL_DK_RUNIC_POWER_ENERGIZE               = 49088,
    SPELL_DK_RUNIC_RETURN                       = 61258,
    SPELL_DK_SLUDGE_BELCHER                     = 207313,
    SPELL_DK_SLUDGE_BELCHER_SUMMON              = 212027,
    SPELL_DK_UNHOLY                             = 137007,
    SPELL_DK_UNHOLY_VIGOR                       = 196263,
    SPELL_DK_PURGATORY_STACKS                   = 116888,
    SPELL_DK_PURGATORY_DEATH                    = 123982,
    SPELL_DK_PURGATORY_MARKER                   = 123981,
    SPELL_DK_DESECRATED_GROUND_IMMUNE           = 115018,
    // Was SPELL_DK_DARK_INFUSION = 91342 (confirmed absent from this build). TrinityCore-Cata's
    // own reference implementation names id 91342 "SPELL_DK_SHADOW_INFUSION" (not "Dark
    // Infusion") - the constant name itself was wrong, and 91342 was the old WotLK/Cata stacking
    // version anyway. Real Legion Shadow Infusion is 198943 (see spell_dk_shadow_infusion).
    SPELL_DK_SHADOW_INFUSION                    = 198943,
    SPELL_DK_DARK_TRANSFORMATION                = 63560,
    SPELL_DK_SOUL_REAPER                        = 130736,
    SPELL_DK_SOUL_REAPER_HASTE                  = 215711,
    SPELL_DK_CORPSE_SHIELD_TRANSFER             = 212753,
    SPELL_DK_CORPSE_SHIELD_KILL                 = 212756,
    SPELL_DK_CONSUMPTION_HEAL                   = 205224,
    SPELL_DK_GOREFIENDS_GRASP_PULL              = 114869,
    SPELL_DK_GOREFIENDS_GRASP_JUMP              = 146599,
    SPELL_DK_FESTERING_WOUND_BURST              = 194311,
    SPELL_DK_RUNIC_POWER_REGEN                  = 195757,
    SPELL_DK_APOCALYPSE_SUMMON                  = 221180,
    SPELL_DK_DEATH_GATE_ACHERUS_FORTRESS        = 187753,
    SPELL_DK_CADAVEROUS_PALLOR_HEAL              = 213726,
    SPELL_DK_CHILL_STREAK_BOUNCE                = 204165,
    SPELL_DK_COLD_HEART_STACK                   = 235599,
    SPELL_DK_COLD_HEART_MAX_STACK_BONUS         = 248406,
    SPELL_DK_VIRULENT_PLAGUE                    = 191587,
    SPELL_DK_VIRULENT_ERUPTION                  = 191685,
    SPELL_DK_EPIDEMIC_DAMAGE_SINGLE             = 212739,
    SPELL_DK_EPIDEMIC_DAMAGE_AOE                = 215969,
    SPELL_DK_BLOOD_TAP                          = 221699,
    SPELL_DK_BURSTING_SORES                     = 207264,
    SPELL_DK_BURSTING_SORES_DAMAGE              = 207267,
    SPELL_DK_CASTIGATOR                         = 207305,
    SPELL_DK_CLAWING_SHADOWS                    = 207311,
    SPELL_DK_DEATH_AND_DECAY_CLEAVE             = 188290,
    SPELL_DK_DEBILITATING_INFESTATION           = 207316,
    SPELL_DK_DEBILITATING_INFESTATION_SLOW      = 208278,
    SPELL_DK_DEFILE                             = 152280,
    SPELL_DK_FROST_STRIKE_MAIN_HAND             = 222026,
    SPELL_DK_FROST_STRIKE_OFF_HAND              = 66196,
    SPELL_DK_FROSTSCYTHE                        = 207230,
    SPELL_DK_GATHERING_STORM                    = 194912,
    SPELL_DK_GATHERING_STORM_BUFF               = 211805,
    SPELL_DK_HEART_OF_ICE                       = 246426,
    SPELL_DK_HOWLING_BLAST_AOE                  = 237680,
    SPELL_DK_ICEBOUND_FORTITUDE                 = 48792,
    SPELL_DK_ICECAP                             = 207126,
    SPELL_DK_MURDEROUS_EFFICIENCY               = 207061,
    SPELL_DK_MURDEROUS_EFFICIENCY_ENERGIZE      = 207062,
    SPELL_DK_OBLITERATE_MAIN_HAND               = 222024,
    SPELL_DK_OBLITERATE_OFF_HAND                = 66198,
    SPELL_DK_OSSUARY                            = 219786,
    SPELL_DK_OSSUARY_BUFF                       = 219788,
    SPELL_DK_OUTBREAK_AOE                       = 196780,
    SPELL_DK_OUTBREAK_PERIODIC                  = 196782,
    SPELL_DK_PESTILENT_PUSTULES                 = 194917,
    SPELL_DK_RAZORICE                           = 51714,
    SPELL_DK_RED_THIRST                         = 205723,
    SPELL_DK_REMORSELESS_WINTER                 = 196770,
    SPELL_DK_REMORSELESS_WINTER_SLOW            = 211793,
    SPELL_DK_RUNIC_CORRUPTION_PASSIVE           = 51462,
    SPELL_DK_SCOURGE_STRIKE_SHADOW              = 70890,
    SPELL_DK_SHATTERING_STRIKES                 = 207057,
    SPELL_DK_UNHOLY_FRENZY                      = 207289,
    SPELL_DK_UNHOLY_FRENZY_BUFF                 = 207290,
    SPELL_DK_VAMPIRIC_BLOOD                     = 55233,
    SPELL_DK_WINTER_IS_COMING                   = 207170,
    SPELL_DK_WINTER_IS_COMING_STACK             = 211794,
    SPELL_DK_WINTER_IS_COMING_STUN              = 207171,
    SPELL_DK_ABOMINATIONS_MIGHT                 = 207161,
    SPELL_DK_BLOOD_FEAST_HEAL                   = 219711,
    SPELL_DK_DEATHS_HARBINGER                   = 238080,
    SPELL_DK_GRAVITATIONAL_PULL                 = 191721,
    SPELL_DK_GRAVITATIONAL_PULL_SLOW            = 191719,
    SPELL_DK_HEART_STRIKE                       = 206930,
    SPELL_DK_HOWLING_BLAST                      = 49184,
    SPELL_DK_FROST_STRIKE                       = 49143,
    SPELL_DK_MARROWREND                         = 195182,
    SPELL_DK_ANTI_MAGIC_SHELL                   = 48707,
    SPELL_DK_OUTBREAK                           = 77575,
    SPELL_DK_OVER_POWERED                       = 189097,
    SPELL_DK_OVER_POWERED_ENERGIZE              = 189096,
    SPELL_DK_SCOURGE_THE_UNBELIEVER             = 191494,
    SPELL_DK_SCOURGE_THE_UNBELIEVER_ENERGIZE    = 191492,
    SPELL_DK_SKELETAL_SHATTERING                = 192558,
    SPELL_DK_UNENDING_THIRST                    = 192567,
    SPELL_DK_UNENDING_THIRST_BUFF               = 216019,
    SPELL_DK_ABOMINATIONS_MIGHT_STUN            = 207165,
    SPELL_DK_ABOMINATIONS_MIGHT_DAZE            = 211831,
    SPELL_DK_ALL_WILL_SERVE                     = 194916,
    SPELL_DK_BLOODWORMS                         = 195679,
    SPELL_DK_BLOODWORM_BURST                    = 197509,
    SPELL_DK_CHAINS_OF_ICE                      = 45524,
    SPELL_DK_CHILL_STREAK_CHILLED               = 204206,
    SPELL_DK_CHILL_STREAK_DAMAGE                = 204167,
    SPELL_DK_CHILL_STREAK_MISSILE               = 204199,
    SPELL_DK_DARK_ARBITER                       = 207349,
    SPELL_DK_DARK_ARBITER_TRACKER               = 212412,
    SPELL_DK_DEATHCHILL                         = 204080,
    SPELL_DK_DEATHCHILL_ROOT                    = 204085,
    SPELL_DK_FROZEN_CENTER                      = 204135,
    SPELL_DK_FROZEN_CENTER_ROOT                 = 233395,
    SPELL_DK_INEXORABLE_ASSAULT                 = 253593,
    SPELL_DK_INEXORABLE_ASSAULT_BUFF            = 253595,
    SPELL_DK_INEXORABLE_ASSAULT_DAMAGE          = 253597,
    SPELL_DK_INEXORABLE_ASSAULT_PERIODIC        = 253594,
    SPELL_DK_INFECTED_CLAWS                     = 207272,
    SPELL_DK_RAISE_SKULKER                      = 196910,
    SPELL_DK_RAPID_DECOMPOSITION                = 194662,
    SPELL_DK_RAPID_DECOMPOSITION_ENERGIZE       = 255203,
    SPELL_DK_SHADOW_EMPOWERMENT                 = 211947,
    SPELL_DK_SPECTRAL_DEFLECTION                = 211078,
    SPELL_DK_TIGHTENING_GRASP                   = 206970,
    SPELL_DK_TIGHTENING_GRASP_SLOW              = 143375,
    SPELL_DK_TREMBLE_BEFORE_ME                  = 206960,
    SPELL_DK_TREMBLE_BEFORE_ME_FEAR             = 206961,
    SPELL_DK_TREMBLE_BEFORE_ME_IMMUNITY         = 206962,
    SPELL_DK_TUNDRA_STALKER                     = 204132,
    SPELL_DK_VOLATILE_SHIELDING                 = 207188,
    SPELL_DK_WALKING_DEAD                       = 202731,
    SPELL_DK_WALKING_DEAD_DEBUFF                = 212610,

    // Risen Ally (ghoul / geist) and abomination abilities: the first of each pair is what the
    // ability casts, the second what it casts while Dark Transformation is on the pet
    SPELL_DK_PET_CLAW                           = 91776,
    SPELL_DK_PET_SWEEPING_CLAWS                 = 91778,
    SPELL_DK_PET_GNAW                           = 91800,
    SPELL_DK_PET_MONSTROUS_BLOW                 = 91797,
    SPELL_DK_PET_LEAP                           = 91809,
    SPELL_DK_PET_SHAMBLING_RUSH                 = 91802,
    SPELL_DK_PET_HUDDLE                         = 91838,
    SPELL_DK_PET_PUTRID_BULWARK                 = 91837,
    SPELL_DK_PET_CLEAVER                        = 212335,
    SPELL_DK_PET_VILE_GAS                       = 212338,
    SPELL_DK_PET_POWERFUL_SMASH                 = 212337,
    SPELL_DK_PET_PROTECTIVE_BILE                = 212385,
    SPELL_DK_PET_GASTRIC_BLOAT                  = 212383,
    SPELL_DK_PET_HOOK                           = 212469,
    SPELL_DK_PET_FLESH_HOOK                     = 212470
};

enum Misc
{
    NPC_DK_DANCING_RUNE_WEAPON                  = 27893,
    NPC_DK_VALKYR_BATTLEMAIDEN                  = 100876
};

// Readies up to `count` depleted runes. Spells whose effect energizes Runes get this from the engine
// (Spell::EffectEnergize); this is for the gains that are not a spell effect, and for the periodic one.
static void GainRunes(Unit* unit, int32 count)
{
    if (Player* player = unit->ToPlayer())
        if (count > 0)
            Spell::ReadyRunes(player, count);
}

// Bursts `count` of the caster's Festering Wounds on the target (194310 tooltip: each burst deals
// 194311 damage and generates 195757 Runic Power), with the talents that react to a burst.
static void BurstFesteringWounds(Unit* caster, Unit* target, Aura* wounds, int32 count)
{
    count = std::min<int32>(count, wounds->GetStackAmount());
    if (count <= 0)
        return;

    bool soulReaperActive = target->HasAura(SPELL_DK_SOUL_REAPER, caster->GetGUID());
    bool burstingSores = caster->HasAura(SPELL_DK_BURSTING_SORES);
    for (int32 i = 0; i < count; ++i)
    {
        caster->CastSpell(target, SPELL_DK_FESTERING_WOUND_BURST, true);
        caster->CastSpell(caster, SPELL_DK_RUNIC_POWER_REGEN, true);
        if (burstingSores)
            caster->CastSpell(target, SPELL_DK_BURSTING_SORES_DAMAGE, true);
        if (soulReaperActive)
            caster->CastSpell(caster, SPELL_DK_SOUL_REAPER_HASTE, true);
    }

    // 207289 - Unholy Frenzy: "When a Festering Wound bursts, you gain attack speed"
    if (caster->HasAura(SPELL_DK_UNHOLY_FRENZY))
        caster->CastSpell(caster, SPELL_DK_UNHOLY_FRENZY_BUFF, true);

    // 194917 - Pestilent Pustules: "Every $s1 Festering Wounds you burst, you gain 1 Rune". The
    // passive's dummy amount is used as the countdown to the next Rune.
    if (AuraEffect* pustules = caster->GetAuraEffect(SPELL_DK_PESTILENT_PUSTULES, EFFECT_0))
    {
        int32 threshold = pustules->GetSpellEffectInfo().CalcValue(caster);
        if (threshold > 0)
        {
            int32 remaining = std::min(pustules->GetAmount(), threshold) - count;
            int32 runes = 0;
            while (remaining <= 0)
            {
                remaining += threshold;
                ++runes;
            }

            pustules->SetAmount(remaining);
            GainRunes(caster, runes);
        }
    }

    wounds->ModStackAmount(-count);
}

// 51124 - Killing Machine has no charges in this build, so the abilities it empowers remove it.
static void ConsumeKillingMachine(Unit* caster)
{
    if (!caster->HasAura(SPELL_DK_KILLING_MACHINE_PROC))
        return;

    caster->RemoveAurasDueToSpell(SPELL_DK_KILLING_MACHINE_PROC);

    // 207061 - Murderous Efficiency: "Consuming the Killing Machine effect has a $s1% chance to
    // cause you to gain 1 Rune"
    if (AuraEffect const* murderousEfficiency = caster->GetAuraEffect(SPELL_DK_MURDEROUS_EFFICIENCY, EFFECT_0))
        if (roll_chance_i(murderousEfficiency->GetAmount()))
            caster->CastSpell(caster, SPELL_DK_MURDEROUS_EFFICIENCY_ENERGIZE, true);
}

// 70656 - Advantage (T10 4P Melee Bonus)
class spell_dk_advantage_t10_4p : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (Unit* caster = eventInfo.GetActor())
        {
            Player* player = caster->ToPlayer();
            if (!player  || caster->GetClass() != CLASS_DEATH_KNIGHT)
                return false;

            for (uint8 i = 0; i < player->GetMaxPower(POWER_RUNES); ++i)
                if (player->GetRuneCooldown(i) == 0)
                    return false;

            return true;
        }

        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_advantage_t10_4p::CheckProc);
    }
};

// 48707 - Anti-Magic Shell
class spell_dk_anti_magic_shell : public AuraScript
{
public:
    spell_dk_anti_magic_shell()
    {
        absorbPct = 0;
        maxHealth = 0;
        absorbedAmount = 0;
    }

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_RUNIC_POWER_ENERGIZE, SPELL_DK_ANTI_MAGIC_BARRIER_BUFF })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_DK_ANTI_MAGIC_BARRIER, EFFECT_0 } });
    }

    bool Load() override
    {
        absorbPct = GetEffectInfo(EFFECT_1).CalcValue(GetCaster());
        maxHealth = GetCaster()->GetMaxHealth();
        absorbedAmount = 0;
        return true;
    }

    // SPELL_DK_ANTI_MAGIC_BARRIER (205727, "Anti-Magic Shell also increases your maximum health
    // by $s1% for $205725d") does not change the absorb: the talent is a plain dummy spell and
    // its health bonus is the separate buff 205725, cast from HandleApply below.
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = CalculatePct(maxHealth, absorbPct);

        if (Player const* player = GetUnitOwner()->ToPlayer())
            AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));
    }

    void Trigger(AuraEffect* aurEff, DamageInfo& /*dmgInfo*/, uint32& absorbAmount)
    {
        absorbedAmount += absorbAmount;

        int32 runicPower = CalculatePct(absorbAmount, 2 * absorbAmount * 100 / maxHealth);

        // 207188 - Volatile Shielding: "[...] and generates $s2% additional Runic Power". The absorb
        // half of the talent is a spell modifier on this spell's EFFECT_1 and needs nothing here.
        if (AuraEffect const* volatileShielding = GetTarget()->GetAuraEffect(SPELL_DK_VOLATILE_SHIELDING, EFFECT_1))
            AddPct(runicPower, volatileShielding->GetAmount());

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, runicPower);
        GetTarget()->CastSpell(GetTarget(), SPELL_DK_RUNIC_POWER_ENERGIZE, args);
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (!target->HasSpell(SPELL_DK_ANTI_MAGIC_BARRIER))
            return;

        // 205725's MOD_INCREASE_HEALTH_2 effect has no base value, the talent holds the percentage
        int32 healthPct = sSpellMgr->AssertSpellInfo(SPELL_DK_ANTI_MAGIC_BARRIER, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(target);
        target->CastSpell(target, SPELL_DK_ANTI_MAGIC_BARRIER_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, int32(target->CountPctFromMaxHealth(healthPct))));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_anti_magic_shell::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        AfterEffectAbsorb += AuraEffectAbsorbFn(spell_dk_anti_magic_shell::Trigger, EFFECT_0);
        AfterEffectApply += AuraEffectApplyFn(spell_dk_anti_magic_shell::HandleApply, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }

private:
    int32 absorbPct;
    int32 maxHealth;
    uint32 absorbedAmount;
};

// 195182 - Marrowrend
// 195292 - Death's Caress
class spell_dk_apply_bone_shield : public SpellScript
{
public:
    explicit spell_dk_apply_bone_shield(SpellEffIndex effIndex) : _effIndex(effIndex) { }

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_BONE_SHIELD })
            && ValidateSpellEffect({ { spellInfo->Id, _effIndex } })
            && spellInfo->GetEffect(_effIndex).CalcBaseValue(nullptr, nullptr, 0, 0)
                <= int32(sSpellMgr->AssertSpellInfo(SPELL_DK_BONE_SHIELD, DIFFICULTY_NONE)->StackAmount);
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        for (int32 i = 0; i < GetEffectValue(); ++i)
            caster->CastSpell(caster, SPELL_DK_BONE_SHIELD, CastSpellExtraArgs()
                .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
                .SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dk_apply_bone_shield::HandleHitTarget, _effIndex, SPELL_EFFECT_DUMMY);
    }

private:
    SpellEffIndex _effIndex;
};

static uint32 const ArmyTransforms[]
{
    SPELL_DK_ARMY_FLESH_BEAST_TRANSFORM,
    SPELL_DK_ARMY_GEIST_TRANSFORM,
    SPELL_DK_ARMY_NORTHREND_SKELETON_TRANSFORM,
    SPELL_DK_ARMY_SKELETON_TRANSFORM,
    SPELL_DK_ARMY_SPIKED_GHOUL_TRANSFORM,
    SPELL_DK_ARMY_SUPER_ZOMBIE_TRANSFORM
};

// 127517 - Army Transform
/// 6.x, does this belong here or in spell_generic? where do we cast this? sniffs say this is only cast when caster has glyph of foul menagerie.
class spell_dk_army_transform : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GLYPH_OF_FOUL_MENAGERIE });
    }

    bool Load() override
    {
        return GetCaster()->IsGuardian();
    }

    SpellCastResult CheckCast()
    {
        if (Unit* owner = GetCaster()->GetOwner())
            if (owner->HasAura(SPELL_DK_GLYPH_OF_FOUL_MENAGERIE))
                return SPELL_CAST_OK;

        return SPELL_FAILED_SPELL_UNAVAILABLE;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), Trinity::Containers::SelectRandomContainerElement(ArmyTransforms), true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_army_transform::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_dk_army_transform::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 207167 - Blinding Sleet: real EFFECT_0 is the native MOD_CONFUSE disorient and EFFECT_1 is a
// native MOD_DECREASE_SPEED (-60%) - the slow is already part of this same spell's own data, not
// a separately-triggered spell cast on disorient expiry. No script needed.

// 206931 - Blooddrinker: real data is a single native PERIODIC_LEECH effect - no target debuff
// component at all in this build (that's a later Blood DK rework). No script needed.

// 50842 - Blood Boil
class spell_dk_blood_boil : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOOD_PLAGUE });
    }

    void HandleEffect()
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_BLOOD_PLAGUE, true);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dk_blood_boil::HandleEffect);
    }
};

// 81136 - Crimson Scourge
class spell_dk_crimson_scourge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOOD_PLAGUE, SPELL_DK_CRIMSON_SCOURGE_BUFF, SPELL_DK_DEATH_AND_DECAY });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& procInfo)
    {
        return procInfo.GetProcTarget() && procInfo.GetProcTarget()->HasAura(SPELL_DK_BLOOD_PLAGUE, procInfo.GetActor()->GetGUID());
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Unit* actor = eventInfo.GetActor();
        // Death and Decay (43265) has no charge category in this build, only a category cooldown
        // (SpellCategories: Category 18, no ChargeCategory), so RestoreCharge alone reset nothing
        if (uint32 chargeCategoryId = sSpellMgr->AssertSpellInfo(SPELL_DK_DEATH_AND_DECAY, DIFFICULTY_NONE)->ChargeCategoryId)
            actor->GetSpellHistory()->RestoreCharge(chargeCategoryId);
        else
            actor->GetSpellHistory()->ResetCooldown(SPELL_DK_DEATH_AND_DECAY, true);
        actor->CastSpell(actor, SPELL_DK_CRIMSON_SCOURGE_BUFF, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_crimson_scourge::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dk_crimson_scourge::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 49028 - Dancing Rune Weapon
/// 7.1.5
class spell_dk_dancing_rune_weapon : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        if (!sObjectMgr->GetCreatureTemplate(NPC_DK_DANCING_RUNE_WEAPON))
            return false;
        return true;
    }

    // This is a port of the old switch hack in Unit.cpp, it's not correct
    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Unit* drw = nullptr;
        for (Unit* controlled : caster->m_Controlled)
        {
            if (controlled->GetEntry() == NPC_DK_DANCING_RUNE_WEAPON)
            {
                drw = controlled;
                break;
            }
        }

        if (!drw || !drw->GetVictim())
            return;

        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return;

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        int32 amount = static_cast<int32>(damageInfo->GetDamage()) / 2;
        SpellNonMeleeDamage log(drw, drw->GetVictim(), spellInfo, { spellInfo->GetSpellXSpellVisualId(drw), 0 }, spellInfo->GetSchoolMask());
        log.damage = amount;
        Unit::DealDamage(drw, drw->GetVictim(), amount, nullptr, SPELL_DIRECT_DAMAGE, spellInfo->GetSchoolMask(), spellInfo, true);
        drw->SendSpellNonMeleeDamageLog(&log);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_dancing_rune_weapon::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 77606 - Dark Simulacrum
class spell_dk_dark_simulacrum : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_DARK_SIMULACRUM_BUFF, SPELL_DK_DARK_SIMULACRUM_SPELLPOWER_BUFF });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return false;

        if (!GetTarget()->IsPlayer())
            return procSpell->GetSpellInfo()->HasAttribute(SPELL_ATTR9_ALLOW_DARK_SIMULACRUM);

        if (!procSpell->HasPowerTypeCost(POWER_MANA))
            return false;

        // filter out spells not castable by mind controlled players (teleports, summons, item creations (healthstones))
        if (procSpell->GetSpellInfo()->HasAttribute(SPELL_ATTR1_NO_AUTOCAST_AI))
            return false;

        return true;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_DK_DARK_SIMULACRUM_BUFF, CastSpellExtraArgs()
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringSpell(eventInfo.GetProcSpell())
            .AddSpellMod(SPELLVALUE_BASE_POINT0, eventInfo.GetSpellInfo()->Id));

        caster->CastSpell(caster, SPELL_DK_DARK_SIMULACRUM_SPELLPOWER_BUFF, CastSpellExtraArgs()
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringSpell(eventInfo.GetProcSpell())
            .AddSpellMod(SPELLVALUE_BASE_POINT0, GetTarget()->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_MAGIC))
            .AddSpellMod(SPELLVALUE_BASE_POINT1, GetTarget()->SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_MAGIC)));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_dark_simulacrum::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dk_dark_simulacrum::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 77616 - Dark Simulacrum
class spell_dk_dark_simulacrum_buff : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        return uint32(aurEff->GetAmount()) == eventInfo.GetSpellInfo()->Id;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_dark_simulacrum_buff::CheckProc, EFFECT_0, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS_TRIGGERED);
    }
};

// 43265 - Death and Decay (Aura)
class spell_dk_death_and_decay : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_DEATH_AND_DECAY_DAMAGE });
    }

    // The damage spell (52212) hits around its destination (TARGET_DEST_DEST). Cast on the aura
    // target - the Death Knight himself - it was centred on him and followed him around instead
    // of staying on the corrupted ground, so it is aimed at the ground effect's AreaTrigger.
    void HandleDummyTick(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        std::vector<AreaTrigger*> areaTriggers = caster->GetAreaTriggers(GetId());
        if (areaTriggers.empty())
        {
            caster->CastSpell(GetTarget(), SPELL_DK_DEATH_AND_DECAY_DAMAGE, aurEff);
            return;
        }

        for (AreaTrigger* at : areaTriggers)
            caster->CastSpell(at->GetPosition(), SPELL_DK_DEATH_AND_DECAY_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_death_and_decay::HandleDummyTick, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// True while the unit stands in another of its own Death and Decay / Defile ground effects.
static bool IsInsideOtherOwnGroundEffect(Unit const* unit, AreaTrigger const* except)
{
    for (uint32 spellId : { uint32(SPELL_DK_DEATH_AND_DECAY), uint32(SPELL_DK_DEFILE) })
        for (AreaTrigger const* other : unit->GetAreaTriggers(spellId))
            if (other != except && other->GetInsideUnits().count(unit->GetGUID()))
                return true;

    return false;
}

// 188290 - Death and Decay ("Heart Strike will hit up to N targets" / "Scourge Strike will hit all
// enemies near the target"): held by the Death Knight while he stands in his own ground effect.
static void HandleOwnGroundEffectEnter(AreaTrigger const* at, Unit* unit)
{
    if (unit->GetGUID() == at->GetCasterGuid())
        unit->CastSpell(unit, SPELL_DK_DEATH_AND_DECAY_CLEAVE, true);
}

static void HandleOwnGroundEffectExit(AreaTrigger const* at, Unit* unit)
{
    if (unit->GetGUID() == at->GetCasterGuid() && !IsInsideOtherOwnGroundEffect(unit, at))
        unit->RemoveAurasDueToSpell(SPELL_DK_DEATH_AND_DECAY_CLEAVE);
}

// Spell 43265 - Death and Decay
// AreaTrigger create properties 4485
struct at_dk_death_and_decay : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    // 206970 - Tightening Grasp: "your Death and Decay also reduces the movement speed of enemies
    // within its radius by $143375s1%". 143375 is a persistent area aura with the duration of
    // Death and Decay, placed on the same ground.
    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->HasAura(SPELL_DK_TIGHTENING_GRASP))
                caster->CastSpell(at->GetPosition(), SPELL_DK_TIGHTENING_GRASP_SLOW, true);
    }

    // 194662 - Rapid Decomposition: "while in your Death and Decay you generate ${$255203s1/10}
    // Runic Power every $s3 sec"
    void OnUpdate(uint32 diff) override
    {
        _rapidDecompositionTimer += diff;
        if (_rapidDecompositionTimer < 1000)
            return;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        AuraEffect const* rapidDecomposition = caster->GetAuraEffect(SPELL_DK_RAPID_DECOMPOSITION, EFFECT_0);
        if (!rapidDecomposition)
        {
            _rapidDecompositionTimer = 0;
            return;
        }

        uint32 interval = uint32(std::max(rapidDecomposition->GetSpellInfo()->GetEffect(EFFECT_2).CalcValue(caster), 1)) * IN_MILLISECONDS;
        if (_rapidDecompositionTimer < interval)
            return;

        _rapidDecompositionTimer = 0;
        if (at->GetInsideUnits().count(caster->GetGUID()))
            caster->CastSpell(caster, SPELL_DK_RAPID_DECOMPOSITION_ENERGIZE, true);
    }

    void OnUnitEnter(Unit* unit) override
    {
        HandleOwnGroundEffectEnter(at, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        HandleOwnGroundEffectExit(at, unit);
    }

private:
    uint32 _rapidDecompositionTimer = 0;
};

// 52212 - Death and Decay (damage)
// 206960 - Tremble Before Me: "Enemies damaged by your Death and Decay have a chance to cower in
// place for $206961d, but cannot suffer from this effect more than once per $206962d." The talent
// states no chance in its text; its only number is the dummy value of its aura effect (3), which
// is used as the percentage. 206962 is the marker that blocks the next cower.
class spell_dk_death_and_decay_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_TREMBLE_BEFORE_ME_FEAR, SPELL_DK_TREMBLE_BEFORE_ME_IMMUNITY });
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || GetHitDamage() <= 0)
            return;

        AuraEffect const* trembleBeforeMe = caster->GetAuraEffect(SPELL_DK_TREMBLE_BEFORE_ME, EFFECT_0);
        if (!trembleBeforeMe || target->HasAura(SPELL_DK_TREMBLE_BEFORE_ME_IMMUNITY, caster->GetGUID()))
            return;

        if (!roll_chance_i(trembleBeforeMe->GetAmount()))
            return;

        caster->CastSpell(target, SPELL_DK_TREMBLE_BEFORE_ME_FEAR, true);
        caster->CastSpell(target, SPELL_DK_TREMBLE_BEFORE_ME_IMMUNITY, true);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dk_death_and_decay_damage::HandleAfterHit);
    }
};

// 47541 - Death Coil
class spell_dk_death_coil : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_DEATH_COIL_DAMAGE, SPELL_DK_UNHOLY, SPELL_DK_UNHOLY_VIGOR });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), SPELL_DK_DEATH_COIL_DAMAGE, true);
        // can be any effect, just here to send SPELL_FAILED_DONT_REPORT on failure
        if (AuraEffect const* unholyAura = caster->GetAuraEffect(SPELL_DK_UNHOLY, EFFECT_6))
            caster->CastSpell(caster, SPELL_DK_UNHOLY_VIGOR, unholyAura);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_death_coil::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 52751 - Death Gate
class spell_dk_death_gate : public SpellScript
{
    SpellCastResult CheckClass()
    {
        if (GetCaster()->GetClass() != CLASS_DEATH_KNIGHT)
        {
            SetCustomCastResultMessage(SPELL_CUSTOM_ERROR_MUST_BE_DEATH_KNIGHT);
            return SPELL_FAILED_CUSTOM_ERROR;
        }

        return SPELL_CAST_OK;
    }

    void HandleScript(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (Unit* target = GetHitUnit())
            target->CastSpell(target, GetEffectValue(), false);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_death_gate::CheckClass);
        OnEffectHitTarget += SpellEffectFn(spell_dk_death_gate::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 49576 - Death Grip Initial
class spell_dk_death_grip_initial : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DK_DEATH_GRIP_DUMMY,
            SPELL_DK_DEATH_GRIP_JUMP,
            SPELL_DK_BLOOD,
            SPELL_DK_DEATH_GRIP_TAUNT
        });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        // Death Grip should not be castable while jumping/falling
        if (caster->HasUnitState(UNIT_STATE_JUMPING) || caster->HasUnitMovementFlag(MOVEMENTFLAG_FALLING))
            return SPELL_FAILED_MOVING;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_DEATH_GRIP_DUMMY, true);
        GetHitUnit()->CastSpell(GetCaster(), SPELL_DK_DEATH_GRIP_JUMP, true);
        if (GetCaster()->HasAura(SPELL_DK_BLOOD))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_DEATH_GRIP_TAUNT, true);

        // 202731 - Walking Dead: "Your Death Grip causes the target to be unable to move faster
        // than normal movement speed for $212610d"
        if (GetCaster()->HasAura(SPELL_DK_WALKING_DEAD))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_WALKING_DEAD_DEBUFF, true);

        // 191721 - Gravitational Pull (artifact trait): "Death Grip also reduces its target's
        // movement speed by $191719s1% for $191719d"
        if (GetCaster()->HasAura(SPELL_DK_GRAVITATIONAL_PULL))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_GRAVITATIONAL_PULL_SLOW, true);

        // 204080 - Deathchill: "Your Death Grip automatically applies Chains of Ice free of cost"
        if (GetCaster()->HasAura(SPELL_DK_DEATHCHILL))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_CHAINS_OF_ICE, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_death_grip_initial::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_dk_death_grip_initial::HandleDummy, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 48743 - Death Pact
class spell_dk_death_pact : public AuraScript
{
    // real Death Pact (48743) only has 2 effects: "Heals the Death Knight for $s1% of max health,
    // and absorbs incoming healing equal to $s2% of max health". The heal-absorb percentage is
    // this effect's own value (EFFECT_1, 25), not the heal's (EFFECT_0, 50).
    void HandleCalcAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        if (Unit* caster = GetCaster())
            amount = int32(caster->CountPctFromMaxHealth(amount));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_death_pact::HandleCalcAmount, EFFECT_1, SPELL_AURA_SCHOOL_HEAL_ABSORB);
    }
};

// 49998 - Death Strike
class spell_dk_death_strike : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DK_DEATH_STRIKE_ENABLER,
            SPELL_DK_DEATH_STRIKE_HEAL,
            SPELL_DK_BLOOD_SHIELD_MASTERY,
            SPELL_DK_BLOOD_SHIELD_ABSORB,
            SPELL_DK_FROST,
            SPELL_DK_DEATH_STRIKE_OFFHAND
        })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 }, { spellInfo->Id, EFFECT_4 } });
    }

    // real Death Strike (49998) tooltip macros: $s3 (EFFECT_2) = % of damage taken, $s4
    // (EFFECT_3) = the seconds window, $m5 (EFFECT_4) = minimum % of max health
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        if (AuraEffect* enabler = caster->GetAuraEffect(SPELL_DK_DEATH_STRIKE_ENABLER, EFFECT_0, GetCaster()->GetGUID()))
        {
            int32 heal = CalculatePct(enabler->CalculateAmount(GetCaster()), GetEffectInfo(EFFECT_2).CalcValue(GetCaster()));
            int32 pctOfMaxHealth = CalculatePct(GetEffectInfo(EFFECT_4).CalcValue(GetCaster()), caster->GetMaxHealth());
            heal = std::max(heal, pctOfMaxHealth);

            caster->CastSpell(caster, SPELL_DK_DEATH_STRIKE_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, heal));

            if (AuraEffect const* aurEff = caster->GetAuraEffect(SPELL_DK_BLOOD_SHIELD_MASTERY, EFFECT_0))
                caster->CastSpell(caster, SPELL_DK_BLOOD_SHIELD_ABSORB, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .AddSpellMod(SPELLVALUE_BASE_POINT0, CalculatePct(heal, aurEff->GetAmount())));

            if (caster->HasAura(SPELL_DK_FROST))
                caster->CastSpell(GetHitUnit(), SPELL_DK_DEATH_STRIKE_OFFHAND, true);
        }
    }

    void TriggerRecentlyUsedDeathStrike()
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_DK_RECENTLY_USED_DEATH_STRIKE, true);

        // 246426 - Heart of Ice: "Death Strike extends the duration of Icebound Fortitude by ${$s1/10} sec"
        if (AuraEffect const* heartOfIce = caster->GetAuraEffect(SPELL_DK_HEART_OF_ICE, EFFECT_0))
        {
            if (Aura* iceboundFortitude = caster->GetAura(SPELL_DK_ICEBOUND_FORTITUDE))
            {
                int32 duration = iceboundFortitude->GetDuration() + heartOfIce->GetAmount() * 100;
                if (duration > iceboundFortitude->GetMaxDuration())
                    iceboundFortitude->SetMaxDuration(duration);

                iceboundFortitude->SetDuration(duration);
            }
        }
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_dk_death_strike::HandleDummy, EFFECT_2, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_dk_death_strike::TriggerRecentlyUsedDeathStrike);
    }
};

// 89832 - Death Strike Enabler - SPELL_DK_DEATH_STRIKE_ENABLER (server-side tracking id, not a real spell)
class spell_dk_death_strike_enabler : public AuraScript
{
    // Amount of seconds we calculate damage over
    constexpr static uint8 LAST_SECONDS = 5;

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetDamageInfo() != nullptr;
    }

    void Update(AuraEffect* /*aurEff*/)
    {
        // Move backwards all datas by one from [23][0][0][0][0] -> [0][23][0][0][0]
        std::move_backward(_damagePerSecond.begin(), std::next(_damagePerSecond.begin(), LAST_SECONDS - 1), _damagePerSecond.end());
        _damagePerSecond[0] = 0;
    }

    void HandleCalcAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = true;
        amount = int32(std::accumulate(_damagePerSecond.begin(), _damagePerSecond.end(), 0u));
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        _damagePerSecond[0] += eventInfo.GetDamageInfo()->GetDamage();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_death_strike_enabler::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_death_strike_enabler::HandleProc, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_death_strike_enabler::HandleCalcAmount, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_dk_death_strike_enabler::Update, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

private:
    std::array<uint32, LAST_SECONDS> _damagePerSecond = { };
};

// 85948 - Festering Strike
class spell_dk_festering_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FESTERING_WOUND });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        int32 wounds = GetEffectValue();

        // 207305 - Castigator: "Each Festering Strike critical strike applies $s1 additional Festering Wounds"
        if (IsHitCrit())
            if (AuraEffect const* castigator = GetCaster()->GetAuraEffect(SPELL_DK_CASTIGATOR, EFFECT_0))
                wounds += castigator->GetAmount();

        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_FESTERING_WOUND, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_AURA_STACK, wounds));
    }

    void Register() override
    {
        // real Festering Strike (85948) DUMMY effect is at EFFECT_2, not EFFECT_1 (which is WEAPON_PERCENT_DAMAGE)
        OnEffectHitTarget += SpellEffectFn(spell_dk_festering_strike::HandleScriptEffect, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 195758 - Blighted Rune Weapon (Unholy talent, triggered by 194918): "Your next $s1 auto attacks
// infect your target with 2 Festering Wounds".
class spell_dk_blighted_rune_weapon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FESTERING_WOUND });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_DK_FESTERING_WOUND, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_AURA_STACK, 2));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_blighted_rune_weapon::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 195621 - Frost Fever: removed spell_dk_frost_fever_proc. It rolled the proc effect's value as
// a second chance, which is right for later builds (value 30, proc chance 100) but not here: in
// this build the chance is the aura's own ProcChance (20) and the value (5) is the Runic Power
// shown in the tooltip, so the script cut a 20% proc down to 1%.

// 77575 - Outbreak
// "Deals Shadow damage and surrounds the target in a miasma lasting for $196782d that causes the
// target and all nearby enemies to be infected with Virulent Plague". The miasma is the aura
// 196782 on the target; nothing in the client data links it to Outbreak, so it is cast here. The
// target is also infected at once, as before, instead of only with the miasma's first pulse.
class spell_dk_outbreak : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_VIRULENT_PLAGUE, SPELL_DK_OUTBREAK_PERIODIC });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_DK_VIRULENT_PLAGUE, true);
        caster->CastSpell(target, SPELL_DK_OUTBREAK_PERIODIC, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_outbreak::HandleOnHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 196782 - Outbreak (miasma on the target)
// Every pulse casts the spread spell 196780 (see spell_dk_outbreak_aoe_dummy), which infects the
// carrier and the enemies around it.
class spell_dk_outbreak_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_OUTBREAK_AOE });
    }

    void HandleDummyTick(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_DK_OUTBREAK_AOE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_outbreak_periodic::HandleDummyTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 191587 - Virulent Plague
// "It erupts when the infected target dies [...] and has a $s2% chance to erupt each time it deals
// damage". An eruption on a tick does not end the disease: removing the aura there (to reuse the
// on-death path below) cut a 21 sec disease down to about three ticks on average.
class spell_dk_virulent_plague : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_VIRULENT_ERUPTION }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (caster && roll_chance_i(GetEffectInfo(EFFECT_1).CalcValue(caster)))
            caster->CastSpell(GetTarget(), SPELL_DK_VIRULENT_ERUPTION, true);
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            if (Unit* caster = GetCaster())
                caster->CastSpell(GetTarget(), SPELL_DK_VIRULENT_ERUPTION, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_virulent_plague::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_virulent_plague::HandleEffectRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 191685 - Virulent Eruption
// Splits its AoE damage evenly across every unit hit.
class spell_dk_virulent_eruption : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        _hitCount = uint32(targets.size());
    }

    void HandleOnHit()
    {
        if (_hitCount)
            SetHitDamage(GetHitDamage() / int32(_hitCount));
    }

    void Register() override
    {
        // TargetA (TARGET_DEST_TARGET_ENEMY) only places the destination, the units come from TargetB
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_virulent_eruption::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnHit += SpellHitFn(spell_dk_virulent_eruption::HandleOnHit);
    }

private:
    uint32 _hitCount = 0;
};

// 207317 - Epidemic
// "Causes each of your Virulent Plagues within $A1 yds to flare up, dealing $212739s1 Shadow damage
// to the infected enemy, and an additional $215969s2 Shadow damage to all other enemies near them."
// The plague flares up, it is not consumed: Epidemic has charges (charge category 1642) and each
// one is meant to hit the same diseased pack again.
class spell_dk_epidemic : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_VIRULENT_PLAGUE, SPELL_DK_EPIDEMIC_DAMAGE_SINGLE, SPELL_DK_EPIDEMIC_DAMAGE_AOE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (caster && target)
        {
            if (target->HasAura(SPELL_DK_VIRULENT_PLAGUE, caster->GetGUID()))
            {
                caster->CastSpell(target, SPELL_DK_EPIDEMIC_DAMAGE_SINGLE, true);
                caster->CastSpell(target, SPELL_DK_EPIDEMIC_DAMAGE_AOE, true);
            }
        }

        PreventHitDamage();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_epidemic::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 215969 - Epidemic (AoE payload)
// The explicit target already took the single-target payload above; prevent this AoE payload
// from double-dipping the same target.
class spell_dk_epidemic_aoe : public SpellScript
{
    void HandleOnHitMain(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            _explicitTarget = target->GetGUID();
    }

    void HandleOnHitAOE(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            if (target->GetGUID() == _explicitTarget)
                PreventHitDamage();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_epidemic_aoe::HandleOnHitMain, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_dk_epidemic_aoe::HandleOnHitAOE, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

private:
    ObjectGuid _explicitTarget;
};

// 196780 - Outbreak (AoE spread)
// Cast by every pulse of the miasma (spell_dk_outbreak_periodic), firing once per enemy within
// its radius: applies Virulent Plague to each (refreshing it if already present).
class spell_dk_outbreak_aoe_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_VIRULENT_PLAGUE, SPELL_DK_DEBILITATING_INFESTATION_SLOW });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        // keep the periodic timer: the miasma pulses every second, resetting it would stop the
        // disease from ever ticking while the miasma lasts
        if (Aura* plague = target->GetAura(SPELL_DK_VIRULENT_PLAGUE, caster->GetGUID()))
            plague->RefreshTimers(false);
        else
            caster->CastSpell(target, SPELL_DK_VIRULENT_PLAGUE, true);

        // 207316 - Debilitating Infestation: "Outbreak reduces the movement speed of all affected enemies"
        if (caster->HasAura(SPELL_DK_DEBILITATING_INFESTATION))
            caster->CastSpell(target, SPELL_DK_DEBILITATING_INFESTATION_SLOW, true);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_outbreak_aoe_dummy::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 208278 - Debilitating Infestation
// The MOD_DECREASE_SPEED effect carries a positive value (50) in the client data.
class spell_dk_debilitating_infestation : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -std::abs(amount);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_debilitating_infestation::CalculateAmount, EFFECT_0, SPELL_AURA_MOD_DECREASE_SPEED);
    }
};

// 108194, 221562 - Asphyxiate: removed spell_dk_asphyxiate. Asphyxiate's own effect is
// SPELL_AURA_MOD_STUN_DISABLE_GRAVITY (298) on the target, which the engine handles, so the stun
// needs no script. The removed script additionally had the Death Knight cast 93422 "at" his
// target, but both effects of 93422 (-100% speed, stun) are TARGET_UNIT_CASTER: it rooted and
// stunned the Death Knight himself for the full duration.

// 201995 - Cadaverous Pallor (PvP Honor Talent)
// Chance-based unlimited absorb: fully absorbs a hit and converts it into healing instead.
class spell_dk_cadaverous_pallor : public AuraScript
{
    int32 _chance = 0;

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
        _chance = GetEffectInfo(EFFECT_1).CalcValue(GetCaster());
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        if (!roll_chance_i(_chance))
            return;

        Unit* target = GetTarget();
        int32 healPct = int32(dmgInfo.GetDamage() / 5);

        target->CastSpell(target, SPELL_DK_CADAVEROUS_PALLOR_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, healPct)
            .AddSpellMod(SPELLVALUE_BASE_POINT1, int32(dmgInfo.GetDamage())));
        absorbAmount = dmgInfo.GetDamage();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_cadaverous_pallor::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dk_cadaverous_pallor::Absorb, EFFECT_0);
    }
};

// Chill Streak (PvP Honor Talent): "Deals $204167m1% of the target's total health in Frost damage
// and reduces their movement speed [...]. Chill Streak bounces up to $m1 times between closest
// targets." The client data splits it over five spells, none of which triggers another:
//   204160  the ability: a dummy on the target, its value is the number of bounces
//   204167  the hit: damage, plus a 0.3 sec dummy aura on the victim
//   204206  Chilled, the slow
//   204165  picks the next victim: one enemy within 8 yd of the last one
//   204199  the missile that flies from the last victim to the next one
// They are chained here as 204160 -> 204167 -> (aura ends) 204165 -> 204199 -> 204167 -> ...
// The bounces left travel in the dummy aura of 204167 and in the value of 204165 / 204199.

// 204160 - Chill Streak
class spell_dk_chill_streak_cast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_CHILL_STREAK_DAMAGE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_CHILL_STREAK_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT2, GetEffectValue()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_chill_streak_cast::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 204165 - Chill Streak (selects the next victim)
class spell_dk_chill_streak_bounce : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_CHILL_STREAK_MISSILE });
    }

    // "between closest targets": the unit the streak comes from is not a candidate
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit const* source = GetExplTargetUnit();
        targets.remove_if([source](WorldObject const* target) { return target == source; });
        if (!source || targets.size() <= 1)
            return;

        targets.sort(Trinity::ObjectDistanceOrderPred(source));
        targets.resize(1);
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* source = GetExplTargetUnit();
        if (!source)
            return;

        source->CastSpell(GetHitUnit(), SPELL_DK_CHILL_STREAK_MISSILE, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, GetEffectValue())
            .SetOriginalCaster(GetCaster()->GetGUID()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_chill_streak_bounce::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_dk_chill_streak_bounce::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 204199 - Chill Streak (missile between two victims)
// Cast by the last victim with the Death Knight as original caster; its value is the number of
// bounces left, this one included.
class spell_dk_chill_streak : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_CHILL_STREAK_DAMAGE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* deathKnight = GetOriginalCaster();
        Unit* target = GetHitUnit();
        if (!deathKnight || !target || GetEffectValue() <= 0)
            return;

        deathKnight->CastSpell(target, SPELL_DK_CHILL_STREAK_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT2, GetEffectValue() - 1));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_chill_streak::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 204167 - Chill Streak (damage)
class spell_dk_chill_streak_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_CHILL_STREAK_CHILLED });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            SetHitDamage(int32(target->CountPctFromMaxHealth(GetEffectValue())));
    }

    void HandleAfterHit()
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_DK_CHILL_STREAK_CHILLED, true);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_chill_streak_damage::HandleDummy, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterHit += SpellHitFn(spell_dk_chill_streak_damage::HandleAfterHit);
    }
};

// 204167 - Chill Streak (the dummy aura on the victim: when it ends the streak moves on)
class spell_dk_chill_streak_damage_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_CHILL_STREAK_BOUNCE });
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || aurEff->GetAmount() <= 0)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_DK_CHILL_STREAK_BOUNCE, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_BASE_POINT0, aurEff->GetAmount()));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_chill_streak_damage_aura::HandleRemove, EFFECT_2, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 210141 - Zombie Explosion (PvP Honor Talent)
// A summoned zombie's death nova: deals damage as a percentage of the target's max health, then
// despawns the summon.
class spell_dk_zombie_explosion : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        SetHitDamage(int32(target->CountPctFromMaxHealth(GetEffectValue())));

        if (Unit* caster = GetCaster())
            if (Creature* creature = caster->ToCreature())
                creature->DespawnOrUnsummon(100ms);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_zombie_explosion::HandleDummy, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 248397 - Cold Heart (Frostmourne artifact trait)
// Unleashes stored Cold Heart stacks (accumulated via Chains of Ice's own data-driven stacking
// effect) as bonus damage scaled by stack count, with an extra burst at maximum stacks.
class spell_dk_cold_heart : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        Aura* stacks = caster->GetAura(SPELL_DK_COLD_HEART_STACK);
        if (!stacks)
            return;

        int32 stackCount = stacks->GetStackAmount();
        if (stackCount == int32(stacks->GetSpellInfo()->StackAmount))
            caster->CastSpell(target, SPELL_DK_COLD_HEART_MAX_STACK_BONUS, true);

        SetHitDamage(GetHitDamage() * stackCount);
        stacks->Remove();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_cold_heart::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 47496 - Explode, Ghoul spell for Corpse Explosion
class spell_dk_ghoul_explode : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_CORPSE_EXPLOSION_TRIGGERED }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        SetHitDamage(GetCaster()->CountPctFromMaxHealth(GetEffectInfo(EFFECT_2).CalcValue(GetCaster())));
    }

    void Suicide(SpellEffIndex /*effIndex*/)
    {
        if (Unit* unitTarget = GetHitUnit())
        {
            // Corpse Explosion (Suicide)
            unitTarget->CastSpell(unitTarget, SPELL_DK_CORPSE_EXPLOSION_TRIGGERED, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_ghoul_explode::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectHitTarget += SpellEffectFn(spell_dk_ghoul_explode::Suicide, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 69961 - Glyph of Scourge Strike
class spell_dk_glyph_of_scourge_strike_script : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        Unit::AuraEffectList const& mPeriodic = target->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE);
        for (Unit::AuraEffectList::const_iterator i = mPeriodic.begin(); i != mPeriodic.end(); ++i)
        {
            AuraEffect const* aurEff = *i;
            SpellInfo const* spellInfo = aurEff->GetSpellInfo();
            // search our Blood Plague and Frost Fever on target
            if (spellInfo->SpellFamilyName == SPELLFAMILY_DEATHKNIGHT && spellInfo->SpellFamilyFlags[2] & 0x2 &&
                aurEff->GetCasterGUID() == caster->GetGUID())
            {
                uint32 countMin = aurEff->GetBase()->GetMaxDuration();
                uint32 countMax = spellInfo->GetMaxDuration();

                // this Glyph
                countMax += 9000;

                if (countMin < countMax)
                {
                    aurEff->GetBase()->SetDuration(aurEff->GetBase()->GetDuration() + 3000);
                    aurEff->GetBase()->SetMaxDuration(countMin + 3000);
                }
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_glyph_of_scourge_strike_script::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Called by 206930 - Heart Strike
class spell_dk_heartbreaker : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_HEARTBREAKER_TALENT, SPELL_DK_HEARTBREAKER_ENERGIZE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DK_HEARTBREAKER_TALENT);
    }

    void HandleEnergize(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DK_HEARTBREAKER_ENERGIZE, CastSpellExtraArgs()
            .SetTriggeringSpell(GetSpell())
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR));
    }

    void Register() override
    {
        // "Heart Strike generates additional Runic Power per target hit": Heart Strike's (206930)
        // dummy effects (EFFECT_2/3) have no implicit target and so only ever hit the main target,
        // the chained weapon strike (EFFECT_1) is the one that hits every target
        OnEffectHitTarget += SpellEffectFn(spell_dk_heartbreaker::HandleEnergize, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 49184 - Howling Blast
class spell_dk_howling_blast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FROST_FEVER, SPELL_DK_HOWLING_BLAST_AOE });
    }

    void HandleFrostFever(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        caster->CastSpell(target, SPELL_DK_FROST_FEVER);

        // "...and $237680s1 Frost damage to all other enemies within 10 yards, infecting all targets
        // with Frost Fever": Howling Blast itself only has the single target damage effect
        caster->CastSpell(target, SPELL_DK_HOWLING_BLAST_AOE, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .SetTriggeringSpell(GetSpell())
            .SetCustomArg(target->GetGUID()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_howling_blast::HandleFrostFever, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 237680 - Howling Blast (area damage)
// Hits the enemies around Howling Blast's target, which already took the main hit and is passed
// in as the custom cast argument (an area spell keeps no explicit unit target).
class spell_dk_howling_blast_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FROST_FEVER });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (ObjectGuid const* mainTarget = std::any_cast<ObjectGuid>(&GetSpell()->m_customArg))
            targets.remove_if([mainTarget](WorldObject const* target) { return target->GetGUID() == *mainTarget; });
    }

    void HandleFrostFever(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_FROST_FEVER, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_howling_blast_aoe::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_dk_howling_blast_aoe::HandleFrostFever, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 194878 - Icy Talons: moved to spell_dk_frost_strike below. Real 194878 has no aura component
// (plain SPELL_EFFECT_DUMMY) and neither it nor Frost Strike (49143/66196/222026) has a native
// EffectTriggerSpell link to the buff (194879), so the old proc-gate AuraScript here could never
// fire regardless of its check logic - the whole trigger has to be scripted from the Frost Strike
// hit itself, gated on HasSpell(SPELL_DK_ICY_TALONS) (the established talent-known idiom used
// elsewhere in this codebase, e.g. spell_hun_animal_instincts). Legion 7.3.5's own tooltip
// ("Frost Strike also increases your melee attack speed...") confirms the trigger is Frost Strike
// specifically, not any Runic Power-spending ability (that broader BFA 8.0.1+ behavior was wrong
// for this build).

// Removed spell_dk_improved_death_strike: Improved Death Strike (374277) is Dragonflight 10.0.0
// content, confirmed absent from this build under any id (no Spell record, no SpellEffect
// record, no local dump entry).

// 206940 - Mark of Blood
class spell_dk_mark_of_blood : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_MARK_OF_BLOOD_HEAL });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        if (Unit* caster = GetCaster())
            caster->CastSpell(eventInfo.GetProcTarget(), SPELL_DK_MARK_OF_BLOOD_HEAL, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_mark_of_blood::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 207346 - Necrosis
class spell_dk_necrosis : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_NECROSIS_EFFECT });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(eventInfo.GetProcTarget(), SPELL_DK_NECROSIS_EFFECT, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_necrosis::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 207256 - Obliteration: real EFFECT_0 is a native rune-cost reduction (ADD_FLAT_MODIFIER on
// Obliterate) and EFFECT_1 is a native PROC_TRIGGER_SPELL already casting Killing Machine (51124)
// on Frost Strike/Howling Blast - a completely different, fully native mechanic from what this
// removed class modeled against two ids (281238/281327) confirmed absent from this build.

// 207200 - Permafrost
class spell_dk_permafrost : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FROST_SHIELD });
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()));
        GetTarget()->CastSpell(GetTarget(), SPELL_DK_FROST_SHIELD, args);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_permafrost::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 121916 - Glyph of the Geist (Unholy)
/// 6.x, does this belong here or in spell_generic? apply this in creature_template_addon? sniffs say this is always cast on raise dead.
class spell_dk_pet_geist_transform : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GLYPH_OF_THE_GEIST });
    }

    bool Load() override
    {
        return GetCaster()->IsPet();
    }

    SpellCastResult CheckCast()
    {
        if (Unit* owner = GetCaster()->GetOwner())
            if (owner->HasAura(SPELL_DK_GLYPH_OF_THE_GEIST))
                return SPELL_CAST_OK;

        return SPELL_FAILED_SPELL_UNAVAILABLE;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_pet_geist_transform::CheckCast);
    }
};

// 147157 Glyph of the Skeleton (Unholy)
/// 6.x, does this belong here or in spell_generic? apply this in creature_template_addon? sniffs say this is always cast on raise dead.
class spell_dk_pet_skeleton_transform : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GLYPH_OF_THE_SKELETON });
    }

    SpellCastResult CheckCast()
    {
        if (Unit* owner = GetCaster()->GetOwner())
            if (owner->HasAura(SPELL_DK_GLYPH_OF_THE_SKELETON))
                return SPELL_CAST_OK;

        return SPELL_FAILED_SPELL_UNAVAILABLE;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_pet_skeleton_transform::CheckCast);
    }
};

// 61257 - Runic Power Back on Snare/Root
/// 7.1.5
class spell_dk_pvp_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_RUNIC_RETURN });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        return (spellInfo->GetAllEffectsMechanicMask() & ((1 << MECHANIC_ROOT) | (1 << MECHANIC_SNARE))) != 0;
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        eventInfo.GetActionTarget()->CastSpell(nullptr, SPELL_DK_RUNIC_RETURN, true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_pvp_4p_bonus::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_pvp_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 46584 - Raise Dead
class spell_dk_raise_dead : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_RAISE_DEAD_SUMMON, SPELL_DK_SLUDGE_BELCHER_SUMMON, SPELL_DK_RAISE_SKULKER });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        // 207313 - Sludge Belcher: "Raise Dead now summons an abomination instead of a ghoul"
        uint32 spellId = caster->HasAura(SPELL_DK_SLUDGE_BELCHER) ? SPELL_DK_SLUDGE_BELCHER_SUMMON : SPELL_DK_RAISE_DEAD_SUMMON;
        caster->CastSpell(nullptr, spellId, true);

        // 194916 - All Will Serve: "Your Raise Dead spell summons an additional skeletal minion"
        if (caster->HasAura(SPELL_DK_ALL_WILL_SERVE))
            caster->CastSpell(caster, SPELL_DK_RAISE_SKULKER, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_raise_dead::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 59057 - Rime
class spell_dk_rime : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } }) && ValidateSpellInfo({ SPELL_DK_FROST_SCYTHE });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        float chance = static_cast<float>(GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(GetTarget()));
        if (eventInfo.GetSpellInfo()->Id == SPELL_DK_FROST_SCYTHE)
            chance /= 2.f;

        return roll_chance_f(chance);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_rime::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 130736 - Soul Reaper: immediate strike (native) + Festering-Wound-burst-triggered stacking
// Haste (215711). No AuraScript needed here; see spell_dk_apocalypse/spell_dk_scourge_strike.

// 81229 - Runic Empowerment (Frost baseline passive)
// "You have a ${$m1/10}.2% chance per Runic Power spent to gain a Rune."
//
// 51462 - Runic Corruption (Unholy baseline passive)
// "You have a ${$m2/100}.2% chance per Runic Power you spend to increase your Rune regeneration
// rate by $s1% for $51460d." The buff is 51460; that id's own dummy effect (EFFECT_1, value 0)
// is not the passive - reading the chance from it meant the buff could never be gained.
//
// 205723 - Red Thirst (Blood talent, a plain dummy spell, not an aura)
// "Spending Runic Power will decrease the remaining cooldown on Vampiric Blood by $s1 sec per $s2
// Runic Power."
//
// 194912 - Gathering Storm (Frost talent)
// "Each Rune spent during Remorseless Winter increases its damage by $211805s1%, and extends its
// duration by ${$m1/10}.1 sec."
//
// All are implemented together below via PlayerScript::OnSpellCast rather than as AuraScript
// procs: none of the passives has proc-eligibility data that could be checked (this build's own
// SpellAuraOptions.db2, or either reference core's spell_proc table), so the generic Aura proc
// system - which requires that data to ever reach TriggerProcOnEvent, regardless of how correct
// the hook itself is - can never fire for them. OnSpellCast fires on every successful player
// spell cast unconditionally, sidestepping the missing data entirely instead of fabricating a
// ProcFlags value with nothing to verify it against.
//
// Runic Power costs are stored in tenths (Death Coil: 450 for 45 Runic Power), so every "per
// Runic Power" value is scaled by 10 here.
class playerScript_dk_runic_power_procs : public PlayerScript
{
public:
    playerScript_dk_runic_power_procs() : PlayerScript("playerScript_dk_runic_power_procs") { }

    void OnSpellCast(Player* player, Spell* spell, bool /*skipCheck*/) override
    {
        if (player->GetClass() != CLASS_DEATH_KNIGHT)
            return;

        // 253593 - Inexorable Assault: its ticker (253594) is cast when the talent is applied (see
        // spell_dk_inexorable_assault); this brings it back should anything have removed it since
        if (player->HasAura(SPELL_DK_INEXORABLE_ASSAULT) && !player->HasAura(SPELL_DK_INEXORABLE_ASSAULT_PERIODIC))
            player->CastSpell(player, SPELL_DK_INEXORABLE_ASSAULT_PERIODIC, true);

        HandleRunesSpent(player, spell->GetPowerTypeCostAmount(POWER_RUNES).value_or(0));

        Optional<int32> rpSpent = spell->GetPowerTypeCostAmount(POWER_RUNIC_POWER);
        if (!rpSpent || *rpSpent <= 0)
            return;

        // $m1 / 10 percent per Runic Power = $m1 / 100 percent per tenth of Runic Power
        if (AuraEffect const* empowerment = player->GetAuraEffect(SPELL_DK_RUNIC_EMPOWERMENT, EFFECT_0))
            if (roll_chance_f(float(empowerment->GetAmount()) * float(*rpSpent) / 100.0f))
                RechargeRandomRune(player);

        // $m2 / 100 percent per Runic Power = $m2 / 1000 percent per tenth of Runic Power
        if (AuraEffect const* corruption = player->GetAuraEffect(SPELL_DK_RUNIC_CORRUPTION_PASSIVE, EFFECT_1))
            if (roll_chance_f(float(corruption->GetAmount()) * float(*rpSpent) / 1000.0f))
                player->CastSpell(player, SPELL_DK_RUNIC_CORRUPTION, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                    .TriggeringSpell = spell
                });

        // 207349 - Dark Arbiter: "The Val'kyr will gain $211947s1% increased damage for every $s5
        // Runic Power you spend." The Runic Power spent while she is out (in tenths) is kept in
        // the dummy aura the summon spell leaves on the Death Knight (212412).
        if (AuraEffect* arbiter = player->GetAuraEffect(SPELL_DK_DARK_ARBITER_TRACKER, EFFECT_0))
        {
            SpellInfo const* darkArbiter = sSpellMgr->AssertSpellInfo(SPELL_DK_DARK_ARBITER, DIFFICULTY_NONE);
            SpellInfo const* empowerment = sSpellMgr->AssertSpellInfo(SPELL_DK_SHADOW_EMPOWERMENT, DIFFICULTY_NONE);
            if (darkArbiter->GetEffects().size() > std::size_t(EFFECT_4))
            {
                int32 perRunicPower = darkArbiter->GetEffect(EFFECT_4).CalcValue(player) * 10;
                int32 spent = arbiter->GetAmount() + *rpSpent;
                arbiter->ChangeAmount(spent);
                if (perRunicPower > 0)
                    player->CastSpell(player, SPELL_DK_SHADOW_EMPOWERMENT, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                        .AddSpellMod(SPELLVALUE_BASE_POINT0, spent / perRunicPower * empowerment->GetEffect(EFFECT_0).CalcValue(player)));
            }
        }

        if (player->HasSpell(SPELL_DK_RED_THIRST))
        {
            SpellInfo const* redThirst = sSpellMgr->AssertSpellInfo(SPELL_DK_RED_THIRST, DIFFICULTY_NONE);
            if (redThirst->GetEffects().size() > std::size_t(EFFECT_1))
            {
                int32 seconds = redThirst->GetEffect(EFFECT_0).CalcValue(player);
                int32 perRunicPower = redThirst->GetEffect(EFFECT_1).CalcValue(player);
                if (seconds > 0 && perRunicPower > 0)
                    player->GetSpellHistory()->ModifyCooldown(SPELL_DK_VAMPIRIC_BLOOD, -Milliseconds(int64(*rpSpent) * 100 * seconds / perRunicPower));
            }
        }
    }

private:
    static void HandleRunesSpent(Player* player, int32 runesSpent)
    {
        if (runesSpent <= 0)
            return;

        AuraEffect const* gatheringStorm = player->GetAuraEffect(SPELL_DK_GATHERING_STORM, EFFECT_0);
        if (!gatheringStorm)
            return;

        Aura* remorselessWinter = player->GetAura(SPELL_DK_REMORSELESS_WINTER);
        if (!remorselessWinter)
            return;

        for (int32 i = 0; i < runesSpent; ++i)
            player->CastSpell(player, SPELL_DK_GATHERING_STORM_BUFF, true);

        int32 duration = remorselessWinter->GetDuration() + runesSpent * gatheringStorm->GetAmount() * 100;
        if (duration > remorselessWinter->GetMaxDuration())
            remorselessWinter->SetMaxDuration(duration);

        remorselessWinter->SetDuration(duration);
    }

    static void RechargeRandomRune(Player* player)
    {
        std::vector<uint8> usedRunes;
        for (uint8 i = 0; i < MAX_RUNES; ++i)
            if (player->GetRuneCooldown(i))
                usedRunes.push_back(i);

        if (usedRunes.empty())
            return;

        player->SetRuneCooldown(Trinity::Containers::SelectRandomContainerElement(usedRunes), 0);
        player->ResyncRunes();
    }
};

// 242057 - Rune Empowered
class spell_dk_t20_2p_rune_empowered : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_PILLAR_OF_FROST, SPELL_DK_BREATH_OF_SINDRAGOSA });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& procInfo)
    {
        Spell const* procSpell = procInfo.GetProcSpell();
        if (!procSpell)
            return;

        Aura* pillarOfFrost = GetTarget()->GetAura(SPELL_DK_PILLAR_OF_FROST);
        if (!pillarOfFrost)
            return;

        _runicPowerSpent += procSpell->GetPowerTypeCostAmount(POWER_RUNIC_POWER).value_or(0);
        // Breath of Sindragosa special case
        SpellInfo const* breathOfSindragosa = sSpellMgr->AssertSpellInfo(SPELL_DK_BREATH_OF_SINDRAGOSA, DIFFICULTY_NONE);
        if (procSpell->IsTriggeredByAura(breathOfSindragosa))
        {
            auto powerItr = std::find_if(breathOfSindragosa->PowerCosts.begin(), breathOfSindragosa->PowerCosts.end(),
                [](SpellPowerEntry const* power) { return power->PowerType == POWER_RUNIC_POWER && power->PowerPctPerSecond > 0.0f; });
            if (powerItr != breathOfSindragosa->PowerCosts.end())
                _runicPowerSpent += CalculatePct(GetTarget()->GetMaxPower(POWER_RUNIC_POWER), (*powerItr)->PowerPctPerSecond);
        }

        if (_runicPowerSpent >= 600)
        {
            pillarOfFrost->SetDuration(pillarOfFrost->GetDuration() + 1000);
            _runicPowerSpent -= 600;
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_t20_2p_rune_empowered::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    int32 _runicPowerSpent = 0;
};

// 47568 - Empower Rune Weapon
class spell_dk_empower_rune_weapon : public SpellScript
{
    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        for (uint8 i = 0; i < MAX_RUNES; ++i)
            player->SetRuneCooldown(i, 0);
        player->ResyncRunes();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_empower_rune_weapon::HandleOnHit, EFFECT_0, SPELL_EFFECT_ENERGIZE);
    }
};

// Called by Chains of Ice - 45524
// If the Chilblains talent is known, also roots the target briefly.
// NOTE: the reference has a second, differently-named class also attached to Chains of Ice that
// branches on HasAura(152281) to decide whether to cast an old-style Frost Fever application
// instead of a snare - that's the pre-Legion three-Presence system (Blood/Frost/Unholy Presence
// toggles), removed entirely in Legion, so that half was correctly left unported (same backward-
// drift category as the Presence branches already skipped in Icebound Fortitude/Icy Touch/
// Plague Strike). Only this Chilblains interaction is Legion-appropriate.
class spell_dk_chilblains : public SpellScript
{
    void HandleBeforeCast()
    {
        Unit const* target = GetExplTargetUnit();
        _hadChainsOfIce = target && target->HasAura(GetSpellInfo()->Id, GetCaster()->GetGUID());
    }

    void HandleOnHit()
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        Unit* target = GetHitUnit();
        if (!player || !target)
            return;

        if (player->HasAura(SPELL_DK_CHILBLAINS))
            player->CastSpell(target, SPELL_DK_CHAINS_OF_ICE_ROOT, true);

        // 204080 - Deathchill: "when you Chains of Ice a target already afflicted by your Chains of
        // Ice you Freeze them, rooting them in place for $204085d"
        if (_hadChainsOfIce && player->HasAura(SPELL_DK_DEATHCHILL))
            player->CastSpell(target, SPELL_DK_DEATHCHILL_ROOT, true);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_dk_chilblains::HandleBeforeCast);
        OnHit += SpellHitFn(spell_dk_chilblains::HandleOnHit);
    }

private:
    bool _hadChainsOfIce = false;
};

// 194913 - Glacial Advance: casts a spreading line of ice damage away from the caster.
// Both independent reference sources schedule the staggered casts via Unit::GetScheduler(),
// which does not exist on ArgusCore's Unit (previously logged here as blocked for exactly
// this reason) - resolved using the same Unit::m_Events/AddEventAtOffset lambda idiom already
// used for Hunter's Throwing Axes and matching spell_mage_flurry's established pattern.
// GetFirstCollisionPosition/MovePosition both exist in ArgusCore but require an explicit
// angle argument (no single-arg overload) - passed 0.0f for straight ahead of the caster.
// Radius read via SpellEffectInfo::CalcRadius (this file's/the project's established idiom,
// e.g. spell_priest.cpp), not the reference's raw MaxRadiusEntry field, which does not exist
// under that name in ArgusCore's SpellEffectInfo (TargetARadiusEntry/TargetBRadiusEntry
// instead).
class spell_dk_glacial_advance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GLACIAL_ADVANCE_DAMAGE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Position castPosition = *caster;
        Position collisionPos = caster->GetFirstCollisionPosition(GetEffectInfo().CalcRadius(caster), 0.0f);
        float maxDistance = caster->GetDistance(collisionPos);

        for (float dist = 0.0f; dist <= maxDistance; dist += 1.5f)
        {
            caster->m_Events.AddEventAtOffset([caster, castPosition, dist]()
            {
                Position targetPosition = castPosition;
                caster->MovePosition(targetPosition, dist, 0.0f);
                caster->CastSpell(targetPosition, SPELL_DK_GLACIAL_ADVANCE_DAMAGE, true);
            }, Milliseconds(uint32(dist / 1.5f * 50.0f)));
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dk_glacial_advance::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 49020 - Obliterate
// Frost's core Killing Machine consumer: removes the guaranteed-crit buff on hit.
class spell_dk_obliterate : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        ConsumeKillingMachine(caster);

        // 189097 - Over-Powered (artifact trait): "Obliterate has a $h% chance to generate ${$m1/10}
        // additional Runic Power". The energize spell (189096) has no value of its own.
        if (AuraEffect const* overPowered = caster->GetAuraEffect(SPELL_DK_OVER_POWERED, EFFECT_0))
            if (roll_chance_i(overPowered->GetSpellInfo()->ProcChance))
                caster->CastSpell(caster, SPELL_DK_OVER_POWERED_ENERGIZE, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .AddSpellMod(SPELLVALUE_BASE_POINT0, overPowered->GetAmount()));
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dk_obliterate::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 222024 - Obliterate (main hand strike)
// 207161 - Abomination's Might: "Obliterate critical strikes have a $h% chance to drive lesser
// enemies to the ground, stunning them for $207165d. Players are Dazed for $211831d instead."
// Rolled on the main hand strike only, so that one Obliterate is one chance. Which creatures are
// "lesser" is left to their stun immunity.
class spell_dk_obliterate_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_ABOMINATIONS_MIGHT, SPELL_DK_ABOMINATIONS_MIGHT_STUN, SPELL_DK_ABOMINATIONS_MIGHT_DAZE });
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !IsHitCrit() || !target->IsAlive())
            return;

        Aura const* abominationsMight = caster->GetAura(SPELL_DK_ABOMINATIONS_MIGHT);
        if (!abominationsMight || !roll_chance_i(abominationsMight->GetSpellInfo()->ProcChance))
            return;

        caster->CastSpell(target, target->GetTypeId() == TYPEID_PLAYER ? SPELL_DK_ABOMINATIONS_MIGHT_DAZE : SPELL_DK_ABOMINATIONS_MIGHT_STUN, true);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dk_obliterate_damage::HandleAfterHit);
    }
};

// 207230 - Frostscythe
// "This attack benefits from Killing Machine": it has to consume the buff as Obliterate does, or
// every Frostscythe for the rest of the buff's duration is a guaranteed critical strike.
// "Critical strikes with Frostscythe deal $s3 times normal damage": the engine doubles a critical
// strike after this hook, so the damage of a critical hit is scaled by $s3 / 2 here.
class spell_dk_frostscythe : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleOnHit()
    {
        if (!IsHitCrit())
            return;

        int32 critMultiplier = GetEffectInfo(EFFECT_2).CalcValue(GetCaster());
        if (critMultiplier > 2)
            SetHitDamage(GetHitDamage() * critMultiplier / 2);
    }

    void HandleAfterCast()
    {
        ConsumeKillingMachine(GetCaster());
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dk_frostscythe::HandleOnHit);
        AfterCast += SpellCastFn(spell_dk_frostscythe::HandleAfterCast);
    }
};

// 207126 - Icecap
// "Your Frost Strike, Frostscythe and Obliterate critical strikes reduce the remaining cooldown of
// Pillar of Frost by ${$m1/10}.1 sec."
class spell_dk_icecap : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_PILLAR_OF_FROST });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        if (!(eventInfo.GetHitMask() & PROC_HIT_CRITICAL))
            return false;

        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        switch (spellInfo->Id)
        {
            case SPELL_DK_FROST_STRIKE_MAIN_HAND:
            case SPELL_DK_FROST_STRIKE_OFF_HAND:
            case SPELL_DK_OBLITERATE_MAIN_HAND:
            case SPELL_DK_OBLITERATE_OFF_HAND:
            case SPELL_DK_FROSTSCYTHE:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_DK_PILLAR_OF_FROST, -Milliseconds(aurEff->GetAmount() * 100));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_icecap::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dk_icecap::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 196771 - Remorseless Winter (damage pulse of 196770)
// "...reducing their movement speed by $211793s1%": nothing in the client data links the slow
// (211793, an area effect around the caster) to the pulse, so each pulse applies it.
// 207170 - Winter is Coming: "Enemies struck $s1 times by Remorseless Winter while your Pillar of
// Frost is active are stunned for $207171d" - counted on the target with 211794.
class spell_dk_remorseless_winter_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DK_REMORSELESS_WINTER_SLOW,
            SPELL_DK_PILLAR_OF_FROST,
            SPELL_DK_WINTER_IS_COMING_STACK,
            SPELL_DK_WINTER_IS_COMING_STUN
        });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        AuraEffect const* winterIsComing = caster->GetAuraEffect(SPELL_DK_WINTER_IS_COMING, EFFECT_0);
        if (!winterIsComing || !caster->HasAura(SPELL_DK_PILLAR_OF_FROST))
            return;

        caster->CastSpell(target, SPELL_DK_WINTER_IS_COMING_STACK, true);
        if (Aura* stacks = target->GetAura(SPELL_DK_WINTER_IS_COMING_STACK, caster->GetGUID()))
        {
            if (stacks->GetStackAmount() >= winterIsComing->GetAmount())
            {
                stacks->Remove();
                caster->CastSpell(target, SPELL_DK_WINTER_IS_COMING_STUN, true);
            }
        }
    }

    void HandleAfterCast()
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DK_REMORSELESS_WINTER_SLOW, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_remorseless_winter_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_dk_remorseless_winter_damage::HandleAfterCast);
    }
};

// 194909 - Frozen Pulse
// "While you have fewer than $m2 full Runes, your auto attacks radiate intense cold": only procs
// (dealing AoE damage via this aura's own DB2 trigger-spell effect) below that rune count.
class spell_dk_frozen_pulse : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        Unit* caster = GetCaster();
        return caster && caster->GetPower(POWER_RUNES) < GetEffectInfo(EFFECT_1).CalcValue(caster);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_frozen_pulse::CheckProc);
    }
};

// Removed spell_dk_death_siphon: Death Siphon (108196) was removed in patch 7.0.3, the Legion
// pre-patch - it never existed at any point in this expansion. Confirmed absent from this build
// under any id.

// 194844 - Bonestorm
// "Lasts $t3 sec per $s3 Runic Power spent." The cost is 10 Runic Power plus an optional 90
// (SpellPower: ManaCost 100, OptionalCost 900), which the engine already takes on cast, and the
// base duration is the 1 sec bought by the mandatory part - so the duration follows from what the
// cast actually spent. The earlier script drained Runic Power a second time after the cast (in
// tenths, so 9 at most) and added 1 sec per point of that, which gave 1 sec for a full 100 Runic
// Power cast.
class spell_dk_bonestorm : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleAfterHit()
    {
        Aura* aura = GetHitAura();
        if (!aura)
            return;

        SpellEffectInfo const& periodic = GetEffectInfo(EFFECT_2);
        int32 runicPowerPerPeriod = periodic.CalcValue(GetCaster()) * 10;
        int32 spent = GetSpell()->GetPowerTypeCostAmount(POWER_RUNIC_POWER).value_or(0);
        if (runicPowerPerPeriod <= 0 || spent < runicPowerPerPeriod)
            return;

        int32 duration = spent / runicPowerPerPeriod * int32(periodic.ApplyAuraPeriod);
        aura->SetMaxDuration(duration);
        aura->SetDuration(duration);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dk_bonestorm::HandleAfterHit);
    }
};

// 196528 - Bonestorm (damage pulse)
// "[...] healing you for $196545s1% of your maximum health every time it deals damage": the heal
// follows each enemy the pulse damages. It used to be cast by the periodic aura on every pulse,
// with or without an enemy in range.
class spell_dk_bonestorm_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BONESTORM_HEAL });
    }

    void HandleAfterHit()
    {
        if (GetHitUnit() && GetHitDamage() > 0)
            GetCaster()->CastSpell(GetCaster(), SPELL_DK_BONESTORM_HEAL, true);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dk_bonestorm_damage::HandleAfterHit);
    }
};

// 101568 - Dark Succor
// Gates the proc to Death Strike only; the free/cheap-cast buff itself is this aura's own DB2
// proc-trigger-spell effect.
class spell_dk_dark_succor : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_DEATH_STRIKE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_DK_DEATH_STRIKE;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_dark_succor::CheckProc);
    }
};

// 81340 - Sudden Doom (the "next Death Coil costs no Runic Power" buff)
// Gates the buff's charge to Death Coil only, same pattern as Dark Succor above (both reference
// dumps carry a spell_proc row for 81340, none for the passive). This was bound to the passive
// 49530, whose proc is "your auto attacks have a chance to..." - gating that one on Death Coil
// meant an auto attack could never trigger it, so Sudden Doom never happened at all.
class spell_dk_sudden_doom : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_DEATH_COIL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_DK_DEATH_COIL;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_sudden_doom::CheckProc);
    }
};

// 55233 - Vampiric Blood
class spell_dk_vampiric_blood : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = GetUnitOwner()->CountPctFromMaxHealth(amount);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_vampiric_blood::CalculateAmount, EFFECT_1, SPELL_AURA_MOD_INCREASE_HEALTH_2);
    }
};

// 118009 - Desecrated Ground
class spell_dk_desecrated_ground : public AuraScript
{
    void OnTick(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        if (DynamicObject* dynObj = caster->GetDynObject(118009))
            if (caster->GetDistance(dynObj) <= 8.0f)
                caster->CastSpell(caster, SPELL_DK_DESECRATED_GROUND_IMMUNE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_desecrated_ground::OnTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 51271 - Pillar of Frost
class spell_dk_pillar_of_frost : public AuraScript
{
    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->ApplySpellImmune(SPELL_DK_PILLAR_OF_FROST, IMMUNITY_MECHANIC, MECHANIC_KNOCKOUT, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->ApplySpellImmune(SPELL_DK_PILLAR_OF_FROST, IMMUNITY_MECHANIC, MECHANIC_KNOCKOUT, false);
    }

    void Register() override
    {
        // real Pillar of Frost (51271) EFFECT_2 is SPELL_AURA_MOD_DAMAGE_PERCENT_DONE (a buff to
        // the caster's own damage, matching the ability's actual purpose), not DUMMY - and not
        // MOD_DAMAGE_PERCENT_TAKEN either (that was a transposition error, 87 vs the real 79).
        OnEffectApply += AuraEffectApplyFn(spell_dk_pillar_of_frost::OnApply, EFFECT_2, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_dk_pillar_of_frost::OnRemove, EFFECT_2, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 116888 - Purgatory (Shroud of Purgatory heal absorb)
class spell_dk_purgatory : public AuraScript
{
    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Expired without full heal - kill the player
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            GetTarget()->CastSpell(GetTarget(), SPELL_DK_PURGATORY_DEATH, true);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_dk_purgatory::OnRemove, EFFECT_0, SPELL_AURA_SCHOOL_HEAL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 114556 - Purgatory (passive death prevention absorb)
class spell_dk_purgatory_absorb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_PURGATORY_STACKS, SPELL_DK_PURGATORY_MARKER });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1; // unlimited absorb pool
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        if (dmgInfo.GetDamage() < target->GetHealth())
            return;

        // Already under shroud - block the damage
        if (target->HasAura(SPELL_DK_PURGATORY_STACKS))
        {
            absorbAmount = dmgInfo.GetDamage();
            return;
        }

        // Already triggered once this encounter - allow death
        if (target->HasAura(SPELL_DK_PURGATORY_MARKER))
            return;

        // First lethal hit: apply shroud and survive at 1 HP
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, (int32)dmgInfo.GetDamage());
        target->CastSpell(target, SPELL_DK_PURGATORY_STACKS, args);
        target->CastSpell(target, SPELL_DK_PURGATORY_MARKER, true);
        target->SetHealth(1);
        absorbAmount = dmgInfo.GetDamage();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_purgatory_absorb::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dk_purgatory_absorb::Absorb, EFFECT_0);
    }
};

// 50462 - Anti-Magic Shell (cast on raid member)
class spell_dk_anti_magic_shell_raid : public AuraScript
{
    bool Load() override
    {
        absorbPct = uint32(GetEffectInfo(EFFECT_0).CalcValue(GetCaster()));
        return true;
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1; // unlimited absorb
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = CalculatePct(dmgInfo.GetDamage(), absorbPct);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_anti_magic_shell_raid::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dk_anti_magic_shell_raid::Absorb, EFFECT_0);
    }

private:
    uint32 absorbPct = 0;
};

// 50461 - Anti-Magic Zone (Honor talent)
class spell_dk_anti_magic_zone : public AuraScript
{
    bool Load() override
    {
        absorbPct = uint32(GetEffectInfo(EFFECT_0).CalcValue(GetCaster()));
        return true;
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = 136800;
        if (Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr)
            amount += int32(player->GetStat(STAT_STRENGTH) * 4);
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = CalculatePct(dmgInfo.GetDamage(), absorbPct);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_anti_magic_zone::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dk_anti_magic_zone::Absorb, EFFECT_0);
    }

private:
    uint32 absorbPct = 0;
};

// 108199 - Gorefiend's Grasp (pull area enemies to target's position)
class spell_dk_gorefiends_grasp : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GOREFIENDS_GRASP_PULL, SPELL_DK_GOREFIENDS_GRASP_JUMP });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* centralTarget = GetExplTargetUnit();
        Unit* hitTarget = GetHitUnit();
        if (!centralTarget || !hitTarget || centralTarget == hitTarget)
            return;

        Position const* dest = GetExplTargetDest();
        centralTarget->CastSpell(hitTarget, SPELL_DK_GOREFIENDS_GRASP_PULL, true);
        hitTarget->CastSpell(*dest, SPELL_DK_GOREFIENDS_GRASP_JUMP, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_gorefiends_grasp::HandleDummy, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 53822 - Death Gate, 187753 - Death Gate (Acherus Fortress)
class spell_dk_death_gate_teleport : public SpellScript
{
    SpellCastResult CheckClass()
    {
        if (GetCaster()->GetClass() != CLASS_DEATH_KNIGHT)
        {
            SetCustomCastResultMessage(SPELL_CUSTOM_ERROR_MUST_BE_DEATH_KNIGHT);
            return SPELL_FAILED_CUSTOM_ERROR;
        }

        if (GetSpellInfo()->Id == SPELL_DK_DEATH_GATE_ACHERUS_FORTRESS)
            return SPELL_CAST_OK;

        if (Player* player = GetCaster()->ToPlayer())
            if (player->IsQuestRewarded(40715))
            {
                // Player has unlocked the Acherus Fortress gate - use that spell instead
                GetCaster()->CastSpell(GetCaster(), SPELL_DK_DEATH_GATE_ACHERUS_FORTRESS, true);
                return SPELL_FAILED_DONT_REPORT;
            }

        return SPELL_CAST_OK;
    }

    void HandleTeleport(SpellEffIndex effIndex)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        // If already at the gate destination zone, send to hearthstone location instead
        uint32 requiredZone = (GetSpellInfo()->Id == SPELL_DK_DEATH_GATE_ACHERUS_FORTRESS) ? 7679 : 139;
        if (player->GetZoneId() == requiredZone)
        {
            PreventHitEffect(effIndex);
            player->TeleportTo(player->m_homebind);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_death_gate_teleport::CheckClass);
        OnEffectHitTarget += SpellEffectFn(spell_dk_death_gate_teleport::HandleTeleport, EFFECT_0, SPELL_EFFECT_TELEPORT_UNITS);
    }
};

// 127344 - Corpse Explosion (Honor talent - target must be a fresh corpse)
class spell_dk_corpse_explosion : public SpellScript
{
    SpellCastResult CheckCast()
    {
        if (Unit* target = GetExplTargetUnit())
            if (!target->isDead() || target->GetDisplayId() != target->GetNativeDisplayId())
                return SPELL_FAILED_TARGET_NOT_DEAD;
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_corpse_explosion::CheckCast);
    }
};

// 152280 - Defile (zero out the absorb effect so it doesn't block damage)
class spell_dk_defile : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_defile::CalculateAmount, EFFECT_3, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 152280 - Defile (periodic driver)
// A second, independent script on the same spell id as spell_dk_defile above (which only
// suppresses an unused absorb effect) - this drives the actual ability: every tick, deals
// damage at each of the caster's own Defile AreaTrigger positions, and grants Defile Mastery
// while at least one enemy is standing inside.
class spell_dk_defile_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_DEFILE_DAMAGE, SPELL_DK_DEFILE_MASTERY });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // The damage spell (156000) is a single target spell (TARGET_UNIT_TARGET_ENEMY). Cast at
        // the AreaTrigger's position it has no target and falls back to whatever the Death Knight
        // has selected, inside the Defile or not - so it is cast on each enemy standing in it.
        for (AreaTrigger* at : caster->GetAreaTriggers(GetId()))
        {
            bool enemyInside = false;
            for (ObjectGuid const& guid : at->GetInsideUnits())
            {
                Unit* unit = ObjectAccessor::GetUnit(*caster, guid);
                if (!unit || !caster->IsValidAttackTarget(unit))
                    continue;

                enemyInside = true;
                caster->CastSpell(unit, SPELL_DK_DEFILE_DAMAGE, true);
            }

            // "if any enemies are standing in the Defile, it [...] increases your Mastery"
            if (enemyInside)
                caster->CastSpell(caster, SPELL_DK_DEFILE_MASTERY, true);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_defile_periodic::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// Spell 152280 - Defile
// AreaTrigger 6212
// Applies/removes the Defile ground-effect debuff as units cross the trigger boundary.
struct at_dk_defile : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            caster->CastSpell(unit, SPELL_DK_DEFILE_DUMMY, true);

        // "While you remain within your Defile, your Scourge Strike will hit all enemies near the target"
        HandleOwnGroundEffectEnter(at, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_DK_DEFILE_DUMMY);
        HandleOwnGroundEffectExit(at, unit);
    }
};

// 238698 - Vampiric Aura (Artifact Power trait)
// Raid-wide targeting, filtered down to the caster plus up to 5 friendly units - the actual
// leech buff is this spell's own DB2 effect data, applied to whichever targets survive this filter.
class spell_dk_vampiric_aura : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        ObjectGuid casterGuid = caster->GetGUID();
        targets.remove_if([casterGuid, caster](WorldObject* obj)
        {
            Unit* target = obj->ToUnit();
            if (!target)
                return true;

            return target->GetGUID() != casterGuid && !target->IsFriendlyTo(caster);
        });

        if (targets.size() > 5)
            Trinity::Containers::RandomResize(targets, 5);
    }

    void Register() override
    {
        // real Vampiric Aura (238698) implicit target is TARGET_UNIT_TARGET_ALLY_OR_RAID, not TARGET_UNIT_TARGET_RAID
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_vampiric_aura::FilterTargets, EFFECT_0, TARGET_UNIT_TARGET_ALLY_OR_RAID);
    }
};

// 199721 - Decomposing Aura (PvP Honor Talent)
// Stacking debuff that decays by 1 stack per tick once the caster strays more than 10 yards
// from the target. Originally documented as blocked on missing AreaTrigger client data
// (one reference source's implementation ties this to a personal-zone AreaTrigger that doesn't exist in
// this repo's areatrigger_create_properties table), but another reference source implements the same
// ability as a plain debuff with this distance-based stack decay instead - no AreaTrigger
// needed at all, so the missing-data blocker doesn't actually apply here.
class spell_dk_decomposing_aura : public AuraScript
{
    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        Unit* caster = GetCaster();
        if (target && caster && caster->GetDistance(target) > 10.0f)
            GetAura()->ModStackAmount(-1);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_decomposing_aura::HandleTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 206967 - Will of the Necropolis
class spell_dk_will_of_the_necropolis : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1; // infinite pool; actual absorb is calculated per hit
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = 0;
        Unit* caster = GetCaster();
        if (!caster)
            return;
        if (caster->GetHealthPct() < float(GetEffectInfo(EFFECT_2).CalcValue(caster)))
            absorbAmount = CalculatePct(dmgInfo.GetDamage(), GetEffectInfo(EFFECT_1).CalcValue(caster));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_will_of_the_necropolis::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dk_will_of_the_necropolis::Absorb, EFFECT_0);
    }
};

// 195181 - Bone Shield
class spell_dk_bone_shield : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1; // absorb pool is unlimited; consumed by losing stacks
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = 0;
        Unit* target = GetTarget();
        if (!target)
            return;

        int32 absorbPerc = GetEffectInfo(EFFECT_4).CalcValue(target);

        // 192558 - Skeletal Shattering (artifact trait): "Each time Bone Shield absorbs damage, it
        // has a chance equal to your Critical Strike chance to absorb an additional $s1% of the damage"
        if (AuraEffect const* skeletalShattering = target->GetAuraEffect(SPELL_DK_SKELETAL_SHATTERING, EFFECT_0))
            if (roll_chance_f(target->GetUnitCriticalChanceDone(BASE_ATTACK)))
                absorbPerc += skeletalShattering->GetAmount();

        absorbAmount = CalculatePct(dmgInfo.GetDamage(), absorbPerc);

        // Physical hits consume one stack
        if (dmgInfo.GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL)
        {
            int32 charges = 1;

            // 211078 - Spectral Deflection: "Attacks that deal more than $s1% of your maximum health
            // will consume an additional Bone Shield charge to further reduce the damage." The
            // second charge reduces what the first one let through by the same percentage.
            if (AuraEffect const* spectralDeflection = target->GetAuraEffect(SPELL_DK_SPECTRAL_DEFLECTION, EFFECT_0))
            {
                if (GetStackAmount() > 1 && dmgInfo.GetDamage() > target->CountPctFromMaxHealth(spectralDeflection->GetAmount()))
                {
                    absorbAmount += CalculatePct(dmgInfo.GetDamage() - absorbAmount, absorbPerc);
                    charges = 2;
                }
            }

            // 221699 - Blood Tap: "Recharge time reduced by $s2 sec whenever a Bone Shield charge is consumed"
            if (target->HasSpell(SPELL_DK_BLOOD_TAP))
            {
                SpellInfo const* bloodTap = sSpellMgr->AssertSpellInfo(SPELL_DK_BLOOD_TAP, DIFFICULTY_NONE);
                if (bloodTap->ChargeCategoryId && bloodTap->GetEffects().size() > std::size_t(EFFECT_1))
                {
                    Seconds recharge(charges * bloodTap->GetEffect(EFFECT_1).CalcValue(target));
                    target->GetSpellHistory()->ModifyChargeRecoveryTime(bloodTap->ChargeCategoryId, -recharge);
                }
            }

            ModStackAmount(-charges);
        }
    }

    void OnStackChange(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (!target)
            return;

        // Ossuary: 5+ stacks grant a secondary buff
        if (AuraEffect* ossuary = target->GetAuraEffect(SPELL_DK_OSSUARY, EFFECT_0))
        {
            if (GetStackAmount() >= ossuary->GetAmount())
            {
                if (!target->HasAura(SPELL_DK_OSSUARY_BUFF))
                    target->CastSpell(target, SPELL_DK_OSSUARY_BUFF, true);
            }
            else
                target->RemoveAurasDueToSpell(SPELL_DK_OSSUARY_BUFF);
        }
    }

    // the Ossuary buff (219788) has no duration of its own: without this it outlived Bone Shield
    // whenever the shield expired or lost its last charges at once
    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DK_OSSUARY_BUFF);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_bone_shield::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dk_bone_shield::Absorb, EFFECT_0);
        OnEffectApply += AuraEffectApplyFn(spell_dk_bone_shield::OnStackChange, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_bone_shield::OnRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 219809 - Tombstone
// "Consume up to $s5 Bone Shield charges. For each charge consumed, you gain $s3 Runic Power and
// absorb damage equal to $s4% of your maximum health."
// The absorb (EFFECT_0) is applied before the energize (EFFECT_1) is handled, so the aura script
// sizes the absorb from the charges that are about to be consumed and the spell script then
// consumes them and sets the Runic Power gain (which has no base value of its own).
class spell_dk_tombstone : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_BONE_SHIELD }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 } });
    }

    void HandleEnergize(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        int32 stacks = 0;
        if (Aura* boneShield = caster->GetAura(SPELL_DK_BONE_SHIELD))
        {
            stacks = std::min<int32>(boneShield->GetStackAmount(), GetEffectInfo(EFFECT_4).CalcValue(caster));
            boneShield->ModStackAmount(-stacks);
        }

        // Runic Power is stored in tenths
        SetEffectValue(stacks * GetEffectInfo(EFFECT_2).CalcValue(caster) * 10);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_tombstone::HandleEnergize, EFFECT_1, SPELL_EFFECT_ENERGIZE);
    }
};

class spell_dk_tombstone_aura : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        // the charges are gone after the cast, a recalculation would zero the absorb
        canBeRecalculated = false;
        amount = 0;
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (Aura const* boneShield = caster->GetAura(SPELL_DK_BONE_SHIELD))
        {
            int32 stacks = std::min<int32>(boneShield->GetStackAmount(), GetEffectInfo(EFFECT_4).CalcValue(caster));
            amount = int32(caster->CountPctFromMaxHealth(GetEffectInfo(EFFECT_3).CalcValue(caster))) * stacks;
        }
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_tombstone_aura::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 66196, 222026 - Frost Strike (Shattering Strikes bonus damage on 5-stack Razorice, and Icy Talons)
class spell_dk_frost_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_ICY_TALONS_BUFF });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // one stack per Frost Strike: the main-hand (222026) and off-hand (66196) strikes both run
        // this script, which gave a dual wielder two stacks per cast
        if (GetSpellInfo()->Id == SPELL_DK_FROST_STRIKE_MAIN_HAND && caster->HasSpell(SPELL_DK_ICY_TALONS))
            caster->CastSpell(caster, SPELL_DK_ICY_TALONS_BUFF, true);

        // 204132 - Tundra Stalker: "Damage of your Frost Strike is increased by $m1% on snared targets"
        if (AuraEffect const* tundraStalker = caster->GetAuraEffect(SPELL_DK_TUNDRA_STALKER, EFFECT_0))
            if (Unit* target = GetHitUnit())
                if (target->HasAuraType(SPELL_AURA_MOD_DECREASE_SPEED))
                    SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), tundraStalker->GetAmount()));

        if (Aura* shatteringStrikes = caster->GetAura(SPELL_DK_SHATTERING_STRIKES))
        {
            Unit* target = GetHitUnit();
            if (!target)
                return;

            // Razorice debuff (51714) at 5 stacks triggers Shattering Strikes bonus
            if (Aura* razorice = target->GetAura(SPELL_DK_RAZORICE, caster->GetGUID()))
                if (razorice->GetStackAmount() == 5)
                {
                    int32 bonusPct = shatteringStrikes->GetSpellInfo()->GetEffect(EFFECT_0).CalcValue(caster);
                    SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), bonusPct));
                    if (GetSpellInfo()->Id == SPELL_DK_FROST_STRIKE_OFF_HAND)
                        razorice->Remove();
                }
        }
    }

    // 204132 - Tundra Stalker: "[...] and critical strike chance increased by $m2% on rooted targets"
    void CalcCritChance(Unit const* victim, float& critChance)
    {
        if (AuraEffect const* tundraStalker = GetCaster()->GetAuraEffect(SPELL_DK_TUNDRA_STALKER, EFFECT_1))
            if (victim->HasAuraType(SPELL_AURA_MOD_ROOT) || victim->HasAuraType(SPELL_AURA_MOD_ROOT_2))
                critChance += float(tundraStalker->GetAmount());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_frost_strike::HandleOnHit, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_dk_frost_strike::CalcCritChance);
    }
};

// 207203 - Frost Shield (absorb proc from Permafrost, capped at 20% max HP)
class spell_dk_frost_shield : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        if (Unit* caster = GetCaster())
            amount = std::min(amount, int32(caster->CountPctFromMaxHealth(20)));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_frost_shield::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 223929 - Necrotic Wound (heal absorb scaled from caster AP)
class spell_dk_necrotic_strike : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(223829, DIFFICULTY_NONE))
            amount = CalculatePct(int32(caster->GetTotalAttackPowerValue(BASE_ATTACK)),
                                  spellInfo->GetEffect(EFFECT_0).CalcValue(caster));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_necrotic_strike::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_HEAL_ABSORB);
    }
};

// 207319 - Corpse Shield (redirect incoming damage to the DK's pet)
class spell_dk_corpse_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_CORPSE_SHIELD_TRANSFER, SPELL_DK_CORPSE_SHIELD_KILL });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = 0;
        Player* target = GetTarget()->ToPlayer();
        if (!target)
            return;

        Pet* pet = target->GetPet();
        if (!pet || !pet->IsAlive())
            return;

        int32 absorbPerc = GetEffectInfo(EFFECT_0).CalcValue(target);
        absorbAmount = CalculatePct(dmgInfo.GetDamage(), absorbPerc);

        // Cap absorb by pet's remaining HP
        if (pet->GetHealth() <= absorbAmount)
        {
            absorbAmount = uint32(pet->GetHealth());
            target->CastSpell(target, SPELL_DK_CORPSE_SHIELD_KILL, true);
        }

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, (int32)absorbAmount);
        target->CastSpell(pet, SPELL_DK_CORPSE_SHIELD_TRANSFER, args);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_corpse_shield::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dk_corpse_shield::Absorb, EFFECT_0);
    }
};

// 206977 - Blood Mirror (Blood talent)
// "Afflict an enemy with Blood Mirror for $d. While active, $s2% of any damage dealt to you is
// redirected to the target." EFFECT_0 is a dummy aura on the enemy, EFFECT_1 the absorb on the
// Death Knight, so the two are separate auras: the spell script hands the enemy's guid to the
// Death Knight's aura once that one exists. The aura script falls back to the unit the caster
// had selected when the aura was applied.
class spell_dk_blood_mirror_aura : public AuraScript
{
public:
    void SetMirrorTarget(ObjectGuid const& guid) { _mirrorTarget = guid; }

private:
    ObjectGuid _mirrorTarget;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOOD_MIRROR_DAMAGE });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (!_mirrorTarget.IsEmpty())
            return;

        if (Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr)
            if (Unit* target = caster->GetSelectedUnit())
                _mirrorTarget = target->GetGUID();
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = 0;
        Unit* caster = GetTarget();
        if (!caster || _mirrorTarget.IsEmpty())
            return;

        Unit* mirrorTarget = ObjectAccessor::GetUnit(*caster, _mirrorTarget);
        if (!mirrorTarget)
            return;

        // $s2 is this absorb effect's own value (20); EFFECT_0's value (25) is not the redirected share
        int32 absorbPct = GetEffectInfo(EFFECT_1).CalcValue(caster);
        absorbAmount = CalculatePct(dmgInfo.GetDamage(), absorbPct);
        if (!absorbAmount)
            return;

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, (int32)absorbAmount);
        caster->CastSpell(mirrorTarget, SPELL_DK_BLOOD_MIRROR_DAMAGE, args);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_blood_mirror_aura::CalculateAmount, EFFECT_1, SPELL_AURA_SCHOOL_ABSORB);
        AfterEffectApply += AuraEffectApplyFn(spell_dk_blood_mirror_aura::OnApply, EFFECT_1, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dk_blood_mirror_aura::Absorb, EFFECT_1);
    }
};

class spell_dk_blood_mirror : public SpellScript
{
    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* enemy = GetExplTargetUnit();
        if (!enemy || enemy == caster)
            return;

        if (Aura* ownAura = caster->GetAura(GetSpellInfo()->Id, caster->GetGUID()))
            if (spell_dk_blood_mirror_aura* script = ownAura->GetScript<spell_dk_blood_mirror_aura>())
                script->SetMirrorTarget(enemy->GetGUID());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dk_blood_mirror::HandleAfterHit);
    }
};

// Removed spell_dk_blood_charge/spell_dk_blood_tap: both bound ids (114851/45529) are confirmed
// absent from this build under any id - no Spell record, no SpellEffect record, no local dump
// entry. Blood Tap's presence for all of Legion (per Warcraft Wiki patch history) doesn't hold up
// against this build's actual client data.

// 205223 - Consumption (Artifact - heals caster for a percent of damage dealt)
class spell_dk_consumption : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_CONSUMPTION_HEAL });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 healAmount = CalculatePct(GetHitDamage(), GetEffectInfo(EFFECT_2).CalcValue(caster));
        caster->CastSpell(caster, SPELL_DK_CONSUMPTION_HEAL,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, healAmount));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_consumption::HandleOnHit, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 220143 - Apocalypse (burst all Festering Wounds on target)
class spell_dk_apocalypse : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DK_FESTERING_WOUND,
            SPELL_DK_FESTERING_WOUND_BURST,
            SPELL_DK_SOUL_REAPER,
            SPELL_DK_SOUL_REAPER_HASTE,
            SPELL_DK_APOCALYPSE_SUMMON
        });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        if (Aura* wounds = target->GetAura(SPELL_DK_FESTERING_WOUND, caster->GetGUID()))
        {
            int32 count = wounds->GetStackAmount();
            int32 cap = GetEffectInfo(EFFECT_2).CalcValue(caster);
            if (count > cap)
                count = cap;

            // "summoning a member of your Army of the Dead for $221180d for each burst Festering
            // Wound": 221180 summons around the caster (creature 111101). 205491, used before, is
            // the same spell for creature 24207 and is not the one the tooltip names.
            BurstFesteringWounds(caster, target, wounds, count);
            for (int32 i = 0; i < count; ++i)
                caster->CastSpell(caster, SPELL_DK_APOCALYPSE_SUMMON, true);
        }
    }

    // 238080 - Death's Harbinger (artifact trait): "Apocalypse grants $s1 Runes upon use". The
    // Runes are Apocalypse's own EFFECT_3, which its tooltip does not mention: it belongs to the
    // trait and is skipped without it.
    void HandleRunes(SpellEffIndex effIndex)
    {
        if (!GetCaster()->HasAura(SPELL_DK_DEATHS_HARBINGER))
            PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_apocalypse::HandleOnHit, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
        OnEffectHitTarget += SpellEffectFn(spell_dk_apocalypse::HandleRunes, EFFECT_3, SPELL_EFFECT_ENERGIZE);
    }
};

// 55090 - Scourge Strike
// 207311 - Clawing Shadows (talent that replaces Scourge Strike, same effect layout)
// 70890 - Scourge Strike (the Shadow half, triggered by 55090)
// "...and causes 1 Festering Wound to burst."
// The weapon strikes are area effects around the target in the client data
// (TARGET_DEST_TARGET_ENEMY / TARGET_UNIT_DEST_AREA_ENEMY, 8 yd) with no target cap: that is the
// "will hit all enemies near the target" of Death and Decay / Defile, and outside of the caster's
// own ground effect (aura 188290, see at_dk_death_and_decay) they only hit the target itself.
class spell_dk_scourge_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DK_FESTERING_WOUND,
            SPELL_DK_FESTERING_WOUND_BURST,
            SPELL_DK_RUNIC_POWER_REGEN,
            SPELL_DK_SOUL_REAPER,
            SPELL_DK_SOUL_REAPER_HASTE,
            SPELL_DK_UNHOLY_FRENZY_BUFF,
            SPELL_DK_BURSTING_SORES_DAMAGE
        });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        // 191494 - Scourge the Unbeliever (artifact trait): "[Clawing Shadows][Scourge Strike] has
        // a $m1% chance to generate $191492m1 Rune"
        if (AuraEffect const* scourgeTheUnbeliever = caster->GetAuraEffect(SPELL_DK_SCOURGE_THE_UNBELIEVER, EFFECT_0))
            if (roll_chance_i(scourgeTheUnbeliever->GetAmount()))
                caster->CastSpell(caster, SPELL_DK_SCOURGE_THE_UNBELIEVER_ENERGIZE, true);

        if (Aura* wounds = target->GetAura(SPELL_DK_FESTERING_WOUND, caster->GetGUID()))
        {
            int32 count = 1;

            // 207305 - Castigator: "Each Scourge Strike critical strike bursts $s2 additional Festering Wound"
            if (IsHitCrit())
                if (AuraEffect const* castigator = caster->GetAuraEffect(SPELL_DK_CASTIGATOR, EFFECT_1))
                    count += castigator->GetAmount();

            BurstFesteringWounds(caster, target, wounds, count);
        }
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (GetCaster()->HasAura(SPELL_DK_DEATH_AND_DECAY_CLEAVE))
            return;

        Unit const* mainTarget = GetExplTargetUnit();
        targets.remove_if([mainTarget](WorldObject const* target) { return target != mainTarget; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_scourge_strike::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);

        // 70890's EFFECT_0 is a dummy as well but must not burst a second wound, and its EFFECT_2
        // is a single target effect
        if (m_scriptSpellId == SPELL_DK_SCOURGE_STRIKE_SHADOW)
            return;

        OnEffectHitTarget += SpellEffectFn(spell_dk_scourge_strike::HandleOnHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_scourge_strike::FilterTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 207127 - Hungering Rune Weapon
// "Gaining $s1 Runes and ${$m2/10} Runic Power [...] every $t1 sec": EFFECT_0 is a periodic
// energize of Runes, which the engine's periodic tick does not turn into ready runes (only the
// direct energize effect does), see GainRunes. The Runic Power effect (EFFECT_1) works as it is.
// "[...] instantly and every $t1 sec": the first gain comes with the cast. The engine does that
// tick itself for a spell flagged to tick on application, so it is only given here without the flag.
class spell_dk_hungering_rune_weapon : public AuraScript
{
    void HandleApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        if (GetSpellInfo()->HasAttribute(SPELL_ATTR5_EXTRA_INITIAL_PERIOD))
            return;

        Unit* target = GetTarget();
        GainRunes(target, aurEff->GetAmount());
        if (AuraEffect const* runicPower = GetEffect(EFFECT_1))
            target->EnergizeBySpell(target, GetSpellInfo(), runicPower->GetAmount(), POWER_RUNIC_POWER);
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        GainRunes(GetTarget(), aurEff->GetAmount());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_hungering_rune_weapon::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_ENERGIZE, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_hungering_rune_weapon::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_ENERGIZE);
    }
};

// Removed spell_dk_festering_wound (the Soul Reaper-pop-grants-a-stack version) and
// spell_dk_dark_transformation_form (the stack-consuming version): both modeled the old
// WotLK/Cata "Shadow Infusion" design (stack up 5 charges, consumed by Dark Transformation).
// Checked TrinityCore-Cata's own reference implementation for corroboration first - it names the
// same id (91342) "SPELL_DK_SHADOW_INFUSION", not "Dark Infusion", confirming the constant name
// itself was wrong here, not just possibly the id. Real Legion Shadow Infusion is a completely
// different, much simpler design: 198943 (confirmed via logs/Spell.csv tooltip - "While your ghoul
// is not transformed, Death Coil will also reduce the remaining cooldown of Dark Transformation")
// - a flat cooldown-reduction proc, not a stacking-and-consuming mechanic at all. Replaced with
// spell_dk_shadow_infusion below, implementing the real mechanic.

// 198943 - Shadow Infusion
// Passive: while the caster's ghoul is not currently Dark Transformed, casting Death Coil reduces
// Dark Transformation's remaining cooldown by the aura's own effect amount.
class spell_dk_shadow_infusion : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_DEATH_COIL, SPELL_DK_DARK_TRANSFORMATION });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        if (!eventInfo.GetSpellInfo() || eventInfo.GetSpellInfo()->Id != SPELL_DK_DEATH_COIL)
            return false;

        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return false;

        Pet* pet = player->GetPet();
        return pet && !pet->HasAura(SPELL_DK_DARK_TRANSFORMATION);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_DK_DARK_TRANSFORMATION, Seconds(-aurEff->GetAmount()));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_shadow_infusion::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dk_shadow_infusion::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 207290, 51460 - Unholy Frenzy / Runic Corruption (stack duration on reapply)
class spell_dk_change_duration : public SpellScript
{
    int32 _prevDuration = 0;

    void HandleBeforeCast()
    {
        if (Unit* caster = GetCaster())
            if (Aura* aura = caster->GetAura(GetSpellInfo()->Id))
                _prevDuration = aura->GetDuration();
    }

    void HandleAfterCast()
    {
        if (Unit* caster = GetCaster())
            if (Aura* aura = caster->GetAura(GetSpellInfo()->Id))
                aura->SetDuration(aura->GetDuration() + _prevDuration);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_dk_change_duration::HandleBeforeCast);
        AfterCast += SpellCastFn(spell_dk_change_duration::HandleAfterCast);
    }
};

// 212472, 212528 - Hook (Death Grip variant - grip target or self-pull if immune)
class spell_dk_hook : public SpellScript
{
    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        if ((target->GetMechanicImmunityMask() & (1 << MECHANIC_GRIP)) || target->HasAuraWithMechanic(1 << MECHANIC_ROOT))
            caster->CastSpell(target, SPELL_DK_DEATH_GRIP_JUMP, true);
        else
            target->CastSpell(caster, SPELL_DK_DEATH_GRIP_JUMP, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_hook::HandleOnHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 253593 - Inexorable Assault
// "While in combat with no enemy within $s1 yards, you gain Inexorable Assault every $253594t1 sec.
// Each stack causes your next autoattack to deal $253597s1 additional Frost damage."
// The talent itself is only an area trigger aura; the client data holds the 1 sec ticker (253594)
// and the stacking buff (253595) as separate spells that nothing casts.
class spell_dk_inexorable_assault : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_INEXORABLE_ASSAULT_PERIODIC });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_DK_INEXORABLE_ASSAULT_PERIODIC, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DK_INEXORABLE_ASSAULT_PERIODIC);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_inexorable_assault::HandleApply, EFFECT_0, SPELL_AURA_AREA_TRIGGER, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_inexorable_assault::HandleRemove, EFFECT_0, SPELL_AURA_AREA_TRIGGER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 253594 - Inexorable Assault (ticker)
class spell_dk_inexorable_assault_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_INEXORABLE_ASSAULT_BUFF }) && ValidateSpellEffect({ { SPELL_DK_INEXORABLE_ASSAULT, EFFECT_0 } });
    }

    static bool IsEnemyWithin(Unit const* unit, float range)
    {
        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(unit, unit, range);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(unit, enemies, check);
        Cell::VisitAllObjects(unit, searcher, range);
        for (Unit const* enemy : enemies)
            if (!enemy->IsCritter() && !enemy->IsTotem() && unit->IsValidAttackTarget(enemy))
                return true;

        return false;
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (!target->IsInCombat())
            return;

        float range = float(sSpellMgr->AssertSpellInfo(SPELL_DK_INEXORABLE_ASSAULT, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(target));
        if (!IsEnemyWithin(target, range))
            target->CastSpell(target, SPELL_DK_INEXORABLE_ASSAULT_BUFF, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_inexorable_assault_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 253595 - Inexorable Assault (buff)
// One proc charge for the whole stack: the next autoattack spends every stack, so the damage
// spell is cast once per stack ("Each stack causes your next autoattack to deal [...] additional").
class spell_dk_inexorable_assault_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_INEXORABLE_ASSAULT_DAMAGE });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* victim = eventInfo.GetActionTarget();
        if (!victim)
            return;

        for (uint8 i = 0; i < GetStackAmount(); ++i)
            GetTarget()->CastSpell(victim, SPELL_DK_INEXORABLE_ASSAULT_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_inexorable_assault_buff::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 196770 - Remorseless Winter
// 204135 - Frozen Center: "Your Remorseless Winter also freezes all targets within $233395A1
// yards, rooting them in place for $233395d when cast."
class spell_dk_remorseless_winter : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FROZEN_CENTER_ROOT });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_DK_FROZEN_CENTER))
            caster->CastSpell(caster, SPELL_DK_FROZEN_CENTER_ROOT, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_remorseless_winter::HandleAfterCast);
    }
};

// 195679 - Bloodworms
// "Your auto attack critical strikes have a chance to summon a Bloodworm." The chance is the
// aura's procs per minute and the summon its trigger spell; only the critical strike condition is
// not expressed there. The worm itself is npc_pet_dk_bloodworm.
class spell_dk_bloodworms : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) != 0;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_bloodworms::CheckProc);
    }
};

// 197509 - Bloodworm (burst)
// Kills the worm and heals its master: "healing you for $s3% of your missing health" (195679).
// The heal effect has no value of its own.
class spell_dk_bloodworm_burst : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DK_BLOODWORMS, EFFECT_2 } });
    }

    void HandleHeal(SpellEffIndex /*effIndex*/)
    {
        Unit* master = GetHitUnit();
        int32 pct = sSpellMgr->AssertSpellInfo(SPELL_DK_BLOODWORMS, DIFFICULTY_NONE)->GetEffect(EFFECT_2).CalcValue(master);
        SetHitHeal(int32(CalculatePct(master->GetMaxHealth() - master->GetHealth(), pct)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_bloodworm_burst::HandleHeal, EFFECT_1, SPELL_EFFECT_HEAL_PCT);
    }
};

// 211947 - Shadow Empowerment
// Cast by the Death Knight as he spends Runic Power (see playerScript_dk_runic_power_procs). The
// spell hits allies around him; only his own Val'kyr Battlemaiden is meant.
class spell_dk_shadow_empowerment : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        ObjectGuid casterGuid = GetCaster()->GetGUID();
        targets.remove_if([casterGuid](WorldObject const* target)
        {
            Creature const* creature = target->ToCreature();
            return !creature || creature->GetEntry() != NPC_DK_VALKYR_BATTLEMAIDEN || creature->GetOwnerGUID() != casterGuid;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_shadow_empowerment::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 198715 - Val'kyr Strike
// The Val'kyr casts it with her Death Knight as original caster (npc_pet_dk_valkyr_battlemaiden),
// so the damage bonus is the Death Knight's and her own Shadow Empowerment (211947, "Damage dealt
// increased by $w1%") has to be applied here.
class spell_dk_valkyr_strike : public SpellScript
{
    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        if (GetOriginalCaster() == caster)
            return;

        if (AuraEffect const* empowerment = caster->GetAuraEffect(SPELL_DK_SHADOW_EMPOWERMENT, EFFECT_0))
            SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), empowerment->GetAmount()));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dk_valkyr_strike::HandleOnHit);
    }
};

// Abilities of the Risen Ally (ghoul / geist) and of Sludge Belcher's abomination. Each is a dummy
// effect in the client data whose tooltip names the spell it stands for, and a second one for
// "Dark Transformation:" (63560 on the pet):
//  47468 - Claw            -> 91776 Claw            / 91778 Sweeping Claws
//  47481 - Gnaw            -> 91800 Gnaw            / 91797 Monstrous Blow
//  47482 - Leap            -> 91809 Leap            / 91802 Shambling Rush
//  47484 - Huddle          -> 91838 Huddle          / 91837 Putrid Bulwark
// 212333 - Cleaver         -> 212335 Cleaver        / 212338 Vile Gas
// 212336 - Smash           -> 91800 Gnaw            / 212337 Powerful Smash
// 212384 - Protective Bile -> 212385 Protective Bile / 212383 Gastric Bloat
// 212468 - Hook            -> 212469 Hook           / 212470 Flesh Hook
class spell_dk_pet_ability : public SpellScript
{
public:
    spell_dk_pet_ability(uint32 spellId, uint32 transformedSpellId) : _spellId(spellId), _transformedSpellId(transformedSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _spellId, _transformedSpellId });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), caster->HasAura(SPELL_DK_DARK_TRANSFORMATION) ? _transformedSpellId : _spellId, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_pet_ability::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    uint32 _spellId;
    uint32 _transformedSpellId;
};

// 47468 - Claw, 212333 - Cleaver
// 207272 - Infected Claws: "Your [abomination's Cleaver][ghoul's Claw] attack has a $s1% chance to
// cause a Festering Wound on the target." The wound has to be the Death Knight's, so the pet
// casts it with its owner as original caster.
class spell_dk_infected_claws : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FESTERING_WOUND });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* pet = GetCaster();
        Unit* owner = pet->GetOwner();
        if (!owner)
            return;

        AuraEffect const* infectedClaws = owner->GetAuraEffect(SPELL_DK_INFECTED_CLAWS, EFFECT_0);
        if (!infectedClaws || !roll_chance_i(infectedClaws->GetAmount()))
            return;

        pet->CastSpell(GetHitUnit(), SPELL_DK_FESTERING_WOUND, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(owner->GetGUID()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_infected_claws::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Procs whose condition is a spell: the client data gives the aura its proc flags and chance, the
// spell that is meant comes from the tooltip.
//
// 192548 - Blood Feast (artifact trait): "Heart Strike heals you for $m1% of the damage it deals"
class spell_dk_blood_feast : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOOD_FEAST_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() && damageInfo->GetSpellInfo() && damageInfo->GetSpellInfo()->Id == SPELL_DK_HEART_STRIKE;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DK_BLOOD_FEAST_HEAL, CastSpellExtraArgs(aurEff)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()))));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_blood_feast::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_blood_feast::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 192557 - Rattling Bones (artifact trait): "Marrowrend has a $h% chance to generate an additional
// charge of Bone Shield"
class spell_dk_rattling_bones : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_DK_MARROWREND;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_rattling_bones::CheckProc);
    }
};

// 189180 - Mirror Ball (artifact trait): "Anti-Magic Shell also removes all harmful magic effects
// when activated"
class spell_dk_mirror_ball : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_DK_ANTI_MAGIC_SHELL;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_mirror_ball::CheckProc);
    }
};

// 207142 - Avalanche: "While Pillar of Frost is active, your melee critical strikes cause jagged
// icicles to fall on your nearby enemies"
class spell_dk_avalanche : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) != 0 && GetTarget()->HasAura(SPELL_DK_PILLAR_OF_FROST);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_avalanche::CheckProc);
    }
};

// 233396 - Delirium (honor talent): "Your Howling Blast and Frost Strike apply Delirium to the target"
class spell_dk_delirium : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        switch (spellInfo->Id)
        {
            case SPELL_DK_HOWLING_BLAST:
            case SPELL_DK_FROST_STRIKE:
            case SPELL_DK_FROST_STRIKE_MAIN_HAND:
            case SPELL_DK_FROST_STRIKE_OFF_HAND:
                return true;
            default:
                return false;
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_delirium::CheckProc);
    }
};

// 199724 - Pandemic (honor talent): "When you use Outbreak, all enemies within $199799A1 yards
// afflicted by your diseases take $199799m1 Shadow damage and the duration of your diseases on
// them are refreshed"
class spell_dk_pandemic : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_DK_OUTBREAK;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_pandemic::CheckProc);
    }
};

// 199799 - Pandemic (damage and disease refresh)
class spell_dk_pandemic_damage : public SpellScript
{
    static constexpr std::array<uint32, 3> Diseases = { SPELL_DK_VIRULENT_PLAGUE, SPELL_DK_BLOOD_PLAGUE, SPELL_DK_FROST_FEVER };

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        ObjectGuid casterGuid = GetCaster()->GetGUID();
        targets.remove_if([casterGuid](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            if (!unit)
                return true;

            for (uint32 disease : Diseases)
                if (unit->HasAura(disease, casterGuid))
                    return false;

            return true;
        });
    }

    void HandleRefresh(SpellEffIndex /*effIndex*/)
    {
        for (uint32 disease : Diseases)
            if (Aura* aura = GetHitUnit()->GetAura(disease, GetCaster()->GetGUID()))
                aura->RefreshDuration();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_pandemic_damage::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_dk_pandemic_damage::HandleRefresh, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 77535 - Blood Shield
// 192567 - Unending Thirst (artifact trait): "While Blood Shield is active, you gain $216019s1%
// Leech and damage dealt by Death Strike is increased by $216019s2%"
class spell_dk_blood_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_UNENDING_THIRST_BUFF });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_DK_UNENDING_THIRST))
            target->CastSpell(target, SPELL_DK_UNENDING_THIRST_BUFF, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DK_UNENDING_THIRST_BUFF);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_blood_shield::HandleApply, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_blood_shield::HandleRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 233411 - Blood for Blood (honor talent)
// "Sacrifices $m2% of your total health to increase the damage done by your Heart Strike": the
// damage bonus is the aura, the health is taken here. It cannot kill.
class spell_dk_blood_for_blood : public SpellScript
{
    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (GetSpellInfo()->GetEffects().size() <= std::size_t(EFFECT_1))
            return;

        int64 sacrifice = int64(caster->CountPctFromMaxHealth(GetEffectInfo(EFFECT_1).CalcValue(caster)));
        sacrifice = std::min<int64>(sacrifice, int64(caster->GetHealth()) - 1);
        if (sacrifice > 0)
            caster->ModifyHealth(-sacrifice);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_blood_for_blood::HandleAfterCast);
    }
};

void AddSC_deathknight_spell_scripts()
{
    RegisterSpellScript(spell_dk_advantage_t10_4p);
    RegisterSpellScript(spell_dk_anti_magic_shell);
    RegisterSpellScript(spell_dk_anti_magic_shell_raid);
    RegisterSpellScript(spell_dk_anti_magic_zone);
    RegisterSpellScriptWithArgs(spell_dk_apply_bone_shield, "spell_dk_marrowrend_apply_bone_shield", EFFECT_2);
    // Removed "spell_dk_deaths_caress_apply_bone_shield": real Death's Caress (195292) tooltip
    // is "dealing Shadow damage and applying Blood Plague" only - no Bone Shield stacks at all in
    // this build (only 2 real effects, neither DUMMY; Bone Shield generation via Death's Caress
    // is a later Blood DK rework). Marrowrend above is genuine Legion content and is untouched.
    RegisterSpellScript(spell_dk_apocalypse);
    RegisterSpellScript(spell_dk_scourge_strike);
    RegisterSpellScript(spell_dk_outbreak);
    RegisterSpellScript(spell_dk_outbreak_periodic);
    RegisterSpellScript(spell_dk_virulent_plague);
    RegisterSpellScript(spell_dk_virulent_eruption);
    RegisterSpellScript(spell_dk_epidemic);
    RegisterSpellScript(spell_dk_epidemic_aoe);
    RegisterSpellScript(spell_dk_outbreak_aoe_dummy);
    RegisterSpellScript(spell_dk_debilitating_infestation);
    RegisterSpellScript(spell_dk_cadaverous_pallor);
    RegisterSpellScript(spell_dk_chill_streak_cast);
    RegisterSpellScript(spell_dk_chill_streak_bounce);
    RegisterSpellScript(spell_dk_chill_streak);
    RegisterSpellAndAuraScriptPair(spell_dk_chill_streak_damage, spell_dk_chill_streak_damage_aura);
    RegisterSpellScript(spell_dk_zombie_explosion);
    RegisterSpellScript(spell_dk_cold_heart);
    RegisterSpellScript(spell_dk_empower_rune_weapon);
    RegisterSpellScript(spell_dk_chilblains);
    RegisterSpellScript(spell_dk_obliterate);
    RegisterSpellScript(spell_dk_obliterate_damage);
    RegisterSpellScript(spell_dk_frostscythe);
    RegisterSpellScript(spell_dk_icecap);
    RegisterSpellScript(spell_dk_remorseless_winter_damage);
    RegisterSpellScript(spell_dk_hungering_rune_weapon);
    RegisterSpellScript(spell_dk_frozen_pulse);
    RegisterSpellScript(spell_dk_glacial_advance);
    RegisterSpellScript(spell_dk_bonestorm);
    RegisterSpellScript(spell_dk_bonestorm_damage);
    RegisterSpellScript(spell_dk_dark_succor);
    RegisterSpellScript(spell_dk_sudden_doom);
    RegisterSpellScript(spell_dk_army_transform);
    RegisterSpellScript(spell_dk_blood_boil);
    RegisterSpellAndAuraScriptPair(spell_dk_blood_mirror, spell_dk_blood_mirror_aura);
    RegisterSpellScript(spell_dk_bone_shield);
    RegisterSpellScript(spell_dk_change_duration);
    RegisterSpellScript(spell_dk_consumption);
    RegisterSpellScript(spell_dk_corpse_explosion);
    RegisterSpellScript(spell_dk_corpse_shield);
    RegisterSpellScript(spell_dk_crimson_scourge);
    RegisterSpellScript(spell_dk_dancing_rune_weapon);
    RegisterSpellScript(spell_dk_dark_simulacrum);
    RegisterSpellScript(spell_dk_dark_simulacrum_buff);
    RegisterSpellScript(spell_dk_death_and_decay);
    RegisterSpellScript(spell_dk_death_and_decay_damage);
    RegisterSpellScript(spell_dk_death_coil);
    RegisterSpellScript(spell_dk_death_gate);
    RegisterSpellScript(spell_dk_death_gate_teleport);
    RegisterSpellScript(spell_dk_defile);
    RegisterSpellScript(spell_dk_defile_periodic);
    RegisterAreaTriggerAI(at_dk_defile);
    RegisterAreaTriggerAI(at_dk_death_and_decay);
    RegisterSpellScript(spell_dk_vampiric_aura);
    RegisterSpellScript(spell_dk_decomposing_aura);
    RegisterSpellScript(spell_dk_desecrated_ground);
    RegisterSpellScript(spell_dk_death_grip_initial);
    RegisterSpellScript(spell_dk_death_pact);
    RegisterSpellScript(spell_dk_death_strike);
    RegisterSpellScript(spell_dk_death_strike_enabler);
    RegisterSpellScript(spell_dk_blighted_rune_weapon);
    RegisterSpellScript(spell_dk_festering_strike);
    RegisterSpellScript(spell_dk_shadow_infusion);
    RegisterSpellScript(spell_dk_frost_shield);
    RegisterSpellScript(spell_dk_frost_strike);
    RegisterSpellScript(spell_dk_ghoul_explode);
    RegisterSpellScript(spell_dk_glyph_of_scourge_strike_script);
    RegisterSpellScript(spell_dk_gorefiends_grasp);
    RegisterSpellScript(spell_dk_heartbreaker);
    RegisterSpellScript(spell_dk_hook);
    RegisterSpellScript(spell_dk_howling_blast);
    RegisterSpellScript(spell_dk_howling_blast_aoe);
    RegisterSpellScript(spell_dk_mark_of_blood);
    RegisterSpellScript(spell_dk_necrosis);
    RegisterSpellScript(spell_dk_necrotic_strike);
    RegisterSpellScript(spell_dk_permafrost);
    RegisterSpellScript(spell_dk_pet_geist_transform);
    RegisterSpellScript(spell_dk_pet_skeleton_transform);
    RegisterSpellScript(spell_dk_pillar_of_frost);
    RegisterSpellScript(spell_dk_purgatory);
    RegisterSpellScript(spell_dk_purgatory_absorb);
    RegisterSpellScript(spell_dk_pvp_4p_bonus);
    RegisterSpellScript(spell_dk_raise_dead);
    RegisterSpellScript(spell_dk_rime);
    RegisterSpellScript(spell_dk_t20_2p_rune_empowered);
    RegisterSpellAndAuraScriptPair(spell_dk_tombstone, spell_dk_tombstone_aura);
    RegisterSpellScript(spell_dk_vampiric_blood);
    RegisterSpellScript(spell_dk_will_of_the_necropolis);
    RegisterSpellScript(spell_dk_inexorable_assault);
    RegisterSpellScript(spell_dk_inexorable_assault_periodic);
    RegisterSpellScript(spell_dk_inexorable_assault_buff);
    RegisterSpellScript(spell_dk_remorseless_winter);
    RegisterSpellScript(spell_dk_bloodworms);
    RegisterSpellScript(spell_dk_bloodworm_burst);
    RegisterSpellScript(spell_dk_shadow_empowerment);
    RegisterSpellScript(spell_dk_valkyr_strike);
    RegisterSpellScriptWithArgs(spell_dk_pet_ability, "spell_dk_pet_claw", SPELL_DK_PET_CLAW, SPELL_DK_PET_SWEEPING_CLAWS);
    RegisterSpellScriptWithArgs(spell_dk_pet_ability, "spell_dk_pet_gnaw", SPELL_DK_PET_GNAW, SPELL_DK_PET_MONSTROUS_BLOW);
    RegisterSpellScriptWithArgs(spell_dk_pet_ability, "spell_dk_pet_leap", SPELL_DK_PET_LEAP, SPELL_DK_PET_SHAMBLING_RUSH);
    RegisterSpellScriptWithArgs(spell_dk_pet_ability, "spell_dk_pet_huddle", SPELL_DK_PET_HUDDLE, SPELL_DK_PET_PUTRID_BULWARK);
    RegisterSpellScriptWithArgs(spell_dk_pet_ability, "spell_dk_pet_cleaver", SPELL_DK_PET_CLEAVER, SPELL_DK_PET_VILE_GAS);
    RegisterSpellScriptWithArgs(spell_dk_pet_ability, "spell_dk_pet_smash", SPELL_DK_PET_GNAW, SPELL_DK_PET_POWERFUL_SMASH);
    RegisterSpellScriptWithArgs(spell_dk_pet_ability, "spell_dk_pet_protective_bile", SPELL_DK_PET_PROTECTIVE_BILE, SPELL_DK_PET_GASTRIC_BLOAT);
    RegisterSpellScriptWithArgs(spell_dk_pet_ability, "spell_dk_pet_hook", SPELL_DK_PET_HOOK, SPELL_DK_PET_FLESH_HOOK);
    RegisterSpellScript(spell_dk_infected_claws);
    RegisterSpellScript(spell_dk_blood_feast);
    RegisterSpellScript(spell_dk_rattling_bones);
    RegisterSpellScript(spell_dk_mirror_ball);
    RegisterSpellScript(spell_dk_avalanche);
    RegisterSpellScript(spell_dk_delirium);
    RegisterSpellScript(spell_dk_pandemic);
    RegisterSpellScript(spell_dk_pandemic_damage);
    RegisterSpellScript(spell_dk_blood_shield);
    RegisterSpellScript(spell_dk_blood_for_blood);
    new playerScript_dk_runic_power_procs();
}
