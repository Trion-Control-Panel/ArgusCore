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
#include "shadowfang_keep.h"
#include "AreaBoundary.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"

ObjectData const creatureData[] =
{
    { NPC_BARON_ASHBURY,        BOSS_BARON_ASHBURY          },
    { NPC_BARON_SILVERLAINE,    BOSS_BARON_SILVERLAINE      },
    { NPC_COMMANDER_SPRINGVALE, BOSS_COMMANDER_SPRINGVALE   },
    { NPC_LORD_WALDEN,          BOSS_LORD_WALDEN            },
    { NPC_LORD_GODFREY,         BOSS_LORD_GODFREY           },
    { 0,                        0                           } // END
};

ObjectData const gameobjectData[] =
{
    { GO_COURTYARD_DOOR,    DATA_COURTYARD_DOOR },
    { GO_SORCERERS_DOOR,    DATA_SORCERER_GATE  },
    { GO_ARUGALS_LAIR,      DATA_ARUGAL_DOOR    },
    { 0,                    0                   } // END
};

// The courtyard and the sorcerer's gate were opened by the friendly faction troops in the original event; those spawns are not
// in our world data, so the doors simply open once the boss that guards them is dead. Arugal's lair is Lord Godfrey's room door.
DoorData const doorData[] =
{
    { GO_COURTYARD_DOOR,    BOSS_BARON_ASHBURY, EncounterDoorBehavior::OpenWhenDone           },
    { GO_SORCERERS_DOOR,    BOSS_LORD_WALDEN,   EncounterDoorBehavior::OpenWhenDone           },
    { GO_ARUGALS_LAIR,      BOSS_LORD_GODFREY,  EncounterDoorBehavior::OpenWhenNotInProgress  },
    { 0,                    0,                  EncounterDoorBehavior::OpenWhenDone           } // END
};

BossBoundaryData const boundaries =
{
    { BOSS_COMMANDER_SPRINGVALE, new ParallelogramBoundary(Position(-222.75f, 2269.03f), Position(-217.60f, 2249.65f), Position(-267.47f, 2256.10f)) },
    { BOSS_LORD_WALDEN, new CircleBoundary(Position(-146.58f, 2173.037f), 17.0f) }
};

DungeonEncounterData const encounters[] =
{
    { BOSS_BARON_ASHBURY,           {{ 1069 }}  },
    { BOSS_BARON_SILVERLAINE,       {{ 1070 }}  },
    { BOSS_COMMANDER_SPRINGVALE,    {{ 1071 }}  },
    { BOSS_LORD_WALDEN,             {{ 1073 }}  },
    { BOSS_LORD_GODFREY,            {{ 1072 }}  },
    { BOSS_APOTHECARY_HUMMEL,       {{ 2879 }}  }
};

class instance_shadowfang_keep : public InstanceMapScript
{
public:
    instance_shadowfang_keep() : InstanceMapScript(SFKScriptName, 33) { }

    struct instance_shadowfang_keep_InstanceMapScript : public InstanceScript
    {
        instance_shadowfang_keep_InstanceMapScript(InstanceMap* map) : InstanceScript(map), _teamInInstance(0)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameobjectData);
            LoadDoorData(doorData);
            LoadBossBoundaries(boundaries);
            LoadDungeonEncounterData(encounters);
        }

        void OnPlayerEnter(Player* player) override
        {
            if (!_teamInInstance)
                _teamInInstance = player->GetTeam();
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_PISTOL_BARRAGE_DUMMY:
                    // Summoned by the player Lord Godfrey targets with Pistol Barrage, so hand it over to him
                    if (Creature* godfrey = GetCreature(BOSS_LORD_GODFREY))
                        if (godfrey->IsAIEnabled())
                            godfrey->AI()->JustSummoned(creature);
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_TEAM_IN_INSTANCE:
                    return _teamInInstance;
                default:
                    break;
            }
            return 0;
        }

    private:
        uint32 _teamInInstance;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_shadowfang_keep_InstanceMapScript(map);
    }
};

void AddSC_instance_shadowfang_keep()
{
    new instance_shadowfang_keep();
}
