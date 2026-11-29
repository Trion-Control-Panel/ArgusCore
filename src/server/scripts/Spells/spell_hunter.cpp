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
 * Scripts for spells with SPELLFAMILY_HUNTER, SPELLFAMILY_PET and SPELLFAMILY_GENERIC spells used by hunter players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_hun_".
 */

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "CreatureAI.h"
#include "GridNotifiersImpl.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Pet.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"

enum HunterSpells
{
    SPELL_HUNTER_A_MURDER_OF_CROWS_DAMAGE           = 131900,
    SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_1         = 131637,
    SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_2         = 131951,
    SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_3         = 131952,
    SPELL_HUNTER_AIMED_SHOT                         = 19434,
    SPELL_HUNTER_ANIMAL_INSTINCTS                   = 204315,
    SPELL_HUNTER_ANIMAL_INSTINCTS_REDUCTION         = 232646,
    SPELL_HUNTER_ARCANE_SHOT                        = 185358,
    SPELL_HUNTER_ARCANE_SHOT_FOCUS                  = 187675,
    SPELL_HUNTER_ASPECT_CHEETAH_SLOW                = 186258,
    SPELL_HUNTER_ASPECT_OF_THE_EAGLE                = 186289,
    SPELL_HUNTER_ASPECT_OF_THE_TURTLE_PACIFY_AURA   = 205769,
    SPELL_HUNTER_AUTO_SHOT                          = 75,
    SPELL_HUNTER_BASIC_ATTACK_COST_MODIFIER         = 62762,
    SPELL_HUNTER_BEAST_CLEAVE_AURA                  = 115939,
    SPELL_HUNTER_BEAST_CLEAVE_DAMAGE                = 118459,
    SPELL_HUNTER_BEAST_CLEAVE_PROC                  = 118455,
    SPELL_HUNTER_BESTIAL_WRATH                      = 19574,
    SPELL_HUNTER_BESTIAL_WRATH_R2                   = 231548,
    SPELL_HUNTER_BINDING_SHOT                       = 109248,
    SPELL_HUNTER_BINDING_SHOT_AURA                  = 117405,
    SPELL_HUNTER_BINDING_SHOT_STUN                  = 117526,
    SPELL_HUNTER_BLACK_ARROW                        = 194599,
    SPELL_HUNTER_BURSTING_SHOT_DISORIENT            = 224729,
    SPELL_HUNTER_CALTROPS_AURA                      = 194279,
    SPELL_HUNTER_CAMOUFLAGE                         = 199483,
    SPELL_HUNTER_CHIMAERA_SHOT_HEAD_1               = 171454,
    SPELL_HUNTER_CHIMAERA_SHOT_HEAD_2               = 171457,
    SPELL_HUNTER_COBRA_SHOT                         = 193455,
    SPELL_HUNTER_DIRE_BEAST_DREAD_WASTES            = 126216,
    SPELL_HUNTER_DIRE_BEAST_DUNGEONS                = 132764,
    SPELL_HUNTER_DIRE_BEAST_EASTERN_KINGDOMS        = 122804,
    SPELL_HUNTER_DIRE_BEAST_FOCUS                   = 120694,
    SPELL_HUNTER_DIRE_BEAST_GENERIC                 = 120679,
    SPELL_HUNTER_DIRE_BEAST_JADE_FOREST             = 121118,
    SPELL_HUNTER_DIRE_BEAST_KALIMDOR                = 122802,
    SPELL_HUNTER_DIRE_BEAST_KRASARANG_WILDS         = 122809,
    SPELL_HUNTER_DIRE_BEAST_KUN_LAI_SUMMIT          = 126214,
    SPELL_HUNTER_DIRE_BEAST_NORTHREND               = 122807,
    SPELL_HUNTER_DIRE_BEAST_OUTLAND                 = 122806,
    SPELL_HUNTER_DIRE_BEAST_TOWNLONG_STEPPES        = 126215,
    SPELL_HUNTER_DIRE_BEAST_VALE_OF_ETERNAL_BLOSSOM = 126213,
    SPELL_HUNTER_DIRE_BEAST_VALLEY_OF_FOUR_WINDS    = 122811,
    SPELL_HUNTER_DIRE_FRENZY                        = 217200,
    SPELL_HUNTER_DIRE_FRENZY_DAMAGE                 = 217207,
    SPELL_HUNTER_DIRE_FRENZY_FOCUS                  = 246152,
    SPELL_HUNTER_DISENGAGE                          = 781,
    SPELL_HUNTER_EXHILARATION                       = 109304,
    SPELL_HUNTER_EXHILARATION_PET                   = 128594,
    SPELL_HUNTER_EXHILARATION_R2                    = 231546,
    SPELL_HUNTER_EXPLOSIVE_SHOT_DAMAGE              = 212680,
    SPELL_HUNTER_EXPLOSIVE_TRAP_DAMAGE              = 13812,
    SPELL_HUNTER_FLANKING_STRIKE                    = 202800,
    SPELL_HUNTER_FLANKING_STRIKE_PROC               = 204740,
    SPELL_HUNTER_FLANKING_STRIKE_PROC_UP            = 206933,
    SPELL_HUNTER_FREEZING_TRAP_AREATRIGGER          = 187651,
    SPELL_HUNTER_FREEZING_TRAP_STUN                 = 3355,
    SPELL_HUNTER_HARPOON                            = 190925,
    SPELL_HUNTER_HARPOON_ROOT                       = 190927,
    SPELL_HUNTER_HIGH_EXPLOSIVE_TRAP                = 236775,
    SPELL_HUNTER_HIGH_EXPLOSIVE_TRAP_DAMAGE         = 236777,
    SPELL_HUNTER_HUNTERS_MARK                       = 185987,
    SPELL_HUNTER_HUNTERS_MARK_AURA                  = 185365,
    SPELL_HUNTER_HUNTERS_MARK_AURA_2                = 185743,
    SPELL_HUNTER_INSANITY                           = 95809,
    SPELL_HUNTER_INTIMIDATION                       = 19577,
    SPELL_HUNTER_INTIMIDATION_STUN                  = 24394,
    SPELL_HUNTER_KILL_COMMAND                       = 34026,
    SPELL_HUNTER_KILL_COMMAND_CHARGE                = 118171,
    SPELL_HUNTER_KILL_COMMAND_TRIGGER               = 83381,
    SPELL_HUNTER_LACERATE                           = 185855,
    SPELL_HUNTER_LONE_WOLF                          = 155228,
    SPELL_HUNTER_MARKED_SHOT                        = 185901,
    SPELL_HUNTER_MARKED_SHOT_DAMAGE                 = 212621,
    SPELL_HUNTER_MARKING_TARGETS                    = 223138,
    SPELL_HUNTER_MASTERS_CALL_TRIGGERED             = 62305,
    SPELL_HUNTER_MISDIRECTION                       = 34477,
    SPELL_HUNTER_MISDIRECTION_PROC                  = 35079,
    SPELL_HUNTER_MONGOOSE_BITE                      = 190928,
    SPELL_HUNTER_MONGOOSE_FURY                      = 190931,
    SPELL_HUNTER_MULTI_SHOT_FOCUS                   = 213363,
    SPELL_HUNTER_MULTISHOT                          = 2643,
    SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_TRIGGERED = 54114,
    SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_DEBUFF    = 55711,
    SPELL_HUNTER_POSTHASTE_INCREASE_SPEED           = 118922,
    SPELL_HUNTER_POSTHASTE_TALENT                   = 109215,
    SPELL_HUNTER_RANGERS_NET_INCREASE_SPEED         = 206755,
    SPELL_HUNTER_RAPTOR_STRIKE                      = 186270,
    SPELL_HUNTER_SENTINEL                           = 206817,
    SPELL_HUNTER_SERPENT_STING                      = 87935,
    SPELL_HUNTER_SERPENT_STING_DAMAGE               = 118253,
    SPELL_HUNTER_SPIKED_COLLAR                      = 53184,
    SPELL_HUNTER_STICKY_BOMB_PROC                   = 191244,
    SPELL_HUNTER_T9_4P_GREATNESS                    = 68130,
    SPELL_HUNTER_TAR_TRAP                           = 187699,
    SPELL_HUNTER_TAR_TRAP_AREATRIGGER               = 187700,
    SPELL_HUNTER_TAR_TRAP_SLOW                      = 135299,
    SPELL_HUNTER_THROWING_AXES_DAMAGE               = 200167,
    SPELL_HUNTER_VULNERABLE                         = 187131,
    SPELL_HUNTER_WILD_CALL_AURA                     = 185791,
    SPELL_ROAR_OF_SACRIFICE_TRIGGERED               = 67481
};

enum MiscSpells
{
    SPELL_DRAENEI_GIFT_OF_THE_NAARU                 = 59543,
    SPELL_MAGE_TEMPORAL_DISPLACEMENT                = 80354,
    SPELL_SHAMAN_EXHAUSTION                         = 57723,
    SPELL_SHAMAN_SATED                              = 57724
};

namespace
{
// Spell scripts also run on partitioned continent maps, where a pet, a summon or another player can be owned by a different
// partition worker than the unit the script runs for. Casts, auras and damage are guarded by the engine; a direct poke into
// another unit (its AI, its event queue, its threat redirects) is not, so those go through here: the action runs now when the
// executing thread may touch the unit, and otherwise at the map's serial barrier with the unit resolved again by GUID.
// The action must capture GUIDs only, never pointers.
template <typename Action>
void RunOnUnitWhenSafe(Unit* unit, Action&& action)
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

// Shortens the remaining cooldown of a spell, whether it recovers through a plain cooldown or through a charge category
void ReduceRemainingCooldown(Unit* caster, uint32 spellId, Milliseconds amount)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!spellInfo)
        return;

    if (spellInfo->ChargeCategoryId)
        caster->GetSpellHistory()->ModifyChargeRecoveryTime(spellInfo->ChargeCategoryId, -amount);
    else
        caster->GetSpellHistory()->ModifyCooldown(spellInfo, -amount);
}

