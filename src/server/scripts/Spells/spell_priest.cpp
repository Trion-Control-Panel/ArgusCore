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
 * Scripts for spells with SPELLFAMILY_PRIEST and SPELLFAMILY_GENERIC spells used by priest players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_pri_".
 */

#include "ScriptMgr.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "G3DPosition.hpp"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "ListUtils.h"
#include "Log.h"
#include "MoveSplineInitArgs.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"

enum PriestSpells
{
    SPELL_PRIEST_ANGELIC_FEATHER_AREATRIGGER        = 158624,
    SPELL_PRIEST_ANGELIC_FEATHER_AURA               = 121557,
    SPELL_PRIEST_APOTHEOSIS                         = 200183,
    SPELL_PRIEST_ARMOR_OF_FAITH                     = 28810,
    SPELL_PRIEST_ATONEMENT                          = 81749,
    SPELL_PRIEST_ATONEMENT_EFFECT                   = 194384,
    SPELL_PRIEST_ATONEMENT_HEAL                     = 81751,
    SPELL_PRIEST_BARRIER_FOR_THE_DEVOTED            = 197815,
    SPELL_PRIEST_BENEDICTION                        = 193157,
    SPELL_PRIEST_BINDING_HEAL                       = 32546,
    SPELL_PRIEST_BLESSED_HEALING                    = 70772,
    SPELL_PRIEST_BLESSED_LIGHT                      = 196813,
    SPELL_PRIEST_BODY_AND_SOUL                      = 64129,
    SPELL_PRIEST_BODY_AND_SOUL_SPEED                = 65081,
    SPELL_PRIEST_BORROWED_TIME                      = 197762,
    SPELL_PRIEST_BORROWED_TIME_BUFF                 = 197763,
    SPELL_PRIEST_CENSURE                            = 200199,
    SPELL_PRIEST_CIRCLE_OF_HEALING                  = 204883,
    SPELL_PRIEST_DARK_ARCHANGEL_BUFF                = 197874,
    SPELL_PRIEST_DAZZLING_LIGHT                     = 196810,
    SPELL_PRIEST_DELIVERED_FROM_EVIL                = 196611,
    SPELL_PRIEST_DISPERSION                         = 47585,
    SPELL_PRIEST_DIVINE_BLESSING                    = 40440,
    SPELL_PRIEST_DIVINE_HYMN                        = 64843,
    SPELL_PRIEST_DIVINE_STAR_HOLY                   = 110744,
    SPELL_PRIEST_DIVINE_STAR_HOLY_DAMAGE            = 122128,
    SPELL_PRIEST_DIVINE_STAR_HOLY_HEAL              = 110745,
    SPELL_PRIEST_DIVINE_WRATH                       = 40441,
    SPELL_PRIEST_ECHO_OF_LIGHT_HEAL                 = 77489,
    SPELL_PRIEST_ENDURING_RENEWAL                   = 200153,
    SPELL_PRIEST_FADE                               = 586,
    // SPELL_PRIEST_EPIPHANY / EPIPHANY_HIGHLIGHT removed - 414553/414556 is a Shadowlands-era
    // Discipline talent (Power Word: Radiance/Prayer of Mending free-cast proc), confirmed
    // forward drift: no "Epiphany" spell of any id in the real 7.3.5.26972 client data fits
    // this mechanic. See ARGUSCORE_FIXES.md.
    SPELL_PRIEST_FLASH_HEAL                         = 2061,
    SPELL_PRIEST_FOCUSED_WILL_BUFF                  = 45242,
    SPELL_PRIEST_FOCUS_IN_THE_LIGHT_SLOW            = 210979,
    SPELL_PRIEST_FOCUS_IN_THE_LIGHT_SPEED           = 210980,
    SPELL_PRIEST_GUARDIAN_ANGEL                     = 200209,
    SPELL_PRIEST_GUARDIAN_SPIRIT                    = 47788,
    SPELL_PRIEST_GUARDIAN_SPIRIT_HEAL               = 48153,
    SPELL_PRIEST_HALO_HOLY                          = 120517,
    SPELL_PRIEST_HALO_HOLY_DAMAGE                   = 120696,
    SPELL_PRIEST_HALO_HOLY_HEAL                     = 120692,
    SPELL_PRIEST_HEAL                               = 2060,
    SPELL_PRIEST_HEALING_LIGHT                      = 196809,
    SPELL_PRIEST_HOLY_FIRE                          = 14914,
    SPELL_PRIEST_HOLY_FIRE_RANK_2                   = 231687,
    SPELL_PRIEST_HOLY_MENDING                       = 196779,
    SPELL_PRIEST_HOLY_MENDING_HEAL                  = 196781,
    SPELL_PRIEST_HOLY_NOVA                          = 132157,
    SPELL_PRIEST_HOLY_WORD_CHASTISE                 = 88625,
    SPELL_PRIEST_HOLY_WORD_CHASTISE_INCAPACITATE    = 200196,
    SPELL_PRIEST_HOLY_WORD_CHASTISE_STUN            = 200200,
    SPELL_PRIEST_HOLY_WORD_SANCTIFY                 = 34861,
    SPELL_PRIEST_HOLY_WORD_SERENITY                 = 2050,
    SPELL_PRIEST_ITEM_EFFICIENCY                    = 37595,
    SPELL_PRIEST_LAST_WORD                          = 215776,
    SPELL_PRIEST_LAST_WORD_SILENCE                  = 199683,
    SPELL_PRIEST_LEAP_OF_FAITH_EFFECT               = 92832,
    SPELL_PRIEST_LEVITATE_EFFECT                    = 111759,
    SPELL_PRIEST_LIGHT_ERUPTION                     = 196812,
    SPELL_PRIEST_LIGHT_OF_THE_NAARU                 = 196985,
    SPELL_PRIEST_LIGHTS_WRATH_VISUAL                = 215795,
    SPELL_PRIEST_LINGERING_INSANITY                 = 197937,
    SPELL_PRIEST_LINGERING_INSANITY_TALENT          = 199849,
    SPELL_PRIEST_MANIA                              = 193173,
    SPELL_PRIEST_MANIA_SPEED                        = 195290,
    SPELL_PRIEST_MASOCHISM_TALENT                   = 193063,
    SPELL_PRIEST_MASOCHISM_PERIODIC_HEAL            = 193065,
    SPELL_PRIEST_MASS_HYSTERIA                      = 194378,
    SPELL_PRIEST_MINDBENDER_DISC                    = 123040,
    SPELL_PRIEST_MINDBENDER_SHADOW                  = 200174,
    SPELL_PRIEST_MIND_BLAST                         = 8092,
    SPELL_PRIEST_MIND_BOMB_STUN                     = 226943,
    SPELL_PRIEST_MIND_SEAR                          = 234702,
    SPELL_PRIEST_MIND_SEAR_DAMAGE                   = 237388,
    SPELL_PRIEST_MIND_SEAR_INSANITY                 = 208232,
    SPELL_PRIEST_MISERY                             = 238558,
    SPELL_PRIEST_ORACULAR_HEAL                      = 26170,
    SPELL_PRIEST_PENANCE                            = 47540,
    SPELL_PRIEST_PENANCE_CHANNEL_DAMAGE             = 47758,
    SPELL_PRIEST_PENANCE_CHANNEL_HEALING            = 47757,
    SPELL_PRIEST_PENANCE_DAMAGE                     = 47666,
    SPELL_PRIEST_PENANCE_HEALING                    = 47750,
    SPELL_PRIEST_PERSEVERANCE                       = 235189,
    SPELL_PRIEST_PIETY                              = 197034,
    SPELL_PRIEST_PLEA                               = 200829,
    SPELL_PRIEST_POWER_LEECH_MINDBENDER_MANA        = 123051,
    SPELL_PRIEST_POWER_LEECH_MINDBENDER_INSANITY    = 200010,
    SPELL_PRIEST_POWER_OF_THE_DARK_SIDE             = 198069,
    SPELL_PRIEST_POWER_OF_THE_DARK_SIDE_TINT        = 225795,
    SPELL_PRIEST_POWER_OF_THE_NAARU_BUFF            = 196490,
    SPELL_PRIEST_POWER_WORD_BARRIER_BUFF            = 81782,
    SPELL_PRIEST_POWER_WORD_RADIANCE                = 194509,
    SPELL_PRIEST_POWER_WORD_SHIELD                  = 17,
    SPELL_PRIEST_POWER_WORD_SOLACE_ENERGIZE         = 129253,
    SPELL_PRIEST_PRAYER_OF_HEALING                  = 596,
    SPELL_PRIEST_PRAYER_OF_MENDING                  = 33076,
    SPELL_PRIEST_PRAYER_OF_MENDING_AURA             = 41635,
    SPELL_PRIEST_PRAYER_OF_MENDING_HEAL             = 33110,
    SPELL_PRIEST_PRAYER_OF_MENDING_JUMP             = 155793,
    SPELL_PRIEST_PURE_SHADOW                        = 199131,
    SPELL_PRIEST_PURIFIED_RESOLVE                   = 196439,
    SPELL_PRIEST_PURIFIED_RESOLVE_BUFF              = 196440,
    SPELL_PRIEST_SHARE_IN_THE_LIGHT                 = 197781,
    SPELL_PRIEST_SHARE_IN_THE_LIGHT_SHIELD          = 210027,
    SPELL_PRIEST_SHIELD_OF_FAITH                    = 197729,
    SPELL_PRIEST_SPEED_OF_THE_PIOUS_BUFF            = 197767,
    SPELL_PRIEST_SPIRITUAL_CLEANSING                = 213654,
    SPELL_PRIEST_PURGE_THE_WICKED                   = 204197,
    SPELL_PRIEST_PURGE_THE_WICKED_DUMMY             = 204215,
    SPELL_PRIEST_PURGE_THE_WICKED_PERIODIC          = 204213,
    SPELL_PRIEST_REAPER_OF_SOULS                    = 199853,
    SPELL_PRIEST_RENEW                              = 139,
    SPELL_PRIEST_RENEWED_HOPE                       = 197469,
    SPELL_PRIEST_SANCTUARY                          = 231682,
    SPELL_PRIEST_SANCTUARY_ABSORB                   = 208771,
    SPELL_PRIEST_SANCTUARY_AURA                     = 208772,
    SPELL_PRIEST_SAY_YOUR_PRAYERS                   = 196358, // real Legion Honor Talent id (391186 is a later-expansion remake id)
    SPELL_PRIEST_SEARING_LIGHT                      = 196811,
    SPELL_PRIEST_SHADOW_MEND_DAMAGE                 = 186439,
    SPELL_PRIEST_SHADOW_WORD_DEATH                  = 32379,
    SPELL_PRIEST_SHADOW_COVENANT_SHELL              = 219521,
    SPELL_PRIEST_SHADOW_COVENANT_SHELL_PCT          = 219518,
    SPELL_PRIEST_SHADOW_WORD_DEATH_ENERGIZE_KILL    = 190714,
    SPELL_PRIEST_SHADOW_MEND_PERIODIC_DUMMY         = 187464,
    SPELL_PRIEST_SHADOW_WORD_PAIN                   = 589,
    SPELL_PRIEST_SHADOWFORM_STANCE                  = 232698,
    SPELL_PRIEST_SHADOWY_APPARITION_MISSILE         = 147193,
    SPELL_PRIEST_SHIELD_DISCIPLINE                  = 197045,
    SPELL_PRIEST_SHIELD_DISCIPLINE_EFFECT           = 47755,
    SPELL_PRIEST_SIN_AND_PUNISHMENT                 = 87204,
    SPELL_PRIEST_SINS_OF_THE_MANY                   = 198076, // stacking damage aura, one stack per Atonement
    SPELL_PRIEST_SINS_OF_THE_MANY_TALENT            = 198074,
    SPELL_PRIEST_SMITE                              = 585,
    SPELL_PRIEST_SPIRIT_OF_REDEMPTION               = 27827,
    SPELL_PRIEST_SPIRIT_OF_THE_REDEEMER             = 215982,
    SPELL_PRIEST_STRENGTH_OF_SOUL                   = 197535,
    SPELL_PRIEST_STRENGTH_OF_SOUL_EFFECT            = 197548,
    SPELL_PRIEST_STRENGTH_OF_SOUL_HEAL              = 197470,
    SPELL_PRIEST_SURGE_OF_LIGHT                     = 109186,
    SPELL_PRIEST_SURGE_OF_LIGHT_EFFECT              = 114255,
    SPELL_PRIEST_SURRENDERED_SOUL                   = 212570,
    SPELL_PRIEST_SURRENDER_TO_MADNESS               = 193223,
    SPELL_PRIEST_SURRENDER_TO_MADNESS_DEATH         = 195455,
    SPELL_PRIEST_SUSTAINED_SANITY                   = 219772,
    SPELL_PRIEST_TAMING_THE_SHADOWS                 = 197779,
    SPELL_PRIEST_THRIVE_IN_THE_SHADOWS              = 194024,
    SPELL_PRIEST_THRIVE_IN_THE_SHADOWS_HEAL         = 194025,
    SPELL_PRIEST_TRANQUIL_LIGHT                     = 196816,
    SPELL_PRIEST_THE_PENITENT_AURA                  = 200347,
    SPELL_PRIEST_TRAIL_OF_LIGHT_HEAL                = 234946,
    SPELL_PRIEST_TRINITY                            = 214205,
    SPELL_PRIEST_SPIRIT_SHELL_ABSORPTION             = 114908,
    SPELL_PRIEST_SPIRIT_SHELL_AURA                   = 109964,
    SPELL_PRIEST_TRINITY_EFFECT                     = 214206,
    SPELL_PRIEST_TRUST_IN_THE_LIGHT                 = 196355,
    SPELL_PRIEST_TRUST_IN_THE_LIGHT_HEAL            = 196356,
    SPELL_PRIEST_TYRANNY_OF_PAIN                    = 238099,
    SPELL_PRIEST_TYRANNY_OF_PAIN_HEAL               = 242094,
    SPELL_PRIEST_VAMPIRIC_EMBRACE_HEAL              = 15290,
    SPELL_PRIEST_VAMPIRIC_TOUCH                     = 34914,
    SPELL_PRIEST_VESTMENTS_OF_DISCIPLINE_BUFF       = 216135,
    SPELL_PRIEST_VOIDFORM_BUFFS                     = 194249,
    SPELL_PRIEST_VOIDFORM_TENTACLES                 = 210196,
    SPELL_PRIEST_VOID_BOLT_DURATION                 = 231688,
    SPELL_PRIEST_VOID_ERUPTION                      = 228260,
    SPELL_PRIEST_VOID_ERUPTION_DAMAGE               = 228360,
    SPELL_PRIEST_VOID_SHIELD                        = 199144,
    SPELL_PRIEST_VOID_SHIELD_EFFECT                 = 199145,
    SPELL_PRIEST_VOID_SHIELD_HEAL                   = 204778,
    SPELL_PRIEST_VOID_SHIFT                         = 108968,
    SPELL_PRIEST_VOID_TORRENT                       = 205065,
    SPELL_PRIEST_WEAKENED_SOUL                      = 6788,
    SPELL_PVP_RULES_ENABLED_HARDCODED               = 134735
};

enum PriestSpellVisuals
{
    SPELL_VISUAL_PRIEST_POWER_WORD_RADIANCE         = 52872,
    SPELL_VISUAL_PRIEST_PRAYER_OF_MENDING           = 38945,
    SPELL_VISUAL_PRIEST_SHADOWY_APPARITION           = 33584
};

enum PriestSummons
{
    NPC_PRIEST_DIVINE_IMAGE                         = 198236,
    NPC_PRIEST_MINDBENDER                           = 62982,
    NPC_PRIEST_SHADOWFIEND                          = 19668
};

class RaidCheck
{
    public:
        explicit RaidCheck(Unit const* caster) : _caster(caster) { }

        bool operator()(WorldObject* obj) const
        {
            if (Unit* target = obj->ToUnit())
                return !_caster->IsInRaidWith(target);

            return true;
        }

    private:
        Unit const* _caster;
};

// Voidform's Insanity drain is its EFFECT_1 (SPELL_AURA_MOD_POWER_REGEN); spell_pri_voidform zeroes it while an effect
// that pauses the drain is up, and those effects call this when they come and go.
static void RecalculateVoidformDrain(Unit* priest)
{
    if (AuraEffect* drain = priest->GetAuraEffect(SPELL_PRIEST_VOIDFORM_BUFFS, EFFECT_1))
        drain->RecalculateAmount();
}

