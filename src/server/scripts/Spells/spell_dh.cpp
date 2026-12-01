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
 * Scripts for spells with SPELLFAMILY_DEMONHUNTER and SPELLFAMILY_GENERIC spells used by demon hunter players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_dh_".
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "Unit.h"

enum DemonHunterSpells
{
    AREATRIGGER_DH_SHATTERED_SOULS_HAVOC           = 8352,
    AREATRIGGER_DH_SHATTERED_SOULS_HAVOC_DEMON     = 11231,
    AREATRIGGER_DH_SHATTERED_SOULS_VENGEANCE       = 11266,
    AREATRIGGER_DH_SHATTERED_SOULS_VENGEANCE_DEMON = 10693,
    AREATRIGGER_DH_SOUL_FRAGMENT_HAVOC             = 12929,
    AREATRIGGER_DH_SOUL_FRAGMENT_VENGEANCE         = 10665,

    SPELL_DH_ABYSSAL_STRIKE                        = 207550,
    SPELL_DH_ANNIHILATION                          = 201427,
    SPELL_DH_ANNIHILATION_MH                       = 227518,
    SPELL_DH_ANNIHILATION_OH                       = 201428,
    SPELL_DH_AWAKEN_THE_DEMON_WITHIN_CD            = 207128,
    SPELL_DH_BLOODLET_DOT                          = 207690,
    SPELL_DH_BLUR                                  = 212800,
    SPELL_DH_BLUR_TRIGGER                          = 198589,
    SPELL_DH_BURNING_ALIVE                         = 207739,
    SPELL_DH_BURNING_ALIVE_TARGET_SELECTOR         = 207760,
    SPELL_DH_CHAOS_NOVA                            = 179057,
    SPELL_DH_CHAOS_STRIKE                          = 162794,
    SPELL_DH_CHAOS_STRIKE_ENERGIZE                 = 193840,
    SPELL_DH_CHAOS_STRIKE_MH                       = 222031,
    SPELL_DH_CHAOS_STRIKE_OH                       = 199547,
    SPELL_DH_CHARRED_WARBLADES_HEAL                = 213011,
    SPELL_DH_CONSUME_SOUL_HAVOC                    = 228542,
    SPELL_DH_CONSUME_SOUL_HAVOC_DEMON              = 228556,
    SPELL_DH_CONSUME_SOUL_HAVOC_SHATTERED          = 228540,
    SPELL_DH_CONSUME_SOUL_HEAL                     = 203794,
    SPELL_DH_CONSUME_SOUL_VENGEANCE                = 208014,
    SPELL_DH_CONSUME_SOUL_VENGEANCE_DEMON          = 210050,
    SPELL_DH_CONSUME_SOUL_VENGEANCE_SHATTERED      = 210047,
    SPELL_DH_DARKNESS_ABSORB                       = 209426,
    SPELL_DH_DEMON_BLADES                          = 203555,
    SPELL_DH_DEMON_BLADES_DMG                      = 203796,
    SPELL_DH_DEMON_SPIKES                          = 203819,
    SPELL_DH_DEMON_SPIKES_TRIGGER                  = 203720,
    SPELL_DH_DEMONIC                               = 213410,
    SPELL_DH_DEMONIC_APPETITE                      = 206478,
    SPELL_DH_DEMONIC_ORIGINS                       = 235893,
    SPELL_DH_DEMONIC_ORIGINS_BUFF                  = 235894,
    SPELL_DH_DEMONIC_TRAMPLE_DMG                   = 208645,
    SPELL_DH_DEMONIC_TRAMPLE_STUN                  = 213491,
    SPELL_DH_DEMONS_BITE                           = 162243,
    SPELL_DH_DEMON_REBORN                          = 193897,
    SPELL_DH_EYE_BEAM                              = 198013,
    SPELL_DH_EYE_BEAM_DAMAGE                       = 198030,
    SPELL_DH_EYE_OF_LEOTHERAS_DMG                  = 206650,
    SPELL_DH_FEAST_OF_SOULS                        = 207697,
    SPELL_DH_FEAST_OF_SOULS_PERIODIC_HEAL          = 207693,
    SPELL_DH_FEED_THE_DEMON                        = 218612,
    SPELL_DH_FEL_BARRAGE                           = 211053,
    SPELL_DH_FEL_BARRAGE_DMG                       = 211052,
    SPELL_DH_FEL_BARRAGE_PROC                      = 222703,
    SPELL_DH_FEL_DEVASTATION                       = 212084,
    SPELL_DH_FEL_DEVASTATION_DMG                   = 212105,
    SPELL_DH_FEL_DEVASTATION_HEAL                  = 212106,
    SPELL_DH_FEL_ERUPTION                          = 211881,
    SPELL_DH_FEL_ERUPTION_DAMAGE                   = 225102,
    SPELL_DH_FEL_RUSH                              = 195072,
    SPELL_DH_FEL_RUSH_DMG                          = 192611,
    SPELL_DH_FEL_RUSH_GROUND                       = 197922,
    SPELL_DH_FEL_RUSH_WATER_AIR                    = 197923,
    SPELL_DH_FELBLADE                              = 232893,
    SPELL_DH_FELBLADE_CHARGE                       = 213241,
    SPELL_DH_FELBLADE_COOLDOWN_RESET_PROC_HAVOC    = 236167,
    SPELL_DH_FELBLADE_COOLDOWN_RESET_PROC_VENGEANCE= 203557,
    SPELL_DH_FELBLADE_COOLDOWN_RESET_PROC_VISUAL   = 204497,
    SPELL_DH_FELBLADE_DAMAGE                       = 213243,
    SPELL_DH_FRACTURE                              = 209795,
    SPELL_DH_FIERY_BRAND                           = 204021,
    SPELL_DH_FIERY_BRAND_DEBUFF_RANK_1             = 207744,
    SPELL_DH_FIERY_BRAND_DEBUFF_RANK_2             = 207771,
    SPELL_DH_FIRST_BLOOD                           = 206416,
    SPELL_DH_FLAME_CRASH                           = 227322,
    SPELL_DH_FRAILTY                               = 224509,
    SPELL_DH_GLIDE                                 = 131347,
    SPELL_DH_GLIDE_DURATION                        = 197154,
    SPELL_DH_GLIDE_KNOCKBACK                       = 196353,
    SPELL_DH_GLUTTONY                              = 227327,
    SPELL_DH_GLUTTONY_BUFF                         = 227330,
    SPELL_DH_HAVOC_MASTERY                         = 185164,
    SPELL_DH_ILLIDANS_GRASP                        = 205630,
    SPELL_DH_ILLIDANS_GRASP_DAMAGE                 = 208618,
    SPELL_DH_ILLIDANS_GRASP_JUMP_DEST              = 208175,
    // real id (258920 is confirmed absent from this build - no Spell record at all); 178740 is
    // Havoc's, 219830 is Vengeance's, both structurally identical and both bound to this script.
    // Cross-referenced independently via SPELL_DH_IMMOLATION_AURA_VISUAL's own tooltip
    // ("$@spelldesc178740").
    SPELL_DH_IMMOLATION_AURA                       = 178740,
    SPELL_DH_IMMOLATION_AURA_VISUAL                = 201122,
    SPELL_DH_INFERNAL_STRIKE_CAST                  = 189110,
    SPELL_DH_INFERNAL_STRIKE_IMPACT_DAMAGE         = 189112,
    SPELL_DH_INFERNAL_STRIKE_JUMP                  = 189111,
    SPELL_DH_JAGGED_SPIKES                         = 205627,
    SPELL_DH_JAGGED_SPIKES_DMG                     = 208790,
    SPELL_DH_JAGGED_SPIKES_PROC                    = 208796,
    SPELL_DH_MANA_RIFT_DMG_POWER_BURN              = 235904,
    SPELL_DH_METAMORPHOSIS                         = 191428,
    SPELL_DH_METAMORPHOSIS_DUMMY                   = 191427,
    SPELL_DH_METAMORPHOSIS_IMMUNITY                = 201453,
    SPELL_DH_METAMORPHOSIS_IMPACT_DAMAGE           = 200166,
    SPELL_DH_METAMORPHOSIS_TRANSFORM               = 162264,
    SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM     = 187827,
    SPELL_DH_MOMENTUM                              = 208628,
    SPELL_DH_MOMENTUM_TALENT                       = 206476,
    SPELL_DH_NEMESIS_ABERRATIONS                   = 208607,
    SPELL_DH_NEMESIS_BEASTS                        = 208608,
    SPELL_DH_NEMESIS_CRITTERS                      = 208609,
    SPELL_DH_NEMESIS_DEMONS                        = 208579,
    SPELL_DH_NEMESIS_DRAGONKIN                     = 208610,
    SPELL_DH_NEMESIS_ELEMENTALS                    = 208611,
    SPELL_DH_NEMESIS_GIANTS                        = 208612,
    SPELL_DH_NEMESIS_HUMANOIDS                     = 208605,
    SPELL_DH_NEMESIS_MECHANICALS                   = 208613,
    SPELL_DH_NEMESIS_UNDEAD                        = 208614,
    SPELL_DH_NETHER_BOND                           = 207810,
    SPELL_DH_NETHER_BOND_DAMAGE                    = 207812,
    SPELL_DH_NETHER_BOND_PERIODIC                  = 207811,
    SPELL_DH_PREPARED                              = 203551,
    SPELL_DH_RAIN_FROM_ABOVE                       = 206803,
    SPELL_DH_RAIN_OF_CHAOS                         = 205628,
    SPELL_DH_RAIN_OF_CHAOS_IMPACT                  = 232538,
    SPELL_DH_RAZOR_SPIKES                          = 210003,
    SPELL_DH_SEVER                                 = 235964,
    SPELL_DH_SHATTER_SOUL                          = 209980,
    SPELL_DH_SHATTER_SOUL_1                        = 209981,
    SPELL_DH_SHATTER_SOUL_2                        = 210038,
    SPELL_DH_SHATTERED_SOUL                        = 226258,
    SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_1 = 228533,
    SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_2 = 237867,
    SPELL_DH_SHEAR                                 = 203782,
    SPELL_DH_SIGIL_OF_CHAINS_AREA_SELECTOR         = 204834,
    SPELL_DH_SIGIL_OF_CHAINS_GRIP                  = 208674,
    SPELL_DH_SIGIL_OF_CHAINS_JUMP                  = 208674,
    SPELL_DH_SIGIL_OF_CHAINS_SLOW                  = 204843,
    SPELL_DH_SIGIL_OF_CHAINS_SNARE                 = 204843,
    SPELL_DH_SIGIL_OF_CHAINS_TARGET_SELECT         = 204834,
    SPELL_DH_SIGIL_OF_CHAINS_VISUAL                = 208673,
    SPELL_DH_SIGIL_OF_FLAME                        = 204596,
    SPELL_DH_SIGIL_OF_FLAME_AOE                    = 204598,
    SPELL_DH_SIGIL_OF_FLAME_FLAME_CRASH            = 228973,
    SPELL_DH_SIGIL_OF_FLAME_VISUAL                 = 208710,
    SPELL_DH_SIGIL_OF_MISERY                       = 207685,
    SPELL_DH_SIGIL_OF_MISERY_AOE                   = 207685,
    SPELL_DH_SIGIL_OF_SILENCE                      = 204490,
    SPELL_DH_SIGIL_OF_SILENCE_AOE                  = 204490,
    SPELL_DH_SOUL_BARRIER                          = 227225,
    SPELL_DH_SOUL_CLEAVE                           = 228477,
    SPELL_DH_SOUL_CLEAVE_DMG                       = 228478,
    SPELL_DH_SOUL_FRAGMENT_COUNTER                 = 203981,
    SPELL_DH_SOUL_RENDING                          = 204909,
    SPELL_DH_SOUL_RENDING_VENGEANCE                = 217996,
    // NOTE: SPIRIT_BOMB_DAMAGE corrected from 218677 (this constant's original value, never
    // referenced anywhere in this file and thus unverified) to 247455, confirmed by two
    // independent reference sources agreeing exactly; SPIRIT_BOMB_HEAL (227255) already matched
    // both references and needed no change.
    SPELL_DH_SPIRIT_BOMB                           = 247454,
    SPELL_DH_SPIRIT_BOMB_DAMAGE                     = 247455,
    SPELL_DH_SPIRIT_BOMB_HEAL                      = 227255,
    SPELL_DH_SPIRIT_BOMB_VISUAL                    = 218678,
    SPELL_DH_THROW_GLAIVE                          = 185123,
    SPELL_DH_UNCONTAINED_FEL                       = 209261,
    SPELL_DH_VENGEANCE_DEMON_HUNTER                = 212613,
    SPELL_DH_VENGEFUL_RETREAT                      = 198813,
    SPELL_DH_VENGEFUL_RETREAT_FURY                 = 203650,
    SPELL_DH_VENGEFUL_RETREAT_TRIGGER              = 198793,

    SPELL_DH_ANGUISH                            = 202443,
    SPELL_DH_ANGUISH_DAMAGE                     = 202446,
    SPELL_DH_CHAOS_CLEAVE_DAMAGE                = 236237,
    SPELL_DH_DESPERATE_INSTINCTS_TALENT         = 205478,
    SPELL_DH_EYE_OF_LEOTHERAS_MARK              = 206649,
    SPELL_DH_FEL_LANCE                          = 206966,
    SPELL_DH_FEL_MASTERY_ENERGIZE               = 234244,
    SPELL_DH_FLAMING_SOUL                       = 238118,
    SPELL_DH_FUELED_BY_PAIN_TALENT              = 213017,
    SPELL_DH_FUELED_BY_PAIN_LINGERING_ORDEAL    = 238046,
    SPELL_DH_MANA_BREAK                         = 203704,
    SPELL_DH_MASTERY_FEL_BLOOD                  = 203747,
    SPELL_DH_NEMESIS_TALENT                     = 206491,
    SPELL_DH_REVERSE_MAGIC                      = 205604,
    SPELL_DH_RUSHING_VAULT                      = 205601,
    SPELL_DH_SHATTERED_SOULS_HAVOC_KILL         = 178940,
    SPELL_DH_SHATTERED_SOULS_VENGEANCE_KILL     = 204254,
    SPELL_DH_SHATTER_SOUL_AT_HAVOC_LESSER       = 228536,
    SPELL_DH_SHATTER_SOUL_AT_HAVOC_NORMAL       = 226370,
    SPELL_DH_SHATTER_SOUL_AT_HAVOC_DEMON        = 226259,
    SPELL_DH_SHATTER_SOUL_AT_VENGEANCE_NORMAL   = 226263,
    SPELL_DH_SHATTER_SOUL_AT_VENGEANCE_DEMON    = 226264,
    SPELL_DH_SHATTER_SOUL_HAVOC_NORMAL_CAST     = 209651,
    SPELL_DH_METAMORPHOSIS_IMPACT_PLAYER        = 247121,
    // Ground soul-fragment pickup spells - each of the 5 SPELL_DH_SHATTER_SOUL_AT_*/
    // SPELL_DH_SHATTERED_SOUL missiles above (SPELL_EFFECT_TRIGGER_MISSILE) triggers exactly one
    // of these (confirmed via build-pinned 7.3.5.26972 SpellEffect.db2); each is EFFECT_0 =
    // SPELL_EFFECT_CREATE_AREATRIGGER, spawning the walkable pickup zone.
    SPELL_DH_SOUL_FRAGMENT_HAVOC_NORMAL         = 209788,
    SPELL_DH_SOUL_FRAGMENT_HAVOC_DEMON          = 204256,
    SPELL_DH_SOUL_FRAGMENT_HAVOC_LESSER         = 228537,
    SPELL_DH_SOUL_FRAGMENT_VENGEANCE_NORMAL     = 203795,
    SPELL_DH_SOUL_FRAGMENT_VENGEANCE_DEMON      = 204062,
    SPELL_DH_SOUL_FRAGMENT_VENGEANCE_LESSER     = 204255,

