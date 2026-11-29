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
#include "end_time.h"
#include "GridNotifiers.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"

enum JainaSpells
{
    // Echo of Jaina
    SPELL_PYROBLAST                     = 101809,
    SPELL_FROSTBOLT_VOLLEY              = 101810,
    SPELL_BLINK                         = 101812,
    SPELL_FACE_HIGHEST_THREAT_TARGET    = 107897,
    SPELL_FROST_BLADES                  = 101339,
    SPELL_FLARECORE                     = 101944,

    // Frost Blade
    SPELL_FROST_BLADES_PERIODIC         = 101338,

    // Blink Target
    SPELL_DISABLE_STALKER_SEARCH        = 101540,

    // Flarecore Ember
    SPELL_FLARECORE_PERIODIC            = 101588,
    SPELL_FLARE_UP                      = 101589,
    SPELL_UNSTABLE_FLARE                = 101980,
    SPELL_FLARE                         = 101587
};

enum JainaEvents
{
    EVENT_MAKE_ATTACKABLE               = 1,
    EVENT_PYROBLAST,
    EVENT_FROSTBOLT_VOLLEY,
    EVENT_BLINK,
    EVENT_FACE_HIGHEST_THREAT_TARGET,
    EVENT_FLARECORE,

    // Blink Target
    EVENT_DISABLE_STALKER_SEARCH
};

enum JainaPhases
{
    PHASE_INTRO                         = 1,
    PHASE_COMBAT                        = 2
};

enum JainaTexts
{
    SAY_INTRO                           = 0,
    SAY_AGGRO                           = 1,
    SAY_BLINK                           = 2,
    SAY_DEATH                           = 3,
    SAY_SLAY                            = 4
};

enum JainaMisc
{
    ACTION_DISABLE_STALKER              = 1,
    DATA_STALKER_DISABLED               = 1
};

// 54445 - Echo of Jaina
struct boss_echo_of_jaina : public BossAI
{
    boss_echo_of_jaina(Creature* creature) : BossAI(creature, BOSS_ECHO_OF_JAINA), _frostBladeCount(0), _frostboltVolleyCount(0) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();

        // She only appears once all fragments of her staff are collected
        if (instance->GetData(DATA_JAINA_STAFF_FRAGMENT) < JainaStaffFragmentCount && instance->GetBossState(BOSS_ECHO_OF_JAINA) != DONE)
        {
            me->SetVisible(false);
            me->SetImmuneToPC(true);
            me->SetReactState(REACT_PASSIVE);
        }
    }

    void Reset() override
    {
        _Reset();
        _frostBladeCount = 0;
        _frostboltVolleyCount = 0;
        if (me->IsVisible())
            me->SetReactState(REACT_AGGRESSIVE);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_JAINA_APPEAR || me->IsVisible())
            return;

        me->SetVisible(true);
        Talk(SAY_INTRO);
        events.SetPhase(PHASE_INTRO);
        events.ScheduleEvent(EVENT_MAKE_ATTACKABLE, 9s, 0, PHASE_INTRO);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO, who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        events.SetPhase(PHASE_COMBAT);
        events.ScheduleEvent(EVENT_PYROBLAST, 1ms, 0, PHASE_COMBAT);
        events.ScheduleEvent(EVENT_FLARECORE, 15s, 0, PHASE_COMBAT);
        events.ScheduleEvent(EVENT_BLINK, 19s, 0, PHASE_COMBAT);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH, killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY, victim);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_FROST_BLADE:
            {
                summon->SetUninteractible(true);
                summon->CastSpell(summon, SPELL_FROST_BLADES_PERIODIC, true);

                // Three blades fanning out in front of her
                float const stepSize = float(M_PI_2 / 3);
                float angle = Position::NormalizeOrientation(me->GetOrientation() - stepSize + stepSize * _frostBladeCount);
                ++_frostBladeCount;
                float x = me->GetPositionX() + std::cos(angle) * 50.0f;
                float y = me->GetPositionY() + std::sin(angle) * 50.0f;
                summon->GetMotionMaster()->MovePoint(0, x, y, me->GetPositionZ(), false);
                summon->DespawnOrUnsummon(6s + 500ms);
                break;
            }
            case NPC_FLARECORE_EMBER:
                summon->SetUninteractible(true);
                summon->CastSpell(summon, SPELL_FLARECORE_PERIODIC, true);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!events.IsInPhase(PHASE_INTRO) && !UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MAKE_ATTACKABLE:
                    me->SetImmuneToPC(false);
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.SetPhase(0);
                    break;
                case EVENT_PYROBLAST:
                    DoCastVictim(SPELL_PYROBLAST);
                    events.Repeat(2s);
                    break;
                case EVENT_FROSTBOLT_VOLLEY:
                    DoCastAOE(SPELL_FROSTBOLT_VOLLEY);
                    // Blink and Frost Blades are done, back to the regular routine
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (++_frostboltVolleyCount < 3)
                        events.Repeat(1ms);
                    else
                        events.ScheduleEvent(EVENT_PYROBLAST, 1ms, 0, PHASE_COMBAT);
                    break;
                case EVENT_BLINK:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    Talk(SAY_BLINK);
                    DoCastSelf(SPELL_BLINK);
                    _frostBladeCount = 0;
                    _frostboltVolleyCount = 0;
                    events.CancelEvent(EVENT_PYROBLAST);
                    events.ScheduleEvent(EVENT_FACE_HIGHEST_THREAT_TARGET, 1ms, 0, PHASE_COMBAT);
                    events.ScheduleEvent(EVENT_FROSTBOLT_VOLLEY, 2s, 0, PHASE_COMBAT);
                    events.ScheduleEvent(EVENT_FLARECORE, 10s, 0, PHASE_COMBAT);
                    events.Repeat(24s);
                    break;
                case EVENT_FACE_HIGHEST_THREAT_TARGET:
                    if (Unit* victim = me->GetThreatManager().GetCurrentVictim())
                        DoCast(victim, SPELL_FACE_HIGHEST_THREAT_TARGET);
                    break;
                case EVENT_FLARECORE:
                    DoCastAOE(SPELL_FLARECORE, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    uint8 _frostBladeCount;
    uint8 _frostboltVolleyCount;
};

