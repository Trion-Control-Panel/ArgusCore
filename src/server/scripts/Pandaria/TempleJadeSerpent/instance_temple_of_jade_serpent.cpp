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
#include "temple_of_jade_serpent.h"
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
    { NPC_WISE_MARI,                BOSS_WISE_MARI              },
    { NPC_LOREWALKER_STONESTEP,     BOSS_LOREWALKER_STONESTEP   },
    { NPC_LIU_FLAMEHEART,           BOSS_LIU_FLAMEHEART         },
    { NPC_SHA_OF_DOUBT,             BOSS_SHA_OF_DOUBT           },
    { NPC_CORRUPTED_SCROLL,         DATA_CORRUPTED_SCROLL       },
    { NPC_ZAO_SUNSEEKER,            DATA_ZAO_SUNSEEKER          },
    { 0,                            0                           } // END
};

DoorData const doorData[] =
{
    { GO_WISE_MARI_EXIT_DOOR,   BOSS_WISE_MARI,             EncounterDoorBehavior::OpenWhenDone },
    { GO_LOREWALKER_EXIT_DOOR,  BOSS_LOREWALKER_STONESTEP,  EncounterDoorBehavior::OpenWhenDone },
    { GO_SHA_OF_DOUBT_DOOR,     BOSS_LIU_FLAMEHEART,        EncounterDoorBehavior::OpenWhenDone },
    { 0,                        0,                          EncounterDoorBehavior::OpenWhenDone } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_WISE_MARI,               {{ 1418 }} },
    { BOSS_LOREWALKER_STONESTEP,    {{ 1417 }} },
    { BOSS_LIU_FLAMEHEART,          {{ 1416 }} },
    { BOSS_SHA_OF_DOUBT,            {{ 1439 }} }
};

enum TJSInstanceSpells
{
    // Lorewalker Stonestep: decoration of the sanctum
    SPELL_SHA_CORRUPTION        = 107034,
    SPELL_SHA_CORRUPTION_JUGGLER = 120000,
    SPELL_HAUNTING_GAZE_AURA    = 114650,
    SPELL_SINGING_SONGBIRD      = 114789,
    SPELL_WATER_BUBBLE_FISH     = 114549,
    SPELL_JUGGLER_JIANG         = 114745,
    SPELL_JUGGLER_XIANG         = 114718,
    SPELL_BLUSTERING_VORTEX     = 67422,

    // Corrupted Scroll
    SPELL_FLOOR_SCROLL          = 107350,
    SPELL_JADE_ENERGY           = 111452,
    SPELL_GROW_LOW              = 104921,
    SPELL_SHA_BURNING           = 111588,
    SPELL_SHA_EXPLOSION         = 111579,
    SPELL_DEATH                 = 98391,
    SPELL_DRAW_SHA_SCALE        = 111393,
    SPELL_DRAW_SHA_JUMP         = 111431,

    // End of the Lorewalker Stonestep encounter
    SPELL_LOREWALKERS_ALACRITY  = 122714
};

enum TJSInstanceCreatures
{
    // Story figures and trash of the sanctum that the scroll draws in
    NPC_WISE_DRAGON             = 59149,
    NPC_WELL                    = 56882,
    NPC_STRIFE_FIGURE           = 56871,
    NPC_OSONG                   = 56872,
    NPC_HEROINE                 = 56873,
    NPC_MOON                    = 56874,
    NPC_THE_GOLDEN_BEETLE       = 59545,
    NPC_THE_CRYBABY_HOZEN       = 59552,
    NPC_THE_NODDING_TIGER       = 59544,
    NPC_HAUNTING_SHA_TRASH      = 59555,
    NPC_THE_SONGBIRD_QUEEN      = 59553,
    NPC_THE_TALKING_FISH        = 59546,
    NPC_JIANG                   = 59547,
    NPC_XIANG                   = 65317
};