// Gives back one charge of a charge based spell (Dire Beast, Dire Frenzy, Disengage, Harpoon and Mongoose Bite have no
// plain cooldown in 7.3.5, so SpellHistory::ResetCooldown does nothing for them)
void RestoreSpellCharge(Unit* caster, uint32 spellId)
{
    if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
        if (spellInfo->ChargeCategoryId)
            caster->GetSpellHistory()->RestoreCharge(spellInfo->ChargeCategoryId);
}
}

// 131894 - A Murder of Crows
class spell_hun_a_murder_of_crows : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_HUNTER_A_MURDER_OF_CROWS_DAMAGE,
            SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_1,
            SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_2,
            SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_3
        });
    }

    void HandleDummyTick(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();

        if (Unit* caster = GetCaster())
            caster->CastSpell(target, SPELL_HUNTER_A_MURDER_OF_CROWS_DAMAGE, true);

        target->CastSpell(target, SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_1, true);
        target->CastSpell(target, SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_2, true);
        target->CastSpell(target, SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_3, true);
        target->CastSpell(target, SPELL_HUNTER_A_MURDER_OF_CROWS_VISUAL_3, true); // not a mistake, it is intended to cast twice
    }

    void RemoveEffect(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            if (Unit* caster = GetCaster())
                caster->GetSpellHistory()->ResetCooldown(GetId(), true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hun_a_murder_of_crows::HandleDummyTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectRemove += AuraEffectRemoveFn(spell_hun_a_murder_of_crows::RemoveEffect, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 90355 - Ancient Hysteria (Core Hound pet)
// The haste itself is plain aura data; what is not is the lockout shared with Bloodlust, Heroism and Time Warp.
class spell_hun_ancient_hysteria : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_INSANITY, SPELL_MAGE_TEMPORAL_DISPLACEMENT, SPELL_SHAMAN_EXHAUSTION, SPELL_SHAMAN_SATED });
    }

    void RemoveInvalidTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(Trinity::UnitAuraCheck(true, SPELL_HUNTER_INSANITY));
        targets.remove_if(Trinity::UnitAuraCheck(true, SPELL_MAGE_TEMPORAL_DISPLACEMENT));
        targets.remove_if(Trinity::UnitAuraCheck(true, SPELL_SHAMAN_EXHAUSTION));
        targets.remove_if(Trinity::UnitAuraCheck(true, SPELL_SHAMAN_SATED));
    }

    void ApplyDebuff()
    {
        if (Unit* target = GetHitUnit())
            target->CastSpell(target, SPELL_HUNTER_INSANITY, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hun_ancient_hysteria::RemoveInvalidTargets, EFFECT_0, TARGET_UNIT_CASTER_AREA_RAID);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hun_ancient_hysteria::RemoveInvalidTargets, EFFECT_1, TARGET_UNIT_CASTER_AREA_RAID);
        AfterHit += SpellHitFn(spell_hun_ancient_hysteria::ApplyDebuff);
    }
};

// 185358 - Arcane Shot
// Part of Legion Marksmanship's Hunter's Mark/Vulnerable kit: if the Hunter currently has the
// Marking Targets buff (granted by Hunter's Mark's own DB2 proc data, gated to Auto Shot by
// spell_hun_hunters_mark below), the next Arcane Shot applies Hunter's Mark to its target and
// consumes the buff.
// The Focus the shot generates ("Generates $187675s1 Focus") is a separate energize spell that no effect of 185358 triggers.
class spell_hun_arcane_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_ARCANE_SHOT_FOCUS, SPELL_HUNTER_HUNTERS_MARK_AURA, SPELL_HUNTER_HUNTERS_MARK_AURA_2 });
    }

    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(caster, SPELL_HUNTER_ARCANE_SHOT_FOCUS, true);

        if (caster->HasAura(SPELL_HUNTER_MARKING_TARGETS))
        {
            caster->CastSpell(target, SPELL_HUNTER_HUNTERS_MARK_AURA, true);
            caster->CastSpell(caster, SPELL_HUNTER_HUNTERS_MARK_AURA_2, true);
            caster->RemoveAurasDueToSpell(SPELL_HUNTER_MARKING_TARGETS);
        }
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_arcane_shot::HandleOnHit);
    }
};

// 186257 - Aspect of the Cheetah
class spell_hun_aspect_cheetah : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_HUNTER_ASPECT_CHEETAH_SLOW
        });
    }

    void HandleOnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            GetTarget()->CastSpell(GetTarget(), SPELL_HUNTER_ASPECT_CHEETAH_SLOW, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_aspect_cheetah::HandleOnRemove, EFFECT_0, SPELL_AURA_MOD_INCREASE_SPEED, AURA_EFFECT_HANDLE_REAL);
    }
};

// 186265 - Aspect of the Turtle
class spell_hun_aspect_of_the_turtle : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_ASPECT_OF_THE_TURTLE_PACIFY_AURA });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_HUNTER_ASPECT_OF_THE_TURTLE_PACIFY_AURA, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_HUNTER_ASPECT_OF_THE_TURTLE_PACIFY_AURA);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_hun_aspect_of_the_turtle::OnApply, EFFECT_0, SPELL_AURA_MOD_ATTACKER_MELEE_HIT_CHANCE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_aspect_of_the_turtle::OnRemove, EFFECT_0, SPELL_AURA_MOD_ATTACKER_MELEE_HIT_CHANCE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 120361 - Barrage (the shots that 120360 fires every 200 ms)
// Each shot is 80% weapon damage to every enemy in the cone (EFFECT_1, "$120361sw2"), which the engine computes from the
// effect data. Only the line of sight filter is scripted: an earlier version also replaced the damage with a recomputed
// value that it halved for every target without the caster's own 120360 aura, i.e. for all of them.
class spell_hun_barrage : public SpellScript
{
    void CheckLOS(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        Unit* caster = GetCaster();
        if (!caster)
            return;

        targets.remove_if([caster](WorldObject* object) -> bool
        {
            if (!object)
                return true;

            if (!object->IsWithinLOSInMap(caster))
                return true;

            if (object->ToUnit() && !caster->IsValidAttackTarget(object->ToUnit()))
                return true;

            return false;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hun_barrage::CheckLOS, EFFECT_0, TARGET_UNIT_CONE_ENEMY_24);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hun_barrage::CheckLOS, EFFECT_1, TARGET_UNIT_CONE_ENEMY_24);
    }
};

// 2643 - Multi-Shot (Beast Cleave tie-in)
// With the Beast Cleave passive (115939), Multi-Shot puts the cleave proc on the active pet. The script has to sit on
// Multi-Shot: bound to the passive itself its AfterCast never ran.
// NOTE: the reference also passes it to a second, Survival-only "Hati" companion wolf -
// Player::GetHati() doesn't exist anywhere in ArgusCore (same gap as Kill Command earlier this
// session), dropped for the same reason.
class spell_hun_beast_cleave : public SpellScript
{
    void HandleAfterCast()
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player || !player->HasAura(SPELL_HUNTER_BEAST_CLEAVE_AURA))
            return;

        if (Pet* pet = player->GetPet())
            player->CastSpell(pet, SPELL_HUNTER_BEAST_CLEAVE_PROC, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hun_beast_cleave::HandleAfterCast);
    }
};

// 118455 - Beast Cleave (proc)
// While the pet has this buff, each of its non-cleave hits also strikes the enemies around it for the percentage of that
// hit's damage given by the Beast Cleave passive (100% in 7.3.5).
class spell_hun_beast_cleave_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_BEAST_CLEAVE_DAMAGE }) && ValidateSpellEffect({ { SPELL_HUNTER_BEAST_CLEAVE_AURA, EFFECT_0 } });
    }

    void OnProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        if (eventInfo.GetActor() != GetTarget())
            return;

        if (damageInfo->GetSpellInfo() && damageInfo->GetSpellInfo()->Id == SPELL_HUNTER_BEAST_CLEAVE_DAMAGE)
            return;

        // "$115939s1% as much"
        int32 pct = sSpellMgr->AssertSpellInfo(SPELL_HUNTER_BEAST_CLEAVE_AURA, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue();
        int32 bp = CalculatePct(int32(damageInfo->GetDamage()), pct);
        GetTarget()->CastSpell(GetTarget(), SPELL_HUNTER_BEAST_CLEAVE_DAMAGE, CastSpellExtraArgs(SPELLVALUE_BASE_POINT0, bp).SetTriggerFlags(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_hun_beast_cleave_proc::OnProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 194599 - Black Arrow
// "When you kill an enemy, the remaining cooldown on Black Arrow will reset."
class playerScript_hun_black_arrow : public PlayerScript
{
public:
    playerScript_hun_black_arrow() : PlayerScript("playerScript_hun_black_arrow") { }

    void OnCreatureKill(Player* killer, Creature* /*killed*/) override
    {
        ResetBlackArrow(killer);
    }

    void OnPVPKill(Player* killer, Player* /*killed*/) override
    {
        ResetBlackArrow(killer);
    }

private:
    static void ResetBlackArrow(Player* killer)
    {
        if (killer->GetClass() != CLASS_HUNTER || !killer->HasSpell(SPELL_HUNTER_BLACK_ARROW))
            return;

        if (killer->GetSpellHistory()->HasCooldown(SPELL_HUNTER_BLACK_ARROW))
            killer->GetSpellHistory()->ResetCooldown(SPELL_HUNTER_BLACK_ARROW, true);
    }
};

// 204089 - Bullseye
// 35110 - Bombardment
// Gates the talent aura's own DB2 proc data to a critical Multi-Shot only.
class spell_hun_bombardment : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_HUNTER_MULTISHOT && (eventInfo.GetHitMask() & PROC_HIT_CRITICAL);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_bombardment::CheckProc);
    }
};

class spell_hun_bullseye : public AuraScript
{
    static bool CheckEffectProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActionTarget()->HealthBelowPct(aurEff->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_hun_bullseye::CheckEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 186387 - Bursting Shot
// Damage and knockback are effect data; the disorient (224729) is a separate spell that nothing in 186387 triggers.
class spell_hun_bursting_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_BURSTING_SHOT_DISORIENT });
    }

    void HandleAfterHit()
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_HUNTER_BURSTING_SHOT_DISORIENT, true);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_hun_bursting_shot::HandleAfterHit);
    }
};

