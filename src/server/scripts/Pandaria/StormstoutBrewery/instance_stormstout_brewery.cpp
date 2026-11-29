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
#include "stormstout_brewery.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"

ObjectData const creatureData[] =
{
    { NPC_OOK_OOK,      BOSS_OOK_OOK    },
    { NPC_HOPTALLUS,    BOSS_HOPTALLUS  },
    { NPC_YAN_ZHU,      BOSS_YAN_ZHU    },
    { NPC_UNCLE_GAO,    DATA_UNCLE_GAO  },
    { NPC_NIBBLER,      DATA_NIBBLER    },
    { 0,                0               } // END
};

DoorData const doorData[] =
{
    { GO_OOK_OOK_EXIT_DOOR,     BOSS_OOK_OOK,   EncounterDoorBehavior::OpenWhenDone             },
    { GO_HOPTALLUS_ENTRANCE,    BOSS_HOPTALLUS, EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_YAN_ZHU_ENTRANCE,      BOSS_YAN_ZHU,   EncounterDoorBehavior::OpenWhenNotInProgress    },
    { 0,                        0,              EncounterDoorBehavior::OpenWhenDone             } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_OOK_OOK,     {{ 1412 }} },
    { BOSS_HOPTALLUS,   {{ 1413 }} },
    { BOSS_YAN_ZHU,     {{ 1414 }} }
};

class instance_stormstout_brewery : public InstanceMapScript
{
public:
    instance_stormstout_brewery() : InstanceMapScript(SBScriptName, 961) { }

    struct instance_stormstout_brewery_InstanceMapScript : public InstanceScript
    {
        instance_stormstout_brewery_InstanceMapScript(InstanceMap* map) : InstanceScript(map),
            _hozenSlain(*this, "HozenSlain", 0),
            _brewLight(*this, "BrewLight", 0),
            _brewDark(*this, "BrewDark", 0)
        {
            SetHeaders(SBDataHeader);
            SetBossNumber(SBEncounterCount);
            LoadObjectData(creatureData, nullptr);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }

        bool IsHozenPartyRunning() const
        {
            return uint32(_hozenSlain) < HOZEN_SLAIN_FOR_OOK_OOK && GetBossState(BOSS_OOK_OOK) != DONE;
        }

        void OnPlayerEnter(Player* player) override
        {
            InstanceScript::OnPlayerEnter(player);

            // The Banana Bar counts the hozen partygoers disrupted until Ook-Ook shows up
            if (!IsHozenPartyRunning())
            {
                player->RemoveAurasDueToSpell(SPELL_BANANA_BAR);
                return;
            }

            if (!player->HasAura(SPELL_BANANA_BAR))
                player->AddAura(SPELL_BANANA_BAR, player);
            player->SetPower(POWER_ALTERNATE_POWER, int32(_hozenSlain));
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_HOZEN_PARTY_ANIMAL_1:
                case NPC_HOZEN_PARTY_ANIMAL_2:
                case NPC_HOZEN_PARTY_ANIMAL_3:
                    _partyAnimalGuids.insert(creature->GetGUID());
                    break;
                default:
                    break;
            }
        }

        void OnCreatureRemove(Creature* creature) override
        {
            InstanceScript::OnCreatureRemove(creature);

            switch (creature->GetEntry())
            {
                case NPC_HOZEN_PARTY_ANIMAL_1:
                case NPC_HOZEN_PARTY_ANIMAL_2:
                case NPC_HOZEN_PARTY_ANIMAL_3:
                    _partyAnimalGuids.erase(creature->GetGUID());
                    break;
                default:
                    break;
            }
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (unit->GetTypeId() != TYPEID_UNIT || !IsHozenPartyRunning())
                return;

            switch (unit->GetEntry())
            {
                case NPC_HOZEN_PARTY_ANIMAL_1:
                case NPC_HOZEN_PARTY_ANIMAL_2:
                case NPC_HOZEN_PARTY_ANIMAL_3:
                case NPC_DRUNKEN_HOZEN_BRAWLER:
                case NPC_SLEEPY_HOZEN_BRAWLER:
                case NPC_INFLAMED_HOZEN_BRAWLER:
                case NPC_SODDEN_HOZEN_BRAWLER:
                    break;
                default:
                    return;
            }

            uint32 slain = std::min<uint32>(uint32(_hozenSlain) + 1, HOZEN_SLAIN_FOR_OOK_OOK);
            _hozenSlain = slain;

            instance->DoOnPlayers([slain](Player* player)
            {
                if (player->HasAura(SPELL_BANANA_BAR))
                    player->SetPower(POWER_ALTERNATE_POWER, int32(slain));
            });

            if (slain >= HOZEN_SLAIN_FOR_OOK_OOK)
                EndHozenParty();
        }

        // Enough partygoers disrupted: the party is over and Ook-Ook comes down to deal with the group
        void EndHozenParty()
        {
            DoRemoveAurasDueToSpellOnPlayers(SPELL_BANANA_BAR);

            if (Creature* ookOok = GetCreature(BOSS_OOK_OOK))
                if (ookOok->IsAlive() && ookOok->IsAIEnabled())
                    ookOok->AI()->DoAction(ACTION_OOK_OOK_INTRO);

            // Copy: a party animal that despawns removes itself from the set
            GuidSet const partyAnimals = _partyAnimalGuids;
            for (ObjectGuid const& guid : partyAnimals)
                if (Creature* partyAnimal = instance->GetCreature(guid))
                    if (partyAnimal->IsAlive() && partyAnimal->IsAIEnabled())
                        partyAnimal->AI()->DoAction(ACTION_PARTY_OVER);
        }

        void SetData(uint32 type, uint32 /*data*/) override
        {
            // The brews are rolled once per instance, the first time Uncle Gao starts brewing
            switch (type)
            {
                case DATA_BREW_LIGHT:
                    if (uint32(_brewLight) == 0)
                        _brewLight = urand(BREW_CHOICE_FIRST, BREW_CHOICE_SECOND);
                    break;
                case DATA_BREW_DARK:
                    if (uint32(_brewDark) == 0)
                        _brewDark = urand(BREW_CHOICE_FIRST, BREW_CHOICE_SECOND);
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_HOZEN_SLAIN:
                    return _hozenSlain;
                case DATA_BREW_LIGHT:
                    return _brewLight;
                case DATA_BREW_DARK:
                    return _brewDark;
                default:
                    return 0;
            }
        }

    private:
        PersistentInstanceScriptValue<uint32> _hozenSlain;
        PersistentInstanceScriptValue<uint32> _brewLight;
        PersistentInstanceScriptValue<uint32> _brewDark;
        GuidSet _partyAnimalGuids;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_stormstout_brewery_InstanceMapScript(map);
    }
};

void AddSC_instance_stormstout_brewery()
{
    new instance_stormstout_brewery();
}
