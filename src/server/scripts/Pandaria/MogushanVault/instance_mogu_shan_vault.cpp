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
#include "mogu_shan_vault.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "EventMap.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"

ObjectData const creatureData[] =
{
    { NPC_FENG,         DATA_FENG               },
    { NPC_GARAJAL,      DATA_GARAJAL            },
    { NPC_ELEGON,       DATA_ELEGON             },
    { 0,                0                       } // END
};

DoorData const doorData[] =
{
    { GOB_STONE_GUARD_DOOR_ENTRANCE,    DATA_STONE_GUARD,       EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GOB_STONE_GUARD_DOOR_EXIT,        DATA_STONE_GUARD,       EncounterDoorBehavior::OpenWhenDone             },
    { GOB_FENG_DOOR_FENCE,              DATA_FENG,              EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GOB_FENG_DOOR_EXIT,               DATA_FENG,              EncounterDoorBehavior::OpenWhenDone             },
    { GOB_GARAJAL_FENCE,                DATA_GARAJAL,           EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GOB_GARAJAL_EXIT,                 DATA_GARAJAL,           EncounterDoorBehavior::OpenWhenDone             },
    { GOB_SPIRIT_KINGS_WIND_WALL,       DATA_SPIRIT_KINGS,      EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GOB_SPIRIT_KINGS_EXIT,            DATA_SPIRIT_KINGS,      EncounterDoorBehavior::OpenWhenDone             },
    { GOB_ELEGON_DOOR_ENTRANCE,         DATA_SPIRIT_KINGS,      EncounterDoorBehavior::OpenWhenDone             },
    { GOB_CELESTIAL_DOOR,               DATA_ELEGON,            EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GOB_WILL_OF_EMPEROR_ENTRANCE,     DATA_ELEGON,            EncounterDoorBehavior::OpenWhenDone             },
    { 0,                                0,                      EncounterDoorBehavior::OpenWhenDone             } // END
};

DungeonEncounterData const encounters[] =
{
    { DATA_STONE_GUARD,         {{ 1395 }} },
    { DATA_FENG,                {{ 1390 }} },
    { DATA_GARAJAL,             {{ 1434 }} },
    { DATA_SPIRIT_KINGS,        {{ 1436 }} },
    { DATA_ELEGON,              {{ 1500 }} },
    { DATA_WILL_OF_EMPEROR,     {{ 1407 }} }
};

enum MSVInstanceEvents
{
    EVENT_STONE_GUARD_REMOVE_EXTRA  = 1
};

enum MSVInstanceSpells
{
    SPELL_TILES_AURA_EFFECT     = 116541,   // Stone Guard, Energized Tiles
    SPELL_SHROUD_OF_REVERSAL    = 115972    // Feng, Inversion
};

class instance_mogu_shan_vault : public InstanceMapScript
{
public:
    instance_mogu_shan_vault() : InstanceMapScript(MSVScriptName, 1008) { }

    struct instance_mogu_shan_vault_InstanceMapScript : public InstanceScript
    {
        instance_mogu_shan_vault_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(MSVDataHeader);
            SetBossNumber(MSVEncounterCount);
            LoadObjectData(creatureData, nullptr);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);