// 883 - Call Pet 1
// 83242 - Call Pet 2
// 83243 - Call Pet 3
// 83244 - Call Pet 4
// 83245 - Call Pet 5
// Lone Wolf: "Increases your damage by $s1%, but you can no longer use Call Pet."
class spell_hun_call_pet : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_LONE_WOLF });
    }

    SpellCastResult CheckCast()
    {
        return GetCaster()->HasAura(SPELL_HUNTER_LONE_WOLF) ? SPELL_FAILED_SPELL_UNAVAILABLE : SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hun_call_pet::CheckCast);
    }
};

// 187708 - Carve
// Survival's melee cleave: if the Hunter knows Serpent Sting, also applies its DoT to the
// target. Same interaction as spell_hun_raptor_strike below (Survival's single-target builder).
// 199483 - Camouflage
// Mirrors the stealth aura onto the active pet so it also benefits from Camouflage while the
// Hunter is stealthed.
class spell_hun_camouflage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_CAMOUFLAGE });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (caster && caster->IsPlayer())
            if (Unit* pet = caster->GetGuardianPet())
                pet->CastSpell(pet, SPELL_HUNTER_CAMOUFLAGE, true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (caster && caster->IsPlayer())
            if (Unit* pet = caster->GetGuardianPet())
                pet->RemoveAurasDueToSpell(SPELL_HUNTER_CAMOUFLAGE);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_hun_camouflage::OnApply, EFFECT_0, SPELL_AURA_MOD_STEALTH, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_hun_camouflage::OnRemove, EFFECT_0, SPELL_AURA_MOD_STEALTH, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_hun_carve : public SpellScript
{
    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        Player* player = caster ? caster->ToPlayer() : nullptr;
        Unit* target = GetHitUnit();
        if (!player || !target)
            return;

        if (player->HasSpell(SPELL_HUNTER_SERPENT_STING))
            player->CastSpell(target, SPELL_HUNTER_SERPENT_STING_DAMAGE, true);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_carve::HandleOnHit);
    }
};

// 53209 - Chimaera Shot
// Beast Mastery talent during Legion (confirmed active through patch 7.2.5, redesigned for
// Marksmanship only in Shadowlands - genuinely period-appropriate for 7.3.5). The two-headed
// shot randomly deals one of two damage types.
class spell_hun_chimaera_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_CHIMAERA_SHOT_HEAD_1, SPELL_HUNTER_CHIMAERA_SHOT_HEAD_2 });
    }

    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(target, urand(0, 1) ? SPELL_HUNTER_CHIMAERA_SHOT_HEAD_1 : SPELL_HUNTER_CHIMAERA_SHOT_HEAD_2, true);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_chimaera_shot::HandleOnHit);
    }
};

// Cobra Sting (378750) removed: confirmed Dragonflight (patch 10.0.0) content via web search -
// didn't exist yet in Legion 7.3.5 (also removed again in patch 11.0.0). Id completely absent
// from this build (no Spell record at all, local dump), and the class was never bound in the DB
// either, so nothing to unbind.

// spell_hun_concussive_shot and spell_hun_steady_shot removed: Steady Shot (56641) and its Focus energize (77443) do not
// exist in 7.3.5, and "Cobra Shot / Steady Shot extend Concussive Shot" is a later expansion's mechanic, so the first
// returned before doing anything on every Cobra Shot and the second could not be bound to a spell at all.

// Shared by Dire Beast and Dire Frenzy: Wild Call's "cooldown is reset" marker is used up, and Bestial Wrath (Rank 2)
// takes $19574s3 sec off Bestial Wrath's remaining cooldown.
static void HandleDireAbilityUsed(Unit* caster)
{
    caster->RemoveAurasDueToSpell(SPELL_HUNTER_WILD_CALL_AURA);

    if (caster->HasAura(SPELL_HUNTER_BESTIAL_WRATH_R2))
    {
        SpellInfo const* bestialWrath = sSpellMgr->AssertSpellInfo(SPELL_HUNTER_BESTIAL_WRATH, DIFFICULTY_NONE);
        caster->GetSpellHistory()->ModifyCooldown(bestialWrath, -Seconds(bestialWrath->GetEffect(EFFECT_2).CalcValue(caster)));
    }
}

// 120679 - Dire Beast
// The spell itself only puts a dummy aura on the target. The beast comes from one of the per-region summon spells, and
// the Focus ("Generates ... Focus over $120694d") from 120694, which targets the summoner and so has to be cast by the beast.
class spell_hun_dire_beast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_HUNTER_BESTIAL_WRATH, EFFECT_2 } }) && ValidateSpellInfo(
        {
            SPELL_HUNTER_DIRE_BEAST_DREAD_WASTES,
            SPELL_HUNTER_DIRE_BEAST_DUNGEONS,
            SPELL_HUNTER_DIRE_BEAST_EASTERN_KINGDOMS,
            SPELL_HUNTER_DIRE_BEAST_FOCUS,
            SPELL_HUNTER_DIRE_BEAST_JADE_FOREST,
            SPELL_HUNTER_DIRE_BEAST_KALIMDOR,
            SPELL_HUNTER_DIRE_BEAST_KRASARANG_WILDS,
            SPELL_HUNTER_DIRE_BEAST_KUN_LAI_SUMMIT,
            SPELL_HUNTER_DIRE_BEAST_NORTHREND,
            SPELL_HUNTER_DIRE_BEAST_OUTLAND,
            SPELL_HUNTER_DIRE_BEAST_TOWNLONG_STEPPES,
            SPELL_HUNTER_DIRE_BEAST_VALE_OF_ETERNAL_BLOSSOM,
            SPELL_HUNTER_DIRE_BEAST_VALLEY_OF_FOUR_WINDS
        });
    }

    static uint32 GetSummonSpell(Unit const* caster)
    {
        switch (caster->GetZoneId())
        {
            case 5785: return SPELL_HUNTER_DIRE_BEAST_JADE_FOREST;
            case 5805: return SPELL_HUNTER_DIRE_BEAST_VALLEY_OF_FOUR_WINDS;
            case 5840: return SPELL_HUNTER_DIRE_BEAST_VALE_OF_ETERNAL_BLOSSOM;
            case 5841: return SPELL_HUNTER_DIRE_BEAST_KUN_LAI_SUMMIT;
            case 5842: return SPELL_HUNTER_DIRE_BEAST_TOWNLONG_STEPPES;
            case 6134: return SPELL_HUNTER_DIRE_BEAST_KRASARANG_WILDS;
            case 6138: return SPELL_HUNTER_DIRE_BEAST_DREAD_WASTES;
            default:
                break;
        }

        switch (caster->GetMapId())
        {
            case 0:   return SPELL_HUNTER_DIRE_BEAST_EASTERN_KINGDOMS;
            case 1:   return SPELL_HUNTER_DIRE_BEAST_KALIMDOR;
            case 530: return SPELL_HUNTER_DIRE_BEAST_OUTLAND;
            case 571: return SPELL_HUNTER_DIRE_BEAST_NORTHREND;
            default:
                break;
        }

        return caster->GetMap()->IsDungeon() ? SPELL_HUNTER_DIRE_BEAST_DUNGEONS : SPELL_HUNTER_DIRE_BEAST_KALIMDOR;
    }

    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        uint32 summonSpell = GetSummonSpell(caster);
        caster->CastSpell(target, summonSpell, true);

        for (Unit* controlled : caster->m_Controlled)
            if (controlled->GetUInt32Value(UNIT_CREATED_BY_SPELL) == summonSpell && !controlled->HasAura(SPELL_HUNTER_DIRE_BEAST_FOCUS))
                controlled->CastSpell(nullptr, SPELL_HUNTER_DIRE_BEAST_FOCUS, true);
    }

    void HandleAfterCast()
    {
        HandleDireAbilityUsed(GetCaster());
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_dire_beast::HandleOnHit);
        AfterCast += SpellCastFn(spell_hun_dire_beast::HandleAfterCast);
    }
};

// 217200 - Dire Frenzy
// The pet performs $s1 attacks (217207) in quick succession; the attack speed aura on the pet is effect data. The Focus
// ("Generates ... Focus over $246152d") is a separate spell that nothing in 217200 triggers.
class spell_hun_dire_frenzy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_HUNTER_BESTIAL_WRATH, EFFECT_2 } })
            && ValidateSpellInfo({ SPELL_HUNTER_DIRE_FRENZY_DAMAGE, SPELL_HUNTER_DIRE_FRENZY_FOCUS });
    }

    SpellCastResult CheckCast()
    {
        Guardian* pet = GetCaster()->GetGuardianPet();
        if (!pet || !pet->IsAlive())
            return SPELL_FAILED_NO_PET;

        if (pet->HasAuraType(SPELL_AURA_MOD_STUN) || pet->HasAuraType(SPELL_AURA_MOD_CONFUSE) ||
            pet->HasAuraType(SPELL_AURA_MOD_SILENCE) || pet->HasAuraType(SPELL_AURA_MOD_FEAR) ||
            pet->HasAuraType(SPELL_AURA_MOD_FEAR_2))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void HandleOnCast()
    {
        Unit* caster = GetCaster();
        Guardian* pet = caster->GetGuardianPet();
        Unit* target = GetExplTargetUnit();
        if (!pet || !target)
            return;

        int32 attacks = GetEffectInfo(EFFECT_0).CalcValue(caster);
        RunOnUnitWhenSafe(pet, [targetGuid = target->GetGUID(), attacks](Unit* petUnit)
        {
            Unit* petTarget = ObjectAccessor::GetUnit(*petUnit, targetGuid);
            if (!petTarget)
                return;

            if (petUnit->GetVictim() && petUnit->GetVictim() != petTarget)
                petUnit->AttackStop();

            if (Creature* petCreature = petUnit->ToCreature())
                if (CreatureAI* ai = petCreature->AI())
                    ai->AttackStart(petTarget);

            // the events live in the pet's own queue and die with it
            for (int32 i = 0; i < attacks; ++i)
            {
                petUnit->m_Events.AddEventAtOffset([petUnit, targetGuid]()
                {
                    if (Unit* frenzyTarget = ObjectAccessor::GetUnit(*petUnit, targetGuid))
                        petUnit->CastSpell(frenzyTarget, SPELL_HUNTER_DIRE_FRENZY_DAMAGE,
                            TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS);
                }, Milliseconds(200 * i));
            }
        });

        caster->CastSpell(caster, SPELL_HUNTER_DIRE_FRENZY_FOCUS, true);
    }

    void HandleAfterCast()
    {
        HandleDireAbilityUsed(GetCaster());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hun_dire_frenzy::CheckCast);
        OnCast += SpellCastFn(spell_hun_dire_frenzy::HandleOnCast);
        AfterCast += SpellCastFn(spell_hun_dire_frenzy::HandleAfterCast);
    }
};

