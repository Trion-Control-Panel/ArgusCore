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
#include "Creature.h"
#include "CreatureAI.h"
#include "CreatureData.h"
#include "InstanceScript.h"
#include "Map.h"

ObjectData const creatureData[] =
{
    { NPC_ARCURION,                 BOSS_ARCURION               },
    { NPC_ASIRA_DAWNSLAYER,         BOSS_ASIRA_DAWNSLAYER       },
    { NPC_ARCHBISHOP_BENEDICTUS,    BOSS_ARCHBISHOP_BENEDICTUS  },
    { NPC_THRALL_ENTRANCE,          DATA_THRALL_ENTRANCE        },
    { NPC_THRALL_ARCURION,          DATA_THRALL_ARCURION        },
    { NPC_THRALL_ASIRA,             DATA_THRALL_ASIRA           },
    { NPC_THRALL_CORRIDOR,          DATA_THRALL_CORRIDOR        },
    { NPC_THRALL_BENEDICTUS,        DATA_THRALL_BENEDICTUS      },
    { NPC_HOLY_SHIELD,              DATA_HOLY_SHIELD            },
    { 0,                            0                           } // END
};

DoorData const doorData[] =
{
    { GO_ICEWALL_ENTRANCE,  BOSS_ARCURION,  EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_ICEWALL_EXIT,      BOSS_ARCURION,  EncounterDoorBehavior::OpenWhenDone             },
    { 0,                    0,              EncounterDoorBehavior::OpenWhenNotInProgress    } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_ARCURION,                {{ 1337 }}  },
    { BOSS_ASIRA_DAWNSLAYER,        {{ 1340 }}  },
    { BOSS_ARCHBISHOP_BENEDICTUS,   {{ 1339 }}  }
};

constexpr uint32 const ThrallDataTypes[] =
{
    DATA_THRALL_ENTRANCE, DATA_THRALL_ARCURION, DATA_THRALL_ASIRA, DATA_THRALL_CORRIDOR, DATA_THRALL_BENEDICTUS
};

class instance_hour_of_twilight : public InstanceMapScript
{
public:
    instance_hour_of_twilight() : InstanceMapScript(HoTScriptName, 940) { }

    struct instance_hour_of_twilight_InstanceMapScript : public InstanceScript
    {
        instance_hour_of_twilight_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, nullptr);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }

        uint32 GetCreatureEntry(ObjectGuid::LowType /*spawnId*/, CreatureData const* data) override
        {
            // Thrall moves on once the part of the dungeon he guides the group through is over
            switch (data->id)
            {
                case NPC_THRALL_ENTRANCE:
                case NPC_THRALL_ARCURION:
                    if (GetBossState(BOSS_ARCURION) == DONE)
                        return 0;
                    break;
                case NPC_THRALL_ASIRA:
                    if (GetBossState(BOSS_ASIRA_DAWNSLAYER) == DONE)
                        return 0;
                    break;
                case NPC_THRALL_CORRIDOR:
                    if (GetBossState(BOSS_ARCHBISHOP_BENEDICTUS) == DONE)
                        return 0;
                    break;
                default:
                    break;
            }

            return data->id;
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            // The Thrall of the next part of the dungeon shows up
            if (state == DONE)
                for (uint32 thrallType : ThrallDataTypes)
                    if (Creature* thrall = GetCreature(thrallType))
                        thrall->AI()->DoAction(ACTION_THRALL_REFRESH);

            return true;
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_hour_of_twilight_InstanceMapScript(map);
    }
};

void AddSC_instance_hour_of_twilight()
{
    new instance_hour_of_twilight();
}
