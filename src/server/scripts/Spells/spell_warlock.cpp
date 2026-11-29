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
 * Scripts for spells with SPELLFAMILY_WARLOCK and SPELLFAMILY_GENERIC spells used by warlock players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_warl_".
 */

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "Creature.h"
#include "GameObject.h"
#include "GridNotifiersImpl.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Pet.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Random.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <any>
#include <array>
#include <vector>

enum WarlockSpells
{
    SPELL_WARLOCK_ABSOLUTE_CORRUPTION               = 196103,
    SPELL_WARLOCK_AGONY                             = 980,
    SPELL_WARLOCK_AGONY_ENERGIZE                    = 17941,
    SPELL_WARLOCK_BACKDRAFT                         = 196406,
    SPELL_WARLOCK_BACKDRAFT_PROC                    = 117828,
    SPELL_WARLOCK_CALL_DREADSTALKERS_SUMMON         = 193331,
    // Improved Dreadstalkers' Wild Imps (creature 99737): two spells named "Call Dreadstalkers"
    // whose destinations mirror the two Dreadstalker summons (193331/193332)
    SPELL_WARLOCK_CALL_DREADSTALKERS_IMP_1          = 196273,
    SPELL_WARLOCK_CALL_DREADSTALKERS_IMP_2          = 196274,
    // caster aura required by Channel Demonfire (SpellAuraRestrictions.CasterAuraSpell of 196447)
    SPELL_WARLOCK_CHANNEL_DEMONFIRE_ACTIVATOR       = 228312,
    SPELL_WARLOCK_CHANNEL_DEMONFIRE_DAMAGE          = 196448,
    // real id "Roaring Blaze" debuff (265931 doesn't exist); cross-referenced via Roaring
    // Blaze's (205184) own tooltip ("$205690s1") and 205690's own tooltip ("Damage taken from
    // the Warlock's Immolate increased by...") - exact mechanic match
    SPELL_WARLOCK_CONFLAGRATE_DEBUFF                = 205690,
    SPELL_WARLOCK_CONFLAGRATE_ENERGIZE              = 245330,
    SPELL_WARLOCK_CORRUPTION_DAMAGE                 = 146739,
    SPELL_WARLOCK_CREATE_HEALTHSTONE                = 23517,
    // real id "Death's Embrace" (453189 is a later-expansion remake id): EFFECT_0 is the aura
    // effect with the maximum damage increase %, EFFECT_1 a SPELL_EFFECT_DUMMY with the health threshold %
    SPELL_WARLOCK_DEATHS_EMBRACE                    = 234876,
    SPELL_WARLOCK_DEMONIC_CIRCLE_SUMMON             = 48018,
    SPELL_WARLOCK_DEMONBOLT                         = 157695,
    SPELL_WARLOCK_DEMONIC_CALLING                   = 205145,
    SPELL_WARLOCK_DEMONIC_CALLING_TRIGGER           = 205146,
    // caster aura required by Demonic Circle: Teleport (SpellAuraRestrictions.CasterAuraSpell of
    // 48020). Not in Spell.db2: a serverside spell (world.serverside_spell)
    SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST         = 62388,
    SPELL_WARLOCK_DEMONIC_CIRCLE_TELEPORT           = 48020,
    // Demonic Gateway (111771, confirmed via independent web sources - WowDB/Wowhead both
    // agree - since neither reference core declares the base cast id explicitly, only its
    // component pieces below).
    SPELL_WARLOCK_DEMONIC_GATEWAY                    = 111771,
    SPELL_WARLOCK_DEMONIC_GATEWAY_SUMMON_GREEN       = 113886,
    SPELL_WARLOCK_GATEWAY_PORTAL_VISUAL               = 113900,
    SPELL_WARLOCK_GATEWAY_INTERACT                    = 113902,
    SPELL_WARLOCK_GATEWAY_COOLDOWN_MARKER             = 113942,
    SPELL_WARLOCK_GATEWAY_TELEPORT_VISUAL_GREEN       = 236762,
    SPELL_WARLOCK_GATEWAY_TELEPORT_VISUAL_PURPLE      = 236671,
    NPC_WARLOCK_GATEWAY_GREEN                          = 59262,
    NPC_WARLOCK_GATEWAY_PURPLE                         = 59271,
    SPELL_WARLOCK_DEMONWRATH_AURA                   = 193440,
    SPELL_WARLOCK_DEMONWRATH_ENERGIZE               = 194379,
    SPELL_WARLOCK_DEVOUR_MAGIC_HEAL                 = 19658,
    SPELL_WARLOCK_DOOM                              = 603,
    SPELL_WARLOCK_DOOM_ENERGIZE                     = 193318,
    SPELL_WARLOCK_DRAIN_SOUL_ENERGIZE               = 205292,
    SPELL_WARLOCK_ERADICATION                       = 196412,
    SPELL_WARLOCK_EYE_LASER                         = 205231,
    SPELL_WARLOCK_ERADICATION_DEBUFF                = 196414,
    SPELL_WARLOCK_FEAR_EFFECT                       = 118699,
    SPELL_WARLOCK_FIRE_AND_BRIMSTONE                = 196408,
    SPELL_WARLOCK_FLAMESHADOW                       = 37379,
    SPELL_WARLOCK_GRIMOIRE_OF_SYNERGY_BUFF          = 171982,
    SPELL_WARLOCK_HAND_OF_DOOM                      = 196283,
    SPELL_WARLOCK_HAND_OF_GULDAN_DAMAGE             = 86040,
    // Wild Imp summon (creature 55659, one per cast): the id Hand of Gul'dan's own tooltip reads
    // its imp count from ("$104317m2"). 196282 summons creature 99739 "Wild Imps", an unselectable
    // helper unit, not the pet.
    SPELL_WARLOCK_HAND_OF_GULDAN_SUMMON             = 104317,
    SPELL_WARLOCK_HEALTH_FUNNEL_HEAL                = 217979,
    SPELL_WARLOCK_IMMOLATE                          = 348,
    SPELL_WARLOCK_IMMOLATE_ENERGIZE                 = 193540,
    SPELL_WARLOCK_IMMOLATE_PERIODIC                 = 157736,
    SPELL_WARLOCK_IMPENDING_DOOM                    = 196270,
    SPELL_WARLOCK_IMPENDING_DOOM_SUMMON             = 196271,
    SPELL_WARLOCK_IMPLOSION_DAMAGE                  = 196278,
    SPELL_WARLOCK_IMPLOSION_JUMP                    = 205205,
    // Wild Imp creature entries, needed by Implosion below to find the caster's currently
    // active imps via Unit::m_Controlled: 55659 is summoned by Hand of Gul'dan (104317) and
    // Impending Doom (196271), 99737 by Improved Dreadstalkers (196273/196274).
    NPC_WARLOCK_WILD_IMP                            = 55659,
    NPC_WARLOCK_WILD_IMP_DREADSTALKER               = 99737,
    SPELL_WARLOCK_IMPROVED_DREADSTALKERS            = 196272,
    SPELL_WARLOCK_INCINERATE_ENERGIZE               = 244670,
    SPELL_WARLOCK_PHANTOM_SINGULARITY_DAMAGE        = 205246,
    SPELL_WARLOCK_POWER_TRIP                        = 196605,
    SPELL_WARLOCK_POWER_TRIP_ENERGIZE               = 216125,
    SPELL_WARLOCK_RAIN_OF_FIRE                      = 5740,
    SPELL_WARLOCK_RAIN_OF_FIRE_DAMAGE               = 42223,
    SPELL_WARLOCK_ROARING_BLAZE                     = 205184,
    SPELL_WARLOCK_SEED_OF_CORRUPTION_DAMAGE         = 27285,
    SPELL_WARLOCK_SEED_OF_CORRUPTION_GENERIC        = 32865,
    SPELL_WARLOCK_SHADOWBURN_ENERGIZE               = 245731,
    SPELL_WARLOCK_SHADOWBURN_DEATH_ENERGIZE         = 29341,
    SPELL_WARLOCK_SHADOW_BOLT                       = 686,
    SPELL_WARLOCK_SHADOW_BOLT_ENERGIZE              = 194192,
    SPELL_WARLOCK_SHADOWFLAME                       = 37378,
    SPELL_WARLOCK_SHADOWY_INSPIRATION               = 196269,
    SPELL_WARLOCK_SHADOWY_INSPIRATION_EFFECT        = 196606,
    SPELL_WARLOCK_SOUL_CONDUIT_REFUND                = 215942,
    SPELL_WARLOCK_DEMONSKIN                         = 219272,
    SPELL_WARLOCK_SOUL_LEECH                        = 228974,
    SPELL_WARLOCK_SOUL_LEECH_ABSORB                 = 108366,
    // FIXME: both 281490 (this constant) and 6353 (spell_warl_soul_fire's own binding target,
    // its header comment) are confirmed absent from Spell.db2 under any id for this build. Four
    // same-named "Soul Fire" candidates were found (131381, 138554, 150289, 166864), all with an
    // identical single-effect SPELL_EFFECT_SCHOOL_DAMAGE structure and near-identical tooltip
    // text - none could be confidently disambiguated as the real Legion 7.3.5 id (no era-specific
    // NameSubtext, no reference-core corroboration found). Left unresolved rather than guessed
    // at. This was a live bug: spell_warl_soul_fire was actively bound to 6353 in the DB (an
    // earlier migration, 2025_05_30_04), so Soul Fire has been silently non-functional since -
    // unbinding below since a wrong-but-bound id is no better than an unbound one.
    SPELL_WARLOCK_SOUL_FIRE_ENERGIZE                = 281490,
    SPELL_WARLOCK_SOUL_SWAP_DOT_MARKER              = 92795,
    SPELL_WARLOCK_SOUL_SWAP_OVERRIDE                = 86211,
    SPELL_WARLOCK_SOULSHATTER_EFFECT                = 32835,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION               = 30108,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION_DOT_1         = 233490,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION_DOT_2         = 233496,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION_DOT_3         = 233497,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION_DOT_4         = 233498,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION_DOT_5         = 233499,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION_DAMAGE        = 196364,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION_ENERGIZE      = 31117,
    SPELL_WARLOCK_UNSTABLE_AFFLICTION_RANK_2        = 231791,

    // talents and passives
    SPELL_WARLOCK_CONTAGION                         = 196105,
    SPELL_WARLOCK_DEMONIC_POWER                     = 196099,
    SPELL_WARLOCK_FIREBOLT_RANK_2                   = 231795,
    SPELL_WARLOCK_GRIMOIRE_IMP                      = 111859,
    SPELL_WARLOCK_GRIMOIRE_VOIDWALKER               = 111895,
    SPELL_WARLOCK_GRIMOIRE_SUCCUBUS                 = 111896,
    SPELL_WARLOCK_GRIMOIRE_FELHUNTER                = 111897,
    SPELL_WARLOCK_GRIMOIRE_FELGUARD                 = 111898,
    SPELL_WARLOCK_GRIMOIRE_OF_SERVICE_BUFF          = 216187,
    SPELL_WARLOCK_SHADOW_BITE_RANK_2                = 231799,
    // Soul Link: 108415 is the Demonology passive (a plain dummy effect), 108446 the aura the demon carries
    // (SPELL_EFFECT_APPLY_AREA_AURA_OWNER: damage split and two dummies with the heal percentages), 108447 the heal
    SPELL_WARLOCK_SOUL_LINK                         = 108415,
    SPELL_WARLOCK_SOUL_LINK_AURA                    = 108446,
    SPELL_WARLOCK_SOUL_LINK_HEAL                    = 108447,
    SPELL_WARLOCK_SOW_THE_SEEDS                     = 196226,

    // honor talents
    SPELL_WARLOCK_CREMATION                         = 212282,
    SPELL_WARLOCK_CONFLAGRATE                       = 17962,
    SPELL_WARLOCK_CURSE_OF_SHADOWS_DAMAGE           = 236615,
    SPELL_WARLOCK_ESSENCE_DRAIN                     = 221711,
    SPELL_WARLOCK_ESSENCE_DRAIN_DEBUFF              = 221715,
    SPELL_WARLOCK_FOCUSED_CHAOS                     = 233577,
    SPELL_WARLOCK_GATEWAY_MASTERY                   = 248855,
    SPELL_WARLOCK_ROT_AND_DECAY                     = 212371,
    SPELL_WARLOCK_SHADOWBURN                        = 17877,
    SPELL_WARLOCK_SINGE_MAGIC_PET                   = 212620,
    SPELL_WARLOCK_SOULSHATTER_ENERGIZE              = 212921,
    SPELL_WARLOCK_SOULSHATTER_HASTE                 = 236471,

    // artifact traits
    SPELL_WARLOCK_CHAOS_BARRAGE_DAMAGE              = 187394,
    SPELL_WARLOCK_CHAOS_BARRAGE_PERIODIC            = 187385,
    SPELL_WARLOCK_CHAOS_BOLT                        = 116858,
    SPELL_WARLOCK_CHAOS_TEAR_CHAOS_BOLT             = 215279,
    SPELL_WARLOCK_CHAOS_TEAR_SUMMON                 = 215276,
    SPELL_WARLOCK_CHAOS_TEAR_VISUAL                 = 219117,
    SPELL_WARLOCK_COMPOUNDING_HORROR                = 199281,
    SPELL_WARLOCK_COMPOUNDING_HORROR_DAMAGE         = 231489,
    SPELL_WARLOCK_CRY_HAVOC                         = 238110,
    SPELL_WARLOCK_CRY_HAVOC_DAMAGE                  = 243011,
    SPELL_WARLOCK_DEADWIND_HARVESTER                = 216708,
    SPELL_WARLOCK_DEVOURER_OF_LIFE                  = 196301,
    SPELL_WARLOCK_DEVOURER_OF_LIFE_BUFF             = 215165,
    SPELL_WARLOCK_DIMENSIONAL_RIFT                  = 196586,
    SPELL_WARLOCK_DIMENSION_RIPPER                  = 219415,
    SPELL_WARLOCK_FATAL_ECHOES                      = 199257,
    SPELL_WARLOCK_HAVOC                             = 80240,
    SPELL_WARLOCK_REAP_SOULS                        = 216698,
    SPELL_WARLOCK_SHADOW_BARRAGE_PERIODIC           = 196659,
    SPELL_WARLOCK_SHADOWY_TEAR_SHADOW_BOLT          = 196657,
    SPELL_WARLOCK_SHADOWY_TEAR_SUMMON               = 196639,
    SPELL_WARLOCK_SHADOWY_TEAR_VISUAL               = 219107,
    SPELL_WARLOCK_SOUL_FLAME                        = 199471,
    SPELL_WARLOCK_SOUL_FLAME_DAMAGE                 = 199581,
    SPELL_WARLOCK_SOULSNATCHER                      = 196236,
    SPELL_WARLOCK_SOULSNATCHER_ENERGIZE             = 196234,
    SPELL_WARLOCK_THALKIELS_ASCENDANCE              = 238145,
    SPELL_WARLOCK_THALKIELS_ASCENDANCE_DAMAGE       = 242832,
    SPELL_WARLOCK_THALKIELS_CONSUMPTION_DAMAGE      = 211715,
    SPELL_WARLOCK_TORMENTED_SOULS                   = 216695,
    SPELL_WARLOCK_UNSTABLE_TEAR_SUMMON              = 187370,
    SPELL_WARLOCK_UNSTABLE_TEAR_VISUAL              = 219290,
    SPELL_WARLOCK_WRATH_OF_CONSUMPTION              = 199472,
    SPELL_WARLOCK_WRATH_OF_CONSUMPTION_BUFF         = 199646,

    NPC_WARLOCK_IMP                                 = 416,
    NPC_WARLOCK_FELHUNTER                           = 417,
    NPC_WARLOCK_SHADOWY_TEAR                        = 99887,
    NPC_WARLOCK_CHAOS_TEAR                          = 108493,
    NPC_WARLOCK_UNSTABLE_TEAR                       = 94584
};

// The five auras Unstable Affliction (30108) can put on one target at the same time.
constexpr std::array<uint32, 5> UnstableAfflictionDots =
{
    uint32(SPELL_WARLOCK_UNSTABLE_AFFLICTION_DOT_1),
    uint32(SPELL_WARLOCK_UNSTABLE_AFFLICTION_DOT_2),
    uint32(SPELL_WARLOCK_UNSTABLE_AFFLICTION_DOT_3),
    uint32(SPELL_WARLOCK_UNSTABLE_AFFLICTION_DOT_4),
    uint32(SPELL_WARLOCK_UNSTABLE_AFFLICTION_DOT_5)
};