// 54542 - Blink Target
struct npc_echo_of_jaina_blink_target : public NullCreatureAI
{
    npc_echo_of_jaina_blink_target(Creature* creature) : NullCreatureAI(creature), _disabled(false) { }

    void JustAppeared() override
    {
        _events.ScheduleEvent(EVENT_DISABLE_STALKER_SEARCH, 2s + 500ms);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_DISABLE_STALKER)
            _disabled = true;
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_STALKER_DISABLED && _disabled ? 1 : 0;
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_DISABLE_STALKER_SEARCH:
                    // Stalkers next to Jaina are not picked as blink destination
                    _disabled = false;
                    DoCastAOE(SPELL_DISABLE_STALKER_SEARCH);
                    _events.Repeat(2s + 500ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _disabled;
};

// 107897 - Face Highest Threat Target
class spell_echo_of_jaina_face_highest_threat_target : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FROST_BLADES });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->SetFacingToObject(GetHitUnit());
        // The blades are aimed with the new orientation right away, do not wait for the facing spline
        caster->SetOrientation(caster->GetAbsoluteAngle(GetHitUnit()));

        for (uint8 i = 0; i < 3; ++i)
            caster->CastSpell(caster, SPELL_FROST_BLADES, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_echo_of_jaina_face_highest_threat_target::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 101337 - Frost Blades
class spell_echo_of_jaina_frost_blade : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target)
        {
            return target->GetExactDist2d(caster) > caster->GetCombatReach();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_echo_of_jaina_frost_blade::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 101540 - Disable Stalker Search
class spell_echo_of_jaina_disable_stalker_search : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* caster = GetCaster()->ToCreature())
            if (caster->IsAIEnabled())
                caster->AI()->DoAction(ACTION_DISABLE_STALKER);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_echo_of_jaina_disable_stalker_search::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_echo_of_jaina_disable_stalker_search::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 101812 - Blink
class spell_echo_of_jaina_blink : public SpellScript
{
    void SetTarget(SpellDestination& target)
    {
        std::list<Creature*> blinkTargets;
        GetCaster()->GetCreatureListWithEntryInGrid(blinkTargets, NPC_BLINK_TARGET, GetSpellInfo()->GetMaxRange());

        blinkTargets.remove_if([](Creature const* creature)
        {
            if (CreatureAI const* ai = creature->AI())
                return ai->GetData(DATA_STALKER_DISABLED) != 0;
            return false;
        });

        if (blinkTargets.empty())
            return;

        blinkTargets.sort(Trinity::ObjectDistanceOrderPred(GetCaster()));
        target.Relocate(*blinkTargets.front());
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_echo_of_jaina_blink::SetTarget, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

// 101944 - Flarecore
class spell_echo_of_jaina_flarecore : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_echo_of_jaina_flarecore::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 101616 - Flarecore (a player touched the ember)
class spell_echo_of_jaina_flarecore_triggered : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNSTABLE_FLARE, SPELL_FLARECORE_PERIODIC });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (_detonated)
            return;

        _detonated = true;
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_UNSTABLE_FLARE, true);
        caster->RemoveAurasDueToSpell(SPELL_FLARECORE_PERIODIC);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_echo_of_jaina_flarecore_triggered::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    bool _detonated = false;
};

// 101588 - Flarecore
class spell_echo_of_jaina_flarecore_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FLARE_UP, SPELL_FLARE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // The ember grows every two seconds
        if (!((aurEff->GetTickNumber() - 1) % 4))
            GetTarget()->CastSpell(GetTarget(), SPELL_FLARE_UP, true);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Not touched in time: it explodes on the whole group
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            GetTarget()->CastSpell(GetTarget(), SPELL_FLARE, true);

        if (Creature* creature = GetTarget()->ToCreature())
            creature->DespawnOrUnsummon(5s + 500ms);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_echo_of_jaina_flarecore_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_echo_of_jaina_flarecore_periodic::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL,
            AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_echo_of_jaina()
{
    RegisterEndTimeCreatureAI(boss_echo_of_jaina);
    RegisterEndTimeCreatureAI(npc_echo_of_jaina_blink_target);
    RegisterSpellScript(spell_echo_of_jaina_face_highest_threat_target);
    RegisterSpellScript(spell_echo_of_jaina_frost_blade);
    RegisterSpellScript(spell_echo_of_jaina_disable_stalker_search);
    RegisterSpellScript(spell_echo_of_jaina_blink);
    RegisterSpellScript(spell_echo_of_jaina_flarecore);
    RegisterSpellScript(spell_echo_of_jaina_flarecore_triggered);
    RegisterSpellScript(spell_echo_of_jaina_flarecore_periodic);
}
