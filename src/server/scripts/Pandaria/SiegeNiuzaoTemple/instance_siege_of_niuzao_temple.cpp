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
#include "Creature.h"
#include "InstanceScript.h"
#include "Map.h"

ObjectData const creatureData[] =
{
    { NPC_VIZIER_JINBAK,        BOSS_VIZIER_JINBAK          },
    { NPC_COMMANDER_VOJAK,      BOSS_COMMANDER_VOJAK        },
    { NPC_GENERAL_PAVALAK,      BOSS_GENERAL_PAVALAK        },
    { NPC_WING_LEADER_NERONOK,  BOSS_WING_LEADER_NERONOK    },
    { NPC_SAP_PUDDLE,           DATA_SAP_PUDDLE             },
    { NPC_YANG_IRONCLAW,        DATA_YANG_IRONCLAW          },
    { 0,                        0                           } // END
};

DoorData const doorData[] =
{
    // The fire walls keep the group on the platform and the gate stays shut until Vo'jak is beaten
    { GO_VOJAK_PATH_WALL,   BOSS_COMMANDER_VOJAK,   EncounterDoorBehavior::OpenWhenDone },
    { GO_VOJAK_GATE,        BOSS_COMMANDER_VOJAK,   EncounterDoorBehavior::OpenWhenDone },
    { 0,                    0,                      EncounterDoorBehavior::OpenWhenDone } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_VIZIER_JINBAK,       {{ 1465 }} },
    { BOSS_COMMANDER_VOJAK,     {{ 1502 }} },
    { BOSS_GENERAL_PAVALAK,     {{ 1447 }} },
    { BOSS_WING_LEADER_NERONOK, {{ 1464 }} }
};

class instance_siege_of_niuzao_temple : public InstanceMapScript
{
public:
    instance_siege_of_niuzao_temple() : InstanceMapScript(SNTScriptName, 1011) { }

    struct instance_siege_of_niuzao_temple_InstanceMapScript : public InstanceScript
    {
        instance_siege_of_niuzao_temple_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, nullptr);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_siege_of_niuzao_temple_InstanceMapScript(map);
    }
};

void AddSC_instance_siege_of_niuzao_temple()
{
    new instance_siege_of_niuzao_temple();
}
