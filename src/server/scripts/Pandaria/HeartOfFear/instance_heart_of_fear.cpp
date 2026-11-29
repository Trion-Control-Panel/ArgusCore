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
#include "heart_of_fear.h"
#include "Creature.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"

ObjectData const creatureData[] =
{
    { NPC_ZORLOK,       DATA_ZORLOK     },
    { NPC_TAYAK,        DATA_TAYAK      },
    { NPC_GARALON,      DATA_GARALON    },
    { NPC_MELJARAK,     DATA_MELJARAK   },
    { NPC_UNSOK,        DATA_UNSOK      },
    { NPC_SHEKZEER,     DATA_SHEKZEER   },
    { 0,                0               } // END
};

// All doors are spawned closed. Several rows for one door must all allow it to open.
DoorData const doorData[] =
{
    // Antechamber, in front of the Oratorium: shut only while Zor'lok fights (as in the reference)
    { GOB_ANTECHAMBER_DOOR_ENTRANCE,    DATA_ZORLOK,    EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GOB_ANTECHAMBER_DOOR_EXIT,        DATA_ZORLOK,    EncounterDoorBehavior::OpenWhenNotInProgress    },
    // Oratorium of the Voice (Zor'lok)
    { GOB_ORATIUM_DOOR_ENTRANCE,        DATA_ZORLOK,    EncounterDoorBehavior::OpenWhenNotInProgress    },
    // Training Quarters (Ta'yak)
    { GOB_QUARTERS_DOOR_ENTRANCE,       DATA_ZORLOK,    EncounterDoorBehavior::OpenWhenDone             },
    { GOB_QUARTERS_DOOR_ENTRANCE,       DATA_TAYAK,     EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GOB_QUARTERS_DOOR_EXIT,           DATA_TAYAK,     EncounterDoorBehavior::OpenWhenDone             },
    // Stairway up to Garalon's terrace
    { GOB_STAIRWAYS_DOOR_EXIT,          DATA_TAYAK,     EncounterDoorBehavior::OpenWhenDone             },
    // Staging Balcony (Mel'jarak) and the atrium behind it
    { GOB_BALCONY_DOOR_EXIT,            DATA_MELJARAK,  EncounterDoorBehavior::OpenWhenDone             },
    { GOB_ATRIUM_DOOR_ENTRANCE,         DATA_MELJARAK,  EncounterDoorBehavior::OpenWhenDone             },
    { GOB_ATRIUM_DOOR_EXIT,             DATA_MELJARAK,  EncounterDoorBehavior::OpenWhenDone             },
    // Amber Research Sanctum (Un'sok)
    { GOB_SANCTUM_DOOR_ENTRANCE,        DATA_MELJARAK,  EncounterDoorBehavior::OpenWhenDone             },
    { GOB_SANCTUM_DOOR_ENTRANCE,        DATA_UNSOK,     EncounterDoorBehavior::OpenWhenNotInProgress    },
    // Heart of Fear (Shek'zeer)
    { GOB_HEARTOFFEAR_DOOR_ENTRANCE,    DATA_UNSOK,     EncounterDoorBehavior::OpenWhenDone             },
    { GOB_HEARTOFFEAR_DOOR_ENTRANCE,    DATA_SHEKZEER,  EncounterDoorBehavior::OpenWhenNotInProgress    },
    { 0,                                0,              EncounterDoorBehavior::OpenWhenDone             } // END
};

DungeonEncounterData const encounters[] =
{
    { DATA_ZORLOK,      {{ 1507 }} },
    { DATA_TAYAK,       {{ 1504 }} },
    { DATA_GARALON,     {{ 1463 }} },
    { DATA_MELJARAK,    {{ 1498 }} },
    { DATA_UNSOK,       {{ 1499 }} },
    { DATA_SHEKZEER,    {{ 1501 }} }
};

class instance_heart_of_fear : public InstanceMapScript
{
public:
    instance_heart_of_fear() : InstanceMapScript(HoFScriptName, 1009) { }

    struct instance_heart_of_fear_InstanceMapScript : public InstanceScript
    {
        instance_heart_of_fear_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(HoFDataHeader);
            SetBossNumber(HoFEncounterCount);
            LoadObjectData(creatureData, nullptr);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            switch (go->GetEntry())
            {
                case GOB_ORATIUM_DOOR_ENTRANCE:
                case GOB_QUARTERS_DOOR_ENTRANCE:
                case GOB_QUARTERS_DOOR_EXIT:
                case GOB_STAIRWAYS_DOOR_EXIT:
                case GOB_BALCONY_DOOR_EXIT:
                case GOB_SANCTUM_DOOR_ENTRANCE:
                case GOB_HEARTOFFEAR_DOOR_ENTRANCE:
                case GOB_EMPRESS_CHAMBER:
                case GOB_MANTID_QUEEN_CEIL:
                    _gameObjectGuids[go->GetEntry()] = go->GetGUID();
                    break;
                default:
                    break;
            }
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            switch (type)
            {
                case NPC_ZORLOK:
                    return GetObjectGuid(DATA_ZORLOK);
                case NPC_TAYAK:
                    return GetObjectGuid(DATA_TAYAK);
                case NPC_GARALON:
                    return GetObjectGuid(DATA_GARALON);
                case NPC_MELJARAK:
                    return GetObjectGuid(DATA_MELJARAK);
                case NPC_UNSOK:
                    return GetObjectGuid(DATA_UNSOK);
                case NPC_SHEKZEER:
                    return GetObjectGuid(DATA_SHEKZEER);
                default:
                    break;
            }

            auto itr = _gameObjectGuids.find(type);
            if (itr != _gameObjectGuids.end())
                return itr->second;

            return InstanceScript::GetGuidData(type);
        }

        bool CheckRequiredBosses(uint32 bossId, Player const* player = nullptr) const override
        {
            if (!InstanceScript::CheckRequiredBosses(bossId, player))
                return false;

            // The encounters must be done in order; the second Raid Finder wing starts at Mel'jarak
            if (instance->IsLFR() && bossId == DATA_MELJARAK)
                return true;

            if (bossId > DATA_ZORLOK && bossId <= DATA_SHEKZEER)
                if (GetBossState(bossId - 1) != DONE)
                    return false;

            return true;
        }

        void OnPlayerLeave(Player* player) override
        {
            InstanceScript::OnPlayerLeave(player);

            // Un'sok's Reshape Life must not follow the player out of the raid
            player->RemoveAurasDueToSpell(SPELL_RESHAPE_LIFE);
        }

    private:
        std::unordered_map<uint32, ObjectGuid> _gameObjectGuids;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_heart_of_fear_InstanceMapScript(map);
    }
};

void AddSC_instance_heart_of_fear()
{
    new instance_heart_of_fear();
}
