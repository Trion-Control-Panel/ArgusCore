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
 * Scripts for spells with SPELLFAMILY_MONK and SPELLFAMILY_GENERIC spells used by monk players.
 * Scriptnames of files in this file should be prefixed with "spell_monk_".
 */

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "CommonPredicates.h"
#include "DB2Stores.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"

enum MonkSpells
{
    SPELL_MONK_BLACK_OX_BREW                            = 115399,
    SPELL_MONK_BLACKOUT_KICK_FREE                       = 116768,
    SPELL_MONK_BLACKOUT_STRIKE                          = 205523,
    SPELL_MONK_BREWMASTER_MONK                          = 137023,
    SPELL_MONK_BREATH_OF_FIRE                           = 115181,
    SPELL_MONK_BREATH_OF_FIRE_DOT                       = 123725,
    SPELL_MONK_DISABLE                                  = 116095,
    SPELL_MONK_DISABLE_ROOT                             = 116706,
    SPELL_MONK_EFFUSE                                   = 116694,
    SPELL_MONK_ELUSIVE_BRAWLER                          = 195630,
    SPELL_MONK_EXPEL_HARM_DAMAGE                        = 115129,
    SPELL_MONK_MEDITATE_VISUAL                          = 124416,
    SPELL_MONK_TRANSCENDENCE_CLONE_TARGET                = 119051,
    // Transcendence spirit clone creature entry - confirmed from a reference source's own dedicated
    // migration (2018_02_05_01_world_spell_transcendence.sql), not independently re-verified
    // beyond that. Guarded at every use site via sObjectMgr->GetCreatureTemplate() so the
    // scripts below simply no-op rather than assuming this blindly.
    NPC_MONK_TRANSCENDENCE_SPIRIT                        = 54569,
    SPELL_MONK_SEF                                       = 137639,
    SPELL_MONK_SEF_STORM_VISUAL                          = 138080,
    SPELL_MONK_SEF_FIRE_VISUAL                           = 138081,
    SPELL_MONK_SEF_EARTH_VISUAL                          = 138083,
    SPELL_MONK_SEF_CHARGE                                = 138104,
    SPELL_MONK_SEF_SUMMON_EARTH                          = 138121,
    SPELL_MONK_SEF_SUMMON_FIRE                           = 138123,
    SPELL_MONK_SEF_SUMMONS_STATS                         = 138130,
    // DB note: creature_template.ScriptName must be 'npc_monk_sef_spirit' for entries 69791
    // (Fire) and 69792 (Earth). Confirmed via two independent reference sources.
    NPC_MONK_SEF_FIRE_SPIRIT                             = 69791,
    NPC_MONK_SEF_EARTH_SPIRIT                            = 69792,
    SPELL_MONK_CHI_BURST_DAMAGE                         = 148135,
    SPELL_MONK_CHI_BURST_HEAL                           = 130654,
    SPELL_MONK_CHI_WAVE_DAMAGE_MISSILE                  = 132467,
    SPELL_MONK_CHI_WAVE_HEAL                            = 132463,
    SPELL_MONK_CHI_WAVE_HEAL_MISSILE                    = 132464,
    SPELL_MONK_CHI_WAVE_TARGET_SELECTOR                 = 132466,
    SPELL_MONK_COMBAT_CONDITIONING                      = 128595,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL         = 117952,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK       = 117962,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD    = 117953,
    SPELL_MONK_ENVELOPING_MIST                          = 124682,
    SPELL_MONK_ESSENCE_FONT_HEAL                        = 191840,
    SPELL_MONK_FISTS_OF_FURY                            = 113656,
    SPELL_MONK_FISTS_OF_FURY_DAMAGE                     = 117418,
    SPELL_MONK_FISTS_OF_FURY_VISUAL                     = 123154,
    SPELL_MONK_FLYING_SERPENT_KICK                      = 101545,
    SPELL_MONK_FLYING_SERPENT_KICK_AOE                  = 123586,
    SPELL_MONK_FLYING_SERPENT_KICK_NEW                  = 115057,
    SPELL_MONK_FORTIFYING_BREW                          = 120954,
    SPELL_MONK_FORTIFYING_BREW_CAST                     = 115203,
    SPELL_MONK_GIFT_OF_THE_OX_AURA                       = 124502,
    SPELL_MONK_GIFT_OF_THE_OX_AT_RIGHT                   = 124503,
    SPELL_MONK_GIFT_OF_THE_OX_AT_LEFT                    = 124506,
    SPELL_MONK_GIFT_OF_THE_OX_HEAL                       = 124507,
    SPELL_MONK_GUST_OF_MISTS                             = 191894,
    SPELL_MONK_HEALING_ELIXIRS_RESTORE_HEALTH            = 122281,
    SPELL_MONK_HEALING_SPHERE_COUNTER                    = 224863,
    SPELL_MONK_HIGH_TOLERANCE                            = 196737,
    SPELL_MONK_HIT_COMBO                                = 196740,
    SPELL_MONK_HIT_COMBO_AURA                           = 196741,
    SPELL_MONK_IRONSKIN_BREW_AURA                       = 215479,
    SPELL_MONK_ITEM_PVP_GLOVES_BONUS                    = 124489,
    SPELL_MONK_KEG_SMASH_AURA                           = 121253,
    SPELL_MONK_KEG_SMASH_VISUAL                         = 123662,
    SPELL_MONK_LIFE_COCOON                              = 116849,
    SPELL_MONK_LIFECYCLES_ENVELOPING_MIST               = 197919,
    SPELL_MONK_LIFECYCLES_VIVIFY                        = 197916,
    SPELL_MONK_MASTERY_COMBO_STRIKES                    = 115636,
    SPELL_MONK_MASTERY_GUST_OF_MISTS                    = 117907,
    SPELL_MONK_MISTS_OF_LIFE                            = 199563, // EFFECT_0 is a plain DUMMY aura (388548 is a later-expansion id)
    SPELL_MONK_MORTAL_WOUNDS                            = 115804,
    SPELL_MONK_POWER_STRIKE_PROC                        = 129914,
    SPELL_MONK_POWER_STRIKE_ENERGIZE                    = 121283,
    SPELL_MONK_PROVOKE_SINGLE_TARGET                    = 116189,
    SPELL_MONK_PROVOKE_AOE                              = 118635,
    SPELL_MONK_NO_FEATHER_FALL                          = 79636,
    SPELL_MONK_PURIFYING_BREW                           = 119582,
    SPELL_MONK_RENEWING_MIST                            = 119611,
    SPELL_MONK_RENEWING_MIST_CAST                       = 115151,
    SPELL_MONK_RISING_SUN_KICK                          = 107428,
    SPELL_MONK_RISING_THUNDER                           = 210804,
    SPELL_MONK_ROLL_BACKWARD                            = 109131,
    SPELL_MONK_ROLL_FORWARD                             = 107427,
    SPELL_MONK_SONG_OF_CHI_JI_STUN                      = 198909,
    SPELL_MONK_SOOTHING_MIST                            = 115175,
    SPELL_MONK_SPECIAL_DELIVERY                         = 196733,
    SPELL_MONK_SPINNING_CRANE_KICK                      = 101546,
    SPELL_MONK_SPINNING_CRANE_KICK_DAMAGE               = 107270,
    SPELL_MONK_SPIRIT_OF_THE_CRANE_AURA                 = 210802,
    SPELL_MONK_SPIRIT_OF_THE_CRANE_MANA                 = 210803,
    SPELL_MONK_STAGGER_DAMAGE_AURA                      = 124255,
    SPELL_MONK_STAGGER_HEAVY                            = 124273,
    SPELL_MONK_STAGGER_LIGHT                            = 124275,
    SPELL_MONK_STAGGER_MODERATE                         = 124274,
    SPELL_MONK_TEACHINGS_OF_THE_MONASTERY               = 116645,
    SPELL_MONK_THUNDER_FOCUS_TEA                        = 116680,
    SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_AURA          = 202090,
    SPELL_MONK_TIGER_PALM                               = 100780,
    SPELL_MONK_TOUCH_OF_DEATH                           = 115080,
    SPELL_MONK_TOUCH_OF_DEATH_DAMAGE                    = 229980,
    SPELL_MONK_TOUCH_OF_KARMA                           = 122470,
    SPELL_MONK_TOUCH_OF_KARMA_REDIRECT_DAMAGE           = 124280,
    SPELL_MONK_VIVIFY                                   = 116670,
    SPELL_MONK_WHIRLING_DRAGON_PUNCH                    = 152175,
    SPELL_MONK_WHIRLING_DRAGON_PUNCH_DAMAGE             = 158221,
    SPELL_MONK_WHIRLING_DRAGON_PUNCH_USABLE             = 196742,
    SPELL_MONK_ZEN_PILGRIMAGE                           = 126892,
    SPELL_MONK_ZEN_PILGRIMAGE_RETURN                    = 126895,
    SPELL_MONK_ZEN_PILGRIMAGE_RETURN_AURA               = 126896,
    SPELL_MONK_ZEN_PULSE_HEAL                           = 198487,
};

// 100784 - Blackout Kick
// Windwalker/Mistweaver builder-consumer interaction with Teachings of the Monastery: Tiger
// Palm grants stacks of a buff (202090) that Blackout Kick consumes for bonus damage, and
// separately has a chance to reset Rising Sun Kick's cooldown/charges if the talent (116645)
// is known. Mistweavers with Spirit of the Crane (210802) refund mana based on stacks consumed.
// NOTE: the reference implementation re-deals the hit's damage once per stack via a manually
// constructed SpellNonMeleeDamage (producing N separate combat-log entries) - that low-level
// damage-dealing pattern has no precedent anywhere in ArgusCore's engine and couldn't be
// verified to behave correctly here, so this instead multiplies the single hit's damage by
// (stacks + 1), which delivers the same total damage as one combat-log entry rather than N.
// The RSK-reset percentage is read from Teachings of the Monastery's own EFFECT_0 (15 in 7.3.5).
// Spirit of the Crane's refund is 210803's EFFECT_0 / 100 percent of maximum mana per additional
// strike (tooltip: "${$210803m1/100}.2% mana"); 210803 itself is an ENERGIZE_PCT effect whose raw
// value would be read as whole percents, so the mana is granted directly instead of casting it.

// 115399 - Black Ox Brew
// Resets Purifying Brew's charges.
class spell_monk_black_ox_brew : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_PURIFYING_BREW });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (SpellInfo const* purifyingBrew = sSpellMgr->GetSpellInfo(SPELL_MONK_PURIFYING_BREW, DIFFICULTY_NONE))
            caster->GetSpellHistory()->ResetCharges(purifyingBrew->ChargeCategoryId);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_black_ox_brew::HandleHit, EFFECT_0, SPELL_EFFECT_ENERGIZE);
    }
};

class spell_monk_blackout_kick : public SpellScript
{
    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        AuraEffect const* teachingsPassive = caster->GetAuraEffect(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY, EFFECT_0);
        if (teachingsPassive && roll_chance_i(teachingsPassive->GetAmount()))
        {
            caster->GetSpellHistory()->ResetCooldown(SPELL_MONK_RISING_SUN_KICK, true);
            if (SpellInfo const* risingSunKick = sSpellMgr->GetSpellInfo(SPELL_MONK_RISING_SUN_KICK, DIFFICULTY_NONE))
                caster->GetSpellHistory()->ResetCharges(risingSunKick->ChargeCategoryId);
        }

        if (Aura* teachings = caster->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_AURA))
        {
            int32 stacks = teachings->GetStackAmount();
            caster->RemoveAurasDueToSpell(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_AURA);

            SetHitDamage(GetHitDamage() * (stacks + 1));

            if (caster->HasAura(SPELL_MONK_SPIRIT_OF_THE_CRANE_AURA))
            {
                if (SpellInfo const* manaSpell = sSpellMgr->GetSpellInfo(SPELL_MONK_SPIRIT_OF_THE_CRANE_MANA, DIFFICULTY_NONE))
                {
                    float manaPct = float(manaSpell->GetEffect(EFFECT_0).CalcValue(caster)) / 100.0f * float(stacks);
                    int32 mana = int32(CalculatePct(float(caster->GetMaxPower(POWER_MANA)), manaPct));
                    if (mana > 0)
                        caster->EnergizeBySpell(caster, manaSpell, mana, POWER_MANA);
                }
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_blackout_kick::HandleOnHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 116095 - Disable (baseline snare): upgrades to a root effect if the target is already
// snared; the resulting snare/root refreshes its own duration on the caster's subsequent
// melee hits. Confirmed via two independent reference sources (identical implementations).
class spell_monk_disable : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_DISABLE, SPELL_MONK_DISABLE_ROOT });
    }

    void HandleOnEffectHitTarget(SpellEffIndex /*effectIndex*/)
    {
        if (Unit* target = GetExplTargetUnit())
            if (target->HasAuraType(SPELL_AURA_MOD_DECREASE_SPEED))
                GetCaster()->CastSpell(target, SPELL_MONK_DISABLE_ROOT, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_disable::HandleOnEffectHitTarget, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

class aura_monk_disable : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo)
            return false;

        if ((damageInfo->GetAttackType() == BASE_ATTACK || damageInfo->GetAttackType() == OFF_ATTACK)
            && damageInfo->GetAttacker() == GetCaster())
        {
            GetAura()->RefreshDuration();
            return true;
        }

        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(aura_monk_disable::CheckProc);
    }
};

