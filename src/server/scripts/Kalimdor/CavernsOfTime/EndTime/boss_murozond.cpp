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
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellHistory.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <algorithm>

enum MurozondSpells
{
    // Murozond
    SPELL_TEMPORAL_SNAPSHOT                     = 101592,
    SPELL_TEMPORAL_BLAST                        = 102381,
    SPELL_DISTORTION_BOMB_1                     = 101983,
    SPELL_DISTORTION_BOMB_2                     = 102516,
    SPELL_TAIL_SWEEP                            = 108589,
    SPELL_INFINITE_BREATH                       = 102569,
    SPELL_BLESSING_OF_THE_BRONZE_DRAGONFLIGHT   = 102364,
    SPELL_FADING                                = 107550,

    // Mirror Image
    SPELL_CLONE_ME                              = 45204,
    SPELL_COPY_WEAPON                           = 41055,
    SPELL_COPY_OFFHAND_WEAPON                   = 45206,

    // Removed from the players when time is rewound
    SPELL_EXHAUSTION                            = 57723,
    SPELL_SATED                                 = 57724,
    SPELL_TEMPORAL_DISPLACEMENT                 = 80354
};

enum MurozondEvents
{
    EVENT_TEMPORAL_BLAST                        = 1,
    EVENT_INFINITE_BREATH,
    EVENT_TAIL_SWEEP,
    EVENT_DISTORTION_BOMB_1,
    EVENT_DISTORTION_BOMB_2,
    EVENT_REENGAGE
};

enum MurozondTexts
{
    SAY_INTRO_1                                 = 0,
    SAY_INTRO_2                                 = 1,
    SAY_AGGRO                                   = 2,
    SAY_REWIND_TIME                             = 3,    // 3 to 7, one per use of the Hourglass
    SAY_DEATH                                   = 8
};

constexpr uint8 const HourglassCharges = 5;     // UnitPowerBar 90 "Sands of Time"

Milliseconds const DistortionBombIntervals[HourglassCharges] = { 6s, 2s, 1500ms, 1500ms, 1500ms };

// 54432 - Murozond
struct boss_murozond : public BossAI
{
    boss_murozond(Creature* creature) : BossAI(creature, BOSS_MUROZOND), _rewindCount(0), _intro1Done(false), _intro2Done(false) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        UpdateAttackable();
    }

    void Reset() override
    {
        _Reset();
        _rewindCount = 0;
        UpdateAttackable();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_MUROZOND_INTRO_1:
                if (!_intro1Done)
                {
                    _intro1Done = true;
                    Talk(SAY_INTRO_1);
                }
                break;
            case ACTION_MUROZOND_INTRO_2:
                if (!_intro2Done && IsReady())
                {
                    _intro2Done = true;
                    Talk(SAY_INTRO_2);
                }
                UpdateAttackable();
                break;
            case ACTION_REWIND_TIME:
                RewindTime();
                break;
            default:
                break;
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);

        instance->DoCastSpellOnPlayers(SPELL_SANDS_OF_THE_HOURGLASS);
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->HasAura(SPELL_SANDS_OF_THE_HOURGLASS))
                    player->SetPower(POWER_ALTERNATE_POWER, HourglassCharges);

        // Remembers where everybody stands, the Hourglass brings them back here
        DoCastAOE(SPELL_TEMPORAL_SNAPSHOT, true);

        if (Creature* nozdormu = ObjectAccessor::GetCreature(*me, instance->GetGuidData(DATA_NOZDORMU_BRONZE_SHRINE)))
            if (nozdormu->IsAIEnabled())
                nozdormu->AI()->DoAction(ACTION_NOZDORMU_INTRO);

        ScheduleCombatEvents(5s, 8s + 500ms, 4s);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        CleanupEncounter();
        _DespawnAtEvade(30s);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);
        DoCastSelf(SPELL_FADING, true);
        CleanupEncounter();

        if (Creature* nozdormu = ObjectAccessor::GetCreature(*me, instance->GetGuidData(DATA_NOZDORMU_BRONZE_SHRINE)))
            if (nozdormu->IsAIEnabled())
                nozdormu->AI()->DoAction(ACTION_NOZDORMU_OUTRO);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        // Distortion bombs are thrown triggered and do not wait for other casts
        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_DISTORTION_BOMB_1:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        me->CastSpell(target, SPELL_DISTORTION_BOMB_1, true);
                    events.Repeat(6s);
                    break;
                case EVENT_DISTORTION_BOMB_2:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        me->CastSpell(target, SPELL_DISTORTION_BOMB_2, true);
                    events.Repeat(DistortionBombIntervals[std::clamp<uint8>(_rewindCount, 1, HourglassCharges) - 1]);
                    break;
                case EVENT_REENGAGE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    ScheduleCombatEvents(1s, 10s, 4s);
                    events.ScheduleEvent(EVENT_DISTORTION_BOMB_2, 7s);
                    break;
                default:
                    // Regular abilities wait for the current cast
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                    {
                        events.RescheduleEvent(eventId, 500ms);
                        break;
                    }
                    ExecuteCombatEvent(eventId);
                    break;
            }
        }
    }