// 109304 - Exhilaration
class spell_hun_exhilaration : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_EXHILARATION_R2, SPELL_HUNTER_LONE_WOLF });
    }

    void HandleOnHit()
    {
        if (GetCaster()->HasAura(SPELL_HUNTER_EXHILARATION_R2) && !GetCaster()->HasAura(SPELL_HUNTER_LONE_WOLF))
            GetCaster()->CastSpell(nullptr, SPELL_HUNTER_EXHILARATION_PET, true);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_exhilaration::HandleOnHit);
    }
};

// Removed spell_hun_explosive_shot: real 212431 (confirmed via SpellEffect.db2) has only 2 effects
// - EFFECT_0 is SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS (swaps the action bar to "Detonate!", base
// value 212679) and EFFECT_1 is a visual effect - no periodic damage tick at all. The action-bar
// override is already fully native (AuraEffect::HandleNoImmediateEffect, "implemented in
// Unit::GetCastSpellInfo"), and Detonate! (212679) is itself a plain SCHOOL_DAMAGE spell with no
// special requirements - so this ability needs no script at all.

// 109248 - Binding Shot
// 1524 - AreatriggerId
// Enemies in the area are tethered (117405); one that leaves it while tethered is stunned (117526).
struct areatrigger_hun_binding_shot : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_HUNTER_BINDING_SHOT_AURA, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        // every unit still inside also "exits" when the areatrigger goes away: that is not breaking the tether
        if (at->IsRemoved() || !unit->HasAura(SPELL_HUNTER_BINDING_SHOT_AURA, at->GetCasterGuid()))
            return;

        unit->RemoveAurasDueToSpell(SPELL_HUNTER_BINDING_SHOT_AURA, at->GetCasterGuid());
        if (Unit* caster = at->GetCaster())
            caster->CastSpell(unit, SPELL_HUNTER_BINDING_SHOT_STUN, true);
    }
};

// 194278 - Caltrops
// 5084 - AreatriggerId
struct areatrigger_hun_caltrops : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_HUNTER_CALTROPS_AURA, true);
    }

    void OnUpdate(uint32 diff) override
    {
        _refreshTimer += diff;
        if (_refreshTimer < 1000)
            return;

        _refreshTimer -= 1000;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        for (ObjectGuid const& guid : at->GetInsideUnits())
            if (Unit* unit = ObjectAccessor::GetUnit(*at, guid))
                if (caster->IsValidAttackTarget(unit))
                    caster->CastSpell(unit, SPELL_HUNTER_CALTROPS_AURA, true);
    }

private:
    uint32 _refreshTimer = 0;
};

// 13813 - Explosive Trap
// 1613 - AreatriggerId
struct areatrigger_hun_explosive_trap : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (_triggered)
            return;

        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit))
            {
                _triggered = true;
                caster->CastSpell(at->GetPosition(), SPELL_HUNTER_EXPLOSIVE_TRAP_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                at->Remove();
            }
        }
    }

private:
    bool _triggered = false;
};

// 187651 - Freezing Trap
// 4424 - AreatriggerId
struct areatrigger_hun_freezing_trap : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnInitialize() override
    {
        // "Limit 1."
        if (Unit* caster = at->GetCaster())
            for (AreaTrigger* other : caster->GetAreaTriggers(SPELL_HUNTER_FREEZING_TRAP_AREATRIGGER))
                other->SetDuration(0);
    }

    void OnUnitEnter(Unit* unit) override
    {
        // "incapacitates the first enemy that approaches"
        if (_triggered)
            return;

        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit))
            {
                _triggered = true;
                caster->CastSpell(unit, SPELL_HUNTER_FREEZING_TRAP_STUN, true);
                at->Remove();
            }
        }
    }

private:
    bool _triggered = false;
};

// 236775 - High Explosive Trap
// 9810 - AreatriggerId
struct areatrigger_hun_high_explosive_trap : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnInitialize() override
    {
        if (Unit* caster = at->GetCaster())
            for (AreaTrigger* other : caster->GetAreaTriggers(SPELL_HUNTER_HIGH_EXPLOSIVE_TRAP))
                other->SetDuration(0);
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit))
            {
                caster->CastSpell(at->GetPosition(), SPELL_HUNTER_HIGH_EXPLOSIVE_TRAP_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                at->Remove();
            }
        }
    }
};

// 5384 - Feign Death
// Snapshots health/focus the instant Feign Death applies and restores them when it's removed,
// so nothing that happens while "dead" (regen ticking, a lagging DoT, etc.) can leave the
// Hunter with the wrong values once they stand back up.
// Farstrider
// Proc-driven: a critical hit resets whichever gap-closer the Hunter actually has (Disengage
// or Harpoon).
// NOTE: the reference resets SPELL_HUNTER_DISENGAGE's cooldown in *both* branches - the second
// branch checks `HasSpell(SPELL_HUNTER_HARPOON)` but then calls
// `ResetCooldown(SPELL_HUNTER_DISENGAGE, ...)` again, an apparent copy-paste bug that would
// leave Harpoon's cooldown untouched even when the Hunter has Harpoon instead of Disengage.
// Fixed to reset Harpoon's own cooldown in that branch.
class spell_hun_farstrider : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) != 0;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        // both recover through a charge category, not a cooldown
        if (player->HasSpell(SPELL_HUNTER_DISENGAGE))
            RestoreSpellCharge(player, SPELL_HUNTER_DISENGAGE);

        if (player->HasSpell(SPELL_HUNTER_HARPOON))
            RestoreSpellCharge(player, SPELL_HUNTER_HARPOON);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_farstrider::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_hun_farstrider::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

class spell_hun_feign_death : public AuraScript
{
    uint64 health = 0;
    int32 focus = 0;

    void HandleEffectApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        health = GetTarget()->GetHealth();
        focus = GetTarget()->GetPower(POWER_FOCUS);
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (health && focus)
        {
            GetTarget()->SetHealth(health);
            GetTarget()->SetPower(POWER_FOCUS, focus);
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_hun_feign_death::HandleEffectApply, EFFECT_0, SPELL_AURA_FEIGN_DEATH, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_feign_death::HandleEffectRemove, EFFECT_0, SPELL_AURA_FEIGN_DEATH, AURA_EFFECT_HANDLE_REAL);
    }
};

// 190925 - Harpoon
// Survival's gap-closer: roots the target, then jumps the Hunter to them.
// 202800 - Flanking Strike
// "If the target is attacking you, your pet's attack will deal $s3% increased damage and $s4% increased threat. Otherwise,
// your attack will deal $s3% increased damage." The pet strikes with 206933 in the first case and with 204740 in the second.
// Also the trigger of Animal Instincts (204315).
// Not done: the "Aspect of the Beast" bonus, which depends on the pet's specialization.
class spell_hun_flanking_strike : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } })
            && ValidateSpellInfo({ SPELL_HUNTER_FLANKING_STRIKE_PROC, SPELL_HUNTER_FLANKING_STRIKE_PROC_UP, SPELL_HUNTER_ANIMAL_INSTINCTS_REDUCTION });
    }

    void HandlePetStrike(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        _targetAttacksCaster = target->GetVictim() == caster;

        Guardian* pet = caster->GetGuardianPet();
        if (!pet || !pet->IsAlive())
            return;

        uint32 petSpell = _targetAttacksCaster ? SPELL_HUNTER_FLANKING_STRIKE_PROC_UP : SPELL_HUNTER_FLANKING_STRIKE_PROC;
        RunOnUnitWhenSafe(pet, [targetGuid = target->GetGUID(), petSpell](Unit* petUnit)
        {
            Unit* petTarget = ObjectAccessor::GetUnit(*petUnit, targetGuid);
            if (!petTarget)
                return;

            if (Creature* petCreature = petUnit->ToCreature())
                if (CreatureAI* ai = petCreature->AI())
                    ai->AttackStart(petTarget);

            petUnit->CastSpell(petTarget, petSpell, true);
        });
    }

    void HandleOnHit()
    {
        // the weapon damage of both effects is summed up by now, the effect hooks run before it exists
        if (!_targetAttacksCaster)
            SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), GetEffectInfo(EFFECT_2).CalcValue(GetCaster())));
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_HUNTER_ANIMAL_INSTINCTS))
            return;

        // "reduces the remaining cooldown by $232646d of a random one of the following abilities"
        Milliseconds reduction = Milliseconds(sSpellMgr->AssertSpellInfo(SPELL_HUNTER_ANIMAL_INSTINCTS_REDUCTION, DIFFICULTY_NONE)->GetMaxDuration());
        switch (urand(0, 3))
        {
            case 0: ReduceRemainingCooldown(caster, SPELL_HUNTER_HARPOON, reduction); break;
            case 1: ReduceRemainingCooldown(caster, SPELL_HUNTER_ASPECT_OF_THE_EAGLE, reduction); break;
            case 2: ReduceRemainingCooldown(caster, SPELL_HUNTER_MONGOOSE_BITE, reduction); break;
            default: ReduceRemainingCooldown(caster, SPELL_HUNTER_FLANKING_STRIKE, reduction); break;
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_flanking_strike::HandlePetStrike, EFFECT_2, SPELL_EFFECT_DUMMY);
        OnHit += SpellHitFn(spell_hun_flanking_strike::HandleOnHit);
        AfterCast += SpellCastFn(spell_hun_flanking_strike::HandleAfterCast);
    }

    bool _targetAttacksCaster = false;
};

