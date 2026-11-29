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
#include "end_time.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "CreatureData.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include <algorithm>

ObjectData const creatureData[] =
{
    { NPC_ECHO_OF_BAINE,        BOSS_ECHO_OF_BAINE      },
    { NPC_ECHO_OF_SYLVANAS,     BOSS_ECHO_OF_SYLVANAS   },
    { NPC_ECHO_OF_JAINA,        BOSS_ECHO_OF_JAINA      },
    { NPC_ECHO_OF_TYRANDE,      BOSS_ECHO_OF_TYRANDE    },
    { NPC_MUROZOND,             BOSS_MUROZOND           },
    { 0,                        0                       } // END
};

ObjectData const gameObjectData[] =
{
    { GO_HOURGLASS_OF_TIME,         DATA_HOURGLASS_OF_TIME  },
    { GO_MUROZONDS_TEMPORAL_CACHE,  DATA_MUROZOND_CACHE     },
    { 0,                            0                       } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_ECHO_OF_BAINE,       {{ 1881 }}  },
    { BOSS_ECHO_OF_SYLVANAS,    {{ 1882 }}  },
    { BOSS_ECHO_OF_JAINA,       {{ 1883 }}  },
    { BOSS_ECHO_OF_TYRANDE,     {{ 1884 }}  },
    { BOSS_MUROZOND,            {{ 1271 }}  }
};

enum ETInstanceMisc
{
    AREA_BRONZE_DRAGONSHRINE                = 5795,

    // Sent by Teleport to Blue Dragonshrine (102126)
    EVENT_AZURE_DRAGONSHRINE_ENTERED        = 29225,

    WORLD_STATE_SHOW_STAFF_FRAGMENTS        = 6046,
    WORLD_STATE_STAFF_FRAGMENTS_COLLECTED   = 6025
};

class instance_end_time : public InstanceMapScript
{
public:
    instance_end_time() : InstanceMapScript(ETScriptName, 938) { }

