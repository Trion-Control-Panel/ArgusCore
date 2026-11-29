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

#include "ChallengeMode.h"
#include "ChallengeModePackets.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceLockMgr.h"
#include "InstanceScenario.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Map.h"
#include "MiscPackets.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScenarioMgr.h"
#include "SpellDefines.h"
#include "WorldPacket.h"

namespace
{
uint32 const AURA_CHECK_INTERVAL_MS = 1000;

// value both reference implementations send with the "cooldown" step that precedes the difficulty switch
uint32 const DIFFICULTY_CHANGE_COOLDOWN_REASON = 2766309915u;

template <class ObjectType>
struct ObjectCollector
{
    std::vector<ObjectType*>& Objects;

    void Visit(std::unordered_map<ObjectGuid, ObjectType*>& objects)
    {
        for (auto const& [guid, object] : objects)
            Objects.push_back(object);
    }

    template <class OtherType>
    void Visit(std::unordered_map<ObjectGuid, OtherType*>&) { }
};

std::vector<Creature*> CollectCreatures(InstanceMap* map)
{
    std::vector<Creature*> creatures;
    ObjectCollector<Creature> collector{ creatures };
    TypeContainerVisitor<ObjectCollector<Creature>, MapStoredObjectTypesContainer> visitor(collector);
    for (uint32 shard = 0; shard < map->GetObjectsStoreShardCount(); ++shard)
        visitor.Visit(map->GetObjectsStoreShard(shard));

    return creatures;
}
}

ChallengeMode::ChallengeMode(InstanceMap* map, MapChallengeModeEntry const* challenge, uint32 level,
    std::array<uint32, CHALLENGE_MODE_MAX_AFFIXES> const& affixes)
    : _map(map), _challenge(challenge), _level(level), _affixes(affixes), _state(State::Countdown),
    _countdownMs(int32(CHALLENGE_MODE_COUNTDOWN_SECONDS * IN_MILLISECONDS)), _elapsedMs(0), _deaths(0), _auraCheckTimerMs(0)
{
}

char const* ChallengeMode::GetStartError(InstanceMap* map, MapChallengeModeEntry const* challenge, uint32 level)
{
    if (!sChallengeModeMgr->IsEnabled())
        return "Mythic Keystone dungeons are disabled";

    if (map->GetChallengeMode())
        return "a keystone was already used in this instance";

    if (challenge->MapID != map->GetId() || map->GetDifficultyID() != DIFFICULTY_MYTHIC)
        return "wrong map or difficulty";

    if (level < CHALLENGE_MODE_MIN_KEYSTONE_LEVEL || !sChallengeModeMgr->GetHealthBonusPct(level) || !sChallengeModeMgr->GetDamageBonusPct(level))
        return "keystone level has no scaling data";

    if (!sChallengeModeMgr->IsStartableChallenge(challenge))
        return "no keystone scenario for this map in `scenarios`";

    if (InstanceLock const* instanceLock = map->GetInstanceLock())
        if (instanceLock->GetData()->CompletedEncountersMask)
            return "an encounter was already completed";

    if (InstanceScript const* instanceScript = map->GetInstanceScript())
    {
        if (instanceScript->IsEncounterInProgress())
            return "an encounter is in progress";

        for (uint32 i = 0; i < instanceScript->GetEncounterCount(); ++i)
            if (instanceScript->GetBossState(i) == DONE)
                return "an encounter was already completed";
    }

    for (MapReference const& ref : map->GetPlayers())
        if (ref.GetSource()->IsInCombat())
            return "a player is in combat";

    return nullptr;
}

bool ChallengeMode::IsLootSuppressedFor(Creature const* creature)
{
    if (!creature->IsInWorld())
        return false;

    InstanceMap const* instanceMap = creature->GetMap()->ToInstanceMap();
    return instanceMap && instanceMap->GetChallengeMode();
}