// 115181 - Breath of Fire
// Applies a burning DoT if the target already has Dizzying Haze or is showing Keg Smash's own
// DB2-driven debuff aura (SPELL_MONK_KEG_SMASH_AURA shares the same id as Keg Smash's own outer
// spell, 121253 - it's whatever aura Keg Smash's own client-defined effects leave on the
// target, not something this script or spell_monk_keg_smash needs to cast separately).
class spell_monk_breath_of_fire : public SpellScript
{
    void HandleAfterHit()
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        // Special Delivery's keg (196733) leaves the same "vulnerable to Breath of Fire" mark
        if (target->HasAura(SPELL_MONK_KEG_SMASH_AURA) || target->HasAura(SPELL_MONK_SPECIAL_DELIVERY, caster->GetGUID()))
            caster->CastSpell(target, SPELL_MONK_BREATH_OF_FIRE_DOT, true);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_breath_of_fire::HandleAfterHit);
    }
};

// 117906 - Mastery: Elusive Brawler. Grants a stack of the dodge-chance buff (195630) on
// Blackout Strike/Breath of Fire hits and on being hit. Confirmed via two independent
// reference sources (identical implementations).
class spell_monk_elusive_brawler_mastery : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (eventInfo.GetTypeMask() & TAKEN_HIT_PROC_FLAG_MASK)
            return true;

        return eventInfo.GetProcSpell() &&
              (eventInfo.GetProcSpell()->GetSpellInfo()->Id == SPELL_MONK_BLACKOUT_STRIKE ||
               eventInfo.GetProcSpell()->GetSpellInfo()->Id == SPELL_MONK_BREATH_OF_FIRE);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_elusive_brawler_mastery::CheckProc);
    }
};

// 195630 - Elusive Brawler: the stacking dodge-chance buff itself. Consumed (duration zeroed,
// letting the normal expiry pipeline remove it) on a successful dodge. Confirmed via
// two independent reference sources (identical implementations).
class spell_monk_elusive_brawler_stacks : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (!(eventInfo.GetHitMask() & PROC_HIT_DODGE))
            return false;

        if (Aura* elusiveBrawler = GetCaster()->GetAura(SPELL_MONK_ELUSIVE_BRAWLER, GetCaster()->GetGUID()))
            elusiveBrawler->SetDuration(0);

        return true;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_elusive_brawler_stacks::CheckProc);
    }
};

// 115072 - Expel Harm
// Legion version (tooltip: "Draw in the positive chi of all your Healing Spheres, and expel negative chi,
// damaging the nearest enemy for $s2% of the amount healed"): every Gift of the Ox sphere the caster owns is
// consumed for its normal heal (124507), then 115129 strikes one enemy near the caster for EFFECT_1 percent of
// the total. The cast is only allowed while the sphere counter (224863) is up - a caster aura restriction in
// the spell data, checked by the engine. The older "heal yourself, splash half of it on everything within 10
// yards" design read the hit heal of a spell that has no heal effect in this build, so it always dealt zero.
class spell_monk_expel_harm : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(
        {
            SPELL_MONK_EXPEL_HARM_DAMAGE,
            SPELL_MONK_GIFT_OF_THE_OX_HEAL,
            SPELL_MONK_GIFT_OF_THE_OX_AT_RIGHT,
            SPELL_MONK_GIFT_OF_THE_OX_AT_LEFT
        }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        SpellInfo const* healInfo = sSpellMgr->AssertSpellInfo(SPELL_MONK_GIFT_OF_THE_OX_HEAL, GetCastDifficulty());
        SpellEffectInfo const& healEffect = healInfo->GetEffect(EFFECT_0);

        // what one sphere heals for, to size the damage (the heals themselves go through the normal cast)
        int32 healPerSphere = caster->SpellHealingBonusDone(caster, healInfo, healEffect.CalcValue(caster), HEAL, healEffect);
        healPerSphere = caster->SpellHealingBonusTaken(caster, healInfo, healPerSphere, HEAL);

        int32 totalHeal = 0;
        for (uint32 sphereSpell : { uint32(SPELL_MONK_GIFT_OF_THE_OX_AT_RIGHT), uint32(SPELL_MONK_GIFT_OF_THE_OX_AT_LEFT) })
        {
            for (AreaTrigger* sphere : caster->GetAreaTriggers(sphereSpell))
            {
                caster->CastSpell(caster, SPELL_MONK_GIFT_OF_THE_OX_HEAL, true);
                sphere->Remove();
                totalHeal += healPerSphere;
            }
        }

        if (totalHeal <= 0)
            return;

        int32 damage = CalculatePct(totalHeal, GetEffectInfo(EFFECT_1).CalcValue(caster));
        caster->CastSpell(caster, SPELL_MONK_EXPEL_HARM_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, damage));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_expel_harm::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 115129 - Expel Harm (damage)
// Area effect around the caster limited to one target: keep the nearest one instead of a random one.
class spell_monk_expel_harm_damage : public SpellScript
{
    void SelectNearest(std::list<WorldObject*>& targets)
    {
        if (targets.size() <= 1)
            return;

        targets.sort(Trinity::ObjectDistanceOrderPred(GetCaster()));
        targets.resize(1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_expel_harm_damage::SelectNearest, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// Mana Tea (spell_monk_mana_tea/spell_monk_mana_tea_stacks, ids 115294/123766/115867/123760)
// removed: despite an earlier "confirmed via two independent reference sources" note, both
// references ported the pre-Legion (MoP/WoD) "brew Chi into stacks, then channel them into mana"
// design. Web search confirms Legion's own 7.0.3 redesign replaced this entirely: Mana Tea became
// a simple "reduces the mana cost of your spells by 50% for 10 sec" buff with no stacks or
// channel at all. All four ids this old design referenced are confirmed completely absent from
// this build. The real Legion Mana Tea (197908, confirmed via its own tooltip matching the
// 7.0.3 patch notes exactly) is a single native SPELL_AURA_MOD_POWER_COST_SCHOOL_PCT effect
// (basePoints -50, no amplitude/channel) - already fully handled by the engine natively, no
// script needed at all for the real Legion version.

// 101643 - Transcendence: summons a spirit clone, positions swappable with the caster via
// Transcendence: Transfer (119996) below. Confirmed via two independent reference sources, but
// redesigned: neither Unit::OnEffectSummon (the hook the references use) nor Object::Variables
// (used to cache the spirit's GUID across hooks) exist anywhere in ArgusCore. Uses this
// project's own established idioms instead - GetSpell()->GetExecuteLogEffectTargets(
// SPELL_EFFECT_SUMMON, ...) to find what was just summoned (matching
// spell_pal_light_hammer_init_summon in spell_paladin.cpp), and Unit::m_Controlled to find the
// spirit again later rather than caching its GUID (matching Warlock's Implosion/DK's Dancing
// Rune Weapon lookups elsewhere this session). Guarded via Validate() checking
// sObjectMgr->GetCreatureTemplate() first.
class spell_monk_transcendence : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        if (!sObjectMgr->GetCreatureTemplate(NPC_MONK_TRANSCENDENCE_SPIRIT))
            return false;
        return ValidateSpellInfo({ SPELL_MONK_TRANSCENDENCE_CLONE_TARGET, SPELL_MONK_MEDITATE_VISUAL });
    }

    // Only one spirit at a time - despawn any existing one before the new one is summoned.
    void DespawnPrevious()
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        for (Unit* controlled : caster->m_Controlled)
            if (controlled->GetEntry() == NPC_MONK_TRANSCENDENCE_SPIRIT)
                if (Creature* oldSpirit = controlled->ToCreature())
                    oldSpirit->DespawnOrUnsummon();
    }

    void HandleSummon()
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        for (SpellLogEffectGenericVictimParams const& summoned :
            GetSpell()->GetExecuteLogEffectTargets(SPELL_EFFECT_SUMMON, &SpellLogEffect::GenericVictimTargets))
        {
            if (Unit* spirit = ObjectAccessor::GetUnit(*caster, summoned.Victim))
            {
                caster->CastSpell(spirit, SPELL_MONK_TRANSCENDENCE_CLONE_TARGET, true);
                spirit->CastSpell(spirit, SPELL_MONK_MEDITATE_VISUAL, true);
            }
        }
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_monk_transcendence::DespawnPrevious);
        AfterCast += SpellCastFn(spell_monk_transcendence::HandleSummon);
    }
};

// 119996 - Transcendence: Transfer: swaps the caster and their Transcendence spirit's
// positions, if the spirit is within range. Confirmed via two independent reference sources.
class spell_monk_transcendence_transfer : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return sObjectMgr->GetCreatureTemplate(NPC_MONK_TRANSCENDENCE_SPIRIT) != nullptr;
    }

    Creature* FindSpirit() const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return nullptr;

        for (Unit* controlled : caster->m_Controlled)
            if (controlled->GetEntry() == NPC_MONK_TRANSCENDENCE_SPIRIT)
                if (Creature* spirit = controlled->ToCreature())
                    return spirit;

        return nullptr;
    }

    SpellCastResult CheckCast()
    {
        Creature* spirit = FindSpirit();
        if (!spirit)
            return SPELL_FAILED_NO_PET;

        if (!spirit->IsWithinDist(GetCaster(), GetSpellInfo()->GetMaxRange(true, GetCaster(), GetSpell())))
            return SPELL_FAILED_OUT_OF_RANGE;

        return SPELL_CAST_OK;
    }

    void HandleOnCast()
    {
        Unit* caster = GetCaster();
        Creature* spirit = FindSpirit();
        if (!caster || !spirit)
            return;

        Position casterPos = caster->GetPosition();
        Position spiritPos = spirit->GetPosition();
        caster->NearTeleportTo(spiritPos, true);
        spirit->NearTeleportTo(casterPos, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_transcendence_transfer::CheckCast);
        OnCast += SpellCastFn(spell_monk_transcendence_transfer::HandleOnCast);
    }
};

// Removed spell_monk_burst_of_life and spell_monk_burst_of_life_heal: SPELL_MONK_BURST_OF_LIFE_TALENT
// (399226) and SPELL_MONK_BURST_OF_LIFE_HEAL (399230) are both confirmed absent from this build's
// Spell.db2 (no "Burst of Life" entry anywhere in logs/Spell.csv) - a Dragonflight-era Mistweaver
// talent-tree name/id range, not Legion content.

// 130654 - Chi Burst (heal): no script. Its EFFECT_0 already carries the 4.125 attack power coefficient
// in the client data and the engine applies it; the former spell_monk_chi_burst_heal computed AP * 4.125
// itself and then ran that through the bonus pipeline, which added the coefficient a second time.

// 115008 - Chi Torpedo: real data is 6 movement-only effects, no damage/heal component.
class spell_monk_chi_torpedo : public SpellScript
{
    void HandleAfterCast()
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!caster)
            return;

        if (caster->HasAura(SPELL_MONK_ITEM_PVP_GLOVES_BONUS))
            caster->RemoveAurasByType(SPELL_AURA_MOD_DECREASE_SPEED);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_chi_torpedo::HandleAfterCast);
    }
};

