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
#include "blackwing_descent.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "EventMap.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"

namespace BlackwingDescent
{
ObjectData const creatureData[] =
{
    { BOSS_MAGMAW,                              DATA_MAGMAW                             },
    { BOSS_OMNOTRON,                            DATA_OMNOTRON_DEFENSE_SYSTEM            },
    { BOSS_ATRAMEDES,                           DATA_ATRAMEDES                          },
    { BOSS_CHIMAERON,                           DATA_CHIMAERON                          },
    { BOSS_MALORIAK,                            DATA_MALORIAK                           },
    { BOSS_NEFARIAN,                            DATA_NEFARIANS_END                      },
    { NPC_ELECTRON,                             DATA_ELECTRON                           },
    { NPC_MAGMATRON,                            DATA_MAGMATRON                          },
    { NPC_TOXITRON,                             DATA_TOXITRON                           },
    { NPC_ARCANOTRON,                           DATA_ARCANOTRON                         },
    { NPC_NEFARIAN_MAGMAW,                      DATA_NEFARIAN_MAGMAW                    },
    { NPC_LORD_VICTOR_NEFARIUS_OMNOTRON,        DATA_LORD_VICTOR_NEFARIUS_OMNOTRON      },
    { NPC_COLUMN_OF_LIGHT,                      DATA_COLUMN_OF_LIGHT                    },
    { NPC_LORD_VICTOR_NEFARIUS_ATRAMEDES,       DATA_LORD_VICTOR_NEFARIUS_ATRAMEDES     },
    { NPC_BILE_O_TRON_800,                      DATA_BILE_O_TRON_800                    },
    { NPC_FINKLE_EINHORN,                       DATA_FINKLE_EINHORN                     },
    { NPC_CAULDRON_TRIGGER,                     DATA_CAULDRON_TRIGGER                   },
    { NPC_LORD_VICTOR_NEFARIUS_MALORIAK,        DATA_LORD_VICTOR_NEFARIUS_MALORIAK      },
    { NPC_LORD_VICTOR_NEFARIUS_GENERIC,         DATA_LORD_VICTOR_NEFARIUS_GENERIC       },
    { NPC_LORD_VICTOR_NEFARIUS_NEFARIANS_END,   DATA_LORD_VICTOR_NEFARIUS_NEFARIANS_END },
    { NPC_INVISIBLE_STALKER,                    DATA_INVISIBLE_STALKER                  },
    { NPC_NEFARIANS_LIGHTNING_MACHINE,          DATA_NEFARIANS_LIGHTNING_MACHINE        },
    { NPC_ONYXIA,                               DATA_ONYXIA                             },
    { NPC_CONTROLLER_STALKER,                   DATA_CONTROLLER_STALKER                 },
    { 0,                                        0                                       } // END
};

ObjectData const gameobjectData[] =
{
    { GO_ANCIENT_BELL,                              DATA_ANCIENT_BELL               },
    { GO_ATHENAEUM_DOOR,                            DATA_ATHENAEUM_DOOR             },
    { GO_DOODAD_BLACKROCKV2_LABROOM_CAULDRON_01,    DATA_CAULDRON                   },
    { GO_DOODAD_BLACKWINGV2_ELEVATOR_ONYXIA,        DATA_BLACKWING_ELEVATOR_ONYXIA  },
    { 0,                                            0                               } // END
};

// The Inner Chamber opens once both Magmaw and the Omnotron Defense System are defeated
DoorData const doorData[] =
{
    { GO_INNER_CHAMBER_DOOR,    DATA_MAGMAW,                    EncounterDoorBehavior::OpenWhenDone             },
    { GO_INNER_CHAMBER_DOOR,    DATA_OMNOTRON_DEFENSE_SYSTEM,   EncounterDoorBehavior::OpenWhenDone             },
    { 0,                        0,                              EncounterDoorBehavior::OpenWhenNotInProgress    } // END
};

DungeonEncounterData const encounters[] =
{
    { DATA_MAGMAW,                  {{ 1024 }} },
    { DATA_OMNOTRON_DEFENSE_SYSTEM, {{ 1027 }} },
    { DATA_CHIMAERON,               {{ 1023 }} },
    { DATA_ATRAMEDES,               {{ 1022 }} },
    { DATA_MALORIAK,                {{ 1025 }} },
    { DATA_NEFARIANS_END,           {{ 1026 }} }
};

Position const MassiveCrashRightSpawnPosition   = { -288.59f,  -14.8472f,  211.2573f };
Position const MassiveCrashTargetPositionLeft   = { -304.181f, -90.1806f,  214.1653f };
Position const MassiveCrashTargetPositionRight  = { -337.375f, -43.6615f,  212.0853f };
Position const ColumnOfLightPosition            = { 231.3559f, -224.3038f, 74.95496f, 3.193953f };
Position const LordVictorNefariusIntroPosition  = { -290.4809f, -224.5955f, 191.6532f, 3.124139f };

enum InstanceEvents
{
    EVENT_MAKE_ANCIENT_BELL_SELECTABLE = 1,
    EVENT_RAISE_ELEVATOR
};

enum InstanceActions
{
    ACTION_START_ATRAMEDES_INTRO = 0
};

enum InstanceSpells
{
    SPELL_EMOTE_MAGMA_LAVA_SPLASH = 79461
};

class instance_blackwing_descent : public InstanceMapScript
{
public:
    instance_blackwing_descent() : InstanceMapScript(BWDScriptName, 669) { }

