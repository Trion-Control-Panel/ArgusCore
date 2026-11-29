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
#include "well_of_eternity.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "CreatureData.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"

ObjectData const creatureData[] =
{
    { NPC_PEROTHARN,        BOSS_PEROTHARN      },
    { NPC_QUEEN_AZSHARA,    BOSS_QUEEN_AZSHARA  },
    { NPC_MANNOROTH,        BOSS_MANNOROTH      },
    { NPC_ILLIDAN_2,        DATA_ILLIDAN_2      },
    { NPC_TYRANDE,          DATA_TYRANDE        },
    { NPC_VAROTHEN,         DATA_VAROTHEN       },
    { 0,                    0                   } // END
};

ObjectData const gameObjectData[] =
{
    { GO_ROYAL_CACHE,                   DATA_ROYAL_CACHE    },
    { GO_MINOR_CACHE_OF_THE_ASPECTS,    DATA_MINOR_CACHE    },
    { 0,                                0                   } // END
};

DoorData const doorData[] =
{
    { GO_INVISIBLE_FIREWALL_DOOR,   BOSS_PEROTHARN, EncounterDoorBehavior::OpenWhenDone           },
    { 0,                            0,              EncounterDoorBehavior::OpenWhenNotInProgress  } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_PEROTHARN,       {{ 1272 }}  },
    { BOSS_QUEEN_AZSHARA,   {{ 1273 }}  },
    { BOSS_MANNOROTH,       {{ 1274 }}  }
};

// The courtyard Legion Demon, the courtyard door and its firewall stand west of this line;
// the Legion Demons east of it guard the portals and the firewalls around Peroth'arn
constexpr float CourtyardMaxX = 3200.0f;
// Small firewalls west of this line close Peroth'arn's arena, the others block the way to the palace
constexpr float PerotharnArenaMaxX = 3340.0f;

class instance_well_of_eternity : public InstanceMapScript
{
public:
    instance_well_of_eternity() : InstanceMapScript(WoEScriptName, 939) { }

