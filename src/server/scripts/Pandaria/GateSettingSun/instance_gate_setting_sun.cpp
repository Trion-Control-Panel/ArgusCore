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
#include "gate_setting_sun.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "TemporarySummon.h"
#include <algorithm>

ObjectData const creatureData[] =
{
    { NPC_KIPTILAK,     BOSS_KIPTILAK   },
    { NPC_GADOK,        BOSS_GADOK      },
    { NPC_RIMOK,        BOSS_RIMOK      },
    { NPC_RAIGONN,      BOSS_RAIGONN    },
    { 0,                0               } // END
};

DoorData const doorData[] =
{
    { GO_KIPTILAK_WALLS,        BOSS_KIPTILAK,  EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_KIPTILAK_EXIT_DOOR,    BOSS_KIPTILAK,  EncounterDoorBehavior::OpenWhenDone             },
    { GO_RIMOK_DOOR,            BOSS_RIMOK,     EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_RAIGONN_DOOR,          BOSS_RAIGONN,   EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_RAIGONN_AFTER_DOOR,    BOSS_RAIGONN,   EncounterDoorBehavior::OpenWhenDone             },
    { 0,                        0,              EncounterDoorBehavior::OpenWhenDone             } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_KIPTILAK,    {{ 1397 }} },
    { BOSS_GADOK,       {{ 1405 }} },
    { BOSS_RIMOK,       {{ 1406 }} },
    { BOSS_RAIGONN,     {{ 1419 }} }
};

enum GSSInstanceSpells
{
    SPELL_GATE_EXPLOSION            = 115456
};

// The defenders behind the first gate are blown away towards one of these two spots
Position const DefenderKnockbackOrigins[2] =
{
    { 814.0f, 2102.0f, 0.0f, 0.0f },
    { 640.0f, 2112.0f, 0.0f, 0.0f }
};

class instance_gate_setting_sun : public InstanceMapScript
{
public:
    instance_gate_setting_sun() : InstanceMapScript(GSSScriptName, 962) { }

