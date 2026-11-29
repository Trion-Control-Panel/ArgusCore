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
#include "siege_of_orgrimmar.h"
#include "AreaTriggerDataStore.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "EventMap.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "SceneMgr.h"
#include "TemporarySummon.h"
#include "ThreatManager.h"

namespace
{
    // Object types only the instance script uses (the shared header ends well below this value)
    enum SOOInstanceObjectTypes
    {
        DATA_PRESSURE_PLATE_NPC     = 1000,
        DATA_PRESSURE_PLATE_DOOR,
        DATA_MYSTERIOUS_ORNATE_DOOR,
        DATA_JAINA_GALAKRAS,
        DATA_VARIAN_GALAKRAS,
        DATA_LORTHEMAR_GALAKRAS,
        DATA_SYLVANAS_GALAKRAS,
        DATA_AETHAS_GALAKRAS,
        DATA_THRALL_GARROSH_INTRO
    };

    enum SOOInstanceMisc
    {
        NPC_THRALL_1                        = 73483, // Garrosh Hellscream intro

        SPELL_START_CORRUPTED_VALE_INTRO    = 148615,

        // Misc value of the SPELL_AURA_AREA_TRIGGER effect of SPELL_PRESSURE_PLATE
        AREATRIGGER_CREATE_PROPERTIES_PRESSURE_PLATE = 1298,

        // SceneScriptPackage ids
        SCENE_PACKAGE_SIEGECRAFTER_INTRO_ALLIANCE = 541,
        SCENE_PACKAGE_SIEGECRAFTER_INTRO_HORDE    = 562,

        // WorldSafeLocs ids (map 1136)
        WORLD_SAFE_LOC_PRE_GOLDEN_LOTUS     = 4570,
        WORLD_SAFE_LOC_PRE_SHA              = 4571,
        WORLD_SAFE_LOC_PRE_MALKOROK         = 4574,
        WORLD_SAFE_LOC_PRE_GALAKRAS         = 4576,
        WORLD_SAFE_LOC_PRE_DARK_SHAMAN      = 4577,
        WORLD_SAFE_LOC_UNDERHOLD_NEXUS      = 4578,
        WORLD_SAFE_LOC_PRE_GARROSH          = 4579,

        MAX_KORKRON_CANNONS                 = 7
    };

    enum SOOInstanceLocalEvents
    {
        EVENT_RESUME_THOK_INTRO = 200
    };

    Position const NpcAfterShaOfPridePos[3] =
    {
        { 750.75f, 1131.48f, 356.08f, 1.73f }, // Jaina
        { 740.28f, 1129.70f, 356.08f, 1.73f }, // Lor'themar
        { 744.46f, 1134.51f, 356.08f, 1.73f }  // Gorehowl
    };
}

ObjectData const creatureData[] =
{
    { NPC_IMMERSEUS,                            DATA_IMMERSEUS                  },
    { NPC_SWIRL_TARGET,                         DATA_SWIRL_TARGET               },
    { NPC_ROOK_STONETOE,                        DATA_ROOK_STONETOE              },
    { NPC_HE_SOFTFOOT,                          DATA_HE_SOFTFOOT                },
    { NPC_SUN_TENDERHEART,                      DATA_SUN_TENDERHEART            },
    { NPC_NORUSHEN,                             DATA_NORUSHEN                   },
    { NPC_AMALGAM_OF_CORRUPTION,                DATA_AMALGAM_OF_CORRUPTION      },
    { NPC_SHA_OF_PRIDE,                         DATA_SHA_OF_PRIDE               },
    { NPC_NORUSHEN_1,                           DATA_SHA_OF_PRIDE_NORUSHEN      },
    { NPC_LOREWALKER_CHO_2,                     DATA_LOREWALKER_CHO_2           },
    { NPC_VANITY,                               DATA_VANITY                     },
    { NPC_ARROGANCE,                            DATA_ARROGANCE                  },
    { NPC_ZEAL,                                 DATA_ZEAL                       },
    { NPC_PRESSURE_PLATE,                       DATA_PRESSURE_PLATE_NPC         },
    { NPC_GALAKRAS,                             DATA_GALAKRAS                   },
    { NPC_WARLORD_ZAELA,                        DATA_WARLORD_ZAELA              },
    { NPC_JAINA_PROUDMOORE_2,                   DATA_JAINA_GALAKRAS             },
    { NPC_KING_VARIAN_WRYNN_2,                  DATA_VARIAN_GALAKRAS            },
    { NPC_LORTHEMAR_THERON_2,                   DATA_LORTHEMAR_GALAKRAS         },
    { NPC_SYLVANAS_WINDRUNNER_2,                DATA_SYLVANAS_GALAKRAS          },
    { NPC_AETHAS_SUNREAVER,                     DATA_AETHAS_GALAKRAS            },
    { NPC_IRON_JUGGERNAUT,                      DATA_IRON_JUGGERNAUT            },
    { NPC_VOLJIN_1,                             DATA_VOLJIN_1                   },
    { NPC_BAINE_BLOODHOOF_1,                    DATA_BAINE_BLOODHOOF_1          },
    { NPC_EARTHBREAKER_HAROMM,                  DATA_EARTHBREAKER_HAROMM        },
    { NPC_WAVEBINDER_KARDRIS,                   DATA_WAVEBINDER_KARDRIS         },
    { NPC_AYSA_CLOUDSINGER,                     DATA_AYSA_CLOUDSINGER           },
    { NPC_JI_FIREPAW,                           DATA_JI_FIREPAW                 },
    { NPC_OVERSEER_KOMAK,                       DATA_OVERSEER_KOMAK             },
    { NPC_GENERAL_NAZGRIM,                      DATA_GENERAL_NAZGRIM            },
    { NPC_MALKOROK,                             DATA_MALKOROK                   },
    { NPC_SECURED_STOCKPILE_OF_PANDAREN_SPOILS, DATA_SPOILS_OF_PANDARIA         },
    { NPC_THOK_THE_BLOODTHIRSTY,                DATA_THOK_THE_BLOODTHIRSTY      },
    { NPC_SIEGECRAFTER_BLACKFUSE,               DATA_SIEGECRAFTER_BLACKFUSE     },
    { NPC_KLAXXI_PARAGONS,                      DATA_PARAGONS_OF_THE_KLAXXI     },
    { NPC_GARROSH_HELLSCREAM,                   DATA_GARROSH_HELLSCREAM         },
    { NPC_THRALL_1,                             DATA_THRALL_GARROSH_INTRO       },
    { 0,                                        0                               } // END
};

