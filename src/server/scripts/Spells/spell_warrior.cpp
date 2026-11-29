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
 * Scripts for spells with SPELLFAMILY_WARRIOR and SPELLFAMILY_GENERIC spells used by warrior players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_warr_".
 */

#include "ScriptMgr.h"
#include "Item.h"
#include "Map.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellScript.h"

enum WarriorSpells
{
    SPELL_WARRIOR_AVATAR                            = 107574,
    SPELL_WARRIOR_BATTLE_CRY                        = 1719,
    SPELL_WARRIOR_BATTLE_SCARS                      = 200857,
    SPELL_WARRIOR_BATTLE_SCARS_BUFF                 = 200954,
    SPELL_WARRIOR_BATTLE_TRANCE_BUFF                = 213858,
    SPELL_WARRIOR_BEST_SERVED_COLD                  = 202560,
    SPELL_WARRIOR_BLADESTORM                        = 227847,
    SPELL_WARRIOR_BLADESTORM_OFFHAND                = 95738,
    SPELL_WARRIOR_BLOODBATH_DOT                     = 113344,
    SPELL_WARRIOR_BLOODCRAZE                        = 200859,
    SPELL_WARRIOR_BLOODTHIRST_HEAL                  = 117313,
    SPELL_WARRIOR_BOUNDING_STRIDE                   = 202163,
    SPELL_WARRIOR_BOUNDING_STRIDE_SPEED             = 202164,
    SPELL_WARRIOR_CHARGE                            = 34846,
    SPELL_WARRIOR_CHARGE_ABILITY                    = 100,
    SPELL_WARRIOR_CLEAVE                            = 845,
    SPELL_WARRIOR_CLEAVE_BUFF                       = 188923,
    SPELL_WARRIOR_CLEAVE_RANK_2                     = 231833,
    SPELL_WARRIOR_CHARGE_DROP_FIRE_PERIODIC         = 126661,
    SPELL_WARRIOR_CHARGE_EFFECT                     = 198337,
    SPELL_WARRIOR_CHARGE_ROOT_EFFECT                = 105771,
    SPELL_WARRIOR_CHARGE_SLOW_EFFECT                = 236027,
    SPELL_WARRIOR_COLOSSUS_SMASH                    = 167105,
    SPELL_WARRIOR_COLOSSUS_SMASH_AURA               = 208086,
    // 97462 is the Commanding Shout cast itself (a DUMMY on every raid member in range), 97463 is the
    // max health buff it applies
    SPELL_WARRIOR_COMMANDING_SHOUT_BUFF             = 97463,
    SPELL_WARRIOR_CORRUPTED_BLOOD_OF_ZAKAJZ_DOT     = 209569,
    SPELL_WARRIOR_DEATH_AND_GLORY                   = 238148,
    SPELL_WARRIOR_DEMORALIZING_SHOUT                = 1160,
    SPELL_WARRIOR_DRAGON_SCALES_BUFF                = 203581,
    SPELL_WARRIOR_ENDLESS_RAGE_HONOR_TALENT         = 198877,
    SPELL_WARRIOR_EXECUTE                           = 163201,
    SPELL_WARRIOR_EXECUTE_FURY                      = 5308,
    SPELL_WARRIOR_EXECUTE_FURY_PVP                  = 217956,
    SPELL_WARRIOR_EXECUTE_OFFHAND                   = 163558,
    SPELL_WARRIOR_EXECUTE_OFFHAND_PVP               = 217957,
    SPELL_WARRIOR_EXECUTE_PVP                       = 217955,
    SPELL_WARRIOR_EXECUTIONERS_PRECISION_DEBUFF     = 242188,
    SPELL_WARRIOR_EXPLOIT_THE_WEAKNESS              = 209494,
    SPELL_WARRIOR_ENRAGE                            = 184362,
    SPELL_WARRIOR_ENRAGE_PASSIVE                    = 184361,
    SPELL_WARRIOR_FERVOR_OF_BATTLE                  = 202316,
    SPELL_WARRIOR_FRESH_MEAT_TALENT                 = 215568,
    SPELL_WARRIOR_FURIOUS_CHARGE                    = 202224,
    SPELL_WARRIOR_FURIOUS_CHARGE_BUFF               = 202225,
    SPELL_WARRIOR_FURIOUS_SLASH                     = 100130,
    SPELL_WARRIOR_FURIOUS_SLASH_RANK_2              = 231824,
    SPELL_WARRIOR_GLYPH_OF_THE_BLAZING_TRAIL        = 123779,
    SPELL_WARRIOR_HAMSTRING                         = 1715,
    SPELL_WARRIOR_HEAVY_REPERCUSSIONS               = 203177,
    SPELL_WARRIOR_HELYAS_SCORN                      = 243223,
    SPELL_WARRIOR_HEROIC_LEAP                       = 6544,
    // Long-lived, stable id (used unchanged from Cataclysm onward per WebSearch/Wowhead patch
    // history) - corroborated by two independent reference sources' own SPELL_WARRIOR_HEROIC_LEAP_DAMAGE.
    SPELL_WARRIOR_HEROIC_LEAP_DAMAGE                = 52174,
    // real id "[DND] Cosmetic Heroic Leap (Dest)" - its own EFFECT_2 (TRIGGER_MISSILE) natively
    // casts 52174, no script needed (178368 has no such trigger and was never the right id)
    SPELL_WARRIOR_HEROIC_LEAP_JUMP                  = 94954,
    SPELL_WARRIOR_IGNORE_PAIN                       = 190456,
    SPELL_WARRIOR_IN_FOR_THE_KILL                   = 248621,
    SPELL_WARRIOR_IN_FOR_THE_KILL_HASTE             = 248622,
    SPELL_WARRIOR_IMPENDING_VICTORY                 = 202168,
    SPELL_WARRIOR_IMPENDING_VICTORY_HEAL            = 202166,
    SPELL_WARRIOR_INSPIRING_PRESENCE                = 222944,
    SPELL_WARRIOR_INTERVENE_TRIGGER                 = 147833,
    SPELL_WARRIOR_LAST_STAND                        = 12975,
    SPELL_WARRIOR_LEAVE_NO_MAN_BEHIND               = 199037,
    SPELL_WARRIOR_LEAVE_NO_MAN_BEHIND_BUFF          = 199038,
    SPELL_WARRIOR_MASSACRE                          = 206315,
    SPELL_WARRIOR_MIGHT_OF_THE_VRYKUL_BUFF          = 188783,
    SPELL_WARRIOR_MORTAL_STRIKE                     = 12294,
    // 115804 is the single target debuff Mortal Strike's own description points at; 213667 is the
    // area version (TARGET_UNIT_SRC_AREA_ENEMY) and would hit every enemy around the warrior
    SPELL_WARRIOR_MORTAL_WOUNDS                     = 115804,
    SPELL_WARRIOR_NEVER_SURRENDER                   = 202561,
    SPELL_WARRIOR_OATHBLOOD                         = 238112,
    SPELL_WARRIOR_ODYNS_CHAMPION                    = 200872,
    SPELL_WARRIOR_ODYNS_FURY                        = 214871,
    SPELL_WARRIOR_ODYNS_GLORY                       = 243228,
    SPELL_WARRIOR_ONE_AGAINST_MANY                  = 209462,
    SPELL_WARRIOR_OPPORTUNITY_STRIKES_DAMAGE        = 203178,
    SPELL_WARRIOR_OUTBURST                          = 206320,
    SPELL_WARRIOR_OVERPOWER                         = 7384,
    SPELL_WARRIOR_PRECISE_STRIKES                   = 248195,
    SPELL_WARRIOR_RAMPAGE                           = 184367,
    SPELL_WARRIOR_RAVAGER_DAMAGE                    = 156287,
    SPELL_WARRIOR_RAVAGER_ENERGIZE                  = 248439,
    SPELL_WARRIOR_RAVAGER_PARRY                     = 227744, // real "Ravager" companion spell, native SPELL_AURA_MOD_PARRY_PERCENT (+35%)
    SPELL_WARRIOR_RAVAGER_SUMMON                    = 227876,
    SPELL_WARRIOR_RAVAGER_VISUAL                    = 153709,
    NPC_WARRIOR_RAVAGER                             = 76168,
    SPELL_WARRIOR_REFLECTIVE_PLATING                = 188672,
    SPELL_WARRIOR_REVENGE                           = 6572,
    SPELL_WARRIOR_SAFEGUARD                         = 223657,
    SPELL_WARRIOR_SAFEGUARD_SPLIT_DAMAGE            = 223658,
    SPELL_WARRIOR_SECOND_WIND                       = 29838,
    SPELL_WARRIOR_SECOND_WIND_DAMAGED               = 202149,
    SPELL_WARRIOR_SECOND_WIND_HEAL                  = 202147,
    SPELL_WARRIOR_SHADOW_OF_THE_COLOSSUS            = 198807,
    SPELL_WARRIOR_SHARPEN_BLADE                     = 198817,
    SPELL_WARRIOR_SHARPEN_BLADE_DEBUFF              = 198819,
    SPELL_WARRIOR_SHIELD_BLOCK_AURA                 = 132404,
    SPELL_WARRIOR_SHIELD_SLAM                       = 23922,
    SPELL_WARRIOR_SHIELD_SLAM_MARKER                = 224324,
    SPELL_WARRIOR_SHIELD_SLAM_RANK_2                = 231834,
    SPELL_WARRIOR_SHIELD_WALL                       = 871,
    SPELL_WARRIOR_SHOCKWAVE                         = 46968,
    SPELL_WARRIOR_SHOCKWAVE_STUN                    = 132168,
    SPELL_WARRIOR_SLAM_ARMS                         = 1464,
    SPELL_WARRIOR_SLAUGHTERHOUSE                    = 199204,
    SPELL_WARRIOR_STOICISM                          = 70845,
    SPELL_WARRIOR_STORM_BOLT_STUN                   = 132169,
    SPELL_WARRIOR_SUDDEN_DEATH                      = 52437,
    SPELL_WARRIOR_TACTICAL_ADVANCE                  = 209483,
    SPELL_WARRIOR_TACTICAL_ADVANCE_BUFF             = 209484,
    SPELL_WARRIOR_TACTICIAN_CD                      = 199854,
    SPELL_WARRIOR_TASTE_FOR_BLOOD                   = 206333,
    SPELL_WARRIOR_TAUNT                             = 355,
    SPELL_WARRIOR_THUNDER_CLAP                      = 6343,
    SPELL_WARRIOR_THUNDERSTRUCK                     = 199045,
    SPELL_WARRIOR_THUNDERSTRUCK_STUN                = 199042,
    SPELL_WARRIOR_TOUCH_OF_ZAKAJZ_HEAL              = 209933,
    SPELL_WARRIOR_TRAUMA_EFFECT                     = 215537,
    SPELL_WARRIOR_UNRIVALED_STRENGTH_EFFECT         = 200977,
    SPELL_WARRIOR_VICTORIOUS                        = 32216,
    SPELL_WARRIOR_VICTORY_RUSH_HEAL                 = 118779,
    SPELL_WARRIOR_VOID_CLEAVE                       = 209573,
    SPELL_WARRIOR_VOID_CLEAVE_DAMAGE                = 209700,
    SPELL_WARRIOR_WARBREAKER                        = 209577, // real Legion Artifact ability id (262161 is a later-expansion remake id)
    SPELL_WARRIOR_WARBRINGER                        = 103828,
    SPELL_WARRIOR_WARBRINGER_DAMAGE                 = 7922,
    SPELL_WARRIOR_WARBRINGER_STUN                   = 237744,
    SPELL_WARRIOR_WARPATH                           = 199086,
    SPELL_WARRIOR_WARPATH_STUN                      = 199085,
    SPELL_WARRIOR_WHIRLWIND_ARMS                    = 1680,
    SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA             = 85739,
    SPELL_WARRIOR_WRECKING_BALL_EFFECT              = 215570,
    SPELL_WARRIOR_WAR_MACHINE_AURA                  = 215566,

    // Ignore Pain talent interactions
    SPELL_WARRIOR_RENEWED_FURY                      = 202288,
    SPELL_WARRIOR_RENEWED_FURY_EFFECT               = 202289,
    SPELL_WARRIOR_VENGEANCE_AURA                    = 202572,
    SPELL_WARRIOR_VENGEANCE_REVENGE                 = 202573, // next Revenge costs less, granted by Ignore Pain
    SPELL_WARRIOR_VENGEANCE_IGNORE_PAIN             = 202574  // next Ignore Pain costs less, granted by Revenge
};

enum WarriorMisc
{
    SPELL_VISUAL_BLAZING_CHARGE = 26423
};

// Execute exists under three ids in this build: Arms (163201), Fury (5308) and the honor talent
// override (217955)
static bool IsExecute(SpellInfo const* spellInfo)
{
    switch (spellInfo->Id)
    {
        case SPELL_WARRIOR_EXECUTE:
        case SPELL_WARRIOR_EXECUTE_FURY:
        case SPELL_WARRIOR_EXECUTE_PVP:
            return true;
        default:
            return false;
    }
}

// 231834 - Shield Slam (Rank 2)
// "Devastate, Thunder Clap, and Revenge have a $s1% chance to reset the remaining cooldown on Shield Slam."
// The passive is a plain DUMMY, so each of the three abilities rolls it from its own script.
static void RollShieldSlamReset(Unit* caster)
{
    AuraEffect const* shieldSlamRank2 = caster->GetAuraEffect(SPELL_WARRIOR_SHIELD_SLAM_RANK_2, EFFECT_0);
    if (!shieldSlamRank2 || !roll_chance_i(shieldSlamRank2->GetAmount()))
        return;

    caster->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_SHIELD_SLAM, true);
    caster->CastSpell(caster, SPELL_WARRIOR_SHIELD_SLAM_MARKER, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
}

