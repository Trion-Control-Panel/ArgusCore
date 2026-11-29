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
#include "end_time.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"

enum TimeTransitDevice
{
    GOSSIP_MENU_SELECT_DESTINATION      = 13321,

    // gossip_menu_option 13321
    GOSSIP_OPTION_ENTRYWAY_OF_TIME      = 0,
    GOSSIP_OPTION_RUBY_DRAGONSHRINE     = 1,
    GOSSIP_OPTION_EMERALD_DRAGONSHRINE  = 2,
    GOSSIP_OPTION_AZURE_DRAGONSHRINE    = 3,
    GOSSIP_OPTION_OBSIDIAN_DRAGONSHRINE = 4,
    GOSSIP_OPTION_BRONZE_DRAGONSHRINE   = 9,

    SPELL_TELEPORT_TO_ENTRANCE          = 102564,
    SPELL_TELEPORT_TO_BLUE_DRAGONSHRINE = 102126,
    SPELL_TELEPORT_TO_RUBY_DRAGONSHRINE = 102579,
    SPELL_TELEPORT_TO_BLACK_DRAGONSHRINE = 103868,
    SPELL_TELEPORT_TO_EMERALD_DRAGONSHRINE = 104761,
    SPELL_TELEPORT_TO_BRONZE_DRAGONSHRINE = 104764,

    AREA_ENTRYWAY_OF_TIME               = 5796
};

struct TransitDestination
{
    uint32 BossId;
    uint32 GossipOption;
    uint32 SpellId;
};

// Echo of Baine fights in the Obsidian Dragonshrine and Echo of Tyrande in the Emerald one
// (the reference core had these two swapped)
TransitDestination const TransitDestinations[] =
{
    { BOSS_ECHO_OF_SYLVANAS,    GOSSIP_OPTION_RUBY_DRAGONSHRINE,        SPELL_TELEPORT_TO_RUBY_DRAGONSHRINE     },
    { BOSS_ECHO_OF_TYRANDE,     GOSSIP_OPTION_EMERALD_DRAGONSHRINE,     SPELL_TELEPORT_TO_EMERALD_DRAGONSHRINE  },
    { BOSS_ECHO_OF_JAINA,       GOSSIP_OPTION_AZURE_DRAGONSHRINE,       SPELL_TELEPORT_TO_BLUE_DRAGONSHRINE     },
    { BOSS_ECHO_OF_BAINE,       GOSSIP_OPTION_OBSIDIAN_DRAGONSHRINE,    SPELL_TELEPORT_TO_BLACK_DRAGONSHRINE    }
};

// 209437, 209438, 209439, 209440, 209441, 209442, 209443 - Time Transit Device
struct go_end_time_time_transit_device : public GameObjectAI
{
    go_end_time_time_transit_device(GameObject* go) : GameObjectAI(go), _instance(go->GetInstanceScript()) { }

    bool OnGossipHello(Player* player) override
    {
        InitGossipMenuFor(player, GOSSIP_MENU_SELECT_DESTINATION);

        if (player->GetAreaId() != AREA_ENTRYWAY_OF_TIME)
            AddGossipItemFor(player, GOSSIP_MENU_SELECT_DESTINATION, GOSSIP_OPTION_ENTRYWAY_OF_TIME, GOSSIP_SENDER_MAIN,
                GOSSIP_ACTION_INFO_DEF + uint32(SPELL_TELEPORT_TO_ENTRANCE));

        // The two echoes of this run, then the Bronze Dragonshrine once both are defeated
        uint32 offered = 0;
        for (TransitDestination const& destination : TransitDestinations)
        {
            if (!_instance->GetData(DATA_ECHO_CHOSEN + destination.BossId))
                continue;

            AddGossipItemFor(player, GOSSIP_MENU_SELECT_DESTINATION, destination.GossipOption, GOSSIP_SENDER_MAIN,
                GOSSIP_ACTION_INFO_DEF + destination.SpellId);
            ++offered;
        }

        if (offered && _instance->GetData(DATA_ECHOES_DEFEATED) >= EchoesPerRun)
            AddGossipItemFor(player, GOSSIP_MENU_SELECT_DESTINATION, GOSSIP_OPTION_BRONZE_DRAGONSHRINE, GOSSIP_SENDER_MAIN,
                GOSSIP_ACTION_INFO_DEF + uint32(SPELL_TELEPORT_TO_BRONZE_DRAGONSHRINE));

        SendGossipMenuFor(player, player->GetGossipTextId(GOSSIP_MENU_SELECT_DESTINATION, me), me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        uint32 const spellId = GetGossipActionFor(player, gossipListId) - GOSSIP_ACTION_INFO_DEF;
        CloseGossipMenuFor(player);

        if (player->IsInCombat())
            return true;

        switch (spellId)
        {
            case SPELL_TELEPORT_TO_ENTRANCE:
            case SPELL_TELEPORT_TO_BLUE_DRAGONSHRINE:
            case SPELL_TELEPORT_TO_RUBY_DRAGONSHRINE:
            case SPELL_TELEPORT_TO_BLACK_DRAGONSHRINE:
            case SPELL_TELEPORT_TO_EMERALD_DRAGONSHRINE:
            case SPELL_TELEPORT_TO_BRONZE_DRAGONSHRINE:
                player->CastSpell(player, spellId, true);
                break;
            default:
                break;
        }

        return true;
    }

private:
    InstanceScript* _instance;
};

// 209318 - Fragment of Jaina's Staff
struct go_end_time_fragment_of_jainas_staff : public GameObjectAI
{
    go_end_time_fragment_of_jainas_staff(GameObject* go) : GameObjectAI(go), _instance(go->GetInstanceScript()), _collected(false) { }