// 121536 - Angelic Feather talent
class spell_pri_angelic_feather_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_ANGELIC_FEATHER_AREATRIGGER });
    }

    void HandleEffectDummy(SpellEffIndex /*effIndex*/) const
    {
        Position destPos = GetHitDest()->GetPosition();
        float radius = GetEffectInfo().CalcRadius();

        // Caster is prioritary
        if (GetCaster()->IsWithinDist2d(&destPos, radius))
        {
            GetCaster()->CastSpell(GetCaster(), SPELL_PRIEST_ANGELIC_FEATHER_AURA, true);
        }
        else
        {
            CastSpellExtraArgs args;
            args.TriggerFlags = TRIGGERED_FULL_MASK;
            args.CastDifficulty = GetCastDifficulty();
            GetCaster()->CastSpell(destPos, SPELL_PRIEST_ANGELIC_FEATHER_AREATRIGGER, args);
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_pri_angelic_feather_trigger::HandleEffectDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Angelic Feather areatrigger - created by SPELL_PRIEST_ANGELIC_FEATHER_AREATRIGGER
struct areatrigger_pri_angelic_feather : AreaTriggerAI
{
    areatrigger_pri_angelic_feather(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    // Called when the AreaTrigger has just been initialized, just before added to map
    void OnInitialize() override
    {
        if (Unit* caster = at->GetCaster())
        {
            std::vector<AreaTrigger*> areaTriggers = caster->GetAreaTriggers(SPELL_PRIEST_ANGELIC_FEATHER_AREATRIGGER);

            if (areaTriggers.size() >= 3)
                areaTriggers.front()->SetDuration(0);
        }
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsFriendlyTo(unit))
            {
                // If target already has aura, increase duration to max 130% of initial duration
                caster->CastSpell(unit, SPELL_PRIEST_ANGELIC_FEATHER_AURA, true);
                at->SetDuration(0);
            }
        }
    }
};

// 26169 - Oracle Healing Bonus
class spell_pri_aq_3p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_ORACULAR_HEAL });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = eventInfo.GetActor();
        if (caster == eventInfo.GetProcTarget())
            return;

        HealInfo* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal())
            return;

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(CalculatePct(static_cast<int32>(healInfo->GetHeal()), 10));
        caster->CastSpell(caster, SPELL_PRIEST_ORACULAR_HEAL, args);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pri_aq_3p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 197862 - Archangel (Honor Talent)
// "Refreshes the duration of your Atonement on all allies when cast."
class spell_pri_archangel : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_ATONEMENT_EFFECT, SPELL_PRIEST_TRINITY_EFFECT });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/) const
    {
        ObjectGuid casterGuid = GetCaster()->GetGUID();
        for (uint32 atonementId : { SPELL_PRIEST_ATONEMENT_EFFECT, SPELL_PRIEST_TRINITY_EFFECT })
            if (Aura* atonement = GetHitUnit()->GetAura(atonementId, casterGuid))
                atonement->RefreshDuration();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_archangel::HandleScriptEffect, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 81749 - Atonement
class spell_pri_atonement : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_ATONEMENT_HEAL, SPELL_PRIEST_SINS_OF_THE_MANY, SPELL_PRIEST_SINS_OF_THE_MANY_TALENT })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetDamageInfo() != nullptr;
    }

    void HandleOnProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        TriggerAtonementHealOnTargets(aurEff, eventInfo);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_atonement::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_atonement::HandleOnProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    std::vector<ObjectGuid> _appliedAtonements;

public:
    void AddAtonementTarget(ObjectGuid const& target)
    {
        if (!advstd::ranges::contains(_appliedAtonements, target))
            _appliedAtonements.push_back(target);

        UpdateSinsOfTheManyValue();
    }

    void RemoveAtonementTarget(ObjectGuid const& target)
    {
        std::erase(_appliedAtonements, target);

        UpdateSinsOfTheManyValue();
    }

    std::vector<ObjectGuid> const& GetAtonementTargets() const
    {
        return _appliedAtonements;
    }

    struct TriggerArgs
    {
        SpellInfo const* TriggeredBy = nullptr;
        SpellSchoolMask DamageSchoolMask = SPELL_SCHOOL_MASK_NONE;
    };

    void TriggerAtonementHealOnTargets(AuraEffect const* atonementEffect, ProcEventInfo const& eventInfo)
    {
        Unit* priest = GetUnitOwner();
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        CastSpellExtraArgs args(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);

        // Note: atonementEffect holds the correct amount since we passed the effect in the AuraScript that calls this method.
        int32 const heal = int32(CalculatePct(damageInfo->GetDamage(), atonementEffect->GetAmount()));

        // Barrier for the Devoted (197815, artifact): "Increases healing done by Atonement by $s1% on targets inside your
        // Power Word: Barrier."
        AuraEffect const* barrierForTheDevoted = priest->GetAuraEffect(SPELL_PRIEST_BARRIER_FOR_THE_DEVOTED, EFFECT_0);

        args.SetCustomArg(TriggerArgs{
            .TriggeredBy = eventInfo.GetSpellInfo(),
            .DamageSchoolMask = eventInfo.GetDamageInfo()->GetSchoolMask() });

        float distanceLimit = GetEffectInfo(EFFECT_1).CalcValue();

        std::erase_if(_appliedAtonements, [priest, distanceLimit, heal, barrierForTheDevoted, &args](ObjectGuid const& targetGuid)
        {
            if (Unit* target = ObjectAccessor::GetUnit(*priest, targetGuid))
            {
                if (target->IsInDist2d(priest, distanceLimit))
                {
                    int32 targetHeal = heal;
                    if (barrierForTheDevoted && target->HasAura(SPELL_PRIEST_POWER_WORD_BARRIER_BUFF, priest->GetGUID()))
                        AddPct(targetHeal, barrierForTheDevoted->GetAmount());

                    priest->CastSpell(target, SPELL_PRIEST_ATONEMENT_HEAL, CastSpellExtraArgs(args).AddSpellMod(SPELLVALUE_BASE_POINT0, targetHeal));
                }

                return false;
            }

            return true;
        });
    }

    // Sins of the Many (198074): "Increases all damage you deal by $198076s1% per ally affected by your Atonement".
    // 198076 is a stacking aura worth 1% per stack, so it carries one stack per Atonement and is gone when there is none.
    void UpdateSinsOfTheManyValue() const
    {
        Unit* priest = GetUnitOwner();
        if (_appliedAtonements.empty() || !priest->HasAura(SPELL_PRIEST_SINS_OF_THE_MANY_TALENT))
        {
            priest->RemoveAurasDueToSpell(SPELL_PRIEST_SINS_OF_THE_MANY);
            return;
        }

        SpellInfo const* sinsOfTheMany = sSpellMgr->AssertSpellInfo(SPELL_PRIEST_SINS_OF_THE_MANY, DIFFICULTY_NONE);
        uint32 stacks = uint32(_appliedAtonements.size());
        if (sinsOfTheMany->StackAmount)
            stacks = std::min(stacks, sinsOfTheMany->StackAmount);

        if (Aura* aura = priest->GetAura(SPELL_PRIEST_SINS_OF_THE_MANY, priest->GetGUID()))
        {
            aura->SetStackAmount(uint8(stacks));
            aura->RefreshDuration();
        }
        else
            priest->CastSpell(priest, SPELL_PRIEST_SINS_OF_THE_MANY, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_AURA_STACK, int32(stacks)));
    }
};

// 17 - Power Word: Shield
// 186263 - Shadow Mend
// 194509 - Power Word: Radiance
// 200829 - Plea
class spell_pri_atonement_effect : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PRIEST_ATONEMENT,
            SPELL_PRIEST_ATONEMENT_EFFECT,
            SPELL_PRIEST_TRINITY,
            SPELL_PRIEST_TRINITY_EFFECT,
            SPELL_PRIEST_POWER_WORD_RADIANCE,
            SPELL_PRIEST_PLEA
        }) && ValidateSpellEffect({
            { SPELL_PRIEST_POWER_WORD_RADIANCE, EFFECT_3 },
            { SPELL_PRIEST_TRINITY, EFFECT_0 }
        });
    }

    bool Load() override
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_PRIEST_ATONEMENT))
            return false;

        // Trinity (214205): "Atonement can now only affect a maximum of $m1 targets and can only be applied through Plea".
        if (caster->HasAura(SPELL_PRIEST_TRINITY))
        {
            if (GetSpellInfo()->Id != SPELL_PRIEST_PLEA)
                return false;

            _effectSpellId = SPELL_PRIEST_TRINITY_EFFECT;
        }

        return true;
    }

    void HandleOnHitTarget() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (_effectSpellId == SPELL_PRIEST_TRINITY_EFFECT)
            MakeRoomForTrinityTarget(caster, target);

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());

        switch (GetSpellInfo()->Id)
        {
            case SPELL_PRIEST_POWER_WORD_RADIANCE:
                // Power Word: Radiance applies Atonement at 60 % (without modifiers) of its total duration.
                args.AddSpellMod(SPELLVALUE_DURATION_PCT, GetEffectInfo(EFFECT_3).CalcValue(caster));
                break;
            default:
                break;
        }

        caster->CastSpell(target, _effectSpellId, args);

        // Borrowed Time (197762, artifact): "Applying Atonement to a target reduces the cast time of your next Smite or
        // Light's Wrath by $s1%, or causes your next Penance to channel $s1% faster." All four modifiers of the buff
        // carry the trait's value.
        if (AuraEffect const* borrowedTime = caster->GetAuraEffect(SPELL_PRIEST_BORROWED_TIME, EFFECT_0))
            caster->CastSpell(caster, SPELL_PRIEST_BORROWED_TIME_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .SetTriggeringSpell(GetSpell())
                .AddSpellMod(SPELLVALUE_BASE_POINT0, borrowedTime->GetAmount())
                .AddSpellMod(SPELLVALUE_BASE_POINT1, borrowedTime->GetAmount())
                .AddSpellMod(SPELLVALUE_BASE_POINT2, borrowedTime->GetAmount())
                .AddSpellMod(SPELLVALUE_BASE_POINT3, borrowedTime->GetAmount()));
    }

    // Drops the oldest Atonement when a new target would go over the Trinity limit.
    static void MakeRoomForTrinityTarget(Unit* caster, Unit const* newTarget)
    {
        AuraEffect const* trinity = caster->GetAuraEffect(SPELL_PRIEST_TRINITY, EFFECT_0);
        Aura* atonement = caster->GetAura(SPELL_PRIEST_ATONEMENT);
        if (!trinity || !atonement || trinity->GetAmount() <= 0)
            return;

        spell_pri_atonement* script = atonement->GetScript<spell_pri_atonement>();
        if (!script)
            return;

        if (advstd::ranges::contains(script->GetAtonementTargets(), newTarget->GetGUID()))
            return;

        while (script->GetAtonementTargets().size() >= size_t(trinity->GetAmount()))
        {
            ObjectGuid oldest = script->GetAtonementTargets().front();
            if (Unit* oldTarget = ObjectAccessor::GetUnit(*caster, oldest))
                oldTarget->RemoveAurasDueToSpell(SPELL_PRIEST_TRINITY_EFFECT, caster->GetGUID());

            // the aura removal already took it out of the list, unless the holder is gone
            if (!script->GetAtonementTargets().empty() && script->GetAtonementTargets().front() == oldest)
                script->RemoveAtonementTarget(oldest);
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pri_atonement_effect::HandleOnHitTarget);
    }

    uint32 _effectSpellId = SPELL_PRIEST_ATONEMENT_EFFECT;
};

// 194384 - Atonement (Buff), 214206 - Atonement [Trinity] (Buff)
class spell_pri_atonement_effect_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_ATONEMENT });
    }

    void HandleOnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        RegisterHelper<&spell_pri_atonement::AddAtonementTarget>();
    }

    void HandleOnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        RegisterHelper<&spell_pri_atonement::RemoveAtonementTarget>();
    }

    template<void(spell_pri_atonement::*func)(ObjectGuid const&)>
    void RegisterHelper() const
    {
        if (Unit* caster = GetCaster())
            if (Aura* atonement = caster->GetAura(SPELL_PRIEST_ATONEMENT))
                if (spell_pri_atonement* script = atonement->GetScript<spell_pri_atonement>())
                    (script->*func)(GetTarget()->GetGUID());
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_pri_atonement_effect_aura::HandleOnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_pri_atonement_effect_aura::HandleOnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 195178 - Atonement (Passive)
class spell_pri_atonement_passive : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PRIEST_ATONEMENT, EFFECT_0 } });
    }

    static bool CheckProc(ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetDamageInfo() != nullptr;
    }

    void HandleOnProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        Unit* target = GetTarget();
        Unit* summoner = target->GetOwner();
        if (!summoner)
            return;

        if (AuraEffect const* atonementEffect = summoner->GetAuraEffect(SPELL_PRIEST_ATONEMENT, EFFECT_0))
            if (spell_pri_atonement* script = atonementEffect->GetBase()->GetScript<spell_pri_atonement>())
                script->TriggerAtonementHealOnTargets(atonementEffect, eventInfo);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pri_atonement_passive::HandleOnProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 33110 - Prayer of Mending (Heal)
class spell_pri_benediction : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_RENEW })
            && ValidateSpellEffect({ { SPELL_PRIEST_BENEDICTION, EFFECT_0 } });
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/) const
    {
        if (AuraEffect const* benediction = GetCaster()->GetAuraEffect(SPELL_PRIEST_BENEDICTION, EFFECT_0))
            if (roll_chance_i(benediction->GetAmount()))
                GetCaster()->CastSpell(GetHitUnit(), SPELL_PRIEST_RENEW, TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_benediction::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_HEAL);
    }
};

// 32546 - Binding Heal
// "Heals you, another friendly target, and a third friendly target within 20 yards": EFFECT_2 heals the caster,
// EFFECT_1 is the area heal around the target and must be cut down to the target and one more ally.
class spell_pri_binding_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* explicitTarget = GetExplTargetUnit();

        targets.remove(GetCaster());
        targets.remove(explicitTarget);
        Trinity::SelectRandomInjuredTargets(targets, 1, true);

        if (explicitTarget)
            targets.push_front(explicitTarget);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_binding_heal::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 204883 - Circle of Healing
