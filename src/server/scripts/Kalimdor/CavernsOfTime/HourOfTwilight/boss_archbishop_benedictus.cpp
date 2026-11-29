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
#include "hour_of_twilight.h"
#include "Containers.h"
#include "GridNotifiers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum BenedictusSpells
{
    // Phase one
    SPELL_SMITE                         = 104503,
    SPELL_RIGHTEOUS_SHEAR               = 103151,
    SPELL_PURIFYING_LIGHT               = 103565,
    SPELL_PURIFYING_LIGHT_SUMMON_1      = 103584,
    SPELL_PURIFYING_LIGHT_SUMMON_2      = 103585,
    SPELL_PURIFYING_LIGHT_SUMMON_3      = 103586,

    // Phase two
    SPELL_TWILIGHT_EPIPHANY             = 103754,
    SPELL_TWILIGHT_EPIPHANY_SCREEN      = 103755,
    SPELL_TWILIGHT_BLAST                = 104504,
    SPELL_TWILIGHT_SHEAR                = 103363,
    SPELL_CORRUPTING_TWILIGHT           = 103767,
    SPELL_CORRUPTING_TWILIGHT_SUMMON_1  = 103770,
    SPELL_CORRUPTING_TWILIGHT_SUMMON_2  = 103771,
    SPELL_CORRUPTING_TWILIGHT_SUMMON_3  = 103772,

    // Holy Shield
    SPELL_HOLY_WALL                     = 102629,

    // Purifying Light, Corrupting Twilight
    SPELL_PURIFYING_LIGHT_VISUAL        = 103578,
    SPELL_PURIFYING_BLAST               = 103648,
    SPELL_CORRUPTING_TWILIGHT_VISUAL    = 103769,
    SPELL_TWILIGHT_BOLT                 = 103776,

    // Purifying Blast, Twilight Blast
    SPELL_PURIFIED                      = 103654,
    SPELL_TWILIGHT                      = 103774,

    // Wave of Virtue, Wave of Twilight
    SPELL_WAVE_OF_VIRTUE                = 103678,
    SPELL_WAVE_OF_TWILIGHT              = 103780,

    // Water Shell
    SPELL_WATER_SHELL                   = 103744
};

enum BenedictusTexts
{
    // Archbishop Benedictus
    SAY_INTRO_1                         = 0,
    SAY_INTRO_2                         = 1,
    SAY_WAVE_OF_VIRTUE                  = 2,
    SAY_WAVE_OF_TWILIGHT                = 3,

    // Thrall
    SAY_THRALL_INTRO_1                  = 0,
    SAY_THRALL_INTRO_2                  = 1
};

enum BenedictusEvents
{
    // Intro
    EVENT_INTRO_THRALL_1                = 1,
    EVENT_INTRO_THRALL_2,
    EVENT_INTRO_2,
    EVENT_TURN_HOSTILE,

    // Phase one
    EVENT_SMITE,
    EVENT_RIGHTEOUS_SHEAR,
    EVENT_PURIFYING_LIGHT,
    EVENT_WAVE_OF_VIRTUE,

    // Phase two
    EVENT_TWILIGHT_BLAST,
    EVENT_TWILIGHT_SHEAR,
    EVENT_CORRUPTING_TWILIGHT,
    EVENT_WAVE_OF_TWILIGHT,

    EVENT_CHECK_PLAYERS,

    // Orbs and Water Shell
    EVENT_ORB_VISUAL,
    EVENT_ORB_BLAST,
    EVENT_ORB_DESPAWN,
    EVENT_WATER_SHELL
};

enum BenedictusMisc
{
    EVENT_GROUP_PHASE_ONE               = 1
};

Position const WaveSpawnPos = { 3483.79f, 229.25f, -120.10f, 0.614074f };
Position const WaveEndPos   = { 3606.74f, 301.41f, -120.10f };

