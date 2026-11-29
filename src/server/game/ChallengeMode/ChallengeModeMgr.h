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

#ifndef ARGUSCORE_CHALLENGE_MODE_MGR_H
#define ARGUSCORE_CHALLENGE_MODE_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include "SharedDefines.h"
#include <array>
#include <ctime>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

class Item;
class Player;
struct MapChallengeModeEntry;

enum ChallengeModeMisc : uint32
{
    ITEM_MYTHIC_KEYSTONE                    = 138019,

    SPELL_CHALLENGERS_MIGHT                 = 206150,   // creature aura: health, damage and affix switches
    SPELL_CHALLENGERS_BURDEN                = 206151    // player aura: affix switches
};

constexpr uint32 CHALLENGE_MODE_MIN_KEYSTONE_LEVEL      = 2;
constexpr uint32 CHALLENGE_MODE_COUNTDOWN_SECONDS       = 10;
constexpr uint32 CHALLENGE_MODE_DEATH_PENALTY_SECONDS   = 5;
constexpr int32 CHALLENGE_MODE_ELAPSED_TIMER_ID         = 1;    // WorldElapsedTimer.db2 "Challenge Mode Time"
constexpr uint32 CHALLENGE_MODE_GUILD_RUN_MIN_MEMBERS   = 3;
constexpr std::size_t CHALLENGE_MODE_MAX_AFFIXES        = 3;
constexpr uint8 MAP_CHALLENGE_MODE_FLAG_LEGION          = 0x4;  // MapChallengeMode.db2 Flags of every Legion keystone dungeon

struct ChallengeModeRunMember
{
    ObjectGuid Guid;
    uint16 SpecId = 0;
};

struct ChallengeModeRunRecord
{
    uint64 Id = 0;
    uint32 ChallengeId = 0;
    uint32 MapId = 0;
    uint32 Level = 0;
    std::array<uint32, CHALLENGE_MODE_MAX_AFFIXES> Affixes = { };
    uint32 DurationMs = 0;                  // death penalties included
    time_t CompletedTime = 0;
    uint8 TimerLevel = 0;                   // number of time limits beaten, 0 = not in time
    uint32 Deaths = 0;
    ObjectGuid::LowType GuildId = UI64LIT(0);
    std::vector<ChallengeModeRunMember> Members;

    // a higher keystone level always wins, the shorter run wins on the same level
    bool IsBetterThan(ChallengeModeRunRecord const& other) const
    {
        if (Level != other.Level)
            return Level > other.Level;

        return DurationMs < other.DurationMs;
    }
};

using ChallengeModeRunPtr = std::shared_ptr<ChallengeModeRunRecord const>;

struct ChallengeModeKeyData
{
    uint32 ChallengeId = 0;
    uint32 Level = 0;
    std::array<uint32, CHALLENGE_MODE_MAX_AFFIXES> Affixes = { };
    bool IsCharged = true;
};

class TC_GAME_API ChallengeModeMgr
{
    ChallengeModeMgr();
    ~ChallengeModeMgr();

public:
    ChallengeModeMgr(ChallengeModeMgr const&) = delete;
    ChallengeModeMgr& operator=(ChallengeModeMgr const&) = delete;

    static ChallengeModeMgr* instance();

    // Reads ChallengeMode.Enable once, at startup. Nothing is loaded and every entry point is a no-op when it is off.
    void Initialize();
    bool IsEnabled() const { return _enabled; }

    // client data
    Optional<int32> GetHealthBonusPct(uint32 keystoneLevel) const;
    Optional<int32> GetDamageBonusPct(uint32 keystoneLevel) const;
    uint32 GetChallengeScenarioId(MapChallengeModeEntry const* challenge, TeamId team) const;
    bool IsStartableChallenge(MapChallengeModeEntry const* challenge) const;
    uint32 SelectRandomChallengeId() const;

    // completed runs (thread-safe: completion happens on a map thread, queries on the world thread)
    struct AddRunResult
    {
        ChallengeModeRunPtr Run;
        std::vector<ObjectGuid> NewPersonalBest;
    };

    AddRunResult AddCompletedRun(ChallengeModeRunRecord&& run);
    ChallengeModeRunPtr GetRealmBest(uint32 challengeId) const;
    ChallengeModeRunPtr GetGuildBest(ObjectGuid::LowType guildId, uint32 challengeId) const;

    // keystones (the item modifiers are not stored with the item, see character_challenge_key)
    void OnPlayerLogin(Player* player);
    bool GrantKeystone(Player* player, uint32 challengeId, uint32 level);
    void RemoveKeystoneData(ObjectGuid const& playerGuid);

private:
    void LoadRuns();
    void LoadKeystones();
    void IndexRun(ChallengeModeRunPtr const& run, std::vector<ObjectGuid>* newPersonalBest);
    static void ApplyKeystoneData(Item* item, ChallengeModeKeyData const& data);

    bool _enabled = false;

    mutable std::mutex _lock;
    uint64 _nextRunId = 1;
    std::unordered_map<uint32 /*challengeId*/, ChallengeModeRunPtr> _realmBest;
    std::unordered_map<ObjectGuid::LowType /*guildId*/, std::unordered_map<uint32 /*challengeId*/, ChallengeModeRunPtr>> _guildBest;
    std::unordered_map<ObjectGuid, std::unordered_map<uint32 /*challengeId*/, ChallengeModeRunPtr>> _playerBest;
    std::unordered_map<ObjectGuid, ChallengeModeKeyData> _keystones;
};

#define sChallengeModeMgr ChallengeModeMgr::instance()

#endif // ARGUSCORE_CHALLENGE_MODE_MGR_H
