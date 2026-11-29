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
 * Scripts for spells with SPELLFAMILY_SHAMAN and SPELLFAMILY_GENERIC spells used by shaman players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_sha_".
 */

#include "ScriptMgr.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "DB2Structure.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Totem.h"

enum ShamanSpells
{
    SPELL_SHAMAN_AFTERSHOCK_ENERGIZE            = 210712,
    SPELL_SHAMAN_ANCESTRAL_GUIDANCE             = 108281,
    SPELL_SHAMAN_ANCESTRAL_GUIDANCE_HEAL        = 114911,
    SPELL_SHAMAN_ANCESTRAL_PROTECTION_REVIVAL   = 207553,
    SPELL_SHAMAN_ASTRAL_SHIFT_HEAL              = 198249,
    SPELL_SHAMAN_CARESS_OF_THE_TIDEMOTHER_BUFF  = 209950,
    SPELL_SHAMAN_ASCENDANCE_ELEMENTAL           = 114050,
    SPELL_SHAMAN_ASCENDANCE_ENHANCEMENT         = 114051,
    SPELL_SHAMAN_ASCENDANCE_RESTORATION         = 114052,
    SPELL_SHAMAN_CHAIN_LIGHTNING                = 188443,
    SPELL_SHAMAN_CHAIN_LIGHTNING_ENERGIZE       = 195897,
    SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD       = 45297,
    SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD_ENERGIZE = 218558,
    SPELL_SHAMAN_BOTTOMLESS_DEPTHS              = 197467,
    SPELL_SHAMAN_CHAIN_LIGHTNING_HONOR_TALENT   = 211094,
    SPELL_SHAMAN_CHAIN_HEAL                     = 1064,
    SPELL_SHAMAN_CHAINED_HEAL                   = 70809,
    SPELL_SHAMAN_CRASH_LIGHTNING                = 187874,
    SPELL_SHAMAN_CRASH_LIGHTNING_CLEAVE         = 187878,
    SPELL_SHAMAN_CRASHING_STORM_AREATRIGGER     = 210797,
    SPELL_SHAMAN_CRASHING_STORM_DAMAGE          = 210801,
    SPELL_SHAMAN_CRASHING_STORM_TALENT          = 192246,
    SPELL_SHAMAN_CRASHING_WAVES                 = 197464,
    SPELL_SHAMAN_DELUGE_AURA                    = 200075,
    SPELL_SHAMAN_DELUGE_TALENT                  = 200076,
    SPELL_SHAMAN_EARTH_ELEMENTAL_SUMMON         = 188616,
    SPELL_SHAMAN_EARTH_ELEMENTAL_SUMMON_PRIMAL  = 118323,
    SPELL_SHAMAN_EARTHFURY                      = 204398,
    SPELL_SHAMAN_EARTHFURY_STUN                 = 204399,
    SPELL_SHAMAN_EARTHBIND_FOR_EARTHGRAB_TOTEM  = 116947,
    SPELL_SHAMAN_EARTHGRAB_IMMUNITY             = 116946,
    SPELL_SHAMAN_EARTHQUAKE                     = 61882,
    SPELL_SHAMAN_EARTHQUAKE_KNOCKING_DOWN       = 77505,
    SPELL_SHAMAN_EARTHQUAKE_TICK                = 77478,
    SPELL_SHAMAN_EARTH_SHIELD_HEAL              = 204290,
    SPELL_SHAMAN_EARTHEN_RAGE_PASSIVE           = 170374,
    SPELL_SHAMAN_EARTHEN_RAGE_PERIODIC          = 170377,
    SPELL_SHAMAN_EARTHEN_RAGE_DAMAGE            = 170379,
    SPELL_SHAMAN_ECHO_OF_THE_ELEMENTS           = 108283,
    SPELL_SHAMAN_ELECTROCUTE                    = 206642,
    SPELL_SHAMAN_ELECTROCUTE_DAMAGE             = 206647,
    SPELL_SHAMAN_ELECTRIFIED                    = 64930,
    SPELL_SHAMAN_ELEMENTAL_BLAST                = 117014,
    SPELL_SHAMAN_ELEMENTAL_BLAST_CRIT           = 118522,
    SPELL_SHAMAN_ELEMENTAL_BLAST_HASTE          = 173183,
    SPELL_SHAMAN_ELEMENTAL_BLAST_MASTERY        = 173184,
    SPELL_SHAMAN_ELEMENTAL_BLAST_OVERLOAD       = 120588,
    SPELL_SHAMAN_ELEMENTAL_MASTERY              = 16166,
    SPELL_SHAMAN_ENERGY_SURGE                   = 40465,
    SPELL_SHAMAN_EARTHEN_SHIELD_ABSORB          = 201633,
    SPELL_SHAMAN_EARTHEN_SHIELD_ABSORB_DAMAGE   = 201657,
    // Earthen Shield Totem creature entry - confirmed via ArgusCore's own base world DB dump
    // (a VerifiedBuild row explicitly labels entry 100943 "Earthen Shield Totem" under a
    // genuine Legion build number), not merely a web lookup that could have surfaced the later
    // "Earthen Wall Totem" identity instead.
    NPC_SHAMAN_EARTHEN_SHIELD_TOTEM              = 100943,
    SPELL_SHAMAN_ENHANCED_ELEMENTS              = 77223,
    SPELL_SHAMAN_FERAL_LUNGE_DAMAGE             = 215802,
    SPELL_SHAMAN_FIRE_ELEMENTAL                 = 198067,
    SPELL_SHAMAN_FIRE_ELEMENTAL_SUMMON          = 188592,
    SPELL_SHAMAN_FIRE_ELEMENTAL_SUMMON_PRIMAL   = 118291,
    SPELL_SHAMAN_FLAME_SHOCK                    = 188389,
    SPELL_SHAMAN_FLAME_SHOCK_RESTORATION        = 188838,
    SPELL_SHAMAN_FLAMETONGUE_ATTACK             = 10444,
    SPELL_SHAMAN_FORKED_LIGHTNING               = 204349,
    SPELL_SHAMAN_FORKED_LIGHTNING_DAMAGE        = 204350,
    // 194084 - the 16 sec weapon buff granted by Flametongue (193796). 160098 "Flametongue Weapon", used here before,
    // is a creature ability that no player ever has.
    SPELL_SHAMAN_FLAMETONGUE_AURA               = 194084,
    SPELL_SHAMAN_FROST_SHOCK                    = 196840,
    SPELL_SHAMAN_GATHERING_STORMS               = 198299,
    SPELL_SHAMAN_GATHERING_STORMS_BUFF          = 198300,
    SPELL_SHAMAN_GHOST_WOLF                     = 2645,
    SPELL_SHAMAN_HAILSTORM_DAMAGE               = 210854, // weapon damage spell named by the tooltip of 210853
    SPELL_SHAMAN_HAILSTORM_TALENT               = 210853, // real id "Hailstorm" (334195 is a later-expansion remake id)
    SPELL_SHAMAN_HEALING_RAIN_VISUAL            = 147490,
    SPELL_SHAMAN_HEALING_RAIN                   = 73920,
    SPELL_SHAMAN_HEALING_RAIN_HEAL              = 73921,
    SPELL_SHAMAN_HEALING_STREAM_TOTEM           = 5394,
    SPELL_SHAMAN_HEALING_SURGE                  = 8004,
    SPELL_SHAMAN_HEALING_SURGE_ENHANCEMENT      = 188070,
    SPELL_SHAMAN_HEALING_SURGE_RANK_2           = 190899,
    SPELL_SHAMAN_HEALING_WAVE                   = 77472,
    SPELL_SHAMAN_ICEFURY                        = 210714,
    SPELL_SHAMAN_ICEFURY_OVERLOAD               = 219271,
    SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD          = 23552,
    SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD_DAMAGE   = 27635,
    SPELL_SHAMAN_ITEM_MANA_SURGE                = 23571,
    SPELL_SHAMAN_LAVA_BURST                     = 51505,
    SPELL_SHAMAN_LAVA_BURST_BONUS_DAMAGE        = 71824,
    SPELL_SHAMAN_LAVA_BURST_OVERLOAD            = 77451,
    SPELL_SHAMAN_LAVA_BURST_RANK_2              = 231721,
    SPELL_SHAMAN_LASHING_FLAMES_DEBUFF          = 240842,
    SPELL_SHAMAN_LAVA_LASH                      = 60103,
    SPELL_SHAMAN_LAVA_SURGE                     = 77762,
    SPELL_SHAMAN_LIGHTNING_BOLT                 = 188196,
    SPELL_SHAMAN_LIGHTNING_BOLT_ENERGIZE        = 214815,
    SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD        = 45284,
    SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD_ENERGIZE = 214816,
    SPELL_SHAMAN_LIGHTNING_ROD_DAMAGE           = 197568,
    SPELL_SHAMAN_LIGHTNING_ROD_DEBUFF           = 197209,
    SPELL_SHAMAN_LIQUID_MAGMA_HIT               = 192231,
    SPELL_SHAMAN_MAELSTROM_WEAPON_ENERGIZE      = 187890,
    SPELL_SHAMAN_MASTERY_ELEMENTAL_OVERLOAD     = 168534,
    SPELL_SHAMAN_OVERCHARGE                     = 210727,
    SPELL_SHAMAN_PATH_OF_FLAMES_SPREAD          = 210621,
    SPELL_SHAMAN_PATH_OF_FLAMES_TALENT          = 201909,
    SPELL_SHAMAN_POWER_OF_THE_MAELSTROM         = 191877,
    SPELL_SHAMAN_POWER_SURGE                    = 40466,
    SPELL_SHAMAN_PRIMAL_ELEMENTALIST            = 117013,
    SPELL_SHAMAN_PURIFYING_WATERS               = 204247,
    SPELL_SHAMAN_PURIFYING_WATERS_HEAL          = 204248,
    SPELL_SHAMAN_QUEEN_ASCENDANT                = 207285,
    SPELL_SHAMAN_QUEEN_ASCENDANT_BUFF           = 207288,
    SPELL_SHAMAN_RAINFALL                       = 215864,
    SPELL_SHAMAN_RAINFALL_HEAL                  = 215871,
    SPELL_SHAMAN_REFRESHING_CURRENTS            = 207356,
    SPELL_SHAMAN_RESTORATIVE_MISTS              = 114083,
    SPELL_SHAMAN_RESURGENCE_ENERGIZE            = 101033,
    SPELL_SHAMAN_RIPPLING_WATERS                = 204269,
    SPELL_SHAMAN_RIPPLING_WATERS_HEAL           = 204281,
    SPELL_SHAMAN_RIPTIDE                        = 61295,
    SPELL_SHAMAN_SHAMANISTIC_HEALING_COOLDOWN   = 191591,
    SPELL_SHAMAN_SHAMANISTIC_HEALING_HEAL       = 191580,
    SPELL_SHAMAN_SPECTRAL_RECOVERY              = 204261,
    SPELL_SHAMAN_SPECTRAL_RECOVERY_HEAL         = 204262,
    SPELL_SHAMAN_SPIRIT_OF_THE_MAELSTROM        = 198238,
    SPELL_SHAMAN_SPIRIT_OF_THE_MAELSTROM_PERIODIC = 198240,
    SPELL_SHAMAN_SPIRIT_LINK_HEAL                = 98021,
    SPELL_SHAMAN_STATIC_OVERLOAD                = 191634,
    SPELL_SHAMAN_STORM_ELEMENTAL                = 192249,
    SPELL_SHAMAN_STORM_ELEMENTAL_SUMMON         = 157299,
    SPELL_SHAMAN_STORM_ELEMENTAL_SUMMON_PRIMAL  = 157319,
    SPELL_SHAMAN_STORM_TOTEM_AURA               = 210652,
    SPELL_SHAMAN_STORMFLURRY_ARTIFACT           = 198367,
    SPELL_SHAMAN_STORMLASH                      = 195255,
    SPELL_SHAMAN_STORMLASH_BUFF                 = 195222,
    SPELL_SHAMAN_STORMLASH_DAMAGE               = 213307,
    SPELL_SHAMAN_STORMSTRIKE                    = 17364,
    SPELL_SHAMAN_STORMSTRIKE_DAMAGE_MAIN_HAND   = 32175,
    SPELL_SHAMAN_STORMSTRIKE_DAMAGE_OFF_HAND    = 32176,
    SPELL_SHAMAN_STORMSURGE_PROC                = 201846,
    SPELL_SHAMAN_SWELLING_WAVES_HEAL            = 204266,
    SPELL_TOTEM_CLOUDBURST                      = 157503,
    SPELL_SHAMAN_TIDAL_WAVES                    = 53390,
    SPELL_SHAMAN_TOTEMIC_POWER_ARMOR            = 28827,
    SPELL_SHAMAN_TOTEMIC_POWER_ATTACK_POWER     = 28826,
    SPELL_SHAMAN_TOTEMIC_POWER_MP5              = 28824,
    SPELL_SHAMAN_TOTEMIC_POWER_SPELL_POWER      = 28825,
    SPELL_SHAMAN_TOTEMIC_REVIVAL_AVAILABLE      = 255234,
    SPELL_SHAMAN_UNDULATION_PROC                = 216251,
    SPELL_SHAMAN_UNLEASH_LIFE                   = 73685,
    SPELL_SHAMAN_VOODOO_TOTEM_HEX               = 196942,
    SPELL_SHAMAN_VOODOO_TOTEM_HEXHAUSTION       = 202318,
    SPELL_SHAMAN_WELLSPRING_MISSILE             = 198117,
    SPELL_SHAMAN_WIND_GUST_ENERGIZE             = 226180,
    SPELL_SHAMAN_WINDFURY_ATTACK                = 25504,
    // 33757 - Windfury Weapon: self-referential design, confirmed via build-pinned (7.3.5.26972)
    // SpellEffect data - the outer cast spell (33757) has a single EFFECT_0, SPELL_EFFECT_APPLY_AURA
    // with SPELL_AURA_DUMMY, self-target. That's the same id as the resulting buff/proc aura; there
    // is no separate enchant/buff id (319773, formerly used here, is confirmed absent - it doesn't
    // exist under any id across three separate 7.3.5 client builds, and neither does 334302, the
    // "enchant" id spell_sha_windfury_weapon used to cast onto the weapon item - real 33757 isn't a
    // weapon-item-enchant effect at all, so that whole cast-onto-item premise was wrong).
    SPELL_SHAMAN_WINDFURY_AURA                  = 33757,
    SPELL_SHAMAN_WIND_RUSH                      = 192082,
    SPELL_SHAMAN_WIND_STRIKES                   = 198292,
    SPELL_SHAMAN_WIND_STRIKES_BUFF              = 198293,
    SPELL_SHAMAN_WINDS_OF_CHANGE                = 238106,
    SPELL_SHAMAN_WINDSTRIKE                     = 115356,
    SPELL_SHAMAN_WINDSTRIKE_DAMAGE_MAIN_HAND    = 115357,
    SPELL_SHAMAN_WINDSTRIKE_DAMAGE_OFF_HAND     = 115360,

    // Feral Spirit
    SPELL_SHAMAN_FERAL_SPIRIT                   = 51533,
    SPELL_SHAMAN_FERAL_SPIRIT_SUMMON            = 228562,
    SPELL_SHAMAN_FERAL_SPIRIT_ENERGIZE          = 190185,
    SPELL_SHAMAN_FERAL_SPIRIT_ENERGIZE_DUMMY    = 231723
};