ObjectData const gameObjectData[] =
{
    { GO_PRESSURE_PLATE_DOOR,                       DATA_PRESSURE_PLATE_DOOR                },
    { GO_MYSTERIOUS_ORNATE_DOOR,                    DATA_MYSTERIOUS_ORNATE_DOOR             },
    // Only the chest spawned for the current difficulty exists in an instance
    { GO_TEARS_OF_THE_VALE_10N,                     DATA_TEARS_OF_THE_VALE                  },
    { GO_TEARS_OF_THE_VALE_25N,                     DATA_TEARS_OF_THE_VALE                  },
    { GO_TEARS_OF_THE_VALE_10H,                     DATA_TEARS_OF_THE_VALE                  },
    { GO_TEARS_OF_THE_VALE_25H,                     DATA_TEARS_OF_THE_VALE                  },
    { GO_LIGHT_CONTAINMENT_1,                       DATA_LIGHT_CONTAINMENT_1                },
    { GO_LIGHT_CONTAINMENT_2,                       DATA_LIGHT_CONTAINMENT_2                },
    { GO_LIGHT_CONTAINMENT_3,                       DATA_LIGHT_CONTAINMENT_3                },
    { GO_LIGHT_CONTAINMENT_4,                       DATA_LIGHT_CONTAINMENT_4                },
    { GO_LIGHT_CONTAINMENT_TOP,                     DATA_LIGHT_CONTAINMENT_TOP              },
    { GO_LIGHT_CONTAINMENT_BOTTOM,                  DATA_LIGHT_CONTAINMENT_BOTTOM           },
    { GO_WEST_SHADOW_PRISON,                        DATA_WEST_SHADOW_PRISON                 },
    { GO_WEST_SHADOW_PRISON_A,                      DATA_WEST_SHADOW_PRISON_A               },
    { GO_WEST_SHADOW_PRISON_B,                      DATA_WEST_SHADOW_PRISON_B               },
    { GO_WEST_SHADOW_PRISON_C,                      DATA_WEST_SHADOW_PRISON_C               },
    { GO_NORTH_SHADOW_PRISON,                       DATA_NORTH_SHADOW_PRISON                },
    { GO_NORTH_SHADOW_PRISON_A,                     DATA_NORTH_SHADOW_PRISON_A              },
    { GO_NORTH_SHADOW_PRISON_B,                     DATA_NORTH_SHADOW_PRISON_B              },
    { GO_NORTH_SHADOW_PRISON_C,                     DATA_NORTH_SHADOW_PRISON_C              },
    { GO_EAST_SHADOW_PRISON,                        DATA_EAST_SHADOW_PRISON                 },
    { GO_EAST_SHADOW_PRISON_A,                      DATA_EAST_SHADOW_PRISON_A               },
    { GO_EAST_SHADOW_PRISON_B,                      DATA_EAST_SHADOW_PRISON_B               },
    { GO_EAST_SHADOW_PRISON_C,                      DATA_EAST_SHADOW_PRISON_C               },
    { GO_SOUTH_SHADOW_PRISON,                       DATA_SOUTH_SHADOW_PRISON                },
    { GO_SOUTH_SHADOW_PRISON_A,                     DATA_SOUTH_SHADOW_PRISON_A              },
    { GO_SOUTH_SHADOW_PRISON_B,                     DATA_SOUTH_SHADOW_PRISON_B              },
    { GO_SOUTH_SHADOW_PRISON_C,                     DATA_SOUTH_SHADOW_PRISON_C              },
    // Only the chest spawned for the current difficulty exists in an instance
    { GO_VAULT_OF_FORBIDDEN_TREASURES_10,           DATA_VAULT_OF_FORBIDDEN_TREASURES       },
    { GO_VAULT_OF_FORBIDDEN_TREASURES_25,           DATA_VAULT_OF_FORBIDDEN_TREASURES       },
    { GO_VAULT_OF_FORBIDDEN_TREASURES_10H,          DATA_VAULT_OF_FORBIDDEN_TREASURES       },
    { GO_VAULT_OF_FORBIDDEN_TREASURES_25H,          DATA_VAULT_OF_FORBIDDEN_TREASURES       },
    { GO_IRON_GATE_NORTH,                           DATA_SPOILS_OF_PANDARIA_GATE_NORTH      },
    { GO_IRON_GATE_WEST,                            DATA_SPOILS_OF_PANDARIA_GATE_WEST       },
    { GO_IRON_GATE_SOUTH,                           DATA_SPOILS_OF_PANDARIA_GATE_SOUTH      },
    { GO_IRON_GATE_EAST,                            DATA_SPOILS_OF_PANDARIA_GATE_EAST       },
    { GO_IRON_GATE_NORTH_WEST,                      DATA_SPOILS_OF_PANDARIA_GATE_NORTH_WEST },
    { GO_IRON_GATE_SOUTH_EAST,                      DATA_SPOILS_OF_PANDARIA_GATE_SOUTH_EAST },
    // Only the chest spawned for the current difficulty exists in an instance
    { GO_UNLOCKED_STOCKPILE_OF_PANDAREN_SPOILS_10,  DATA_UNLOCKED_STOCKPILE                 },
    { GO_UNLOCKED_STOCKPILE_OF_PANDAREN_SPOILS_25,  DATA_UNLOCKED_STOCKPILE                 },
    { GO_UNLOCKED_STOCKPILE_OF_PANDAREN_SPOILS_10H, DATA_UNLOCKED_STOCKPILE                 },
    { GO_UNLOCKED_STOCKPILE_OF_PANDAREN_SPOILS_25H, DATA_UNLOCKED_STOCKPILE                 },
    { GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_NORTH,       DATA_SPOILS_OF_PANDARIA_LEVER_NORTH     },
    { GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_WEST,        DATA_SPOILS_OF_PANDARIA_LEVER_WEST      },
    { GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_SOUTH,       DATA_SPOILS_OF_PANDARIA_LEVER_SOUTH     },
    { GO_DEFENSE_SYSTEM_OVERRIDE_LEVER_EAST,        DATA_SPOILS_OF_PANDARIA_LEVER_EAST      },
    { GO_SAUROK_PRISON_1,                           DATA_SAUROK_PRISON_1                    },
    { GO_SAUROK_PRISON_2,                           DATA_SAUROK_PRISON_2                    },
    { GO_YAUNGOL_PRISON_1,                          DATA_YAUNGOL_PRISON_1                   },
    { GO_YAUNGOL_PRISON_2,                          DATA_YAUNGOL_PRISON_2                   },
    { GO_JINYU_PRISON_1,                            DATA_JINYU_PRISON_1                     },
    { GO_JINYU_PRISON_2,                            DATA_JINYU_PRISON_2                     },
    { 0,                                            0                                       } // END
};