private:
    bool IsReady() const
    {
        return instance->GetData(DATA_ECHOES_DEFEATED) >= EchoesPerRun && instance->GetData(DATA_MUROZOND_TRASH_KILLED) >= MurozondTrashCount;
    }

    void UpdateAttackable()
    {
        // He waits out of reach until both echoes and his guards are defeated
        bool ready = IsReady();
        me->SetImmuneToPC(!ready);
        me->SetReactState(ready ? REACT_AGGRESSIVE : REACT_PASSIVE);
    }

    void ScheduleCombatEvents(Milliseconds temporalBlast, Milliseconds infiniteBreath, Milliseconds distortionBomb)
    {
        events.ScheduleEvent(EVENT_TEMPORAL_BLAST, temporalBlast);
        events.ScheduleEvent(EVENT_INFINITE_BREATH, infiniteBreath);
        events.ScheduleEvent(EVENT_TAIL_SWEEP, 10s);
        events.ScheduleEvent(EVENT_DISTORTION_BOMB_1, distortionBomb);
    }

    void ExecuteCombatEvent(uint32 eventId)
    {
        switch (eventId)
        {
            case EVENT_TEMPORAL_BLAST:
                DoCastAOE(SPELL_TEMPORAL_BLAST);
                events.Repeat(12s);
                break;
            case EVENT_INFINITE_BREATH:
                DoCastVictim(SPELL_INFINITE_BREATH);
                events.Repeat(23s);
                break;
            case EVENT_TAIL_SWEEP:
                DoCastAOE(SPELL_TAIL_SWEEP);
                events.Repeat(10s, 14s);
                break;
            default:
                break;
        }
    }

    void RewindTime()
    {
        if (!me->IsEngaged() || _rewindCount >= HourglassCharges)
            return;

        Talk(SAY_REWIND_TIME + _rewindCount);
        ++_rewindCount;

        me->InterruptNonMeleeSpells(true);
        me->AttackStop();
        me->StopMoving();
        me->SetReactState(REACT_PASSIVE);
        me->CancelSpellMissiles(SPELL_DISTORTION_BOMB_1, true);
        me->CancelSpellMissiles(SPELL_DISTORTION_BOMB_2, true);
        me->RemoveAllDynObjects();

        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (!player || !player->HasAura(SPELL_SANDS_OF_THE_HOURGLASS))
                continue;

            if (player->isDead())
                player->ResurrectPlayer(1.0f);

            player->SetFullHealth();
            player->SetPower(POWER_ALTERNATE_POWER, HourglassCharges - _rewindCount);
            player->GetSpellHistory()->ResetAllCooldowns();
            for (uint32 spellId : { SPELL_TEMPORAL_BLAST, SPELL_EXHAUSTION, SPELL_SATED, SPELL_TEMPORAL_DISPLACEMENT })
                player->RemoveAurasDueToSpell(spellId);
        }

        instance->DoCastSpellOnPlayers(SPELL_BLESSING_OF_THE_BRONZE_DRAGONFLIGHT);

        // Everybody returns to the position of his mirror image
        summons.DoAction(ACTION_REWIND_TIME, [](ObjectGuid const& guid) { return guid.GetEntry() == NPC_MIRROR_IMAGE; });

        if (_rewindCount >= HourglassCharges)
            if (GameObject* hourglass = instance->GetGameObject(DATA_HOURGLASS_OF_TIME))
                hourglass->SetFlag(GO_FLAG_NOT_SELECTABLE);

        events.Reset();
        events.ScheduleEvent(EVENT_REENGAGE, 7s);
    }

    void CleanupEncounter()
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SANDS_OF_THE_HOURGLASS);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TEMPORAL_BLAST);
        me->RemoveAllDynObjects();
        summons.DespawnAll();
    }

    uint8 _rewindCount;
    bool _intro1Done;
    bool _intro2Done;
};