enum MiscNpcs
{
    NPC_HEALING_RAIN_INVISIBLE_STALKER          = 73400,
    NPC_SPIRIT_WOLF                             = 29264,
    NPC_SHAMAN_CLOUDBURST_TOTEM                 = 78001,
    // the four totems of Totem Mastery (210643)
    NPC_SHAMAN_RESONANCE_TOTEM                  = 102392,
    NPC_SHAMAN_STORM_TOTEM                      = 106317,
    NPC_SHAMAN_EMBER_TOTEM                      = 106319,
    NPC_SHAMAN_TAILWIND_TOTEM                   = 106321
};

class WindfuryProcEvent : public BasicEvent
{
public:
    struct WindfuryProcEventInfo
    {
        Milliseconds Delay;
    };

    static constexpr std::array<WindfuryProcEventInfo, 3> Sequence =
    { {
        {.Delay = 500ms },
        {.Delay = 150ms },
        {.Delay = 250ms },
    } };

    WindfuryProcEvent(Unit* shaman, Unit* target, std::ptrdiff_t attacks) : _shaman(shaman), _target(target), _itr(Sequence.begin()), _end(_itr + attacks) { }

    bool Execute(uint64 time, uint32 /*diff*/) override;

    static void Trigger(Unit* shaman, Unit* target);

private:
    Unit* _shaman;
    CastSpellTargetArg _target;
    using EventInfoIterator = decltype(Sequence)::const_iterator;
    EventInfoIterator _itr;
    EventInfoIterator _end;
};

// Share (0..1) of the optional Maelstrom cost (SpellPower.db2 OptionalCost) that a cast really spent. Earth Shock, Frost
// Shock, Flame Shock and the Overcharge Lightning Bolt all scale with it.
static float GetOptionalMaelstromSpentPct(Spell const* spell)
{
    int32 baseCost = 0;
    int32 optionalCost = 0;
    for (SpellPowerEntry const* power : spell->GetSpellInfo()->PowerCosts)
    {
        if (!power || power->PowerType != POWER_MAELSTROM)
            continue;

        baseCost += power->ManaCost;
        optionalCost += int32(power->OptionalCost);
    }

    if (optionalCost <= 0)
        return 0.0f;

    int32 spent = spell->GetPowerTypeCostAmount(POWER_MAELSTROM).value_or(0) - baseCost;
    return std::clamp(float(spent) / float(optionalCost), 0.0f, 1.0f);
}

// 210707 - Aftershock
// "Your spells refund $s1% of all Maelstrom spent on them." (a flat refund in 7.3.5, not the later chance to refund it all)
class spell_sha_aftershock : public AuraScript
{
    bool Validate(SpellInfo const* /*spellEntry*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_AFTERSHOCK_ENERGIZE });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            if (Optional<int32> cost = procSpell->GetPowerTypeCostAmount(POWER_MAELSTROM))
                return *cost > 0;

        return false;
    }

    static void HandleEffectProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        int32 refund = CalculatePct(*procSpell->GetPowerTypeCostAmount(POWER_MAELSTROM), aurEff->GetAmount());
        if (refund <= 0)
            return;

        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_AFTERSHOCK_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = procSpell,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, refund } }
        });
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_aftershock::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_aftershock::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 108281 - Ancestral Guidance
class spell_sha_ancestral_guidance : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ANCESTRAL_GUIDANCE_HEAL });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        if (eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_SHAMAN_ANCESTRAL_GUIDANCE_HEAL)
            return false;

        if (!eventInfo.GetHealInfo() && !eventInfo.GetDamageInfo())
            return false;

        return true;
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        int32 amount = int32(eventInfo.GetDamageInfo() ? eventInfo.GetDamageInfo()->GetDamage() : eventInfo.GetHealInfo()->GetHeal());
        int32 bp0 = CalculatePct(amount, aurEff->GetAmount());
        if (!bp0)
            return;

        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_ANCESTRAL_GUIDANCE_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, bp0 } }
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_ancestral_guidance::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_ancestral_guidance::HandleEffectProc, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 114911 - Ancestral Guidance Heal
class spell_sha_ancestral_guidance_heal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ANCESTRAL_GUIDANCE });
    }

    static void ResizeTargets(SpellScript const&, std::list<WorldObject*>& targets)
    {
        Trinity::SelectRandomInjuredTargets(targets, 3, true);
    }

    void Register() override
    {
        // real Ancestral Guidance Heal (114911) implicit target is TARGET_UNIT_DEST_AREA_ALLY,
        // not TARGET_UNIT_CASTER_AREA_RAID (per wago.tools SpellEffect data)
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_ancestral_guidance_heal::ResizeTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 198299 - Gathering Storms
class spell_sha_artifact_gathering_storms : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_GATHERING_STORMS, SPELL_SHAMAN_GATHERING_STORMS_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_SHAMAN_GATHERING_STORMS, EFFECT_0);
    }

    void TriggerBuff(SpellEffIndex effIndex) const
    {
        AuraEffect const* gatheringStorms = GetCaster()->GetAuraEffect(SPELL_SHAMAN_GATHERING_STORMS, EFFECT_0);
        if (!gatheringStorms)
            return;

        GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_GATHERING_STORMS_BUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, int32(gatheringStorms->GetAmount() * GetUnitTargetCountForEffect(effIndex)) } }
        });
    }

    void Register() override
    {
        // real Crash Lightning (187874) EFFECT_0 is SPELL_EFFECT_WEAPON_PERCENT_DAMAGE, not
        // SPELL_EFFECT_SCHOOL_DAMAGE (per wago.tools SpellEffect data)
        OnEffectHit += SpellEffectFn(spell_sha_artifact_gathering_storms::TriggerBuff, EFFECT_0, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 114052 - Ascendance (Restoration)
// "Healing you deal is duplicated and distributed evenly among nearby allies": every heal done is stored and released once
// per second through Restorative Mists (114083). 114052 has two effects only, a transform and the 1 sec periodic dummy, and
// neither carries a percentage, so the whole heal is duplicated.
class spell_sha_ascendance_restoration : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RESTORATIVE_MISTS });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& procInfo)
    {
        HealInfo const* healInfo = procInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetOriginalHeal())
            return false;

        // the redistributed heal must not feed itself
        SpellInfo const* spellInfo = procInfo.GetSpellInfo();
        return !spellInfo || spellInfo->Id != SPELL_SHAMAN_RESTORATIVE_MISTS;
    }

    void OnProcHeal(AuraEffect const* /*aurEff*/, ProcEventInfo const& procInfo)
    {
        _healToDistribute += int32(procInfo.GetHealInfo()->GetOriginalHeal());
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff)
    {
        if (!_healToDistribute)
            return;

        GetTarget()->CastSpell(nullptr, SPELL_SHAMAN_RESTORATIVE_MISTS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, _healToDistribute } }
        });
        _healToDistribute = 0;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_ascendance_restoration::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_ascendance_restoration::OnProcHeal, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_ascendance_restoration::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

private:
    int32 _healToDistribute = 0;
};

// 2825 - Bloodlust, 32182 - Heroism
// Removed: this class duplicated spell_gen_bloodlust (spell_generic.cpp) and both were
// registered under the same "spell_sha_bloodlust"/"spell_sha_heroism" names, crashing
// ScriptMgr::AddScript with a duplicate-registration abort. spell_gen_bloodlust is the one kept -
// it's reused across specs (shaman Bloodlust/Heroism, mage Time Warp, the Drums item) via a
// parameterized exhaustion-spell-id constructor, where this class was shaman-only/hardcoded. Its
// one real advantage (excluding Hunter's Insanity and the Netherwinds spirit beast's Fatigued
// debuff, which spell_gen_bloodlust's filter was missing) was folded into spell_gen_bloodlust
// instead of kept here.

// 196884 - Feral Lunge
class spell_sha_feral_lunge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FERAL_LUNGE_DAMAGE });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/) const
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        GetCaster()->CastSpell(target, SPELL_SHAMAN_FERAL_LUNGE_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_feral_lunge::HandleDamage, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 98020 - Spirit Link Totem
// Averages the health percentage of nearby raid members, then heals/damages each toward that
// average.
class spell_sha_spirit_link : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SPIRIT_LINK_HEAL });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        float totalPct = 0.0f;
        uint32 targetCount = 0;
        for (WorldObject* obj : targets)
        {
            if (Unit* target = obj->ToUnit())
            {
                _healthPct[target->GetGUID()] = target->GetHealthPct();
                totalPct += target->GetHealthPct();
                ++targetCount;
            }
        }

        if (targetCount)
            _averagePct = totalPct / targetCount;
    }

    void HandleOnHit() const
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        auto itr = _healthPct.find(target->GetGUID());
        if (itr == _healthPct.end())
            return;

        uint64 currentHealth = CalculatePct(target->GetMaxHealth(), itr->second);
        uint64 desiredHealth = CalculatePct(target->GetMaxHealth(), _averagePct);

        GetCaster()->CastSpell(target, SPELL_SHAMAN_SPIRIT_LINK_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides =
            {
                { SPELLVALUE_BASE_POINT0, int32(currentHealth > desiredHealth ? currentHealth - desiredHealth : 0) },
                { SPELLVALUE_BASE_POINT1, int32(desiredHealth > currentHealth ? desiredHealth - currentHealth : 0) }
            }
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_spirit_link::FilterTargets, EFFECT_0, TARGET_UNIT_CASTER_AREA_RAID);
        OnHit += SpellHitFn(spell_sha_spirit_link::HandleOnHit);
    }

private:
    std::unordered_map<ObjectGuid, float> _healthPct;
    float _averagePct = 0.0f;
};

// 188443 - Chain Lightning
// Generates Maelstrom per target hit through 195897, a plain energize with its own base points (6).
class spell_sha_chain_lightning_energize : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CHAIN_LIGHTNING_ENERGIZE })
            && ValidateSpellEffect({ { SPELL_SHAMAN_CHAIN_LIGHTNING_ENERGIZE, EFFECT_0 } });
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        SpellInfo const* energizeSpell = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_CHAIN_LIGHTNING_ENERGIZE, GetCastDifficulty());
        int32 perTarget = energizeSpell->GetEffect(EFFECT_0).CalcValue(caster);

        caster->CastSpell(caster, SPELL_SHAMAN_CHAIN_LIGHTNING_ENERGIZE, CastSpellExtraArgs(CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        }).AddSpellMod(SPELLVALUE_BASE_POINT0, perTarget * GetUnitTargetCountForEffect(EFFECT_0)));
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_chain_lightning_energize::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 45297 - Chain Lightning Overload
// Generates Maelstrom per target hit through 218558, a plain energize with its own base points (4).
class spell_sha_chain_lightning_overload : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD_ENERGIZE })
            && ValidateSpellEffect({ { SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD_ENERGIZE, EFFECT_0 } });
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        SpellInfo const* energizeSpell = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD_ENERGIZE, GetCastDifficulty());
        int32 perTarget = energizeSpell->GetEffect(EFFECT_0).CalcValue(caster);

        caster->CastSpell(caster, SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD_ENERGIZE, CastSpellExtraArgs(CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        }).AddSpellMod(SPELLVALUE_BASE_POINT0, perTarget * GetUnitTargetCountForEffect(EFFECT_0)));
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_chain_lightning_overload::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 157503 - Cloudburst Totem
// Splits its heal evenly across all targets hit.
class spell_sha_cloudburst : public SpellScript
{
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = uint32(targets.size());
    }

    void HandleHeal(SpellEffIndex /*effIndex*/)
    {
        if (_targetCount)
            SetHitHeal(GetHitHeal() / _targetCount);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_cloudburst::CountTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_cloudburst::HandleHeal, EFFECT_0, SPELL_EFFECT_HEAL);
    }

private:
    uint32 _targetCount = 0;
};

// 157504 - Cloudburst Totem (storage effect)
// While active, stores a percentage of the shaman's healing (157503 EFFECT_1, the "$157503s2%" of the aura tooltip;
// EFFECT_0 is the heal itself and has no base points) in this aura's own amount, then releases the total as one heal through
// 157503 (which splits it across nearby allies) when it ends. 157504 is an area aura (SPELL_EFFECT_APPLY_AREA_AURA_PET), so
// one aura has an application on the totem and one on its owner: the release must happen once, not once per application.
class spell_sha_cloudburst_effect : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOTEM_CLOUDBURST }) && ValidateSpellEffect({ { SPELL_TOTEM_CLOUDBURST, EFFECT_1 } });
    }

    void OnProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        HealInfo* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal())
            return;

        int32 storagePct = sSpellMgr->AssertSpellInfo(SPELL_TOTEM_CLOUDBURST, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue();
        aurEff->ChangeAmount(aurEff->GetAmount() + CalculatePct(int32(healInfo->GetHeal()), storagePct));
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* owner = GetUnitOwner();
        int32 amount = aurEff->GetAmount();
        if (_released || !owner || amount <= 0)
            return;

        _released = true;
        owner->CastSpell(owner, SPELL_TOTEM_CLOUDBURST, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_cloudburst_effect::OnProc, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_cloudburst_effect::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

private:
    bool _released = false;
};

// 202192 - Resonance Totem: no script. Its only effect is SPELL_EFFECT_APPLY_AREA_AURA_OWNER with
// SPELL_AURA_PERIODIC_ENERGIZE (1 Maelstrom per second), which the engine already ticks on the shaman. The former
// spell_sha_resonance_effect added one more Maelstrom per tick on top of it.

// 64695 - Earthgrab (the root pulsed by Earthgrab Totem)
// The first root a target takes marks it (116946); a marked target is slowed by Earthbind (116947) instead of being rooted
// again. It used to be bound to 51485, the totem summon, which hits no unit, so it never ran.
class spell_sha_earthgrab : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHGRAB_IMMUNITY, SPELL_SHAMAN_EARTHBIND_FOR_EARTHGRAB_TOTEM });
    }

    void HandleRoot(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        if (target->HasAura(SPELL_SHAMAN_EARTHGRAB_IMMUNITY, caster->GetGUID()))
        {
            PreventHitAura();
            caster->CastSpell(target, SPELL_SHAMAN_EARTHBIND_FOR_EARTHGRAB_TOTEM, true);
        }
        else
            caster->CastSpell(target, SPELL_SHAMAN_EARTHGRAB_IMMUNITY, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_earthgrab::HandleRoot, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 201846 - Stormbringer (proc)
class spell_sha_delayed_stormstrike_mod_charge_drop_proc : public AuraScript
{
    void DropAura(ProcEventInfo const& /*eventInfo*/) const
    {
        GetAura()->DropChargeDelayed(1);
    }

    void Register() override
    {
        AfterProc += AuraProcFn(spell_sha_delayed_stormstrike_mod_charge_drop_proc::DropAura);
    }
};

// 187874 - Crash Lightning
// Crashing Storm (192246): "Crash Lightning also electrifies the ground, leaving an electrical field behind". The field is the
// areatrigger of 210797, see areatrigger_sha_crashing_storm.
class spell_sha_crash_lightning : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CRASH_LIGHTNING_CLEAVE, SPELL_SHAMAN_CRASHING_STORM_AREATRIGGER });
    }

    void TriggerCrashingStorm() const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_SHAMAN_CRASHING_STORM_TALENT))
            caster->CastSpell(caster, SPELL_SHAMAN_CRASHING_STORM_AREATRIGGER, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void TriggerCleaveBuff(SpellEffIndex effIndex) const
    {
        if (GetUnitTargetCountForEffect(effIndex) >= 2)
            GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_CRASH_LIGHTNING_CLEAVE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        // real Crash Lightning (187874) EFFECT_0 is SPELL_EFFECT_WEAPON_PERCENT_DAMAGE, not
        // SPELL_EFFECT_SCHOOL_DAMAGE (per wago.tools SpellEffect data)
        OnEffectHit += SpellEffectFn(spell_sha_crash_lightning::TriggerCleaveBuff, EFFECT_0, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
        AfterCast += SpellCastFn(spell_sha_crash_lightning::TriggerCrashingStorm);
    }
};

// 210797 - Crashing Storm
//  6826 - SpellMiscId of the areatrigger
// "Damages enemies within it for ${7*$210801s1} Nature damage over $210797d": seven hits of 210801 in the six seconds the
// field lasts, the first one when it appears and the last one when it fades.
struct areatrigger_sha_crashing_storm : AreaTriggerAI
{
    static constexpr uint8 MaxTicks = 7;

    using AreaTriggerAI::AreaTriggerAI;

    void OnUpdate(uint32 diff) override
    {
        _tickTimer -= Milliseconds(diff);
        while (_tickTimer <= 0s && _ticks < MaxTicks)
        {
            Tick();
            _tickTimer += 1s;
        }
    }

    void OnRemove() override
    {
        // the field is removed in the update that would have run the last hit; not when it is removed early
        if (_ticks == MaxTicks - 1 && at->GetDuration() < 500)
            Tick();
    }

    void Tick()
    {
        ++_ticks;
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsInWorld() || !caster->IsAlive())
            return;

        caster->CastSpell(at->GetPosition(), SPELL_SHAMAN_CRASHING_STORM_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK
        });
    }

