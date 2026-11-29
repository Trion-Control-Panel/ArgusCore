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
#include "siege_of_niuzao_temple.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include <algorithm>

enum VojakTexts
{
    // Commander Vo'jak
    SAY_VOJAK_INTRO                 = 0,
    SAY_VOJAK_SWARMERS              = 1,
    SAY_VOJAK_DEMOLISHERS           = 2,
    SAY_VOJAK_WARRIORS              = 3,
    SAY_VOJAK_AMBERWING             = 4,
    SAY_VOJAK_AMBERWING_DEAD        = 5,
    SAY_VOJAK_SEND_ALL_ADDS         = 6,
    SAY_VOJAK_ADDS_DEAD             = 7,
    SAY_VOJAK_AGGRO                 = 8,
    SAY_VOJAK_KILL                  = 9,
    SAY_VOJAK_DEATH                 = 10,

    // Yang Ironclaw
    SAY_YANG_INTRO_1                = 0,
    SAY_YANG_INTRO_2                = 1,
    SAY_YANG_INTRO_3                = 2,
    SAY_YANG_INTRO_4                = 3,
    SAY_YANG_ENCOUNTER_1            = 4,
    SAY_YANG_ENCOUNTER_2            = 5,
    SAY_YANG_ENCOUNTER_3            = 6,
    SAY_YANG_SWARMERS               = 9,
    SAY_YANG_DEMOLISHERS            = 10,
    SAY_YANG_SWARMERS_WARRIOR       = 11,
    SAY_YANG_AMBERWING              = 12,
    SAY_YANG_OUTRO_1                = 13,
    SAY_YANG_OUTRO_2                = 14,
    SAY_YANG_OUTRO_3                = 15,
    SAY_YANG_OUTRO_4                = 16,
    SAY_YANG_OUTRO_5                = 17,
    SAY_YANG_OUTRO_6                = 18
};

enum VojakSpells
{
    SPELL_RISING_SPEED              = 120758,
    SPELL_THOUSAND_BLADES           = 120759,
    SPELL_DASHING_STRIKE            = 120789,
    SPELL_SLOWED                    = 120270,
    SPELL_BOMBARD                   = 120559,
    SPELL_BOMBARD_DAMAGE            = 120200,
    SPELL_CARRY_EXPLOSIVES          = 121986,
    SPELL_DOOR_BREACH               = 127417
};

enum VojakEvents
{
    EVENT_SEND_WAVE                 = 1,
    EVENT_SEND_AMBERWING,
    EVENT_CHECK_WIPE,
    EVENT_MOVE_STAIRS,
    EVENT_RISING_SPEED,
    EVENT_THOUSAND_BLADES,
    EVENT_DASHING_STRIKE,

    // Amberwing
    EVENT_AMBERWING_FLY,
    EVENT_AMBERWING_BOMBARD,
    EVENT_AMBERWING_RETURN,

    // Yang Ironclaw
    EVENT_YANG_GO_HOME,
    EVENT_YANG_INTRO_MOVE,
    EVENT_YANG_INTRO_2,
    EVENT_YANG_INTRO_3,
    EVENT_YANG_INTRO_4,
    EVENT_YANG_ENCOUNTER_2,
    EVENT_YANG_ENCOUNTER_3,
    EVENT_YANG_ENCOUNTER_4,
    EVENT_YANG_OUTRO_2,
    EVENT_YANG_OUTRO_MOVE,
    EVENT_YANG_OUTRO_3,
    EVENT_YANG_OUTRO_4,
    EVENT_YANG_OUTRO_5,
    EVENT_YANG_OUTRO_6
};

enum VojakMisc
{
    WAVE_COUNT                      = 4,
    STAIR_POINT_COUNT               = 22,
    AMBERWING_POINT_COUNT           = 3,
    OUTRO_POINT_COUNT               = 24,

    POINT_AMBERWING_HOME            = 100,
    POINT_YANG_INTRO_1              = 1,
    POINT_YANG_INTRO_2              = 2,
    POINT_YANG_ENCOUNTER            = 3,
    POINT_YANG_OUTRO_FIRST          = 10
};