// Spell scripts also run on partitioned continent maps, where another unit can be owned by a different partition
// worker than the unit the script runs for. Casts, auras applied by casts and damage are guarded by the engine, a
// direct change of another unit is not: the action runs now when the executing thread may touch the unit, and
// otherwise at the map's serial barrier with the unit resolved again by GUID. The action must capture GUIDs only,
// never pointers.
template <typename Action>
static void RunOnWarriorUnitWhenSafe(Unit* unit, Action&& action)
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

// 152278 - Anger Management
// "Every $?c1[$s1][$s2] Rage you spend reduces the remaining cooldown on Battle Cry$?c1[ and Bladestorm]
// [, Last Stand, Shield Wall, and Demoralizing Shout] by 1 sec." - EFFECT_0 (20 Rage) is the Arms value,
// EFFECT_1 (10 Rage) the Protection one. Fury cannot take this talent in 7.3.5 (its row 7 column 1 is Bladestorm).
class spell_warr_anger_management_proc : public AuraScript
{
    static bool ValidateProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo, ChrSpecialization spec)
    {
        if (aurEff->GetAmount() <= 0)
            return false;

        Player const* player = eventInfo.GetActor()->ToPlayer();
        if (!player)
            return false;

        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return false;

        if (procSpell->GetPowerTypeCostAmount(POWER_RAGE).value_or(0) <= 0)
            return false;

        return player->GetPrimarySpecialization() == spec;
    }

    static bool CheckArmsProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        return ValidateProc(aurEff, eventInfo, ChrSpecialization::WarriorArms);
    }

    static bool CheckProtectionProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        return ValidateProc(aurEff, eventInfo, ChrSpecialization::WarriorProtection);
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARRIOR_BATTLE_CRY,
            SPELL_WARRIOR_BLADESTORM,
            SPELL_WARRIOR_LAST_STAND,
            SPELL_WARRIOR_SHIELD_WALL,
            SPELL_WARRIOR_DEMORALIZING_SHOUT
        });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo, std::span<int32 const> spellIds) const
    {
        int32 rageCost = *eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_RAGE) / 10; // db values are 10x the actual rage cost
        float multiplier  = static_cast<float>(rageCost) / static_cast<float>(aurEff->GetAmount());
        Milliseconds cooldownMod = -duration_cast<Milliseconds>(multiplier * CooldownReduction);

        for (int32 spellId : spellIds)
            GetTarget()->GetSpellHistory()->ModifyCooldown(spellId, cooldownMod);
    }

    void OnProcArms(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        HandleProc(aurEff, eventInfo, ArmsSpellIds);
    }

    void OnProcProtection(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        HandleProc(aurEff, eventInfo, ProtectionSpellIds);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_anger_management_proc::CheckArmsProc, EFFECT_0, SPELL_AURA_DUMMY);
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_anger_management_proc::CheckProtectionProc, EFFECT_1, SPELL_AURA_DUMMY);

        OnEffectProc += AuraEffectProcFn(spell_warr_anger_management_proc::OnProcArms, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warr_anger_management_proc::OnProcProtection, EFFECT_1, SPELL_AURA_DUMMY);
    }

    static constexpr FloatMilliseconds CooldownReduction = 1s;
    static constexpr std::array<int32, 2> ArmsSpellIds = { SPELL_WARRIOR_BATTLE_CRY, SPELL_WARRIOR_BLADESTORM };
    static constexpr std::array<int32, 4> ProtectionSpellIds =
    {
        SPELL_WARRIOR_BATTLE_CRY, SPELL_WARRIOR_LAST_STAND, SPELL_WARRIOR_SHIELD_WALL, SPELL_WARRIOR_DEMORALIZING_SHOUT
    };
};

// 107574 - Avatar
class spell_warr_avatar : public SpellScript
{
    void HandleRemoveImpairingAuras(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->RemoveMovementImpairingAuras(true);
    }

    void Register() override
    {
        // real Avatar (107574) only has 3 effects - SCRIPT_EFFECT is at EFFECT_1, not EFFECT_5
        OnEffectHitTarget += SpellEffectFn(spell_warr_avatar::HandleRemoveImpairingAuras, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 184362 - Enrage
// 200857 - Battle Scars (Fury artifact trait): "Increases maximum health by $s1% during Enrage." The trait is a
// DUMMY whose amount grows with its rank; the health buff is 200954, kept exactly as long as Enrage.
class spell_warr_battle_scars : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_BATTLE_SCARS, SPELL_WARRIOR_BATTLE_SCARS_BUFF });
    }

    void HandleApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        AuraEffect const* battleScars = target->GetAuraEffect(SPELL_WARRIOR_BATTLE_SCARS, EFFECT_0);
        if (!battleScars)
            return;

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(battleScars->GetAmount());
        args.AddSpellMod(SPELLVALUE_DURATION, GetDuration());
        target->CastSpell(target, SPELL_WARRIOR_BATTLE_SCARS_BUFF, args);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_WARRIOR_BATTLE_SCARS_BUFF);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warr_battle_scars::HandleApply, EFFECT_0, SPELL_AURA_MOD_MELEE_RANGED_HASTE_2,
            AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warr_battle_scars::HandleRemove, EFFECT_0, SPELL_AURA_MOD_MELEE_RANGED_HASTE_2,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 213857 - Battle Trance (honor talent)
// "After you Raging Blow the same target twice, you go into a trance causing you to regenerate $213858m2% of your
// health and generate ${$213858m1/10} Rage every $213858t1 sec for $213858d. Using Raging Blow on a new target will
// cancel this effect." spell_proc restricts the proc to the Raging Blow cast itself (not its two weapon strikes).
class spell_warr_battle_trance : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_BATTLE_TRANCE_BUFF });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        return eventInfo.GetActionTarget() != nullptr;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* warrior = GetTarget();
        ObjectGuid targetGuid = eventInfo.GetActionTarget()->GetGUID();
        if (targetGuid != _lastTarget)
        {
            _lastTarget = targetGuid;
            _hits = 1;
            warrior->RemoveAurasDueToSpell(SPELL_WARRIOR_BATTLE_TRANCE_BUFF);
            return;
        }

        if (++_hits < RequiredHits)
            return;

        _hits = 0;
        warrior->CastSpell(warrior, SPELL_WARRIOR_BATTLE_TRANCE_BUFF, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_battle_trance::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_battle_trance::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    ObjectGuid _lastTarget;
    uint32 _hits = 0;

    static constexpr uint32 RequiredHits = 2;
};

// 18499 - Berserker Rage
// "$?(a206320&s184361)[Also Enrages you for $184362d.][]" - Outburst (206320) is a plain cooldown
// spellmod, the Enrage itself has to be cast from here.
class spell_warr_berserker_rage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_OUTBURST, SPELL_WARRIOR_ENRAGE_PASSIVE, SPELL_WARRIOR_ENRAGE });
    }

    void HandleEnrage() const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_WARRIOR_OUTBURST) && caster->HasAura(SPELL_WARRIOR_ENRAGE_PASSIVE))
            caster->CastSpell(caster, SPELL_WARRIOR_ENRAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_berserker_rage::HandleEnrage);
    }
};

// 227847 - Bladestorm (Arms), 46924 - Bladestorm (Fury talent)
// Removed spell_warr_bladestorm and spell_warr_bladestorm_new: the first blocked the three aura effects of 227847 and
// cast 222634 in their place, whose PERIODIC_DUMMY the second turned into a cast of 50622 every second. 227847 (like
// 46924, which was never bound) is itself a 1 sec SPELL_AURA_PERIODIC_TRIGGER_SPELL for 50622 with the same immunity
// effects, so the engine runs it from its own data and the warrior carries the aura the client expects.

// 95738 - Bladestorm Offhand
// Only Fury Warriors dual-wield, so only Fury should deal offhand damage during Bladestorm.
class spell_warr_bladestorm_offhand : public SpellScript
{
    void HandleOnHit(SpellEffIndex effIndex)
    {
        Player* caster = GetCaster()->ToPlayer();
        if (!caster || caster->GetPrimarySpecialization() != ChrSpecialization::WarriorFury)
        {
            PreventHitDamage();
            PreventHitDefaultEffect(effIndex);
            PreventHitEffect(effIndex);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_bladestorm_offhand::HandleOnHit, EFFECT_0, SPELL_EFFECT_NORMALIZED_WEAPON_DMG);
        OnEffectHitTarget += SpellEffectFn(spell_warr_bladestorm_offhand::HandleOnHit, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 12292 - Bloodbath
// "For $d, your melee attacks and abilities cause the target to bleed for $s1% additional damage over
// $113344d." The remaining damage of a bleed that is already running is rolled into the new one.
class spell_warr_bloodbath : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_BLOODBATH_DOT });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return false;

        if (!eventInfo.GetActionTarget() || eventInfo.GetActionTarget() == GetTarget())
            return false;

        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return !spellInfo || spellInfo->Id != SPELL_WARRIOR_BLOODBATH_DOT;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();
        Unit* target = eventInfo.GetActionTarget();

