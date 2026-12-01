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

#include "BattlegroundScript.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "BattlegroundPackets.h"
#include "GameObject.h"
#include "Map.h"
#include "Player.h"
#include "ScriptMgr.h"

// Arathi Basin on its 7.3.5 map (529).
//
// The five nodes are capture point objects (GAMEOBJECT_TYPE_CAPTURE_POINT): 227420 Stables, 227522 Blacksmith, 227536 Farm,
// 227538 Gold Mine and 227544 Lumber Mill. The object itself keeps the node state (neutral, contested, controlled), runs the
// one minute capture timer, sends the assault / defend / capture texts of its template and writes its state into the world
// state the 7.3.5 client reads for the map icon (5834, 8799, 8808, 8809, 8805). This script counts the nodes, adds the
// resources and reacts to the game events the capture points send.
// Graveyards and spirit guides follow node control through conditions on those world states (database).
struct battleground_arathi_basin : BattlegroundScript
{
    // Tick interval and given points: case 0, 1, 2, 3, 4, 5 captured nodes
    static constexpr uint32 BG_AB_TickInterval = 2000;
    static constexpr uint32 BG_AB_TickPoints[6] = { 0, 2, 3, 4, 7, 60 };

    // resources a team has to gain for one bonus honor / reputation reward
    static constexpr uint32 NORMAL_HONOR_TICKS = 130;
    static constexpr uint32 WEEKEND_HONOR_TICKS = 100;
    static constexpr uint32 NORMAL_REPUTATION_TICKS = 160;
    static constexpr uint32 WEEKEND_REPUTATION_TICKS = 120;

    enum PvpStats
    {
        PVP_STAT_BASES_ASSAULTED                    = 122,
        PVP_STAT_BASES_DEFENDED                     = 123
    };

    enum Events
    {
        AB_EVENT_START_BATTLE                       = 9158  // Achievement: Let's Get This Done
    };

    enum Sounds
    {
        BG_AB_SOUND_NODE_CAPTURED_ALLIANCE          = 8173,
        BG_AB_SOUND_NODE_CAPTURED_HORDE             = 8213,
        BG_AB_SOUND_NODE_ASSAULTED_ALLIANCE         = 8212,
        BG_AB_SOUND_NODE_ASSAULTED_HORDE            = 8174,
        BG_AB_SOUND_NEAR_VICTORY_ALLIANCE           = 8456,
        BG_AB_SOUND_NEAR_VICTORY_HORDE              = 8457
    };

    enum BroadcastTexts
    {
        BG_AB_TEXT_ALLIANCE_NEAR_VICTORY            = 10598,
        BG_AB_TEXT_HORDE_NEAR_VICTORY               = 10599
    };

    enum Score
    {
        BG_AB_WARNING_NEAR_VICTORY_SCORE            = 1200,
        BG_AB_MAX_TEAM_SCORE                        = 1500
    };

    enum ObjectTypes
    {
        BG_AB_OBJECTID_ALLIANCE_DOOR                = 180255,
        BG_AB_OBJECTID_HORDE_DOOR                   = 180256
    };

    enum WorldStates
    {
        BG_AB_WS_OCCUPIED_BASES_HORDE               = 1778,
        BG_AB_WS_OCCUPIED_BASES_ALLY                = 1779,
        BG_AB_WS_RESOURCES_ALLY                     = 1776,
        BG_AB_WS_RESOURCES_HORDE                    = 1777,
        BG_AB_WS_RESOURCES_MAX                      = 1780,
        BG_AB_WS_RESOURCES_WARNING                  = 1955,

        BG_AB_WS_HAD_500_DISADVANTAGE_ALLIANCE      = 3644,
        BG_AB_WS_HAD_500_DISADVANTAGE_HORDE         = 3645
    };

    explicit battleground_arathi_basin(BattlegroundMap* map) : BattlegroundScript(map), _lastTick(0), _isInformedNearVictory(false)
    {
        bool const isBGWeekend = sBattlegroundMgr->IsBGWeekend(battleground->GetTypeID());

        _honorTics = (isBGWeekend) ? WEEKEND_HONOR_TICKS : NORMAL_HONOR_TICKS;
        _reputationTics = (isBGWeekend) ? WEEKEND_REPUTATION_TICKS : NORMAL_REPUTATION_TICKS;
        _honorScoreTics = { { 0, 0 } };
        _reputationScoreTics = { { 0, 0 } };
    }

    void OnInit() override
    {
        BattlegroundScript::OnInit();

        UpdateWorldState(BG_AB_WS_RESOURCES_MAX, BG_AB_MAX_TEAM_SCORE);
        UpdateWorldState(BG_AB_WS_RESOURCES_WARNING, BG_AB_WARNING_NEAR_VICTORY_SCORE);
    }

