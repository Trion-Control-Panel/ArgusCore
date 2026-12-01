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

#include "AreaTrigger.h"
#include "BattlegroundScript.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameTime.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuras.h"

// Warsong Gulch on its 7.3.5 map (489).
//
// The flags are the flag stand objects 179830 / 179831 (GAMEOBJECT_TYPE_FLAGSTAND) and their dropped forms 179785 / 179786
// (GAMEOBJECT_TYPE_FLAGDROP), carried with the auras 23335 "Alliance Flag" / 23333 "Horde Flag". A flag stand deletes itself
// when it is taken, so the two flags are created by this script (the Temple of Kotmogu orbs are handled the same way);
// doors, buffs, spirit guides and the two capture area triggers are database spawns.
struct battleground_warsong_gulch : BattlegroundScript
{
    enum Misc : uint32
    {
        MAX_TEAM_SCORE                          = 3,
        MATCH_DURATION                          = 20 * MINUTE * IN_MILLISECONDS,
        FLAG_RESPAWN_TIME                       = 23 * IN_MILLISECONDS,     // both flags, after a capture
        FLAG_DROP_TIME                          = 10 * IN_MILLISECONDS,     // a flag left on the ground returns to its base
        FLAG_ASSAULT_INTERVAL                   = 60 * IN_MILLISECONDS,     // one stack per minute while both flags are held
        FLAG_BRUTAL_ASSAULT_STACK_COUNT         = 5,
        FLAG_ASSAULT_MAX_STACK_COUNT            = 10
    };

    enum Spells : uint32
    {
        SPELL_HORDE_FLAG                        = 23333,    // carried by an Alliance player
        SPELL_HORDE_FLAG_DROP                   = 23334,    // summons 179786 at the carrier
        SPELL_ALLIANCE_FLAG                     = 23335,    // carried by a Horde player
        SPELL_ALLIANCE_FLAG_DROP                = 23336,    // summons 179785 at the carrier
        SPELL_FOCUSED_ASSAULT                   = 46392,
        SPELL_BRUTAL_ASSAULT                    = 46393
    };

    enum AreaTriggers : uint32
    {
        AT_CAPTURE_POINT_ALLIANCE               = 30,
        AT_CAPTURE_POINT_HORDE                  = 31
    };

    enum Events : uint32
    {
        EVENT_START_BATTLE                      = 35912
    };

    enum PvpStats : uint32
    {
        PVP_STAT_FLAG_CAPTURES                  = 42,
        PVP_STAT_FLAG_RETURNS                   = 44
    };

    enum WorldStates : int32
    {
        WORLD_STATE_ALLIANCE_FLAG_STATE         = 1545,     // 0 in base, 1 carried, -1 on the ground
        WORLD_STATE_HORDE_FLAG_STATE            = 1546,
        WORLD_STATE_FLAG_CAPTURES_ALLIANCE      = 1581,
        WORLD_STATE_FLAG_CAPTURES_HORDE         = 1582,
        WORLD_STATE_HORDE_CARRIES_FLAG          = 2338,     // 2 while a Horde player carries the Alliance flag, else 1
        WORLD_STATE_ALLIANCE_CARRIES_FLAG       = 2339,     // 2 while an Alliance player carries the Horde flag, else 1
        WORLD_STATE_STATE_TIMER                 = 4248,
        WORLD_STATE_STATE_TIMER_ACTIVE          = 4247
    };

    enum Texts : uint32
    {
        TEXT_CAPTURED_HORDE_FLAG                = 9801,
        TEXT_CAPTURED_ALLIANCE_FLAG             = 9802,
        TEXT_FLAGS_PLACED                       = 9803,
        TEXT_ALLIANCE_FLAG_PICKED_UP            = 9804,
        TEXT_ALLIANCE_FLAG_DROPPED              = 9805,
        TEXT_HORDE_FLAG_DROPPED                 = 9806,
        TEXT_HORDE_FLAG_PICKED_UP               = 9807,
        TEXT_ALLIANCE_FLAG_RETURNED             = 9808,
        TEXT_HORDE_FLAG_RETURNED                = 9809
    };

    enum Sounds : uint32
    {
        SOUND_FLAG_CAPTURED_ALLIANCE            = 8173,
        SOUND_FLAG_CAPTURED_HORDE               = 8213,
        SOUND_FLAG_RETURNED                     = 8192,
        SOUND_HORDE_FLAG_PICKED_UP              = 8212,
        SOUND_ALLIANCE_FLAG_PICKED_UP           = 8174,
        SOUND_FLAGS_RESPAWNED                   = 8232
    };