private:
    Milliseconds _tickTimer = 0s;
    uint8 _ticks = 0;
};

// 197211 - Fury of Air: no script. SpellPower.db2 gives it 3 Maelstrom on cast plus 3 per second (ManaPerSecond), which
// Aura::Update already drains, removing the aura when the shaman cannot pay. The damage tick is its own
// SPELL_AURA_PERIODIC_TRIGGER_SPELL effect. The former spell_sha_fury_of_air drained 5 more Maelstrom per tick on top.

// 201633 - Earthen Shield Totem (redirect-absorb buff): applied to nearby allies by the
// totem's own AI (npc_pet_shaman_earthen_shield_totem in pet_shaman.cpp). Confirmed via
// two independent reference sources (identical implementations) - the absorb cap is the totem's own
// current health (self-limiting: the totem soaks damage until it runs out), and each hit's
// redirected amount is separately capped by the shaman's spell power before being dealt back
// to the totem as real damage. Unlike the reference, this does not rely on the buff's own
// GetCaster() literally being the totem (this project's version applies the buff with the
// shaman as caster, simpler) - both hooks instead resolve the shaman's own totem fresh via
// Unit::m_Controlled each time (the same idiom used for Implosion/Dancing Rune Weapon/
// Transcendence elsewhere this session), decoupling the redirect target from whoever cast the
// buff. Translated CastCustomSpell (doesn't exist in ArgusCore) to
// CastSpellExtraArgs/AddSpellMod, and Unit::GetTotalSpellPowerValue (doesn't exist) to
// Unit::SpellBaseDamageBonusDone, this project's established spell-power-reading idiom
// (already used elsewhere in this same file and for Mage's Frost Bomb this session).
class spell_sha_earthen_shield_absorb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHEN_SHIELD_ABSORB_DAMAGE });
    }

    static Creature* FindTotem(Unit* shaman)
    {
        for (Unit* controlled : shaman->m_Controlled)
            if (controlled->GetEntry() == NPC_SHAMAN_EARTHEN_SHIELD_TOTEM)
                if (Creature* totem = controlled->ToCreature())
                    return totem;

        return nullptr;
    }

    void CalcAbsorb(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        Unit* caster = GetCaster();
        Creature* totem = caster ? FindTotem(caster) : nullptr;
        amount = totem ? int32(totem->GetHealth()) : 0;
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = 0;

        Unit* caster = GetCaster();
        Creature* totem = caster ? FindTotem(caster) : nullptr;
        if (!caster || !totem)
            return;

        int32 spellPower = int32(caster->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_ALL));
        absorbAmount = std::min<uint32>(dmgInfo.GetDamage(), uint32(std::max(spellPower, 0)));

        if (totem->GetHealth() <= absorbAmount)
        {
            absorbAmount = uint32(totem->GetHealth());
            totem->DespawnOrUnsummon();
        }
        else
        {
            totem->CastSpell(totem, SPELL_SHAMAN_EARTHEN_SHIELD_ABSORB_DAMAGE,
                CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, int32(absorbAmount)));
        }
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_sha_earthen_shield_absorb::CalcAbsorb, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_sha_earthen_shield_absorb::HandleAbsorb, EFFECT_0);
    }
};

// 200076 - Deluge (attached to 1064 - Chain Heal: "Chain Heal heals for an additional $s1% on targets within your Healing
// Rain or affected by your Riptide"; Healing Wave and Healing Surge are not affected in 7.3.5)
class spell_sha_deluge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RIPTIDE, SPELL_SHAMAN_DELUGE_AURA })
            && ValidateSpellEffect({ { SPELL_SHAMAN_DELUGE_TALENT, EFFECT_0 } });
    }

    void CalculateHealingBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* deluge = GetCaster()->GetAuraEffect(SPELL_SHAMAN_DELUGE_TALENT, EFFECT_0))
            if (victim->GetAura(SPELL_SHAMAN_RIPTIDE, GetCaster()->GetGUID()) || victim->GetAura(SPELL_SHAMAN_DELUGE_AURA, GetCaster()->GetGUID()))
                AddPct(pctMod, deluge->GetAmount());
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_sha_deluge::CalculateHealingBonus);
    }
};

namespace HealingRain
{
Position GetHealingRainPosition(Aura const* healingRain);
}

// 200075 - Deluge (attached to 73920 - Healing Rain)
class spell_sha_deluge_healing_rain : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_DELUGE_TALENT, SPELL_SHAMAN_DELUGE_AURA });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(SPELL_SHAMAN_DELUGE_TALENT);
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/) const
    {
        GetCaster()->CastSpell(HealingRain::GetHealingRainPosition(GetAura()), SPELL_SHAMAN_DELUGE_AURA,
            TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_deluge_healing_rain::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 207778 - Gift of the Queen (script name kept from the later "Downpour" reuse of this id, the DB binds it by that name)
// Heals up to six injured allies and raises their maximum health. In 7.3.5 EFFECT_1 is that health aura, not a cooldown
// amount: the old cooldown code added its 10 base points as seconds per healed target to the 45 sec cooldown.
class spell_sha_downpour : public SpellScript
{
    static void FilterTargets(SpellScript const&, std::list<WorldObject*>& targets)
    {
        Trinity::SelectRandomInjuredTargets(targets, 6, true);
    }

    void Register() override
    {
        // the same handler on both effects makes them share one target list
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_downpour::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_downpour::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// Primal Elementalist (117013): "Your Earth, Fire, and Storm Elementals are drawn from primal elementals ... and you gain
// direct control over them". Each elemental has a second summon spell for it, the only one that creates the primal creature
// (61056 / 61029 / 77942) and the one whose SummonProperties make it a controlled pet.
static uint32 SelectElementalSummonSpell(Unit const* shaman, uint32 summonSpellId, uint32 primalSummonSpellId)
{
    return shaman->HasAura(SPELL_SHAMAN_PRIMAL_ELEMENTALIST) ? primalSummonSpellId : summonSpellId;
}

// 198103 - Earth Elemental
class spell_sha_earth_elemental : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTH_ELEMENTAL_SUMMON, SPELL_SHAMAN_EARTH_ELEMENTAL_SUMMON_PRIMAL });
    }

    void HandleSummon(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(),
            SelectElementalSummonSpell(GetCaster(), SPELL_SHAMAN_EARTH_ELEMENTAL_SUMMON, SPELL_SHAMAN_EARTH_ELEMENTAL_SUMMON_PRIMAL), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_earth_elemental::HandleSummon, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 198067 - Fire Elemental
class spell_sha_fire_elemental : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FIRE_ELEMENTAL_SUMMON, SPELL_SHAMAN_FIRE_ELEMENTAL_SUMMON_PRIMAL });
    }

    void HandleSummon(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(),
            SelectElementalSummonSpell(GetCaster(), SPELL_SHAMAN_FIRE_ELEMENTAL_SUMMON, SPELL_SHAMAN_FIRE_ELEMENTAL_SUMMON_PRIMAL), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_fire_elemental::HandleSummon, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 204288 - Earth Shield
class spell_sha_earth_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTH_SHIELD_HEAL });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        if (!eventInfo.GetDamageInfo() || !HasEffect(EFFECT_1))
            return false;

        return eventInfo.GetDamageInfo()->GetDamage() >= GetTarget()->CountPctFromMaxHealth(GetEffect(EFFECT_1)->GetAmount());
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();

        GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_EARTH_SHIELD_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .OriginalCaster = GetCasterGUID()
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_earth_shield::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_earth_shield::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 170374 - Earthen Rage (Passive)
class spell_sha_earthen_rage_passive : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHEN_RAGE_PERIODIC, SPELL_SHAMAN_EARTHEN_RAGE_DAMAGE });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& procInfo)
    {
        return procInfo.GetSpellInfo() && procInfo.GetSpellInfo()->Id != SPELL_SHAMAN_EARTHEN_RAGE_DAMAGE;
    }

    void HandleEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        _procTargetGuid = eventInfo.GetProcTarget()->GetGUID();
        eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_SHAMAN_EARTHEN_RAGE_PERIODIC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_earthen_rage_passive::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_earthen_rage_passive::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    ObjectGuid _procTargetGuid;

public:
    ObjectGuid const& GetProcTargetGuid() const
    {
        return _procTargetGuid;
    }
};

// 170377 - Earthen Rage (Proc Aura)
class spell_sha_earthen_rage_proc_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHEN_RAGE_PASSIVE, SPELL_SHAMAN_EARTHEN_RAGE_DAMAGE });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
        if (Aura const* aura = GetCaster()->GetAura(SPELL_SHAMAN_EARTHEN_RAGE_PASSIVE))
            if (spell_sha_earthen_rage_passive* script = aura->GetScript<spell_sha_earthen_rage_passive>())
                if (Unit* procTarget = ObjectAccessor::GetUnit(*GetCaster(), script->GetProcTargetGuid()))
                    GetTarget()->CastSpell(procTarget, SPELL_SHAMAN_EARTHEN_RAGE_DAMAGE, CastSpellExtraArgsInit{
                        .TriggerFlags = TRIGGERED_FULL_MASK
                    });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_earthen_rage_proc_aura::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 61882 - Earthquake
//  8382 - AreaTriggerId
struct areatrigger_sha_earthquake : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* creatingSpell) override
    {
        if (Unit* caster = at->GetCaster())
            if (AuraEffect const* earthquake = caster->GetAuraEffect(SPELL_SHAMAN_EARTHQUAKE, EFFECT_1))
                _period = Milliseconds(earthquake->GetPeriod());

        if (creatingSpell)
            if (float const* damageMultiplier = std::any_cast<float>(&creatingSpell->m_customArg))
                _damageMultiplier = *damageMultiplier;
    }

    void OnUpdate(uint32 diff) override
    {
        _refreshTimer -= Milliseconds(diff);
        while (_refreshTimer <= 0s)
        {
            if (Unit* caster = at->GetCaster())
                caster->CastSpell(at->GetPosition(), SPELL_SHAMAN_EARTHQUAKE_TICK, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .OriginalCaster = at->GetGUID(),
                    .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, CalculateTickDamage(caster) } }
                });

            _refreshTimer += _period;
        }
    }

    // SpellDescriptionVariables 349 (61882): $damage=${$SPN*0.92*6}, six ticks. It was 0.213, a later expansion's value.
    int32 CalculateTickDamage(Unit const* caster) const
    {
        return int32(caster->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE) * 0.92f * _damageMultiplier);
    }

    // Each target can only be stunned once by each earthquake - keep track of who we already stunned
    bool AddStunnedTarget(ObjectGuid const& guid)
    {
        return _stunnedUnits.insert(guid).second;
    }

private:
    Milliseconds _refreshTimer = 0s;
    Milliseconds _period = 1s;
    GuidUnorderedSet _stunnedUnits;
    float _damageMultiplier = 1.0f;
};

// 77478 - Earthquake tick
class spell_sha_earthquake_tick : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHQUAKE_KNOCKING_DOWN })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleOnHit() const
    {
        if (Unit* target = GetHitUnit())
        {
            if (roll_chance_i(GetEffectInfo(EFFECT_1).CalcValue()))
            {
                std::vector<AreaTrigger*> areaTriggers = GetCaster()->GetAreaTriggers(SPELL_SHAMAN_EARTHQUAKE);
                auto itr = std::ranges::find(areaTriggers, GetSpell()->GetOriginalCasterGUID(), [](AreaTrigger const* at) { return at->GetGUID(); });
                if (itr != areaTriggers.end())
                    if (areatrigger_sha_earthquake* eq = CAST_AI(areatrigger_sha_earthquake, (*itr)->AI()))
                        if (eq->AddStunnedTarget(target->GetGUID()))
                            GetCaster()->CastSpell(target, SPELL_SHAMAN_EARTHQUAKE_KNOCKING_DOWN,
                                CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            }
        }
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_sha_earthquake_tick::HandleOnHit);
    }
};

// 117014 - Elemental Blast
// 120588 - Elemental Blast Overload
class spell_sha_elemental_blast : public SpellScript
{
    static constexpr std::array<uint32, 3> BuffSpells =
    {
        SPELL_SHAMAN_ELEMENTAL_BLAST_CRIT, SPELL_SHAMAN_ELEMENTAL_BLAST_HASTE, SPELL_SHAMAN_ELEMENTAL_BLAST_MASTERY
    };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_SHAMAN_ELEMENTAL_BLAST_CRIT,
            SPELL_SHAMAN_ELEMENTAL_BLAST_HASTE,
            SPELL_SHAMAN_ELEMENTAL_BLAST_MASTERY
        });
    }

    void TriggerBuff() const
    {
        Unit* caster = GetCaster();
        std::array<double, BuffSpells.size()> weights;
        double total = 0.0;
        for (std::size_t i = 0; i < BuffSpells.size(); ++i)
            total += weights[i] = !caster->HasAura(BuffSpells[i]) ? 1.0 : 0.0;

        uint32 spellId = [&]
        {
            if (total > 0.0)
                return *Trinity::Containers::SelectRandomWeightedContainerElement(BuffSpells, weights);

            // refresh random one if we have them all
            return Trinity::Containers::SelectRandomContainerElement(BuffSpells);
        }();

        GetCaster()->CastSpell(GetCaster(), spellId, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_elemental_blast::TriggerBuff);
    }
};