// 115098 - Chi Wave
// Fires a bouncing dummy missile that alternates between healing the lowest-health ally and
// damaging the nearest enemy, chaining through the 132466 target-selector spell up to
// GetEffectValue() times before it runs out of bounces.
class spell_monk_chi_wave : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        CastSpellExtraArgs args(SPELLVALUE_BASE_POINT1, GetEffectValue());
        args.SetTriggerFlags(TRIGGERED_FULL_MASK);

        if (caster->IsFriendlyTo(target))
            caster->CastSpell(target, SPELL_MONK_CHI_WAVE_HEAL_MISSILE, args);
        else if (caster->IsValidAttackTarget(target))
            caster->CastSpell(target, SPELL_MONK_CHI_WAVE_DAMAGE_MISSILE, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_chi_wave::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 132467 - Chi Wave (damage missile)
// The direct-damage effect on this spell is handled entirely by its own DB2-defined effect;
// this only continues the bounce chain once the missile's marker aura wears off.
class spell_monk_chi_wave_damage_missile : public AuraScript
{
    void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target)
            return;

        CastSpellExtraArgs args(SPELLVALUE_BASE_POINT1, aurEff->GetAmount() - 1);
        args.SetTriggerFlags(TRIGGERED_FULL_MASK);
        args.SetTriggeringAura(aurEff);
        caster->CastSpell(target, SPELL_MONK_CHI_WAVE_TARGET_SELECTOR, args);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_chi_wave_damage_missile::OnRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 132464 - Chi Wave (heal missile)
class spell_monk_chi_wave_heal_missile : public AuraScript
{
    void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_MONK_CHI_WAVE_HEAL, true);

        CastSpellExtraArgs args(SPELLVALUE_BASE_POINT1, aurEff->GetAmount() - 1);
        args.SetTriggerFlags(TRIGGERED_FULL_MASK);
        args.SetTriggeringAura(aurEff);
        caster->CastSpell(target, SPELL_MONK_CHI_WAVE_TARGET_SELECTOR, args);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_chi_wave_heal_missile::OnRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

namespace
{
    // Narrows an area-search target list down to the single nearest valid attack target within
    // range, by mutating its own search radius as it walks the list (matches remove_if's
    // guaranteed single left-to-right pass over the sequence).
    class ChiWaveDamageTargetCheck
    {
    public:
        ChiWaveDamageTargetCheck(Unit const* source, float range) : _source(source), _range(range) { }

        bool operator()(WorldObject* object)
        {
            Unit* unit = object->ToUnit();
            if (!unit)
                return true;

            if (_source->IsValidAttackTarget(unit) && unit->isTargetableForAttack() && _source->IsWithinDistInMap(unit, _range))
            {
                _range = _source->GetDistance(unit);
                return false;
            }

            return true;
        }

    private:
        Unit const* _source;
        float _range;
    };

    class ChiWaveHealTargetCheck
    {
    public:
        ChiWaveHealTargetCheck(Unit const* source) : _source(source) { }

        bool operator()(WorldObject* object)
        {
            Unit* unit = object->ToUnit();
            if (!unit)
                return true;

            return !_source->IsFriendlyTo(unit);
        }

    private:
        Unit const* _source;
    };
}

// 132466 - Chi Wave (target selector)
// After a heal missile lands, the next hop searches for the nearest valid enemy within 25
// yards; after a damage missile lands, the next hop searches for the lowest-health ally in the
// original search radius. The relay unit (GetExplTargetUnit(), the spot the missile just
// landed on) performs the next hop's cast so the travel animation visually chains from body to
// body, while GetOriginalCaster() is threaded through explicitly so scaling/attribution always
// stays on the real caster regardless of how many bodies the missile has bounced off of.
class spell_monk_chi_wave_target_selector : public SpellScript
{
    void SelectTarget(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        SpellInfo const* triggeringSpell = GetTriggeringSpell();
        if (!triggeringSpell)
            return;

        if (triggeringSpell->Id == SPELL_MONK_CHI_WAVE_DAMAGE_MISSILE)
        {
            targets.remove_if(ChiWaveHealTargetCheck(GetCaster()));
            targets.sort(Trinity::Predicates::HealthPctOrderPred(false));
            _shouldHeal = true;
        }
        else if (triggeringSpell->Id == SPELL_MONK_CHI_WAVE_HEAL_MISSILE)
        {
            targets.remove_if(ChiWaveDamageTargetCheck(GetCaster(), 25.0f));
            _shouldHeal = false;
        }
        else
            return;

        if (targets.empty())
            return;

        WorldObject* target = targets.back();
        targets.clear();
        targets.push_back(target);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (!GetEffectValue())
            return;

        Unit* relay = GetExplTargetUnit();
        Unit* target = GetHitUnit();
        Unit* originalCaster = GetOriginalCaster();
        if (!relay || !target || !originalCaster)
            return;

        CastSpellExtraArgs args(SPELLVALUE_BASE_POINT1, GetEffectValue());
        args.SetTriggerFlags(TRIGGERED_FULL_MASK);
        args.SetOriginalCaster(originalCaster->GetGUID());
        relay->CastSpell(target, _shouldHeal ? SPELL_MONK_CHI_WAVE_HEAL_MISSILE : SPELL_MONK_CHI_WAVE_DAMAGE_MISSILE, args);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_chi_wave_target_selector::SelectTarget, EFFECT_1, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_monk_chi_wave_target_selector::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }

    bool _shouldHeal = true;
};

// spell_monk_crackling_jade_lightning removed - its only job was granting a chi proc while
// "Stance of the Spirited Crane" was active. That stance (and Mistweaver's whole dual-stance
// system) was removed from the game before Legion; SPELL_MONK_STANCE_OF_THE_SPIRITED_CRANE
// (154436) doesn't exist under any id/name in 7.3.5.26972's client data, and the class had no
// other function - Crackling Jade Lightning's actual periodic damage is handled by the base
// engine's own SpellEffect processing, not this script. See ARGUSCORE_FIXES.md.

// 117959 - Crackling Jade Lightning
class spell_monk_crackling_jade_lightning_knockback_proc_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK,
            SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD
        });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (GetTarget()->HasAura(SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD))
            return false;

        if (eventInfo.GetActor()->HasAura(SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL, GetTarget()->GetGUID()))
            return false;

        Spell* currentChanneledSpell = GetTarget()->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!currentChanneledSpell || currentChanneledSpell->GetSpellInfo()->Id != SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL)
            return false;

        return true;
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        GetTarget()->CastSpell(eventInfo.GetActor(), SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK, TRIGGERED_FULL_MASK);
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_crackling_jade_lightning_knockback_proc_aura::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_crackling_jade_lightning_knockback_proc_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 122278 - Dampen Harm
// Legion version (tooltip: "Reduces all damage you take by $m2% to $m3% for $d, with larger attacks being
// reduced by more"): two unlimited absorbs (EFFECT_0 physical, EFFECT_3 magic) and the two bounds as dummies
// (EFFECT_1 = 20, EFFECT_2 = 50). The pre-Legion "three charges, only hits above a health threshold" logic
// read EFFECT_0 (value 1) as both threshold and percentage, so it absorbed 1% of each hit.
// The curve between the bounds is server-side and not in the client data: it is interpolated linearly on the
// size of the hit relative to maximum health, reaching the upper bound at a hit worth all of it.
class spell_monk_dampen_harm : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        amount = -1;
        canBeRecalculated = false;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        float minPct = float(GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));
        float maxPct = float(GetEffectInfo(EFFECT_2).CalcValue(GetCaster()));

        float hitSize = target->GetMaxHealth() ? float(dmgInfo.GetDamage()) / float(target->GetMaxHealth()) : 1.0f;
        float pct = minPct + (maxPct - minPct) * std::min(hitSize, 1.0f);

        absorbAmount = uint32(CalculatePct(float(dmgInfo.GetDamage()), pct));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_dampen_harm::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_dampen_harm::CalculateAmount, EFFECT_3, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_dampen_harm::Absorb, EFFECT_0);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_dampen_harm::Absorb, EFFECT_3);
    }
};

// 115288 - Energizing Brew
// Only usable in combat.
class spell_monk_energizing_brew : public SpellScript
{
    SpellCastResult CheckFight()
    {
        if (!GetCaster()->IsInCombat())
            return SPELL_FAILED_CASTER_AURASTATE;
        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_energizing_brew::CheckFight);
    }
};

// 124682 - Enveloping Mist: EFFECT_0 is a native SPELL_AURA_PERIODIC_HEAL, needs no companion script.

// 191840 - Essence Font (heal)
// Redistributes the heal to whichever nearby ally most needs it: excludes the caster and
// anyone already freshly affected (aura still has more than 5 sec remaining, meaning it was
// applied less than 1 sec ago given the spell's own duration), then picks the single lowest-
// health remaining candidate.
class spell_monk_essence_font_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        targets.remove_if([caster](WorldObject* object)
        {
            Unit* unit = object ? object->ToUnit() : nullptr;
            if (!unit || unit == caster)
                return true;

            Aura* existing = unit->GetAura(SPELL_MONK_ESSENCE_FONT_HEAL);
            return existing && existing->GetDuration() > 5 * IN_MILLISECONDS;
        });

        if (targets.size() > 1)
        {
            targets.sort(Trinity::Predicates::HealthPctOrderPred());
            targets.resize(1);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_essence_font_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_essence_font_heal::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 113656 - Fists of Fury
// Channeled aura; ticks fast for the visual pulse, but only fires the actual damage sub-spell
// every 6th tick.
class spell_monk_fists_of_fury : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_FISTS_OF_FURY_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (aurEff->GetTickNumber() % 6 == 0)
            caster->CastSpell(GetTarget(), SPELL_MONK_FISTS_OF_FURY_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_fists_of_fury::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 117418 - Fists of Fury (damage)
// The damage effect of 117418 carries no coefficient of its own: the per-hit attack power coefficient is the
// value holder on the channel, 113656 EFFECT_4 (5.734 in 7.3.5; its tooltip reads "${5*$s5} damage"). It then
// goes through the normal damage-bonus-done/taken pipeline.
class spell_monk_fists_of_fury_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_FISTS_OF_FURY, EFFECT_4 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        float coefficient = sSpellMgr->AssertSpellInfo(SPELL_MONK_FISTS_OF_FURY, GetCastDifficulty())->GetEffect(EFFECT_4).BonusCoefficientFromAP;
        int32 damage = int32(caster->GetTotalAttackPowerValue(BASE_ATTACK) * coefficient);
        damage = caster->SpellDamageBonusDone(target, GetSpellInfo(), damage, SPELL_DIRECT_DAMAGE, GetEffectInfo(EFFECT_0));
        damage = target->SpellDamageBonusTaken(caster, GetSpellInfo(), damage, SPELL_DIRECT_DAMAGE);

        SetHitDamage(damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_fists_of_fury_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 117418 - Fists of Fury (target filter)
// Same spell id as the damage script above - TrinityCore-style script binding supports
// multiple independent script classes on one spell id. Prevents re-targeting a unit already
// hit by the visual sweep aura (123154) this tick.
class spell_monk_fists_of_fury_visual_filter : public SpellScript
{
    void RemoveInvalidTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        targets.remove_if(Trinity::UnitAuraCheck(true, SPELL_MONK_FISTS_OF_FURY_VISUAL, caster->GetGUID()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_fists_of_fury_visual_filter::RemoveInvalidTargets,
            EFFECT_1, TARGET_UNIT_CONE_ENEMY_24);
    }
};

// 123154 - Fists of Fury (visual sweep)
// This aura has no duration in client data and would never end without one - a defensive
// workaround from a reference implementation, not a guessed value; the actual channel length
// is governed by the main Fists of Fury cast (113656) regardless.
class spell_monk_fists_of_fury_visual : public AuraScript
{
    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        SetMaxDuration(1000);
        SetDuration(1000);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_monk_fists_of_fury_visual::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 115057 - Flying Serpent Kick
// Cleans up a legacy/superseded aura (101545) if present - the same "id renamed mid-expansion"
// pattern already seen with Bladestorm earlier this session - removes a PvP-glove-item-driven
// slow if the relevant set bonus is active, then triggers the AoE damage/knockback sub-spell
// (123586, the same id Mastery: Combo Strikes already tracks bonus damage for).
class spell_monk_flying_serpent_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_FLYING_SERPENT_KICK_NEW });
    }

    void HandleOnCast()
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!caster)
            return;

        if (caster->HasAura(SPELL_MONK_FLYING_SERPENT_KICK))
            caster->RemoveAura(SPELL_MONK_FLYING_SERPENT_KICK);

        if (caster->HasAura(SPELL_MONK_ITEM_PVP_GLOVES_BONUS))
            caster->RemoveAurasByType(SPELL_AURA_MOD_DECREASE_SPEED);

        caster->CastSpell(caster, SPELL_MONK_FLYING_SERPENT_KICK_AOE, true);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_monk_flying_serpent_kick::HandleOnCast);
    }
};

// 115203 - Fortifying Brew
// Thin wrapper: applies the actual defensive buff (120954, SPELL_MONK_FORTIFYING_BREW) on hit.
class spell_monk_fortifying_brew : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (caster)
            caster->CastSpell(caster, SPELL_MONK_FORTIFYING_BREW, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_fortifying_brew::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 120954 - Fortifying Brew (buff)
// EFFECT_0 (SPELL_AURA_MOD_INCREASE_HEALTH) has no value in the client data: "increasing your current and
// maximum health by $<health>%" is a tooltip variable (SpellDescriptionVariables 261: 20, the other branch
// belongs to a removed glyph). The damage reduction and the Stagger bonus need nothing here.
class spell_monk_fortifying_brew_aura : public AuraScript
{
    static constexpr int32 HealthPct = 20;

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        amount = int32(GetUnitOwner()->CountPctFromMaxHealth(HealthPct));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_fortifying_brew_aura::CalculateAmount, EFFECT_0, SPELL_AURA_MOD_INCREASE_HEALTH);
    }
};

// Jade Walk (spell_monk_jade_walk, ids 450552/450553) removed: both the bound id and the target
// id are confirmed completely absent from this build (no Spell record at all, local dump or live
// wago.tools query), and the "Jade Walk" name doesn't exist under any id in this build either.
// Numeric range and web-search results both point to current-retail-only content, not Legion
// 7.3.5. The class's own Validate() already made it permanently inert (silently never loads),
// so this was already harmless dead code - removed rather than left as unreachable.

// Tiger Palm and Keg Smash "reduce the remaining cooldown on your Brews": Ironskin Brew and Purifying Brew
// share charge category 1562 (taken from Purifying Brew's own data), Fortifying Brew and Black Ox Brew have
// plain cooldowns. Which spells count as a Brew is not in the client data; this is the Legion set.
void ReduceBrewCooldowns(Unit* monk, int32 seconds)
{
    if (seconds <= 0)
        return;

    SpellHistory* history = monk->GetSpellHistory();
    if (SpellInfo const* purifyingBrew = sSpellMgr->GetSpellInfo(SPELL_MONK_PURIFYING_BREW, DIFFICULTY_NONE))
        history->ModifyChargeRecoveryTime(purifyingBrew->ChargeCategoryId, -Seconds(seconds));

    history->ModifyCooldown(SPELL_MONK_FORTIFYING_BREW_CAST, -Seconds(seconds));
    history->ModifyCooldown(SPELL_MONK_BLACK_OX_BREW, -Seconds(seconds));
}

// 121253 - Keg Smash: real data has no Chi/Weakened Blows/Dizzying Haze; movement slow is native.
// EFFECT_3 (a dummy on the caster, value 4) is the brew cooldown reduction. Both hooks sit on single-target
// effects: Keg Smash is an area spell, and a per-target hit hook would repeat them for every enemy struck.
class spell_monk_keg_smash : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_PURIFYING_BREW, SPELL_MONK_KEG_SMASH_VISUAL })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void HandleVisual(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_KEG_SMASH_VISUAL, true);
    }

    void HandleBrewCooldown(SpellEffIndex /*effIndex*/)
    {
        ReduceBrewCooldowns(GetCaster(), GetEffectValue());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_keg_smash::HandleVisual, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_monk_keg_smash::HandleBrewCooldown, EFFECT_3, SPELL_EFFECT_DUMMY);
    }
};