    enum GameObjects : uint32
    {
        OBJECT_DOOR_HORDE_1                     = 179916,
        OBJECT_DOOR_HORDE_2                     = 179917,
        OBJECT_DOOR_ALLIANCE_1                  = 179918,
        OBJECT_DOOR_ALLIANCE_2                  = 179919,
        OBJECT_DOOR_ALLIANCE_3                  = 179920,
        OBJECT_DOOR_ALLIANCE_4                  = 179921,
        OBJECT_GHOST_GATE                       = 180322,
        OBJECT_ALLIANCE_FLAG_IN_BASE            = 179830,
        OBJECT_HORDE_FLAG_IN_BASE               = 179831,
        OBJECT_ALLIANCE_FLAG_ON_GROUND          = 179785,
        OBJECT_HORDE_FLAG_ON_GROUND             = 179786
    };

    enum class FlagLocation : uint8
    {
        InBase,
        OnPlayer,
        OnGround,
        WaitRespawn
    };

    static constexpr std::array<std::array<uint32, 3>, 2> HONOR_REWARDS =
    {{
        { 20, 40, 40 },
        { 60, 40, 80 }
    }};

    // indexed by TeamId of the flag's owner
    static constexpr std::array<Position, PVP_TEAMS_COUNT> FLAG_POSITIONS =
    {{
        { 1540.423f, 1481.325f, 351.8284f, 3.089233f },
        { 916.0226f, 1434.405f, 345.413f, 0.01745329f }
    }};

    explicit battleground_warsong_gulch(BattlegroundMap* map) : BattlegroundScript(map), _lastFlagCaptureTeam(TEAM_OTHER), _matchTime(0),
        _flagsRespawnTimer(0), _bothFlagsKept(false), _assaultTimer(0), _assaultStackCount(0)
    {
        _flagLocation = { FlagLocation::WaitRespawn, FlagLocation::WaitRespawn };
        _flagDropTimer = { 0, 0 };

        if (sBattlegroundMgr->IsBGWeekend(battleground->GetTypeID()))
        {
            _reputationCapture = 45;
            _honorWinKills = 3;
            _honorEndKills = 4;
        }
        else
        {
            _reputationCapture = 35;
            _honorWinKills = 1;
            _honorEndKills = 2;
        }
    }

    void OnInit() override
    {
        BattlegroundScript::OnInit();

        UpdateWorldState(WORLD_STATE_ALLIANCE_FLAG_STATE, 0);
        UpdateWorldState(WORLD_STATE_HORDE_FLAG_STATE, 0);
    }

    void OnUpdate(uint32 diff) override
    {
        BattlegroundScript::OnUpdate(diff);

        if (battleground->GetStatus() != STATUS_IN_PROGRESS)
            return;

        _matchTime += diff;
        if (_matchTime >= MATCH_DURATION)
        {
            EndByTimeLimit();
            return;
        }

        // both flags come back together after a capture
        if (_flagsRespawnTimer)
        {
            if (_flagsRespawnTimer <= diff)
            {
                _flagsRespawnTimer = 0;
                for (TeamId flagTeam : { TEAM_ALLIANCE, TEAM_HORDE })
                    if (_flagLocation[flagTeam] == FlagLocation::WaitRespawn)
                        PlaceFlagInBase(flagTeam);

                battleground->SendBroadcastText(TEXT_FLAGS_PLACED, CHAT_MSG_BG_SYSTEM_NEUTRAL);
                battleground->PlaySoundToAll(SOUND_FLAGS_RESPAWNED);
                HandleFlagRoomCapturePoint();
            }
            else
                _flagsRespawnTimer -= diff;
        }

        for (TeamId flagTeam : { TEAM_ALLIANCE, TEAM_HORDE })
        {
            // a capture made from here can end the match
            if (battleground->GetStatus() != STATUS_IN_PROGRESS)
                return;

            switch (_flagLocation[flagTeam])
            {
                case FlagLocation::OnGround:
                    // nobody touched the dropped flag: it returns to its base
                    if (_flagDropTimer[flagTeam] <= diff)
                    {
                        RemoveDroppedFlag(flagTeam);
                        PlaceFlagInBase(flagTeam);
                        battleground->SendBroadcastText(TEXT_FLAGS_PLACED, CHAT_MSG_BG_SYSTEM_NEUTRAL);
                        battleground->PlaySoundToAll(SOUND_FLAGS_RESPAWNED);
                        HandleFlagRoomCapturePoint();
                    }
                    else
                        _flagDropTimer[flagTeam] -= diff;
                    break;
                case FlagLocation::OnPlayer:
                {
                    // the carrier aura is the flag: when it is gone (death, cancel, mount, leaving) the flag is dropped
                    Player* carrier = ObjectAccessor::GetPlayer(battlegroundMap, _flagKeepers[flagTeam]);
                    if (!carrier || !carrier->HasAura(GetFlagSpell(flagTeam)))
                        DropFlag(flagTeam, carrier);
                    break;
                }
                default:
                    break;
            }
        }

        if (battleground->GetStatus() != STATUS_IN_PROGRESS)
            return;

        if (_bothFlagsKept)
        {
            _assaultTimer += diff;
            if (_assaultTimer >= FLAG_ASSAULT_INTERVAL)
            {
                _assaultTimer -= FLAG_ASSAULT_INTERVAL;
                if (_assaultStackCount < FLAG_ASSAULT_MAX_STACK_COUNT)
                {
                    ++_assaultStackCount;

                    // update assault debuff stacks
                    DoForFlagKeepers([&](Player* player) -> void
                    {
                        ApplyAssaultDebuffToPlayer(player);
                    });
                }
            }
        }
    }