    struct instance_gate_setting_sun_InstanceMapScript : public InstanceScript
    {
        instance_gate_setting_sun_InstanceMapScript(InstanceMap* map) : InstanceScript(map),
            _firstDoorOpened(*this, "FirstDoorOpened", 0)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, nullptr);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_KRIKTHIK_BOMBARDER:
                    _bombarders.push_back(creature->GetGUID());
                    break;
                case NPC_BOMB_STALKER:
                    _bombStalkers.push_back(creature->GetGUID());
                    break;
                case NPC_ADD_GENERATOR:
                    _addGenerators.push_back(creature->GetGUID());
                    break;
                case NPC_ARTILLERY:
                    _artillery.push_back(creature->GetGUID());
                    UpdateArtillery(creature);
                    break;
                default:
                    break;
            }
        }

        void OnCreatureRemove(Creature* creature) override
        {
            InstanceScript::OnCreatureRemove(creature);

            if (creature->GetEntry() == NPC_KRIKTHIK_BOMBARDER)
                _bombarders.erase(std::remove(_bombarders.begin(), _bombarders.end(), creature->GetGUID()), _bombarders.end());
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            switch (go->GetEntry())
            {
                case GO_KIPTILAK_ENTRANCE_DOOR:
                    _entranceDoorGUID = go->GetGUID();
                    if (_firstDoorOpened || GetBossState(BOSS_KIPTILAK) == DONE)
                        go->SetGoState(GO_STATE_ACTIVE);
                    break;
                case GO_GREAT_DOOR_SECOND_DOOR:
                    _greatDoorGUIDs.push_back(go->GetGUID());
                    go->SetGoState(GetBossState(BOSS_RIMOK) == DONE ? GO_STATE_READY : GO_STATE_ACTIVE);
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
                case BOSS_RIMOK:
                {
                    for (ObjectGuid const& guid : _greatDoorGUIDs)
                        HandleGameObject(guid, state != DONE);

                    uint32 action = ACTION_GENERATOR_RESET;
                    if (state == IN_PROGRESS)
                        action = ACTION_GENERATOR_START;
                    else if (state == DONE)
                        action = ACTION_GENERATOR_STOP;

                    // Seven generators line the courtyard wall; only the middle one sends saboteurs
                    ObjectGuid middleGenerator = GetMiddleGenerator();
                    for (ObjectGuid const& guid : _addGenerators)
                    {
                        if (Creature* generator = instance->GetCreature(guid))
                        {
                            if (!generator->IsAIEnabled())
                                continue;

                            if (action == ACTION_GENERATOR_START && guid == middleGenerator)
                                generator->AI()->DoAction(ACTION_GENERATOR_START_SABOTEUR);
                            else
                                generator->AI()->DoAction(action);
                        }
                    }
                    break;
                }
                case BOSS_RAIGONN:
                    for (ObjectGuid const& guid : _artillery)
                        if (Creature* artillery = instance->GetCreature(guid))
                            UpdateArtillery(artillery);
                    break;
                default:
                    break;
            }

            return true;
        }

        void SetData(uint32 type, uint32 /*data*/) override
        {
            if (type != DATA_OPEN_FIRST_DOOR || _firstDoorOpened)
                return;

            _firstDoorOpened = 1;

            GameObject* door = instance->GetGameObject(_entranceDoorGUID);
            if (!door)
                return;

            door->SetGoState(GO_STATE_ACTIVE);

            // The mantids blow the first gate open and send the defenders behind it flying
            if (Creature* trigger = door->SummonTrigger(door->GetPositionX(), door->GetPositionY(), door->GetPositionZ(), 0.0f, 5s))
            {
                trigger->CastSpell(trigger, SPELL_GATE_EXPLOSION, true);

                std::list<Creature*> defenders;
                trigger->GetCreatureListWithEntryInGrid(defenders, NPC_SERPENT_SPINE_DEFENDER, 20.0f);
                for (Creature* defender : defenders)
                {
                    defender->KnockbackFrom(DefenderKnockbackOrigins[urand(0, 1)], 25.0f, 20.0f);
                    defender->DespawnOrUnsummon(1s);
                }
            }
        }

        uint32 GetData(uint32 type) const override
        {
            if (type == DATA_OPEN_FIRST_DOOR)
                return _firstDoorOpened;

            return 0;
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_RANDOM_BOMBARDER:
                    if (!_bombarders.empty())
                        return Trinity::Containers::SelectRandomContainerElement(_bombarders);
                    return ObjectGuid::Empty;
                case DATA_RANDOM_BOMB_STALKER:
                    if (!_bombStalkers.empty())
                        return Trinity::Containers::SelectRandomContainerElement(_bombStalkers);
                    return ObjectGuid::Empty;
                default:
                    break;
            }

            return InstanceScript::GetGuidData(type);
        }

    private:
        // The artillery that throws players onto Raigonn's back is only usable during the fight
        void UpdateArtillery(Creature* artillery)
        {
            if (GetBossState(BOSS_RAIGONN) == IN_PROGRESS)
            {
                artillery->SetUninteractible(false);
                artillery->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            }
            else
            {
                artillery->SetUninteractible(true);
                artillery->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            }
        }

        ObjectGuid GetMiddleGenerator() const
        {
            std::vector<Creature*> generators;
            for (ObjectGuid const& guid : _addGenerators)
                if (Creature* generator = instance->GetCreature(guid))
                    generators.push_back(generator);

            if (generators.empty())
                return ObjectGuid::Empty;

            std::sort(generators.begin(), generators.end(), [](Creature const* a, Creature const* b)
            {
                return a->GetPositionX() < b->GetPositionX();
            });

            return generators[generators.size() / 2]->GetGUID();
        }

        PersistentInstanceScriptValue<uint32> _firstDoorOpened;
        ObjectGuid _entranceDoorGUID;
        GuidVector _greatDoorGUIDs;
        GuidVector _bombarders;
        GuidVector _bombStalkers;
        GuidVector _addGenerators;
        GuidVector _artillery;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_gate_setting_sun_InstanceMapScript(map);
    }
};

void AddSC_instance_gate_setting_sun()
{
    new instance_gate_setting_sun();
}