    struct instance_blackwing_descent_InstanceMapScript : public InstanceScript
    {
        instance_blackwing_descent_InstanceMapScript(InstanceMap* map) : InstanceScript(map),
            _deadDwarfSpiritsLeft(0), _deadDwarfSpiritsRight(0), _atramedesIntroState(*this, "AtramedesIntroState", NOT_STARTED),
            _nefariansEndIntroDone(false)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameobjectData);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                // Adds summoned by spells or by helpers: hand them to the boss so they despawn with the encounter
                case NPC_PILLAR_OF_FLAME:
                case NPC_LAVA_PARASITE_1:
                case NPC_LAVA_PARASITE_2:
                case NPC_BLAZING_BONE_CONSTRUCT:
                case NPC_IGNITION:
                    ForwardSummon(DATA_MAGMAW, creature);
                    break;
                case NPC_MASSIVE_CRASH:
                    if (creature->GetExactDist2d(MassiveCrashRightSpawnPosition) < 1.0f)
                        _massiveCrashRightDummyGUID = creature->GetGUID();
                    else
                        _massiveCrashLeftDummyGUID = creature->GetGUID();
                    break;
                case NPC_ROOM_STALKER:
                    _roomStalkerGUIDs.push_back(creature->GetGUID());
                    if (creature->GetExactDist2d(MassiveCrashTargetPositionLeft) < 1.0f)
                        _roomStalkerTargetDummyLeftGuid = creature->GetGUID();
                    else if (creature->GetExactDist2d(MassiveCrashTargetPositionRight) < 1.0f)
                        _roomStalkerTargetDummyRightGuid = creature->GetGUID();
                    break;
                case NPC_CHEMICAL_CLOUD:
                case NPC_POISON_BOMB:
                case NPC_POISON_PUDDLE:
                case NPC_POWER_GENERATOR:
                    ForwardSummon(DATA_OMNOTRON_DEFENSE_SYSTEM, creature);
                    ForwardSummon(DATA_LORD_VICTOR_NEFARIUS_OMNOTRON, creature);
                    break;
                case NPC_SONAR_PULSE:
                case NPC_TRACKING_FLAMES:
                case NPC_SONAR_PULSE_BOMB:
                case NPC_REVERBERATING_FLAME:
                case NPC_OBNOXIOUS_FIEND:
                    ForwardSummon(DATA_ATRAMEDES, creature);
                    break;
                case NPC_FLASH_FREEZE:
                case NPC_VILE_SWILL:
                    ForwardSummon(DATA_MALORIAK, creature);
                    break;
                case NPC_DOMINION_STALKER:
                    ForwardSummon(DATA_NEFARIANS_END, creature);
                    break;
                case NPC_DRAKONID_DRUDGE:
                    creature->ApplySpellImmune(SPELL_EMOTE_MAGMA_LAVA_SPLASH, IMMUNITY_ID, SPELL_EMOTE_MAGMA_LAVA_SPLASH, true);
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
                case DATA_MAGMAW:
                    if (state == FAIL || state == DONE)
                    {
                        if (Creature* dummy = instance->GetCreature(_massiveCrashRightDummyGUID))
                            dummy->DespawnOrUnsummon(0s, 30s);
                        if (Creature* dummy = instance->GetCreature(_massiveCrashLeftDummyGUID))
                            dummy->DespawnOrUnsummon(0s, 30s);
                        for (ObjectGuid const& guid : _roomStalkerGUIDs)
                            if (Creature* stalker = instance->GetCreature(guid))
                                stalker->DespawnOrUnsummon(0s, 30s);
                        _roomStalkerGUIDs.clear();

                        if (state == DONE)
                            NotifyBossDefeated(type);
                    }
                    break;
                case DATA_OMNOTRON_DEFENSE_SYSTEM:
                case DATA_CHIMAERON:
                case DATA_ATRAMEDES:
                case DATA_MALORIAK:
                    if (state == DONE)
                        NotifyBossDefeated(type);
                    break;
                default:
                    break;
            }