// Calls predicate for each of the unit's own living demons (permanent pet, Wild Imps, Dreadstalkers, ...).
template <typename Predicate>
inline void ForEachActiveDemon(Unit const* owner, Predicate&& predicate)
{
    for (Unit* controlled : owner->m_Controlled)
        if (controlled->IsAlive() && controlled->GetCreatureType() == CREATURE_TYPE_DEMON)
            predicate(controlled);
}

// The warlock's damage over time effects on a unit: his own non-channeled Warlock-family auras that deal periodic damage.
inline bool IsDamageOverTimeEffectOf(Aura const* aura, ObjectGuid warlockGuid)
{
    SpellInfo const* spellInfo = aura->GetSpellInfo();
    if (aura->GetCasterGUID() != warlockGuid || spellInfo->SpellFamilyName != SPELLFAMILY_WARLOCK || spellInfo->IsChanneled())
        return false;

    return aura->HasEffectType(SPELL_AURA_PERIODIC_DAMAGE) || aura->HasEffectType(SPELL_AURA_PERIODIC_LEECH);
}

inline bool HasUnstableAfflictionOf(Unit const* victim, ObjectGuid warlockGuid)
{
    return std::any_of(UnstableAfflictionDots.begin(), UnstableAfflictionDots.end(), [victim, warlockGuid](uint32 spellId)
    {
        return victim->HasAura(spellId, warlockGuid);
    });
}

// Spell scripts also run on partitioned continent maps, where a demon can be owned by a different partition worker than
// its master. Casts, auras and damage are guarded by the engine; a direct poke into the demon's AI is not: the action runs
// now when the executing thread may touch the unit, and otherwise at the map's serial barrier with the unit resolved again
// by GUID. The action must capture GUIDs only, never pointers.
template <typename Action>
inline void RunOnUnitWhenSafe(Unit* unit, Action&& action)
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

enum MiscSpells
{
    SPELL_GEN_REPLENISHMENT                         = 57669,
    SPELL_PRIEST_SHADOW_WORD_DEATH                  = 32379 // real id (32409 doesn't exist)
};

// 146739 - Corruption
class spell_warl_absolute_corruption : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_ABSOLUTE_CORRUPTION, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARLOCK_ABSOLUTE_CORRUPTION);
    }

    void HandleApply(SpellEffIndex /*effIndex*/) const
    {
        if (Aura const* absoluteCorruption = GetCaster()->GetAura(SPELL_WARLOCK_ABSOLUTE_CORRUPTION))
        {
            Milliseconds duration = GetHitUnit()->IsPvP()
                ? Seconds(absoluteCorruption->GetSpellInfo()->GetEffect(EFFECT_0).CalcValue())
                : Milliseconds(-1);

            GetHitAura()->SetMaxDuration(duration.count());
            GetHitAura()->SetDuration(duration.count());
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_absolute_corruption::HandleApply, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 980 - Agony
// EFFECT_1 is a periodic dummy ticking alongside the damage: "Damage starts low and increases over
// the duration" (one more stack per tick, up to the aura's maximum - 6, raised by Agony Rank 2 and
// Writhe in Agony through SpellModOp::MaxAuraStacks) and "Agony damage sometimes generates 1 Soul
// Shard" (17941). The stack is raised with SetStackAmount, not ModStackAmount, which would also
// refresh the duration on every tick.
// The shard chance is not in the client data. As in both reference cores every tick adds 16 to a
// counter that starts at a random value and pays out a shard at 100; unlike them the remainder is
// kept instead of rerolled, so the long-term rate stays at 16% per tick, and the counter lives on
// the aura (per target) because there is no per-caster store.
class spell_warl_agony : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_AGONY_ENERGIZE });
    }

    void HandleDummyTick(AuraEffect const* aurEff)
    {
        if (uint32(GetStackAmount()) < GetAura()->CalcMaxStackAmount())
            SetStackAmount(GetStackAmount() + 1);

        Unit* caster = GetCaster();
        if (!caster)
            return;

        _shardCounter += 16.0f;
        if (_shardCounter < 100.0f)
            return;

        _shardCounter -= 100.0f;
        caster->CastSpell(caster, SPELL_WARLOCK_AGONY_ENERGIZE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_agony::HandleDummyTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    float _shardCounter = frand(0.0f, 99.0f);
};

// Called by 17962 - Conflagrate
class spell_warl_backdraft : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_BACKDRAFT, SPELL_WARLOCK_BACKDRAFT_PROC });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARLOCK_BACKDRAFT);
    }

    // "reduces the cast time of your next two Incinerates or Chaos Bolts": one stack per affected cast (the buff
    // stacks up to its CumulativeAura of 4 and spell_proc drops a stack, not the aura, when a cast uses it)
    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        for (int32 i = 0; i < 2; ++i)
        {
            caster->CastSpell(caster, SPELL_WARLOCK_BACKDRAFT_PROC, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_backdraft::HandleAfterCast);
    }
};

// 710 - Banish
class spell_warl_banish : public SpellScript
{
public:
    spell_warl_banish() {}

private:
    void HandleBanish(SpellMissInfo missInfo)
    {
        if (missInfo != SPELL_MISS_IMMUNE)
            return;

        if (Unit* target = GetHitUnit())
        {
            // Casting Banish on a banished target will remove applied aura
            if (Aura * banishAura = target->GetAura(GetSpellInfo()->Id, GetCaster()->GetGUID()))
                banishAura->Remove();
        }
    }

    void Register() override
    {
        BeforeHit += BeforeSpellHitFn(spell_warl_banish::HandleBanish);
    }
};

// 111400 - Burning Rush
class spell_warl_burning_rush : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    SpellCastResult CheckApplyAura()
    {
        Unit* caster = GetCaster();

        if (caster->GetHealthPct() <= float(GetEffectInfo(EFFECT_1).CalcValue(caster)))
        {
            SetCustomCastResultMessage(SPELL_CUSTOM_ERROR_YOU_DONT_HAVE_ENOUGH_HEALTH);
            return SPELL_FAILED_CUSTOM_ERROR;
        }

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_burning_rush::CheckApplyAura);
    }
};

// 111400 - Burning Rush
class spell_warl_burning_rush_aura : public AuraScript
{
    void PeriodicTick(AuraEffect const* aurEff)
    {
        if (GetTarget()->GetHealthPct() <= float(aurEff->GetAmount()))
        {
            PreventDefaultAction();
            Remove();
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_burning_rush_aura::PeriodicTick, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE_PERCENT);
    }
};

// 104316 - Call Dreadstalkers
class spell_warl_call_dreadstalkers : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARLOCK_CALL_DREADSTALKERS_SUMMON,
            uint32(SPELL_WARLOCK_CALL_DREADSTALKERS_SUMMON + 1),
            SPELL_WARLOCK_CALL_DREADSTALKERS_IMP_1,
            SPELL_WARLOCK_CALL_DREADSTALKERS_IMP_2
        });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_WARLOCK_CALL_DREADSTALKERS_SUMMON, true);
        caster->CastSpell(caster, SPELL_WARLOCK_CALL_DREADSTALKERS_SUMMON + 1, true);

        // Improved Dreadstalkers: "Call Dreadstalkers now also summons $s1 Wild Imps", one per summon spell
        if (AuraEffect const* improvedDreadstalkers = caster->GetAuraEffect(SPELL_WARLOCK_IMPROVED_DREADSTALKERS, EFFECT_0))
            for (int32 i = 0; i < improvedDreadstalkers->GetAmount(); ++i)
                caster->CastSpell(caster, (i % 2) ? SPELL_WARLOCK_CALL_DREADSTALKERS_IMP_2 : SPELL_WARLOCK_CALL_DREADSTALKERS_IMP_1, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_call_dreadstalkers::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 205145 - Demonic Calling (Demonology talent): "Shadowbolt has a $h% chance, and Demonwrath has a
// $s2% chance on each target, to make your next Call Dreadstalkers cost no Soul Shards." This script
// is the Shadow Bolt / Demonbolt half; the Demonwrath half is rolled per target hit in
// spell_warl_demonwrath. Only grants the buff (205146): consuming it is the buff's own DB2
// spell-modifier data.
class spell_warl_demonic_calling : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_DEMONIC_CALLING_TRIGGER });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Unit* caster = GetCaster();
        if (caster && eventInfo.GetSpellInfo() &&
            (eventInfo.GetSpellInfo()->Id == SPELL_WARLOCK_DEMONBOLT || eventInfo.GetSpellInfo()->Id == SPELL_WARLOCK_SHADOW_BOLT) &&
            roll_chance_i(20))
        {
            caster->CastSpell(caster, SPELL_WARLOCK_DEMONIC_CALLING_TRIGGER, true);
        }

        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warl_demonic_calling::CheckProc);
    }
};

// 157695 - Demonbolt
// "Damage increased $s3% for each demon you have active." The Soul Shard comes from the spell's own
// EFFECT_1 (trigger spell 196300).
class spell_warl_demonbolt : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        int32 demons = 0;
        ForEachActiveDemon(caster, [&demons](Unit const* /*demon*/) { ++demons; });

        int32 damage = GetHitDamage();
        AddPct(damage, demons * GetEffectInfo(EFFECT_2).CalcValue(caster));
        SetHitDamage(damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_demonbolt::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 193396 - Demonic Empowerment
// "Empowers your active demons": the aura effects target TARGET_UNIT_CASTER_AND_SUMMONS, which also
// selects the warlock himself - only demons may keep them.
// Shadowy Inspiration: "Demonic Empowerment also causes your next Shadow Bolt to be Instant."
// Power Trip: "Demonic Empowerment has a $s1% chance to generate 1 Soul Shard when used in combat."
class spell_warl_demonic_empowerment : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARLOCK_SHADOWY_INSPIRATION,
            SPELL_WARLOCK_SHADOWY_INSPIRATION_EFFECT,
            SPELL_WARLOCK_POWER_TRIP_ENERGIZE,
            SPELL_WARLOCK_THALKIELS_ASCENDANCE_DAMAGE
        }) && ValidateSpellEffect({ { SPELL_WARLOCK_POWER_TRIP, EFFECT_0 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove_if([](WorldObject const* target)
        {
            Creature const* creature = target->ToCreature();
            return !creature || creature->GetCreatureType() != CREATURE_TYPE_DEMON;
        });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_WARLOCK_SHADOWY_INSPIRATION))
            caster->CastSpell(caster, SPELL_WARLOCK_SHADOWY_INSPIRATION_EFFECT, true);

        if (AuraEffect const* powerTrip = caster->GetAuraEffect(SPELL_WARLOCK_POWER_TRIP, EFFECT_0))
            if (caster->IsInCombat() && roll_chance_i(powerTrip->GetAmount()))
                caster->CastSpell(caster, SPELL_WARLOCK_POWER_TRIP_ENERGIZE, true);

        // Thal'kiel's Ascendance (artifact trait): "Demonic Empowerment has a $s1% chance to enrage Thal'kiel, causing
        // each of your pets to deal $242832s1 Shadow damage to its current target."
        if (AuraEffect const* ascendance = caster->GetAuraEffect(SPELL_WARLOCK_THALKIELS_ASCENDANCE, EFFECT_0))
        {
            if (roll_chance_i(ascendance->GetAmount()))
            {
                ForEachActiveDemon(caster, [](Unit* demon)
                {
                    if (Unit* victim = demon->GetVictim())
                        demon->CastSpell(victim, SPELL_WARLOCK_THALKIELS_ASCENDANCE_DAMAGE, true);
                });
            }
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_demonic_empowerment::FilterTargets, EFFECT_ALL, TARGET_UNIT_CASTER_AND_SUMMONS);
        AfterCast += SpellCastFn(spell_warl_demonic_empowerment::HandleAfterCast);
    }
};

// 193439 - Demonwrath (damage, triggered every second by the 193440 channel)
// "dealing Shadow damage to all enemies within $193440s1 yds of any of your demons": the spell itself
// selects every enemy in a wide area around the caster, the targets are narrowed down here.
// "Demonwrath damage has a $193440s3% chance to generate 1 Soul Shard" - rolled once per damage
// pulse that hit something. Demonic Calling: "Demonwrath has a $205145s2% chance on each target".
class spell_warl_demonwrath : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_DEMONWRATH_ENERGIZE, SPELL_WARLOCK_DEMONIC_CALLING_TRIGGER })
            && ValidateSpellEffect({ { SPELL_WARLOCK_DEMONWRATH_AURA, EFFECT_2 }, { SPELL_WARLOCK_DEMONIC_CALLING, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        SpellInfo const* demonwrath = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_DEMONWRATH_AURA, GetCastDifficulty());
        float range = float(demonwrath->GetEffect(EFFECT_0).CalcValue(caster));

        std::vector<Unit const*> demons;
        ForEachActiveDemon(caster, [&demons](Unit const* demon) { demons.push_back(demon); });

        targets.remove_if([&demons, range](WorldObject const* target)
        {
            return std::none_of(demons.begin(), demons.end(), [target, range](Unit const* demon) { return demon->IsWithinDist(target, range); });
        });

        _hasTargets = !targets.empty();
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* demonicCalling = caster->GetAuraEffect(SPELL_WARLOCK_DEMONIC_CALLING, EFFECT_1))
            if (roll_chance_i(demonicCalling->GetAmount()))
                caster->CastSpell(caster, SPELL_WARLOCK_DEMONIC_CALLING_TRIGGER, true);
    }

    void HandleAfterCast() const
    {
        if (!_hasTargets)
            return;

        Unit* caster = GetCaster();
        SpellInfo const* demonwrath = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_DEMONWRATH_AURA, GetCastDifficulty());
        if (roll_chance_i(demonwrath->GetEffect(EFFECT_2).CalcValue(caster)))
            caster->CastSpell(caster, SPELL_WARLOCK_DEMONWRATH_ENERGIZE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_demonwrath::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_warl_demonwrath::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_warl_demonwrath::HandleAfterCast);
    }

    bool _hasTargets = false;
};

// 111771 - Demonic Gateway: summons a green gateway at the target destination (despawning any
// pre-existing gateway pair the caster already owns first). The matching purple gateway is
// summoned automatically by this spell's own second effect at the caster's position - not
// scripted, since it needs no destination resolution. Confirmed via two independent reference
// sources (identical implementations). Translated the raw CastSpell(x, y, z, spellId, ...) float-triple
// overload (this project's own CLAUDE.md already documents this doesn't exist in ArgusCore) to
// CastSpell(Position const&, ...), and Creature::GetOwner() (unreliable for temp summons that
// aren't guardian-type) to TempSummon::GetSummonerUnit(), the dedicated accessor for exactly
// this need.
class spell_warl_demonic_gateway : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_DEMONIC_GATEWAY_SUMMON_GREEN });
    }

    void HandleSummon()
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        WorldLocation const* dest = GetExplTargetDest();
        if (!caster || !dest)
            return;

        for (uint32 entry : { uint32(NPC_WARLOCK_GATEWAY_GREEN), uint32(NPC_WARLOCK_GATEWAY_PURPLE) })
        {
            std::list<Creature*> gates;
            caster->GetCreatureListWithEntryInGrid(gates, entry, 500.0f);

            for (Creature* gate : gates)
                if (gate->IsSummon() && gate->ToTempSummon()->GetSummonerUnit() == caster)
                    gate->DespawnOrUnsummon();
        }

        caster->CastSpell(*dest, SPELL_WARLOCK_DEMONIC_GATEWAY_SUMMON_GREEN, true);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_warl_demonic_gateway::HandleSummon);
    }
};

