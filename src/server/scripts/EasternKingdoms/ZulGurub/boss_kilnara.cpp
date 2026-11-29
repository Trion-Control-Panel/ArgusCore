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

#include "zulgurub.h"
#include "Containers.h"
#include "GridNotifiers.h"
#include "InstanceScript.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

enum Yells
{
    SAY_AGGRO               = 0,
    SAY_WAVE_OF_AGONY       = 1,
    SAY_TRANSFROM_1         = 2,
    SAY_TRANSFROM_2         = 3,
    SAY_PLAYER_KILL         = 4,
    SAY_DEATH               = 5
};

enum Spells
{
    // High Priestess Kilnara
    SPELL_KILNARA_HOVER_VISUAL_1    = 97459,
    SPELL_KILNARA_HOVER_VISUAL_2    = 97428,
    SPELL_SHADOW_BOLT               = 96516,
    SPELL_TEARS_OF_BLOOD            = 96438,
    SPELL_WAIL_OF_SORROW            = 96909,
    SPELL_LASH_OF_ANGUISH           = 96423,
    SPELL_WAVE_OF_AGONY             = 96457,
    SPELL_WAVE_OF_AGONY_TARGETING   = 98270,
    SPELL_WAVE_OF_AGONY_SUMMON      = 96461,
    SPELL_WAVE_OF_AGONY_DUMMY_PING  = 96465,
    SPELL_WAVE_OF_AGONY_DAMAGE      = 96542,
    SPELL_WAVE_OF_AGONY_VISUAL      = 96532,
    SPELL_CAVE_IN                   = 97380,
    SPELL_PRIMAL_BLESSING           = 96559,
    SPELL_PRIMAL_AWAKENING          = 96530,
    SPELL_RAGE_OF_THE_ANCIENTS      = 96896,
    SPELL_VENGEFUL_SMASH            = 96593,
    SPELL_CAMOUFLAGE                = 96594,
    SPELL_RAVAGE                    = 96592,
    SPELL_RAVAGE_CAMOUFLAGE         = 96700,

    // Pride of Bethekk
    SPELL_DARK_SLUMBER              = 96446,
    SPELL_GAPING_WOUND              = 97355,
    SPELL_GAPING_WOUND_DAMAGE       = 97357,
    SPELL_BLOOD_FRENZY              = 98239
};

enum Events
{
    // High Priestess Kilnara
    EVENT_SHADOW_BOLT = 1,
    EVENT_TEARS_OF_BLOOD,
    EVENT_LASH_OF_ANGUISH,
    EVENT_WAVE_OF_AGONY,
    EVENT_MAKE_PANTHERS_ATTACKABLE,
    EVENT_TRANSFORM,
    EVENT_PRIMAL_BLESSING,
    EVENT_PRIMAL_AWAKENING,
    EVENT_REENGAGE_PLAYER,
    EVENT_VENGEFUL_SMASH,
    EVENT_RAVAGE,
    EVENT_CAMOUFLAGE,
    EVENT_PREPARE_RAVAGE,
    EVENT_RAVAGE_CAMOUFLAGE,

    // Pride of Bethekk
    EVENT_GAPING_WOUND
};

enum Misc
{
    SUMMON_GROUP_PRIDE_OF_BETHEKK = 0
};

struct boss_kilnara : public BossAI
{
    boss_kilnara(Creature* creature) : BossAI(creature, DATA_KILNARA), _transformed(false) { }

    void Reset() override
    {
        _Reset();
        _transformed = false;
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetCanMelee(false);
        me->SetEmoteState(EMOTE_ONESHOT_NONE);
        me->RemoveUnitFlag(UNIT_FLAG_DISARMED);
        me->SummonCreatureGroup(SUMMON_GROUP_PRIDE_OF_BETHEKK);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);