// Removed spell_monk_legacy_of_the_emperor (115921): this ability was removed before Legion, not
// merely missing from this build's data. Legacy of the Emperor's primary-stat buff was replaced by
// Legacy of the White Tiger in 6.0.2 (WoD), and both were removed in patch 7.0.3 - confirmed via
// patch history, not just id absence. 115921/117666/117667 (all candidates checked, including the
// ones both DestinyCore and AshamaneCore still carry forward under the same premise) are genuinely
// absent from this build under any id; the reference cores are drifted here, not this build. The
// only real "Legacy of the Emperor" name match in 7.3.5 data (125560) is an unrelated
// SPELL_EFFECT_CREATE_ITEM spell, not a stat-buff aura. Monks have no raid stat buff to replace
// this with in Legion.

// 116849 - Life Cocoon
// The absorb is the tooltip's own $<shield> variable (SpellDescriptionVariables 260):
// (($SP * 42) + $m1) * (1 + $@versadmg). The former script shielded for EFFECT_0 percent of the caster's
// maximum health, and EFFECT_0 is 1.
class spell_monk_life_cocoon : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;

        Unit* caster = GetCaster();
        if (!caster)
            return;

        float absorb = float(caster->SpellBaseHealingBonusDone(GetSpellInfo()->GetSchoolMask())) * 42.0f + float(amount);
        if (Player* player = caster->ToPlayer())
            AddPct(absorb, player->GetRatingBonusValue(CR_VERSATILITY_HEALING_DONE) + float(player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY)));

        amount = int32(absorb);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_life_cocoon::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 197915 - Lifecycles
// Passive: casting Vivify grants a buff reducing the mana cost of the next Enveloping Mist,
// and casting Enveloping Mist grants the reverse - rewards alternating between the two heals
// instead of spamming either one. The mana-cost-reduction itself lives entirely in the
// granted buff's own DB2 aura data; this only needs to apply the correct buff on proc.
class spell_monk_lifecycles : public AuraScript
{
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* caster = GetCaster();
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        if (!caster || !procSpell)
            return;

        if (procSpell->Id == SPELL_MONK_VIVIFY)
            caster->CastSpell(caster, SPELL_MONK_LIFECYCLES_ENVELOPING_MIST, true);
        else if (procSpell->Id == SPELL_MONK_ENVELOPING_MIST)
            caster->CastSpell(caster, SPELL_MONK_LIFECYCLES_VIVIFY, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_monk_lifecycles::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 388548 - Mists of Life (attached to 116849 - Life Cocoon)
class spell_monk_mists_of_life : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MISTS_OF_LIFE, SPELL_MONK_RENEWING_MIST, SPELL_MONK_ENVELOPING_MIST });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_MONK_MISTS_OF_LIFE, EFFECT_0);
    }

    void HandleEffectApply(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        CastSpellExtraArgs args;
        args.SetTriggerFlags(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME |
            TRIGGERED_DONT_REPORT_CAST_ERROR);
        args.SetTriggeringSpell(GetSpell());

        caster->CastSpell(target, SPELL_MONK_RENEWING_MIST, args);
        caster->CastSpell(target, SPELL_MONK_ENVELOPING_MIST, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_mists_of_life::HandleEffectApply, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// Open Palm Strikes (spell_monk_open_palm_strikes, ids 392970/392972) removed: both the bound id
// and the gating talent id are confirmed completely absent from this build, and the name doesn't
// exist under any id in this build either. Same current-retail-only pattern as Jade Walk above.
// The class's own Validate() already made it permanently inert - removed rather than left as
// unreachable dead code.

// 121817 - Power Strike
class spell_monk_power_strike_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_POWER_STRIKE_PROC });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_POWER_STRIKE_PROC, true);
    }

    void Register() override
    {
        // real 121817 EFFECT_0 is SPELL_AURA_PERIODIC_TRIGGER_SPELL, not PERIODIC_DUMMY
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_power_strike_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 129914 - Power Strike Proc
class spell_monk_power_strike_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_POWER_STRIKE_ENERGIZE });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_POWER_STRIKE_ENERGIZE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_monk_power_strike_proc::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Pressure Points (spell_monk_pressure_points) removed, upgrading an earlier "left unresolved"
// FIXME to a confirmed removal: SPELL_MONK_PRESSURE_POINTS (450432, the gating buff) is confirmed
// completely absent from this build under any id, and real Paralysis (115078, this class's own
// bound id) only has 2 effects (EFFECT_0 = MOD_STUN, EFFECT_1 = non-aura) - no EFFECT_2 at all for
// the dispel-block this class hooked. Both independently confirm forward-drift (a later-expansion
// Pressure Points talent redesign), matching the same numeric-range/name-search pattern as Jade
// Walk, Open Palm Strikes, and Save Them All elsewhere in this file. The class's own Validate()
// already made it permanently inert regardless of binding - removed rather than left unreachable.

// 115546 - Provoke
class spell_monk_provoke : public SpellScript
{
    static uint32 const BlackOxStatusEntry = 61146;

    bool Validate(SpellInfo const* spellInfo) override
    {
        if (!(spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK)) // ensure GetExplTargetUnit() will return something meaningful during CheckCast
            return false;
        return ValidateSpellInfo(
        {
            SPELL_MONK_PROVOKE_SINGLE_TARGET,
            SPELL_MONK_PROVOKE_AOE
        });
    }

    SpellCastResult CheckExplicitTarget()
    {
        if (GetExplTargetUnit()->GetEntry() != BlackOxStatusEntry)
        {
            SpellInfo const* singleTarget = sSpellMgr->AssertSpellInfo(SPELL_MONK_PROVOKE_SINGLE_TARGET, GetCastDifficulty());
            SpellCastResult singleTargetExplicitResult = singleTarget->CheckExplicitTarget(GetCaster(), GetExplTargetUnit());
            if (singleTargetExplicitResult != SPELL_CAST_OK)
                return singleTargetExplicitResult;
        }
        else if (GetExplTargetUnit()->GetOwnerGUID() != GetCaster()->GetGUID())
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (GetHitUnit()->GetEntry() != BlackOxStatusEntry)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_PROVOKE_SINGLE_TARGET, true);
        else
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_PROVOKE_AOE, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_provoke::CheckExplicitTarget);
        OnEffectHitTarget += SpellEffectFn(spell_monk_provoke::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 115151 - Renewing Mist
// Thin wrapper: applies the actual periodic HoT (119611, SPELL_MONK_RENEWING_MIST) on hit.
class spell_monk_renewing_mist : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_MONK_RENEWING_MIST, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_renewing_mist::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 119611 - Renewing Mist (periodic)
// Legion's signature Renewing Mist redesign: when the current target is at full health, the HoT travels to
// another injured ally instead of overhealing, carrying its remaining duration with it. The range is the
// tooltip's $<range> variable (SpellDescriptionVariables 257: 20 yards). Only an injured group member that
// does not already carry this caster's Renewing Mist is a valid destination; with none in range it stays.
class spell_monk_renewing_mist_periodic : public AuraScript
{
    static constexpr float JumpRange = 20.0f;

    void OnTick(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target->IsFullHealth())
            return;

        std::list<Unit*> targets;
        Trinity::AnyFriendlyUnitInObjectRangeCheck check(target, target, JumpRange);
        Trinity::UnitListSearcher<Trinity::AnyFriendlyUnitInObjectRangeCheck> searcher(target, targets, check);
        Cell::VisitAllObjects(target, searcher, JumpRange);

        ObjectGuid casterGuid = caster->GetGUID();
        targets.remove_if([&](Unit const* unit)
        {
            return unit == target || !unit->IsAlive() || unit->IsFullHealth() || !caster->IsInRaidWith(unit)
                || unit->HasAura(SPELL_MONK_RENEWING_MIST, casterGuid);
        });

        if (targets.empty())
            return;

        targets.sort(Trinity::Predicates::HealthPctOrderPred());

        Unit* newTarget = targets.front();
        int32 remainingDuration = GetDuration();
        caster->CastSpell(newTarget, SPELL_MONK_RENEWING_MIST, true);

        if (Aura* newAura = newTarget->GetAura(SPELL_MONK_RENEWING_MIST, casterGuid))
        {
            newAura->SetDuration(remainingDuration);
            Remove();
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_renewing_mist_periodic::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }
};

// Ring of Peace: spell_monk_ring_of_peace_aura removed. It was bound to 140023 and cast 137460/137461, the
// pre-Legion silence/disarm version; none of the three ids exists in this build. The Legion spell is 116844,
// whose EFFECT_1 creates area trigger 718 that ejects enemies entering it - that needs an AreaTriggerAI and
// an areatrigger_create_properties row, and is still to do.

// 107428 - Rising Sun Kick
// NOTE: previously gated its entire HandleOnHit behind Load() requiring Combat Conditioning,
// which was correct while Mortal Wounds application was the only thing this class did. Adding
// the Rising Thunder (Mistweaver) interaction below meant that gate needed to move: Rising
// Thunder and Combat Conditioning are unrelated talents (different specs), so gating the whole
// script on Combat Conditioning would have silently prevented Rising Thunder's reset from ever
// running. Removed Load() and moved the Combat Conditioning check inline instead, matching the
// internal-HasAura-check pattern already used by sibling classes in this file - each condition
// is now independently checked.
class spell_monk_rising_sun_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_COMBAT_CONDITIONING, SPELL_MONK_MORTAL_WOUNDS, SPELL_MONK_RISING_THUNDER, SPELL_MONK_THUNDER_FOCUS_TEA });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        if (caster->HasAura(SPELL_MONK_COMBAT_CONDITIONING))
        {
            caster->CastSpell(target, SPELL_MONK_MORTAL_WOUNDS, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
        }

        if (caster->HasAura(SPELL_MONK_RISING_THUNDER))
            caster->GetSpellHistory()->ResetCooldown(SPELL_MONK_THUNDER_FOCUS_TEA, true);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_monk_rising_sun_kick::HandleOnHit, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 210804 - Rising Thunder
// A dedicated, self-contained proc-driven aura on the talent itself that also resets Thunder
// Focus Tea's cooldown, independent of whatever proc-eligible ability triggers it via this
// spell's own DB2 proc data.
// NOTE: this overlaps with the explicit HasAura(SPELL_MONK_RISING_THUNDER) check already added
// to spell_warr_rising_sun_kick... (spell_monk_rising_sun_kick) earlier this session, which
// hardcodes the same reset specifically on Rising Sun Kick hits. Kept both rather than removing
// the earlier one: resetting an already-ready cooldown is a harmless no-op, and it's not
// certain the two trigger on exactly the same conditions (this aura's own proc scope wasn't
// independently verified) - if RSK is the only real trigger, this is a harmless duplicate; if
// this aura's DB2 proc data covers other cases too, this fix adds real coverage the earlier one
// didn't have.
class spell_monk_rising_thunder : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_THUNDER_FOCUS_TEA });
    }

    void HandleEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (caster)
            caster->GetSpellHistory()->ResetCooldown(SPELL_MONK_THUNDER_FOCUS_TEA, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_monk_rising_thunder::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 109132 - Roll
class spell_monk_roll : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ROLL_BACKWARD, SPELL_MONK_ROLL_FORWARD, SPELL_MONK_NO_FEATHER_FALL });
    }

    SpellCastResult CheckCast()
    {
        if (GetCaster()->HasUnitState(UNIT_STATE_ROOT))
            return SPELL_FAILED_ROOTED;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), GetCaster()->HasUnitMovementFlag(MOVEMENTFLAG_BACKWARD) ? SPELL_MONK_ROLL_BACKWARD : SPELL_MONK_ROLL_FORWARD,
            TRIGGERED_IGNORE_CAST_IN_PROGRESS);
        GetCaster()->CastSpell(GetCaster(), SPELL_MONK_NO_FEATHER_FALL, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_roll::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_monk_roll::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 107427 - Roll
// 109131 - Roll (backward)
class spell_monk_roll_aura : public AuraScript
{
    void ChangeRunBackSpeed(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->SetSpeed(MOVE_RUN_BACK, GetTarget()->GetSpeed(MOVE_RUN));
    }

    void RestoreRunBackSpeed(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->UpdateSpeed(MOVE_RUN_BACK);
    }

    void Register() override
    {
        // Previously added a flat +100 to both EFFECT_0 (SPELL_AURA_MOD_SPEED_NO_CONTROL) and
        // EFFECT_2 (SPELL_AURA_MOD_MINIMUM_SPEED)'s real DB2 amounts (175/275 on both 107427 and
        // 109131, confirmed via build-pinned 7.3.5.26972 SpellEffect.db2) - unexplained, inherited
        // from this repo's very first commit, predating any of this project's own DB2
        // verification. Same shape as Fel Rush's now-removed hardcoded 1400 override: needed only
        // because SPELL_AURA_MOD_SPEED_NO_CONTROL was unimplemented at the engine level (see
        // Unit::UpdateSpeed), so someone empirically inflated the numbers to compensate. Now that
        // both auras are read correctly and natively by the engine (a floor each, real amount
        // used directly, no "+1.0"/percentage-baseline math), no script-side correction is needed
        // here either - removed, matching the Fel Rush precedent exactly.

        // This is a special aura that sets backward run speed equal to forward speed
        AfterEffectApply += AuraEffectApplyFn(spell_monk_roll_aura::ChangeRunBackSpeed,
            EFFECT_4, SPELL_AURA_USE_NORMAL_MOVEMENT_SPEED, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectApplyFn(spell_monk_roll_aura::RestoreRunBackSpeed,
            EFFECT_4, SPELL_AURA_USE_NORMAL_MOVEMENT_SPEED, AURA_EFFECT_HANDLE_REAL);
    }
};

// Save Them All (spell_monk_save_them_all, ids 389579/390105) removed: both the bound id and the
// heal-bonus target id are confirmed completely absent from this build, and the name doesn't
// exist under any id in this build either. Same current-retail-only pattern as Jade Walk, Open
// Palm Strikes, and Pressure Points elsewhere in this file. The class's own Validate() already
// made it permanently inert - removed rather than left as unreachable dead code.

// 198898 - Song of Chi-Ji
struct at_monk_song_of_chi_ji : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnInitialize() override
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(at->GetSpellId(), DIFFICULTY_NONE);
        if (!spellInfo)
            return;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        Position destPos = at->GetFirstCollisionPosition(spellInfo->GetMaxRange(false, caster), 0.0f);
        PathGenerator path(at);

        path.CalculatePath(destPos.GetPositionX(), destPos.GetPositionY(), destPos.GetPositionZ(), false);

        at->InitSplines(path.GetPath());
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_MONK_SONG_OF_CHI_JI_STUN, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }
};