class spell_pri_circle_of_healing : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        // "Heals the target and ${$s3-1} injured allies": the count is EFFECT_2, EFFECT_1 is the heal itself.
        int32 const maxTargets = GetEffectInfo(EFFECT_2).CalcValue(GetCaster()) - 1;
        Unit* explicitTarget = GetExplTargetUnit();

        targets.remove(explicitTarget);
        Trinity::SelectRandomInjuredTargets(targets, size_t(std::max(maxTargets, 0)), true);

        if (explicitTarget)
            targets.push_front(explicitTarget);
    }

    void Register() override
    {
        // real Circle of Healing (204883) TARGET_UNIT_DEST_AREA_ALLY is on EFFECT_1, not EFFECT_0
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_circle_of_healing::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 152118 - Clarity of Will
// The spell has no points and no coefficient, the tooltip holds the formula: ${$SP*9*(1+$@versadmg)}
class spell_pri_clarity_of_will : public AuraScript
{
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;

        if (Unit* caster = GetCaster())
        {
            float absorb = float(caster->SpellBaseDamageBonusDone(GetSpellInfo()->GetSchoolMask())) * 9.0f;

            if (Player* player = caster->ToPlayer())
                AddPct(absorb, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE));

            amount = int32(absorb);
        }
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pri_clarity_of_will::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 197871 - Dark Archangel (Honor Talent)
// "Increases your damage, and the damage of all allies with your Atonement by $s1% for $d." The priest's own bonus
// is EFFECT_0, the allies get 197874.
class spell_pri_dark_archangel : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_DARK_ARCHANGEL_BUFF, SPELL_PRIEST_ATONEMENT_EFFECT, SPELL_PRIEST_TRINITY_EFFECT });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (target == caster)
            return;

        if (target->HasAura(SPELL_PRIEST_ATONEMENT_EFFECT, caster->GetGUID()) || target->HasAura(SPELL_PRIEST_TRINITY_EFFECT, caster->GetGUID()))
            caster->CastSpell(target, SPELL_PRIEST_DARK_ARCHANGEL_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_dark_archangel::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 19236 - Desperate Prayer
// "...increases your maximum health by $s1%, decreasing by $s3% every second": EFFECT_2 ticks once a second and its
// points are that $s3.
class spell_pri_desperate_prayer : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        if (AuraEffect* maxHealth = GetEffect(EFFECT_0))
            maxHealth->ChangeAmount(std::max(maxHealth->GetAmount() - aurEff->GetAmount(), 0));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pri_desperate_prayer::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 110744 - Divine Star (Holy)
struct areatrigger_pri_divine_star : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnInitialize() override
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(at->GetSpellId(), DIFFICULTY_NONE);
        if (!spellInfo)
            return;

        if (spellInfo->GetEffects().size() <= EFFECT_1)
            return;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        _casterCurrentPosition = caster->GetPosition();

        // Note: max. distance at which the Divine Star can travel to is EFFECT_1's BasePoints yards.
        float maxTravelDistance = float(spellInfo->GetEffect(EFFECT_1).CalcValue(caster));

        Position destPos = _casterCurrentPosition;
        at->MovePositionToFirstCollision(destPos, maxTravelDistance, 0.0f);

        PathGenerator firstPath(at);
        firstPath.CalculatePath(destPos.GetPositionX(), destPos.GetPositionY(), destPos.GetPositionZ(), false);

        at->InitSplines(firstPath.GetPath());
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

    void OnUnitEnter(Unit* unit) override
    {
        HandleUnitEnterExit(unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        // Note: this ensures any unit receives a second hit if they happen to be inside the AT when Divine Star starts its return path.
        HandleUnitEnterExit(unit);
    }

    void HandleUnitEnterExit(Unit* unit)
    {
        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        if (advstd::ranges::contains(_affectedUnits, unit->GetGUID()))
            return;

        constexpr TriggerCastFlags TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS;

        if (caster->IsValidAttackTarget(unit))
            caster->CastSpell(unit, SPELL_PRIEST_DIVINE_STAR_HOLY_DAMAGE, TriggerFlags);
        else if (caster->IsValidAssistTarget(unit))
            caster->CastSpell(unit, SPELL_PRIEST_DIVINE_STAR_HOLY_HEAL, TriggerFlags);

        _affectedUnits.push_back(unit->GetGUID());
    }

    void OnDestinationReached() override
    {
        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        if (at->GetDistance(_casterCurrentPosition) > 0.05f)
        {
            _affectedUnits.clear();

            ReturnToCaster();
        }
        else
            at->Remove();
    }

    void ReturnToCaster()
    {
        _scheduler.Schedule(0ms, [this](TaskContext task)
        {
            Unit* caster = at->GetCaster();
            if (!caster)
                return;

            _casterCurrentPosition = caster->GetPosition();

            Movement::PointsArray returnSplinePoints;

            returnSplinePoints.push_back(PositionToVector3(at));
            returnSplinePoints.push_back(PositionToVector3(caster));

            at->InitSplines(returnSplinePoints);

            task.Repeat(250ms);
        });
    }

private:
    TaskScheduler _scheduler;
    Position _casterCurrentPosition;
    std::vector<ObjectGuid> _affectedUnits;
};

// 47585 - Dispersion
// "Voidform does not drain Insanity while dispersed."
// Pure Shadow (199131, Honor Talent): "...causes Voidform to not drain Insanity for an additional $219772d after
// Dispersion ends."
// Thrive in the Shadows (194024, artifact): "Dispersion heals you for $s1% of maximum health over its duration."
class spell_pri_dispersion : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_PURE_SHADOW, SPELL_PRIEST_SUSTAINED_SANITY, SPELL_PRIEST_THRIVE_IN_THE_SHADOWS })
            && ValidateSpellEffect({ { SPELL_PRIEST_VOIDFORM_BUFFS, EFFECT_1 }, { SPELL_PRIEST_THRIVE_IN_THE_SHADOWS_HEAL, EFFECT_0 } });
    }

    void HandleApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        RecalculateVoidformDrain(target);

        AuraEffect const* thriveInTheShadows = target->GetAuraEffect(SPELL_PRIEST_THRIVE_IN_THE_SHADOWS, EFFECT_0);
        if (!thriveInTheShadows)
            return;

        int32 const ticks = int32(sSpellMgr->AssertSpellInfo(SPELL_PRIEST_THRIVE_IN_THE_SHADOWS_HEAL, GetCastDifficulty())->GetMaxTicks());
        if (ticks <= 0)
            return;

        int32 const healPerTick = int32(target->CountPctFromMaxHealth(thriveInTheShadows->GetAmount())) / ticks;
        if (healPerTick > 0)
            target->CastSpell(target, SPELL_PRIEST_THRIVE_IN_THE_SHADOWS_HEAL, CastSpellExtraArgs(aurEff).AddSpellBP0(healPerTick));
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(SPELL_PRIEST_THRIVE_IN_THE_SHADOWS_HEAL, target->GetGUID());

        if (target->HasAura(SPELL_PRIEST_PURE_SHADOW))
            target->CastSpell(target, SPELL_PRIEST_SUSTAINED_SANITY, aurEff);

        RecalculateVoidformDrain(target);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pri_dispersion::HandleApply, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pri_dispersion::HandleRemove, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 64844 - Divine Hymn (heal triggered every tick by 64843)
// "Heals all party or raid members within $64844A1 yards ... Healing increased by $s2% when not in a raid."
class spell_pri_divine_hymn : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PRIEST_DIVINE_HYMN, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove_if(RaidCheck(GetCaster()));
    }

    void CalculateHealingBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        Player* caster = GetCaster()->ToPlayer();
        if (!caster)
            return;

        Group const* group = caster->GetGroup();
        if (group && group->isRaidGroup())
            return;

        AddPct(pctMod, sSpellMgr->AssertSpellInfo(SPELL_PRIEST_DIVINE_HYMN, GetCastDifficulty())->GetEffect(EFFECT_1).CalcValue(caster));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_divine_hymn::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_divine_hymn::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ALLY);
        CalcHealing += SpellCalcHealingFn(spell_pri_divine_hymn::CalculateHealingBonus);
    }
};

// 199259 - Driven to Madness (Honor Talent)
// "While Voidform is not active, being attacked will grant you ... Insanity". The Insanity is the aura's own
// SPELL_AURA_PROC_TRIGGER_SPELL (199260); the script only keeps it from firing in Voidform.
class spell_pri_driven_to_madness : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_VOIDFORM_BUFFS });
    }

    bool CheckProc(ProcEventInfo const& /*eventInfo*/) const
    {
        return !GetTarget()->HasAura(SPELL_PRIEST_VOIDFORM_BUFFS);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_driven_to_madness::CheckProc);
    }
};

// 77485 - Mastery: Echo of Light
// "Your direct healing spells heal for an additional $77485s1% over $77489d." What is left of a running Echo of
// Light is rolled into the new one.
class spell_pri_echo_of_light : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PRIEST_ECHO_OF_LIGHT_HEAL, EFFECT_0 } });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        HealInfo const* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal() || !healInfo->GetTarget())
            return false;

        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id != SPELL_PRIEST_ECHO_OF_LIGHT_HEAL;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* caster = GetTarget();
        Unit* target = eventInfo.GetHealInfo()->GetTarget();

        SpellInfo const* echoOfLight = sSpellMgr->AssertSpellInfo(SPELL_PRIEST_ECHO_OF_LIGHT_HEAL, GetCastDifficulty());
        int32 const ticks = int32(echoOfLight->GetMaxTicks());
        if (ticks <= 0 || aurEff->GetAmount() <= 0)
            return;

        int32 total = CalculatePct(int32(eventInfo.GetHealInfo()->GetHeal()), aurEff->GetAmount());
        if (AuraEffect const* running = target->GetAuraEffect(SPELL_PRIEST_ECHO_OF_LIGHT_HEAL, EFFECT_0, caster->GetGUID()))
            total += running->GetAmount() * int32(running->GetRemainingTicks());

        if (total / ticks <= 0)
            return;

        caster->CastSpell(target, SPELL_PRIEST_ECHO_OF_LIGHT_HEAL, CastSpellExtraArgs(aurEff).AddSpellBP0(total / ticks));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_echo_of_light::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_echo_of_light::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 2050 - Holy Word: Serenity
// 2060 - Heal
// 2061 - Flash Heal
// Enduring Renewal (200153): "Your single-target healing spells refresh the duration of your Renew on the target."
class spell_pri_enduring_renewal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_ENDURING_RENEWAL, SPELL_PRIEST_RENEW });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_PRIEST_ENDURING_RENEWAL);
    }

    void HandleAfterHit() const
    {
        if (Unit* target = GetHitUnit())
            if (Aura* renew = target->GetAura(SPELL_PRIEST_RENEW, GetCaster()->GetGUID()))
                renew->RefreshDuration();
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pri_enduring_renewal::HandleAfterHit);
    }
};

// 246287 - Evangelism
class spell_pri_evangelism : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PRIEST_TRINITY,
            SPELL_PRIEST_ATONEMENT_EFFECT,
            SPELL_PRIEST_TRINITY_EFFECT
        });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        Aura* atonementAura = caster->HasAura(SPELL_PRIEST_TRINITY)
            ? target->GetAura(SPELL_PRIEST_TRINITY_EFFECT, caster->GetGUID())
            : target->GetAura(SPELL_PRIEST_ATONEMENT_EFFECT, caster->GetGUID());
        if (!atonementAura)
            return;

        Milliseconds extraDuration = Seconds(GetEffectValue());

        int32 newDuration = atonementAura->GetDuration() + int32(extraDuration.count());
        atonementAura->SetMaxDuration(std::max(atonementAura->GetMaxDuration(), newDuration));
        atonementAura->SetDuration(newDuration);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_evangelism::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 47788 - Guardian Spirit
class spell_pri_guardian_spirit : public AuraScript
{
    uint32 healPct = 0;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_GUARDIAN_SPIRIT_HEAL })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_PRIEST_GUARDIAN_ANGEL, EFFECT_0 } });
    }

    bool Load() override
    {
        healPct = GetEffectInfo(EFFECT_1).CalcValue();
        return true;
    }

    static void CalculateAmount(AuraScript const&, AuraEffect const* /*aurEff*/, int32 & amount, bool & /*canBeRecalculated*/)
    {
        // Set absorbtion amount to unlimited
        amount = -1;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo const& dmgInfo, uint32 & absorbAmount)
    {
        Unit* target = GetTarget();
        if (dmgInfo.GetDamage() < target->GetHealth())
            return;

        int32 healAmount = int32(target->CountPctFromMaxHealth(healPct));
        // remove the aura now, we don't want 40% healing bonus
        Remove(AURA_REMOVE_BY_ENEMY_SPELL);
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellBP0(healAmount);
        target->CastSpell(target, SPELL_PRIEST_GUARDIAN_SPIRIT_HEAL, args);
        absorbAmount = dmgInfo.GetDamage();
    }

    // Guardian Angel (200209): "When Guardian Spirit expires without saving the target from death, reduce its
    // remaining cooldown to $s1 seconds."
    void HandleExpire(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* caster = GetCaster();
        if (!caster)
            return;

        AuraEffect const* guardianAngel = caster->GetAuraEffect(SPELL_PRIEST_GUARDIAN_ANGEL, EFFECT_0);
        if (!guardianAngel)
            return;

        SpellHistory* history = caster->GetSpellHistory();
        Milliseconds remaining = history->GetRemainingCooldown(GetSpellInfo());
        Milliseconds wanted = Seconds(guardianAngel->GetAmount());
        if (remaining > wanted)
            history->ModifyCooldown(GetSpellInfo(), wanted - remaining, true);
    }

    void Register() override
    {
        // real Guardian Spirit (47788) SCHOOL_ABSORB is at EFFECT_2, not EFFECT_1 (which is a plain DUMMY)
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pri_guardian_spirit::CalculateAmount, EFFECT_2, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pri_guardian_spirit::Absorb, EFFECT_2);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pri_guardian_spirit::HandleExpire, EFFECT_2, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 196419 - Focus in the Light (artifact)
// "While Focused Will is active, Holy Fire and Holy Word: Chastise reduce the target's movement speed by $210979s1%
// and increase your movement speed ... for $210980d."
class spell_pri_focus_in_the_light : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PRIEST_FOCUSED_WILL_BUFF,
            SPELL_PRIEST_FOCUS_IN_THE_LIGHT_SLOW,
            SPELL_PRIEST_FOCUS_IN_THE_LIGHT_SPEED,
            SPELL_PRIEST_HOLY_FIRE,
            SPELL_PRIEST_HOLY_WORD_CHASTISE
        });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !eventInfo.GetActionTarget() || !eventInfo.GetDamageInfo())
            return false;

        if (spellInfo->Id != SPELL_PRIEST_HOLY_FIRE && spellInfo->Id != SPELL_PRIEST_HOLY_WORD_CHASTISE)
            return false;

        return GetTarget()->HasAura(SPELL_PRIEST_FOCUSED_WILL_BUFF);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* priest = GetTarget();
        priest->CastSpell(eventInfo.GetActionTarget(), SPELL_PRIEST_FOCUS_IN_THE_LIGHT_SLOW, aurEff);
        priest->CastSpell(priest, SPELL_PRIEST_FOCUS_IN_THE_LIGHT_SPEED, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_focus_in_the_light::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_focus_in_the_light::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 45243 - Focused Will
// "Melee attacks against you cause you to gain Focused Will". The buff (45242) is the aura's own
// SPELL_AURA_PROC_TRIGGER_SPELL, so the engine casts it; the script only keeps the proc to melee hits.
class spell_pri_focused_will : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo)
            return false;

        if (SpellInfo const* spellInfo = damageInfo->GetSpellInfo())
            return spellInfo->DmgClass == SPELL_DAMAGE_CLASS_MELEE;

        return damageInfo->GetAttackType() == BASE_ATTACK || damageInfo->GetAttackType() == OFF_ATTACK;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_focused_will::CheckProc);
    }
};

// 120517 - Halo (Holy)
struct areatrigger_pri_halo : AreaTriggerAI
{
    areatrigger_pri_halo(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) {}

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
        {
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_PRIEST_HALO_HOLY_DAMAGE, TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS);
            else if (caster->IsValidAssistTarget(unit))
                caster->CastSpell(unit, SPELL_PRIEST_HALO_HOLY_HEAL, TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS);
        }
    }
};

// 62618 - Power Word: Barrier
// AreaTriggerId - 1489
struct areatrigger_pri_power_word_barrier : AreaTriggerAI
{
    areatrigger_pri_power_word_barrier(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) {}

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !unit)
            return;

        if (caster->IsFriendlyTo(unit))
            caster->CastSpell(unit, SPELL_PRIEST_POWER_WORD_BARRIER_BUFF, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !unit)
            return;

        if (unit->HasAura(SPELL_PRIEST_POWER_WORD_BARRIER_BUFF, caster->GetGUID()))
            unit->RemoveAurasDueToSpell(SPELL_PRIEST_POWER_WORD_BARRIER_BUFF, caster->GetGUID());
    }
};

// 585 - Smite
// 132157 - Holy Nova
// Holy Fire, Rank 2 (231687): "Smite and Holy Nova have a $s1% chance to reset the cooldown of Holy Fire" (Holy Nova
// only "if any targets are hit").
class spell_pri_holy_fire_reset : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_HOLY_FIRE }) && ValidateSpellEffect({ { SPELL_PRIEST_HOLY_FIRE_RANK_2, EFFECT_0 } });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* holyFireRank2 = caster->GetAuraEffect(SPELL_PRIEST_HOLY_FIRE_RANK_2, EFFECT_0);
        if (!holyFireRank2 || GetUnitTargetCountForEffect(EFFECT_0) <= 0)
            return;

        if (roll_chance_i(holyFireRank2->GetAmount()))
            caster->GetSpellHistory()->ResetCooldown(SPELL_PRIEST_HOLY_FIRE, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_pri_holy_fire_reset::HandleAfterCast);
    }
};

// 88625 - Holy Word: Chastise
// "Chastises the target for $s1 Holy damage and $?s200199[stuns][incapacitates] them": the spell itself is only the
// damage, the control effect is 200196 (incapacitate) or, with the Censure talent, 200200 (stun).
class spell_pri_holy_word_chastise : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_CENSURE, SPELL_PRIEST_HOLY_WORD_CHASTISE_INCAPACITATE, SPELL_PRIEST_HOLY_WORD_CHASTISE_STUN });
    }

    void HandleAfterHit() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !target->IsAlive())
            return;

        caster->CastSpell(target, caster->HasAura(SPELL_PRIEST_CENSURE) ? SPELL_PRIEST_HOLY_WORD_CHASTISE_STUN : SPELL_PRIEST_HOLY_WORD_CHASTISE_INCAPACITATE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pri_holy_word_chastise::HandleAfterHit);
    }
};