// 113902 - Gateway Interact: triggered by clicking either gateway NPC (bound via
// npc_spellclick_spells with cast_flags = NPC_CLICK_CAST_TARGET_CLICKER only, so the clicked
// gateway itself is the caster and the clicking player is the target - letting this script
// know both which gate was clicked and who to teleport). Finds the nearest matching
// opposite-color gateway belonging to the same owner and jumps the player there. Confirmed via
// two independent reference sources, but substantially redesigned: the references drive the whole
// interaction through a legacy raw UNIT_FIELD_INTERACT_SPELLID field plus a manual
// CreatureAI::OnSpellClick override with a `bool&` result parameter - ArgusCore's actual
// CreatureAI::OnSpellClick takes `bool spellClickHandled` by value (an already-resolved
// in-parameter, not an out-parameter the AI can veto), and click-to-cast wiring is DB-driven
// via npc_spellclick_spells (SpellClickInfo), including built-in SPELL_CLICK_USER_PARTY
// group-membership validation that replaces the reference's manual Group-comparison code
// entirely. The group-membership/fear/cooldown checks and "am I friendly to whoever's already
// interacting" logic are handled by that DB config plus this spell's own CheckCast, so no
// CreatureAI::OnSpellClick override is needed at all - see npc_warl_demonic_gateway below for
// the (much smaller) remaining creature AI piece.
class spell_warl_demonic_gateway_interact : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARLOCK_GATEWAY_COOLDOWN_MARKER,
            SPELL_WARLOCK_GATEWAY_TELEPORT_VISUAL_GREEN,
            SPELL_WARLOCK_GATEWAY_TELEPORT_VISUAL_PURPLE
        });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        Unit* player = GetExplTargetUnit();
        if (!caster || !player)
            return SPELL_FAILED_DONT_REPORT;

        if (player->HasAura(SPELL_WARLOCK_GATEWAY_COOLDOWN_MARKER) || player->IsFeared())
            return SPELL_FAILED_DONT_REPORT;

        return SPELL_CAST_OK;
    }

    void HandleTeleport()
    {
        Creature* clickedGate = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        Unit* player = GetExplTargetUnit();
        if (!clickedGate || !player || !clickedGate->IsSummon())
            return;

        Unit* owner = clickedGate->ToTempSummon()->GetSummonerUnit();
        if (!owner)
            return;

        bool clickedGreen = clickedGate->GetEntry() == NPC_WARLOCK_GATEWAY_GREEN;
        uint32 targetEntry = clickedGreen ? NPC_WARLOCK_GATEWAY_PURPLE : NPC_WARLOCK_GATEWAY_GREEN;

        std::list<Creature*> candidates;
        clickedGate->GetCreatureListWithEntryInGrid(candidates, targetEntry, 500.0f);
        candidates.remove_if([owner](Creature* gate)
        {
            return !gate->IsSummon() || gate->ToTempSummon()->GetSummonerUnit() != owner;
        });

        if (candidates.empty())
            return;

        candidates.sort([clickedGate](Creature const* a, Creature const* b)
        {
            return a->GetDistance(clickedGate) < b->GetDistance(clickedGate);
        });

        Creature* targetGate = candidates.front();

        player->CastSpell(player, SPELL_WARLOCK_GATEWAY_COOLDOWN_MARKER, true);

        // Gateway Mastery (honor talent of the gateway's owner): "Reduces the time between how often players can take
        // your Demonic Gateway by $s3 sec" - EFFECT_2 holds the negative number of seconds
        if (AuraEffect const* gatewayMastery = owner->GetAuraEffect(SPELL_WARLOCK_GATEWAY_MASTERY, EFFECT_2))
            if (Aura* marker = player->GetAura(SPELL_WARLOCK_GATEWAY_COOLDOWN_MARKER))
                marker->SetDuration(std::max(marker->GetDuration() + gatewayMastery->GetAmount() * IN_MILLISECONDS, 0));
        player->CastSpell(player, clickedGreen ? SPELL_WARLOCK_GATEWAY_TELEPORT_VISUAL_GREEN : SPELL_WARLOCK_GATEWAY_TELEPORT_VISUAL_PURPLE, true);

        float speedZ = 5.0f;
        float speedXY = player->GetExactDist2d(targetGate) * 10.0f / speedZ;
        player->GetMotionMaster()->MoveJump(targetGate->GetPosition(), speedXY, speedZ);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_demonic_gateway_interact::CheckCast);
        OnCast += SpellCastFn(spell_warl_demonic_gateway_interact::HandleTeleport);
    }
};

// 59262 (green) / 59271 (purple) - Demonic Gateway portals. Shared by both colors - just plays
// the portal visual on spawn. Everything else (click-to-cast wiring, non-attackable/no-client-
// control flags, passive react state) is DB-driven via creature_template/npc_spellclick_spells
// rather than runtime AI code, matching this project's established preference (e.g. the
// existing Gunship Turret spell-click NPC configuration) over the reference's legacy
// UNIT_FIELD_INTERACT_SPELLID-poking approach.
struct npc_warl_demonic_gateway : public ScriptedAI
{
    npc_warl_demonic_gateway(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->CastSpell(me, SPELL_WARLOCK_GATEWAY_PORTAL_VISUAL, true);
    }
};

// 152108 - Cataclysm
class spell_warl_cataclysm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_IMMOLATE_PERIODIC });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_IMMOLATE_PERIODIC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_cataclysm::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 196447 - Channel Demonfire
// Periodically deals damage to a random nearby enemy carrying the caster's own Immolate.
class spell_warl_channel_demonfire : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_IMMOLATE_PERIODIC, SPELL_WARLOCK_CHANNEL_DEMONFIRE_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck checker(caster, caster, 100.0f);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(caster, enemies, checker);
        Cell::VisitAllObjects(caster, searcher, 100.0f);

        enemies.remove_if(Trinity::UnitAuraCheck(false, SPELL_WARLOCK_IMMOLATE_PERIODIC, caster->GetGUID()));
        if (enemies.empty())
            return;

        caster->CastSpell(Trinity::Containers::SelectRandomContainerElement(enemies), SPELL_WARLOCK_CHANNEL_DEMONFIRE_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_channel_demonfire::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 116858 - Chaos Bolt
// 215279 - Chaos Bolt (cast by the Chaos Tear of Dimensional Rift; the tear is owned by the warlock)
class spell_warl_chaos_bolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_ERADICATION_DEBUFF, SPELL_WARLOCK_SOULSNATCHER_ENERGIZE, SPELL_WARLOCK_CRY_HAVOC_DAMAGE });
    }

    bool Load() override
    {
        return GetCaster()->GetCharmerOrOwnerPlayerOrPlayerItself() != nullptr;
    }

    // 196412/196414 - Eradication (Destruction talent): Chaos Bolt applies a damage-taken
    // debuff to the target if the caster has the talent. Confirmed via two independent
    // reference sources; the references' own standalone "Eradication" AuraScript does nothing
    // (its CheckProc always returns false) - the actual debuff application already lives on
    // Chaos Bolt's own hit handler in both references, matched here.
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* warlock = GetCaster()->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!warlock)
            return;

        SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), warlock->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1)));

        Unit* target = GetHitUnit();
        if (warlock->HasAura(SPELL_WARLOCK_ERADICATION))
            warlock->CastSpell(target, SPELL_WARLOCK_ERADICATION_DEBUFF, true);

        // Cry Havoc (artifact trait): "When Chaos Bolt damages a target afflicted by Havoc, it explodes"
        if (warlock->HasAura(SPELL_WARLOCK_CRY_HAVOC) && target->HasAura(SPELL_WARLOCK_HAVOC, warlock->GetGUID()))
            warlock->CastSpell(target, SPELL_WARLOCK_CRY_HAVOC_DAMAGE, true);
    }

    void CalcCritChance(Unit const* /*victim*/, float& critChance)
    {
        critChance = 100.0f;
    }

    // Soulsnatcher (artifact trait): "Chaos Bolt has a $m1% chance to refund 1 Soul Shard" - the warlock's own cast only
    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (GetSpellInfo()->Id != SPELL_WARLOCK_CHAOS_BOLT)
            return;

        if (AuraEffect const* soulsnatcher = caster->GetAuraEffect(SPELL_WARLOCK_SOULSNATCHER, EFFECT_0))
            if (roll_chance_i(soulsnatcher->GetAmount()))
                caster->CastSpell(caster, SPELL_WARLOCK_SOULSNATCHER_ENERGIZE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_chaos_bolt::HandleDummy, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_warl_chaos_bolt::CalcCritChance);
        AfterCast += SpellCastFn(spell_warl_chaos_bolt::HandleAfterCast);
    }
};

// 77220 - Mastery: Chaotic Energies
class spell_warl_chaotic_energies : public AuraScript
{
    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        AuraEffect const* effect1 = GetEffect(EFFECT_1);
        if (!effect1 || !GetTargetApplication()->HasEffect(EFFECT_1))
        {
            PreventDefaultAction();
            return;
        }

        // You take ${$s2/3}% reduced damage
        float damageReductionPct = float(effect1->GetAmount()) / 3;
        // plus a random amount of up to ${$s2/3}% additional reduced damage
        damageReductionPct += frand(0.0f, damageReductionPct);

        absorbAmount = CalculatePct(dmgInfo.GetDamage(), damageReductionPct);
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_warl_chaotic_energies::HandleAbsorb, EFFECT_2);
    }
};

// 17962 - Conflagrate
class spell_warl_conflagrate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_CONFLAGRATE_ENERGIZE });
    }

    void HandleAfterCast(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_CONFLAGRATE_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_conflagrate::HandleAfterCast, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 6201 - Create Healthstone
class spell_warl_create_healthstone : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_CREATE_HEALTHSTONE });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_CREATE_HEALTHSTONE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_create_healthstone::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 34130 - Create Healthstone (Soulwell)
// Grants a healthstone to whoever clicks the Soulwell object, same as the player's own personal
// Create Healthstone (6201, spell_warl_create_healthstone above).
class spell_warl_create_healthstone_soulwell : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_CREATE_HEALTHSTONE });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_CREATE_HEALTHSTONE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_create_healthstone_soulwell::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 108416 - Dark Pact
class spell_warl_dark_pact : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    // "Sacrifices $s2% of your demon's current health to shield you for $s1% of the sacrificed
    // health. If you have no demon, your health is sacrificed instead."
    void CalculateAmount(AuraEffect const* aurEff, int32& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 sacrificePct = GetEffectInfo(EFFECT_1).CalcValue(caster);
        Guardian* pet = caster->GetGuardianPet();
        if (pet && pet->IsAlive())
        {
            uint32 sacrificed = pet->CountPctFromCurHealth(sacrificePct);
            // engine-guarded health loss (the pet is another object); a share of its current health can never kill it
            Unit::DealDamage(caster, pet, sacrificed, nullptr, NODAMAGE, SPELL_SCHOOL_MASK_NORMAL, GetSpellInfo(), false);
            amount = int32(CalculatePct(sacrificed, aurEff->GetBaseAmount()));
        }
        else
        {
            uint32 sacrificed = caster->CountPctFromCurHealth(sacrificePct);
            caster->SetHealth(caster->GetHealth() - sacrificed);
            amount = int32(CalculatePct(sacrificed, aurEff->GetBaseAmount()));
        }
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warl_dark_pact::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 234876 - Death's Embrace
// Called by 980 - Agony, 146739 - Corruption and 233490, 233496, 233497, 233498, 233499 - Unstable Affliction
// "deal up to $s1% increased damage on targets below $m2% health. Higher damage increase against
// lower health targets": the bonus grows linearly from 0 at the threshold to $s1% at 0 health.
class spell_warl_deaths_embrace_dots : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_DEATHS_EMBRACE, EFFECT_1 } });
    }

    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit const* caster = GetCaster();
        if (!caster)
            return;

        // EFFECT_0 is the aura effect holding the maximum bonus, EFFECT_1 a plain SPELL_EFFECT_DUMMY holding the health threshold
        AuraEffect const* deathsEmbrace = caster->GetAuraEffect(SPELL_WARLOCK_DEATHS_EMBRACE, EFFECT_0);
        if (!deathsEmbrace)
            return;

        float healthLimit = float(deathsEmbrace->GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(caster));
        float healthPct = victim->GetHealthPct();
        if (healthLimit <= 0.0f || healthPct >= healthLimit)
            return;

        AddPct(pctMod, float(deathsEmbrace->GetAmount()) * (1.0f - healthPct / healthLimit));
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_warl_deaths_embrace_dots::CalculateDamage, EFFECT_ALL, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 48018 - Demonic Circle: Summon
// Demonic Circle: Teleport (48020) has SpellAuraRestrictions.CasterAuraSpell = 62388, so the engine
// refuses the cast unless the caster carries that aura. This periodic effect is what grants it:
// present while the caster stands within teleport range of the circle, removed otherwise.
class spell_warl_demonic_circle_summon : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes mode)
    {
        // If effect is removed by expire remove the summoned demonic circle too.
        if (!(mode & AURA_EFFECT_HANDLE_REAPPLY))
            GetTarget()->RemoveGameObject(GetId(), true);

        GetTarget()->RemoveAurasDueToSpell(SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST);
    }

    void HandleDummyTick(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        SpellInfo const* teleport = sSpellMgr->GetSpellInfo(SPELL_WARLOCK_DEMONIC_CIRCLE_TELEPORT, GetCastDifficulty());
        if (!teleport || !sSpellMgr->GetSpellInfo(SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST, DIFFICULTY_NONE))
            return;

        GameObject* circle = target->GetGameObject(GetId());
        if (circle && target->IsWithinDist(circle, teleport->GetMaxRange(true)))
        {
            if (!target->HasAura(SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST))
                target->CastSpell(target, SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST, true);
        }
        else
            target->RemoveAurasDueToSpell(SPELL_WARLOCK_DEMONIC_CIRCLE_ALLOW_CAST);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectApplyFn(spell_warl_demonic_circle_summon::HandleRemove,
            EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_demonic_circle_summon::HandleDummyTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 48020 - Demonic Circle: Teleport
// Server-side range check against the summoned circle. The client greys the button out through the
// 62388 caster aura maintained by spell_warl_demonic_circle_summon; that aura is refreshed once per
// second, so this covers the gap between two ticks.
class spell_warl_demonic_circle_teleport_check : public SpellScript
{
    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return SPELL_FAILED_DONT_REPORT;

        GameObject* circle = player->GetGameObject(SPELL_WARLOCK_DEMONIC_CIRCLE_SUMMON);
        if (!circle || !player->IsWithinDist(circle, GetSpellInfo()->GetMaxRange(true)))
            return SPELL_FAILED_OUT_OF_RANGE;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_demonic_circle_teleport_check::CheckCast);
    }
};

class spell_warl_demonic_circle_teleport : public AuraScript
{
    void HandleTeleport(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            if (GameObject* circle = player->GetGameObject(SPELL_WARLOCK_DEMONIC_CIRCLE_SUMMON))
            {
                player->NearTeleportTo(circle->GetPositionX(), circle->GetPositionY(), circle->GetPositionZ(), circle->GetOrientation());
                player->RemoveMovementImpairingAuras(false);
            }
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_warl_demonic_circle_teleport::HandleTeleport, EFFECT_0, SPELL_AURA_MECHANIC_IMMUNITY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 67518, 19505 - Devour Magic
class spell_warl_devour_magic : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_DEVOUR_MAGIC_HEAL })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    // Glyph of Felhunter (the old active-glyph system this once extended to the pet's owner)
    // doesn't exist under any id in this build - the old active-glyph system itself doesn't
    // exist in Legion, same as Warrior's Glyph of Heroic Leap.
    void OnSuccessfulDispel(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_FULL_MASK;
        args.AddSpellBP0(GetEffectInfo(EFFECT_1).CalcValue(caster));

        caster->CastSpell(caster, SPELL_WARLOCK_DEVOUR_MAGIC_HEAL, args);
    }

    void Register() override
    {
        OnEffectSuccessfulDispel += SpellEffectFn(spell_warl_devour_magic::OnSuccessfulDispel, EFFECT_0, SPELL_EFFECT_DISPEL);
    }
};