// Flanking Strike's pet half, from the description variables of 202800 (7.3.5):
// $damage=${1.6*(($AP*4.2))*(1+$@versadmg)*$<lowNerf>}, $lowNerf=${$min($pl,20)*0.05}
// Versatility is part of the done bonus of a player controlled unit.
static int32 CalculateFlankingStrikePetDamage(Unit* pet, Unit* owner, Unit* target, SpellInfo const* spellInfo, SpellEffectInfo const& effectInfo)
{
    float damage = 1.6f * owner->GetTotalAttackPowerValue(BASE_ATTACK) * 4.2f;
    damage *= std::min<int32>(owner->GetLevel(), 20) * 0.05f;

    int32 result = pet->SpellDamageBonusDone(target, spellInfo, int32(damage), SPELL_DIRECT_DAMAGE, effectInfo);
    return target->SpellDamageBonusTaken(pet, spellInfo, result, SPELL_DIRECT_DAMAGE);
}

// 204740 - Flanking Strike (pet damage)
class spell_hun_flanking_strike_proc : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* owner = caster->GetOwner();
        Unit* target = GetHitUnit();
        if (!owner)
            return;

        SetHitDamage(CalculateFlankingStrikePetDamage(caster, owner, target, GetSpellInfo(), GetEffectInfo()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_flanking_strike_proc::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 206933 - Flanking Strike (pet damage when the target attacks the hunter: +$202800s3% damage, +$202800s4% threat)
class spell_hun_flanking_strike_proc_up : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_HUNTER_FLANKING_STRIKE, EFFECT_3 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* owner = caster->GetOwner();
        Unit* target = GetHitUnit();
        if (!owner)
            return;

        int32 damage = CalculateFlankingStrikePetDamage(caster, owner, target, GetSpellInfo(), GetEffectInfo());
        SetHitDamage(damage + CalculatePct(damage, FlankingStrikeInfo()->GetEffect(EFFECT_2).CalcValue()));
    }

    void HandleThreat()
    {
        // "$s4% increased threat": the hit itself already gave its damage as threat
        if (int32 damage = GetHitDamage())
        {
            float extraThreat = float(CalculatePct(damage, FlankingStrikeInfo()->GetEffect(EFFECT_3).CalcValue()));
            GetHitUnit()->GetThreatManager().AddThreat(GetCaster(), extraThreat, GetSpellInfo());
        }
    }

    static SpellInfo const* FlankingStrikeInfo()
    {
        return sSpellMgr->AssertSpellInfo(SPELL_HUNTER_FLANKING_STRIKE, DIFFICULTY_NONE);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_flanking_strike_proc_up::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterHit += SpellHitFn(spell_hun_flanking_strike_proc_up::HandleThreat);
    }
};

class spell_hun_harpoon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_HARPOON, SPELL_HUNTER_HARPOON_ROOT });
    }

    void CastHarpoon()
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        Unit* target = GetExplTargetUnit();
        if (!player || !target)
            return;

        player->CastSpell(target, SPELL_HUNTER_HARPOON_ROOT, true);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        Unit* target = GetExplTargetUnit();
        if (!player || !target)
            return;

        WorldLocation pTarget = target->GetWorldLocation();

        float speedZ = 1.8f;
        float speedXY = player->GetExactDist2d(&pTarget) * 10.0f / speedZ;
        player->GetMotionMaster()->MoveJump(pTarget, speedXY, speedZ, EVENT_JUMP);
    }

    void HandleAfterCast()
    {
        // NOTE: matches ArgusCore's own native spell_hun_posthaste class (bound to Disengage),
        // which checks HasAura() rather than the reference's HasSpell() for this exact same
        // talent - kept consistent with that already-working implementation.
        // "Harpoon also frees you from all movement impairing effects and increases your movement speed"
        Unit* caster = GetCaster();
        if (caster && caster->HasAura(SPELL_HUNTER_POSTHASTE_TALENT))
        {
            caster->RemoveMovementImpairingAuras(true);
            caster->CastSpell(caster, SPELL_HUNTER_POSTHASTE_INCREASE_SPEED, true);
        }
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_hun_harpoon::CastHarpoon);
        OnEffectHitTarget += SpellEffectFn(spell_hun_harpoon::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_hun_harpoon::HandleAfterCast);
    }
};

// 200163 - Throwing Axes
// Throws N axes 500ms apart at the initial target, N read from this spell's own DB2 effect
// data. ArgusCore has no Unit::GetScheduler()/TaskScheduler usable directly from a SpellScript
// context (that idiom exists only on AreaTriggerAI, which owns an Update() tick to drive it) -
// uses the Unit::m_Events + AddEventAtOffset lambda idiom instead, the same shape already used
// for staggered casts elsewhere in this codebase (e.g. spell_mage_flurry in spell_mage.cpp).
class spell_hun_throwing_axes : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_THROWING_AXES_DAMAGE });
    }

    void HandleOnCast()
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!caster || !target)
            return;

        ObjectGuid targetGuid = target->GetGUID();
        int32 throwCount = GetEffectInfo(EFFECT_0).CalcValue(caster);

        for (int32 i = 0; i < throwCount; ++i)
        {
            caster->m_Events.AddEventAtOffset([caster, targetGuid]()
            {
                if (Unit* target = ObjectAccessor::GetUnit(*caster, targetGuid))
                    caster->CastSpell(target, SPELL_HUNTER_THROWING_AXES_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
            }, Milliseconds(500 * i));
        }
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_hun_throwing_axes::HandleOnCast);
    }
};

// 185987 - Hunter's Mark
// Gates the talent aura's own DB2 proc data to Auto Shot only - see spell_hun_arcane_shot and
// spell_hun_multi_shot_marking_targets below for where the resulting Marking Targets buff
// actually gets consumed.
class spell_hun_hunters_mark : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_HUNTER_AUTO_SHOT;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_hunters_mark::CheckProc);
    }
};

// 212658 - Hunting Party
class spell_hun_hunting_party : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_HUNTER_EXHILARATION,
            SPELL_HUNTER_EXHILARATION_PET
        });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_HUNTER_EXHILARATION, -Seconds(aurEff->GetAmount()));
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_HUNTER_EXHILARATION_PET, -Seconds(aurEff->GetAmount()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_hun_hunting_party::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 34026 - Kill Command
// NOTE: the reference also implements two Legion companion-pet mechanics ArgusCore has no
// support for, dropped here rather than guessed at: "Aspect of the Beast" (which branches on
// the pet's talent specialization - Ferocity/Cunning/Tenacity - via a hardcoded enum, but
// ArgusCore's Pet::GetSpecialization() returns a raw DB2 ChrSpecialization id instead, and the
// correct ids for those three pet specs weren't available to verify), and the Survival
// Hunter's "Hati" artifact companion wolf (a second, non-Guardian-pet summon entirely -
// Player::GetHati() doesn't exist anywhere in ArgusCore, no engine support for it at all). The
// core "redirect the pet's attack onto the target and have it strike" mechanic below is
// unaffected by either gap.
// 19577 - Intimidation
// Proc-driven: the pet's own melee hit stuns whatever it just struck.
class spell_hun_intimidation : public AuraScript
{
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* caster = eventInfo.GetDamageInfo() ? eventInfo.GetDamageInfo()->GetAttacker() : nullptr;
        Unit* target = eventInfo.GetDamageInfo() ? eventInfo.GetDamageInfo()->GetVictim() : nullptr;
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_HUNTER_INTIMIDATION_STUN, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_hun_intimidation::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

class spell_hun_kill_command : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_KILL_COMMAND, SPELL_HUNTER_KILL_COMMAND_TRIGGER, SPELL_HUNTER_KILL_COMMAND_CHARGE });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        Guardian* pet = caster ? caster->GetGuardianPet() : nullptr;
        Unit* target = GetExplTargetUnit();

        if (!pet || pet->isDead())
            return SPELL_FAILED_NO_PET;

        if (!target)
            return SPELL_FAILED_NO_VALID_TARGETS;

        if (!pet->IsWithinDist(target, 40.0f, true))
            return SPELL_FAILED_OUT_OF_RANGE;

        if (!target->IsWithinLOSInMap(pet))
            return SPELL_FAILED_LINE_OF_SIGHT;

        if (pet->HasAuraType(SPELL_AURA_MOD_STUN) || pet->HasAuraType(SPELL_AURA_MOD_CONFUSE) ||
            pet->HasAuraType(SPELL_AURA_MOD_SILENCE) || pet->HasAuraType(SPELL_AURA_MOD_FEAR) ||
            pet->HasAuraType(SPELL_AURA_MOD_FEAR_2))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Guardian* pet = caster ? caster->GetGuardianPet() : nullptr;
        Unit* target = GetExplTargetUnit();
        if (!pet || !target)
            return;

        RunOnUnitWhenSafe(pet, [targetGuid = target->GetGUID()](Unit* petUnit)
        {
            Unit* petTarget = ObjectAccessor::GetUnit(*petUnit, targetGuid);
            if (!petTarget)
                return;

            petUnit->CastSpell(petTarget, SPELL_HUNTER_KILL_COMMAND_TRIGGER, true);

            if (petUnit->GetVictim())
                petUnit->AttackStop();

            if (Creature* petCreature = petUnit->ToCreature())
                if (CreatureAI* ai = petCreature->AI())
                    ai->AttackStart(petTarget);

            petUnit->CastSpell(petTarget, SPELL_HUNTER_KILL_COMMAND_CHARGE, true);
        });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hun_kill_command::CheckCast);
        OnEffectHit += SpellEffectFn(spell_hun_kill_command::HandleDummy, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 83381 - Kill Command (damage)
// From the description variables of 34026 (7.3.5):
// $damage=${1.5*($83381m1+($RAP*3.6))*$<bmMastery>*$<lowNerf>*(1+$@versadmg)}, $lowNerf=${0.5+$min($pl,20)*0.025}
// Versatility and every other done / taken modifier (Bestial Wrath, target debuffs) come from the bonus calls. $<bmMastery>
// is Mastery: Master of Beasts (76657), SPELL_AURA_MOD_SUMMON_DAMAGE, which Unit::SpellDamagePctDone applies to the pet.
class spell_hun_kill_command_proc : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        Player* owner = caster->GetOwner() ? caster->GetOwner()->ToPlayer() : nullptr;
        if (!owner)
            return;

        float damage = 1.5f * (GetEffectInfo().CalcValue(caster) + owner->GetTotalAttackPowerValue(RANGED_ATTACK) * 3.6f);
        damage *= 0.5f + std::min<int32>(owner->GetLevel(), 20) * 0.025f;

        int32 result = caster->SpellDamageBonusDone(target, GetSpellInfo(), int32(damage), SPELL_DIRECT_DAMAGE, GetEffectInfo());
        SetHitDamage(target->SpellDamageBonusTaken(caster, GetSpellInfo(), result, SPELL_DIRECT_DAMAGE));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_kill_command_proc::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 199532 - Killer Cobra
// Proc-driven: while Bestial Wrath is active, Cobra Shot resets Kill Command's cooldown.
class spell_hun_killer_cobra : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_HUNTER_COBRA_SHOT;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_HUNTER_BESTIAL_WRATH))
            return;

        if (caster->GetSpellHistory()->HasCooldown(SPELL_HUNTER_KILL_COMMAND))
            caster->GetSpellHistory()->ResetCooldown(SPELL_HUNTER_KILL_COMMAND, true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_killer_cobra::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_hun_killer_cobra::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 53478 - Last Stand Pet
// Removed spell_hun_last_stand_pet: real EFFECT_0 (confirmed via SpellEffect.db2) is
// SPELL_EFFECT_APPLY_AURA/SPELL_AURA_MOD_INCREASE_HEALTH_2 with EffectBasePoints 30 (matching the
// intended "30% of max health" behavior directly), not a DUMMY that casts a separate triggered
// spell (53479, confirmed absent from this build). The engine already handles
// MOD_INCREASE_HEALTH_2 natively (AuraEffect::HandleAuraModIncreaseHealth), so no script is needed.

// 194595 - Lock and Load
// Gates the talent aura's own DB2 proc data to Auto Shot only.
class spell_hun_lock_and_load : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_HUNTER_AUTO_SHOT;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_lock_and_load::CheckProc);
    }
};

