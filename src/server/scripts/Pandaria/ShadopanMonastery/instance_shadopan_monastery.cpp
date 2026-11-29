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
#include "shadopan_monastery.h"
#include "Creature.h"
#include "CreatureData.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"

ObjectData const creatureData[] =
{
    { NPC_GU_CLOUDSTRIKE,       BOSS_GU_CLOUDSTRIKE     },
    { NPC_MASTER_SNOWDRIFT,     BOSS_MASTER_SNOWDRIFT   },
    { NPC_SHA_OF_VIOLENCE,      BOSS_SHA_OF_VIOLENCE    },
    { NPC_TARAN_ZHU,            BOSS_TARAN_ZHU          },
    { NPC_AZURE_SERPENT,        DATA_AZURE_SERPENT      },
    { 0,                        0                       } // END
};

ObjectData const gameObjectData[] =
{
    { GO_SNOWDRIFT_POSSESSIONS, DATA_SNOWDRIFT_POSSESSIONS  },
    { GO_TARAN_ZHU_STASH,       DATA_TARAN_ZHU_STASH        },
    { 0,                        0                           } // END
};

DoorData const doorData[] =
{
    { GO_CLOUDSTRIKE_ENTRANCE,  BOSS_GU_CLOUDSTRIKE,    EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_CLOUDSTRIKE_EXIT,      BOSS_GU_CLOUDSTRIKE,    EncounterDoorBehavior::OpenWhenDone             },
    { GO_SNOWDRIFT_ENTRANCE,    BOSS_MASTER_SNOWDRIFT,  EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_SNOWDRIFT_EXIT,        BOSS_MASTER_SNOWDRIFT,  EncounterDoorBehavior::OpenWhenDone             },
    { GO_SHA_ENTRANCE,          BOSS_SHA_OF_VIOLENCE,   EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_SHA_EXIT,              BOSS_SHA_OF_VIOLENCE,   EncounterDoorBehavior::OpenWhenDone             },
    { 0,                        0,                      EncounterDoorBehavior::OpenWhenDone             } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_GU_CLOUDSTRIKE,      {{ 1303 }} },
    { BOSS_MASTER_SNOWDRIFT,    {{ 1304 }} },
    { BOSS_SHA_OF_VIOLENCE,     {{ 1305 }} },
    { BOSS_TARAN_ZHU,           {{ 1306 }} }
};

class instance_shadopan_monastery : public InstanceMapScript
{
public:
    instance_shadopan_monastery() : InstanceMapScript(SPMScriptName, 959) { }

    struct instance_shadopan_monastery_InstanceMapScript : public InstanceScript
    {
        instance_shadopan_monastery_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameObjectData);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);

            _snowdriftSpawnId = 0;
            _archeryState = ARCHERY_NONE;
        }

        uint32 GetCreatureEntry(ObjectGuid::LowType spawnId, CreatureData const* data) override
        {
            // The world data spawns Master Snowdrift twice on the same spot; two copies would both run the gauntlet
            if (data->id == NPC_MASTER_SNOWDRIFT)
            {
                if (!_snowdriftSpawnId)
                    _snowdriftSpawnId = spawnId;
                else if (spawnId != _snowdriftSpawnId)
                    return 0;
            }

            return data->id;
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            switch (go->GetEntry())
            {
                case GO_SNOWDRIFT_POSSESSIONS:
                    UpdateChest(go, BOSS_MASTER_SNOWDRIFT);
                    break;
                case GO_TARAN_ZHU_STASH:
                    UpdateChest(go, BOSS_TARAN_ZHU);
                    break;
                default:
                    break;
            }
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            switch (type)
            {
                case BOSS_MASTER_SNOWDRIFT:
                    if (GameObject* chest = GetGameObject(DATA_SNOWDRIFT_POSSESSIONS))
                        UpdateChest(chest, BOSS_MASTER_SNOWDRIFT);
                    break;
                case BOSS_TARAN_ZHU:
                    if (GameObject* chest = GetGameObject(DATA_TARAN_ZHU_STASH))
                        UpdateChest(chest, BOSS_TARAN_ZHU);

                    // The Hatred bar only exists while the fight is on
                    if (state == IN_PROGRESS)
                    {
                        instance->DoOnPlayers([](Player* player)
                        {
                            if (player->IsAlive() && !player->IsGameMaster())
                                player->AddAura(SPELL_HATRED, player);
                        });
                    }
                    else
                    {
                        instance->DoOnPlayers([](Player* player)
                        {
                            player->RemoveAurasDueToSpell(SPELL_HATRED);
                            player->RemoveAurasDueToSpell(SPELL_HAZE_OF_HATE);
                            player->RemoveAurasDueToSpell(SPELL_HAZE_OF_HATE_VISUAL);
                        });
                    }
                    break;
                default:
                    break;
            }

            return true;
        }

        void SetData(uint32 type, uint32 data) override
        {
            if (type == DATA_ARCHERY)
                _archeryState = data;
        }

        uint32 GetData(uint32 type) const override
        {
            if (type == DATA_ARCHERY)
                return _archeryState;

            return 0;
        }

    private:
        // The reward chests stand in the world from the start; they can only be opened once their boss is defeated
        void UpdateChest(GameObject* chest, uint32 bossId)
        {
            if (GetBossState(bossId) == DONE)
                chest->RemoveFlag(GO_FLAG_NOT_SELECTABLE);
            else
                chest->SetFlag(GO_FLAG_NOT_SELECTABLE);
        }

        ObjectGuid::LowType _snowdriftSpawnId;
        uint32 _archeryState;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_shadopan_monastery_InstanceMapScript(map);
    }
};

void AddSC_instance_shadopan_monastery()
{
    new instance_shadopan_monastery();
}