    void OnStart() override
    {
        BattlegroundScript::OnStart();
        for (ObjectGuid const& door : _doors)
        {
            if (GameObject* gameObject = battlegroundMap->GetGameObject(door))
            {
                gameObject->UseDoorOrButton();
                gameObject->DespawnOrUnsummon(3s);
            }
        }

        for (ObjectGuid const& ghostGate : _ghostGates)
            if (GameObject* gameObject = battlegroundMap->GetGameObject(ghostGate))
                gameObject->DespawnOrUnsummon();

        PlaceFlagInBase(TEAM_ALLIANCE);
        PlaceFlagInBase(TEAM_HORDE);

        _matchTime = 0;
        UpdateWorldState(WORLD_STATE_STATE_TIMER_ACTIVE, 1);
        UpdateWorldState(WORLD_STATE_STATE_TIMER, std::chrono::system_clock::to_time_t(GameTime::GetSystemTime() + 20min));

        // players joining later are not eligibles
        TriggerGameEvent(EVENT_START_BATTLE);
    }

    void OnEnd(Team winner) override
    {
        BattlegroundScript::OnEnd(winner);

        // nobody keeps a flag after the match
        for (TeamId flagTeam : { TEAM_ALLIANCE, TEAM_HORDE })
        {
            ObjectGuid const carrierGuid = _flagKeepers[flagTeam];
            _flagKeepers[flagTeam].Clear();
            if (Player* carrier = ObjectAccessor::GetPlayer(battlegroundMap, carrierGuid))
            {
                carrier->RemoveAurasDueToSpell(GetFlagSpell(flagTeam));
                RemoveAssaultDebuffFromPlayer(carrier);
            }
        }

        _bothFlagsKept = false;
        UpdateWorldState(WORLD_STATE_STATE_TIMER_ACTIVE, 0);

        // Win reward
        if (winner == ALLIANCE)
            battleground->RewardHonorToTeam(battleground->GetBonusHonorFromKill(_honorWinKills), ALLIANCE);
        if (winner == HORDE)
            battleground->RewardHonorToTeam(battleground->GetBonusHonorFromKill(_honorWinKills), HORDE);

        // Complete map_end rewards (even if no team wins)
        battleground->RewardHonorToTeam(battleground->GetBonusHonorFromKill(_honorEndKills), ALLIANCE);
        battleground->RewardHonorToTeam(battleground->GetBonusHonorFromKill(_honorEndKills), HORDE);
    }

    void OnPlayerKilled(Player* victim, Player* killer) override
    {
        BattlegroundScript::OnPlayerKilled(victim, killer);

        if (battleground->GetStatus() != STATUS_IN_PROGRESS)
            return;

        for (TeamId flagTeam : { TEAM_ALLIANCE, TEAM_HORDE })
            if (_flagLocation[flagTeam] == FlagLocation::OnPlayer && _flagKeepers[flagTeam] == victim->GetGUID())
                DropFlag(flagTeam, victim);
    }

    void EndByTimeLimit()
    {
        uint32 const allianceScore = battleground->GetTeamScore(TEAM_ALLIANCE);
        uint32 const hordeScore = battleground->GetTeamScore(TEAM_HORDE);

        if (allianceScore > hordeScore)
            battleground->EndBattleground(ALLIANCE);
        else if (hordeScore > allianceScore)
            battleground->EndBattleground(HORDE);
        else if (allianceScore == 0)                            // no one scored - result is tie
            battleground->EndBattleground(TEAM_OTHER);
        else                                                    // team score equal, winner is the team that scored the last flag
            battleground->EndBattleground(_lastFlagCaptureTeam);
    }

    static constexpr uint32 GetFlagSpell(TeamId flagTeam)
    {
        return flagTeam == TEAM_ALLIANCE ? SPELL_ALLIANCE_FLAG : SPELL_HORDE_FLAG;
    }

