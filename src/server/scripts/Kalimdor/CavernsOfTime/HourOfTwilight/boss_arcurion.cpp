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
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include <array>

enum ArcurionSpells
{
    SPELL_HAND_OF_FROST                 = 102593,
    SPELL_CHAINS_OF_FROST               = 102582,
    SPELL_ICY_TOMB                      = 103252,   // Thrall: stun 103251, summons the Icy Tomb through 103250 / 103249
    SPELL_TORRENT_OF_FROST               = 104050,
    SPELL_ARCURION_SPAWN_VISUAL         = 104767,

    // Frozen Servitor and Icy Tomb
    SPELL_ICY_BOULDER                   = 102198,
    SPELL_FROZEN_SERVITOR_SPAWN_VISUAL  = 103595,
    SPELL_ICY_TOMB_STUN                 = 103251,
    SPELL_ICY_TOMB_SUMMON_TRIGGER       = 103250
};

enum ArcurionTexts
{
    SAY_INTRO                           = 0,
    SAY_AGGRO                           = 1,
    SAY_ICY_TOMB                        = 2,
    SAY_TORRENT_OF_FROST                = 3,
    SAY_SLAY                            = 4,
    SAY_DEATH                           = 5
};

enum ArcurionEvents
{
    // Intro
    EVENT_ATTACK                        = 1,

    // Fight
    EVENT_HAND_OF_FROST,
    EVENT_CHAINS_OF_FROST,
    EVENT_ICY_TOMB,
    EVENT_SUMMON_FROZEN_SERVITOR,
    EVENT_CHECK_PLAYERS,

    // Frozen Servitor
    EVENT_SERVITOR_ICY_BOULDER
};

constexpr uint32 const FrozenServitorSlots = 6;

// Ledges of the valley the Frozen Servitors are called to
std::array<Position, FrozenServitorSlots> const FrozenServitorPos =
{ {
    { 4800.29f, 35.24f, 100.50f, 2.028816f },
    { 4822.10f, 43.99f, 107.57f, 2.824868f },
    { 4829.50f, 55.76f, 108.94f, 2.670581f },
    { 4771.84f, 110.14f, 121.63f, 4.957147f },
    { 4752.54f, 88.83f, 111.87f, 5.776895f },
    { 4783.87f, 116.55f, 126.67f, 5.145265f }
} };

// 54590 - Arcurion
struct boss_arcurion : public BossAI
{
    boss_arcurion(Creature* creature) : BossAI(creature, BOSS_ARCURION), _revealed(false), _torrentOfFrost(false) { }

    void Reset() override
    {
        _Reset();
        _torrentOfFrost = false;
        _servitors.fill(ObjectGuid::Empty);
        FreeThrall();
        UpdateRevealState();
    }

    void JustAppeared() override
    {
        UpdateRevealState();
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_BOSS_REVEAL || _revealed || instance->GetBossState(BOSS_ARCURION) == DONE)
            return;