    SPELL_DH_AWAKEN_THE_DEMON_WITHIN            = 205598,
    SPELL_DH_BALANCED_BLADES                    = 201470,
    SPELL_DH_BLIND_FURY                         = 203550,
    SPELL_DH_CHAOTIC_ONSLAUGHT                  = 238117,
    SPELL_DH_CONSUME_MAGIC_ENERGIZE             = 218903,
    SPELL_DH_CONSUME_SOUL_VENGEANCE_DEMON_HEAL  = 208015,
    SPELL_DH_DECEIVERS_FURY_ENERGIZE            = 202120,
    SPELL_DH_ERUPTING_SOULS                     = 238082,
    SPELL_DH_ERUPTING_SOULS_DAMAGE              = 243160,
    SPELL_DH_FALLOUT                            = 227174,
    SPELL_DH_FEAST_ON_THE_SOULS                 = 201468,
    SPELL_DH_FIERY_DEMISE                       = 212817,
    SPELL_DH_FIERY_DEMISE_DEBUFF                = 212818,
    SPELL_DH_FRAILTY_SPIRIT_BOMB                = 247456,
    SPELL_DH_FURY_OF_THE_ILLIDARI               = 201467,
    SPELL_DH_FURY_OF_THE_ILLIDARI_MH            = 201628,
    SPELL_DH_FURY_OF_THE_ILLIDARI_OH            = 201789,
    SPELL_DH_GLIMPSE                            = 203468,
    SPELL_DH_IMMOLATION_AURA_INITIAL_DAMAGE     = 187727,
    SPELL_DH_OVERWHELMING_POWER                 = 201464,
    SPELL_DH_PAINBRINGER                        = 207387,
    SPELL_DH_PAINBRINGER_BUFF                   = 212988,
    SPELL_DH_RAGE_OF_THE_ILLIDARI               = 201472,
    SPELL_DH_RAGE_OF_THE_ILLIDARI_DAMAGE        = 217070,
    SPELL_DH_SHATTER_THE_SOULS                  = 212827,
    SPELL_DH_SOLITUDE_BUFF                      = 211510,
    SPELL_DH_SOUL_CARVER_OH                     = 214743,
};

enum DemonHunterSpellCategories
{
    SPELL_CATEGORY_DH_EYE_BEAM      = 1582,
    SPELL_CATEGORY_DH_BLADE_DANCE   = 1640
};

enum DemonHunterMisc
{
    DATA_DH_FURY_OF_THE_ILLIDARI_DAMAGE = 1
};

namespace
{
// The spell that consumes the Soul Fragment created by the given area trigger spell. Every one of the six
// fragment kinds has its own missile, which triggers the heal:
// - Havoc: 228540 -> 178963 (fragment of a kill, "healing you for $178963s1% of maximum health"),
//   228542 -> 228532 (Lesser Soul Fragment), 228556 -> 202644 (fragment of a Demon);
// - Vengeance: 210047 -> 210042 (fragment of a kill), 208014 -> 203794 (Lesser Soul Fragment),
//   210050 -> 208015 -> 210042 (fragment of a Demon).
uint32 GetConsumeSoulSpell(uint32 fragmentSpellId)
{
    switch (fragmentSpellId)
    {
        case SPELL_DH_SOUL_FRAGMENT_HAVOC_NORMAL:     return SPELL_DH_CONSUME_SOUL_HAVOC_SHATTERED;
        case SPELL_DH_SOUL_FRAGMENT_HAVOC_DEMON:      return SPELL_DH_CONSUME_SOUL_HAVOC_DEMON;
        case SPELL_DH_SOUL_FRAGMENT_HAVOC_LESSER:     return SPELL_DH_CONSUME_SOUL_HAVOC;
        case SPELL_DH_SOUL_FRAGMENT_VENGEANCE_NORMAL: return SPELL_DH_CONSUME_SOUL_VENGEANCE_SHATTERED;
        case SPELL_DH_SOUL_FRAGMENT_VENGEANCE_DEMON:  return SPELL_DH_CONSUME_SOUL_VENGEANCE_DEMON;
        case SPELL_DH_SOUL_FRAGMENT_VENGEANCE_LESSER: return SPELL_DH_CONSUME_SOUL_VENGEANCE;
        default:
            return 0;
    }
}

// Makes the owner consume one of his Soul Fragments, the same way walking into it does.
bool ConsumeSoulFragment(Unit* owner, AreaTrigger* fragment)
{
    // already consumed, waiting to be removed
    if (fragment->GetDuration() == 0)
        return false;

    uint32 consumeSpellId = GetConsumeSoulSpell(fragment->GetSpellId());
    if (!consumeSpellId)
        return false;

    owner->CastSpell(owner, consumeSpellId, true);
    fragment->SetDuration(0);
    return true;
}

std::vector<AreaTrigger*> GetSoulFragmentsInRange(Unit const* owner, float range)
{
    std::vector<AreaTrigger*> fragments;
    for (uint32 fragmentSpellId : { SPELL_DH_SOUL_FRAGMENT_HAVOC_NORMAL, SPELL_DH_SOUL_FRAGMENT_HAVOC_DEMON, SPELL_DH_SOUL_FRAGMENT_HAVOC_LESSER,
        SPELL_DH_SOUL_FRAGMENT_VENGEANCE_NORMAL, SPELL_DH_SOUL_FRAGMENT_VENGEANCE_DEMON, SPELL_DH_SOUL_FRAGMENT_VENGEANCE_LESSER })
        for (AreaTrigger* fragment : owner->GetAreaTriggers(fragmentSpellId))
            if (fragment->GetDuration() != 0 && owner->GetDistance(fragment) <= range)
                fragments.push_back(fragment);

    return fragments;
}

// "Consumes all Soul Fragments within X yds" (Soul Cleave, Soul Barrier, Spirit Bomb). Returns how many were consumed.
uint32 ConsumeSoulFragmentsInRange(Unit* owner, float range)
{
    uint32 consumed = 0;
    for (AreaTrigger* fragment : GetSoulFragmentsInRange(owner, range))
        if (ConsumeSoulFragment(owner, fragment))
            ++consumed;

    return consumed;
}

// Flaming Soul (238118): damage of Soul Carver and Immolation Aura extends the caster's Fiery Brand on the target hit.
void ExtendFieryBrand(Unit const* caster, Unit* target)
{
    AuraEffect const* flamingSoul = caster->GetAuraEffect(SPELL_DH_FLAMING_SOUL, EFFECT_0);
    if (!flamingSoul)
        return;

    for (uint32 brandSpellId : { SPELL_DH_FIERY_BRAND_DEBUFF_RANK_1, SPELL_DH_FIERY_BRAND_DEBUFF_RANK_2, SPELL_DH_FIERY_DEMISE_DEBUFF })
    {
        if (Aura* brand = target->GetAura(brandSpellId, caster->GetGUID()))
        {
            int32 duration = brand->GetDuration() + flamingSoul->GetAmount();
            if (duration > brand->GetMaxDuration())
                brand->SetMaxDuration(duration);
            brand->SetDuration(duration);
        }
    }
}
}

// 201427 - Annihilation
// Metamorphosis (Havoc) form's replacement for Chaos Strike. Unlike Chaos Strike, its two
// trigger effects (EFFECT_1 main hand 227518, EFFECT_2 off hand 201428 after EffectMiscValue ms)
// target the caster, so the engine would cast both strikes at the Demon Hunter himself. They are
// redirected to the enemy the spell was cast on, keeping the off hand delay.
class spell_dh_annihilation : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_ANNIHILATION_MH, SPELL_DH_ANNIHILATION_OH });
    }

    void HandleStrike(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target)
            return;

        caster->m_Events.AddEventAtOffset([caster, targetGuid = target->GetGUID(), spellId = GetEffectInfo(effIndex).TriggerSpell]()
        {
            if (Unit* strikeTarget = ObjectAccessor::GetUnit(*caster, targetGuid))
                caster->CastSpell(strikeTarget, spellId, TRIGGERED_FULL_MASK);
        }, Milliseconds(GetEffectInfo(effIndex).MiscValue));
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dh_annihilation::HandleStrike, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunchTarget += SpellEffectFn(spell_dh_annihilation::HandleStrike, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 162794 - Chaos Strike
// 201427 - Annihilation
// Chaotic Onslaught (238117, artifact trait): EFFECT_0 % chance to slash an additional time. The extra
// slash repeats both strikes of the spell after the regular ones; it does not roll again.
class spell_dh_chaotic_onslaught : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && spellInfo->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_TRIGGER_SPELL)
            && spellInfo->GetEffect(EFFECT_2).IsEffect(SPELL_EFFECT_TRIGGER_SPELL);
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_DH_CHAOTIC_ONSLAUGHT, EFFECT_0);
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        AuraEffect const* chaoticOnslaught = caster->GetAuraEffect(SPELL_DH_CHAOTIC_ONSLAUGHT, EFFECT_0);
        if (!target || !chaoticOnslaught || !roll_chance_i(chaoticOnslaught->GetAmount()))
            return;

        // one more main hand / off hand pair, spaced like the regular one
        Milliseconds extraSlashDelay = Milliseconds(GetEffectInfo(EFFECT_2).MiscValue) * 2;
        for (SpellEffIndex effIndex : { EFFECT_1, EFFECT_2 })
        {
            caster->m_Events.AddEventAtOffset([caster, targetGuid = target->GetGUID(), spellId = GetEffectInfo(effIndex).TriggerSpell]()
            {
                if (Unit* strikeTarget = ObjectAccessor::GetUnit(*caster, targetGuid))
                    caster->CastSpell(strikeTarget, spellId, TRIGGERED_FULL_MASK);
            }, extraSlashDelay + Milliseconds(GetEffectInfo(effIndex).MiscValue));
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_chaotic_onslaught::HandleAfterCast);
    }
};

// 201428, 227518 - Annihilation (mainhand/offhand damage)
// Guards against dealing damage to self, matching the reference's own safety check.
class spell_dh_annihilation_damage : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (caster && target && caster == target)
            PreventHitDamage();
    }

    void Register() override
    {
        // real Annihilation (201428/227518) EFFECT_1 is SPELL_EFFECT_WEAPON_PERCENT_DAMAGE, not WEAPON_DAMAGE
        OnEffectHitTarget += SpellEffectFn(spell_dh_annihilation_damage::HandleHit, EFFECT_0, SPELL_EFFECT_NORMALIZED_WEAPON_DMG);
        OnEffectHitTarget += SpellEffectFn(spell_dh_annihilation_damage::HandleHit, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 197125 - Chaos Strike
class spell_dh_chaos_strike : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CHAOS_STRIKE_ENERGIZE });
    }

    // 193840's own energize effect has 0 base points: the refunded amount is this aura's
    // EFFECT_0 value (20 Fury) and has to be handed over, otherwise the refund is 0.
    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_DH_CHAOS_STRIKE_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = eventInfo.GetProcSpell(),
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, aurEff->GetAmount() } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_chaos_strike::HandleEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 206475 - Chaos Cleave
// Chaos Strike / Annihilation hit all nearby enemies (236237) for EFFECT_1 % (10) of the damage
// they dealt.
class spell_dh_chaos_cleave : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_CHAOS_CLEAVE_DAMAGE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!damageInfo || !damageInfo->GetDamage() || !spellInfo)
            return false;

        switch (spellInfo->Id)
        {
            case SPELL_DH_CHAOS_STRIKE_MH:
            case SPELL_DH_CHAOS_STRIKE_OH:
            case SPELL_DH_ANNIHILATION_MH:
            case SPELL_DH_ANNIHILATION_OH:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        AuraEffect const* percent = GetEffect(EFFECT_1);
        if (!percent)
            return;

        int32 damage = int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), percent->GetAmount()));
        GetTarget()->CastSpell(GetTarget(), SPELL_DH_CHAOS_CLEAVE_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringAura(aurEff)
            .AddSpellBP0(damage));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_chaos_cleave::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_chaos_cleave::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// Blade Turning
// Gates the talent aura's own DB2 proc data to a parried hit only.
class spell_dh_blade_turning : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return (eventInfo.GetHitMask() & PROC_HIT_PARRY) != 0;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_blade_turning::CheckProc);
    }
};

// 213010 - Charred Warblades
// Real 213010 (confirmed via build-pinned 7.3.5.26972 SpellEffect.db2) is a single, plain
// SPELL_AURA_DUMMY on EFFECT_0 - no EffectAmplitude/period set, so it's not the PERIODIC_DUMMY
// this class previously hooked (which could never fire). Its own tooltip ("You heal for $s1% of
// all Fire damage you deal") also describes an immediate per-hit heal, not an accumulate-then-
// release-on-a-timer mechanic - simplified to a direct proc heal, no separate tick/accumulator
// needed at all.
class spell_dh_charred_warblades : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CHARRED_WARBLADES_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetDamageInfo() && eventInfo.GetDamageInfo()->GetSchoolMask() & SPELL_SCHOOL_MASK_FIRE;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        uint32 healAmount = CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount());

        GetTarget()->CastSpell(GetTarget(), SPELL_DH_CHARRED_WARBLADES_HEAL,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringAura(aurEff)
            .AddSpellBP0(healAmount));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_charred_warblades::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_charred_warblades::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 209426 - Darkness
// Real 209426 (confirmed via SpellEffect.db2) has only 1 effect - EFFECT_0 is the SCHOOL_ABSORB
// aura itself, with EffectBasePoints 20 (the "20% chance" value) - there is no separate EFFECT_1
// to read the chance from. CalculateAmount() below overwrites the aura's live amount to -1
// (unlimited absorb), so the chance is instead read from the spell's own effect data directly.
class spell_dh_darkness : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        // Set absorbtion amount to unlimited
        amount = -1;
    }

    void Absorb(AuraEffect const* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount) const
    {
        int32 chance = GetEffectInfo(EFFECT_0).CalcValue(GetCaster());
        if (roll_chance_i(chance))
            absorbAmount = dmgInfo.GetDamage();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_darkness::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dh_darkness::Absorb, EFFECT_0);
    }
};

// 196718 - Darkness
// Id: 6615
struct areatrigger_dh_darkness : AreaTriggerAI
{
    areatrigger_dh_darkness(AreaTrigger* areaTrigger) : AreaTriggerAI(areaTrigger),
        _absorbAuraInfo(sSpellMgr->GetSpellInfo(SPELL_DH_DARKNESS_ABSORB, DIFFICULTY_NONE)) { }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsValidAssistTarget(unit, _absorbAuraInfo))
            return;

        caster->CastSpell(unit, SPELL_DH_DARKNESS_ABSORB, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, at->GetDuration() } }
        });
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAura(SPELL_DH_DARKNESS_ABSORB, at->GetCasterGuid());
    }

private:
    SpellInfo const* _absorbAuraInfo;
};

// 213410 - Demonic (attached to 212084 - Fel Devastation and 198013 - Eye Beam)
class spell_dh_demonic : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _transformSpellId })
            && ValidateSpellEffect({ { SPELL_DH_DEMONIC, EFFECT_0 } })
            && sSpellMgr->AssertSpellInfo(SPELL_DH_DEMONIC, DIFFICULTY_NONE)->GetEffect(EFFECT_0).IsAura();
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_DH_DEMONIC, EFFECT_0);
    }

    void TriggerMetamorphosis() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* demonic = caster->GetAuraEffect(SPELL_DH_DEMONIC, EFFECT_0);
        if (!demonic)
            return;

        int32 duration = demonic->GetAmount() + GetSpell()->GetChannelDuration();

        if (Aura* aura = caster->GetAura(_transformSpellId))
        {
            aura->SetMaxDuration(aura->GetDuration() + duration);
            aura->SetDuration(aura->GetMaxDuration());
            return;
        }

        SpellCastTargets targets;
        targets.SetUnitTarget(caster);

        Spell* spell = new Spell(caster, sSpellMgr->AssertSpellInfo(_transformSpellId, DIFFICULTY_NONE),
            TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            ObjectGuid::Empty, GetSpell()->m_castId);
        spell->m_SpellVisual.SpellXSpellVisualID = 0;
        spell->m_SpellVisual.ScriptVisualID = 0;
        spell->SetSpellValue({ SPELLVALUE_DURATION, duration });
        spell->prepare(targets);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_demonic::TriggerMetamorphosis);
    }

    uint32 _transformSpellId;

public:
    explicit spell_dh_demonic(uint32 transformSpellId) : _transformSpellId(transformSpellId) { }
};

// 236189 - Demonic Infusion
// "Instantly activate and then refill your charges of Demon Spikes."
class spell_dh_demonic_infusion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_DEMON_SPIKES, SPELL_DH_DEMON_SPIKES_TRIGGER });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->AddAura(SPELL_DH_DEMON_SPIKES, caster);
        caster->GetSpellHistory()->ResetCharges(sSpellMgr->AssertSpellInfo(SPELL_DH_DEMON_SPIKES_TRIGGER, DIFFICULTY_NONE)->ChargeCategoryId);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_demonic_infusion::HandleOnHit, EFFECT_0, SPELL_EFFECT_ENERGIZE);
    }
};