    template <std::invocable<Player*> Action>
    void DoForFlagKeepers(Action const& action) const
    {
        for (ObjectGuid const& carrierGuid : _flagKeepers)
            if (Player* carrier = ObjectAccessor::GetPlayer(battlegroundMap, carrierGuid))
                action(carrier);
    }

    void ResetAssaultDebuff()
    {
        _bothFlagsKept = false;
        _assaultStackCount = 0;
        _assaultTimer = 0;
        DoForFlagKeepers([&](Player* player) -> void
        {
            RemoveAssaultDebuffFromPlayer(player);
        });
    }

    void ApplyAssaultDebuffToPlayer(Player* player) const
    {
        if (_assaultStackCount == 0)
            return;

        uint32 spellId = SPELL_FOCUSED_ASSAULT;
        if (_assaultStackCount >= FLAG_BRUTAL_ASSAULT_STACK_COUNT)
        {
            player->RemoveAurasDueToSpell(SPELL_FOCUSED_ASSAULT);
            spellId = SPELL_BRUTAL_ASSAULT;
        }

        Aura* aura = player->GetAura(spellId);
        if (!aura)
        {
            player->CastSpell(player, spellId, true);
            aura = player->GetAura(spellId);
        }

        if (aura)
            aura->SetStackAmount(_assaultStackCount);
    }

    void RemoveAssaultDebuffFromPlayer(Player* player) const
    {
        player->RemoveAurasDueToSpell(SPELL_FOCUSED_ASSAULT);
        player->RemoveAurasDueToSpell(SPELL_BRUTAL_ASSAULT);
    }

    void UpdateFlagWorldStates(TeamId flagTeam) const
    {
        int32 flagState = 0;
        if (_flagLocation[flagTeam] == FlagLocation::OnPlayer)
            flagState = 1;
        else if (_flagLocation[flagTeam] == FlagLocation::OnGround)
            flagState = -1;

        // the score row of a team is highlighted while that team carries the enemy flag
        int32 const carriedState = _flagLocation[flagTeam] == FlagLocation::OnPlayer ? 2 : 1;
        if (flagTeam == TEAM_ALLIANCE)
        {
            UpdateWorldState(WORLD_STATE_ALLIANCE_FLAG_STATE, flagState);
            UpdateWorldState(WORLD_STATE_HORDE_CARRIES_FLAG, carriedState);
        }
        else
        {
            UpdateWorldState(WORLD_STATE_HORDE_FLAG_STATE, flagState);
            UpdateWorldState(WORLD_STATE_ALLIANCE_CARRIES_FLAG, carriedState);
        }
    }

    void UpdateTeamScore(TeamId team) const
    {
        if (team == TEAM_ALLIANCE)
            UpdateWorldState(WORLD_STATE_FLAG_CAPTURES_ALLIANCE, battleground->GetTeamScore(team));
        else
            UpdateWorldState(WORLD_STATE_FLAG_CAPTURES_HORDE, battleground->GetTeamScore(team));
    }

    // creates the flag stand of a team at its base; the state changes that go with it are done by PlaceFlagInBase
    void SpawnBaseFlag(TeamId flagTeam)
    {
        if (battlegroundMap->GetGameObject(_baseFlags[flagTeam]))
            return;

        Position const& position = FLAG_POSITIONS[flagTeam];
        uint32 const entry = flagTeam == TEAM_ALLIANCE ? OBJECT_ALLIANCE_FLAG_IN_BASE : OBJECT_HORDE_FLAG_IN_BASE;
        QuaternionData const rotation = QuaternionData::fromEulerAnglesZYX(position.GetOrientation(), 0.f, 0.f);
        GameObject* flag = GameObject::CreateGameObject(entry, battlegroundMap, position, rotation, 255, GO_STATE_READY);
        if (!flag)
            return;

        flag->SetSpawnedByDefault(false);
        flag->SetRespawnTime(7200);
        if (!battlegroundMap->AddToMap(flag))
        {
            delete flag;
            return;
        }

        _baseFlags[flagTeam] = flag->GetGUID();
    }

    void RemoveBaseFlag(TeamId flagTeam)
    {
        ObjectGuid const flagGuid = _baseFlags[flagTeam];
        _baseFlags[flagTeam].Clear();
        if (GameObject* flag = battlegroundMap->GetGameObject(flagGuid))
            flag->Delete();
    }

    void RemoveDroppedFlag(TeamId flagTeam)
    {
        ObjectGuid const flagGuid = _droppedFlags[flagTeam];
        _droppedFlags[flagTeam].Clear();
        if (GameObject* flag = battlegroundMap->GetGameObject(flagGuid))
            flag->Delete();
    }