// 34861 - Holy Word: Sanctify
// "...healing up to $s2 allies within $a1 yds"
class spell_pri_holy_word_sanctify : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        int32 const maxTargets = GetEffectInfo(EFFECT_1).CalcValue(GetCaster());
        Trinity::SelectRandomInjuredTargets(targets, size_t(std::max(maxTargets, 0)), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_holy_word_sanctify::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 63733 - Serendipity ("Holy Words")
class spell_pri_holy_words : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        // The cooldown reductions are Serendipity's own effects ($s1 Heal / Flash Heal -> Serenity, $s2 Prayer of
        // Healing (and Prayer of Mending with Piety) -> Sanctify, $s3 Smite -> Chastise, $s4 Binding Heal -> Serenity
        // and Sanctify); the Holy Words themselves carry no such effect in 7.3.5.
        return ValidateSpellInfo(
        {
            SPELL_PRIEST_HEAL,
            SPELL_PRIEST_FLASH_HEAL,
            SPELL_PRIEST_PRAYER_OF_HEALING,
            SPELL_PRIEST_PRAYER_OF_MENDING,
            SPELL_PRIEST_BINDING_HEAL,
            SPELL_PRIEST_SMITE,
            SPELL_PRIEST_HOLY_WORD_CHASTISE,
            SPELL_PRIEST_HOLY_WORD_SANCTIFY,
            SPELL_PRIEST_HOLY_WORD_SERENITY
        }) && ValidateSpellEffect(
        {
            { spellInfo->Id, EFFECT_3 },
            { SPELL_PRIEST_APOTHEOSIS, EFFECT_0 },
            { SPELL_PRIEST_LIGHT_OF_THE_NAARU, EFFECT_0 }
        });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        switch (spellInfo->Id)
        {
            case SPELL_PRIEST_HEAL:
            case SPELL_PRIEST_FLASH_HEAL:
            case SPELL_PRIEST_PRAYER_OF_HEALING:
            case SPELL_PRIEST_PRAYER_OF_MENDING:
            case SPELL_PRIEST_BINDING_HEAL:
            case SPELL_PRIEST_SMITE:
                return true;
            default:
                return false;
        }
    }

    void ReduceCooldown(uint32 holyWordId, SpellEffIndex cdReductionEffIndex) const
    {
        Unit* priest = GetTarget();
        SpellInfo const* holyWord = sSpellMgr->AssertSpellInfo(holyWordId, GetCastDifficulty());

        Milliseconds cdReduction = Seconds(GetEffectInfo(cdReductionEffIndex).CalcValue(priest));

        // Light of the Naaru: "Serendipity reduces the remaining cooldown ... by an additional ${$m1/-1000} sec"
        if (AuraEffect const* lightOfTheNaaru = priest->GetAuraEffect(SPELL_PRIEST_LIGHT_OF_THE_NAARU, EFFECT_0))
            cdReduction += Milliseconds(-lightOfTheNaaru->GetAmount());

        // Apotheosis: "increasing the effects of Serendipity by $s1%"
        if (AuraEffect const* apotheosis = priest->GetAuraEffect(SPELL_PRIEST_APOTHEOSIS, EFFECT_0))
            cdReduction += Milliseconds(CalculatePct(int32(cdReduction.count()), apotheosis->GetAmount()));

        if (holyWord->ChargeCategoryId)
            priest->GetSpellHistory()->ModifyChargeRecoveryTime(holyWord->ChargeCategoryId, -cdReduction);
        else
            priest->GetSpellHistory()->ModifyCooldown(holyWord, -cdReduction, true);
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        switch (eventInfo.GetSpellInfo()->Id)
        {
            case SPELL_PRIEST_HEAL:
            case SPELL_PRIEST_FLASH_HEAL:
                ReduceCooldown(SPELL_PRIEST_HOLY_WORD_SERENITY, EFFECT_0);
                break;
            case SPELL_PRIEST_PRAYER_OF_MENDING:
                // "When you cast Prayer of Healing$?a197034[ or Prayer of Mending][]"
                if (!GetTarget()->HasAura(SPELL_PRIEST_PIETY))
                    break;
                [[fallthrough]];
            case SPELL_PRIEST_PRAYER_OF_HEALING:
                ReduceCooldown(SPELL_PRIEST_HOLY_WORD_SANCTIFY, EFFECT_1);
                break;
            case SPELL_PRIEST_SMITE:
                ReduceCooldown(SPELL_PRIEST_HOLY_WORD_CHASTISE, EFFECT_2);
                break;
            case SPELL_PRIEST_BINDING_HEAL:
                ReduceCooldown(SPELL_PRIEST_HOLY_WORD_SERENITY, EFFECT_3);
                ReduceCooldown(SPELL_PRIEST_HOLY_WORD_SANCTIFY, EFFECT_3);
                break;
            default:
                break;
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_holy_words::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_holy_words::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 205065 - Void Torrent ("Insanity does not drain during this channel")
// 219772 - Sustained Sanity (Pure Shadow: no drain for a while after Dispersion)
class spell_pri_insanity_drain_pause : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PRIEST_VOIDFORM_BUFFS, EFFECT_1 } });
    }

    void HandleChange(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        RecalculateVoidformDrain(GetTarget());
    }

    void Register() override
    {
        // Void Torrent: EFFECT_0 is the damage on the enemy, EFFECT_1 the dummy aura on the priest
        SpellEffIndex const effIndex = m_scriptSpellId == SPELL_PRIEST_VOID_TORRENT ? EFFECT_1 : EFFECT_0;

        AfterEffectApply += AuraEffectApplyFn(spell_pri_insanity_drain_pause::HandleChange, effIndex, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pri_insanity_drain_pause::HandleChange, effIndex, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 40438 - Priest Tier 6 Trinket
class spell_pri_item_t6_trinket : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_DIVINE_BLESSING, SPELL_PRIEST_DIVINE_WRATH });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = eventInfo.GetActor();
        if (eventInfo.GetSpellTypeMask() & PROC_SPELL_TYPE_HEAL)
            caster->CastSpell(nullptr, SPELL_PRIEST_DIVINE_BLESSING, true);

        if (eventInfo.GetSpellTypeMask() & PROC_SPELL_TYPE_DAMAGE)
            caster->CastSpell(nullptr, SPELL_PRIEST_DIVINE_WRATH, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pri_item_t6_trinket::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 73325 - Leap of Faith
// Body and Soul (64129): "Power Word: Shield and Leap of Faith increase your target's movement speed".
// The pull itself is 92833, cast through spell_linked_spell.
class spell_pri_leap_of_faith : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_BODY_AND_SOUL, SPELL_PRIEST_BODY_AND_SOUL_SPEED, SPELL_PRIEST_DELIVERED_FROM_EVIL })
            && ValidateSpellEffect({ { SPELL_PRIEST_TRUST_IN_THE_LIGHT, EFFECT_0 }, { SPELL_PRIEST_TRUST_IN_THE_LIGHT_HEAL, EFFECT_0 } });
    }

    void HandleScript(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (caster->HasAura(SPELL_PRIEST_BODY_AND_SOUL))
            caster->CastSpell(target, SPELL_PRIEST_BODY_AND_SOUL_SPEED, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .SetTriggeringSpell(GetSpell()));

        // Delivered from Evil (Honor Talent): "Leap of Faith removes all movement impairing effects."
        if (caster->HasAura(SPELL_PRIEST_DELIVERED_FROM_EVIL))
            target->RemoveMovementImpairingAuras(true);

        // Trust in the Light (artifact): "Leap of Faith heals the target for $s1% of maximum health over $196356d."
        if (AuraEffect const* trustInTheLight = caster->GetAuraEffect(SPELL_PRIEST_TRUST_IN_THE_LIGHT, EFFECT_0))
        {
            int32 const ticks = int32(sSpellMgr->AssertSpellInfo(SPELL_PRIEST_TRUST_IN_THE_LIGHT_HEAL, GetCastDifficulty())->GetMaxTicks());
            if (ticks > 0)
                caster->CastSpell(target, SPELL_PRIEST_TRUST_IN_THE_LIGHT_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .SetTriggeringSpell(GetSpell())
                    .AddSpellMod(SPELLVALUE_BASE_POINT0, int32(target->CountPctFromMaxHealth(trustInTheLight->GetAmount())) / ticks));
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_leap_of_faith::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 92833 - Leap of Faith
class spell_pri_leap_of_faith_effect_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_LEAP_OF_FAITH_EFFECT });
    }

    void HandleEffectDummy(SpellEffIndex /*effIndex*/) const
    {
        Position destPos = GetHitDest()->GetPosition();

        SpellCastTargets targets;
        targets.SetDst(destPos);
        targets.SetUnitTarget(GetCaster());
        GetHitUnit()->CastSpell(std::move(targets), GetEffectValue(), GetCastDifficulty());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_leap_of_faith_effect_trigger::HandleEffectDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1706 - Levitate
class spell_pri_levitate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_LEVITATE_EFFECT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PRIEST_LEVITATE_EFFECT, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_levitate::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 207946 - Light's Wrath
class spell_pri_lights_wrath : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_LIGHTS_WRATH_VISUAL }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void OnPrecast() override
    {
        Aura const* atonement = GetCaster()->GetAura(SPELL_PRIEST_ATONEMENT);
        if (!atonement)
            return;

        spell_pri_atonement const* script = atonement->GetScript<spell_pri_atonement>();
        if (!script)
            return;

        for (ObjectGuid const& atonementTarget : script->GetAtonementTargets())
        {
            if (Unit* target = ObjectAccessor::GetUnit(*GetCaster(), atonementTarget))
            {
                target->CancelSpellMissiles(SPELL_PRIEST_LIGHTS_WRATH_VISUAL, false, false);
                target->CastSpell(GetCaster(), SPELL_PRIEST_LIGHTS_WRATH_VISUAL, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
            }
        }
    }

    void CalculateDamageBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* /*victim*/, int32 const& /*damage*/, int32 const& /*flatMod*/,
        float& pctMod) const
    {
        Aura const* atonement = GetCaster()->GetAura(SPELL_PRIEST_ATONEMENT);
        if (!atonement)
            return;

        // Atonement size may have changed when missile hits, we need to take an updated count of Atonement applications.
        if (spell_pri_atonement const* script = atonement->GetScript<spell_pri_atonement>())
            AddPct(pctMod, GetEffectInfo(EFFECT_1).CalcValue(GetCaster()) * script->GetAtonementTargets().size());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_pri_lights_wrath::CalculateDamageBonus);
    }
};

// 193173 - Mania
// "You move 1% faster for every $s1 Insanity you have." The speed is 195290, a permanent SPELL_AURA_MOD_SPEED_ALWAYS.
// There is no hook on power changes, so the value follows the heartbeat and, in Voidform, the Voidform tick.
class spell_pri_mania : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PRIEST_MANIA_SPEED, EFFECT_0 } });
    }

    void HandleHeartbeat() const
    {
        UpdateSpeed(GetUnitOwner());
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        UpdateSpeed(GetTarget());
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_PRIEST_MANIA_SPEED);
    }

    void Register() override
    {
        OnHeartbeat += AuraHeartbeatFn(spell_pri_mania::HandleHeartbeat);
        AfterEffectApply += AuraEffectApplyFn(spell_pri_mania::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pri_mania::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

public:
    static void UpdateSpeed(Unit* priest)
    {
        AuraEffect const* mania = priest->GetAuraEffect(SPELL_PRIEST_MANIA, EFFECT_0);
        if (!mania)
            return;

        // Insanity is stored in hundredths
        int32 speed = 0;
        if (mania->GetAmount() > 0)
            speed = priest->GetPower(POWER_INSANITY) / 100 / mania->GetAmount();

        if (speed <= 0)
        {
            priest->RemoveAurasDueToSpell(SPELL_PRIEST_MANIA_SPEED);
            return;
        }

        if (AuraEffect* speedEffect = priest->GetAuraEffect(SPELL_PRIEST_MANIA_SPEED, EFFECT_0, priest->GetGUID()))
        {
            if (speedEffect->GetAmount() != speed)
                speedEffect->ChangeAmount(speed);
        }
        else
            priest->CastSpell(priest, SPELL_PRIEST_MANIA_SPEED, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(speed));
    }
};

// 205369 - Mind Bomb
class spell_pri_mind_bomb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_MIND_BOMB_STUN });
    }

    void RemoveEffect(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH || GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            if (Unit* caster = GetCaster())
                caster->CastSpell(GetTarget()->GetPosition(), SPELL_PRIEST_MIND_BOMB_STUN, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_pri_mind_bomb::RemoveEffect, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 15407 - Mind Flay
// Mind Sear (234702): "When Mind Flay deals damage, if the target is afflicted by your Shadow Word: Pain, it deals
// $237388s1 damage to all nearby targets." 237388 hits a single target, so it is cast on every enemy around the Mind
// Flay target. The client data has no radius for it: 8 yards is what Void Bolt's "all nearby targets" (234746) uses.
class spell_pri_mind_flay : public AuraScript
{
    static constexpr float MindSearRadius = 8.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_MIND_SEAR, SPELL_PRIEST_MIND_SEAR_DAMAGE, SPELL_PRIEST_SHADOW_WORD_PAIN });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !caster->HasAura(SPELL_PRIEST_MIND_SEAR) || !target->HasAura(SPELL_PRIEST_SHADOW_WORD_PAIN, caster->GetGUID()))
            return;

        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck checker(target, caster, MindSearRadius);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(target, enemies, checker);
        Cell::VisitAllObjects(target, searcher, MindSearRadius);

        for (Unit* enemy : enemies)
            if (enemy != target && caster->IsValidAttackTarget(enemy))
                caster->CastSpell(enemy, SPELL_PRIEST_MIND_SEAR_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pri_mind_flay::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 237388 - Mind Flay (Mind Sear damage)
// "Generates ${$208232m1/100} Insanity per target hit."
class spell_pri_mind_sear_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_MIND_SEAR_INSANITY });
    }

    void HandleAfterHit() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_PRIEST_MIND_SEAR_INSANITY, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pri_mind_sear_damage::HandleAfterHit);
    }
};

// 33206 - Pain Suppression
// Tyranny of Pain (238099, artifact): "Pain Suppression also heals the target for $s1% of damage taken during Pain
// Suppression."
class spell_pri_pain_suppression : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_TYRANNY_OF_PAIN, SPELL_PRIEST_TYRANNY_OF_PAIN_HEAL });
    }

    void HandleProc(ProcEventInfo const& eventInfo)
    {
        if (DamageInfo const* damageInfo = eventInfo.GetDamageInfo())
            _damageTaken += damageInfo->GetDamage();
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        if (!caster || !_damageTaken || !GetTarget()->IsAlive())
            return;

        AuraEffect const* tyrannyOfPain = caster->GetAuraEffect(SPELL_PRIEST_TYRANNY_OF_PAIN, EFFECT_0);
        if (!tyrannyOfPain)
            return;

        int32 const heal = int32(CalculatePct(_damageTaken, tyrannyOfPain->GetAmount()));
        if (heal > 0)
            caster->CastSpell(GetTarget(), SPELL_PRIEST_TYRANNY_OF_PAIN_HEAL, CastSpellExtraArgs(aurEff).AddSpellBP0(heal));
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_pri_pain_suppression::HandleProc);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pri_pain_suppression::HandleRemove,
            EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, AURA_EFFECT_HANDLE_REAL);
    }

    uint64 _damageTaken = 0;
};

// 47540 - Penance
class spell_pri_penance : public SpellScript
{
public:
    spell_pri_penance(uint32 damageSpellId, uint32 healingSpellId) : _damageSpellId(damageSpellId), _healingSpellId(healingSpellId)
    {
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _damageSpellId, _healingSpellId, SPELL_PRIEST_THE_PENITENT_AURA });
    }

    SpellCastResult CheckCast() const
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
            // The Penitent (200347): "Penance may be cast on a friendly target"; without it Penance only damages.
            else if (!caster->HasAura(SPELL_PRIEST_THE_PENITENT_AURA))
                return SPELL_FAILED_BAD_TARGETS;
        }

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();

        if (Unit* target = GetHitUnit())
        {
            if (caster->IsFriendlyTo(target))
                caster->CastSpell(target, _healingSpellId, CastSpellExtraArgs(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD)
                    .SetTriggeringSpell(GetSpell()));
            else
                caster->CastSpell(target, _damageSpellId, CastSpellExtraArgs(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD)
                    .SetTriggeringSpell(GetSpell()));
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_pri_penance::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_pri_penance::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

private:
    uint32 _damageSpellId;
    uint32 _healingSpellId;
};