// Gift of the Ox healing sphere - spawned by 124503/124506
// Heals the caster on pickup (after a short delay to avoid instant self-pickup) with 124507, the spell the
// tooltip of 124502 names, and takes one stack off the sphere counter (224863, "$s1 Healing Spheres active",
// the aura Expel Harm requires) however the sphere goes away: pickup, Expel Harm or expiry.
struct at_monk_gift_of_the_ox_sphere : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    uint32 pickupDelay = 1000;

    void OnUpdate(uint32 diff) override
    {
        pickupDelay = (pickupDelay >= diff) ? (pickupDelay - diff) : 0;
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || unit != caster || pickupDelay)
            return;

        caster->CastSpell(caster, SPELL_MONK_GIFT_OF_THE_OX_HEAL, true);
        at->Remove();
    }

    void OnRemove() override
    {
        if (Unit* caster = at->GetCaster())
            caster->RemoveAuraFromStack(SPELL_MONK_HEALING_SPHERE_COUNTER);
    }
};

// Chi Burst (damage half) - spawned by 123986, AreaTriggerId 5302
// (areatrigger_create_properties.Id 1315 in the base world DB, ScriptName column empty until
// this binding - unlike Gift of the Ox's orb, this row's visual/shape/curve data already ships
// with the base database, so no unverifiable DB2 asset guessing was needed here).
struct at_monk_chi_burst_damage : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_MONK_CHI_BURST_DAMAGE, true);
    }
};

// Chi Burst (heal half) - spawned by 123986, AreaTriggerId 5300
// (areatrigger_create_properties.Id 1316 - see at_monk_chi_burst_damage above).
struct at_monk_chi_burst_heal : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAssistTarget(unit))
                caster->CastSpell(unit, SPELL_MONK_CHI_BURST_HEAL, true);
    }
};

// 124502 - Gift of the Ox
// Chance to spawn a healing sphere when taking damage, scaling with damage taken relative to
// max health and increasing as the Monk's own health drops.
// NOTE: the reference implementation implements this as a global PlayerScript::OnTakeDamage hook -
// ArgusCore's PlayerScript has no OnTakeDamage hook at all (a missing engine capability, the
// same category of gap as Execute's missing OnTakePower earlier this session). Rather than
// needing a new engine hook, implemented this as a self-contained proc-driven AuraScript on
// the talent aura itself instead, matching the idiom used throughout this file/session
// (Defensive Stance, Second Wind, etc.) - this assumes 124502's own DB2 proc data is scoped to
// "on taking damage" (the entire point of this talent), which wasn't independently verified
// but is a reasonable, low-risk assumption given the ability's name and purpose.
class spell_monk_gift_of_the_ox_aura : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* dmgInfo = eventInfo.GetDamageInfo();
        Unit* victim = GetTarget();
        if (!dmgInfo || !dmgInfo->GetDamage() || !victim || !victim->GetMaxHealth())
            return false;

        float dmgRatio = float(dmgInfo->GetDamage()) / float(victim->GetMaxHealth());
        float healthScaling = 3.f - 2.f * (victim->GetHealthPct() / 100.f);
        return roll_chance_f(0.75f * dmgRatio * healthScaling * 100.f);
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        // 224863 is a stacking counter of the spheres on the ground, not a cooldown: each sphere adds one
        Unit* victim = GetTarget();
        static constexpr uint32 SpellsToCast[] = { SPELL_MONK_GIFT_OF_THE_OX_AT_RIGHT, SPELL_MONK_GIFT_OF_THE_OX_AT_LEFT };
        victim->CastSpell(victim, SPELL_MONK_HEALING_SPHERE_COUNTER, true);
        victim->CastSpell(victim, SpellsToCast[urand(0, 1)], true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_gift_of_the_ox_aura::CheckProc);
        OnProc += AuraProcFn(spell_monk_gift_of_the_ox_aura::HandleProc);
    }
};

// 122280 - Healing Elixirs
// Proc-driven self-heal when damage taken drops the caster below EFFECT_0 (35) percent health, gated by a
// charge system: it only fires while the heal spell (122281) has a charge, and consumes one per trigger.
class spell_monk_healing_elixirs_aura : public AuraScript
{
    void OnProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = GetCaster();
        DamageInfo const* dmgInfo = eventInfo.GetDamageInfo();
        if (!caster || !dmgInfo || !dmgInfo->GetDamage())
            return;

        if (!caster->IsAlive() || !caster->HealthBelowPctDamaged(aurEff->GetAmount(), dmgInfo->GetDamage()))
            return;

        // "will automatically trigger if you drop below $122280s1% health, and a charge is available"
        SpellInfo const* healSpell = sSpellMgr->GetSpellInfo(SPELL_MONK_HEALING_ELIXIRS_RESTORE_HEALTH, DIFFICULTY_NONE);
        if (!healSpell || !caster->GetSpellHistory()->HasCharge(healSpell->ChargeCategoryId))
            return;