        _revealed = true;
        me->SetVisible(true);
        DoCastSelf(SPELL_ARCURION_SPAWN_VISUAL);
        Talk(SAY_INTRO);
        _introEvents.ScheduleEvent(EVENT_ATTACK, 4s);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        // Thrall keeps the servitors busy, the group has to deal with Arcurion
        return target->GetEntry() != NPC_THRALL_ARCURION && BossAI::CanAIAttack(target);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_ARCURION))
            thrall->AI()->DoAction(ACTION_THRALL_ENCOUNTER_START);

        events.ScheduleEvent(EVENT_HAND_OF_FROST, 2s);
        events.ScheduleEvent(EVENT_SUMMON_FROZEN_SERVITOR, 1s);
        events.ScheduleEvent(EVENT_ICY_TOMB, 30s);
        events.ScheduleEvent(EVENT_CHAINS_OF_FROST, 45s);
        events.ScheduleEvent(EVENT_CHECK_PLAYERS, 2s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_torrentOfFrost || !me->HealthBelowPctDamaged(30, damage))
            return;

        _torrentOfFrost = true;
        events.CancelEvent(EVENT_SUMMON_FROZEN_SERVITOR);
        events.CancelEvent(EVENT_ICY_TOMB);
        events.CancelEvent(EVENT_CHAINS_OF_FROST);
        summons.DespawnEntry(NPC_FROZEN_SERVITOR_ARCURION);
        FreeThrall();
        Talk(SAY_TORRENT_OF_FROST);
        DoCastSelf(SPELL_TORRENT_OF_FROST);
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_ARCURION))
            thrall->AI()->DoAction(ACTION_THRALL_ARCURION_TORRENT);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_ARCURION))
            thrall->AI()->DoAction(ACTION_THRALL_ENCOUNTER_RESET);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        FreeThrall();
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_ARCURION))
            thrall->AI()->DoAction(ACTION_THRALL_ENCOUNTER_DONE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
        {
            _introEvents.Update(diff);
            if (_introEvents.ExecuteEvent() == EVENT_ATTACK)
            {
                SetAttackable();
                if (Player* player = me->SelectNearestPlayer(100.0f))
                    AttackStart(player);
            }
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
                case EVENT_HAND_OF_FROST:
                    // Arcurion hurls frost at those he cannot strike
                    if (Unit* victim = me->GetVictim())
                        if (!me->IsWithinMeleeRange(victim))
                            DoCast(victim, SPELL_HAND_OF_FROST);
                    events.Repeat(2s);
                    break;
                case EVENT_ICY_TOMB:
                    if (Creature* thrall = instance->GetCreature(DATA_THRALL_ARCURION))
                    {
                        if (!thrall->HasAura(SPELL_ICY_TOMB_STUN))
                        {
                            Talk(SAY_ICY_TOMB);
                            DoCast(thrall, SPELL_ICY_TOMB);
                        }
                    }
                    events.Repeat(30s);
                    break;
                case EVENT_CHAINS_OF_FROST:
                    DoCastSelf(SPELL_CHAINS_OF_FROST);
                    events.Repeat(45s);
                    break;
                case EVENT_SUMMON_FROZEN_SERVITOR:
                    SummonFrozenServitor();
                    events.Repeat(4s);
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
    void UpdateRevealState()
    {
        if (_revealed)
        {
            SetAttackable();
            return;
        }

        // Arcurion waits in the ice until Thrall calls him out
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        me->SetUninteractible(true);
        if (me->IsInWorld())
            me->SetVisible(false);
    }

    void SetAttackable()
    {
        me->SetUninteractible(false);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    // One Frozen Servitor per ledge, a ledge is called again once its servitor fell
    void SummonFrozenServitor()
    {
        for (uint32 i = 0; i < FrozenServitorSlots; ++i)
        {
            Creature* servitor = ObjectAccessor::GetCreature(*me, _servitors[i]);
            if (servitor && servitor->IsAlive())
                continue;

            if (Creature* summon = me->SummonCreature(NPC_FROZEN_SERVITOR_ARCURION, FrozenServitorPos[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s))
                _servitors[i] = summon->GetGUID();
            return;
        }
    }

    void FreeThrall()
    {
        if (!me->IsInWorld())
            return;

        std::list<Creature*> tombs;
        me->GetCreatureListWithEntryInGrid(tombs, NPC_ICY_TOMB, 200.0f);
        for (Creature* tomb : tombs)
            tomb->DespawnOrUnsummon();

        if (Creature* thrall = instance->GetCreature(DATA_THRALL_ARCURION))
        {
            thrall->RemoveAurasDueToSpell(SPELL_ICY_TOMB_SUMMON_TRIGGER);
            thrall->RemoveAurasDueToSpell(SPELL_ICY_TOMB_STUN);
        }
    }

    EventMap _introEvents;
    std::array<ObjectGuid, FrozenServitorSlots> _servitors;
    bool _revealed;
    bool _torrentOfFrost;
};

// 54600 - Frozen Servitor
struct npc_arcurion_frozen_servitor : public ScriptedAI
{
    npc_arcurion_frozen_servitor(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        // The servitors frozen in the cliffs are scenery, only those Arcurion calls fight
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // Thrall and the group must be able to strike them down
        me->SetUninteractible(false);
        DoCastSelf(SPELL_FROZEN_SERVITOR_SPAWN_VISUAL);
        _events.ScheduleEvent(EVENT_SERVITOR_ICY_BOULDER, 3s, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_SERVITOR_ICY_BOULDER)
        {
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 100.0f);
            players.remove_if([](Player const* player) { return !player->IsAlive() || player->IsGameMaster(); });
            if (!players.empty())
                DoCast(Trinity::Containers::SelectRandomContainerElement(players), SPELL_ICY_BOULDER);
            _events.Repeat(5s, 8s);
        }
    }

private:
    EventMap _events;
};

// 54995 - Icy Tomb
struct npc_arcurion_icy_tomb : public ScriptedAI
{
    npc_arcurion_icy_tomb(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // The summon trigger ticks while Thrall is frozen, a single tomb holds him
        std::list<Creature*> tombs;
        me->GetCreatureListWithEntryInGrid(tombs, NPC_ICY_TOMB, 10.0f);
        for (Creature* tomb : tombs)
        {
            if (tomb != me && tomb->IsAlive())
            {
                me->DespawnOrUnsummon();
                return;
            }
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* thrall = _instance->GetCreature(DATA_THRALL_ARCURION))
        {
            thrall->RemoveAurasDueToSpell(SPELL_ICY_TOMB_SUMMON_TRIGGER);
            thrall->RemoveAurasDueToSpell(SPELL_ICY_TOMB_STUN);
        }
        me->DespawnOrUnsummon(2s);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    InstanceScript* _instance;
};

void AddSC_boss_arcurion()
{
    RegisterHourOfTwilightAI(boss_arcurion);
    RegisterHourOfTwilightAI(npc_arcurion_frozen_servitor);
    RegisterHourOfTwilightAI(npc_arcurion_icy_tomb);
}
