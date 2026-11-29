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

#include "ChallengeModePackets.h"

namespace WorldPackets::ChallengeMode
{
ByteBuffer& operator<<(ByteBuffer& data, ModeAttempt const& attempt)
{
    data << uint32(attempt.InstanceRealmAddress);
    data << uint32(attempt.AttemptID);
    data << int32(attempt.CompletionTime);
    data << attempt.CompletionDate;
    data << uint32(attempt.MedalEarned);
    data << uint32(attempt.Members.size());
    for (ModeAttempt::Member const& member : attempt.Members)
    {
        data << uint32(member.VirtualRealmAddress);
        data << uint32(member.NativeRealmAddress);
        data << member.Guid;
        data << int32(member.SpecializationID);
    }

    return data;
}

void StartRequest::Read()
{
    _worldPacket >> Bag;
    _worldPacket >> Slot;
    _worldPacket >> GobGUID;
}

void RequestLeaders::Read()
{
    _worldPacket >> MapID;
    _worldPacket >> LastGuildUpdate;
    _worldPacket >> LastRealmUpdate;
    _worldPacket >> ChallengeID;
}

WorldPacket const* ChangePlayerDifficultyResult::Write()
{
    _worldPacket.WriteBits(Result, 4);
    switch (Result)
    {
        case Cooldown:
            _worldPacket.WriteBit(InCooldown);
            _worldPacket.FlushBits();
            _worldPacket << uint32(CooldownReason);
            break;
        case Success:
            _worldPacket.FlushBits();
            _worldPacket << uint32(InstanceDifficultyID);
            _worldPacket << uint32(DifficultyRecID);
            break;
        default:
            _worldPacket.FlushBits();
            break;
    }

    return &_worldPacket;
}

WorldPacket const* Start::Write()
{
    _worldPacket << uint32(MapID);
    _worldPacket << uint32(ChallengeID);
    _worldPacket << uint32(ChallengeLevel);
    _worldPacket << uint32(Unk1);
    _worldPacket << uint32(Unk2);
    _worldPacket << uint32(Unk3);
    _worldPacket << uint32(Unk4);
    _worldPacket << uint32(Unk5);
    _worldPacket << uint8(Unk6);

    return &_worldPacket;
}

WorldPacket const* Reset::Write()
{
    _worldPacket << uint32(MapID);

    return &_worldPacket;
}

WorldPacket const* UpdateDeathCount::Write()
{
    _worldPacket << int32(NewDeathCount);

    return &_worldPacket;
}

WorldPacket const* Complete::Write()
{
    _worldPacket << uint32(Duration);
    _worldPacket << uint32(MapID);
    _worldPacket << uint32(ChallengeID);
    _worldPacket << uint32(ChallengeLevel);
    _worldPacket << uint8(Unk);

    return &_worldPacket;
}

WorldPacket const* NewPlayerRecord::Write()
{
    _worldPacket << int32(ChallengeID);
    _worldPacket << int32(CompletionTime);
    _worldPacket << uint32(ChallengeLevel);

    return &_worldPacket;
}

WorldPacket const* RequestLeadersResult::Write()
{
    _worldPacket << int32(MapID);
    _worldPacket << int32(ChallengeID);
    _worldPacket << LastGuildUpdate;
    _worldPacket << LastRealmUpdate;
    _worldPacket << uint32(GuildLeaders.size());
    _worldPacket << uint32(RealmLeaders.size());

    for (ModeAttempt const& attempt : GuildLeaders)
        _worldPacket << attempt;

    for (ModeAttempt const& attempt : RealmLeaders)
        _worldPacket << attempt;

    return &_worldPacket;
}

WorldPacket const* AllMapStats::Write()
{
    _worldPacket << uint32(0);

    return &_worldPacket;
}

WorldPacket const* Rewards::Write()
{
    _worldPacket.WriteBit(IsWeeklyRewardAvailable);
    _worldPacket.FlushBits();

    return &_worldPacket;
}

WorldPacket const* StartElapsedTimer::Write()
{
    _worldPacket << int32(TimerID);
    _worldPacket << int32(CurrentDuration);

    return &_worldPacket;
}
}
