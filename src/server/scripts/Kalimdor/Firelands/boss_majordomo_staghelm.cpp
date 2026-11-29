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

#include "ScriptMgr.h"
#include "DB2Stores.h"
#include "firelands.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace MajordomoStaghelm
{
enum Spells
{
    // Majordomo Staghelm
    SPELL_ZERO_ENERGY_ZERO_REGEN    = 72242,
    SPELL_FORM_CONTROLLER           = 98386,
    SPELL_CONCENTRATION             = 98256,
    SPELL_SCORPION_FORM             = 98379,
    SPELL_CAT_FORM                  = 98374,
    SPELL_FURY                      = 97235,
    SPELL_ADRENALINE                = 97238,
    SPELL_FLAME_SCYTHE              = 98474,
    SPELL_LEAPING_FLAMES_TARGETING  = 101165,
    SPELL_LEAPING_FLAMES_SUMMON     = 101222,
    SPELL_FIERY_CYCLONE             = 98443,
    SPELL_SEARING_SEEDS             = 98450,
    SPELL_BURNING_ORBS              = 98451,
    SPELL_BURNING_ORBS_SUMMON       = 98565,

    // Spirit of the Flame
    SPELL_STUN_AND_HATE             = 101224,

    // Player
    SPELL_SEARING_SEED              = 98620,
    SPELL_UNCOMMON_CONCENTRATION    = 98254,
    SPELL_RARE_CONCENTRATION        = 98253,
    SPELL_EPIC_CONCENTRATION        = 98252,
    SPELL_LEGENDARY_CONCENTRATION   = 98245
};

enum Events
{
    EVENT_FORM_ABILITY = 1,
    EVENT_BALEROC_DIED_1,
    EVENT_BALEROC_DIED_2,
    EVENT_BALEROC_DIED_3
};

enum Phases
{
    PHASE_INTRO     = 1,
    PHASE_COMBAT    = 2
};

enum Texts
{
    SAY_SCORPION_FORM           = 1,
    SAY_ANNOUNCE_SCORPION_FORM  = 2,
    SAY_CAT_FORM                = 3,
    SAY_ANNOUNCE_CAT_FORM       = 4,
    SAY_SEARING_SEEDS           = 5,
    SAY_ANNOUNCE_SEARING_SEEDS  = 6,
    SAY_BURNING_ORBS            = 7,
    SAY_ANNOUNCE_BURNING_ORBS   = 8,
    SAY_SLAY                    = 9,
    SAY_DEATH                   = 10,
    SAY_BALEROC_DIED_1          = 11,
    SAY_BALEROC_DIED_2          = 12,
    SAY_BALEROC_DIED_3          = 13
};

enum Creatures
{
    NPC_SPIRIT_OF_THE_FLAME     = 52593,
    NPC_BURNING_ORB             = 53216
};

enum class Forms
{
    Druid       = 0,
    Cat         = 1,
    Scorpion    = 2
};

// Clump Check (98399) radius: players this close to each other count as one group
float constexpr ClumpRadius = 14.0f;

// 52571 - Majordomo Staghelm
struct boss_majordomo_staghelm : public BossAI
{
    boss_majordomo_staghelm(Creature* creature) : BossAI(creature, DATA_MAJORDOMO_STAGHELM)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _Reset();
        _firstTransformation = true;
        _splitPlayersTicks = 0;
        _clusteredPlayersTicks = 0;
        _currentForm = Forms::Druid;
        _formSwitchCount = 0;
        me->SetPowerType(POWER_ENERGY);
        DoCastSelf(SPELL_ZERO_ENERGY_ZERO_REGEN);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        DoCastSelf(SPELL_ZERO_ENERGY_ZERO_REGEN);
        DoCastSelf(SPELL_FORM_CONTROLLER);
        if (IsHeroic())
            DoCastSelf(SPELL_CONCENTRATION);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.SetPhase(PHASE_COMBAT);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SEARING_SEEDS);
        _DespawnAtEvade();
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        me->RemoveAllDynObjects();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SEARING_SEEDS);
        Talk(SAY_DEATH);
        CastFirelandsSmouldering(me);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY, victim);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_SPIRIT_OF_THE_FLAME:
                summon->CastSpell(summon, SPELL_STUN_AND_HATE);
                summon->SetCorpseDelay(0);
                summon->m_Events.AddEventAtOffset([summon]()
                {
                    if (summon->IsAIEnabled())
                        summon->AI()->DoZoneInCombat();
                }, 1s);
                break;
            case NPC_BURNING_ORB:
                summon->SetCorpseDelay(0);
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_MAJORDOMO_BALEROC_DIED)
        {
            me->setActive(true);
            events.SetPhase(PHASE_INTRO);
            events.ScheduleEvent(EVENT_BALEROC_DIED_1, 10s);
        }
    }

    // Called by the Form Controller aura: the raid standing together makes him a scorpion, a spread raid makes him a cat
    void CheckPlayerFormation()
    {
        if (!me->IsEngaged())
            return;

        if (ArePlayersClustered())
        {
            ++_clusteredPlayersTicks;
            _splitPlayersTicks = 0;
        }
        else
        {
            ++_splitPlayersTicks;
            _clusteredPlayersTicks = 0;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (!(_clusteredPlayersTicks >= 3 && _currentForm != Forms::Scorpion) && !(_splitPlayersTicks >= 3 && _currentForm != Forms::Cat))
            return;

        // Every third switch he goes back to his druid form for a moment and casts his special
        if (_formSwitchCount >= 2)
        {
            me->RemoveAurasDueToSpell(SPELL_SCORPION_FORM);
            me->RemoveAurasDueToSpell(SPELL_CAT_FORM);
            me->RemoveAurasDueToSpell(SPELL_ADRENALINE);
            DoCastAOE(SPELL_FIERY_CYCLONE);

            if (_currentForm == Forms::Cat)
            {
                DoCastAOE(SPELL_SEARING_SEEDS);
                Talk(SAY_SEARING_SEEDS);
                Talk(SAY_ANNOUNCE_SEARING_SEEDS);
            }
            else
            {
                DoCastAOE(SPELL_BURNING_ORBS);
                Talk(SAY_BURNING_ORBS);
                Talk(SAY_ANNOUNCE_BURNING_ORBS);
            }

            _currentForm = Forms::Druid;
            _formSwitchCount = 0;
            return;
        }

        bool useScorpionForm = _clusteredPlayersTicks > _splitPlayersTicks;
        Talk(useScorpionForm ? SAY_SCORPION_FORM : SAY_CAT_FORM);
        Talk(useScorpionForm ? SAY_ANNOUNCE_SCORPION_FORM : SAY_ANNOUNCE_CAT_FORM);
        DoCastSelf(useScorpionForm ? SPELL_SCORPION_FORM : SPELL_CAT_FORM);

        if (!_firstTransformation)
            DoCastSelf(SPELL_FURY);
        else
            _firstTransformation = false;

        me->RemoveAurasDueToSpell(SPELL_ADRENALINE);
        events.RescheduleEvent(EVENT_FORM_ABILITY, 400ms, 0, PHASE_COMBAT);
        _currentForm = useScorpionForm ? Forms::Scorpion : Forms::Cat;
        ++_formSwitchCount;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !events.IsInPhase(PHASE_INTRO))
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FORM_ABILITY:
                    // Full energy: Flame Scythe as a scorpion, Leaping Flames as a cat
                    if (me->GetPower(POWER_ENERGY) == me->GetMaxPower(POWER_ENERGY))
                    {
                        if (_currentForm == Forms::Scorpion)
                            DoCastVictim(SPELL_FLAME_SCYTHE);
                        else if (_currentForm == Forms::Cat)
                            DoCastAOE(SPELL_LEAPING_FLAMES_TARGETING, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                    }
                    events.Repeat(400ms);
                    break;
                case EVENT_BALEROC_DIED_1:
                    Talk(SAY_BALEROC_DIED_1);
                    events.ScheduleEvent(EVENT_BALEROC_DIED_2, 11s);
                    break;
                case EVENT_BALEROC_DIED_2:
                    Talk(SAY_BALEROC_DIED_2);
                    events.ScheduleEvent(EVENT_BALEROC_DIED_3, 11s);
                    break;
                case EVENT_BALEROC_DIED_3:
                    Talk(SAY_BALEROC_DIED_3);
                    if (!me->IsEngaged())
                    {
                        events.SetPhase(0);
                        me->setActive(false);
                    }
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    // Clump Check (98399) uses TARGET_UNIT_CASTER_AREA_ENEMY_CLUMP, which the core does not implement, so the check is done here
    bool ArePlayersClustered() const
    {
        size_t threshold = me->GetMap()->Is25ManRaid() ? 18 : 7;
        std::vector<Player*> players;
        me->GetPlayerListInGrid(players, 100.0f);
        for (Player const* player : players)
        {
            if (!player->IsAlive() || player->IsGameMaster())
                continue;

            size_t nearby = 0;
            for (Player const* other : players)
                if (other->IsAlive() && !other->IsGameMaster() && player->IsWithinDist(other, ClumpRadius))
                    ++nearby;

            if (nearby >= threshold)
                return true;
        }
        return false;
    }

    bool _firstTransformation = true;
    uint32 _splitPlayersTicks = 0;
    uint32 _clusteredPlayersTicks = 0;
    Forms _currentForm = Forms::Druid;
    uint8 _formSwitchCount = 0;
};

// 98386 - Form Controller
class spell_majordomo_staghelm_form_controller : public AuraScript
{
    void HandlePeriodicDummy(AuraEffect const* /*aurEff*/)
    {
        Creature* target = GetTarget()->ToCreature();
        if (!target || !target->IsAIEnabled())
            return;

        if (boss_majordomo_staghelm* ai = CAST_AI(boss_majordomo_staghelm, target->AI()))
            ai->CheckPlayerFormation();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_majordomo_staghelm_form_controller::HandlePeriodicDummy, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 101165 - Leaping Flames
class spell_majordomo_staghelm_leaping_flames_targeting : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LEAPING_FLAMES_SUMMON });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        // Leaping Flames prefers ranged and healer specs
        std::list<WorldObject*> targetsCopy = targets;
        targets.remove_if([&](WorldObject const* target)
        {
            if (target == GetCaster()->GetVictim())
                return true;

            Player const* player = target->ToPlayer();
            if (!player)
                return true;

            ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry();
            if (!spec)
                return true;

            return spec->GetRole() != ChrSpecializationRole::Healer
                && !spec->GetFlags().HasFlag(ChrSpecializationFlag::Caster) && !spec->GetFlags().HasFlag(ChrSpecializationFlag::Ranged);
        });

        // Nobody fits: any random target
        if (targets.empty())
            targets = targetsCopy;
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(nullptr, SPELL_LEAPING_FLAMES_SUMMON);
        caster->CastSpell(GetHitUnit(), uint32(GetEffectValue()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_majordomo_staghelm_leaping_flames_targeting::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_majordomo_staghelm_leaping_flames_targeting::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 98476 - Leaping Flames
class spell_majordomo_staghelm_leaping_flames : public SpellScript
{
    void HandleJumpEffect(SpellEffIndex effIndex)
    {
        // Leaves a patch of fire where he lands
        Unit* caster = GetCaster();
        if (caster && caster->IsAlive())
            caster->CastSpell(caster->GetPosition(), GetEffectInfo(effIndex).TriggerSpell, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_majordomo_staghelm_leaping_flames::HandleJumpEffect, EFFECT_0, SPELL_EFFECT_JUMP_DEST);
    }
};

// 98450 - Searing Seeds
class spell_majordomo_staghelm_searing_seeds : public SpellScript
{
    void CalculateDuration(std::list<WorldObject*>& targets)
    {
        // Every seed bursts at a different time
        uint32 baseValue = 10 * IN_MILLISECONDS;
        uint32 offsetValue = (GetCaster()->GetMap()->Is25ManRaid() ? 2 : 5) * IN_MILLISECONDS;
        uint8 targetCount = 0;

        for (WorldObject* target : targets)
        {
            ++targetCount;
            _durationForTarget[target->GetGUID()] = baseValue + offsetValue * targetCount;
        }
    }

    void HandleAuraDuration(SpellEffIndex /*effIndex*/)
    {
        Aura* aura = GetHitAura();
        if (!aura)
            return;

        auto itr = _durationForTarget.find(GetHitUnit()->GetGUID());
        if (itr == _durationForTarget.end())
            return;

        aura->SetMaxDuration(itr->second);
        aura->SetDuration(itr->second);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_majordomo_staghelm_searing_seeds::CalculateDuration,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_majordomo_staghelm_searing_seeds::HandleAuraDuration, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }

    std::unordered_map<ObjectGuid, uint32> _durationForTarget;
};

class spell_majordomo_staghelm_searing_seeds_AuraScript : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SEARING_SEED });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            GetTarget()->CastSpell(nullptr, SPELL_SEARING_SEED, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_majordomo_staghelm_searing_seeds_AuraScript::HandleRemove,
            EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 98229 - Concentration (heroic: applied to the players by the 98256 periodic trigger)
class spell_majordomo_staghelm_concentration : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNCOMMON_CONCENTRATION, SPELL_RARE_CONCENTRATION, SPELL_EPIC_CONCENTRATION, SPELL_LEGENDARY_CONCENTRATION });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        RemoveConcentration(GetTarget());
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        int32 power = target->GetPower(POWER_ALTERNATE_POWER);
        if (power == _oldPower)
            return;

        uint32 oldConcentration = _currentConcentrationSpellId;
        if (power >= 100)
            _currentConcentrationSpellId = SPELL_LEGENDARY_CONCENTRATION;
        else if (power >= 75)
            _currentConcentrationSpellId = SPELL_EPIC_CONCENTRATION;
        else if (power >= 50)
            _currentConcentrationSpellId = SPELL_RARE_CONCENTRATION;
        else if (power >= 25)
            _currentConcentrationSpellId = SPELL_UNCOMMON_CONCENTRATION;

        if (oldConcentration != _currentConcentrationSpellId)
        {
            if (oldConcentration)
                target->RemoveAurasDueToSpell(oldConcentration);
            if (_currentConcentrationSpellId)
                target->CastSpell(target, _currentConcentrationSpellId, true);
        }

        _oldPower = power;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        // Getting hit breaks the concentration
        PreventDefaultAction();
        RemoveConcentration(GetTarget());
        GetTarget()->SetPower(POWER_ALTERNATE_POWER, 0);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_majordomo_staghelm_concentration::HandleRemove,
            EFFECT_0, SPELL_AURA_ENABLE_ALT_POWER, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_majordomo_staghelm_concentration::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_majordomo_staghelm_concentration::HandleProc, EFFECT_0, SPELL_AURA_ENABLE_ALT_POWER);
    }