        SpellInfo const* bleedInfo = sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_BLOODBATH_DOT, GetCastDifficulty());
        uint32 const maxTicks = bleedInfo->GetMaxTicks();
        if (!maxTicks)
            return;

        int32 damage = CalculatePct(int32(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount());
        if (AuraEffect const* oldBleed = target->GetAuraEffect(SPELL_WARRIOR_BLOODBATH_DOT, EFFECT_0, caster->GetGUID()))
            damage += oldBleed->GetAmount() * int32(oldBleed->GetRemainingTicks());

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(damage / int32(maxTicks));
        caster->CastSpell(target, SPELL_WARRIOR_BLOODBATH_DOT, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_bloodbath::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_bloodbath::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 213871 - Bodyguard (honor talent)
// "Protect an ally, causing $m1% of all Physical damage they take to be transfered to you. When the target takes
// Physical damage, your Shield Slam cooldown has a $h% chance to be reset. Bodyguard is cancelled if the target is
// further than $m2 yards from you." EFFECT_0 is the native SPLIT_DAMAGE_PCT, EFFECT_1 a 1 sec PERIODIC_DUMMY holding
// the distance. The proc chance and the Physical school come from the spell data and spell_proc.
class spell_warr_bodyguard : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SHIELD_SLAM });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster || !GetTarget()->IsWithinDist(caster, float(aurEff->GetAmount())))
            Remove();
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() > 0;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();

        // the aura runs on the protected ally, the cooldown belongs to the warrior
        if (Unit* caster = GetCaster())
            RunOnWarriorUnitWhenSafe(caster, [](Unit* warrior)
            {
                warrior->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_SHIELD_SLAM, true);
            });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_bodyguard::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        DoCheckProc += AuraCheckProcFn(spell_warr_bodyguard::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_bodyguard::HandleProc, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 23881 - Bloodthirst
class spell_warr_bloodthirst : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_BLOODTHIRST_HEAL, SPELL_WARRIOR_TASTE_FOR_BLOOD })
            && ValidateSpellEffect(
            {
                { SPELL_WARRIOR_FRESH_MEAT_TALENT, EFFECT_1 },
                { SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA, EFFECT_2 },
                { SPELL_WARRIOR_SLAUGHTERHOUSE, EFFECT_2 }
            });
    }

    // 85739 - Meat Cleaver: "Your next Bloodthirst [...] strikes up to $w1 additional targets for $w3% damage."
    // The additional targets come from its own chain target spellmod (EFFECT_0); EFFECT_2 holds the damage
    // percentage. The buff is spent when the cast goes off, so the value is taken before that.
    void HandleBeforeCast()
    {
        if (AuraEffect const* meatCleaver = GetCaster()->GetAuraEffect(SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA, EFFECT_2))
            _additionalTargetDamagePct = meatCleaver->GetAmount();
    }

    // 215568 - Fresh Meat: "Bloodthirst has a $s1% increased critical strike chance against targets above
    // $s2% health." Both effects are plain DUMMY auras.
    void CalcCritChance(Unit const* victim, float& critChance) const
    {
        Unit const* caster = GetCaster();
        AuraEffect const* bonus = caster->GetAuraEffect(SPELL_WARRIOR_FRESH_MEAT_TALENT, EFFECT_0);
        AuraEffect const* healthPct = caster->GetAuraEffect(SPELL_WARRIOR_FRESH_MEAT_TALENT, EFFECT_1);
        if (bonus && healthPct && victim && victim->HealthAbovePct(healthPct->GetAmount()))
            critChance += float(bonus->GetAmount());
    }

    void CastHeal(SpellEffIndex /*effIndex*/) const
    {
        if (GetHitUnit() != GetExplTargetUnit())
            return;

        Unit* caster = GetCaster();
        CastSpellExtraArgs args = CastSpellExtraArgsInit
        {
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        };

        // 200859 - Bloodcraze (Fury artifact trait): "While you are below 20% health, Bloodthirst restores an
        // additional $s1% of your health." The trait is a DUMMY, the threshold is only in its description.
        if (AuraEffect const* bloodcraze = caster->GetAuraEffect(SPELL_WARRIOR_BLOODCRAZE, EFFECT_0))
            if (caster->HealthBelowPct(BloodcrazeHealthPct))
                args.AddSpellBP0(sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_BLOODTHIRST_HEAL, GetCastDifficulty())->GetEffect(EFFECT_0).CalcValue()
                    + bloodcraze->GetAmount());

        caster->CastSpell(caster, SPELL_WARRIOR_BLOODTHIRST_HEAL, args);
    }

    void HandleDamage()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (target != GetExplTargetUnit())
        {
            if (_additionalTargetDamagePct)
                SetHitDamage(CalculatePct(GetHitDamage(), *_additionalTargetDamagePct));
            return;
        }

        // 199204 - Slaughterhouse (honor talent): "When you use Bloodthirst, the damage is increased by $m1% and the
        // cooldown is reduced by $m2 sec for every $m3% health the target is missing."
        AuraEffect const* slaughterhouse = caster->GetAuraEffect(SPELL_WARRIOR_SLAUGHTERHOUSE, EFFECT_0);
        if (!slaughterhouse)
            return;

        SpellInfo const* slaughterhouseInfo = slaughterhouse->GetSpellInfo();
        int32 const healthStep = slaughterhouseInfo->GetEffect(EFFECT_2).CalcValue(caster);
        if (healthStep <= 0)
            return;

        int32 const steps = int32(100.0f - target->GetHealthPct()) / healthStep;
        if (steps <= 0)
            return;

        SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), steps * slaughterhouse->GetAmount()));
        caster->GetSpellHistory()->ModifyCooldown(GetSpellInfo(), -Seconds(steps * slaughterhouseInfo->GetEffect(EFFECT_1).CalcValue(caster)));
    }

    // 206333 - Taste for Blood (granted by Furious Slash, see spell_warr_furious_slash) lasts
    // "until it next deals a critical strike"
    void HandleAfterHit() const
    {
        if (IsHitCrit())
            GetCaster()->RemoveAurasDueToSpell(SPELL_WARRIOR_TASTE_FOR_BLOOD);
    }

    // 238112 - Oathblood (Fury artifact trait): "Bloodthirst has a $s1% chance to trigger a second Bloodthirst."
    // The trait is a DUMMY without proc data. The second Bloodthirst is a triggered cast and cannot trigger a third.
    void HandleOathblood() const
    {
        if (GetSpell()->IsTriggered())
            return;

        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        AuraEffect const* oathblood = caster->GetAuraEffect(SPELL_WARRIOR_OATHBLOOD, EFFECT_0);
        if (!oathblood || !target || !target->IsAlive() || !roll_chance_i(oathblood->GetAmount()))
            return;

        caster->CastSpell(target, GetSpellInfo()->Id, CastSpellExtraArgsInit
        {
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    // real Bloodthirst (23881) EFFECT_0 is SPELL_EFFECT_NORMALIZED_WEAPON_DMG, not SCHOOL_DAMAGE;
    // binding to 23881 confirmed correct against the live DB.
    void Register() override
    {
        BeforeCast += SpellCastFn(spell_warr_bloodthirst::HandleBeforeCast);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_warr_bloodthirst::CalcCritChance);
        OnEffectHitTarget += SpellEffectFn(spell_warr_bloodthirst::CastHeal, EFFECT_0, SPELL_EFFECT_NORMALIZED_WEAPON_DMG);
        OnHit += SpellHitFn(spell_warr_bloodthirst::HandleDamage);
        AfterHit += SpellHitFn(spell_warr_bloodthirst::HandleAfterHit);
        AfterCast += SpellCastFn(spell_warr_bloodthirst::HandleOathblood);
    }

    Optional<int32> _additionalTargetDamagePct;

    static constexpr int32 BloodcrazeHealthPct = 20;
};

// Removed spell_warr_brutal_vitality: Brutal Vitality (384036) is Dragonflight 10.0.0 content
// (an exclusive choice node with Fueled by Violence), confirmed absent from this build and never
// bound in spell_script_names.

// 100 - Charge
class spell_warr_charge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_CHARGE_EFFECT, SPELL_WARRIOR_FURIOUS_CHARGE_BUFF, SPELL_WARRIOR_COLOSSUS_SMASH });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), SPELL_WARRIOR_CHARGE_EFFECT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });

        // 202224 - Furious Charge: "Charge also increases the healing from your next Bloodthirst by $202225s1%."
        if (caster->HasAura(SPELL_WARRIOR_FURIOUS_CHARGE))
            caster->CastSpell(caster, SPELL_WARRIOR_FURIOUS_CHARGE_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });

        // 198807 - Shadow of the Colossus (honor talent): "Charge resets the cooldown of your Colossus Smash". The
        // extra Rage is a native spellmod of the talent.
        if (caster->HasAura(SPELL_WARRIOR_SHADOW_OF_THE_COLOSSUS))
            caster->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_COLOSSUS_SMASH, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_charge::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 126661 - Warrior Charge Drop Fire Periodic
class spell_warr_charge_drop_fire_periodic : public AuraScript
{
    void DropFireVisual(AuraEffect const* aurEff)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        if (target->IsSplineEnabled())
        {
            Movement::Location from = target->movespline->ComputePosition();
            Movement::Location to = target->movespline->ComputePosition(aurEff->GetPeriod());

            int32 fireCount = std::lround((to - from).length());

            for (int32 i = 0; i < fireCount; ++i)
            {
                int32 timeOffset = i * aurEff->GetPeriod() / fireCount;
                Movement::Location loc = target->movespline->ComputePosition(timeOffset);
                target->SendPlaySpellVisual(Position(loc.x, loc.y, loc.z), SPELL_VISUAL_BLAZING_CHARGE, 0, 0, 1.f, true);
            }
        }
    }

    void Register() override
    {
        // real 126661 EFFECT_0 is SPELL_AURA_PERIODIC_TRIGGER_SPELL, not PERIODIC_DUMMY
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_charge_drop_fire_periodic::DropFireVisual, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 198337 - Charge Effect
class spell_warr_charge_effect : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_WARRIOR_CHARGE_ROOT_EFFECT,
            SPELL_WARRIOR_CHARGE_SLOW_EFFECT,
            SPELL_WARRIOR_CHARGE_DROP_FIRE_PERIODIC,
            SPELL_WARRIOR_WARBRINGER_DAMAGE,
            SPELL_WARRIOR_WARBRINGER_STUN
        });
    }

    void HandleCharge(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        CastSpellExtraArgs const args = CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK & ~TRIGGERED_CAST_DIRECTLY,
            .TriggeringSpell = GetSpell()
        };

        if (caster->HasAura(SPELL_WARRIOR_GLYPH_OF_THE_BLAZING_TRAIL))
            caster->CastSpell(target, SPELL_WARRIOR_CHARGE_DROP_FIRE_PERIODIC, args);

        caster->CastSpell(target, SPELL_WARRIOR_CHARGE_ROOT_EFFECT, args);
        caster->CastSpell(target, SPELL_WARRIOR_CHARGE_SLOW_EFFECT, args);

        // 103828 - Warbringer: "Charge/Intercept now deals $7922s1 damage to all enemies within $7922A1 yds
        // of the target, and stuns them for $237744d." Both spells pick their own area around the target.
        if (caster->HasAura(SPELL_WARRIOR_WARBRINGER))
        {
            caster->CastSpell(target, SPELL_WARRIOR_WARBRINGER_DAMAGE, args);
            caster->CastSpell(target, SPELL_WARRIOR_WARBRINGER_STUN, args);
        }
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_warr_charge_effect::HandleCharge, EFFECT_0, SPELL_EFFECT_CHARGE);
    }
};

// 845 - Cleave
// 231833 - Cleave (Rank 2): "For each target Cleave hits, up to $188923u, your next Whirlwind deals $188923s1% more
// damage." The rank 2 passive is a plain DUMMY; the buff (188923) is a stacking Whirlwind damage spellmod, spent by
// spell_warr_whirlwind_arms.
// 209462 - One Against Many (Arms artifact trait): "Cleave increases damage dealt by your next Whirlwind by an
// additional $s1% for each target hit." - added to the value of each stack.
// 209573 - Void Cleave (Arms artifact trait): "When Cleave strikes at least $s1 targets, Strom'kar releases a burst
// of void energy, dealing $209700s1 Shadow damage to all nearby enemies."
class spell_warr_cleave : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_CLEAVE_BUFF, SPELL_WARRIOR_VOID_CLEAVE_DAMAGE });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        int64 const targets = GetUnitTargetCountForEffect(EFFECT_0);
        if (targets <= 0)
            return;

        if (caster->HasAura(SPELL_WARRIOR_CLEAVE_RANK_2))
        {
            SpellInfo const* buffInfo = sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_CLEAVE_BUFF, GetCastDifficulty());

            CastSpellExtraArgs args = CastSpellExtraArgsInit
            {
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            };
            args.AddSpellMod(SPELLVALUE_AURA_STACK, int32(std::min<int64>(targets, std::max<uint32>(buffInfo->StackAmount, 1))));
            if (AuraEffect const* oneAgainstMany = caster->GetAuraEffect(SPELL_WARRIOR_ONE_AGAINST_MANY, EFFECT_0))
                args.AddSpellBP0(buffInfo->GetEffect(EFFECT_0).CalcValue(caster) + oneAgainstMany->GetAmount());

            caster->CastSpell(caster, SPELL_WARRIOR_CLEAVE_BUFF, args);
        }

        if (AuraEffect const* voidCleave = caster->GetAuraEffect(SPELL_WARRIOR_VOID_CLEAVE, EFFECT_0))
            if (targets >= int64(voidCleave->GetAmount()))
                caster->CastSpell(caster, SPELL_WARRIOR_VOID_CLEAVE_DAMAGE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                    .TriggeringSpell = GetSpell()
                });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_cleave::HandleAfterCast);
    }
};

// 167105 - Colossus Smash
// 209577 - Warbreaker
class spell_warr_colossus_smash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_COLOSSUS_SMASH_AURA });
    }

    void HandleHit()
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_COLOSSUS_SMASH_AURA, true);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_warr_colossus_smash::HandleHit);
    }
};

// 71 - Defensive Stance
// Removed spell_warr_defensive_stance: it granted 50 * damage / max health Rage on every damaging hit
// taken, which is exactly what Unit::RewardRage already does for a Protection warrior victim
// (Unit::DealDamage calls it for every Rage user) - with the script bound the Rage was granted twice.

// 209567 - Corrupted Blood of Zakajz (Arms artifact trait 209566)
// "For $209567d after activating Battle Cry, Strom'kar radiates shadowy energy, causing all your attacks to deal an
// additional $209567s1% damage as Shadow over $209569d." The trait applies this buff natively (PROC_TRIGGER_SPELL,
// restricted to Battle Cry by spell_proc); the buff is a DUMMY that turns damage dealt into the 209569 periodic,
// keeping what an earlier application still had to deal.
class spell_warr_corrupted_blood_of_zakajz : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_CORRUPTED_BLOOD_OF_ZAKAJZ_DOT });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return false;

        if (!eventInfo.GetActionTarget() || eventInfo.GetActionTarget() == GetTarget())
            return false;

        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return !spellInfo || spellInfo->Id != SPELL_WARRIOR_CORRUPTED_BLOOD_OF_ZAKAJZ_DOT;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();
        Unit* target = eventInfo.GetActionTarget();

        uint32 const maxTicks = sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_CORRUPTED_BLOOD_OF_ZAKAJZ_DOT, GetCastDifficulty())->GetMaxTicks();
        if (!maxTicks)
            return;

        int32 damage = CalculatePct(int32(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount());
        if (AuraEffect const* oldDot = target->GetAuraEffect(SPELL_WARRIOR_CORRUPTED_BLOOD_OF_ZAKAJZ_DOT, EFFECT_0, caster->GetGUID()))
            damage += oldDot->GetAmount() * int32(oldDot->GetRemainingTicks());

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(damage / int32(maxTicks));
        caster->CastSpell(target, SPELL_WARRIOR_CORRUPTED_BLOOD_OF_ZAKAJZ_DOT, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_corrupted_blood_of_zakajz::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_corrupted_blood_of_zakajz::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 20243 - Devastate
class spell_warr_devastate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SHIELD_SLAM, SPELL_WARRIOR_SHIELD_SLAM_MARKER });
    }

    void HandleAfterCast() const
    {
        RollShieldSlamReset(GetCaster());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_devastate::HandleAfterCast);
    }
};

