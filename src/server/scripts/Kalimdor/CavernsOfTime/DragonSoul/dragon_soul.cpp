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
#include "dragon_soul.h"
#include "GossipDef.h"
#include "InstanceScript.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"

// 57287 - Nethestrasz, 57288 - Eiendormi, 57289 - Valeera
// 57377 - Travel to the Eye of Eternity, 57378 - Travel to the deck of The Skyfire, 57379 - Travel to Wyrmrest Summit
// 57443 - Travel to The Maelstrom, 57882 - Travel to Wyrmrest Base
struct npc_dragon_soul_teleport : public ScriptedAI
{
    npc_dragon_soul_teleport(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    bool OnGossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);
        if (!_instance)
            return true;

        // the drakes of Wyrmrest carry the raid on a flight path in the original encounter;
        // the drake vehicles are not in 7.3.5 data, so the flight becomes a teleport
        switch (me->GetEntry())
        {
            case NPC_EIENDORMI:
                if (_instance->GetBossState(BOSS_MORCHOK) == DONE)
                    player->NearTeleportTo(DSTeleportPos[2]);
                break;
            case NPC_VALEERA:
                if (_instance->GetBossState(BOSS_MORCHOK) == DONE)
                    player->NearTeleportTo(DSTeleportPos[1]);
                break;
            case NPC_NETHESTRASZ:
                if (_instance->GetBossState(BOSS_WARLORD_ZONOZZ) == DONE && _instance->GetBossState(BOSS_YORSAHJ_THE_UNSLEEPING) == DONE)
                    player->NearTeleportTo(DSTeleportPos[3]);
                break;
            case NPC_TRAVEL_TO_WYRMREST_TEMPLE:
            case NPC_TRAVEL_TO_WYRMREST_BASE:
                player->NearTeleportTo(DSTeleportPos[0]);
                break;
            case NPC_TRAVEL_TO_WYRMREST_SUMMIT:
                if (_instance->GetBossState(BOSS_WARLORD_ZONOZZ) == DONE && _instance->GetBossState(BOSS_YORSAHJ_THE_UNSLEEPING) == DONE)
                    player->NearTeleportTo(DSTeleportPos[3]);
                break;
            case NPC_TRAVEL_TO_EYE_OF_ETERNITY:
                if (_instance->GetBossState(BOSS_WARLORD_ZONOZZ) == DONE && _instance->GetBossState(BOSS_YORSAHJ_THE_UNSLEEPING) == DONE)
                    player->NearTeleportTo(DSTeleportPos[4]);
                break;
            case NPC_TRAVEL_TO_DECK:
                if (_instance->GetBossState(BOSS_ULTRAXION) == DONE)
                    player->NearTeleportTo(DSSkyfirePos);
                break;
            case NPC_TRAVEL_TO_MAELSTORM:
                if (_instance->GetBossState(BOSS_SPINE_OF_DEATHWING) == DONE)
                    player->NearTeleportTo(DSMadnessDeathwingPos);
                break;
            default:
                break;
        }
        return true;
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    InstanceScript* _instance;
};

// 56667 - Thrall (Wyrmrest Summit)
struct npc_dragon_soul_thrall : public ScriptedAI
{
    npc_dragon_soul_thrall(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    bool CanStartUltraxion() const
    {
        return _instance && _instance->GetBossState(BOSS_HAGARA_THE_STORMBINDER) == DONE && _instance->GetBossState(BOSS_ULTRAXION) != DONE
            && _instance->GetBossState(BOSS_ULTRAXION) != IN_PROGRESS;
    }

    bool OnGossipHello(Player* player) override
    {
        if (!CanStartUltraxion())
            return false;

        AddGossipItemFor(player, GossipOptionNpc::None, "Begin charging.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        SendGossipMenuFor(player, player->GetGossipTextId(me), me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 /*gossipListId*/) override
    {
        CloseGossipMenuFor(player);
        if (!CanStartUltraxion())
            return true;

        if (Creature* ultraxion = _instance->GetCreature(BOSS_ULTRAXION))
            if (ultraxion->IsAlive() && ultraxion->IsAIEnabled())
                ultraxion->AI()->DoAction(ACTION_START_ULTRAXION);
        return true;
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    InstanceScript* _instance;
};

void AddSC_dragon_soul()
{
    RegisterDragonSoulCreatureAI(npc_dragon_soul_teleport);
    RegisterDragonSoulCreatureAI(npc_dragon_soul_thrall);
}