enum TJSInstanceMisc
{
    AREA_LIU_FLAMEHEART_COURTYARD   = 6119,
    MINIONS_OF_DOUBT_TO_KILL        = 3,
    SUN_COUNT                       = 5,
    LOREWALKER_WIPE_CHECK_TIMER     = 3000
};

Position const SunPositions[SUN_COUNT] =
{
    { 830.067f, -2466.660f, 179.240f, 1.239f },
    { 836.632f, -2467.159f, 178.139f, 1.239f },
    { 839.659f, -2469.159f, 182.496f, 1.239f },
    { 845.263f, -2469.179f, 178.209f, 1.239f },
    { 850.361f, -2474.320f, 178.196f, 1.239f }
};

float const SunTriggerZ = 176.320f;
Position const ZaoSunseekerSpawnPos = { 846.877f, -2449.110f, 175.044f, 4.450f };
Position const StrifeSpawnPos       = { 847.530f, -2469.184f, 174.960f, 1.525f };
Position const PerilSpawnPos        = { 836.906f, -2465.859f, 174.960f, 1.014f };

class instance_temple_of_jade_serpent : public InstanceMapScript
{
public:
    instance_temple_of_jade_serpent() : InstanceMapScript(TJSScriptName, 960) { }

    struct instance_temple_of_jade_serpent_InstanceMapScript : public InstanceScript
    {
        instance_temple_of_jade_serpent_InstanceMapScript(InstanceMap* map) : InstanceScript(map),
            _minionsOfDoubtDead(*this, "MinionsOfDoubtDead", 0)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, nullptr);
            LoadDoorData(doorData);
            LoadDungeonEncounterData(encounters);