// 203720 - Demon Spikes
class spell_dh_demon_spikes : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_DEMON_SPIKES });
    }

    void HandleArmor(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DH_DEMON_SPIKES, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_demon_spikes::HandleArmor, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 203819 - Demon Spikes (damage reduction)
// The actual defensive value of Demon Spikes: reduces Physical damage taken by a flat percentage,
// plus Mastery: Fel Blood (203747). The mastery contributes its EFFECT_0 coefficient (0.75) per
// point of Mastery, not the raw Mastery value.
class spell_dh_demon_spikes_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DH_MASTERY_FEL_BLOOD, EFFECT_0 } });
    }

    void CalcAmount(AuraEffect const* aurEff, int32& amount, bool& /*canBeRecalculated*/)
    {
        Unit* caster = aurEff->GetCaster();
        if (!caster || !caster->HasAura(SPELL_DH_MASTERY_FEL_BLOOD))
            return;

        float coefficient = sSpellMgr->AssertSpellInfo(SPELL_DH_MASTERY_FEL_BLOOD, DIFFICULTY_NONE)->GetEffect(EFFECT_0).BonusCoefficient;
        amount -= int32(std::round(caster->GetFloatValue(PLAYER_MASTERY) * coefficient));
    }

    // Jagged Spikes (Honor Talent): its reflect aura (208796) lasts as long as Demon Spikes does
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_DH_JAGGED_SPIKES))
            target->CastSpell(target, SPELL_DH_JAGGED_SPIKES_PROC, TRIGGERED_FULL_MASK);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DH_JAGGED_SPIKES_PROC);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_demon_spikes_buff::CalcAmount, EFFECT_1, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN);
        AfterEffectApply += AuraEffectApplyFn(spell_dh_demon_spikes_buff::HandleApply,
            EFFECT_1, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_demon_spikes_buff::HandleRemove,
            EFFECT_1, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 208796 - Jagged Spikes (Honor Talent, active while Demon Spikes is)
// Melee attacks against the Demon Hunter deal EFFECT_0 % of the talent (205627) of the damage taken
// back to the attacker as Physical damage (208790).
class spell_dh_jagged_spikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_JAGGED_SPIKES_DMG })
            && ValidateSpellEffect({ { SPELL_DH_JAGGED_SPIKES, EFFECT_0 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage() || !damageInfo->GetAttacker() || damageInfo->GetAttacker() == GetTarget())
            return false;

        if (eventInfo.GetTypeMask() & (PROC_FLAG_TAKE_MELEE_SWING | PROC_FLAG_TAKE_MELEE_ABILITY))
            return true;

        return false;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        AuraEffect const* jaggedSpikes = target->GetAuraEffect(SPELL_DH_JAGGED_SPIKES, EFFECT_0);
        if (!jaggedSpikes)
            return;

        int32 damage = int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), jaggedSpikes->GetAmount()));
        target->CastSpell(eventInfo.GetDamageInfo()->GetAttacker(), SPELL_DH_JAGGED_SPIKES_DMG,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringAura(aurEff).AddSpellBP0(damage));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_jagged_spikes::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_jagged_spikes::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 203555 - Demon Blades
// Havoc's baseline auto-attack replacement: every attack has a chance to trigger a Fury strike.
class spell_dh_demon_blades : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_DEMON_BLADES, SPELL_DH_DEMON_BLADES_DMG });
    }

    // EFFECT_0 already triggers 203796 by itself; its amount is the chance (60%). Only the roll
    // is needed here - casting 203796 by hand as well made every auto attack trigger it once
    // for certain and a second time on the roll.
    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        if (!roll_chance_i(aurEff->GetAmount()))
            PreventDefaultAction();
    }

    void Register() override
    {
        // real Demon Blades (203555) EFFECT_0 is SPELL_AURA_PROC_TRIGGER_SPELL, not DUMMY
        OnEffectProc += AuraEffectProcFn(spell_dh_demon_blades::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 198813 - Vengeful Retreat
// If the Momentum talent is known, grants its damage buff; with Rushing Vault (Honor Talent)
// restores a charge of Fel Rush; with Glimpse (Honor Talent) grants a short Blur. None of them
// depends on hitting an enemy, so they run once per cast (198813 is triggered by every Vengeful
// Retreat) instead of once per enemy snared.
class spell_dh_vengeful_retreat : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_MOMENTUM_TALENT, SPELL_DH_MOMENTUM, SPELL_DH_RUSHING_VAULT, SPELL_DH_FEL_RUSH, SPELL_DH_BLUR });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (caster->HasAura(SPELL_DH_MOMENTUM_TALENT))
            caster->CastSpell(caster, SPELL_DH_MOMENTUM, true);

        if (caster->HasAura(SPELL_DH_RUSHING_VAULT))
            caster->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_DH_FEL_RUSH, DIFFICULTY_NONE)->ChargeCategoryId);

        // Glimpse (Honor Talent): Blur for EFFECT_0 ms after Vengeful Retreat
        if (AuraEffect const* glimpse = caster->GetAuraEffect(SPELL_DH_GLIMPSE, EFFECT_0))
            caster->CastSpell(caster, SPELL_DH_BLUR, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .SpellValueOverrides = { { SPELLVALUE_DURATION, glimpse->GetAmount() } }
            });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_vengeful_retreat::HandleAfterCast);
    }
};

// 198813 - Vengeful Retreat (Prepared talent trigger)
// A second, independent script bound to the same spell id as spell_dh_vengeful_retreat above
// (which handles the unrelated Momentum interaction) - if the Prepared talent is known, grants
// its Fury-regen buff.
class spell_dh_vengeful_retreat_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_VENGEFUL_RETREAT, SPELL_DH_VENGEFUL_RETREAT_FURY });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (caster->HasAura(SPELL_DH_PREPARED) && !caster->HasAura(SPELL_DH_VENGEFUL_RETREAT_FURY))
            caster->CastSpell(caster, SPELL_DH_VENGEFUL_RETREAT_FURY, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_vengeful_retreat_trigger::HandleOnHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 203650 - Prepared (Fury refiller)
// While active, periodically refunds Fury.
// Removed spell_dh_vengeful_retreat_fury_refiller: real 203650 EFFECT_0 is a plain
// SPELL_AURA_MOD_POWER_REGEN (not a periodic-tick aura at all) - already implemented natively by
// the engine (AuraEffect::HandleModPowerRegen, "implemented in Player::Regenerate"), so this
// script's manual "every tick, add 4 Fury" logic was modeling the wrong mechanism entirely and
// is redundant with what the base engine already does for this aura type.

// 198013 - Eye Beam
// Real data: all 4 of 198013's own effects are aura-applications (periodic trigger, snare,
// dummy, power regen) - it never deals direct damage itself, so there's no "double hit" from
// 198030 to guard against. (A spell_dh_eye_beam_trigger class previously existed here to prevent
// exactly that non-existent double hit - it was bound via spell_script_names to 198030 itself,
// not 198013, so it was silencing 198030's own SPELL_EFFECT_SCHOOL_DAMAGE on every cast,
// including every periodic tick - the actual cause of Eye Beam dealing zero damage. Removed.)
class spell_dh_eye_beam : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_EYE_BEAM_DAMAGE });
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff)
    {
        // EFFECT_0 names no spell to trigger
        PreventDefaultAction();

        GetTarget()->CastSpell(GetTarget(), SPELL_DH_EYE_BEAM_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringAura(aurEff));
    }

    // Blind Fury (203550): "Eye Beam generates ${$s3/5} Fury every sec". Its EFFECT_2 holds the amount
    // (175 per 5 sec) for Eye Beam's own power regeneration effect, which is 0 without the talent. It is
    // a dummy and not a spell modifier, so it has to be handed over.
    void CalcFuryRegen(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        if (Unit const* caster = GetCaster())
            if (AuraEffect const* blindFury = caster->GetAuraEffect(SPELL_DH_BLIND_FURY, EFFECT_2))
                amount = blindFury->GetAmount();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_eye_beam::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_eye_beam::CalcFuryRegen, EFFECT_3, SPELL_AURA_MOD_POWER_REGEN);
    }
};

// 198030 - Eye Beam (damage)
// "Eye Beam always critically strikes."
class spell_dh_eye_beam_damage : public SpellScript
{
    void CalcCritChance(Unit const* /*victim*/, float& critChance)
    {
        critChance = 100.0f;
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_dh_eye_beam_damage::CalcCritChance);
    }
};

// Called by 228477 - Soul Cleave
// 207693's periodic heal has neither base points nor a coefficient of its own: each tick heals
// for the talent's EFFECT_0 (117) % of attack power, which has to be handed over.
class spell_dh_feast_of_souls : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEAST_OF_SOULS_PERIODIC_HEAL })
            && ValidateSpellEffect({ { SPELL_DH_FEAST_OF_SOULS, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_DH_FEAST_OF_SOULS, EFFECT_0);
    }

    void HandleHeal() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* feastOfSouls = caster->GetAuraEffect(SPELL_DH_FEAST_OF_SOULS, EFFECT_0);
        if (!feastOfSouls)
            return;

        int32 healPerTick = int32(CalculatePct(caster->GetTotalAttackPowerValue(BASE_ATTACK), feastOfSouls->GetAmount()));
        caster->CastSpell(caster, SPELL_DH_FEAST_OF_SOULS_PERIODIC_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, healPerTick } }
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_feast_of_souls::HandleHeal);
    }
};

// 209400 - Razor Spikes
// While Demon Spikes is active, melee attacks also slow the target.
class spell_dh_razor_spikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_DEMON_SPIKES, SPELL_DH_RAZOR_SPIKES });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetDamageInfo()
            && (eventInfo.GetDamageInfo()->GetAttackType() == BASE_ATTACK || eventInfo.GetDamageInfo()->GetAttackType() == OFF_ATTACK);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* caster = eventInfo.GetDamageInfo() ? eventInfo.GetDamageInfo()->GetAttacker() : nullptr;
        Unit* target = eventInfo.GetDamageInfo() ? eventInfo.GetDamageInfo()->GetVictim() : nullptr;
        if (!caster || !target)
            return;

        if (caster->HasAura(SPELL_DH_DEMON_SPIKES))
            caster->CastSpell(target, SPELL_DH_RAZOR_SPIKES, true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_razor_spikes::CheckProc);
        // real 209400 EFFECT_0 is SPELL_AURA_ADD_FLAT_MODIFIER (the passive damage-increase half of
        // the tooltip); HandleProc was defined but never wired up, so the snare (210003) never fired
        OnEffectProc += AuraEffectProcFn(spell_dh_razor_spikes::HandleProc, EFFECT_0, SPELL_AURA_ADD_FLAT_MODIFIER);
    }
};

// 203556 - Master of the Glaive
// Gates the talent aura's own DB2 proc data to Throw Glaive only.
class spell_dh_master_of_the_glaive : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_DH_THROW_GLAIVE;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_master_of_the_glaive::CheckProc);
    }
};

// 206473 - Bloodlet
// Throw Glaive makes its targets bleed for EFFECT_0 % (150) of the damage it dealt, spread over
// the ticks of 207690, folding any remaining damage of a previous Bloodlet into the new one.
class spell_dh_bloodlet : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_THROW_GLAIVE, SPELL_DH_BLOODLET_DOT });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_DH_THROW_GLAIVE;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        Unit* caster = GetCaster();
        Unit* target = eventInfo.GetActionTarget();
        if (!caster || !target || !eventInfo.GetDamageInfo())
            return;

        int32 ticks = std::max<int32>(sSpellMgr->AssertSpellInfo(SPELL_DH_BLOODLET_DOT, DIFFICULTY_NONE)->GetMaxTicks(), 1);
        int32 dmg = int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount())) / ticks;

        if (AuraEffect* dot = target->GetAuraEffect(SPELL_DH_BLOODLET_DOT, EFFECT_0, caster->GetGUID()))
            dmg += int32(dot->GetAmount() * dot->GetRemainingTicks()) / ticks;

        caster->CastSpell(target, SPELL_DH_BLOODLET_DOT, CastSpellExtraArgs(SPELLVALUE_BASE_POINT0, dmg).SetTriggerFlags(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_bloodlet::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_bloodlet::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 207810 - Nether Bond
// Casts the periodic health-linking tick.
class spell_dh_nether_bond : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_NETHER_BOND_PERIODIC });
    }

    void HandleCast()
    {
        Unit* caster = GetCaster();
        if (caster)
            caster->CastSpell(caster, SPELL_DH_NETHER_BOND_PERIODIC, true);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_dh_nether_bond::HandleCast);
    }
};

// 207811 - Nether Bond (periodic)
// Every tick, equalizes the caster's and the bonded ally's health percentage - whichever of the
// two is higher gets damaged down and the other healed up to the midpoint.
class spell_dh_nether_bond_periodic : public AuraScript
{
    Unit* _bondUnit = nullptr;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_NETHER_BOND, SPELL_DH_NETHER_BOND_DAMAGE });
    }

    Unit* FindBondUnit(Unit* caster)
    {
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(caster, 100.0f);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(caster, units, check);
        Cell::VisitAllObjects(caster, searcher, 100.0f);

        for (Unit* unit : units)
            if (unit->HasAura(SPELL_DH_NETHER_BOND, caster->GetGUID()))
                return unit;

        return nullptr;
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            _bondUnit = FindBondUnit(caster);
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (!_bondUnit)
            _bondUnit = FindBondUnit(caster);
        if (!_bondUnit)
            return;

        float healthPct = (caster->GetHealthPct() + _bondUnit->GetHealthPct()) / 2.0f;

        int32 casterHealBp = 0, casterDamageBp = 0, bondHealBp = 0, bondDamageBp = 0;

        if (caster->GetHealthPct() < _bondUnit->GetHealthPct())
        {
            casterHealBp = int32(caster->CountPctFromMaxHealth(healthPct) - caster->GetHealth());
            bondDamageBp = int32(_bondUnit->GetHealth() - _bondUnit->CountPctFromMaxHealth(healthPct));
        }
        else
        {
            casterDamageBp = int32(caster->GetHealth() - caster->CountPctFromMaxHealth(healthPct));
            bondHealBp = int32(_bondUnit->CountPctFromMaxHealth(healthPct) - _bondUnit->GetHealth());
        }

        caster->CastSpell(caster, SPELL_DH_NETHER_BOND_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, casterDamageBp).AddSpellMod(SPELLVALUE_BASE_POINT1, casterHealBp));
        caster->CastSpell(_bondUnit, SPELL_DH_NETHER_BOND_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, bondDamageBp).AddSpellMod(SPELLVALUE_BASE_POINT1, bondHealBp));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_nether_bond_periodic::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_nether_bond_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 212084 - Fel Devastation
// Every tick of the channel fires the damage cone (212105); the heal follows from the damage
// spell itself, see below.
class spell_dh_fel_devastation : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEL_DEVASTATION_DMG });
    }

    void HandlePeriodicEffect(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_DH_FEL_DEVASTATION_DMG, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_fel_devastation::HandlePeriodicEffect, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 212105 - Fel Devastation (damage)
// Damage (1.15 AP) and heal (212106, 2.5 AP) both come from the spells' own attack power
// coefficients and need no formula here. "Causing damage also heals you": the heal is cast
// once per tick, and only when the tick hit at least one enemy.
class spell_dh_fel_devastation_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEL_DEVASTATION_HEAL });
    }

    void HandleAfterCast()
    {
        if (GetUnitTargetCountForEffect(EFFECT_0) <= 0)
            return;

        GetCaster()->CastSpell(GetCaster(), SPELL_DH_FEL_DEVASTATION_HEAL,
            TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_fel_devastation_damage::HandleAfterCast);
    }
};

// 207739 - Burning Alive
// Remembers which enemy the Demon Hunter branded himself: only that brand spreads, the copies
// it leaves on other enemies do not spread any further.
class spell_dh_burning_alive_talent : public AuraScript
{
public:
    ObjectGuid const& GetBrandedTarget() const { return _brandedTargetGUID; }
    void SetBrandedTarget(ObjectGuid const& targetGuid) { _brandedTargetGUID = targetGuid; }

private:
    void Register() override
    {
    }

    ObjectGuid _brandedTargetGUID;
};