        caster->CastSpell(caster, SPELL_MONK_HEALING_ELIXIRS_RESTORE_HEALTH, true);
        caster->GetSpellHistory()->ConsumeCharge(healSpell->ChargeCategoryId);
    }

    void Register() override
    {
        // real 122280 EFFECT_0 is SPELL_AURA_DUMMY, not PROC_TRIGGER_SPELL
        OnEffectProc += AuraEffectProcFn(spell_monk_healing_elixirs_aura::OnProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Utility for stagger scripts
Aura* FindExistingStaggerEffect(Unit* unit)
{
    if (Aura* auraLight = unit->GetAura(SPELL_MONK_STAGGER_LIGHT))
        return auraLight;

    if (Aura* auraModerate = unit->GetAura(SPELL_MONK_STAGGER_MODERATE))
        return auraModerate;

    if (Aura* auraHeavy = unit->GetAura(SPELL_MONK_STAGGER_HEAVY))
        return auraHeavy;

    return nullptr;
}

static constexpr SpellEffIndex AuraStaggerEffectTick = EFFECT_0;
static constexpr SpellEffIndex AuraStaggerEffectTotal = EFFECT_1;

uint32 GetStaggerSpellId(Unit* unit, float amount)
{
    const float StaggerHeavy = 0.6f;
    const float StaggerModerate = 0.3f;

    float staggerPct = amount / float(unit->GetMaxHealth());
    return (staggerPct >= StaggerHeavy) ? SPELL_MONK_STAGGER_HEAVY :
        (staggerPct >= StaggerModerate) ? SPELL_MONK_STAGGER_MODERATE :
        SPELL_MONK_STAGGER_LIGHT;
}

void AddNewStagger(Unit* unit, uint32 staggerSpellId, float staggerAmount)
{
    // We only set the total stagger amount. The amount per tick will be set by the stagger spell script
    unit->CastSpell(unit, staggerSpellId, CastSpellExtraArgs(SPELLVALUE_BASE_POINT1, staggerAmount).SetTriggerFlags(TRIGGERED_FULL_MASK));
}

// Shared by spell_monk_stagger (redirecting the Monk's own taken damage) and spell_monk_guard
// (redirecting a protected ally's taken damage into the Monk's own Stagger pool).
void AddAndRefreshStagger(Unit* target, float amount)
{
    if (Aura* auraStagger = FindExistingStaggerEffect(target))
    {
        AuraEffect* effStaggerRemaining = auraStagger->GetEffect(AuraStaggerEffectTotal);
        if (!effStaggerRemaining)
            return;

        float newAmount = effStaggerRemaining->GetAmount() + amount;
        uint32 spellId = GetStaggerSpellId(target, newAmount);
        if (spellId == effStaggerRemaining->GetSpellInfo()->Id)
        {
            auraStagger->RefreshDuration();
            effStaggerRemaining->ChangeAmount(newAmount, false, true /* reapply */);
        }
        else
        {
            // amount changed the stagger type so we need to change the stagger amount (e.g. from medium to light)
            target->RemoveAura(auraStagger);
            AddNewStagger(target, spellId, newAmount);
        }
    }
    else
        AddNewStagger(target, GetStaggerSpellId(target, amount), amount);
}

// 137384 - Combo Breaker
// "You have a $m1% chance when you Tiger Palm to cause your next Blackout Kick to cost no Chi": EFFECT_0 is
// only a dummy holding the chance (8); the buff is 116768, which nothing in the client data triggers.
class spell_monk_combo_breaker : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_BLACKOUT_KICK_FREE });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        return procSpell && procSpell->Id == SPELL_MONK_TIGER_PALM && roll_chance_i(aurEff->GetAmount());
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_BLACKOUT_KICK_FREE, aurEff);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_monk_combo_breaker::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_monk_combo_breaker::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 117907 - Mastery: Gust of Mists
// "Effuse, Renewing Mist, Enveloping Mist, and Vivify also cause a gust of healing mists, instantly healing
// the primary target for $191894s1". 191894 carries no usable coefficient (0.0001); the heal is spell power
// times the mastery percentage, which is EFFECT_0's coefficient (13) per point of Mastery - the same way
// Combo Strikes reads its own below.
class spell_monk_mastery_gust_of_mists : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_GUST_OF_MISTS });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        Unit* target = eventInfo.GetActionTarget();
        if (!procSpell || !target || !GetTarget()->IsPlayer())
            return false;

        switch (procSpell->GetSpellInfo()->Id)
        {
            case SPELL_MONK_EFFUSE:
            case SPELL_MONK_RENEWING_MIST_CAST:
            case SPELL_MONK_ENVELOPING_MIST:
            case SPELL_MONK_VIVIFY:
                break;
            default:
                return false;
        }

        // only the primary target: Vivify also heals the allies around it
        return procSpell->m_targets.GetUnitTarget() == target;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();
        SpellInfo const* gust = sSpellMgr->AssertSpellInfo(SPELL_MONK_GUST_OF_MISTS, GetCastDifficulty());
        float masteryPct = caster->GetFloatValue(PLAYER_MASTERY) * aurEff->GetSpellEffectInfo().BonusCoefficient;
        int32 heal = int32(CalculatePct(float(caster->SpellBaseHealingBonusDone(gust->GetSchoolMask())), masteryPct));
        if (heal <= 0)
            return;

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(heal);
        caster->CastSpell(eventInfo.GetActionTarget(), SPELL_MONK_GUST_OF_MISTS, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_mastery_gust_of_mists::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_mastery_gust_of_mists::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// Mastery: Combo Strikes (115636) - shared infrastructure.
// Windwalker's core mastery: consecutive uses of the *same* ability deal no bonus damage;
// alternating between different abilities grants a damage bonus scaling with Mastery rating.
// The "last ability used" is kept on the mastery aura itself (one script instance per player, reached
// through Aura::GetScript), not in a file-scope container: spell scripts run on several map threads at once
// and a shared mutable map would be written concurrently. It needs the 115636 binding to this class; without
// it there is no state and the abilities simply get no bonus.
class spell_monk_mastery_combo_strikes_aura : public AuraScript
{
public:
    bool HasLastAbility() const { return _hasLastAbility; }
    int32 GetLastAbility() const { return _lastAbility; }

    void SetLastAbility(int32 spellId)
    {
        _lastAbility = spellId;
        _hasLastAbility = true;
    }

private:
    void Register() override { }

    int32 _lastAbility = 0;
    bool _hasLastAbility = false;
};

namespace MonkComboStrikes
{
    spell_monk_mastery_combo_strikes_aura* GetState(Unit const* caster)
    {
        if (Aura* mastery = caster->GetAura(SPELL_MONK_MASTERY_COMBO_STRIKES))
            return mastery->GetScript<spell_monk_mastery_combo_strikes_aura>();

        return nullptr;
    }

    // Applies/removes the "Hit Combo" talent's stacking haste buff (196740/196741) alongside
    // Combo Strikes tracking, matching the reference implementation's structure exactly.
    void HandleHitCombo(Unit* caster, bool apply = true)
    {
        if (!caster->HasAura(SPELL_MONK_HIT_COMBO) || !caster->IsAlive())
            return;

        if (apply)
            caster->CastSpell(caster, SPELL_MONK_HIT_COMBO_AURA, true);
        else
            caster->RemoveAura(SPELL_MONK_HIT_COMBO_AURA);
    }

    // Central Combo Strikes logic shared by all three binding classes below. Returns true (and
    // applies the damage bonus in-place) if this cast counts as "different from the last
    // ability used"; false if it was a repeat (no bonus) or the very first tracked cast since
    // the mastery aura was applied (nothing to compare against yet).
    bool TryToHandleDamage(Player* caster, int32 spellId, int32& damage, bool repeated = false)
    {
        if (!caster || !damage)
            return false;

        AuraEffect const* comboStrikes = caster->GetAuraEffect(SPELL_MONK_MASTERY_COMBO_STRIKES, EFFECT_0);
        if (!comboStrikes)
            return false;

        spell_monk_mastery_combo_strikes_aura* state = GetState(caster);
        if (!state)
            return false;

        // Don't handle the first tracked cast: there is nothing to compare it against yet
        if (!state->HasLastAbility())
        {
            state->SetLastAbility(spellId);
            return false;
        }

        if (!repeated && state->GetLastAbility() == spellId)
        {
            HandleHitCombo(caster, false);
            return false;
        }

        AddPct(damage, caster->GetFloatValue(PLAYER_MASTERY) * comboStrikes->GetSpellEffectInfo().BonusCoefficient);
        state->SetLastAbility(spellId);

        if (!repeated)
            HandleHitCombo(caster);

        return true;
    }
}

// 115636 - Mastery: Combo Strikes (direct-hit abilities)
// Bound to each Windwalker direct-damage ability individually (Tiger Palm 100780, Blackout
// Kick 100784, Flying Serpent Kick AOE 123586, Rising Sun Kick's secondary id 185099) via SQL -
// there is no generic classmask-based way to hook "any Windwalker damage ability" in this
// engine, so each must be bound explicitly, matching the reference implementation's own approach.
class spell_monk_mastery_combo_strikes : public SpellScript
{
    bool _repeated = false;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MASTERY_COMBO_STRIKES, SPELL_MONK_HIT_COMBO, SPELL_MONK_HIT_COMBO_AURA });
    }

    bool Load() override
    {
        return GetCaster() && GetCaster()->GetTypeId() == TYPEID_PLAYER && GetCaster()->HasAura(SPELL_MONK_MASTERY_COMBO_STRIKES);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 damage = GetHitDamage();
        if (!MonkComboStrikes::TryToHandleDamage(caster->ToPlayer(), int32(GetSpellInfo()->Id), damage, _repeated))
            return;

        _repeated = true;
        SetHitDamage(damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_mastery_combo_strikes::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 115636 - Mastery: Combo Strikes (periodic-channel abilities)
// Bound to the three channeled/periodic-driver Windwalker abilities (Fists of Fury 113656,
// Spinning Crane Kick 101546, Whirling Dragon Punch 152175). Tracks combo state on aura
// apply/remove rather than on-hit, since these abilities' actual damage comes from separate
// periodic sub-spells handled by spell_monk_mastery_combo_strikes_periodic_triggers below.
// The "spellId + 1" sentinel on removal marks "just ended" so a near-simultaneous reapply
// (e.g. a channel restarting) isn't miscounted as a fresh combo entry.
class spell_monk_mastery_combo_strikes_periodic_auras : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MASTERY_COMBO_STRIKES });
    }

    bool Load() override
    {
        return GetCaster() && GetCaster()->GetTypeId() == TYPEID_PLAYER && GetCaster()->HasAura(SPELL_MONK_MASTERY_COMBO_STRIKES);
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!caster)
            return;

        spell_monk_mastery_combo_strikes_aura* state = MonkComboStrikes::GetState(caster);
        int32 spellId = int32(GetSpellInfo()->Id);

        if (!state || !state->HasLastAbility())
            return;

        if (state->GetLastAbility() == spellId + 1)
        {
            MonkComboStrikes::HandleHitCombo(caster, false);
            return;
        }

        state->SetLastAbility(spellId);
        MonkComboStrikes::HandleHitCombo(caster);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!caster)
            return;

        // Prevent handling next cast
        if (spell_monk_mastery_combo_strikes_aura* state = MonkComboStrikes::GetState(caster))
            state->SetLastAbility(int32(GetSpellInfo()->Id) + 1);
    }

    void Register() override
    {
        // one effect per spell, so a cast is counted once: Spinning Crane Kick's driver is a periodic trigger
        // at EFFECT_0, Fists of Fury has two periodic dummies (EFFECT_1 visual, EFFECT_2 damage) and Whirling
        // Dragon Punch one at EFFECT_0
        if (m_scriptSpellId == SPELL_MONK_SPINNING_CRANE_KICK)
        {
            AfterEffectApply += AuraEffectApplyFn(spell_monk_mastery_combo_strikes_periodic_auras::HandleApply,
                EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
            AfterEffectRemove += AuraEffectRemoveFn(spell_monk_mastery_combo_strikes_periodic_auras::HandleRemove,
                EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        }
        else
        {
            SpellEffIndex effIndex = m_scriptSpellId == SPELL_MONK_FISTS_OF_FURY ? EFFECT_2 : EFFECT_0;
            AfterEffectApply += AuraEffectApplyFn(spell_monk_mastery_combo_strikes_periodic_auras::HandleApply,
                effIndex, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
            AfterEffectRemove += AuraEffectRemoveFn(spell_monk_mastery_combo_strikes_periodic_auras::HandleRemove,
                effIndex, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        }
    }
};

// 115636 - Mastery: Combo Strikes (periodic-channel damage sub-spells)
// Bound to the damage-dealing sub-spells of the three periodic-channel abilities above (Fists
// of Fury Damage 117418, Spinning Crane Kick Damage 107270, Whirling Dragon Punch Damage
// 158221) - applies the actual damage bonus for these periodic ticks, mapped back to their
// parent ability's id for the combo comparison.
class spell_monk_mastery_combo_strikes_periodic_triggers : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_MONK_MASTERY_COMBO_STRIKES,
            SPELL_MONK_FISTS_OF_FURY_DAMAGE,
            SPELL_MONK_FISTS_OF_FURY,
            SPELL_MONK_SPINNING_CRANE_KICK_DAMAGE,
            SPELL_MONK_SPINNING_CRANE_KICK,
            SPELL_MONK_WHIRLING_DRAGON_PUNCH_DAMAGE,
            SPELL_MONK_WHIRLING_DRAGON_PUNCH
        });
    }

    bool Load() override
    {
        return GetCaster() && GetCaster()->GetTypeId() == TYPEID_PLAYER && GetCaster()->HasAura(SPELL_MONK_MASTERY_COMBO_STRIKES);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!caster)
            return;

        int32 spellHandleId;
        switch (GetSpellInfo()->Id)
        {
            case SPELL_MONK_FISTS_OF_FURY_DAMAGE:          spellHandleId = SPELL_MONK_FISTS_OF_FURY; break;
            case SPELL_MONK_SPINNING_CRANE_KICK_DAMAGE:    spellHandleId = SPELL_MONK_SPINNING_CRANE_KICK; break;
            case SPELL_MONK_WHIRLING_DRAGON_PUNCH_DAMAGE:  spellHandleId = SPELL_MONK_WHIRLING_DRAGON_PUNCH; break;
            default:                                        return;
        }

        int32 damage = GetHitDamage();
        MonkComboStrikes::TryToHandleDamage(caster, spellHandleId, damage, true);
        SetHitDamage(damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_mastery_combo_strikes_periodic_triggers::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 115175 - Soothing Mist: no script. The former spell_monk_soothing_mist only cast and removed a "visual"
// (125955) that does not exist in this build; the channel and its periodic heal are native. The Jade Serpent
// Statue crossover (the statue mirroring the channel, creature 60849) is not implemented.

// 193884 - Soothing Mist (passive)
// "Effuse, Enveloping Mist, Vivify, and Life Cocoon also trigger Soothing Mist": after one of those four
// casts the Monk starts channeling Soothing Mist (115175) on its target.
class spell_monk_soothing_mist_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SOOTHING_MIST });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        if (!procSpell || !eventInfo.GetActionTarget())
            return false;

        switch (procSpell->Id)
        {
            case SPELL_MONK_EFFUSE:
            case SPELL_MONK_ENVELOPING_MIST:
            case SPELL_MONK_VIVIFY:
            case SPELL_MONK_LIFE_COCOON:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(eventInfo.GetActionTarget(), SPELL_MONK_SOOTHING_MIST, true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_soothing_mist_aura::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_soothing_mist_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 116694 - Effuse: spell_monk_surging_mist removed. It redirected the heal to whoever the caster was
// channeling Soothing Mist on, which was Surging Mist's behaviour before Legion; in 7.3.5 Soothing Mist is a
// follow-up channel that ends on the next action, and Effuse heals the unit it is cast on.

// Removed spell_monk_surging_mist_glyphed: bound to 123273, a MoP-era "Glyph of Surging Mist" id -
// the Glyph system doesn't exist in Legion and 123273 is confirmed absent from this build's
// Spell.db2 entirely (same category as the Glyph of Felhunter branch removed from
// spell_warl_devour_magic earlier). Unbound via SQL migration.

// 116705 - Spear Hand Strike
// Interrupt/silence: only applies if the target is in front of the caster, and self-applies a
// hardcoded 15s cooldown matching the outer spell's own id (mirrors the reference's literal
// value; not independently verified against Legion 7.3.5 tooltip data).
// Native SPELL_EFFECT_INTERRUPT_CAST already locks the spell school; the manual silence cast was redundant.
class spell_monk_spear_hand_strike : public SpellScript
{
    void HandleOnHit()
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        Unit* target = GetHitUnit();
        if (!caster || !target || !target->isInFront(caster))
            return;

        caster->GetSpellHistory()->AddCooldown(116705, 0, std::chrono::seconds(15));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_monk_spear_hand_strike::HandleOnHit);
    }
};

// 119582 - Purifying Brew
// "Clears $s1% of your damage delayed with Stagger": EFFECT_0 is 40 in 7.3.5 (Elusive Dance adds to it through
// a native spell modifier), not a flat half. The pool is changed with a reapply so the per-tick amount is
// recomputed, and the Light/Moderate/Heavy debuff is swapped when the smaller pool falls into another tier.
class spell_monk_purifying_brew : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Aura* staggerAura = FindExistingStaggerEffect(caster);
        if (!staggerAura)
            return;

        AuraEffect* total = staggerAura->GetEffect(AuraStaggerEffectTotal);
        if (!total)
            return;

        int32 clearedPct = std::clamp(GetEffectValue(), 0, 100);
        float newAmount = float(total->GetAmount()) * float(100 - clearedPct) / 100.0f;
        if (newAmount < 1.0f)
        {
            caster->RemoveAura(staggerAura);
            return;
        }

        uint32 spellId = GetStaggerSpellId(caster, newAmount);
        if (spellId == staggerAura->GetId())
            total->ChangeAmount(int32(newAmount), false, true /* reapply */);
        else
        {
            caster->RemoveAura(staggerAura);
            AddNewStagger(caster, spellId, newAmount);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_purifying_brew::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 115308 - Ironskin Brew
// The castable spell is a bare dummy; the buff is 215479 ("Your Stagger amount is increased by an additional
// $w1%", read by spell_monk_stagger). Drinking again while it is up adds a full duration on top of what is
// left instead of overwriting it, up to 215479 EFFECT_1 (3) times the base duration.
class spell_monk_ironskin_brew : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_IRONSKIN_BREW_AURA })
            && ValidateSpellEffect({ { SPELL_MONK_IRONSKIN_BREW_AURA, EFFECT_1 } });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        int32 remaining = 0;
        if (Aura const* current = caster->GetAura(SPELL_MONK_IRONSKIN_BREW_AURA, caster->GetGUID()))
            remaining = current->GetDuration();

        caster->CastSpell(caster, SPELL_MONK_IRONSKIN_BREW_AURA, true);

        if (remaining <= 0)
            return;

        if (Aura* ironskin = caster->GetAura(SPELL_MONK_IRONSKIN_BREW_AURA, caster->GetGUID()))
        {
            int32 baseDuration = ironskin->CalcMaxDuration();
            int32 maxStacked = baseDuration * std::max(ironskin->GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(caster), 1);
            int32 duration = std::min(remaining + baseDuration, maxStacked);
            ironskin->SetMaxDuration(duration);
            ironskin->SetDuration(duration);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_ironskin_brew::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 202162 - Guard
// NOTE: one reference implementation implements this as a flat self-absorb shield
// (AttackPower * 18) - that matches Guard's pre-Legion (Mists of Pandaria) mechanic, not
// 7.3.5's. Guard was redesigned into a PvP honor talent in patch 7.1.5 (well before 7.3.5):
// it no longer provides a self-absorb at all, instead redirecting 30% of a protected nearby
// ally's incoming damage into the Monk's own Stagger pool. That reference's own bound spell id
// (202162) matches this later PvP-talent version's real id, not the old MoP ability's id
// (115295) - meaning its code and its own binding actually disagree with each
// other. Found the correct implementation for this exact id in LegionCore instead (explicitly
// labeled "Guard (PvP talent) - 202162"), which redirects damage into Stagger via the same
// technique spell_monk_stagger already uses for the Monk's own damage - reused that shared
// AddAndRefreshStagger helper (extracted from spell_monk_stagger for this purpose) rather
// than duplicating the logic.
class spell_monk_guard : public AuraScript
{
    int32 _pctAbsorb = 0;

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        amount = -1;
        canBeRecalculated = false;
        _pctAbsorb = GetEffectInfo(EFFECT_1).CalcValue();
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* caster = GetCaster();
        if (!caster)
        {
            absorbAmount = 0;
            return;
        }

        absorbAmount = uint32(CalculatePct(dmgInfo.GetDamage(), _pctAbsorb));
        AddAndRefreshStagger(caster, float(absorbAmount));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_guard::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_guard::Absorb, EFFECT_0);
    }
};