// 54435 - Mirror Image (Temporal Snapshot of a player)
struct npc_murozond_mirror_image : public NullCreatureAI
{
    npc_murozond_mirror_image(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetUninteractible(true);

        Unit* owner = summoner->ToUnit();
        if (!owner)
            return;

        _ownerGUID = owner->GetGUID();
        owner->CastSpell(me, SPELL_CLONE_ME, true);
        DoCast(owner, SPELL_COPY_WEAPON, true);
        DoCast(owner, SPELL_COPY_OFFHAND_WEAPON, true);

        // Murozond cleans the images up with his summons
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* murozond = instance->GetCreature(BOSS_MUROZOND))
                if (murozond->IsAIEnabled())
                    murozond->AI()->JustSummoned(me);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_REWIND_TIME)
            return;

        if (Player* owner = ObjectAccessor::GetPlayer(*me, _ownerGUID))
            if (owner->IsInMap(me))
                owner->NearTeleportTo(me->GetPosition());
    }

private:
    ObjectGuid _ownerGUID;
};

// 209249 - Hourglass of Time
struct go_murozond_hourglass_of_time : public GameObjectAI
{
    go_murozond_hourglass_of_time(GameObject* go) : GameObjectAI(go), _instance(go->GetInstanceScript()) { }

    bool OnGossipHello(Player* player) override
    {
        // Returning true blocks the use: only during the fight and while sands remain
        if (_instance->GetBossState(BOSS_MUROZOND) != IN_PROGRESS)
            return true;

        return !player->HasAura(SPELL_SANDS_OF_THE_HOURGLASS) || player->GetPower(POWER_ALTERNATE_POWER) < 1;
    }

private:
    InstanceScript* _instance;
};

// 101590 - Rewind Time (cast by the Hourglass of Time on its user)
class spell_murozond_rewind_time : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (InstanceScript* instance = GetHitUnit()->GetInstanceScript())
            if (Creature* murozond = instance->GetCreature(BOSS_MUROZOND))
                if (murozond->IsAIEnabled())
                    murozond->AI()->DoAction(ACTION_REWIND_TIME);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_murozond_rewind_time::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 101591 - Rewind Time
class spell_murozond_rewind_time_triggered : public SpellScript
{
    void PreventServersideTrigger(SpellEffIndex effIndex)
    {
        // Triggers 108026, a serverside spell that is not in the client data; the rewind is done by Murozond's script
        PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_murozond_rewind_time_triggered::PreventServersideTrigger, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunchTarget += SpellEffectFn(spell_murozond_rewind_time_triggered::PreventServersideTrigger, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

void AddSC_boss_murozond()
{
    RegisterEndTimeCreatureAI(boss_murozond);
    RegisterEndTimeCreatureAI(npc_murozond_mirror_image);
    RegisterEndTimeGameObjectAI(go_murozond_hourglass_of_time);
    RegisterSpellScript(spell_murozond_rewind_time);
    RegisterSpellScript(spell_murozond_rewind_time_triggered);
}