DoorData const doorData[] =
{
    { GO_IMMERSEUS_DOOR,            DATA_IMMERSEUS,                 EncounterDoorBehavior::OpenWhenDone             },
    { GO_SHA_ENERGY_WALL,           DATA_FALLEN_PROTECTORS,         EncounterDoorBehavior::OpenWhenDone             },
    { GO_NORUSHEN_EXIT,             DATA_NORUSHEN,                  EncounterDoorBehavior::OpenWhenDone             },
    { GO_PRIDE_ENTRANCE,            DATA_SHA_OF_PRIDE,              EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_WIND_DOOR,                 DATA_IRON_JUGGERNAUT,           EncounterDoorBehavior::OpenWhenNotInProgress    },
    // The Orgrimmar gates open on the Iron Juggernaut's death until the gate event is scripted
    { GO_ORGRIMMAR_FRONT_GATE,      DATA_IRON_JUGGERNAUT,           EncounterDoorBehavior::OpenWhenDone             },
    { GO_GATES_OF_ORGRIMMAR,        DATA_IRON_JUGGERNAUT,           EncounterDoorBehavior::OpenWhenDone             },
    { GO_OGRAID_FRONT_GATE_BACK,    DATA_KORKRON_DARK_SHAMANS,      EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_RUSTED_IRON_PORTCULLIS,    DATA_KORKRON_DARK_SHAMANS,      EncounterDoorBehavior::OpenWhenDone             },
    { GO_NAZGRIM_ENTRY_DOOR,        DATA_GENERAL_NAZGRIM,           EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_MASSIVE_IRONBOUND_DOOR_1,  DATA_GENERAL_NAZGRIM,           EncounterDoorBehavior::OpenWhenDone             },
    { GO_MASSIVE_IRONBOUND_DOOR_4,  DATA_MALKOROK,                  EncounterDoorBehavior::OpenWhenDone             },
    { GO_MASSIVE_IRONBOUND_DOOR_5,  DATA_MALKOROK,                  EncounterDoorBehavior::OpenWhenDone             },
    { GO_MASSIVE_IRONBOUND_DOOR_2,  DATA_MALKOROK,                  EncounterDoorBehavior::OpenWhenDone             },
    { GO_MASSIVE_IRONBOUND_DOOR_2,  DATA_SPOILS_OF_PANDARIA,        EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_MASSIVE_IRONBOUND_DOOR_6,  DATA_MALKOROK,                  EncounterDoorBehavior::OpenWhenDone             },
    { GO_MASSIVE_IRONBOUND_DOOR_6,  DATA_SIEGECRAFTER_BLACKFUSE,    EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_IRON_GATE_OUT_1,           DATA_SPOILS_OF_PANDARIA,        EncounterDoorBehavior::OpenWhenDone             },
    { GO_IRON_GATE_OUT_2,           DATA_SPOILS_OF_PANDARIA,        EncounterDoorBehavior::OpenWhenDone             },
    { GO_IRON_GATE_OUT_3,           DATA_SPOILS_OF_PANDARIA,        EncounterDoorBehavior::OpenWhenDone             },
    { GO_IRON_GATE_OUT_4,           DATA_SPOILS_OF_PANDARIA,        EncounterDoorBehavior::OpenWhenDone             },
    { GO_MASSIVE_IRONBOUND_DOOR_3,  DATA_SPOILS_OF_PANDARIA,        EncounterDoorBehavior::OpenWhenDone             },
    { GO_OGRAID_LARGE_DOOR,         DATA_THOK_THE_BLOODTHIRSTY,     EncounterDoorBehavior::OpenWhenNotInProgress    },
    // The way to the Paragons opens once Blackfuse, Thok and the Spoils are all done
    { GO_MASSIVE_IRONBOUND_DOOR_7,  DATA_SIEGECRAFTER_BLACKFUSE,    EncounterDoorBehavior::OpenWhenDone             },
    { GO_MASSIVE_IRONBOUND_DOOR_7,  DATA_THOK_THE_BLOODTHIRSTY,     EncounterDoorBehavior::OpenWhenDone             },
    { GO_MASSIVE_IRONBOUND_DOOR_7,  DATA_SPOILS_OF_PANDARIA,        EncounterDoorBehavior::OpenWhenDone             },
    { GO_MASSIVE_IRONBOUND_DOOR_7,  DATA_PARAGONS_OF_THE_KLAXXI,    EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_MASSIVE_IRONBOUND_DOOR_8,  DATA_PARAGONS_OF_THE_KLAXXI,    EncounterDoorBehavior::OpenWhenDone             },
    { GO_ENTRANCE_1,                DATA_GARROSH_HELLSCREAM,        EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_ENTRANCE_2,                DATA_GARROSH_HELLSCREAM,        EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_SANCTUM_DOOR,              DATA_GARROSH_HELLSCREAM,        EncounterDoorBehavior::OpenWhenNotInProgress    },
    { GO_SOUTH_EAST_DOOR,           DATA_GARROSH_HELLSCREAM,        EncounterDoorBehavior::OpenWhenInProgress       },
    { GO_SOUTH_WEST_DOOR,           DATA_GARROSH_HELLSCREAM,        EncounterDoorBehavior::OpenWhenInProgress       },
    { 0,                            0,                              EncounterDoorBehavior::OpenWhenDone             } // END
};

