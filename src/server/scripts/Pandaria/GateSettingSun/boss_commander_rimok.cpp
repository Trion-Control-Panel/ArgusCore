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
#include "gate_setting_sun.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

enum RimokSpells
{
    SPELL_VISCOUS_FLUID             = 107077,
    SPELL_VISCOUS_FLUID_DMG_UP      = 107091,
    SPELL_VISCOUS_FLUID_DMG_DOWN    = 107122,
    SPELL_FRENZIED_ASSAULT          = 107120,

    // Add Generator
    SPELL_PERIODIC_SPAWN_SWARMER    = 115052,
    SPELL_PERIODIC_SPAWN_SABOTEUR   = 116621,

    // Krik'thik Saboteur
    SPELL_BOMBARD                   = 120559,
    SPELL_BOMBARD_PROTECTION        = 120561
};

enum RimokEvents
{
    EVENT_FRENZIED_ASSAULT          = 1,
    EVENT_VISCOUS_FLUID,

    // Swarmer / Saboteur
    EVENT_ENGAGE,
    EVENT_BOMBARD,

    // Viscous Fluid
    EVENT_CHECK_PLAYERS
};

// 56636 - Commander Ri'mok
struct boss_commander_rimok : public BossAI
{
    boss_commander_rimok(Creature* creature) : BossAI(creature, BOSS_RIMOK) { }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        events.ScheduleEvent(EVENT_FRENZIED_ASSAULT, 5s, 10s);
        events.ScheduleEvent(EVENT_VISCOUS_FLUID, 10s, 15s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_FRENZIED_ASSAULT:
                DoCastVictim(SPELL_FRENZIED_ASSAULT);
                events.ScheduleEvent(EVENT_FRENZIED_ASSAULT, 10s, 15s);
                break;
            case EVENT_VISCOUS_FLUID:
                DoCastSelf(SPELL_VISCOUS_FLUID, true);
                events.ScheduleEvent(EVENT_VISCOUS_FLUID, 5s, 10s);
                break;
            default:
                break;
        }
    }
};

// 59835 - Krik'thik Swarmer
struct npc_krikthik_swarmer : public ScriptedAI
{
    npc_krikthik_swarmer(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        // Give the jump down from the wall time to land
        _events.ScheduleEvent(EVENT_ENGAGE, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
            ExecuteEvent(eventId);

        UpdateVictim();
    }

protected:
    virtual void ExecuteEvent(uint32 eventId)
    {
        if (eventId != EVENT_ENGAGE)
            return;

        DoZoneInCombat();
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
            AttackStart(target);
    }

    EventMap _events;
};

// 60447 - Krik'thik Saboteur
struct npc_krikthik_saboteur : public npc_krikthik_swarmer
{
    npc_krikthik_saboteur(Creature* creature) : npc_krikthik_swarmer(creature) { }

    void JustAppeared() override
    {
        npc_krikthik_swarmer::JustAppeared();
        _events.ScheduleEvent(EVENT_BOMBARD, 17500ms, 22500ms);
    }

protected:
    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId != EVENT_BOMBARD)
        {
            npc_krikthik_swarmer::ExecuteEvent(eventId);
            return;
        }

        DoCastSelf(SPELL_BOMBARD);
        _events.ScheduleEvent(EVENT_BOMBARD, 7500ms, 12500ms);
    }
};

// 59834 - Boss 3 Encounter Add Generator: sends mantids down the wall while Ri'mok fights
struct npc_add_generator : public ScriptedAI
{
    npc_add_generator(Creature* creature) : ScriptedAI(creature), _summons(creature) { }

    void Reset() override
    {
        StopSpawning();
        _summons.DespawnAll();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_GENERATOR_START:
                DoCastSelf(SPELL_PERIODIC_SPAWN_SWARMER, true);
                break;
            case ACTION_GENERATOR_START_SABOTEUR:
                DoCastSelf(SPELL_PERIODIC_SPAWN_SABOTEUR, true);
                break;
            case ACTION_GENERATOR_STOP:
                StopSpawning();
                break;
            case ACTION_GENERATOR_RESET:
                StopSpawning();
                _summons.DespawnAll();
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        // Jump from the wall into the courtyard
        float x = me->GetPositionX();
        float y = me->GetPositionY() - 10.0f;
        float z = me->GetMap()->GetHeight(me->GetPhaseShift(), x, y, 400.0f);
        summon->GetMotionMaster()->MoveJump(x, y, z, 10.0f, 20.0f);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    void StopSpawning()
    {
        me->RemoveAurasDueToSpell(SPELL_PERIODIC_SPAWN_SWARMER);
        me->RemoveAurasDueToSpell(SPELL_PERIODIC_SPAWN_SABOTEUR);
    }

    SummonList _summons;
};

// 56883 - Viscous Fluid Stalker: standing in the fluid weakens the player and empowers Ri'mok
struct npc_viscous_fluid : public ScriptedAI
{
    npc_viscous_fluid(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.Reset();
        _events.ScheduleEvent(EVENT_CHECK_PLAYERS, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_CHECK_PLAYERS)
            return;

        if (Player* player = me->SelectNearestPlayer(5.0f))
        {
            if (Creature* rimok = _instance ? _instance->GetCreature(BOSS_RIMOK) : nullptr)
            {
                if (rimok->IsAlive() && rimok->IsInCombat())
                {
                    me->AddAura(SPELL_VISCOUS_FLUID_DMG_UP, rimok);
                    me->AddAura(SPELL_VISCOUS_FLUID_DMG_DOWN, player);
                }
            }
        }

        _events.ScheduleEvent(EVENT_CHECK_PLAYERS, 1s);
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

// 120202 - Bombard (triggered every 1.5 s by the 120559 Bombard aura of the Krik'thik Saboteur and of the Sik'thik Amberwing)
// The dummy picks one enemy of the bomber; the 120561 aimed at it fires the actual 120199 missile
class spell_mantid_bombard : public SpellScript
{
    PrepareSpellScript(spell_mantid_bombard);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BOMBARD_PROTECTION });
    }

    void HandleCast()
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        if (Unit* target = caster->AI()->SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
            caster->CastSpell(target, SPELL_BOMBARD_PROTECTION, true);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_mantid_bombard::HandleCast);
    }
};

void AddSC_boss_commander_rimok()
{
    RegisterGateSettingSunCreatureAI(boss_commander_rimok);
    RegisterGateSettingSunCreatureAI(npc_krikthik_swarmer);
    RegisterGateSettingSunCreatureAI(npc_krikthik_saboteur);
    RegisterGateSettingSunCreatureAI(npc_add_generator);
    RegisterGateSettingSunCreatureAI(npc_viscous_fluid);
    RegisterSpellScript(spell_mantid_bombard);
}