// 54938 - Archbishop Benedictus
struct boss_archbishop_benedictus : public BossAI
{
    boss_archbishop_benedictus(Creature* creature) : BossAI(creature, BOSS_ARCHBISHOP_BENEDICTUS), _introStarted(false), _introDone(false),
        _twilightPhase(false) { }

    void Reset() override
    {
        _Reset();
        _twilightPhase = false;
        _introStarted = false;
        _introEvents.Reset();
        Cleanup();

        // He keeps up his act until the group reaches him
        me->RestoreFaction();
        me->SetReactState(REACT_PASSIVE);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_introStarted || !who->IsPlayer() || who->ToPlayer()->IsGameMaster() || me->IsEngaged())
            return;

        if (instance->GetBossState(BOSS_ASIRA_DAWNSLAYER) != DONE || !me->IsWithinDistInMap(who, 30.0f) || !me->IsWithinLOSInMap(who))
            return;

        _introStarted = true;
        if (_introDone)
        {
            _introEvents.ScheduleEvent(EVENT_TURN_HOSTILE, 2s);
            return;
        }

        Talk(SAY_INTRO_1);
        _introEvents.ScheduleEvent(EVENT_INTRO_THRALL_1, 6s);
        _introEvents.ScheduleEvent(EVENT_INTRO_THRALL_2, 12s);
        _introEvents.ScheduleEvent(EVENT_INTRO_2, 18s);
        _introEvents.ScheduleEvent(EVENT_TURN_HOSTILE, 23s);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return target->GetEntry() != NPC_THRALL_BENEDICTUS && BossAI::CanAIAttack(target);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        if (Creature* holyShield = instance->GetCreature(DATA_HOLY_SHIELD))
            me->AddAura(SPELL_HOLY_WALL, holyShield);
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_BENEDICTUS))
            thrall->AI()->DoAction(ACTION_THRALL_ENCOUNTER_START);

        events.ScheduleEvent(EVENT_SMITE, 4s, EVENT_GROUP_PHASE_ONE);
        events.ScheduleEvent(EVENT_RIGHTEOUS_SHEAR, 7s, EVENT_GROUP_PHASE_ONE);
        events.ScheduleEvent(EVENT_PURIFYING_LIGHT, 10s, EVENT_GROUP_PHASE_ONE);
        events.ScheduleEvent(EVENT_WAVE_OF_VIRTUE, 30s, EVENT_GROUP_PHASE_ONE);
        events.ScheduleEvent(EVENT_CHECK_PLAYERS, 2s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_twilightPhase || !me->HealthBelowPctDamaged(60, damage))
            return;

        // Benedictus reveals himself as the Twilight Prophet
        _twilightPhase = true;
        events.CancelEventGroup(EVENT_GROUP_PHASE_ONE);
        summons.DespawnEntry(NPC_PURIFYING_LIGHT);
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_BENEDICTUS))
            thrall->AI()->DoAction(ACTION_THRALL_TWILIGHT_EPIPHANY);
        DoCastSelf(SPELL_TWILIGHT_EPIPHANY);

        events.ScheduleEvent(EVENT_TWILIGHT_BLAST, 15s);
        events.ScheduleEvent(EVENT_TWILIGHT_SHEAR, 19s);
        events.ScheduleEvent(EVENT_CORRUPTING_TWILIGHT, 22s);
        events.ScheduleEvent(EVENT_WAVE_OF_TWILIGHT, 40s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_BENEDICTUS))
            thrall->AI()->DoAction(ACTION_THRALL_ENCOUNTER_RESET);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        Cleanup();
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_BENEDICTUS))
            thrall->AI()->DoAction(ACTION_THRALL_ENCOUNTER_DONE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
            UpdateIntro(diff);

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SMITE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_SMITE);
                    events.Repeat(14s);
                    break;
                case EVENT_RIGHTEOUS_SHEAR:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_RIGHTEOUS_SHEAR);
                    events.Repeat(20s);
                    break;
                case EVENT_PURIFYING_LIGHT:
                    DoCastSelf(SPELL_PURIFYING_LIGHT_SUMMON_1, true);
                    DoCastSelf(SPELL_PURIFYING_LIGHT_SUMMON_2, true);
                    DoCastSelf(SPELL_PURIFYING_LIGHT_SUMMON_3, true);
                    DoCastSelf(SPELL_PURIFYING_LIGHT);
                    events.Repeat(45s);
                    break;
                case EVENT_WAVE_OF_VIRTUE:
                    Talk(SAY_WAVE_OF_VIRTUE);
                    me->SummonCreature(NPC_WAVE_OF_VIRTUE, WaveSpawnPos, TEMPSUMMON_TIMED_DESPAWN, 10s);
                    if (Creature* thrall = instance->GetCreature(DATA_THRALL_BENEDICTUS))
                        thrall->AI()->DoAction(ACTION_THRALL_WAVE_OF_VIRTUE);
                    events.Repeat(45s);
                    break;
                case EVENT_TWILIGHT_BLAST:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_TWILIGHT_BLAST);
                    events.Repeat(14s);
                    break;
                case EVENT_TWILIGHT_SHEAR:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_TWILIGHT_SHEAR);
                    events.Repeat(20s);
                    break;
                case EVENT_CORRUPTING_TWILIGHT:
                    DoCastSelf(SPELL_CORRUPTING_TWILIGHT_SUMMON_1, true);
                    DoCastSelf(SPELL_CORRUPTING_TWILIGHT_SUMMON_2, true);
                    DoCastSelf(SPELL_CORRUPTING_TWILIGHT_SUMMON_3, true);
                    DoCastSelf(SPELL_CORRUPTING_TWILIGHT);
                    events.Repeat(45s);
                    break;
                case EVENT_WAVE_OF_TWILIGHT:
                    Talk(SAY_WAVE_OF_TWILIGHT);
                    me->SummonCreature(NPC_WAVE_OF_TWILIGHT, WaveSpawnPos, TEMPSUMMON_TIMED_DESPAWN, 10s);
                    events.Repeat(45s);
                    break;
                case EVENT_CHECK_PLAYERS:
                    if (!me->SelectNearestPlayer(100.0f))
                    {
                        EnterEvadeMode(EvadeReason::NoHostiles);
                        return;
                    }
                    events.Repeat(2s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void UpdateIntro(uint32 diff)
    {
        _introEvents.Update(diff);
        while (uint32 eventId = _introEvents.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_INTRO_THRALL_1:
                case EVENT_INTRO_THRALL_2:
                    if (Creature* thrall = instance->GetCreature(DATA_THRALL_BENEDICTUS))
                        thrall->AI()->Talk(eventId == EVENT_INTRO_THRALL_1 ? SAY_THRALL_INTRO_1 : SAY_THRALL_INTRO_2);
                    break;
                case EVENT_INTRO_2:
                    Talk(SAY_INTRO_2);
                    break;
                case EVENT_TURN_HOSTILE:
                    _introDone = true;
                    me->SetFaction(FACTION_MONSTER);
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Player* player = me->SelectNearestPlayer(60.0f))
                        AttackStart(player);
                    else
                        _introStarted = false;
                    break;
                default:
                    break;
            }
        }
    }

    void Cleanup()
    {
        if (!me->IsInWorld())
            return;

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TWILIGHT_EPIPHANY_SCREEN);
        if (Creature* holyShield = instance->GetCreature(DATA_HOLY_SHIELD))
            holyShield->RemoveAurasDueToSpell(SPELL_HOLY_WALL);

        // Left behind by the orbs and by Thrall, not summoned by Benedictus himself
        for (uint32 entry : { NPC_PURIFYING_BLAST, NPC_TWILIGHT_BLAST, NPC_WATER_SHELL })
        {
            std::list<Creature*> leftovers;
            me->GetCreatureListWithEntryInGrid(leftovers, entry, 200.0f);
            for (Creature* leftover : leftovers)
                leftover->DespawnOrUnsummon();
        }
    }

    EventMap _introEvents;
    bool _introStarted;
    bool _introDone;
    bool _twilightPhase;
};