    void OnUpdate(uint32 diff) override
    {
        if (battleground->GetStatus() != STATUS_IN_PROGRESS)
            return;

        // Accumulate points
        _lastTick += diff;
        if (_lastTick > BG_AB_TickInterval)
        {
            _lastTick -= BG_AB_TickInterval;

            uint8 ally = 0, horde = 0;
            _CalculateTeamNodes(ally, horde);
            uint8 points[PVP_TEAMS_COUNT] = { ally, horde };

            for (uint8 team = 0; team < PVP_TEAMS_COUNT; ++team)
            {
                if (!points[team])
                    continue;

                battleground->AddPoint(team == TEAM_HORDE ? HORDE : ALLIANCE, BG_AB_TickPoints[points[team]]);
                _honorScoreTics[team] += BG_AB_TickPoints[points[team]];
                _reputationScoreTics[team] += BG_AB_TickPoints[points[team]];

                if (_reputationScoreTics[team] >= _reputationTics)
                {
                    (team == TEAM_ALLIANCE) ? battleground->RewardReputationToTeam(509, 10, ALLIANCE) : battleground->RewardReputationToTeam(510, 10, HORDE);
                    _reputationScoreTics[team] -= _reputationTics;
                }

                if (_honorScoreTics[team] >= _honorTics)
                {
                    battleground->RewardHonorToTeam(battleground->GetBonusHonorFromKill(1), (team == TEAM_ALLIANCE) ? ALLIANCE : HORDE);
                    _honorScoreTics[team] -= _honorTics;
                }

                if (battleground->GetTeamScore(static_cast<TeamId>(team)) > BG_AB_MAX_TEAM_SCORE)
                    battleground->SetTeamPoint(team == TEAM_HORDE ? HORDE : ALLIANCE, BG_AB_MAX_TEAM_SCORE);

                const uint32 teamScore = battleground->GetTeamScore(static_cast<TeamId>(team));
                if (!_isInformedNearVictory && teamScore > BG_AB_WARNING_NEAR_VICTORY_SCORE)
                {
                    if (team == TEAM_ALLIANCE)
                    {
                        battleground->SendBroadcastText(BG_AB_TEXT_ALLIANCE_NEAR_VICTORY, CHAT_MSG_BG_SYSTEM_NEUTRAL);
                        battleground->PlaySoundToAll(BG_AB_SOUND_NEAR_VICTORY_ALLIANCE);
                    }
                    else
                    {
                        battleground->SendBroadcastText(BG_AB_TEXT_HORDE_NEAR_VICTORY, CHAT_MSG_BG_SYSTEM_NEUTRAL);
                        battleground->PlaySoundToAll(BG_AB_SOUND_NEAR_VICTORY_HORDE);
                    }
                    _isInformedNearVictory = true;
                }

                if (team == TEAM_ALLIANCE)
                    UpdateWorldState(BG_AB_WS_RESOURCES_ALLY, teamScore);
                else
                    UpdateWorldState(BG_AB_WS_RESOURCES_HORDE, teamScore);

                // update achievement flags
                // we increased m_TeamScores[team] so we just need to check if it is 500 more than other teams resources
                uint8 otherTeam = (team + 1) % PVP_TEAMS_COUNT;
                if (teamScore > battleground->GetTeamScore(static_cast<TeamId>(otherTeam)) + 500)
                {
                    if (team == TEAM_ALLIANCE)
                        UpdateWorldState(BG_AB_WS_HAD_500_DISADVANTAGE_HORDE, 1);
                    else
                        UpdateWorldState(BG_AB_WS_HAD_500_DISADVANTAGE_ALLIANCE, 1);
                }
            }

            UpdateWorldState(BG_AB_WS_OCCUPIED_BASES_ALLY, ally);
            UpdateWorldState(BG_AB_WS_OCCUPIED_BASES_HORDE, horde);
        }

        // Test win condition
        if (battleground->GetTeamScore(TEAM_ALLIANCE) >= BG_AB_MAX_TEAM_SCORE && battleground->GetTeamScore(TEAM_HORDE) >= BG_AB_MAX_TEAM_SCORE)
            battleground->EndBattleground(TEAM_OTHER); // draw
        else if (battleground->GetTeamScore(TEAM_ALLIANCE) >= BG_AB_MAX_TEAM_SCORE)
            battleground->EndBattleground(ALLIANCE);
        else if (battleground->GetTeamScore(TEAM_HORDE) >= BG_AB_MAX_TEAM_SCORE)
            battleground->EndBattleground(HORDE);
    }

    void OnStart() override
    {
        for (ObjectGuid const& guid : _doors)
        {
            if (GameObject* gameObject = battlegroundMap->GetGameObject(guid))
            {
                gameObject->UseDoorOrButton();
                gameObject->DespawnOrUnsummon(3s);
            }
        }

        // Achievement: Let's Get This Done
        TriggerGameEvent(AB_EVENT_START_BATTLE);
    }

    void _CalculateTeamNodes(uint8& alliance, uint8& horde) const
    {
        alliance = 0;
        horde = 0;

        for (ObjectGuid const& guid : _capturePoints)
        {
            if (GameObject const* capturePoint = battlegroundMap->GetGameObject(guid))
            {
                int32 const wsValue = battlegroundMap->GetWorldStateValue(capturePoint->GetGOInfo()->capturePoint.worldState1);
                switch (WorldPackets::Battleground::BattlegroundCapturePointState(wsValue))
                {
                    case WorldPackets::Battleground::BattlegroundCapturePointState::AllianceCaptured:
                        ++alliance;
                        break;
                    case WorldPackets::Battleground::BattlegroundCapturePointState::HordeCaptured:
                        ++horde;
                        break;
                    default:
                        break;
                }
            }
        }
    }