// 194084 - Flametongue
// "Each of your weapon attacks causes up to ${$<coeff>*$AP} additional Fire damage", based on weapon speed. 194084 is a
// plain dummy aura, the extra hit (10444, no base points or coefficient of its own) has to be cast from here.
class spell_sha_flametongue : public AuraScript
{
    // SpellDescriptionVariables 346 (193796/194084): $coeff=${0.20}
    static constexpr float AttackPowerCoefficient = 0.20f;
    // weapon speed at which an attack deals the full amount
    static constexpr float FullDamageAttackTime = 2600.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FLAMETONGUE_ATTACK, SPELL_SHAMAN_HAILSTORM_DAMAGE });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        if (!eventInfo.GetDamageInfo() || !eventInfo.GetActionTarget())
            return false;

        // the extra hits of the weapon imbues are not weapon attacks themselves
        if (SpellInfo const* spellInfo = eventInfo.GetSpellInfo())
            if (spellInfo->Id == SPELL_SHAMAN_FLAMETONGUE_ATTACK || spellInfo->Id == SPELL_SHAMAN_HAILSTORM_DAMAGE)
                return false;

        return true;
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* attacker = eventInfo.GetActor();
        WeaponAttackType attackType = eventInfo.GetDamageInfo()->GetAttackType() == OFF_ATTACK ? OFF_ATTACK : BASE_ATTACK;
        float speedFactor = std::min(float(attacker->GetBaseAttackTime(attackType)) / FullDamageAttackTime, 1.0f);
        int32 damage = int32(attacker->GetTotalAttackPowerValue(BASE_ATTACK) * AttackPowerCoefficient * speedFactor);
        if (damage <= 0)
            return;

        attacker->CastSpell(eventInfo.GetActionTarget(), SPELL_SHAMAN_FLAMETONGUE_ATTACK, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, damage } }
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_flametongue::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_flametongue::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 196834 - Frostbrand (Hailstorm's proc source, 210853/210854)
// "Frostbrand now also enhances your weapon's damage, causing each of your weapon attacks to also deal $210854sw1 Frost
// damage." 210854 is a weapon damage spell with an enemy target: it was cast on the shaman himself.
class spell_sha_hailstorm : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_HAILSTORM_TALENT, SPELL_SHAMAN_HAILSTORM_DAMAGE, SPELL_SHAMAN_FLAMETONGUE_ATTACK });
    }

    void HandleProc(ProcEventInfo const& eventInfo) const
    {
        Unit* shaman = GetTarget();
        Unit* victim = eventInfo.GetActionTarget();
        if (!victim || victim == shaman || !eventInfo.GetDamageInfo() || !shaman->HasAura(SPELL_SHAMAN_HAILSTORM_TALENT))
            return;

        // the extra hits of the weapon imbues are not weapon attacks themselves
        if (SpellInfo const* spellInfo = eventInfo.GetSpellInfo())
            if (spellInfo->Id == SPELL_SHAMAN_FLAMETONGUE_ATTACK || spellInfo->Id == SPELL_SHAMAN_HAILSTORM_DAMAGE)
                return;

        shaman->CastSpell(victim, SPELL_SHAMAN_HAILSTORM_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = GetEffect(EFFECT_1)
        });
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_sha_hailstorm::HandleProc);
    }
};

// 73920 - Healing Rain (Aura)
class spell_sha_healing_rain_aura : public AuraScript
{
public:
    void SetVisualDummy(TempSummon const* summon)
    {
        _visualDummy = summon->GetGUID();
        _dest = summon->GetPosition();
    }

    Position GetPosition() const { return _dest; }

private:
    void HandleEffectPeriodic(AuraEffect const* aurEff) const
    {
        GetTarget()->CastSpell(_dest, SPELL_SHAMAN_HEALING_RAIN_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void HandleEffecRemoved(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Creature* summon = ObjectAccessor::GetCreature(*GetTarget(), _visualDummy))
            summon->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_sha_healing_rain_aura::HandleEffecRemoved, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_healing_rain_aura::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    ObjectGuid _visualDummy;
    Position _dest;
};

Position HealingRain::GetHealingRainPosition(Aura const* healingRain)
{
    if (spell_sha_healing_rain_aura const* script = healingRain->GetScript<spell_sha_healing_rain_aura>())
        return script->GetPosition();

    return healingRain->GetUnitOwner()->GetPosition();
}

// 73920 - Healing Rain
class spell_sha_healing_rain : public SpellScript
{
    void InitializeVisualStalker() const
    {
        if (Aura* aura = GetHitAura())
        {
            if (WorldLocation const* dest = GetExplTargetDest())
            {
                Milliseconds duration = Milliseconds(GetSpellInfo()->CalcDuration(GetOriginalCaster()));
                TempSummon* summon = GetCaster()->GetMap()->SummonCreature(NPC_HEALING_RAIN_INVISIBLE_STALKER, *dest, nullptr, duration, GetOriginalCaster());
                if (!summon)
                    return;

                summon->CastSpell(summon, SPELL_SHAMAN_HEALING_RAIN_VISUAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

                if (spell_sha_healing_rain_aura* script = aura->GetScript<spell_sha_healing_rain_aura>())
                    script->SetVisualDummy(summon);
            }
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sha_healing_rain::InitializeVisualStalker);
    }
};

// 73921 - Healing Rain
class spell_sha_healing_rain_target_limit : public SpellScript
{
    static void SelectTargets(SpellScript const&, std::list<WorldObject*>& targets)
    {
        Trinity::SelectRandomInjuredTargets(targets, 6, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_healing_rain_target_limit::SelectTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 52042 - Healing Stream Totem
class spell_sha_healing_stream_totem_heal : public SpellScript
{
    static void SelectTargets(SpellScript const&, std::list<WorldObject*>& targets)
    {
        Trinity::SelectRandomInjuredTargets(targets, 1, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_healing_stream_totem_heal::SelectTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 201900 - Hot Hand
// "Melee attacks with Flametongue active have a chance to ..."
class spell_sha_hot_hand : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FLAMETONGUE_AURA });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetActor()->HasAura(SPELL_SHAMAN_FLAMETONGUE_AURA);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_hot_hand::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 210714 - Icefury: removed spell_sha_icefury entirely. Real 210714 has exactly 3 effects
// (confirmed via build-pinned 7.3.5.26972 SpellEffect data), not the 4 this class's premise
// assumed: EFFECT_0 is the direct Frost damage (native SCHOOL_DAMAGE), EFFECT_1 is a plain
// SPELL_EFFECT_ENERGIZE (Maelstrom, fires natively and immediately on cast - matches the tooltip's
// own "Generates X Maelstrom" line, no companion spell involved), and EFFECT_2 is a native
// SPELL_AURA_ADD_PCT_MODIFIER classmask-restricted to Frost Shock (the "next N Frost Shocks deal
// increased damage" buff, auto-applied/consumed by the engine's generic SpellMod system with no
// script needed). There is no fourth effect and no separate "energize on next Frost Shock cast"
// mechanic to reproduce - SPELL_SHAMAN_FROST_SHOCK_ENERGIZE (289439, confirmed absent under any id
// across three separate 7.3.5 client builds) was chasing a premise the real spell doesn't have.
// The class's own Validate() already permanently failed on that dependency, so this was already
// dead code with zero live impact.

// 23551 - Lightning Shield T2 Bonus
class spell_sha_item_lightning_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(eventInfo.GetProcTarget(), SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_item_lightning_shield::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 23552 - Lightning Shield T2 Bonus
class spell_sha_item_lightning_shield_trigger : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD_DAMAGE });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_ITEM_LIGHTNING_SHIELD_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_item_lightning_shield_trigger::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 23572 - Mana Surge
class spell_sha_item_mana_surge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ITEM_MANA_SURGE });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetProcSpell() != nullptr;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        if (Optional<int32> manaCost = eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_MANA))
        {
            int32 mana = CalculatePct(*manaCost, 35);
            if (mana > 0)
            {
                GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_ITEM_MANA_SURGE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringAura = aurEff,
                    .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, mana } }
                });
            }
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_item_mana_surge::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_item_mana_surge::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 40463 - Shaman Tier 6 Trinket
class spell_sha_item_t6_trinket : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_SHAMAN_ENERGY_SURGE,
            SPELL_SHAMAN_POWER_SURGE
        });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return;

        uint32 spellId;
        int32 chance;

        // Lesser Healing Wave
        if (spellInfo->SpellFamilyFlags[0] & 0x00000080)
        {
            spellId = SPELL_SHAMAN_ENERGY_SURGE;
            chance = 10;
        }
        // Lightning Bolt
        else if (spellInfo->SpellFamilyFlags[0] & 0x00000001)
        {
            spellId = SPELL_SHAMAN_ENERGY_SURGE;
            chance = 15;
        }
        // Stormstrike
        else if (spellInfo->SpellFamilyFlags[1] & 0x00000010)
        {
            spellId = SPELL_SHAMAN_POWER_SURGE;
            chance = 50;
        }
        else
            return;

        if (roll_chance_i(chance))
            eventInfo.GetActor()->CastSpell(nullptr, spellId, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_item_t6_trinket::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 70811 - Item - Shaman T10 Elemental 2P Bonus
class spell_sha_item_t10_elemental_2p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ELEMENTAL_MASTERY });
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();
        if (Player* target = GetTarget()->ToPlayer())
            target->GetSpellHistory()->ModifyCooldown(SPELL_SHAMAN_ELEMENTAL_MASTERY, Milliseconds(-aurEff->GetAmount()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_item_t10_elemental_2p_bonus::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 189063 - Lightning Vortex (proc 185881 Item - Shaman T18 Elemental 4P Bonus)
class spell_sha_item_t18_elemental_4p_bonus : public AuraScript
{
    void DiminishHaste(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        if (AuraEffect* hasteBuff = GetEffect(EFFECT_0))
            hasteBuff->ChangeAmount(hasteBuff->GetAmount() - aurEff->GetAmount());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_item_t18_elemental_4p_bonus::DiminishHaste, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 51505 - Lava burst
class spell_sha_lava_burst : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_PATH_OF_FLAMES_TALENT, SPELL_SHAMAN_PATH_OF_FLAMES_SPREAD, SPELL_SHAMAN_LAVA_SURGE });
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_SHAMAN_PATH_OF_FLAMES_TALENT))
                caster->CastSpell(GetHitUnit(), SPELL_SHAMAN_PATH_OF_FLAMES_SPREAD, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringSpell = GetSpell()
                });
    }

    void EnsureLavaSurgeCanBeImmediatelyConsumed() const
    {
        Unit* caster = GetCaster();

        if (Aura* lavaSurge = caster->GetAura(SPELL_SHAMAN_LAVA_SURGE))
        {
            if (!GetSpell()->m_appliedMods.contains(lavaSurge))
            {
                uint32 chargeCategoryId = GetSpellInfo()->ChargeCategoryId;

                // Ensure we have at least 1 usable charge after cast to allow next cast immediately
                if (!caster->GetSpellHistory()->HasCharge(chargeCategoryId))
                    caster->GetSpellHistory()->RestoreCharge(chargeCategoryId);
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_lava_burst::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_sha_lava_burst::EnsureLavaSurgeCanBeImmediatelyConsumed);
    }
};

// 51505 - Lava Burst
// 77451 - Lava Burst Overload
// Lava Burst rank 2 (231721): "Lava Burst will always critically strike if the target is affected by Flame Shock."
// Ascendance (114050): "increasing the damage of Lava Burst by an amount equal to your critical strike chance". The aura has
// no effect for it (a transform, the Lava Beam override and the Lava Burst charge recovery), so it is applied here.
class spell_sha_lava_crit_chance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LAVA_BURST_RANK_2, SPELL_SHAMAN_FLAME_SHOCK, SPELL_SHAMAN_FLAME_SHOCK_RESTORATION,
            SPELL_SHAMAN_ASCENDANCE_ELEMENTAL });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Player const* shaman = GetCaster()->ToPlayer();
        if (shaman && shaman->HasAura(SPELL_SHAMAN_ASCENDANCE_ELEMENTAL))
            AddPct(pctMod, shaman->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1));
    }

    void CalcCritChance(Unit const* victim, float& chance) const
    {
        Unit* caster = GetCaster();

        if (!caster || !victim || !caster->HasAura(SPELL_SHAMAN_LAVA_BURST_RANK_2))
            return;

        // Elemental and Restoration have their own Flame Shock
        if (!victim->HasAura(SPELL_SHAMAN_FLAME_SHOCK, caster->GetGUID()) && !victim->HasAura(SPELL_SHAMAN_FLAME_SHOCK_RESTORATION, caster->GetGUID()))
            return;

        if (victim->GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE) > -100)
            chance = 100.f;
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_sha_lava_crit_chance::CalcCritChance);
        CalcDamage += SpellCalcDamageFn(spell_sha_lava_crit_chance::CalculateDamage);
    }
};

// 60103 - Lava Lash: no script. In 7.3.5 it is plain weapon damage; the Flametongue bonus the former spell_sha_lava_lash
// looked for does not exist (and it tested 160098, an aura players never have).

// 77756 - Lava Surge
class spell_sha_lava_surge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LAVA_SURGE, SPELL_SHAMAN_FLAME_SHOCK, SPELL_SHAMAN_FLAME_SHOCK_RESTORATION });
    }

    // "Your Flame Shock damage over time has a $h% chance ...": the chance is the aura's own proc chance (10, raised by
    // Elemental Fusion and the Restoration passive through SpellModOp::ProcChance), the engine rolls it. EFFECT_0 has no
    // base points in 7.3.5, so rolling them here meant it never procced.
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_SHAMAN_FLAME_SHOCK || spellInfo->Id == SPELL_SHAMAN_FLAME_SHOCK_RESTORATION);
    }

    void HandleEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_LAVA_SURGE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_lava_surge::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_lava_surge::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 77762 - Lava Surge
class spell_sha_lava_surge_proc : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LAVA_BURST });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void ResetCooldown() const
    {
        GetCaster()->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_LAVA_BURST, GetCastDifficulty())->ChargeCategoryId);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sha_lava_surge_proc::ResetCooldown);
    }
};

