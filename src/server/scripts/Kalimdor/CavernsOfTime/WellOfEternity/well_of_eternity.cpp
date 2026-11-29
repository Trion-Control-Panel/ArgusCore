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
#include "well_of_eternity.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"

enum WoENozdormu
{
    SAY_NOZDORMU_INTRO_1        = 0,
    SAY_NOZDORMU_INTRO_2        = 1,
    SAY_NOZDORMU_INTRO_3        = 2,
    SAY_NOZDORMU_INTRO_4        = 3,

    EVENT_NOZDORMU_INTRO_2      = 1,
    EVENT_NOZDORMU_INTRO_3,
    EVENT_NOZDORMU_INTRO_4
};

// The second Nozdormu, at the Well of Eternity itself, has nothing to say here
constexpr float NozdormuEntranceMinX = 3200.0f;

// 55624 - Nozdormu
struct npc_well_of_eternity_nozdormu : public ScriptedAI
{
    npc_well_of_eternity_nozdormu(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _talked(false) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        _talked = me->GetHomePosition().GetPositionX() <= NozdormuEntranceMinX || _instance->GetData(DATA_EVENT_NOZDORMU) == DONE;
    }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_talked || !who->IsPlayer() || who->ToPlayer()->IsGameMaster() || !me->IsWithinDistInMap(who, 20.0f) || !me->IsWithinLOSInMap(who))
            return;

        _talked = true;
        _instance->SetData(DATA_EVENT_NOZDORMU, IN_PROGRESS);
        Talk(SAY_NOZDORMU_INTRO_1, who);
        _events.ScheduleEvent(EVENT_NOZDORMU_INTRO_2, 12s + 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_NOZDORMU_INTRO_2:
                    Talk(SAY_NOZDORMU_INTRO_2);
                    _events.ScheduleEvent(EVENT_NOZDORMU_INTRO_3, 6s + 200ms);
                    break;
                case EVENT_NOZDORMU_INTRO_3:
                    Talk(SAY_NOZDORMU_INTRO_3);
                    _events.ScheduleEvent(EVENT_NOZDORMU_INTRO_4, 12s);
                    break;
                case EVENT_NOZDORMU_INTRO_4:
                    Talk(SAY_NOZDORMU_INTRO_4);
                    _instance->SetData(DATA_EVENT_NOZDORMU, DONE);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _talked;
};

enum WoETrashSpells
{
    // Legion Demon
    SPELL_STRIKE_FEAR           = 103913,
    SPELL_CRUSHING_LEAP         = 108474,

    // Eternal Champion
    SPELL_QUEENS_BLADE          = 102260,
    SPELL_SHIMMERING_STRIKE     = 102257,

    // Eye of the Legion
    SPELL_FEL_FLAMES_EYE        = 102356,

    // Enchanted Highmistress
    SPELL_HIGHMISTRESS_FIREBALL = 102265,
    SPELL_HIGHMISTRESS_FIREBOMB = 102263,
    SPELL_FROSTBOLT             = 102266,
    SPELL_BLIZZARD              = 102267
};

enum WoETrashNpcs
{
    NPC_ENCHANTED_HIGHMISTRESS_FIRE     = 56579,
    NPC_ENCHANTED_HIGHMISTRESS_FROST    = 54589
};

enum WoETrashEvents
{
    EVENT_STRIKE_FEAR           = 1,
    EVENT_CRUSHING_LEAP,
    EVENT_QUEENS_BLADE,
    EVENT_SHIMMERING_STRIKE,
    EVENT_FEL_FLAMES_EYE,
    EVENT_HIGHMISTRESS_FIREBALL,
    EVENT_HIGHMISTRESS_FIREBOMB,
    EVENT_FROSTBOLT,
    EVENT_BLIZZARD
};

// Shared shape of the simple casters and fighters below
struct WoETrashAI : public ScriptedAI
{
    WoETrashAI(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    virtual void ExecuteEvent(uint32 eventId) = 0;

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    EventMap _events;
};

// 55503 - Legion Demon
struct npc_well_of_eternity_legion_demon : public WoETrashAI
{
    npc_well_of_eternity_legion_demon(Creature* creature) : WoETrashAI(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_STRIKE_FEAR, 5s, 7s);
        _events.ScheduleEvent(EVENT_CRUSHING_LEAP, 10s, 15s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_STRIKE_FEAR:
                DoCastAOE(SPELL_STRIKE_FEAR);
                _events.Repeat(10s, 15s);
                break;
            case EVENT_CRUSHING_LEAP:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 40.0f, true))
                    DoCast(target, SPELL_CRUSHING_LEAP);
                _events.Repeat(15s, 20s);
                break;
            default:
                break;
        }
    }
};

// 54612 - Eternal Champion
struct npc_well_of_eternity_eternal_champion : public WoETrashAI
{
    npc_well_of_eternity_eternal_champion(Creature* creature) : WoETrashAI(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_QUEENS_BLADE, 2s, 6s);
        _events.ScheduleEvent(EVENT_SHIMMERING_STRIKE, 9s, 12s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_QUEENS_BLADE:
                DoCastVictim(SPELL_QUEENS_BLADE);
                _events.Repeat(6s, 8s);
                break;
            case EVENT_SHIMMERING_STRIKE:
                DoCastAOE(SPELL_SHIMMERING_STRIKE);
                _events.Repeat(12s, 15s);
                break;
            default:
                break;
        }
    }
};