// 603 - Doom
class spell_warl_doom : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_DOOM_ENERGIZE, SPELL_WARLOCK_IMPENDING_DOOM_SUMMON })
            && ValidateSpellEffect({ { SPELL_WARLOCK_IMPENDING_DOOM, EFFECT_1 } });
    }

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_WARLOCK_DOOM_ENERGIZE, true);

        // Impending Doom: "it summons $s2 Wild Imps when it deals damage"
        if (Aura const* impendingDoom = caster->GetAura(SPELL_WARLOCK_IMPENDING_DOOM))
            for (int32 i = 0; i < impendingDoom->GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(caster); ++i)
                caster->CastSpell(GetTarget(), SPELL_WARLOCK_IMPENDING_DOOM_SUMMON, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_doom::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 198590 - Drain Soul
class spell_warl_drain_soul : public AuraScript
{
    // real Drain Soul (198590) EFFECT_0 is SPELL_AURA_PERIODIC_LEECH, not PERIODIC_DAMAGE, and
    // only has 2 effects total - the EFFECT_2 health-threshold % this reads has no data source
    // in this build; guarded with a bounds check below rather than assumed.
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_DRAIN_SOUL_ENERGIZE });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_WARLOCK_DRAIN_SOUL_ENERGIZE, true);
    }

    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (GetSpellInfo()->GetEffects().size() > EFFECT_2 && victim->HealthBelowPct(GetEffectInfo(EFFECT_2).CalcValue(GetCaster())))
            AddPct(pctMod, GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));
    }

    // Rot and Decay (honor talent): "Each time your Drain Soul deals damage, it increases the duration of your Unstable
    // Affliction, Corruption and Agony on the target by ${$s1/1000} sec."
    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        AuraEffect const* rotAndDecay = caster->GetAuraEffect(SPELL_WARLOCK_ROT_AND_DECAY, EFFECT_0);
        if (!rotAndDecay)
            return;

        auto extend = [this, caster, rotAndDecay](uint32 spellId)
        {
            Aura* dot = GetTarget()->GetAura(spellId, caster->GetGUID());
            if (!dot || dot->IsPermanent())
                return;

            int32 duration = dot->GetDuration() + rotAndDecay->GetAmount();
            if (duration > dot->GetMaxDuration())
                dot->SetMaxDuration(duration);
            dot->SetDuration(duration);
        };

        for (uint32 spellId : UnstableAfflictionDots)
            extend(spellId);
        extend(SPELL_WARLOCK_CORRUPTION_DAMAGE);
        extend(SPELL_WARLOCK_AGONY);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectApplyFn(spell_warl_drain_soul::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_LEECH, AURA_EFFECT_HANDLE_REAL);
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_warl_drain_soul::CalculateDamage, EFFECT_0, SPELL_AURA_PERIODIC_LEECH);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_drain_soul::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_LEECH);
    }
};

// 5782 - Fear
// The cast spell is only a dummy on the target; the disorient itself is 118699.
class spell_warl_fear : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_FEAR_EFFECT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_FEAR_EFFECT, GetSpell());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_fear::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 171975 - Grimoire of Synergy
// Applies its own passive aura to both the caster and their guardian pet; whichever one procs
// (damages or heals) has a chance to buff the other.
class spell_warl_grimoire_of_synergy : public SpellScript
{
    void HandleCast() const
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        player->AddAura(GetSpellInfo()->Id, player);
        if (Guardian* pet = player->GetGuardianPet())
            player->AddAura(GetSpellInfo()->Id, pet);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_warl_grimoire_of_synergy::HandleCast);
    }
};

// 171975 - Grimoire of Synergy (proc half)
class spell_warl_grimoire_of_synergy_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_GRIMOIRE_OF_SYNERGY_BUFF });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Unit* actor = eventInfo.GetActor();
        if (!actor)
            return false;

        if (actor->IsPet() || actor->IsGuardian())
        {
            Unit* owner = actor->GetOwner();
            if (!owner)
                return false;

            if (roll_chance_i(10))
                owner->CastSpell(owner, SPELL_WARLOCK_GRIMOIRE_OF_SYNERGY_BUFF, true);
            return true;
        }

        if (Player* player = actor->ToPlayer())
        {
            Guardian* guardian = player->GetGuardianPet();
            if (!guardian)
                return false;

            if (roll_chance_i(10))
                player->CastSpell(guardian, SPELL_WARLOCK_GRIMOIRE_OF_SYNERGY_BUFF, true);
            return true;
        }

        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warl_grimoire_of_synergy_aura::CheckProc);
    }
};

// 105174 - Hand of Gul'dan
// Costs 1 Soul Shard plus up to 3 optional ones (SpellPower: ManaCost 10, OptionalCost 30; a shard is
// 10 power). Summons one Wild Imp per shard spent and casts the impact (86040), handing the shard
// count over to spell_warl_hand_of_guldan_damage as the cast's custom argument.
class spell_warl_hand_of_guldan : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_HAND_OF_GULDAN_DAMAGE, SPELL_WARLOCK_HAND_OF_GULDAN_SUMMON });
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        // "$m1" is the maximum number of shards the spell can consume
        int32 shardsSpent = std::clamp(GetSpell()->GetPowerTypeCostAmount(POWER_SOUL_SHARDS).value_or(0) / 10, 1, std::max(GetEffectValue(), 1));

        for (int32 i = 0; i < shardsSpent; ++i)
            caster->CastSpell(target, SPELL_WARLOCK_HAND_OF_GULDAN_SUMMON, true);

        caster->CastSpell(target, SPELL_WARLOCK_HAND_OF_GULDAN_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(shardsSpent));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_hand_of_guldan::HandleOnHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 86040 - Hand of Gul'dan (impact)
// "Deals up to ${$m1*$86040m1} Shadowflame damage on impact to all enemies within $86040A1 yds of the
// target, applies Doom to each target [Hand of Doom]": the damage of one shard, multiplied by the
// number of shards spent. The multiplier has to be applied to the final hit damage: the spell's
// damage comes from its spell power coefficient, which a base point override does not scale.
class spell_warl_hand_of_guldan_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_HAND_OF_DOOM, SPELL_WARLOCK_DOOM });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (int32 const* shardsSpent = std::any_cast<int32>(&GetSpell()->m_customArg))
            SetHitDamage(GetHitDamage() * *shardsSpent);

        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_WARLOCK_HAND_OF_DOOM))
            caster->CastSpell(GetHitUnit(), SPELL_WARLOCK_DOOM, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_hand_of_guldan_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 196277 - Implosion (Demonology): commands all active Wild Imps to fly to the target and explode,
// dealing damage. The imps are found through Unit::m_Controlled (the established idiom for "my
// current pets/guardians", e.g. spell_dk.cpp's Dancing Rune Weapon lookup), filtered to the two Wild
// Imp creature entries the class can summon. Uses the Unit::m_Events/AddEventAtOffset lambda idiom
// for the ~1 sec travel delay before each imp detonates.
class spell_warl_implosion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_IMPLOSION_JUMP, SPELL_WARLOCK_IMPLOSION_DAMAGE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        ObjectGuid targetGuid = target->GetGUID();

        for (Unit* controlled : caster->m_Controlled)
        {
            Creature* imp = controlled->ToCreature();
            if (!imp || !imp->IsAlive() || (imp->GetEntry() != NPC_WARLOCK_WILD_IMP && imp->GetEntry() != NPC_WARLOCK_WILD_IMP_DREADSTALKER))
                continue;

            imp->CastStop();
            imp->CastSpell(target, SPELL_WARLOCK_IMPLOSION_JUMP, true);

            ObjectGuid impGuid = imp->GetGUID();
            caster->m_Events.AddEventAtOffset([caster, impGuid, targetGuid]()
            {
                Creature* imp = ObjectAccessor::GetCreature(*caster, impGuid);
                if (!imp)
                    return;

                if (Unit* target = ObjectAccessor::GetUnit(*caster, targetGuid))
                    imp->CastSpell(target, SPELL_WARLOCK_IMPLOSION_DAMAGE, true);

                imp->DisappearAndDie();
            }, 1000ms);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_implosion::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 48181 - Haunt
class spell_warl_haunt : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            if (Unit* caster = GetCaster())
                caster->GetSpellHistory()->ResetCooldown(GetId(), true);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectApplyFn(spell_warl_haunt::HandleRemove, EFFECT_1, SPELL_AURA_MOD_SCHOOL_MASK_DAMAGE_FROM_CASTER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 80240 - Havoc
// Applied to a secondary target; whenever the caster damages a different target while it's up,
// copies that damage onto the Havoc'd target too.
class spell_warl_havoc : public AuraScript
{
    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& procInfo) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Unit* victim = procInfo.GetActionTarget();
        Unit* target = procInfo.GetProcTarget();
        if (!victim || !target || victim == target)
            return;

        DamageInfo const* damageInfo = procInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        bool isChaosBolt = damageInfo->GetSpellInfo() && damageInfo->GetSpellInfo()->Id == SPELL_WARLOCK_CHAOS_BOLT;

        // Focused Chaos (honor talent): Chaos Bolt "no longer strikes additional targets afflicted by Havoc"
        if (isChaosBolt && caster->HasAura(SPELL_WARLOCK_FOCUSED_CHAOS))
            return;

        SpellNonMeleeDamage copy(caster, target, aurEff->GetSpellInfo(), aurEff->GetBase()->GetSpellVisual(), aurEff->GetSpellInfo()->SchoolMask);
        copy.damage = damageInfo->GetDamage();
        copy.cleanDamage = copy.damage;
        caster->DealSpellDamage(&copy, false);
        caster->SendSpellNonMeleeDamageLog(&copy);

        // Cry Havoc (artifact trait): "When Chaos Bolt damages a target afflicted by Havoc, it explodes"
        if (isChaosBolt && caster->HasAura(SPELL_WARLOCK_CRY_HAVOC))
            caster->CastSpell(target, SPELL_WARLOCK_CRY_HAVOC_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warl_havoc::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 755 - Health Funnel
// Each tick casts 217979 (EFFECT_0 damages the caster, EFFECT_1 heals the pet): the caster gives up
// the periodic effect's percentage of maximum health and the demon is healed for twice as much.
class spell_warl_health_funnel : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_HEALTH_FUNNEL_HEAL, EFFECT_1 } });
    }

    void OnPeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 sacrificed = int32(caster->CountPctFromMaxHealth(aurEff->GetAmount()));
        caster->CastSpell(GetTarget(), SPELL_WARLOCK_HEALTH_FUNNEL_HEAL, CastSpellExtraArgs(aurEff)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, sacrificed)
            .AddSpellMod(SPELLVALUE_BASE_POINT1, sacrificed * 2));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_health_funnel::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 6262 - Healthstone needs no script: its only effect is SPELL_EFFECT_HEAL_PCT ("Instantly restores
// $s1% health"), which the engine already resolves against maximum health.

// 348 - Immolate
class spell_warl_immolate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_IMMOLATE_PERIODIC});
    }

    void HandleOnEffectHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_IMMOLATE_PERIODIC, GetSpell());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_immolate::HandleOnEffectHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 157736 - Immolate (periodic)
// Keeps the caster's Channel Demonfire enabler (228312, the CasterAuraSpell of 196447) up while any
// of his Immolates is active, and drops Roaring Blaze with it ("until Immolate expires or is refreshed").
class spell_warl_immolate_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_CHANNEL_DEMONFIRE_ACTIVATOR, SPELL_WARLOCK_CONFLAGRATE_DEBUFF });
    }

    void HandleApply(AuraEffect const* aurEff, AuraEffectHandleModes mode)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (mode & AURA_EFFECT_HANDLE_REAPPLY)
            GetTarget()->RemoveAurasDueToSpell(SPELL_WARLOCK_CONFLAGRATE_DEBUFF, caster->GetGUID());

        // the enabler lasts longer than any single Immolate application
        caster->CastSpell(caster, SPELL_WARLOCK_CHANNEL_DEMONFIRE_ACTIVATOR, aurEff);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        GetTarget()->RemoveAurasDueToSpell(SPELL_WARLOCK_CONFLAGRATE_DEBUFF, caster->GetGUID());

        if (!caster->HasAura(SPELL_WARLOCK_CHANNEL_DEMONFIRE_ACTIVATOR))
            return;

        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck checker(caster, caster, 100.0f);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(caster, enemies, checker);
        Cell::VisitAllObjects(caster, searcher, 100.0f);
        enemies.remove_if(Trinity::UnitAuraCheck(false, SPELL_WARLOCK_IMMOLATE_PERIODIC, caster->GetGUID()));
        if (enemies.empty())
            caster->RemoveAurasDueToSpell(SPELL_WARLOCK_CHANNEL_DEMONFIRE_ACTIVATOR);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warl_immolate_periodic::HandleApply,
            EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warl_immolate_periodic::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 193541 - Immolate (Destruction passive)
// "Periodic damage generates 1 Soul Shard Fragment and has a $348s2% chance to generate an additional
// 1 on critical strikes."
class spell_warl_immolate_fragments : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_IMMOLATE_ENERGIZE })
            && ValidateSpellEffect({ { SPELL_WARLOCK_IMMOLATE, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_WARLOCK_IMMOLATE_PERIODIC;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* caster = GetTarget();
        caster->CastSpell(caster, SPELL_WARLOCK_IMMOLATE_ENERGIZE, aurEff);

        if (!(eventInfo.GetHitMask() & PROC_HIT_CRITICAL))
            return;

        if (roll_chance_i(sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_IMMOLATE, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(caster)))
            caster->CastSpell(caster, SPELL_WARLOCK_IMMOLATE_ENERGIZE, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warl_immolate_fragments::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warl_immolate_fragments::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 29722 - Incinerate
// EFFECT_1 (the damage) is an area effect around the target: without Fire and Brimstone ("Incinerate
// now hits all enemies near your target") only the target itself may be hit.
// "Generates $244670s1 Soul Shard Fragments and an additional 1 on critical strikes."
class spell_warl_incinerate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_INCINERATE_ENERGIZE, SPELL_WARLOCK_FIRE_AND_BRIMSTONE });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        if (GetCaster()->HasAura(SPELL_WARLOCK_FIRE_AND_BRIMSTONE))
            return;

        Unit* explicitTarget = GetExplTargetUnit();
        targets.clear();
        if (explicitTarget)
            targets.push_back(explicitTarget);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();

        // Cremation (honor talent): "Your Incinerate automatically applies Immolate"
        if (caster->HasAura(SPELL_WARLOCK_CREMATION))
            caster->CastSpell(GetHitUnit(), SPELL_WARLOCK_IMMOLATE_PERIODIC, true);

        if (IsHitCrit())
            caster->CastSpell(caster, SPELL_WARLOCK_INCINERATE_ENERGIZE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(1));
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_WARLOCK_INCINERATE_ENERGIZE, true);

        // Dimension Ripper (artifact trait): "Incinerate has a $h% chance to grant a charge of Dimensional Rift"
        if (Aura const* dimensionRipper = caster->GetAura(SPELL_WARLOCK_DIMENSION_RIPPER))
            if (roll_chance_i(dimensionRipper->GetSpellInfo()->ProcChance))
                if (SpellInfo const* dimensionalRift = sSpellMgr->GetSpellInfo(SPELL_WARLOCK_DIMENSIONAL_RIFT, DIFFICULTY_NONE))
                    if (dimensionalRift->ChargeCategoryId)
                        caster->GetSpellHistory()->RestoreCharge(dimensionalRift->ChargeCategoryId);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_incinerate::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_warl_incinerate::HandleHit, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_warl_incinerate::HandleAfterCast);
    }
};

// 205179 - Phantom Singularity
// Each tick the caster casts 205246 at the afflicted target: an area health leech around it.
class spell_warl_phantom_singularity : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_PHANTOM_SINGULARITY_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_WARLOCK_PHANTOM_SINGULARITY_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_phantom_singularity::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 5740 - Rain of Fire
/// Updated 7.1.5
class spell_warl_rain_of_fire : public AuraScript
{
    void HandleDummyTick(AuraEffect const* /*aurEff*/)
    {
        std::vector<AreaTrigger*> rainOfFireAreaTriggers = GetTarget()->GetAreaTriggers(SPELL_WARLOCK_RAIN_OF_FIRE);
        GuidUnorderedSet targetsInRainOfFire;

        for (AreaTrigger* rainOfFireAreaTrigger : rainOfFireAreaTriggers)
        {
            GuidUnorderedSet const& insideTargets = rainOfFireAreaTrigger->GetInsideUnits();
            targetsInRainOfFire.insert(insideTargets.begin(), insideTargets.end());
        }

        for (ObjectGuid insideTargetGuid : targetsInRainOfFire)
            if (Unit* insideTarget = ObjectAccessor::GetUnit(*GetTarget(), insideTargetGuid))
                if (!GetTarget()->IsFriendlyTo(insideTarget))
                    GetTarget()->CastSpell(insideTarget, SPELL_WARLOCK_RAIN_OF_FIRE_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_rain_of_fire::HandleDummyTick, EFFECT_3, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// Called by 17962 - Conflagrate
class spell_warl_roaring_blaze : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_ROARING_BLAZE, SPELL_WARLOCK_CONFLAGRATE_DEBUFF, SPELL_WARLOCK_IMMOLATE_PERIODIC });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_WARLOCK_ROARING_BLAZE);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        // "increases your remaining Immolate damage on the target"
        if (!GetHitUnit()->HasAura(SPELL_WARLOCK_IMMOLATE_PERIODIC, GetCaster()->GetGUID()))
            return;

        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_CONFLAGRATE_DEBUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_roaring_blaze::HandleDummy, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Removed spell_warl_seduction (6358 - Seduction, Special Ability): its entire function was