// 188196 - Lightning Bolt
// Generates Maelstrom through 214815, a plain energize with its own base points (8). It used to be cast with the amount of
// Maelstrom Controller (190488) EFFECT_0, which in 7.3.5 is SPELL_AURA_TRIGGER_SPELL_ON_POWER_PCT with the value 100 (the
// Fulmination overlay threshold): every Lightning Bolt filled the whole bar.
class spell_sha_lightning_bolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIGHTNING_BOLT_ENERGIZE });
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_LIGHTNING_BOLT_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_lightning_bolt::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 45284 - Lightning Bolt Overload
// Generates Maelstrom through 214816, a plain energize with its own base points (6); see spell_sha_lightning_bolt.
class spell_sha_lightning_bolt_overload : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD_ENERGIZE });
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sha_lightning_bolt_overload::HandleScript, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 192223 - Liquid Magma Totem (erupting hit spell)
class spell_sha_liquid_magma_totem : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIQUID_MAGMA_HIT });
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* hitUnit = GetHitUnit())
            GetCaster()->CastSpell(hitUnit, SPELL_SHAMAN_LIQUID_MAGMA_HIT, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    static void HandleTargetSelect(SpellScript const&, std::list<WorldObject*>& targets)
    {
        // choose one random target from targets
        if (targets.size() > 1)
        {
            WorldObject* selected = Trinity::Containers::SelectRandomContainerElement(targets);
            targets.clear();
            targets.push_back(selected);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_liquid_magma_totem::HandleTargetSelect, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_liquid_magma_totem::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 187880 - Maelstrom Weapon
class spell_sha_maelstrom_weapon : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_MAELSTROM_WEAPON_ENERGIZE })
            && ValidateSpellEffect({ { SPELL_SHAMAN_MAELSTROM_WEAPON_ENERGIZE, EFFECT_0 } });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        if (DamageInfo const* damageInfo = eventInfo.GetDamageInfo())
            if (damageInfo->GetAttackType() == BASE_ATTACK || damageInfo->GetAttackType() == OFF_ATTACK)
                return true;

        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_SHAMAN_WINDFURY_ATTACK;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        Unit* shaman = GetTarget();
        CastSpellExtraArgs args(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);

        // Winds of Change (238106, Doomhammer): "Windfury attacks generate an additional $s1 Maelstrom."
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (spellInfo && spellInfo->Id == SPELL_SHAMAN_WINDFURY_ATTACK)
            if (AuraEffect const* windsOfChange = shaman->GetAuraEffect(SPELL_SHAMAN_WINDS_OF_CHANGE, EFFECT_0))
                args.AddSpellMod(SPELLVALUE_BASE_POINT0, sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_MAELSTROM_WEAPON_ENERGIZE, DIFFICULTY_NONE)
                    ->GetEffect(EFFECT_0).CalcValue(shaman) + windsOfChange->GetAmount());

        shaman->CastSpell(shaman, SPELL_SHAMAN_MAELSTROM_WEAPON_ENERGIZE, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_maelstrom_weapon::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_maelstrom_weapon::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 168534 - Mastery: Elemental Overload (passive)
class spell_sha_mastery_elemental_overload : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_SHAMAN_LIGHTNING_BOLT,
            SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD,
            SPELL_SHAMAN_ELEMENTAL_BLAST,
            SPELL_SHAMAN_ELEMENTAL_BLAST_OVERLOAD,
            SPELL_SHAMAN_ICEFURY,
            SPELL_SHAMAN_ICEFURY_OVERLOAD,
            SPELL_SHAMAN_LAVA_BURST,
            SPELL_SHAMAN_LAVA_BURST_OVERLOAD,
            SPELL_SHAMAN_CHAIN_LIGHTNING,
            SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD,
            SPELL_SHAMAN_STATIC_OVERLOAD
        });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        _overloads = 0;

        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !eventInfo.GetProcSpell())
            return false;

        if (!GetTriggeredSpellId(spellInfo->Id))
            return false;

        // Power of the Maelstrom (191861, The Fist of Ra-den): "causing your next $191877n Lightning Bolts to trigger Elemental
        // Overload an additional time". 191877 is a dummy aura with three charges; spell_proc keeps it from spending them on
        // anything else, so one is taken here.
        if (spellInfo->Id == SPELL_SHAMAN_LIGHTNING_BOLT)
        {
            if (Aura* powerOfTheMaelstrom = eventInfo.GetActor()->GetAura(SPELL_SHAMAN_POWER_OF_THE_MAELSTROM))
            {
                powerOfTheMaelstrom->DropChargeDelayed(1);
                ++_overloads;
            }
        }

        float chance = aurEff->GetAmount();   // Mastery % amount

        // Storm Totem (Totem Mastery): "increases the chance for Lightning Bolt and Chain Lightning to trigger Elemental
        // Overload by $210652s1%" - a dummy area aura on the shaman
        if (spellInfo->Id == SPELL_SHAMAN_LIGHTNING_BOLT || spellInfo->Id == SPELL_SHAMAN_CHAIN_LIGHTNING)
            if (AuraEffect const* stormTotem = eventInfo.GetActor()->GetAuraEffect(SPELL_SHAMAN_STORM_TOTEM_AURA, EFFECT_0))
                chance += stormTotem->GetAmount();

        if (spellInfo->Id == SPELL_SHAMAN_CHAIN_LIGHTNING)
            chance /= 3.0f;

        // Static Overload (artifact trait): "your next Lightning Bolt or Chain Lightning causes Elemental Overload to trigger
        // on every target". 191634 is a dummy aura, not a spell mod, so it never shows up in m_appliedMods. It is dropped a
        // moment later so that every target of the same Chain Lightning still sees it.
        if (spellInfo->Id == SPELL_SHAMAN_LIGHTNING_BOLT || spellInfo->Id == SPELL_SHAMAN_CHAIN_LIGHTNING)
        {
            if (Aura* staticOverload = eventInfo.GetActor()->GetAura(SPELL_SHAMAN_STATIC_OVERLOAD))
            {
                staticOverload->DropChargeDelayed(1);
                ++_overloads;
                return true;
            }
        }

        if (roll_chance_f(chance))
            ++_overloads;

        return _overloads != 0;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& procInfo)
    {
        PreventDefaultAction();

        Unit* caster = procInfo.GetActor();

        for (uint8 i = 0; i < _overloads; ++i)
        {
            caster->m_Events.AddEventAtOffset([caster,
                targets = CastSpellTargetArg(procInfo.GetProcTarget()),
                overloadSpellId = GetTriggeredSpellId(procInfo.GetSpellInfo()->Id),
                originalCastId = procInfo.GetProcSpell()->m_castId]() mutable
            {
                if (!targets.Targets)
                    return;

                targets.Targets->Update(caster);

                CastSpellExtraArgs args;
                args.OriginalCastId = originalCastId;
                caster->CastSpell(targets, overloadSpellId, args);
            }, 400ms + 200ms * i);
        }

        _overloads = 0;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_sha_mastery_elemental_overload::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_sha_mastery_elemental_overload::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    // overloads the current proc event causes, set by CheckProc for HandleProc
    uint8 _overloads = 0;

    static uint32 GetTriggeredSpellId(uint32 triggeringSpellId)
    {
        switch (triggeringSpellId)
        {
            case SPELL_SHAMAN_LIGHTNING_BOLT: return SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD;
            case SPELL_SHAMAN_ELEMENTAL_BLAST: return SPELL_SHAMAN_ELEMENTAL_BLAST_OVERLOAD;
            case SPELL_SHAMAN_ICEFURY: return SPELL_SHAMAN_ICEFURY_OVERLOAD;
            case SPELL_SHAMAN_LAVA_BURST: return SPELL_SHAMAN_LAVA_BURST_OVERLOAD;
            case SPELL_SHAMAN_CHAIN_LIGHTNING: return SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD;
            default:
                break;
        }
        return 0;
    }
};

// 45284 - Lightning Bolt Overload
// 45297 - Chain Lightning Overload
// 77451 - Lava Burst Overload
// 114738 - Lava Beam Overload
// 120588 - Elemental Blast Overload
// 219271 - Icefury Overload
class spell_sha_mastery_elemental_overload_proc : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_MASTERY_ELEMENTAL_OVERLOAD });
    }

    void ApplyDamageModifier(SpellEffIndex /*effIndex*/)
    {
        if (AuraEffect const* elementalOverload = GetCaster()->GetAuraEffect(SPELL_SHAMAN_MASTERY_ELEMENTAL_OVERLOAD, EFFECT_1))
            SetHitDamage(CalculatePct(GetHitDamage(), elementalOverload->GetAmount()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_mastery_elemental_overload_proc::ApplyDamageModifier, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 210621 - Path of Flames Spread
class spell_sha_path_of_flames_spread : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FLAME_SHOCK });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetExplTargetUnit());
        Trinity::Containers::RandomResize(targets, Trinity::UnitAuraCheck(false, SPELL_SHAMAN_FLAME_SHOCK, GetCaster()->GetGUID()), 1);
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* mainTarget = GetExplTargetUnit())
        {
            if (Aura* flameShock = mainTarget->GetAura(SPELL_SHAMAN_FLAME_SHOCK, GetCaster()->GetGUID()))
            {
                if (Aura* newAura = GetCaster()->AddAura(SPELL_SHAMAN_FLAME_SHOCK, GetHitUnit()))
                {
                    newAura->SetDuration(flameShock->GetDuration());
                    newAura->SetMaxDuration(flameShock->GetDuration());
                }
            }
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_path_of_flames_spread::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sha_path_of_flames_spread::HandleScript, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 114083 - Restorative Mists
class spell_sha_restorative_mists : public SpellScript
{
    void HandleHeal(SpellEffIndex effIndex)
    {
        SetHitHeal(GetHitHeal() / GetUnitTargetCountForEffect(effIndex));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_restorative_mists::HandleHeal, EFFECT_0, SPELL_EFFECT_HEAL);
    }
};

class StormflurryEvent : public BasicEvent
{
public:
    struct Data
    {
        int32 DamagePercent = 0;
    };

    explicit StormflurryEvent(Unit* caster, Unit* target, ObjectGuid const& originalCastId, int32 damagePercent,
        uint32 mainHandDamageSpellId, uint32 offHandDamageSpellId, int32 procChance)
        : _caster(caster), _target(target), _originalCastId(originalCastId), _damagePercent(damagePercent),
            _mainHandDamageSpellId(mainHandDamageSpellId), _offHandDamageSpellId(offHandDamageSpellId), _procChance(procChance)
    {
    }

    bool Execute(uint64 time, uint32 /*diff*/) override
    {
        if (!_target.Targets)
            return true;

        _target.Targets->Update(_caster);

        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;
        args.OriginalCastId = _originalCastId;
        args.CustomArg.emplace<Data>().DamagePercent = _damagePercent;

        _caster->CastSpell(_target, _mainHandDamageSpellId, args);
        _caster->CastSpell(_target, _offHandDamageSpellId, args);

        if (!roll_chance_i(_procChance))
            return true;

        _caster->m_Events.AddEvent(this, Milliseconds(time) + 200ms);
        return false;
    }

private:
    Unit* _caster;
    CastSpellTargetArg _target;
    ObjectGuid _originalCastId;
    int32 _damagePercent;
    uint32 _mainHandDamageSpellId;
    uint32 _offHandDamageSpellId;
    int32 _procChance;
};

// 198367 - Stormflurry (Doomhammer artifact trait)
class spell_sha_stormflurry : public SpellScript
{
public:
    explicit spell_sha_stormflurry(uint32 stormflurrySpellId, uint32 mainHandDamageSpellId, uint32 offHandDamageSpellId)
        : _stormflurrySpellId(stormflurrySpellId), _mainHandDamageSpellId(mainHandDamageSpellId), _offHandDamageSpellId(offHandDamageSpellId) { }

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ _stormflurrySpellId, _mainHandDamageSpellId, _offHandDamageSpellId })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && spellInfo->GetEffect(EFFECT_0).IsEffect(SPELL_EFFECT_TRIGGER_SPELL)
            && spellInfo->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_TRIGGER_SPELL);
    }

    bool Load() override
    {
        return GetCaster()->HasAura(_stormflurrySpellId);
    }

    void HandleProc(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Aura const* stormflurry = caster->GetAura(_stormflurrySpellId);
        if (!stormflurry)
            return;

        AuraEffect const* chanceEffect = stormflurry->GetEffect(EFFECT_0);
        AuraEffect const* damageEffect = stormflurry->GetEffect(EFFECT_1);
        if (!chanceEffect || !damageEffect)
            return;

        int32 procChance = chanceEffect->GetAmount();
        if (!roll_chance_i(procChance))
            return;

        caster->m_Events.AddEventAtOffset(new StormflurryEvent(caster, GetHitUnit(), GetSpell()->m_castId, damageEffect->GetAmount(),
            _mainHandDamageSpellId, _offHandDamageSpellId, procChance), 200ms);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_stormflurry::HandleProc, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
    }

private:
    uint32 _stormflurrySpellId;
    uint32 _mainHandDamageSpellId;
    uint32 _offHandDamageSpellId;
};

// 32175 - Stormstrike
// 32176 - Stormstrike Off-Hand
class spell_sha_stormflurry_damage : public SpellScript
{
    bool Load() override
    {
        return GetSpell()->m_customArg.type() == typeid(StormflurryEvent::Data);
    }

    void ApplyModifier(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        ApplyPct(pctMod, std::any_cast<StormflurryEvent::Data>(&GetSpell()->m_customArg)->DamagePercent);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_stormflurry_damage::ApplyModifier);
    }
};

// 195255 - Stormlash (Doomhammer artifact trait): while weapons are enhanced, attacks have a
// chance to grant Stormlash to up to 2 party/raid members (the target-selection is the buff's
// own DB2 data, not scripted). Confirmed genuine Legion content via web search - a distinct
// trait from the removed WoD-era "Stormlash Totem," the same reused-name-across-eras pattern
// already confirmed this session for Doom Winds/Stormflurry/Death's Embrace. Confirmed via
// two independent reference sources (identical implementations).
class spell_sha_stormlash : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_STORMLASH_BUFF });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_SHAMAN_STORMLASH_BUFF, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_stormlash::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 195222 - Stormlash Buff: whoever holds this buff deals extra Nature damage via
// SPELL_SHAMAN_STORMLASH_DAMAGE whenever their own attacks/casts land.
class spell_sha_stormlash_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_STORMLASH_DAMAGE });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_SHAMAN_STORMLASH_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_stormlash_buff::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 201845 - Stormbringer (script name kept from the later "Stormsurge" rename, the DB binds it by that name)
// "Your weapon attacks have a chance to reset the remaining cooldown on Stormstrike, and cause your next Stormstrike to cost
// less Maelstrom and trigger no cooldown."
class spell_sha_stormsurge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_STORMSURGE_PROC, SPELL_SHAMAN_STORMSTRIKE, SPELL_SHAMAN_WIND_STRIKES_BUFF });
    }

    static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Unit* shaman = eventInfo.GetActor();
        shaman->CastSpell(shaman, SPELL_SHAMAN_STORMSURGE_PROC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringAura = aurEff
        });

        // Stormstrike and Windstrike share one cooldown category, so this resets both
        shaman->GetSpellHistory()->ResetCooldown(SPELL_SHAMAN_STORMSTRIKE, true);

        // Wind Strikes (198292, Doomhammer): "When Stormbringer resets the remaining cooldown on Stormstrike, you gain $s1%
        // attack speed for $198293d."
        if (AuraEffect const* windStrikes = shaman->GetAuraEffect(SPELL_SHAMAN_WIND_STRIKES, EFFECT_0))
            shaman->CastSpell(shaman, SPELL_SHAMAN_WIND_STRIKES_BUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, windStrikes->GetAmount() } }
            });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_stormsurge::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 51564 - Tidal Waves
// Chain Heal or Riptide grants one stack of 53390 (two with Crashing Waves on Riptide). The buff is cast with its own base
// points: 51564 EFFECT_0 has none in 7.3.5, so overriding with it zeroed both bonuses, and Tidal Waves rank 2 (231785)
// modifies the points of 53390 itself.
class spell_sha_tidal_waves : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_TIDAL_WAVES });
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        SpellInfo const* procSpell = eventInfo.GetSpellInfo();
        int32 stacks = procSpell && procSpell->Id == SPELL_SHAMAN_RIPTIDE && target->HasAura(SPELL_SHAMAN_CRASHING_WAVES) ? 2 : 1;
        for (int32 i = 0; i < stacks; ++i)
            target->CastSpell(target, SPELL_SHAMAN_TIDAL_WAVES, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff
            });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_tidal_waves::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 28823 - Totemic Power
