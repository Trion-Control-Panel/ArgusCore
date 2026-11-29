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
#include "terrace_of_endless_spring.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "EventMap.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "SpellAuras.h"

ObjectData const creatureData[] =
{
    { NPC_TSULONG,      DATA_TSULONG        },
    { NPC_LEI_SHI,      DATA_LEI_SHI        },
    { NPC_SHA_OF_FEAR,  DATA_SHA_OF_FEAR    },
    { 0,                0                   } // END
};

DungeonEncounterData const encounters[] =
{
    { DATA_PROTECTORS,  {{ 1409 }} },
    { DATA_TSULONG,     {{ 1505 }} },
    { DATA_LEI_SHI,     {{ 1506 }} },
    { DATA_SHA_OF_FEAR, {{ 1431 }} }
};

enum ToESInstanceEvents
{
    EVENT_RESUME_TSULONG        = 1,    // Protectors dead, Tsulong not yet: he flies to his platform again
    EVENT_RESUME_LEI_SHI,               // Lei Shi's intro was played, she is not dead yet
    EVENT_RESUME_PROTECTORS,            // the Protectors' intro is over, they are not dead yet
    EVENT_RESUME_SHA_OF_FEAR,           // Lei Shi is dead: she is gone and the Sha of Fear is reachable
    EVENT_LEIS_HOPE                     // keeps Lei's Hope on every player
};

class instance_terrace_of_endless_spring : public InstanceMapScript
{
public:
    instance_terrace_of_endless_spring() : InstanceMapScript(ToESScriptName, 996) { }

    struct instance_terrace_of_endless_spring_InstanceMapScript : public InstanceScript
    {
        instance_terrace_of_endless_spring_InstanceMapScript(InstanceMap* map) : InstanceScript(map),
            _introDone(*this, "IntroDone", NOT_STARTED),
            _leiIntro(*this, "LeiShiIntro", NOT_STARTED),
            _leisHope(*this, "LeisHope", NOT_STARTED)
        {
            SetHeaders(ToESDataHeader);
            SetBossNumber(ToESEncounterCount);
            LoadObjectData(creatureData, nullptr);
            LoadDungeonEncounterData(encounters);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_ANCIENT_ASANI:
                case NPC_ANCIENT_REGAIL:
                case NPC_PROTECTOR_KAOLAN:
                case NPC_MINION_OF_FEAR_CONTROLLER:
                case NPC_PURE_LIGHT_TERRACE:
                case NPC_REFLECTION_OF_LEI_SHI:
                    _creatureGuids[creature->GetEntry()] = creature->GetGUID();
                    break;
                case NPC_CORRUPTED_PROTECTOR:
                    if (creature->IsAlive())
                        _corruptedProtectors.insert(creature->GetGUID());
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
                case GOB_WALL_OF_COUNCILS_VORTEX:
                case GOB_COUNCILS_VORTEX:
                case GOB_WALL_OF_LEI_SHI:
                case GOB_LEI_SHIS_VORTEX:
                case GO_SHA_VORTEX:
                case GO_SHA_VORTEX_WALL:
                case GOB_CACHE_OF_TSULONG:
                    _gameObjectGuids[go->GetEntry()] = go->GetGUID();
                    break;
                case GOB_LEI_SHI_CHEST_1:
                case GOB_LEI_SHI_CHEST_HEROIC:
                case GOB_LEI_SHI_CHEST_NORMAL:
                    _leiShiChests.push_back(go->GetGUID());
                    break;
                default:
                    break;
            }
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (unit->GetEntry() != NPC_CORRUPTED_PROTECTOR)
                return;

            _corruptedProtectors.erase(unit->GetGUID());
            TryStartLeiShiIntro();
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            if (state != DONE)
                return true;

            switch (type)
            {
                case DATA_PROTECTORS:
                    if (Creature* tsulong = GetCreature(DATA_TSULONG))
                        if (tsulong->IsAIEnabled())
                            tsulong->AI()->DoAction(ACTION_START_TSULONG_WAYPOINT);
                    break;
                case DATA_TSULONG:
                    DoRespawnGameObject(FindGuid(_gameObjectGuids, GOB_CACHE_OF_TSULONG), 7_days);
                    TryStartLeiShiIntro();
                    break;
                case DATA_LEI_SHI:
                    for (ObjectGuid const& guid : _leiShiChests)
                        DoRespawnGameObject(guid, 7_days);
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
                case DATA_INTRO_DONE:
                    if (_introDone == data)
                        return;

                    _introDone = data;
                    if (data == DONE)
                        ProtectorsAction(ACTION_INTRO_FINISHED);
                    break;
                case DATA_LEI_INTRO:
                    if (_leiIntro == DONE || data != DONE)
                        return;

                    _leiIntro = DONE;
                    if (Creature* reflection = instance->GetCreature(FindGuid(_creatureGuids, NPC_REFLECTION_OF_LEI_SHI)))
                        if (reflection->IsAIEnabled())
                            reflection->AI()->DoAction(ACTION_LEISHI_INTRO);
                    break;
                case DATA_LEIS_HOPE:
                    if (_leisHope == DONE || data != DONE)
                        return;

                    _leisHope = DONE;
                    _events.ScheduleEvent(EVENT_LEIS_HOPE, 200ms);
                    break;
                default:
                    break;
            }
        }