void ChallengeMode::Start()
{
    // the keystone scenario (enemy forces and bosses) replaces the one of the Mythic dungeon; its completion ends the run
    _map->SetInstanceScenario(sScenarioMgr->CreateInstanceScenario(_map, sChallengeModeMgr->GetChallengeScenarioId(_challenge, _map->GetTeamIdInInstance())));

    WorldPackets::ChallengeMode::ChangePlayerDifficultyResult cooldown(WorldPackets::ChallengeMode::ChangePlayerDifficultyResult::Cooldown);
    cooldown.CooldownReason = DIFFICULTY_CHANGE_COOLDOWN_REASON;
    _map->SendToPlayers(cooldown.Write());

    // creatures killed before the keystone was used come back while their corpse is still there
    for (Creature* creature : CollectCreatures(_map))
        if (creature->IsInWorld() && !creature->IsAlive() && IsScaledCreature(creature))
            creature->Respawn(true);

    if (AreaTriggerStruct const* entrance = sObjectMgr->GetMapEntranceTrigger(_map->GetId()))
    {
        _map->DoOnPlayers([entrance](Player* player)
        {
            if (player->IsAlive())
                player->NearTeleportTo(entrance->target_X, entrance->target_Y, entrance->target_Z, entrance->target_Orientation);
        });
    }

    SendDifficultyChange(nullptr, DIFFICULTY_MYTHIC_KEYSTONE);
    _map->SendToPlayers(WorldPackets::ChallengeMode::Reset(_map->GetId()).Write());

    WorldPackets::Misc::StartTimer startTimer;
    startTimer.Type = CountdownTimerType::ChallengeMode;
    startTimer.TotalTime = Seconds(CHALLENGE_MODE_COUNTDOWN_SECONDS);
    startTimer.TimeLeft = Seconds(CHALLENGE_MODE_COUNTDOWN_SECONDS);
    _map->SendToPlayers(startTimer.Write());

    SendStart(nullptr);
    ApplyAuras();

    TC_LOG_DEBUG("maps", "ChallengeMode: started challenge {} level {} in map {} instance {}", _challenge->ID, _level, _map->GetId(), _map->GetInstanceId());
}

void ChallengeMode::Abort()
{
    for (Creature* creature : CollectCreatures(_map))
        if (creature->IsInWorld())
            creature->RemoveAurasDueToSpell(SPELL_CHALLENGERS_MIGHT);

    _map->DoOnPlayers([](Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_CHALLENGERS_BURDEN);
    });

    _state = State::Completed;

    _map->SendToPlayers(WorldPackets::ChallengeMode::Reset(_map->GetId()).Write());
    SendDifficultyChange(nullptr, _map->GetDifficultyID());

    // back to the scenario of the Mythic dungeon, if it has one
    _map->SetInstanceScenario(sScenarioMgr->CreateInstanceScenarioForTeam(_map, _map->GetTeamIdInInstance()));

    TC_LOG_DEBUG("maps", "ChallengeMode: challenge {} level {} in map {} instance {} was reset", _challenge->ID, _level, _map->GetId(), _map->GetInstanceId());
}

void ChallengeMode::Update(uint32 diff)
{
    switch (_state)
    {
        case State::Countdown:
            _countdownMs -= int32(std::min<uint32>(diff, CHALLENGE_MODE_COUNTDOWN_SECONDS * IN_MILLISECONDS));
            if (_countdownMs > 0)
                break;

            _state = State::Running;
            _elapsedMs = 0;
            SendElapsedTimer(nullptr);
            break;
        case State::Running:
            _elapsedMs += diff;
            break;
        case State::Completed:
            return;
    }

    // death, evade and respawn drop the auras, and creatures spawned during the run never had them
    _auraCheckTimerMs += diff;
    if (_auraCheckTimerMs >= AURA_CHECK_INTERVAL_MS)
    {
        _auraCheckTimerMs = 0;
        ApplyAuras();
    }
}

void ChallengeMode::OnPlayerEnter(Player* player)
{
    if (_state == State::Completed)
        return;

    SendDifficultyChange(player, DIFFICULTY_MYTHIC_KEYSTONE);
    SendStart(player);

    if (_state == State::Countdown)
    {
        WorldPackets::Misc::StartTimer startTimer;
        startTimer.Type = CountdownTimerType::ChallengeMode;
        startTimer.TotalTime = Seconds(CHALLENGE_MODE_COUNTDOWN_SECONDS);
        startTimer.TimeLeft = Seconds(std::max(_countdownMs, 0) / IN_MILLISECONDS);
        player->SendDirectMessage(startTimer.Write());
    }
    else
    {
        SendElapsedTimer(player);
        SendDeathCount(player);
    }

    ApplyPlayerAura(player);
}