// 55377 - Purifying Light
// 55467 - Corrupting Twilight
struct npc_benedictus_orb : public ScriptedAI
{
    npc_benedictus_orb(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // The orbs rise above the Archbishop, then hurl themselves at a player
        me->SetDisableGravity(true);
        Position pos = me->GetPosition();
        pos.m_positionZ += 5.0f;
        me->GetMotionMaster()->MovePoint(0, pos, false);
        _events.ScheduleEvent(EVENT_ORB_VISUAL, 2s);
        _events.ScheduleEvent(EVENT_ORB_BLAST, 8s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            bool const light = me->GetEntry() == NPC_PURIFYING_LIGHT;
            switch (eventId)
            {
                case EVENT_ORB_VISUAL:
                    DoCastSelf(light ? SPELL_PURIFYING_LIGHT_VISUAL : SPELL_CORRUPTING_TWILIGHT_VISUAL, true);
                    break;
                case EVENT_ORB_BLAST:
                {
                    std::list<Player*> players;
                    me->GetPlayerListInGrid(players, 100.0f);
                    players.remove_if([](Player const* player) { return !player->IsAlive() || player->IsGameMaster(); });
                    if (!players.empty())
                        DoCast(Trinity::Containers::SelectRandomContainerElement(players), light ? SPELL_PURIFYING_BLAST : SPELL_TWILIGHT_BOLT, true);
                    me->RemoveAurasDueToSpell(light ? SPELL_PURIFYING_LIGHT_VISUAL : SPELL_CORRUPTING_TWILIGHT_VISUAL);
                    // Stay a few seconds so the missile is not lost with its caster
                    _events.ScheduleEvent(EVENT_ORB_DESPAWN, 5s);
                    break;
                }
                case EVENT_ORB_DESPAWN:
                    me->DespawnOrUnsummon();
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 55427 - Purifying Blast
// 55468 - Twilight Blast
struct npc_benedictus_blast : public ScriptedAI
{
    npc_benedictus_blast(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(me->GetEntry() == NPC_PURIFYING_BLAST ? SPELL_PURIFIED : SPELL_TWILIGHT, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 55441 - Wave of Virtue
// 55469 - Wave of Twilight
struct npc_benedictus_wave : public ScriptedAI
{
    npc_benedictus_wave(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // The wave sweeps across the hall, its aura strikes and knocks back everyone in the way
        DoCastSelf(me->GetEntry() == NPC_WAVE_OF_VIRTUE ? SPELL_WAVE_OF_VIRTUE : SPELL_WAVE_OF_TWILIGHT, true);
        me->SetSpeedRate(MOVE_RUN, 2.0f);
        me->GetMotionMaster()->MovePoint(0, WaveEndPos, false);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 55447 - Water Shell
struct npc_hour_of_twilight_water_shell : public ScriptedAI
{
    npc_hour_of_twilight_water_shell(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_WATER_SHELL, 250ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_WATER_SHELL)
        {
            // Shelters the players inside from the Wave of Virtue
            DoCastSelf(SPELL_WATER_SHELL, true);
            _events.Repeat(500ms);
        }
    }

private:
    EventMap _events;
};

// 103684 - Wave of Virtue
class spell_benedictus_wave_of_virtue : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(Trinity::UnitAuraCheck(true, SPELL_WATER_SHELL));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_benedictus_wave_of_virtue::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_benedictus_wave_of_virtue::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

void AddSC_boss_archbishop_benedictus()
{
    RegisterHourOfTwilightAI(boss_archbishop_benedictus);
    RegisterHourOfTwilightAI(npc_benedictus_orb);
    RegisterHourOfTwilightAI(npc_benedictus_blast);
    RegisterHourOfTwilightAI(npc_benedictus_wave);
    RegisterHourOfTwilightAI(npc_hour_of_twilight_water_shell);
    RegisterSpellScript(spell_benedictus_wave_of_virtue);
}