// 236279 - Devastator
class spell_warr_devastator : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } }) && ValidateSpellInfo({ SPELL_WARRIOR_SHIELD_SLAM, SPELL_WARRIOR_SHIELD_SLAM_MARKER });
    }

    void OnProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        if (GetTarget()->GetSpellHistory()->HasCooldown(SPELL_WARRIOR_SHIELD_SLAM))
        {
            if (roll_chance_i(GetEffectInfo(EFFECT_1).CalcValue()))
            {
                GetTarget()->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_SHIELD_SLAM, true);
                GetTarget()->CastSpell(GetTarget(), SPELL_WARRIOR_SHIELD_SLAM_MARKER, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
            }
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_devastator::OnProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 118000 - Dragon Roar
// Removed spell_warr_dragon_roar: modeled the older WoD-era Dragon Roar (knockback on hit via a
// separate trigger spell, 118895 - confirmed absent from this build). Real Legion 118000
// (confirmed via SpellEffect.db2) is just SCHOOL_DAMAGE (EFFECT_0) + a self MOD_DAMAGE_PERCENT_DONE
// buff (EFFECT_1, matching its own tooltip's "increasing all damage you deal" line) - no
// knockback component at all, both effects natively handled, no script needed.

// 214871 - Odyn's Fury
// Warswords of the Valarjar artifact ability. The spell's own DB2 data carries an unwanted
// absorb component on this effect - disable it, matching the same pattern already used for
// spell_pal_holy_shield in spell_paladin.cpp.
class spell_warr_odyns_fury : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warr_odyns_fury::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 184361 - Enrage
// "Bloodthirst critical strikes or activating Berserker Rage will Enrage you" and Rampage ("Enrages you
// and unleashes a series of 5 brutal strikes"). The Berserker Rage half needs the Outburst talent and is
// handled by spell_warr_berserker_rage. Fresh Meat (215568) only raises Bloodthirst's critical strike
// chance, see spell_warr_bloodthirst.
// spell_proc restricts this aura to Bloodthirst/Rampage in PROC_SPELL_PHASE_FINISH, where the hit mask
// is the union of every target hit by the cast.
class spell_warr_enrage_proc : public AuraScript
{
    static bool IsBloodthirst(SpellInfo const* spellInfo)
    {
        return spellInfo->IsAffected(SPELLFAMILY_WARRIOR, { 0x0, 0x400, 0x0, 0x0 });
    }

    static bool IsRampage(SpellInfo const* spellInfo)
    {
        // family flag taken from the spellmods that change Rampage's cost (Massacre 206316, Carnage 202922)
        return spellInfo->IsAffected(SPELLFAMILY_WARRIOR, { 0x0, 0x0, 0x0, 0x1000 });
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_ENRAGE });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        if (IsRampage(spellInfo))
            return true;

        return IsBloodthirst(spellInfo) && (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) != 0;
    }

    void HandleProc(ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* auraTarget = GetTarget();

        auraTarget->CastSpell(nullptr, SPELL_WARRIOR_ENRAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell()
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_enrage_proc::CheckProc);
        OnProc += AuraProcFn(spell_warr_enrage_proc::HandleProc);
    }
};

// 163201 - Execute (Arms)
// 217955 - Execute (Arms, Death Row honor talent: usable below 25% health)
// "Attempts to finish off a foe, causing $sw2 Physical damage, and consuming up to $<extraCost> additional
// Rage to deal up to ${$sw2*$m4/10} additional damage. [...] If your foe survives, $s5% of the Rage spent
// is refunded."
// 163201: EFFECT_3 is the extra Rage cap (10, raised to 30 by Execute (Rank 2) 231830, a flat spellmod on that
// effect); every 10 extra Rage add the base damage once more. EFFECT_4 (30) is the refund percentage.
// $<extraCost> is the cap reduced by the percentage spellmods Dauntless (202297 EFFECT_1) and Battle Cry with
// Deadly Calm (1719 EFFECT_4) put on Execute's EFFECT_2: less Rage buys the same additional damage.
// 217955: "consuming up to $m3 additional Rage to deal up to ${$sw2*3} additional damage" - the cap is the
// absolute value of EFFECT_2 (an ENERGIZE of -30, which must not run as an energize), the same two spellmods
// apply to it directly, and the additional damage is the same 10 Rage for 100%.
// The extra Rage is added to the spell's own Rage cost when it is taken (SpellScript::OnTakePower).
class spell_warr_execute : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARRIOR_EXECUTE, EFFECT_4 }, { SPELL_WARRIOR_EXECUTE_PVP, EFFECT_4 } });
    }

    bool Load() override
    {
        return GetSpellInfo()->Id == SPELL_WARRIOR_EXECUTE || GetSpellInfo()->Id == SPELL_WARRIOR_EXECUTE_PVP;
    }

    // The extra Rage is added to the cost the spell pays, so everything that reads the Rage a cast spent
    // (Tactician, Anger Management) counts it
    void OnTakePower(SpellPowerCost& powerCost) override
    {
        if (powerCost.Power != POWER_RAGE)
            return;

        Unit* caster = GetCaster();

        // Power values are stored as 10x the displayed Rage
        _baseRageCost = powerCost.Amount;
        if (GetSpellInfo()->Id == SPELL_WARRIOR_EXECUTE_PVP)
        {
            _maxBonusDamagePct = std::abs(GetEffectInfo(EFFECT_2).CalcValue()) * 10;
            _maxExtraRage = std::abs(GetEffectInfo(EFFECT_2).CalcValue(caster)) * 10;
        }
        else
        {
            _maxBonusDamagePct = GetEffectInfo(EFFECT_3).CalcValue(caster) * 10;
            _maxExtraRage = int32(caster->ApplyEffectModifiers(GetSpellInfo(), EFFECT_2, double(_maxBonusDamagePct)));
        }

        _extraRageSpent = std::clamp(caster->GetPower(POWER_RAGE) - _baseRageCost, 0, std::max(_maxExtraRage, 0));
        powerCost.Amount += _extraRageSpent;
    }

    void PreventEnergize(SpellEffIndex effIndex)
    {
        if (GetSpellInfo()->Id == SPELL_WARRIOR_EXECUTE_PVP)
            PreventHitDefaultEffect(effIndex);
    }

    void HandleDamage()
    {
        if (_extraRageSpent <= 0 || _maxExtraRage <= 0)
            return;

        SetHitDamage(GetHitDamage() + int32(CalculatePct(float(GetHitDamage()), float(_maxBonusDamagePct) * float(_extraRageSpent) / float(_maxExtraRage))));
    }

    void HandleRefund()
    {
        // Sweeping Strikes lets Execute hit more than one target, the refund is decided by the main one
        Unit* target = GetHitUnit();
        if (!target || target != GetExplTargetUnit() || !target->IsAlive())
            return;

        Unit* caster = GetCaster();
        if (int32 refund = CalculatePct(_baseRageCost + _extraRageSpent, GetEffectInfo(EFFECT_4).CalcValue(caster)))
            caster->ModifyPower(POWER_RAGE, refund);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_execute::PreventEnergize, EFFECT_2, SPELL_EFFECT_ENERGIZE);
        OnHit += SpellHitFn(spell_warr_execute::HandleDamage);
        AfterHit += SpellHitFn(spell_warr_execute::HandleRefund);
    }

    int32 _baseRageCost = 0;
    int32 _maxExtraRage = 0;
    int32 _maxBonusDamagePct = 0;
    int32 _extraRageSpent = 0;
};

// 5308 - Execute (Fury)
// 217956 - Execute (Fury, Death Row honor talent: usable below 25% health)
// "Attempt to finish off a wounded foe, causing ${$sw2+$163558sw2} Physical damage." The spell itself only strikes
// with the main hand; the off-hand strike (163558, and 217957 for the honor talent version) is a spell of its own
// that no effect triggers.
class spell_warr_execute_fury : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_EXECUTE_OFFHAND, SPELL_WARRIOR_EXECUTE_OFFHAND_PVP });
    }

    bool Load() override
    {
        return GetSpellInfo()->Id == SPELL_WARRIOR_EXECUTE_FURY || GetSpellInfo()->Id == SPELL_WARRIOR_EXECUTE_FURY_PVP;
    }

    void HandleOffHand(SpellEffIndex /*effIndex*/) const
    {
        Player* caster = GetCaster()->ToPlayer();
        if (!caster || !caster->GetWeaponForAttack(OFF_ATTACK, true))
            return;

        uint32 const offHandSpellId = GetSpellInfo()->Id == SPELL_WARRIOR_EXECUTE_FURY_PVP ? SPELL_WARRIOR_EXECUTE_OFFHAND_PVP : SPELL_WARRIOR_EXECUTE_OFFHAND;
        caster->CastSpell(GetHitUnit(), offHandSpellId, CastSpellExtraArgsInit
        {
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_execute_fury::HandleOffHand, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 238147 - Executioner's Precision
// Legion artifact trait: Execute makes the next Mortal Strike deal bonus damage, stacking up
// to 2 times (confirmed via Wowhead/Wowpedia - the Legion-era version of this mechanic, before
// a later-expansion redesign turned it into a talent with different numbers). This filter-only
// aura's job is restricting the proc to Execute casts; the stacking bonus-damage effect itself
// is left to this spell's own DB2-defined aura effect data, matching the same self-contained
// pattern used elsewhere in this file (e.g. Chain Reaction, Massacre, Frenzy).
class spell_warr_executioners_precision : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && IsExecute(eventInfo.GetSpellInfo());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_executioners_precision::CheckProc);
    }
};

// 207982 - Focused Rage (Arms)
// Filter-only aura restricting its proc to Mortal Strike; the actual rage-cost-reduction
// effect is left to this spell's own DB2-defined effect data, matching the same self-contained
// pattern used elsewhere in this file. NOTE: the Protection version of "Focused Rage" is
// deliberately NOT ported as a separate class here - ArgusCore's existing spell_warr_ignore_pain
// already implements the equivalent Vengeance-triggered rage-cost-reduction mechanic
// (SPELL_WARRIOR_VENGEANCE_AURA / SPELL_WARRIOR_VENGEANCE_REVENGE) under a different
// structure (triggered from Ignore Pain's own cast rather than a separate Shield Slam proc);
// porting a separate spell_warr_focused_rage_prot class on top of that would risk
// double-granting the same buff via two different trigger paths.
class spell_warr_focused_rage_arms : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_WARRIOR_MORTAL_STRIKE;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_focused_rage_arms::CheckProc);
    }
};

// 206313 - Frenzy
// Stacking haste buff (up to 3 stacks, confirmed via Wowhead/WoWDB) that only Furious Slash
// (100130) can trigger/refresh. This filter-only aura's job is restricting which spell counts
// as the trigger; the stacking/haste/duration behavior itself is left to this spell's own
// DB2-defined aura effect data, matching the same self-contained pattern used elsewhere in
// this file (e.g. Chain Reaction, Massacre).
class spell_warr_frenzy : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_WARRIOR_FURIOUS_SLASH;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_frenzy::CheckProc);
    }
};

// 215571 - Frothing Berserker
// Removed spell_warr_frothing_berserker: EFFECT_0 is SPELL_AURA_TRIGGER_SPELL_ON_POWER_AMOUNT (1000 Rage,
// trigger 215572), which Unit::TriggerOnPowerChangeAuras casts natively. That aura type never procs, so
// the OnEffectProc hook the script registered could not run.

// 100130 - Furious Slash
// 231824 - Furious Slash (Rank 2): "Furious Slash increases your Bloodthirst critical strike chance by
// $206333s1% until it next deals a critical strike, stacking up to $206333u times." The rank 2 passive is
// a plain DUMMY; the buff is removed by spell_warr_bloodthirst.
class spell_warr_furious_slash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_FURIOUS_SLASH_RANK_2, SPELL_WARRIOR_TASTE_FOR_BLOOD });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_WARRIOR_FURIOUS_SLASH_RANK_2))
            caster->CastSpell(caster, SPELL_WARRIOR_TASTE_FOR_BLOOD, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_furious_slash::HandleAfterCast);
    }
};

// 6544 - Heroic leap
class spell_warr_heroic_leap : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_HEROIC_LEAP_JUMP, SPELL_WARRIOR_BOUNDING_STRIDE_SPEED, SPELL_WARRIOR_TAUNT });
    }

    SpellCastResult CheckElevation()
    {
        if (WorldLocation const* dest = GetExplTargetDest())
        {
            if (GetCaster()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT))
                return SPELL_FAILED_ROOTED;

            if (GetCaster()->GetMap()->Instanceable())
            {
                float range = GetSpellInfo()->GetMaxRange(true, GetCaster()) * 1.5f;

                PathGenerator generatedPath(GetCaster());
                generatedPath.SetPathLengthLimit(range);

                bool result = generatedPath.CalculatePath(dest->GetPositionX(), dest->GetPositionY(), dest->GetPositionZ(), false);
                if (generatedPath.GetPathType() & PATHFIND_SHORT)
                    return SPELL_FAILED_OUT_OF_RANGE;
                else if (!result || generatedPath.GetPathType() & PATHFIND_NOPATH)
                    return SPELL_FAILED_NOPATH;
            }
            else if (dest->GetPositionZ() > GetCaster()->GetPositionZ() + 4.0f)
                return SPELL_FAILED_NOPATH;

            return SPELL_CAST_OK;
        }

        return SPELL_FAILED_NO_VALID_TARGETS;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (WorldLocation* dest = GetHitDest())
            caster->CastSpell(*dest, SPELL_WARRIOR_HEROIC_LEAP_JUMP, true);

        // 202163 - Bounding Stride: "Heroic Leap now also increases your run speed by $202164s1% for $202164d."
        if (caster->HasAura(SPELL_WARRIOR_BOUNDING_STRIDE))
            caster->CastSpell(caster, SPELL_WARRIOR_BOUNDING_STRIDE_SPEED, true);

        // "$?s23922[, and resetting the remaining cooldown on Taunt][]" - Protection only (knows Shield Slam)
        if (caster->HasSpell(SPELL_WARRIOR_SHIELD_SLAM))
            caster->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_TAUNT, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warr_heroic_leap::CheckElevation);
        OnEffectHit += SpellEffectFn(spell_warr_heroic_leap::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 52174 - Heroic Leap (damage on landing)
// 199086 - Warpath (honor talent): "When landing with Heroic Leap, all targets are stunned for $199085d."
// 209483 - Tactical Advance (Arms artifact trait): "When Heroic Leap lands, you gain $s1% increased armor and
// chance to parry for $209484d." Both passives are plain DUMMY auras.
class spell_warr_heroic_leap_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_WARPATH_STUN }) && ValidateSpellEffect({ { SPELL_WARRIOR_TACTICAL_ADVANCE_BUFF, EFFECT_1 } });
    }

    void HandleWarpath(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_WARRIOR_WARPATH))
            caster->CastSpell(GetHitUnit(), SPELL_WARRIOR_WARPATH_STUN, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void HandleTacticalAdvance() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* tacticalAdvance = caster->GetAuraEffect(SPELL_WARRIOR_TACTICAL_ADVANCE, EFFECT_0);
        if (!tacticalAdvance)
            return;

        CastSpellExtraArgs args = CastSpellExtraArgsInit
        {
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        };
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, tacticalAdvance->GetAmount());
        args.AddSpellMod(SPELLVALUE_BASE_POINT1, tacticalAdvance->GetAmount());
        caster->CastSpell(caster, SPELL_WARRIOR_TACTICAL_ADVANCE_BUFF, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_heroic_leap_damage::HandleWarpath, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_warr_heroic_leap_damage::HandleTacticalAdvance);
    }
};