    void PlaceFlagInBase(TeamId flagTeam)
    {
        _flagKeepers[flagTeam].Clear();
        _flagDropTimer[flagTeam] = 0;
        _flagLocation[flagTeam] = FlagLocation::InBase;
        SpawnBaseFlag(flagTeam);
        UpdateFlagWorldStates(flagTeam);
        ResetAssaultDebuff();
    }

    bool PickUpFlag(TeamId flagTeam, Player* player)
    {
        uint32 const flagSpell = GetFlagSpell(flagTeam);
        player->RemoveAurasByType(SPELL_AURA_MOD_STEALTH);
        player->RemoveAurasByType(SPELL_AURA_MOD_INVISIBILITY);
        player->CastSpell(player, flagSpell, true);
        if (!player->HasAura(flagSpell))
            return false;

        TeamId const otherFlagTeam = GetOtherTeam(flagTeam);

        _flagKeepers[flagTeam] = player->GetGUID();
        _flagDropTimer[flagTeam] = 0;
        _flagLocation[flagTeam] = FlagLocation::OnPlayer;
        UpdateFlagWorldStates(flagTeam);

        if (flagTeam == TEAM_ALLIANCE)
        {
            battleground->SendBroadcastText(TEXT_ALLIANCE_FLAG_PICKED_UP, CHAT_MSG_BG_SYSTEM_HORDE, player);
            battleground->PlaySoundToAll(SOUND_ALLIANCE_FLAG_PICKED_UP);
        }
        else
        {
            battleground->SendBroadcastText(TEXT_HORDE_FLAG_PICKED_UP, CHAT_MSG_BG_SYSTEM_ALLIANCE, player);
            battleground->PlaySoundToAll(SOUND_HORDE_FLAG_PICKED_UP);
        }

        if (_flagLocation[otherFlagTeam] == FlagLocation::OnPlayer)
            _bothFlagsKept = true;

        ApplyAssaultDebuffToPlayer(player);
        player->RemoveAurasWithInterruptFlags(SpellAuraInterruptFlags::PvPActive);
        return true;
    }

    // player is the carrier who lost the flag; nullptr when the carrier is no longer on the map
    void DropFlag(TeamId flagTeam, Player* player)
    {
        _flagKeepers[flagTeam].Clear();

        if (player)
        {
            player->RemoveAurasDueToSpell(GetFlagSpell(flagTeam));
            RemoveAssaultDebuffFromPlayer(player);
        }

        if (!player || !player->IsInWorld() || player->GetMap() != battlegroundMap)
        {
            PlaceFlagInBase(flagTeam);
            battleground->SendBroadcastText(TEXT_FLAGS_PLACED, CHAT_MSG_BG_SYSTEM_NEUTRAL);
            battleground->PlaySoundToAll(SOUND_FLAGS_RESPAWNED);
            HandleFlagRoomCapturePoint();
            return;
        }

        _flagLocation[flagTeam] = FlagLocation::OnGround;
        _flagDropTimer[flagTeam] = FLAG_DROP_TIME;
        _droppedFlags[flagTeam].Clear();

        // the drop spell summons the dropped flag at the carrier, OnGameObjectCreate records it
        player->CastSpell(player, flagTeam == TEAM_ALLIANCE ? SPELL_ALLIANCE_FLAG_DROP : SPELL_HORDE_FLAG_DROP, true);
        if (_droppedFlags[flagTeam].IsEmpty())
        {
            uint32 const entry = flagTeam == TEAM_ALLIANCE ? OBJECT_ALLIANCE_FLAG_ON_GROUND : OBJECT_HORDE_FLAG_ON_GROUND;
            if (GameObject* flag = GameObject::CreateGameObject(entry, battlegroundMap, player->GetPosition(),
                QuaternionData::fromEulerAnglesZYX(player->GetOrientation(), 0.f, 0.f), 255, GO_STATE_READY))
            {
                if (!battlegroundMap->AddToMap(flag))
                    delete flag;
            }
        }

        if (_droppedFlags[flagTeam].IsEmpty())
        {
            // no dropped flag could be created: do not lose the flag
            PlaceFlagInBase(flagTeam);
            battleground->SendBroadcastText(TEXT_FLAGS_PLACED, CHAT_MSG_BG_SYSTEM_NEUTRAL);
            battleground->PlaySoundToAll(SOUND_FLAGS_RESPAWNED);
            HandleFlagRoomCapturePoint();
            return;
        }

        player->CastSpell(player, flagTeam == TEAM_ALLIANCE ? SPELL_RECENTLY_DROPPED_ALLIANCE_FLAG : SPELL_RECENTLY_DROPPED_HORDE_FLAG, true);
        UpdateFlagWorldStates(flagTeam);

        if (flagTeam == TEAM_ALLIANCE)
            battleground->SendBroadcastText(TEXT_ALLIANCE_FLAG_DROPPED, CHAT_MSG_BG_SYSTEM_ALLIANCE, player);
        else
            battleground->SendBroadcastText(TEXT_HORDE_FLAG_DROPPED, CHAT_MSG_BG_SYSTEM_HORDE, player);
    }

