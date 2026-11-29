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
#include "bastion_of_twilight.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "EventMap.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"

ObjectData const creatureData[] =
{
    { NPC_HALFUS_WYRMBREAKER,           BOSS_HALFUS_WYRMBREAKER             },
    { NPC_CHOGALL,                      BOSS_CHOGALL                        },
    { NPC_SINESTRA,                     BOSS_SINESTRA                       },
    { NPC_THERALION,                    DATA_THERALION                      },
    { NPC_VALIONA,                      DATA_VALIONA                        },
    { NPC_IGNACIOUS,                    DATA_IGNACIOUS                      },
    { NPC_FELUDIUS,                     DATA_FELUDIUS                       },
    { NPC_TERRASTRA,                    DATA_TERRASTRA                      },
    { NPC_ARION,                        DATA_ARION                          },
    { NPC_ELEMENTIUM_MONSTROSITY,       DATA_ELEMENTIUM_MONSTROSITY         },
    { NPC_ASCENDANT_COUNCIL_CONTROLLER, DATA_ASCENDANT_COUNCIL_CONTROLLER   },
    { NPC_CORRUPTION,                   DATA_CORRUPTION                     },
    { NPC_CHOGALL_EVENT,                DATA_CHOGALL_EVENT                  },
    { NPC_PROTO_BEHEMOTH,               DATA_PROTO_BEHEMOTH                 },
    { NPC_SLATE_DRAGON,                 DATA_SLATE_DRAGON                   },
    { NPC_NETHER_SCION,                 DATA_NETHER_SCION                   },
    { NPC_STORM_RIDER,                  DATA_STORM_RIDER                    },
    { NPC_TIME_WARDEN,                  DATA_TIME_WARDEN                    },
    { 0,                                0                                   } // END
};

ObjectData const gameobjectData[] =
{
    { GO_GRIM_BATOL_RAID_TRAP_DOOR, DATA_GRIM_BATOL_RAID_TRAP_DOOR  },
    { GO_WHELP_CAGE,                DATA_WHELP_CAGE                 },
    { 0,                            0                               } // END
};

DoorData const doorData[] =
{
    { GO_HALFUS_ENTRANCE,               BOSS_HALFUS_WYRMBREAKER,        EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_HALFUS_EXIT,                   BOSS_HALFUS_WYRMBREAKER,        EncounterDoorBehavior::OpenWhenDone             },
    { GO_DRAGON_SIBLINGS_DOOR_ENTRANCE, BOSS_THERALION_AND_VALIONA,     EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_DRAGON_SIBLINGS_DOOR_EXIT,     BOSS_THERALION_AND_VALIONA,     EncounterDoorBehavior::OpenWhenDone             },
    { GO_ASCENDANT_COUNCIL_ENTRANCE,    BOSS_ASCENDANT_COUNCIL,         EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_ASCENDANT_COUNCIL_EXIT,        BOSS_ASCENDANT_COUNCIL,         EncounterDoorBehavior::OpenWhenDone             },
    { GO_CHOGALL_ENTRANCE,              BOSS_CHOGALL,                   EncounterDoorBehavior::OpenWhenNotInProgress    },
    { 0,                                0,                              EncounterDoorBehavior::OpenWhenNotInProgress    }  // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_HALFUS_WYRMBREAKER,      {{ 1030 }}          },
    { BOSS_THERALION_AND_VALIONA,   {{ 1032 }}          },
    { BOSS_ASCENDANT_COUNCIL,       {{ 1028 }}          },
    { BOSS_CHOGALL,                 {{ 1029 }}          },
    { BOSS_SINESTRA,                {{ 1082, 1083 }}    }
};

enum BotInstanceEvents
{
    EVENT_CAST_DANCING_FLAMES = 1,
    EVENT_CHOGALL_TALK_THERALION_AND_VALIONA_DEAD
};

