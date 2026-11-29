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
#include "deadmines.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "CreatureData.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "TemporarySummon.h"

ObjectData const creatureData[] =
{
    { NPC_GLUBTOK,                      BOSS_GLUBTOK                    },
    { NPC_HELIX_GEARBREAKER,            BOSS_HELIX_GEARBREAKER          },
    { NPC_FOE_REAPER_5000,              BOSS_FOE_REAPER_5000            },
    { NPC_ADMIRAL_RIPSNARL,             BOSS_ADMIRAL_RIPSNARL           },
    { NPC_CAPTAIN_COOKIE,               BOSS_CAPTAIN_COOKIE             },
    { NPC_VANESSA_VAN_CLEEF,            BOSS_VANESSA_VANCLEEF           },
    { NPC_GLUBTOK_FIREWALL_PLATTER,     DATA_GLUBTOK_FIREWALL_PLATTER   },
    { NPC_LUMBERING_OAF,                DATA_LUMBERING_OAF              },
    { NPC_A_NOTE_FROM_VANESSA,          DATA_VANESSA_NOTE               },
    { NPC_VANESSA_VAN_CLEEF_INTRO,      DATA_VANESSA_INTRO              },
    { NPC_VANESSA_VAN_CLEEF_NIGHTMARE,  DATA_VANESSA_NIGHTMARE_NPC      },
    { NPC_VANESSA_ANCHOR_BUNNY_JMF,     DATA_VANESSA_ANCHOR_BUNNY       },
    { NPC_ALLIANCE_WARRIOR,             DATA_ALLIANCE_WARRIOR           },
    { NPC_ALLIANCE_ROGUE,               DATA_ALLIANCE_ROGUE             },
    { NPC_ALLIANCE_PRIEST,              DATA_ALLIANCE_PRIEST            },
    { NPC_ALLIANCE_HUNTER,              DATA_ALLIANCE_HUNTER            },
    { NPC_ALLIANCE_MAGE,                DATA_ALLIANCE_MAGE              },
    { NPC_EDWIN_VANCLEEF,               DATA_EDWIN_VANCLEEF             },
    { NPC_VANESSA_VAN_CLEEF_VISION,     DATA_VANESSA_VANCLEEF_VISION    },
    { 0,                                0                               } // END
};

ObjectData const gameObjectData[] =
{
    { GO_IRON_CLAD_DOOR,    DATA_IRON_CLAD_DOOR     },
    { GO_FOUNDRY_DOOR,      DATA_FOUNDRY_DOOR       },
    { GO_MAST_ROOM_DOOR,    DATA_MAST_ROOM_DOOR     },
    { 0,                    0                       } // END
};

DoorData const doorData[] =
{
    { GO_FACTORY_DOOR,      BOSS_GLUBTOK,           EncounterDoorBehavior::OpenWhenDone             },
    { GO_MAST_ROOM_DOOR,    BOSS_HELIX_GEARBREAKER, EncounterDoorBehavior::OpenWhenDone             },
    { GO_HEAVY_DOOR,        BOSS_HELIX_GEARBREAKER, EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_FOUNDRY_DOOR,      BOSS_FOE_REAPER_5000,   EncounterDoorBehavior::OpenWhenDone             },
    { 0,                    0,                      EncounterDoorBehavior::OpenWhenDone             } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_GLUBTOK,             {{ 1064 }}  },
    { BOSS_HELIX_GEARBREAKER,   {{ 1065 }}  },
    { BOSS_FOE_REAPER_5000,     {{ 1063 }}  },
    { BOSS_ADMIRAL_RIPSNARL,    {{ 1062 }}  },
    { BOSS_CAPTAIN_COOKIE,      {{ 1060 }}  },
    { BOSS_VANESSA_VANCLEEF,    {{ 1081 }}  }
};

enum DMInstanceMisc
{
    // Faction-dependent NPCs at the entrance
    NPC_KAGTHA                      = 46889,
    NPC_LIEUTENANT_HORATIO_LAINE    = 42308,
    NPC_MISS_MAYHEM                 = 46902,
    NPC_QUARTERMASTER_LEWIS         = 491,
    NPC_MAYHEM_REAPER_PROTOTYPE     = 46903,
    NPC_SLINKY_SHARPSHIV            = 46906,
    NPC_LIEUTENANT_HORATIO_LAINE_2  = 46612,
    NPC_CRIME_SCENE_ALARM_O_BOT     = 46613,
    NPC_STORMWIND_INVESTIGATOR      = 46614,
    NPC_STORMWIND_DEFENDER          = 50595,
    NPC_SHATTERED_HAND_ASSASSIN     = 46890
};