struct VojakWave
{
    uint8 First;
    uint8 Last;         // exclusive
    uint32 Entry;
    int8 WarriorIndex;  // -1 if the wave has no warrior
};

// The four waves wait on the hill below the platform; the add count after which each next wave is sent
VojakWave const VojakWaves[WAVE_COUNT] =
{
    { 0,  6,  NPC_SIKTHIK_SWARMER,      -1 },
    { 6,  16, NPC_SIKTHIK_DEMOLISHER,   -1 },
    { 16, 22, NPC_SIKTHIK_SWARMER,      22 },
    { 23, 33, NPC_SIKTHIK_DEMOLISHER,   33 }
};
uint8 const WaveKillThresholds[WAVE_COUNT] = { 6, 16, 23, 34 };

Position const VojakAddPos[34] =
{
    { 1492.31f, 5381.32f, 139.523f }, { 1497.94f, 5382.99f, 139.517f }, { 1503.62f, 5384.27f, 138.987f }, { 1529.82f, 5384.92f, 139.999f },
    { 1524.63f, 5385.99f, 139.761f }, { 1518.57f, 5386.58f, 138.899f }, { 1485.81f, 5387.15f, 139.537f }, { 1490.20f, 5388.31f, 139.501f },
    { 1494.62f, 5389.79f, 139.373f }, { 1499.56f, 5390.67f, 139.093f }, { 1534.96f, 5390.47f, 139.256f }, { 1504.10f, 5391.90f, 138.702f },
    { 1531.14f, 5393.00f, 139.114f }, { 1526.45f, 5393.73f, 139.188f }, { 1522.11f, 5394.43f, 139.199f }, { 1517.42f, 5394.66f, 139.189f },
    { 1490.23f, 5395.73f, 140.125f }, { 1496.01f, 5397.63f, 140.189f }, { 1501.61f, 5398.63f, 139.612f }, { 1534.09f, 5398.92f, 139.130f },
    { 1519.44f, 5400.56f, 139.600f }, { 1526.40f, 5400.53f, 139.564f }, { 1498.52f, 5411.15f, 144.389f }, { 1486.66f, 5399.95f, 142.134f },
    { 1490.58f, 5401.87f, 142.353f }, { 1495.18f, 5403.71f, 142.512f }, { 1499.73f, 5404.56f, 141.805f }, { 1504.15f, 5404.81f, 140.792f },
    { 1538.09f, 5404.21f, 139.430f }, { 1517.70f, 5406.80f, 140.215f }, { 1533.31f, 5406.38f, 139.854f }, { 1527.97f, 5406.99f, 140.135f },
    { 1522.76f, 5407.42f, 140.269f }, { 1523.97f, 5414.13f, 141.615f }
};

// Way up the ramps from the hill to the platform
Position const VojakStairPath[STAIR_POINT_COUNT] =
{
    { 1510.37f, 5398.34f, 139.107f }, { 1511.15f, 5387.16f, 138.849f }, { 1512.15f, 5372.63f, 139.076f }, { 1512.45f, 5368.38f, 141.466f },
    { 1513.03f, 5360.00f, 146.222f }, { 1513.87f, 5347.94f, 146.235f }, { 1525.10f, 5349.25f, 146.231f }, { 1536.63f, 5350.18f, 153.412f },
    { 1549.17f, 5351.25f, 161.001f }, { 1563.89f, 5343.66f, 161.214f }, { 1559.63f, 5336.60f, 161.218f }, { 1543.52f, 5331.50f, 161.226f },
    { 1529.81f, 5327.08f, 161.235f }, { 1506.12f, 5325.12f, 161.205f }, { 1496.21f, 5324.86f, 167.331f }, { 1481.91f, 5324.49f, 175.944f },
    { 1470.39f, 5320.62f, 176.124f }, { 1471.60f, 5300.08f, 176.123f }, { 1472.25f, 5293.33f, 179.668f }, { 1483.63f, 5286.94f, 179.770f },
    { 1492.67f, 5288.10f, 184.611f }, { 1502.48f, 5289.37f, 184.711f }
};

