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
#include "Creature.h"
#include "firelands.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"

DungeonEncounterData const encounters[] =
{
    { DATA_BETH_TILAC, {{ 1197 }} },
    { DATA_LORD_RHYOLITH, {{ 1204 }} },
    { DATA_SHANNOX, {{ 1205 }} },
    { DATA_ALYSRAZOR, {{ 1206 }} },
    { DATA_BALEROC, {{ 1200 }} },
    { DATA_MAJORDOMO_STAGHELM, {{ 1185 }} },
    { DATA_RAGNAROS, {{ 1203 }} }
};

DoorData const doorData[] =
{
    { GO_STICKY_WEB,            DATA_BETH_TILAC,            EncounterDoorBehavior::OpenWhenNotInProgress },
    { GO_BRIDGE_OF_RHYOLITH,    DATA_LORD_RHYOLITH,         EncounterDoorBehavior::OpenWhenNotInProgress },
    { GO_RAID_BRIDGE_FORMING,   DATA_BALEROC,               EncounterDoorBehavior::OpenWhenDone },
    { GO_FIRE_WALL_FENDRAL,     DATA_MAJORDOMO_STAGHELM,    EncounterDoorBehavior::OpenWhenDone },
    { GO_RAGNAROS_DOOR,         DATA_RAGNAROS,              EncounterDoorBehavior::OpenWhenNotInProgress },
    { 0,                        0,                          EncounterDoorBehavior::OpenWhenNotInProgress }
};

ObjectData const creatureData[] =
{
    { NPC_BALEROC,              DATA_BALEROC                },
    { NPC_SHANNOX,              DATA_SHANNOX                },
    { NPC_MAJORDOMO_STAGHELM,   DATA_MAJORDOMO_STAGHELM     },
    { NPC_RAGNAROS,             DATA_RAGNAROS               },
    { NPC_RIPLIMB,              DATA_RIPLIMB                },
    { NPC_RAGEFACE,             DATA_RAGEFACE               },
    { NPC_KAR_THE_EVERBURNING,  DATA_KAR_THE_EVERBURNING    },
    { 0,                        0                           }
};

ObjectData const gameObjectData[] =
{
    { GO_SULFURON_BRIDGE,       DATA_SULFURON_BRIDGE        },
    { GO_RAGNAROS_PLATFORM,     DATA_RAGNAROS_PLATFORM      },
    { 0,                        0                           }
};

class instance_firelands : public InstanceMapScript
{
    public:
        instance_firelands() : InstanceMapScript(FirelandsScriptName, 720) { }

        struct instance_firelands_InstanceScript : public InstanceScript
        {
            instance_firelands_InstanceScript(InstanceMap* map) : InstanceScript(map), _portalsOpened(*this, "PortalsOpened", 0),
                _rhyolithHealth(0), _majordomoAlysrazor(0)
            {
                SetHeaders(DataHeader);
                SetBossNumber(EncounterCount);
                LoadObjectData(creatureData, gameObjectData);
                LoadDoorData(doorData);
                LoadDungeonEncounterData(encounters);
            }

            void OnCreatureCreate(Creature* creature) override
            {
                InstanceScript::OnCreatureCreate(creature);

                switch (creature->GetEntry())
                {
                    case NPC_SMOULDERING_HATCHLING:
                        // Cannot directly start attacking here as the creature is not yet on map
                        creature->m_Events.AddEventAtOffset(new DelayedAttackStartEvent(creature), 500ms);
                        break;
                    case NPC_CIRCLE_OF_THORNS_PORTAL:
                        _portalCreatureGUIDs.push_back(creature->GetGUID());
                        if (_portalsOpened)
                            OpenPortal(creature);
                        break;
                    default:
                        break;
                }
            }

            void OnGameObjectCreate(GameObject* go) override
            {
                InstanceScript::OnGameObjectCreate(go);

                switch (go->GetEntry())
                {
                    case GO_BALEROC_FIREWALL:
                        _balerocDoorGUID = go->GetGUID();
                        UpdateBalerocDoor();
                        break;
                    case GO_CIRCLE_OF_THORNS_PORTAL:
                        _portalGameObjectGUIDs.push_back(go->GetGUID());
                        if (_portalsOpened)
                            go->SetGoState(GO_STATE_ACTIVE);
                        break;
                    case GO_SULFURON_BRIDGE:
                        go->SetDestructibleState(GetBossState(DATA_BALEROC) == DONE ? GO_DESTRUCTIBLE_DESTROYED : GO_DESTRUCTIBLE_INTACT);
                        break;
                    default:
                        break;
                }
            }

            void SetData(uint32 type, uint32 data) override
            {
                switch (type)
                {
                    case DATA_RHYOLITH_HEALTH_SHARED:
                        _rhyolithHealth = data;
                        break;
                    case DATA_MAJORDOMO_ALYSRAZOR:
                        _majordomoAlysrazor = data;
                        break;
                    default:
                        break;
                }
            }