class spell_sha_t3_6p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_SHAMAN_TOTEMIC_POWER_ARMOR,
            SPELL_SHAMAN_TOTEMIC_POWER_ATTACK_POWER,
            SPELL_SHAMAN_TOTEMIC_POWER_SPELL_POWER,
            SPELL_SHAMAN_TOTEMIC_POWER_MP5
        });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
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
                spellId = SPELL_SHAMAN_TOTEMIC_POWER_MP5;
                break;
            case CLASS_MAGE:
            case CLASS_WARLOCK:
                spellId = SPELL_SHAMAN_TOTEMIC_POWER_SPELL_POWER;
                break;
            case CLASS_HUNTER:
            case CLASS_ROGUE:
                spellId = SPELL_SHAMAN_TOTEMIC_POWER_ATTACK_POWER;
                break;
            case CLASS_WARRIOR:
                spellId = SPELL_SHAMAN_TOTEMIC_POWER_ARMOR;
                break;
            default:
                return;
        }

        caster->CastSpell(target, spellId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_t3_6p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 28820 - Lightning Shield
class spell_sha_t3_8p_bonus : public AuraScript
{
    void PeriodicTick(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        // Need remove self if Lightning Shield not active
        if (!GetTarget()->GetAuraEffect(SPELL_AURA_PROC_TRIGGER_SPELL, SPELLFAMILY_SHAMAN, flag128(0x400), GetCaster()->GetGUID()))
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_t3_8p_bonus::PeriodicTick, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 64928 - Item - Shaman T8 Elemental 4P Bonus
class spell_sha_t8_elemental_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ELECTRIFIED });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        SpellInfo const* spellInfo = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_ELECTRIFIED, GetCastDifficulty());
        int32 amount = CalculatePct(static_cast<int32>(damageInfo->GetDamage()), aurEff->GetAmount());

        ASSERT(spellInfo->GetMaxTicks() > 0);
        amount /= spellInfo->GetMaxTicks();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetProcTarget();

        caster->CastSpell(target, SPELL_SHAMAN_ELECTRIFIED, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_t8_elemental_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 67228 - Item - Shaman T9 Elemental 4P Bonus (Lava Burst)
class spell_sha_t9_elemental_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LAVA_BURST_BONUS_DAMAGE });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        SpellInfo const* spellInfo = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_LAVA_BURST_BONUS_DAMAGE, GetCastDifficulty());
        int32 amount = CalculatePct(static_cast<int32>(damageInfo->GetDamage()), aurEff->GetAmount());

        ASSERT(spellInfo->GetMaxTicks() > 0);
        amount /= spellInfo->GetMaxTicks();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetProcTarget();

        caster->CastSpell(target, SPELL_SHAMAN_LAVA_BURST_BONUS_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_t9_elemental_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 70817 - Item - Shaman T10 Elemental 4P Bonus
class spell_sha_t10_elemental_4p_bonus : public AuraScript
{
    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetProcTarget();

        // try to find spell Flame Shock on the target
        AuraEffect* flameShock = target->GetAuraEffect(SPELL_AURA_PERIODIC_DAMAGE, SPELLFAMILY_SHAMAN, flag128(0x10000000), caster->GetGUID());
        if (!flameShock)
            return;

        Aura* flameShockAura = flameShock->GetBase();

        int32 maxDuration = flameShockAura->GetMaxDuration();
        int32 newDuration = flameShockAura->GetDuration() + aurEff->GetAmount() * IN_MILLISECONDS;

        flameShockAura->SetDuration(newDuration);
        // is it blizzlike to change max duration for FS?
        if (newDuration > maxDuration)
            flameShockAura->SetMaxDuration(newDuration);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_t10_elemental_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 70808 - Item - Shaman T10 Restoration 4P Bonus
class spell_sha_t10_restoration_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_CHAINED_HEAL });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        HealInfo* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal())
            return;

        SpellInfo const* spellInfo = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_CHAINED_HEAL, GetCastDifficulty());
        int32 amount = CalculatePct(static_cast<int32>(healInfo->GetHeal()), aurEff->GetAmount());

        ASSERT(spellInfo->GetMaxTicks() > 0);
        amount /= spellInfo->GetMaxTicks();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetProcTarget();

        caster->CastSpell(target, SPELL_SHAMAN_CHAINED_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_t10_restoration_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 200071 - Undulation
class spell_sha_undulation_passive : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_UNDULATION_PROC });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/)
    {
        if (++_castCounter == 3)
        {
            GetTarget()->CastSpell(GetTarget(), SPELL_SHAMAN_UNDULATION_PROC, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            _castCounter = 0;
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_undulation_passive::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    uint8 _castCounter = 1; // first proc happens after two casts, then one every 3 casts
};

// 33757 - Windfury Weapon: removed spell_sha_windfury_weapon entirely. Its whole premise - cast
// onto the weapon item, PreventHitDefaultEffect, substitute a separate "enchantment" spell
// (334302, confirmed absent) - was wrong. Real 33757's own EFFECT_0 targets self, not the weapon
// item, and is a plain APPLY_AURA/DUMMY that the engine already applies natively on cast; no
// script is needed for the cast side at all. See spell_sha_windfury_weapon_proc below for the
// resulting aura's proc behavior (also bound to 33757, since it's the same self-referential id).

bool WindfuryProcEvent::Execute(uint64 time, uint32 /*diff*/)
{
    if (!_target.Targets)
        return true;

    _target.Targets->Update(_shaman);
    if (!_target.Targets->GetUnitTarget())
        return true;

    CastSpellExtraArgs args;
    args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;
    args.TriggeringAura = _shaman->GetAuraEffect(SPELL_SHAMAN_WINDFURY_AURA, EFFECT_0); // prevent proc from itself

    _shaman->CastSpell(_target, SPELL_SHAMAN_WINDFURY_ATTACK, args);

    if (++_itr == _end)
        return true;

    _shaman->m_Events.AddEvent(this, Milliseconds(time) + _itr->Delay);
    return false;
}

void WindfuryProcEvent::Trigger(Unit* shaman, Unit* target)
{
    std::ptrdiff_t attacks = 2;
    shaman->m_Events.AddEventAtOffset(new WindfuryProcEvent(shaman, target, attacks), Sequence.front().Delay);
}

// 33757 - Windfury Weapon (proc, same id as the outer cast - see comment above)
class spell_sha_windfury_weapon_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_WINDFURY_ATTACK });
    }

    void HandleEffectProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        WindfuryProcEvent::Trigger(eventInfo.GetActor(), eventInfo.GetActionTarget());
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_sha_windfury_weapon_proc::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 192078 - Wind Rush Totem (Spell)
// 12676 - AreaTriggerId
struct areatrigger_sha_wind_rush_totem : AreaTriggerAI
{
    static constexpr uint32 REFRESH_TIME = 4500;

    using AreaTriggerAI::AreaTriggerAI;

    void OnUpdate(uint32 diff) override
    {
        _refreshTimer -= diff;
        if (_refreshTimer <= 0)
        {
            if (Unit* caster = at->GetCaster())
                for (ObjectGuid const& guid : at->GetInsideUnits())
                    if (Unit* unit = ObjectAccessor::GetUnit(*caster, guid))
                        CastSpeedBuff(caster, unit);

            _refreshTimer += REFRESH_TIME;
        }
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            CastSpeedBuff(caster, unit);
    }

    static void CastSpeedBuff(Unit* caster, Unit* unit)
    {
        if (!caster->IsValidAssistTarget(unit))
            return;

        caster->CastSpell(unit, SPELL_SHAMAN_WIND_RUSH, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

private:
    int32 _refreshTimer = REFRESH_TIME;
};

// 51533 - Feral Spirit
// The spell itself does nothing useful - it needs a script to actually summon
// the spirit wolves using the correct summon spell (228562). Without this the
// cast fires and the spirit wolves never appear.
class spell_sha_feral_spirit : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FERAL_SPIRIT_SUMMON });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetHitUnit(), SPELL_SHAMAN_FERAL_SPIRIT_SUMMON, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_feral_spirit::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// NPC 29264 - Spirit Wolf
// Each hit from a spirit wolf generates Maelstrom for the shaman owner.
// The energize dummy aura (231723) on the shaman acts as a "switch" - if the
// shaman has it, the wolf triggers the energize cast (190185) on every hit.
// DB note: creature_template.ScriptName must be 'npc_sha_feral_spirit' for entry 29264.
struct npc_sha_feral_spirit : public ScriptedAI
{
    npc_sha_feral_spirit(Creature* creature) : ScriptedAI(creature) { }

    void DamageDealt(Unit* /*victim*/, uint32& /*damage*/, DamageEffectType /*damageType*/) override
    {
        if (Unit* owner = me->GetOwner())
            if (owner->HasAura(SPELL_SHAMAN_FERAL_SPIRIT_ENERGIZE_DUMMY))
                me->CastSpell(owner, SPELL_SHAMAN_FERAL_SPIRIT_ENERGIZE, true);
    }
};

// 188070 - Healing Surge
// When the shaman has enough Maelstrom (checked via EFFECT_2 base points) the
// cast time is instantly set to zero and the Maelstrom cost is recorded. The
// energize effect (EFFECT_1) then drains exactly that amount so the UI shows
// the correct resource change without a separate aura or timer.
class spell_sha_healing_surge : public SpellScript
{
    int32 CalcCastTime(int32 castTime) override
    {
        // "$?a190899[ Consumes $s3 Maelstrom, if available, to become instant.][]"
        int32 requiredMaelstrom = GetEffectInfo(EFFECT_2).BasePoints;
        if (GetCaster()->HasAura(SPELL_SHAMAN_HEALING_SURGE_RANK_2) && GetCaster()->GetPower(POWER_MAELSTROM) >= requiredMaelstrom)
        {
            castTime = 0;
            _takenPower = requiredMaelstrom;
        }

        return castTime;
    }

    void HandleEnergize(SpellEffIndex /*effIndex*/)
    {
        SetEffectValue(-_takenPower);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_healing_surge::HandleEnergize, EFFECT_1, SPELL_EFFECT_ENERGIZE);
    }

private:
    int32 _takenPower = 0;
};

// 8042 - Earth Shock
// "Causing up to $s1 Nature damage based on Maelstrom spent": $s1 is the damage at the full cost (10 plus up to 90 optional
// Maelstrom). Without this every Earth Shock dealt the 100 Maelstrom damage.
// Earthfury (204398, honor talent): "Casting a 100 Maelstrom Earth Shock will Stun the target for $204399d."
class spell_sha_earth_shock : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_EARTHFURY_STUN });
    }

    int32 GetFullCost() const
    {
        int32 fullCost = 0;
        for (SpellPowerEntry const* power : GetSpellInfo()->PowerCosts)
            if (power && power->PowerType == POWER_MAELSTROM)
                fullCost += power->ManaCost + int32(power->OptionalCost);

        return fullCost;
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Optional<int32> spent = GetSpell()->GetPowerTypeCostAmount(POWER_MAELSTROM);
        if (!spent)
            return;

        int32 fullCost = GetFullCost();
        if (fullCost > 0)
            pctMod *= std::clamp(float(*spent) / float(fullCost), 0.0f, 1.0f);
    }

    void HandleEarthfury() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !caster->HasAura(SPELL_SHAMAN_EARTHFURY))
            return;

        int32 fullCost = GetFullCost();
        if (fullCost > 0 && GetSpell()->GetPowerTypeCostAmount(POWER_MAELSTROM).value_or(0) >= fullCost)
            caster->CastSpell(target, SPELL_SHAMAN_EARTHFURY_STUN, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_earth_shock::CalculateDamage);
        AfterHit += SpellHitFn(spell_sha_earth_shock::HandleEarthfury);
    }
};

// 187837 - Lightning Bolt (Enhancement)
// Overcharge (210727): "Lightning Bolt now consumes up to $s1 Maelstrom for up to $s2% increased damage". The optional cost
// itself is SpellPower.db2 data (it requires the talent aura), only the damage has to follow it.
class spell_sha_enhancement_lightning_bolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_OVERCHARGE, EFFECT_1 } });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* overcharge = GetCaster()->GetAuraEffect(SPELL_SHAMAN_OVERCHARGE, EFFECT_1))
            AddPct(pctMod, float(overcharge->GetAmount()) * GetOptionalMaelstromSpentPct(GetSpell()));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_enhancement_lightning_bolt::CalculateDamage);
    }
};

// 196840 - Frost Shock
// "Maelstrom increases damage and duration up to $s3%." The duration part is WorldObject::CalcSpellDuration's.
class spell_sha_frost_shock : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        AddPct(pctMod, float(GetEffectInfo(EFFECT_2).CalcValue(GetCaster())) * GetOptionalMaelstromSpentPct(GetSpell()));
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sha_frost_shock::CalculateDamage);
    }
};

// 215864 - Rainfall (Aura)
class spell_sha_rainfall_aura : public AuraScript
{
public:
    void SetDestination(Position const& dest)
    {
        _dest = dest;
        _hasDest = true;
    }

    // "Stormstrike and Lava Lash extend the duration of Rainfall by $s3 sec, up to a maximum of $s4 sec."
    void Extend()
    {
        Aura* aura = GetAura();
        int32 maxDuration = aura->GetMaxDuration();
        int32 extension = GetEffectInfo(EFFECT_2).CalcValue() * IN_MILLISECONDS;
        int32 limit = GetEffectInfo(EFFECT_3).CalcValue() * IN_MILLISECONDS;
        int32 newMaxDuration = std::min(maxDuration + extension, limit);
        if (newMaxDuration <= maxDuration)
            return;

        aura->SetMaxDuration(newMaxDuration);
        aura->SetDuration(aura->GetDuration() + newMaxDuration - maxDuration);
    }

private:
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RAINFALL_HEAL }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff) const
    {
        if (!_hasDest)
            return;

        GetTarget()->CastSpell(_dest, SPELL_SHAMAN_RAINFALL_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_rainfall_aura::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    Position _dest;
    bool _hasDest = false;
};

// 215864 - Rainfall
class spell_sha_rainfall : public SpellScript
{
    void StoreDestination() const
    {
        Aura* aura = GetHitAura();
        WorldLocation const* dest = GetExplTargetDest();
        if (!aura || !dest)
            return;

        if (spell_sha_rainfall_aura* script = aura->GetScript<spell_sha_rainfall_aura>())
            script->SetDestination(*dest);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sha_rainfall::StoreDestination);
    }
};

// 17364 - Stormstrike
// 60103 - Lava Lash
class spell_sha_rainfall_extend : public SpellScript
{
    void ExtendRainfall() const
    {
        if (Aura* rainfall = GetCaster()->GetAura(SPELL_SHAMAN_RAINFALL, GetCaster()->GetGUID()))
            if (spell_sha_rainfall_aura* script = rainfall->GetScript<spell_sha_rainfall_aura>())
                script->Extend();
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_rainfall_extend::ExtendRainfall);
    }
};