// gated behind Glyph of Succubus (SPELL_WARLOCK_GLYPH_OF_SUCCUBUS, 56250), which - like Glyph
// of Felhunter above - doesn't exist under any id in this build; the old active-glyph system
// itself doesn't exist in Legion. Without it the script had no reachable behavior at all.

// 27285 - Seed of Corruption (damage)
class spell_warl_seed_of_corruption : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_CORRUPTION_DAMAGE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_CORRUPTION_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_seed_of_corruption::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

class spell_warl_seed_of_corruption_dummy : public SpellScript
{
    void RemoveVisualMissile(WorldObject*& target) const
    {
        target = nullptr;
    }

    // Sow the Seeds: "Seed of Corruption will now embed a demon seed in $s1 additional nearby enemies."
    void SelectTarget(std::list<WorldObject*>& targets) const
    {
        Unit* explicitTarget = GetExplTargetUnit();
        if (targets.size() < 2 || !explicitTarget)
            return;

        ObjectGuid casterGuid = GetCaster()->GetGUID();
        int32 additionalTargets = 0;
        if (AuraEffect const* sowTheSeeds = GetCaster()->GetAuraEffect(SPELL_WARLOCK_SOW_THE_SEEDS, EFFECT_0))
            additionalTargets = std::max(sowTheSeeds->GetAmount(), 0);

        // the other enemies in range that do not carry a seed yet
        targets.remove(explicitTarget);
        targets.remove_if(Trinity::UnitAuraCheck(true, GetSpellInfo()->Id, casterGuid));

        // primary target doesn't have seed: keep it. Otherwise select a random other target with no seed
        WorldObject* primaryTarget = explicitTarget;
        if (explicitTarget->HasAura(GetSpellInfo()->Id, casterGuid) && !targets.empty())
        {
            primaryTarget = Trinity::Containers::SelectRandomContainerElement(targets);
            targets.remove(primaryTarget);
        }

        if (additionalTargets > 0)
            Trinity::Containers::RandomResize(targets, uint32(additionalTargets));
        else
            targets.clear();

        targets.push_front(primaryTarget);
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_warl_seed_of_corruption_dummy::RemoveVisualMissile, EFFECT_0, TARGET_UNIT_TARGET_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_seed_of_corruption_dummy::SelectTarget, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_seed_of_corruption_dummy::SelectTarget, EFFECT_2, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 27243 - Seed of Corruption
class spell_warl_seed_of_corruption_dummy_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SEED_OF_CORRUPTION_DAMAGE });
    }

    void OnPeriodic(AuraEffect const* aurEff) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_WARLOCK_SEED_OF_CORRUPTION_DAMAGE, aurEff);
    }

    void CalculateBuffer(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        amount = caster->SpellBaseDamageBonusDone(GetSpellInfo()->GetSchoolMask()) * GetEffectInfo(EFFECT_0).CalcValue(caster) / 100;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo)
            return;

        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (!damageInfo->GetAttacker() || damageInfo->GetAttacker() != caster)
            return;

        // other seed explosions detonate this instantly, no matter what damage amount is
        if (!damageInfo->GetSpellInfo() || damageInfo->GetSpellInfo()->Id != SPELL_WARLOCK_SEED_OF_CORRUPTION_DAMAGE)
        {
            int32 amount = aurEff->GetAmount() - damageInfo->GetDamage();
            if (amount > 0)
            {
                aurEff->SetAmount(amount);
                if (!GetTarget()->HealthBelowPctDamaged(1, damageInfo->GetDamage()))
                    return;
            }
        }

        Remove();

        caster->CastSpell(eventInfo.GetActionTarget(), SPELL_WARLOCK_SEED_OF_CORRUPTION_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_seed_of_corruption_dummy_aura::OnPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_warl_seed_of_corruption_dummy_aura::CalculateBuffer, EFFECT_2, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_warl_seed_of_corruption_dummy_aura::HandleProc, EFFECT_2, SPELL_AURA_DUMMY);
    }
};

// 32863 - Seed of Corruption
// 36123 - Seed of Corruption
// 38252 - Seed of Corruption
// 39367 - Seed of Corruption
// 44141 - Seed of Corruption
// 70388 - Seed of Corruption
// Monster spells, triggered only on amount drop (not on death)
class spell_warl_seed_of_corruption_generic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SEED_OF_CORRUPTION_GENERIC });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        int32 amount = aurEff->GetAmount() - damageInfo->GetDamage();
        if (amount > 0)
        {
            const_cast<AuraEffect*>(aurEff)->SetAmount(amount);
            return;
        }

        Remove();

        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(eventInfo.GetActionTarget(), SPELL_WARLOCK_SEED_OF_CORRUPTION_GENERIC, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warl_seed_of_corruption_generic::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 17877 - Shadowburn
// "Generates $245731s1 Soul Shard Fragments and an additional $29341s1 Soul Shard Fragments if the
// target dies within $d."
class spell_warl_shadowburn : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SHADOWBURN_ENERGIZE, SPELL_WARLOCK_SHADOWBURN_DEATH_ENERGIZE });
    }

    void HandleEnergize() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_WARLOCK_SHADOWBURN_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });

        if (GetHitUnit()->IsAlive())
            return;

        // killing target with current spell doesn't apply the aura (apply/remove scripts don't execute)
        // but we can use the fact that it still gets created and immediately marked as removed to detect that case
        Aura* hitAura = GetHitAura(false, true);
        if (!hitAura || !hitAura->IsRemoved())
            return;

        TryEnergize(Object::ToPlayer(caster), GetHitUnit(), GetSpell(), nullptr);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_warl_shadowburn::HandleEnergize);
    }

public:
    static void TryEnergize(Player* caster, Unit const* target, Spell const* triggeringSpell, AuraEffect const* triggeringAura)
    {
        if (!caster)
            return;

        if (caster->isHonorOrXPTarget(target))
        {
            caster->CastSpell(caster, SPELL_WARLOCK_SHADOWBURN_DEATH_ENERGIZE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = triggeringSpell,
                .TriggeringAura = triggeringAura
            });
        }
    }
};

class spell_warl_shadowburn_aura : public AuraScript
{
    void RemoveEffect(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        spell_warl_shadowburn::TryEnergize(Object::ToPlayer(GetCaster()), GetTarget(), nullptr, aurEff);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_warl_shadowburn_aura::RemoveEffect, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 686 - Shadow Bolt
class spell_warl_shadow_bolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo ({ SPELL_WARLOCK_SHADOW_BOLT_ENERGIZE });
    }

    // "$?c2[Generates 1 Soul Shard.][]": Demonology only
    void HandleAfterCast()
    {
        Player* caster = GetCaster()->ToPlayer();
        if (caster && caster->GetPrimarySpecialization() != ChrSpecialization::WarlockDemonology)
            return;

        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_SHADOW_BOLT_ENERGIZE, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_shadow_bolt::HandleAfterCast);
    }
};

enum WarlockPetSpells
{
    SPELL_SUCCUBUS_WHIPLASH        = 6360,
    SPELL_VOIDWALKER_SUFFERING     = 17735,
    SPELL_FELHUNTER_SPELL_LOCK     = 19647,
    SPELL_IMP_CAUTERIZE_MASTER     = 119899,
    SPELL_FELGUARD_FELSTORM        = 89751,
    SPELL_INFERNAL_METEOR_STRIKE   = 171017,
    SPELL_DOOMGUARD_SHADOW_LOCK    = 171138
};

// The Command Demon spells below (119905, 119907, 119909, 119910, 119914, 171140, 171152) carry
// their own cooldown in SpellCooldowns, which the engine starts when they are cast. The scripts must
// not add the pet ability's cooldown on top of it: SpellHistory::ModifyCooldown extends a running
// cooldown, so doing that doubled every one of them.

// 171140 - Shadow Lock
// Commands a Doomguard guardian pet to interrupt/silence the target.
class spell_warl_shadow_lock : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DOOMGUARD_SHADOW_LOCK });
    }

    SpellCastResult CheckCast() const
    {
        Guardian* pet = GetCaster()->GetGuardianPet();
        if (!pet)
            return SPELL_FAILED_DONT_REPORT;

        if (pet->GetSpellHistory()->HasCooldown(SPELL_DOOMGUARD_SHADOW_LOCK))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        Guardian* pet = caster->GetGuardianPet();
        if (!pet || !target)
            return;

        pet->CastSpell(target, SPELL_DOOMGUARD_SHADOW_LOCK, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_shadow_lock::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_warl_shadow_lock::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 6353 - Soul Fire
class spell_warl_soul_fire : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_WARLOCK_SOUL_FIRE_ENERGIZE,
            SPELL_WARLOCK_IMMOLATE_PERIODIC
        });
    }

    void HandleTriggers(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();

        caster->CastSpell(caster, SPELL_WARLOCK_SOUL_FIRE_ENERGIZE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });

        caster->CastSpell(GetHitUnit(), SPELL_WARLOCK_IMMOLATE_PERIODIC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_warl_soul_fire::HandleTriggers, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 196098 - Soul Harvest
// Extends its own duration based on how many nearby enemies carry the caster's spec DoT (Agony
// for Affliction, Doom for Demonology, Immolate for Destruction), capped at 15 targets and at the
// spell's own max duration (both read from its own DB2 effects rather than hardcoded).
class spell_warl_soul_harvest : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { spellInfo->Id, EFFECT_2 } });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Player* caster = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!caster)
            return;

        uint32 dotSpellId = SPELL_WARLOCK_AGONY;
        switch (caster->GetPrimarySpecialization())
        {
            case ChrSpecialization::WarlockDemonology:
                dotSpellId = SPELL_WARLOCK_DOOM;
                break;
            case ChrSpecialization::WarlockDestruction:
                dotSpellId = SPELL_WARLOCK_IMMOLATE_PERIODIC;
                break;
            default:
                break;
        }

        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck checker(caster, caster, 100.0f);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(caster, enemies, checker);
        Cell::VisitAllObjects(caster, searcher, 100.0f);
        enemies.remove_if(Trinity::UnitAuraCheck(false, dotSpellId, caster->GetGUID()));

        int64 affectedCount = std::min<int64>(int64(enemies.size()), 15);
        Milliseconds perTarget = Seconds(GetEffectInfo(EFFECT_1).CalcValue());
        Milliseconds maxDuration = Seconds(GetEffectInfo(EFFECT_2).CalcValue());
        Milliseconds newDuration = std::min(Milliseconds(GetAura()->GetMaxDuration()) + perTarget * affectedCount, maxDuration);

        GetAura()->SetMaxDuration(newDuration.count());
        GetAura()->SetDuration(newDuration.count());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warl_soul_harvest::HandleApply, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 86121 - Soul Swap (Honor Talent)