            uint32 GetData(uint32 type) const override
            {
                switch (type)
                {
                    case DATA_RHYOLITH_HEALTH_SHARED:
                        return _rhyolithHealth;
                    case DATA_PORTALS_EVENT:
                        return _portalsOpened ? DONE : NOT_STARTED;
                    case DATA_MAJORDOMO_ALYSRAZOR:
                        return _majordomoAlysrazor;
                    default:
                        break;
                }

                return 0;
            }

            bool SetBossState(uint32 type, EncounterState state) override
            {
                if (!InstanceScript::SetBossState(type, state))
                    return false;

                switch (type)
                {
                    case DATA_BETH_TILAC:
                    case DATA_LORD_RHYOLITH:
                    case DATA_SHANNOX:
                    case DATA_ALYSRAZOR:
                    case DATA_BALEROC:
                        UpdateBalerocDoor();
                        if (type == DATA_BALEROC)
                        {
                            if (GameObject* bridge = GetGameObject(DATA_SULFURON_BRIDGE))
                                bridge->SetDestructibleState(state == DONE ? GO_DESTRUCTIBLE_DESTROYED : GO_DESTRUCTIBLE_INTACT);
                            if (state == DONE)
                                if (Creature* majordomo = GetCreature(DATA_MAJORDOMO_STAGHELM))
                                    if (majordomo->IsAIEnabled())
                                        majordomo->AI()->DoAction(ACTION_MAJORDOMO_BALEROC_DIED);
                        }
                        break;
                    default:
                        break;
                }

                return true;
            }

            bool CheckRequiredBosses(uint32 bossId, Player const* player = nullptr) const override
            {
                if (_SkipCheckRequiredBosses(player))
                    return true;

                if (bossId == DATA_BALEROC && !AreGateBossesDone())
                    return false;

                return true;
            }

            void ProcessEvent(WorldObject* /*source*/, uint32 eventId, WorldObject* /*invoker*/) override
            {
                if (eventId != EVENT_PORTALS || _portalsOpened || _portalEventStarted)
                    return;

                // The Branch of Nordrassil was used: the portals light up, a few seconds later they can be used
                _portalEventStarted = true;
                for (ObjectGuid const& guid : _portalCreatureGUIDs)
                    if (Creature* portal = instance->GetCreature(guid))
                        portal->CastSpell(portal, SPELL_LEGENDARY_PORTAL_OPENING);

                _portalTimer = 7s;
            }

            void Update(uint32 diff) override
            {
                if (!_portalEventStarted)
                    return;

                if (_portalTimer > Milliseconds(diff))
                {
                    _portalTimer -= Milliseconds(diff);
                    return;
                }

                _portalEventStarted = false;
                _portalsOpened = 1;
                for (ObjectGuid const& guid : _portalGameObjectGUIDs)
                    if (GameObject* go = instance->GetGameObject(guid))
                        go->SetGoState(GO_STATE_ACTIVE);
                for (ObjectGuid const& guid : _portalCreatureGUIDs)
                    if (Creature* portal = instance->GetCreature(guid))
                        OpenPortal(portal);
            }

        private:
            // Baleroc's fire wall opens once the four bosses of the outer Firelands are dead, and stays open unless he is engaged
            bool AreGateBossesDone() const
            {
                return GetBossState(DATA_BETH_TILAC) == DONE && GetBossState(DATA_LORD_RHYOLITH) == DONE && GetBossState(DATA_SHANNOX) == DONE
                    && GetBossState(DATA_ALYSRAZOR) == DONE;
            }

            void UpdateBalerocDoor()
            {
                GameObject* door = instance->GetGameObject(_balerocDoorGUID);
                if (!door)
                    return;

                bool open = (AreGateBossesDone() && GetBossState(DATA_BALEROC) != IN_PROGRESS) || GetBossState(DATA_BALEROC) == DONE;
                door->SetGoState(open ? GO_STATE_ACTIVE : GO_STATE_READY);
            }

            static void OpenPortal(Creature* portal)
            {
                portal->SetUninteractible(false);
                portal->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                portal->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            }

            PersistentInstanceScriptValue<uint8> _portalsOpened;
            uint32 _rhyolithHealth;
            uint32 _majordomoAlysrazor;
            bool _portalEventStarted = false;
            Milliseconds _portalTimer = 0ms;
            ObjectGuid _balerocDoorGUID;
            GuidVector _portalCreatureGUIDs;
            GuidVector _portalGameObjectGUIDs;
        };

        InstanceScript* GetInstanceScript(InstanceMap* map) const override
        {
            return new instance_firelands_InstanceScript(map);
        }
};

void AddSC_instance_firelands()
{
    new instance_firelands();
}