        me->SetHover(false);
        me->RemoveAurasDueToSpell(SPELL_KILNARA_HOVER_VISUAL_1);
        me->RemoveAurasDueToSpell(SPELL_KILNARA_HOVER_VISUAL_2);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        events.ScheduleEvent(EVENT_SHADOW_BOLT, 1s + 500ms);
        events.ScheduleEvent(EVENT_MAKE_PANTHERS_ATTACKABLE, 1s + 700ms);
        events.ScheduleEvent(EVENT_TEARS_OF_BLOOD, 8s + 800ms);
        events.ScheduleEvent(EVENT_LASH_OF_ANGUISH, 17s);
        events.ScheduleEvent(EVENT_WAVE_OF_AGONY, 29s + 500ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        me->SetUninteractible(false);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_PLAYER_KILL);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!_transformed && me->HealthBelowPctDamaged(50, damage))
        {
            _transformed = true;
            events.Reset();
            events.ScheduleEvent(EVENT_TRANSFORM, 1ms);
        }
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_CAMOUFLAGE)
        {
            me->SetUninteractible(true);
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_WAVE_OF_AGONY_STALKER:
                Talk(SAY_WAVE_OF_AGONY);
                me->SetFacingToObject(summon);
                DoCast(summon, SPELL_WAVE_OF_AGONY);
                break;
            case NPC_WAVE_OF_AGONY:
                summon->CastSpell(summon, SPELL_WAVE_OF_AGONY_VISUAL, true);
                summon->DespawnOrUnsummon(3s);
                break;
            case NPC_PRIDE_OF_BETHEKK:
                summon->SetReactState(REACT_PASSIVE);
                summon->SetImmuneToPC(true);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHADOW_BOLT:
                    DoCastVictim(SPELL_SHADOW_BOLT);
                    events.Repeat(2s, 2s + 500ms);
                    break;
                case EVENT_TEARS_OF_BLOOD:
                    me->StopMoving();
                    DoCastSelf(SPELL_TEARS_OF_BLOOD);
                    events.Repeat(21s, 24s);
                    break;
                case EVENT_LASH_OF_ANGUISH:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, NonTankTargetSelector(me)))
                        me->CastSpell(target, SPELL_LASH_OF_ANGUISH, TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_CAST_DIRECTLY));
                    events.Repeat(22s, 23s);
                    break;
                case EVENT_WAVE_OF_AGONY:
                    DoCastAOE(SPELL_WAVE_OF_AGONY_TARGETING);
                    events.DelayEvents(5s);
                    events.Repeat(42s + 500ms);
                    break;
                case EVENT_MAKE_PANTHERS_ATTACKABLE:
                    for (ObjectGuid const& guid : summons)
                        if (Creature* pride = ObjectAccessor::GetCreature(*me, guid))
                            if (pride->GetEntry() == NPC_PRIDE_OF_BETHEKK)
                                pride->SetImmuneToPC(false);
                    break;
                case EVENT_TRANSFORM:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    DoCastAOE(SPELL_CAVE_IN);
                    Talk(SAY_TRANSFROM_1);
                    me->SetEmoteState(EMOTE_STATE_SPELL_CHANNEL_OMNI);
                    events.ScheduleEvent(EVENT_PRIMAL_BLESSING, 6s);
                    break;
                case EVENT_PRIMAL_BLESSING:
                    DoCastSelf(SPELL_PRIMAL_BLESSING);
                    me->SetEmoteState(EMOTE_STATE_READY_UNARMED);
                    me->SetUnitFlag(UNIT_FLAG_DISARMED);
                    events.ScheduleEvent(EVENT_PRIMAL_AWAKENING, 1s);
                    break;
                case EVENT_PRIMAL_AWAKENING:
                    DoCastAOE(SPELL_PRIMAL_AWAKENING);
                    DoCastSelf(SPELL_RAGE_OF_THE_ANCIENTS);
                    events.ScheduleEvent(EVENT_REENGAGE_PLAYER, 1s + 200ms);
                    break;
                case EVENT_REENGAGE_PLAYER:
                    Talk(SAY_TRANSFROM_2);
                    me->SetReactState(REACT_AGGRESSIVE);
                    me->SetCanMelee(true);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    events.ScheduleEvent(EVENT_VENGEFUL_SMASH, 7s + 200ms);
                    events.ScheduleEvent(EVENT_RAVAGE, 4s);
                    events.ScheduleEvent(EVENT_CAMOUFLAGE, 22s);
                    break;
                case EVENT_VENGEFUL_SMASH:
                    DoCastAOE(SPELL_VENGEFUL_SMASH);
                    events.Repeat(35s, 37s);
                    break;
                case EVENT_RAVAGE:
                    DoCastVictim(SPELL_RAVAGE);
                    events.Repeat(11s);
                    break;
                case EVENT_CAMOUFLAGE:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    DoCastSelf(SPELL_CAMOUFLAGE);
                    events.DelayEvents(10s);
                    events.Repeat(36s + 500ms);
                    events.ScheduleEvent(EVENT_PREPARE_RAVAGE, 2s);
                    break;
                case EVENT_PREPARE_RAVAGE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        AttackStart(target);
                    events.ScheduleEvent(EVENT_RAVAGE_CAMOUFLAGE, 4s);
                    break;
                case EVENT_RAVAGE_CAMOUFLAGE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    me->SetUninteractible(false);
                    me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->RemoveAurasDueToSpell(SPELL_CAMOUFLAGE);
                    if (Player* player = me->SelectNearestPlayer(10.0f))
                        DoCast(player, SPELL_RAVAGE_CAMOUFLAGE);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool _transformed;
};

