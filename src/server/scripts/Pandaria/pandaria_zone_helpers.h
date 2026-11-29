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
 * Helpers shared by the Pandaria open-world zone scripts (continent map 870).
 *
 * Map 870 can be partitioned: every touch of an object other than `me` (a player's quest credit, another unit's auras)
 * goes through DoWithPair. Combat (AttackStart) and spells cast by `me` are guarded by the engine itself. Gossip and
 * quest accept/reward hooks run from a packet handler, which never overlaps a map update, so they act directly.
 */

#ifndef PANDARIA_ZONE_HELPERS_H
#define PANDARIA_ZONE_HELPERS_H

#include "CrossPartitionGuard.h"
#include "DB2Stores.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "WorldSession.h"
#include <list>
#include <vector>

namespace Scripts::Pandaria::Zones
{
// `action(a, b)` runs at once when this thread may touch both objects, otherwise at the serial barrier with both found
// again by GUID (dropped if either has left the world by then). The action captures values only.
template <typename Action>
inline void DoWithPair(WorldObject* a, WorldObject* b, Action action)
{
    if (!Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair(a->GetMap(), a, b, false, action))
        action(a, b);
}

inline void CreditPlayerFrom(WorldObject* from, Player* player, uint32 credit)
{
    DoWithPair(from, player, [credit](WorldObject* /*from*/, WorldObject* target)
    {
        target->ToPlayer()->KilledMonsterCredit(credit);
    });
}

inline std::string GetBroadcastTextFor(Player const* player, uint32 broadcastTextId)
{
    BroadcastTextEntry const* broadcastText = sBroadcastTextStore.LookupEntry(broadcastTextId);
    if (!broadcastText)
        return "";

    return DB2Manager::GetBroadcastTextValue(broadcastText, player->GetSession()->GetSessionDbcLocale(), player->GetGender());
}

// Shows `creature`'s normal gossip menu plus an option with `broadcastTextId`'s text, unless the world database already
// offers an option with that text in the menu. Pair with IsGossipOption in OnGossipSelect.
inline void SendGossipWithOption(Player* player, Creature* creature, uint32 broadcastTextId, uint32 action)
{
    player->PrepareGossipMenu(creature, creature->GetGossipMenuId(), true);

    std::string const text = GetBroadcastTextFor(player, broadcastTextId);
    bool found = false;
    for (GossipMenuItem const& item : player->PlayerTalkClass->GetGossipMenu().GetMenuItems())
        if (item.Action == action || item.OptionText == text)
            found = true;

    if (!found)
        AddGossipItemFor(player, GossipOptionNpc::None, text, GOSSIP_SENDER_MAIN, action);
    player->SendPreparedGossip(creature);
}

inline bool IsGossipOption(Player* player, uint32 gossipListId, uint32 broadcastTextId, uint32 action)
{
    GossipMenuItem const* item = player->PlayerTalkClass->GetGossipMenu().GetItem(gossipListId);
    return item && (item->Action == action || item->OptionText == GetBroadcastTextFor(player, broadcastTextId));
}

// Gives `credit` once a second to every player within `radius` who has one of `quests` in progress (an "explore" or
// "find X" objective tied to an NPC rather than to an area trigger).
struct PandariaProximityCreditAI : public ScriptedAI
{
    PandariaProximityCreditAI(Creature* creature, float radius, std::vector<uint32> quests, uint32 credit)
        : ScriptedAI(creature), _radius(radius), _quests(std::move(quests)), _credit(credit) { }

    void UpdateAI(uint32 diff) override
    {
        if (_pollLeft > Milliseconds(diff))
            _pollLeft -= Milliseconds(diff);
        else
        {
            _pollLeft = 1s;

            std::list<Player*> players;
            me->GetPlayerListInGrid(players, _radius);
            for (Player* player : players)
                DoWithPair(me, player, [quests = _quests, credit = _credit](WorldObject* /*self*/, WorldObject* target)
                {
                    Player* explorer = target->ToPlayer();
                    for (uint32 questId : quests)
                    {
                        if (explorer->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
                            continue;

                        explorer->KilledMonsterCredit(credit);
                        break;
                    }
                });
        }

        if (!UpdateVictim())
            return;
    }

private:
    float const _radius;
    std::vector<uint32> const _quests;
    uint32 const _credit;
    Milliseconds _pollLeft = 1s;
};

enum class ChallengerTarget : uint8
{
    Victim,
    Random,
    Self
};

struct ChallengerAbility
{
    uint32 SpellId;
    Milliseconds First;
    Milliseconds Repeat;
    ChallengerTarget Target;
};

static constexpr uint32 GossipActionChallenge = GOSSIP_ACTION_INFO_DEF + 1;

// A friendly NPC a player challenges through a gossip option for a "defeat X" quest objective. It turns hostile for the
// fight, gives the objective credit to the challenger when it drops to `defeatPct` health (it never dies), then turns
// friendly again and either goes home or, when summoned, despawns. Losing the fight (the challenger dies or
// runs off) is an ordinary evade, which also restores it.
struct PandariaChallengerAI : public ScriptedAI
{
    PandariaChallengerAI(Creature* creature, uint32 questId, uint32 creditEntry, uint32 optionBroadcastTextId,
        std::vector<ChallengerAbility> abilities, uint8 defeatPct = 10, bool despawnWhenDefeated = false)
        : ScriptedAI(creature), _questId(questId), _creditEntry(creditEntry), _optionBroadcastTextId(optionBroadcastTextId),
        _abilities(std::move(abilities)), _defeatPct(defeatPct), _despawnWhenDefeated(despawnWhenDefeated)
    {
        _scheduler.SetValidator([this] { return !me->HasUnitState(UNIT_STATE_CASTING); });
    }