// 54747 - Eye of the Legion
struct npc_well_of_eternity_eye_of_the_legion : public WoETrashAI
{
    npc_well_of_eternity_eye_of_the_legion(Creature* creature) : WoETrashAI(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_FEL_FLAMES_EYE, 2s, 10s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        if (eventId == EVENT_FEL_FLAMES_EYE)
        {
            DoCastVictim(SPELL_FEL_FLAMES_EYE);
            _events.Repeat(10s, 15s);
        }
    }
};

// 56579, 54589 - Enchanted Highmistress
struct npc_well_of_eternity_enchanted_highmistress : public WoETrashAI
{
    npc_well_of_eternity_enchanted_highmistress(Creature* creature) : WoETrashAI(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (me->GetEntry() == NPC_ENCHANTED_HIGHMISTRESS_FIRE)
        {
            _events.ScheduleEvent(EVENT_HIGHMISTRESS_FIREBALL, 1ms);
            _events.ScheduleEvent(EVENT_HIGHMISTRESS_FIREBOMB, 7s, 12s);
        }
        else
        {
            _events.ScheduleEvent(EVENT_FROSTBOLT, 1ms);
            _events.ScheduleEvent(EVENT_BLIZZARD, 7s, 12s);
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_HIGHMISTRESS_FIREBALL:
                DoCastVictim(SPELL_HIGHMISTRESS_FIREBALL);
                _events.Repeat(2s);
                break;
            case EVENT_HIGHMISTRESS_FIREBOMB:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_HIGHMISTRESS_FIREBOMB);
                _events.Repeat(10s, 15s);
                break;
            case EVENT_FROSTBOLT:
                DoCastVictim(SPELL_FROSTBOLT);
                _events.Repeat(2s);
                break;
            case EVENT_BLIZZARD:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_BLIZZARD);
                _events.Repeat(20s, 25s);
                break;
            default:
                break;
        }
    }
};

enum WoETimeTransitDevice
{
    // gossip_menu_option 13406 holds all three destinations; each device shows its own menu text
    GOSSIP_MENU_DESTINATIONS        = 13406,
    GOSSIP_OPTION_GARDEN_ENTRANCE   = 0,
    GOSSIP_OPTION_AZSHARAS_PALACE   = 5,
    GOSSIP_OPTION_WELL_OF_ETERNITY  = 7,

    SPELL_TELEPORT_COURTYARD_ENTRANCE   = 107934,
    SPELL_TELEPORT_AZSHARAS_OVERLOOK    = 107979,
    SPELL_TELEPORT_WELL_OF_ETERNITY     = 107691
};

// 209997, 209998, 209999, 210000 - Time Transit Device
struct go_well_of_eternity_time_transit_device : public GameObjectAI
{
    go_well_of_eternity_time_transit_device(GameObject* go) : GameObjectAI(go), _instance(go->GetInstanceScript()) { }

    bool OnGossipHello(Player* player) override
    {
        if (player->IsInCombat())
            return true;

        InitGossipMenuFor(player, GOSSIP_MENU_DESTINATIONS);
        AddGossipItemFor(player, GOSSIP_MENU_DESTINATIONS, GOSSIP_OPTION_GARDEN_ENTRANCE, GOSSIP_SENDER_MAIN,
            GOSSIP_ACTION_INFO_DEF + uint32(SPELL_TELEPORT_COURTYARD_ENTRANCE));
        if (_instance->GetBossState(BOSS_PEROTHARN) == DONE)
            AddGossipItemFor(player, GOSSIP_MENU_DESTINATIONS, GOSSIP_OPTION_AZSHARAS_PALACE, GOSSIP_SENDER_MAIN,
                GOSSIP_ACTION_INFO_DEF + uint32(SPELL_TELEPORT_AZSHARAS_OVERLOOK));
        if (_instance->GetBossState(BOSS_QUEEN_AZSHARA) == DONE)
            AddGossipItemFor(player, GOSSIP_MENU_DESTINATIONS, GOSSIP_OPTION_WELL_OF_ETERNITY, GOSSIP_SENDER_MAIN,
                GOSSIP_ACTION_INFO_DEF + uint32(SPELL_TELEPORT_WELL_OF_ETERNITY));

        SendGossipMenuFor(player, player->GetGossipTextId(me->GetGOInfo()->GetGossipMenuId(), me), me->GetGUID());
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
            case SPELL_TELEPORT_COURTYARD_ENTRANCE:
            case SPELL_TELEPORT_AZSHARAS_OVERLOOK:
            case SPELL_TELEPORT_WELL_OF_ETERNITY:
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

void AddSC_well_of_eternity()
{
    RegisterWellOfEternityCreatureAI(npc_well_of_eternity_nozdormu);
    RegisterWellOfEternityCreatureAI(npc_well_of_eternity_legion_demon);
    RegisterWellOfEternityCreatureAI(npc_well_of_eternity_eternal_champion);
    RegisterWellOfEternityCreatureAI(npc_well_of_eternity_eye_of_the_legion);
    RegisterWellOfEternityCreatureAI(npc_well_of_eternity_enchanted_highmistress);
    RegisterWellOfEternityGameObjectAI(go_well_of_eternity_time_transit_device);
}