// 202168 - Impending Victory
class spell_warr_impending_victory : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_IMPENDING_VICTORY_HEAL });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_WARRIOR_IMPENDING_VICTORY_HEAL, true);
        caster->RemoveAurasDueToSpell(SPELL_WARRIOR_VICTORIOUS);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_impending_victory::HandleAfterCast);
    }
};

// 248621 - In For The Kill
// "Colossus Smash grants you $248622s1% Haste for $248622d." EFFECT_0 is a native PROC_TRIGGER_SPELL
// (248622) with no class mask of its own, so the triggering ability has to be filtered here.
class spell_warr_in_for_the_kill : public AuraScript
{
    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_WARRIOR_COLOSSUS_SMASH || spellInfo->Id == SPELL_WARRIOR_WARBREAKER);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_in_for_the_kill::CheckProc);
    }
};

// 198304 - Intercept (replaces Charge for Protection)
// "Run at high speed toward an ally or enemy. When targeting an enemy, Intercept deals damage, roots and
// slows the target, but has a minimum range of $s1 yds. When targeting an ally, Intercept will intercept
// the next melee or ranged attack against the ally" - EFFECT_0 is a DUMMY on the target, EFFECT_1 the
// native Rage gain.
class spell_warr_intercept : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARRIOR_CHARGE_EFFECT,
            SPELL_WARRIOR_INTERVENE_TRIGGER,
            SPELL_WARRIOR_SAFEGUARD_SPLIT_DAMAGE,
            SPELL_WARRIOR_LEAVE_NO_MAN_BEHIND_BUFF
        });
    }

    SpellCastResult CheckRange() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target)
            return SPELL_FAILED_BAD_TARGETS;

        if (!caster->IsValidAssistTarget(target) && caster->IsWithinCombatRange(target, float(GetEffectInfo(EFFECT_0).CalcValue(caster))))
            return SPELL_FAILED_TOO_CLOSE;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        CastSpellExtraArgs const args = CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        };

        if (!caster->IsValidAssistTarget(target))
        {
            // root, slow and Warbringer are applied by spell_warr_charge_effect
            caster->CastSpell(target, SPELL_WARRIOR_CHARGE_EFFECT, args);
            return;
        }

        caster->CastSpell(target, SPELL_WARRIOR_INTERVENE_TRIGGER, args);

        // 223657 - Safeguard: "Intercepting a friendly target now also causes $223658s1% of their damage
        // taken to transfer to you for $223658d."
        if (caster->HasAura(SPELL_WARRIOR_SAFEGUARD))
            caster->CastSpell(target, SPELL_WARRIOR_SAFEGUARD_SPLIT_DAMAGE, args);

        // 199037 - Leave No Man Behind (honor talent): "Using Intercept on allies reduces all damage they receive
        // by $199038m1% for $199038d."
        if (caster->HasAura(SPELL_WARRIOR_LEAVE_NO_MAN_BEHIND))
            caster->CastSpell(target, SPELL_WARRIOR_LEAVE_NO_MAN_BEHIND_BUFF, args);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warr_intercept::CheckRange);
        OnEffectHitTarget += SpellEffectFn(spell_warr_intercept::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 12950 - Whirlwind (Rank 2, attached to 190411 - Whirlwind): real EFFECT_0 (confirmed via
// SpellEffect.db2) is a SPELL_AURA_PROC_TRIGGER_SPELL whose own EffectTriggerSpell already casts
// SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA (85739) - the engine handles this natively, no script
// needed. The removed class modeled a rage-per-target-hit mechanic that doesn't exist for this
// id in Legion (SPELL_WARRIOR_WHIRLWIND_ENERGIZE, 280715, is confirmed absent from this build).

// 205484 - Inspiring Presence
// "You inspire your party or raid members within $a1 yards, causing them to be healed for $s1% of all damage they
// deal." EFFECT_0 is an area aura (APPLY_AREA_AURA_RAID, DUMMY) on every member in range and carries the proc
// flags, so the proc runs for the member that dealt the damage. EFFECT_1 pulses 222944 from the warrior every
// second: a heal without a value on every ally in range, which presumably hands out what each of them earned
// since the last pulse. That bookkeeping would be shared between members that can be updated by different
// partition workers, so each member is healed at once for its own damage instead and the empty pulse is dropped.
class spell_warr_inspiring_presence : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_INSPIRING_PRESENCE });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        int32 const heal = CalculatePct(int32(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount());
        if (heal <= 0)
            return;

        // the member that dealt the damage; spell_warr_inspiring_presence_heal keeps the heal on it
        Unit* member = GetTarget();
        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(heal);
        member->CastSpell(member, SPELL_WARRIOR_INSPIRING_PRESENCE, args);
    }

    void PreventPulse(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_inspiring_presence::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_inspiring_presence::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_inspiring_presence::PreventPulse, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 222944 - Inspiring Presence (heal)
// Targets every ally around the caster; cast by spell_warr_inspiring_presence for one member's own damage.
class spell_warr_inspiring_presence_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        WorldObject const* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target) { return target != caster; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warr_inspiring_presence_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 5246 - Intimidating Shout
class spell_warr_intimidating_shout : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& unitList)
    {
        unitList.remove(GetExplTargetWorldObject());
    }

    // real Intimidating Shout (5246) has TARGET_UNIT_SRC_AREA_ENEMY on 3 separate effects
    // (indices 2/3/5, not 1/2) - EFFECT_ALL applies the same filter to all of them regardless
    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warr_intimidating_shout::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 70844 - Item - Warrior T10 Protection 4P Bonus
class spell_warr_item_t10_prot_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_STOICISM })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* target = eventInfo.GetActionTarget();
        int32 bp0 = CalculatePct(target->GetMaxHealth(), GetEffectInfo(EFFECT_1).CalcValue());
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellBP0(bp0);
        target->CastSpell(nullptr, SPELL_WARRIOR_STOICISM, args);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_warr_item_t10_prot_4p_bonus::HandleProc);
    }
};

// 206315 - Massacre
// Legion 7.3.5 (confirmed via a patch-specific community guide, since this talent was
// substantially redesigned in later expansions to instead extend Execute's usable health
// range - not what it did in Legion): "Execute critical hits reduce the Rage cost of your
// next Rampage by 100%." This filter-only aura's job is just identifying Execute crits; the
// actual "next Rampage free" grant is left to this spell's own DB2-defined proc-trigger-spell
// effect data, matching the same self-contained pattern used elsewhere in this file (e.g.
// Chain Reaction, Brain Freeze).
// NOTE: initially suspected the reference CheckProc was an authoring bug (it didn't look
// like it matched what the modern-retail version of Massacre does), but that was based on
// assuming the current-retail mechanic applied to Legion too, without checking. Verified via
// Wowhead/community guides that Legion's version is the Rampage-rage-refund design described
// above, and the reference CheckProc is actually correct for it - ported as-is instead of
// "fixing" a bug that didn't exist.
class spell_warr_massacre : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        // Massacre is a Fury talent, so the Execute that matters is 5308 (the Arms id never procs it)
        return eventInfo.GetSpellInfo() &&
            IsExecute(eventInfo.GetSpellInfo()) &&
            (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) != 0;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_massacre::CheckProc);
    }
};

// 188778 - Might of the Vrykul (Protection artifact trait)
// "Shield Slam and Thunder Clap generate $188783s1% increased Rage during Demoralizing Shout." The trait is a DUMMY
// (spell_proc restricts it to Demoralizing Shout); the Rage bonus is the 188783 buff.
class spell_warr_might_of_the_vrykul : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_MIGHT_OF_THE_VRYKUL_BUFF });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_WARRIOR_MIGHT_OF_THE_VRYKUL_BUFF, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_might_of_the_vrykul::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 12294 - Mortal Strike
class spell_warr_mortal_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_MORTAL_WOUNDS, SPELL_WARRIOR_SHARPEN_BLADE_DEBUFF });
    }

    // 198817 - Sharpen Blade (honor talent): "your next Mortal Strike will deal $m1% increased damage and reduce
    // healing taken by $198819m1% for $198819d." The damage half is the buff's own single charge spellmod, which is
    // spent by this cast, so its presence is noted before that.
    void HandleBeforeCast()
    {
        _sharpenBlade = GetCaster()->HasAura(SPELL_WARRIOR_SHARPEN_BLADE);
    }

    void HandleMortalWounds(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        CastSpellExtraArgs const args = CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        };

        caster->CastSpell(GetHitUnit(), SPELL_WARRIOR_MORTAL_WOUNDS, args);
        if (_sharpenBlade)
            caster->CastSpell(GetHitUnit(), SPELL_WARRIOR_SHARPEN_BLADE_DEBUFF, args);
    }

    // 242188 - Executioner's Precision: "Damage from the Warrior's next Mortal Strike increased by $w1%." The debuff
    // has no charges and its own proc data would let anybody's melee ability spend it.
    void HandleAfterHit() const
    {
        if (Unit* target = GetHitUnit())
            target->RemoveAurasDueToSpell(SPELL_WARRIOR_EXECUTIONERS_PRECISION_DEBUFF, GetCaster()->GetGUID());
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_warr_mortal_strike::HandleBeforeCast);
        OnEffectHitTarget += SpellEffectFn(spell_warr_mortal_strike::HandleMortalWounds, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterHit += SpellHitFn(spell_warr_mortal_strike::HandleAfterHit);
    }

    bool _sharpenBlade = false;
};

// 200986 - Odyn's Champion (Fury artifact trait 200872)
// "When you use Rampage, Odyn has a chance to declare you the Champion of the Valarjar for $200986d, causing all
// your offensive abilities to reduce the cooldown of all your abilities by $s1 sec." The trait applies this buff
// natively (PROC_TRIGGER_SPELL, restricted to Rampage by spell_proc); the buff is a DUMMY that procs once per
// ability cast. Abilities that recover through charges (Charge, Heroic Leap) have that recovery shortened.
class spell_warr_odyns_champion : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_ODYNS_CHAMPION, SPELL_WARRIOR_CHARGE_ABILITY, SPELL_WARRIOR_HEROIC_LEAP });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* warrior = GetTarget();
        AuraEffect const* odynsChampion = warrior->GetAuraEffect(SPELL_WARRIOR_ODYNS_CHAMPION, EFFECT_0);
        if (!odynsChampion || odynsChampion->GetAmount() <= 0)
            return;

        Seconds const reduction(odynsChampion->GetAmount());
        Difficulty const difficulty = GetCastDifficulty();
        warrior->GetSpellHistory()->ModifyCoooldowns([difficulty](SpellHistory::CooldownEntry const& cooldown)
        {
            SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(cooldown.SpellId, difficulty);
            return spellInfo && spellInfo->SpellFamilyName == SPELLFAMILY_WARRIOR;
        }, -reduction);

        for (uint32 spellId : { SPELL_WARRIOR_CHARGE_ABILITY, SPELL_WARRIOR_HEROIC_LEAP })
            if (uint32 chargeCategoryId = sSpellMgr->AssertSpellInfo(spellId, DIFFICULTY_NONE)->ChargeCategoryId)
                warrior->GetSpellHistory()->ModifyChargeRecoveryTime(chargeCategoryId, -reduction);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_odyns_champion::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 205545 - Odyn's Fury
// 238148 - Death and Glory (Fury artifact trait): "Odyn's Fury is empowered by either Odyn or Helya. Odyn empowers
// Odyn's Fury with $243228s1 Fire damage and generates ${$243228s2/10} Rage. Helya empowers Odyn's Fury with
// $243223s1 Shadow damage which heals you for ${$243223e1*100}% of the damage it deals." The trait is a DUMMY without
// proc data; both empowerments are complete spells of their own.
class spell_warr_odyns_fury_cast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_ODYNS_GLORY, SPELL_WARRIOR_HELYAS_SCORN });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_WARRIOR_DEATH_AND_GLORY))
            return;

        caster->CastSpell(caster, roll_chance_i(50) ? SPELL_WARRIOR_ODYNS_GLORY : SPELL_WARRIOR_HELYAS_SCORN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_odyns_fury_cast::HandleAfterCast);
    }
};

// 203179 - Opportunity Strikes
// "Your melee abilities have up to a $h% chance, based on the target's missing health, to trigger an extra
// attack that deals $203178sw1 Physical damage and generates Rage." The aura is a DUMMY whose trigger
// spell field names the extra attack (203178); its own proc chance (60%) is the cap, scaled here by the
// target's missing health.
class spell_warr_opportunity_strikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_OPPORTUNITY_STRIKES_DAMAGE, SPELL_WARRIOR_HEROIC_LEAP_DAMAGE });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        Unit* target = eventInfo.GetActionTarget();
        if (!target || target == GetTarget() || !target->IsAlive())
            return false;

        // not from itself, and Heroic Leap was explicitly excluded by Blizzard
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || spellInfo->Id == SPELL_WARRIOR_OPPORTUNITY_STRIKES_DAMAGE || spellInfo->Id == SPELL_WARRIOR_HEROIC_LEAP_DAMAGE)
            return false;

        return roll_chance_f(100.0f - target->GetHealthPct());
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), SPELL_WARRIOR_OPPORTUNITY_STRIKES_DAMAGE, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_opportunity_strikes::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_opportunity_strikes::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 7384 - Overpower
// "...and has a $s3% increased chance to critically strike." - EFFECT_2 is a DUMMY holding the bonus.
class spell_warr_overpower : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalcCritChance(Unit const* /*victim*/, float& critChance) const
    {
        critChance += float(GetEffectInfo(EFFECT_2).CalcValue(GetCaster()));
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_warr_overpower::CalcCritChance);
    }
};

