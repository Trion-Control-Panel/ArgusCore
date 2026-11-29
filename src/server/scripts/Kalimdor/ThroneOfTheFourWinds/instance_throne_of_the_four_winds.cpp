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
#include "throne_of_the_four_winds.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "EventMap.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "Weather.h"

namespace ThroneOfTheFourWinds
{
ObjectData const creatureData[] =
{
    { NPC_ANSHAL,                       DATA_ANSHAL                     },
    { NPC_NEZIR,                        DATA_NEZIR                      },
    { NPC_ROHASH,                       DATA_ROHASH                     },
    { NPC_ALAKIR,                       BOSS_ALAKIR                     },
    { NPC_WORLD_TRIGGER_INFINITE_AOI,   DATA_WORLD_TRIGGER_INFINITE_AOI },
    { 0,                                0                               } // END
};

ObjectData const gameObjectData[] =
{
    { GO_SKYWALL_RAID_CENTER_PLATFORM,      DATA_SKYWALL_RAID_CENTER_PLATFORM       },
    { GO_SKYWALL_DJIN_HEALING,              DATA_SKYWALL_DJIN_HEALING               },
    { GO_SKYWALL_DJIN_FROST,                DATA_SKYWALL_DJIN_FROST                 },
    { GO_SKYWALL_DJIN_TORNADO,              DATA_SKYWALL_DJIN_TORNADO               },
    { GO_SKYWALL_WIND_DRAFT_EFFECT_CENTER,  DATA_SKYWALL_WIND_DRAFT_EFFECT_CENTER   },
    { 0,                                    0                                       } // END
};

DungeonEncounterData const encounters[] =
{
    { BOSS_CONCLAVE_OF_WIND,    {{ 1035 }}  },
    { BOSS_ALAKIR,              {{ 1034 }}  }
};

enum InstanceEvents
{
    EVENT_ENERGIZE = 1,
    EVENT_ANNOUNCE_ALMOST_FULL_STRENGTH,
    EVENT_CONCLAVE_AT_FULL_STRENGTH,
    EVENT_BERSERK_CONCLAVE,
    EVENT_CHECK_SLIPSTREAMS
};

Position const EnergizeWorldTriggerPos = { -287.795f, 816.681f, 199.5723f };

// The four Slipstreams that carry the raid from the Conclave platforms to Al'Akir
Position const SlipstreamPositions[] =
{
    { -51.0972f,  576.807f, 209.706f, 1.55334f },
    { -287.604f,  816.51f,  209.706f, 0.0f     },
    { -47.9531f, 1053.3f,   209.706f, 4.69494f },
    { 188.823f,   813.54f,  209.706f, 3.12414f }
};

class instance_throne_of_the_four_winds : public InstanceMapScript
{
public:
    instance_throne_of_the_four_winds() : InstanceMapScript(TotFWScriptName, 754) { }

    struct instance_throne_of_the_four_winds_InstanceMapScript : public InstanceScript
    {
        instance_throne_of_the_four_winds_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
            SetBossNumber(EncounterCount);
            LoadObjectData(creatureData, gameObjectData);
            LoadDungeonEncounterData(encounters);
        }

        void Create() override
        {
            InstanceScript::Create();
            _events.ScheduleEvent(EVENT_CHECK_SLIPSTREAMS, 10s);
        }

        void AfterDataLoad() override
        {
            _events.ScheduleEvent(EVENT_CHECK_SLIPSTREAMS, 10s);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_ALAKIR:
                    if (GetBossState(BOSS_CONCLAVE_OF_WIND) != DONE)
                        creature->SetImmuneToPC(true);
                    break;
                case NPC_RAVENOUS_CREEPER:
                    if (Creature* anshal = GetCreature(DATA_ANSHAL))
                        if (anshal->IsAIEnabled())
                            anshal->AI()->JustSummoned(creature);
                    break;
                case NPC_WORLD_TRIGGER:
                    if (creature->GetExactDist2d(EnergizeWorldTriggerPos) < 0.1f)
                        _energizeWorldTriggerGUID = creature->GetGUID();
                    break;
                case NPC_HURRICANE:
                    _hurricaneGUIDs.push_back(creature->GetGUID());
                    break;
                case NPC_LIGHTNING_STRIKE_TRIGGER_HEROIC_CHAIN_CASTER:
                case NPC_ICE_STORM:
                case NPC_SQUALL_LINE_SW:
                case NPC_SQUALL_LINE_SE:
                case NPC_STORMLING:
                case NPC_LIGHTNING_CLOUDS_EXTRA_VISUALS:
                case NPC_LIGHTNING_CLOUDS_EXTRA_VISUALS_BOTTOM:
                    if (Creature* alakir = GetCreature(BOSS_ALAKIR))
                        if (alakir->IsAIEnabled())
                            alakir->AI()->JustSummoned(creature);
                    break;
                case NPC_RELENTLESS_STORM_INITIAL_VEHICLE:
                    _relentlessStormInitialVehicleGUIDs.push_back(creature->GetGUID());
                    break;
                case NPC_RELENTLESS_STORM:
                    _relentlessStormVehicleGUIDs.push_back(creature->GetGUID());
                    break;
                case NPC_SLIPSTREAM:
                    _slipstreamGUIDs.push_back(creature->GetGUID());
                    UpdateSlipstream(creature);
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
                case GO_SKYWALL_RAID_CENTER_PLATFORM:
                    if (GetBossState(BOSS_ALAKIR) == DONE)
                        go->SetDestructibleState(GO_DESTRUCTIBLE_DESTROYED);
                    break;
                case GO_SKYWALL_WIND_DRAFT_EFFECT_CENTER:
                    if (GetBossState(BOSS_ALAKIR) == DONE)
                        go->UseDoorOrButton();
                    break;
                default:
                    break;
            }
        }

