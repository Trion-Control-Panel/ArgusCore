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

/*
 * Dread Wastes (zone 6138, map 870): Klaxxi quest scripts. See pandaria_zone_helpers.h for the partitioning rules every
 * script here follows.
 */

#include "ScriptMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include "pandaria_zone_helpers.h"
#include <unordered_map>

namespace Scripts::Pandaria::DreadWastes
{
using Zones::DoWithPair;
using Zones::PandariaProximityCreditAI;

namespace QuestData
{
    // Ancient Amber Chunks: the Klaxxi paragon (or its kill credit) each quest wakes
    static constexpr std::array<std::pair<uint32, uint32>, 4> AmberChunkCredits =
    {{
        { 31439, 64645 }, // Dropping Our Signal: Hisek the Swarmkeeper
        { 31004, 62357 }, // Preserved in Amber: Kil'ruk the Wind-Reaver
        { 31175, 63359 }, // Skeer the Bloodseeker
        { 31010, 62752 }  // In Her Clutch: Malik the Unscathed
    }};

    // Free From Her Clutches
    static constexpr uint32 QuestFreeFromHerClutches    = 31494;
    static constexpr uint32 NpcKunchongHatchling        = 64849;

    // Extending Our Coverage (both versions)
    static constexpr uint32 QuestExtendingOurCoverage   = 31087;
    static constexpr uint32 QuestExtendingOurCoverage2  = 31679;
    static constexpr uint32 NpcDiscoverAmberglowBunny   = 65328;

    // By the Sea, Nevermore (both versions)
    static constexpr uint32 QuestByTheSeaNevermore      = 31089;
    static constexpr uint32 QuestByTheSeaNevermore2     = 31682;
    static constexpr uint32 NpcKillCreditKazTik         = 62540;

    // Corruption Runs Deep
    static constexpr uint32 QuestCorruptionRunsDeep     = 31441;
    static constexpr uint32 NpcHisekEscort              = 64705;
    static constexpr uint32 NpcKlaxxiTraitor            = 64583;
    static constexpr uint32 PointHisekMeeting           = 1;

    // The Scent of Blood
    static constexpr uint32 QuestTheScentOfBlood        = 31179;
    static constexpr uint32 NpcMuckscaleFlesheater      = 63465;
    static constexpr uint32 NpcMuckscaleSerpentus       = 63466;
}

namespace QuestPositions
{
    static constexpr Position HisekMeeting = { -644.502f, 3133.263f, 146.412f, 0.0f };
    static constexpr Position KlaxxiTraitorSpawn = { -637.653f, 3134.079f, 146.444f, 3.333f };

    static constexpr std::array<Position, 4> MuckscaleSpawns =
    {{
        { -406.158f, 4779.366f, -29.553f, 0.0f },
        { -395.112f, 4779.408f, -29.574f, 0.0f },
        { -408.258f, 4755.872f, -29.853f, 0.0f },
        { -395.859f, 4759.430f, -29.952f, 0.0f }
    }};
}

// 212980, 212868, 214674 - Ancient Amber Chunk: waking the paragon sealed inside
struct go_ancient_amber_chunk : public GameObjectAI
{
    go_ancient_amber_chunk(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        for (auto const& [questId, credit] : QuestData::AmberChunkCredits)
        {
            if (player->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
                continue;

            player->KilledMonsterCredit(credit);
            break;
        }

        // the chunk's own use (its spell, for the spellcaster ones) still happens
        return false;
    }
};

// 214292 - Kunchong Cage (Free From Her Clutches)
struct go_kunchong_cage : public GameObjectAI
{
    go_kunchong_cage(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QuestData::QuestFreeFromHerClutches) == QUEST_STATUS_INCOMPLETE)
            player->KilledMonsterCredit(QuestData::NpcKunchongHatchling);
        return false;
    }
};

// 65328 - Discover Amberglow Bunny (Extending Our Coverage: "Amberglow Hollow located")
struct npc_discover_amberglow_bunny : public PandariaProximityCreditAI
{
    npc_discover_amberglow_bunny(Creature* creature) : PandariaProximityCreditAI(creature, 10.0f,
        { QuestData::QuestExtendingOurCoverage, QuestData::QuestExtendingOurCoverage2 }, QuestData::NpcDiscoverAmberglowBunny) { }
};

// 63876 - Kaz'tik the Manipulator (By the Sea, Nevermore: "Awaken Kaz'tik the Manipulator")
struct npc_kaztik_the_manipulator : public PandariaProximityCreditAI
{
    npc_kaztik_the_manipulator(Creature* creature) : PandariaProximityCreditAI(creature, 5.0f,
        { QuestData::QuestByTheSeaNevermore, QuestData::QuestByTheSeaNevermore2 }, QuestData::NpcKillCreditKazTik) { }
};

// 64672 - Hisek the Swarmkeeper (Corruption Runs Deep): sends a second Hisek ahead to meet the traitor, for that player
struct npc_hisek_the_swarmkeeper : public ScriptedAI
{
    npc_hisek_the_swarmkeeper(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QuestData::QuestCorruptionRunsDeep)
            player->SummonCreature(QuestData::NpcHisekEscort, *me, TEMPSUMMON_TIMED_DESPAWN, 5min, 0, 0, player->GetGUID());
    }
};