// 16196 - Resurgence
// "Your direct heal criticals refund a percentage of your maximum mana: ${$m1/100}.2% from Healing Wave, ${$m1/100*0.6}.2%
// from Healing Surge, Unleash Life or Riptide, and ${$m1/100*0.25}.2% from Chain Heal." The energize spell (101033) can
// only give whole percents, so the amount is computed here and logged under it.
// Bottomless Depths (197467): "Resurgence always triggers when you heal a target below $s1% health."
class spell_sha_resurgence : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RESURGENCE_ENERGIZE, SPELL_SHAMAN_QUEEN_ASCENDANT_BUFF });
    }

    static float GetManaShare(uint32 spellId)
    {
        switch (spellId)
        {
            case SPELL_SHAMAN_HEALING_WAVE:
                return 1.0f;
            case SPELL_SHAMAN_HEALING_SURGE:
            case SPELL_SHAMAN_UNLEASH_LIFE:
            case SPELL_SHAMAN_RIPTIDE:
                return 0.6f;
            case SPELL_SHAMAN_CHAIN_HEAL:
                return 0.25f;
            default:
                break;
        }
        return 0.0f;
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!healInfo || !spellInfo || GetManaShare(spellInfo->Id) <= 0.0f)
            return false;

        if (eventInfo.GetHitMask() & PROC_HIT_CRITICAL)
            return true;

        // the proc comes after the heal: compare the health the target had before it
        if (AuraEffect const* bottomlessDepths = GetTarget()->GetAuraEffect(SPELL_SHAMAN_BOTTOMLESS_DEPTHS, EFFECT_0))
            if (Unit const* healed = healInfo->GetTarget())
                return healed->HealthBelowPctDamaged(bottomlessDepths->GetAmount(), healInfo->GetEffectiveHeal());

        return false;
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* shaman = GetTarget();
        uint32 spellId = eventInfo.GetSpellInfo()->Id;
        bool isCritical = (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) != 0;
        float manaPct = float(aurEff->GetAmount()) / 100.0f * GetManaShare(spellId);

        // Refreshing Currents (207356, Sharas'dal): "Increases mana refunded by Resurgence by $s1% when Chain Heal critically
        // heals."
        if (isCritical && spellId == SPELL_SHAMAN_CHAIN_HEAL)
            if (AuraEffect const* refreshingCurrents = shaman->GetAuraEffect(SPELL_SHAMAN_REFRESHING_CURRENTS, EFFECT_0))
                AddPct(manaPct, refreshingCurrents->GetAmount());

        int32 mana = int32(CalculatePct(float(shaman->GetMaxPower(POWER_MANA)), manaPct));
        if (mana > 0)
            shaman->EnergizeBySpell(shaman, sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_RESURGENCE_ENERGIZE, DIFFICULTY_NONE), mana, POWER_MANA);

        // Queen Ascendant (207285, Sharas'dal): "Your direct heal criticals reduce the cast time of your next heal by $s1%."
        // The trait is a plain dummy aura without proc data of its own; the direct heals are the ones Resurgence reacts to.
        if (isCritical)
            if (AuraEffect const* queenAscendant = shaman->GetAuraEffect(SPELL_SHAMAN_QUEEN_ASCENDANT, EFFECT_0))
                shaman->CastSpell(shaman, SPELL_SHAMAN_QUEEN_ASCENDANT_BUFF, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringAura = aurEff,
                    .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, queenAscendant->GetAmount() } }
                });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_resurgence::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_resurgence::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 192249 - Storm Elemental
class spell_sha_storm_elemental : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_STORM_ELEMENTAL_SUMMON, SPELL_SHAMAN_STORM_ELEMENTAL_SUMMON_PRIMAL });
    }

    void HandleSummon(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(),
            SelectElementalSummonSpell(GetCaster(), SPELL_SHAMAN_STORM_ELEMENTAL_SUMMON, SPELL_SHAMAN_STORM_ELEMENTAL_SUMMON_PRIMAL), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_storm_elemental::HandleSummon, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 197995 - Wellspring
// The cast only picks the allies in the cone, each of them is then healed by a missile (198117 -> 197997).
class spell_sha_wellspring : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_WELLSPRING_MISSILE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_SHAMAN_WELLSPRING_MISSILE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_wellspring::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 210689 - Lightning Rod
// "Your Lightning Bolt and Chain Lightning have a $s1% chance to make the primary target a Lightning Rod for $197209d.
// Lightning Rods take $s2% of all damage you deal with Lightning Bolt and Chain Lightning." The damage is dealt through
// 197568, which has no base points of its own. The Elemental Overload copies count as damage dealt with the two spells but
// do not roll for a new rod.
class spell_sha_lightning_rod : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LIGHTNING_ROD_DEBUFF, SPELL_SHAMAN_LIGHTNING_ROD_DAMAGE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!spellInfo || !damageInfo || !damageInfo->GetDamage() || !eventInfo.GetProcTarget())
            return false;

        switch (spellInfo->Id)
        {
            case SPELL_SHAMAN_LIGHTNING_BOLT:
            case SPELL_SHAMAN_LIGHTNING_BOLT_OVERLOAD:
            case SPELL_SHAMAN_CHAIN_LIGHTNING:
            case SPELL_SHAMAN_CHAIN_LIGHTNING_OVERLOAD:
                return true;
            default:
                break;
        }

        return false;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* shaman = GetTarget();
        Unit* target = eventInfo.GetProcTarget();
        int32 damage = CalculatePct(int32(eventInfo.GetDamageInfo()->GetDamage()), GetEffect(EFFECT_1)->GetAmount());

        for (GuidUnorderedSet::iterator itr = _lightningRods.begin(); itr != _lightningRods.end();)
        {
            Unit* lightningRod = ObjectAccessor::GetUnit(*shaman, *itr);
            if (!lightningRod || !lightningRod->HasAura(SPELL_SHAMAN_LIGHTNING_ROD_DEBUFF, shaman->GetGUID()))
            {
                itr = _lightningRods.erase(itr);
                continue;
            }

            if (damage > 0)
                shaman->CastSpell(lightningRod, SPELL_SHAMAN_LIGHTNING_ROD_DAMAGE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .TriggeringAura = aurEff,
                    .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, damage } }
                });

            ++itr;
        }

        // only the primary target of the cast itself can become a rod
        uint32 spellId = eventInfo.GetSpellInfo()->Id;
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell || (spellId != SPELL_SHAMAN_LIGHTNING_BOLT && spellId != SPELL_SHAMAN_CHAIN_LIGHTNING))
            return;

        if (procSpell->m_targets.GetUnitTargetGUID() != target->GetGUID() || !roll_chance_i(aurEff->GetAmount()))
            return;

        shaman->CastSpell(target, SPELL_SHAMAN_LIGHTNING_ROD_DEBUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
        _lightningRods.insert(target->GetGUID());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_lightning_rod::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_lightning_rod::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    GuidUnorderedSet _lightningRods;
};

// 196935 - Voodoo Totem
//  7108 - SpellMiscId of the areatrigger
// "The totem Hexes all enemies within $196942a1 yds ... Damage or leaving the area will interrupt the effect." Hexhaustion
// (202318, "Cannot be Hexed again by Voodoo Totem") is an exclude-target aura of the Hex, but its own effect targets its
// caster, so it is added to the enemy directly.
struct areatrigger_sha_voodoo_totem : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Unit* totem = at->GetCaster();
        if (!totem || !totem->IsValidAttackTarget(unit) || unit->HasAura(SPELL_SHAMAN_VOODOO_TOTEM_HEXHAUSTION))
            return;

        totem->CastSpell(unit, SPELL_SHAMAN_VOODOO_TOTEM_HEX, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        totem->AddAura(SPELL_SHAMAN_VOODOO_TOTEM_HEXHAUSTION, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_SHAMAN_VOODOO_TOTEM_HEX, at->GetCasterGuid());
    }
};

// 207498 - Ancestral Protection (the aura Ancestral Protection Totem keeps on allies near it)
// EFFECT_1 is a school absorb of 1,000,000,000 that only marks the protected ally: it must not absorb anything.
class spell_sha_ancestral_protection : public AuraScript
{
    static void CalculateAmount(AuraScript const&, AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated)
    {
        amount = -1;
        canBeRecalculated = false;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_sha_ancestral_protection::CalculateAmount, EFFECT_1, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 255234 - Totemic Revival ("The player is able to Reincarnate.")
// Put on an ally who died under Ancestral Protection by the totem, which is consumed by it. While the aura lasts the dead
// player may resurrect with Totemic Revival (207553), offered like the other self resurrection spells.
class spell_sha_totemic_revival_available : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ANCESTRAL_PROTECTION_REVIVAL });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Player* player = GetTarget()->ToPlayer())
            if (!player->IsAlive())
                player->AddSelfResSpell(SPELL_SHAMAN_ANCESTRAL_PROTECTION_REVIVAL);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Player* player = GetTarget()->ToPlayer())
            player->RemoveSelfResSpell(SPELL_SHAMAN_ANCESTRAL_PROTECTION_REVIVAL);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_sha_totemic_revival_available::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_totemic_revival_available::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 207553 - Totemic Revival
class spell_sha_totemic_revival : public SpellScript
{
    void RemoveMarker() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_SHAMAN_TOTEMIC_REVIVAL_AVAILABLE);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_totemic_revival::RemoveMarker);
    }
};

// 201764 - Recall Cloudburst Totem
// "Trigger your Cloudburst Totem, releasing its stored healing." The release itself happens when the totem's aura (157504)
// leaves the shaman, see spell_sha_cloudburst_effect.
class spell_sha_recall_cloudburst_totem : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        for (Unit* controlled : caster->m_Controlled)
        {
            if (controlled->GetEntry() != NPC_SHAMAN_CLOUDBURST_TOTEM || !controlled->IsTotem())
                continue;

            controlled->ToTotem()->UnSummon();
            break;
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_recall_cloudburst_totem::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 210643 - Totem Mastery
// The four totems are summoned without a totem slot, so casting it again has to replace the ones that are still up.
class spell_sha_totem_mastery : public SpellScript
{
    void RemoveOldTotems() const
    {
        Unit* caster = GetCaster();
        std::vector<Totem*> oldTotems;
        for (Unit* controlled : caster->m_Controlled)
        {
            if (!controlled->IsTotem())
                continue;

            switch (controlled->GetEntry())
            {
                case NPC_SHAMAN_RESONANCE_TOTEM:
                case NPC_SHAMAN_STORM_TOTEM:
                case NPC_SHAMAN_EMBER_TOTEM:
                case NPC_SHAMAN_TAILWIND_TOTEM:
                    oldTotems.push_back(controlled->ToTotem());
                    break;
                default:
                    break;
            }
        }

        // UnSummon changes m_Controlled
        for (Totem* totem : oldTotems)
            totem->UnSummon();
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_sha_totem_mastery::RemoveOldTotems);
    }
};

// 157331 - Wind Gust (Storm Elemental)
// "Deals $s1 Nature damage to an enemy and generates ... Maelstrom for the Shaman": the energize is 226180, cast on the owner.
class spell_sha_wind_gust : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_WIND_GUST_ENERGIZE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        if (Unit* owner = caster->GetOwner())
            caster->CastSpell(owner, SPELL_SHAMAN_WIND_GUST_ENERGIZE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sha_wind_gust::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 53390 - Tidal Waves (buff)
// Echo of the Elements (108283), Restoration: "when you consume a charge of Tidal Waves, you have a $s1% chance to generate a
// charge of Riptide." The talent gives Riptide its charges (EFFECT_2, charge category 1228).
class spell_sha_tidal_waves_echo_of_the_elements : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RIPTIDE }) && ValidateSpellEffect({ { SPELL_SHAMAN_ECHO_OF_THE_ELEMENTS, EFFECT_0 } });
    }

    void HandleProc(ProcEventInfo const& /*eventInfo*/) const
    {
        Unit* shaman = GetTarget();
        AuraEffect const* echoOfTheElements = shaman->GetAuraEffect(SPELL_SHAMAN_ECHO_OF_THE_ELEMENTS, EFFECT_0);
        if (!echoOfTheElements || !roll_chance_i(echoOfTheElements->GetAmount()))
            return;

        if (uint32 chargeCategoryId = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_RIPTIDE, DIFFICULTY_NONE)->ChargeCategoryId)
            shaman->GetSpellHistory()->RestoreCharge(chargeCategoryId);
    }

    void Register() override
    {
        AfterProc += AuraProcFn(spell_sha_tidal_waves_echo_of_the_elements::HandleProc);
    }
};

// 204393 - Control of Lava (honor talent)
// "Your Flame Shock damage over time has a $h% chance to reset the remaining cooldown on Lava Burst, and increase its damage
// by $236746s1%." EFFECT_2 triggers the damage buff by itself; the cooldown part is done here.
class spell_sha_control_of_lava : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_LAVA_BURST, SPELL_SHAMAN_FLAME_SHOCK, SPELL_SHAMAN_FLAME_SHOCK_RESTORATION });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_SHAMAN_FLAME_SHOCK || spellInfo->Id == SPELL_SHAMAN_FLAME_SHOCK_RESTORATION);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& /*eventInfo*/) const
    {
        GetTarget()->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_LAVA_BURST, DIFFICULTY_NONE)->ChargeCategoryId);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_control_of_lava::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_control_of_lava::HandleProc, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 17364 - Stormstrike
// 115356 - Windstrike
// Forked Lightning (204349, honor talent): "When you use Stormstrike, you conjure bolts of lightning to up to two furthest
// enemies within $204350A1 yards". The talent aura has no proc flags, so it is cast from the strike.
class spell_sha_forked_lightning : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_FORKED_LIGHTNING_DAMAGE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SHAMAN_FORKED_LIGHTNING);
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_SHAMAN_FORKED_LIGHTNING_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_sha_forked_lightning::HandleAfterCast);
    }
};

// 204350 - Forked Lightning
class spell_sha_forked_lightning_damage : public SpellScript
{
    void SelectFurthestTargets(std::list<WorldObject*>& targets) const
    {
        uint32 maxTargets = GetSpellInfo()->MaxAffectedTargets;
        if (!maxTargets || targets.size() <= maxTargets)
            return;

        targets.sort(Trinity::ObjectDistanceOrderPred(GetCaster(), false));
        targets.resize(maxTargets);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sha_forked_lightning_damage::SelectFurthestTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 204264 - Swelling Waves (honor talent)
// "When you cast Healing Surge on yourself, you are healed for $s2% of the amount $m1 sec later."
class spell_sha_swelling_waves : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SWELLING_WAVES_HEAL }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || (spellInfo->Id != SPELL_SHAMAN_HEALING_SURGE && spellInfo->Id != SPELL_SHAMAN_HEALING_SURGE_ENHANCEMENT))
            return false;

        return eventInfo.GetActor() == GetTarget() && eventInfo.GetHealInfo() && eventInfo.GetHealInfo()->GetHeal();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        Unit* shaman = GetTarget();
        int32 heal = CalculatePct(int32(eventInfo.GetHealInfo()->GetHeal()), GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(shaman));
        if (heal <= 0)
            return;

        shaman->m_Events.AddEventAtOffset([shaman, heal]
        {
            if (shaman->IsAlive())
                shaman->CastSpell(shaman, SPELL_SHAMAN_SWELLING_WAVES_HEAL, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, heal } }
                });
        }, Seconds(aurEff->GetAmount()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_swelling_waves::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_swelling_waves::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 370 - Purge
// Electrocute (206642, honor talent): "When you successfully Purge a beneficial effect, the enemy suffers $206647o1 Nature
// damage over $206647d." Purifying Waters (204247, honor talent): "Whenever you successfuly Purge a target ..., you are healed
// for $204248s1% of your total health."
class spell_sha_purge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_ELECTROCUTE_DAMAGE, SPELL_SHAMAN_PURIFYING_WATERS_HEAL });
    }

    void HandleSuccessfulDispel(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_SHAMAN_ELECTROCUTE))
            caster->CastSpell(GetHitUnit(), SPELL_SHAMAN_ELECTROCUTE_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });

        if (caster->HasAura(SPELL_SHAMAN_PURIFYING_WATERS))
            caster->CastSpell(caster, SPELL_SHAMAN_PURIFYING_WATERS_HEAL, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectSuccessfulDispel += SpellEffectFn(spell_sha_purge::HandleSuccessfulDispel, EFFECT_0, SPELL_EFFECT_DISPEL);
    }
};