            _sunsDefeated = 0;
            _lorewalkerTrial = false;
            _wipeCheckTimer = LOREWALKER_WIPE_CHECK_TIMER;
        }

        uint32 GetCreatureEntry(ObjectGuid::LowType /*spawnId*/, CreatureData const* data) override
        {
            // Liu Flameheart is summoned once her three Minions of Doubt are dead; a static copy would
            // stand in the courtyard from the start.
            if (data->id == NPC_LIU_FLAMEHEART)
                return 0;

            return data->id;
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_WISE_DRAGON:
                case NPC_WELL:
                case NPC_STRIFE_FIGURE:
                case NPC_OSONG:
                case NPC_HEROINE:
                case NPC_MOON:
                case NPC_THE_GOLDEN_BEETLE:
                case NPC_THE_CRYBABY_HOZEN:
                case NPC_THE_NODDING_TIGER:
                    creature->CastSpell(creature, SPELL_SHA_CORRUPTION, true);
                    _corruptedFigures.push_back(creature->GetGUID());
                    break;
                case NPC_HAUNTING_SHA_TRASH:
                    creature->CastSpell(creature, SPELL_SHA_CORRUPTION, true);
                    creature->CastSpell(creature, SPELL_HAUNTING_GAZE_AURA, true);
                    _corruptedFigures.push_back(creature->GetGUID());
                    break;
                case NPC_THE_SONGBIRD_QUEEN:
                    creature->CastSpell(creature, SPELL_SHA_CORRUPTION, true);
                    creature->CastSpell(creature, SPELL_SINGING_SONGBIRD, true);
                    _corruptedFigures.push_back(creature->GetGUID());
                    break;
                case NPC_THE_TALKING_FISH:
                    creature->CastSpell(creature, SPELL_SHA_CORRUPTION, true);
                    creature->CastSpell(creature, SPELL_WATER_BUBBLE_FISH, true);
                    _corruptedFigures.push_back(creature->GetGUID());
                    break;
                case NPC_JIANG:
                    creature->CastSpell(creature, SPELL_SHA_CORRUPTION_JUGGLER, true);
                    creature->CastSpell(creature, SPELL_JUGGLER_JIANG, true);
                    _corruptedFigures.push_back(creature->GetGUID());
                    break;
                case NPC_XIANG:
                    creature->CastSpell(creature, SPELL_SHA_CORRUPTION_JUGGLER, true);
                    creature->CastSpell(creature, SPELL_JUGGLER_XIANG, true);
                    _corruptedFigures.push_back(creature->GetGUID());
                    break;
                case NPC_SWIRLING_SUNFIRE:
                    creature->SetReactState(REACT_PASSIVE);
                    _swirlingSunfires.push_back(creature->GetGUID());
                    break;
                case NPC_CORRUPTED_SCROLL:
                    if (GetBossState(BOSS_LOREWALKER_STONESTEP) != DONE)
                        PrepareScroll(creature);
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            InstanceScript::OnGameObjectCreate(go);

            if (go->GetEntry() == GO_COURTYARD_DOOR)
            {
                _courtyardDoorGUID = go->GetGUID();
                UpdateCourtyardDoor();
            }
        }

        void OnPlayerEnter(Player* /*player*/) override
        {
            // After a restart the summoned Liu Flameheart is gone while her minions stay dead
            SummonLiuFlameheartIfNeeded();
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            switch (type)
            {
                case BOSS_WISE_MARI:
                case BOSS_LOREWALKER_STONESTEP:
                    if (state == DONE)
                        UpdateCourtyardDoor();
                    break;
                default:
                    break;
            }

            return true;
        }

        void OnUnitDeath(Unit* unit) override
        {
            Creature* creature = unit->ToCreature();
            if (!creature)
                return;

            switch (creature->GetEntry())
            {
                case NPC_MINION_OF_DOUBT:
                    if (creature->GetAreaId() == AREA_LIU_FLAMEHEART_COURTYARD && _minionsOfDoubtDead < MINIONS_OF_DOUBT_TO_KILL)
                    {
                        _minionsOfDoubtDead = _minionsOfDoubtDead + 1;
                        SummonLiuFlameheartIfNeeded();
                    }
                    break;
                case NPC_CORRUPTED_SCROLL:
                    StartLorewalkerEvent(creature);
                    break;
                case NPC_SUN:
                    OnSunDefeated(creature);
                    break;
                case NPC_ZAO_SUNSEEKER:
                    CompleteLorewalkerEvent();
                    break;
                case NPC_STRIFE:
                case NPC_PERIL:
                    if (_lorewalkerTrial && IsTrialDefeated())
                        CompleteLorewalkerEvent();
                    break;
                default:
                    break;
            }
        }

        void Update(uint32 diff) override
        {
            if (GetBossState(BOSS_LOREWALKER_STONESTEP) != IN_PROGRESS)
                return;

            if (_wipeCheckTimer <= diff)
            {
                _wipeCheckTimer = LOREWALKER_WIPE_CHECK_TIMER;
                if (!HasAlivePlayer())
                    ResetLorewalkerEvent();
            }
            else
                _wipeCheckTimer -= diff;
        }

    private:
        void PrepareScroll(Creature* scroll)
        {
            scroll->CastSpell(scroll, SPELL_FLOOR_SCROLL, true);
            scroll->CastSpell(scroll, SPELL_JADE_ENERGY, true);
            scroll->CastSpell(scroll, SPELL_GROW_LOW, true);
        }

        void UpdateCourtyardDoor()
        {
            // The courtyard of Liu Flameheart opens once both the Fountain and the Scrollkeeper's Sanctum are cleared
            if (GameObject* door = instance->GetGameObject(_courtyardDoorGUID))
            {
                bool open = GetBossState(BOSS_WISE_MARI) == DONE && GetBossState(BOSS_LOREWALKER_STONESTEP) == DONE;
                door->SetGoState(open ? GO_STATE_ACTIVE : GO_STATE_READY);
            }
        }

        void SummonLiuFlameheartIfNeeded()
        {
            if (_minionsOfDoubtDead < MINIONS_OF_DOUBT_TO_KILL || GetBossState(BOSS_LIU_FLAMEHEART) == DONE)
                return;

            if (GetCreature(BOSS_LIU_FLAMEHEART))
                return;

            instance->SummonCreature(NPC_LIU_FLAMEHEART, LiuFlameheartSpawnPos);
        }

        bool HasAlivePlayer() const
        {
            bool alive = false;
            instance->DoOnPlayers([&alive](Player const* player)
            {
                if (player->IsAlive() && !player->IsGameMaster())
                    alive = true;
            });
            return alive;
        }

        bool IsTrialDefeated() const
        {
            for (ObjectGuid const& guid : _lorewalkerSummons)
                if (Creature* creature = instance->GetCreature(guid))
                    if ((creature->GetEntry() == NPC_STRIFE || creature->GetEntry() == NPC_PERIL) && creature->IsAlive())
                        return false;

            return true;
        }

        void StartLorewalkerEvent(Creature* scroll)
        {
            if (GetBossState(BOSS_LOREWALKER_STONESTEP) == DONE || GetBossState(BOSS_LOREWALKER_STONESTEP) == IN_PROGRESS)
                return;

            SetBossState(BOSS_LOREWALKER_STONESTEP, IN_PROGRESS);
            _wipeCheckTimer = LOREWALKER_WIPE_CHECK_TIMER;
            _sunsDefeated = 0;

            scroll->RemoveAurasDueToSpell(SPELL_JADE_ENERGY);
            scroll->RemoveAurasDueToSpell(SPELL_FLOOR_SCROLL);
            scroll->RemoveAurasDueToSpell(SPELL_GROW_LOW);
            scroll->CastSpell(scroll, SPELL_SHA_BURNING, true);
            scroll->CastSpell(scroll, SPELL_SHA_EXPLOSION, true);
            scroll->CastSpell(scroll, SPELL_DEATH, true);

            // The released sha pulls the corrupted story figures into itself
            for (ObjectGuid const& guid : _corruptedFigures)
            {
                Creature* figure = instance->GetCreature(guid);
                if (!figure || !figure->IsAlive())
                    continue;

                scroll->AddAura(SPELL_DRAW_SHA_SCALE, figure);
                figure->CastSpell(scroll, SPELL_DRAW_SHA_JUMP, true);
                figure->DespawnOrUnsummon(2s, Seconds(WEEK));
            }
            _corruptedFigures.clear();

            Creature* lorewalker = GetCreature(BOSS_LOREWALKER_STONESTEP);

            _lorewalkerTrial = urand(0, 1) == 1;
            if (!_lorewalkerTrial)
            {
                // The Champion of the Five Suns
                for (Position const& pos : SunPositions)
                {
                    if (TempSummon* sun = instance->SummonCreature(NPC_SUN, pos))
                        _lorewalkerSummons.push_back(sun->GetGUID());
                    if (TempSummon* trigger = instance->SummonCreature(NPC_SUN_TRIGGER, Position(pos.GetPositionX(), pos.GetPositionY(), SunTriggerZ)))
                    {
                        trigger->SetReactState(REACT_PASSIVE);
                        _lorewalkerSummons.push_back(trigger->GetGUID());
                    }
                }

                if (TempSummon* zao = instance->SummonCreature(NPC_ZAO_SUNSEEKER, ZaoSunseekerSpawnPos))
                    _lorewalkerSummons.push_back(zao->GetGUID());

                for (ObjectGuid const& guid : _swirlingSunfires)
                    if (Creature* sunfire = instance->GetCreature(guid))
                        sunfire->CastSpell(sunfire, SPELL_BLUSTERING_VORTEX, true);

                if (lorewalker && lorewalker->IsAIEnabled())
                    lorewalker->AI()->DoAction(ACTION_LOREWALKER_SUNS);
            }
            else
            {
                // The Trial of the Yaungol
                if (TempSummon* strife = instance->SummonCreature(NPC_STRIFE, StrifeSpawnPos))
                    _lorewalkerSummons.push_back(strife->GetGUID());
                if (TempSummon* peril = instance->SummonCreature(NPC_PERIL, PerilSpawnPos))
                    _lorewalkerSummons.push_back(peril->GetGUID());

                if (lorewalker && lorewalker->IsAIEnabled())
                    lorewalker->AI()->DoAction(ACTION_LOREWALKER_TRIAL);
            }
        }

        void OnSunDefeated(Creature* sun)
        {
            if (GetBossState(BOSS_LOREWALKER_STONESTEP) != IN_PROGRESS)
                return;

            // Every sun releases two haunting sha
            for (uint8 i = 0; i < 2; ++i)
                if (TempSummon* sha = instance->SummonCreature(NPC_HAUNTING_SHA, sun->GetRandomNearPosition(3.0f)))
                    _lorewalkerSummons.push_back(sha->GetGUID());

            if (++_sunsDefeated < SUN_COUNT)
                return;

            for (ObjectGuid const& guid : _swirlingSunfires)
                if (Creature* sunfire = instance->GetCreature(guid))
                    sunfire->RemoveAurasDueToSpell(SPELL_BLUSTERING_VORTEX);

            // All suns are down: the haunting sha fly into Zao and corrupt him
            for (ObjectGuid const& guid : _lorewalkerSummons)
                if (Creature* sha = instance->GetCreature(guid))
                    if (sha->GetEntry() == NPC_HAUNTING_SHA && sha->IsAlive() && sha->IsAIEnabled())
                        sha->AI()->DoAction(ACTION_HAUNTING_SHA_TO_ZAO);

            if (Creature* zao = GetCreature(DATA_ZAO_SUNSEEKER))
                if (zao->IsAIEnabled())
                    zao->AI()->DoAction(ACTION_ZAO_START);
        }

        void CompleteLorewalkerEvent()
        {
            if (GetBossState(BOSS_LOREWALKER_STONESTEP) != IN_PROGRESS)
                return;

            SetBossState(BOSS_LOREWALKER_STONESTEP, DONE);
            DoCastSpellOnPlayers(SPELL_LOREWALKERS_ALACRITY);

            for (ObjectGuid const& guid : _lorewalkerSummons)
                if (Creature* summon = instance->GetCreature(guid))
                    if (summon->IsAlive())
                        summon->DespawnOrUnsummon();
            _lorewalkerSummons.clear();
        }

        void ResetLorewalkerEvent()
        {
            for (ObjectGuid const& guid : _lorewalkerSummons)
                if (Creature* summon = instance->GetCreature(guid))
                    summon->DespawnOrUnsummon();
            _lorewalkerSummons.clear();

            for (ObjectGuid const& guid : _swirlingSunfires)
                if (Creature* sunfire = instance->GetCreature(guid))
                    sunfire->RemoveAurasDueToSpell(SPELL_BLUSTERING_VORTEX);

            _sunsDefeated = 0;
            _lorewalkerTrial = false;

            // Bring the scroll back so the event can be started again: its corpse goes away and a fresh one is summoned
            Creature* scroll = GetCreature(DATA_CORRUPTED_SCROLL);
            if (!scroll || !scroll->IsAlive())
            {
                if (scroll)
                    scroll->DespawnOrUnsummon(0s, Seconds(WEEK));
                instance->SummonCreature(NPC_CORRUPTED_SCROLL, CorruptedScrollPos);
            }

            if (Creature* lorewalker = GetCreature(BOSS_LOREWALKER_STONESTEP))
                if (lorewalker->IsAIEnabled())
                    lorewalker->AI()->DoAction(ACTION_LOREWALKER_RESET);

            SetBossState(BOSS_LOREWALKER_STONESTEP, NOT_STARTED);
        }

        PersistentInstanceScriptValue<uint32> _minionsOfDoubtDead;
        GuidVector _corruptedFigures;
        GuidVector _swirlingSunfires;
        GuidVector _lorewalkerSummons;
        ObjectGuid _courtyardDoorGUID;
        uint32 _sunsDefeated;
        uint32 _wipeCheckTimer;
        bool _lorewalkerTrial;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_temple_of_jade_serpent_InstanceMapScript(map);
    }
};

void AddSC_instance_temple_of_jade_serpent()
{
    new instance_temple_of_jade_serpent();
}