// 64705 - Hisek the Swarmkeeper: walks to the meeting place and calls out the Klaxxi traitor
struct npc_hisek_the_swarmkeeper_escort : public ScriptedAI
{
    npc_hisek_the_swarmkeeper_escort(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->RemoveNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MovePoint(QuestData::PointHisekMeeting, QuestPositions::HisekMeeting);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != QuestData::PointHisekMeeting)
            return;

        me->SummonCreature(QuestData::NpcKlaxxiTraitor, QuestPositions::KlaxxiTraitorSpawn, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 5min, 0, 0,
            me->GetPrivateObjectOwner());
        me->DespawnOrUnsummon(10s);
    }
};

// 64583 - Klaxxi Traitor: called out by Hisek, turns on the player after a moment
struct npc_klaxxi_traitor : public ScriptedAI
{
    npc_klaxxi_traitor(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->GetEntry() != QuestData::NpcHisekEscort)
            return;

        _playerGuid = me->GetPrivateObjectOwner();
        me->SetReactState(REACT_PASSIVE);
        _scheduler.Schedule(6s, [this](TaskContext /*task*/)
        {
            me->SetFaction(FACTION_MONSTER);
            me->SetReactState(REACT_AGGRESSIVE);
            if (Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid))
                AttackStart(player);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (!UpdateVictim())
            return;
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _playerGuid;
};

// 63071 - Skeer the Bloodseeker (The Scent of Blood): three waves of Muckscale Flesheaters and then a Serpentus come for
// the player who accepted the quest, each wave once the previous one is dead. Each player has their own waves.
struct npc_skeer_the_bloodseeker : public ScriptedAI
{
    npc_skeer_the_bloodseeker(Creature* creature) : ScriptedAI(creature) { }

    static constexpr uint8 FlesheaterWaves = 3;

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QuestData::QuestTheScentOfBlood)
            return;

        WaveState& state = _events[player->GetGUID()];
        state = WaveState();
        SummonNextWave(player, state);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_events.empty())
            return;

        if (_pollLeft > Milliseconds(diff))
        {
            _pollLeft -= Milliseconds(diff);
            return;
        }

        _pollLeft = 2s;

        std::vector<ObjectGuid> players;
        for (auto const& [playerGuid, state] : _events)
            players.push_back(playerGuid);

        for (ObjectGuid const& playerGuid : players)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, playerGuid);
            if (!player)
            {
                _events.erase(playerGuid);
                continue;
            }

            DoWithPair(me, player, [](WorldObject* self, WorldObject* target)
            {
                if (npc_skeer_the_bloodseeker* ai = dynamic_cast<npc_skeer_the_bloodseeker*>(self->ToCreature()->AI()))
                    ai->CheckWave(target->ToPlayer());
            });
        }
    }

private:
    struct WaveState
    {
        uint8 Wave = 0;
        std::vector<ObjectGuid> Summons;
    };

    void CheckWave(Player* player)
    {
        auto itr = _events.find(player->GetGUID());
        if (itr == _events.end())
            return;

        if (player->GetQuestStatus(QuestData::QuestTheScentOfBlood) != QUEST_STATUS_INCOMPLETE)
        {
            _events.erase(itr);
            return;
        }

        for (ObjectGuid const& summonGuid : itr->second.Summons)
            if (Creature* summon = ObjectAccessor::GetCreature(*me, summonGuid))
                if (summon->IsAlive())
                    return;

        if (itr->second.Wave > FlesheaterWaves)
        {
            _events.erase(itr);
            return;
        }

        SummonNextWave(player, itr->second);
    }

    void SummonNextWave(Player* player, WaveState& state)
    {
        state.Summons.clear();
        ++state.Wave;

        auto summonAttacker = [&](uint32 entry, Position const& pos)
        {
            if (TempSummon* summon = me->SummonCreature(entry, pos, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 3min, 0, 0, player->GetGUID()))
            {
                state.Summons.push_back(summon->GetGUID());
                DoWithPair(summon, player, [](WorldObject* attacker, WorldObject* target)
                {
                    attacker->ToCreature()->AI()->AttackStart(target->ToUnit());
                });
            }
        };

        if (state.Wave <= FlesheaterWaves)
            for (Position const& pos : QuestPositions::MuckscaleSpawns)
                summonAttacker(QuestData::NpcMuckscaleFlesheater, pos);
        else
            summonAttacker(QuestData::NpcMuckscaleSerpentus, QuestPositions::MuckscaleSpawns[0]);
    }

    std::unordered_map<ObjectGuid, WaveState> _events;
    Milliseconds _pollLeft = 2s;
};
}

void AddSC_zone_dread_wastes()
{
    using namespace Scripts::Pandaria::DreadWastes;

    RegisterCreatureAI(npc_discover_amberglow_bunny);
    RegisterCreatureAI(npc_kaztik_the_manipulator);
    RegisterCreatureAI(npc_hisek_the_swarmkeeper);
    RegisterCreatureAI(npc_hisek_the_swarmkeeper_escort);
    RegisterCreatureAI(npc_klaxxi_traitor);
    RegisterCreatureAI(npc_skeer_the_bloodseeker);
    RegisterGameObjectAI(go_ancient_amber_chunk);
    RegisterGameObjectAI(go_kunchong_cage);
}
