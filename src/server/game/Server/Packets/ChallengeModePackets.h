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

#ifndef ARGUSCORE_CHALLENGE_MODE_PACKETS_H
#define ARGUSCORE_CHALLENGE_MODE_PACKETS_H

#include "Packet.h"
#include "ObjectGuid.h"
#include "PacketUtilities.h"
#include "WowTime.h"
#include <vector>

namespace WorldPackets::ChallengeMode
{
struct ModeAttempt
{
    struct Member
    {
        uint32 VirtualRealmAddress = 0;
        uint32 NativeRealmAddress = 0;
        ObjectGuid Guid;
        int32 SpecializationID = 0;
    };

    uint32 InstanceRealmAddress = 0;
    uint32 AttemptID = 0;
    int32 CompletionTime = 0;
    WowTime CompletionDate;
    uint32 MedalEarned = 0;
    std::vector<Member> Members;
};

class StartRequest final : public ClientPacket
{
public:
    explicit StartRequest(WorldPacket&& packet) : ClientPacket(CMSG_START_CHALLENGE_MODE, std::move(packet)) { }

    void Read() override;

    uint8 Bag = 0;
    int32 Slot = 0;
    ObjectGuid GobGUID;
};

class ResetChallengeMode final : public ClientPacket
{
public:
    explicit ResetChallengeMode(WorldPacket&& packet) : ClientPacket(CMSG_RESET_CHALLENGE_MODE, std::move(packet)) { }

    void Read() override { }
};

class RequestLeaders final : public ClientPacket
{
public:
    explicit RequestLeaders(WorldPacket&& packet) : ClientPacket(CMSG_CHALLENGE_MODE_REQUEST_LEADERS, std::move(packet)) { }

    void Read() override;

    int32 MapID = 0;
    Timestamp<> LastGuildUpdate;
    Timestamp<> LastRealmUpdate;
    int32 ChallengeID = 0;
};

class RequestMapStats final : public ClientPacket
{
public:
    explicit RequestMapStats(WorldPacket&& packet) : ClientPacket(CMSG_CHALLENGE_MODE_REQUEST_MAP_STATS, std::move(packet)) { }

    void Read() override { }
};

class GetChallengeModeRewards final : public ClientPacket
{
public:
    explicit GetChallengeModeRewards(WorldPacket&& packet) : ClientPacket(CMSG_GET_CHALLENGE_MODE_REWARDS, std::move(packet)) { }

    void Read() override { }
};

class ChangePlayerDifficultyResult final : public ServerPacket
{
public:
    enum ResultType : uint8
    {
        Cooldown    = 5,
        Success     = 11
    };

    explicit ChangePlayerDifficultyResult(ResultType result) : ServerPacket(SMSG_CHANGE_PLAYER_DIFFICULTY_RESULT, 1 + 4 + 4), Result(result) { }

    WorldPacket const* Write() override;

    ResultType Result;
    bool InCooldown = false;            // Result == Cooldown
    uint32 CooldownReason = 0;          // Result == Cooldown
    uint32 InstanceDifficultyID = 0;    // Result == Success
    uint32 DifficultyRecID = 0;         // Result == Success
};

class Start final : public ServerPacket
{
public:
    explicit Start() : ServerPacket(SMSG_CHALLENGE_MODE_START, 4 * 8 + 1) { }

    WorldPacket const* Write() override;

    uint32 MapID = 0;
    uint32 ChallengeID = 0;
    uint32 ChallengeLevel = 0;
    uint32 Unk1 = 0;
    uint32 Unk2 = 0;
    uint32 Unk3 = 0;
    uint32 Unk4 = 0;
    uint32 Unk5 = 0;
    uint8 Unk6 = 0x80;
};

class Reset final : public ServerPacket
{
public:
    explicit Reset(uint32 mapId) : ServerPacket(SMSG_CHALLENGE_MODE_RESET, 4), MapID(mapId) { }

    WorldPacket const* Write() override;

    uint32 MapID = 0;
};

class UpdateDeathCount final : public ServerPacket
{
public:
    explicit UpdateDeathCount(int32 deathCount) : ServerPacket(SMSG_CHALLENGE_MODE_UPDATE_DEATH_COUNT, 4), NewDeathCount(deathCount) { }

    WorldPacket const* Write() override;

    int32 NewDeathCount = 0;
};

class Complete final : public ServerPacket
{
public:
    explicit Complete() : ServerPacket(SMSG_CHALLENGE_MODE_COMPLETE, 4 * 4 + 1) { }

    WorldPacket const* Write() override;

    uint32 Duration = 0;
    uint32 MapID = 0;
    uint32 ChallengeID = 0;
    uint32 ChallengeLevel = 0;
    uint8 Unk = 0x80;
};

class NewPlayerRecord final : public ServerPacket
{
public:
    explicit NewPlayerRecord() : ServerPacket(SMSG_CHALLENGE_MODE_NEW_PLAYER_RECORD, 4 * 3) { }

    WorldPacket const* Write() override;

    int32 ChallengeID = 0;
    int32 CompletionTime = 0;           // milliseconds
    uint32 ChallengeLevel = 0;
};

class RequestLeadersResult final : public ServerPacket
{
public:
    explicit RequestLeadersResult() : ServerPacket(SMSG_CHALLENGE_MODE_REQUEST_LEADERS_RESULT, 4 * 6) { }

    WorldPacket const* Write() override;

    int32 MapID = 0;
    int32 ChallengeID = 0;
    Timestamp<> LastGuildUpdate;
    Timestamp<> LastRealmUpdate;
    std::vector<ModeAttempt> GuildLeaders;
    std::vector<ModeAttempt> RealmLeaders;
};

// The per-map record of this message is not confirmed for build 26972, so it is only ever sent without records.
class AllMapStats final : public ServerPacket
{
public:
    explicit AllMapStats() : ServerPacket(SMSG_CHALLENGE_MODE_ALL_MAP_STATS, 4) { }

    WorldPacket const* Write() override;
};

class Rewards final : public ServerPacket
{
public:
    explicit Rewards() : ServerPacket(SMSG_CHALLENGE_MODE_REWARDS, 1) { }

    WorldPacket const* Write() override;

    bool IsWeeklyRewardAvailable = false;
};

class StartElapsedTimer final : public ServerPacket
{
public:
    explicit StartElapsedTimer() : ServerPacket(SMSG_START_ELAPSED_TIMER, 4 + 4) { }

    WorldPacket const* Write() override;

    int32 TimerID = 0;
    int32 CurrentDuration = 0;          // seconds
};
}

#endif // ARGUSCORE_CHALLENGE_MODE_PACKETS_H