// 185901 - Marked Shot
// The dummy effect selects every enemy within 40 yards (the radius sits on the effect's second target, which is why a
// manual search with the first target's radius found nobody); only the ones carrying this hunter's Hunter's Mark are shot.
class spell_hun_marked_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_HUNTER_MARKED_SHOT_DAMAGE,
            SPELL_HUNTER_HUNTERS_MARK_AURA,
            SPELL_HUNTER_HUNTERS_MARK_AURA_2,
            SPELL_HUNTER_VULNERABLE
        });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(Trinity::UnitAuraCheck(false, SPELL_HUNTER_HUNTERS_MARK_AURA, GetCaster()->GetGUID()));
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), SPELL_HUNTER_MARKED_SHOT_DAMAGE, true);
        caster->CastSpell(GetHitUnit(), SPELL_HUNTER_VULNERABLE, true);
        caster->RemoveAurasDueToSpell(SPELL_HUNTER_HUNTERS_MARK_AURA_2);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hun_marked_shot::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_hun_marked_shot::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 223138 - Marking Targets
// The reference's own DoCheckProc always returns false here, deliberately blocking this aura's
// generic proc path entirely - Arcane Shot/Multi-Shot instead check for its presence directly
// via HasAura() rather than through a proc. Ported as-is; the reference source's own comment
// confirms this is intentional, not dead code left behind by mistake.
class spell_hun_marking_targets : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_marking_targets::CheckProc);
    }
};

// 53271 - Masters Call
class spell_hun_masters_call : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_HUNTER_MASTERS_CALL_TRIGGERED, uint32(spellInfo->GetEffect(EFFECT_0).CalcValue()) });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    SpellCastResult DoCheckCast()
    {
        Guardian* pet = GetCaster()->ToPlayer()->GetGuardianPet();
        ASSERT(pet); // checked in Spell::CheckCast

        if (!pet->IsPet() || !pet->IsAlive())
            return SPELL_FAILED_NO_PET;

        // Do a mini Spell::CheckCasterAuras on the pet, no other way of doing this
        SpellCastResult result = SPELL_CAST_OK;
        uint32 const unitflag = pet->GetUInt32Value(UNIT_FIELD_FLAGS);
        if (!pet->GetCharmerGUID().IsEmpty())
            result = SPELL_FAILED_CHARMED;
        else if (unitflag & UNIT_FLAG_STUNNED)
            result = SPELL_FAILED_STUNNED;
        else if (unitflag & UNIT_FLAG_FLEEING)
            result = SPELL_FAILED_FLEEING;
        else if (unitflag & UNIT_FLAG_CONFUSED)
            result = SPELL_FAILED_CONFUSED;

        if (result != SPELL_CAST_OK)
            return result;

        Unit* target = GetExplTargetUnit();
        if (!target)
            return SPELL_FAILED_BAD_TARGETS;

        if (!pet->IsWithinLOSInMap(target))
            return SPELL_FAILED_LINE_OF_SIGHT;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->ToPlayer()->GetPet()->CastSpell(GetHitUnit(), GetEffectValue(), true);
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(nullptr, SPELL_HUNTER_MASTERS_CALL_TRIGGERED, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hun_masters_call::DoCheckCast);

        OnEffectHitTarget += SpellEffectFn(spell_hun_masters_call::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_hun_masters_call::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 34477 - Misdirection
// In 7.3.5 both effects target the chosen party or raid member: SPELL_EFFECT_REDIRECT_THREAT registers the redirect on the
// hunter, and the aura (EFFECT_1, a scale increase) sits on that member for the 8 seconds the redirect lasts. There is no
// "next attack within 30 sec" stage any more, so nothing procs; the redirect just has to end with the aura. The former
// handlers treated the aura target as the hunter, so the redirect was never unregistered from the hunter.
class spell_hun_misdirection : public AuraScript
{
    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        RunOnUnitWhenSafe(caster, [targetGuid = GetTarget()->GetGUID()](Unit* hunter)
        {
            hunter->GetThreatManager().UnregisterRedirectThreat(SPELL_HUNTER_MISDIRECTION, targetGuid);
        });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_misdirection::OnRemove, EFFECT_1, SPELL_AURA_MOD_SCALE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 35079 - Misdirection (Proc)
class spell_hun_misdirection_proc : public AuraScript
{
    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->GetThreatManager().UnregisterRedirectThreat(SPELL_HUNTER_MISDIRECTION);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_misdirection_proc::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 2643 - Multi-Shot
// 190928 - Mongoose Bite
// Survival's finisher: reapplies Mongoose Fury, preserving its remaining duration if it was
// already active (so re-applying mid-window doesn't reset the stacking-speed-window timer).
class spell_hun_mongoose_bite : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_MONGOOSE_FURY });
    }

    void ApplyBuff()
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 duration = 0;
        if (Aura* existing = caster->GetAura(SPELL_HUNTER_MONGOOSE_FURY))
            duration = existing->GetDuration();

        caster->CastSpell(caster, SPELL_HUNTER_MONGOOSE_FURY, true);

        if (duration)
            if (Aura* aur = caster->GetAura(SPELL_HUNTER_MONGOOSE_FURY))
                aur->SetDuration(duration);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_hun_mongoose_bite::ApplyBuff);
    }
};

// 201075 - Mortal Wounds
// Survival passive: Lacerate landing has a chance to restore a Mongoose Bite charge.
// NOTE: the reference's CheckProc gates on `eventInfo.GetHitMask() & PROC_HIT_NONE` -
// PROC_HIT_NONE is 0x0000000 (a "no flags" sentinel), so ANDing any hit mask against it is
// always 0/false, meaning this proc could never fire at all in the reference as written. Fixed
// to a bare triggering-spell-id check instead, matching the exact pattern its sibling class
// (spell_hun_hunters_mark above) already uses correctly.
// Also drops the reference's explicit charge-UI-update push after restoring the charge -
// ArgusCore's SpellHistory only exposes that as a private send helper, not a public method, so
// this relies on the charge state's normal sync path instead - a client-UI-latency
// simplification, not a functional gap (the charge is still restored either way).
class spell_hun_mortal_wounds : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_HUNTER_LACERATE;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* caster = GetCaster();
        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player)
            return;

        if (SpellInfo const* mongooseBite = sSpellMgr->GetSpellInfo(SPELL_HUNTER_MONGOOSE_BITE, DIFFICULTY_NONE))
            player->GetSpellHistory()->RestoreCharge(mongooseBite->ChargeCategoryId);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_mortal_wounds::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_hun_mortal_wounds::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

class spell_hun_multi_shot : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_MULTI_SHOT_FOCUS });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleOnHit()
    {
        // We need to check hunter's spec because it doesn't generate focus on other specs than MM
        if (GetCaster()->ToPlayer()->GetPrimarySpecialization() == ChrSpecialization::HunterMarksmanship)
            GetCaster()->CastSpell(GetCaster(), SPELL_HUNTER_MULTI_SHOT_FOCUS, true);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_multi_shot::HandleOnHit);
    }
};

// 2643 - Multi-Shot (Marking Targets tie-in)
// A second, independent script bound to the same spell id as the existing spell_hun_multi_shot
// above (which handles unrelated Marksmanship focus generation) - this only adds the separate
// Hunter's Mark/Marking Targets interaction, without touching that already-working class.
class spell_hun_multi_shot_marking_targets : public SpellScript
{
    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_HUNTER_MARKING_TARGETS))
            return;

        caster->CastSpell(caster, SPELL_HUNTER_HUNTERS_MARK_AURA_2, true);
        caster->RemoveAurasDueToSpell(SPELL_HUNTER_MARKING_TARGETS);

        if (Unit* target = GetHitUnit())
            caster->CastSpell(target, SPELL_HUNTER_HUNTERS_MARK_AURA, true);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_multi_shot_marking_targets::HandleOnHit);
    }
};

