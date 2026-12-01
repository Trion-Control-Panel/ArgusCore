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

#include "ScriptMgr.h"
#include "DB2Stores.h"
#include "Item.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "WorldSession.h"

/*###
# gossip item and box texts
###*/

enum Gossips
{
    GOSSIP_ZAP              = 6092, // Zap Farflinger
    GOSSIP_JHORDY           = 6094, // Jhordy Lapforge
    GOSSIP_KABLAM           = 8308, // Kablamm Farflinger
    GOSSIP_SMILES           = 8306, // Smiles O'Byron
};

/*###
# spells defines
###*/

enum ProfessionSpells
{
    S_GOBLIN                = 20222,
    S_GNOMISH               = 20219,
};

/*###
# engineering trinkets
###*/

enum EngineeringTrinkets
{
    NPC_ZAP                     = 14742,
    NPC_JHORDY                  = 14743,
    NPC_KABLAM                  = 21493,
    NPC_SMILES                  = 21494,

    SPELL_LEARN_TO_EVERLOOK     = 23490,
    SPELL_LEARN_TO_GADGET       = 23491,
    SPELL_LEARN_TO_AREA52       = 36956,
    SPELL_LEARN_TO_TOSHLEY      = 36957,

    SPELL_TO_EVERLOOK           = 23486,
    SPELL_TO_GADGET             = 23489,
    SPELL_TO_AREA52             = 36954,
    SPELL_TO_TOSHLEY            = 36955,
};

#define GOSSIP_ITEM_ZAP         "This Dimensional Imploder sounds dangerous! How can I make one?"
#define GOSSIP_ITEM_JHORDY      "I must build a beacon for this marvelous device!"
#define GOSSIP_ITEM_KABLAM      "[PH] Unknown"

class npc_engineering_tele_trinket : public CreatureScript
{
public:
    npc_engineering_tele_trinket() : CreatureScript("npc_engineering_tele_trinket") { }

    struct npc_engineering_tele_trinketAI : public ScriptedAI
    {
        npc_engineering_tele_trinketAI(Creature* creature) : ScriptedAI(creature) { }

        static bool CanLearn(Player const* player, uint32 textId, uint32 altTextId, uint32 skillId, uint32 skillValue, uint32 reqSpellId, uint32 spellId, uint32& npcTextId)
        {
            bool res = false;
            npcTextId = textId;
            if (player->GetBaseSkillValue(skillId) >= skillValue && player->HasSpell(reqSpellId))
            {
                if (!player->HasSpell(spellId))
                    res = true;
                else
                    npcTextId = altTextId;
            }
            return res;
        }

        bool OnGossipHello(Player* player) override
        {
            uint32 npcTextId = 0;
            std::string gossipItem;
            bool canLearn = false;

            if (player->HasSkill(SKILL_ENGINEERING))
            {
                switch (me->GetEntry())
                {
                    case NPC_ZAP:
                        canLearn = CanLearn(player, 6092, 0, SKILL_ENGINEERING, 260, S_GOBLIN, SPELL_TO_EVERLOOK, npcTextId);
                        if (canLearn)
                            gossipItem = GOSSIP_ITEM_ZAP;
                        break;
                    case NPC_JHORDY:
                        canLearn = CanLearn(player, 7251, 7252, SKILL_ENGINEERING, 260, S_GNOMISH, SPELL_TO_GADGET, npcTextId);
                        if (canLearn)
                            gossipItem = GOSSIP_ITEM_JHORDY;
                        break;
                    case NPC_KABLAM:
                        canLearn = CanLearn(player, 10365, 0, SKILL_ENGINEERING, 350, S_GOBLIN, SPELL_TO_AREA52, npcTextId);
                        if (canLearn)
                            gossipItem = GOSSIP_ITEM_KABLAM;
                        break;
                    case NPC_SMILES:
                        canLearn = CanLearn(player, 10363, 0, SKILL_ENGINEERING, 350, S_GNOMISH, SPELL_TO_TOSHLEY, npcTextId);
                        if (canLearn)
                            gossipItem = GOSSIP_ITEM_KABLAM;
                        break;
                    default:
                        break;
                }
            }

            if (canLearn)
                AddGossipItemFor(player, GossipOptionNpc::None, gossipItem, me->GetEntry(), GOSSIP_ACTION_INFO_DEF + 1);

            SendGossipMenuFor(player, npcTextId ? npcTextId : player->GetGossipTextId(me), me->GetGUID());
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            uint32 const sender = player->PlayerTalkClass->GetGossipOptionSender(gossipListId);

            if (sender != me->GetEntry())
                return true;

            switch (sender)
            {
                case NPC_ZAP:
                    player->CastSpell(player, SPELL_LEARN_TO_EVERLOOK, false);
                    break;
                case NPC_JHORDY:
                    player->CastSpell(player, SPELL_LEARN_TO_GADGET, false);
                    break;
                case NPC_KABLAM:
                    player->CastSpell(player, SPELL_LEARN_TO_AREA52, false);
                    break;
                case NPC_SMILES:
                    player->CastSpell(player, SPELL_LEARN_TO_TOSHLEY, false);
                    break;
                default:
                    break;
            }

            return false;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_engineering_tele_trinketAI(creature);
    }
};

/*###
# alchemy specializations
#
# Only the three alchemy masteries are ported from the reference npc_professions.cpp. They are the only specializations
# of the four npc_prof_* scripts that 7.3.5 still attaches to a profession: SkillLineAbility lists 28672 / 28675 / 28677
# under Alchemy (171) and the client can drop exactly them (plus the two engineering ones) with CMSG_UNLEARN_SPECIALIZATION.
# The blacksmithing, leatherworking and tailoring specializations have no SkillLineAbility row, no item requires them
# and their quests are deprecated, so npc_prof_blacksmith / npc_prof_leather / npc_prof_tailor are deliberately not here.
###*/

enum AlchemySpecializations
{
    NPC_LAURANNA_THARWELL                   = 17909, // Potion Master
    NPC_LOROKEEM                            = 19052, // Elixir Master
    NPC_ZAREVHI                             = 22427, // Transmutation Master