        void OnPlayerEnter(Player* player) override
        {
            if (GetBossState(BOSS_ALAKIR) == DONE)
                player->CastSpell(player, SPELL_SERENITY, true);
        }

        void OnUnitDeath(Unit* unit) override
        {
            // Players who died here are out of bounds (most of them fell off a platform)
            if (Player* player = unit->ToPlayer())
                player->SetPlayerFlag(PLAYER_FLAGS_IS_OUT_OF_BOUNDS);
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            switch (type)
            {
                case BOSS_CONCLAVE_OF_WIND:
                    if (state == IN_PROGRESS)
                    {
                        for (uint32 data : { DATA_ANSHAL, DATA_NEZIR, DATA_ROHASH })
                            if (Creature* councillor = GetCreature(data))
                                if (councillor->IsAIEnabled())
                                    councillor->AI()->DoZoneInCombat();

                        _events.ScheduleEvent(EVENT_ENERGIZE, 1ms);
                        _events.ScheduleEvent(EVENT_ANNOUNCE_ALMOST_FULL_STRENGTH, 80s);
                        _events.ScheduleEvent(EVENT_CONCLAVE_AT_FULL_STRENGTH, 90s);
                        _events.ScheduleEvent(EVENT_BERSERK_CONCLAVE, 8min);
                    }
                    else
                    {
                        for (uint32 data : { DATA_SKYWALL_DJIN_TORNADO, DATA_SKYWALL_DJIN_FROST, DATA_SKYWALL_DJIN_HEALING })
                            if (GameObject* effect = GetGameObject(data))
                                effect->SetGoState(GO_STATE_READY);

                        _events.CancelEvent(EVENT_ENERGIZE);
                        _events.CancelEvent(EVENT_ANNOUNCE_ALMOST_FULL_STRENGTH);
                        _events.CancelEvent(EVENT_CONCLAVE_AT_FULL_STRENGTH);
                        _events.CancelEvent(EVENT_BERSERK_CONCLAVE);

                        for (ObjectGuid guid : _hurricaneGUIDs)
                            if (Creature* hurricane = instance->GetCreature(guid))
                                hurricane->DespawnOrUnsummon(0s, 30s);

                        _hurricaneGUIDs.clear();

                        if (state == DONE)
                        {
                            if (Creature* alakir = GetCreature(BOSS_ALAKIR))
                            {
                                alakir->SetImmuneToPC(false);
                                if (alakir->IsAIEnabled())
                                    alakir->AI()->DoAction(ACTION_CONCLAVE_DEFEATED);
                            }
                            _events.ScheduleEvent(EVENT_CHECK_SLIPSTREAMS, 1s);
                        }
                    }
                    break;
                case BOSS_ALAKIR:
                    if (state == FAIL)
                    {
                        _relentlessStormVehicleGUIDs.clear();
                        instance->SetZoneWeather(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, WEATHER_STATE_FINE, 0.0f);
                        instance->SetZoneOverrideLight(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, LIGHT_OVERRIDE_ID_DEFAULT, LIGHT_OVERRIDE_ID_DEFAULT, 3s);
                        for (ObjectGuid guid : _relentlessStormInitialVehicleGUIDs)
                            if (Creature* vehicle = instance->GetCreature(guid))
                                vehicle->DespawnOrUnsummon(0s, 30s);
                    }
                    else if (state == DONE)
                    {
                        instance->SetZoneWeather(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, WEATHER_STATE_FOG, 0.0f);
                        instance->SetZoneOverrideLight(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, LIGHT_OVERRIDE_ID_DEFAULT, LIGHT_OVERRIDE_ID_DEFAULT, 3s);
                        for (ObjectGuid guid : _relentlessStormInitialVehicleGUIDs)
                            if (Creature* vehicle = instance->GetCreature(guid))
                                vehicle->DespawnOrUnsummon();
                    }
                    break;
                default:
                    break;
            }

            UpdateSlipstreams();
            return true;
        }