// 207771 - Fiery Brand (Burning Alive version: periodic damage + damage reduction)
// Every tick on the originally branded enemy spreads the brand to one nearby enemy through the
// target selector (207760).
class spell_dh_fiery_brand_dot : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_BURNING_ALIVE, SPELL_DH_BURNING_ALIVE_TARGET_SELECTOR });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Aura const* burningAlive = caster->GetAura(SPELL_DH_BURNING_ALIVE);
        if (!burningAlive)
            return;

        spell_dh_burning_alive_talent const* talent = burningAlive->GetScript<spell_dh_burning_alive_talent>();
        if (!talent || talent->GetBrandedTarget() != GetTarget()->GetGUID())
            return;

        caster->CastSpell(GetTarget(), SPELL_DH_BURNING_ALIVE_TARGET_SELECTOR, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_fiery_brand_dot::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 211881 - Fel Eruption
// The stun applies via this spell's own DB2 effect data; this only fires the accompanying
// damage payload on the same target.
class spell_dh_fel_eruption : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEL_ERUPTION, SPELL_DH_FEL_ERUPTION_DAMAGE });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (caster && target)
            caster->CastSpell(target, SPELL_DH_FEL_ERUPTION_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_fel_eruption::HandleOnHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 195072 - Fel Rush
// Real data shows two always-firing self-target DUMMY effects (EFFECT_0 ground, EFFECT_1 air),
// which reference cores dispatch via OnEffectHitTarget. That didn't reliably fire in this build
// (0 damage and no air-branch behavior at all), so dispatch runs off AfterCast instead - proven
// reliable in this exact engine across this whole investigation - while keeping the same
// underlying logic and, critically, the same timing: neither 197922 nor 197923 (the actual dash
// spells) carries any charge/leap movement effect in real data - the dash is pure movement-speed
// auras that the player's own held input carries them through, applied instantly but not yet
// having moved the caster by the time this handler returns. The damage (192611) is cast
// immediately, self-targeted, right here - relying entirely on its own native TARGET_DEST_DEST +
// TARGET_UNIT_LINE_CASTER_TO_DEST_ENEMY targeting, which - cast before any actual movement has
// happened - degenerates to a sweep along the caster's current (not-yet-moved) facing, i.e. the
// direction about to be dashed (confirmed real reach: 23yd range x 10yd width, via SpellRadius id
// 63 and SpellTargetRestrictions - matches both DestinyCore and AshamaneCore exactly).
class spell_dh_fel_rush : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEL_RUSH_GROUND, SPELL_DH_FEL_RUSH_WATER_AIR, SPELL_DH_FEL_RUSH_DMG, SPELL_DH_MOMENTUM_TALENT, SPELL_DH_MOMENTUM });
    }

    void HandleDash()
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // Damage must be cast BEFORE the dash spell: 197922/197923 EFFECT_2 carries
        // SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES with an all-zero EffectSpellClassMask (real
        // data, no family-flag whitelist at all) - once that aura is applied, Spell::CheckCast
        // rejects any further self-cast with SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW unless the spell
        // carries SPELL_ATTR12_IGNORE_CASTING_DISABLED. Casting damage first sidesteps this
        // entirely and is if anything more correct for the line-target facing anyway (caster
        // hasn't even gained the speed boost yet, let alone moved).
        if (!caster->IsFalling() || caster->IsInWater())
        {
            caster->CastSpell(caster, SPELL_DH_FEL_RUSH_DMG, true);
            caster->CastSpell(caster, SPELL_DH_FEL_RUSH_GROUND, true);
        }
        else if (caster->IsFalling())
        {
            caster->CastSpell(caster, SPELL_DH_FEL_RUSH_DMG, true);
            caster->SetDisableGravity(true);
            caster->CastSpell(caster, SPELL_DH_FEL_RUSH_WATER_AIR, true);
        }

        if (caster->HasAura(SPELL_DH_MOMENTUM_TALENT))
            caster->CastSpell(caster, SPELL_DH_MOMENTUM, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_fel_rush::HandleDash);
    }
};

// 197922 - Fel Rush (ground variant)
// 197923 - Fel Rush (air/water variant)
// Governs using Fel Rush: a fixed dash speed while active, and restoring normal gravity/fall/hover
// state once the dash ends. No movement generator involved (see spell_dh_fel_rush above) - the
// dash distance comes entirely from these speed auras plus the player's own held input.
class spell_dh_fel_rush_dash : public SpellScript
{
    void PreventTrigger(SpellEffIndex effIndex)
    {
        PreventHitEffect(effIndex);
    }

    void Register() override
    {
        // EFFECT_6 (197923 only) is SPELL_EFFECT_TRIGGER_SPELL targeting real spell 197707, which
        // is confirmed absent from this build's client data entirely (zero rows in Spell.db2/
        // SpellEffect.db2) - genuinely dangling data in the real client itself, not a local gap, so
        // there's nothing to restore here; just silencing the resulting "tried to trigger unknown
        // spell" error.
        // Spell::EffectTriggerSpell only ever runs during SPELL_EFFECT_HANDLE_LAUNCH or
        // _LAUNCH_TARGET (Spell::HandleEffects gates on effectHandleMode) - Spell::HandleLaunchPhase
        // calls both independently (a spell-wide LAUNCH pass over every effect, then a *separate*
        // per-target LAUNCH_TARGET pass via DoEffectOnLaunchTarget, which still runs for a
        // self-only spell since the caster is its own sole target). OnEffectHit hooks
        // SPELL_EFFECT_HANDLE_HIT, a mode EffectTriggerSpell never even checks - dead code, not
        // actually preventing anything. Need both LAUNCH and LAUNCH_TARGET covered.
        if (m_scriptSpellId == SPELL_DH_FEL_RUSH_WATER_AIR)
        {
            OnEffectLaunch += SpellEffectFn(spell_dh_fel_rush_dash::PreventTrigger, EFFECT_6, SPELL_EFFECT_TRIGGER_SPELL);
            OnEffectLaunchTarget += SpellEffectFn(spell_dh_fel_rush_dash::PreventTrigger, EFFECT_6, SPELL_EFFECT_TRIGGER_SPELL);
        }
    }
};

class spell_dh_fel_rush_dash_AuraScript : public AuraScript
{
    // Real 197922/197923 EFFECT_3 (SPELL_AURA_MOD_MINIMUM_SPEED) base points read 650 from local
    // client data, but DestinyCore and AshamaneCore both independently override this to 1400 -
    // matching corroboration between the two primary reference cores, kept as-is rather than
    // trusting the raw DB2 field over two agreeing real implementations.
    void CalcSpeed(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = 1400;
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
        {
            caster->SetDisableGravity(false);
            caster->SetFall(true);
            caster->SetPlayHoverAnim(false);

            // Force-resets client velocity to normal speed, forward, to kill residual Fel Rush momentum.
            float normalSpeed = caster->GetSpeed(MOVE_RUN);
            caster->KnockbackFrom(*caster, -normalSpeed, 0.0f);
        }
    }

    void Register() override
    {
        // EFFECT_9 (SPELL_AURA_MOD_MINIMUM_SPEED_RATE) only exists on 197923 (air/water) - this
        // never fires for 197922 (ground), which never disabled gravity in the first place.
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_fel_rush_dash_AuraScript::CalcSpeed, EFFECT_3, SPELL_AURA_MOD_MINIMUM_SPEED);
        if (m_scriptSpellId == SPELL_DH_FEL_RUSH_WATER_AIR)
            AfterEffectRemove += AuraEffectRemoveFn(spell_dh_fel_rush_dash_AuraScript::AfterRemove, EFFECT_9, SPELL_AURA_MOD_MINIMUM_SPEED_RATE,
                AURA_EFFECT_HANDLE_SEND_FOR_CLIENT_MASK);
    }
};

// 189110 - Infernal Strike
// Vengeance's mobility/defensive cooldown: leap to the target destination and slam down,
// dealing impact damage. The reference also grants a brief landing immunity from this same
// spell's OnCast, but that's the same missing SPELL_AURA_ALLOW_ONLY_ABILITY-driven mechanic
// already left unported for Metamorphosis's landing burst (see spell_dh_metamorphosis_immunity
// above) - the leap and impact damage below are unaffected.
class spell_dh_infernal_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_INFERNAL_STRIKE_JUMP, SPELL_DH_INFERNAL_STRIKE_IMPACT_DAMAGE });
    }

    SpellCastResult CheckDestination()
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
        WorldLocation const* dest = GetHitDest();
        if (!caster || !dest)
            return;

        caster->CastSpell(*dest, SPELL_DH_INFERNAL_STRIKE_JUMP, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dh_infernal_strike::CheckDestination);
        OnEffectHit += SpellEffectFn(spell_dh_infernal_strike::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 189111 - Infernal Strike (jump)
// Unlike Fel Rush (see spell_dh_fel_rush above), this one genuinely does use engine movement:
// real EFFECT_0 is SPELL_EFFECT_JUMP_CHARGE, which delays the HIT phase until the leap's movement
// finishes, so the impact damage only lands once the caster touches down.
class spell_dh_infernal_strike_jump : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_INFERNAL_STRIKE_IMPACT_DAMAGE, SPELL_DH_FLAME_CRASH, SPELL_DH_SIGIL_OF_FLAME_FLAME_CRASH });
    }

    void HandleImpact(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_DH_INFERNAL_STRIKE_IMPACT_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });

        // Flame Crash: Infernal Strike leaves a Sigil of Flame where it lands
        if (caster->HasAura(SPELL_DH_FLAME_CRASH))
            caster->CastSpell(caster, SPELL_DH_SIGIL_OF_FLAME_FLAME_CRASH, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        // real Infernal Strike (189111) EFFECT_0 is SPELL_EFFECT_JUMP_CHARGE, not CHARGE_DEST
        OnEffectHit += SpellEffectFn(spell_dh_infernal_strike_jump::HandleImpact, EFFECT_0, SPELL_EFFECT_JUMP_CHARGE);
    }
};

// 205630 - Illidan's Grasp
// Vengeance's signature mobility/utility spike: casting it on an unmarked enemy sticks a spike
// in them (the mark itself is this spell's own DB2 apply-aura effect data, no script needed for
// that half); casting it again on an already-marked target instead pulls them to the caster and
// deals damage.
// NOTE: the only available reference source tracks "did I mark this target" via
// a non-standard per-unit "who has my aura" list (TargetsWhoHasMyAuras/m_whoHasMyAuras) that
// doesn't exist anywhere in ArgusCore's engine. Substituted with a plain
// HasAura(SPELL_DH_ILLIDANS_GRASP, casterGuid) check on the explicit hit target, which answers
// the same "did I personally mark this target" question through a standard, already-used-
// throughout-this-file API instead.
class spell_dh_illidans_grasp : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_ILLIDANS_GRASP, SPELL_DH_ILLIDANS_GRASP_JUMP_DEST, SPELL_DH_ILLIDANS_GRASP_DAMAGE });
    }

    void HandleHit(SpellEffIndex effIndex)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        if (!target->HasAura(SPELL_DH_ILLIDANS_GRASP, caster->GetGUID()))
            return;

        PreventHitDefaultEffect(effIndex);
        target->RemoveAura(SPELL_DH_ILLIDANS_GRASP, caster->GetGUID());
        target->CastSpell(caster, SPELL_DH_ILLIDANS_GRASP_JUMP_DEST, true);
        target->CastSpell(caster, SPELL_DH_ILLIDANS_GRASP_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_illidans_grasp::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 192939 - Fel Mastery
// Grants Fury (234244, the talent's own energize spell) when Fel Rush damages at least one
// target. Once per Fel Rush: the aura's own 1 sec proc cooldown covers the other enemies hit.
class spell_dh_fel_mastery : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEL_MASTERY_ENERGIZE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_DH_FEL_RUSH_DMG;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_DH_FEL_MASTERY_ENERGIZE,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR).SetTriggeringAura(aurEff));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_fel_mastery::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_fel_mastery::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 232893 - Felblade
class spell_dh_felblade : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FELBLADE_CHARGE });
    }

    void HandleCharge(SpellEffIndex /*effIndex*/) const
    {
        uint32 spellToCast = GetCaster()->IsWithinMeleeRange(GetHitUnit()) ? SPELL_DH_FELBLADE_DAMAGE : SPELL_DH_FELBLADE_CHARGE;
        GetCaster()->CastSpell(GetHitUnit(), spellToCast, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_felblade::HandleCharge, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 213241 - Felblade Charge
class spell_dh_felblade_charge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FELBLADE_DAMAGE });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DH_FELBLADE_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_felblade_charge::HandleDamage, EFFECT_0, SPELL_EFFECT_CHARGE);
    }
};