// 61295 - Riptide
// Rippling Waters (204269, honor talent): "Riptide Heals for $204281m1 when the spell ends its duration ... or is dispelled."
class spell_sha_riptide_rippling_waters : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_RIPPLING_WATERS_HEAL });
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode != AURA_REMOVE_BY_EXPIRE && removeMode != AURA_REMOVE_BY_ENEMY_SPELL)
            return;

        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_SHAMAN_RIPPLING_WATERS))
            return;

        caster->CastSpell(GetTarget(), SPELL_SHAMAN_RIPPLING_WATERS_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_riptide_rippling_waters::HandleRemove, EFFECT_1, SPELL_AURA_PERIODIC_HEAL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 2645 - Ghost Wolf
// Spectral Recovery (204261, honor talent): "While in Ghost Wolf, you heal $204262m1% health every $204262t1 sec."
// Spirit of the Maelstrom (198238, Doomhammer): "While in combat in Ghost Wolf form, you generate $s1 Maelstrom every
// $198240t sec." Both periodic auras (204262, 198240) are permanent and have to follow the form.
class spell_sha_ghost_wolf : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SPECTRAL_RECOVERY_HEAL, SPELL_SHAMAN_SPIRIT_OF_THE_MAELSTROM_PERIODIC });
    }

    void HandleApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* shaman = GetTarget();
        if (shaman->HasAura(SPELL_SHAMAN_SPECTRAL_RECOVERY))
            shaman->CastSpell(shaman, SPELL_SHAMAN_SPECTRAL_RECOVERY_HEAL, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff
            });

        if (shaman->HasAura(SPELL_SHAMAN_SPIRIT_OF_THE_MAELSTROM))
            shaman->CastSpell(shaman, SPELL_SHAMAN_SPIRIT_OF_THE_MAELSTROM_PERIODIC, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff
            });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* shaman = GetTarget();
        shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_SPECTRAL_RECOVERY_HEAL);
        shaman->RemoveAurasDueToSpell(SPELL_SHAMAN_SPIRIT_OF_THE_MAELSTROM_PERIODIC);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_sha_ghost_wolf::HandleApply, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_sha_ghost_wolf::HandleRemove, EFFECT_0, SPELL_AURA_MOD_SHAPESHIFT, AURA_EFFECT_HANDLE_REAL);
    }
};

// 198240 - Spirit of the Maelstrom
class spell_sha_spirit_of_the_maelstrom : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_SHAMAN_SPIRIT_OF_THE_MAELSTROM, EFFECT_0 } });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Unit* shaman = GetTarget();
        if (!shaman->IsInCombat())
            return;

        if (AuraEffect const* spiritOfTheMaelstrom = shaman->GetAuraEffect(SPELL_SHAMAN_SPIRIT_OF_THE_MAELSTROM, EFFECT_0))
            shaman->EnergizeBySpell(shaman, GetSpellInfo(), spiritOfTheMaelstrom->GetAmount(), POWER_MAELSTROM);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sha_spirit_of_the_maelstrom::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 191512 - Elementalist (The Fist of Ra-den)
// "Each time you cast Lava Burst, the remaining cooldown on $?s192249[Storm][Fire] Elemental is reduced by ${$m1/-1000} sec."
class spell_sha_elementalist : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_SHAMAN_LAVA_BURST;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();

        Player* shaman = GetTarget()->ToPlayer();
        if (!shaman)
            return;

        uint32 elementalSpellId = shaman->HasSpell(SPELL_SHAMAN_STORM_ELEMENTAL) ? SPELL_SHAMAN_STORM_ELEMENTAL : SPELL_SHAMAN_FIRE_ELEMENTAL;
        shaman->GetSpellHistory()->ModifyCooldown(elementalSpellId, Milliseconds(aurEff->GetAmount()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_elementalist::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_elementalist::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 207354 - Caress of the Tidemother (Sharas'dal)
// "Casting Healing Stream Totem reduces all damage you take by ${$s1/-1}% for $209950d."
// 198248 - Elemental Healing (Doomhammer)
// "Activating $?s210918[Ethereal Form][Astral Shift] heals you for ${$m1*5}% of your maximum health over $198249d." (the two
// spells share one family flag, spell_proc selects them)
// Both are dummy auras that name their buff; the buff takes its value from the trait rank.
class spell_sha_artifact_trait_buff : public AuraScript
{
public:
    explicit spell_sha_artifact_trait_buff(uint32 buffSpellId, uint32 triggeringSpellId)
        : _buffSpellId(buffSpellId), _triggeringSpellId(triggeringSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _buffSpellId });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        return !_triggeringSpellId || (eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == _triggeringSpellId);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* shaman = GetTarget();
        shaman->CastSpell(shaman, _buffSpellId, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, aurEff->GetAmount() } }
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_artifact_trait_buff::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_artifact_trait_buff::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    uint32 _buffSpellId;
    uint32 _triggeringSpellId;
};

// 191582 - Shamanistic Healing (The Fist of Ra-den)
// "When your health drops below $191591s1%, The Fist of Ra-den heals you for ${$191580s1*$s1}. Can occur only once every
// $191591d." 191591 is the marker of that cooldown and holds the health threshold.
class spell_sha_shamanistic_healing : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHAMAN_SHAMANISTIC_HEALING_HEAL })
            && ValidateSpellEffect({ { SPELL_SHAMAN_SHAMANISTIC_HEALING_COOLDOWN, EFFECT_0 } });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        Unit* shaman = GetTarget();
        if (!eventInfo.GetDamageInfo() || !shaman->IsAlive() || shaman->HasAura(SPELL_SHAMAN_SHAMANISTIC_HEALING_COOLDOWN))
            return false;

        SpellInfo const* cooldownSpell = sSpellMgr->AssertSpellInfo(SPELL_SHAMAN_SHAMANISTIC_HEALING_COOLDOWN, DIFFICULTY_NONE);
        return shaman->HealthBelowPct(cooldownSpell->GetEffect(EFFECT_0).CalcValue());
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* shaman = GetTarget();
        shaman->CastSpell(shaman, SPELL_SHAMAN_SHAMANISTIC_HEALING_COOLDOWN, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
        shaman->CastSpell(shaman, SPELL_SHAMAN_SHAMANISTIC_HEALING_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_sha_shamanistic_healing::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_sha_shamanistic_healing::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 60103 - Lava Lash
// Lashing Flames (238142, Doomhammer): "Your Flametongue damage causes the target to take $240842s1% increased damage from
// your next Lava Lash." The debuff (240842) has neither charges nor proc flags, so the Lava Lash that used it removes it.
class spell_sha_lashing_flames : public SpellScript
{
    void RemoveDebuff() const
    {
        if (Unit* target = GetHitUnit())
            target->RemoveAurasDueToSpell(SPELL_SHAMAN_LASHING_FLAMES_DEBUFF, GetCaster()->GetGUID());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sha_lashing_flames::RemoveDebuff);
    }
};

void AddSC_shaman_spell_scripts()
{
    RegisterSpellScript(spell_sha_aftershock);
    RegisterSpellScript(spell_sha_ancestral_guidance);
    RegisterSpellScript(spell_sha_ancestral_guidance_heal);
    RegisterSpellScript(spell_sha_artifact_gathering_storms);
    RegisterSpellScript(spell_sha_ascendance_restoration);
    RegisterSpellScript(spell_sha_feral_lunge);
    RegisterSpellScript(spell_sha_spirit_link);
    RegisterSpellScript(spell_sha_chain_lightning_energize);
    RegisterSpellScript(spell_sha_chain_lightning_overload);
    RegisterSpellScript(spell_sha_cloudburst);
    RegisterSpellScript(spell_sha_cloudburst_effect);
    RegisterSpellScript(spell_sha_earthgrab);
    RegisterSpellScript(spell_sha_crash_lightning);
    RegisterSpellScript(spell_sha_earthen_shield_absorb);
    RegisterSpellScript(spell_sha_deluge);
    RegisterSpellScript(spell_sha_deluge_healing_rain);
    RegisterSpellScript(spell_sha_downpour);
    RegisterSpellScript(spell_sha_earth_elemental);
    RegisterSpellScript(spell_sha_fire_elemental);
    RegisterSpellScript(spell_sha_earth_shield);
    RegisterSpellScript(spell_sha_earth_shock);
    RegisterSpellScript(spell_sha_earthen_rage_passive);
    RegisterSpellScript(spell_sha_earthen_rage_proc_aura);
    RegisterAreaTriggerAI(areatrigger_sha_earthquake);
    RegisterSpellScript(spell_sha_earthquake_tick);
    RegisterSpellScript(spell_sha_elemental_blast);
    RegisterSpellScript(spell_sha_enhancement_lightning_bolt);
    RegisterSpellScript(spell_sha_feral_spirit);
    RegisterCreatureAI(npc_sha_feral_spirit);
    RegisterSpellScript(spell_sha_flametongue);
    RegisterSpellScript(spell_sha_frost_shock);
    RegisterSpellScript(spell_sha_hailstorm);
    RegisterSpellAndAuraScriptPair(spell_sha_healing_rain, spell_sha_healing_rain_aura);
    RegisterSpellScript(spell_sha_healing_rain_target_limit);
    RegisterSpellScript(spell_sha_healing_stream_totem_heal);
    RegisterSpellScript(spell_sha_healing_surge);
    RegisterSpellScript(spell_sha_hot_hand);
    RegisterSpellScript(spell_sha_item_lightning_shield);
    RegisterSpellScript(spell_sha_item_lightning_shield_trigger);
    RegisterSpellScript(spell_sha_item_mana_surge);
    RegisterSpellScript(spell_sha_item_t6_trinket);
    RegisterSpellScript(spell_sha_item_t10_elemental_2p_bonus);
    RegisterSpellScript(spell_sha_item_t18_elemental_4p_bonus);
    RegisterSpellScript(spell_sha_lava_burst);
    RegisterSpellScript(spell_sha_lava_crit_chance);
    RegisterSpellScript(spell_sha_lava_surge);
    RegisterSpellScript(spell_sha_lava_surge_proc);
    RegisterSpellScript(spell_sha_lightning_bolt);
    RegisterSpellScript(spell_sha_lightning_bolt_overload);
    RegisterSpellScript(spell_sha_liquid_magma_totem);
    RegisterSpellScript(spell_sha_maelstrom_weapon);
    RegisterSpellScript(spell_sha_mastery_elemental_overload);
    RegisterSpellScript(spell_sha_mastery_elemental_overload_proc);
    RegisterSpellScript(spell_sha_path_of_flames_spread);
    RegisterSpellAndAuraScriptPair(spell_sha_rainfall, spell_sha_rainfall_aura);
    RegisterSpellScript(spell_sha_rainfall_extend);
    RegisterSpellScript(spell_sha_restorative_mists);
    RegisterSpellScript(spell_sha_resurgence);
    RegisterSpellScriptWithArgs(spell_sha_stormflurry, "spell_sha_artifact_stormflurry_stormstrike",
        SPELL_SHAMAN_STORMFLURRY_ARTIFACT, SPELL_SHAMAN_STORMSTRIKE_DAMAGE_MAIN_HAND, SPELL_SHAMAN_STORMSTRIKE_DAMAGE_OFF_HAND);
    RegisterSpellScriptWithArgs(spell_sha_stormflurry, "spell_sha_artifact_stormflurry_windstrike",
        SPELL_SHAMAN_STORMFLURRY_ARTIFACT, SPELL_SHAMAN_WINDSTRIKE_DAMAGE_MAIN_HAND, SPELL_SHAMAN_WINDSTRIKE_DAMAGE_OFF_HAND);
    RegisterSpellScript(spell_sha_stormflurry_damage);
    RegisterSpellScript(spell_sha_stormlash);
    RegisterSpellScript(spell_sha_stormlash_buff);
    RegisterSpellScript(spell_sha_storm_elemental);
    RegisterSpellScript(spell_sha_stormsurge);
    RegisterSpellScriptWithArgs(spell_sha_delayed_stormstrike_mod_charge_drop_proc, "spell_sha_stormsurge_proc");
    RegisterSpellScript(spell_sha_tidal_waves);
    RegisterSpellScript(spell_sha_t3_6p_bonus);
    RegisterSpellScript(spell_sha_t3_8p_bonus);
    RegisterSpellScript(spell_sha_t8_elemental_4p_bonus);
    RegisterSpellScript(spell_sha_t9_elemental_4p_bonus);
    RegisterSpellScript(spell_sha_t10_elemental_4p_bonus);
    RegisterSpellScript(spell_sha_t10_restoration_4p_bonus);
    RegisterSpellScript(spell_sha_undulation_passive);
    RegisterSpellScript(spell_sha_wellspring);
    RegisterSpellScript(spell_sha_windfury_weapon_proc);
    RegisterAreaTriggerAI(areatrigger_sha_wind_rush_totem);
    RegisterSpellScript(spell_sha_ancestral_protection);
    RegisterSpellScriptWithArgs(spell_sha_artifact_trait_buff, "spell_sha_caress_of_the_tidemother",
        uint32(SPELL_SHAMAN_CARESS_OF_THE_TIDEMOTHER_BUFF), uint32(SPELL_SHAMAN_HEALING_STREAM_TOTEM));
    RegisterSpellScriptWithArgs(spell_sha_artifact_trait_buff, "spell_sha_elemental_healing", uint32(SPELL_SHAMAN_ASTRAL_SHIFT_HEAL), uint32(0));
    RegisterSpellScript(spell_sha_control_of_lava);
    RegisterAreaTriggerAI(areatrigger_sha_crashing_storm);
    RegisterSpellScript(spell_sha_elementalist);
    RegisterSpellScript(spell_sha_forked_lightning);
    RegisterSpellScript(spell_sha_forked_lightning_damage);
    RegisterSpellScript(spell_sha_ghost_wolf);
    RegisterSpellScript(spell_sha_lashing_flames);
    RegisterSpellScript(spell_sha_lightning_rod);
    RegisterSpellScript(spell_sha_purge);
    RegisterSpellScript(spell_sha_recall_cloudburst_totem);
    RegisterSpellScript(spell_sha_riptide_rippling_waters);
    RegisterSpellScript(spell_sha_shamanistic_healing);
    RegisterSpellScript(spell_sha_spirit_of_the_maelstrom);
    RegisterSpellScript(spell_sha_swelling_waves);
    RegisterSpellScript(spell_sha_tidal_waves_echo_of_the_elements);
    RegisterSpellScript(spell_sha_totem_mastery);
    RegisterSpellScript(spell_sha_totemic_revival);
    RegisterSpellScript(spell_sha_totemic_revival_available);
    RegisterAreaTriggerAI(areatrigger_sha_voodoo_totem);
    RegisterSpellScript(spell_sha_wind_gust);
}