Position const AmberwingSummonPos = { 1499.65f, 5427.57f, 148.619f, 0.0f };
Position const AmberwingPath[AMBERWING_POINT_COUNT] =
{
    { 1506.61f, 5394.35f, 159.611f }, { 1512.03f, 5361.56f, 191.747f }, { 1528.78f, 5315.82f, 190.184f }
};

Position const YangIntroPos1 = { 1526.71f, 5306.95f, 184.65f, 0.0f };
Position const YangIntroPos2 = { 1525.85f, 5309.02f, 185.227f, 0.0f };
Position const YangEncounterPos = { 1548.26f, 5312.12f, 184.649f, 0.0f };

// Yang walks down to the gate after the fight
Position const YangOutroPath[OUTRO_POINT_COUNT] =
{
    { 1502.48f, 5289.37f, 184.711f }, { 1492.67f, 5288.10f, 184.611f }, { 1483.63f, 5286.94f, 179.770f }, { 1472.25f, 5293.33f, 179.668f },
    { 1471.60f, 5300.08f, 176.123f }, { 1470.39f, 5320.62f, 176.124f }, { 1481.91f, 5324.49f, 175.944f }, { 1496.21f, 5324.86f, 167.331f },
    { 1506.12f, 5325.12f, 161.205f }, { 1529.81f, 5327.08f, 161.235f }, { 1543.52f, 5331.50f, 161.226f }, { 1559.63f, 5336.60f, 161.218f },
    { 1563.89f, 5343.66f, 161.214f }, { 1549.17f, 5351.25f, 161.001f }, { 1536.63f, 5350.18f, 153.412f }, { 1525.10f, 5349.25f, 146.231f },
    { 1513.87f, 5347.94f, 146.235f }, { 1513.03f, 5360.00f, 146.222f }, { 1512.45f, 5368.38f, 141.466f }, { 1512.15f, 5372.63f, 139.076f },
    { 1510.65f, 5390.22f, 138.841f }, { 1528.56f, 5404.56f, 139.773f }, { 1574.31f, 5412.17f, 137.926f }, { 1617.43f, 5406.74f, 138.722f }
};

Position const BreachingChargePos[3] =
{
    { 1623.115f, 5410.071f, 138.727f }, { 1622.510f, 5403.855f, 138.711f }, { 1622.061f, 5399.151f, 138.725f }
};

static void TalkYang(InstanceScript* instance, uint8 textId)
{
    if (Creature* yang = instance ? instance->GetCreature(DATA_YANG_IRONCLAW) : nullptr)
        if (yang->IsAIEnabled())
            yang->AI()->Talk(textId);
}

static void ActionYang(InstanceScript* instance, int32 action)
{
    if (Creature* yang = instance ? instance->GetCreature(DATA_YANG_IRONCLAW) : nullptr)
        if (yang->IsAIEnabled())
            yang->AI()->DoAction(action);
}

// 61634 - Commander Vo'jak
struct boss_commander_vojak : public BossAI
{
    boss_commander_vojak(Creature* creature) : BossAI(creature, BOSS_COMMANDER_VOJAK), _eventStarted(false), _phaseTwo(false),
        _nextWave(0), _addsDead(0), _stairPoint(0) { }

    void Reset() override
    {
        _Reset();
        _eventStarted = false;
        _phaseTwo = false;
        _nextWave = 0;
        _addsDead = 0;
        _stairPoint = 0;
        for (GuidVector& wave : _waves)
            wave.clear();

        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_START_VOJAK || _eventStarted || !me->IsAlive())
            return;