// 203557 - Felblade (Vengeance cooldow reset proc aura)
// 236167 - Felblade (Havoc cooldow reset proc aura)
class spell_dh_felblade_cooldown_reset_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FELBLADE });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        GetTarget()->GetSpellHistory()->ResetCooldown(SPELL_DH_FELBLADE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_felblade_cooldown_reset_proc::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 204021 - Fiery Brand
// Brands the target with 207744 (damage reduction only), or with 207771 (periodic damage +
// damage reduction, spreading) when Burning Alive is talented.
class spell_dh_fiery_brand : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FIERY_BRAND_DEBUFF_RANK_1, SPELL_DH_FIERY_BRAND_DEBUFF_RANK_2, SPELL_DH_BURNING_ALIVE,
            SPELL_DH_FIERY_DEMISE_DEBUFF });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        uint32 brandSpellId = SPELL_DH_FIERY_BRAND_DEBUFF_RANK_1;
        if (Aura const* burningAlive = caster->GetAura(SPELL_DH_BURNING_ALIVE))
        {
            brandSpellId = SPELL_DH_FIERY_BRAND_DEBUFF_RANK_2;
            if (spell_dh_burning_alive_talent* talent = burningAlive->GetScript<spell_dh_burning_alive_talent>())
                talent->SetBrandedTarget(GetHitUnit()->GetGUID());
        }

        caster->CastSpell(GetHitUnit(), brandSpellId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });

        // Fiery Demise (artifact trait): the brand also raises the Fire damage its caster deals to the
        // target, by the trait's EFFECT_0 %, for as long as the brand itself lasts
        if (AuraEffect const* fieryDemise = caster->GetAuraEffect(SPELL_DH_FIERY_DEMISE, EFFECT_0))
        {
            caster->CastSpell(GetHitUnit(), SPELL_DH_FIERY_DEMISE_DEBUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell(),
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, fieryDemise->GetAmount() } }
            });

            Aura const* brand = GetHitUnit()->GetAura(brandSpellId, caster->GetGUID());
            Aura* demise = GetHitUnit()->GetAura(SPELL_DH_FIERY_DEMISE_DEBUFF, caster->GetGUID());
            if (brand && demise && brand->GetDuration() > 0)
            {
                demise->SetMaxDuration(brand->GetMaxDuration());
                demise->SetDuration(brand->GetDuration());
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_fiery_brand::HandleDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 206416 - First Blood
class spell_dh_first_blood : public AuraScript
{
public:
    ObjectGuid const& GetFirstTarget() const { return _firstTargetGUID; }
    void SetFirstTarget(ObjectGuid const& targetGuid) { _firstTargetGUID = targetGuid; }

private:
    void Register() override
    {
    }

private:
    ObjectGuid _firstTargetGUID;
};

// 209258 - Last Resort
// 178963, 203794, 228532 - Consume Soul
// The Fury/Pain refund is gated behind Demonic Appetite - without that talent, this effect
// shouldn't fire at all.
class spell_dh_consume_soul : public SpellScript
{
    void PreventPower(SpellEffIndex effIndex)
    {
        Unit* caster = GetCaster();
        if (caster && !caster->HasAura(SPELL_DH_DEMONIC_APPETITE))
            PreventHitEffect(effIndex);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dh_consume_soul::PreventPower, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectHitTarget += SpellEffectFn(spell_dh_consume_soul::PreventPower, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunch += SpellEffectFn(spell_dh_consume_soul::PreventPower, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunchTarget += SpellEffectFn(spell_dh_consume_soul::PreventPower, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 206478 - Demonic Appetite (Havoc talent passive): Chaos Strike/Annihilation main-hand crits
// spawn a Lesser Soul Fragment. The Fury refund on consuming it is already handled by
// spell_dh_consume_soul above (which already gates Consume Soul's own EFFECT_1 Fury trigger
// behind HasAura(SPELL_DH_DEMONIC_APPETITE)) - this class only needs to add the missing
// crit-triggers-fragment-spawn half, bound directly to the talent's own always-active passive
// aura, matching the file's established "baseline passive with proc logic on its own id" idiom
// (e.g. Frozen Veins in spell_mage.cpp). Confirmed via two independent reference sources (identical
// implementations). Casts SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_1 (228533), the
// Havoc "lesser" fragment trigger - not SPELL_DH_SHATTER_SOUL_HAVOC_NORMAL_CAST, which the
// on-kill passive already uses for the "big" fragment. Checks ArgusCore's own
// SPELL_DH_CHAOS_STRIKE_OH/SPELL_DH_ANNIHILATION_OH (199547/201428) - despite the differing
// names, these are the exact same ids the references check under their own
// (inverted-relative-to-ArgusCore) MAIN_HAND-labeled constants; checking only one hand's hit
// id per cast avoids double-proccing per Chaos Strike/Annihilation cast.
class spell_dh_demonic_appetite : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_1 });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() &&
              (eventInfo.GetSpellInfo()->Id == SPELL_DH_CHAOS_STRIKE_OH ||
               eventInfo.GetSpellInfo()->Id == SPELL_DH_ANNIHILATION_OH);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_1, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_demonic_appetite::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_demonic_appetite::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 211053 - Fel Barrage (Havoc capstone talent): channeled AOE whose duration/damage scales
// with how many Fel Barrage charges the caster had banked when the channel began (built up via
// spell_dh_fel_barrage_proc below). Confirmed via two independent reference sources (identical
// implementations). ArgusCore's SpellHistory has no direct "current charge count" getter
// (unlike the reference's GetChargeCount) - counted the same way this project's own
// spell_paladin.cpp already does elsewhere (loop HasCharge/ConsumeCharge), which also
// naturally consumes them - matching Fel Barrage's real "consumes all banked charges on cast"
// design. Translated Unit::CastCustomSpell (doesn't exist in ArgusCore) to
// CastSpellExtraArgs/AddSpellMod.
class spell_dh_fel_barrage : public AuraScript
{
    int32 _charges = 0;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEL_BARRAGE_DMG });
    }

    bool Load() override
    {
        Unit* caster = GetCaster();
        if (!caster)
            return true;

        SpellHistory* history = caster->GetSpellHistory();
        uint32 chargeCategoryId = GetSpellInfo()->ChargeCategoryId;

        // bounded: ConsumeCharge does nothing when the category has no recovery time, and HasCharge then stays true
        _charges = 0;
        int32 maxCharges = history->GetMaxCharges(chargeCategoryId);
        while (_charges < maxCharges && history->HasCharge(chargeCategoryId))
        {
            history->ConsumeCharge(chargeCategoryId);
            ++_charges;
        }

        return true;
    }

    void HandleTrigger(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_DH_FEL_BARRAGE_DMG, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT1, _charges));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_fel_barrage::HandleTrigger, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 211052 - Fel Barrage (damage): scales per tick by the charge count passed via
// SPELLVALUE_BASE_POINT1 from spell_dh_fel_barrage above - deliberately NOT
// SPELLVALUE_BASE_POINT0/GetEffectValue(), since EFFECT_0 on this spell is itself the
// SCHOOL_DAMAGE effect being scaled (the same EFFECT_0-collision problem already solved for
// Spirit Bomb above, avoided here more directly via GetSpellValue()->EffectBasePoints[1],
// which exists in ArgusCore and isn't tied to any single effect index).
class spell_dh_fel_barrage_damage : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        int32 chargesUsed = GetSpellValue()->EffectBasePoints[EFFECT_1];
        if (chargesUsed > 0)
            SetHitDamage(GetHitDamage() * chargesUsed / 5);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_fel_barrage_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 222703 - Fel Mastery (the Fel Barrage charge-builder passive): Blade Dance/Death Sweep,
// Chaos Strike/Annihilation, and Eye Beam landing restores a Fel Barrage charge, banked for
// the next Fel Barrage cast above. Excludes Blade Dance/Death Sweep's own multiple per-cast
// sub-hits (199552/200685/210153/210155 - no named constants exist for these in ArgusCore
// either) and Fel Barrage's own damage (SPELL_DH_FEL_BARRAGE_DMG) from re-triggering itself.
// Confirmed via two independent reference sources (identical implementations).
class spell_dh_fel_barrage_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FEL_BARRAGE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (!eventInfo.GetSpellInfo())
            return false;

        static std::vector<uint32> const excluded =
        {
            199552, 200685, 210153, 210155, SPELL_DH_FEL_BARRAGE_DMG
        };
        return std::find(excluded.begin(), excluded.end(), eventInfo.GetSpellInfo()->Id) == excluded.end();
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_DH_FEL_BARRAGE, DIFFICULTY_NONE)->ChargeCategoryId);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_fel_barrage_proc::CheckProc);
        // real Fel Barrage Proc (222703) EFFECT_0 is SPELL_AURA_DUMMY, not PROC_TRIGGER_SPELL
        OnEffectProc += AuraEffectProcFn(spell_dh_fel_barrage_proc::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 203794, 210042 - Consume Soul (Vengeance: Lesser Soul Fragment / Soul Fragment), also bound to 208015
// Everything that happens "each time you consume a Soul Fragment" for Vengeance. 208015 (fragment of a
// Demon) only triggers 210042 and its damage buff, so it is skipped here to count the fragment once.
class spell_dh_consume_soul_vengeance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_GLUTTONY_BUFF, SPELL_DH_PAINBRINGER_BUFF, SPELL_DH_DEMON_SPIKES_TRIGGER,
                SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM })
            && ValidateSpellEffect({ { SPELL_DH_SOUL_BARRIER, EFFECT_1 }, { SPELL_DH_FUELED_BY_PAIN_TALENT, EFFECT_1 } });
    }

    // Fueled by Pain (213017, artifact trait): "You have a chance to activate Metamorphosis for $s2 sec
    // each time you consume a Soul Fragment." The chance is the trait's own real PPM rate (SpellProcsPerMinute);
    // nothing in its proc data ties it to the consume spells, so the roll is made here.
    static void RollFueledByPain(Unit* caster)
    {
        Aura* fueledByPain = caster->GetAura(SPELL_DH_FUELED_BY_PAIN_TALENT);
        if (!fueledByPain)
            return;

        TimePoint now = GameTime::Now();
        bool activated = roll_chance_f(fueledByPain->CalcPPMProcChance(caster));
        fueledByPain->SetLastProcAttemptTime(now);
        if (!activated)
            return;

        fueledByPain->SetLastProcSuccessTime(now);

        AuraEffect const* seconds = fueledByPain->GetEffect(EFFECT_1);
        if (!seconds)
            return;

        int32 duration = seconds->GetAmount() * IN_MILLISECONDS;
        if (Aura* metamorphosis = caster->GetAura(SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM))
        {
            // already transformed: the granted time is added
            duration += metamorphosis->GetDuration();
            if (duration > metamorphosis->GetMaxDuration())
                metamorphosis->SetMaxDuration(duration);
            metamorphosis->SetDuration(duration);
            return;
        }

        // Lingering Ordeal lengthens Metamorphosis through a duration modifier, which a fixed duration skips
        if (AuraEffect const* lingeringOrdeal = caster->GetAuraEffect(SPELL_DH_FUELED_BY_PAIN_LINGERING_ORDEAL, EFFECT_0))
            duration += lingeringOrdeal->GetAmount();

        caster->CastSpell(caster, SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, duration } }
        });
    }

    void HandleCast()
    {
        if (GetSpellInfo()->Id == SPELL_DH_CONSUME_SOUL_VENGEANCE_DEMON_HEAL)
            return;

        Unit* caster = GetCaster();

        if (caster->HasAura(SPELL_DH_GLUTTONY))
            caster->CastSpell(caster, SPELL_DH_GLUTTONY_BUFF, true);

        // Soul Barrier: "Consuming a Soul Fragment adds ${$s2/100*$AP} to the shield" (EFFECT_1, 2.5 x AP)
        if (Aura* soulBarrier = caster->GetAura(SPELL_DH_SOUL_BARRIER))
            if (AuraEffect* absorb = soulBarrier->GetEffect(EFFECT_0))
                absorb->ChangeAmount(absorb->GetAmount()
                    + int32(soulBarrier->GetSpellInfo()->GetEffect(EFFECT_1).BonusCoefficientFromAP * caster->GetTotalAttackPowerValue(BASE_ATTACK)));

        // Feed the Demon: "reduces the remaining cooldown of Demon Spikes by 1 sec"
        if (caster->HasAura(SPELL_DH_FEED_THE_DEMON))
            caster->GetSpellHistory()->ModifyChargeRecoveryTime(
                sSpellMgr->AssertSpellInfo(SPELL_DH_DEMON_SPIKES_TRIGGER, DIFFICULTY_NONE)->ChargeCategoryId, -1s);

        // Painbringer (artifact trait): stacking damage reduction per fragment
        if (caster->HasAura(SPELL_DH_PAINBRINGER))
            caster->CastSpell(caster, SPELL_DH_PAINBRINGER_BUFF, TRIGGERED_FULL_MASK);

        RollFueledByPain(caster);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_dh_consume_soul_vengeance::HandleCast);
    }
};

// 178963, 228532, 202644 - Consume Soul (Havoc: Soul Fragment / Lesser Soul Fragment / fragment of a Demon)
// Feast on the Souls (201468, artifact trait): consuming a Soul Fragment reduces the remaining cooldown of
// Eye Beam and Chaos Nova by EFFECT_0 ms.
class spell_dh_consume_soul_havoc : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_DH_FEAST_ON_THE_SOULS, EFFECT_0);
    }

    void HandleCast()
    {
        Unit* caster = GetCaster();
        AuraEffect const* feastOnTheSouls = caster->GetAuraEffect(SPELL_DH_FEAST_ON_THE_SOULS, EFFECT_0);
        if (!feastOnTheSouls)
            return;

        Milliseconds reduction = Milliseconds(feastOnTheSouls->GetAmount());
        caster->GetSpellHistory()->ModifyCooldown(SPELL_DH_EYE_BEAM, -reduction);
        caster->GetSpellHistory()->ModifyCooldown(SPELL_DH_CHAOS_NOVA, -reduction);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_dh_consume_soul_havoc::HandleCast);
    }
};

// 207760 - Burning Alive (target selector)
// Cast by the Demon Hunter on the branded enemy from each tick of 207771: picks one enemy
// around it that does not carry this Demon Hunter's brand yet and brands it. The periodic damage
// of the new brand comes from 207771's own attack power coefficient.
class spell_dh_burning_alive : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FIERY_BRAND_DEBUFF_RANK_2 });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([casterGuid = GetCaster()->GetGUID()](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || unit->HasAura(SPELL_DH_FIERY_BRAND_DEBUFF_RANK_2, casterGuid);
        });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DH_FIERY_BRAND_DEBUFF_RANK_2,
            TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dh_burning_alive::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_dh_burning_alive::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 227225 - Soul Barrier
// - the absorb shield scales with attack power by EFFECT_0's own coefficient (22.5);
// - "Consumes all Soul Fragments within $s4 yds" (EFFECT_3), each adding to the shield (see
//   spell_dh_consume_soul_vengeance);
// - "Soul Barrier's absorption cannot be reduced below ${$s3/100*$AP}" (EFFECT_2, 3 x AP): the shield
//   never drops under that amount while the aura lasts.
class spell_dh_soul_barrier : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        // the amount changes with fragments and damage, periodic recalculation must not reset it
        canBeRecalculated = false;

        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (player)
            amount = int32(GetEffectInfo(EFFECT_0).BonusCoefficientFromAP * player->GetTotalAttackPowerValue(BASE_ATTACK));
    }

    void ConsumeFragments(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        ConsumeSoulFragmentsInRange(target, float(GetEffectInfo(EFFECT_3).CalcValue(target)));
    }

    void HandleAbsorb(AuraEffect* aurEff, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* target = GetTarget();

        // done by hand, the default handling would remove the aura once the shield is used up
        PreventDefaultAction();

        absorbAmount = std::min(absorbAmount, dmgInfo.GetDamage());
        dmgInfo.AbsorbDamage(absorbAmount);

        int32 minimum = int32(GetEffectInfo(EFFECT_2).BonusCoefficientFromAP * target->GetTotalAttackPowerValue(BASE_ATTACK));
        aurEff->ChangeAmount(std::max(aurEff->GetAmount() - int32(absorbAmount), minimum));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dh_soul_barrier::CalcAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        AfterEffectApply += AuraEffectApplyFn(spell_dh_soul_barrier::ConsumeFragments, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dh_soul_barrier::HandleAbsorb, EFFECT_0);
    }
};

class spell_dh_last_resort : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_UNCONTAINED_FEL, SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleAbsorb(AuraEffect const* /*aurEff*/, DamageInfo const& /*dmgInfo*/, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_DH_UNCONTAINED_FEL))
        {
            absorbAmount = 0;
            return;
        }

        PreventDefaultAction();

        CastSpellExtraArgs castArgs = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD;

        target->CastSpell(target, SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM, castArgs);
        target->CastSpell(target, SPELL_DH_UNCONTAINED_FEL, castArgs);

        target->SetHealth(target->CountPctFromMaxHealth(GetEffectInfo(EFFECT_1).CalcValue(target)));
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dh_last_resort::HandleAbsorb, EFFECT_0);
    }
};

// 188499 - Blade Dance
// 210152 - Death Sweep
class spell_dh_blade_dance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FIRST_BLOOD });
    }

    void DecideFirstTarget(std::list<WorldObject*>& targetList)
    {
        if (targetList.empty())
            return;

        Aura* aura = GetCaster()->GetAura(SPELL_DH_FIRST_BLOOD);
        if (!aura)
            return;

        ObjectGuid firstTargetGUID = ObjectGuid::Empty;
        ObjectGuid selectedTarget = GetCaster()->GetTarget();

        // Prefer the selected target if he is one of the enemies
        if (targetList.size() > 1 && !selectedTarget.IsEmpty())
        {
            auto it = std::find_if(targetList.begin(), targetList.end(), [selectedTarget](WorldObject* object)
            {
                return object->GetGUID() == selectedTarget;
            });
            if (it != targetList.end())
                firstTargetGUID = (*it)->GetGUID();
        }

        if (firstTargetGUID.IsEmpty())
            firstTargetGUID = targetList.front()->GetGUID();

        if (spell_dh_first_blood* script = aura->GetScript<spell_dh_first_blood>())
            script->SetFirstTarget(firstTargetGUID);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dh_blade_dance::DecideFirstTarget, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 199552 - Blade Dance
// 200685 - Blade Dance
// 210153 - Death Sweep
// 210155 - Death Sweep
class spell_dh_blade_dance_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_FIRST_BLOOD });
    }

    void HandleHitTarget()
    {
        int32 damage = GetHitDamage();

        // First Blood: bonus damage to the caster's selected target (same logic as LegionCore reference).
        // Using GetTarget() is reliable regardless of whether spell_dh_blade_dance fired on the main cast.
        if (AuraEffect const* aurEff = GetCaster()->GetAuraEffect(SPELL_DH_FIRST_BLOOD, EFFECT_0))
            if (GetHitUnit()->GetGUID() == GetCaster()->GetTarget())
                AddPct(damage, aurEff->GetAmount());

        // Balanced Blades (artifact trait): EFFECT_0 % more damage for each target within the radius
        if (AuraEffect const* balancedBlades = GetCaster()->GetAuraEffect(SPELL_DH_BALANCED_BLADES, EFFECT_0))
            AddPct(damage, balancedBlades->GetAmount() * int32(GetUnitTargetCountForEffect(EFFECT_1)));

        SetHitDamage(damage);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dh_blade_dance_damage::HandleHitTarget);
    }
};

// 131347 - Glide
class spell_dh_glide : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_GLIDE_KNOCKBACK, SPELL_DH_GLIDE_DURATION, SPELL_DH_VENGEFUL_RETREAT_TRIGGER, SPELL_DH_FEL_RUSH });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        if (caster->IsMounted() || caster->GetVehicleBase())
            return SPELL_FAILED_DONT_REPORT;

        if (!caster->IsFalling())
            return SPELL_FAILED_NOT_ON_GROUND;

        return SPELL_CAST_OK;
    }

    void HandleCast()
    {
        Player* caster = GetCaster()->ToPlayer();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_DH_GLIDE_KNOCKBACK, true);
        caster->CastSpell(caster, SPELL_DH_GLIDE_DURATION, true);

        caster->GetSpellHistory()->StartCooldown(sSpellMgr->AssertSpellInfo(SPELL_DH_VENGEFUL_RETREAT_TRIGGER, GetCastDifficulty()), 0, nullptr, false, 250ms);
        caster->GetSpellHistory()->StartCooldown(sSpellMgr->AssertSpellInfo(SPELL_DH_FEL_RUSH, GetCastDifficulty()), 0, nullptr, false, 250ms);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dh_glide::CheckCast);
        BeforeCast += SpellCastFn(spell_dh_glide::HandleCast);
    }
};

// 131347 - Glide
class spell_dh_glide_AuraScript : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_GLIDE_DURATION });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAura(SPELL_DH_GLIDE_DURATION);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_glide_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_FEATHER_FALL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 197154 - Glide
class spell_dh_glide_timer : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_GLIDE });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAura(SPELL_DH_GLIDE);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_glide_timer::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 258920 - Immolation Aura
// The periodic damage tick is handled entirely by this spell's own DB2 effect data - this only
// shortens the purely-cosmetic glow visual (201122) to match the buff's real 6s duration
// instead of the visual spell's own default 10s, then hides its (now-redundant) buff icon.
class spell_dh_immolation_aura : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_IMMOLATION_AURA, SPELL_DH_IMMOLATION_AURA_VISUAL });
    }

    void ApplyVisual(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_DH_IMMOLATION_AURA_VISUAL, true);

        if (Aura* visual = caster->GetAura(SPELL_DH_IMMOLATION_AURA_VISUAL))
        {
            visual->SetDuration(6000);
            caster->RemoveVisibleAura(visual->GetApplicationOfTarget(caster->GetGUID()));
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dh_immolation_aura::ApplyVisual, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 202138 - Sigil of Chains
// 204596 - Sigil of Flame
// 207684 - Sigil of Misery
// 202137 - Sigil of Silence
template<uint32 TriggerSpellId, uint32 TriggerSpellId2 = 0>
struct areatrigger_dh_generic_sigil : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnRemove() override
    {
        if (Unit* caster = at->GetCaster())
        {
            caster->CastSpell(at->GetPosition(), TriggerSpellId);
            if constexpr (TriggerSpellId2 != 0)
                caster->CastSpell(at->GetPosition(), TriggerSpellId2);
        }
    }
};