private:
    void RemoveConcentration(Unit* target)
    {
        target->RemoveAurasDueToSpell(SPELL_UNCOMMON_CONCENTRATION);
        target->RemoveAurasDueToSpell(SPELL_RARE_CONCENTRATION);
        target->RemoveAurasDueToSpell(SPELL_EPIC_CONCENTRATION);
        target->RemoveAurasDueToSpell(SPELL_LEGENDARY_CONCENTRATION);
        _currentConcentrationSpellId = 0;
        _oldPower = 0;
    }

    int32 _oldPower = 0;
    uint32 _currentConcentrationSpellId = 0;
};

// 98451 - Burning Orbs
class spell_majordomo_staghelm_burning_orbs : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BURNING_ORBS_SUMMON });
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        for (uint8 i = 0; i < 5; ++i)
            caster->CastSpell(nullptr, SPELL_BURNING_ORBS_SUMMON);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_majordomo_staghelm_burning_orbs::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
} // namespace MajordomoStaghelm

void AddSC_boss_majordomo_staghelm()
{
    using namespace MajordomoStaghelm;
    RegisterFirelandsAI(boss_majordomo_staghelm);
    RegisterSpellScript(spell_majordomo_staghelm_form_controller);
    RegisterSpellScript(spell_majordomo_staghelm_leaping_flames_targeting);
    RegisterSpellScript(spell_majordomo_staghelm_leaping_flames);
    RegisterSpellAndAuraScriptPair(spell_majordomo_staghelm_searing_seeds, spell_majordomo_staghelm_searing_seeds_AuraScript);
    RegisterSpellScript(spell_majordomo_staghelm_concentration);
    RegisterSpellScript(spell_majordomo_staghelm_burning_orbs);
}