DungeonEncounterData const encounters[] =
{
    { DATA_IMMERSEUS,               {{ 1602 }} },
    { DATA_FALLEN_PROTECTORS,       {{ 1598 }} },
    { DATA_NORUSHEN,                {{ 1624 }} },
    { DATA_SHA_OF_PRIDE,            {{ 1604 }} },
    { DATA_GALAKRAS,                {{ 1622 }} },
    { DATA_IRON_JUGGERNAUT,         {{ 1600 }} },
    { DATA_KORKRON_DARK_SHAMANS,    {{ 1606 }} },
    { DATA_GENERAL_NAZGRIM,         {{ 1603 }} },
    { DATA_MALKOROK,                {{ 1595 }} },
    { DATA_SPOILS_OF_PANDARIA,      {{ 1594 }} },
    { DATA_THOK_THE_BLOODTHIRSTY,   {{ 1599 }} },
    { DATA_SIEGECRAFTER_BLACKFUSE,  {{ 1601 }} },
    { DATA_PARAGONS_OF_THE_KLAXXI,  {{ 1593 }} },
    { DATA_GARROSH_HELLSCREAM,      {{ 1623 }} }
};

namespace SiegeOfOrgrimmar
{
    void ApplySpellToPlayersInRange(Unit* searcher, uint32 spellId, float range, bool isAura)
    {
        std::list<Player*> players;
        searcher->GetPlayerListInGrid(players, range);

        for (Player* player : players)
        {
            // The grid search accepts the target's combat reach, keep the exact radius
            if (searcher->GetExactDist(player) > range)
                continue;

            if (isAura)
            {
                if (!player->HasAura(spellId))
                    searcher->AddAura(spellId, player);
            }
            else
                searcher->CastSpell(player, spellId, true);
        }
    }

    CombatAuraHelper::CombatAuraHelper(Creature* owner) : _owner(owner), _combatAurasTimer(5 * IN_MILLISECONDS) { }

    void CombatAuraHelper::RegisterCombatAura(uint32 spellId)
    {
        _combatAuras.push_back(spellId);
    }

    void CombatAuraHelper::UnregisterCombatAura(uint32 spellId)
    {
        _combatAuras.remove(spellId);
    }