// 208673 - Sigil of Chains
class spell_dh_sigil_of_chains : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SIGIL_OF_CHAINS_SLOW, SPELL_DH_SIGIL_OF_CHAINS_GRIP });
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/)
    {
        if (WorldLocation const* loc = GetExplTargetDest())
        {
            GetCaster()->CastSpell(GetHitUnit(), SPELL_DH_SIGIL_OF_CHAINS_SLOW, true);
            GetHitUnit()->CastSpell(loc->GetPosition(), SPELL_DH_SIGIL_OF_CHAINS_GRIP, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_sigil_of_chains::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 207685 - Sigil of Misery (fear)
// Breaks the fear early once the target has taken more than 10% of its max health in cumulative
// damage while feared - standard "fear breaks on sufficient damage" behavior, which isn't
// automatic engine behavior and needs to be tracked explicitly.
// NOTE: the reference tracks the running damage total via `Aura::Variables`, a generic runtime
// key-value scripting-storage member that doesn't exist anywhere in ArgusCore's engine. Since
// an AuraScript instance already lives for exactly one aura application's lifetime, a plain
// member variable on the script class itself does the same job with no functional difference.
class spell_dh_sigil_of_misery_fear : public AuraScript
{
    uint64 _damage = 0;

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Unit* target = eventInfo.GetActionTarget();
        if (!target || !eventInfo.GetDamageInfo())
            return false;

        _damage += eventInfo.GetDamageInfo()->GetDamage();
        if (_damage > target->CountPctFromMaxHealth(10))
            if (Aura* fear = GetAura())
                fear->SetDuration(0);

        return true;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_sigil_of_misery_fear::CheckProc);
    }
};

// 202443 - Anguish
// On aura removal fires accumulated stacks as a single burst hit.
class spell_dh_anguish : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_ANGUISH_DAMAGE });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_DH_ANGUISH_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, int32(GetStackAmount()) } }
        });
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_dh_anguish::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 202446 - Anguish
// Multiplies base damage by the stack count forwarded via SPELLVALUE_BASE_POINT0.
class spell_dh_anguish_damage : public SpellScript
{
    void HandleOnHit()
    {
        if (GetHitUnit())
            SetHitDamage(GetHitDamage() * GetSpellValue()->EffectBasePoints[EFFECT_0]);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dh_anguish_damage::HandleOnHit);
    }
};

// 206491 - Nemesis
// When the marked target dies, apply a long-duration damage bonus matching its creature type.
class spell_dh_nemesis : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            SPELL_DH_NEMESIS_HUMANOIDS,  SPELL_DH_NEMESIS_DEMONS,     SPELL_DH_NEMESIS_ABERRATIONS,
            SPELL_DH_NEMESIS_BEASTS,     SPELL_DH_NEMESIS_CRITTERS,   SPELL_DH_NEMESIS_DRAGONKIN,
            SPELL_DH_NEMESIS_ELEMENTALS, SPELL_DH_NEMESIS_GIANTS,     SPELL_DH_NEMESIS_MECHANICALS,
            SPELL_DH_NEMESIS_UNDEAD
        });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target)
            return;

        uint32 spellId = 0;
        switch (target->GetCreatureType())
        {
            case CREATURE_TYPE_HUMANOID:   spellId = SPELL_DH_NEMESIS_HUMANOIDS;   break;
            case CREATURE_TYPE_DEMON:      spellId = SPELL_DH_NEMESIS_DEMONS;      break;
            case CREATURE_TYPE_ABERRATION: spellId = SPELL_DH_NEMESIS_ABERRATIONS; break;
            case CREATURE_TYPE_BEAST:      spellId = SPELL_DH_NEMESIS_BEASTS;      break;
            case CREATURE_TYPE_CRITTER:    spellId = SPELL_DH_NEMESIS_CRITTERS;    break;
            case CREATURE_TYPE_DRAGONKIN:  spellId = SPELL_DH_NEMESIS_DRAGONKIN;   break;
            case CREATURE_TYPE_ELEMENTAL:  spellId = SPELL_DH_NEMESIS_ELEMENTALS;  break;
            case CREATURE_TYPE_GIANT:      spellId = SPELL_DH_NEMESIS_GIANTS;      break;
            case CREATURE_TYPE_MECHANICAL: spellId = SPELL_DH_NEMESIS_MECHANICALS; break;
            case CREATURE_TYPE_UNDEAD:     spellId = SPELL_DH_NEMESIS_UNDEAD;      break;
            default: return;
        }

        // Duration comes from the buff spell data (300 sec in 7.3.5).
        caster->CastSpell(caster, spellId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void Register() override
    {
        // real Nemesis (206491) EFFECT_0 is SPELL_AURA_MOD_SCHOOL_MASK_DAMAGE_FROM_CASTER, not MOD_DAMAGE_PERCENT_TAKEN
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_nemesis::OnRemove, EFFECT_0, SPELL_AURA_MOD_SCHOOL_MASK_DAMAGE_FROM_CASTER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 205478 - Desperate Instincts
// Automatically casts Blur when the DH falls below 35% HP (respects Blur's cooldown).
class spell_dh_desperate_instincts : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_BLUR_TRIGGER });
    }

    void HandleTrigger(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (caster->GetHealthPct() >= 35.f)
        {
            Remove();
            return;
        }

        if (!caster->GetSpellHistory()->HasCooldown(SPELL_DH_BLUR_TRIGGER))
            caster->CastSpell(caster, SPELL_DH_BLUR_TRIGGER, CastSpellExtraArgsInit{
                // Respect category cooldown so Blur can only auto-fire once per real cooldown.
                .TriggerFlags = TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD)
            });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_desperate_instincts::HandleTrigger, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 205604 - Reverse Magic (Honor Talent)
// Strips all dispellable magic/poison effects from the target and copies them back to their original caster.
class spell_dh_reverse_magic : public SpellScript
{
    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        uint32 const dispelMask = (1 << DISPEL_MAGIC) | (1 << DISPEL_POISON);
        DispelChargesList dispelList;
        target->GetDispellableAuraList(caster, dispelMask, dispelList);
        if (dispelList.empty())
            return;

        float const range = GetSpellInfo()->GetEffect(EFFECT_0).CalcValue(caster);

        for (DispelableAura& dispelEntry : dispelList)
        {
            Aura* aura = dispelEntry.GetAura();
            if (!aura)
                continue;

            Unit* origCaster = aura->GetCaster();
            if (origCaster && caster->GetDistance(origCaster) <= range)
            {
                if (Aura* reflected = origCaster->AddAura(aura->GetSpellInfo()->Id, origCaster))
                {
                    reflected->SetStackAmount(aura->GetStackAmount());
                    reflected->SetDuration(aura->GetDuration());
                    for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
                        if (AuraEffect* dst = reflected->GetEffect(i))
                            if (AuraEffect const* src = aura->GetEffect(i))
                            {
                                dst->SetAmount(src->GetAmount());
                                dst->SetPeriodicTimer(src->GetPeriodicTimer());
                            }
                }
            }

            target->RemoveAurasDueToSpellByDispel(aura->GetId(), SPELL_DH_REVERSE_MAGIC, aura->GetCasterGUID(), caster);
        }
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dh_reverse_magic::HandleOnHit);
    }
};

// 206966 - Fel Lance (Honor Talent)
// Deals damage equal to a percentage of the target's maximum health.
class spell_dh_fel_lance : public SpellScript
{
    void HandleDamage(SpellEffIndex effIndex)
    {
        if (Unit* target = GetHitUnit())
            SetHitDamage(target->CountPctFromMaxHealth(GetSpellInfo()->GetEffect(effIndex).CalcValue(GetCaster())));
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dh_fel_lance::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 206650 - Eye of Leotheras (Honor Talent)
// Damages the target for a percentage of their max HP ("$206650m1% of their health": this spell's own
// EFFECT_0, not the mark's) and refreshes the Eye of Leotheras mark.
class spell_dh_eye_of_leotheras : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_EYE_OF_LEOTHERAS_MARK });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        SetHitDamage(target->CountPctFromMaxHealth(GetEffectInfo(EFFECT_0).CalcValue(GetCaster())));

        if (Aura* mark = target->GetAura(SPELL_DH_EYE_OF_LEOTHERAS_MARK))
            mark->SetDuration(mark->GetMaxDuration());
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dh_eye_of_leotheras::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 203704 - Mana Break (Honor Talent)
// Deals damage scaled by how much mana the target is missing (more missing mana = more damage).
class spell_dh_mana_break : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        int32 basePercent = GetSpellInfo()->GetEffect(EFFECT_0).CalcValue(GetCaster());

        if (target->GetMaxPower(POWER_MANA) > 0)
        {
            float missingManaPct = 100.f - target->GetPowerPct(POWER_MANA);
            basePercent += int32(missingManaPct * 0.2f);

            int32 const cap = GetSpellInfo()->GetEffect(EFFECT_3).CalcValue(GetCaster());
            if (basePercent > cap)
                basePercent = cap;
        }

        SetHitDamage(target->CountPctFromMaxHealth(basePercent));
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dh_mana_break::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 235904 - Mana Rift (Honor Talent)
// Deals max HP damage and burns mana proportional to the target's max mana pool.
class spell_dh_mana_rift : public SpellScript
{
    void HandleDamage(SpellEffIndex effIndex)
    {
        if (Unit* target = GetHitUnit())
            SetHitDamage(target->CountPctFromMaxHealth(GetSpellInfo()->GetEffect(effIndex).CalcValue(GetCaster())));
    }

    void HandleMana(SpellEffIndex effIndex)
    {
        if (Unit* target = GetHitUnit())
            SetEffectValue(CalculatePct(target->GetMaxPower(POWER_MANA), GetSpellInfo()->GetEffect(effIndex).CalcValue(GetCaster())));
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dh_mana_rift::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectLaunchTarget += SpellEffectFn(spell_dh_mana_rift::HandleMana, EFFECT_1, SPELL_EFFECT_POWER_BURN);
    }
};

// 203782 - Shear (Vengeance's basic Chi-generator): 20% chance on hit to spawn a Lesser Soul
// Fragment. Confirmed via two independent reference sources, which drive this off a separate always-on
// "Shear Proc" passive (203783) with its own proc-check against Shear's spell id - simplified
// here to a direct OnHit roll on Shear itself instead, avoiding a dependency on unconfirmed
// passive-granting data for 203783. Casts SPELL_DH_SHATTER_SOUL (209980), the Vengeance
// "lesser" fragment trigger - not currently used by the on-kill path below (which only uses
// the "big" _1/_2 variants) - routing through the already-existing spell_dh_shatter_soul
// AreaTrigger-spawn chain two-stages below.
class spell_dh_shear : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SHATTER_SOUL });
    }

    void HandleOnHit()
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 chance = 20;

        // Shatter the Souls (artifact trait): EFFECT_0 % more chance while below 50% health
        if (AuraEffect const* shatterTheSouls = caster->GetAuraEffect(SPELL_DH_SHATTER_THE_SOULS, EFFECT_0))
            if (caster->HealthBelowPct(50))
                chance += shatterTheSouls->GetAmount();

        if (roll_chance_i(chance))
            caster->CastSpell(caster, SPELL_DH_SHATTER_SOUL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dh_shear::HandleOnHit);
    }
};

// 209795 - Fracture (Vengeance's alternate builder): spawns 2 Soul Fragments directly, at
// higher cost/cooldown than Shear's chance-based 1. Confirmed via two independent reference sources
// (identical implementations - both use CastCustomSpell with SPELLVALUE_TRIGGER_SPELL against
// a shared "missile" spell, neither of which exists in ArgusCore; simplified here to casting
// SPELL_DH_SHATTER_SOUL directly twice, matching the already-established
// spell_dh_shattered_souls::OnProc pattern below instead).
class spell_dh_fracture : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SHATTER_SOUL });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_DH_SHATTER_SOUL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        caster->CastSpell(caster, SPELL_DH_SHATTER_SOUL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_fracture::HandleOnHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 178940 - Shattered Souls (Havoc passive)
// 204254 - Shattered Souls (Vengeance passive)
// On kill, spawns a soul fragment AreaTrigger at the enemy's location.
class spell_dh_shattered_souls : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            SPELL_DH_SHATTER_SOUL_HAVOC_NORMAL_CAST, SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_2,
            SPELL_DH_SHATTER_SOUL_2, SPELL_DH_SHATTER_SOUL_1
        });
    }

    void OnProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        Unit* caster = GetCaster();
        Unit* target = eventInfo.GetActionTarget();
        if (!caster || !target)
            return;

        bool isDemon = target->GetCreatureType() == CREATURE_TYPE_DEMON;

        if (GetId() == SPELL_DH_SHATTERED_SOULS_HAVOC_KILL)
        {
            uint32 fragSpell = isDemon ? SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_2 : SPELL_DH_SHATTER_SOUL_HAVOC_NORMAL_CAST;
            caster->CastSpell(caster, fragSpell, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        }
        else // Vengeance
        {
            uint32 fragSpell = isDemon ? SPELL_DH_SHATTER_SOUL_2 : SPELL_DH_SHATTER_SOUL_1;
            caster->CastSpell(caster, fragSpell, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_shattered_souls::OnProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 209980 - Shattered Soul (lesser, Vengeance)  209981 - (big, Vengeance)
// 210038 - (big demon, Vengeance)  228533 - (lesser, Havoc)
// 237867 - (big demon, Havoc)      209651 - (big, Havoc)
// Spawns the matching soul fragment AreaTrigger at the spell destination.
class spell_dh_shatter_soul : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({
            SPELL_DH_SHATTERED_SOUL,
            SPELL_DH_SHATTER_SOUL_AT_HAVOC_LESSER,  SPELL_DH_SHATTER_SOUL_AT_VENGEANCE_DEMON,
            SPELL_DH_SHATTER_SOUL_AT_VENGEANCE_NORMAL, SPELL_DH_SHATTER_SOUL_AT_HAVOC_DEMON,
            SPELL_DH_SHATTER_SOUL_AT_HAVOC_NORMAL
        });
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        WorldLocation const* loc = GetExplTargetDest();
        if (!caster || !loc)
            return;

        uint32 atSpell = 0;
        switch (GetSpellInfo()->Id)
        {
            case SPELL_DH_SHATTER_SOUL:                           atSpell = SPELL_DH_SHATTERED_SOUL;                  break; // lesser Vengeance
            case SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_1: atSpell = SPELL_DH_SHATTER_SOUL_AT_HAVOC_LESSER;    break; // lesser Havoc
            case SPELL_DH_SHATTER_SOUL_2:                         atSpell = SPELL_DH_SHATTER_SOUL_AT_VENGEANCE_DEMON; break; // big demon Vengeance
            case SPELL_DH_SHATTER_SOUL_1:                         atSpell = SPELL_DH_SHATTER_SOUL_AT_VENGEANCE_NORMAL;break; // big Vengeance
            case SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_2: atSpell = SPELL_DH_SHATTER_SOUL_AT_HAVOC_DEMON;     break; // big demon Havoc
            case SPELL_DH_SHATTER_SOUL_HAVOC_NORMAL_CAST:         atSpell = SPELL_DH_SHATTER_SOUL_AT_HAVOC_NORMAL;   break; // big Havoc
            default: return;
        }

        caster->CastSpell(*loc, atSpell, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dh_shatter_soul::HandleHitTarget, EFFECT_1, SPELL_EFFECT_TRIGGER_MISSILE);
    }
};

// Soul Fragment pickup zones - the AreaTriggerAI for the 6 ground-fragment spells above
// (SPELL_DH_SOUL_FRAGMENT_*). The spec/fragment-type distinction is already fully resolved by
// the time any of these six casts, upstream in spell_dh_shattered_souls (on-kill proc, spec
// picked via GetId()), spell_dh_demonic_appetite (Havoc lesser), and spell_dh_shatter_soul's own
// switch (each of the 6 originating "Shatter Soul" casts maps 1:1 to exactly one of these) - so
// unlike the reference cores' simpler 3-id scheme (which re-checks GetSpecializationId() here
// because their fragments aren't spec-split), at->GetSpellId() alone already tells us exactly
// which Consume Soul spell to cast, no re-check needed (GetConsumeSoulSpell at the top of the file,
// shared with the abilities that consume fragments from a distance).
// The Havoc fragment of a kill and the Lesser Soul Fragment used each other's consume spell, and the
// Vengeance fragment of a kill used the Lesser Soul Fragment's, so they healed for the wrong amount.
struct areatrigger_dh_shattered_souls : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || caster != unit)
            return;

        ConsumeSoulFragment(caster, at);
    }
};