        // The waves attack first; Vo'jak himself only joins once all of them are dead
        _eventStarted = true;
        instance->SetBossState(BOSS_COMMANDER_VOJAK, IN_PROGRESS);
        GatherWaves();
        Talk(SAY_VOJAK_INTRO);
        events.ScheduleEvent(EVENT_SEND_WAVE, 8100ms);
        events.ScheduleEvent(EVENT_SEND_AMBERWING, 15s);
        events.ScheduleEvent(EVENT_CHECK_WIPE, 2s);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_VOJAK_AGGRO);
        events.ScheduleEvent(EVENT_RISING_SPEED, 2s);
        events.ScheduleEvent(EVENT_THOUSAND_BLADES, 15s, 17s);
        events.ScheduleEvent(EVENT_DASHING_STRIKE, 14s, 16s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_eventStarted)
            ActionYang(instance, ACTION_EVENT_FAILED);

        BossAI::EnterEvadeMode(why);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_VOJAK_KILL);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_VOJAK_DEATH);
        ActionYang(instance, ACTION_START_OUTRO);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (_eventStarted && summon->GetEntry() == NPC_SIKTHIK_AMBERWING)
            Talk(SAY_VOJAK_AMBERWING_DEAD);
    }

    // Sent by every wave add when it dies, whether it is a database spawn or one of our summons
    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != ACTION_WAVE_ADD_DIED || !_eventStarted)
            return;

        bool tracked = false;
        for (GuidVector const& wave : _waves)
            if (std::find(wave.begin(), wave.end(), guid) != wave.end())
                tracked = true;
        if (!tracked)
            return;

        ++_addsDead;
        if (_nextWave < WAVE_COUNT && _addsDead == WaveKillThresholds[_nextWave - 1])
            events.ScheduleEvent(EVENT_SEND_WAVE, 2100ms);
        else if (_addsDead == WaveKillThresholds[WAVE_COUNT - 1])
        {
            Talk(SAY_VOJAK_ADDS_DEAD);
            events.ScheduleEvent(EVENT_MOVE_STAIRS, 2100ms);
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || !_eventStarted || _phaseTwo || id == 0 || id > STAIR_POINT_COUNT)
            return;

        if (id < STAIR_POINT_COUNT)
            events.ScheduleEvent(EVENT_MOVE_STAIRS, 100ms);
        else
            EnterPhaseTwo();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_eventStarted)
            return;

        if (_phaseTwo && !UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SEND_WAVE:
                SendNextWave();
                break;
            case EVENT_SEND_AMBERWING:
                me->SummonCreature(NPC_SIKTHIK_AMBERWING, AmberwingSummonPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 1s);
                break;
            case EVENT_CHECK_WIPE:
                if (!_phaseTwo && !IsAnyPlayerAlive())
                {
                    EnterEvadeMode(EvadeReason::NoHostiles);
                    return;
                }
                events.ScheduleEvent(EVENT_CHECK_WIPE, 2s);
                break;
            case EVENT_MOVE_STAIRS:
                if (_stairPoint < STAIR_POINT_COUNT)
                {
                    me->GetMotionMaster()->MovePoint(_stairPoint + 1, VojakStairPath[_stairPoint]);
                    ++_stairPoint;
                }
                break;
            case EVENT_RISING_SPEED:
                DoCastSelf(SPELL_RISING_SPEED, true);
                events.ScheduleEvent(EVENT_RISING_SPEED, 2s);
                break;
            case EVENT_THOUSAND_BLADES:
                // Spinning shakes off the tar slowing him
                me->RemoveAurasDueToSpell(SPELL_SLOWED);
                DoCastSelf(SPELL_THOUSAND_BLADES);
                events.ScheduleEvent(EVENT_THOUSAND_BLADES, 15s, 17s);
                break;
            case EVENT_DASHING_STRIKE:
                // The charge itself triggers the 120800 impact on arrival
                if (Unit* target = SelectTarget(SelectTargetMethod::MaxDistance, 0, 100.0f, true))
                    DoCast(target, SPELL_DASHING_STRIKE);
                events.ScheduleEvent(EVENT_DASHING_STRIKE, 14s, 16s);
                break;
            default:
                break;
        }
    }