// 47758 - Penance (Channel Damage), 47757 - Penance (Channel Healing)
class spell_pri_penance_or_dark_reprimand_channeled : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_POWER_OF_THE_DARK_SIDE });
    }

    void HandleOnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            caster->RemoveAura(SPELL_PRIEST_POWER_OF_THE_DARK_SIDE);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_pri_penance_or_dark_reprimand_channeled::HandleOnRemove,
            EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 114239 - Phantasm
class spell_pri_phantasm : public SpellScript
{
    void HandleEffectHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->RemoveMovementImpairingAuras(false);
    }

    void Register() override
    {
        // real Phantasm (114239) EFFECT_0 is SPELL_EFFECT_APPLY_AURA, not DUMMY
        OnEffectHit += SpellEffectFn(spell_pri_phantasm::HandleEffectHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 123050 - Mana Leech (Passive for Mindbender)
class spell_pri_power_leech_passive : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect
        ({
            { SPELL_PRIEST_POWER_LEECH_MINDBENDER_INSANITY, EFFECT_0 },
            { SPELL_PRIEST_POWER_LEECH_MINDBENDER_MANA, EFFECT_0 }
        });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetDamageInfo() != nullptr;
    }

    void HandleOnProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/) const
    {
        Unit* target = GetTarget();
        Player* summoner = Object::ToPlayer(target->GetOwner());
        if (!summoner)
            return;

        // Shadow (200174): "Generates $s3 Insanity each time the Mindbender attacks", 200010 energizes exactly that.
        if (summoner->GetPrimarySpecialization() == ChrSpecialization::PriestShadow)
        {
            target->CastSpell(summoner, SPELL_PRIEST_POWER_LEECH_MINDBENDER_INSANITY, aurEff);
            return;
        }

        // Discipline (123040): "You regenerate ${$123051m1/100}.2% of maximum mana each time the Mindbender attacks".
        // 123051 is an energize-percent effect whose points are hundredths of a percent, so it cannot be cast as is.
        SpellInfo const* manaLeech = sSpellMgr->AssertSpellInfo(SPELL_PRIEST_POWER_LEECH_MINDBENDER_MANA, GetCastDifficulty());
        float pct = float(manaLeech->GetEffect(EFFECT_0).CalcValue(target)) / 100.0f;
        int32 mana = int32(CalculatePct(float(summoner->GetMaxPower(POWER_MANA)), pct));
        if (mana > 0)
            target->EnergizeBySpell(summoner, manaLeech, mana, POWER_MANA);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_power_leech_passive::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_power_leech_passive::HandleOnProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 198069 - Power of the Dark Side
class spell_pri_power_of_the_dark_side : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_POWER_OF_THE_DARK_SIDE_TINT });
    }

    void HandleOnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_PRIEST_POWER_OF_THE_DARK_SIDE_TINT, true);
    }

    void HandleOnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            caster->RemoveAura(SPELL_PRIEST_POWER_OF_THE_DARK_SIDE_TINT);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_pri_power_of_the_dark_side::HandleOnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_pri_power_of_the_dark_side::HandleOnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 47666 - Penance (Damage)
class spell_pri_power_of_the_dark_side_damage_bonus : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_POWER_OF_THE_DARK_SIDE });
    }

    void CalculateDamageBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect* powerOfTheDarkSide = GetCaster()->GetAuraEffect(SPELL_PRIEST_POWER_OF_THE_DARK_SIDE, EFFECT_0))
            AddPct(pctMod, powerOfTheDarkSide->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_pri_power_of_the_dark_side_damage_bonus::CalculateDamageBonus);
    }
};

// 47750 - Penance (Healing)
class spell_pri_power_of_the_dark_side_healing_bonus : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_POWER_OF_THE_DARK_SIDE });
    }

    void CalculateHealingBonus(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect* powerOfTheDarkSide = GetCaster()->GetAuraEffect(SPELL_PRIEST_POWER_OF_THE_DARK_SIDE, EFFECT_0))
            AddPct(pctMod, powerOfTheDarkSide->GetAmount());
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_pri_power_of_the_dark_side_healing_bonus::CalculateHealingBonus);
    }
};

// 194509 - Power Word: Radiance
class spell_pri_power_word_radiance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_ATONEMENT_EFFECT });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* explTarget = GetExplTargetUnit();

        // we must add one since explicit target is always chosen.
        uint32 maxTargets = GetEffectInfo(EFFECT_2).CalcValue(GetCaster()) + 1;

        if (targets.size() > maxTargets)
        {
            // priority is: a) no Atonement b) injured c) anything else (excluding explicit target which is always added).
            targets.sort([this, explTarget](WorldObject* lhs, WorldObject* rhs)
            {
                if (lhs == explTarget) // explTarget > anything: always true
                    return true;
                if (rhs == explTarget) // anything > explTarget: always false
                    return false;

                return MakeSortTuple(lhs) > MakeSortTuple(rhs);
            });

            targets.resize(maxTargets);
        }

        for (WorldObject* target : targets)
        {
            if (target == explTarget)
                continue;

            _visualTargets.push_back(target->GetGUID());
        }
    }

    void HandleEffectHitTarget(SpellEffIndex /*effIndex*/) const
    {
        for (ObjectGuid const& guid : _visualTargets)
            if (Unit* target = ObjectAccessor::GetUnit(*GetHitUnit(), guid))
                GetHitUnit()->SendPlaySpellVisual(target, SPELL_VISUAL_PRIEST_POWER_WORD_RADIANCE, 0, 0, 70.0f);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_power_word_radiance::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_pri_power_word_radiance::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

private:
    std::tuple<bool, bool> MakeSortTuple(WorldObject* obj) const
    {
        return std::make_tuple(IsUnitWithNoAtonement(obj), IsUnitInjured(obj));
    }

    // Returns true if obj is a unit but has no atonement
    bool IsUnitWithNoAtonement(WorldObject* obj) const
    {
        Unit* unit = obj->ToUnit();
        return unit && !unit->HasAura(SPELL_PRIEST_ATONEMENT_EFFECT, GetCaster()->GetGUID());
    }

    // Returns true if obj is a unit and is injured
    static bool IsUnitInjured(WorldObject* obj)
    {
        Unit* unit = obj->ToUnit();
        return unit && !unit->IsFullHealth();
    }

    std::vector<ObjectGuid> _visualTargets;
};

// 17 - Power Word: Shield
class spell_pri_power_word_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PRIEST_BODY_AND_SOUL,
            SPELL_PRIEST_BODY_AND_SOUL_SPEED,
            SPELL_PRIEST_STRENGTH_OF_SOUL,
            SPELL_PRIEST_STRENGTH_OF_SOUL_EFFECT,
            SPELL_PRIEST_STRENGTH_OF_SOUL_HEAL,
            SPELL_PRIEST_SHIELD_DISCIPLINE,
            SPELL_PRIEST_SHIELD_DISCIPLINE_EFFECT,
            SPELL_PRIEST_SHIELD_OF_FAITH,
            SPELL_PRIEST_SHARE_IN_THE_LIGHT,
            SPELL_PRIEST_SHARE_IN_THE_LIGHT_SHIELD,
            SPELL_PRIEST_VOID_SHIELD,
            SPELL_PRIEST_VOID_SHIELD_EFFECT
        });
    }

    // Client formula of the tooltip: $shield=${(($SP*5.5)+$m1)*(1+$@versadmg)}
    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;

        if (Unit* caster = GetCaster())
        {
            float modifiedAmount = float(caster->SpellBaseDamageBonusDone(GetSpellInfo()->GetSchoolMask())) * 5.5f + float(amount);

            if (Player* player = caster->ToPlayer())
                AddPct(modifiedAmount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE));

            // Shield of Faith (artifact): "Increases damage absorbed by Power Word: Shield by $s1%."
            if (AuraEffect const* shieldOfFaith = caster->GetAuraEffect(SPELL_PRIEST_SHIELD_OF_FAITH, EFFECT_0))
                AddPct(modifiedAmount, shieldOfFaith->GetAmount());

            amount = int32(modifiedAmount);
        }
    }

    void HandleOnApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (caster == GetTarget())
        {
            // Void Shield (Honor Talent): "After casting Power Word: Shield on yourself, all damage you deal heals you"
            if (caster->HasAura(SPELL_PRIEST_VOID_SHIELD))
                caster->CastSpell(caster, SPELL_PRIEST_VOID_SHIELD_EFFECT, aurEff);
        }
        // Share in the Light (artifact): "Casting Power Word: Shield on a target other than yourself also shields you
        // for $s1% as much."
        else if (AuraEffect const* shareInTheLight = caster->GetAuraEffect(SPELL_PRIEST_SHARE_IN_THE_LIGHT, EFFECT_0))
        {
            int32 const shield = CalculatePct(aurEff->GetAmount(), shareInTheLight->GetAmount());
            if (shield > 0)
                caster->CastSpell(caster, SPELL_PRIEST_SHARE_IN_THE_LIGHT_SHIELD, CastSpellExtraArgs(aurEff).AddSpellBP0(shield));
        }

        // Body and Soul (64129): "Power Word: Shield ... increase your target's movement speed"
        if (caster->HasAura(SPELL_PRIEST_BODY_AND_SOUL))
            caster->CastSpell(GetTarget(), SPELL_PRIEST_BODY_AND_SOUL_SPEED, aurEff);

        // Strength of Soul (Honor Talent): "instantly heals targets for $197470s1 and reduces all Physical damage
        // taken by $197548s1% while the shield persists"
        if (caster->HasAura(SPELL_PRIEST_STRENGTH_OF_SOUL))
        {
            caster->CastSpell(GetTarget(), SPELL_PRIEST_STRENGTH_OF_SOUL_HEAL, aurEff);
            caster->CastSpell(GetTarget(), SPELL_PRIEST_STRENGTH_OF_SOUL_EFFECT, aurEff);
        }
    }

    void HandleOnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAura(SPELL_PRIEST_STRENGTH_OF_SOUL_EFFECT, GetCasterGUID());

        // Note: Shield Discipline talent.
        if (Unit* caster = GetCaster())
            if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_ENEMY_SPELL && caster->HasAura(SPELL_PRIEST_SHIELD_DISCIPLINE))
                caster->CastSpell(caster, SPELL_PRIEST_SHIELD_DISCIPLINE_EFFECT, aurEff);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pri_power_word_shield::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        AfterEffectApply += AuraEffectApplyFn(spell_pri_power_word_shield::HandleOnApply,
            EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pri_power_word_shield::HandleOnRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// spell_pri_divine_aegis removed - bound to spell 47515, which doesn't exist in 7.3.5.26972's
// client data under any id or name. Divine Aegis (Cata/MoP/WoD heal-crit shield proc) was
// removed from the game in Legion's Discipline Priest redesign in favor of Atonement. See
// ARGUSCORE_FIXES.md.

// 129250 - Power Word: Solace
class spell_pri_power_word_solace : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_POWER_WORD_SOLACE_ENERGIZE });
    }

    void RestoreMana(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_PRIEST_POWER_WORD_SOLACE_ENERGIZE,
            CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetTriggeringSpell(GetSpell())
                .AddSpellMod(SPELLVALUE_BASE_POINT0, GetEffectValue() / 100));
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_pri_power_word_solace::RestoreMana, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 596 - Prayer of Healing
// "...heals the target and the ${$s3-1} nearest allies within $A2 yards"
class spell_pri_prayer_of_healing : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* explicitTarget = GetExplTargetUnit();
        if (!explicitTarget)
            return;

        size_t const maxTargets = size_t(std::max(GetEffectInfo(EFFECT_2).CalcValue(GetCaster()), 1));

        targets.remove(explicitTarget);
        targets.sort(Trinity::ObjectDistanceOrderPred(explicitTarget));
        if (targets.size() > maxTargets - 1)
            targets.resize(maxTargets - 1);

        targets.push_front(explicitTarget);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_prayer_of_healing::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// Base class used by various Prayer of Mending spells
class spell_pri_prayer_of_mending_SpellScriptBase : public SpellScript
{
public:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PRIEST_PRAYER_OF_MENDING_HEAL,
            SPELL_PRIEST_PRAYER_OF_MENDING_AURA,
            SPELL_PRIEST_HOLY_MENDING,
            SPELL_PRIEST_HOLY_MENDING_HEAL,
            SPELL_PRIEST_RENEW
        }) && ValidateSpellEffect({ { SPELL_PRIEST_PRAYER_OF_MENDING_HEAL, EFFECT_0 } });
    }

    bool Load() override
    {
        _spellInfoHeal = sSpellMgr->AssertSpellInfo(SPELL_PRIEST_PRAYER_OF_MENDING_HEAL, DIFFICULTY_NONE);
        return true;
    }

    void CastPrayerOfMendingAura(Unit* caster, Unit* target, Unit* visualSender, uint8 stack, bool firstCast) const
    {
        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_FULL_MASK;
        args.AddSpellMod(SPELLVALUE_AURA_STACK, stack);

        // Note: this line's purpose is to show the correct amount in Points field in SMSG_AURA_UPDATE.
        SpellEffectInfo const* healEffectDummy = &_spellInfoHeal->GetEffect(EFFECT_0);
        uint32 basePoints = caster->SpellHealingBonusDone(target, _spellInfoHeal, healEffectDummy->CalcValue(caster), HEAL, *healEffectDummy);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, basePoints);

        // Note: Focused Mending talent.
        args.SetCustomArg(firstCast);

        caster->CastSpell(target, SPELL_PRIEST_PRAYER_OF_MENDING_AURA, args);

        // Note: the visualSender is the priest if it is first cast or the aura holder when the aura triggers.
        visualSender->SendPlaySpellVisual(target, SPELL_VISUAL_PRIEST_PRAYER_OF_MENDING, 0, 0, 40.0f);

        // Holy Mending (196779, artifact): "When Prayer of Mending jumps to a target affected by your Renew, that target
        // is instantly healed for $196781s1."
        if (!firstCast && caster->HasAura(SPELL_PRIEST_HOLY_MENDING) && target->HasAura(SPELL_PRIEST_RENEW, caster->GetGUID()))
            caster->CastSpell(target, SPELL_PRIEST_HOLY_MENDING_HEAL, TRIGGERED_FULL_MASK);
    }

protected:
    SpellInfo const* _spellInfoHeal = nullptr;
};

// 33076 - Prayer of Mending (Dummy)
class spell_pri_prayer_of_mending_dummy : public spell_pri_prayer_of_mending_SpellScriptBase
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PRIEST_PRAYER_OF_MENDING_AURA
        });
    }

    void HandleEffectDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        // Note: we need to increase BasePoints by 1 since it's 4 as default. Also HACKFIX, we shouldn't reduce it by 1 if the target has the aura already.
        uint8 stackAmount = target->HasAura(SPELL_PRIEST_PRAYER_OF_MENDING_AURA, caster->GetGUID()) ? GetEffectValue() : GetEffectValue() + 1;

        CastPrayerOfMendingAura(caster, target, caster, stackAmount, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_prayer_of_mending_dummy::HandleEffectDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 41635 - Prayer of Mending (Aura)
class spell_pri_prayer_of_mending_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_PRAYER_OF_MENDING_HEAL, SPELL_PRIEST_PRAYER_OF_MENDING_JUMP })
            && ValidateSpellEffect({ { SPELL_PRIEST_SAY_YOUR_PRAYERS, EFFECT_0 } });
    }

    void HandleHeal(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
    {
        // Note: caster is the priest who cast the spell and target is current holder of the aura.
        Unit* target = GetTarget();

        if (Unit* caster = GetCaster())
        {
            CastSpellExtraArgs args(aurEff);
            args.SetCustomArg(_isEmpoweredByFocusedMending);

            caster->CastSpell(target, SPELL_PRIEST_PRAYER_OF_MENDING_HEAL, args);

            // Note: jump is only executed if higher than 1 stack.
            int32 stackAmount = GetStackAmount();
            if (stackAmount > 1)
            {
                args.OriginalCaster = caster->GetGUID();

                int32 newStackAmount = stackAmount - 1;
                if (AuraEffect* sayYourPrayers = caster->GetAuraEffect(SPELL_PRIEST_SAY_YOUR_PRAYERS, EFFECT_0))
                    if (roll_chance_i(sayYourPrayers->GetAmount()))
                        ++newStackAmount;

                args.AddSpellMod(SPELLVALUE_BASE_POINT0, newStackAmount);

                target->CastSpell(target, SPELL_PRIEST_PRAYER_OF_MENDING_JUMP, args);
            }

            Remove();
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pri_prayer_of_mending_aura::HandleHeal, EFFECT_0, SPELL_AURA_DUMMY);
    }

public:
    void SetEmpoweredByFocusedMending(bool isEmpowered)
    {
        _isEmpoweredByFocusedMending = isEmpowered;
    }

private:
    bool _isEmpoweredByFocusedMending = false;
};