void ChallengeMode::OnPlayerLeave(Player* player)
{
    player->RemoveAurasDueToSpell(SPELL_CHALLENGERS_BURDEN);
}

void ChallengeMode::OnPlayerDeath(Player* /*player*/)
{
    if (_state != State::Running)
        return;

    ++_deaths;
    SendElapsedTimer(nullptr);
    SendDeathCount(nullptr);
}

void ChallengeMode::OnScenarioCompleted()
{
    if (_state == State::Running)
        Complete();
}

uint32 ChallengeMode::GetElapsedSeconds() const
{
    return _elapsedMs / IN_MILLISECONDS + _deaths * CHALLENGE_MODE_DEATH_PENALTY_SECONDS;
}

void ChallengeMode::Complete()
{
    _state = State::Completed;

    uint32 const durationSeconds = GetElapsedSeconds();

    // MapChallengeMode.db2 CriteriaCount holds the three time limits in seconds
    uint8 timerLevel = 0;
    for (int16 timeLimit : _challenge->CriteriaCount)
        if (timeLimit > 0 && uint32(timeLimit) > durationSeconds)
            ++timerLevel;

    ChallengeModeRunRecord record;
    record.ChallengeId = _challenge->ID;
    record.MapId = _map->GetId();
    record.Level = _level;
    record.Affixes = _affixes;
    record.DurationMs = _elapsedMs + _deaths * CHALLENGE_MODE_DEATH_PENALTY_SECONDS * IN_MILLISECONDS;
    record.CompletedTime = GameTime::GetGameTime();
    record.TimerLevel = timerLevel;
    record.Deaths = _deaths;

    std::unordered_map<ObjectGuid::LowType, uint32> guildMembers;
    _map->DoOnPlayers([&](Player* player)
    {
        if (player->IsGameMaster())
            return;

        ChallengeModeRunMember& member = record.Members.emplace_back();
        member.Guid = player->GetGUID();
        member.SpecId = uint16(player->GetPrimarySpecialization());

        if (ObjectGuid::LowType guildId = player->GetGuildId())
            ++guildMembers[guildId];
    });

    for (auto const& [guildId, count] : guildMembers)
        if (count >= CHALLENGE_MODE_GUILD_RUN_MIN_MEMBERS)
            record.GuildId = guildId;

    WorldPackets::ChallengeMode::Complete complete;
    complete.Duration = durationSeconds;
    complete.MapID = _map->GetId();
    complete.ChallengeID = _challenge->ID;
    complete.ChallengeLevel = _level + timerLevel;
    _map->SendToPlayers(complete.Write());

    uint32 const durationMs = record.DurationMs;
    ChallengeModeMgr::AddRunResult result;
    if (!record.Members.empty())
        result = sChallengeModeMgr->AddCompletedRun(std::move(record));

    // every participant without a keystone gets one: a random dungeon, raised by one level for each time limit that was beaten
    uint32 const newLevel = std::max<uint32>(_level + timerLevel, CHALLENGE_MODE_MIN_KEYSTONE_LEVEL);
    _map->DoOnPlayers([&](Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_CHALLENGERS_BURDEN);

        if (std::find(result.NewPersonalBest.begin(), result.NewPersonalBest.end(), player->GetGUID()) != result.NewPersonalBest.end())
        {
            WorldPackets::ChallengeMode::NewPlayerRecord newRecord;
            newRecord.ChallengeID = int32(_challenge->ID);
            newRecord.CompletionTime = int32(durationMs);
            newRecord.ChallengeLevel = _level;
            player->SendDirectMessage(newRecord.Write());
        }

        if (player->IsGameMaster())
            return;

        // highest level with scaling data
        uint32 level = newLevel;
        while (level > CHALLENGE_MODE_MIN_KEYSTONE_LEVEL && !sChallengeModeMgr->GetHealthBonusPct(level))
            --level;

        if (uint32 challengeId = sChallengeModeMgr->SelectRandomChallengeId())
            sChallengeModeMgr->GrantKeystone(player, challengeId, level);
    });

    TC_LOG_DEBUG("maps", "ChallengeMode: challenge {} level {} in map {} instance {} completed in {} s ({} deaths, {} time limits beaten)",
        _challenge->ID, _level, _map->GetId(), _map->GetInstanceId(), durationSeconds, _deaths, uint32(timerLevel));
}