    // a player clicked a flag that lies on the ground: its own team returns it, the other team takes it
    void HandleDroppedFlagUsed(TeamId flagTeam, GameObject const* droppedFlag, Player* player)
    {
        if (battleground->GetStatus() != STATUS_IN_PROGRESS)
            return;

        if (_flagLocation[flagTeam] != FlagLocation::OnGround || droppedFlag->GetGUID() != _droppedFlags[flagTeam])
            return;

        if (!battleground->IsPlayerInBattleground(player->GetGUID()))
            return;

        // the dropped flag deletes itself after this event
        _droppedFlags[flagTeam].Clear();

        Team const team = battleground->GetPlayerTeam(player->GetGUID());
        if (Battleground::GetTeamIndexByTeamId(team) == flagTeam)
        {
            PlaceFlagInBase(flagTeam);
            battleground->UpdatePvpStat(player, PVP_STAT_FLAG_RETURNS, 1);      // +1 flag returns

            if (flagTeam == TEAM_ALLIANCE)
                battleground->SendBroadcastText(TEXT_ALLIANCE_FLAG_RETURNED, CHAT_MSG_BG_SYSTEM_ALLIANCE, player);
            else
                battleground->SendBroadcastText(TEXT_HORDE_FLAG_RETURNED, CHAT_MSG_BG_SYSTEM_HORDE, player);

            battleground->PlaySoundToAll(SOUND_FLAG_RETURNED);
            HandleFlagRoomCapturePoint();
        }
        else if (!PickUpFlag(flagTeam, player))
        {
            PlaceFlagInBase(flagTeam);
            battleground->SendBroadcastText(TEXT_FLAGS_PLACED, CHAT_MSG_BG_SYSTEM_NEUTRAL);
            battleground->PlaySoundToAll(SOUND_FLAGS_RESPAWNED);
            HandleFlagRoomCapturePoint();
        }
    }

    // a carrier who waits on its capture point scores as soon as its own flag is back
    void HandleFlagRoomCapturePoint()
    {
        for (TeamId flagTeam : { TEAM_ALLIANCE, TEAM_HORDE })
        {
            if (_flagLocation[flagTeam] != FlagLocation::OnPlayer)
                continue;

            Player* carrier = ObjectAccessor::GetPlayer(battlegroundMap, _flagKeepers[flagTeam]);
            if (!carrier)
                continue;

            if (AreaTrigger* trigger = battlegroundMap->GetAreaTrigger(_capturePointAreaTriggers[GetOtherTeam(flagTeam)]))
                if (trigger->GetInsideUnits().contains(carrier->GetGUID()))
                    if (CanCaptureFlag(trigger, carrier))
                        OnCaptureFlag(trigger, carrier);
        }
    }

    void OnGameObjectCreate(GameObject* gameObject) override
    {
        BattlegroundScript::OnGameObjectCreate(gameObject);
        switch (gameObject->GetEntry())
        {
            case OBJECT_DOOR_HORDE_1:
            case OBJECT_DOOR_HORDE_2:
            case OBJECT_DOOR_ALLIANCE_1:
            case OBJECT_DOOR_ALLIANCE_2:
            case OBJECT_DOOR_ALLIANCE_3:
            case OBJECT_DOOR_ALLIANCE_4:
                _doors.push_back(gameObject->GetGUID());
                break;
            case OBJECT_GHOST_GATE:
                _ghostGates.push_back(gameObject->GetGUID());
                break;
            case OBJECT_ALLIANCE_FLAG_ON_GROUND:
                _droppedFlags[TEAM_ALLIANCE] = gameObject->GetGUID();
                break;
            case OBJECT_HORDE_FLAG_ON_GROUND:
                _droppedFlags[TEAM_HORDE] = gameObject->GetGUID();
                break;
            default:
                break;
        }
    }

    void OnAreaTriggerCreate(AreaTrigger* areaTrigger) override
    {
        BattlegroundScript::OnAreaTriggerCreate(areaTrigger);
        if (!areaTrigger->IsStaticSpawn())
            return;

        switch (areaTrigger->GetEntry())
        {
            case AT_CAPTURE_POINT_ALLIANCE:
                _capturePointAreaTriggers[TEAM_ALLIANCE] = areaTrigger->GetGUID();
                break;
            case AT_CAPTURE_POINT_HORDE:
                _capturePointAreaTriggers[TEAM_HORDE] = areaTrigger->GetGUID();
                break;
            default:
                break;
        }
    }