struct npc_kilnara_pride_of_bethekk : public ScriptedAI
{
    npc_kilnara_pride_of_bethekk(Creature* creature) : ScriptedAI(creature), _bloodFrenzy(false) { }

    void Reset() override
    {
        _events.Reset();
        _bloodFrenzy = false;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveAurasDueToSpell(SPELL_DARK_SLUMBER);
        _events.ScheduleEvent(EVENT_GAPING_WOUND, 8s, 10s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        // Blood Frenzy below 30%, as in the 7.3.5 SmartAI of this creature
        if (!_bloodFrenzy && me->HealthBelowPctDamaged(30, damage))
        {
            _bloodFrenzy = true;
            DoCastSelf(SPELL_BLOOD_FRENZY, true);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GAPING_WOUND:
                    DoCastAOE(SPELL_GAPING_WOUND);
                    _events.Repeat(8s, 10s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _bloodFrenzy;
};

// 96435 - Tears of Blood
class spell_kilnara_tears_of_blood : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WAIL_OF_SORROW });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (target->IsAlive())
            target->CastSpell(target, SPELL_WAIL_OF_SORROW);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_kilnara_tears_of_blood::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 98270 - Wave of Agony
class spell_kilnara_wave_of_agony : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WAVE_OF_AGONY_SUMMON });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Never the current tank
        Unit* victim = GetCaster()->GetVictim();
        targets.remove_if([victim](WorldObject* target) { return target == victim; });

        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_WAVE_OF_AGONY_SUMMON, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kilnara_wave_of_agony::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_kilnara_wave_of_agony::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 96457 - Wave of Agony
class spell_kilnara_wave_of_agony_dummy : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WAVE_OF_AGONY_DAMAGE, SPELL_WAVE_OF_AGONY_DUMMY_PING });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
        {
            caster->CastSpell(GetTarget(), SPELL_WAVE_OF_AGONY_DAMAGE, true);
            caster->CastSpell(GetTarget(), SPELL_WAVE_OF_AGONY_DUMMY_PING, true);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_kilnara_wave_of_agony_dummy::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 96530 - Primal Awakening
class spell_kilnara_primal_awakening : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* creature = GetTarget()->ToCreature())
            if (creature->IsAlive() && creature->IsAIEnabled())
                creature->AI()->DoZoneInCombat();
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_kilnara_primal_awakening::AfterRemove, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 97355 - Gaping Wound
class spell_kilnara_gaping_wound : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Prefer a player who is not bleeding yet
        std::list<WorldObject*> fallback = targets;
        targets.remove_if(Trinity::UnitAuraCheck(true, SPELL_GAPING_WOUND_DAMAGE));
        if (targets.empty())
            targets = fallback;

        if (!targets.empty())
        {
            Trinity::Containers::RandomResize(targets, 1);
            _targetGUID = targets.front()->GetGUID();
        }
    }

    void FilterSameTarget(std::list<WorldObject*>& targets)
    {
        // The leap (effect 0) and the wound (effect 1) must land on the same player
        if (_targetGUID.IsEmpty())
        {
            FilterTargets(targets);
            return;
        }

        targets.remove_if([this](WorldObject* target) { return target->GetGUID() != _targetGUID; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kilnara_gaping_wound::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_kilnara_gaping_wound::FilterSameTarget, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }

    ObjectGuid _targetGUID;
};

void AddSC_boss_kilnara()
{
    RegisterZulGurubCreatureAI(boss_kilnara);
    RegisterZulGurubCreatureAI(npc_kilnara_pride_of_bethekk);
    RegisterSpellScript(spell_kilnara_tears_of_blood);
    RegisterSpellScript(spell_kilnara_wave_of_agony);
    RegisterSpellScript(spell_kilnara_wave_of_agony_dummy);
    RegisterSpellScript(spell_kilnara_primal_awakening);
    RegisterSpellScript(spell_kilnara_gaping_wound);
}
