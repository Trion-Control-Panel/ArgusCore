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
#include "dragon_soul.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"

enum DSInstanceSpells
{
    SPELL_TWILIGHT_SHIFT                        = 106368,
    SPELL_HEROIC_WILL_AOE                       = 105554,
    SPELL_HEROIC_WILL                           = 106108,
    SPELL_LAST_DEFENDER_OF_AZEROTH_DRUID        = 106224,
    SPELL_LAST_DEFENDER_OF_AZEROTH_PALADIN      = 106226,
    SPELL_LAST_DEFENDER_OF_AZEROTH_DK           = 106227,
    SPELL_LAST_DEFENDER_OF_AZEROTH_WARRIOR      = 106080,
    SPELL_LAST_DEFENDER_OF_AZEROTH_MONK         = 129873,
    SPELL_GIFT_OF_LIFE_AURA                     = 105896,
    SPELL_ESSENCE_OF_DREAMS_AURA                = 105900,
    SPELL_SOURCE_OF_MAGIC_AURA                  = 105903,
    SPELL_TIMELOOP                              = 105984,
    SPELL_YSERA_PRESENCE                        = 106456,
    SPELL_YSERA_PRESENCE_AURA                   = 106457,
    SPELL_THE_DREAMER                           = 106463,
    SPELL_ENTER_THE_DREAM                       = 106464,
    SPELL_DREAM                                 = 106466
};

ObjectData const creatureData[] =
{
    { NPC_MORCHOK,              BOSS_MORCHOK                },
    { NPC_ZONOZZ,               BOSS_WARLORD_ZONOZZ         },
    { NPC_YORSAHJ,              BOSS_YORSAHJ_THE_UNSLEEPING },
    { NPC_HAGARA,               BOSS_HAGARA_THE_STORMBINDER },
    { NPC_ULTRAXION,            BOSS_ULTRAXION              },
    { NPC_BLACKHORN,            BOSS_WARMASTER_BLACKHORN    },
    { NPC_SPINE_OF_DEATHWING,   BOSS_SPINE_OF_DEATHWING     },
    { NPC_DEATHWING,            DATA_DEATHWING              },
    { NPC_KOHCROM,              DATA_KOHCROM                },
    { NPC_ALEXSTRASZA_DRAGON,   DATA_ALEXSTRASZA_DRAGON     },
    { NPC_NOZDORMU_DRAGON,      DATA_NOZDORMU_DRAGON        },
    { NPC_YSERA_DRAGON,         DATA_YSERA_DRAGON           },
    { NPC_KALECGOS_DRAGON,      DATA_KALECGOS_DRAGON        },
    { NPC_THRALL_2,             DATA_THRALL_MAELSTROM       },
    { NPC_TRAVEL_TO_DECK,       DATA_TRAVEL_TO_DECK         },
    { NPC_TRAVEL_TO_MAELSTORM,  DATA_TRAVEL_TO_MAELSTROM    },
    { 0,                        0                           } // END
};

ObjectData const gameObjectData[] =
{
    { GO_ALLIANCE_SHIP,             DATA_ALLIANCE_SHIP  },
    { GO_DEATHWING_BACK_PLATE_1,    DATA_BACK_PLATE_1   },
    { GO_DEATHWING_BACK_PLATE_2,    DATA_BACK_PLATE_2   },
    { GO_DEATHWING_BACK_PLATE_3,    DATA_BACK_PLATE_3   },
    { 0,                            0                   } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_MORCHOK,                 {{ 1292 }}  },
    { BOSS_WARLORD_ZONOZZ,          {{ 1294 }}  },
    { BOSS_YORSAHJ_THE_UNSLEEPING,  {{ 1295 }}  },
    { BOSS_HAGARA_THE_STORMBINDER,  {{ 1296 }}  },
    { BOSS_ULTRAXION,               {{ 1297 }}  },
    { BOSS_WARMASTER_BLACKHORN,     {{ 1298 }}  },
    { BOSS_SPINE_OF_DEATHWING,      {{ 1291 }}  },
    { BOSS_MADNESS_OF_DEATHWING,    {{ 1299 }}  }
};

void DSTeleportAllPlayers(Map* map, Position const& pos)
{
    for (MapReference const& ref : map->GetPlayers())
        if (Player* player = ref.GetSource())
            if (player->IsAlive() && !player->IsBeingTeleported())
                player->NearTeleportTo(pos);
}