class spell_pri_prayer_of_mending : public SpellScript
{
    void HandleEffectDummy(SpellEffIndex /*effIndex*/) const
    {
        Aura* aura = GetHitAura();
        if (!aura)
            return;

        spell_pri_prayer_of_mending_aura* script = aura->GetScript<spell_pri_prayer_of_mending_aura>();
        if (!script)
            return;

        if (bool const* isEmpoweredByFocusedMending = std::any_cast<bool>(&GetSpell()->m_customArg))
            script->SetEmpoweredByFocusedMending(isEmpoweredByFocusedMending);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_prayer_of_mending::HandleEffectDummy, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 155793 - Prayer of Mending (Jump)
class spell_pri_prayer_of_mending_jump : public spell_pri_prayer_of_mending_SpellScriptBase
{
    static void FilterTargets(SpellScript const&, std::list<WorldObject*>& targets)
    {
        Trinity::SelectRandomInjuredTargets(targets, 1, true);
    }

    void HandleJump(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* origCaster = GetOriginalCaster())
            CastPrayerOfMendingAura(origCaster, GetHitUnit(), GetCaster(), GetEffectValue(), false);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_prayer_of_mending_jump::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnEffectHitTarget += SpellEffectFn(spell_pri_prayer_of_mending_jump::HandleJump, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 47540 - Penance
// Purge the Wicked (204197): "Spreads to an additional nearby enemy when you cast Penance on the target."
class spell_pri_purge_the_wicked : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_PURGE_THE_WICKED_PERIODIC, SPELL_PRIEST_PURGE_THE_WICKED_DUMMY });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        if (target->HasAura(SPELL_PRIEST_PURGE_THE_WICKED_PERIODIC, caster->GetGUID()))
            caster->CastSpell(target, SPELL_PRIEST_PURGE_THE_WICKED_DUMMY, CastSpellExtraArgs(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS)
                .SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_purge_the_wicked::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 204215 - Purge the Wicked (spread)
class spell_pri_purge_the_wicked_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_PURGE_THE_WICKED_PERIODIC });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* caster = GetCaster();
        Unit* explTarget = GetExplTargetUnit();

        // not the Penance target itself, and nothing that the new periodic damage would break out of crowd control
        targets.remove_if([explTarget](WorldObject* object) -> bool
        {
            Unit* target = object->ToUnit();
            return !target || target == explTarget || target->HasBreakableByDamageCrowdControlAura();
        });

        if (targets.empty())
            return;

        // one additional enemy: first one that does not have Purge the Wicked yet, then the nearest
        WorldObject const* center = explTarget ? static_cast<WorldObject const*>(explTarget) : caster;
        targets.sort([caster, center](WorldObject const* lhs, WorldObject const* rhs)
        {
            bool lhsHasAura = lhs->ToUnit()->HasAura(SPELL_PRIEST_PURGE_THE_WICKED_PERIODIC, caster->GetGUID());
            bool rhsHasAura = rhs->ToUnit()->HasAura(SPELL_PRIEST_PURGE_THE_WICKED_PERIODIC, caster->GetGUID());
            if (lhsHasAura != rhsHasAura)
                return !lhsHasAura;

            return center->GetExactDistSq(lhs) < center->GetExactDistSq(rhs);
        });

        targets.resize(1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_PRIEST_PURGE_THE_WICKED_PERIODIC,
            CastSpellExtraArgs(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_purge_the_wicked_dummy::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_pri_purge_the_wicked_dummy::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 139 - Renew
// EFFECT_2 (damage taken reduced) belongs to the Perseverance talent (235189): "When you cast Renew on yourself, it
// reduces all damage you take by $193065s2%". Without the talent, or on anyone else, Renew must not reduce damage.
class spell_pri_renew : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_PERSEVERANCE }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/) const
    {
        Unit const* caster = GetCaster();
        if (!caster || caster != GetUnitOwner() || !caster->HasAura(SPELL_PRIEST_PERSEVERANCE))
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pri_renew::CalculateAmount, EFFECT_2, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN);
    }
};

// 208771 - Sanctuary (Absorb)
class spell_pri_sanctuary_absorb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SANCTUARY_AURA });
    }

    void CalcAbsorbAmount(AuraEffect const* /*aurEff*/, DamageInfo& dmgInfo, uint32& /*absorbAmount*/)
    {
        PreventDefaultAction();

        Unit const* attacker = dmgInfo.GetAttacker();
        if (!attacker)
            return;

        AuraEffect* amountHolderEffect = attacker->GetAuraEffect(SPELL_PRIEST_SANCTUARY_AURA, EFFECT_0, GetCasterGUID());
        if (!amountHolderEffect)
            return;

        if (dmgInfo.GetDamage() >= uint32(amountHolderEffect->GetAmount()))
        {
            amountHolderEffect->GetBase()->Remove(AURA_REMOVE_BY_ENEMY_SPELL);
            dmgInfo.AbsorbDamage(amountHolderEffect->GetAmount());
        }
        else
        {
            amountHolderEffect->ChangeAmount(amountHolderEffect->GetAmount() - int32(dmgInfo.GetDamage()));
            dmgInfo.AbsorbDamage(dmgInfo.GetDamage());
        }
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pri_sanctuary_absorb::CalcAbsorbAmount, EFFECT_0);
    }
};

// Smite - 585
class spell_pri_sanctuary_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SANCTUARY, SPELL_PRIEST_SANCTUARY_AURA, SPELL_PRIEST_SANCTUARY_ABSORB });
    }

    void HandleEffectHit(SpellEffIndex /*effIndex*/) const
    {
        Player* caster = Object::ToPlayer(GetCaster());
        if (!caster)
            return;

        if (AuraEffect const* sanctuaryEffect = caster->GetAuraEffect(SPELL_PRIEST_SANCTUARY, EFFECT_0))
        {
            if (Unit* target = GetHitUnit())
            {
                float absorbAmount = CalculatePct<float, float>(caster->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW), sanctuaryEffect->GetAmount());
                AddPct(absorbAmount, caster->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE));

                caster->CastSpell(caster, SPELL_PRIEST_SANCTUARY_ABSORB, CastSpellExtraArgs()
                    .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
                    .SetTriggeringSpell(GetSpell()));

                caster->CastSpell(target, SPELL_PRIEST_SANCTUARY_AURA, CastSpellExtraArgs()
                    .AddSpellMod(SPELLVALUE_BASE_POINT0, absorbAmount)
                    .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
                    .SetTriggeringSpell(GetSpell()));
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_sanctuary_trigger::HandleEffectHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 215768 - Searing Light (Honor Talent)
// "When you deal damage with Smite the cooldown of your Penance is reduced by ${($m1/1000)*-1)} sec." The Smite damage
// bonus is the aura's own EFFECT_1.
class spell_pri_searing_light : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SMITE, SPELL_PRIEST_PENANCE });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return spellInfo && spellInfo->Id == SPELL_PRIEST_SMITE && damageInfo && damageInfo->GetDamage();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_PRIEST_PENANCE, Milliseconds(aurEff->GetAmount()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_searing_light::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_searing_light::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 198074 - Sins of the Many
class spell_pri_sins_of_the_many : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SINS_OF_THE_MANY, SPELL_PRIEST_ATONEMENT });
    }

    void HandleOnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        // the stacks follow the number of Atonements, which the Atonement script counts
        if (Aura const* atonement = GetTarget()->GetAura(SPELL_PRIEST_ATONEMENT))
            if (spell_pri_atonement const* script = atonement->GetScript<spell_pri_atonement>())
                script->UpdateSinsOfTheManyValue();
    }

    void HandleOnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_PRIEST_SINS_OF_THE_MANY);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pri_sins_of_the_many::HandleOnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pri_sins_of_the_many::HandleOnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 20711 - Spirit of Redemption
class spell_pri_spirit_of_redemption : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SPIRIT_OF_REDEMPTION, SPELL_PRIEST_SPIRIT_OF_THE_REDEEMER });
    }

    void HandleAbsorb(AuraEffect* aurEff, DamageInfo& dmgInfo, uint32& /*absorbAmount*/)
    {
        Unit* target = GetTarget();

        // Spirit of the Redeemer (Honor Talent): "...you will no longer enter Spirit of Redemption upon dying."
        if (target->HasAura(SPELL_PRIEST_SPIRIT_OF_THE_REDEEMER))
        {
            PreventDefaultAction();
            return;
        }

        if (dmgInfo.GetDamage() >= target->GetHealth())
        {
            target->CastSpell(target, SPELL_PRIEST_SPIRIT_OF_REDEMPTION, aurEff);
            target->SetFullHealth();
            return;
        }

        PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_pri_spirit_of_redemption::HandleAbsorb, EFFECT_0);
    }
};

// 204065 - Shadow Covenant
// "...heal the target and ${$s3-1} injured allies within $A2 yds for $s2, but leaves a shell on them that absorbs
// the next ${$m2*$219518m1/100} healing they receive"
class spell_pri_shadow_covenant : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SHADOW_COVENANT_SHELL })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 }, { SPELL_PRIEST_SHADOW_COVENANT_SHELL_PCT, EFFECT_0 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        int32 const maxTargets = GetEffectInfo(EFFECT_2).CalcValue(GetCaster()) - 1;
        Unit* explicitTarget = GetExplTargetUnit();

        targets.remove(explicitTarget);
        Trinity::SelectRandomInjuredTargets(targets, size_t(std::max(maxTargets, 0)), true);

        if (explicitTarget)
            targets.push_front(explicitTarget);
    }

    void HandleAfterHit() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || GetHitHeal() <= 0)
            return;

        int32 pct = sSpellMgr->AssertSpellInfo(SPELL_PRIEST_SHADOW_COVENANT_SHELL_PCT, GetCastDifficulty())->GetEffect(EFFECT_0).CalcValue(caster);
        if (AuraEffect const* shellPct = caster->GetAuraEffect(SPELL_PRIEST_SHADOW_COVENANT_SHELL_PCT, EFFECT_0))
            pct = shellPct->GetAmount();

        int32 const shell = CalculatePct(GetHitHeal(), pct);
        if (shell > 0)
            caster->CastSpell(target, SPELL_PRIEST_SHADOW_COVENANT_SHELL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .SetTriggeringSpell(GetSpell())
                .AddSpellMod(SPELLVALUE_BASE_POINT0, shell));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_shadow_covenant::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
        AfterHit += SpellHitFn(spell_pri_shadow_covenant::HandleAfterHit);
    }
};

// 186263 - Shadow Mend
class spell_pri_shadow_mend : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PRIEST_ATONEMENT,
            SPELL_PRIEST_ATONEMENT_EFFECT,
            SPELL_PRIEST_TRINITY,
            SPELL_PRIEST_MASOCHISM_TALENT,
            SPELL_PRIEST_MASOCHISM_PERIODIC_HEAL,
            SPELL_PRIEST_SHADOW_MEND_PERIODIC_DUMMY,
            SPELL_PRIEST_TAMING_THE_SHADOWS
        });
    }

    void HandleEffectHit() const
    {
        if (Unit* target = GetHitUnit())
        {
            Unit* caster = GetCaster();

            int32 periodicAmount = GetHitHeal() / 20;
            int32 damageForAuraRemoveAmount = periodicAmount * 10;

            // Handle Masochism talent
            if (caster->HasAura(SPELL_PRIEST_MASOCHISM_TALENT) && caster->GetGUID() == target->GetGUID())
                caster->CastSpell(caster, SPELL_PRIEST_MASOCHISM_PERIODIC_HEAL, CastSpellExtraArgs(GetSpell())
                    .AddSpellMod(SPELLVALUE_BASE_POINT0, periodicAmount));
            else if (target->IsInCombat() && periodicAmount)
            {
                // Taming the Shadows (artifact): "Shadow Mend has a $s1% chance to deal no damage."
                if (AuraEffect const* tamingTheShadows = caster->GetAuraEffect(SPELL_PRIEST_TAMING_THE_SHADOWS, EFFECT_0))
                    if (roll_chance_i(tamingTheShadows->GetAmount()))
                        return;

                CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
                args.SetTriggeringSpell(GetSpell());
                args.AddSpellMod(SPELLVALUE_BASE_POINT0, periodicAmount);
                args.AddSpellMod(SPELLVALUE_BASE_POINT1, damageForAuraRemoveAmount);
                caster->CastSpell(target, SPELL_PRIEST_SHADOW_MEND_PERIODIC_DUMMY, args);
            }
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pri_shadow_mend::HandleEffectHit);
    }
};

// 187464 - Shadow Mend (Damage)
class spell_pri_shadow_mend_periodic_damage : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SHADOW_MEND_DAMAGE });
    }

    void HandleDummyTick(AuraEffect const* aurEff)
    {
        // "...until they have taken ${$m1/2} total damage from all sources, or leave combat."
        if (!GetTarget()->IsInCombat())
        {
            Remove();
            return;
        }

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetOriginalCaster(GetCasterGUID());
        args.SetTriggeringAura(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, aurEff->GetAmount());
        GetTarget()->CastSpell(GetTarget(), SPELL_PRIEST_SHADOW_MEND_DAMAGE, args);
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetDamageInfo() != nullptr;
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo const& eventInfo)
    {
        int32 newAmount = aurEff->GetAmount() - eventInfo.GetDamageInfo()->GetDamage();

        aurEff->ChangeAmount(newAmount);
        if (newAmount < 0)
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pri_shadow_mend_periodic_damage::HandleDummyTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        DoCheckProc += AuraCheckProcFn(spell_pri_shadow_mend_periodic_damage::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_shadow_mend_periodic_damage::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 32379 - Shadow Word: Death
// 199911 - Shadow Word: Death (Reaper of Souls)
// "Generates $s3 Insanity, or $/100;190714s1 Insanity if the target dies"; with Reaper of Souls it "always generates
// Insanity as though it killed the target". EFFECT_1 is only the health threshold of the tooltip and EFFECT_2 the
// Insanity amount (in whole points), neither is a damage bonus.
class spell_pri_shadow_word_death : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PRIEST_SHADOW_WORD_DEATH_ENERGIZE_KILL,
            SPELL_PRIEST_REAPER_OF_SOULS,
            SPELL_PRIEST_LAST_WORD,
            SPELL_PRIEST_LAST_WORD_SILENCE
        });
    }

    void HandleInsanity() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        SpellInfo const* spellInfo = GetSpellInfo();
        bool const hasNormalGain = spellInfo->GetEffects().size() > EFFECT_2 && spellInfo->GetEffect(EFFECT_2).IsEffect(SPELL_EFFECT_DUMMY);

        if (!target->IsAlive() || !hasNormalGain || caster->HasAura(SPELL_PRIEST_REAPER_OF_SOULS))
            caster->CastSpell(caster, SPELL_PRIEST_SHADOW_WORD_DEATH_ENERGIZE_KILL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .SetTriggeringSpell(GetSpell()));
        else
            caster->EnergizeBySpell(caster, spellInfo, spellInfo->GetEffect(EFFECT_2).CalcValue(caster) * 100, POWER_INSANITY);

        // Last Word (Honor Talent): "Your Shadow Word: Death also silences the target for $199683d."
        if (target->IsAlive() && caster->HasAura(SPELL_PRIEST_LAST_WORD))
            caster->CastSpell(target, SPELL_PRIEST_LAST_WORD_SILENCE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_pri_shadow_word_death::HandleInsanity);
    }
};

