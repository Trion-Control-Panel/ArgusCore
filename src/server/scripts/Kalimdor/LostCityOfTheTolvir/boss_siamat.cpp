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
#include "Containers.h"
#include "InstanceScript.h"
#include "lost_city_of_the_tolvir.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace LostCityOfTheTolvir::Siamat
{
enum Texts
{
    SAY_UNLEASHED       = 0,
    SAY_AGGRO           = 1,
    SAY_WAILING_WINDS   = 2,
    SAY_SLAY            = 3,
    SAY_DEATH           = 4
};

enum Spells
{
    // Siamat
    SPELL_STATIC_SHOCK_1            = 84546,
    SPELL_STATIC_SHOCK_2            = 84555,
    SPELL_STATIC_SHOCK_3            = 84556,
    SPELL_STORM_BOLT                = 73564,
    SPELL_DEFLECTING_WINDS          = 84589,
    SPELL_WAILING_WINDS             = 83066,
    SPELL_WAILING_WINDS_DAMAGE      = 83094,
    SPELL_CLOUD_BURST               = 83790,
    SPELL_CALL_OF_SKY               = 84956,
    SPELL_STORM_BOLT_PHASE_2        = 91853,
    SPELL_ABSORB_STORMS             = 83151,

    // Servant of Siamat
    SPELL_THUNDER_CRASH             = 84521,
    SPELL_LIGHTNING_NOVA            = 84544,
    SPELL_LIGHTNING_CHARGE          = 91872,

    // Minion of Siamat
    SPELL_DEPLETION                 = 84550,
    SPELL_CHAIN_LIGHTNING           = 83455,
    SPELL_TEMPEST_STORM_SUMMON      = 83414,
    SPELL_TEMPEST_STORM_TRANSFORM   = 83170,
    SPELL_TEMPEST_STORM_AURA        = 83406
};

enum Events
{
    // Siamat
    EVENT_TALK_UNLEASHED = 1,
    EVENT_STATIC_SHOCK,
    EVENT_DEFLECTING_WINDS,
    EVENT_STORM_BOLT,
    EVENT_CLOUD_BURST,
    EVENT_CALL_OF_SKY,
    EVENT_WAILING_WINDS,
    EVENT_ABSORB_STORMS,

    // Servant of Siamat
    EVENT_ENGAGE_PLAYERS,
    EVENT_ATTACK_PLAYERS,
    EVENT_THUNDER_CRASH,
    EVENT_LIGHTNING_NOVA,
    EVENT_LIGHTNING_CHARGE,

    // Minion of Siamat
    EVENT_CHAIN_LIGHTNING,
    EVENT_TEMPEST_STORM,
    EVENT_DESPAWN,

    // Tempest Storm
    EVENT_TEMPEST_STORM_MOVE
};

enum Phases
{
    PHASE_INTRO     = 1,
    PHASE_1         = 2,
    PHASE_2         = 3
};

constexpr std::array<uint32, 3> StaticShockSpellIds = { SPELL_STATIC_SHOCK_1, SPELL_STATIC_SHOCK_2, SPELL_STATIC_SHOCK_3 };

bool IsHeroicMode(WorldObject const* object)
{
    return object->GetMap()->IsHeroic() || object->GetMap()->IsTimewalking();
}

// 44819 - Siamat
struct boss_siamat : public BossAI
{
    boss_siamat(Creature* creature) : BossAI(creature, BOSS_SIAMAT), _staticShockCount(0)
    {
        SetCombatMovement(false);
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        me->SetReactState(instance->GetData(DATA_SIAMAT_ENABLED) ? REACT_AGGRESSIVE : REACT_PASSIVE);
    }

    void Reset() override
    {
        _Reset();
        _staticShockCount = 0;
        SetCombatMovement(false);
        me->SetCanMelee(false);
    }

    void JustEngagedWith(Unit* who) override
    {
        // Siamat has no flags that keep him out of combat before the other three bosses are defeated
        if (!instance->GetData(DATA_SIAMAT_ENABLED))
        {
            EnterEvadeMode(EvadeReason::SequenceBreak);
            return;
        }

        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        events.SetPhase(PHASE_1);
        events.ScheduleEvent(EVENT_STATIC_SHOCK, 1ms, 0, PHASE_1);
        events.ScheduleEvent(EVENT_DEFLECTING_WINDS, 5s, 0, PHASE_1);
        events.ScheduleEvent(EVENT_STORM_BOLT, 1500ms, 0, PHASE_1);
        events.ScheduleEvent(EVENT_CLOUD_BURST, 11s, 0, PHASE_1);
        events.ScheduleEvent(EVENT_CALL_OF_SKY, 13s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEATH);
        DespawnServants();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _JustDied();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        DespawnServants();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_SIAMAT_UNLEASHED)
            return;

        me->SetReactState(REACT_AGGRESSIVE);
        events.SetPhase(PHASE_INTRO);
        events.ScheduleEvent(EVENT_TALK_UNLEASHED, 13s, 0, PHASE_INTRO);
    }

    void JustSummoned(Creature* summon) override
    {
        switch (summon->GetEntry())
        {
            case NPC_SERVANT_OF_SIAMAT_1:
            case NPC_SERVANT_OF_SIAMAT_2:
            case NPC_SERVANT_OF_SIAMAT_3:
                // Tracked through the instance, they engage on their own
                break;
            case NPC_CLOUD_BURST:
                summons.Summon(summon);
                summon->SetDisplayFromModel(1);
                break;
            default:
                BossAI::JustSummoned(summon);
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        switch (summon->GetEntry())
        {
            case NPC_SERVANT_OF_SIAMAT_1:
            case NPC_SERVANT_OF_SIAMAT_2:
                events.ScheduleEvent(EVENT_STATIC_SHOCK, 1ms, 0, PHASE_1);
                break;
            case NPC_SERVANT_OF_SIAMAT_3:
                events.CancelEvent(EVENT_STORM_BOLT);
                events.CancelEvent(EVENT_CLOUD_BURST);
                events.SetPhase(PHASE_2);
                events.ScheduleEvent(EVENT_WAILING_WINDS, 1ms, 0, PHASE_2);
                break;
            default:
                break;
        }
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
                case EVENT_TALK_UNLEASHED:
                    Talk(SAY_UNLEASHED);
                    break;
                case EVENT_STATIC_SHOCK:
                    if (_staticShockCount < StaticShockSpellIds.size())
                        DoCastSelf(StaticShockSpellIds[_staticShockCount++]);
                    break;
                case EVENT_DEFLECTING_WINDS:
                    DoCastSelf(SPELL_DEFLECTING_WINDS);
                    break;
                case EVENT_STORM_BOLT:
                    if (Unit* target = SelectOfftankTargetIfAvailable(70.0f))
                        DoCast(target, events.IsInPhase(PHASE_1) ? SPELL_STORM_BOLT : SPELL_STORM_BOLT_PHASE_2);
                    if (events.IsInPhase(PHASE_1))
                        events.Repeat(2400ms);
                    else
                        events.Repeat(25s);
                    break;
                case EVENT_CLOUD_BURST:
                    if (Unit* target = SelectOfftankTargetIfAvailable(100.0f))
                        DoCast(target, SPELL_CLOUD_BURST, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                    events.Repeat(26s);
                    break;
                case EVENT_WAILING_WINDS:
                    Talk(SAY_WAILING_WINDS);
                    me->RemoveAurasDueToSpell(SPELL_DEFLECTING_WINDS);
                    me->AttackStop();
                    SetCombatMovement(true);
                    me->SetCanMelee(true);
                    DoCastSelf(SPELL_WAILING_WINDS);
                    events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 1s, 0, PHASE_2);
                    events.ScheduleEvent(EVENT_STORM_BOLT, 19s, 0, PHASE_2);
                    events.ScheduleEvent(EVENT_ABSORB_STORMS, 14s, 0, PHASE_2);
                    break;
                case EVENT_ENGAGE_PLAYERS:
                    // Siamat leaves his platform and fights in melee from now on
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    break;
                case EVENT_CALL_OF_SKY:
                    DoCastSelf(SPELL_CALL_OF_SKY);
                    events.Repeat(31s);
                    break;
                case EVENT_ABSORB_STORMS:
                    if (me->FindNearestCreature(NPC_MINION_OF_SIAMAT_STORM, 70.0f, true))
                        DoCastAOE(SPELL_ABSORB_STORMS, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                    events.Repeat(33s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void DespawnServants()
    {
        for (uint32 data : { DATA_SERVANT_OF_SIAMAT_1, DATA_SERVANT_OF_SIAMAT_2, DATA_SERVANT_OF_SIAMAT_3 })
        {
            if (Creature* servant = instance->GetCreature(data))
            {
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, servant);
                servant->DespawnOrUnsummon();
            }
        }
    }

    // A random player other than the current victim, falling back to any player
    Unit* SelectOfftankTargetIfAvailable(float radius)
    {
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, radius, true, false))
            return target;

        return SelectTarget(SelectTargetMethod::Random, 0, radius, true);
    }

    uint8 _staticShockCount;
};

// 45259, 45268, 45269 - Servant of Siamat
struct npc_siamat_servant_of_siamat : public ScriptedAI
{
    npc_siamat_servant_of_siamat(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _chargeTriggered(false) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.SetPhase(PHASE_INTRO);
        _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 1s);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.SetPhase(PHASE_1);
        _events.ScheduleEvent(EVENT_THUNDER_CRASH, 11s);
        _events.ScheduleEvent(EVENT_LIGHTNING_NOVA, 13s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        me->DespawnOrUnsummon(4400ms);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!IsHeroicMode(me) || attacker == me)
            return;

        // On heroic the servant discharges Lightning Charge before it dies
        if (!_chargeTriggered && me->HealthBelowPctDamaged(4, damage))
        {
            _chargeTriggered = true;
            _events.Reset();
            _events.ScheduleEvent(EVENT_LIGHTNING_CHARGE, 1ms);
        }

        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !_events.IsInPhase(PHASE_INTRO))
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENGAGE_PLAYERS:
                    if (_instance)
                        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
                    _events.ScheduleEvent(EVENT_ATTACK_PLAYERS, 3s);
                    DoZoneInCombat();
                    break;
                case EVENT_ATTACK_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    break;
                case EVENT_THUNDER_CRASH:
                    DoCastSelf(SPELL_THUNDER_CRASH);
                    _events.Repeat(25s);
                    break;
                case EVENT_LIGHTNING_NOVA:
                    DoCastSelf(SPELL_LIGHTNING_NOVA);
                    _events.Repeat(25s);
                    break;
                case EVENT_LIGHTNING_CHARGE:
                    DoCastAOE(SPELL_LIGHTNING_CHARGE, true);
                    // 43388 (Suicide) is not in the 7.3.5 data
                    me->KillSelf();
                    return;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
    bool _chargeTriggered;
};