        void SetData(uint32 data, uint32 value) override
        {
            if (data != DATA_ACID_RAIN_WEATHER)
                return;

            if (value == IN_PROGRESS)
            {
                instance->SetZoneWeather(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, WEATHER_STATE_HEAVY_RAIN, 1.0f);
                instance->SetZoneOverrideLight(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, LIGHT_OVERRIDE_ID_DEFAULT, LIGHT_OVERRIDE_ID_ACID_RAIN, 3s);
            }
            else
            {
                instance->SetZoneWeather(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, WEATHER_STATE_FINE, 0.0f);
                instance->SetZoneOverrideLight(ZONE_ID_THRONE_OF_THE_FOUR_WINDS, LIGHT_OVERRIDE_ID_DEFAULT, LIGHT_OVERRIDE_ID_DEFAULT, 3s);
            }
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_FREE_HURRICANE_VEHICLE:
                    return GetFreeVehicle(_hurricaneGUIDs);
                case DATA_FREE_RELENTLESS_STORM_INITIAL_VEHICLE:
                    return GetFreeVehicle(_relentlessStormInitialVehicleGUIDs);
                case DATA_FREE_RELENTLESS_STORM_VEHICLE:
                    return GetFreeVehicle(_relentlessStormVehicleGUIDs);
                default:
                    break;
            }

            return InstanceScript::GetGuidData(type);
        }

        void Update(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_ENERGIZE:
                        if (Creature* trigger = instance->GetCreature(_energizeWorldTriggerGUID))
                            trigger->CastSpell(trigger, SPELL_POWER_GAIN, true);
                        _events.Repeat(1s);
                        break;
                    case EVENT_ANNOUNCE_ALMOST_FULL_STRENGTH:
                        if (Creature* trigger = instance->GetCreature(_energizeWorldTriggerGUID))
                            if (trigger->IsAIEnabled())
                                trigger->AI()->Talk(SAY_ANNOUNCE_ALMOST_FULL_STRENGTH);
                        break;
                    case EVENT_CONCLAVE_AT_FULL_STRENGTH:
                        for (uint32 data : { DATA_ANSHAL, DATA_NEZIR, DATA_ROHASH })
                            if (Creature* councillor = GetCreature(data))
                                if (councillor->IsAIEnabled())
                                    councillor->AI()->DoAction(ACTION_CONCLAVE_AT_FULL_STRENGTH);

                        if (Creature* trigger = instance->GetCreature(_energizeWorldTriggerGUID))
                            trigger->CastSpell(trigger, SPELL_POWER_GAIN, true);

                        _events.RescheduleEvent(EVENT_ENERGIZE, 23s + 500ms);
                        _events.ScheduleEvent(EVENT_ANNOUNCE_ALMOST_FULL_STRENGTH, 1min + 43s + 500ms);
                        _events.Repeat(1min + 53s + 500ms);
                        break;
                    case EVENT_BERSERK_CONCLAVE:
                        for (uint32 data : { DATA_ANSHAL, DATA_NEZIR, DATA_ROHASH })
                            if (Creature* councillor = GetCreature(data))
                                councillor->CastSpell(councillor, SPELL_BERSERK, true);
                        break;
                    case EVENT_CHECK_SLIPSTREAMS:
                        // The Slipstreams have static spawns; summon them only if this database has none
                        if (GetBossState(BOSS_CONCLAVE_OF_WIND) == DONE && _slipstreamGUIDs.empty() && !_slipstreamsSummoned)
                        {
                            _slipstreamsSummoned = true;
                            for (Position const& pos : SlipstreamPositions)
                                instance->SummonCreature(NPC_SLIPSTREAM, pos);
                        }
                        UpdateSlipstreams();
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        ObjectGuid GetFreeVehicle(GuidVector const& guids) const
        {
            for (ObjectGuid guid : guids)
                if (Creature* creature = instance->GetCreature(guid))
                    if (creature->GetVehicleKit() && creature->GetVehicleKit()->GetAvailableSeatCount())
                        return guid;

            return ObjectGuid::Empty;
        }

        // Slipstreams to Al'Akir are usable once the Conclave is defeated, and never during the Al'Akir fight
        bool AreSlipstreamsActive() const
        {
            EncounterState alakirState = GetBossState(BOSS_ALAKIR);
            return GetBossState(BOSS_CONCLAVE_OF_WIND) == DONE && alakirState != IN_PROGRESS && alakirState != DONE;
        }

        void UpdateSlipstream(Creature* slipstream) const
        {
            bool active = AreSlipstreamsActive();
            slipstream->SetVisible(active);
            if (active)
                slipstream->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            else
                slipstream->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        }

        void UpdateSlipstreams()
        {
            for (ObjectGuid guid : _slipstreamGUIDs)
                if (Creature* slipstream = instance->GetCreature(guid))
                    UpdateSlipstream(slipstream);
        }

        EventMap _events;
        ObjectGuid _energizeWorldTriggerGUID;
        GuidVector _hurricaneGUIDs;
        GuidVector _relentlessStormInitialVehicleGUIDs;
        GuidVector _relentlessStormVehicleGUIDs;
        GuidVector _slipstreamGUIDs;
        bool _slipstreamsSummoned = false;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_throne_of_the_four_winds_InstanceMapScript(map);
    }
};
}

void AddSC_instance_throne_of_the_four_winds()
{
    new ThroneOfTheFourWinds::instance_throne_of_the_four_winds();
}