    struct instance_well_of_eternity_InstanceMapScript : public InstanceScript
    {
        instance_well_of_eternity_InstanceMapScript(InstanceMap* map) : InstanceScript(map),
            _eventNozdormu(*this, "EventNozdormu", NOT_STARTED),
            _eventDemon(*this, "EventDemon", NOT_STARTED),
            _eventIllidan1(*this, "EventIllidan1", NOT_STARTED),
            _eventIllidan2(*this, "EventIllidan2", NOT_STARTED)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameObjectData);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }

        uint32 GetCreatureEntry(ObjectGuid::LowType /*spawnId*/, CreatureData const* data) override
        {
            switch (data->id)
            {
                // Neither boss dies: both leave once their encounter is won
                case NPC_QUEEN_AZSHARA:
                    if (GetBossState(BOSS_QUEEN_AZSHARA) == DONE)
                        return 0;
                    break;
                case NPC_MANNOROTH:
                    if (GetBossState(BOSS_MANNOROTH) == DONE)
                        return 0;
                    break;
                case NPC_LEGION_DEMON:
                    if (data->spawnPoint.GetPositionX() <= CourtyardMaxX && _eventDemon == DONE)
                        return 0;
                    break;
                // Illidan moves on alone once Peroth'arn is dead
                case NPC_ILLIDAN_1:
                    if (_eventIllidan1 == DONE)
                        return 0;
                    break;
                default:
                    break;
            }

            return data->id;
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            switch (go->GetEntry())
            {
                case GO_COURTYARD_DOOR:
                    _courtyardDoors.push_back(go->GetGUID());
                    HandleGameObject(ObjectGuid::Empty, _eventDemon == DONE, go);
                    break;
                case GO_LARGE_FIREWALL_DOOR:
                    if (go->GetPositionX() <= CourtyardMaxX)
                    {
                        _courtyardDoors.push_back(go->GetGUID());
                        HandleGameObject(ObjectGuid::Empty, _eventDemon == DONE, go);
                    }
                    else
                    {
                        _perotharnArenaDoors.push_back(go->GetGUID());
                        HandleGameObject(ObjectGuid::Empty, GetBossState(BOSS_PEROTHARN) != IN_PROGRESS, go);
                    }
                    break;
                case GO_SMALL_FIREWALL_DOOR:
                    if (go->GetPositionX() <= PerotharnArenaMaxX)
                    {
                        _perotharnArenaDoors.push_back(go->GetGUID());
                        HandleGameObject(ObjectGuid::Empty, GetBossState(BOSS_PEROTHARN) != IN_PROGRESS, go);
                    }
                    else
                    {
                        _palaceDoors.push_back(go->GetGUID());
                        HandleGameObject(ObjectGuid::Empty, GetBossState(BOSS_PEROTHARN) == DONE, go);
                    }
                    break;
                default:
                    break;
            }
        }

        void OnUnitDeath(Unit* unit) override
        {
            Creature* creature = unit->ToCreature();
            if (!creature)
                return;

            switch (creature->GetEntry())
            {
                case NPC_LEGION_DEMON:
                    if (creature->GetHomePosition().GetPositionX() <= CourtyardMaxX)
                        SetData(DATA_EVENT_DEMON, DONE);
                    break;
                case NPC_DOOMGUARD_ANNIHILATOR:
                    if (Creature* illidan = GetCreature(DATA_ILLIDAN_2))
                        illidan->AI()->DoAction(ACTION_DOOMGUARD_DIED);
                    break;
                case NPC_ABYSSAL_DOOMBRINGER:
                    if (Creature* illidan = GetCreature(DATA_ILLIDAN_2))
                        illidan->AI()->DoAction(ACTION_DOOMBRINGER_DIED);
                    break;
                default:
                    break;
            }
        }

        void SetData(uint32 type, uint32 data) override
        {
            switch (type)
            {
                case DATA_EVENT_NOZDORMU:
                    _eventNozdormu = data;
                    break;
                case DATA_EVENT_DEMON:
                    _eventDemon = data;
                    if (data == DONE)
                        for (ObjectGuid const& guid : _courtyardDoors)
                            HandleGameObject(guid, true);
                    break;
                case DATA_EVENT_ILLIDAN_1:
                    _eventIllidan1 = data;
                    break;
                case DATA_EVENT_ILLIDAN_2:
                    _eventIllidan2 = data;
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_EVENT_NOZDORMU:
                    return _eventNozdormu;
                case DATA_EVENT_DEMON:
                    return _eventDemon;
                case DATA_EVENT_ILLIDAN_1:
                    return _eventIllidan1;
                case DATA_EVENT_ILLIDAN_2:
                    return _eventIllidan2;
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
                case BOSS_PEROTHARN:
                    for (ObjectGuid const& guid : _perotharnArenaDoors)
                        HandleGameObject(guid, state != IN_PROGRESS);
                    for (ObjectGuid const& guid : _palaceDoors)
                        HandleGameObject(guid, state == DONE);
                    break;
                case BOSS_QUEEN_AZSHARA:
                    if (state == DONE)
                        DoRespawnGameObject(GetObjectGuid(DATA_ROYAL_CACHE), 24h);
                    break;
                case BOSS_MANNOROTH:
                    if (state == DONE)
                        DoRespawnGameObject(GetObjectGuid(DATA_MINOR_CACHE), 24h);
                    break;
                default:
                    break;
            }

            return true;
        }

    private:
        PersistentInstanceScriptValue<uint32> _eventNozdormu;
        PersistentInstanceScriptValue<uint32> _eventDemon;
        PersistentInstanceScriptValue<uint32> _eventIllidan1;
        PersistentInstanceScriptValue<uint32> _eventIllidan2;
        GuidVector _courtyardDoors;
        GuidVector _perotharnArenaDoors;
        GuidVector _palaceDoors;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_well_of_eternity_InstanceMapScript(map);
    }
};

void AddSC_instance_well_of_eternity()
{
    new instance_well_of_eternity();
}