// 16827 - Claw
// 17253 - Bite
// 49966 - Smack
// The effect is a bare 1 point of damage; the real amount is in the spells' description variables (7.3.5):
// $damage=${$<ce>*$<spiked>*$<blink>*($RAP*0.333)*(1+$@versadmg)}, $ce = 1.5, $spiked = Spiked Collar (53184).
// Blink Strikes' share is the hunter's own damage modifier on these spells and versatility is part of the done bonus, both
// applied by the bonus call. "Deals $62762s2% more damage and costs $62762s1% more Focus when your pet has 50 or more Focus."
// Not done: Blink Strikes' teleport.
class spell_hun_pet_basic_attack : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_HUNTER_BASIC_ATTACK_COST_MODIFIER, EFFECT_1 }, { SPELL_HUNTER_SPIKED_COLLAR, EFFECT_0 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* owner = caster->GetOwner();
        Unit* target = GetHitUnit();
        if (!owner)
            return;

        float damage = 1.5f * owner->GetTotalAttackPowerValue(RANGED_ATTACK) * 0.333f;

        if (caster->HasAura(SPELL_HUNTER_SPIKED_COLLAR))
            AddPct(damage, sSpellMgr->AssertSpellInfo(SPELL_HUNTER_SPIKED_COLLAR, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue());

        // the cost of this cast is already paid
        int32 cost = GetSpell()->GetPowerTypeCostAmount(POWER_FOCUS).value_or(0);
        if (cost > 0 && caster->GetPower(POWER_FOCUS) + cost >= 50)
        {
            SpellInfo const* costModifier = sSpellMgr->AssertSpellInfo(SPELL_HUNTER_BASIC_ATTACK_COST_MODIFIER, DIFFICULTY_NONE);
            int32 extraCost = CalculatePct(cost, costModifier->GetEffect(EFFECT_0).CalcValue());
            if (caster->GetPower(POWER_FOCUS) >= extraCost)
            {
                AddPct(damage, costModifier->GetEffect(EFFECT_1).CalcValue());
                caster->ModifyPower(POWER_FOCUS, -extraCost);
            }
        }

        int32 result = caster->SpellDamageBonusDone(target, GetSpellInfo(), int32(damage), SPELL_DIRECT_DAMAGE, GetEffectInfo());
        SetHitDamage(target->SpellDamageBonusTaken(caster, GetSpellInfo(), result, SPELL_DIRECT_DAMAGE));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_pet_basic_attack::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 55709 - Pet Heart of the Phoenix
// 206685 - Cobra Spit (pet)
class spell_hun_pet_cobra_spit : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* owner = caster ? caster->GetOwner() : nullptr;
        Unit* target = GetExplTargetUnit();
        if (!caster || !owner || !target)
            return;

        int32 dmg = int32(1 + owner->GetInt32Value(UNIT_FIELD_RANGED_ATTACK_POWER) * 0.2f);

        dmg = caster->SpellDamageBonusDone(target, GetSpellInfo(), dmg, SPELL_DIRECT_DAMAGE, GetEffectInfo());
        dmg = target->SpellDamageBonusTaken(caster, GetSpellInfo(), dmg, SPELL_DIRECT_DAMAGE);

        SetHitDamage(dmg);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_pet_cobra_spit::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

class spell_hun_pet_heart_of_the_phoenix : public SpellScript
{
    bool Load() override
    {
        if (!GetCaster()->IsPet())
            return false;
        return true;
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_TRIGGERED, SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_DEBUFF });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (Unit* owner = caster->GetOwner())
        {
            if (!caster->HasAura(SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_DEBUFF))
            {
                CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                args.AddSpellBP0(100);
                owner->CastSpell(caster, SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_TRIGGERED, args);
                caster->CastSpell(caster, SPELL_HUNTER_PET_HEART_OF_THE_PHOENIX_DEBUFF, true);
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_pet_heart_of_the_phoenix::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 781 - Disengage
// 63900 - Thunderstomp (pet)
class spell_hun_pet_thunderstomp : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* owner = caster ? caster->GetOwner() : nullptr;
        Unit* target = GetHitUnit();
        if (!caster || !owner || !target)
            return;

        int32 dmg = int32(1.5f * (owner->GetInt32Value(UNIT_FIELD_RANGED_ATTACK_POWER) * 0.250f));

        dmg = caster->SpellDamageBonusDone(target, GetSpellInfo(), dmg, SPELL_DIRECT_DAMAGE, GetEffectInfo());
        dmg = target->SpellDamageBonusTaken(caster, GetSpellInfo(), dmg, SPELL_DIRECT_DAMAGE);

        SetHitDamage(dmg);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_pet_thunderstomp::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

class spell_hun_posthaste : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_POSTHASTE_TALENT, SPELL_HUNTER_POSTHASTE_INCREASE_SPEED });
    }

    void HandleAfterCast()
    {
        if (GetCaster()->HasAura(SPELL_HUNTER_POSTHASTE_TALENT))
        {
            GetCaster()->RemoveMovementImpairingAuras(true);
            GetCaster()->CastSpell(GetCaster(), SPELL_HUNTER_POSTHASTE_INCREASE_SPEED, GetSpell());
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_hun_posthaste::HandleAfterCast);
    }
};

// 200108 - Ranger's Net
// When the root wears off, grants the target a burst of movement speed.
// (Stale "257044 - Rapid Fire" header line removed - that id isn't referenced anywhere in this
// class; Rapid Fire isn't handled in this file at all.)
class spell_hun_rangers_net : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_RANGERS_NET_INCREASE_SPEED });
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(GetTarget(), SPELL_HUNTER_RANGERS_NET_INCREASE_SPEED, true);
    }

    void Register() override
    {
        // real Ranger's Net (200108) EFFECT_0 is SPELL_AURA_MOD_ROOT_2, not MOD_ROOT
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_rangers_net::HandleEffectRemove, EFFECT_0, SPELL_AURA_MOD_ROOT_2, AURA_EFFECT_HANDLE_REAL);
    }
};

// 186270 - Raptor Strike
// Survival's melee single-target builder: if the Hunter knows Serpent Sting, also applies its
// DoT to the target.
class spell_hun_raptor_strike : public SpellScript
{
    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        Player* player = caster ? caster->ToPlayer() : nullptr;
        Unit* target = GetHitUnit();
        if (!player || !target)
            return;

        if (player->HasSpell(SPELL_HUNTER_SERPENT_STING))
            player->CastSpell(target, SPELL_HUNTER_SERPENT_STING_DAMAGE, true);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_hun_raptor_strike::HandleOnHit);
    }
};

// 53480 - Roar of Sacrifice
class spell_hun_roar_of_sacrifice : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROAR_OF_SACRIFICE_TRIGGERED });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !(damageInfo->GetSchoolMask() & aurEff->GetMiscValue()))
            return false;

        if (!GetCaster())
            return false;

        return true;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()));
        eventInfo.GetActor()->CastSpell(GetCaster(), SPELL_ROAR_OF_SACRIFICE_TRIGGERED, args);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_hun_roar_of_sacrifice::CheckProc, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_hun_roar_of_sacrifice::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 37506 - Scatter Shot
class spell_hun_scatter_shot : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* caster = GetCaster()->ToPlayer();
        // break Auto Shot and autohit
        caster->InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
        caster->AttackStop();
        caster->SendAttackSwingCancelAttack();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_scatter_shot::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Scrappy (459533) removed: confirmed The War Within (patch 11.0.0) content via web search -
// didn't exist yet in Legion 7.3.5 (also removed again in patch 12.0.0). Id completely absent
// from this build (no Spell record at all, local dump or live wago.tools query), and the class
// was never bound in the DB either, so nothing to unbind.

// 201078 - Snake Hunter
// Passive: resets Mongoose Bite's charges when this dummy effect fires.
class spell_hun_snake_hunter : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_MONGOOSE_BITE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        if (SpellInfo const* mongooseBite = sSpellMgr->GetSpellInfo(SPELL_HUNTER_MONGOOSE_BITE, DIFFICULTY_NONE))
            player->GetSpellHistory()->ResetCharges(mongooseBite->ChargeCategoryId);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hun_snake_hunter::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 206817 - Sentinel
// Applies Hunter's Mark to every attackable target within the effect radius of the targeted location, once, when cast.
// Not done: the repeat every $s2 sec for the duration, which needs the areatrigger of EFFECT_1 (create properties 9769).
class spell_hun_sentinel : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_SENTINEL, SPELL_HUNTER_HUNTERS_MARK_AURA, SPELL_HUNTER_HUNTERS_MARK_AURA_2 });
    }

    void HandleOnCast()
    {
        Unit* caster = GetCaster();
        WorldLocation const* dest = GetExplTargetDest();
        if (!caster || !dest)
            return;

        // the sentinel watches the targeted location, not the hunter
        float radius = GetEffectInfo(EFFECT_0).CalcRadius(caster);
        float searchRange = caster->GetExactDist(dest) + radius;

        std::list<Unit*> targets;
        Trinity::AnyUnitInObjectRangeCheck check(caster, searchRange);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(caster, targets, check);
        Cell::VisitAllObjects(caster, searcher, searchRange);

        bool marked = false;
        for (Unit* target : targets)
        {
            if (target->GetExactDist(dest) > radius || !caster->IsValidAttackTarget(target))
                continue;

            caster->CastSpell(target, SPELL_HUNTER_HUNTERS_MARK_AURA, true);
            marked = true;
        }

        if (marked)
            caster->CastSpell(caster, SPELL_HUNTER_HUNTERS_MARK_AURA_2, true);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_hun_sentinel::HandleOnCast);
    }
};