// 247454 - Spirit Bomb
// "Consume all Soul Fragments within $s1 yds and then explode, afflicting nearby enemies with Frailty
// (247456) and damaging them for $247455s1 Fire per fragment."
// The fragments are the area triggers of the Soul Fragment spells (see GetSoulFragmentsInRange); the
// script used to look them up by the ids of the missiles that create them, found none and always
// failed the cast. They are consumed like any other fragment, so they also heal.
//
// The consumed count is handed to the damage spell (247455) through the caster's
// SPELL_DH_SOUL_FRAGMENT_COUNTER stack count rather than a SPELLVALUE_BASE_POINT0 override: EFFECT_0
// of 247455 is itself the SCHOOL_DAMAGE effect. The stacks only live for the two casts.
class spell_dh_spirit_bomb : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SPIRIT_BOMB_DAMAGE, SPELL_DH_SOUL_FRAGMENT_COUNTER, SPELL_DH_FRAILTY_SPIRIT_BOMB });
    }

    float GetFragmentRange() const
    {
        return float(GetEffectInfo(EFFECT_0).CalcValue(GetCaster()));
    }

    SpellCastResult CheckCast()
    {
        if (GetSoulFragmentsInRange(GetCaster(), GetFragmentRange()).empty())
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void HandleOnCast()
    {
        Unit* caster = GetCaster();
        uint32 fragmentsConsumed = ConsumeSoulFragmentsInRange(caster, GetFragmentRange());
        if (!fragmentsConsumed)
            return;

        caster->RemoveAurasDueToSpell(SPELL_DH_SOUL_FRAGMENT_COUNTER);
        caster->CastSpell(caster, SPELL_DH_SOUL_FRAGMENT_COUNTER,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_AURA_STACK, int32(fragmentsConsumed)));
        caster->CastSpell(caster, SPELL_DH_SPIRIT_BOMB_DAMAGE, true);
        caster->RemoveAurasDueToSpell(SPELL_DH_SOUL_FRAGMENT_COUNTER);

        // one cast: 247456 applies its debuff to the enemies around the caster by itself
        caster->CastSpell(caster, SPELL_DH_FRAILTY_SPIRIT_BOMB, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dh_spirit_bomb::CheckCast);
        OnCast += SpellCastFn(spell_dh_spirit_bomb::HandleOnCast);
    }
};

// 247455 - Spirit Bomb (damage): scales by the fragment count carried via the caster's
// SPELL_DH_SOUL_FRAGMENT_COUNTER stack amount (set by spell_dh_spirit_bomb above immediately
// before this cast).
class spell_dh_spirit_bomb_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SOUL_FRAGMENT_COUNTER });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (Aura const* counter = GetCaster()->GetAura(SPELL_DH_SOUL_FRAGMENT_COUNTER))
        {
            int32 fragmentsConsumed = counter->GetStackAmount();
            if (fragmentsConsumed > 1)
                SetHitDamage(GetHitDamage() * fragmentsConsumed);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_spirit_bomb_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 247456 - Frailty (Spirit Bomb's debuff in 7.3), 224509 - Frailty (its older form)
// "The casting Demon Hunter is healed for $s1% of all damage they deal to you." EFFECT_0 sits on the
// enemies and reacts to the damage they take; only the damage dealt by the Demon Hunter who applied it
// counts. EFFECT_1 sits on the Demon Hunter and would trigger the heal (227255) once a second without
// an amount, so it is switched off and the heal is cast with its amount as the damage happens.
class aura_dh_frailty : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SPIRIT_BOMB_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() && damageInfo->GetAttacker() && damageInfo->GetAttacker()->GetGUID() == GetCasterGUID();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = eventInfo.GetDamageInfo()->GetAttacker();
        int32 healAmount = int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()));
        if (healAmount <= 0)
            return;

        caster->CastSpell(caster, SPELL_DH_SPIRIT_BOMB_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, healAmount));
    }

    void PreventEmptyHeal(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(aura_dh_frailty::CheckProc);
        OnEffectProc += AuraEffectProcFn(aura_dh_frailty::HandleProc, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(aura_dh_frailty::PreventEmptyHeal, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 228477 - Soul Cleave
// Costs 25 Pain plus up to 25 more (SpellPower: ManaCost 250 + OptionalCost 250); the engine
// takes both. Damage and heal scale linearly with the optional part that was actually spent,
// from x1 at the base cost to x2 at the full cost (client tooltip variables of 228477:
// cleaveDamage = 2.0 * 228478's weapon damage, cleaveHeal = 2.0 * AP * 7.26 * s4 / 1000, both
// being the "up to" values).
// - EFFECT_1 triggers the damage cone (228478); it is re-cast here with its weapon percent
//   scaled, since the triggered spell cannot see what its parent spent.
// - EFFECT_3 (heal) has no coefficient of its own, only the 1000 the tooltip divides by.
// - "Consumes all Soul Fragments within $s1 yds" (EFFECT_0). With Erupting Souls (artifact trait) every
//   fragment consumed adds a hit of 243160.
class spell_dh_soul_cleave : public SpellScript
{
    static constexpr float HealAttackPowerCoefficient = 7.26f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_ERUPTING_SOULS_DAMAGE })
            && ValidateSpellEffect({ { SPELL_DH_SOUL_CLEAVE_DMG, EFFECT_1 } });
    }

    float GetPainMultiplier() const
    {
        int32 spent = 0;
        for (SpellPowerCost const& cost : GetSpell()->GetPowerCost())
            if (cost.Power == POWER_PAIN)
                spent += cost.Amount;

        int32 baseCost = 0;
        int32 optionalCost = 0;
        for (SpellPowerEntry const* power : GetSpellInfo()->PowerCosts)
        {
            if (!power || Powers(power->PowerType) != POWER_PAIN)
                continue;

            baseCost += power->ManaCost;
            optionalCost += int32(power->OptionalCost);
        }

        if (optionalCost <= 0)
            return 1.0f;

        return 1.0f + std::clamp(float(spent - baseCost) / float(optionalCost), 0.0f, 1.0f);
    }

    void HandleDamageTrigger(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* caster = GetCaster();
        SpellInfo const* damageInfo = sSpellMgr->AssertSpellInfo(SPELL_DH_SOUL_CLEAVE_DMG, GetCastDifficulty());
        int32 weaponPercent = int32(damageInfo->GetEffect(EFFECT_1).CalcValue(caster) * GetPainMultiplier());
        ObjectGuid targetGuid = GetExplTargetUnit() ? GetExplTargetUnit()->GetGUID() : ObjectGuid::Empty;

        // same delay the triggered cast has by default (EffectMiscValue)
        caster->m_Events.AddEventAtOffset([caster, targetGuid, weaponPercent]()
        {
            Unit* target = ObjectAccessor::GetUnit(*caster, targetGuid);
            caster->CastSpell(target ? target : caster, SPELL_DH_SOUL_CLEAVE_DMG,
                CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT1, weaponPercent));
        }, Milliseconds(GetEffectInfo(effIndex).MiscValue));
    }

    void HandleHeal(SpellEffIndex effIndex)
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->IsPlayer())
            return;

        float heal = caster->GetTotalAttackPowerValue(BASE_ATTACK) * HealAttackPowerCoefficient * float(GetEffectValue()) / 1000.0f;
        heal *= GetPainMultiplier();

        SetHitHeal(caster->SpellHealingBonusDone(caster, GetSpellInfo(), int32(heal), HEAL, GetEffectInfo(effIndex)));
    }

    void ConsumeFragments()
    {
        Unit* caster = GetCaster();
        uint32 fragmentsConsumed = ConsumeSoulFragmentsInRange(caster, float(GetEffectInfo(EFFECT_0).CalcValue(caster)));
        if (!fragmentsConsumed || !caster->HasAura(SPELL_DH_ERUPTING_SOULS))
            return;

        for (uint32 i = 0; i < fragmentsConsumed; ++i)
            caster->CastSpell(caster, SPELL_DH_ERUPTING_SOULS_DAMAGE, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_dh_soul_cleave::HandleDamageTrigger, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectHitTarget += SpellEffectFn(spell_dh_soul_cleave::HandleHeal, EFFECT_3, SPELL_EFFECT_HEAL);
        AfterCast += SpellCastFn(spell_dh_soul_cleave::ConsumeFragments);
    }
};

// 228478 - Soul Cleave (damage, triggered by 228477)
// The damage itself is the spell's own weapon damage, scaled by the caster (see above). This
// only consumes Gluttony's "next Soul Cleave" damage buff once the damage has been calculated.
class spell_dh_soul_cleave_damage : public SpellScript
{
    void HandleAfterCast()
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_DH_GLUTTONY_BUFF);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dh_soul_cleave_damage::HandleAfterCast);
    }
};

// 187727 - Immolation Aura (initial burst), 178741 - Immolation Aura (periodic damage), 214743 - Soul Carver (off hand)
// Flaming Soul (238118, artifact trait): "Damage from Soul Carver and Immolation Aura extends the
// duration of your Fiery Brand by ${$s1/1000}.1 seconds." The trait is a plain dummy without proc
// data, so the spells it names report their hits themselves (Soul Carver's main spell does it in
// spell_dh_soul_carver).
// Fallout (227174, 187727 only): "Immolation Aura's initial burst has a chance to shatter Lesser Soul
// Fragments from enemies." The talent carries no chance; 15% per enemy hit is what both reference
// cores use.
class spell_dh_immolation_aura_damage : public SpellScript
{
    static constexpr int32 FalloutChance = 15;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SHATTER_SOUL });
    }

    void HandleHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || target == caster)
            return;

        ExtendFieryBrand(caster, target);

        if (GetSpellInfo()->Id == SPELL_DH_IMMOLATION_AURA_INITIAL_DAMAGE && caster->HasAura(SPELL_DH_FALLOUT) && roll_chance_i(FalloutChance))
            caster->CastSpell(caster, SPELL_DH_SHATTER_SOUL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dh_immolation_aura_damage::HandleHit);
    }
};

// 207407 - Soul Carver (Vengeance artifact ability)
// "Immediately shatters $s4 Lesser Soul Fragments from the target and 1 additional Lesser Soul Fragment
// every $t sec." Its damage also counts for Flaming Soul.
class spell_dh_soul_carver : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_SHATTER_SOUL })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        ExtendFieryBrand(caster, GetHitUnit());

        int32 fragments = GetEffectInfo(EFFECT_3).CalcValue(caster);
        for (int32 i = 0; i < fragments; ++i)
            caster->CastSpell(caster, SPELL_DH_SHATTER_SOUL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_soul_carver::HandleHit, EFFECT_2, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

class spell_dh_soul_carver_AuraScript : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SHATTER_SOUL });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        ExtendFieryBrand(caster, GetTarget());
        caster->CastSpell(caster, SPELL_DH_SHATTER_SOUL, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_soul_carver_AuraScript::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 213017 - Fueled by Pain
// The trait activates Metamorphosis from consumed Soul Fragments only, which is rolled where the
// fragments are consumed (spell_dh_consume_soul_vengeance). Whatever else its client proc data
// reacts to must not transform the Demon Hunter.
class spell_dh_fueled_by_pain : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_fueled_by_pain::CheckProc);
    }
};

// 191427 - Metamorphosis
// Leaps to the target destination and, for Vengeance, briefly transforms; the actual buff aura
// (162264 Havoc / 187827 Vengeance) is applied by this spell's own DB2 effect data, not by this
// script - this only drives the leap itself and the Demon Reborn interaction.
class spell_dh_metamorphosis : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_METAMORPHOSIS });
    }

    void HandleLeap()
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;

        if (WorldLocation const* dest = GetExplTargetDest())
            player->CastSpell(*dest, SPELL_DH_METAMORPHOSIS, true);

        if (player->HasAura(SPELL_DH_DEMON_REBORN))
        {
            player->GetSpellHistory()->ResetCooldown(SPELL_DH_CHAOS_NOVA, true);
            if (SpellInfo const* blur = sSpellMgr->GetSpellInfo(SPELL_DH_BLUR, DIFFICULTY_NONE))
                player->GetSpellHistory()->ResetCharges(blur->ChargeCategoryId);
            player->GetSpellHistory()->ResetCooldown(SPELL_DH_EYE_BEAM, true);
        }
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_dh_metamorphosis::HandleLeap);
    }
};

// 201453 - Metamorphosis (temporary immunity while leaping)
// Havoc gets a brief immunity window during the leap animation; Vengeance doesn't.
class spell_dh_metamorphosis_immunity : public SpellScript
{
    void PreventImmunity(SpellEffIndex effIndex)
    {
        Unit* caster = GetCaster();
        if (caster && caster->HasAura(SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM))
            PreventHitEffect(effIndex);
    }

    // real 201453 EFFECT_0 (not EFFECT_1) is the APPLY_AURA effect carrying SCHOOL_IMMUNITY;
    // the second SpellEffectFn arg needs a SPELL_EFFECT_x effect-type value, not an aura type -
    // SPELL_AURA_SCHOOL_IMMUNITY's numeric value (39) coincidentally matched SPELL_EFFECT_LANGUAGE
    // instead of the real APPLY_AURA(6) effect type here.
    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_dh_metamorphosis_immunity::PreventImmunity, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
        OnEffectHit += SpellEffectFn(spell_dh_metamorphosis_immunity::PreventImmunity, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 201453 - Metamorphosis (landing trigger)
// A previous pass claimed real 201453 EFFECT_1's aura type "doesn't exist anywhere in ArgusCore's
// engine" and left the landing burst unported - that was wrong. Real EFFECT_1 is aura 263, which
// is SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES in ArgusCore (the same restriction the reference
// calls SPELL_AURA_ALLOW_ONLY_ABILITY under a different name - it's implemented, via
// AuraEffect::HandleNoImmediateEffect / Spell::CheckCast, confirmed in SpellAuraEffects.cpp) and
// it's only active for the leap's duration, so its removal is exactly "the leap animation ended,
// caster has landed". Fires Havoc's impact burst (200166) there; Vengeance's own landing
// interaction (proccing Infernal Strike's impact, plus Sigil of Flame if Flame Crash is talented)
// isn't confirmed against real data here and is left unimplemented rather than guessed at.
class spell_dh_metamorphosis_immunity_AuraScript : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_METAMORPHOSIS_IMPACT_DAMAGE, SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM });
    }

    void HandleLanding(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            return;

        Unit* caster = GetTarget();
        if (!caster || caster->HasAura(SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM))
            return;

        caster->CastSpell(caster, SPELL_DH_METAMORPHOSIS_IMPACT_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_metamorphosis_immunity_AuraScript::HandleLanding,
            EFFECT_1, SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES, AURA_EFFECT_HANDLE_REAL);
    }
};

// 162264 / 187827 - Metamorphosis (Havoc / Vengeance buffs)
// No script: the Leech effect (162264 EFFECT_3 = 30, 187827 EFFECT_2 = 0) is SPELL_AURA_MOD_LEECH, which the engine
// applies, and Soul Rending (204909 +70, 217996 +50) raises it through its own flat spell modifier on that effect.

// 200166 - Metamorphosis (Havoc impact damage)
// Filters players from the AoE knockback - players hit by Metamorphosis receive a different spell.
class spell_dh_metamorphosis_impact : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_METAMORPHOSIS_IMPACT_PLAYER });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        targets.remove_if([caster, this](WorldObject* obj)
        {
            if (Player* plr = obj->ToPlayer())
            {
                caster->CastSpell(plr, SPELL_DH_METAMORPHOSIS_IMPACT_PLAYER,
                    TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                return true;
            }
            return false;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dh_metamorphosis_impact::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 206649 - Eye of Leotheras (Honor Talent)
// "Whenever they cast a harmful spell, they suffer $206650m1% of their health in Shadow damage and
// refresh the duration of Eye of Leotheras." The mark is a dummy on the enemy: its proc has the Demon
// Hunter cast the damage spell (206650), which also refreshes the mark.
class spell_dh_eye_of_leotheras_mark : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_EYE_OF_LEOTHERAS_DMG });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && !spellInfo->IsPositive() && eventInfo.GetActor() == GetTarget();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_DH_EYE_OF_LEOTHERAS_DMG, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringAura(aurEff));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dh_eye_of_leotheras_mark::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dh_eye_of_leotheras_mark::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 211509 - Solitude (Honor Talent)
// "Increases your Fury / Pain generation and attack speed when there are no allies within $m2 yards."
// EFFECT_0 ticks every second without a spell to trigger; the tick grants or removes the buff (211510).
// Allies are friendly players other than the Demon Hunter.
class spell_dh_solitude : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_SOLITUDE_BUFF })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        float range = float(GetEffectInfo(EFFECT_1).CalcValue(target));

        std::list<Unit*> allies;
        Trinity::AnyFriendlyUnitInObjectRangeCheck check(target, target, range, true);
        Trinity::UnitListSearcher<Trinity::AnyFriendlyUnitInObjectRangeCheck> searcher(target, allies, check);
        Cell::VisitWorldObjects(target, searcher, range);
        allies.remove(target);

        if (!allies.empty())
            target->RemoveAurasDueToSpell(SPELL_DH_SOLITUDE_BUFF);
        else if (!target->HasAura(SPELL_DH_SOLITUDE_BUFF))
            target->CastSpell(target, SPELL_DH_SOLITUDE_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringAura(aurEff));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DH_SOLITUDE_BUFF);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dh_solitude::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_solitude::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 205598 - Awaken the Demon Within (Honor Talent)