// 78203 - Shadowy Apparitions
// Shadow Word: Pain crits have a chance to spawn a homing missile that deals damage to its target.
class spell_pri_shadowy_apparitions : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SHADOWY_APPARITION_MISSILE, SPELL_PRIEST_SHADOW_WORD_PAIN });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_PRIEST_SHADOW_WORD_PAIN
            && (eventInfo.GetHitMask() & PROC_HIT_CRITICAL);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* target = GetTarget();
        Unit* actionTarget = eventInfo.GetActionTarget();
        if (!target || !actionTarget)
            return;

        target->CastSpell(actionTarget, SPELL_PRIEST_SHADOWY_APPARITION_MISSILE, true);
        target->SendPlaySpellVisual(actionTarget, SPELL_VISUAL_PRIEST_SHADOWY_APPARITION, SPELL_MISS_NONE, SPELL_MISS_NONE, 6.0f, false);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pri_shadowy_apparitions::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        DoCheckProc += AuraCheckProcFn(spell_pri_shadowy_apparitions::CheckProc);
    }
};

// 124430 - Shadowy Insight
// "...reset the remaining cooldown on Mind Blast and cause your next Mind Blast to be instant": the buff itself only
// removes the cast time.
class spell_pri_shadowy_insight : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_MIND_BLAST });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        SpellInfo const* mindBlast = sSpellMgr->AssertSpellInfo(SPELL_PRIEST_MIND_BLAST, GetCastDifficulty());
        SpellHistory* history = GetTarget()->GetSpellHistory();
        if (mindBlast->ChargeCategoryId)
            history->RestoreCharge(mindBlast->ChargeCategoryId);

        history->ResetCooldown(mindBlast->Id, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_pri_shadowy_insight::HandleApply,
            EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

// 228260 - Void Eruption
// Shadow's core cooldown: deals initial damage to targets already carrying Shadow Word: Pain or
// Vampiric Touch, then enters Voidform.
class spell_pri_void_eruption : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_VOID_ERUPTION_DAMAGE, SPELL_PRIEST_VOIDFORM_BUFFS, SPELL_PRIEST_SHADOWFORM_STANCE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        targets.remove_if([caster](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            if (!unit)
                return true;

            return !(unit->HasAura(SPELL_PRIEST_SHADOW_WORD_PAIN, caster->GetGUID()) || unit->HasAura(SPELL_PRIEST_VAMPIRIC_TOUCH, caster->GetGUID()));
        });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_PRIEST_VOID_ERUPTION_DAMAGE + urand(0, 1), true);
    }

    void EnterVoidform()
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_PRIEST_VOIDFORM_BUFFS, true);
        if (!caster->HasAura(SPELL_PRIEST_SHADOWFORM_STANCE))
            caster->CastSpell(caster, SPELL_PRIEST_SHADOWFORM_STANCE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_void_eruption::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_pri_void_eruption::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_pri_void_eruption::EnterVoidform);
    }
};

// 194249 - Voidform (buffs)
// Every tick, spawns escalating tentacle visuals at specific stack thresholds and refreshes its
// own stacking haste buff; cancels itself once Insanity is fully drained. On removal, with the
// Lingering Insanity talent, its haste stacks carry over into Lingering Insanity (197937).
class spell_pri_voidform : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PRIEST_LINGERING_INSANITY,
            SPELL_PRIEST_LINGERING_INSANITY_TALENT,
            SPELL_PRIEST_DISPERSION,
            SPELL_PRIEST_SUSTAINED_SANITY,
            SPELL_PRIEST_VOID_TORRENT,
            SPELL_PRIEST_MASS_HYSTERIA,
            SPELL_PRIEST_SURRENDER_TO_MADNESS,
            SPELL_PRIEST_SURRENDERED_SOUL,
            SPELL_PRIEST_SURRENDER_TO_MADNESS_DEATH
        });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
            caster->RemoveAurasDueToSpell(SPELL_PRIEST_LINGERING_INSANITY);
    }

    // Dispersion: "Voidform does not drain Insanity while dispersed", Pure Shadow extends that with Sustained Sanity,
    // Void Torrent: "Insanity does not drain during this channel".
    void CalculateDrain(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/) const
    {
        Unit const* priest = GetUnitOwner();
        if (priest->HasAura(SPELL_PRIEST_DISPERSION) || priest->HasAura(SPELL_PRIEST_SUSTAINED_SANITY)
            || priest->GetAuraEffect(SPELL_PRIEST_VOID_TORRENT, EFFECT_1, priest->GetGUID()))
            amount = 0;
    }

    // Mass Hysteria (194378, artifact): "Every $194249t5 sec, Voidform increases damage dealt by Shadow Word: Pain and
    // Vampiric Touch by $s1%, stacking until Voidform ends." EFFECT_9 is that modifier: 0 points, multiplied by the
    // number of stacks.
    void CalculateMassHysteria(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/) const
    {
        if (AuraEffect const* massHysteria = GetUnitOwner()->GetAuraEffect(SPELL_PRIEST_MASS_HYSTERIA, EFFECT_0))
            amount = massHysteria->GetAmount();
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        spell_pri_mania::UpdateSpeed(caster);

        if (caster->GetPower(POWER_INSANITY) == 0)
        {
            caster->RemoveAura(GetAura());
            return;
        }

        int32 tick = GetAura()->GetStackAmount() - 1;
        switch (tick)
        {
            case 0: caster->CastSpell(caster, SPELL_PRIEST_VOIDFORM_TENTACLES, true); break;
            case 3: caster->CastSpell(caster, SPELL_PRIEST_VOIDFORM_TENTACLES + 1, true); break;
            case 6: caster->CastSpell(caster, SPELL_PRIEST_VOIDFORM_TENTACLES + 2, true); break;
            case 9: caster->CastSpell(caster, SPELL_PRIEST_VOIDFORM_TENTACLES + 3, true); break;
            default: break;
        }

        caster->CastSpell(caster, SPELL_PRIEST_VOIDFORM_BUFFS, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        for (int32 i = 0; i < 4; ++i)
            caster->RemoveAurasDueToSpell(SPELL_PRIEST_VOIDFORM_TENTACLES + i);

        // Surrender to Madness (193223): "...until you exit Voidform. Then you die. Horribly." 195455 is the kill.
        if (caster->IsAlive() && caster->HasAura(SPELL_PRIEST_SURRENDER_TO_MADNESS))
        {
            caster->RemoveAurasDueToSpell(SPELL_PRIEST_SURRENDER_TO_MADNESS);
            caster->RemoveAurasDueToSpell(SPELL_PRIEST_SURRENDERED_SOUL);
            caster->CastSpell(caster, SPELL_PRIEST_SURRENDER_TO_MADNESS_DEATH, TRIGGERED_FULL_MASK);
            return;
        }

        // Lingering Insanity (199849, talent): "When Voidform ends, its haste bonus fades by $s1% every second,
        // instead of ending immediately". Both auras give 1% Haste per stack, so the stacks are carried over.
        if (!caster->HasAura(SPELL_PRIEST_LINGERING_INSANITY_TALENT))
            return;

        caster->CastSpell(caster, SPELL_PRIEST_LINGERING_INSANITY, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_AURA_STACK, int32(GetStackAmount())));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pri_voidform::CalculateDrain, EFFECT_1, SPELL_AURA_MOD_POWER_REGEN);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_pri_voidform::CalculateMassHysteria, EFFECT_9, SPELL_AURA_ADD_PCT_MODIFIER);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pri_voidform::HandlePeriodic, EFFECT_4, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_pri_voidform::HandleRemove, EFFECT_2, SPELL_AURA_MELEE_SLOW, AURA_EFFECT_HANDLE_REAL);
        AfterEffectApply += AuraEffectApplyFn(spell_pri_voidform::HandleApply, EFFECT_4, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 197937 - Lingering Insanity
class spell_pri_lingering_insanity : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_PRIEST_LINGERING_INSANITY_TALENT, EFFECT_0 } });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        int32 stacksLost = sSpellMgr->AssertSpellInfo(SPELL_PRIEST_LINGERING_INSANITY_TALENT, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue();
        if (Unit* caster = GetCaster())
            if (AuraEffect const* talent = caster->GetAuraEffect(SPELL_PRIEST_LINGERING_INSANITY_TALENT, EFFECT_0))
                stacksLost = talent->GetAmount();

        // the aura removes itself with its last stack
        ModStackAmount(-std::max(stacksLost, 1), AURA_REMOVE_BY_EXPIRE);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_pri_lingering_insanity::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 234746 - Void Bolt
// Extends the duration of Shadow Word: Pain and Vampiric Touch on its target.
class spell_pri_void_bolt : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        Aura* durationBuff = caster->GetAura(SPELL_PRIEST_VOID_BOLT_DURATION);
        if (!durationBuff)
            return;

        AuraEffect* durationEffect = durationBuff->GetEffect(EFFECT_0);
        if (!durationEffect)
            return;

        int32 durationIncreaseMs = durationEffect->GetBaseAmount();

        if (Aura* pain = target->GetAura(SPELL_PRIEST_SHADOW_WORD_PAIN, caster->GetGUID()))
            pain->SetDuration(pain->GetDuration() + durationIncreaseMs);

        if (Aura* vampiricTouch = target->GetAura(SPELL_PRIEST_VAMPIRIC_TOUCH, caster->GetGUID()))
            vampiricTouch->SetDuration(vampiricTouch->GetDuration() + durationIncreaseMs);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_void_bolt::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 109186 - Surge of Light
class spell_pri_surge_of_light : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo
        ({
            SPELL_PRIEST_SMITE,
            SPELL_PRIEST_SURGE_OF_LIGHT_EFFECT
        });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        if (spellInfo->Id == SPELL_PRIEST_SMITE)
            return true;

        if (spellInfo->SpellFamilyName == SPELLFAMILY_PRIEST)
            return eventInfo.GetHealInfo() != nullptr;

        return false;
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/) const
    {
        if (roll_chance_i(aurEff->GetAmount()))
            GetTarget()->CastSpell(GetTarget(), SPELL_PRIEST_SURGE_OF_LIGHT_EFFECT, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_surge_of_light::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_surge_of_light::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 28809 - Greater Heal
class spell_pri_t3_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_ARMOR_OF_FAITH });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();
        eventInfo.GetActor()->CastSpell(eventInfo.GetProcTarget(), SPELL_PRIEST_ARMOR_OF_FAITH, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pri_t3_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 37594 - Greater Heal Refund
class spell_pri_t5_heal_2p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_ITEM_EFFICIENCY });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        if (HealInfo* healInfo = eventInfo.GetHealInfo())
            if (Unit* healTarget = healInfo->GetTarget())
                if (healInfo->GetEffectiveHeal())
                    if (healTarget->GetHealth() >= healTarget->GetMaxHealth())
                        return true;

        return false;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_PRIEST_ITEM_EFFICIENCY, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_t5_heal_2p_bonus::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_t5_heal_2p_bonus::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 70770 - Item - Priest T10 Healer 2P Bonus
class spell_pri_t10_heal_2p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_BLESSED_HEALING });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        HealInfo* healInfo = eventInfo.GetHealInfo();
        if (!healInfo || !healInfo->GetHeal())
            return;

        SpellInfo const* spellInfo = sSpellMgr->AssertSpellInfo(SPELL_PRIEST_BLESSED_HEALING, GetCastDifficulty());
        int32 amount = CalculatePct(static_cast<int32>(healInfo->GetHeal()), aurEff->GetAmount());

        ASSERT(spellInfo->GetMaxTicks() > 0);
        amount /= spellInfo->GetMaxTicks();

        Unit* caster = eventInfo.GetActor();
        Unit* target = eventInfo.GetProcTarget();

        CastSpellExtraArgs args(aurEff);
        args.AddSpellBP0(amount);
        caster->CastSpell(target, SPELL_PRIEST_BLESSED_HEALING, args);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_pri_t10_heal_2p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 200128 - Trail of Light
class spell_pri_trail_of_light : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_TRAIL_OF_LIGHT_HEAL, SPELL_PRIEST_FLASH_HEAL });
    }

    bool CheckProc(ProcEventInfo const& eventInfo)
    {
        // "When you cast Flash Heal, $s1% of the healing is replicated to the previous target you healed with Flash Heal."
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || spellInfo->Id != SPELL_PRIEST_FLASH_HEAL || !eventInfo.GetHealInfo() || !eventInfo.GetActionTarget())
            return false;

        if (_healQueue.empty() || _healQueue.back() != eventInfo.GetActionTarget()->GetGUID())
            _healQueue.push(eventInfo.GetActionTarget()->GetGUID());

        if (_healQueue.size() > 2)
            _healQueue.pop();

        if (_healQueue.size() == 2)
            return true;

        return false;
    }

    void HandleOnProc(AuraEffect* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* caster = GetTarget();
        Unit* oldTarget = ObjectAccessor::GetUnit(*caster, _healQueue.front());
        if (!oldTarget)
            return;

        // Note: old target may not be friendly anymore due to charm and faction change effects.
        if (!caster->IsValidAssistTarget(oldTarget))
            return;

        SpellInfo const* healSpellInfo = sSpellMgr->GetSpellInfo(SPELL_PRIEST_TRAIL_OF_LIGHT_HEAL, DIFFICULTY_NONE);
        if (!healSpellInfo)
            return;

        // Note: distance may be greater than the heal's spell range.
        if (!caster->IsWithinDist(oldTarget, healSpellInfo->GetMaxRange(true, caster)))
            return;

        uint32 healAmount = CalculatePct(eventInfo.GetHealInfo()->GetHeal(), aurEff->GetAmount());

        caster->CastSpell(oldTarget, SPELL_PRIEST_TRAIL_OF_LIGHT_HEAL, CastSpellExtraArgs(aurEff).AddSpellBP0(healAmount));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_trail_of_light::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_trail_of_light::HandleOnProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

private:
    std::queue<ObjectGuid> _healQueue;
};

// 196489 - Power of the Naaru (artifact): Holy Word: Sanctify -> 196490
// 197711 - Vestments of Discipline (artifact): Fade -> 216135
// 197766 - Speed of the Pious (artifact): Penance -> 197767
// Dummy auras whose tooltip is "casting X gives you <buff> worth $s1": the buff takes the trait's value.
class spell_pri_trait_buff_on_cast : public AuraScript
{
public:
    spell_pri_trait_buff_on_cast(uint32 castSpellId, uint32 buffSpellId) : _castSpellId(castSpellId), _buffSpellId(buffSpellId)
    {
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _castSpellId, _buffSpellId });
    }

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == _castSpellId;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        GetTarget()->CastSpell(GetTarget(), _buffSpellId, CastSpellExtraArgs(aurEff).AddSpellBP0(aurEff->GetAmount()));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_trait_buff_on_cast::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_trait_buff_on_cast::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

private:
    uint32 _castSpellId;
    uint32 _buffSpellId;
};

// 109142 - Twist of Fate
class spell_pri_twist_of_fate : public AuraScript
{
    static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        Unit const* procTarget = eventInfo.GetProcTarget();
        return procTarget && procTarget->GetHealthPct() < aurEff->GetAmount();
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_pri_twist_of_fate::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 194093 - Unleash the Shadows (artifact)
// "Vampiric Touch critical strikes have a $s1% chance to create a Shadowy Apparition."
class spell_pri_unleash_the_shadows : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SHADOWY_APPARITION_MISSILE, SPELL_PRIEST_VAMPIRIC_TOUCH });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_PRIEST_VAMPIRIC_TOUCH
            && (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) && eventInfo.GetActionTarget();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        if (!roll_chance_i(aurEff->GetAmount()))
            return;

        Unit* priest = GetTarget();
        Unit* victim = eventInfo.GetActionTarget();

        priest->CastSpell(victim, SPELL_PRIEST_SHADOWY_APPARITION_MISSILE, aurEff);
        priest->SendPlaySpellVisual(victim, SPELL_VISUAL_PRIEST_SHADOWY_APPARITION, SPELL_MISS_NONE, SPELL_MISS_NONE, 6.0f, false);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_unleash_the_shadows::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_unleash_the_shadows::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 199145 - Void Shield (Honor Talent)