// "Inhales your damage over time effects from the target, preserving their duration. Your next use
// of Soul Swap within $86211d will exhale those damage over time effects onto the new target".
class spell_warl_soul_swap : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARLOCK_SOUL_SWAP_DOT_MARKER,
            SPELL_WARLOCK_SOUL_SWAP_OVERRIDE
        });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_WARLOCK_SOUL_SWAP_OVERRIDE, true);
        GetHitUnit()->CastSpell(GetCaster(), SPELL_WARLOCK_SOUL_SWAP_DOT_MARKER, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_soul_swap::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 86211 - Soul Swap Override - Also acts as a dot container
class spell_warl_soul_swap_override : public AuraScript
{
    //! Forced to, pure virtual functions must have a body when linking
    void Register() override { }

public:
    struct InhaledDot
    {
        uint32 SpellId = 0;
        int32 Duration = 0;
        uint8 StackAmount = 1;
    };

    void AddDot(Aura const* aura)                           { _dots.push_back({ aura->GetId(), aura->GetDuration(), aura->GetStackAmount() }); }
    std::vector<InhaledDot> const& GetDots() const          { return _dots; }
    ObjectGuid GetOriginalSwapSource() const                { return _swapSource; }
    void SetOriginalSwapSource(ObjectGuid swapSource)       { _swapSource = swapSource; }

private:
    std::vector<InhaledDot> _dots;
    ObjectGuid _swapSource;
};

//! Soul Swap Copy Spells - 92795 - Simply copies spell IDs.
// The marker's EffectSpellClassMask is empty in this build, so the damage over time effects are
// recognised by what they are: the warlock's own non-channeled Warlock-family auras that deal
// periodic damage.
class spell_warl_soul_swap_dot_marker : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* swapVictim = GetCaster();
        Unit* warlock    = GetHitUnit();
        if (!warlock || !swapVictim)
            return;

        spell_warl_soul_swap_override* swapSpellScript = nullptr;
        if (Aura* swapOverrideAura = warlock->GetAura(SPELL_WARLOCK_SOUL_SWAP_OVERRIDE))
            swapSpellScript = swapOverrideAura->GetScript<spell_warl_soul_swap_override>();

        if (!swapSpellScript)
            return;

        for (auto const& [spellId, aurApp] : swapVictim->GetAppliedAuras())
        {
            Aura const* aura = aurApp->GetBase();
            SpellInfo const* spellProto = aura->GetSpellInfo();
            if (aura->GetCasterGUID() != warlock->GetGUID() || spellProto->SpellFamilyName != SPELLFAMILY_WARLOCK || spellProto->IsChanneled())
                continue;

            if (!aura->HasEffectType(SPELL_AURA_PERIODIC_DAMAGE) && !aura->HasEffectType(SPELL_AURA_PERIODIC_LEECH))
                continue;

            swapSpellScript->AddDot(aura);
        }

        swapSpellScript->SetOriginalSwapSource(swapVictim->GetGUID());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_soul_swap_dot_marker::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 86213 - Soul Swap Exhale
class spell_warl_soul_swap_exhale : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SOUL_SWAP_OVERRIDE });
    }

    SpellCastResult CheckCast()
    {
        Unit* currentTarget = GetExplTargetUnit();
        ObjectGuid swapSource;
        if (Aura const* swapOverride = GetCaster()->GetAura(SPELL_WARLOCK_SOUL_SWAP_OVERRIDE))
            if (spell_warl_soul_swap_override* swapScript = swapOverride->GetScript<spell_warl_soul_swap_override>())
                swapSource = swapScript->GetOriginalSwapSource();

        // Soul Swap Exhale can't be cast on the same target than Soul Swap
        if (currentTarget && !swapSource.IsEmpty() && swapSource == currentTarget->GetGUID())
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void OnEffectHit(SpellEffIndex /*effIndex*/)
    {
        // "deal $m1% of the target's total health in Shadow damage"
        SetHitDamage(int32(GetHitUnit()->CountPctFromMaxHealth(GetEffectValue())));

        Unit* caster = GetCaster();
        Aura const* swapOverride = caster->GetAura(SPELL_WARLOCK_SOUL_SWAP_OVERRIDE);
        if (!swapOverride)
            return;

        spell_warl_soul_swap_override* swapScript = swapOverride->GetScript<spell_warl_soul_swap_override>();
        if (!swapScript)
            return;

        // copies: the override aura (and its script) is removed below
        std::vector<spell_warl_soul_swap_override::InhaledDot> dots = swapScript->GetDots();
        Unit* swapSource = ObjectAccessor::GetUnit(*caster, swapScript->GetOriginalSwapSource());

        for (spell_warl_soul_swap_override::InhaledDot const& dot : dots)
        {
            if (Aura* exhaled = caster->AddAura(dot.SpellId, GetHitUnit()))
            {
                // "preserving their duration"
                if (dot.StackAmount > 1)
                    exhaled->SetStackAmount(dot.StackAmount);
                if (dot.Duration > 0 && dot.Duration < exhaled->GetDuration())
                    exhaled->SetDuration(dot.Duration);
            }

            if (swapSource)
                swapSource->RemoveAurasDueToSpell(dot.SpellId, caster->GetGUID());
        }

        // Remove Soul Swap Exhale buff
        caster->RemoveAurasDueToSpell(SPELL_WARLOCK_SOUL_SWAP_OVERRIDE);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_soul_swap_exhale::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_warl_soul_swap_exhale::OnEffectHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 108370 - Soul Leech (class passive)
// 228974 - Soul Leech (the same two dummies as a plain aura)
// "All single-target damage done by you and your minions grants you and your pet shadowy shields that absorb $s1% of the
// damage dealt, up to $?s219272[$219272s2][$s2]% of maximum health": 15%, or Demon Skin's own 20% when that talent is
// known. 108370 is what a warlock learns: its effects are SPELL_EFFECT_APPLY_AREA_AURA_SUMMONS, so the aura also sits on
// every one of his summons and procs from their damage, with the warlock as its caster.
// Soul Link (Demonology): the same area aura is what tells this script that a demon pet is out, so it also keeps the
// pet's Soul Link aura (108446) in step with the warlock knowing Soul Link, and pays out its heal ("Soul Leech also heals
// you for $108446s2% and your pet for $108446s3% of the absorption it grants").
// The reference's separate "Soul Leach appliers" system (137046/137044/137043, cast on pet summon) is unrelated
// pre-Legion drift under a similar name and was not ported.
class spell_warl_soul_leech : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SOUL_LEECH_ABSORB, SPELL_WARLOCK_SOUL_LINK_AURA })
            && ValidateSpellEffect({ { SPELL_WARLOCK_DEMONSKIN, EFFECT_1 }, { SPELL_WARLOCK_SOUL_LINK_HEAL, EFFECT_1 } });
    }

    // Raises the shield on target by amount, up to capPct% of its maximum health. Returns the absorption actually granted.
    static int32 GrantShield(Unit* caster, Unit* target, int32 amount, int32 capPct)
    {
        int32 current = 0;
        if (AuraEffect const* existing = target->GetAuraEffect(SPELL_WARLOCK_SOUL_LEECH_ABSORB, EFFECT_0))
            current = existing->GetAmount();

        int32 total = std::min(current + amount, int32(target->CountPctFromMaxHealth(capPct)));
        caster->CastSpell(target, SPELL_WARLOCK_SOUL_LEECH_ABSORB, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, total));
        return std::max(total - current, 0);
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return GetCaster() && damageInfo && damageInfo->GetDamage();
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 absorb = CalculatePct(int32(eventInfo.GetDamageInfo()->GetDamage()), GetEffectInfo(EFFECT_0).CalcValue(caster));

        int32 capPct = GetEffectInfo(EFFECT_1).CalcValue(caster);
        if (AuraEffect const* demonSkin = caster->GetAuraEffect(SPELL_WARLOCK_DEMONSKIN, EFFECT_1))
            capPct = demonSkin->GetAmount();

        int32 granted = GrantShield(caster, caster, absorb, capPct);

        Guardian* pet = caster->GetGuardianPet();
        if (pet && pet->IsAlive())
            GrantShield(caster, pet, absorb, capPct);

        if (granted <= 0)
            return;

        // the Soul Link aura reaches the warlock from his pet; its two dummies hold the heal percentages
        AuraEffect const* selfHeal = caster->GetAuraEffect(SPELL_WARLOCK_SOUL_LINK_AURA, EFFECT_1);
        AuraEffect const* petHeal = caster->GetAuraEffect(SPELL_WARLOCK_SOUL_LINK_AURA, EFFECT_2);
        if (!selfHeal || !petHeal)
            return;

        caster->CastSpell(caster, SPELL_WARLOCK_SOUL_LINK_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, CalculatePct(granted, selfHeal->GetAmount()))
            .AddSpellMod(SPELLVALUE_BASE_POINT1, CalculatePct(granted, petHeal->GetAmount())));
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        Player* warlock = Object::ToPlayer(GetCaster());
        if (!warlock || target == warlock || !target->IsPet())
            return;

        if (!warlock->HasSpell(SPELL_WARLOCK_SOUL_LINK))
            target->RemoveAurasDueToSpell(SPELL_WARLOCK_SOUL_LINK_AURA);
        else if (!target->HasAura(SPELL_WARLOCK_SOUL_LINK_AURA))
            target->CastSpell(target, SPELL_WARLOCK_SOUL_LINK_AURA, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTarget()->GetGUID() != GetCasterGUID())
            GetTarget()->RemoveAurasDueToSpell(SPELL_WARLOCK_SOUL_LINK_AURA);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warl_soul_leech::CheckProc);
        OnProc += AuraProcFn(spell_warl_soul_leech::HandleProc);
        AfterEffectApply += AuraEffectApplyFn(spell_warl_soul_leech::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_warl_soul_leech::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 219272 - Demonskin (PvP Honor Talent, lower priority): periodically tops up the Soul Leech
// absorb shield by 1% max health per tick, capped at this talent's own (higher) threshold.
// Confirmed via two independent reference sources (identical implementations). Translated
// `CastCustomSpell` (doesn't exist in ArgusCore) to `CastSpellExtraArgs`/`AddSpellMod`, and the
// raw `GetSpellInfo()->GetEffect(EFFECT_1)->BasePoints` pointer access (`SpellEffectInfo` has
// no `operator->`) to `GetEffectInfo(EFFECT_1).CalcValue()`.
class spell_warl_demonskin : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SOUL_LEECH_ABSORB });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 absorb = int32(caster->CountPctFromMaxHealth(1));

        if (Aura const* existing = caster->GetAura(SPELL_WARLOCK_SOUL_LEECH_ABSORB))
            if (AuraEffect const* existingEffect = existing->GetEffect(EFFECT_0))
                absorb += existingEffect->GetAmount();

        int32 threshold = int32(caster->CountPctFromMaxHealth(GetEffectInfo(EFFECT_1).CalcValue(caster)));
        absorb = std::min(absorb, threshold);

        caster->CastSpell(caster, SPELL_WARLOCK_SOUL_LEECH_ABSORB, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, absorb));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_demonskin::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 205231 - Eye Laser (Darkglare pet ability, Affliction cooldown): overrides its own default
// target selection to hit every enemy within 100 yards currently afflicted by Doom, refreshing
// it on each. The Darkglare pet AI (npc_pet_warlock_darkglare in pet_warlock.cpp) only needs
// to find one valid Doom target to trigger this cast - this override does the real work of
// finding and hitting all of them. Confirmed via two independent reference sources (identical
// implementations). Translated Trinity::AllWorldObjectsInRange/WorldObjectListSearcher (the
// latter doesn't exist in ArgusCore) to the established
// Trinity::AnyUnfriendlyUnitInObjectRangeCheck/UnitListSearcher idiom used elsewhere this
// session, filtering to Unit* results and re-checking the Doom aura directly rather than
// relying on a separate WorldObject-flavored searcher.
class spell_warl_eye_laser : public SpellScript
{
    void HandleTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetOriginalCaster();
        if (!caster)
            return;

        targets.clear();

        std::list<Unit*> nearby;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck checker(caster, caster, 100.0f);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(caster, nearby, checker);
        Cell::VisitAllObjects(caster, searcher, 100.0f);

        for (Unit* unit : nearby)
            if (unit->HasAura(SPELL_WARLOCK_DOOM, caster->GetGUID()))
                targets.push_back(unit);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_eye_laser::HandleTargets, EFFECT_0, TARGET_UNIT_TARGET_ENEMY);
    }
};

// 215941 - Soul Conduit (talent, all specs): "Every Soul Shard you spend has a $s1% chance to be
// refunded" - one roll per shard spent (a shard is 10 power). Both references look up POWER_MANA
// here, a mana-refund formula never adapted to Soul Shards.
class spell_warl_soul_conduit : public AuraScript
{
    int32 _shardsSpent = 0;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_SOUL_CONDUIT_REFUND, EFFECT_0 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Unit* caster = GetCaster();
        if (!caster || (eventInfo.GetActor() && eventInfo.GetActor() != caster))
            return false;

        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell)
            return false;

        Optional<int32> cost = spell->GetPowerTypeCostAmount(POWER_SOUL_SHARDS);
        if (!cost || *cost < 10)
            return false;

        _shardsSpent = *cost / 10;
        return true;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 refundedShards = 0;
        for (int32 i = 0; i < _shardsSpent; ++i)
            if (roll_chance_i(aurEff->GetAmount()))
                ++refundedShards;

        if (!refundedShards)
            return;

        // the refund spell's own value is one shard
        int32 shardPower = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_SOUL_CONDUIT_REFUND, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(caster);
        caster->CastSpell(caster, SPELL_WARLOCK_SOUL_CONDUIT_REFUND, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, shardPower * refundedShards));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warl_soul_conduit::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warl_soul_conduit::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 29858 - Soulshatter
class spell_warl_soulshatter : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SOULSHATTER_EFFECT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (Unit* target = GetHitUnit())
            if (target->GetThreatManager().IsThreatenedBy(caster, true))
                caster->CastSpell(target, SPELL_WARLOCK_SOULSHATTER_EFFECT, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_soulshatter::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 119910 - Spell Lock
// Commands a Felhunter guardian pet to interrupt/silence the target.
class spell_warl_spell_lock : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FELHUNTER_SPELL_LOCK });
    }

    SpellCastResult CheckCast() const
    {
        Guardian* pet = GetCaster()->GetGuardianPet();
        if (!pet)
            return SPELL_FAILED_DONT_REPORT;

        if (pet->GetSpellHistory()->HasCooldown(SPELL_FELHUNTER_SPELL_LOCK))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        Guardian* pet = caster->GetGuardianPet();
        if (!pet || !target)
            return;

        pet->CastSpell(target, SPELL_FELHUNTER_SPELL_LOCK, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_spell_lock::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_warl_spell_lock::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 119907 - Suffering
// Commands a Voidwalker guardian pet to taunt the target.
class spell_warl_suffering : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VOIDWALKER_SUFFERING });
    }

    SpellCastResult CheckCast() const
    {
        Guardian* pet = GetCaster()->GetGuardianPet();
        if (!pet)
            return SPELL_FAILED_DONT_REPORT;

        if (pet->GetSpellHistory()->HasCooldown(SPELL_VOIDWALKER_SUFFERING))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        Guardian* pet = caster->GetGuardianPet();
        if (!pet || !target)
            return;

        pet->CastSpell(target, SPELL_VOIDWALKER_SUFFERING, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_suffering::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_warl_suffering::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 119914 - Felstorm
// Commands a Felguard guardian pet to attack; the spell's own SPELL_EFFECT_FORCE_CAST makes the pet
// cast 89751, this script only refuses the command while the pet's ability is on cooldown.
class spell_warl_felstorm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FELGUARD_FELSTORM });
    }

    SpellCastResult CheckCast() const
    {
        Guardian* pet = GetCaster()->GetGuardianPet();
        if (!pet)
            return SPELL_FAILED_DONT_REPORT;

        if (pet->GetSpellHistory()->HasCooldown(SPELL_FELGUARD_FELSTORM))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_felstorm::CheckCast);
    }
};

// 171152 - Meteor Strike
// Commands an Infernal guardian pet to slam the ground beneath itself.
class spell_warl_meteor_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_INFERNAL_METEOR_STRIKE });
    }

    SpellCastResult CheckCast() const
    {
        Guardian* pet = GetCaster()->GetGuardianPet();
        if (!pet)
            return SPELL_FAILED_DONT_REPORT;

        if (pet->GetSpellHistory()->HasCooldown(SPELL_INFERNAL_METEOR_STRIKE))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void HandleCast() const
    {
        Unit* caster = GetCaster();
        Guardian* pet = caster->GetGuardianPet();
        if (!pet)
            return;

        pet->CastSpell(pet, SPELL_INFERNAL_METEOR_STRIKE, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_meteor_strike::CheckCast);
        AfterCast += SpellCastFn(spell_warl_meteor_strike::HandleCast);
    }
};

// 119905 - Cauterize Master
// Commands an Imp guardian pet to heal the caster.
class spell_warl_cauterize_master : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_IMP_CAUTERIZE_MASTER });
    }

    SpellCastResult CheckCast() const
    {
        Guardian* pet = GetCaster()->GetGuardianPet();
        if (!pet)
            return SPELL_FAILED_DONT_REPORT;

        if (pet->GetSpellHistory()->HasCooldown(SPELL_IMP_CAUTERIZE_MASTER))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void HandleCast() const
    {
        Unit* caster = GetCaster();
        Guardian* pet = caster->GetGuardianPet();
        if (!pet)
            return;

        pet->CastSpell(caster, SPELL_IMP_CAUTERIZE_MASTER, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_cauterize_master::CheckCast);
        AfterCast += SpellCastFn(spell_warl_cauterize_master::HandleCast);
    }
};

// 119909 - Whiplash
// Commands a Succubus guardian pet to fear enemies at the target destination.
class spell_warl_whiplash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUCCUBUS_WHIPLASH });
    }

    SpellCastResult CheckCast() const
    {
        Guardian* pet = GetCaster()->GetGuardianPet();
        if (!pet)
            return SPELL_FAILED_DONT_REPORT;

        if (pet->GetSpellHistory()->HasCooldown(SPELL_SUCCUBUS_WHIPLASH))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void HandleCast() const
    {
        Unit* caster = GetCaster();
        Guardian* pet = caster->GetGuardianPet();
        WorldLocation const* dest = GetExplTargetDest();
        if (!pet || !dest)
            return;

        pet->CastSpell(*dest, SPELL_SUCCUBUS_WHIPLASH, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_whiplash::CheckCast);
        AfterCast += SpellCastFn(spell_warl_whiplash::HandleCast);
    }
};