// 119938 - Overpower (hidden driver taught with the talent)
// "Your other melee abilities have a chance to activate Overpower." - a 5 PPM PROC_TRIGGER_SPELL for 60503 without a
// class mask, so Overpower itself has to be excluded here.
class spell_warr_overpower_driver : public AuraScript
{
    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return !spellInfo || spellInfo->Id != SPELL_WARRIOR_OVERPOWER;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_overpower_driver::CheckProc);
    }
};

// 60503 - Overpower!
// The buff that makes Overpower castable (7384 requires it as caster aura). It is applied natively: the
// talent teaches the hidden driver 119938 (SpellLearnSpell.db2), a 5 PPM PROC_TRIGGER_SPELL for 60503.
// This script only decides what consumes the buff's single charge: Overpower itself, nothing else.
class spell_warr_overpower_proc : public AuraScript
{
    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_WARRIOR_OVERPOWER;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_overpower_proc::CheckProc);
    }
};

// 248579 - Precise Strikes
// 7.3.5 (explicitly marked as such in the reference implementation). Colossus Smash grants a stacking
// self-buff; the actual bonus effect is left to spell 248195's own DB2-defined data.
class spell_warr_precise_strikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_PRECISE_STRIKES });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        // Warbreaker "applies the Colossus Smash effect to all nearby enemies"
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_WARRIOR_COLOSSUS_SMASH || spellInfo->Id == SPELL_WARRIOR_WARBREAKER);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(aurEff->GetAmount());
        caster->CastSpell(caster, SPELL_WARRIOR_PRECISE_STRIKES, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_precise_strikes::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_precise_strikes::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 238076 - Pulse of Battle (Fury artifact trait)
// "Raging Blow critical strikes generate an additional ${$s1/10} Rage." The trait is a DUMMY; spell_proc restricts
// it to critical hits of Raging Blow's two weapon strikes.
class spell_warr_pulse_of_battle : public AuraScript
{
    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* warrior = GetTarget();
        warrior->EnergizeBySpell(warrior, GetSpellInfo(), aurEff->GetAmount(), POWER_RAGE);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_pulse_of_battle::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 97462 - Commanding Shout (the script keeps the name the database binds it by)
// EFFECT_0 is a DUMMY on every raid member in range holding the health percentage; the buff itself is
// 97463, a flat SPELL_AURA_MOD_INCREASE_HEALTH.
class spell_warr_rallying_cry : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_COMMANDING_SHOUT_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() ==  TYPEID_PLAYER;
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, int32(GetHitUnit()->CountPctFromMaxHealth(GetEffectValue())));

        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_COMMANDING_SHOUT_BUFF, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_rallying_cry::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 12975 - Last Stand
// Removed spell_warr_last_stand: real EFFECT_0 (confirmed via SpellEffect.db2) is
// SPELL_EFFECT_APPLY_AURA/SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT, not a DUMMY that casts a
// separate triggered spell (12976, "Last Stand Triggered" - confirmed absent from this build).
// The engine already handles MOD_INCREASE_HEALTH_PERCENT natively
// (AuraEffect::HandleAuraModIncreaseHealthPercent), so no script is needed at all.

// Removed spell_warr_vigilance_trigger: Vigilance (50720/50725) was removed from the game
// entirely in patch 7.0.3, the Legion pre-patch - it never existed at any point in this
// expansion. Confirmed absent from this build under both ids.

// 215556 - War Machine (PvP Honor Talent)
// Grants a passive buff aura for as long as this talent's proc-trigger aura is active.
class spell_warr_war_machine : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_WAR_MACHINE_AURA });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_WARRIOR_WAR_MACHINE_AURA, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            caster->RemoveAurasDueToSpell(SPELL_WARRIOR_WAR_MACHINE_AURA);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_warr_war_machine::OnApply, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_warr_war_machine::OnRemove, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 152277 - Ravager (Arms talent, replaces Bladestorm)
// 228920 - Ravager (Protection talent)
// Both ids share one effect layout. The class names predate that finding and are kept because the
// database binds the scripts by them.
// Throws a whirling weapon to the target location; it lodges there for 7 sec, periodically
// dealing damage to nearby enemies through the summoned Ravager NPC. Protection additionally
// gains bonus parry chance while it's active, Arms gains Rage whenever it deals damage (see
// spell_warr_ravager_damage).
class spell_warr_ravager_fury_prot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_RAVAGER_SUMMON, SPELL_WARRIOR_RAVAGER_PARRY });
    }

    // EFFECT_1 is a DUMMY on TARGET_UNIT_DEST_AREA_ENEMY: a per-target hook would summon one weapon per
    // enemy standing in the area and none at all on empty ground, so this runs once per cast instead.
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (WorldLocation const* dest = GetExplTargetDest())
            caster->CastSpell(*dest, SPELL_WARRIOR_RAVAGER_SUMMON, true);

        // "$?a137048[Also increases your Parry chance by $227744s1% for $227744d.]" - 137048 is the
        // Protection Warrior spec aura
        if (Player* player = caster->ToPlayer())
            if (player->GetPrimarySpecialization() == ChrSpecialization::WarriorProtection)
                caster->CastSpell(caster, SPELL_WARRIOR_RAVAGER_PARRY, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_warr_ravager_fury_prot::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

class spell_warr_ravager_fury_prot_aura : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_RAVAGER_DAMAGE }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void OnTick(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (aurEff->GetTickNumber() > uint32(GetEffectInfo(EFFECT_3).CalcValue(caster)))
            return;

        for (Unit* controlled : caster->m_Controlled)
        {
            if (controlled->GetEntry() == NPC_WARRIOR_RAVAGER)
            {
                caster->CastSpell(controlled, SPELL_WARRIOR_RAVAGER_DAMAGE, true);
                break;
            }
        }
    }

    // EFFECT_0 is a plain SPELL_AURA_DUMMY (the parry bonus is the separate spell 227744, cast by the
    // SpellScript above), EFFECT_2 the 1 sec PERIODIC_DUMMY driving the damage.
    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warr_ravager_fury_prot_aura::OnTick, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 156287 - Ravager (damage)
// "$?a137048[...][Generates ${$248439s1/10} Rage each time it deals damage.]" - everyone but Protection.
class spell_warr_ravager_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_RAVAGER_ENERGIZE });
    }

    void HandleAfterCast() const
    {
        Player* caster = GetCaster()->ToPlayer();
        if (!caster || caster->GetPrimarySpecialization() == ChrSpecialization::WarriorProtection)
            return;

        if (GetUnitTargetCountForEffect(EFFECT_0) > 0)
            caster->CastSpell(caster, SPELL_WARRIOR_RAVAGER_ENERGIZE, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_ravager_damage::HandleAfterCast);
    }
};

// NPC 76168 - Ravager
// DB note: creature_template.ScriptName must be 'npc_warr_ravager' for entry 76168.
// Cosmetic-only AI: adopts the summoning Warrior's current weapon appearance (transmog-aware)
// so the whirling weapon on the ground matches what they're holding. All actual damage is
// driven by the caster periodically casting SPELL_WARRIOR_RAVAGER_DAMAGE through this NPC
// (see spell_warr_ravager_fury_prot_aura::OnTick above), not by anything this AI does itself.
struct npc_warr_ravager : public ScriptedAI
{
    npc_warr_ravager(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->CastSpell(me, SPELL_WARRIOR_RAVAGER_VISUAL, true);
        me->SetReactState(REACT_PASSIVE);
        me->AddUnitState(UNIT_STATE_ROOT);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);

        Player* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player)
            return;

        if (Item* mainHand = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND))
        {
            if (ItemTemplate const* transmog = sObjectMgr->GetItemTemplate(mainHand->GetModifier(ITEM_MODIFIER_TRANSMOG_APPEARANCE_ALL_SPECS)))
                me->SetVirtualItem(0, transmog->GetId());
            else
                me->SetVirtualItem(0, mainHand->GetTemplate()->GetId());
        }

        if (Item* offHand = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND))
        {
            if (ItemTemplate const* transmog = sObjectMgr->GetItemTemplate(offHand->GetModifier(ITEM_MODIFIER_TRANSMOG_APPEARANCE_ALL_SPECS)))
                me->SetVirtualItem(2, transmog->GetId());
            else
                me->SetVirtualItem(2, offHand->GetTemplate()->GetId());
        }
    }
};

// 85288 - Raging Blow
// 198877 - Endless Rage (honor talent): "...and your Raging Blow refreshes the duration of your Enrage." The talent
// is a DUMMY; its longer Enrage is a native spellmod.
class spell_warr_raging_blow : public SpellScript
{
    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_WARRIOR_ENDLESS_RAGE_HONOR_TALENT))
            return;

        Aura* enrage = caster->GetAura(SPELL_WARRIOR_ENRAGE);
        if (!enrage)
            return;

        enrage->RefreshDuration(true);

        // Battle Scars lasts as long as Enrage does (see spell_warr_battle_scars)
        if (Aura* battleScars = caster->GetAura(SPELL_WARRIOR_BATTLE_SCARS_BUFF))
        {
            battleScars->SetMaxDuration(enrage->GetDuration());
            battleScars->SetDuration(enrage->GetDuration());
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_raging_blow::HandleAfterCast);
    }
};

// 184367 - Rampage
// Consumes the Whirlwind Cleave Aura (85739, natively granted by Whirlwind Rank 2's own
// proc-trigger effect) so Rampage also hits nearby enemies alongside its primary target;
// secondary targets take half damage. Enrage generation from Rampage is already handled by
// spell_warr_enrage_proc elsewhere in this file and is intentionally untouched here.
class spell_warr_rampage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA });
    }

    void ConsumeCleaveAura()
    {
        if (Unit* caster = GetCaster())
            caster->RemoveAurasDueToSpell(SPELL_WARRIOR_WHIRLWIND_CLEAVE_AURA);
    }

    // Real Rampage (184367) delivers its damage through 5 separate native TRIGGER_SPELL effects
    // (218617/184707/184709/201364/201363), each with its own distinct, pre-baked weapon-damage
    // percentage (57/172/114/345/201%) - the primary-vs-secondary-target damage split is already
    // fully data-driven across those 5 sub-spells, not something to halve manually here (real
    // EFFECT_1 is DUMMY, not WEAPON_PERCENT_DAMAGE, so no single hit to halve in this spell).
    void Register() override
    {
        OnCast += SpellCastFn(spell_warr_rampage::ConsumeCleaveAura);
    }
};

// 6572 - Revenge
class spell_warr_revenge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_VENGEANCE_IGNORE_PAIN, SPELL_WARRIOR_SHIELD_SLAM, SPELL_WARRIOR_SHIELD_SLAM_MARKER })
            && ValidateSpellEffect({ { SPELL_WARRIOR_BEST_SERVED_COLD, EFFECT_1 } });
    }

    // 202560 - Best Served Cold: "Revenge deals $s1% more damage per target hit, up to $s2."
    void HandleDamage()
    {
        Unit* caster = GetCaster();
        AuraEffect const* perTarget = caster->GetAuraEffect(SPELL_WARRIOR_BEST_SERVED_COLD, EFFECT_0);
        if (!perTarget)
            return;

        int64 const maxTargets = sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_BEST_SERVED_COLD, GetCastDifficulty())->GetEffect(EFFECT_1).CalcValue(caster);
        int64 const targets = std::min<int64>(GetUnitTargetCountForEffect(EFFECT_0), maxTargets);
        if (targets > 0)
            SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), int32(targets) * perTarget->GetAmount()));
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();

        // 202572 - Vengeance: "...and Revenge reduces the Rage cost of your next Ignore Pain by $202574s1%."
        if (caster->HasAura(SPELL_WARRIOR_VENGEANCE_AURA))
            caster->CastSpell(caster, SPELL_WARRIOR_VENGEANCE_IGNORE_PAIN, true);

        RollShieldSlamReset(caster);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_warr_revenge::HandleDamage);
        AfterCast += SpellCastFn(spell_warr_revenge::HandleAfterCast);
    }
};

// 5301 - Revenge Trigger (Protection's innate passive, not the 6572 ability itself)
// Its native PROC_TRIGGER_SPELL casts 5302 "Revenge!" (next Revenge is free); the script additionally
// resets Revenge's own cooldown whenever the passive procs (dodge/parry, see spell_proc).
class spell_warr_revenge_trigger : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_REVENGE });
    }

    bool Load() override
    {
        return GetUnitOwner()->GetClass() == CLASS_WARRIOR;
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_REVENGE, true);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_warr_revenge_trigger::HandleProc);
    }
};

