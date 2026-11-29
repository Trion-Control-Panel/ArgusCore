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

#include "WorldSession.h"
#include "ChallengeMode.h"
#include "ChallengeModePackets.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameTime.h"
#include "Group.h"
#include "Item.h"
#include "Log.h"
#include "Map.h"
#include "Player.h"
#include "World.h"

namespace
{
void BuildModeAttempt(WorldPackets::ChallengeMode::ModeAttempt& attempt, ChallengeModeRunRecord const& run)
{
    uint32 const realmAddress = GetVirtualRealmAddress();

    attempt.InstanceRealmAddress = realmAddress;
    attempt.AttemptID = uint32(run.Id);
    attempt.CompletionTime = int32(run.DurationMs);
    attempt.CompletionDate.SetUtcTimeFromUnixTime(run.CompletedTime);
    attempt.MedalEarned = run.Level;
    attempt.Members.reserve(run.Members.size());
    for (ChallengeModeRunMember const& runMember : run.Members)
    {
        WorldPackets::ChallengeMode::ModeAttempt::Member& member = attempt.Members.emplace_back();
        member.VirtualRealmAddress = realmAddress;
        member.NativeRealmAddress = realmAddress;
        member.Guid = runMember.Guid;
        member.SpecializationID = runMember.SpecId;
    }
}
}

void WorldSession::HandleChallengeModeStart(WorldPackets::ChallengeMode::StartRequest& startRequest)
{
    if (!sChallengeModeMgr->IsEnabled())
        return;

    if (!_player->IsAlive() || _player->IsInCombat())
        return;

    GameObject* receptacle = _player->GetGameObjectIfCanInteractWith(startRequest.GobGUID, GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE);
    if (!receptacle)
    {
        TC_LOG_DEBUG("network", "WORLD: HandleChallengeModeStart - {} not found or {} can not interact with it.",
            startRequest.GobGUID.ToString(), _player->GetGUID().ToString());
        return;
    }

    InstanceMap* instanceMap = _player->GetMap()->ToInstanceMap();
    if (!instanceMap)
        return;

    // GetItemByPos validates bag and slot, both come straight from the client
    if (startRequest.Slot < 0 || startRequest.Slot > std::numeric_limits<uint8>::max())
        return;

    Item* keystone = _player->GetItemByPos(startRequest.Bag, uint8(startRequest.Slot));
    if (!keystone || keystone->GetOwnerGUID() != _player->GetGUID())
        return;

    ItemTemplate const* keystoneTemplate = keystone->GetTemplate();
    if (keystoneTemplate->GetClass() != ITEM_CLASS_REAGENT || keystoneTemplate->GetSubClass() != ITEM_SUBCLASS_KEYSTONE)
    {
        TC_LOG_DEBUG("network", "WORLD: HandleChallengeModeStart - {} tried to start a challenge with {} which is not a keystone.",
            _player->GetGUID().ToString(), keystone->GetGUID().ToString());
        return;
    }

    uint32 const challengeId = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID);
    uint32 const level = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL);
    std::array<uint32, CHALLENGE_MODE_MAX_AFFIXES> const affixes =
    {
        keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_1),
        keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_2),
        keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_3)
    };

    MapChallengeModeEntry const* challenge = sMapChallengeModeStore.LookupEntry(challengeId);
    if (!challenge)
    {
        TC_LOG_DEBUG("network", "WORLD: HandleChallengeModeStart - {} used a keystone with unknown challenge {}.", _player->GetGUID().ToString(), challengeId);
        return;
    }

    for (uint32 affix : affixes)
        if (affix && !sKeystoneAffixStore.LookupEntry(affix))
            return;

    // affixes are not implemented: a keystone that carries one is refused instead of being run without it
    if (affixes[0] || affixes[1] || affixes[2])
    {
        TC_LOG_DEBUG("network", "WORLD: HandleChallengeModeStart - {} used a keystone with affixes, not supported.", _player->GetGUID().ToString());
        return;
    }

    // a group runs the keystone of one of its members, and only while everybody in the instance belongs to it
    Group const* group = _player->GetGroup();
    for (MapReference const& ref : instanceMap->GetPlayers())
    {
        Player const* member = ref.GetSource();
        if (member != _player && !member->IsGameMaster() && (!group || member->GetGroup() != group))
            return;
    }

    if (char const* error = ChallengeMode::GetStartError(instanceMap, challenge, level))
    {
        TC_LOG_DEBUG("network", "WORLD: HandleChallengeModeStart - {} can not start challenge {} level {}: {}.",
            _player->GetGUID().ToString(), challengeId, level, error);
        return;
    }

    // the keystone is consumed, the run hands out a new one when it is completed
    _player->DestroyItem(startRequest.Bag, uint8(startRequest.Slot), true);
    sChallengeModeMgr->RemoveKeystoneData(_player->GetGUID());

    instanceMap->SetChallengeMode(std::make_unique<ChallengeMode>(instanceMap, challenge, level, affixes));
    instanceMap->GetChallengeMode()->Start();
}

