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
 * Erunak Stonespeaker is ridden by Mindbender Ghur'sha. At 50% Ghur'sha leaves him, Erunak turns friendly and the encounter
 * (Mindbender Ghur'sha's boss state) continues against Ghur'sha alone, who mind controls players until they drop to half health.
 */

#include "ScriptMgr.h"
#include "throne_of_the_tides.h"
#include "InstanceScript.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"

enum ErunakTexts
{
    // Erunak Stonespeaker
    SAY_ERUNAK_FREED    = 0,
    SAY_ERUNAK_VICTORY  = 1,

    // Mindbender Ghur'sha
    SAY_GHURSHA_FREED   = 0,
    SAY_GHURSHA_ENSLAVE = 1,
    SAY_GHURSHA_SLAY    = 2,
    SAY_GHURSHA_DEATH   = 3
};

enum ErunakSpells
{
    // Erunak Stonespeaker
    SPELL_EARTH_SHARDS          = 84931,
    SPELL_EARTH_SHARDS_AURA     = 84935,
    SPELL_EMBERSTRIKE           = 76165,
    SPELL_LAVA_BOLT             = 76171,
    SPELL_MAGMA_SPLASH          = 76170,

    // Mindbender Ghur'sha
    SPELL_ENSLAVE               = 76207,
    SPELL_ENSLAVE_BUFF          = 76213,
    SPELL_ENSLAVE_VEHICLE       = 76206,
    SPELL_ABSORB_MAGIC          = 76307,
    SPELL_MIND_FOG              = 76234,
    SPELL_UNRELENTING_AGONY     = 76339,

    // Mind Fog
    SPELL_MIND_FOG_AURA         = 76230,
    SPELL_MIND_FOG_VISUAL       = 76231
};

enum ErunakEvents
{
    // Erunak Stonespeaker
    EVENT_EARTH_SHARDS = 1,
    EVENT_EMBERSTRIKE,
    EVENT_LAVA_BOLT,
    EVENT_MAGMA_SPLASH,
    EVENT_BOARD,

    // Mindbender Ghur'sha
    EVENT_ENSLAVE,
    EVENT_CHECK_ENSLAVE,
    EVENT_ABSORB_MAGIC,
    EVENT_MIND_FOG,
    EVENT_UNRELENTING_AGONY
};

enum ErunakActions
{
    // Erunak Stonespeaker
    ACTION_ERUNAK_RESET     = 1,
    ACTION_GHURSHA_DEFEATED,

    // Mindbender Ghur'sha
    ACTION_GHURSHA_RELEASE
};

struct boss_erunak_stonespeaker : public ScriptedAI
{
    boss_erunak_stonespeaker(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(me), _freed(false) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();

        if (_instance->GetBossState(BOSS_MINDBENDER_GURSHA) == DONE)
        {
            SetFreed();
            return;
        }

        _freed = false;
        me->SetStandState(UNIT_STAND_STATE_STAND);
        _events.ScheduleEvent(EVENT_BOARD, 1s);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _instance->SetBossState(BOSS_MINDBENDER_GURSHA, IN_PROGRESS);
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        _events.ScheduleEvent(EVENT_MAGMA_SPLASH, 6s);
        _events.ScheduleEvent(EVENT_EARTH_SHARDS, 8s);
        _events.ScheduleEvent(EVENT_EMBERSTRIKE, 11s);
        _events.ScheduleEvent(EVENT_LAVA_BOLT, 13s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_freed)
            return;

        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _instance->SetBossState(BOSS_MINDBENDER_GURSHA, FAIL);
        ScriptedAI::EnterEvadeMode(why);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ERUNAK_RESET:
                // Ghur'sha wiped the group after leaving Erunak: both come back as they started
                me->RestoreFaction();
                me->DespawnOrUnsummon(0s, 5s);
                break;
            case ACTION_GHURSHA_DEFEATED:
                Talk(SAY_ERUNAK_VICTORY);
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        if (summon->GetEntry() == NPC_EARTH_SHARDS)
        {
            summon->CastSpell(summon, SPELL_EARTH_SHARDS_AURA, true);
            summon->DespawnOrUnsummon(8s);
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_freed)
        {
            damage = 0;
            return;
        }

        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;

        if (me->HealthBelowPctDamaged(50, damage))
            ReleaseFromGhursha();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_freed)
            return;