// 37377 - Shadowflame
// 39437 - Shadowflame Hellfire and RoF
template <uint32 Trigger>
class spell_warl_t4_2p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Trigger });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = eventInfo.GetActor();
        caster->CastSpell(caster, Trigger, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_warl_t4_2p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 30108 - Unstable Affliction
// The cast spell only carries two dummies: "Afflicts the target with $233490o1 Shadow damage over
// $233490d. You may afflict a target with up to $s2 Unstable Afflictions at once." Each cast applies
// the first of the five damage auras the target does not have yet from this caster; with all of them
// up, the one closest to expiring is replaced.
class spell_warl_unstable_affliction : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(UnstableAfflictionDots)
            && ValidateSpellInfo({ SPELL_WARLOCK_COMPOUNDING_HORROR_DAMAGE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        std::size_t maxCount = std::min<std::size_t>(std::max(GetEffectInfo(EFFECT_1).CalcValue(caster), 0), UnstableAfflictionDots.size());
        uint32 spellId = 0;
        int32 shortestDuration = 0;
        for (std::size_t i = 0; i < maxCount; ++i)
        {
            Aura const* dot = target->GetAura(UnstableAfflictionDots[i], caster->GetGUID());
            if (!dot)
            {
                spellId = UnstableAfflictionDots[i];
                break;
            }

            if (!spellId || dot->GetDuration() < shortestDuration)
            {
                spellId = UnstableAfflictionDots[i];
                shortestDuration = dot->GetDuration();
            }
        }

        if (spellId)
            caster->CastSpell(target, spellId, GetSpell());

        // Compounding Horror (artifact trait): "your next Unstable Affliction [will] instantly deal $231489s1 Shadow
        // damage, stacking up to $199281u times" - the stack count is handed to spell_warl_compounding_horror_damage
        if (Aura* compoundingHorror = caster->GetAura(SPELL_WARLOCK_COMPOUNDING_HORROR))
        {
            int32 stacks = compoundingHorror->GetStackAmount();
            compoundingHorror->Remove();
            caster->CastSpell(target, SPELL_WARLOCK_COMPOUNDING_HORROR_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(stacks));
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_unstable_affliction::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 233490, 233496, 233497, 233498, 233499 - Unstable Affliction (damage auras)
// "If dispelled, deals ${$233490s1*$s1/100} damage to the dispeller and silences them for $196364d.
// Refunds $231791m1 Soul Shard if the target dies while afflicted [Rank 2]."
class spell_warl_unstable_affliction_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARLOCK_UNSTABLE_AFFLICTION_DAMAGE,
            SPELL_WARLOCK_UNSTABLE_AFFLICTION_ENERGIZE,
            SPELL_WARLOCK_UNSTABLE_AFFLICTION_RANK_2
        }) && ValidateSpellEffect({ { SPELL_WARLOCK_UNSTABLE_AFFLICTION, EFFECT_0 } });
    }

    void HandleDispel(DispelInfo const* dispelInfo) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        AuraEffect const* removedEffect = GetEffect(EFFECT_0);
        if (!removedEffect)
            return;

        // $s1 of the cast spell is the backlash, in percent of one tick of the dispelled aura
        SpellInfo const* unstableAffliction = sSpellMgr->AssertSpellInfo(SPELL_WARLOCK_UNSTABLE_AFFLICTION, GetCastDifficulty());
        float tickDamage = removedEffect->CalculateEstimatedAmount(caster, removedEffect->GetAmount()).value_or(float(removedEffect->GetAmount()));
        int32 damage = int32(float(unstableAffliction->GetEffect(EFFECT_0).CalcValue(caster)) / 100.0f * tickDamage);
        caster->CastSpell(dispelInfo->GetDispeller(), SPELL_WARLOCK_UNSTABLE_AFFLICTION_DAMAGE, CastSpellExtraArgs()
            .AddSpellMod(SPELLVALUE_BASE_POINT0, damage)
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR));
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        // Fatal Echoes (artifact trait): "When Unstable Affliction expires, it has a $s1% chance to reapply itself."
        // Recast once this aura is gone for good, not from inside its own removal.
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
        {
            Unit* warlock = GetCaster();
            AuraEffect const* fatalEchoes = warlock ? warlock->GetAuraEffect(SPELL_WARLOCK_FATAL_ECHOES, EFFECT_0) : nullptr;
            if (fatalEchoes && roll_chance_i(fatalEchoes->GetAmount()))
            {
                RunOnUnitWhenSafe(warlock, [targetGuid = GetTarget()->GetGUID(), spellId = GetId()](Unit* owner)
                {
                    owner->m_Events.AddEventAtOffset([owner, targetGuid, spellId]()
                    {
                        if (Unit* target = ObjectAccessor::GetUnit(*owner, targetGuid))
                            if (target->IsAlive())
                                owner->CastSpell(target, spellId, true);
                    }, 0ms);
                });
            }
            return;
        }

        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_WARLOCK_UNSTABLE_AFFLICTION_RANK_2))
            return;

        // one refund per dying target, however many Unstable Afflictions it carried: only the last one removed pays
        for (uint32 spellId : UnstableAfflictionDots)
            if (spellId != GetId() && GetTarget()->HasAura(spellId, caster->GetGUID()))
                return;

        caster->CastSpell(caster, SPELL_WARLOCK_UNSTABLE_AFFLICTION_ENERGIZE, aurEff);
    }

    void Register() override
    {
        AfterDispel += AuraDispelFn(spell_warl_unstable_affliction_aura::HandleDispel);
        OnEffectRemove += AuraEffectRemoveFn(spell_warl_unstable_affliction_aura::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 196105 - Contagion
// "You deal $s1% increased damage to targets affected by your Unstable Affliction."
// Called by the Affliction warlock's direct damage spells: 232670 - Shadow Bolt, 27285 - Seed of Corruption,
// 48181 - Haunt, 205246 - Phantom Singularity
class spell_warl_contagion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_CONTAGION, EFFECT_0 } });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* contagion = caster->GetAuraEffect(SPELL_WARLOCK_CONTAGION, EFFECT_0))
            if (HasUnstableAfflictionOf(victim, caster->GetGUID()))
                AddPct(pctMod, contagion->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warl_contagion::CalculateDamage);
    }
};

// 196105 - Contagion, the periodic half
// spell_warl_contagion_dots: 980 - Agony, 146739 - Corruption, 233490, 233496, 233497, 233498, 233499 - Unstable Affliction
// spell_warl_contagion_leech: 63106 - Siphon Life, 198590 - Drain Soul, 234153 - Drain Life
template <AuraType PeriodicAuraType>
class spell_warl_contagion_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_CONTAGION, EFFECT_0 } });
    }

    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit const* caster = GetCaster();
        if (!caster)
            return;

        if (AuraEffect const* contagion = caster->GetAuraEffect(SPELL_WARLOCK_CONTAGION, EFFECT_0))
            if (HasUnstableAfflictionOf(victim, caster->GetGUID()))
                AddPct(pctMod, contagion->GetAmount());
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_warl_contagion_periodic::CalculateDamage, EFFECT_ALL, PeriodicAuraType);
    }
};

// 212327 - Cremation (honor talent): "an additional $m1% of the target's maximum health in Fire damage"
// 212620 - Singe Magic (honor talent, cast by the Imp): "deals $m2% of the target's health in Fire damage"
// 212356 - Soulshatter (honor talent): "dealing $s2% of their total health in Shadow damage"
// The damage effect's value is a percentage of the victim's maximum health.
class spell_warl_max_health_damage : public SpellScript
{
public:
    explicit spell_warl_max_health_damage(SpellEffIndex effIndex) : _effIndex(effIndex) { }

private:
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, _effIndex } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        SetHitDamage(int32(GetHitUnit()->CountPctFromMaxHealth(GetEffectValue())));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_max_health_damage::HandleDamage, _effIndex, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    SpellEffIndex _effIndex;
};

// 212282 - Cremation (honor talent)
// "$?s17877[Shadowburn][Conflagrate] deals an additional $m1% of the target's maximum health in Fire damage if the target
// is affected by your Immolate": the aura's own proc (trigger spell 212327, which requires Immolate on its target) carries
// no spell class mask, so it is narrowed down here. The Incinerate half is in spell_warl_incinerate.
class spell_warl_cremation : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_WARLOCK_CONFLAGRATE || spellInfo->Id == SPELL_WARLOCK_SHADOWBURN);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warl_cremation::CheckProc);
    }
};

// 231489 - Compounding Horror (artifact trait, damage)
// One application's worth of damage per stack the buff (199281) had; the count comes from spell_warl_unstable_affliction.
class spell_warl_compounding_horror_damage : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (int32 const* stacks = std::any_cast<int32>(&GetSpell()->m_customArg))
            SetHitDamage(GetHitDamage() * *stacks);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_compounding_horror_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 234877 - Curse of Shadows (honor talent)
// "Magical damage over time effects will strike the target an additional time for $s1% of their damage as Shadow."
// The extra strike (236615) is dealt by whoever owns the damage over time effect.
class spell_warl_curse_of_shadows : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_CURSE_OF_SHADOWS_DAMAGE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage() || !damageInfo->GetAttacker() || !damageInfo->GetSpellInfo())
            return false;

        return damageInfo->GetSpellInfo()->Id != SPELL_WARLOCK_CURSE_OF_SHADOWS_DAMAGE && !(damageInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        int32 damage = CalculatePct(int32(damageInfo->GetDamage()), aurEff->GetAmount());
        if (damage <= 0)
            return;

        damageInfo->GetAttacker()->CastSpell(GetTarget(), SPELL_WARLOCK_CURSE_OF_SHADOWS_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, damage));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_warl_curse_of_shadows::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_warl_curse_of_shadows::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 196586 - Dimensional Rift (artifact ability)
// "Rips a hole in time and space, opening a portal that damages your target": one of three tears, each summoned by its
// own spell. What the tear does is npc_warl_dimensional_rift. The fourth one, Flame Rift (trait 238146, summon 242983), is
// not opened: its Searing Bolts channel (243046) has no period in the client data.
class spell_warl_dimensional_rift : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SHADOWY_TEAR_SUMMON, SPELL_WARLOCK_CHAOS_TEAR_SUMMON, SPELL_WARLOCK_UNSTABLE_TEAR_SUMMON });
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        constexpr std::array<uint32, 3> tears =
        {
            uint32(SPELL_WARLOCK_SHADOWY_TEAR_SUMMON),
            uint32(SPELL_WARLOCK_CHAOS_TEAR_SUMMON),
            uint32(SPELL_WARLOCK_UNSTABLE_TEAR_SUMMON)
        };

        Unit* caster = GetCaster();
        caster->CastSpell(caster, Trinity::Containers::SelectRandomContainerElement(tears), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warl_dimensional_rift::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 99887 - Shadowy Tear, 108493 - Chaos Tear, 94584 - Unstable Tear (Dimensional Rift)
// A tear attacks what its warlock was targeting when he opened it:
//   Shadowy Tear:  channels Shadow Barrage (196659, 14 sec, a Shadow Bolt 196657 every 2 sec)
//   Unstable Tear: channels Chaos Barrage (187385, 5.5 sec, a Chaos Barrage 187394 every 0.25 sec)
//   Chaos Tear:    casts one Chaos Bolt (215279)
// The damage spells are cast with the warlock as original caster, so they use his spell power and credit him.
struct npc_warl_dimensional_rift : public ScriptedAI
{
    npc_warl_dimensional_rift(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summonerObject) override
    {
        me->SetReactState(REACT_PASSIVE);

        Unit* summoner = summonerObject->ToUnit();
        if (!summoner)
            return;

        Unit* target = ObjectAccessor::GetUnit(*me, summoner->GetTarget());
        if (!target || !summoner->IsValidAttackTarget(target))
            target = summoner->GetVictim();
        if (!target)
            return;

        _targetGuid = target->GetGUID();

        switch (me->GetEntry())
        {
            case NPC_WARLOCK_SHADOWY_TEAR:
                me->CastSpell(me, SPELL_WARLOCK_SHADOWY_TEAR_VISUAL, true);
                me->CastSpell(me, SPELL_WARLOCK_SHADOW_BARRAGE_PERIODIC, true);
                break;
            case NPC_WARLOCK_UNSTABLE_TEAR:
                me->CastSpell(me, SPELL_WARLOCK_UNSTABLE_TEAR_VISUAL, true);
                me->CastSpell(me, SPELL_WARLOCK_CHAOS_BARRAGE_PERIODIC, true);
                break;
            case NPC_WARLOCK_CHAOS_TEAR:
                me->CastSpell(me, SPELL_WARLOCK_CHAOS_TEAR_VISUAL, true);
                me->CastSpell(target, SPELL_WARLOCK_CHAOS_TEAR_CHAOS_BOLT, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(summoner->GetGUID()));
                break;
            default:
                break;
        }
    }

    ObjectGuid GetGUID(int32 /*id*/) const override
    {
        return _targetGuid;
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    ObjectGuid _targetGuid;
};

// 196659 - Shadow Barrage (Shadowy Tear)
// 187385 - Chaos Barrage (Unstable Tear)
// The periodic dummy of the tear's channel fires one bolt at the tear's target per tick.
template <uint32 BoltSpellId>
class spell_warl_dimensional_rift_barrage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ BoltSpellId });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/) const
    {
        Creature* tear = GetTarget()->ToCreature();
        if (!tear || !tear->IsAIEnabled())
            return;

        Unit* target = ObjectAccessor::GetUnit(*tear, tear->AI()->GetGUID(0));
        if (!target || !target->IsAlive())
            return;

        tear->CastSpell(target, BoltSpellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(tear->GetOwnerGUID()));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_dimensional_rift_barrage::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 234153 - Drain Life
// Devourer of Life (artifact trait): "Drain Life has a $s1% chance to increase its damage and healing by $215165s1%".
class spell_warl_drain_life : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_DEVOURER_OF_LIFE_BUFF });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* devourerOfLife = caster->GetAuraEffect(SPELL_WARLOCK_DEVOURER_OF_LIFE, EFFECT_0))
            if (roll_chance_i(devourerOfLife->GetAmount()))
                caster->CastSpell(caster, SPELL_WARLOCK_DEVOURER_OF_LIFE_BUFF, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_drain_life::HandleAfterCast);
    }
};

// 221711 - Essence Drain (honor talent)
// Called by 198590 - Drain Soul and 234153 - Drain Life
// "Whenever you heal yourself with Drain Soul / Drain Life, the enemy target deals $221715m1% reduced damage to you for
// $221715d. Stacks up to $221715u times": one application per tick of the drain.
class spell_warl_essence_drain : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_ESSENCE_DRAIN, SPELL_WARLOCK_ESSENCE_DRAIN_DEBUFF });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (caster && caster->HasAura(SPELL_WARLOCK_ESSENCE_DRAIN))
            caster->CastSpell(GetTarget(), SPELL_WARLOCK_ESSENCE_DRAIN_DEBUFF, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_warl_essence_drain::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_LEECH);
    }
};

// 3110 - Firebolt (Imp)
// Firebolt Rank 2 (231795): "Your Imp's Firebolt deals $s1% increased damage to targets affected by your Immolate."
class spell_warl_firebolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_IMMOLATE_PERIODIC }) && ValidateSpellEffect({ { SPELL_WARLOCK_FIREBOLT_RANK_2, EFFECT_0 } });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* owner = GetCaster()->GetOwner();
        if (!owner)
            return;

        if (AuraEffect const* rank2 = owner->GetAuraEffect(SPELL_WARLOCK_FIREBOLT_RANK_2, EFFECT_0))
            if (victim->HasAura(SPELL_WARLOCK_IMMOLATE_PERIODIC, owner->GetGUID()))
                AddPct(pctMod, rank2->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warl_firebolt::CalculateDamage);
    }
};

// 111859 - Grimoire: Imp, 111895 - Grimoire: Voidwalker, 111896 - Grimoire: Succubus, 111897 - Grimoire: Felhunter,
// 111898 - Grimoire: Felguard (Grimoire of Service)
// "Summons a second demon which fights for you for $s1 sec and deals $216187s1% increased damage. The demon will
// immediately use one of its special abilities when summoned: Imp: Cleanses 1 harmful Magic effect from you. Voidwalker:
// Taunts its target. Succubus: Seduces its target. Felhunter: Interrupts its target. Felguard: Stuns its target."
// The summon effect creates a guardian of the ordinary demon entry; this finds it once the cast is done.
class spell_warl_grimoire_of_service : public SpellScript
{
    enum ServiceAbilities
    {
        SPELL_IMP_SINGE_MAGIC           = 89808,
        SPELL_SUCCUBUS_SEDUCTION        = 6358,
        SPELL_FELGUARD_AXE_TOSS         = 89766
    };

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(
        {
            SPELL_WARLOCK_GRIMOIRE_OF_SERVICE_BUFF,
            SPELL_IMP_SINGE_MAGIC,
            SPELL_VOIDWALKER_SUFFERING,
            SPELL_SUCCUBUS_SEDUCTION,
            SPELL_FELHUNTER_SPELL_LOCK,
            SPELL_FELGUARD_AXE_TOSS
        }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        uint32 entry = uint32(GetEffectInfo(EFFECT_1).MiscValue);

        for (Unit* controlled : caster->m_Controlled)
        {
            Creature* demon = controlled->ToCreature();
            if (!demon || demon->IsPet() || demon->GetEntry() != entry || demon->GetUInt32Value(UNIT_CREATED_BY_SPELL) != GetSpellInfo()->Id)
                continue;

            // an earlier summon of the same Grimoire that is still around
            if (demon->HasAura(SPELL_WARLOCK_GRIMOIRE_OF_SERVICE_BUFF))
                continue;

            demon->CastSpell(demon, SPELL_WARLOCK_GRIMOIRE_OF_SERVICE_BUFF, true);

            if (GetSpellInfo()->Id == SPELL_WARLOCK_GRIMOIRE_IMP)
                demon->CastSpell(caster, SPELL_IMP_SINGE_MAGIC, true);

            if (!target)
                continue;

            switch (GetSpellInfo()->Id)
            {
                case SPELL_WARLOCK_GRIMOIRE_VOIDWALKER:
                    demon->CastSpell(target, SPELL_VOIDWALKER_SUFFERING, true);
                    break;
                case SPELL_WARLOCK_GRIMOIRE_SUCCUBUS:
                    demon->CastSpell(target, SPELL_SUCCUBUS_SEDUCTION, true);
                    break;
                case SPELL_WARLOCK_GRIMOIRE_FELHUNTER:
                    demon->CastSpell(target, SPELL_FELHUNTER_SPELL_LOCK, true);
                    break;
                case SPELL_WARLOCK_GRIMOIRE_FELGUARD:
                    demon->CastSpell(target, SPELL_FELGUARD_AXE_TOSS, true);
                    break;
                default:
                    break;
            }

            // "who attacks the target"
            RunOnUnitWhenSafe(demon, [targetGuid = target->GetGUID()](Unit* summoned)
            {
                Creature* creature = summoned->ToCreature();
                Unit* victim = ObjectAccessor::GetUnit(*summoned, targetGuid);
                if (creature && victim && creature->IsAIEnabled() && creature->IsValidAttackTarget(victim))
                    creature->AI()->AttackStart(victim);
            });
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_grimoire_of_service::HandleAfterCast);
    }
};

