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
#include "grim_batol.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "InstanceScript.h"
#include "Map.h"

ObjectData const creatureData[] =
{
    { NPC_GENERAL_UMBRISS,      BOSS_GENERAL_UMBRISS        },
    { NPC_FORGEMASTER_THRONGUS, BOSS_FORGEMASTER_THRONGUS   },
    { NPC_DRAHGA_SHADOWBURNER,  BOSS_DRAHGA_SHADOWBURNER    },
    { NPC_ERUDAX,               BOSS_ERUDAX                 },
    { NPC_VALIONA,              DATA_VALIONA                },
    { 0,                        0                           } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_GENERAL_UMBRISS,         {{ 1051 }}  },
    { BOSS_FORGEMASTER_THRONGUS,    {{ 1050 }}  },
    { BOSS_DRAHGA_SHADOWBURNER,     {{ 1048 }}  },
    { BOSS_ERUDAX,                  {{ 1049 }}  }
};

class instance_grim_batol : public InstanceMapScript
{
public:
    instance_grim_batol() : InstanceMapScript(GBTScriptName, 670) { }

    struct instance_grim_batol_InstanceMapScript : public InstanceScript
    {
        instance_grim_batol_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, nullptr);
            LoadDungeonEncounterData(encounters);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            // These are summoned by players or stalkers through spells; hand them to the boss so they despawn with the encounter
            uint32 bossId = 0;
            switch (creature->GetEntry())
            {
                case NPC_BLITZ_STALKER:
                case NPC_GROUND_SIEGE_STALKER:
                    bossId = BOSS_GENERAL_UMBRISS;
                    break;
                case NPC_CAVE_IN_STALKER:
                case NPC_FIXATE_STALKER:
                    bossId = BOSS_FORGEMASTER_THRONGUS;
                    break;
                case NPC_INVOKED_FLAMING_SPIRIT:
                case NPC_SEEPING_TWILIGHT:
                case NPC_DEVOURING_FLAMES:
                    bossId = BOSS_DRAHGA_SHADOWBURNER;
                    break;
                case NPC_SHADOW_GALE_STALKER:
                case NPC_TWILIGHT_HATCHLING:
                    bossId = BOSS_ERUDAX;
                    break;
                default:
                    return;
            }

            if (Creature* boss = GetCreature(bossId))
                if (boss->IsAIEnabled() && boss->IsEngaged())
                    boss->AI()->JustSummoned(creature);
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            // A failed Erudax attempt respawns Alexstrasza's eggs the corruptors have destroyed
            if (type == BOSS_ERUDAX && state == FAIL)
                for (ObjectGuid const& guid : _corruptedEggGUIDs)
                    if (Creature* egg = instance->GetCreature(guid))
                        egg->DespawnOrUnsummon(0s, 30s);

            if (type == BOSS_ERUDAX && (state == FAIL || state == DONE))
                _corruptedEggGUIDs.clear();

            return true;
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (unit->GetEntry() == NPC_ALEXSTRASZAS_EGG && GetBossState(BOSS_ERUDAX) == IN_PROGRESS)
                _corruptedEggGUIDs.insert(unit->GetGUID());
        }

    private:
        GuidSet _corruptedEggGUIDs;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_grim_batol_InstanceMapScript(map);
    }
};

void AddSC_instance_grim_batol()
{
    new instance_grim_batol();
}