            return true;
        }

        void SetData(uint32 type, uint32 data) override
        {
            switch (type)
            {
                case DATA_DWARVEN_SPIRIT_DIED:
                    if (data == DWARVEN_SPIRIT_GROUP_LEFT)
                        ++_deadDwarfSpiritsLeft;
                    else
                        ++_deadDwarfSpiritsRight;

                    // All eight spirits of the Dwarven Council are down: the bell that wakes Atramedes can be rung
                    if (_atramedesIntroState != DONE && (_deadDwarfSpiritsLeft + _deadDwarfSpiritsRight) >= 8)
                    {
                        _atramedesIntroState = DONE;

                        if (!GetCreature(DATA_COLUMN_OF_LIGHT))
                            instance->SummonCreature(NPC_COLUMN_OF_LIGHT, ColumnOfLightPosition);
                        _events.ScheduleEvent(EVENT_MAKE_ANCIENT_BELL_SELECTABLE, 4s + 500ms);
                    }
                    break;
                case DATA_RESET_DWARVEN_SPIRIT_GROUP:
                    if (data == DWARVEN_SPIRIT_GROUP_LEFT)
                        _deadDwarfSpiritsLeft = 0;
                    else
                        _deadDwarfSpiritsRight = 0;
                    break;
                case DATA_ATRAMEDES_INTRO:
                    if (Creature* atramedes = GetCreature(DATA_ATRAMEDES))
                        if (atramedes->IsAlive() && atramedes->IsAIEnabled() && GetBossState(DATA_ATRAMEDES) != DONE)
                            atramedes->AI()->DoAction(ACTION_START_ATRAMEDES_INTRO);
                    break;
                case DATA_ENTRANCE_INTRO:
                {
                    // 7.3.5 has no spawn of him: he greets the raid and stays for the boss comments (he leaves at once on heroic)
                    Creature* nefarius = GetCreature(DATA_LORD_VICTOR_NEFARIUS_GENERIC);
                    if (!nefarius)
                        nefarius = instance->SummonCreature(NPC_LORD_VICTOR_NEFARIUS_GENERIC, LordVictorNefariusIntroPosition);

                    if (nefarius && nefarius->IsAIEnabled())
                        nefarius->AI()->SetData(DATA_HEROES_ENTERED_HALLS, DONE);
                    break;
                }
                case DATA_NEFARIANS_END_INTRO_DONE:
                    _nefariansEndIntroDone = data != 0;
                    break;
                case DATA_RESET_ELEVATOR:
                    _events.ScheduleEvent(EVENT_RAISE_ELEVATOR, Milliseconds(data));
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_ATRAMEDES_INTRO:
                    return _atramedesIntroState;
                case DATA_NEFARIANS_END_INTRO_DONE:
                    return _nefariansEndIntroDone ? 1 : 0;
                case DATA_NEFARIAN_AVAILABLE:
                    return IsNefarianAvailable() ? 1 : 0;
                default:
                    break;
            }
            return 0;
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            if (type != DATA_PREPARE_MASSIVE_CRASH_AND_GET_TARGET_GUID)
                return InstanceScript::GetGuidData(type);

            // Picks the side Magmaw's pincers crash down on, lights up the room stalkers in that cone and arms the
            // damage dummy; returns the stalker Magmaw has to charge at
            bool const right = urand(MASSIVE_CRASH_SIDE_LEFT, MASSIVE_CRASH_SIDE_RIGHT) == MASSIVE_CRASH_SIDE_RIGHT;
            Creature* massiveCrashStalker = instance->GetCreature(right ? _massiveCrashRightDummyGUID : _massiveCrashLeftDummyGUID);
            if (!massiveCrashStalker)
                return ObjectGuid::Empty;

            for (ObjectGuid const& guid : _roomStalkerGUIDs)
            {
                if (Creature* stalker = instance->GetCreature(guid))
                {
                    if (massiveCrashStalker->HasInArc(float(M_PI / 4.0f), stalker))
                    {
                        stalker->CastSpell(stalker, SPELL_LIGHT_SHOW);
                        stalker->m_Events.AddEventAtOffset([stalker]()
                        {
                            stalker->RemoveAurasDueToSpell(SPELL_LIGHT_SHOW);
                        }, 7s);
                    }
                }
            }

            massiveCrashStalker->m_Events.AddEventAtOffset([massiveCrashStalker]()
            {
                massiveCrashStalker->CastSpell(massiveCrashStalker, SPELL_MASSIVE_CRASH_DAMAGE);
            }, 6s);

            return right ? _roomStalkerTargetDummyRightGuid : _roomStalkerTargetDummyLeftGuid;
        }

        void Update(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_MAKE_ANCIENT_BELL_SELECTABLE:
                        if (GameObject* bell = GetGameObject(DATA_ANCIENT_BELL))
                            bell->RemoveFlag(GO_FLAG_NOT_SELECTABLE);
                        if (Creature* column = GetCreature(DATA_COLUMN_OF_LIGHT))
                            column->CastSpell(column, SPELL_COLUMN_OF_LIGHT);
                        break;
                    case EVENT_RAISE_ELEVATOR:
                        if (GameObject* elevator = GetGameObject(DATA_BLACKWING_ELEVATOR_ONYXIA))
                            elevator->SetGoState(GOState(GO_STATE_TRANSPORT_ACTIVE + 1));
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        void ForwardSummon(uint32 bossData, Creature* summon)
        {
            if (Creature* boss = GetCreature(bossData))
                if (boss->IsAIEnabled())
                    boss->AI()->JustSummoned(summon);
        }

        void NotifyBossDefeated(uint32 type)
        {
            if (Creature* nefarius = GetCreature(DATA_LORD_VICTOR_NEFARIUS_GENERIC))
                if (nefarius->IsAIEnabled())
                    nefarius->AI()->SetData(DATA_BOSS_DEFEATED, type);
        }

        bool IsNefarianAvailable() const
        {
            if (GetBossState(DATA_NEFARIANS_END) == DONE)
                return false;

            for (uint32 data : { DATA_MAGMAW, DATA_OMNOTRON_DEFENSE_SYSTEM, DATA_CHIMAERON, DATA_ATRAMEDES, DATA_MALORIAK })
                if (GetBossState(data) != DONE)
                    return false;

            return true;
        }

        EventMap _events;
        ObjectGuid _massiveCrashLeftDummyGUID;
        ObjectGuid _massiveCrashRightDummyGUID;
        ObjectGuid _roomStalkerTargetDummyLeftGuid;
        ObjectGuid _roomStalkerTargetDummyRightGuid;
        GuidVector _roomStalkerGUIDs;
        uint8 _deadDwarfSpiritsLeft;
        uint8 _deadDwarfSpiritsRight;
        PersistentInstanceScriptValue<uint32> _atramedesIntroState;
        bool _nefariansEndIntroDone;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_blackwing_descent_InstanceMapScript(map);
    }
};
}

void AddSC_instance_blackwing_descent()
{
    using namespace BlackwingDescent;
    new instance_blackwing_descent();
}