private:
    // The sniffed spawns of the four waves stand exactly on these slots. Reuse an alive add whose home is the slot
    // and only summon the missing ones, so a database that spawns them does not get every add twice.
    void GatherWaves()
    {
        std::list<Creature*> candidates;
        for (uint32 entry : { NPC_SIKTHIK_SWARMER, NPC_SIKTHIK_DEMOLISHER, NPC_SIKTHIK_WARRIOR })
            me->GetCreatureListWithEntryInGrid(candidates, entry, 250.0f);

        GuidSet used;
        auto takeSlot = [&](uint8 waveIndex, uint32 entry, uint8 slot)
        {
            Position const& pos = VojakAddPos[slot];
            for (Creature* add : candidates)
            {
                if (add->GetEntry() != entry || !add->IsAlive() || used.count(add->GetGUID()))
                    continue;
                if (add->GetHomePosition().GetExactDist(&pos) > 2.0f)
                    continue;

                used.insert(add->GetGUID());
                _waves[waveIndex].push_back(add->GetGUID());
                return;
            }

            if (TempSummon* add = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 1s))
                _waves[waveIndex].push_back(add->GetGUID());
        };

        for (uint8 i = 0; i < WAVE_COUNT; ++i)
        {
            VojakWave const& wave = VojakWaves[i];
            for (uint8 slot = wave.First; slot < wave.Last; ++slot)
                takeSlot(i, wave.Entry, slot);

            if (wave.WarriorIndex >= 0)
                takeSlot(i, NPC_SIKTHIK_WARRIOR, uint8(wave.WarriorIndex));
        }
    }

    void SendNextWave()
    {
        if (_nextWave >= WAVE_COUNT)
            return;

        switch (_nextWave)
        {
            case 0:
                Talk(SAY_VOJAK_SWARMERS);
                TalkYang(instance, SAY_YANG_SWARMERS);
                break;
            case 1:
                Talk(SAY_VOJAK_DEMOLISHERS);
                TalkYang(instance, SAY_YANG_DEMOLISHERS);
                break;
            case 2:
                Talk(SAY_VOJAK_WARRIORS);
                TalkYang(instance, SAY_YANG_SWARMERS_WARRIOR);
                break;
            default:
                Talk(SAY_VOJAK_SEND_ALL_ADDS);
                break;
        }

        for (ObjectGuid const& guid : _waves[_nextWave])
            if (Creature* add = ObjectAccessor::GetCreature(*me, guid))
                if (add->IsAlive() && add->IsAIEnabled())
                    add->AI()->DoAction(ACTION_MOVE_STAIRS);

        ++_nextWave;
    }

    void EnterPhaseTwo()
    {
        _phaseTwo = true;
        events.CancelEvent(EVENT_CHECK_WIPE);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();
    }

    bool IsAnyPlayerAlive() const
    {
        bool alive = false;
        me->GetMap()->DoOnPlayers([&alive](Player* player)
        {
            if (player->IsAlive() && !player->IsGameMaster())
                alive = true;
        });
        return alive;
    }

    GuidVector _waves[WAVE_COUNT];
    bool _eventStarted;
    bool _phaseTwo;
    uint8 _nextWave;
    uint8 _addsDead;
    uint8 _stairPoint;
};

// 63106 - Sik'thik Swarmer, 61670 - Sik'thik Demolisher, 61701 - Sik'thik Warrior
// Wait on the hill until Vo'jak sends their wave, then run up to the platform and attack
struct npc_sikthik_vojak_add : public ScriptedAI
{
    npc_sikthik_vojak_add(Creature* creature) : ScriptedAI(creature), _stairPoint(0) { }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        me->ApplySpellImmune(0, IMMUNITY_ID, SPELL_BOMBARD_DAMAGE, true);
        if (me->GetEntry() == NPC_SIKTHIK_DEMOLISHER)
            DoCastSelf(SPELL_CARRY_EXPLOSIVES, true);
    }

    // Back on the hill after a failed attempt: wait for the next one
    void JustReachedHome() override
    {
        _events.Reset();
        _stairPoint = 0;
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* vojak = instance->GetCreature(BOSS_COMMANDER_VOJAK))
                if (vojak->IsAIEnabled())
                    vojak->AI()->SetGUID(me->GetGUID(), ACTION_WAVE_ADD_DIED);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_MOVE_STAIRS || _stairPoint)
            return;

        me->SetWalk(false);
        _events.ScheduleEvent(EVENT_MOVE_STAIRS, 1s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id == 0 || id > STAIR_POINT_COUNT || me->IsEngaged())
            return;

        if (id < STAIR_POINT_COUNT)
            _events.ScheduleEvent(EVENT_MOVE_STAIRS, 100ms);
        else
        {
            me->SetImmuneToPC(false);
            me->SetReactState(REACT_AGGRESSIVE);
            DoZoneInCombat();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_MOVE_STAIRS && _stairPoint < STAIR_POINT_COUNT)
        {
            me->GetMotionMaster()->MovePoint(_stairPoint + 1, VojakStairPath[_stairPoint]);
            ++_stairPoint;
        }

        UpdateVictim();
    }