void WorldSession::HandleResetChallengeMode(WorldPackets::ChallengeMode::ResetChallengeMode& /*resetChallengeMode*/)
{
    if (!sChallengeModeMgr->IsEnabled())
        return;

    InstanceMap* instanceMap = _player->GetMap()->ToInstanceMap();
    if (!instanceMap)
        return;

    ChallengeMode* challengeMode = instanceMap->GetChallengeMode();
    if (!challengeMode || challengeMode->IsCompleted())
        return;

    if (Group const* group = _player->GetGroup())
        if (!group->IsLeader(_player->GetGUID()))
            return;

    for (MapReference const& ref : instanceMap->GetPlayers())
        if (ref.GetSource()->IsInCombat())
            return;

    challengeMode->Abort();
    instanceMap->SetChallengeMode(nullptr);
}

void WorldSession::HandleChallengeModeRequestLeaders(WorldPackets::ChallengeMode::RequestLeaders& requestLeaders)
{
    if (!sChallengeModeMgr->IsEnabled())
        return;

    WorldPackets::ChallengeMode::RequestLeadersResult result;
    result.MapID = requestLeaders.MapID;
    result.ChallengeID = requestLeaders.ChallengeID;
    result.LastGuildUpdate = GameTime::GetGameTime();
    result.LastRealmUpdate = GameTime::GetGameTime();

    MapChallengeModeEntry const* challenge = requestLeaders.ChallengeID > 0 ? sMapChallengeModeStore.LookupEntry(uint32(requestLeaders.ChallengeID)) : nullptr;
    if (challenge && int32(challenge->MapID) == requestLeaders.MapID)
    {
        if (ChallengeModeRunPtr guildBest = sChallengeModeMgr->GetGuildBest(_player->GetGuildId(), challenge->ID))
            BuildModeAttempt(result.GuildLeaders.emplace_back(), *guildBest);

        if (ChallengeModeRunPtr realmBest = sChallengeModeMgr->GetRealmBest(challenge->ID))
            BuildModeAttempt(result.RealmLeaders.emplace_back(), *realmBest);
    }

    SendPacket(result.Write());
}

void WorldSession::HandleChallengeModeRequestMapStats(WorldPackets::ChallengeMode::RequestMapStats& /*requestMapStats*/)
{
    if (!sChallengeModeMgr->IsEnabled())
        return;

    SendPacket(WorldPackets::ChallengeMode::AllMapStats().Write());
}

void WorldSession::HandleGetChallengeModeRewards(WorldPackets::ChallengeMode::GetChallengeModeRewards& /*getChallengeModeRewards*/)
{
    if (!sChallengeModeMgr->IsEnabled())
        return;

    // the weekly chest is not implemented, so there is never a reward waiting
    SendPacket(WorldPackets::ChallengeMode::Rewards().Write());
}
