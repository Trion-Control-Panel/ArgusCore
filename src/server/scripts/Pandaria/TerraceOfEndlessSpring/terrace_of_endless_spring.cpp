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
#include "terrace_of_endless_spring.h"
#include "Creature.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum ToESTrashSpells
{
    // Apparitions, out of combat: aura on the nearest Protector (conditions), ticks the Corruption Channel bolt (125713)
    SPELL_CORRUPTION_CHANNEL        = 125706,

    // Apparition of Fear
    SPELL_OVERWHELMING_FEAR         = 125758,
    SPELL_NIGHT_TERRORS_MISSILE     = 125736,   // triggers 125740, missing in 7.3.5: scripted, summons Night Terrors (64390)

    // Night Terrors (64390)
    SPELL_NIGHT_TERRORS_PERIODIC    = 125745,   // triggers 125754, missing in 7.3.5: scripted, summons a Night Terror (64393)

    // Night Terror (64393)
    SPELL_ENVELOPING_DARKNESS       = 125760,

    // Apparition of Terror
    SPELL_GRIP_OF_FEAR              = 130115,
    SPELL_UNLEASHED_TERROR          = 130120
};

enum ToESTrashEvents
{
    EVENT_OVERWHELMING_FEAR         = 1,
    EVENT_NIGHT_TERRORS,
    EVENT_GRIP_OF_FEAR,
    EVENT_UNLEASHED_TERROR,
    EVENT_ENVELOPING_DARKNESS
};

constexpr uint32 ProtectorEntries[] = { NPC_ANCIENT_ASANI, NPC_ANCIENT_REGAIL, NPC_PROTECTOR_KAOLAN };

// Base for the Apparitions of Fear / Terror guarding the Protectors of the Endless. Out of combat they channel corruption
// into the Protectors; once all of them are dead the Protectors' intro is over (DATA_INTRO_DONE, saved by the instance).
struct npc_toes_apparition_base : public ScriptedAI
{
    npc_toes_apparition_base(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(me),
        _channelCheckTimer(0) { }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();

        // The intro is saved as done once every apparition was killed; one that respawns afterwards does not belong here
        // any more (the reference set the intro back to NOT_STARTED instead, which left the saved value inconsistent with
        // the already activated Protectors).
        if (_instance && (_instance->GetData(DATA_INTRO_DONE) == DONE || _instance->GetBossState(DATA_PROTECTORS) == DONE))
        {
            me->DespawnOrUnsummon(0s, 7_days);
            return;
        }

        _channelCheckTimer = 1000;
    }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        _channelCheckTimer = 1000;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        StopChanneling();
        _events.Reset();
        ScheduleCombatEvents();
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        StopChanneling();

        if (!_instance)
            return;

        std::list<Creature*> apparitions;
        me->GetCreatureListWithEntryInGrid(apparitions, NPC_APPARITION_OF_FEAR, 150.0f);
        me->GetCreatureListWithEntryInGrid(apparitions, NPC_APPARITION_OF_TERROR, 150.0f);

        for (Creature* apparition : apparitions)
            if (apparition->IsAlive())
                return;

        _instance->SetData(DATA_INTRO_DONE, DONE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
        {
            UpdateChannel(diff);
            return;
        }

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            ExecuteCombatEvent(eventId);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    virtual void ScheduleCombatEvents() = 0;
    virtual void ExecuteCombatEvent(uint32 eventId) = 0;

    InstanceScript* _instance;
    EventMap _events;
    SummonList _summons;

private:
    Creature* GetProtector(uint32 entry) const
    {
        if (!_instance)
            return nullptr;

        return ObjectAccessor::GetCreature(*me, _instance->GetGuidData(entry));
    }

    // Keeps the out of combat channel up: the spell picks the nearest living Protector itself (conditions)
    void UpdateChannel(uint32 diff)
    {
        if (!_channelCheckTimer || me->IsInEvadeMode())
            return;

        if (_channelCheckTimer > diff)
        {
            _channelCheckTimer -= diff;
            return;
        }

        _channelCheckTimer = 3000;

        for (uint32 entry : ProtectorEntries)
            if (Creature* protector = GetProtector(entry))
                if (protector->HasAura(SPELL_CORRUPTION_CHANNEL, me->GetGUID()))
                    return;

        DoCastSelf(SPELL_CORRUPTION_CHANNEL);
    }

    void StopChanneling()
    {
        _channelCheckTimer = 0;
        me->InterruptNonMeleeSpells(false);

        for (uint32 entry : ProtectorEntries)
            if (Creature* protector = GetProtector(entry))
                protector->RemoveAurasDueToSpell(SPELL_CORRUPTION_CHANNEL, me->GetGUID());
    }

    uint32 _channelCheckTimer;
};

// Apparition of Fear - 64368
struct npc_toes_apparition_of_fear : public npc_toes_apparition_base
{
    npc_toes_apparition_of_fear(Creature* creature) : npc_toes_apparition_base(creature) { }