private:
    EventMap _events;
    uint8 _stairPoint;
};

// 61699 - Sik'thik Amberwing: flies over the platform and bombards it until out of ammunition, then comes back
struct npc_sikthik_amberwing : public ScriptedAI
{
    npc_sikthik_amberwing(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _pathPoint(0) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        me->ApplySpellImmune(0, IMMUNITY_ID, SPELL_BOMBARD_DAMAGE, true);
        me->SetHomePosition(AmberwingSummonPos);
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_AMBERWING_FLY, 1s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id == POINT_AMBERWING_HOME)
            _events.ScheduleEvent(EVENT_AMBERWING_FLY, 5s);
        else if (id < AMBERWING_POINT_COUNT)
            _events.ScheduleEvent(EVENT_AMBERWING_FLY, 100ms);
        else if (id == AMBERWING_POINT_COUNT)
            _events.ScheduleEvent(EVENT_AMBERWING_BOMBARD, 100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_AMBERWING_FLY:
                    if (_pathPoint == 0)
                    {
                        if (Creature* vojak = _instance ? _instance->GetCreature(BOSS_COMMANDER_VOJAK) : nullptr)
                            if (vojak->IsAIEnabled())
                                vojak->AI()->Talk(SAY_VOJAK_AMBERWING);
                        TalkYang(_instance, SAY_YANG_AMBERWING);
                    }
                    if (_pathPoint < AMBERWING_POINT_COUNT)
                    {
                        me->GetMotionMaster()->MovePoint(_pathPoint + 1, AmberwingPath[_pathPoint], false);
                        ++_pathPoint;
                    }
                    break;
                case EVENT_AMBERWING_BOMBARD:
                    DoCastSelf(SPELL_BOMBARD);
                    _events.ScheduleEvent(EVENT_AMBERWING_RETURN, 16s);
                    break;
                case EVENT_AMBERWING_RETURN:
                    // Out of ammunition: fly back to reload
                    _pathPoint = 0;
                    me->GetMotionMaster()->MovePoint(POINT_AMBERWING_HOME, AmberwingSummonPos, false);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    uint8 _pathPoint;
};

// 62795 - Sik'thik Warden: keeps Yang Ironclaw and the Chu brothers busy until the players arrive
struct npc_sikthik_warden : public ScriptedAI
{
    npc_sikthik_warden(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        AttackPrisoners();
    }

    void JustReachedHome() override
    {
        AttackPrisoners();
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*damageType*/) override
    {
        // The fight with the pandaren is for show only
        if (IsPrisoner(victim) && victim->HealthBelowPct(100))
            damage = 0;
    }

    void DamageTaken(Unit* attacker, uint32& /*damage*/, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!attacker || !attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
            return;

        if (Unit* victim = me->GetVictim())
            if (IsPrisoner(victim))
                AttackStart(attacker);
    }

    void JustDied(Unit* /*killer*/) override
    {
        ActionYang(me->GetInstanceScript(), ACTION_START_INTRO);
    }

private:
    static bool IsPrisoner(Unit const* unit)
    {
        switch (unit->GetEntry())
        {
            case NPC_YANG_IRONCLAW:
            case NPC_LI_CHU:
            case NPC_LO_CHU:
                return !unit->IsPlayer();
            default:
                return false;
        }
    }