    SPELL_ALCHEMY_TRANSMUTATION_MASTER      = 28672,
    SPELL_ALCHEMY_POTION_MASTER             = 28675,
    SPELL_ALCHEMY_ELIXIR_MASTER             = 28677,

    QUEST_MASTER_OF_POTIONS                 = 10897,
    QUEST_MASTER_OF_TRANSMUTATION           = 10899,
    QUEST_MASTER_OF_ELIXIRS                 = 10902,

    ALCHEMY_SPECIALIZATION_SKILL            = 350,
    ALCHEMY_SPECIALIZATION_LEVEL            = 68,
    ALCHEMY_SPECIALIZATION_LEARN_COST       = 200000,   // 20 gold
    ALCHEMY_SPECIALIZATION_UNLEARN_COST     = 1500000,  // 150 gold

    GOSSIP_ACTION_ALCHEMY_LEARN             = GOSSIP_ACTION_INFO_DEF + 1,
    GOSSIP_ACTION_ALCHEMY_UNLEARN           = GOSSIP_ACTION_INFO_DEF + 2
};

struct AlchemySpecializationInfo
{
    uint32 NpcEntry;
    uint32 SpellId;
    uint32 LearnBroadcastTextId;
    char const* LearnText;
    uint32 UnlearnBroadcastTextId;
    char const* UnlearnText;
    uint32 UnlearnBoxBroadcastTextId;
    char const* UnlearnBoxText;
};

// Option and confirmation texts are the client's BroadcastText rows; the literals are only a fallback for a missing row.
static AlchemySpecializationInfo const AlchemySpecializationData[] =
{
    {
        NPC_LAURANNA_THARWELL, SPELL_ALCHEMY_POTION_MASTER,
        20287, "I've trained as an alchemist once again.  I wish to specialize in potions.",
        21874, "I wish to unlearn Potion Mastery.",
        21870, "Forgetting your skill in Potion Mastery is not something to do lightly.\n\nAre you absolutely sure?"
    },
    {
        NPC_LOROKEEM, SPELL_ALCHEMY_ELIXIR_MASTER,
        20289, "I've trained as an alchemist once again.  I wish to specialize in elixirs.",
        21875, "I wish to unlearn Elixir Mastery.",
        21871, "Forgetting your skill in Elixir Mastery is not something to do lightly.\n\nAre you absolutely sure?"
    },
    {
        NPC_ZAREVHI, SPELL_ALCHEMY_TRANSMUTATION_MASTER,
        20292, "I've trained as an alchemist once again.  I wish to specialize in transmutations.",
        21876, "I wish to unlearn Transmutation Mastery.",
        21872, "Forgetting your skill in Transmutation Mastery is not something to do lightly.\n\nAre you absolutely sure?"
    }
};

class npc_prof_alchemy : public CreatureScript
{
public:
    npc_prof_alchemy() : CreatureScript("npc_prof_alchemy") { }

    struct npc_prof_alchemyAI : public ScriptedAI
    {
        npc_prof_alchemyAI(Creature* creature) : ScriptedAI(creature) { }

        static AlchemySpecializationInfo const* GetSpecializationFor(uint32 npcEntry)
        {
            for (AlchemySpecializationInfo const& info : AlchemySpecializationData)
                if (info.NpcEntry == npcEntry)
                    return &info;

            return nullptr;
        }

        static bool HasAnyAlchemySpecialization(Player const* player)
        {
            return player->HasSpell(SPELL_ALCHEMY_TRANSMUTATION_MASTER) || player->HasSpell(SPELL_ALCHEMY_ELIXIR_MASTER)
                || player->HasSpell(SPELL_ALCHEMY_POTION_MASTER);
        }