// 44704 - Minion of Siamat: turns into a Tempest Storm instead of dying
struct npc_siamat_minion_of_siamat : public ScriptedAI
{
    npc_siamat_minion_of_siamat(Creature* creature) : ScriptedAI(creature), _transformed(false)
    {
        SetCombatMovement(false);
    }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.SetPhase(PHASE_INTRO);
        _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 1500ms);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.SetPhase(PHASE_1);
        _events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, 2600ms);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!_transformed && me->HealthBelowPctDamaged(5, damage))
        {
            _transformed = true;
            _events.Reset();
            _events.ScheduleEvent(EVENT_TEMPEST_STORM, 1ms);
        }

        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !_events.IsInPhase(PHASE_INTRO) && !_transformed)
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENGAGE_PLAYERS:
                    DoCastSelf(SPELL_DEPLETION);
                    DoZoneInCombat();
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_CHAIN_LIGHTNING:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 70.0f, true))
                        DoCast(target, SPELL_CHAIN_LIGHTNING);
                    _events.Repeat(2400ms);
                    break;
                case EVENT_TEMPEST_STORM:
                    DoCastSelf(SPELL_TEMPEST_STORM_SUMMON, true);
                    DoCastSelf(SPELL_TEMPEST_STORM_TRANSFORM, true);
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
                    _events.ScheduleEvent(EVENT_DESPAWN, 4s);
                    break;
                case EVENT_DESPAWN:
                    me->SetDisableGravity(true);
                    me->SetHover(true);
                    me->DespawnOrUnsummon(400ms);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
    bool _transformed;
};