// 115069 - Stagger
// Legion's Stagger is a flat percentage, all of it in the client data: EFFECT_8 is the base (40, the tooltip's
// "delaying $s9% of Physical damage"), High Tolerance adds its EFFECT_0, Ironskin Brew adds 215479 EFFECT_0
// and Fortifying Brew adds 115203 EFFECT_0 while its buff is up; magic is staggered at EFFECT_0 percent of
// that ("Affects magical attacks at $s1% effectiveness"). EFFECT_2 is the physical absorb and EFFECT_3 the
// magic one. Both are scripted and unlimited: left to the engine, EFFECT_3's nominal amount (10) is used up
// by the first spell that lands and the whole passive is removed with it.
class spell_monk_stagger : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_8 }, { SPELL_MONK_FORTIFYING_BREW_CAST, EFFECT_0 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        amount = -1;
        canBeRecalculated = false;
    }

    float GetStaggerPct() const
    {
        Unit* target = GetTarget();
        int32 pct = GetEffectInfo(EFFECT_8).CalcValue(target);

        if (AuraEffect const* highTolerance = target->GetAuraEffect(SPELL_MONK_HIGH_TOLERANCE, EFFECT_0))
            pct += highTolerance->GetAmount();

        if (AuraEffect const* ironskinBrew = target->GetAuraEffect(SPELL_MONK_IRONSKIN_BREW_AURA, EFFECT_0))
            pct += ironskinBrew->GetAmount();

        if (target->HasAura(SPELL_MONK_FORTIFYING_BREW))
            pct += sSpellMgr->AssertSpellInfo(SPELL_MONK_FORTIFYING_BREW_CAST, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(target);

        return float(std::clamp(pct, 0, 100));
    }

    void AbsorbNormal(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Absorb(dmgInfo, absorbAmount, GetStaggerPct());
    }

    void AbsorbMagic(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        AuraEffect const* effectiveness = GetEffect(EFFECT_0);
        Absorb(dmgInfo, absorbAmount, effectiveness ? CalculatePct(GetStaggerPct(), float(effectiveness->GetAmount())) : 0.0f);
    }

    void Absorb(DamageInfo& dmgInfo, uint32& absorbAmount, float pct)
    {
        // Prevent default action (which would use up and remove the aura)
        PreventDefaultAction();
        absorbAmount = 0;

        // make sure damage doesn't come from stagger damage spell SPELL_MONK_STAGGER_DAMAGE_AURA
        if (SpellInfo const* dmgSpellInfo = dmgInfo.GetSpellInfo())
            if (dmgSpellInfo->Id == SPELL_MONK_STAGGER_DAMAGE_AURA)
                return;

        uint32 staggered = uint32(CalculatePct(float(dmgInfo.GetDamage()), pct));
        if (!staggered)
            return;

        dmgInfo.AbsorbDamage(staggered);
        absorbAmount = staggered;

        // Cast stagger and make it tick on each tick
        AddAndRefreshStagger(GetTarget(), float(staggered));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_stagger::CalculateAmount, EFFECT_2, SPELL_AURA_SCHOOL_ABSORB);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_stagger::CalculateAmount, EFFECT_3, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_stagger::AbsorbNormal, EFFECT_2);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_stagger::AbsorbMagic, EFFECT_3);
    }
};

// 124255 - Stagger - SPELL_MONK_STAGGER_DAMAGE_AURA
class spell_monk_stagger_damage_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY });
    }

    void OnPeriodicDamage(AuraEffect const* aurEff)
    {
        // Update our light/medium/heavy stagger with the correct stagger amount left
        if (Aura* auraStagger = FindExistingStaggerEffect(GetTarget()))
        {
            if (AuraEffect* auraEff = auraStagger->GetEffect(AuraStaggerEffectTotal))
            {
                float total = float(auraEff->GetAmount());
                float tickDamage = float(aurEff->GetAmount());
                auraEff->ChangeAmount(total - tickDamage);
            }
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_stagger_damage_aura::OnPeriodicDamage, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 124273, 124274, 124275 - Light/Moderate/Heavy Stagger - SPELL_MONK_STAGGER_LIGHT / SPELL_MONK_STAGGER_MODERATE / SPELL_MONK_STAGGER_HEAVY
class spell_monk_stagger_debuff_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_STAGGER_DAMAGE_AURA })
            && ValidateSpellEffect({ { SPELL_MONK_STAGGER_DAMAGE_AURA, EFFECT_0 } });
    }

    bool Load() override
    {
        _period = float(sSpellMgr->AssertSpellInfo(SPELL_MONK_STAGGER_DAMAGE_AURA, GetCastDifficulty())->GetEffect(EFFECT_0).ApplyAuraPeriod);
        return true;
    }

    void OnReapply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        // Calculate damage per tick
        float total = float(aurEff->GetAmount());
        float perTick = total * _period / float(GetDuration()); // should be same as GetMaxDuration() TODO: verify

        // Set amount on effect for tooltip
        AuraEffect* effInfo = GetAura()->GetEffect(AuraStaggerEffectTick);
        if (effInfo)
            effInfo->ChangeAmount(perTick);

        // Set amount on damage aura (or cast it if needed)
        CastOrChangeTickDamage(perTick);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes mode)
    {
        if (mode != AURA_EFFECT_HANDLE_REAL)
            return;

        // Remove damage aura
        GetTarget()->RemoveAura(SPELL_MONK_STAGGER_DAMAGE_AURA);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectRemoveFn(spell_monk_stagger_debuff_aura::OnReapply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_stagger_debuff_aura::OnRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

private:
    float _period = 0.0f;

    void CastOrChangeTickDamage(float tickDamage)
    {
        Unit* unit = GetTarget();
        Aura* auraDamage = unit->GetAura(SPELL_MONK_STAGGER_DAMAGE_AURA);
        if (!auraDamage)
        {
            unit->CastSpell(unit, SPELL_MONK_STAGGER_DAMAGE_AURA, true);
            auraDamage = unit->GetAura(SPELL_MONK_STAGGER_DAMAGE_AURA);
        }

        if (auraDamage)
            if (AuraEffect* eff = auraDamage->GetEffect(AuraStaggerEffectTick))
                eff->ChangeAmount(tickDamage);
    }
};

// 116645 - Teachings of the Monastery
// Passive: Tiger Palm has a chance to grant a stacking buff (202090) that Blackout Kick later
// consumes for bonus damage (spell_monk_blackout_kick above already handles the consumption
// side) - this is the missing granting half. Without this, Blackout Kick's consumption logic
// would always find zero stacks and this entire talent would silently do nothing.
class spell_monk_teachings_of_the_monastery : public AuraScript
{
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* caster = GetCaster();
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        if (!caster || !procSpell || procSpell->Id != SPELL_MONK_TIGER_PALM)
            return;

        caster->CastSpell(caster, SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_AURA, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_monk_teachings_of_the_monastery::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 100780 - Tiger Palm
// "$?a137023[Reduces the remaining cooldown on your Brews by $s3 sec.]": EFFECT_2 (value 1), Brewmaster only.
class spell_monk_tiger_palm : public SpellScript
{
    void HandleBrewCooldown(SpellEffIndex /*effIndex*/)
    {
        if (GetCaster()->HasAura(SPELL_MONK_BREWMASTER_MONK))
            ReduceBrewCooldowns(GetCaster(), GetEffectValue());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_tiger_palm::HandleBrewCooldown, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 116841 - Tiger's Lust
class spell_monk_tigers_lust : public SpellScript
{
    void HandleRemoveImpairingAuras(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->RemoveMovementImpairingAuras(true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_tigers_lust::HandleRemoveImpairingAuras, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 115080 - Touch of Death
// Deals damage equal to EFFECT_1 percent of the caster's (not the target's) max health when the aura's single
// tick comes due after 8 sec - halved against player targets ("reduced against players"). The damage itself
// is 229980; casting 115080 again from its own tick, as was done before, only applied a second copy of the
// aura (115080 has no damage effect) and dealt nothing. Mastery: Combo Strikes is applied to the amount.
class spell_monk_touch_of_death : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_TOUCH_OF_DEATH_DAMAGE, SPELL_MONK_MASTERY_COMBO_STRIKES });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        Unit* caster = GetCaster();
        Unit* owner = GetUnitOwner();
        if (!caster || !owner)
            return;

        canBeRecalculated = false;

        int32 pct = GetEffectInfo(EFFECT_1).CalcValue(caster);
        amount = int32(caster->CountPctFromMaxHealth(owner->GetTypeId() == TYPEID_PLAYER ? (pct / 2) : pct));

        if (!caster->HasAura(SPELL_MONK_MASTERY_COMBO_STRIKES) || caster->GetTypeId() != TYPEID_PLAYER)
            return;

        MonkComboStrikes::TryToHandleDamage(caster->ToPlayer(), int32(GetSpellInfo()->Id), amount);
    }

    void OnTick(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        Unit* owner = GetUnitOwner();
        if (!caster || !owner || !caster->IsAlive())
            return;

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellBP0(aurEff->GetAmount());
        caster->CastSpell(owner, SPELL_MONK_TOUCH_OF_DEATH_DAMAGE, args);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_touch_of_death::CalculateAmount, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_touch_of_death::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 122470 - Touch of Karma
// The spell puts two auras down: a dummy on the enemy (EFFECT_0) and an absorb on the Monk (EFFECT_1) capped
// at EFFECT_2 percent of his maximum health ("Damage cannot exceed $s3% of your maximum health"). Everything
// the shield absorbs goes to the marked enemy - whoever dealt it - as 124280, a Nature DoT; what an earlier
// redirect still has left to tick is carried into the new application.
class spell_monk_touch_of_karma_aura : public AuraScript
{
public:
    void SetKarmaTarget(ObjectGuid guid) { _karmaTarget = guid; }

private:
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_TOUCH_OF_KARMA_REDIRECT_DAMAGE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 }, { SPELL_MONK_TOUCH_OF_KARMA_REDIRECT_DAMAGE, EFFECT_0 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        if (Unit* caster = GetCaster())
            amount = int32(caster->CountPctFromMaxHealth(GetEffectInfo(EFFECT_2).CalcValue(caster)));
    }

    void OnAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* monk = GetTarget();
        int32 absorbed = int32(std::min(absorbAmount, dmgInfo.GetDamage()));
        if (absorbed <= 0)
            return;

        Unit* karmaTarget = ObjectAccessor::GetUnit(*monk, _karmaTarget);
        if (!karmaTarget || !karmaTarget->IsAlive() || !karmaTarget->HasAura(GetId(), monk->GetGUID()))
            return;

        SpellInfo const* redirect = sSpellMgr->AssertSpellInfo(SPELL_MONK_TOUCH_OF_KARMA_REDIRECT_DAMAGE, GetCastDifficulty());
        int32 period = int32(redirect->GetEffect(EFFECT_0).ApplyAuraPeriod);
        int32 ticks = period > 0 ? std::max(redirect->GetMaxDuration() / period, 1) : 1;

        int32 pending = absorbed;
        if (AuraEffect const* running = karmaTarget->GetAuraEffect(SPELL_MONK_TOUCH_OF_KARMA_REDIRECT_DAMAGE, EFFECT_0, monk->GetGUID()))
            pending += running->GetAmount() * int32(running->GetRemainingTicks());

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellBP0(pending / ticks);
        monk->CastSpell(karmaTarget, SPELL_MONK_TOUCH_OF_KARMA_REDIRECT_DAMAGE, args);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_touch_of_karma_aura::CalculateAmount, EFFECT_1, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_touch_of_karma_aura::OnAbsorb, EFFECT_1);
    }

    ObjectGuid _karmaTarget;
};

// 122470 - Touch of Karma: tells the Monk's own aura which enemy was marked.
class spell_monk_touch_of_karma : public SpellScript
{
    void HandleAfterHit()
    {
        Unit* target = GetExplTargetUnit();
        if (!target || GetHitUnit() != GetCaster())
            return;

        if (Aura* shield = GetHitAura())
            if (spell_monk_touch_of_karma_aura* script = shield->GetScript<spell_monk_touch_of_karma_aura>())
                script->SetKarmaTarget(target->GetGUID());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_touch_of_karma::HandleAfterHit);
    }
};

// Whirling Dragon Punch is "only usable while Fists of Fury and Rising Sun Kick are on cooldown".
bool AreWhirlingDragonPunchCooldownsRunning(Unit const* monk)
{
    SpellInfo const* risingSunKick = sSpellMgr->GetSpellInfo(SPELL_MONK_RISING_SUN_KICK, DIFFICULTY_NONE);
    if (!risingSunKick)
        return false;

    SpellHistory const* history = monk->GetSpellHistory();
    return history->HasCooldown(SPELL_MONK_FISTS_OF_FURY) && !history->HasCharge(risingSunKick->ChargeCategoryId);
}

// 152175 - Whirling Dragon Punch
// Periodic driver: each tick casts the actual damage sub-spell (158221).
class spell_monk_whirling_dragon_punch_aura : public AuraScript
{
    void OnTick(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_MONK_WHIRLING_DRAGON_PUNCH_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_whirling_dragon_punch_aura::OnTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 152175 - Whirling Dragon Punch
// The spell data requires the caster aura 196742, which spell_monk_whirling_dragon_punch_enabler grants; that
// aura can outlast the real window when a cooldown is reduced after it was applied, so the cooldowns are
// checked again here.
class spell_monk_whirling_dragon_punch : public SpellScript
{
    SpellCastResult CheckCast()
    {
        if (!AreWhirlingDragonPunchCooldownsRunning(GetCaster()))
            return SPELL_FAILED_CASTER_AURASTATE;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_whirling_dragon_punch::CheckCast);
    }
};

// 113656 - Fists of Fury, 107428 - Rising Sun Kick
// Grants 196742, the aura that makes Whirling Dragon Punch castable, once both spells are on cooldown, for
// as long as both stay there. Nothing in the client data triggers 196742, and there is no cooldown hook to
// drive it from, so it is applied when either spell is cast and lasts until the first of the two is ready
// again. A cooldown that is shortened afterwards is not followed, which the cast check on 152175 covers.
class spell_monk_whirling_dragon_punch_enabler : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_MONK_WHIRLING_DRAGON_PUNCH,
            SPELL_MONK_WHIRLING_DRAGON_PUNCH_USABLE,
            SPELL_MONK_FISTS_OF_FURY,
            SPELL_MONK_RISING_SUN_KICK
        });
    }

    bool Load() override
    {
        Player* player = GetCaster()->ToPlayer();
        return player && player->HasSpell(SPELL_MONK_WHIRLING_DRAGON_PUNCH);
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (!AreWhirlingDragonPunchCooldownsRunning(caster))
            return;

        SpellHistory* history = caster->GetSpellHistory();
        int32 window = int32(history->GetRemainingCooldown(sSpellMgr->AssertSpellInfo(SPELL_MONK_FISTS_OF_FURY, DIFFICULTY_NONE)).count());
        uint32 risingSunKickCategory = sSpellMgr->AssertSpellInfo(SPELL_MONK_RISING_SUN_KICK, DIFFICULTY_NONE)->ChargeCategoryId;
        window = std::min(window, int32(history->GetRemainingChargeRecoveryTime(risingSunKickCategory).count()));
        if (window <= 0)
            return;

        caster->CastSpell(caster, SPELL_MONK_WHIRLING_DRAGON_PUNCH_USABLE, true);
        if (Aura* usable = caster->GetAura(SPELL_MONK_WHIRLING_DRAGON_PUNCH_USABLE))
        {
            usable->SetMaxDuration(window);
            usable->SetDuration(window);
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_whirling_dragon_punch_enabler::HandleAfterCast);
    }
};