        if (!me->IsEngaged())
        {
            _events.Update(diff);
            if (_events.ExecuteEvent() == EVENT_BOARD && !BoardGhursha())
                _events.ScheduleEvent(EVENT_BOARD, 1s);
        }

        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MAGMA_SPLASH:
                    DoCastSelf(SPELL_MAGMA_SPLASH);
                    _events.Repeat(13s);
                    break;
                case EVENT_EARTH_SHARDS:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_EARTH_SHARDS);
                    _events.Repeat(20s);
                    break;
                case EVENT_EMBERSTRIKE:
                    DoCastVictim(SPELL_EMBERSTRIKE);
                    _events.Repeat(11s);
                    break;
                case EVENT_LAVA_BOLT:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_LAVA_BOLT);
                    _events.Repeat(14s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    // Returns false while Ghur'sha has not respawned yet
    bool BoardGhursha()
    {
        Creature* ghursha = _instance->GetCreature(BOSS_MINDBENDER_GURSHA);
        if (!ghursha || !ghursha->IsAlive())
            return false;

        if (ghursha->GetVehicleBase() != me)
            ghursha->EnterVehicle(me, 0);
        return true;
    }

    void ReleaseFromGhursha()
    {
        Creature* ghursha = _instance->GetCreature(BOSS_MINDBENDER_GURSHA);

        SetFreed();
        Talk(SAY_ERUNAK_FREED);

        if (ghursha && ghursha->IsAIEnabled())
        {
            ghursha->ExitVehicle();
            ghursha->AI()->DoAction(ACTION_GHURSHA_RELEASE);
        }
    }

    void SetFreed()
    {
        _freed = true;
        _events.Reset();
        _summons.DespawnAll();
        me->InterruptNonMeleeSpells(true);
        me->CombatStop(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetFaction(FACTION_FRIENDLY);
        me->SetImmuneToAll(true);
        me->SetStandState(UNIT_STAND_STATE_KNEEL);
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    InstanceScript* _instance;
    SummonList _summons;
    EventMap _events;
    bool _freed;
};

struct boss_mindbender_ghursha : public BossAI
{
    boss_mindbender_ghursha(Creature* creature) : BossAI(creature, BOSS_MINDBENDER_GURSHA), _released(false) { }

    void Reset() override
    {
        // Riding Erunak: the encounter state belongs to him until Ghur'sha jumps off
        events.Reset();
        summons.DespawnAll();
        _released = false;
        _enslaveTargetGUID.Clear();
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->SetImmuneToPC(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_GHURSHA_RELEASE || _released)
            return;

        // Leaves Erunak and takes over the fight
        _released = true;
        me->RemoveUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
        Talk(SAY_GHURSHA_FREED);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_ENSLAVE, 5s);
        ScheduleAbilities();
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* who) override
    {
        // Combat picked up through Erunak while still riding him does not start anything
        if (_released)
            BossAI::JustEngagedWith(who);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_GHURSHA_SLAY);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (!_released)
        {
            me->CombatStop(true);
            return;
        }

        ReleaseEnslaveTarget();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->SetBossState(BOSS_MINDBENDER_GURSHA, FAIL);
        if (Creature* erunak = instance->GetCreature(DATA_ERUNAK_STONESPEAKER))
            if (erunak->IsAIEnabled())
                erunak->AI()->DoAction(ACTION_ERUNAK_RESET);

        summons.DespawnAll();
        _DespawnAtEvade(5s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        ReleaseEnslaveTarget();
        _JustDied();
        Talk(SAY_GHURSHA_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        if (Creature* erunak = instance->GetCreature(DATA_ERUNAK_STONESPEAKER))
            if (erunak->IsAIEnabled())
                erunak->AI()->DoAction(ACTION_GHURSHA_DEFEATED);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        if (summon->GetEntry() == NPC_MIND_FOG)
        {
            summon->SetReactState(REACT_PASSIVE);
            summon->CastSpell(summon, SPELL_MIND_FOG_AURA, true);
            summon->CastSpell(summon, SPELL_MIND_FOG_VISUAL, true);
            summon->DespawnOrUnsummon(20s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_released)
            return;

        // While riding a player Ghur'sha only waits for the victim to be brought below half health
        if (!_enslaveTargetGUID.IsEmpty())
        {
            events.Update(diff);
            if (events.ExecuteEvent() == EVENT_CHECK_ENSLAVE)
            {
                Unit* target = ObjectAccessor::GetUnit(*me, _enslaveTargetGUID);
                if (!target || !target->IsAlive() || target->HealthBelowPct(50) || !target->HasAura(SPELL_ENSLAVE, me->GetGUID()))
                {
                    ReleaseEnslaveTarget();
                    ScheduleAbilities();
                    events.ScheduleEvent(EVENT_ENSLAVE, 45s);
                }
                else
                    events.ScheduleEvent(EVENT_CHECK_ENSLAVE, 500ms);
            }
            return;
        }

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENSLAVE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                    {
                        events.Reset();
                        _enslaveTargetGUID = target->GetGUID();
                        target->CastSpell(target, SPELL_ENSLAVE_VEHICLE, true);
                        target->CastSpell(target, SPELL_ENSLAVE_BUFF, true);
                        DoCast(target, SPELL_ENSLAVE, true);
                        Talk(SAY_GHURSHA_ENSLAVE);
                        events.ScheduleEvent(EVENT_CHECK_ENSLAVE, 1s);
                        return;
                    }
                    events.Repeat(5s);
                    break;
                case EVENT_ABSORB_MAGIC:
                    DoCastSelf(SPELL_ABSORB_MAGIC);
                    events.Repeat(15s, 20s);
                    break;
                case EVENT_MIND_FOG:
                    DoCastSelf(SPELL_MIND_FOG);
                    events.Repeat(18s);
                    break;
                case EVENT_UNRELENTING_AGONY:
                    DoCastSelf(SPELL_UNRELENTING_AGONY);
                    events.Repeat(20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ScheduleAbilities()
    {
        events.ScheduleEvent(EVENT_MIND_FOG, 6s, 12s);
        events.ScheduleEvent(EVENT_UNRELENTING_AGONY, 10s);
        events.ScheduleEvent(EVENT_ABSORB_MAGIC, 20s);
    }

    void ReleaseEnslaveTarget()
    {
        if (_enslaveTargetGUID.IsEmpty())
            return;

        if (Unit* target = ObjectAccessor::GetUnit(*me, _enslaveTargetGUID))
        {
            target->RemoveAurasDueToSpell(SPELL_ENSLAVE, me->GetGUID());
            target->RemoveAurasDueToSpell(SPELL_ENSLAVE_BUFF);
            target->RemoveAurasDueToSpell(SPELL_ENSLAVE_VEHICLE);
        }

        if (me->GetVehicleBase())
            me->ExitVehicle();

        _enslaveTargetGUID.Clear();
    }

    ObjectGuid _enslaveTargetGUID;
    bool _released;
};

void AddSC_boss_erunak_stonespeaker()
{
    RegisterThroneOfTheTidesCreatureAI(boss_erunak_stonespeaker);
    RegisterThroneOfTheTidesCreatureAI(boss_mindbender_ghursha);
}