    void CombatAuraHelper::UpdateCombatAuras(uint32 diff)
    {
        if (!_owner->IsInCombat())
            return;

        if (_combatAurasTimer > diff)
        {
            _combatAurasTimer -= diff;
            return;
        }

        _combatAurasTimer = 10 * IN_MILLISECONDS;

        for (ThreatReference const* ref : _owner->GetThreatManager().GetUnsortedThreatList())
        {
            Unit* target = ref->GetVictim();
            for (uint32 spellId : _combatAuras)
                if (!target->HasAura(spellId))
                    _owner->AddAura(spellId, target);
        }
    }
}

class instance_siege_of_orgrimmar : public InstanceMapScript
{
public:
    instance_siege_of_orgrimmar() : InstanceMapScript(SOOScriptName, 1136) { }

    struct instance_siege_of_orgrimmar_InstanceMapScript : public InstanceScript
    {
        instance_siege_of_orgrimmar_InstanceMapScript(InstanceMap* map) : InstanceScript(map),
            _lorewalkerChoIntro(*this, "LorewalkerChoIntro", NOT_STARTED),
            _lorewalkerChoIntroImmerseus(*this, "LorewalkerChoIntroImmerseus", NOT_STARTED),
            _zealDied(*this, "ZealDied", NOT_STARTED),
            _pressurePlateEvent(*this, "PressurePlateEvent", NOT_STARTED),
            _thokTheBloodthirstyIntro(*this, "ThokIntro", NOT_STARTED),
            _blackfuseIntro(*this, "BlackfuseIntro", NOT_STARTED)
        {
            SetHeaders(DataHeader);
            SetBossNumber(DATA_MAX_BOSS_DATA);
            LoadObjectData(creatureData, gameObjectData);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);

            // Without the pressure plate's areatrigger in the DB the plate cannot be used: the door then opens with Immerseus
            _pressurePlateUsable = sAreaTriggerDataStore->GetAreaTriggerCreateProperties(
                { AREATRIGGER_CREATE_PROPERTIES_PRESSURE_PLATE, false }) != nullptr;

            _beachCaptured = NOT_STARTED;
            _firstGalakrasIntroDone = false;
            _secondGalakrasIntroDone = false;
            _destroyedCannonsCount = 0;
            _enragedMushanBeast = NOT_STARTED;
            _starvedYetti = NOT_STARTED;
            _garroshHellscreamIntro = NOT_STARTED;
            _garroshEnergy = 0;
        }

        void OnPlayerEnter(Player* /*player*/) override
        {
            // The Galakras intro starts when the raid arrives at the docks of Orgrimmar
            if (GetBossState(DATA_SHA_OF_PRIDE) == DONE && GetBossState(DATA_GALAKRAS) != DONE)
                SetData(DATA_FIRST_GALAKRAS_INTRO, DONE);

            // General Nazgrim's grid is preloaded
            instance->LoadGrid(1631.0f, -4662.0f);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            // All Siege of Orgrimmar bosses are immune to disarm
            if (creature->IsDungeonBoss())
                creature->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISARM, true);