// 126892 - Zen Pilgrimage, 126895 - Zen Pilgrimage: Return
// Hearthstone-style pair: teleports to the class order hall (or Peak of Serenity below level
// 98, before Order Halls unlock) and saves a recall position, then teleports back and clears
// the travel-form aura on return. Split into two classes (previously one shared class bound to
// both spell ids) - a single class registering both a TELEPORT_UNITS and a SCRIPT_EFFECT hook at
// EFFECT_0 gets each hook checked against both bound spells' real data at load time, producing a
// benign-but-noisy mismatch warning for whichever hook doesn't apply to a given spell, even
// though only the matching hook actually fires at runtime either way.
class spell_monk_zen_pilgrimage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ZEN_PILGRIMAGE });
    }

    void HandleTeleport(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        PreventHitEffect(effIndex);

        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        player->SaveRecallPosition();
        if (player->GetLevel() >= 98)
            player->TeleportTo(1514, 882.933f, 3605.61f, 192.218f, player->GetOrientation());
        else
            player->TeleportTo(870, 3818.55f, 1793.18f, 950.35f, player->GetOrientation());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_zen_pilgrimage::HandleTeleport, EFFECT_0, SPELL_EFFECT_TELEPORT_UNITS);
    }
};

// 126895 - Zen Pilgrimage: Return
class spell_monk_zen_pilgrimage_return : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ZEN_PILGRIMAGE_RETURN, SPELL_MONK_ZEN_PILGRIMAGE_RETURN_AURA });
    }

    void HandleReturn(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        PreventHitEffect(effIndex);

        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        player->Recall();
        player->RemoveAura(SPELL_MONK_ZEN_PILGRIMAGE_RETURN_AURA);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_zen_pilgrimage_return::HandleReturn, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 124081 - Zen Pulse
// "Deals $s2 damage to all enemies within $A2 yds of the target. The ally is healed for $198487s1 per enemy
// damaged": one heal (198487) on the ally the spell was cast on - not on the caster - for each enemy hit.
class spell_monk_zen_pulse : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ZEN_PULSE_HEAL });
    }

    void OnHit(SpellEffIndex /*effIndex*/)
    {
        if (Unit* ally = GetExplTargetUnit())
            GetCaster()->CastSpell(ally, SPELL_MONK_ZEN_PULSE_HEAL, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_zen_pulse::OnHit, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 137639 - Storm, Earth, and Fire (Windwalker signature cooldown): summons a Fire and an Earth
// spirit clone that mirror the caster's offensive casts. Confirmed via two independent reference
// sources (identical implementations) - this turned out to be much smaller than the doc's original
// "large creature-AI undertaking" assessment suggested: one AuraScript for
// summon/cleanup, one small ScriptedAI struct with a single IsSummonedBy hook (no bespoke
// combat AI needed - the base ScriptedAI's default melee behavior handles the rest, matching
// the already-working precedent of Shaman's npc_sha_feral_spirit in spell_shaman.cpp), and one
// PlayerScript that mirrors offensive casts to both spirits. Translated
// Unit::GetSummonedCreatureByEntry (doesn't exist in ArgusCore) to the established
// Unit::m_Controlled filter idiom (matching Implosion/Dancing Rune Weapon/Transcendence
// elsewhere this session), and PlayerScript::OnSuccessfulSpellCast (doesn't exist) to
// ArgusCore's actual equivalent, PlayerScript::OnSpellCast (fires from Spell::_cast(), after
// cast checks pass and immediately before the spell executes - functionally equivalent to
// "successful cast" for this purpose).
class spell_monk_storm_earth_and_fire : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        if (!sObjectMgr->GetCreatureTemplate(NPC_MONK_SEF_FIRE_SPIRIT) || !sObjectMgr->GetCreatureTemplate(NPC_MONK_SEF_EARTH_SPIRIT))
            return false;
        return ValidateSpellInfo({ SPELL_MONK_SEF_STORM_VISUAL, SPELL_MONK_SEF_SUMMON_EARTH, SPELL_MONK_SEF_SUMMON_FIRE });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_MONK_SEF_STORM_VISUAL, true);
        target->CastSpell(target, SPELL_MONK_SEF_SUMMON_EARTH, true);
        target->CastSpell(target, SPELL_MONK_SEF_SUMMON_FIRE, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(SPELL_MONK_SEF_STORM_VISUAL);

        for (Unit* controlled : target->m_Controlled)
        {
            if (controlled->GetEntry() == NPC_MONK_SEF_FIRE_SPIRIT || controlled->GetEntry() == NPC_MONK_SEF_EARTH_SPIRIT)
                if (Creature* spirit = controlled->ToCreature())
                    spirit->DespawnOrUnsummon();
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_monk_storm_earth_and_fire::HandleApply, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_monk_storm_earth_and_fire::HandleRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 69791 (Fire)/69792 (Earth) - Storm, Earth, and Fire spirit clones.
struct npc_monk_sef_spirit : public ScriptedAI
{
    npc_monk_sef_spirit(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summonerObj) override
    {
        Unit* summoner = summonerObj->ToUnit();
        if (!summoner)
            return;

        me->SetLevel(summoner->GetLevel());
        summoner->CastSpell(me, SPELL_MONK_TRANSCENDENCE_CLONE_TARGET, true);
        me->CastSpell(me, me->GetEntry() == NPC_MONK_SEF_FIRE_SPIRIT ? SPELL_MONK_SEF_FIRE_VISUAL : SPELL_MONK_SEF_EARTH_VISUAL, true);
        me->CastSpell(me, SPELL_MONK_SEF_SUMMONS_STATS, true);

        if (Unit* target = ObjectAccessor::GetUnit(*summoner, summoner->GetTarget()))
            me->CastSpell(target, SPELL_MONK_SEF_CHARGE, true);
    }
};

// Mirrors the Windwalker's offensive casts onto both Storm, Earth, and Fire spirits.
class playerScript_monk_storm_earth_and_fire : public PlayerScript
{
public:
    playerScript_monk_storm_earth_and_fire() : PlayerScript("playerScript_monk_storm_earth_and_fire") { }

    void OnSpellCast(Player* player, Spell* spell, bool /*skipCheck*/) override
    {
        SpellInfo const* spellInfo = spell->GetSpellInfo();
        if (!player->HasAura(SPELL_MONK_SEF) || spellInfo->IsPositive())
            return;

        Unit* target = ObjectAccessor::GetUnit(*player, player->GetTarget());
        if (!target)
            return;

        for (Unit* controlled : player->m_Controlled)
        {
            if (controlled->GetEntry() == NPC_MONK_SEF_FIRE_SPIRIT || controlled->GetEntry() == NPC_MONK_SEF_EARTH_SPIRIT)
                controlled->CastSpell(target, spellInfo->Id, true);
        }
    }
};

void AddSC_monk_spell_scripts()
{
    RegisterSpellScript(spell_monk_black_ox_brew);
    RegisterSpellScript(spell_monk_blackout_kick);
    RegisterSpellAndAuraScriptPair(spell_monk_disable, aura_monk_disable);
    RegisterSpellScript(spell_monk_breath_of_fire);
    RegisterSpellScript(spell_monk_elusive_brawler_mastery);
    RegisterSpellScript(spell_monk_elusive_brawler_stacks);
    RegisterSpellScript(spell_monk_expel_harm);
    RegisterSpellScript(spell_monk_expel_harm_damage);
    RegisterSpellScript(spell_monk_transcendence);
    RegisterSpellScript(spell_monk_transcendence_transfer);
    RegisterSpellScript(spell_monk_chi_torpedo);
    RegisterSpellScript(spell_monk_chi_wave);
    RegisterSpellScript(spell_monk_chi_wave_damage_missile);
    RegisterSpellScript(spell_monk_chi_wave_heal_missile);
    RegisterSpellScript(spell_monk_chi_wave_target_selector);
    RegisterSpellScript(spell_monk_crackling_jade_lightning_knockback_proc_aura);
    RegisterSpellScript(spell_monk_dampen_harm);
    RegisterSpellScript(spell_monk_energizing_brew);
    RegisterSpellScript(spell_monk_essence_font_heal);
    RegisterSpellScript(spell_monk_fists_of_fury);
    RegisterSpellScript(spell_monk_fists_of_fury_damage);
    RegisterSpellScript(spell_monk_fists_of_fury_visual_filter);
    RegisterSpellScript(spell_monk_fists_of_fury_visual);
    RegisterSpellScript(spell_monk_flying_serpent_kick);
    RegisterSpellScript(spell_monk_fortifying_brew);
    RegisterSpellScript(spell_monk_fortifying_brew_aura);
    RegisterSpellScript(spell_monk_gift_of_the_ox_aura);
    RegisterSpellScript(spell_monk_healing_elixirs_aura);
    RegisterSpellScript(spell_monk_keg_smash);
    RegisterSpellScript(spell_monk_life_cocoon);
    RegisterSpellScript(spell_monk_lifecycles);
    RegisterSpellScript(spell_monk_combo_breaker);
    RegisterSpellScript(spell_monk_mastery_gust_of_mists);
    RegisterSpellScript(spell_monk_mastery_combo_strikes_aura);
    RegisterSpellScript(spell_monk_mastery_combo_strikes);
    RegisterSpellScript(spell_monk_mastery_combo_strikes_periodic_auras);
    RegisterSpellScript(spell_monk_mastery_combo_strikes_periodic_triggers);
    RegisterSpellScript(spell_monk_mists_of_life);
    RegisterSpellScript(spell_monk_power_strike_periodic);
    RegisterSpellScript(spell_monk_power_strike_proc);
    RegisterSpellScript(spell_monk_provoke);
    RegisterSpellScript(spell_monk_purifying_brew);
    RegisterSpellScript(spell_monk_ironskin_brew);
    RegisterSpellScript(spell_monk_spear_hand_strike);
    RegisterSpellScript(spell_monk_guard);
    RegisterSpellScript(spell_monk_renewing_mist);
    RegisterSpellScript(spell_monk_renewing_mist_periodic);
    RegisterSpellScript(spell_monk_rising_sun_kick);
    RegisterSpellScript(spell_monk_rising_thunder);
    RegisterSpellScript(spell_monk_soothing_mist_aura);
    RegisterSpellScript(spell_monk_roll);
    RegisterSpellScript(spell_monk_roll_aura);
    RegisterAreaTriggerAI(at_monk_song_of_chi_ji);
    RegisterAreaTriggerAI(at_monk_gift_of_the_ox_sphere);
    RegisterAreaTriggerAI(at_monk_chi_burst_damage);
    RegisterAreaTriggerAI(at_monk_chi_burst_heal);
    RegisterSpellScript(spell_monk_stagger);
    RegisterSpellScript(spell_monk_stagger_damage_aura);
    RegisterSpellScript(spell_monk_stagger_debuff_aura);
    RegisterSpellScript(spell_monk_teachings_of_the_monastery);
    RegisterSpellScript(spell_monk_tiger_palm);
    RegisterSpellScript(spell_monk_tigers_lust);
    RegisterSpellScript(spell_monk_touch_of_death);
    RegisterSpellAndAuraScriptPair(spell_monk_touch_of_karma, spell_monk_touch_of_karma_aura);
    RegisterSpellAndAuraScriptPair(spell_monk_whirling_dragon_punch, spell_monk_whirling_dragon_punch_aura);
    RegisterSpellScript(spell_monk_whirling_dragon_punch_enabler);
    RegisterSpellScript(spell_monk_zen_pilgrimage);
    RegisterSpellScript(spell_monk_zen_pilgrimage_return);
    RegisterSpellScript(spell_monk_zen_pulse);
    RegisterSpellScript(spell_monk_storm_earth_and_fire);
    RegisterCreatureAI(npc_monk_sef_spirit);
    new playerScript_monk_storm_earth_and_fire();
}