    // a player clicked a flag that stands in its base (go_battleground_flag_stand)
    void OnFlagTaken(GameObject* flag, Player* player) override
    {
        BattlegroundScript::OnFlagTaken(flag, player);

        if (battleground->GetStatus() != STATUS_IN_PROGRESS)
            return;

        TeamId flagTeam;
        switch (flag->GetEntry())
        {
            case OBJECT_ALLIANCE_FLAG_IN_BASE:
                flagTeam = TEAM_ALLIANCE;
                break;
            case OBJECT_HORDE_FLAG_IN_BASE:
                flagTeam = TEAM_HORDE;
                break;
            default:
                return;
        }

        if (_flagLocation[flagTeam] != FlagLocation::InBase || flag->GetGUID() != _baseFlags[flagTeam])
            return;

        if (!battleground->IsPlayerInBattleground(player->GetGUID()))
            return;

        // a team does not take its own flag
        if (Battleground::GetTeamIndexByTeamId(battleground->GetPlayerTeam(player->GetGUID())) == flagTeam)
            return;

        if (PickUpFlag(flagTeam, player))
            RemoveBaseFlag(flagTeam);
    }

    void ProcessEvent(WorldObject* obj, uint32 eventId, WorldObject* invoker) override
    {
        BattlegroundScript::ProcessEvent(obj, eventId, invoker);

        GameObject const* gameObject = Object::ToGameObject(obj);
        Player* player = Object::ToPlayer(invoker);
        if (!gameObject || !player)
            return;

        if (gameObject->GetGoType() != GAMEOBJECT_TYPE_FLAGDROP || gameObject->GetGOInfo()->flagDrop.eventID != eventId)
            return;

        switch (gameObject->GetEntry())
        {
            case OBJECT_ALLIANCE_FLAG_ON_GROUND:
                HandleDroppedFlagUsed(TEAM_ALLIANCE, gameObject, player);
                break;
            case OBJECT_HORDE_FLAG_ON_GROUND:
                HandleDroppedFlagUsed(TEAM_HORDE, gameObject, player);
                break;
            default:
                break;
        }
    }

    bool CanCaptureFlag(AreaTrigger* areaTrigger, Player* player) override
    {
        if (battleground->GetStatus() != STATUS_IN_PROGRESS)
            return false;

        if (!battleground->IsPlayerInBattleground(player->GetGUID()))
            return false;

        Team const team = battleground->GetPlayerTeam(player->GetGUID());
        TeamId const teamId = Battleground::GetTeamIndexByTeamId(team);
        TeamId const otherTeamId = GetOtherTeam(teamId);

        if (areaTrigger->GetGUID() != _capturePointAreaTriggers[teamId])
            return false;

        // check if enemy flag's carrier is this player
        if (_flagLocation[otherTeamId] != FlagLocation::OnPlayer || _flagKeepers[otherTeamId] != player->GetGUID())
            return false;

        // check that team's flag is in base
        return _flagLocation[teamId] == FlagLocation::InBase;
    }