        uint32 GetData(uint32 type) const override
        {
            switch (type)
            {
                case DATA_INTRO_DONE:
                    return _introDone;
                case DATA_LEI_INTRO:
                    return _leiIntro;
                case DATA_LEIS_HOPE:
                    return _leisHope;
                default:
                    break;
            }

            return 0;
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            switch (type)
            {
                case NPC_TSULONG:
                    return GetObjectGuid(DATA_TSULONG);
                case NPC_LEI_SHI:
                    return GetObjectGuid(DATA_LEI_SHI);
                case NPC_SHA_OF_FEAR:
                    return GetObjectGuid(DATA_SHA_OF_FEAR);
                default:
                    break;
            }

            ObjectGuid guid = FindGuid(_creatureGuids, type);
            if (guid.IsEmpty())
                guid = FindGuid(_gameObjectGuids, type);

            if (!guid.IsEmpty())
                return guid;

            return InstanceScript::GetGuidData(type);
        }

        bool CheckRequiredBosses(uint32 bossId, Player const* player = nullptr) const override
        {
            if (!InstanceScript::CheckRequiredBosses(bossId, player))
                return false;

            // The encounters must be done in order
            if (bossId > DATA_PROTECTORS && bossId <= DATA_SHA_OF_FEAR)
                if (GetBossState(bossId - 1) != DONE)
                    return false;

            return true;
        }

        void AfterDataLoad() override
        {
            // Restore the event state of a saved instance once its creatures exist
            if (GetBossState(DATA_PROTECTORS) == DONE && GetBossState(DATA_TSULONG) != DONE)
                _events.ScheduleEvent(EVENT_RESUME_TSULONG, 1s);

            if (_introDone == DONE && GetBossState(DATA_PROTECTORS) != DONE)
                _events.ScheduleEvent(EVENT_RESUME_PROTECTORS, 1s);

            if (_leiIntro == DONE && GetBossState(DATA_LEI_SHI) != DONE)
                _events.ScheduleEvent(EVENT_RESUME_LEI_SHI, 1s);

            if (GetBossState(DATA_LEI_SHI) == DONE)
                _events.ScheduleEvent(EVENT_RESUME_SHA_OF_FEAR, 1s);

            if (_leisHope == DONE)
                _events.ScheduleEvent(EVENT_LEIS_HOPE, 1s);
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
                    case EVENT_RESUME_TSULONG:
                        if (Creature* tsulong = GetCreature(DATA_TSULONG))
                            if (tsulong->IsAIEnabled())
                                tsulong->AI()->DoAction(ACTION_START_TSULONG_WAYPOINT);
                        break;
                    case EVENT_RESUME_PROTECTORS:
                        ProtectorsAction(ACTION_INTRO_FINISHED);
                        break;
                    case EVENT_RESUME_LEI_SHI:
                        if (Creature* leiShi = GetCreature(DATA_LEI_SHI))
                            if (leiShi->IsAIEnabled())
                                leiShi->AI()->DoAction(ACTION_LEISHI_INTRO);
                        break;
                    case EVENT_RESUME_SHA_OF_FEAR:
                        if (Creature* leiShi = GetCreature(DATA_LEI_SHI))
                        {
                            leiShi->SetFaction(FACTION_FRIENDLY);
                            leiShi->SetVisible(false);
                        }

                        if (Creature* reflection = instance->GetCreature(FindGuid(_creatureGuids, NPC_REFLECTION_OF_LEI_SHI)))
                            reflection->SetVisible(false);

                        if (Creature* sha = GetCreature(DATA_SHA_OF_FEAR))
                            if (sha->IsAIEnabled())
                                sha->AI()->DoAction(ACTION_SHA_INTRO);
                        break;
                    case EVENT_LEIS_HOPE:
                        instance->DoOnPlayers([](Player* player)
                        {
                            if (player->HasAura(SPELL_LEIS_HOPE))
                                return;

                            if (Aura* aura = player->AddAura(SPELL_LEIS_HOPE, player))
                            {
                                aura->SetMaxDuration(3 * HOUR * IN_MILLISECONDS);
                                aura->SetDuration(3 * HOUR * IN_MILLISECONDS);
                            }
                        });
                        _events.Repeat(40s);
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        static ObjectGuid FindGuid(std::unordered_map<uint32, ObjectGuid> const& guids, uint32 entry)
        {
            auto itr = guids.find(entry);
            return itr != guids.end() ? itr->second : ObjectGuid::Empty;
        }

        void ProtectorsAction(int32 action)
        {
            for (uint32 entry : { NPC_ANCIENT_ASANI, NPC_ANCIENT_REGAIL, NPC_PROTECTOR_KAOLAN })
                if (Creature* protector = instance->GetCreature(FindGuid(_creatureGuids, entry)))
                    if (protector->IsAIEnabled())
                        protector->AI()->DoAction(action);
        }

        // Lei Shi shows up once Tsulong is dead and every Corrupted Protector in front of her is cleared
        void TryStartLeiShiIntro()
        {
            if (_leiIntro == DONE || GetBossState(DATA_TSULONG) != DONE || !_corruptedProtectors.empty())
                return;

            SetData(DATA_LEI_INTRO, DONE);
        }

        EventMap _events;

        PersistentInstanceScriptValue<uint32> _introDone;
        PersistentInstanceScriptValue<uint32> _leiIntro;
        PersistentInstanceScriptValue<uint32> _leisHope;

        std::unordered_map<uint32, ObjectGuid> _creatureGuids;
        std::unordered_map<uint32, ObjectGuid> _gameObjectGuids;
        GuidSet _corruptedProtectors;
        GuidVector _leiShiChests;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_terrace_of_endless_spring_InstanceMapScript(map);
    }
};

void AddSC_instance_terrace_of_endless_spring()
{
    new instance_terrace_of_endless_spring();
}