class instance_dragon_soul : public InstanceMapScript
{
public:
    instance_dragon_soul() : InstanceMapScript(DSScriptName, 967) { }

    struct instance_dragon_soul_InstanceMapScript : public InstanceScript
    {
        instance_dragon_soul_InstanceMapScript(InstanceMap* map) : InstanceScript(map),
            _hagaraEvent(*this, "HagaraTrashDone", 0), _heroicFailed(*this, "HeroicFailed", 0), _playerCheckTimer(2000), _siegeTimer(7000)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameObjectData);
            LoadDungeonEncounterData(encounters);
        }

        void OnPlayerEnter(Player* player) override
        {
            player->RemoveAurasDueToSpell(SPELL_DREAM);
            RemoveEncounterAuras();
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            // the Skyfire and Spine encounters summon their own units; the sniffed copies in the world dump would
            // otherwise stand around before the event and survive a reset
            if (!creature->IsSummon() && IsEncounterSummonEntry(creature->GetEntry()))
            {
                creature->DespawnOrUnsummon(0s, 7_days);
                return;
            }

            switch (creature->GetEntry())
            {
                case NPC_SKY_CAPTAIN_SWAYZE:
                case NPC_KAANU_REEVS:
                    // the ones on Wyrmrest Summit only show up once Ultraxion is defeated
                    if (creature->GetPositionZ() > 200.0f)
                    {
                        AddObject(creature, creature->GetEntry() == NPC_SKY_CAPTAIN_SWAYZE ? DATA_SKY_CAPTAIN_SWAYZE : DATA_KAANU_REEVS, true);
                        creature->SetVisible(GetBossState(BOSS_ULTRAXION) == DONE);
                    }
                    break;
                case NPC_TRAVEL_TO_DECK:
                    creature->SetVisible(GetBossState(BOSS_WARMASTER_BLACKHORN) == DONE);
                    _teleporterGUIDs.push_back(creature->GetGUID());
                    break;
                case NPC_TRAVEL_TO_MAELSTORM:
                    creature->SetVisible(GetBossState(BOSS_SPINE_OF_DEATHWING) == DONE);
                    _teleporterGUIDs.push_back(creature->GetGUID());
                    break;
                case NPC_TRAVEL_TO_WYRMREST_TEMPLE:
                case NPC_TRAVEL_TO_EYE_OF_ETERNITY:
                case NPC_TRAVEL_TO_WYRMREST_BASE:
                case NPC_TRAVEL_TO_WYRMREST_SUMMIT:
                    _teleporterGUIDs.push_back(creature->GetGUID());
                    UpdateTeleporterVisual(creature, IsEncounterInProgress());
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            if (go->GetEntry() == GO_ALLIANCE_SHIP && GetBossState(BOSS_ULTRAXION) == DONE)
                go->RemoveFlag(GO_FLAG_DESTROYED);

            // every difficulty's loot chest is spawned for every difficulty: keep only this difficulty's one,
            // and only make it lootable once its encounter is defeated
            uint32 bossId = 0;
            uint32 lootEntry = 0;
            switch (go->GetEntry())
            {
                case GO_GREATER_CACHE_OF_THE_ASPECTS_10N:
                case GO_GREATER_CACHE_OF_THE_ASPECTS_25N:
                case GO_GREATER_CACHE_OF_THE_ASPECTS_10H:
                case GO_GREATER_CACHE_OF_THE_ASPECTS_25H:
                    bossId = BOSS_SPINE_OF_DEATHWING;
                    lootEntry = GetLootChestEntry(GO_GREATER_CACHE_OF_THE_ASPECTS_10N);
                    break;
                case GO_ELEMENTIUM_FRAGMENT_10N:
                case GO_ELEMENTIUM_FRAGMENT_25N:
                case GO_ELEMENTIUM_FRAGMENT_10H:
                case GO_ELEMENTIUM_FRAGMENT_25H:
                    bossId = BOSS_MADNESS_OF_DEATHWING;
                    lootEntry = GetLootChestEntry(GO_ELEMENTIUM_FRAGMENT_10N);
                    break;
                default:
                    return;
            }

            if (go->GetEntry() != lootEntry)
            {
                go->DespawnOrUnsummon(0ms, 7_days);
                return;
            }

            _lootChestGUIDs.push_back(go->GetGUID());
            if (GetBossState(bossId) == DONE)
                go->RemoveFlag(GO_FLAG_NOT_SELECTABLE);
            else
                go->SetFlag(GO_FLAG_NOT_SELECTABLE);
        }

        void SetData(uint32 type, uint32 data) override
        {
            if (type == DATA_HAGARA_EVENT)
                _hagaraEvent = data;
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_HAGARA_EVENT:
                    return _hagaraEvent;
                case DATA_ALL_HEROIC:
                    return _heroicFailed ? 0 : 1;
                default:
                    break;
            }
            return 0;
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            switch (type)
            {
                case BOSS_WARMASTER_BLACKHORN:
                    if (Creature* deck = GetCreature(DATA_TRAVEL_TO_DECK))
                        deck->SetVisible(state == DONE);
                    break;
                case BOSS_SPINE_OF_DEATHWING:
                    if (Creature* maelstrom = GetCreature(DATA_TRAVEL_TO_MAELSTROM))
                        maelstrom->SetVisible(state == DONE);
                    break;
                default:
                    break;
            }

            if (state == DONE && (type == BOSS_SPINE_OF_DEATHWING || type == BOSS_MADNESS_OF_DEATHWING))
                for (ObjectGuid const& guid : _lootChestGUIDs)
                    if (GameObject* chest = instance->GetGameObject(guid))
                        if ((type == BOSS_SPINE_OF_DEATHWING) == IsSpineChest(chest->GetEntry()))
                            chest->RemoveFlag(GO_FLAG_NOT_SELECTABLE);

            if (state == DONE && !instance->IsHeroic())
                _heroicFailed = 1;

            // teleporters are disabled while an encounter is in progress
            for (ObjectGuid const& guid : _teleporterGUIDs)
                if (Creature* teleporter = instance->GetCreature(guid))
                    UpdateTeleporterVisual(teleporter, state == IN_PROGRESS);

            return true;
        }

        void Update(uint32 diff) override
        {
            if (_playerCheckTimer <= diff)
            {
                _playerCheckTimer = 2000;
                CheckPlayers();
            }
            else
                _playerCheckTimer -= diff;

            // before Morchok is engaged he keeps hurling rocks at Wyrmrest Temple
            if (_siegeTimer <= diff)
            {
                _siegeTimer = 7000;
                if (GetBossState(BOSS_MORCHOK) == NOT_STARTED && !instance->GetPlayers().empty())
                    ThrowSiegeRock();
            }
            else
                _siegeTimer -= diff;
        }

    private:
        static bool IsEncounterSummonEntry(uint32 entry)
        {
            switch (entry)
            {
                // Warmaster Blackhorn
                case NPC_BLACKHORN:
                case NPC_GORIONA:
                case NPC_SKYFIRE:
                case NPC_TWILIGHT_ASSAULT_DRAKE_1:
                case NPC_TWILIGHT_ASSAULT_DRAKE_2:
                case NPC_TWILIGHT_ELITE_DREADBLADE:
                case NPC_TWILIGHT_ELITE_SLAYER:
                case NPC_TWILIGHT_INFILTRATOR:
                case NPC_TWILIGHT_SAPPER:
                case NPC_TWILIGHT_FLAMES:
                case NPC_MASSIVE_EXPLOSION:
                // Spine of Deathwing
                case NPC_SPINE_OF_DEATHWING:
                case NPC_SPINE_SPAWNER:
                case NPC_SPINE_CORRUPTED_BLOOD:
                case NPC_SPINE_HIDEOUS_AMALGAMATION:
                case NPC_SPINE_CORRUPTION:
                case NPC_SPINE_BURNING_TENDONS_LEFT:
                case NPC_SPINE_BURNING_TENDONS_RIGHT:
                    return true;
                default:
                    return false;
            }
        }

        static bool IsSpineChest(uint32 entry)
        {
            return entry >= GO_GREATER_CACHE_OF_THE_ASPECTS_10N && entry <= GO_GREATER_CACHE_OF_THE_ASPECTS_25H;
        }

        // the chests are ordered 10 normal, 25 normal, 10 heroic, 25 heroic; LFR has none
        uint32 GetLootChestEntry(uint32 firstEntry) const
        {
            switch (instance->GetDifficultyID())
            {
                case DIFFICULTY_10_N:
                    return firstEntry;
                case DIFFICULTY_25_N:
                    return firstEntry + 1;
                case DIFFICULTY_10_HC:
                    return firstEntry + 2;
                case DIFFICULTY_25_HC:
                    return firstEntry + 3;
                default:
                    return 0;
            }
        }

        static void UpdateTeleporterVisual(Creature* teleporter, bool disabled)
        {
            teleporter->RemoveAurasDueToSpell(disabled ? SPELL_TELEPORT_VISUAL_ACTIVE : SPELL_TELEPORT_VISUAL_DISABLED);
            teleporter->CastSpell(teleporter, disabled ? SPELL_TELEPORT_VISUAL_DISABLED : SPELL_TELEPORT_VISUAL_ACTIVE, true);
        }

        void ThrowSiegeRock()
        {
            Creature* morchok = GetCreature(BOSS_MORCHOK);
            if (!morchok || !morchok->IsAlive() || morchok->IsInCombat())
                return;

            morchok->CastSpell(morchok, SPELL_MORCHOK_SIEGE_MISSILE_1, true);

            std::list<Creature*> targets;
            morchok->GetCreatureListWithEntryInGrid(targets, NPC_TARGET_DUMMY, 200.0f);
            targets.remove_if([morchok](Creature* target) { return !morchok->IsWithinLOSInMap(target); });
            if (!targets.empty())
                morchok->CastSpell(Trinity::Containers::SelectRandomContainerElement(targets), SPELL_MORCHOK_SIEGE_MISSILE_2, true);
        }

        // players falling off the platforms are put back where the fight happens
        void CheckPlayers()
        {
            for (MapReference const& ref : instance->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (!player || player->IsBeingTeleported())
                    continue;

                if (GetBossState(BOSS_MORCHOK) != DONE && player->GetPositionZ() < 50.0f && player->GetExactDist2d(DSMorchokPos) < 300.0f)
                    player->NearTeleportTo(DSMorchokPos);
                else if (GetBossState(BOSS_ULTRAXION) == IN_PROGRESS && player->GetPositionZ() < 310.0f)
                    player->NearTeleportTo(-1761.76f, -2388.99f, 341.59f, 0.0f);
                else if (GetBossState(BOSS_MORCHOK) == DONE && GetBossState(BOSS_WARLORD_ZONOZZ) != DONE && player->GetPositionZ() < -250.0f
                    && player->GetExactDist2d(DSTeleportPos[2]) < 300.0f)
                    player->NearTeleportTo(-1769.329956f, -1916.869995f, -226.28f, 0.0f);

                if (GetBossState(BOSS_MADNESS_OF_DEATHWING) != IN_PROGRESS)
                    player->RemoveAurasDueToSpell(SPELL_DREAM);
            }
        }

        void RemoveEncounterAuras()
        {
            if (GetBossState(BOSS_ULTRAXION) != IN_PROGRESS)
            {
                for (uint32 spellId : { SPELL_TWILIGHT_SHIFT, SPELL_HEROIC_WILL_AOE, SPELL_HEROIC_WILL, SPELL_GIFT_OF_LIFE_AURA,
                    SPELL_ESSENCE_OF_DREAMS_AURA, SPELL_SOURCE_OF_MAGIC_AURA, SPELL_TIMELOOP, SPELL_LAST_DEFENDER_OF_AZEROTH_DK,
                    SPELL_LAST_DEFENDER_OF_AZEROTH_PALADIN, SPELL_LAST_DEFENDER_OF_AZEROTH_DRUID, SPELL_LAST_DEFENDER_OF_AZEROTH_WARRIOR,
                    SPELL_LAST_DEFENDER_OF_AZEROTH_MONK })
                    DoRemoveAurasDueToSpellOnPlayers(spellId);
            }

            if (GetBossState(BOSS_MADNESS_OF_DEATHWING) != IN_PROGRESS)
            {
                for (uint32 spellId : { SPELL_YSERA_PRESENCE, SPELL_YSERA_PRESENCE_AURA, SPELL_THE_DREAMER, SPELL_ENTER_THE_DREAM })
                    DoRemoveAurasDueToSpellOnPlayers(spellId);
            }
        }

        PersistentInstanceScriptValue<uint32> _hagaraEvent;
        PersistentInstanceScriptValue<uint32> _heroicFailed;
        GuidVector _teleporterGUIDs;
        GuidVector _lootChestGUIDs;
        uint32 _playerCheckTimer;
        uint32 _siegeTimer;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_dragon_soul_InstanceMapScript(map);
    }
};

void AddSC_instance_dragon_soul()
{
    new instance_dragon_soul();
}