// 216698 - Reap Souls (artifact ability)
// "Consume all Tormented Souls collected by Ulthalesh, increasing your damage by $216708s1% and doubling the effect of
// all of Ulthalesh's other traits for $216708d per soul consumed."
class spell_warl_reap_souls : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_TORMENTED_SOULS, SPELL_WARLOCK_DEADWIND_HARVESTER });
    }

    SpellCastResult CheckCast() const
    {
        return GetCaster()->HasAura(SPELL_WARLOCK_TORMENTED_SOULS) ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Aura const* souls = caster->GetAura(SPELL_WARLOCK_TORMENTED_SOULS);
        if (!souls)
            return;

        int32 soulCount = souls->GetStackAmount();
        caster->RemoveAurasDueToSpell(SPELL_WARLOCK_TORMENTED_SOULS);

        caster->CastSpell(caster, SPELL_WARLOCK_DEADWIND_HARVESTER, true);
        if (Aura* harvester = caster->GetAura(SPELL_WARLOCK_DEADWIND_HARVESTER))
        {
            int32 duration = harvester->GetSpellInfo()->GetDuration() * soulCount;
            harvester->SetMaxDuration(duration);
            harvester->SetDuration(duration);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_reap_souls::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_warl_reap_souls::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 54049 - Shadow Bite (Felhunter)
// Shadow Bite Rank 2 (231799): "Your Felhunter's Shadow Bite deals $s1% increased damage for each of your Affliction damage
// over time effects on the target."
class spell_warl_shadow_bite : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_WARLOCK_SHADOW_BITE_RANK_2, EFFECT_0 } });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* owner = GetCaster()->GetOwner();
        if (!owner)
            return;

        AuraEffect const* rank2 = owner->GetAuraEffect(SPELL_WARLOCK_SHADOW_BITE_RANK_2, EFFECT_0);
        if (!rank2)
            return;

        int32 dots = 0;
        for (auto const& [spellId, aurApp] : victim->GetAppliedAuras())
            if (IsDamageOverTimeEffectOf(aurApp->GetBase(), owner->GetGUID()))
                ++dots;

        AddPct(pctMod, rank2->GetAmount() * dots);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_warl_shadow_bite::CalculateDamage);
    }
};

// 212619 - Call Felhunter (honor talent)
// "Call Felhunter cannot be used if your current pet is a Felhunter." The interrupt itself is the spell's own effect.
class spell_warl_call_felhunter : public SpellScript
{
    SpellCastResult CheckCast() const
    {
        Guardian const* pet = GetCaster()->GetGuardianPet();
        if (pet && pet->GetEntry() == NPC_WARLOCK_FELHUNTER)
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_call_felhunter::CheckCast);
    }
};

// 212623 - Singe Magic (honor talent)
// "Command your summoned Imp to remove all harmful magical effects from the target, but deals $s1% of their total health
// in Fire damage. Your Imp must be your current active Pet to use Singe Magic."
class spell_warl_singe_magic : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SINGE_MAGIC_PET });
    }

    SpellCastResult CheckCast() const
    {
        Guardian const* pet = GetCaster()->GetGuardianPet();
        if (!pet || !pet->IsAlive() || pet->GetEntry() != NPC_WARLOCK_IMP)
            return SPELL_FAILED_NO_PET;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        if (Guardian* pet = GetCaster()->GetGuardianPet())
            pet->CastSpell(GetHitUnit(), SPELL_WARLOCK_SINGE_MAGIC_PET, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_warl_singe_magic::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_warl_singe_magic::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 212356 - Soulshatter (honor talent)
// "Consumes all of your damage over time effects on the 5 nearest enemies within $A2 yards, dealing $s2% of their total
// health in Shadow damage. For each enemy hit by Soulshatter, you gain 1 Soul Shard and $236471s1% Haste for 8 sec."
// The damage itself is spell_warl_max_health_damage.
class spell_warl_soulshatter_honor : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_SOULSHATTER_ENERGIZE, SPELL_WARLOCK_SOULSHATTER_HASTE });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        std::size_t maxTargets = GetSpellInfo()->MaxAffectedTargets;
        if (!maxTargets || targets.size() <= maxTargets)
            return;

        Unit const* caster = GetCaster();
        targets.sort([caster](WorldObject const* left, WorldObject const* right)
        {
            return caster->GetExactDistSq(left) < caster->GetExactDistSq(right);
        });
        targets.resize(maxTargets);
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        std::vector<uint32> dots;
        for (auto const& [spellId, aurApp] : target->GetAppliedAuras())
            if (IsDamageOverTimeEffectOf(aurApp->GetBase(), caster->GetGUID()))
                dots.push_back(spellId);

        for (uint32 spellId : dots)
            target->RemoveAurasDueToSpell(spellId, caster->GetGUID());

        caster->CastSpell(caster, SPELL_WARLOCK_SOULSHATTER_ENERGIZE, true);
        caster->CastSpell(caster, SPELL_WARLOCK_SOULSHATTER_HASTE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_soulshatter_honor::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_soulshatter_honor::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_warl_soulshatter_honor::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 688 - Summon Imp, 697 - Summon Voidwalker, 712 - Summon Succubus, 691 - Summon Felhunter, 30146 - Summon Felguard,
// 157757 - Summon Doomguard, 157898 - Summon Infernal
// Grimoire of Sacrifice: Demonic Power (196099) "Lasts $196099d or until you summon a demon."
class spell_warl_summon_demon : public SpellScript
{
    void HandleAfterCast() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_WARLOCK_DEMONIC_POWER);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_warl_summon_demon::HandleAfterCast);
    }
};

// 211714 - Thal'kiel's Consumption (artifact ability)
// "Thal'kiel drains $s2% of the life from your demon servants and unleashes a blast of Shadow damage at your current
// target equal to the life he stole." EFFECT_1 (SPELL_EFFECT_DAMAGE_FROM_MAX_HEALTH_PCT) selects the caster and all of
// his summons: only his demons may be drained, and what they lose is what the blast (211715) deals.
class spell_warl_thalkiels_consumption : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WARLOCK_THALKIELS_CONSUMPTION_DAMAGE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target)
        {
            Creature const* creature = target->ToCreature();
            return !creature || creature->GetCreatureType() != CREATURE_TYPE_DEMON;
        });

        int32 drainPct = GetEffectInfo(EFFECT_1).CalcValue(GetCaster());
        for (WorldObject const* target : targets)
            _stolenLife += int32(target->ToUnit()->CountPctFromMaxHealth(drainPct));
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        if (_stolenLife > 0)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_WARLOCK_THALKIELS_CONSUMPTION_DAMAGE,
                CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, _stolenLife));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_warl_thalkiels_consumption::FilterTargets, EFFECT_1, TARGET_UNIT_CASTER_AND_SUMMONS);
        OnEffectHitTarget += SpellEffectFn(spell_warl_thalkiels_consumption::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    int32 _stolenLife = 0;
};

// Ulthalesh, the Deadwind Harvester (Affliction artifact): what happens when the warlock kills something.
//   216698 Reap Souls:           "Ulthalesh collects Tormented Souls from each target you kill" (216695, one stack per kill)
//   199472 Wrath of Consumption: "After you kill a target, your damage over time effects deal $m1% increased damage" (199646)
//   199471 Soul Flame:           "When you kill a target, its soul bursts into flames, dealing $199581s1 Shadowflame damage
//                                 to all nearby enemies" (199581, at the corpse)
// None of the three passives has a proc of its own in the client data. Only kills that yield experience or honor count.
class playerScript_warl_ulthalesh : public PlayerScript
{
public:
    playerScript_warl_ulthalesh() : PlayerScript("playerScript_warl_ulthalesh") { }

    void OnCreatureKill(Player* killer, Creature* killed) override
    {
        HandleKill(killer, killed);
    }

    void OnPVPKill(Player* killer, Player* killed) override
    {
        HandleKill(killer, killed);
    }

private:
    static void HandleKill(Player* killer, Unit* killed)
    {
        if (killer->GetClass() != CLASS_WARLOCK || killer == killed || !killer->isHonorOrXPTarget(killed))
            return;

        if (killer->HasSpell(SPELL_WARLOCK_REAP_SOULS))
            killer->CastSpell(killer, SPELL_WARLOCK_TORMENTED_SOULS, true);

        if (killer->HasAura(SPELL_WARLOCK_WRATH_OF_CONSUMPTION))
            killer->CastSpell(killer, SPELL_WARLOCK_WRATH_OF_CONSUMPTION_BUFF, true);

        if (killer->HasAura(SPELL_WARLOCK_SOUL_FLAME))
            killer->CastSpell(killed->GetPosition(), SPELL_WARLOCK_SOUL_FLAME_DAMAGE, true);
    }
};

void AddSC_warlock_spell_scripts()
{
    RegisterSpellScript(spell_warl_absolute_corruption);
    RegisterSpellScript(spell_warl_agony);
    RegisterSpellScript(spell_warl_backdraft);
    RegisterSpellScript(spell_warl_banish);
    RegisterSpellAndAuraScriptPair(spell_warl_burning_rush, spell_warl_burning_rush_aura);
    RegisterSpellScript(spell_warl_call_dreadstalkers);
    RegisterSpellScript(spell_warl_demonic_calling);
    RegisterSpellScript(spell_warl_demonbolt);
    RegisterSpellScript(spell_warl_demonic_empowerment);
    RegisterSpellScript(spell_warl_demonwrath);
    RegisterSpellScript(spell_warl_demonic_gateway);
    RegisterSpellScript(spell_warl_demonic_gateway_interact);
    RegisterCreatureAI(npc_warl_demonic_gateway);
    RegisterSpellScript(spell_warl_cataclysm);
    RegisterSpellScript(spell_warl_channel_demonfire);
    RegisterSpellScript(spell_warl_chaos_bolt);
    RegisterSpellScript(spell_warl_chaotic_energies);
    RegisterSpellScript(spell_warl_conflagrate);
    RegisterSpellScript(spell_warl_create_healthstone);
    RegisterSpellScript(spell_warl_create_healthstone_soulwell);
    RegisterSpellScript(spell_warl_dark_pact);
    RegisterSpellScript(spell_warl_deaths_embrace_dots);
    RegisterSpellScript(spell_warl_demonic_circle_summon);
    RegisterSpellScript(spell_warl_demonic_circle_teleport);
    RegisterSpellScript(spell_warl_demonic_circle_teleport_check);
    RegisterSpellScript(spell_warl_devour_magic);
    RegisterSpellScript(spell_warl_doom);
    RegisterSpellScript(spell_warl_drain_soul);
    RegisterSpellScript(spell_warl_fear);
    RegisterSpellAndAuraScriptPair(spell_warl_grimoire_of_synergy, spell_warl_grimoire_of_synergy_aura);
    RegisterSpellScript(spell_warl_hand_of_guldan);
    RegisterSpellScript(spell_warl_hand_of_guldan_damage);
    RegisterSpellScript(spell_warl_implosion);
    RegisterSpellScript(spell_warl_haunt);
    RegisterSpellScript(spell_warl_havoc);
    RegisterSpellScript(spell_warl_health_funnel);
    RegisterSpellScript(spell_warl_immolate);
    RegisterSpellScript(spell_warl_immolate_periodic);
    RegisterSpellScript(spell_warl_immolate_fragments);
    RegisterSpellScript(spell_warl_incinerate);
    RegisterSpellScript(spell_warl_phantom_singularity);
    RegisterSpellScript(spell_warl_rain_of_fire);
    RegisterSpellScript(spell_warl_roaring_blaze);
    RegisterSpellScript(spell_warl_seed_of_corruption);
    RegisterSpellAndAuraScriptPair(spell_warl_seed_of_corruption_dummy, spell_warl_seed_of_corruption_dummy_aura);
    RegisterSpellScript(spell_warl_seed_of_corruption_generic);
    RegisterSpellAndAuraScriptPair(spell_warl_shadowburn, spell_warl_shadowburn_aura);
    RegisterSpellScript(spell_warl_shadow_bolt);
    RegisterSpellScript(spell_warl_shadow_lock);
    RegisterSpellScript(spell_warl_soul_fire);
    RegisterSpellScript(spell_warl_soul_harvest);
    RegisterSpellScript(spell_warl_soul_swap);
    RegisterSpellScript(spell_warl_soul_swap_dot_marker);
    RegisterSpellScript(spell_warl_soul_swap_exhale);
    RegisterSpellScript(spell_warl_soul_swap_override);
    RegisterSpellScript(spell_warl_soul_conduit);
    RegisterSpellScript(spell_warl_soul_leech);
    RegisterSpellScript(spell_warl_demonskin);
    RegisterSpellScript(spell_warl_eye_laser);
    RegisterSpellScript(spell_warl_soulshatter);
    RegisterSpellScript(spell_warl_spell_lock);
    RegisterSpellScript(spell_warl_suffering);
    RegisterSpellScript(spell_warl_felstorm);
    RegisterSpellScript(spell_warl_meteor_strike);
    RegisterSpellScript(spell_warl_cauterize_master);
    RegisterSpellScript(spell_warl_whiplash);
    RegisterSpellScriptWithArgs(spell_warl_t4_2p_bonus<SPELL_WARLOCK_FLAMESHADOW>, "spell_warl_t4_2p_bonus_shadow");
    RegisterSpellScriptWithArgs(spell_warl_t4_2p_bonus<SPELL_WARLOCK_SHADOWFLAME>, "spell_warl_t4_2p_bonus_fire");
    RegisterSpellScript(spell_warl_unstable_affliction);
    RegisterSpellScript(spell_warl_unstable_affliction_aura);
    RegisterSpellScript(spell_warl_contagion);
    RegisterSpellScriptWithArgs(spell_warl_contagion_periodic<SPELL_AURA_PERIODIC_DAMAGE>, "spell_warl_contagion_dots");
    RegisterSpellScriptWithArgs(spell_warl_contagion_periodic<SPELL_AURA_PERIODIC_LEECH>, "spell_warl_contagion_leech");
    RegisterSpellScriptWithArgs(spell_warl_max_health_damage, "spell_warl_cremation_damage", EFFECT_0);
    RegisterSpellScriptWithArgs(spell_warl_max_health_damage, "spell_warl_singe_magic_damage", EFFECT_1);
    RegisterSpellScriptWithArgs(spell_warl_max_health_damage, "spell_warl_soulshatter_honor_damage", EFFECT_1);
    RegisterSpellScript(spell_warl_cremation);
    RegisterSpellScript(spell_warl_compounding_horror_damage);
    RegisterSpellScript(spell_warl_curse_of_shadows);
    RegisterSpellScript(spell_warl_dimensional_rift);
    RegisterCreatureAI(npc_warl_dimensional_rift);
    RegisterSpellScriptWithArgs(spell_warl_dimensional_rift_barrage<SPELL_WARLOCK_SHADOWY_TEAR_SHADOW_BOLT>, "spell_warl_shadowy_tear_shadow_barrage");
    RegisterSpellScriptWithArgs(spell_warl_dimensional_rift_barrage<SPELL_WARLOCK_CHAOS_BARRAGE_DAMAGE>, "spell_warl_unstable_tear_chaos_barrage");
    RegisterSpellScript(spell_warl_drain_life);
    RegisterSpellScript(spell_warl_essence_drain);
    RegisterSpellScript(spell_warl_firebolt);
    RegisterSpellScript(spell_warl_grimoire_of_service);
    RegisterSpellScript(spell_warl_reap_souls);
    RegisterSpellScript(spell_warl_shadow_bite);
    RegisterSpellScript(spell_warl_call_felhunter);
    RegisterSpellScript(spell_warl_singe_magic);
    RegisterSpellScript(spell_warl_soulshatter_honor);
    RegisterSpellScript(spell_warl_summon_demon);
    RegisterSpellScript(spell_warl_thalkiels_consumption);
    new playerScript_warl_ulthalesh();
}
