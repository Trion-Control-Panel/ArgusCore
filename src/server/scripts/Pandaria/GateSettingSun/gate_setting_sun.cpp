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
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"

enum GSSTrashSpells
{
    SPELL_BOMBARDMENT               = 106729,
    SPELL_FIRE_BOMB                 = 106875
};

enum GSSTrashEvents
{
    EVENT_LOOK_FOR_ENEMY            = 1,
    EVENT_DROP_BOMB
};

// Top of the elevator up to Ga'dok's courtyard
Position const ElevatorTopPos = { 1193.399f, 2290.80f, 430.87f, 1.52f };
constexpr float ElevatorLowerLevelMaxZ = 400.0f;

// 56889, 58146, 60502, 65111, 65337 - Serpent's Spine Defender / Pandaren Disciple
// Cosmetic skirmishes with the mantids on the wall: they never really hurt anyone
struct npc_serpent_spine_defender : public ScriptedAI
{
    npc_serpent_spine_defender(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_LOOK_FOR_ENEMY, 1s, 5s);
    }

    void DamageDealt(Unit* /*victim*/, uint32& damage, DamageEffectType /*damageType*/) override
    {
        damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (UpdateVictim())
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_LOOK_FOR_ENEMY)
            return;

        if (Unit* target = me->SelectNearestTarget(5.0f))
            if (target->GetTypeId() != TYPEID_PLAYER)
                AttackStart(target);

        _events.ScheduleEvent(EVENT_LOOK_FOR_ENEMY, 1s, 5s);
    }

private:
    EventMap _events;
};

// 56706 - Krik'thik Bombardier: sets the wall walk on fire
struct npc_krikthik_bombardier : public ScriptedAI
{
    npc_krikthik_bombardier(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_DROP_BOMB, 1s, 7500ms);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        me->GetMotionMaster()->MoveRandom(5.0f);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_BOMBARDMENT)
            return;

        if (Unit* stalker = target->ToUnit())
            if (stalker->GetEntry() == NPC_BOMB_STALKER)
                me->AddAura(SPELL_FIRE_BOMB, stalker);
    }

    void UpdateAI(uint32 diff) override
    {
        if (UpdateVictim())
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_DROP_BOMB)
            return;

        if (_instance)
            if (Creature* stalker = ObjectAccessor::GetCreature(*me, _instance->GetGuidData(DATA_RANDOM_BOMB_STALKER)))
                if (!stalker->HasAura(SPELL_FIRE_BOMB))
                    DoCast(stalker, SPELL_BOMBARDMENT, true);

        _events.ScheduleEvent(EVENT_DROP_BOMB, 1s, 5s);
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

// 8359 - the first gate is blown open as the group approaches it
class at_gss_first_door : public AreaTriggerScript
{
public:
    at_gss_first_door() : AreaTriggerScript("at_gss_first_door") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/) override
    {
        if (player->IsGameMaster())
            return false;

        if (InstanceScript* instance = player->GetInstanceScript())
            instance->SetData(DATA_OPEN_FIRST_DOOR, DONE);

        return false;
    }
};

// 211284 - Lever: the lower lever lifts the players standing at the elevator up to the courtyard
struct go_gss_elevator_lever : public GameObjectAI
{
    go_gss_elevator_lever(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        if (me->GetPositionZ() > ElevatorLowerLevelMaxZ)
            return false;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 45.0f);
        players.push_back(player);
        players.sort();
        players.unique();

        for (Player* rider : players)
            if (rider->GetPositionZ() < ElevatorLowerLevelMaxZ)
                rider->NearTeleportTo(ElevatorTopPos);

        return false;
    }
};

void AddSC_gate_setting_sun()
{
    RegisterGateSettingSunCreatureAI(npc_serpent_spine_defender);
    RegisterGateSettingSunCreatureAI(npc_krikthik_bombardier);
    new at_gss_first_door();
    RegisterGateSettingSunGameObjectAI(go_gss_elevator_lever);
}
