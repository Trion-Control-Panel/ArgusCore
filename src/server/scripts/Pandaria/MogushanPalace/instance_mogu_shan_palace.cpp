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
#include "mogu_shan_palace.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "EventMap.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"

ObjectData const creatureData[] =
{
    { NPC_GEKKAN,                   BOSS_GEKKAN                 },
    { NPC_XIN_THE_WEAPONMASTER,     BOSS_XIN_THE_WEAPONMASTER   },
    { NPC_MING_THE_CUNNING,         DATA_MING_THE_CUNNING       },
    { NPC_KUAI_THE_BRUTE,           DATA_KUAI_THE_BRUTE         },
    { NPC_HAIYAN_THE_UNSTOPPABLE,   DATA_HAIYAN_THE_UNSTOPPABLE },
    { NPC_XIN_TRIGGER,              DATA_XIN_TRIGGER            },
    { NPC_GLINTROK_IRONHIDE,        DATA_GLINTROK_IRONHIDE      },
    { NPC_GLINTROK_SKULKER,         DATA_GLINTROK_SKULKER       },
    { NPC_GLINTROK_ORACLE,          DATA_GLINTROK_ORACLE        },
    { NPC_GLINTROK_HEXXER,          DATA_GLINTROK_HEXXER        },
    { 0,                            0                           } // END
};

DoorData const doorData[] =
{
    { GO_DOOR_BEFORE_TRIAL,     BOSS_TRIAL_OF_THE_KING,     EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_DOOR_AFTER_TRIAL,      BOSS_TRIAL_OF_THE_KING,     EncounterDoorBehavior::OpenWhenDone             },
    { GO_DOOR_BEFORE_XIN,       BOSS_XIN_THE_WEAPONMASTER,  EncounterDoorBehavior::OpenWhenNotInProgress    },
    { 0,                        0,                          EncounterDoorBehavior::OpenWhenDone             } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_TRIAL_OF_THE_KING,       {{ 1442 }}              },
    { BOSS_GEKKAN,                  {{ 2129, 1509, 1510 }}  },
    { BOSS_XIN_THE_WEAPONMASTER,    {{ 1441 }}              }
};

enum MSPInstanceEvents
{
    EVENT_TRIAL_NEXT_CHAMPION       = 1,
    EVENT_BANTER_MING_1,
    EVENT_BANTER_HAIYAN_1,
    EVENT_BANTER_MING_2,
    EVENT_BANTER_KUAI_2,
    EVENT_BANTER_HAIYAN_2
};

enum MSPInstanceSpells
{
    SPELL_WHIRLWIND                 = 119373,
    SPELL_STREAM_OF_BLADES          = 119315
};

// Middle of Xin's hall: the four blade launchers sit in its four quadrants
Position const XinHallCenter = { -4632.39f, -2613.20f, 22.0f, 0.0f };

class instance_mogu_shan_palace : public InstanceMapScript
{
public:
    instance_mogu_shan_palace() : InstanceMapScript(MSPScriptName, 994) { }

