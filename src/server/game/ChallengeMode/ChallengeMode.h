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

#ifndef ARGUSCORE_CHALLENGE_MODE_H
#define ARGUSCORE_CHALLENGE_MODE_H

#include "ChallengeModeMgr.h"

class Creature;
class InstanceMap;

// One Mythic Keystone run, owned by the InstanceMap it takes place in (InstanceMap::GetChallengeMode).
// An instance without a run has no object at all, which is the only state when ChallengeMode.Enable is off.
// Everything here runs on the thread that updates the instance; instances are never partitioned.
class TC_GAME_API ChallengeMode
{
public:
    enum class State : uint8
    {
        Countdown,
        Running,
        Completed
    };

    ChallengeMode(InstanceMap* map, MapChallengeModeEntry const* challenge, uint32 level, std::array<uint32, CHALLENGE_MODE_MAX_AFFIXES> const& affixes);

    // null if a keystone of this challenge and level can be started in the map right now
    static char const* GetStartError(InstanceMap* map, MapChallengeModeEntry const* challenge, uint32 level);

    // true while kills in this creature's instance must not generate loot
    static bool IsLootSuppressedFor(Creature const* creature);

    void Start();
    void Abort();
    void Update(uint32 diff);

    void OnPlayerEnter(Player* player);
    void OnPlayerLeave(Player* player);
    void OnPlayerDeath(Player* player);
    void OnScenarioCompleted();

    State GetState() const { return _state; }
    bool IsCompleted() const { return _state == State::Completed; }
    uint32 GetLevel() const { return _level; }
    MapChallengeModeEntry const* GetChallenge() const { return _challenge; }

    // seconds shown by the client timer: time since the countdown ended plus the death penalties
    uint32 GetElapsedSeconds() const;

private:
    void Complete();
    void ApplyAuras();
    void ApplyCreatureAura(Creature* creature) const;
    void ApplyPlayerAura(Player* player) const;
    bool IsScaledCreature(Creature const* creature) const;

    void SendDifficultyChange(Player* player, uint32 difficultyId) const;
    void SendStart(Player* player) const;
    void SendElapsedTimer(Player* player) const;
    void SendDeathCount(Player* player) const;
    void SendToPlayerOrMap(Player* player, WorldPacket const* packet) const;

    InstanceMap* _map;
    MapChallengeModeEntry const* _challenge;
    uint32 _level;
    std::array<uint32, CHALLENGE_MODE_MAX_AFFIXES> _affixes;
    State _state;
    int32 _countdownMs;
    uint32 _elapsedMs;
    uint32 _deaths;
    uint32 _auraCheckTimerMs;
};

#endif // ARGUSCORE_CHALLENGE_MODE_H