// 191241 - Sticky Bomb
// When the root wears off, detonates a proc on whoever it was rooting.
class spell_hun_sticky_bomb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_STICKY_BOMB_PROC });
    }

    void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(GetTarget(), SPELL_HUNTER_STICKY_BOMB_PROC, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_hun_sticky_bomb::HandleEffectRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1515 - Tame Beast
class spell_hun_tame_beast : public SpellScript
{
    static constexpr uint32 CallPetSpellIds[MAX_ACTIVE_PETS] =
    {
        883,
        83242,
        83243,
        83244,
        83245,
    };

    SpellCastResult CheckCast()
    {
        Player* caster = GetCaster()->ToPlayer();
        if (!caster)
            return SPELL_FAILED_DONT_REPORT;

        if (!GetExplTargetUnit())
            return SPELL_FAILED_BAD_IMPLICIT_TARGETS;

        if (Creature* target = GetExplTargetUnit()->ToCreature())
        {
            if (target->GetLevelForTarget(caster) > caster->GetLevel())
                return SPELL_FAILED_HIGHLEVEL;

            // use SMSG_PET_TAME_FAILURE?
            if (!target->GetCreatureTemplate()->IsTameable(caster->CanTameExoticPets(), target->GetCreatureDifficulty()))
                return SPELL_FAILED_BAD_TARGETS;

            if (PetStable const* petStable = caster->GetPetStable())
            {
                if (petStable->CurrentPetIndex)
                    return SPELL_FAILED_ALREADY_HAVE_SUMMON;

                auto freeSlotItr = std::find_if(petStable->ActivePets.begin(), petStable->ActivePets.end(), [](Optional<PetStable::PetInfo> const& petInfo)
                {
                    return !petInfo.has_value();
                });

                if (freeSlotItr == petStable->ActivePets.end())
                {
                    caster->SendTameFailure(PetTameResult::TooMany);
                    return SPELL_FAILED_DONT_REPORT;
                }

                // Check for known Call Pet X spells
                std::size_t freeSlotIndex = std::distance(petStable->ActivePets.begin(), freeSlotItr);
                if (!caster->HasSpell(CallPetSpellIds[freeSlotIndex]))
                {
                    caster->SendTameFailure(PetTameResult::TooMany);
                    return SPELL_FAILED_DONT_REPORT;
                }
            }

            if (!caster->GetCharmedGUID().IsEmpty())
                return SPELL_FAILED_ALREADY_HAVE_CHARM;

            if (!target->GetOwnerGUID().IsEmpty())
            {
                caster->SendTameFailure(PetTameResult::CreatureAlreadyOwned);
                return SPELL_FAILED_DONT_REPORT;
            }
        }
        else
            return SPELL_FAILED_BAD_IMPLICIT_TARGETS;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_hun_tame_beast::CheckCast);
    }
};

// 187700 - Tar Trap
// 4436 - AreatriggerId
struct areatrigger_hun_tar_trap : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_HUNTER_TAR_TRAP_SLOW, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_HUNTER_TAR_TRAP_SLOW, at->GetCasterGuid());
    }
};

// 187699 - Tar Trap
// 4435 - AreatriggerId
struct areatrigger_hun_tar_trap_activate : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnInitialize() override
    {
        if (Unit* caster = at->GetCaster())
            for (AreaTrigger* other : caster->GetAreaTriggers(SPELL_HUNTER_TAR_TRAP))
                other->SetDuration(0);
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit))
            {
                caster->CastSpell(at->GetPosition(), SPELL_HUNTER_TAR_TRAP_AREATRIGGER, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                at->Remove();
            }
        }
    }
};

// 67151 - Item - Hunter T9 4P Bonus (Steady Shot)
class spell_hun_t9_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_T9_4P_GREATNESS });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (eventInfo.GetActor()->GetTypeId() == TYPEID_PLAYER && eventInfo.GetActor()->ToPlayer()->GetPet())
            return true;
        return false;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = eventInfo.GetActor();

        caster->CastSpell(caster->ToPlayer()->GetPet(), SPELL_HUNTER_T9_4P_GREATNESS, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_t9_4p_bonus::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_hun_t9_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 194386 - Volley
// "While active, your auto attacks spend $s1 Focus to also launch a volley of shots": the triggered spell is effect data,
// the Focus it costs is not.
class spell_hun_volley : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_HUNTER_AUTO_SHOT && GetTarget()->GetPower(POWER_FOCUS) >= aurEff->GetAmount();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->ModifyPower(POWER_FOCUS, -aurEff->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_hun_volley::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
        OnEffectProc += AuraEffectProcFn(spell_hun_volley::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 185789 - Wild Call
// Proc-driven: a critical Auto Shot has a chance to reset Dire Beast's and Dire Frenzy's
// cooldowns if either is currently on cooldown.
class spell_hun_wild_call : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_HUNTER_AUTO_SHOT && (eventInfo.GetHitMask() & PROC_HIT_CRITICAL);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        // both recover through a charge category, not a cooldown
        RestoreSpellCharge(player, player->HasSpell(SPELL_HUNTER_DIRE_FRENZY) ? SPELL_HUNTER_DIRE_FRENZY : SPELL_HUNTER_DIRE_BEAST_GENERIC);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_wild_call::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_hun_wild_call::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// Called by 136 - Mend Pet
// 201082 - Way of the Mok'Nathal
// Gates the talent aura's own DB2 proc data to Raptor Strike only.
// 199527 - True Aim
// Gates the talent aura's own DB2 proc data to Aimed Shot or Arcane Shot only.
class spell_hun_true_aim : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && (eventInfo.GetSpellInfo()->Id == SPELL_HUNTER_AIMED_SHOT || eventInfo.GetSpellInfo()->Id == SPELL_HUNTER_ARCANE_SHOT);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_true_aim::CheckProc);
    }
};

class spell_hun_way_of_the_moknathal : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HUNTER_RAPTOR_STRIKE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_HUNTER_RAPTOR_STRIKE;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_hun_way_of_the_moknathal::CheckProc);
    }
};

void AddSC_hunter_spell_scripts()
{
    RegisterSpellScript(spell_hun_a_murder_of_crows);
    RegisterSpellScript(spell_hun_ancient_hysteria);
    RegisterSpellScript(spell_hun_arcane_shot);
    RegisterSpellScript(spell_hun_aspect_cheetah);
    RegisterSpellScript(spell_hun_aspect_of_the_turtle);
    RegisterSpellScript(spell_hun_barrage);
    RegisterSpellScript(spell_hun_beast_cleave);
    RegisterSpellScript(spell_hun_beast_cleave_proc);
    RegisterSpellScript(spell_hun_bombardment);
    RegisterSpellScript(spell_hun_bullseye);
    RegisterSpellScript(spell_hun_bursting_shot);
    RegisterSpellScript(spell_hun_call_pet);
    RegisterSpellScript(spell_hun_camouflage);
    RegisterSpellScript(spell_hun_carve);
    RegisterSpellScript(spell_hun_chimaera_shot);
    RegisterSpellScript(spell_hun_dire_beast);
    RegisterSpellScript(spell_hun_dire_frenzy);
    RegisterSpellScript(spell_hun_exhilaration);
    RegisterAreaTriggerAI(areatrigger_hun_binding_shot);
    RegisterAreaTriggerAI(areatrigger_hun_caltrops);
    RegisterAreaTriggerAI(areatrigger_hun_explosive_trap);
    RegisterAreaTriggerAI(areatrigger_hun_freezing_trap);
    RegisterAreaTriggerAI(areatrigger_hun_high_explosive_trap);
    RegisterSpellScript(spell_hun_farstrider);
    RegisterSpellScript(spell_hun_feign_death);
    RegisterSpellScript(spell_hun_flanking_strike);
    RegisterSpellScript(spell_hun_flanking_strike_proc);
    RegisterSpellScript(spell_hun_flanking_strike_proc_up);
    RegisterSpellScript(spell_hun_harpoon);
    RegisterSpellScript(spell_hun_throwing_axes);
    RegisterSpellScript(spell_hun_hunters_mark);
    RegisterSpellScript(spell_hun_hunting_party);
    RegisterSpellScript(spell_hun_intimidation);
    RegisterSpellScript(spell_hun_kill_command);
    RegisterSpellScript(spell_hun_kill_command_proc);
    RegisterSpellScript(spell_hun_killer_cobra);
    RegisterSpellScript(spell_hun_lock_and_load);
    RegisterSpellScript(spell_hun_marked_shot);
    RegisterSpellScript(spell_hun_marking_targets);
    RegisterSpellScript(spell_hun_masters_call);
    RegisterSpellScript(spell_hun_misdirection);
    RegisterSpellScript(spell_hun_misdirection_proc);
    RegisterSpellScript(spell_hun_mongoose_bite);
    RegisterSpellScript(spell_hun_mortal_wounds);
    RegisterSpellScript(spell_hun_multi_shot);
    RegisterSpellScript(spell_hun_multi_shot_marking_targets);
    RegisterSpellScript(spell_hun_pet_basic_attack);
    RegisterSpellScript(spell_hun_pet_cobra_spit);
    RegisterSpellScript(spell_hun_pet_heart_of_the_phoenix);
    RegisterSpellScript(spell_hun_pet_thunderstomp);
    RegisterSpellScript(spell_hun_posthaste);
    RegisterSpellScript(spell_hun_rangers_net);
    RegisterSpellScript(spell_hun_raptor_strike);
    RegisterSpellScript(spell_hun_roar_of_sacrifice);
    RegisterSpellScript(spell_hun_scatter_shot);
    RegisterSpellScript(spell_hun_sentinel);
    RegisterSpellScript(spell_hun_snake_hunter);
    RegisterSpellScript(spell_hun_sticky_bomb);
    RegisterSpellScript(spell_hun_tame_beast);
    RegisterAreaTriggerAI(areatrigger_hun_tar_trap);
    RegisterAreaTriggerAI(areatrigger_hun_tar_trap_activate);
    RegisterSpellScript(spell_hun_t9_4p_bonus);
    RegisterSpellScript(spell_hun_true_aim);
    RegisterSpellScript(spell_hun_volley);
    RegisterSpellScript(spell_hun_wild_call);
    RegisterSpellScript(spell_hun_way_of_the_moknathal);
    new playerScript_hun_black_arrow();
}