        // Skill, level and "has finished one of the three mastery quests" - the gate the reference puts in front of both options.
        static bool MeetsRequirements(Player const* player)
        {
            if (!player->HasSkill(SKILL_ALCHEMY) || player->GetBaseSkillValue(SKILL_ALCHEMY) < ALCHEMY_SPECIALIZATION_SKILL)
                return false;

            if (player->GetLevel() < ALCHEMY_SPECIALIZATION_LEVEL)
                return false;

            return player->GetQuestRewardStatus(QUEST_MASTER_OF_TRANSMUTATION) || player->GetQuestRewardStatus(QUEST_MASTER_OF_ELIXIRS)
                || player->GetQuestRewardStatus(QUEST_MASTER_OF_POTIONS);
        }

        static bool CanLearn(Player const* player)
        {
            return MeetsRequirements(player) && !HasAnyAlchemySpecialization(player);
        }

        static bool CanUnlearn(Player const* player, AlchemySpecializationInfo const* info)
        {
            return MeetsRequirements(player) && player->HasSpell(info->SpellId);
        }

        static std::string GetText(Player const* player, uint32 broadcastTextId, char const* fallback)
        {
            if (BroadcastTextEntry const* broadcastText = sBroadcastTextStore.LookupEntry(broadcastTextId))
            {
                std::string text = DB2Manager::GetBroadcastTextValue(broadcastText, player->GetSession()->GetSessionDbcLocale(), player->GetGender());
                if (!text.empty())
                    return text;
            }

            return fallback;
        }

        bool OnGossipHello(Player* player) override
        {
            AlchemySpecializationInfo const* info = GetSpecializationFor(me->GetEntry());
            if (!info)
                return false;

            bool const canLearn = CanLearn(player);
            bool const canUnlearn = CanUnlearn(player, info);
            if (!canLearn && !canUnlearn)
                return false;   // nothing to add: the database menu (quests, trainer option) is shown unchanged

            player->PrepareGossipMenu(me, player->GetGossipMenuForSource(me), true);

            if (canLearn)
                AddGossipItemFor(player, GossipOptionNpc::None, GetText(player, info->LearnBroadcastTextId, info->LearnText),
                    me->GetEntry(), GOSSIP_ACTION_ALCHEMY_LEARN, "", ALCHEMY_SPECIALIZATION_LEARN_COST, false);

            if (canUnlearn)
                AddGossipItemFor(player, GossipOptionNpc::None, GetText(player, info->UnlearnBroadcastTextId, info->UnlearnText),
                    me->GetEntry(), GOSSIP_ACTION_ALCHEMY_UNLEARN,
                    GetText(player, info->UnlearnBoxBroadcastTextId, info->UnlearnBoxText), ALCHEMY_SPECIALIZATION_UNLEARN_COST, false);

            player->SendPreparedGossip(me);
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            // options loaded from the database carry their menu id as sender and are handled by the core
            if (player->PlayerTalkClass->GetGossipOptionSender(gossipListId) != me->GetEntry())
                return false;

            uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
            if (action != GOSSIP_ACTION_ALCHEMY_LEARN && action != GOSSIP_ACTION_ALCHEMY_UNLEARN)
                return false;

            CloseGossipMenuFor(player);

            AlchemySpecializationInfo const* info = GetSpecializationFor(me->GetEntry());
            if (!info)
                return true;

            // the menu may be stale (skill dropped, mastery changed elsewhere, money spent), so everything is checked again
            if (action == GOSSIP_ACTION_ALCHEMY_LEARN)
            {
                if (!CanLearn(player))
                    return true;

                if (!player->HasEnoughMoney(int64(ALCHEMY_SPECIALIZATION_LEARN_COST)))
                {
                    player->SendBuyError(BUY_ERR_NOT_ENOUGHT_MONEY, me, 0, 0);
                    return true;
                }

                player->ModifyMoney(-int64(ALCHEMY_SPECIALIZATION_LEARN_COST));
                player->LearnSpell(info->SpellId, false);
            }
            else
            {
                if (!CanUnlearn(player, info))
                    return true;

                if (!player->HasEnoughMoney(int64(ALCHEMY_SPECIALIZATION_UNLEARN_COST)))
                {
                    player->SendBuyError(BUY_ERR_NOT_ENOUGHT_MONEY, me, 0, 0);
                    return true;
                }

                // no recipe depends on an alchemy mastery, so only the mastery itself is removed (as in the reference)
                player->ModifyMoney(-int64(ALCHEMY_SPECIALIZATION_UNLEARN_COST));
                player->RemoveSpell(info->SpellId);
            }

            return true;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_prof_alchemyAI(creature);
    }
};

void AddSC_npc_professions()
{
    new npc_engineering_tele_trinket();
    new npc_prof_alchemy();
}