// 44713 - Minion of Siamat (Tempest Storm)
struct npc_siamat_tempest_storm : public ScriptedAI
{
    npc_siamat_tempest_storm(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.ScheduleEvent(EVENT_TEMPEST_STORM_MOVE, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_TEMPEST_STORM_MOVE)
        {
            DoCastSelf(SPELL_TEMPEST_STORM_AURA, true);
            me->GetMotionMaster()->MoveRandom(10.0f);
        }
    }

private:
    EventMap _events;
};

// 84521 - Thunder Crash: the periodic part hits the servant's current victim
class spell_siamat_thunder_crash : public AuraScript
{
    void HandleTick(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        if (Unit* caster = GetCaster())
            if (Unit* victim = caster->GetVictim())
                caster->CastSpell(victim, aurEff->GetSpellEffectInfo().TriggerSpell, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_siamat_thunder_crash::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 83066 - Wailing Winds
class spell_siamat_wailing_winds : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WAILING_WINDS_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_WAILING_WINDS_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_siamat_wailing_winds::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 83089 - Wailing Winds (player aura): the knockback comes from Siamat
class spell_siamat_wailing_winds_player : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        if (InstanceScript* instance = GetTarget()->GetInstanceScript())
            if (Creature* siamat = instance->GetCreature(BOSS_SIAMAT))
                siamat->CastSpell(siamat, aurEff->GetSpellEffectInfo().TriggerSpell, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_siamat_wailing_winds_player::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 83566 - Wailing Winds: knocks the player into a random direction
class spell_siamat_wailing_winds_knockback : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* victim = GetHitUnit();
        float angle = frand(0.0f, float(2 * M_PI));
        float dist = frand(0.1f, 1.0f);
        Position origin(victim->GetPositionX() + std::cos(angle) * dist, victim->GetPositionY() + std::sin(angle) * dist, victim->GetPositionZ());
        victim->KnockbackFrom(origin, frand(4.0f, 21.0f), 15.0f);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_siamat_wailing_winds_knockback::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 84987 - Gathered Storms: only hits two players outside of heroic
class spell_siamat_gathered_storms : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!IsHeroicMode(GetCaster()) && targets.size() > 2)
            Trinity::Containers::RandomResize(targets, 2);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siamat_gathered_storms::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 83151 - Absorb Storms: Siamat absorbs a Tempest Storm, which despawns afterwards
class spell_siamat_absorb_storms : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, aurEff->GetSpellEffectInfo().TriggerSpell, aurEff);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* storm = GetTarget()->ToCreature())
            storm->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_siamat_absorb_storms::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_siamat_absorb_storms::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};
}

void AddSC_boss_siamat()
{
    using namespace LostCityOfTheTolvir::Siamat;
    RegisterLostCityOfTheTolvirAI(boss_siamat);
    RegisterLostCityOfTheTolvirAI(npc_siamat_servant_of_siamat);
    RegisterLostCityOfTheTolvirAI(npc_siamat_minion_of_siamat);
    RegisterLostCityOfTheTolvirAI(npc_siamat_tempest_storm);
    RegisterSpellScript(spell_siamat_thunder_crash);
    RegisterSpellScript(spell_siamat_wailing_winds);
    RegisterSpellScript(spell_siamat_wailing_winds_player);
    RegisterSpellScript(spell_siamat_wailing_winds_knockback);
    RegisterSpellScript(spell_siamat_gathered_storms);
    RegisterSpellScript(spell_siamat_absorb_storms);
}