    void ScheduleCombatEvents() override
    {
        _events.ScheduleEvent(EVENT_OVERWHELMING_FEAR, 8s);
        _events.ScheduleEvent(EVENT_NIGHT_TERRORS, 13s);
    }

    void ExecuteCombatEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_OVERWHELMING_FEAR:
                DoCastSelf(SPELL_OVERWHELMING_FEAR);
                _events.Repeat(12s);
                break;
            case EVENT_NIGHT_TERRORS:
                DoCastSelf(SPELL_NIGHT_TERRORS_MISSILE);
                _events.Repeat(20s);
                break;
            default:
                break;
        }
    }
};

// Apparition of Terror - 66100
struct npc_toes_apparition_of_terror : public npc_toes_apparition_base
{
    npc_toes_apparition_of_terror(Creature* creature) : npc_toes_apparition_base(creature) { }

    void ScheduleCombatEvents() override
    {
        _events.ScheduleEvent(EVENT_GRIP_OF_FEAR, 5s);
        _events.ScheduleEvent(EVENT_UNLEASHED_TERROR, 9s);
    }

    void ExecuteCombatEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_GRIP_OF_FEAR:
                DoCastSelf(SPELL_GRIP_OF_FEAR);
                _events.Repeat(12s);
                break;
            case EVENT_UNLEASHED_TERROR:
                DoCastSelf(SPELL_UNLEASHED_TERROR);
                _events.Repeat(18s);
                break;
            default:
                break;
        }
    }
};

// Night Terrors - 64390: a stationary void that spawns Night Terrors (64393) while it lasts
struct npc_toes_night_terrors : public ScriptedAI
{
    npc_toes_night_terrors(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetImmuneToAll(true);
        SetCombatMovement(false);
    }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_NIGHT_TERRORS_PERIODIC, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// Night Terror - 64393
struct npc_toes_night_terror : public ScriptedAI
{
    npc_toes_night_terror(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_AGGRESSIVE);

        if (Player* player = me->SelectNearestPlayer(50.0f))
            AttackStart(player);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ENVELOPING_DARKNESS, 2s);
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
            if (eventId == EVENT_ENVELOPING_DARKNESS)
            {
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_ENVELOPING_DARKNESS);
                _events.Repeat(8s);
            }
        }
    }

private:
    EventMap _events;
};

// 125736 - Night Terrors (missile)
// Its TRIGGER_MISSILE effect points at 125740, which does not exist in 7.3.5: summon the void at the impact point instead.
class spell_toes_night_terrors_missile : public SpellScript
{
    void HandleHit(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        WorldLocation const* dest = GetHitDest();
        Unit* caster = GetCaster();
        if (!dest || !caster)
            return;

        caster->SummonCreature(NPC_NIGHT_TERRORS, *dest, TEMPSUMMON_TIMED_DESPAWN, 15s);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_toes_night_terrors_missile::HandleHit, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
    }
};

// 125745 - Night Terrors (periodic)
// Its periodic trigger points at 125754, which does not exist in 7.3.5: summon a Night Terror (64393) on each tick.
class spell_toes_night_terrors_periodic : public AuraScript
{
    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        Unit* caster = GetCaster();
        if (!caster)
            return;

        // Let the Apparition that created the void own the Night Terrors, so its SummonList despawns them on reset
        Unit* owner = caster;
        if (TempSummon* voidZone = caster->ToTempSummon())
            if (Unit* summoner = voidZone->GetSummonerUnit())
                if (summoner->IsAlive())
                    owner = summoner;

        owner->SummonCreature(NPC_NIGHT_TERROR_SUMMON, caster->GetPosition(), TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 5s);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_toes_night_terrors_periodic::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

void AddSC_terrace_of_endless_spring()
{
    RegisterTerraceOfEndlessSpringCreatureAI(npc_toes_apparition_of_fear);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_toes_apparition_of_terror);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_toes_night_terrors);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_toes_night_terror);
    RegisterSpellScript(spell_toes_night_terrors_missile);
    RegisterSpellScript(spell_toes_night_terrors_periodic);
}