    Team GetPrematureWinner() override
    {
        // How many bases each team owns
        uint8 ally = 0, horde = 0;
        _CalculateTeamNodes(ally, horde);

        if (ally > horde)
            return ALLIANCE;
        if (horde > ally)
            return HORDE;

        // If the values are equal, fall back to the original result (based on number of players on each team)
        return BattlegroundScript::GetPrematureWinner();
    }

    // The capture points send the game events of their template: source is the capture point, invoker the player who
    // assaulted or defended it (the capture point itself when its timer ran out).
    void ProcessEvent(WorldObject* source, uint32 eventId, WorldObject* invoker) override
    {
        GameObject const* capturePoint = Object::ToGameObject(source);
        if (!capturePoint || capturePoint->GetGoType() != GAMEOBJECT_TYPE_CAPTURE_POINT)
            return;

        GameObjectTemplate const* info = capturePoint->GetGOInfo();
        if (info->capturePoint.ContestedEventAlliance == eventId)
        {
            battleground->PlaySoundToAll(BG_AB_SOUND_NODE_ASSAULTED_ALLIANCE);
            if (Player* player = Object::ToPlayer(invoker))
                battleground->UpdatePvpStat(player, PVP_STAT_BASES_ASSAULTED, 1);
        }
        else if (info->capturePoint.ContestedEventHorde == eventId)
        {
            battleground->PlaySoundToAll(BG_AB_SOUND_NODE_ASSAULTED_HORDE);
            if (Player* player = Object::ToPlayer(invoker))
                battleground->UpdatePvpStat(player, PVP_STAT_BASES_ASSAULTED, 1);
        }
        else if (info->capturePoint.DefendedEventAlliance == eventId)
        {
            battleground->PlaySoundToAll(BG_AB_SOUND_NODE_CAPTURED_ALLIANCE);
            if (Player* player = Object::ToPlayer(invoker))
                battleground->UpdatePvpStat(player, PVP_STAT_BASES_DEFENDED, 1);
        }
        else if (info->capturePoint.DefendedEventHorde == eventId)
        {
            battleground->PlaySoundToAll(BG_AB_SOUND_NODE_CAPTURED_HORDE);
            if (Player* player = Object::ToPlayer(invoker))
                battleground->UpdatePvpStat(player, PVP_STAT_BASES_DEFENDED, 1);
        }
        else if (info->capturePoint.CaptureEventAlliance == eventId)
            battleground->PlaySoundToAll(BG_AB_SOUND_NODE_CAPTURED_ALLIANCE);
        else if (info->capturePoint.CaptureEventHorde == eventId)
            battleground->PlaySoundToAll(BG_AB_SOUND_NODE_CAPTURED_HORDE);
    }

    void OnGameObjectCreate(GameObject* gameObject) override
    {
        if (gameObject->GetGOInfo()->type == GAMEOBJECT_TYPE_CAPTURE_POINT)
            _capturePoints.push_back(gameObject->GetGUID());

        switch (gameObject->GetEntry())
        {
            case BG_AB_OBJECTID_ALLIANCE_DOOR:
            case BG_AB_OBJECTID_HORDE_DOOR:
                _doors.push_back(gameObject->GetGUID());
                break;
            default:
                break;
        }
    }

    void OnEnd(Team winner) override
    {
        BattlegroundScript::OnEnd(winner);

        // Win reward
        if (winner == ALLIANCE)
            battleground->RewardHonorToTeam(battleground->GetBonusHonorFromKill(1), ALLIANCE);
        if (winner == HORDE)
            battleground->RewardHonorToTeam(battleground->GetBonusHonorFromKill(1), HORDE);
        // Complete map_end rewards (even if no team wins)
        battleground->RewardHonorToTeam(battleground->GetBonusHonorFromKill(1), HORDE);
        battleground->RewardHonorToTeam(battleground->GetBonusHonorFromKill(1), ALLIANCE);
    }

private:
    uint32 _lastTick;
    std::array<uint32, PVP_TEAMS_COUNT> _honorScoreTics;
    std::array<uint32, PVP_TEAMS_COUNT> _reputationScoreTics;
    bool _isInformedNearVictory;
    uint32 _honorTics;
    uint32 _reputationTics;

    GuidVector _doors;
    GuidVector _capturePoints;
};

void AddSC_battleground_arathi_basin()
{
    // Map 529 is Arathi Basin's real map id (stable since Vanilla, same PVPZone02 map used by
    // every WoW patch through Legion). The previous id (2107) doesn't exist in sMapStore,
    // causing a "bad mapid" load failure at startup and silently leaving this fully-implemented
    // battleground unreachable - see ARGUSCORE_FIXES.md.
    RegisterBattlegroundMapScript(battleground_arathi_basin, 529);
}