bool ChallengeMode::IsScaledCreature(Creature const* creature) const
{
    if (creature->IsTrigger() || creature->IsCritter() || creature->IsControlledByPlayer())
        return false;

    return !creature->GetCharmerOrOwnerPlayerOrPlayerItself();
}

void ChallengeMode::ApplyAuras()
{
    std::vector<ObjectGuid> creatures;
    for (Creature* creature : CollectCreatures(_map))
        if (creature->IsInWorld() && creature->IsAlive() && IsScaledCreature(creature) && !creature->HasAura(SPELL_CHALLENGERS_MIGHT))
            creatures.push_back(creature->GetGUID());

    for (ObjectGuid const& guid : creatures)
        if (Creature* creature = _map->GetCreature(guid))
            ApplyCreatureAura(creature);

    _map->DoOnPlayers([this](Player* player)
    {
        if (player->IsAlive() && !player->HasAura(SPELL_CHALLENGERS_BURDEN))
            ApplyPlayerAura(player);
    });
}

void ChallengeMode::ApplyCreatureAura(Creature* creature) const
{
    // effect 0: health %, effect 1: damage %, effects 2-13: affix switches that default to 1 in the spell data.
    // No affix is implemented, so all of them are switched off.
    CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
    args.AddSpellMod(SPELLVALUE_BASE_POINT0, sChallengeModeMgr->GetHealthBonusPct(_level).value_or(0));
    args.AddSpellMod(SPELLVALUE_BASE_POINT1, sChallengeModeMgr->GetDamageBonusPct(_level).value_or(0));
    for (int32 effect = SPELLVALUE_BASE_POINT2; effect <= SPELLVALUE_BASE_POINT13; ++effect)
        args.AddSpellMod(SpellValueMod(effect), 0);

    creature->CastSpell(creature, SPELL_CHALLENGERS_MIGHT, args);
}

void ChallengeMode::ApplyPlayerAura(Player* player) const
{
    // effects 1-3 are affix switches (the third one is a threat modifier), all off
    CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
    args.AddSpellMod(SPELLVALUE_BASE_POINT1, 0);
    args.AddSpellMod(SPELLVALUE_BASE_POINT2, 0);
    args.AddSpellMod(SPELLVALUE_BASE_POINT3, 0);

    player->CastSpell(player, SPELL_CHALLENGERS_BURDEN, args);
}

void ChallengeMode::SendToPlayerOrMap(Player* player, WorldPacket const* packet) const
{
    if (player)
        player->SendDirectMessage(packet);
    else
        _map->SendToPlayers(packet);
}

void ChallengeMode::SendDifficultyChange(Player* player, uint32 difficultyId) const
{
    WorldPackets::ChallengeMode::ChangePlayerDifficultyResult result(WorldPackets::ChallengeMode::ChangePlayerDifficultyResult::Success);
    result.InstanceDifficultyID = _map->GetId();
    result.DifficultyRecID = difficultyId;
    SendToPlayerOrMap(player, result.Write());
}

void ChallengeMode::SendStart(Player* player) const
{
    WorldPackets::ChallengeMode::Start start;
    start.MapID = _map->GetId();
    start.ChallengeID = _challenge->ID;
    start.ChallengeLevel = _level;
    SendToPlayerOrMap(player, start.Write());
}

void ChallengeMode::SendElapsedTimer(Player* player) const
{
    WorldPackets::ChallengeMode::StartElapsedTimer timer;
    timer.TimerID = CHALLENGE_MODE_ELAPSED_TIMER_ID;
    timer.CurrentDuration = int32(GetElapsedSeconds());
    SendToPlayerOrMap(player, timer.Write());
}

void ChallengeMode::SendDeathCount(Player* player) const
{
    SendToPlayerOrMap(player, WorldPackets::ChallengeMode::UpdateDeathCount(int32(_deaths)).Write());
}