// 29838 - Second Wind
// "Restores $202147s1% health every $202147t1 sec when you have not taken damage for $202149d."
// Three spells: the talent (29838, a DUMMY that procs on damage taken), the 5 sec "recently damaged"
// marker (202149) and the regeneration (202147, a permanent OBS_MOD_HEALTH aura whose own data forbids
// it while the marker is up). Damage applies/refreshes the marker and stops the regeneration; the marker
// running out starts it again.
class spell_warr_second_wind : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SECOND_WIND_HEAL, SPELL_WARRIOR_SECOND_WIND_DAMAGED });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        if (!target->HasAura(SPELL_WARRIOR_SECOND_WIND_DAMAGED))
            target->CastSpell(target, SPELL_WARRIOR_SECOND_WIND_HEAL, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(SPELL_WARRIOR_SECOND_WIND_HEAL);
        target->RemoveAurasDueToSpell(SPELL_WARRIOR_SECOND_WIND_DAMAGED);
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() > 0;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_WARRIOR_SECOND_WIND_DAMAGED, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warr_second_wind::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warr_second_wind::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        DoCheckProc += AuraCheckProcFn(spell_warr_second_wind::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_second_wind::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 202149 - Second Wind (recently damaged)
class spell_warr_second_wind_damaged : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SECOND_WIND, SPELL_WARRIOR_SECOND_WIND_HEAL });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_WARRIOR_SECOND_WIND_HEAL);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        if (target->HasAura(SPELL_WARRIOR_SECOND_WIND))
            target->CastSpell(target, SPELL_WARRIOR_SECOND_WIND_HEAL, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warr_second_wind_damaged::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warr_second_wind_damaged::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 202147 - Second Wind (heal)
// Removed spell_warr_second_wind_heal: EFFECT_0 is SPELL_AURA_OBS_MOD_HEALTH, whose amount the engine
// already reads as a percentage of maximum health (AuraEffect::HandlePeriodicHealAurasTick). The script
// converted the 6 into "6% of max health" first, so every tick healed for that many percent.

// 223657 - Safeguard
// Removed spell_warr_safeguard: 223657 is the passive talent (one DUMMY aura), a SpellScript bound to it
// only ran once, when the talent aura was applied. Its effect - sharing the damage of an Intercepted
// ally - is cast by spell_warr_intercept.

// 64380 - Shattering Throw
class spell_warr_shattering_throw : public SpellScript
{
    void HandleScript(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        // Remove shields (still displays the immune-to-damage visual for the removed effect).
        if (Unit* target = GetHitUnit())
            target->RemoveAurasWithMechanic(1 << MECHANIC_IMMUNE_SHIELD, AURA_REMOVE_BY_ENEMY_SPELL);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_shattering_throw::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 198912 - Shield Bash (honor talent)
// "...If the target is casting, the cooldown is instantly reset."
class spell_warr_shield_bash : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        _targetWasCasting = GetHitUnit()->IsNonMeleeSpellCast(false);
    }

    void HandleAfterCast() const
    {
        if (_targetWasCasting)
            GetCaster()->GetSpellHistory()->ResetCooldown(GetSpellInfo()->Id, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_shield_bash::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_warr_shield_bash::HandleAfterCast);
    }

    bool _targetWasCasting = false;
};

// 2565 - Shield Block
class spell_warr_shield_block : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SHIELD_BLOCK_AURA });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(nullptr, SPELL_WARRIOR_SHIELD_BLOCK_AURA, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_shield_block::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 23922 - Shield Slam
class spell_warr_shield_slam : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_HEAVY_REPERCUSSIONS, SPELL_WARRIOR_SHIELD_BLOCK_AURA });
    }

    // 203177 - Heavy Repercussions: "Shield Slam extends the duration of Shield Block by ${$m1/100}.1 sec" -
    // EFFECT_0 is a DUMMY holding hundredths of a second (100). The talent has no proc data at all, so it
    // cannot be driven as a proc aura. Its damage half is a native spellmod (EFFECT_1).
    void HandleAfterHit() const
    {
        Unit* caster = GetCaster();
        if (GetHitUnit() != GetExplTargetUnit())
            return;

        AuraEffect const* heavyRepercussions = caster->GetAuraEffect(SPELL_WARRIOR_HEAVY_REPERCUSSIONS, EFFECT_0);
        if (!heavyRepercussions)
            return;

        if (Aura* shieldBlock = caster->GetAura(SPELL_WARRIOR_SHIELD_BLOCK_AURA))
        {
            int32 const newDuration = shieldBlock->GetDuration() + heavyRepercussions->GetAmount() * 10;
            if (newDuration > shieldBlock->GetMaxDuration())
                shieldBlock->SetMaxDuration(newDuration);
            shieldBlock->SetDuration(newDuration);
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_warr_shield_slam::HandleAfterHit);
    }
};

// 46968 - Shockwave
// "...Cooldown reduced by $s4 sec if it strikes at least $s1 targets." - EFFECT_0 (DUMMY) holds the target
// count, EFFECT_3 (SCRIPT_EFFECT) the seconds.
class spell_warr_shockwave : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_SHOCKWAVE_STUN }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void HandleStun(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_SHOCKWAVE_STUN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void HandleCooldown() const
    {
        Unit* caster = GetCaster();
        if (GetUnitTargetCountForEffect(EFFECT_1) >= int64(GetEffectInfo(EFFECT_0).CalcValue(caster)))
            caster->GetSpellHistory()->ModifyCooldown(GetSpellInfo(), -Seconds(GetEffectInfo(EFFECT_3).CalcValue(caster)));
    }

    void Register() override
    {
        // real Shockwave (46968) SCHOOL_DAMAGE is at EFFECT_1, not EFFECT_0 (which is DUMMY)
        OnEffectHitTarget += SpellEffectFn(spell_warr_shockwave::HandleStun, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_warr_shockwave::HandleCooldown);
    }
};

// 238111 - Soul of the Slaughter (Arms artifact trait)
// "Spending Rage has a ${$s1/10}.2% chance per Rage spent to heal you for $240432s1." EFFECT_0 is a native
// PROC_TRIGGER_SPELL for the heal (240432); the script only supplies the per-Rage chance.
class spell_warr_soul_of_the_slaughter : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return false;

        // power costs are stored as 10x the displayed Rage, the effect value as tenths of a percent
        int32 const rageSpent = procSpell->GetPowerTypeCostAmount(POWER_RAGE).value_or(0);
        if (rageSpent <= 0)
            return false;

        return roll_chance_f(float(rageSpent) / 10.0f * float(aurEff->GetAmount()) / 10.0f);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_warr_soul_of_the_slaughter::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 23920 - Spell Reflection
// 188672 - Reflective Plating (Protection artifact trait): "Spell Reflection now reflects an unlimited number of
// spells during its duration." The trait is a plain DUMMY; without it the aura's single charge is spent by the first
// reflected spell.
class spell_warr_spell_reflection : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTarget()->HasAura(SPELL_WARRIOR_REFLECTIVE_PLATING))
            GetAura()->SetCharges(0);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warr_spell_reflection::HandleApply, EFFECT_0, SPELL_AURA_REFLECT_SPELLS,
            AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 107570 - Storm Bolt
class spell_warr_storm_bolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_STORM_BOLT_STUN });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARRIOR_STORM_BOLT_STUN, true);
    }

    // real Storm Bolt (107570) EFFECT_1 is SPELL_EFFECT_DUMMY (EFFECT_0 is the native
    // SCHOOL_DAMAGE), matching both reference cores' own hook choice
    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warr_storm_bolt::HandleOnHit, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// Removed spell_warr_storm_bolts: modeled a single-target-vs-multi-target gate for a "Storm
// Bolts" (plural) buff (436162) that's confirmed absent from this build and Dragonflight-range
// content, not Legion - Storm Bolt itself has no AoE target-select effect to fall back from.

// 52437 - Sudden Death
// Resets Colossus Smash's cooldown when Sudden Death procs, letting Arms open another
// Colossus Smash execute-vulnerability window sooner.
class spell_warr_sudden_death : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_COLOSSUS_SMASH });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
            player->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_COLOSSUS_SMASH, true);
    }

    void Register() override
    {
        // real Sudden Death (52437) EFFECT_0 is SPELL_AURA_ABILITY_IGNORE_AURASTATE, not DUMMY
        AfterEffectApply += AuraEffectApplyFn(spell_warr_sudden_death::HandleApply, EFFECT_0, SPELL_AURA_ABILITY_IGNORE_AURASTATE, AURA_EFFECT_HANDLE_REAL);
    }
};

// Removed spell_warr_sweeping_strikes (was bound to 12328/18765/35429, the old Cata/MoP-era
// proc-and-cast-an-extra-attack design - its two triggered spells, 12723/26654, are confirmed
// absent from this build). Real Legion Sweeping Strikes is 202161: confirmed via SpellEffect.db2
// as a fully-native EffectAura=107 (ADD_FLAT_MODIFIER) with EffectMiscValue_0=17, i.e.
// SpellModOp::ChainTargets - a passive aura that adds +2 additional targets directly to Mortal
// Strike/Execute via the engine's own spell-mod system (EffectSpellClassMask_0 matches those two
// abilities). No script needed at all; unbound the three old ids via SQL migration.

// 209541 - Touch of Zakajz (Arms artifact trait)
// "Strom'kar heals you for $s1% of the damage you deal with Mortal Strike." The trait is a DUMMY (spell_proc
// restricts it to Mortal Strike), the heal is 209933.
class spell_warr_touch_of_zakajz : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_TOUCH_OF_ZAKAJZ_HEAL });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        int32 const heal = CalculatePct(int32(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount());
        if (heal <= 0)
            return;

        Unit* warrior = GetTarget();
        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(heal);
        warrior->CastSpell(warrior, SPELL_WARRIOR_TOUCH_OF_ZAKAJZ_HEAL, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_touch_of_zakajz::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_touch_of_zakajz::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 215538 - Trauma
// "Slam, Whirlwind, and Execute now cause the target to bleed for $s1% additional damage over $215537d.
// Multiple uses accumulate increased damage." (spell_proc restricts the proc to those three abilities)
class spell_warr_trauma : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_TRAUMA_EFFECT });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() > 0 && eventInfo.GetActionTarget();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* caster = GetTarget();
        Unit* target = eventInfo.GetActionTarget();

        uint32 const maxTicks = sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_TRAUMA_EFFECT, GetCastDifficulty())->GetMaxTicks();
        if (!maxTicks)
            return;

        // the additional damage plus whatever the bleed already on the target still had to deal
        int32 damage = CalculatePct(int32(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount());
        if (AuraEffect const* oldBleed = target->GetAuraEffect(SPELL_WARRIOR_TRAUMA_EFFECT, EFFECT_0, caster->GetGUID()))
            damage += oldBleed->GetAmount() * int32(oldBleed->GetRemainingTicks());

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, damage / int32(maxTicks));
        caster->CastSpell(target, SPELL_WARRIOR_TRAUMA_EFFECT, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_trauma::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_trauma::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 28845 - Cheat Death
class spell_warr_t3_prot_8p_bonus : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (eventInfo.GetActionTarget()->HealthBelowPct(20))
            return true;

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (damageInfo && damageInfo->GetDamage())
            if (GetTarget()->HealthBelowPctDamaged(20, damageInfo->GetDamage()))
                return true;

        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_t3_prot_8p_bonus::CheckProc);
    }
};

// 184783 - Tactician
// "You have a ${$m2/100}.2% chance per Rage spent to reset the remaining cooldown on Colossus Smash and
// Mortal Strike." - EFFECT_1 (PROC_TRIGGER_SPELL for the 199854 marker) holds hundredths of a percent (75).
class spell_warr_tactician : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_COLOSSUS_SMASH, SPELL_WARRIOR_MORTAL_STRIKE, SPELL_WARRIOR_TACTICIAN_CD });
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return;

        // what the cast actually paid (after cost modifiers), 10x the displayed Rage
        int32 const rageSpent = procSpell->GetPowerTypeCostAmount(POWER_RAGE).value_or(0);
        if (rageSpent <= 0)
            return;

        // 209494 - Exploit the Weakness (Arms artifact trait): "Tactician's chance to trigger is increased as if you
        // spent $s1% more Rage."
        float rage = float(rageSpent) / 10.f;
        if (AuraEffect const* exploitTheWeakness = caster->GetAuraEffect(SPELL_WARRIOR_EXPLOIT_THE_WEAKNESS, EFFECT_0))
            AddPct(rage, exploitTheWeakness->GetAmount());

        if (roll_chance_f(rage * float(aurEff->GetAmount()) / 100.f))
        {
            caster->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_COLOSSUS_SMASH, true);
            // Mortal Strike recovers through a charge category (971) in this build, not a plain cooldown
            if (uint32 chargeCategoryId = sSpellMgr->AssertSpellInfo(SPELL_WARRIOR_MORTAL_STRIKE, DIFFICULTY_NONE)->ChargeCategoryId)
                caster->GetSpellHistory()->RestoreCharge(chargeCategoryId);
            else
                caster->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_MORTAL_STRIKE, true);
            caster->CastSpell(caster, SPELL_WARRIOR_TACTICIAN_CD, true);
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_tactician::HandleEffectProc, EFFECT_1, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 6343 - Thunder Clap
// Roots via the Thunderstruck honor talent (199045, "Thunder Clap roots all targets for $199042d") and
// rolls the Shield Slam reset of Shield Slam (Rank 2).
class spell_warr_thunder_clap : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_THUNDERSTRUCK_STUN, SPELL_WARRIOR_SHIELD_SLAM, SPELL_WARRIOR_SHIELD_SLAM_MARKER });
    }

    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        if (caster->HasAura(SPELL_WARRIOR_THUNDERSTRUCK))
            caster->CastSpell(target, SPELL_WARRIOR_THUNDERSTRUCK_STUN, true);
    }

    void HandleAfterCast() const
    {
        RollShieldSlamReset(GetCaster());
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_warr_thunder_clap::HandleOnHit);
        AfterCast += SpellCastFn(spell_warr_thunder_clap::HandleAfterCast);
    }
};