// "After casting Power Word: Shield on yourself, all damage you deal heals you for $s1% of the damage dealt for
// $199145d. Damage dealt by Vampiric Touch is not affected." 199145 is applied by spell_pri_power_word_shield.
class spell_pri_void_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_VOID_SHIELD_HEAL, SPELL_PRIEST_VAMPIRIC_TOUCH })
            && ValidateSpellEffect({ { SPELL_PRIEST_VOID_SHIELD, EFFECT_0 } });
    }

    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return false;

        SpellInfo const* spellInfo = damageInfo->GetSpellInfo();
        return !spellInfo || spellInfo->Id != SPELL_PRIEST_VAMPIRIC_TOUCH;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* priest = GetTarget();
        AuraEffect const* voidShield = priest->GetAuraEffect(SPELL_PRIEST_VOID_SHIELD, EFFECT_0);
        if (!voidShield)
            return;

        int32 const heal = int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), voidShield->GetAmount()));
        if (heal > 0)
            priest->CastSpell(priest, SPELL_PRIEST_VOID_SHIELD_HEAL, CastSpellExtraArgs(aurEff).AddSpellBP0(heal));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_void_shield::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_pri_void_shield::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 108968 - Void Shift
// Swaps the caster's and target's current health percentages, both floored at 25%.
class spell_pri_void_shift : public SpellScript
{
    SpellCastResult CheckTarget()
    {
        if (Unit* target = GetExplTargetUnit())
            if (target->GetTypeId() != TYPEID_PLAYER)
                return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        float casterPct = std::max(caster->GetHealthPct(), 25.0f);
        float targetPct = std::max(target->GetHealthPct(), 25.0f);

        caster->SetHealth(caster->CountPctFromMaxHealth(int32(targetPct)));
        target->SetHealth(target->CountPctFromMaxHealth(int32(casterPct)));
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_pri_void_shift::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_pri_void_shift::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 109964 - Spirit Shell
// Discipline's capstone: while active, converts the priest's outgoing healing into a
// stacking absorb shield on the target instead of direct healing, capped at 60% of the
// target's own max health. Generic heal-redirect hooked to whichever heal spell ids get a
// spell_script_names row bound to this ScriptName, matching this file's existing
// spell_pri_atonement_effect pattern - bound to Heal/Flash Heal/Prayer of Healing/Renew for
// now (the confirmed core heal spells already known to this file); the full intended list of
// intercepted heals needs Legion 7.3.5 tooltip/DB2 verification before broadening further.
// CORRECTION from the reference implementation: the reference checked the absorb aura
// effect on the *caster* (the priest) to decide whether to extend an existing shield or
// apply a new one - that doesn't match a per-target stacking shield, so this checks the
// aura on the *target* being healed instead, and caps at the target's own max health.
class spell_pri_spirit_shell : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SPIRIT_SHELL_AURA, SPELL_PRIEST_SPIRIT_SHELL_ABSORPTION });
    }

    void HandleHeal()
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_PRIEST_SPIRIT_SHELL_AURA))
            return;

        Unit* target = GetHitUnit();
        if (!target)
            return;

        int32 healAmount = GetHitHeal();
        SetHitHeal(0);

        if (AuraEffect* shell = target->GetAuraEffect(SPELL_PRIEST_SPIRIT_SHELL_ABSORPTION, EFFECT_0))
            shell->SetAmount(std::min(shell->GetAmount() + healAmount, int32(target->CountPctFromMaxHealth(60))));
        else
            caster->CastSpell(target, SPELL_PRIEST_SPIRIT_SHELL_ABSORPTION, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_BASE_POINT0, healAmount));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_pri_spirit_shell::HandleHeal);
    }
};

// 15286 - Vampiric Embrace
class spell_pri_vampiric_embrace : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_VAMPIRIC_EMBRACE_HEAL });
    }

    // "...heal a nearby ally for $15286s1% of any single-target Shadow spell damage you deal."
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return false;

        SpellInfo const* spellInfo = damageInfo->GetSpellInfo();
        if (!spellInfo || !(damageInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_SHADOW))
            return false;

        // not single-target: the area damage of Mind Sear (237388) and anything else that targets an area
        return spellInfo->Id != SPELL_PRIEST_MIND_SEAR_DAMAGE && !spellInfo->IsAffectingArea();
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
    {
        PreventDefaultAction();

        // the heal (15290) has a single effect in 7.3.5, there is no separate half-value group heal any more
        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount())));
        GetTarget()->CastSpell(nullptr, SPELL_PRIEST_VAMPIRIC_EMBRACE_HEAL, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_pri_vampiric_embrace::CheckProc);
        // real Vampiric Embrace (15286) EFFECT_0 is SPELL_AURA_PERIODIC_DUMMY, not plain DUMMY
        OnEffectProc += AuraEffectProcFn(spell_pri_vampiric_embrace::HandleEffectProc, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 15290 - Vampiric Embrace (heal)
class spell_pri_vampiric_embrace_target : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& unitList) const
    {
        unitList.remove(GetCaster());
    }

    void Register() override
    {
        // real Vampiric Embrace Target (15290) implicit target is TARGET_UNIT_CASTER_AREA_RAID, not _PARTY
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_pri_vampiric_embrace_target::FilterTargets, EFFECT_0, TARGET_UNIT_CASTER_AREA_RAID);
    }
};

// 8122 - Psychic Scream
// Breaks the fear early once the feared target has taken more than 10% of its max health in
// cumulative damage - standard "fear breaks on sufficient damage" behavior, which isn't
// automatic engine behavior and needs to be tracked explicitly.
// NOTE: the reference tracks the running damage total via Aura::Variables, a generic runtime
// key-value scripting-storage member that doesn't exist anywhere in ArgusCore's engine. Since an
// AuraScript instance already lives for exactly one aura application's lifetime, a plain member
// variable does the same job with no functional difference - the same workaround already
// established for spell_dh_sigil_of_misery_fear elsewhere in this pass.
// 527 - Purify
// Requires a dispellable magic effect to be present on the target; if the Purified Resolve
// (Honor Talent) is known, also grants the target an absorb shield; if Spiritual Cleansing is
// known, refunds part of this spell's own cooldown after casting.
class spell_pri_purify : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_PURIFIED_RESOLVE, SPELL_PRIEST_PURIFIED_RESOLVE_BUFF, SPELL_PRIEST_SPIRITUAL_CLEANSING });
    }

    SpellCastResult CheckCleansing()
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!caster || !target)
            return SPELL_CAST_OK;

        DispelChargesList dispelList;
        for (SpellEffectInfo const& effect : GetSpellInfo()->GetEffects())
        {
            if (!effect.IsEffect())
                continue;

            uint32 dispelMask = GetSpellInfo()->GetDispelMask(DispelType(effect.MiscValue));
            target->GetDispellableAuraList(caster, dispelMask, dispelList);
        }

        return dispelList.empty() ? SPELL_FAILED_NOTHING_TO_DISPEL : SPELL_CAST_OK;
    }

    void HandleCast()
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        Unit* target = GetExplTargetUnit();
        if (!player || !target || !player->HasAura(SPELL_PRIEST_PURIFIED_RESOLVE))
            return;

        SpellInfo const* purifiedResolve = sSpellMgr->AssertSpellInfo(SPELL_PRIEST_PURIFIED_RESOLVE, GetCastDifficulty());
        int32 absorb = CalculatePct(target->GetMaxHealth(), purifiedResolve->GetEffect(EFFECT_0).CalcValue(player));

        player->CastSpell(target, SPELL_PRIEST_PURIFIED_RESOLVE_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .AddSpellMod(SPELLVALUE_BASE_POINT0, absorb));
    }

    void HandleAfterCast()
    {
        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (player && player->HasAura(SPELL_PRIEST_SPIRITUAL_CLEANSING) && player->GetSpellHistory()->HasCooldown(GetSpellInfo()->Id))
            player->GetSpellHistory()->ModifyCooldown(GetSpellInfo()->Id, Seconds(-8), true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_pri_purify::CheckCleansing);
        OnCast += SpellCastFn(spell_pri_purify::HandleCast);
        AfterCast += SpellCastFn(spell_pri_purify::HandleAfterCast);
    }
};

// 8122 - Psychic Scream
// Breaks the fear early once the feared target has taken more than 10% of its max health in
// cumulative damage - standard "fear breaks on sufficient damage" behavior, which isn't
// automatic engine behavior and needs to be tracked explicitly.
class spell_pri_psychic_scream : public AuraScript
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
        DoCheckProc += AuraCheckProcFn(spell_pri_psychic_scream::CheckProc);
    }
};

// 32375 - Mass Dispel
// Special-cases removing Cyclone (33786, plus its PvP-talent variant 209753) from friendly
// targets - Cyclone is normally flagged undispellable by anything else, so this is a deliberate
// carve-out on top of whatever this spell's own DB2 dispel effect already handles.
class spell_pri_mass_dispel : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target || !caster->IsFriendlyTo(target))
            return;

        target->RemoveAura(33786);
        target->RemoveAura(209753);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pri_mass_dispel::HandleHit, EFFECT_0, SPELL_EFFECT_DISPEL);
    }
};

// 34914 - Vampiric Touch
class spell_pri_vampiric_touch : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PRIEST_SIN_AND_PUNISHMENT, SPELL_PRIEST_SHADOW_WORD_PAIN, SPELL_PRIEST_MISERY });
    }

    void HandleDispel(DispelInfo const* dispelInfo) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(dispelInfo->GetDispeller(), SPELL_PRIEST_SIN_AND_PUNISHMENT, true);
    }

    void HandleApplyEffect(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            if (caster->HasAura(SPELL_PRIEST_MISERY))
                caster->CastSpell(GetTarget(), SPELL_PRIEST_SHADOW_WORD_PAIN, true);
    }

    void Register() override
    {
        AfterDispel += AuraDispelFn(spell_pri_vampiric_touch::HandleDispel);
        OnEffectApply += AuraEffectApplyFn(spell_pri_vampiric_touch::HandleApplyEffect,
            EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
    }
};

void AddSC_priest_spell_scripts()
{
    RegisterSpellScript(spell_pri_angelic_feather_trigger);
    RegisterAreaTriggerAI(areatrigger_pri_angelic_feather);
    RegisterSpellScript(spell_pri_aq_3p_bonus);
    RegisterSpellScript(spell_pri_archangel);
    RegisterSpellScript(spell_pri_atonement);
    RegisterSpellScript(spell_pri_atonement_effect);
    RegisterSpellScript(spell_pri_atonement_effect_aura);
    RegisterSpellScript(spell_pri_atonement_passive);
    RegisterSpellScript(spell_pri_benediction);
    RegisterSpellScript(spell_pri_binding_heal);
    RegisterSpellScript(spell_pri_circle_of_healing);
    RegisterSpellScript(spell_pri_clarity_of_will);
    RegisterSpellScript(spell_pri_dark_archangel);
    RegisterSpellScript(spell_pri_desperate_prayer);
    RegisterSpellScript(spell_pri_dispersion);
    RegisterAreaTriggerAI(areatrigger_pri_divine_star);
    RegisterSpellScript(spell_pri_divine_hymn);
    RegisterSpellScript(spell_pri_driven_to_madness);
    RegisterSpellScript(spell_pri_echo_of_light);
    RegisterSpellScript(spell_pri_enduring_renewal);
    RegisterSpellScript(spell_pri_evangelism);
    RegisterSpellScript(spell_pri_guardian_spirit);
    RegisterSpellScript(spell_pri_focus_in_the_light);
    RegisterSpellScript(spell_pri_focused_will);
    RegisterSpellScript(spell_pri_void_shift);
    RegisterSpellScript(spell_pri_spirit_shell);
    RegisterAreaTriggerAI(areatrigger_pri_halo);
    RegisterSpellScript(spell_pri_holy_fire_reset);
    RegisterSpellScript(spell_pri_holy_word_chastise);
    RegisterSpellScript(spell_pri_holy_word_sanctify);
    RegisterSpellScript(spell_pri_holy_words);
    RegisterAreaTriggerAI(areatrigger_pri_power_word_barrier);
    RegisterSpellScript(spell_pri_insanity_drain_pause);
    RegisterSpellScript(spell_pri_item_t6_trinket);
    RegisterSpellScript(spell_pri_leap_of_faith);
    RegisterSpellScript(spell_pri_leap_of_faith_effect_trigger);
    RegisterSpellScript(spell_pri_levitate);
    RegisterSpellScript(spell_pri_lights_wrath);
    RegisterSpellScript(spell_pri_mania);
    RegisterSpellScript(spell_pri_mind_bomb);
    RegisterSpellScript(spell_pri_mind_flay);
    RegisterSpellScript(spell_pri_mind_sear_damage);
    RegisterSpellScript(spell_pri_pain_suppression);
    RegisterSpellScriptWithArgs(spell_pri_penance, "spell_pri_penance", SPELL_PRIEST_PENANCE_CHANNEL_DAMAGE, SPELL_PRIEST_PENANCE_CHANNEL_HEALING);
    RegisterSpellScript(spell_pri_penance_or_dark_reprimand_channeled);
    RegisterSpellScript(spell_pri_phantasm);
    RegisterSpellScript(spell_pri_power_leech_passive);
    RegisterSpellScript(spell_pri_power_of_the_dark_side);
    RegisterSpellScript(spell_pri_power_of_the_dark_side_damage_bonus);
    RegisterSpellScript(spell_pri_power_of_the_dark_side_healing_bonus);
    RegisterSpellScript(spell_pri_power_word_radiance);
    RegisterSpellScript(spell_pri_power_word_shield);
    RegisterSpellScript(spell_pri_power_word_solace);
    RegisterSpellScript(spell_pri_prayer_of_healing);
    RegisterSpellScript(spell_pri_prayer_of_mending_dummy);
    RegisterSpellAndAuraScriptPair(spell_pri_prayer_of_mending, spell_pri_prayer_of_mending_aura);
    RegisterSpellScript(spell_pri_prayer_of_mending_jump);
    RegisterSpellScript(spell_pri_purge_the_wicked);
    RegisterSpellScript(spell_pri_purge_the_wicked_dummy);
    RegisterSpellScript(spell_pri_renew);
    RegisterSpellScript(spell_pri_sanctuary_absorb);
    RegisterSpellScript(spell_pri_sanctuary_trigger);
    RegisterSpellScript(spell_pri_searing_light);
    RegisterSpellScript(spell_pri_sins_of_the_many);
    RegisterSpellScript(spell_pri_spirit_of_redemption);
    RegisterSpellScript(spell_pri_shadow_covenant);
    RegisterSpellScript(spell_pri_shadow_mend);
    RegisterSpellScript(spell_pri_shadow_mend_periodic_damage);
    RegisterSpellScript(spell_pri_shadow_word_death);
    RegisterSpellScript(spell_pri_shadowy_apparitions);
    RegisterSpellScript(spell_pri_shadowy_insight);
    RegisterSpellScript(spell_pri_void_eruption);
    RegisterSpellScript(spell_pri_voidform);
    RegisterSpellScript(spell_pri_lingering_insanity);
    RegisterSpellScript(spell_pri_void_bolt);
    RegisterSpellScript(spell_pri_surge_of_light);
    RegisterSpellScript(spell_pri_trail_of_light);
    RegisterSpellScript(spell_pri_t3_4p_bonus);
    RegisterSpellScript(spell_pri_t5_heal_2p_bonus);
    RegisterSpellScript(spell_pri_t10_heal_2p_bonus);
    RegisterSpellScriptWithArgs(spell_pri_trait_buff_on_cast, "spell_pri_power_of_the_naaru",
        SPELL_PRIEST_HOLY_WORD_SANCTIFY, SPELL_PRIEST_POWER_OF_THE_NAARU_BUFF);
    RegisterSpellScriptWithArgs(spell_pri_trait_buff_on_cast, "spell_pri_speed_of_the_pious",
        SPELL_PRIEST_PENANCE, SPELL_PRIEST_SPEED_OF_THE_PIOUS_BUFF);
    RegisterSpellScriptWithArgs(spell_pri_trait_buff_on_cast, "spell_pri_vestments_of_discipline",
        SPELL_PRIEST_FADE, SPELL_PRIEST_VESTMENTS_OF_DISCIPLINE_BUFF);
    RegisterSpellScript(spell_pri_twist_of_fate);
    RegisterSpellScript(spell_pri_unleash_the_shadows);
    RegisterSpellScript(spell_pri_void_shield);
    RegisterSpellScript(spell_pri_vampiric_embrace);
    RegisterSpellScript(spell_pri_vampiric_embrace_target);
    RegisterSpellScript(spell_pri_purify);
    RegisterSpellScript(spell_pri_psychic_scream);
    RegisterSpellScript(spell_pri_mass_dispel);
    RegisterSpellScript(spell_pri_vampiric_touch);
}
