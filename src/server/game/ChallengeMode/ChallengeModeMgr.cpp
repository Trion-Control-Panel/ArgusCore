/*
 * This file is part of the ArgusCore Project. See AUTHORS file for Copyright information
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

#include "ChallengeModeMgr.h"
#include "Containers.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameTables.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemEnchantmentMgr.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScenarioMgr.h"
#include "SpellMgr.h"
#include "Timer.h"
#include "World.h"
#include <cmath>

ChallengeModeMgr::ChallengeModeMgr() = default;
ChallengeModeMgr::~ChallengeModeMgr() = default;

ChallengeModeMgr* ChallengeModeMgr::instance()
{
    static ChallengeModeMgr instance;
    return &instance;
}

void ChallengeModeMgr::Initialize()
{
    if (!sWorld->getBoolConfig(CONFIG_CHALLENGE_MODE_ENABLED))
        return;

    if (!sObjectMgr->GetItemTemplate(ITEM_MYTHIC_KEYSTONE) || !sSpellMgr->GetSpellInfo(SPELL_CHALLENGERS_MIGHT, DIFFICULTY_NONE)
        || !sSpellMgr->GetSpellInfo(SPELL_CHALLENGERS_BURDEN, DIFFICULTY_NONE))
    {
        TC_LOG_ERROR("server.loading", "ChallengeMode.Enable is set but item {} or spells {}/{} do not exist, Mythic Keystone dungeons stay disabled.",
            uint32(ITEM_MYTHIC_KEYSTONE), uint32(SPELL_CHALLENGERS_MIGHT), uint32(SPELL_CHALLENGERS_BURDEN));
        return;
    }

    if (!LoadChallengeModeGameTables(sWorld->GetDataPath()))
    {
        TC_LOG_ERROR("server.loading", "ChallengeMode.Enable is set but the ChallengeModeDamage/ChallengeModeHealth game tables could not be loaded, "
            "Mythic Keystone dungeons stay disabled.");
        return;
    }

    LoadRuns();
    LoadKeystones();

    uint32 startable = 0;
    for (MapChallengeModeEntry const* challenge : sMapChallengeModeStore)
        if (IsStartableChallenge(challenge))
            ++startable;

    if (!startable)
        TC_LOG_ERROR("server.loading", "ChallengeMode.Enable is set but no map has a scenario for difficulty {} in `scenarios`, no keystone can be started.",
            uint32(DIFFICULTY_MYTHIC_KEYSTONE));
    else
        TC_LOG_INFO("server.loading", ">> Mythic Keystone dungeons enabled, {} startable challenges", startable);

    _enabled = true;
}

void ChallengeModeMgr::LoadRuns()
{
    uint32 oldMSTime = getMSTime();

    std::unordered_map<uint64, std::vector<ChallengeModeRunMember>> membersByRun;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHALLENGE_MODE_RUN_MEMBERS)))
    {
        do
        {
            Field* fields = result->Fetch();
            ChallengeModeRunMember& member = membersByRun[fields[0].GetUInt64()].emplace_back();
            member.Guid = ObjectGuid::Create<HighGuid::Player>(fields[1].GetUInt64());
            member.SpecId = fields[2].GetUInt16();
        } while (result->NextRow());
    }

    uint32 count = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHALLENGE_MODE_RUNS)))
    {
        do
        {
            Field* fields = result->Fetch();

            std::shared_ptr<ChallengeModeRunRecord> run = std::make_shared<ChallengeModeRunRecord>();
            run->Id = fields[0].GetUInt64();
            run->ChallengeId = fields[1].GetUInt32();
            run->MapId = fields[2].GetUInt32();
            run->Level = fields[3].GetUInt32();
            run->Affixes[0] = fields[4].GetUInt32();
            run->Affixes[1] = fields[5].GetUInt32();
            run->Affixes[2] = fields[6].GetUInt32();
            run->DurationMs = fields[7].GetUInt32();
            run->CompletedTime = time_t(fields[8].GetInt64());
            run->TimerLevel = fields[9].GetUInt8();
            run->Deaths = fields[10].GetUInt32();
            run->GuildId = fields[11].GetUInt64();

            _nextRunId = std::max(_nextRunId, run->Id + 1);

            if (!sMapChallengeModeStore.LookupEntry(run->ChallengeId))
            {
                TC_LOG_ERROR("sql.sql", "Table `challenge_mode_run` has run {} for unknown MapChallengeMode {}, skipped.", run->Id, run->ChallengeId);
                continue;
            }

            auto membersItr = membersByRun.find(run->Id);
            if (membersItr != membersByRun.end())
                run->Members = std::move(membersItr->second);

            IndexRun(run, nullptr);
            ++count;
        } while (result->NextRow());
    }

    TC_LOG_INFO("server.loading", ">> Loaded {} completed Mythic Keystone runs in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
}

void ChallengeModeMgr::LoadKeystones()
{
    uint32 oldMSTime = getMSTime();

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_CHALLENGE_KEYS)))
    {
        do
        {
            Field* fields = result->Fetch();

            ChallengeModeKeyData data;
            data.ChallengeId = fields[1].GetUInt32();
            data.Level = fields[2].GetUInt32();
            data.Affixes[0] = fields[3].GetUInt32();
            data.Affixes[1] = fields[4].GetUInt32();
            data.Affixes[2] = fields[5].GetUInt32();
            data.IsCharged = fields[6].GetBool();

            if (!sMapChallengeModeStore.LookupEntry(data.ChallengeId) || data.Level < CHALLENGE_MODE_MIN_KEYSTONE_LEVEL)
            {
                TC_LOG_ERROR("sql.sql", "Table `character_challenge_key` has an invalid keystone (challenge {}, level {}) for character {}, skipped.",
                    data.ChallengeId, data.Level, fields[0].GetUInt64());
                continue;
            }

            _keystones[ObjectGuid::Create<HighGuid::Player>(fields[0].GetUInt64())] = data;
        } while (result->NextRow());
    }

    TC_LOG_INFO("server.loading", ">> Loaded {} Mythic Keystones in {} ms", _keystones.size(), GetMSTimeDiffToNow(oldMSTime));
}

Optional<int32> ChallengeModeMgr::GetHealthBonusPct(uint32 keystoneLevel) const
{
    if (GtChallengeModeHealthEntry const* row = sChallengeModeHealthGameTable.GetRow(keystoneLevel); row && keystoneLevel)
        return int32(std::lround(100.0f * (row->Scalar - 1.0f)));

    return {};
}

Optional<int32> ChallengeModeMgr::GetDamageBonusPct(uint32 keystoneLevel) const
{
    if (GtChallengeModeDamageEntry const* row = sChallengeModeDamageGameTable.GetRow(keystoneLevel); row && keystoneLevel)
        return int32(std::lround(100.0f * (row->Scalar - 1.0f)));

    return {};
}

uint32 ChallengeModeMgr::GetChallengeScenarioId(MapChallengeModeEntry const* challenge, TeamId team) const
{
    return sScenarioMgr->GetInstanceScenarioId(challenge->MapID, uint8(DIFFICULTY_MYTHIC_KEYSTONE), team);
}

bool ChallengeModeMgr::IsStartableChallenge(MapChallengeModeEntry const* challenge) const
{
    if (!(challenge->Flags & MAP_CHALLENGE_MODE_FLAG_LEGION))
        return false;

    // without a keystone scenario the run could never be completed
    return GetChallengeScenarioId(challenge, TEAM_ALLIANCE) && GetChallengeScenarioId(challenge, TEAM_HORDE);
}

uint32 ChallengeModeMgr::SelectRandomChallengeId() const
{
    std::vector<uint32> challenges;
    for (MapChallengeModeEntry const* challenge : sMapChallengeModeStore)
        if (IsStartableChallenge(challenge))
            challenges.push_back(challenge->ID);

    if (challenges.empty())
        return 0;

    return Trinity::Containers::SelectRandomContainerElement(challenges);
}

void ChallengeModeMgr::IndexRun(ChallengeModeRunPtr const& run, std::vector<ObjectGuid>* newPersonalBest)
{
    ChallengeModeRunPtr& realmBest = _realmBest[run->ChallengeId];
    if (!realmBest || run->IsBetterThan(*realmBest))
        realmBest = run;

    if (run->GuildId)
    {
        ChallengeModeRunPtr& guildBest = _guildBest[run->GuildId][run->ChallengeId];
        if (!guildBest || run->IsBetterThan(*guildBest))
            guildBest = run;
    }

    for (ChallengeModeRunMember const& member : run->Members)
    {
        ChallengeModeRunPtr& playerBest = _playerBest[member.Guid][run->ChallengeId];
        if (!playerBest || run->IsBetterThan(*playerBest))
        {
            playerBest = run;
            if (newPersonalBest)
                newPersonalBest->push_back(member.Guid);
        }
    }
}

ChallengeModeMgr::AddRunResult ChallengeModeMgr::AddCompletedRun(ChallengeModeRunRecord&& record)
{
    AddRunResult result;
    if (!_enabled)
        return result;

    std::shared_ptr<ChallengeModeRunRecord> run = std::make_shared<ChallengeModeRunRecord>(std::move(record));

    {
        std::lock_guard<std::mutex> guard(_lock);
        run->Id = _nextRunId++;
        IndexRun(run, &result.NewPersonalBest);
    }

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHALLENGE_MODE_RUN);
    stmt->setUInt64(0, run->Id);
    stmt->setUInt32(1, run->ChallengeId);
    stmt->setUInt32(2, run->MapId);
    stmt->setUInt32(3, run->Level);
    stmt->setUInt32(4, run->Affixes[0]);
    stmt->setUInt32(5, run->Affixes[1]);
    stmt->setUInt32(6, run->Affixes[2]);
    stmt->setUInt32(7, run->DurationMs);
    stmt->setInt64(8, int64(run->CompletedTime));
    stmt->setUInt8(9, run->TimerLevel);
    stmt->setUInt32(10, run->Deaths);
    stmt->setUInt64(11, run->GuildId);
    trans->Append(stmt);

    for (ChallengeModeRunMember const& member : run->Members)
    {
        stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHALLENGE_MODE_RUN_MEMBER);
        stmt->setUInt64(0, run->Id);
        stmt->setUInt64(1, member.Guid.GetCounter());
        stmt->setUInt16(2, member.SpecId);
        trans->Append(stmt);
    }

    CharacterDatabase.CommitTransaction(trans);

    result.Run = std::move(run);
    return result;
}

ChallengeModeRunPtr ChallengeModeMgr::GetRealmBest(uint32 challengeId) const
{
    std::lock_guard<std::mutex> guard(_lock);
    auto itr = _realmBest.find(challengeId);
    return itr != _realmBest.end() ? itr->second : nullptr;
}

ChallengeModeRunPtr ChallengeModeMgr::GetGuildBest(ObjectGuid::LowType guildId, uint32 challengeId) const
{
    if (!guildId)
        return nullptr;

    std::lock_guard<std::mutex> guard(_lock);
    auto guildItr = _guildBest.find(guildId);
    if (guildItr == _guildBest.end())
        return nullptr;

    auto itr = guildItr->second.find(challengeId);
    return itr != guildItr->second.end() ? itr->second : nullptr;
}

void ChallengeModeMgr::ApplyKeystoneData(Item* item, ChallengeModeKeyData const& data)
{
    item->SetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID, data.ChallengeId);
    item->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL, data.Level);
    item->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_1, data.Affixes[0]);
    item->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_2, data.Affixes[1]);
    item->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_3, data.Affixes[2]);
    item->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_IS_CHARGED, data.IsCharged ? 1 : 0);
}

void ChallengeModeMgr::OnPlayerLogin(Player* player)
{
    if (!_enabled)
        return;

    Item* keystone = player->GetItemByEntry(ITEM_MYTHIC_KEYSTONE, ItemSearchLocation::Everywhere);
    if (!keystone)
        return;

    ChallengeModeKeyData data;
    {
        std::lock_guard<std::mutex> guard(_lock);
        auto itr = _keystones.find(player->GetGUID());
        if (itr == _keystones.end())
            return;

        data = itr->second;
    }

    ApplyKeystoneData(keystone, data);
}

bool ChallengeModeMgr::GrantKeystone(Player* player, uint32 challengeId, uint32 level)
{
    if (!_enabled || level < CHALLENGE_MODE_MIN_KEYSTONE_LEVEL)
        return false;

    MapChallengeModeEntry const* challenge = sMapChallengeModeStore.LookupEntry(challengeId);
    if (!challenge || !IsStartableChallenge(challenge) || !GetHealthBonusPct(level) || !GetDamageBonusPct(level))
        return false;

    // one keystone per character
    if (player->GetItemCount(ITEM_MYTHIC_KEYSTONE, true))
        return false;

    ItemPosCountVec dest;
    if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, ITEM_MYTHIC_KEYSTONE, 1) != EQUIP_ERR_OK)
        return false;

    Item* keystone = player->StoreNewItem(dest, ITEM_MYTHIC_KEYSTONE, true, GenerateItemRandomPropertyId(ITEM_MYTHIC_KEYSTONE));
    if (!keystone)
        return false;

    ChallengeModeKeyData data;
    data.ChallengeId = challengeId;
    data.Level = level;
    ApplyKeystoneData(keystone, data);

    {
        std::lock_guard<std::mutex> guard(_lock);
        _keystones[player->GetGUID()] = data;
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_CHARACTER_CHALLENGE_KEY);
    stmt->setUInt64(0, player->GetGUID().GetCounter());
    stmt->setUInt32(1, data.ChallengeId);
    stmt->setUInt32(2, data.Level);
    stmt->setUInt32(3, data.Affixes[0]);
    stmt->setUInt32(4, data.Affixes[1]);
    stmt->setUInt32(5, data.Affixes[2]);
    stmt->setUInt8(6, data.IsCharged ? 1 : 0);
    CharacterDatabase.Execute(stmt);

    player->SendNewItem(keystone, 1, true, false);
    return true;
}

void ChallengeModeMgr::RemoveKeystoneData(ObjectGuid const& playerGuid)
{
    if (!_enabled)
        return;

    {
        std::lock_guard<std::mutex> guard(_lock);
        if (!_keystones.erase(playerGuid))
            return;
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CHARACTER_CHALLENGE_KEY);
    stmt->setUInt64(0, playerGuid.GetCounter());
    CharacterDatabase.Execute(stmt);
}