    bool OnGossipHello(Player* /*player*/) override
    {
        if (_collected)
            return true;

        _collected = true;
        _instance->SetData(DATA_JAINA_STAFF_FRAGMENT, 1);
        me->DespawnOrUnsummon();
        return true;
    }

private:
    InstanceScript* _instance;
    bool _collected;
};

enum NozdormuMisc
{
    SAY_NOZDORMU_INTRO              = 0,
    SAY_NOZDORMU_OUTRO_1            = 1,
    SAY_NOZDORMU_OUTRO_2            = 2,
    SAY_NOZDORMU_OUTRO_3            = 3,
    SAY_NOZDORMU_OUTRO_4            = 4,

    EVENT_NOZDORMU_INTRO            = 1,
    EVENT_NOZDORMU_OUTRO_1,
    EVENT_NOZDORMU_OUTRO_2,
    EVENT_NOZDORMU_OUTRO_3,
    EVENT_NOZDORMU_OUTRO_4
};

// 54751 - Nozdormu (Bronze Dragonshrine)
struct npc_end_time_nozdormu : public NullCreatureAI
{
    npc_end_time_nozdormu(Creature* creature) : NullCreatureAI(creature), _introDone(false) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_NOZDORMU_INTRO:
                if (!_introDone)
                {
                    _introDone = true;
                    _events.ScheduleEvent(EVENT_NOZDORMU_INTRO, 8s + 400ms);
                }
                break;
            case ACTION_NOZDORMU_OUTRO:
                _events.Reset();
                _events.ScheduleEvent(EVENT_NOZDORMU_OUTRO_1, 8s + 700ms);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_NOZDORMU_INTRO:
                    Talk(SAY_NOZDORMU_INTRO);
                    break;
                case EVENT_NOZDORMU_OUTRO_1:
                    Talk(SAY_NOZDORMU_OUTRO_1);
                    _events.ScheduleEvent(EVENT_NOZDORMU_OUTRO_2, 17s);
                    break;
                case EVENT_NOZDORMU_OUTRO_2:
                    Talk(SAY_NOZDORMU_OUTRO_2);
                    _events.ScheduleEvent(EVENT_NOZDORMU_OUTRO_3, 17s);
                    break;
                case EVENT_NOZDORMU_OUTRO_3:
                    Talk(SAY_NOZDORMU_OUTRO_3);
                    _events.ScheduleEvent(EVENT_NOZDORMU_OUTRO_4, 14s);
                    break;
                case EVENT_NOZDORMU_OUTRO_4:
                    Talk(SAY_NOZDORMU_OUTRO_4);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _introDone;
};

void AddSC_end_time()
{
    RegisterEndTimeGameObjectAI(go_end_time_time_transit_device);
    RegisterEndTimeGameObjectAI(go_end_time_fragment_of_jainas_staff);
    RegisterEndTimeCreatureAI(npc_end_time_nozdormu);
}
