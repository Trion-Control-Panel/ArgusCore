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
 * Valley of the Four Winds (zone 5805, map 870): quest scripts. Every hook here is a gossip or quest hook, which runs from
 * a packet handler and never overlaps a map update (see pandaria_zone_helpers.h), so they act on the player directly.
 */

#include "ScriptMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"

namespace Scripts::Pandaria::ValleyOfTheFourWinds
{
namespace QuestData
{
    // Oh Sheepie..., Lost Sheepie, Lost Sheepie... Again
    static constexpr uint32 QuestOhSheepie          = 31340;
    static constexpr uint32 QuestLostSheepie        = 31338;
    static constexpr uint32 QuestLostSheepieAgain   = 31339;
    static constexpr uint32 ItemSheepie             = 86446;

    // Chasing the Chicken
    static constexpr uint32 QuestChasingTheChicken  = 30318;
    static constexpr uint32 ItemHillpawsChicken     = 80223;

    // Money Matters: each of the four debtors creates their payment
    static constexpr uint32 QuestMoneyMatters       = 30322;

    struct Payment
    {
        uint32 Debtor;
        uint32 Item;
        uint32 Spell;
    };

    static constexpr std::array<Payment, 4> Payments =
    {{
        { 59581, 80213, 114623 }, // Spicemaster Jin Jao
        { 59583, 80214, 114625 }, // Trader Jambeezi
        { 59582, 80215, 114627 }, // Innkeeper Lei Lan
        { 59585, 80216, 114628 }  // Lolo Lio
    }};
}

// 64391 - Sheepie (Oh Sheepie...: found by speaking to it)
struct npc_sheepie_found : public ScriptedAI
{
    npc_sheepie_found(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QuestData::QuestOhSheepie) == QUEST_STATUS_INCOMPLETE)
            player->TalkedToCreature(me->GetEntry(), me->GetGUID());
        return false;
    }
};

// 64385, 64386 - Sheepie (Lost Sheepie, Lost Sheepie... Again: picked up by speaking to it)
struct npc_sheepie_lost : public ScriptedAI
{
    npc_sheepie_lost(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->HasItemCount(QuestData::ItemSheepie))
            return false;

        if (player->GetQuestStatus(QuestData::QuestLostSheepie) != QUEST_STATUS_INCOMPLETE
            && player->GetQuestStatus(QuestData::QuestLostSheepieAgain) != QUEST_STATUS_INCOMPLETE)
            return false;

        CloseGossipMenuFor(player);
        player->AddItem(QuestData::ItemSheepie, 1);
        return true;
    }
};

// 58918 - Hillpaw's Chicken (Chasing the Chicken: one chicken in six is the right one)
struct npc_hillpaws_chicken : public ScriptedAI
{
    npc_hillpaws_chicken(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QuestData::QuestChasingTheChicken) != QUEST_STATUS_INCOMPLETE)
            return false;

        CloseGossipMenuFor(player);
        if (!urand(0, 5))
            player->AddItem(QuestData::ItemHillpawsChicken, 1);

        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->DespawnOrUnsummon(1s);
        return true;
    }
};

// 59581 Spicemaster Jin Jao, 59583 Trader Jambeezi, 59582 Innkeeper Lei Lan, 59585 Lolo Lio (Money Matters)
struct npc_money_matters_debtor : public ScriptedAI
{
    npc_money_matters_debtor(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->GetQuestStatus(QuestData::QuestMoneyMatters) != QUEST_STATUS_INCOMPLETE)
            return false;

        for (QuestData::Payment const& payment : QuestData::Payments)
            if (payment.Debtor == me->GetEntry() && !player->HasItemCount(payment.Item))
                player->CastSpell(player, payment.Spell, true);

        // the debtors are also innkeepers and vendors: keep their normal gossip
        return false;
    }
};
}

void AddSC_zone_valley_of_the_four_winds()
{
    using namespace Scripts::Pandaria::ValleyOfTheFourWinds;

    RegisterCreatureAI(npc_sheepie_found);
    RegisterCreatureAI(npc_sheepie_lost);
    RegisterCreatureAI(npc_hillpaws_chicken);
    RegisterCreatureAI(npc_money_matters_debtor);
}
