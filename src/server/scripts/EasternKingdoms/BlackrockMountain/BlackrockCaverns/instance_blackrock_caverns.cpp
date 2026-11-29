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
#include "blackrock_caverns.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "InstanceScript.h"

ObjectData const creatureData[] =
{
    { NPC_ROMOGG_BONECRUSHER,       DATA_ROMOGG_BONECRUSHER         },
    { NPC_CORLA,                    DATA_CORLA                      },
    { NPC_KARSH_STEELBENDER,        DATA_KARSH_STEELBENDER          },
    { NPC_BEAUTY,                   DATA_BEAUTY                     },
    { NPC_ASCENDANT_LORD_OBSIDIUS,  DATA_ASCENDANT_LORD_OBSIDIUS    },
    { NPC_RAZ_THE_CRAZED,           DATA_RAZ_THE_CRAZED             },
    { 0,                            0                               }
};

DungeonEncounterData const encounters[] =
{
    { DATA_ROMOGG_BONECRUSHER, {{ 1040 }} },
    { DATA_CORLA, {{ 1038 }} },
    { DATA_KARSH_STEELBENDER, {{ 1039 }} },
    { DATA_BEAUTY, {{ 1037 }} },
    { DATA_ASCENDANT_LORD_OBSIDIUS, {{ 1036 }} }
};

class instance_blackrock_caverns : public InstanceMapScript
{
    public:
        instance_blackrock_caverns(): InstanceMapScript(BCScriptName, 645) { }

        struct instance_blackrock_caverns_InstanceMapScript : public InstanceScript
        {
            instance_blackrock_caverns_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
            {
                SetHeaders(DataHeader);
                SetBossNumber(EncounterCount);
                LoadObjectData(creatureData, nullptr);
                LoadDungeonEncounterData(encounters);
            }

            void OnCreatureCreate(Creature* creature) override
            {
                InstanceScript::OnCreatureCreate(creature);

                // These adds are summoned by players (Quake) or by invisible stalkers (Angered Earth, Bound Flames), never by the
                // boss itself, so hand them to the boss to be tracked and despawned with the encounter.
                switch (creature->GetEntry())
                {
                    case NPC_QUAKE:
                    case NPC_ANGERED_EARTH:
                        if (Creature* romogg = GetCreature(DATA_ROMOGG_BONECRUSHER))
                            if (romogg->IsAIEnabled())
                                romogg->AI()->JustSummoned(creature);
                        break;
                    case NPC_BOUND_FLAMES:
                        if (Creature* karsh = GetCreature(DATA_KARSH_STEELBENDER))
                            if (karsh->IsAIEnabled())
                                karsh->AI()->JustSummoned(creature);
                        break;
                    default:
                        break;
                }
            }
        };

        InstanceScript* GetInstanceScript(InstanceMap* map) const override
        {
            return new instance_blackrock_caverns_InstanceMapScript(map);
        }
};

void AddSC_instance_blackrock_caverns()
{
    new instance_blackrock_caverns();
}