    void AttackPrisoners()
    {
        for (uint32 entry : { NPC_LI_CHU, NPC_LO_CHU, NPC_YANG_IRONCLAW })
            if (Creature* prisoner = me->FindNearestCreature(entry, 50.0f))
                AttackStart(prisoner);
    }
};

// 61620 - Yang Ironclaw: leads the defence of the platform against Vo'jak's army
struct npc_yang_ironclaw : public ScriptedAI
{
    npc_yang_ironclaw(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _introStarted(false),
        _introSaid(false), _ready(false), _encounterStarted(false), _outroPoint(0) { }

    void JustAppeared() override
    {
        if (Creature* warden = me->FindNearestCreature(NPC_SIKTHIK_WARDEN, 50.0f))
            AttackStart(warden);
    }

    // Yang never runs home on his own: the event drives his movement
    void EnterEvadeMode(EvadeReason why) override
    {
        _EnterEvadeMode(why);
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*damageType*/) override
    {
        if (victim->GetEntry() == NPC_SIKTHIK_WARDEN && victim->HealthBelowPct(100))
            damage = 0;
    }

    // No gossip exists for Yang in the 7.3.5 data: once his intro is over, a player stepping up to him starts the assault
    void MoveInLineOfSight(Unit* who) override
    {
        if (!_ready || _encounterStarted || !who->IsPlayer() || who->ToPlayer()->IsGameMaster() || !who->IsAlive())
            return;

        if (!me->IsWithinDistInMap(who, 10.0f))
            return;

        if (_instance && _instance->GetBossState(BOSS_COMMANDER_VOJAK) == DONE)
            return;

        _encounterStarted = true;
        _ready = false;
        Talk(SAY_YANG_ENCOUNTER_1);
        _events.ScheduleEvent(EVENT_YANG_ENCOUNTER_2, 4s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_INTRO:
                if (_introStarted)
                    break;
                _introStarted = true;
                _events.ScheduleEvent(EVENT_YANG_GO_HOME, 1s);
                break;
            case ACTION_EVENT_FAILED:
                _encounterStarted = false;
                _events.Reset();
                me->GetMotionMaster()->MoveTargetedHome();
                _ready = true;
                break;
            case ACTION_START_OUTRO:
                _events.Reset();
                Talk(SAY_YANG_OUTRO_1);
                _events.ScheduleEvent(EVENT_YANG_OUTRO_2, 3s);
                break;
            default:
                break;
        }
    }

    void JustReachedHome() override
    {
        if (!_introStarted || _introSaid)
            return;

        _introSaid = true;
        Talk(SAY_YANG_INTRO_1);
        _events.ScheduleEvent(EVENT_YANG_INTRO_MOVE, 5500ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id == POINT_YANG_INTRO_1)
            me->GetMotionMaster()->MovePoint(POINT_YANG_INTRO_2, YangIntroPos2);
        else if (id == POINT_YANG_INTRO_2)
            _events.ScheduleEvent(EVENT_YANG_INTRO_2, 100ms);
        else if (id == POINT_YANG_ENCOUNTER)
        {
            me->SetFacingTo(1.928f);
            me->SetReactState(REACT_PASSIVE);
        }
        else if (id >= POINT_YANG_OUTRO_FIRST && id < POINT_YANG_OUTRO_FIRST + OUTRO_POINT_COUNT)
        {
            if (id + 1 < POINT_YANG_OUTRO_FIRST + OUTRO_POINT_COUNT)
                _events.ScheduleEvent(EVENT_YANG_OUTRO_MOVE, 100ms);
            else
                _events.ScheduleEvent(EVENT_YANG_OUTRO_3, 1s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_YANG_GO_HOME:
                    me->GetMotionMaster()->MoveTargetedHome();
                    break;
                case EVENT_YANG_INTRO_MOVE:
                    me->GetMotionMaster()->MovePoint(POINT_YANG_INTRO_1, YangIntroPos1);
                    break;
                case EVENT_YANG_INTRO_2:
                    Talk(SAY_YANG_INTRO_2);
                    _events.ScheduleEvent(EVENT_YANG_INTRO_3, 4s);
                    break;
                case EVENT_YANG_INTRO_3:
                    Talk(SAY_YANG_INTRO_3);
                    me->SetFacingTo(4.789f);
                    _events.ScheduleEvent(EVENT_YANG_INTRO_4, 6s);
                    break;
                case EVENT_YANG_INTRO_4:
                    Talk(SAY_YANG_INTRO_4);
                    _ready = true;
                    break;
                case EVENT_YANG_ENCOUNTER_2:
                    Talk(SAY_YANG_ENCOUNTER_2);
                    _events.ScheduleEvent(EVENT_YANG_ENCOUNTER_3, 4s);
                    break;
                case EVENT_YANG_ENCOUNTER_3:
                    Talk(SAY_YANG_ENCOUNTER_3);
                    me->SetFacingTo(1.81f);
                    _events.ScheduleEvent(EVENT_YANG_ENCOUNTER_4, 1s);
                    break;
                case EVENT_YANG_ENCOUNTER_4:
                    if (Creature* vojak = _instance ? _instance->GetCreature(BOSS_COMMANDER_VOJAK) : nullptr)
                        if (vojak->IsAIEnabled())
                            vojak->AI()->DoAction(ACTION_START_VOJAK);
                    me->GetMotionMaster()->MovePoint(POINT_YANG_ENCOUNTER, YangEncounterPos);
                    break;
                case EVENT_YANG_OUTRO_2:
                    Talk(SAY_YANG_OUTRO_2);
                    _outroPoint = 0;
                    _events.ScheduleEvent(EVENT_YANG_OUTRO_MOVE, 500ms);
                    break;
                case EVENT_YANG_OUTRO_MOVE:
                    if (_outroPoint < OUTRO_POINT_COUNT)
                    {
                        me->GetMotionMaster()->MovePoint(POINT_YANG_OUTRO_FIRST + _outroPoint, YangOutroPath[_outroPoint]);
                        ++_outroPoint;
                    }
                    break;
                case EVENT_YANG_OUTRO_3:
                    Talk(SAY_YANG_OUTRO_3);
                    _events.ScheduleEvent(EVENT_YANG_OUTRO_4, 6s);
                    break;
                case EVENT_YANG_OUTRO_4:
                    Talk(SAY_YANG_OUTRO_4);
                    for (Position const& pos : BreachingChargePos)
                        if (TempSummon* charge = me->SummonCreature(NPC_MAKESHIFT_CHARGE, pos, TEMPSUMMON_TIMED_DESPAWN, 30s))
                        {
                            charge->SetReactState(REACT_PASSIVE);
                            _charges.push_back(charge->GetGUID());
                        }
                    _events.ScheduleEvent(EVENT_YANG_OUTRO_5, 5s);
                    break;
                case EVENT_YANG_OUTRO_5:
                    Talk(SAY_YANG_OUTRO_5);
                    _events.ScheduleEvent(EVENT_YANG_OUTRO_6, 4s);
                    break;
                case EVENT_YANG_OUTRO_6:
                    Talk(SAY_YANG_OUTRO_6);
                    me->SetFacingTo(3.176f);
                    for (ObjectGuid const& guid : _charges)
                        if (Creature* charge = ObjectAccessor::GetCreature(*me, guid))
                        {
                            charge->CastSpell(charge, SPELL_DOOR_BREACH, true);
                            charge->DespawnOrUnsummon(500ms);
                        }
                    _charges.clear();
                    break;
                default:
                    break;
            }
        }

        UpdateVictim();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    GuidVector _charges;
    bool _introStarted;
    bool _introSaid;
    bool _ready;
    bool _encounterStarted;
    uint8 _outroPoint;
};

void AddSC_boss_commander_vojak()
{
    RegisterSiegeOfNiuzaoTempleCreatureAI(boss_commander_vojak);
    RegisterSiegeOfNiuzaoTempleCreatureAI(npc_sikthik_vojak_add);
    RegisterSiegeOfNiuzaoTempleCreatureAI(npc_sikthik_amberwing);
    RegisterSiegeOfNiuzaoTempleCreatureAI(npc_sikthik_warden);
    RegisterSiegeOfNiuzaoTempleCreatureAI(npc_yang_ironclaw);
}