    bool OnGossipHello(Player* player) override
    {
        if (!_optionBroadcastTextId || !_challengerGuid.IsEmpty() || !CanChallenge(player))
            return false;

        SendGossipWithOption(player, me, _optionBroadcastTextId, GossipActionChallenge);
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        if (!_optionBroadcastTextId || !IsGossipOption(player, gossipListId, _optionBroadcastTextId, GossipActionChallenge))
            return false;

        CloseGossipMenuFor(player);
        if (_challengerGuid.IsEmpty() && CanChallenge(player))
            StartChallenge(player);
        return true;
    }

    // For a challenger summoned for one player: the fight starts at once, without gossip
    void IsSummonedBy(WorldObject* summoner) override
    {
        if (!_startOnSummon || !summoner->IsPlayer())
            return;

        ObjectGuid summonerGuid = summoner->GetGUID();
        _scheduler.Schedule(2s, [this, summonerGuid](TaskContext /*task*/)
        {
            if (!_challengerGuid.IsEmpty())
                return;

            Player* player = ObjectAccessor::GetPlayer(*me, summonerGuid);
            if (!player)
            {
                me->DespawnOrUnsummon();
                return;
            }

            DoWithPair(me, player, [](WorldObject* self, WorldObject* target)
            {
                if (PandariaChallengerAI* ai = dynamic_cast<PandariaChallengerAI*>(self->ToCreature()->AI()))
                    if (ai->_challengerGuid.IsEmpty() && ai->CanChallenge(target->ToPlayer()))
                        ai->StartChallenge(target->ToPlayer());
            });
        });
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_challengerGuid.IsEmpty())
            return;

        if (damage < me->GetHealth() && !me->HealthBelowPctDamaged(_defeatPct, damage))
            return;

        damage = 0;
        Defeated();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        bool const lost = !_challengerGuid.IsEmpty();
        if (lost)
            EndChallenge();

        ScriptedAI::EnterEvadeMode(why);

        // a challenger that started the fight by itself cannot be challenged again: the quest giver summons a new one
        if (lost && _startOnSummon && me->IsSummon())
            me->DespawnOrUnsummon(3s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_challengerGuid.IsEmpty())
        {
            _scheduler.Update(diff);
            return;
        }

        if (!UpdateVictim())
            return;

        _scheduler.Update(diff);
    }

protected:
    virtual bool CanChallenge(Player* player) const
    {
        return player->GetQuestStatus(_questId) == QUEST_STATUS_INCOMPLETE;
    }

    virtual void OnChallengeStarted(Player* /*player*/) { }

    // A summoned challenger that attacks its summoner by itself instead of waiting for the gossip option
    void SetStartOnSummon() { _startOnSummon = true; }

    TaskScheduler _scheduler;

private:
    void StartChallenge(Player* player)
    {
        _challengerGuid = player->GetGUID();
        _originalFaction = me->GetFaction();
        _wasImmuneToPC = me->IsImmuneToPC();
        _hadGossipFlag = me->HasNpcFlag(UNIT_NPC_FLAG_GOSSIP);

        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->SetFaction(FACTION_MONSTER);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);

        for (ChallengerAbility const& ability : _abilities)
        {
            _scheduler.Schedule(ability.First, [this, ability](TaskContext task)
            {
                switch (ability.Target)
                {
                    case ChallengerTarget::Victim:
                        DoCastVictim(ability.SpellId);
                        break;
                    case ChallengerTarget::Random:
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                            DoCast(target, ability.SpellId);
                        break;
                    case ChallengerTarget::Self:
                        DoCastSelf(ability.SpellId);
                        break;
                }
                task.Repeat(ability.Repeat);
            });
        }

        OnChallengeStarted(player);
        AttackStart(player);
    }

    void Defeated()
    {
        if (Player* challenger = ObjectAccessor::GetPlayer(*me, _challengerGuid))
            CreditPlayerFrom(me, challenger, _creditEntry);

        EndChallenge();
        me->SetFullHealth();

        if (_despawnWhenDefeated || me->IsSummon())
        {
            me->CombatStop(true);
            me->SetReactState(REACT_PASSIVE);
            me->DespawnOrUnsummon(3s);
        }
        else
            EnterEvadeMode(EvadeReason::Other);
    }

    void EndChallenge()
    {
        _challengerGuid.Clear();
        _scheduler.CancelAll();

        me->SetFaction(_originalFaction);
        me->SetImmuneToPC(_wasImmuneToPC);
        if (_hadGossipFlag)
            me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    uint32 const _questId;
    uint32 const _creditEntry;
    uint32 const _optionBroadcastTextId;
    std::vector<ChallengerAbility> const _abilities;
    uint8 const _defeatPct;
    bool const _despawnWhenDefeated;

    ObjectGuid _challengerGuid;
    uint32 _originalFaction = 0;
    bool _wasImmuneToPC = false;
    bool _hadGossipFlag = false;
    bool _startOnSummon = false;
};
}

#endif