    struct instance_end_time_InstanceMapScript : public InstanceScript
    {
        instance_end_time_InstanceMapScript(InstanceMap* map) : InstanceScript(map),
            _firstEcho(*this, "FirstEcho", 0),
            _secondEcho(*this, "SecondEcho", 0),
            _murozondTrashKilled(*this, "MurozondTrashKilled", 0),
            _staffFragments(*this, "JainaStaffFragments", 0)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameObjectData);
            LoadDungeonEncounterData(encounters);
        }

        void Create() override
        {
            InstanceScript::Create();
            ChooseEchoes();
        }

        void AfterDataLoad() override
        {
            // Saves written before the echoes were chosen
            ChooseEchoes();
        }

        uint32 GetCreatureEntry(ObjectGuid::LowType /*spawnId*/, CreatureData const* data) override
        {
            ChooseEchoes();

            switch (data->id)
            {
                // Only the two echoes of this run are spawned
                case NPC_ECHO_OF_BAINE:
                    return IsEchoChosen(BOSS_ECHO_OF_BAINE) ? data->id : 0;
                case NPC_ECHO_OF_SYLVANAS:
                    return IsEchoChosen(BOSS_ECHO_OF_SYLVANAS) ? data->id : 0;
                case NPC_ECHO_OF_JAINA:
                    return IsEchoChosen(BOSS_ECHO_OF_JAINA) ? data->id : 0;
                case NPC_ECHO_OF_TYRANDE:
                    return IsEchoChosen(BOSS_ECHO_OF_TYRANDE) ? data->id : 0;
                // Eyes of Elune are summoned by Echo of Tyrande; a static copy would start gazing on load
                case NPC_EYE_OF_ELUNE_1:
                case NPC_EYE_OF_ELUNE_2:
                    return 0;
                default:
                    return data->id;
            }
        }

        uint32 GetGameObjectEntry(ObjectGuid::LowType /*spawnId*/, uint32 entry) override
        {
            ChooseEchoes();

            switch (entry)
            {
                case GO_FRAGMENT_OF_JAINAS_STAFF:
                    if (!IsEchoChosen(BOSS_ECHO_OF_JAINA) || _staffFragments >= JainaStaffFragmentCount)
                        return 0;
                    break;
                default:
                    break;
            }

            return entry;
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_NOZDORMU_DRAGONSHRINE:
                    if (creature->GetAreaId() == AREA_BRONZE_DRAGONSHRINE)
                        _nozdormuGUID = creature->GetGUID();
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
                case GO_HOURGLASS_OF_TIME:
                    // Usable only while Murozond is fought
                    if (GetBossState(BOSS_MUROZOND) != IN_PROGRESS)
                        go->SetFlag(GO_FLAG_NOT_SELECTABLE);
                    break;
                default:
                    break;
            }
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_NOZDORMU_BRONZE_SHRINE:
                    return _nozdormuGUID;
                default:
                    break;
            }

            return InstanceScript::GetGuidData(type);
        }

        void ProcessEvent(WorldObject* /*obj*/, uint32 eventId, WorldObject* /*invoker*/) override
        {
            switch (eventId)
            {
                case EVENT_AZURE_DRAGONSHRINE_ENTERED:
                    if (GetBossState(BOSS_ECHO_OF_JAINA) != DONE && GetBossState(BOSS_ECHO_OF_JAINA) != IN_PROGRESS)
                    {
                        DoUpdateWorldState(WORLD_STATE_SHOW_STAFF_FRAGMENTS, 1);
                        DoUpdateWorldState(WORLD_STATE_STAFF_FRAGMENTS_COLLECTED, _staffFragments);
                    }
                    break;
                default:
                    break;
            }
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (unit->GetTypeId() != TYPEID_UNIT)
                return;

            switch (unit->GetEntry())
            {
                case NPC_INFINITE_SUPPRESSOR:
                case NPC_INFINITE_WARDEN:
                    if (GetBossState(BOSS_MUROZOND) == DONE || _murozondTrashKilled >= MurozondTrashCount)
                        break;

                    _murozondTrashKilled = _murozondTrashKilled + 1;
                    if (_murozondTrashKilled == MurozondTrashCount / 2)
                        SendMurozondAction(ACTION_MUROZOND_INTRO_1);
                    else if (_murozondTrashKilled == MurozondTrashCount)
                        SendMurozondAction(ACTION_MUROZOND_INTRO_2);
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
                case BOSS_ECHO_OF_BAINE:
                case BOSS_ECHO_OF_SYLVANAS:
                case BOSS_ECHO_OF_TYRANDE:
                    if (state == DONE)
                        SendMurozondAction(ACTION_MUROZOND_INTRO_2);
                    break;
                case BOSS_ECHO_OF_JAINA:
                    if (state == IN_PROGRESS || state == DONE)
                        DoUpdateWorldState(WORLD_STATE_SHOW_STAFF_FRAGMENTS, 0);
                    if (state == DONE)
                        SendMurozondAction(ACTION_MUROZOND_INTRO_2);
                    break;
                case BOSS_MUROZOND:
                    if (GameObject* hourglass = GetGameObject(DATA_HOURGLASS_OF_TIME))
                    {
                        if (state == IN_PROGRESS)
                            hourglass->RemoveFlag(GO_FLAG_NOT_SELECTABLE);
                        else
                            hourglass->SetFlag(GO_FLAG_NOT_SELECTABLE);
                    }
                    if (state == DONE)
                        if (GameObject* cache = GetGameObject(DATA_MUROZOND_CACHE))
                            DoRespawnGameObject(cache->GetGUID(), 24h);
                    break;
                default:
                    break;
            }

            return true;
        }

        void SetData(uint32 type, uint32 /*value*/) override
        {
            switch (type)
            {
                case DATA_JAINA_STAFF_FRAGMENT:
                    if (GetBossState(BOSS_ECHO_OF_JAINA) == DONE || _staffFragments >= JainaStaffFragmentCount)
                        break;

                    _staffFragments = _staffFragments + 1;
                    DoUpdateWorldState(WORLD_STATE_STAFF_FRAGMENTS_COLLECTED, _staffFragments);

                    if (_staffFragments == JainaStaffFragmentCount)
                        if (Creature* jaina = GetCreature(BOSS_ECHO_OF_JAINA))
                            if (jaina->IsAIEnabled())
                                jaina->AI()->DoAction(ACTION_JAINA_APPEAR);
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            if (type >= DATA_ECHO_CHOSEN && type < DATA_ECHO_CHOSEN + EchoCount)
                return IsEchoChosen(type - DATA_ECHO_CHOSEN) ? 1 : 0;

            switch (type)
            {
                case DATA_ECHOES_DEFEATED:
                    return GetEchoesDefeated();
                case DATA_MUROZOND_TRASH_KILLED:
                    return _murozondTrashKilled;
                case DATA_JAINA_STAFF_FRAGMENT:
                    return _staffFragments;
                default:
                    break;
            }

            return 0;
        }

    private:
        void ChooseEchoes()
        {
            if (_firstEcho && _secondEcho)
                return;

            std::vector<uint32> echoes = { BOSS_ECHO_OF_BAINE, BOSS_ECHO_OF_SYLVANAS, BOSS_ECHO_OF_JAINA, BOSS_ECHO_OF_TYRANDE };

            // Echoes already defeated in an older save keep their place in the run
            std::vector<uint32> chosen;
            for (uint32 echo : echoes)
                if (GetBossState(echo) == DONE && chosen.size() < EchoesPerRun)
                    chosen.push_back(echo);

            Trinity::Containers::RandomShuffle(echoes);
            for (uint32 echo : echoes)
                if (chosen.size() < EchoesPerRun && std::find(chosen.begin(), chosen.end(), echo) == chosen.end())
                    chosen.push_back(echo);

            _firstEcho = chosen[0] + 1;
            _secondEcho = chosen[1] + 1;
        }

        bool IsEchoChosen(uint32 bossId) const
        {
            return _firstEcho == bossId + 1 || _secondEcho == bossId + 1;
        }

        uint32 GetEchoesDefeated() const
        {
            uint32 count = 0;
            for (uint32 echo : { BOSS_ECHO_OF_BAINE, BOSS_ECHO_OF_SYLVANAS, BOSS_ECHO_OF_JAINA, BOSS_ECHO_OF_TYRANDE })
                if (GetBossState(echo) == DONE)
                    ++count;
            return count;
        }

        void SendMurozondAction(int32 action)
        {
            if (Creature* murozond = GetCreature(BOSS_MUROZOND))
                if (murozond->IsAIEnabled())
                    murozond->AI()->DoAction(action);
        }

        PersistentInstanceScriptValue<uint32> _firstEcho;
        PersistentInstanceScriptValue<uint32> _secondEcho;
        PersistentInstanceScriptValue<uint32> _murozondTrashKilled;
        PersistentInstanceScriptValue<uint32> _staffFragments;
        ObjectGuid _nozdormuGUID;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_end_time_InstanceMapScript(map);
    }
};

void AddSC_instance_end_time()
{
    new instance_end_time();
}