    void OnCaptureFlag(AreaTrigger* areaTrigger, Player* player) override
    {
        BattlegroundScript::OnCaptureFlag(areaTrigger, player);

        Team const team = battleground->GetPlayerTeam(player->GetGUID());
        TeamId const teamId = Battleground::GetTeamIndexByTeamId(team);
        TeamId const otherTeamId = GetOtherTeam(teamId);

        // 1. take the flag from the player; the keeper is cleared first so that the aura removal is not seen as a drop
        _flagKeepers[otherTeamId].Clear();
        player->RemoveAurasDueToSpell(GetFlagSpell(otherTeamId));
        RemoveAssaultDebuffFromPlayer(player);
        player->RemoveAurasWithInterruptFlags(SpellAuraInterruptFlags::PvPActive);

        // 2. both flags leave the field and come back together
        RemoveBaseFlag(teamId);
        _flagLocation[teamId] = FlagLocation::WaitRespawn;
        _flagLocation[otherTeamId] = FlagLocation::WaitRespawn;
        _flagsRespawnTimer = FLAG_RESPAWN_TIME;
        UpdateFlagWorldStates(teamId);
        UpdateFlagWorldStates(otherTeamId);
        ResetAssaultDebuff();

        // 3. update points
        if (battleground->GetTeamScore(teamId) < MAX_TEAM_SCORE)
            battleground->AddPoint(team, 1);

        UpdateTeamScore(teamId);

        // 4. chat message, sound & reputation
        if (team == ALLIANCE)
        {
            battleground->SendBroadcastText(TEXT_CAPTURED_HORDE_FLAG, CHAT_MSG_BG_SYSTEM_ALLIANCE, player);
            battleground->PlaySoundToAll(SOUND_FLAG_CAPTURED_ALLIANCE);
            battleground->RewardReputationToTeam(890, _reputationCapture, ALLIANCE);
        }
        else
        {
            battleground->SendBroadcastText(TEXT_CAPTURED_ALLIANCE_FLAG, CHAT_MSG_BG_SYSTEM_HORDE, player);
            battleground->PlaySoundToAll(SOUND_FLAG_CAPTURED_HORDE);
            battleground->RewardReputationToTeam(889, _reputationCapture, HORDE);
        }

        // 5. update criteria's for achievement, player score etc.
        battleground->UpdatePvpStat(player, PVP_STAT_FLAG_CAPTURES, 1);      // +1 flag captures

        // for flag capture is reward 2 honorable kills
        battleground->RewardHonorToTeam(battleground->GetBonusHonorFromKill(2), team);

        // update last flag capture to be used if teamscore is equal
        _lastFlagCaptureTeam = team;

        if (battleground->GetTeamScore(teamId) >= MAX_TEAM_SCORE)
        {
            _flagsRespawnTimer = 0;
            battleground->RewardHonorToTeam(HONOR_REWARDS[BattlegroundMgr::IsBGWeekend(battleground->GetTypeID()) ? 1 : 0][0], team);
            battleground->EndBattleground(team);
        }
    }

    Team GetPrematureWinner() override
    {
        if (battleground->GetTeamScore(TEAM_ALLIANCE) > battleground->GetTeamScore(TEAM_HORDE))
            return ALLIANCE;
        if (battleground->GetTeamScore(TEAM_HORDE) > battleground->GetTeamScore(TEAM_ALLIANCE))
            return HORDE;

        return BattlegroundScript::GetPrematureWinner();
    }

private:
    Team _lastFlagCaptureTeam;
    uint32 _matchTime;
    uint32 _flagsRespawnTimer;
    bool _bothFlagsKept;
    uint32 _assaultTimer;
    uint8 _assaultStackCount;

    GuidVector _doors;
    GuidVector _ghostGates;

    // all indexed by TeamId of the flag's owner
    std::array<FlagLocation, PVP_TEAMS_COUNT> _flagLocation;
    std::array<uint32, PVP_TEAMS_COUNT> _flagDropTimer;
    std::array<ObjectGuid, PVP_TEAMS_COUNT> _flagKeepers;
    std::array<ObjectGuid, PVP_TEAMS_COUNT> _baseFlags;
    std::array<ObjectGuid, PVP_TEAMS_COUNT> _droppedFlags;

    // indexed by TeamId of the team that captures there
    std::array<ObjectGuid, PVP_TEAMS_COUNT> _capturePointAreaTriggers;

    uint32 _honorWinKills;
    uint32 _honorEndKills;
    uint32 _reputationCapture;
};

// 179830 - Alliance Flag
// 179831 - Horde Flag
// The pickup spells these two templates name (61265 / 61266) are not part of the 7.3.5 spell data, so GameObject::Use cannot
// cast them. The battleground script of the map gives the flag to the player instead (Warsong Gulch and Twin Peaks).
struct go_battleground_flag_stand : GameObjectAI
{
    explicit go_battleground_flag_stand(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        if (me->GetGoType() != GAMEOBJECT_TYPE_FLAGSTAND)
            return false;

        // same checks as the GAMEOBJECT_TYPE_FLAGSTAND case of GameObject::Use
        if (!player->CanUseBattlegroundObject(me) || player->GetVehicle() || me->HasFlag(GO_FLAG_IN_USE) || !me->MeetsInteractCondition(player))
            return true;

        if (ZoneScript* zoneScript = me->GetZoneScript())
            zoneScript->OnFlagTaken(me, player);

        return true;
    }
};

void AddSC_battleground_warsong_gulch()
{
    // Map 489 is Warsong Gulch's real map id (confirmed elsewhere in ArgusCore itself, e.g.
    // SpellInfo.cpp's Warsong/Silverwing Flag area check: `map_id == 489`). The previous id
    // (2106) doesn't exist in sMapStore, causing a "bad mapid" load failure at startup and
    // silently leaving this fully-implemented battleground unreachable - see ARGUSCORE_FIXES.md.
    RegisterBattlegroundMapScript(battleground_warsong_gulch, 489);

    RegisterGameObjectAI(go_battleground_flag_stand);
}