    struct instance_mogu_shan_palace_InstanceMapScript : public InstanceScript
    {
        instance_mogu_shan_palace_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, nullptr);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);

            _trialStage = TRIAL_STAGE_NONE;
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_HARTHAK_ADEPT:
                    _adepts.push_back(creature->GetGUID());
                    break;
                case NPC_GURTHAN_SCRAPPER:
                    _scrappers.push_back(creature->GetGUID());
                    break;
                case NPC_KARGESH_GRUNT:
                    _grunts.push_back(creature->GetGUID());
                    break;
                case NPC_XIN_TRIGGER:
                    // Xin's image left the arena for good once the trial is won
                    if (GetBossState(BOSS_TRIAL_OF_THE_KING) == DONE)
                        creature->SetVisible(false);
                    break;
                case NPC_ANIMATED_STAFF:
                    _staffs.push_back(creature->GetGUID());
                    break;
                case NPC_ANIMATED_AXE:
                    _axes.push_back(creature->GetGUID());
                    creature->SetReactState(REACT_PASSIVE);
                    break;
                case NPC_BLADE_LAUNCHER:
                    _launchers.push_back(creature->GetGUID());
                    creature->SetReactState(REACT_PASSIVE);
                    creature->AddAura(SPELL_PERMANENT_FEIGN_DEATH, creature);
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            if (go->GetEntry() == GO_LEGACY_OF_THE_CLAN_LEADERS)
            {
                _trialChestGUID = go->GetGUID();
                UpdateTrialChest();
            }
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            if (type == BOSS_TRIAL_OF_THE_KING)
                UpdateTrialChest();

            return true;
        }

        void OnUnitDeath(Unit* unit) override
        {
            Creature* creature = unit->ToCreature();
            if (!creature)
                return;

            switch (creature->GetEntry())
            {
                case NPC_GLINTROK_IRONHIDE:
                case NPC_GLINTROK_SKULKER:
                case NPC_GLINTROK_ORACLE:
                case NPC_GLINTROK_HEXXER:
                    if (Creature* gekkan = GetCreature(BOSS_GEKKAN))
                        if (gekkan->IsAlive() && gekkan->IsAIEnabled())
                            gekkan->AI()->DoAction(ACTION_ENTOURAGE_DIED);
                    break;
                default:
                    break;
            }
        }

        void SetData(uint32 type, uint32 data) override
        {
            switch (type)
            {
                case DATA_TRIAL_START:
                    StartTrial();
                    break;
                case DATA_TRIAL_NEXT_CHAMPION:
                    SendNextChampion();
                    break;
                case DATA_TRIAL_CHAMPION_DEFEATED:
                    OnChampionDefeated(data);
                    break;
                case DATA_TRIAL_WIPE:
                    ResetTrial();
                    break;
                case DATA_XIN_ANIMATED_STAFF:
                    if (!_staffs.empty())
                        if (Creature* staff = instance->GetCreature(Trinity::Containers::SelectRandomContainerElement(_staffs)))
                            if (staff->IsAIEnabled())
                                staff->AI()->DoAction(ACTION_STAFF_ACTIVATE);
                    break;
                case DATA_XIN_ANIMATED_AXES:
                    SetAxesActive(data != 0);
                    break;
                case DATA_XIN_BLADE_LAUNCHERS:
                    SetLaunchersActive(data != 0);
                    break;
                default:
                    break;
            }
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
                    case EVENT_TRIAL_NEXT_CHAMPION:
                        SendNextChampion();
                        break;
                    case EVENT_BANTER_MING_1:
                        ChampionAction(DATA_MING_THE_CUNNING, ACTION_TRIAL_OUTRO_1);
                        _events.ScheduleEvent(EVENT_BANTER_HAIYAN_1, 3s);
                        break;
                    case EVENT_BANTER_HAIYAN_1:
                        ChampionAction(DATA_HAIYAN_THE_UNSTOPPABLE, ACTION_TRIAL_OUTRO_1);
                        _events.ScheduleEvent(EVENT_BANTER_MING_2, 3s);
                        break;
                    case EVENT_BANTER_MING_2:
                        ChampionAction(DATA_MING_THE_CUNNING, ACTION_TRIAL_OUTRO_2);
                        _events.ScheduleEvent(EVENT_BANTER_KUAI_2, 3s);
                        break;
                    case EVENT_BANTER_KUAI_2:
                        ChampionAction(DATA_KUAI_THE_BRUTE, ACTION_TRIAL_OUTRO_2);
                        _events.ScheduleEvent(EVENT_BANTER_HAIYAN_2, 3s);
                        break;
                    case EVENT_BANTER_HAIYAN_2:
                        ChampionAction(DATA_HAIYAN_THE_UNSTOPPABLE, ACTION_TRIAL_OUTRO_2);
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        // ---- Trial of the King ----

        void StartTrial()
        {
            EncounterState state = GetBossState(BOSS_TRIAL_OF_THE_KING);
            if (state == DONE || state == IN_PROGRESS)
                return;

            SetBossState(BOSS_TRIAL_OF_THE_KING, IN_PROGRESS);
            _trialStage = TRIAL_STAGE_NONE;
            ChampionAction(DATA_MING_THE_CUNNING, ACTION_TRIAL_INTRO);
        }

        void SendNextChampion()
        {
            if (GetBossState(BOSS_TRIAL_OF_THE_KING) != IN_PROGRESS)
                return;

            if (_trialStage >= TRIAL_STAGE_HAIYAN)
            {
                // Haiyan was the last of the three clan leaders
                _trialStage = TRIAL_STAGE_FINISHED;
                SetBossState(BOSS_TRIAL_OF_THE_KING, DONE);
                return;
            }

            ++_trialStage;
            CrowdAction(_trialStage, ACTION_CROWD_ENCOURAGE);
            ChampionAction(GetChampionData(_trialStage), ACTION_TRIAL_ATTACK);

            // While Haiyan fights, the two beaten leaders trade words with him
            if (_trialStage == TRIAL_STAGE_HAIYAN)
            {
                ChampionAction(DATA_KUAI_THE_BRUTE, ACTION_TRIAL_OUTRO_1);
                _events.ScheduleEvent(EVENT_BANTER_MING_1, 3s);
            }
        }

        void OnChampionDefeated(uint32 stage)
        {
            if (stage != _trialStage || GetBossState(BOSS_TRIAL_OF_THE_KING) != IN_PROGRESS)
                return;

            CrowdAction(_trialStage, ACTION_CROWD_RETIRE);
            _events.ScheduleEvent(EVENT_TRIAL_NEXT_CHAMPION, 4s);
        }

        void ResetTrial()
        {
            if (GetBossState(BOSS_TRIAL_OF_THE_KING) != IN_PROGRESS)
                return;

            _events.Reset();
            _trialStage = TRIAL_STAGE_NONE;
            SetBossState(BOSS_TRIAL_OF_THE_KING, NOT_STARTED);

            for (uint32 data : { DATA_MING_THE_CUNNING, DATA_KUAI_THE_BRUTE, DATA_HAIYAN_THE_UNSTOPPABLE })
                ChampionAction(data, ACTION_TRIAL_RESET);

            for (uint8 stage = TRIAL_STAGE_MING; stage <= TRIAL_STAGE_HAIYAN; ++stage)
                CrowdAction(stage, ACTION_CROWD_RESET);

            if (Creature* trigger = GetCreature(DATA_XIN_TRIGGER))
                if (trigger->IsAIEnabled())
                    trigger->AI()->DoAction(ACTION_XIN_TRIGGER_RESET);
        }

        static uint32 GetChampionData(uint8 stage)
        {
            switch (stage)
            {
                case TRIAL_STAGE_MING:
                    return DATA_MING_THE_CUNNING;
                case TRIAL_STAGE_KUAI:
                    return DATA_KUAI_THE_BRUTE;
                default:
                    return DATA_HAIYAN_THE_UNSTOPPABLE;
            }
        }

        GuidVector const& GetCrowd(uint8 stage) const
        {
            switch (stage)
            {
                case TRIAL_STAGE_MING:
                    return _adepts;
                case TRIAL_STAGE_KUAI:
                    return _scrappers;
                default:
                    return _grunts;
            }
        }

        void ChampionAction(uint32 data, int32 action)
        {
            if (Creature* champion = GetCreature(data))
                if (champion->IsAlive() && champion->IsAIEnabled())
                    champion->AI()->DoAction(action);
        }

        void CrowdAction(uint8 stage, int32 action)
        {
            for (ObjectGuid const& guid : GetCrowd(stage))
                if (Creature* creature = instance->GetCreature(guid))
                    if (creature->IsAlive() && creature->IsAIEnabled())
                        creature->AI()->DoAction(action);
        }

        void UpdateTrialChest()
        {
            if (GameObject* chest = instance->GetGameObject(_trialChestGUID))
            {
                if (GetBossState(BOSS_TRIAL_OF_THE_KING) == DONE)
                    chest->RemoveFlag(GO_FLAG_NOT_SELECTABLE);
                else
                    chest->SetFlag(GO_FLAG_NOT_SELECTABLE);
            }
        }

        // ---- Xin the Weaponmaster ----

        void SetAxesActive(bool active)
        {
            for (ObjectGuid const& guid : _axes)
            {
                Creature* axe = instance->GetCreature(guid);
                if (!axe || !axe->IsAlive())
                    continue;

                if (active)
                {
                    axe->AddAura(SPELL_WHIRLWIND, axe);
                    axe->GetMotionMaster()->MoveRandom(50.0f);
                }
                else
                {
                    axe->RemoveAurasDueToSpell(SPELL_WHIRLWIND);
                    axe->GetMotionMaster()->MoveTargetedHome();
                }
            }
        }

        void SetLaunchersActive(bool active)
        {
            // Only one diagonal pair of the four corner launchers fires at a time
            bool northEastSouthWest = urand(0, 1) != 0;

            for (ObjectGuid const& guid : _launchers)
            {
                Creature* launcher = instance->GetCreature(guid);
                if (!launcher)
                    continue;

                bool east = launcher->GetPositionX() > XinHallCenter.GetPositionX();
                bool north = launcher->GetPositionY() > XinHallCenter.GetPositionY();
                bool selected = northEastSouthWest ? (east == north) : (east != north);

                if (active && selected)
                    launcher->AddAura(SPELL_STREAM_OF_BLADES, launcher);
                else
                    launcher->RemoveAurasDueToSpell(SPELL_STREAM_OF_BLADES);
            }
        }

        EventMap _events;
        uint8 _trialStage;
        ObjectGuid _trialChestGUID;
        GuidVector _adepts;
        GuidVector _scrappers;
        GuidVector _grunts;
        GuidVector _staffs;
        GuidVector _axes;
        GuidVector _launchers;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_mogu_shan_palace_InstanceMapScript(map);
    }
};

void AddSC_instance_mogu_shan_palace()
{
    new instance_mogu_shan_palace();
}
