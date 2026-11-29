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
#include "throne_of_the_tides.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"

ObjectData const creatureData[] =
{
    { NPC_LADY_NAZJAR,          BOSS_LADY_NAZJAR            },
    { NPC_COMMANDER_ULTHOK,     BOSS_COMMANDER_ULTHOK       },
    { NPC_MINDBENDER_GURSHA,    BOSS_MINDBENDER_GURSHA      },
    { NPC_OZUMAT,               DATA_OZUMAT                 },
    { NPC_ERUNAK_STONESPEAKER,  DATA_ERUNAK_STONESPEAKER    },
    { NPC_NEPTULON,             DATA_NEPTULON               },
    { NPC_OZUMAT_VEHICLE,       DATA_OZUMAT_VEHICLE         },
    { 0,                        0                           } // END
};

ObjectData const gameObjectData[] =
{
    { GO_NEPTULONS_CACHE_NORMAL,    DATA_NEPTULONS_CACHE_NORMAL },
    { GO_NEPTULONS_CACHE_HEROIC,    DATA_NEPTULONS_CACHE_HEROIC },
    { 0,                            0                           } // END
};

// The two Abyssal Maw doors frame Commander Ulthok's hall; the inner one also seals Lady Naz'jar's chamber during her fight.
// The Ozumat wing door was opened by a trash event in the original instance; here it opens once Mindbender Ghur'sha is dead.
DoorData const doorData[] =
{
    { GO_DOODAD_ABYSSAL_MAW_DOOR_1, BOSS_COMMANDER_ULTHOK,  EncounterDoorBehavior::OpenWhenNotInProgress  },
    { GO_DOODAD_ABYSSAL_MAW_DOOR_2, BOSS_COMMANDER_ULTHOK,  EncounterDoorBehavior::OpenWhenNotInProgress  },
    { GO_DOODAD_ABYSSAL_MAW_DOOR_2, BOSS_LADY_NAZJAR,       EncounterDoorBehavior::OpenWhenNotInProgress  },
    { GO_DOODAD_ABYSSAL_MAW_DOOR_4, BOSS_MINDBENDER_GURSHA, EncounterDoorBehavior::OpenWhenDone           },
    { GO_DOODAD_ABYSSAL_MAW_DOOR_4, BOSS_OZUMAT,            EncounterDoorBehavior::OpenWhenNotInProgress  },
    { 0,                            0,                      EncounterDoorBehavior::OpenWhenDone           } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_LADY_NAZJAR,         {{ 1045 }}  },
    { BOSS_COMMANDER_ULTHOK,    {{ 1044 }}  },
    { BOSS_MINDBENDER_GURSHA,   {{ 1046 }}  },
    { BOSS_OZUMAT,              {{ 1047 }}  }
};

class instance_throne_of_the_tides : public InstanceMapScript
{
public:
    instance_throne_of_the_tides() : InstanceMapScript(TotTScriptName, 643) { }

    struct instance_throne_of_the_tides_InstanceMapScript : public InstanceScript
    {
        instance_throne_of_the_tides_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameObjectData);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            switch (go->GetEntry())
            {
                case GO_NEPTULONS_CACHE_NORMAL:
                case GO_NEPTULONS_CACHE_HEROIC:
                    UpdateCacheState(go);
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
                case BOSS_LADY_NAZJAR:
                    // Commander Ulthok only breaks into his hall once Lady Naz'jar is dead
                    if (state == DONE)
                        if (Creature* ulthok = GetCreature(BOSS_COMMANDER_ULTHOK))
                            if (ulthok->IsAIEnabled())
                                ulthok->AI()->DoAction(ACTION_ULTHOK_ARRIVE);
                    break;
                case BOSS_OZUMAT:
                    if (state == DONE)
                    {
                        if (GameObject* cache = GetGameObject(DATA_NEPTULONS_CACHE_NORMAL))
                            UpdateCacheState(cache);
                        if (GameObject* cache = GetGameObject(DATA_NEPTULONS_CACHE_HEROIC))
                            UpdateCacheState(cache);
                    }
                    break;
                default:
                    break;
            }

            return true;
        }

    private:
        // Both caches are spawned in every difficulty; only the one matching the difficulty becomes lootable, and only after Ozumat
        void UpdateCacheState(GameObject* cache)
        {
            bool heroicCache = cache->GetEntry() == GO_NEPTULONS_CACHE_HEROIC;
            if (GetBossState(BOSS_OZUMAT) == DONE && heroicCache == instance->IsHeroic())
                cache->RemoveFlag(GO_FLAG_NOT_SELECTABLE);
            else
                cache->SetFlag(GO_FLAG_NOT_SELECTABLE);
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_throne_of_the_tides_InstanceMapScript(map);
    }
};

void AddSC_instance_throne_of_the_tides()
{
    new instance_throne_of_the_tides();
}