// "If you reach $m1% health, you automatically gain Metamorphosis for $m3 sec. This effect has a
// $207128d cooldown. In addition, the duration of Metamorphosis will be refreshed up to a maximum of
// $m3 sec while at or below $m2% health." Checked each time the aura procs (damage taken).
class spell_dh_awaken_the_demon_within : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DH_METAMORPHOSIS_TRANSFORM, SPELL_DH_AWAKEN_THE_DEMON_WITHIN_CD })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        if (!target->IsAlive())
            return;

        int32 duration = GetEffectInfo(EFFECT_2).CalcValue(target) * IN_MILLISECONDS;

        if (Aura* metamorphosis = target->GetAura(SPELL_DH_METAMORPHOSIS_TRANSFORM))
        {
            if (target->GetHealthPct() <= float(GetEffectInfo(EFFECT_1).CalcValue(target)) && metamorphosis->GetDuration() < duration)
            {
                if (metamorphosis->GetMaxDuration() < duration)
                    metamorphosis->SetMaxDuration(duration);
                metamorphosis->SetDuration(duration);
            }
            return;
        }

        if (target->GetHealthPct() > float(aurEff->GetAmount()) || target->HasAura(SPELL_DH_AWAKEN_THE_DEMON_WITHIN_CD))
            return;

        target->CastSpell(target, SPELL_DH_METAMORPHOSIS_TRANSFORM, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, duration } }
        });
        target->CastSpell(target, SPELL_DH_AWAKEN_THE_DEMON_WITHIN_CD, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringAura(aurEff));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_awaken_the_demon_within::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 235893 - Demonic Origins (Honor Talent)
// "While not in Metamorphosis, your damage is increased by $m5%" - the buff 235894, kept on the Demon
// Hunter whenever the Havoc transformation (162264) is not active.
class spell_dh_demonic_origins : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_DEMONIC_ORIGINS_BUFF, SPELL_DH_METAMORPHOSIS_TRANSFORM });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (!target->HasAura(SPELL_DH_METAMORPHOSIS_TRANSFORM))
            target->AddAura(SPELL_DH_DEMONIC_ORIGINS_BUFF, target);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DH_DEMONIC_ORIGINS_BUFF);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_demonic_origins::HandleApply,
            EFFECT_0, SPELL_AURA_MOD_SPELL_CATEGORY_COOLDOWN, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_demonic_origins::HandleRemove,
            EFFECT_0, SPELL_AURA_MOD_SPELL_CATEGORY_COOLDOWN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 162264 - Metamorphosis (Havoc transformation)
// Demonic Origins (Honor Talent): its damage buff is off while transformed and back afterwards.
class spell_dh_metamorphosis_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_DEMONIC_ORIGINS, SPELL_DH_DEMONIC_ORIGINS_BUFF });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DH_DEMONIC_ORIGINS_BUFF);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_DH_DEMONIC_ORIGINS))
            target->AddAura(SPELL_DH_DEMONIC_ORIGINS_BUFF, target);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dh_metamorphosis_buff::HandleApply, EFFECT_0, SPELL_AURA_TRANSFORM, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dh_metamorphosis_buff::HandleRemove, EFFECT_0, SPELL_AURA_TRANSFORM, AURA_EFFECT_HANDLE_REAL);
    }
};

// 189112 - Infernal Strike (impact damage)
// Rain of Chaos (Honor Talent): "all enemies struck have their movement speed reduced" (232538).
class spell_dh_infernal_strike_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_RAIN_OF_CHAOS_IMPACT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_RAIN_OF_CHAOS);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DH_RAIN_OF_CHAOS_IMPACT, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_infernal_strike_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 183752 - Consume Magic
// "Generates Fury / Pain on a successful interrupt": 218903 carries both energize effects. The check
// is the one the interrupt effect itself makes right after this hook.
class spell_dh_consume_magic : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_CONSUME_MAGIC_ENERGIZE });
    }

    void HandleInterrupt(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        for (CurrentSpellTypes spellType : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell const* spell = target->GetCurrentSpell(spellType);
            if (!spell)
                continue;

            if (spell->getState() != SPELL_STATE_CHANNELING && (spell->getState() != SPELL_STATE_PREPARING || spell->GetCastTime() <= 0))
                continue;

            if (!spell->GetSpellInfo()->CanBeInterrupted(caster, target))
                continue;

            caster->CastSpell(caster, SPELL_DH_CONSUME_MAGIC_ENERGIZE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
            return;
        }
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dh_consume_magic::HandleInterrupt, EFFECT_0, SPELL_EFFECT_INTERRUPT_CAST);
    }
};

// 179057 - Chaos Nova
// Overwhelming Power (201464, artifact trait): "When Chaos Nova stuns a target, it has a $s1% chance
// to generate a Lesser Soul Fragment."
class spell_dh_overwhelming_power : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_1 });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_DH_OVERWHELMING_POWER, EFFECT_0);
    }

    void HandleStun(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        AuraEffect const* overwhelmingPower = caster->GetAuraEffect(SPELL_DH_OVERWHELMING_POWER, EFFECT_0);
        if (overwhelmingPower && roll_chance_i(overwhelmingPower->GetAmount()))
            caster->CastSpell(caster, SPELL_DH_SHATTERED_SOUL_LESSER_SOUL_FRAGMENT_1, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_overwhelming_power::HandleStun, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 201463 - Deceiver's Fury (artifact trait)
// "You generate $s1 Fury each time you dodge an attack or spell." The energize (202120) gets the
// trait's amount; the dodge requirement is in spell_proc.
class spell_dh_deceivers_fury : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_DECEIVERS_FURY_ENERGIZE });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        GetTarget()->CastSpell(GetTarget(), SPELL_DH_DECEIVERS_FURY_ENERGIZE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringAura(aurEff).AddSpellBP0(aurEff->GetAmount()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dh_deceivers_fury::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 201467 - Fury of the Illidari (Havoc artifact ability)
// Id: 5758
// "Causing ${7*($201628sw1+$201789sw1)} Chaos damage over $d to all nearby enemies": seven pairs of
// main hand (201628) and off hand (201789) hits around the area trigger, spread evenly over the
// duration of the spell.
// Rage of the Illidari (201472, artifact trait): "When Fury of the Illidari ends, $s1% of the damage
// it dealt erupts in an explosion of fel energy, dividing that Chaos damage among all nearby enemies"
// (217070). The damage is reported by spell_dh_fury_of_the_illidari_damage.
struct areatrigger_dh_fury_of_the_illidari : AreaTriggerAI
{
    static constexpr int32 Pulses = 7;

    areatrigger_dh_fury_of_the_illidari(AreaTrigger* areaTrigger) : AreaTriggerAI(areaTrigger),
        _interval(std::max(sSpellMgr->AssertSpellInfo(SPELL_DH_FURY_OF_THE_ILLIDARI, DIFFICULTY_NONE)->GetDuration() / Pulses, 1)),
        _timer(_interval) { }

    void OnUpdate(uint32 diff) override
    {
        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        _timer += int32(diff);
        while (_timer >= _interval && _pulsesDone < Pulses)
        {
            _timer -= _interval;
            ++_pulsesDone;
            caster->CastSpell(at->GetPosition(), SPELL_DH_FURY_OF_THE_ILLIDARI_MH, TRIGGERED_FULL_MASK);
            caster->CastSpell(at->GetPosition(), SPELL_DH_FURY_OF_THE_ILLIDARI_OH, TRIGGERED_FULL_MASK);
        }
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id == DATA_DH_FURY_OF_THE_ILLIDARI_DAMAGE)
            _damageDealt += value;
    }

    void OnRemove() override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !_damageDealt)
            return;

        AuraEffect const* rageOfTheIllidari = caster->GetAuraEffect(SPELL_DH_RAGE_OF_THE_ILLIDARI, EFFECT_0);
        if (!rageOfTheIllidari)
            return;

        int32 damage = int32(std::min<uint64>(CalculatePct(_damageDealt, rageOfTheIllidari->GetAmount()), uint64(std::numeric_limits<int32>::max())));
        caster->CastSpell(at->GetPosition(), SPELL_DH_RAGE_OF_THE_ILLIDARI_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, damage));
    }

private:
    int32 _interval;
    int32 _timer;
    int32 _pulsesDone = 0;
    uint64 _damageDealt = 0;
};

// 201628, 201789 - Fury of the Illidari (main hand / off hand damage)
// Tells the area trigger how much damage it dealt, for Rage of the Illidari.
class spell_dh_fury_of_the_illidari_damage : public SpellScript
{
    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        int32 damage = GetHitDamage();
        if (damage <= 0)
            return;

        AreaTrigger* areaTrigger = caster->GetAreaTrigger(SPELL_DH_FURY_OF_THE_ILLIDARI);
        if (!areaTrigger || !areaTrigger->AI() || caster->GetMap()->IsUnsafeForCurrentThreadToTouch(areaTrigger))
            return;

        areaTrigger->AI()->SetData(DATA_DH_FURY_OF_THE_ILLIDARI_DAMAGE, uint32(damage));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dh_fury_of_the_illidari_damage::HandleAfterHit);
    }
};

// 217070 - Rage of the Illidari
// EFFECT_0 arrives holding the whole amount, which is divided among the enemies hit.
class spell_dh_rage_of_the_illidari : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        int64 targets = GetUnitTargetCountForEffect(EFFECT_0);
        if (targets > 0)
            SetHitDamage(int32(GetSpellValue()->EffectBasePoints[EFFECT_0] / targets));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dh_rage_of_the_illidari::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

void AddSC_demon_hunter_spell_scripts()
{
    RegisterSpellScript(spell_dh_annihilation);
    RegisterSpellScript(spell_dh_annihilation_damage);
    RegisterSpellScript(spell_dh_chaotic_onslaught);
    RegisterSpellScript(spell_dh_blade_turning);
    RegisterSpellScript(spell_dh_chaos_cleave);
    RegisterSpellScript(spell_dh_chaos_strike);
    RegisterSpellScript(spell_dh_charred_warblades);
    RegisterSpellScript(spell_dh_darkness);
    RegisterSpellScriptWithArgs(spell_dh_demonic, "spell_dh_demonic_havoc", SPELL_DH_METAMORPHOSIS_TRANSFORM);
    RegisterSpellScriptWithArgs(spell_dh_demonic, "spell_dh_demonic_vengeance", SPELL_DH_METAMORPHOSIS_VENGEANCE_TRANSFORM);
    RegisterSpellScript(spell_dh_demonic_infusion);
    RegisterSpellScript(spell_dh_demon_blades);
    RegisterSpellScript(spell_dh_demon_spikes);
    RegisterSpellScript(spell_dh_demon_spikes_buff);
    RegisterSpellScript(spell_dh_jagged_spikes);
    RegisterSpellScript(spell_dh_vengeful_retreat);
    RegisterSpellScript(spell_dh_vengeful_retreat_trigger);
    RegisterSpellScript(spell_dh_razor_spikes);
    RegisterSpellScript(spell_dh_master_of_the_glaive);
    RegisterSpellScript(spell_dh_bloodlet);
    RegisterSpellScript(spell_dh_nether_bond);
    RegisterSpellScript(spell_dh_nether_bond_periodic);
    RegisterSpellScript(spell_dh_eye_beam);
    RegisterSpellScript(spell_dh_eye_beam_damage);
    RegisterSpellScript(spell_dh_feast_of_souls);
    RegisterSpellScript(spell_dh_fel_devastation);
    RegisterSpellScript(spell_dh_fel_devastation_damage);
    RegisterSpellScript(spell_dh_fel_eruption);
    RegisterSpellScript(spell_dh_infernal_strike);
    RegisterSpellScript(spell_dh_infernal_strike_jump);
    RegisterSpellScript(spell_dh_illidans_grasp);
    RegisterSpellScript(spell_dh_fel_mastery);
    RegisterSpellScript(spell_dh_fel_rush);
    RegisterSpellScript(spell_dh_felblade);
    RegisterSpellScript(spell_dh_felblade_charge);
    RegisterSpellScript(spell_dh_felblade_cooldown_reset_proc);
    RegisterSpellScript(spell_dh_fiery_brand);
    RegisterSpellScript(spell_dh_fiery_brand_dot);
    RegisterSpellScript(spell_dh_consume_soul);
    RegisterSpellScript(spell_dh_demonic_appetite);
    RegisterSpellScript(spell_dh_fel_barrage);
    RegisterSpellScript(spell_dh_fel_barrage_damage);
    RegisterSpellScript(spell_dh_fel_barrage_proc);
    RegisterSpellScript(spell_dh_consume_soul_vengeance);
    RegisterSpellScript(spell_dh_consume_soul_havoc);
    RegisterSpellScript(spell_dh_burning_alive);
    RegisterSpellScript(spell_dh_burning_alive_talent);
    RegisterSpellScript(spell_dh_soul_barrier);
    RegisterSpellScript(spell_dh_last_resort);
    RegisterSpellScript(spell_dh_immolation_aura);
    RegisterSpellScript(spell_dh_sigil_of_chains);

    RegisterAreaTriggerAI(areatrigger_dh_darkness);
    new GenericAreaTriggerEntityScript<areatrigger_dh_generic_sigil<SPELL_DH_SIGIL_OF_CHAINS_TARGET_SELECT, SPELL_DH_SIGIL_OF_CHAINS_VISUAL>>(
        "areatrigger_dh_sigil_of_chains");
    new GenericAreaTriggerEntityScript<areatrigger_dh_generic_sigil<SPELL_DH_SIGIL_OF_FLAME_AOE, SPELL_DH_SIGIL_OF_FLAME_VISUAL>>(
        "areatrigger_dh_sigil_of_flame");
    new GenericAreaTriggerEntityScript<areatrigger_dh_generic_sigil<SPELL_DH_SIGIL_OF_SILENCE_AOE>>("areatrigger_dh_sigil_of_silence");
    new GenericAreaTriggerEntityScript<areatrigger_dh_generic_sigil<SPELL_DH_SIGIL_OF_MISERY_AOE>>("areatrigger_dh_sigil_of_misery");

    // Havoc

    /* Spells & Auras */

    /* Auras */

    RegisterSpellScript(spell_dh_first_blood);

    /* AreaTrigger */

    /* Spells */

    RegisterSpellScript(spell_dh_blade_dance);
    RegisterSpellScript(spell_dh_blade_dance_damage);

    // Vengeance & Havoc

    RegisterSpellAndAuraScriptPair(spell_dh_glide, spell_dh_glide_AuraScript);
    RegisterSpellAndAuraScriptPair(spell_dh_fel_rush_dash, spell_dh_fel_rush_dash_AuraScript);
    RegisterSpellScript(spell_dh_glide_timer);

    RegisterSpellScript(spell_dh_sigil_of_misery_fear);
    RegisterSpellScript(spell_dh_anguish);
    RegisterSpellScript(spell_dh_anguish_damage);
    RegisterSpellScript(spell_dh_nemesis);
    RegisterSpellScript(spell_dh_desperate_instincts);
    RegisterSpellScript(spell_dh_reverse_magic);
    RegisterSpellScript(spell_dh_fel_lance);
    RegisterSpellScript(spell_dh_eye_of_leotheras);
    RegisterSpellScript(spell_dh_mana_break);
    RegisterSpellScript(spell_dh_mana_rift);
    RegisterSpellScript(spell_dh_shattered_souls);
    RegisterSpellScript(spell_dh_shatter_soul);
    RegisterAreaTriggerAI(areatrigger_dh_shattered_souls);
    RegisterSpellScript(spell_dh_shear);
    RegisterSpellScript(spell_dh_fracture);
    RegisterSpellScript(spell_dh_spirit_bomb);
    RegisterSpellScript(spell_dh_spirit_bomb_damage);
    RegisterSpellScript(aura_dh_frailty);
    RegisterSpellScript(spell_dh_soul_cleave);
    RegisterSpellScript(spell_dh_soul_cleave_damage);
    RegisterSpellScript(spell_dh_immolation_aura_damage);
    RegisterSpellAndAuraScriptPair(spell_dh_soul_carver, spell_dh_soul_carver_AuraScript);
    RegisterSpellScript(spell_dh_fueled_by_pain);
    RegisterSpellScript(spell_dh_metamorphosis);
    RegisterSpellAndAuraScriptPair(spell_dh_metamorphosis_immunity, spell_dh_metamorphosis_immunity_AuraScript);
    RegisterSpellScript(spell_dh_metamorphosis_impact);
    RegisterSpellScript(spell_dh_eye_of_leotheras_mark);
    RegisterSpellScript(spell_dh_solitude);
    RegisterSpellScript(spell_dh_awaken_the_demon_within);
    RegisterSpellScript(spell_dh_demonic_origins);
    RegisterSpellScript(spell_dh_metamorphosis_buff);
    RegisterSpellScript(spell_dh_infernal_strike_damage);
    RegisterSpellScript(spell_dh_consume_magic);
    RegisterSpellScript(spell_dh_overwhelming_power);
    RegisterSpellScript(spell_dh_deceivers_fury);
    RegisterAreaTriggerAI(areatrigger_dh_fury_of_the_illidari);
    RegisterSpellScript(spell_dh_fury_of_the_illidari_damage);
    RegisterSpellScript(spell_dh_rage_of_the_illidari);
}