enum BotMapEvents
{
    // Sent by the Free Dragon spells of the Halfus Wyrmbreaker encounter
    EVENT_ID_NETHER_SCION_FREED = 26077,
    EVENT_ID_SLATE_DRAGON_FREED = 26078,
    EVENT_ID_STORM_RIDER_FREED  = 26079,
    EVENT_ID_TIME_WARDEN_FREED  = 26064
};

class instance_bastion_of_twilight : public InstanceMapScript
{
public:
    instance_bastion_of_twilight() : InstanceMapScript(BotScriptName, 671) { }

    struct instance_bastion_of_twilight_InstanceMapScript : public InstanceScript
    {
        instance_bastion_of_twilight_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameobjectData);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);

            // Heroic: Halfus fights with all five dragon groups; otherwise three random ones are active
            _activeDragonFlags = DRAGON_FLAG_ALL_ACTIVE;
            if (!map->IsHeroic())
            {
                _activeDragonFlags = 0;
                std::vector<BotHalfusDragonFlags> activeDragons = { DRAGON_FLAG_NETHER_SCION, DRAGON_FLAG_SLATE_DRAGON, DRAGON_FLAG_STORM_RIDER,
                    DRAGON_FLAG_TIME_WARDEN, DRAGON_FLAG_EMERALD_WHELPS };
                Trinity::Containers::RandomResize(activeDragons, 3);
                for (BotHalfusDragonFlags flag : activeDragons)
                    _activeDragonFlags |= flag;
            }

            if ((_activeDragonFlags & DRAGON_FLAG_TIME_WARDEN) != 0)
                _events.ScheduleEvent(EVENT_CAST_DANCING_FLAMES, 1s);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_INVISIBLE_STALKER:
                    if (creature->GetPositionZ() < 850.0f)
                        _dancingFlamesStalkerGUIDs.insert(creature->GetGUID());
                    break;
                case NPC_COLLAPSING_TWILIGHT_PORTAL:
                    // Summoned by the Valiona dummies; Valiona owns them so they despawn with the encounter
                    if (Creature* valiona = GetCreature(DATA_VALIONA))
                        if (valiona->IsAIEnabled())
                            valiona->AI()->JustSummoned(creature);
                    _collapsingTwilightPortalGUIDs.insert(creature->GetGUID());
                    break;
                case NPC_CONVECTIVE_FLAMES:
                case NPC_TWILIGHT_SENTRY:
                case NPC_TWILIGHT_RIFT:
                    if (Creature* valiona = GetCreature(DATA_VALIONA))
                        if (valiona->IsAIEnabled())
                            valiona->AI()->JustSummoned(creature);
                    break;
                case NPC_DAZZLING_DESTRUCTION_STALKER:
                case NPC_FABULOUS_FLAMES:
                    if (Creature* theralion = GetCreature(DATA_THERALION))
                        if (theralion->IsAIEnabled())
                            theralion->AI()->JustSummoned(creature);
                    break;
                case NPC_VALIONA_DUMMY:
                    _valionaDummyGUIDs.insert(creature->GetGUID());
                    // A single dummy with orientation 0 is the aura dummy of the encounter
                    if (creature->GetOrientation() == 0.0f)
                        _valionaAuraDummyGUID = creature->GetGUID();
                    break;
                case NPC_UNSTABLE_TWILIGHT:
                    _unstableTwilightGUIDs.insert(creature->GetGUID());
                    break;
                case NPC_SPIKED_TENTACLE_TRIGGER:
                    if (Creature* chogall = GetCreature(BOSS_CHOGALL))
                        if (chogall->IsAIEnabled())
                            chogall->AI()->JustSummoned(creature);
                    break;
                case NPC_FELUDIUS:
                case NPC_IGNACIOUS:
                case NPC_ARION:
                case NPC_TERRASTRA:
                    // The councillors are static spawns; remember them so a wipe after the fusion can bring them back
                    if (creature->GetSpawnId())
                        _councillorSpawnIds.insert(creature->GetSpawnId());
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
                case NPC_INVISIBLE_STALKER:
                    _dancingFlamesStalkerGUIDs.erase(creature->GetGUID());
                    break;
                case NPC_COLLAPSING_TWILIGHT_PORTAL:
                    _collapsingTwilightPortalGUIDs.erase(creature->GetGUID());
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
                case BOSS_HALFUS_WYRMBREAKER:
                    if (state == DONE)
                        if (Creature* chogall = GetCreature(DATA_CHOGALL_EVENT))
                            if (chogall->IsAIEnabled())
                                chogall->AI()->DoAction(ACTION_TALK_HALFUS_WYRMBREAKER_DEAD);
                    break;
                case BOSS_THERALION_AND_VALIONA:
                    if (state == FAIL || state == DONE)
                    {
                        // On a wipe the twilight realm is rebuilt 30 seconds later, after a kill it stays empty
                        Seconds respawnDelay = state == FAIL ? 30s : 0s;
                        for (ObjectGuid guid : _valionaDummyGUIDs)
                            if (Creature* creature = instance->GetCreature(guid))
                                creature->DespawnOrUnsummon(0s, respawnDelay);

                        for (ObjectGuid guid : _unstableTwilightGUIDs)
                            if (Creature* creature = instance->GetCreature(guid))
                                creature->DespawnOrUnsummon(0s, respawnDelay);

                        _valionaDummyGUIDs.clear();
                        _unstableTwilightGUIDs.clear();
                        _collapsingTwilightPortalGUIDs.clear();
                        _valionaAuraDummyGUID.Clear();

                        if (state == DONE)
                            _events.ScheduleEvent(EVENT_CHOGALL_TALK_THERALION_AND_VALIONA_DEAD, 6s);
                    }
                    break;
                default:
                    break;
            }
            return true;
        }

        void SetData(uint32 type, uint32 /*data*/) override
        {
            switch (type)
            {
                case DATA_AT_HALFUS_WYRMBREAKER_INTRO:
                    if (GetBossState(BOSS_HALFUS_WYRMBREAKER) != DONE)
                        if (Creature* chogall = GetCreature(DATA_CHOGALL_EVENT))
                            if (chogall->IsAIEnabled())
                                chogall->AI()->DoAction(ACTION_TALK_HALFUS_WYRMBREAKER_INTRO);
                    break;
                case DATA_AT_THERALION_AND_VALIONA_INTRO:
                    if (GetBossState(BOSS_THERALION_AND_VALIONA) != DONE)
                    {
                        DoActionOn(BOSS_CHOGALL, ACTION_TALK_THERALION_AND_VALIONA_INTRO);
                        DoActionOn(DATA_THERALION, ACTION_START_ARGUMENT_INTRO);
                        DoActionOn(DATA_VALIONA, ACTION_START_ARGUMENT_INTRO);
                    }
                    break;
                case DATA_AT_ASCENDANT_COUNCIL_INTRO_1:
                    if (GetBossState(BOSS_ASCENDANT_COUNCIL) != DONE)
                        DoActionOn(BOSS_CHOGALL, ACTION_TALK_ASCENDANT_COUNCIL_INTRO_1);
                    break;
                case DATA_AT_ASCENDANT_COUNCIL_INTRO_2:
                    if (GetBossState(BOSS_ASCENDANT_COUNCIL) != DONE)
                        DoActionOn(BOSS_CHOGALL, ACTION_TALK_ASCENDANT_COUNCIL_INTRO_2);
                    break;
                case DATA_AT_ASCENDANT_COUNCIL_INTRO_3:
                    if (GetBossState(BOSS_ASCENDANT_COUNCIL) != DONE)
                        DoActionOn(BOSS_CHOGALL, ACTION_TALK_ASCENDANT_COUNCIL_INTRO_3);
                    break;
                case DATA_RESPAWN_COUNCILLORS:
                    for (ObjectGuid::LowType spawnId : _councillorSpawnIds)
                        instance->Respawn(SPAWN_TYPE_CREATURE, spawnId);
                    break;
                case DATA_AT_CHOGALL_INTRO:
                    if (GetBossState(BOSS_CHOGALL) != DONE)
                        DoActionOn(BOSS_CHOGALL, ACTION_TALK_CHOGALL_INTRO);
                    break;
                default:
                    break;
            }
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_RANDOM_VALIONA_DUMMY:
                    if (_valionaDummyGUIDs.empty())
                        return ObjectGuid::Empty;
                    return Trinity::Containers::SelectRandomContainerElement(_valionaDummyGUIDs);
                case DATA_VALIONA_AURA_DUMMY:
                    return _valionaAuraDummyGUID;
                default:
                    break;
            }

            return InstanceScript::GetGuidData(type);
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_COLLAPSING_TWILIGHT_PORTAL_COUNT:
                {
                    uint32 portalCount = 0;
                    for (ObjectGuid guid : _collapsingTwilightPortalGUIDs)
                        if (instance->GetCreature(guid))
                            ++portalCount;
                    return portalCount;
                }
                case DATA_ACTIVE_DRAGON_FLAGS:
                    return _activeDragonFlags;
                default:
                    break;
            }
            return 0;
        }

        void Update(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_CAST_DANCING_FLAMES:
                    {
                        if (_dancingFlamesStalkerGUIDs.empty())
                        {
                            _events.Repeat(1s);
                            break;
                        }

                        // One to three of the lower stalkers cast the cosmetic flames at the same time
                        std::vector<ObjectGuid> stalkers(_dancingFlamesStalkerGUIDs.begin(), _dancingFlamesStalkerGUIDs.end());
                        Trinity::Containers::RandomResize(stalkers, urand(1, 3));
                        for (ObjectGuid guid : stalkers)
                            if (Creature* stalker = instance->GetCreature(guid))
                                stalker->CastSpell(stalker, SPELL_DANCING_FLAMES_VISUAL);

                        _events.Repeat(500ms, 1s);
                        break;
                    }
                    case EVENT_CHOGALL_TALK_THERALION_AND_VALIONA_DEAD:
                        DoActionOn(BOSS_CHOGALL, ACTION_TALK_THERALION_AND_VALIONA_DEAD);
                        break;
                    default:
                        break;
                }
            }
        }

        void ProcessEvent(WorldObject* objTarget, uint32 eventId, WorldObject* /*invoker*/) override
        {
            switch (eventId)
            {
                case EVENT_ID_SLATE_DRAGON_FREED:
                case EVENT_ID_NETHER_SCION_FREED:
                case EVENT_ID_STORM_RIDER_FREED:
                case EVENT_ID_TIME_WARDEN_FREED:
                    if (objTarget && objTarget->IsCreature())
                        if (CreatureAI* ai = objTarget->ToCreature()->AI())
                            ai->DoAction(ACTION_DRAGON_FREED);
                    break;
                default:
                    break;
            }
        }

    private:
        void DoActionOn(uint32 dataType, int32 action)
        {
            if (Creature* creature = GetCreature(dataType))
                if (creature->IsAIEnabled())
                    creature->AI()->DoAction(action);
        }

        EventMap _events;
        GuidSet _dancingFlamesStalkerGUIDs;
        GuidSet _valionaDummyGUIDs;
        GuidSet _unstableTwilightGUIDs;
        GuidSet _collapsingTwilightPortalGUIDs;
        ObjectGuid _valionaAuraDummyGUID;
        std::set<ObjectGuid::LowType> _councillorSpawnIds;
        uint8 _activeDragonFlags;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_bastion_of_twilight_InstanceMapScript(map);
    }
};

void AddSC_instance_bastion_of_twilight()
{
    new instance_bastion_of_twilight();
}