class instance_deadmines : public InstanceMapScript
{
public:
    instance_deadmines() : InstanceMapScript(DMScriptName, 36) { }

    struct instance_deadmines_InstanceMapScript : public InstanceScript
    {
        instance_deadmines_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameObjectData);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);

            _nightmareState = NOT_STARTED;
            _visionOfThePastRunning = false;
        }

        uint32 GetCreatureEntry(ObjectGuid::LowType /*spawnId*/, CreatureData const* data) override
        {
            uint32 entry = data->id;
            Team team = instance->GetTeamInInstance();

            switch (entry)
            {
                // Faction-dependent questgivers and guards at the entrance
                case NPC_KAGTHA:
                    return team == ALLIANCE ? uint32(NPC_LIEUTENANT_HORATIO_LAINE) : entry;
                case NPC_MISS_MAYHEM:
                    return team == ALLIANCE ? uint32(NPC_QUARTERMASTER_LEWIS) : entry;
                case NPC_SLINKY_SHARPSHIV:
                    return team == ALLIANCE ? uint32(NPC_LIEUTENANT_HORATIO_LAINE_2) : entry;
                case NPC_STORMWIND_DEFENDER:
                    return team == HORDE ? uint32(NPC_SHATTERED_HAND_ASSASSIN) : entry;
                case NPC_MAYHEM_REAPER_PROTOTYPE:
                    return team == ALLIANCE ? 0 : entry;
                case NPC_CRIME_SCENE_ALARM_O_BOT:
                case NPC_STORMWIND_INVESTIGATOR:
                    return team == HORDE ? 0 : entry;
                // Vanessa's Nightmare actors are summoned by the event itself; static copies
                // of them would sit in the instance from the start (and in normal mode).
                case NPC_A_NOTE_FROM_VANESSA:
                case NPC_VANESSA_VAN_CLEEF_INTRO:
                case NPC_VANESSAS_TRAP_BUNNY:
                case NPC_VANESSA_VAN_CLEEF_NIGHTMARE:
                case NPC_GLUBTOK_NIGHTMARE:
                case NPC_HELIX_GEARBREAKER_NIGHTMARE:
                case NPC_FOE_REAPER_5000_NIGHTMARE:
                case NPC_RIPSNARL_NIGHTMARE:
                case NPC_VANESSA_LIGHTNING_PLATTER:
                case NPC_VANESSA_LIGHTNING_STALKER:
                    return 0;
                default:
                    return entry;
            }
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_EDWIN_VANCLEEF:
                case NPC_VANESSA_VAN_CLEEF_VISION:
                case NPC_ALLIANCE_WARRIOR:
                case NPC_ALLIANCE_ROGUE:
                case NPC_ALLIANCE_PRIEST:
                case NPC_ALLIANCE_HUNTER:
                case NPC_ALLIANCE_MAGE:
                    // The vision is a replayable quest scene, its actors must always be there
                    if (creature->isDead())
                        creature->Respawn(true);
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
                case GO_IRON_CLAD_DOOR:
                    // The door is blown open by the Defias Cannon; once the ship is cleared keep it open
                    if (GetBossState(BOSS_ADMIRAL_RIPSNARL) == DONE && _nightmareState != IN_PROGRESS)
                        go->SetGoState(GO_STATE_DESTROYED);
                    break;
                default:
                    break;
            }
        }

        void OnPlayerEnter(Player* /*player*/) override
        {
            // Restore the note after a reset of the instance script (server restart)
            if (instance->IsHeroic() && GetBossState(BOSS_CAPTAIN_COOKIE) == DONE && GetBossState(BOSS_VANESSA_VANCLEEF) != DONE
                && _nightmareState == NOT_STARTED && !GetCreature(DATA_VANESSA_NOTE))
                SummonNote(false);
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            switch (type)
            {
                case BOSS_CAPTAIN_COOKIE:
                    if (state == DONE && instance->IsHeroic())
                    {
                        SummonNote(true);
                        SetNightmareDoors(false);
                    }
                    break;
                case BOSS_VANESSA_VANCLEEF:
                    if (state == DONE)
                    {
                        _nightmareState = DONE;
                        SetNightmareDoors(true);
                    }
                    break;
                default:
                    break;
            }

            return true;
        }

        void SetData(uint32 type, uint32 value) override
        {
            switch (type)
            {
                case DATA_NIGHTMARE_HELIX:
                    if (value == DONE)
                        if (GameObject* door = GetGameObject(DATA_FOUNDRY_DOOR))
                            door->SetGoState(GO_STATE_ACTIVE);
                    break;
                case DATA_NIGHTMARE_MECHANICAL:
                    if (value == DONE)
                        if (GameObject* door = GetGameObject(DATA_IRON_CLAD_DOOR))
                            door->SetGoState(GO_STATE_ACTIVE);
                    break;
                case DATA_VANESSA_NIGHTMARE:
                    _nightmareState = value;
                    if (value == FAIL)
                    {
                        // Wipe in the nightmare: open the way back and let the group start over
                        SetNightmareDoors(true);
                        if (!GetCreature(DATA_VANESSA_NOTE))
                            SummonNote(false);
                        _nightmareState = NOT_STARTED;
                    }
                    break;
                case DATA_VISION_OF_THE_PAST:
                    if (value == IN_PROGRESS)
                        StartVisionOfThePast();
                    else if (value == SPECIAL)
                        ResetVisionOfThePast();
                    else if (value == DONE)
                        _visionOfThePastRunning = false;
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_VANESSA_NIGHTMARE:
                    return _nightmareState;
                case DATA_VISION_OF_THE_PAST:
                    return _visionOfThePastRunning ? IN_PROGRESS : NOT_STARTED;
                default:
                    break;
            }

            return 0;
        }

    private:
        void SummonNote(bool withEmote)
        {
            if (Creature* note = instance->SummonCreature(NPC_A_NOTE_FROM_VANESSA, VanessaNoteSpawnPos))
                if (withEmote)
                    note->TextEmote("A note falls to the floor!", nullptr, true);
        }

        void SetNightmareDoors(bool open)
        {
            if (GameObject* door = GetGameObject(DATA_IRON_CLAD_DOOR))
                door->SetGoState(open ? GO_STATE_ACTIVE : GO_STATE_READY);
            if (GameObject* door = GetGameObject(DATA_MAST_ROOM_DOOR))
                door->SetGoState(open ? GO_STATE_ACTIVE : GO_STATE_READY);
            if (GameObject* door = GetGameObject(DATA_FOUNDRY_DOOR))
                door->SetGoState(open ? GO_STATE_ACTIVE : GO_STATE_READY);
        }

        void StartVisionOfThePast()
        {
            if (_visionOfThePastRunning)
                return;

            for (uint32 type : { DATA_ALLIANCE_WARRIOR, DATA_ALLIANCE_ROGUE, DATA_ALLIANCE_PRIEST, DATA_ALLIANCE_HUNTER, DATA_ALLIANCE_MAGE,
                DATA_EDWIN_VANCLEEF })
                if (Creature* actor = GetCreature(type))
                    if (actor->IsAIEnabled())
                        actor->AI()->DoAction(ACTION_VISION_START_FIGHT);

            _visionOfThePastRunning = true;
        }

        void ResetVisionOfThePast()
        {
            for (uint32 type : { DATA_ALLIANCE_WARRIOR, DATA_ALLIANCE_ROGUE, DATA_ALLIANCE_PRIEST, DATA_ALLIANCE_HUNTER, DATA_ALLIANCE_MAGE,
                DATA_EDWIN_VANCLEEF, DATA_VANESSA_VANCLEEF_VISION })
                if (Creature* actor = GetCreature(type))
                    actor->Respawn(true);

            _visionOfThePastRunning = false;
        }

        uint32 _nightmareState;
        bool _visionOfThePastRunning;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_deadmines_InstanceMapScript(map);
    }
};

void AddSC_instance_deadmines()
{
    new instance_deadmines();
}