            switch (creature->GetEntry())
            {
                case NPC_LOREWALKER_CHO_1:
                    // The same entry stands at the entrance and, higher up, near the Sha of Pride
                    AddObject(creature, creature->GetPositionZ() < 400.0f ? DATA_LOREWALKER_CHO_1 : DATA_LOREWALKER_CHO_2, true);
                    break;
                case NPC_PRESSURE_PLATE:
                    if (_pressurePlateUsable && _pressurePlateEvent != DONE && !creature->HasAura(SPELL_PRESSURE_PLATE))
                        creature->AddAura(SPELL_PRESSURE_PLATE, creature);
                    break;
                case NPC_THOK_THE_BLOODTHIRSTY:
                    if (_thokTheBloodthirstyIntro == DONE)
                        _events.ScheduleEvent(EVENT_RESUME_THOK_INTRO, 1s);
                    break;
                default:
                    break;
            }
        }

        void OnCreatureRemove(Creature* creature) override
        {
            InstanceScript::OnCreatureRemove(creature);

            if (creature->GetEntry() == NPC_LOREWALKER_CHO_1)
            {
                AddObject(creature, DATA_LOREWALKER_CHO_1, false);
                AddObject(creature, DATA_LOREWALKER_CHO_2, false);
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            switch (go->GetEntry())
            {
                case GO_MYSTERIOUS_ORNATE_DOOR:
                    UpdateZealDoorState(go);
                    break;
                case GO_PRESSURE_PLATE_DOOR:
                    UpdatePressurePlateDoorState(go);
                    break;
                default:
                    break;
            }
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            if (state != DONE)
                return true;

            switch (type)
            {
                case DATA_IMMERSEUS:
                    if (!_pressurePlateUsable)
                        UpdatePressurePlateDoorState();
                    break;
                case DATA_SHA_OF_PRIDE:
                    _events.ScheduleEvent(EVENT_SPAWN_NPC_SHA_OF_PRIDE, 5s);
                    break;
                default:
                    break;
            }

            UpdateEntranceLocation();
            return true;
        }

        void SetData(uint32 type, uint32 data) override
        {
            switch (type)
            {
                case DATA_LOREWALKER_CHO_INTRO:
                    _lorewalkerChoIntro = data;
                    break;
                case DATA_LOREWALKER_CHO_INTRO_IMMERSEUS:
                    _lorewalkerChoIntroImmerseus = data;
                    break;
                case DATA_ZEAL:
                    if (_zealDied == data)
                        return;

                    _zealDied = data;
                    UpdateZealDoorState();
                    UpdateEntranceLocation();
                    break;
                case DATA_BEACH_CAPTURED:
                    _beachCaptured = data;
                    break;
                case DATA_FIRST_GALAKRAS_INTRO:
                    if (_firstGalakrasIntroDone || _firstGalakrasIntroScheduled)
                        break;

                    _firstGalakrasIntroScheduled = true;
                    _events.ScheduleEvent(EVENT_FIRST_GALAKRAS_INTRO, 8s);
                    break;
                case DATA_KORKRON_CANNON_DESTROYED:
                    ProcessCannonDestroyed();
                    break;
                case DATA_START_GALAKRAS:
                    if (IsGalakrasStartedOrDone())
                        break;

                    DoGalakrasFactionLeadersAction(ACTION_START_GALAKRAS);
                    _events.RescheduleEvent(EVENT_START_GALAKRAS, IsAllianceInstance() ? 35s : 25s);
                    break;
                case DATA_RESET_GALAKRAS:
                    DoGalakrasFactionLeadersAction(ACTION_RESET_GALAKRAS);
                    break;
                case DATA_IRON_JUGGERNAUT_START:
                    DoCreatureAction(DATA_VOLJIN_1, ACTION_IRON_JUGGERNAUT_START);
                    DoCreatureAction(DATA_BAINE_BLOODHOOF_1, ACTION_IRON_JUGGERNAUT_START);
                    break;
                case DATA_IRON_JUGGERNAUT_DEAD:
                    DoCreatureAction(DATA_VOLJIN_1, ACTION_IRON_JUGGERNAUT_DEAD);
                    DoCreatureAction(DATA_BAINE_BLOODHOOF_1, ACTION_IRON_JUGGERNAUT_DEAD);
                    DoCreatureAction(DATA_GENERAL_NAZGRIM, ACTION_IRON_JUGGERNAUT_DEAD);
                    break;
                case DATA_ENRAGED_MUSHAN_BEAST:
                    _enragedMushanBeast = DONE;
                    UpdateThokTheBloodthirstyIntro();
                    break;
                case DATA_STARVED_YETTI:
                    _starvedYetti = DONE;
                    UpdateThokTheBloodthirstyIntro();
                    break;
                case DATA_BLACKFUSE_INTRO:
                    if (_blackfuseIntro == DONE)
                        break;

                    _blackfuseIntro = DONE;
                    PlayBlackfuseIntroScene();
                    break;
                case DATA_GARROSH_HELLSCREAM_INTRO:
                    if (_garroshHellscreamIntro == DONE)
                        break;

                    _garroshHellscreamIntro = DONE;
                    DoCreatureAction(DATA_THRALL_GARROSH_INTRO, ACTION_GARROSH_HELLSCREAM_INTRO);
                    break;
                case DATA_GARROSH_HELLSCREAM_ENERGY:
                    _garroshEnergy = data;
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_TEAM_IN_INSTANCE:
                    return uint32(instance->GetTeamInInstance());
                case DATA_LOREWALKER_CHO_INTRO:
                    return _lorewalkerChoIntro;
                case DATA_LOREWALKER_CHO_INTRO_IMMERSEUS:
                    return _lorewalkerChoIntroImmerseus;
                case DATA_THOK_THE_BLOODTHRISTY_INTRO:
                    return _thokTheBloodthirstyIntro;
                case DATA_BLACKFUSE_INTRO:
                    return _blackfuseIntro;
                case DATA_GARROSH_HELLSCREAM_INTRO:
                    return _garroshHellscreamIntro;
                case DATA_ZEAL:
                    return _zealDied;
                case DATA_PRESSURE_PLATE_EVENT:
                    return _pressurePlateEvent;
                case DATA_BEACH_CAPTURED:
                    return _beachCaptured;
                case DATA_GARROSH_HELLSCREAM_ENERGY:
                    return _garroshEnergy;
                default:
                    break;
            }

            return 0;
        }

        void ProcessEvent(WorldObject* /*obj*/, uint32 eventId, WorldObject* /*invoker*/) override
        {
            if (eventId != EVENT_PRESSURE_PLATE || _pressurePlateEvent == DONE)
                return;

            _pressurePlateEvent = DONE;
            UpdatePressurePlateDoorState();
            DoCastSpellOnPlayers(SPELL_START_CORRUPTED_VALE_INTRO);
        }

        Optional<uint32> ComputeEntranceLocationForCompletedEncounters(uint32 completedEncountersMask) const override
        {
            auto isDone = [&](uint32 bossId) { return IsEncounterCompletedInMaskByBossId(completedEncountersMask, bossId); };

            if (isDone(DATA_PARAGONS_OF_THE_KLAXXI))
                return WORLD_SAFE_LOC_PRE_GARROSH;
            if (isDone(DATA_MALKOROK))
                return WORLD_SAFE_LOC_UNDERHOLD_NEXUS;
            if (isDone(DATA_GENERAL_NAZGRIM))
                return WORLD_SAFE_LOC_PRE_MALKOROK;
            if (isDone(DATA_IRON_JUGGERNAUT))
                return WORLD_SAFE_LOC_PRE_DARK_SHAMAN;
            if (isDone(DATA_SHA_OF_PRIDE))
                return WORLD_SAFE_LOC_PRE_GALAKRAS;
            if (isDone(DATA_NORUSHEN) || (isDone(DATA_FALLEN_PROTECTORS) && _zealDied == DONE))
                return WORLD_SAFE_LOC_PRE_SHA;
            if (isDone(DATA_IMMERSEUS))
                return WORLD_SAFE_LOC_PRE_GOLDEN_LOTUS;

            return { };
        }

        void AfterDataLoad() override
        {
            if (_lorewalkerChoIntro != DONE)
                _lorewalkerChoIntro.LoadValue(NOT_STARTED);
            if (_lorewalkerChoIntroImmerseus != DONE)
                _lorewalkerChoIntroImmerseus.LoadValue(NOT_STARTED);
            if (_zealDied != DONE)
                _zealDied.LoadValue(NOT_STARTED);
            if (_pressurePlateEvent != DONE)
                _pressurePlateEvent.LoadValue(NOT_STARTED);
            if (_thokTheBloodthirstyIntro != DONE)
                _thokTheBloodthirstyIntro.LoadValue(NOT_STARTED);
            if (_blackfuseIntro != DONE)
                _blackfuseIntro.LoadValue(NOT_STARTED);

            UpdateEntranceLocation();

            // Jaina, Lor'themar and their portals to Orgrimmar are summons: bring them back after a restart
            if (GetBossState(DATA_SHA_OF_PRIDE) == DONE)
                _events.ScheduleEvent(EVENT_SPAWN_NPC_SHA_OF_PRIDE, 5s);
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
                    case EVENT_SPAWN_NPC_SHA_OF_PRIDE:
                        SpawnNpcAfterShaOfPride();
                        break;
                    case EVENT_FIRST_GALAKRAS_INTRO:
                        FirstGalakrasIntro();
                        break;
                    case EVENT_SECOND_GALAKRAS_INTRO:
                        SecondGalakrasIntro();
                        break;
                    case EVENT_START_GALAKRAS:
                        if (IsGalakrasStartedOrDone())
                            break;

                        DoCreatureAction(DATA_GALAKRAS, ACTION_START_GALAKRAS);
                        DoCreatureAction(DATA_WARLORD_ZAELA, ACTION_START_GALAKRAS);
                        break;
                    case EVENT_RESUME_THOK_INTRO:
                        DoCreatureAction(DATA_THOK_THE_BLOODTHIRSTY, ACTION_THOK_THE_BLOODTHIRSTY_INTRO);
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        bool IsAllianceInstance() const
        {
            return instance->GetTeamInInstance() == ALLIANCE;
        }

        bool IsGalakrasStartedOrDone() const
        {
            EncounterState state = GetBossState(DATA_GALAKRAS);
            return state == IN_PROGRESS || state == DONE;
        }

        void DoCreatureAction(uint32 type, int32 action)
        {
            if (Creature* creature = GetCreature(type))
                if (creature->IsAIEnabled())
                    creature->AI()->DoAction(action);
        }

        // The faction leaders at the Galakras event depend on the faction of the raid
        void DoGalakrasFactionLeadersAction(int32 action)
        {
            if (IsAllianceInstance())
            {
                DoCreatureAction(DATA_JAINA_GALAKRAS, action);
                DoCreatureAction(DATA_VARIAN_GALAKRAS, action);
            }
            else
            {
                DoCreatureAction(DATA_LORTHEMAR_GALAKRAS, action);
                DoCreatureAction(DATA_SYLVANAS_GALAKRAS, action);
                DoCreatureAction(DATA_AETHAS_GALAKRAS, action);
            }
        }

        bool IsPressurePlateDoorOpen() const
        {
            return _pressurePlateEvent == DONE || (!_pressurePlateUsable && GetBossState(DATA_IMMERSEUS) == DONE);
        }

        void UpdateZealDoorState(GameObject* door = nullptr)
        {
            if (!door)
                door = GetGameObject(DATA_MYSTERIOUS_ORNATE_DOOR);

            if (door)
                door->SetGoState(_zealDied == DONE ? GO_STATE_ACTIVE : GO_STATE_READY);
        }

        void UpdatePressurePlateDoorState(GameObject* door = nullptr)
        {
            if (!door)
                door = GetGameObject(DATA_PRESSURE_PLATE_DOOR);

            if (!door)
                return;

            bool open = IsPressurePlateDoorOpen();
            door->SetGoState(open ? GO_STATE_ACTIVE : GO_STATE_READY);

            if (open)
                if (Creature* plate = GetCreature(DATA_PRESSURE_PLATE_NPC))
                    plate->RemoveAurasDueToSpell(SPELL_PRESSURE_PLATE);
        }

        void UpdateEntranceLocation()
        {
            uint32 location = 0;
            if (GetBossState(DATA_PARAGONS_OF_THE_KLAXXI) == DONE)
                location = WORLD_SAFE_LOC_PRE_GARROSH;
            else if (GetBossState(DATA_MALKOROK) == DONE)
                location = WORLD_SAFE_LOC_UNDERHOLD_NEXUS;
            else if (GetBossState(DATA_GENERAL_NAZGRIM) == DONE)
                location = WORLD_SAFE_LOC_PRE_MALKOROK;
            else if (GetBossState(DATA_IRON_JUGGERNAUT) == DONE)
                location = WORLD_SAFE_LOC_PRE_DARK_SHAMAN;
            else if (GetBossState(DATA_SHA_OF_PRIDE) == DONE)
                location = WORLD_SAFE_LOC_PRE_GALAKRAS;
            else if (GetBossState(DATA_NORUSHEN) == DONE || (GetBossState(DATA_FALLEN_PROTECTORS) == DONE && _zealDied == DONE))
                location = WORLD_SAFE_LOC_PRE_SHA;
            else if (GetBossState(DATA_IMMERSEUS) == DONE)
                location = WORLD_SAFE_LOC_PRE_GOLDEN_LOTUS;

            if (location && location != GetEntranceLocation())
                SetEntranceLocation(location);
        }

        void SpawnNpcAfterShaOfPride()
        {
            if (_shaOfPrideNpcsSpawned)
                return;

            _shaOfPrideNpcsSpawned = true;

            if (Creature* jaina = instance->SummonCreature(NPC_JAINA_PROUDMOORE_1, NpcAfterShaOfPridePos[0]))
                if (jaina->IsAIEnabled())
                    jaina->AI()->DoAction(ACTION_SHA_OF_PRIDE_JAINA);

            if (Creature* lorthemar = instance->SummonCreature(NPC_LORTHEMAR_THERON_1, NpcAfterShaOfPridePos[1]))
                if (lorthemar->IsAIEnabled())
                    lorthemar->AI()->DoAction(ACTION_SHA_OF_PRIDE_LORTHEMAR);

            if (Creature* gorehowl = instance->SummonCreature(WORLD_TRIGGER, NpcAfterShaOfPridePos[2]))
                gorehowl->AddAura(SPELL_GOREHOWL, gorehowl);
        }

        void FirstGalakrasIntro()
        {
            if (_firstGalakrasIntroDone)
                return;

            _firstGalakrasIntroDone = true;
            instance->LoadGrid(1391.88f, -4770.86f);
            DoGalakrasFactionLeadersAction(ACTION_FIRST_INTRO_GALAKRAS);
            DoCreatureAction(DATA_WARLORD_ZAELA, ACTION_FIRST_INTRO_GALAKRAS);
        }

        void ProcessCannonDestroyed()
        {
            if (_destroyedCannonsCount >= MAX_KORKRON_CANNONS)
                return;

            if (++_destroyedCannonsCount >= MAX_KORKRON_CANNONS && !_secondGalakrasIntroDone)
                _events.ScheduleEvent(EVENT_SECOND_GALAKRAS_INTRO, 8s);
        }

        void SecondGalakrasIntro()
        {
            if (_secondGalakrasIntroDone)
                return;

            _secondGalakrasIntroDone = true;

            // Grids of the faction leaders at the docks
            instance->LoadGrid(1360.0f, -5404.0f);
            instance->LoadGrid(1756.0f, -5258.0f);
            // Galakras' grid: Warlord Zaela is his passenger and only exists while he is loaded
            instance->LoadGrid(1391.88f, -4770.86f);

            DoGalakrasFactionLeadersAction(ACTION_SECOND_INTRO_GALAKRAS);
            DoCreatureAction(DATA_WARLORD_ZAELA, ACTION_SECOND_INTRO_GALAKRAS);
        }

        void UpdateThokTheBloodthirstyIntro()
        {
            if (_thokTheBloodthirstyIntro == DONE || _enragedMushanBeast != DONE || _starvedYetti != DONE)
                return;

            _thokTheBloodthirstyIntro = DONE;
            DoCreatureAction(DATA_THOK_THE_BLOODTHIRSTY, ACTION_THOK_THE_BLOODTHIRSTY_INTRO);
        }

        void PlayBlackfuseIntroScene()
        {
            uint32 scenePackageId = IsAllianceInstance() ? SCENE_PACKAGE_SIEGECRAFTER_INTRO_ALLIANCE : SCENE_PACKAGE_SIEGECRAFTER_INTRO_HORDE;
            instance->DoOnPlayers([scenePackageId](Player* player)
            {
                player->GetSceneMgr().PlaySceneByPackageId(scenePackageId, SceneFlag::None);
            });
        }

        EventMap _events;

        PersistentInstanceScriptValue<uint32> _lorewalkerChoIntro;
        PersistentInstanceScriptValue<uint32> _lorewalkerChoIntroImmerseus;
        PersistentInstanceScriptValue<uint32> _zealDied;
        PersistentInstanceScriptValue<uint32> _pressurePlateEvent;
        PersistentInstanceScriptValue<uint32> _thokTheBloodthirstyIntro;
        PersistentInstanceScriptValue<uint32> _blackfuseIntro;

        bool _pressurePlateUsable;
        bool _shaOfPrideNpcsSpawned = false;
        uint32 _beachCaptured;
        bool _firstGalakrasIntroDone;
        bool _firstGalakrasIntroScheduled = false;
        bool _secondGalakrasIntroDone;
        uint32 _destroyedCannonsCount;
        uint32 _enragedMushanBeast;
        uint32 _starvedYetti;
        uint32 _garroshHellscreamIntro;
        uint32 _garroshEnergy;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_siege_of_orgrimmar_InstanceMapScript(map);
    }
};

void AddSC_instance_siege_of_orgrimmar()
{
    new instance_siege_of_orgrimmar();
}