            _removedGuardianEntry = 0;
            _showMeYourMoves = false;
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_STONE_GUARD_CONTROLER:
                    _stoneGuardControlerGuid = creature->GetGUID();
                    break;
                case NPC_JASPER:
                case NPC_JADE:
                case NPC_AMETHYST:
                case NPC_COBALT:
                    _stoneGuardGUIDs[creature->GetEntry()] = creature->GetGUID();
                    // 10-player and LFR fights use only three of the four guardians
                    if (GetBossState(DATA_STONE_GUARD) != DONE && UsesThreeGuardians())
                        _events.ScheduleEvent(EVENT_STONE_GUARD_REMOVE_EXTRA, 1s);
                    break;
                case NPC_CURSED_MOGU_SCULPTURE_2:
                    if (!_cursedMogu1Guid)
                        _cursedMogu1Guid = creature->GetGUID();
                    else
                        _cursedMogu2Guid = creature->GetGUID();
                    break;
                case NPC_GHOST_ESSENCE:
                    _ghostEssenceGuid = creature->GetGUID();
                    break;
                case NPC_SIPHONING_SHIELD:
                    _siphonShieldGuid = creature->GetGUID();
                    break;
                case NPC_SPIRIT_GUID_CONTROLER:
                    _spiritKingsControlerGuid = creature->GetGUID();
                    break;
                case NPC_ZIAN:
                case NPC_MENG:
                case NPC_QIANG:
                case NPC_SUBETAI:
                    _spiritKingsGUIDs[creature->GetEntry()] = creature->GetGUID();
                    break;
                case NPC_INFINITE_ENERGY:
                    _infiniteEnergyGuid = creature->GetGUID();
                    break;
                case NPC_QIN_XI:
                    _qinxiGuid = creature->GetGUID();
                    break;
                case NPC_JAN_XI:
                    _janxiGuid = creature->GetGUID();
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            switch (go->GetEntry())
            {
                case GOB_SPEAR_STATUE:
                case GOB_FIST_STATUE:
                case GOB_STAFF_STATUE:
                    _fengStatuesGUIDs[go->GetEntry()] = go->GetGUID();
                    break;
                case GOB_SHIELD_STATUE:
                    // The Shield statue (Siphoning Shield) is a heroic-only phase of Feng
                    if (!instance->IsHeroic())
                        go->SetObjectScale(0.001f);
                    else
                        _fengStatuesGUIDs[go->GetEntry()] = go->GetGUID();
                    break;
                case GOB_STONE_GUARD_DOOR_EXIT:
                    _stoneGuardExitGuid = go->GetGUID();
                    break;
                case GOB_INVERSION:
                    _inversionGobGuid = go->GetGUID();
                    break;
                case GOB_CANCEL:
                    _cancelGobGuid = go->GetGUID();
                    break;
                case GOB_ENERGY_PLATFORM:
                    _energyPlatformGuid = go->GetGUID();
                    go->SetGoState(GO_STATE_ACTIVE);
                    break;
                case GOB_ELEGON_DOOR_ENTRANCE:
                    _ancientMoguDoorGuid = go->GetGUID();
                    break;
                case GOB_WILL_OF_EMPEROR_ENTRANCE:
                    _emperorsDoorGuid = go->GetGUID();
                    break;
                case GOB_ENERGY_TITAN_DISK:
                    _titanDiskGuid = go->GetGUID();
                    break;
                case GOB_ENERGY_TITAN_CIRCLE_1:
                case GOB_ENERGY_TITAN_CIRCLE_2:
                case GOB_ENERGY_TITAN_CIRCLE_3:
                    go->SetGoState(GO_STATE_ACTIVE);
                    break;
                case GOB_CELESTIAL_COMMAND:
                    _celestialCommandGuid = go->GetGUID();
                    break;
                case GOB_ANCIENT_CONTROL_CONSOLE:
                    _ancientConsoleGuid = go->GetGUID();
                    break;
                default:
                    break;
            }
        }

        void AddDoor(GameObject* door, bool add) override
        {
            // In the Raid Finder the vault is split in two wings: Gara'jal's exit stays shut
            if (door->GetEntry() == GOB_GARAJAL_EXIT && instance->IsLFR())
            {
                if (add)
                    door->SetGoState(GO_STATE_READY);
                return;
            }

            InstanceScript::AddDoor(door, add);
        }

        void OnPlayerLeave(Player* player) override
        {
            InstanceScript::OnPlayerLeave(player);

            player->RemoveAurasDueToSpell(SPELL_TILES_AURA_EFFECT);
            player->RemoveAurasDueToSpell(SPELL_SHROUD_OF_REVERSAL);
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            switch (type)
            {
                case DATA_STONE_GUARD:
                    switch (state)
                    {
                        case IN_PROGRESS:
                            if (Creature* controler = instance->GetCreature(_stoneGuardControlerGuid))
                                if (controler->IsAIEnabled())
                                    controler->AI()->DoAction(ACTION_ENTER_COMBAT);

                            GuardiansAction(ACTION_ENTER_COMBAT);
                            break;
                        case FAIL:
                            GuardiansAction(ACTION_FAIL);
                            break;
                        case DONE:
                            if (Creature* controler = instance->GetCreature(_stoneGuardControlerGuid))
                                controler->CastSpell(controler, SPELL_STONE_GUARD_KILL_CREDIT, true);
                            break;
                        default:
                            break;
                    }
                    break;
                case DATA_SPIRIT_KINGS:
                    if (state == IN_PROGRESS)
                        if (Creature* controler = instance->GetCreature(_spiritKingsControlerGuid))
                            if (controler->IsAIEnabled())
                                controler->AI()->DoAction(ACTION_ENTER_COMBAT);
                    break;
                default:
                    break;
            }

            return true;
        }

        void SetData(uint32 type, uint32 data) override
        {
            if (type == DATA_SHOW_ME_YOUR_MOVES)
                _showMeYourMoves = data != 0;
        }

        uint32 GetData(uint32 type) const override
        {
            if (type == DATA_SHOW_ME_YOUR_MOVES)
                return _showMeYourMoves ? 1 : 0;

            return 0;
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            switch (type)
            {
                // Stone Guard
                case NPC_STONE_GUARD_CONTROLER:
                    return _stoneGuardControlerGuid;
                case NPC_JASPER:
                case NPC_JADE:
                case NPC_AMETHYST:
                case NPC_COBALT:
                    return FindGuid(_stoneGuardGUIDs, type);
                // Feng
                case NPC_CURSED_MOGU_SCULPTURE_1:
                    return _cursedMogu1Guid;
                case NPC_CURSED_MOGU_SCULPTURE_2:
                    return _cursedMogu2Guid;
                case NPC_GHOST_ESSENCE:
                    return _ghostEssenceGuid;
                case NPC_FENG:
                    return GetObjectGuid(DATA_FENG);
                case NPC_SIPHONING_SHIELD:
                    return _siphonShieldGuid;
                // Gara'jal
                case NPC_GARAJAL:
                    return GetObjectGuid(DATA_GARAJAL);
                // Spirit Kings
                case NPC_SPIRIT_GUID_CONTROLER:
                    return _spiritKingsControlerGuid;
                case NPC_ZIAN:
                case NPC_MENG:
                case NPC_QIANG:
                case NPC_SUBETAI:
                    return FindGuid(_spiritKingsGUIDs, type);
                // Elegon
                case NPC_ELEGON:
                    return GetObjectGuid(DATA_ELEGON);
                case NPC_INFINITE_ENERGY:
                    return _infiniteEnergyGuid;
                // Will of the Emperor
                case NPC_QIN_XI:
                    return _qinxiGuid;
                case NPC_JAN_XI:
                    return _janxiGuid;
                // Gameobjects
                case GOB_SPEAR_STATUE:
                case GOB_FIST_STATUE:
                case GOB_SHIELD_STATUE:
                case GOB_STAFF_STATUE:
                    return FindGuid(_fengStatuesGUIDs, type);
                case GOB_STONE_GUARD_DOOR_EXIT:
                    return _stoneGuardExitGuid;
                case GOB_INVERSION:
                    return _inversionGobGuid;
                case GOB_CANCEL:
                    return _cancelGobGuid;
                case GOB_ENERGY_PLATFORM:
                    return _energyPlatformGuid;
                case GOB_ENERGY_TITAN_DISK:
                    return _titanDiskGuid;
                case GOB_ELEGON_DOOR_ENTRANCE:
                    return _ancientMoguDoorGuid;
                case GOB_WILL_OF_EMPEROR_ENTRANCE:
                    return _emperorsDoorGuid;
                case GOB_CELESTIAL_COMMAND:
                    return _celestialCommandGuid;
                case GOB_ANCIENT_CONTROL_CONSOLE:
                    return _ancientConsoleGuid;
                default:
                    break;
            }

            return InstanceScript::GetGuidData(type);
        }

        bool CheckRequiredBosses(uint32 bossId, Player const* player = nullptr) const override
        {
            if (!InstanceScript::CheckRequiredBosses(bossId, player))
                return false;

            // The encounters must be done in order; the second Raid Finder wing starts at the Spirit Kings
            if (instance->IsLFR() && bossId == DATA_SPIRIT_KINGS)
                return true;

            if (bossId > DATA_STONE_GUARD && bossId <= DATA_WILL_OF_EMPEROR)
                if (GetBossState(bossId - 1) != DONE)
                    return false;

            return true;
        }

        void Update(uint32 diff) override
        {
            if (_events.Empty())
                return;

            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_STONE_GUARD_REMOVE_EXTRA:
                        RemoveExtraGuardian();
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        static ObjectGuid FindGuid(std::unordered_map<uint32, ObjectGuid> const& guids, uint32 entry)
        {
            auto itr = guids.find(entry);
            return itr != guids.end() ? itr->second : ObjectGuid::Empty;
        }

        bool UsesThreeGuardians() const
        {
            switch (instance->GetDifficultyID())
            {
                case DIFFICULTY_10_N:
                case DIFFICULTY_10_HC:
                case DIFFICULTY_LFR:
                    return true;
                default:
                    return false;
            }
        }

        // Despawns one random guardian (never Jasper, which carries the loot) once all four exist
        void RemoveExtraGuardian()
        {
            if (GetBossState(DATA_STONE_GUARD) == DONE || GetBossState(DATA_STONE_GUARD) == IN_PROGRESS)
                return;

            if (!_removedGuardianEntry)
            {
                if (_stoneGuardGUIDs.size() < 4)
                    return;

                _removedGuardianEntry = Trinity::Containers::SelectRandomContainerElement(std::vector<uint32>{ NPC_JADE, NPC_AMETHYST, NPC_COBALT });
            }

            if (Creature* guardian = instance->GetCreature(FindGuid(_stoneGuardGUIDs, _removedGuardianEntry)))
                if (guardian->IsAlive())
                    guardian->DespawnOrUnsummon();
        }

        void GuardiansAction(int32 action)
        {
            for (auto const& [entry, guid] : _stoneGuardGUIDs)
            {
                if (entry == _removedGuardianEntry)
                    continue;

                if (Creature* guardian = instance->GetCreature(guid))
                    if (guardian->IsAIEnabled())
                        guardian->AI()->DoAction(action);
            }
        }

        EventMap _events;

        uint32 _removedGuardianEntry;
        bool _showMeYourMoves;

        ObjectGuid _stoneGuardControlerGuid;
        ObjectGuid _cursedMogu1Guid;
        ObjectGuid _cursedMogu2Guid;
        ObjectGuid _ghostEssenceGuid;
        ObjectGuid _siphonShieldGuid;
        ObjectGuid _spiritKingsControlerGuid;
        ObjectGuid _infiniteEnergyGuid;
        ObjectGuid _qinxiGuid;
        ObjectGuid _janxiGuid;

        ObjectGuid _stoneGuardExitGuid;
        ObjectGuid _inversionGobGuid;
        ObjectGuid _cancelGobGuid;
        ObjectGuid _energyPlatformGuid;
        ObjectGuid _titanDiskGuid;
        ObjectGuid _ancientMoguDoorGuid;
        ObjectGuid _emperorsDoorGuid;
        ObjectGuid _celestialCommandGuid;
        ObjectGuid _ancientConsoleGuid;

        std::unordered_map<uint32, ObjectGuid> _stoneGuardGUIDs;
        std::unordered_map<uint32, ObjectGuid> _spiritKingsGUIDs;
        std::unordered_map<uint32, ObjectGuid> _fengStatuesGUIDs;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_mogu_shan_vault_InstanceMapScript(map);
    }
};

void AddSC_instance_mogu_shan_vault()
{
    new instance_mogu_shan_vault();
}