// 200860 - Unrivaled Strength (Fury artifact trait)
// "Increases all critical damage you deal by $s1% during Battle Cry." The trait is a DUMMY whose amount
// grows with its rank (ArtifactPowerRank); Battle Cry applies the 200977 buff with that amount.
class spell_warr_unrivaled_strength : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_UNRIVALED_STRENGTH_EFFECT });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_WARRIOR_BATTLE_CRY;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();
        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(aurEff->GetAmount());
        caster->CastSpell(caster, SPELL_WARRIOR_UNRIVALED_STRENGTH_EFFECT, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warr_unrivaled_strength::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warr_unrivaled_strength::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 32215 - Victorious State
class spell_warr_victorious_state : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARRIOR_IMPENDING_VICTORY });
    }

    void HandleOnProc(AuraEffect* /*aurEff*/, ProcEventInfo& procInfo)
    {
        if (procInfo.GetActor()->GetTypeId() == TYPEID_PLAYER && procInfo.GetActor()->ToPlayer()->GetPrimarySpecialization() == ChrSpecialization::WarriorFury)
            PreventDefaultAction();

        procInfo.GetActor()->GetSpellHistory()->ResetCooldown(SPELL_WARRIOR_IMPENDING_VICTORY, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warr_victorious_state::HandleOnProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 34428 - Victory Rush
class spell_warr_victory_rush : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_WARRIOR_VICTORIOUS,
            SPELL_WARRIOR_VICTORY_RUSH_HEAL
        });
    }

    void HandleHeal()
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_WARRIOR_VICTORY_RUSH_HEAL, true);
        caster->RemoveAurasDueToSpell(SPELL_WARRIOR_VICTORIOUS);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_victory_rush::HandleHeal);
    }
};

// 1680 - Whirlwind (Arms)
// 188923 - Cleave: "Increases the damage done by your next Whirlwind by $w1%." The buff is a stacking spellmod
// without charges or proc data, so nothing spent it. Whirlwind's damage casts are spread over 400 ms
// (EffectMiscValue delays of 0/200/400), so the buff is left just long enough for all three.
class spell_warr_whirlwind_arms : public SpellScript
{
    void HandleAfterCast() const
    {
        if (Aura* cleave = GetCaster()->GetAura(SPELL_WARRIOR_CLEAVE_BUFF))
            if (cleave->GetDuration() > CleaveLinger)
                cleave->SetDuration(CleaveLinger);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_whirlwind_arms::HandleAfterCast);
    }

    static constexpr int32 CleaveLinger = 600;
};

// 199658, 199850 - Whirlwind (Arms damage)
// 202316 - Fervor of Battle: "Whirlwind deals $s1% increased damage to your primary target."
class spell_warr_whirlwind_damage_arms : public SpellScript
{
    void HandleDamage()
    {
        Unit* caster = GetCaster();
        AuraEffect const* fervorOfBattle = caster->GetAuraEffect(SPELL_WARRIOR_FERVOR_OF_BATTLE, EFFECT_0);
        if (!fervorOfBattle || GetHitUnit()->GetGUID() != caster->GetTarget())
            return;

        SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), fervorOfBattle->GetAmount()));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_warr_whirlwind_damage_arms::HandleDamage);
    }
};

// 190411 - Whirlwind (Fury)
// 215570 - Wrecking Ball: "Your attacks have a chance to make your next Whirlwind deal $215570s1% increased
// damage." The buff is a 10 sec spellmod without charges or proc data, so nothing ever consumed it and
// every Whirlwind inside those 10 sec was empowered. Whirlwind's own damage casts are spread over 400 ms
// (EffectMiscValue delays of 0/200/400), so the buff is left just long enough for all three.
class spell_warr_whirlwind_fury : public SpellScript
{
    void HandleAfterCast() const
    {
        if (Aura* wreckingBall = GetCaster()->GetAura(SPELL_WARRIOR_WRECKING_BALL_EFFECT))
            if (wreckingBall->GetDuration() > WreckingBallLinger)
                wreckingBall->SetDuration(WreckingBallLinger);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warr_whirlwind_fury::HandleAfterCast);
    }

    static constexpr int32 WreckingBallLinger = 600;
};

// 190456 - Ignore Pain
// "Fight through the pain, ignoring $s2% of the next up to ${($m1/10)*$AP*(1+$@versadmg)} damage you take
// from any sources, based on Rage spent."
// The spell costs 20 Rage plus up to 40 optional Rage (SpellPower.OptionalCost), and the engine already
// charges that optional part (SpellInfo::CalcPowerCost), so the amount scales with what the cast paid
// out of what it could have paid at most - no Rage is touched here.
class spell_warr_ignore_pain : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARRIOR_RENEWED_FURY_EFFECT,
            SPELL_WARRIOR_VENGEANCE_REVENGE
        }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_WARRIOR_NEVER_SURRENDER, EFFECT_0 } });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_WARRIOR_RENEWED_FURY))
            caster->CastSpell(caster, SPELL_WARRIOR_RENEWED_FURY_EFFECT, true);

        // 202572 - Vengeance: "Ignore Pain reduces the Rage cost of your next Revenge by $202573s1%"
        if (caster->HasAura(SPELL_WARRIOR_VENGEANCE_AURA))
            caster->CastSpell(caster, SPELL_WARRIOR_VENGEANCE_REVENGE, true);
    }

    // Share of the maximum cost this cast pays. Taken when the cast starts, while the cost modifiers that
    // shaped the paid amount (Vengeance: Ignore Pain has a single charge) are still on the caster.
    void CalcRageFraction()
    {
        Unit* caster = GetCaster();
        SpellSchoolMask const schoolMask = GetSpellInfo()->GetSchoolMask();
        Optional<SpellPowerCost> baseCost = GetSpellInfo()->CalcPowerCost(POWER_RAGE, false, caster, schoolMask, GetSpell());
        Optional<SpellPowerCost> optionalCost = GetSpellInfo()->CalcPowerCost(POWER_RAGE, true, caster, schoolMask, GetSpell());
        int32 const maxCost = (baseCost ? baseCost->Amount : 0) + (optionalCost ? optionalCost->Amount : 0);
        if (maxCost > 0)
            _rageFraction = std::clamp(float(GetSpell()->GetPowerTypeCostAmount(POWER_RAGE).value_or(maxCost)) / float(maxCost), 0.0f, 1.0f);
    }

    void HandleAbsorbAmount()
    {
        Unit* caster = GetCaster();
        Aura* ignorePain = GetHitAura();
        if (!ignorePain)
            return;

        AuraEffect* absorb = ignorePain->GetEffect(EFFECT_0);
        if (!absorb)
            return;

        float amount = GetEffectInfo(EFFECT_0).BonusCoefficientFromAP * caster->GetTotalAttackPowerValue(BASE_ATTACK) * _rageFraction;
        if (Player const* player = caster->ToPlayer())
            AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + float(player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY)));

        // 202561 - Never Surrender: "Ignore Pain will ignore up to $s1% more damage, based on your missing health."
        if (AuraEffect const* neverSurrender = caster->GetAuraEffect(SPELL_WARRIOR_NEVER_SURRENDER, EFFECT_0))
            AddPct(amount, float(neverSurrender->GetAmount()) * (100.0f - caster->GetHealthPct()) / 100.0f);

        // The amount is built here from the attack power coefficient, so the spellmods on this effect have to be
        // applied here as well: Indomitable (202095), Dragon Skin (203225), Dragon Scales (203581)
        amount = float(caster->ApplyEffectModifiers(GetSpellInfo(), EFFECT_0, double(amount)));

        absorb->ChangeAmount(int32(amount));

        // 203581 - Dragon Scales: "Your next Ignore Pain will ignore $s1% more damage." - no charges, no proc data
        caster->RemoveAurasDueToSpell(SPELL_WARRIOR_DRAGON_SCALES_BUFF);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_warr_ignore_pain::CalcRageFraction);
        OnEffectHitTarget += SpellEffectFn(spell_warr_ignore_pain::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
        AfterHit += SpellHitFn(spell_warr_ignore_pain::HandleAbsorbAmount);
    }

    float _rageFraction = 1.0f;
};

// 190456 - Ignore Pain (absorb aura)
// Only $s2% (EFFECT_1, 90) of each hit is ignored: the aura tooltip reads "Ignoring $s2% of the next
// ${$w1*10/9} total damage", i.e. the remaining amount is spent at 90% of the damage taken.
class spell_warr_ignore_pain_aura : public AuraScript
{
    void OnAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = std::min(absorbAmount, CalculatePct(dmgInfo.GetDamage(), uint32(std::max(GetEffectInfo(EFFECT_1).CalcValue(), 0))));
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_warr_ignore_pain_aura::OnAbsorb, EFFECT_0);
    }
};

void AddSC_warrior_spell_scripts()
{
    RegisterSpellScript(spell_warr_anger_management_proc);
    RegisterSpellScript(spell_warr_avatar);
    RegisterSpellScript(spell_warr_battle_scars);
    RegisterSpellScript(spell_warr_battle_trance);
    RegisterSpellScript(spell_warr_berserker_rage);
    RegisterSpellScript(spell_warr_bladestorm_offhand);
    RegisterSpellScript(spell_warr_bloodbath);
    RegisterSpellScript(spell_warr_bodyguard);
    RegisterSpellScript(spell_warr_bloodthirst);
    RegisterSpellScript(spell_warr_charge);
    RegisterSpellScript(spell_warr_charge_drop_fire_periodic);
    RegisterSpellScript(spell_warr_charge_effect);
    RegisterSpellScript(spell_warr_cleave);
    RegisterSpellScript(spell_warr_colossus_smash);
    RegisterSpellScript(spell_warr_corrupted_blood_of_zakajz);
    RegisterSpellScript(spell_warr_devastate);
    RegisterSpellScript(spell_warr_devastator);
    RegisterSpellScript(spell_warr_odyns_fury);
    RegisterSpellScript(spell_warr_enrage_proc);
    RegisterSpellScript(spell_warr_execute);
    RegisterSpellScript(spell_warr_execute_fury);
    RegisterSpellScript(spell_warr_executioners_precision);
    RegisterSpellScript(spell_warr_focused_rage_arms);
    RegisterSpellScript(spell_warr_frenzy);
    RegisterSpellScript(spell_warr_furious_slash);
    RegisterSpellScript(spell_warr_heroic_leap);
    RegisterSpellScript(spell_warr_heroic_leap_damage);
    RegisterSpellAndAuraScriptPair(spell_warr_ignore_pain, spell_warr_ignore_pain_aura);
    RegisterSpellScript(spell_warr_impending_victory);
    RegisterSpellScript(spell_warr_in_for_the_kill);
    RegisterSpellScript(spell_warr_inspiring_presence);
    RegisterSpellScript(spell_warr_inspiring_presence_heal);
    RegisterSpellScript(spell_warr_intercept);
    RegisterSpellScript(spell_warr_intimidating_shout);
    RegisterSpellScript(spell_warr_item_t10_prot_4p_bonus);
    RegisterSpellScript(spell_warr_massacre);
    RegisterSpellScript(spell_warr_might_of_the_vrykul);
    RegisterSpellScript(spell_warr_mortal_strike);
    RegisterSpellScript(spell_warr_odyns_champion);
    RegisterSpellScript(spell_warr_odyns_fury_cast);
    RegisterSpellScript(spell_warr_opportunity_strikes);
    RegisterSpellScript(spell_warr_overpower);
    RegisterSpellScript(spell_warr_overpower_driver);
    RegisterSpellScript(spell_warr_overpower_proc);
    RegisterSpellScript(spell_warr_precise_strikes);
    RegisterSpellScript(spell_warr_pulse_of_battle);
    RegisterSpellScript(spell_warr_rallying_cry);
    RegisterSpellAndAuraScriptPair(spell_warr_ravager_fury_prot, spell_warr_ravager_fury_prot_aura);
    RegisterSpellScript(spell_warr_ravager_damage);
    RegisterCreatureAI(npc_warr_ravager);
    RegisterSpellScript(spell_warr_war_machine);
    RegisterSpellScript(spell_warr_raging_blow);
    RegisterSpellScript(spell_warr_rampage);
    RegisterSpellScript(spell_warr_revenge);
    RegisterSpellScript(spell_warr_revenge_trigger);
    RegisterSpellScript(spell_warr_second_wind);
    RegisterSpellScript(spell_warr_second_wind_damaged);
    RegisterSpellScript(spell_warr_shattering_throw);
    RegisterSpellScript(spell_warr_shield_bash);
    RegisterSpellScript(spell_warr_shield_block);
    RegisterSpellScript(spell_warr_shield_slam);
    RegisterSpellScript(spell_warr_shockwave);
    RegisterSpellScript(spell_warr_soul_of_the_slaughter);
    RegisterSpellScript(spell_warr_spell_reflection);
    RegisterSpellScript(spell_warr_storm_bolt);
    RegisterSpellScript(spell_warr_sudden_death);
    RegisterSpellScript(spell_warr_touch_of_zakajz);
    RegisterSpellScript(spell_warr_trauma);
    RegisterSpellScript(spell_warr_t3_prot_8p_bonus);
    RegisterSpellScript(spell_warr_tactician);
    RegisterSpellScript(spell_warr_thunder_clap);
    RegisterSpellScript(spell_warr_unrivaled_strength);
    RegisterSpellScript(spell_warr_victorious_state);
    RegisterSpellScript(spell_warr_victory_rush);
    RegisterSpellScript(spell_warr_whirlwind_arms);
    RegisterSpellScript(spell_warr_whirlwind_damage_arms);
    RegisterSpellScript(spell_warr_whirlwind_fury);
}
