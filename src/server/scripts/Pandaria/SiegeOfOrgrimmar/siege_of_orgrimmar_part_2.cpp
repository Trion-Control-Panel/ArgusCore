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

// Siege of Orgrimmar - Gates of Retribution: the Galakras faction leaders, the beach trash and the Kor'kron cannons,
// Vol'jin and Baine before the Iron Juggernaut, the Kor'kron trash in the city and Aysa Cloudsinger's rescue of Ji Firepaw

#include "ScriptMgr.h"
#include "siege_of_orgrimmar.h"
#include "Containers.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
    enum SOOPart2Texts
    {
        // Lady Jaina Proudmoore (72302)
        SAY_JAINA_GALAKRAS_INTRO_1      = 0,
        SAY_JAINA_GALAKRAS_INTRO_2      = 1,
        SAY_JAINA_GALAKRAS_INTRO_3      = 2,
        SAY_JAINA_GALAKRAS_INTRO_4      = 3,

        // King Varian Wrynn (72311)
        SAY_WRYNN_GALAKRAS_INTRO_1      = 0,
        SAY_WRYNN_GALAKRAS_INTRO_2      = 1,
        SAY_WRYNN_GALAKRAS_INTRO_3      = 2,
        SAY_WRYNN_GALAKRAS_INTRO_4      = 3,
        SAY_WRYNN_GALAKRAS_INTRO_5      = 4,
        SAY_WRYNN_GALAKRAS_INTRO_6      = 5,

        // Lor'themar Theron (72560)
        SAY_LORTHEMAR_GALAKRAS_INTRO_1  = 0,
        SAY_LORTHEMAR_GALAKRAS_INTRO_2  = 1,
        SAY_LORTHEMAR_GALAKRAS_INTRO_3  = 2,
        SAY_LORTHEMAR_GALAKRAS_INTRO_4  = 3,
        SAY_LORTHEMAR_GALAKRAS_INTRO_5  = 4,
        SAY_LORTHEMAR_GALAKRAS_INTRO_6  = 5,
        SAY_LORTHEMAR_GALAKRAS_INTRO_7  = 6,
        SAY_LORTHEMAR_GALAKRAS_INTRO_8  = 7,

        // Lady Sylvanas Windrunner (72561)
        SAY_SYLVANAS_GALAKRAS_INTRO_1   = 0,
        SAY_SYLVANAS_GALAKRAS_INTRO_2   = 1,
        SAY_SYLVANAS_GALAKRAS_INTRO_3   = 2,
        SAY_SYLVANAS_GALAKRAS_INTRO_4   = 3,
        SAY_SYLVANAS_GALAKRAS_INTRO_5   = 4,
        SAY_SYLVANAS_GALAKRAS_INTRO_7   = 6,

        // Vol'jin (73942)
        SAY_VOLJIN_EVENT_1              = 0,
        SAY_VOLJIN_EVENT_2              = 1,
        SAY_VOLJIN_INTRO_1              = 2,
        SAY_VOLJIN_INTRO_2              = 3,

        // Baine Bloodhoof (73941)
        SAY_BAINE_EVENT_1               = 0,
        SAY_BAINE_INTRO_1               = 1,
        SAY_BAINE_INTRO_2               = 2,
        SAY_BAINE_INTRO_3               = 3,

        // Aysa Cloudsinger (72438)
        SAY_AYSA_EVENT_1                = 0,
        SAY_AYSA_EVENT_2                = 1,
        SAY_AYSA_EVENT_3                = 2,
        SAY_AYSA_EVENT_4                = 3,
        SAY_AYSA_EVENT_5                = 4,
        SAY_AYSA_EVENT_6                = 5,
        SAY_AYSA_EVENT_7                = 6,

        // Overseer Komak (72455)
        SAY_KOMAK_EVENT_1               = 0,
        SAY_KOMAK_EVENT_2               = 1,
        SAY_KOMAK_EVENT_3               = 2
    };

    enum SOOPart2Spells
    {
        // Dragonmaw Bonecrusher
        SPELL_FRACTURE_AOE              = 147201,
        SPELL_FRACTURE_STUN             = 147200,
        SPELL_FRACTURE_CHANNEL          = 147202,
        SPELL_SHATTERING_ROAR           = 146897,

        // Dragonmaw Tidal Shaman
        SPELL_CHAIN_HEAL                = 146728,
        SPELL_HEALING_TIDE_TOTEM        = 146722,
        SPELL_HEALING_TIDE_AURA         = 146725,
        SPELL_TIDAL_WAVE_AOE            = 149187,
        SPELL_TIDAL_WAVE_DUMMY          = 148519,
        SPELL_TIDAL_WAVE_DMG            = 149188,

        // Dragonmaw Elite Grunt
        SPELL_THROW_AXE                 = 147669,

        // Dragonmaw Flagbearer
        SPELL_DRAGONMAW_FLAGBEARER      = 145232,

        // Kor'kron Cannon
        SPELL_SPIKE_MINE_DETONATION     = 145752,

        // Blind Blademaster
        SPELL_BLIND_CLEAVE              = 141192,
        SPELL_SWIFT_STRIKE              = 141190,

        // Overseer Komak
        SPELL_MORTAL_STRIKE             = 15708,
        SPELL_THREATENING_SHOUT         = 78710,
        SPELL_CHARGE                    = 22120,

        // Overlord Runthak
        SPELL_BONECRACKER               = 145568,

        // Hellscream Demolisher
        SPELL_HURL_BOULDER              = 145569,

        // Kor'kron Shadowmage
        SPELL_MIND_SPIKE                = 145550,
        SPELL_SHADOWFLAME               = 145551,

        // Kor'kron Arcweaver
        SPELL_ARCANE_SHOCK              = 145564,
        SPELL_MAGISTRIKE                = 145563,

        // Kor'kron Assassin
        SPELL_ASSASSINS_MARK            = 145561,
        SPELL_BACKSTAB                  = 145562,
        SPELL_STEALTH                   = 118969
    };

    enum SOOPart2Events
    {
        // Faction leaders: one event per step of the reference's scene sequences
        EVENT_INTRO_1 = 1,
        EVENT_INTRO_2,
        EVENT_INTRO_3,
        EVENT_INTRO_4,
        EVENT_INTRO_5,
        EVENT_INTRO_6,
        EVENT_INTRO_7,
        EVENT_INTRO_8,

        // Trash
        EVENT_FRACTURE,
        EVENT_SHATTERING_ROAR,
        EVENT_CHAIN_HEAL,
        EVENT_HEALING_TIDE_TOTEM,
        EVENT_TIDAL_WAVE,
        EVENT_THROW_AXE,
        EVENT_BLIND_CLEAVE,
        EVENT_SWIFT_STRIKE,
        EVENT_MORTAL_STRIKE,
        EVENT_BONECRACKER,
        EVENT_HURL_BOULDER,
        EVENT_MIND_SPIKE,
        EVENT_SHADOWFLAME,
        EVENT_ARCANE_SHOCK,
        EVENT_MAGISTRIKE,
        EVENT_BACKSTAB,

        // Aysa Cloudsinger
        EVENT_AYSA_INTRO,
        EVENT_KOMAK_TALK_1,
        EVENT_KOMAK_TALK_2,
        EVENT_AYSA_TALK_1,
        EVENT_AYSA_TALK_2,
        EVENT_KILL_JI_TALK,
        EVENT_KILL_JI_KILL,
        EVENT_CHECK_KOMAK_REACHED,
        EVENT_AYSA_TALK_3,
        EVENT_AYSA_TALK_4
    };

    enum SOOPart2Creatures
    {
        NPC_SPIKE_MINE = 72656
    };

    enum SOOPart2Actions
    {
        ACTION_AYSA_START_INTRO = 1,
        ACTION_AYSA_START_EVENT,
        ACTION_AYSA_KOMAK_DIED
    };

    enum SOOPart2MovePoints
    {
        POINT_FIRST     = 1,
        POINT_SECOND,
        POINT_LAST
    };

    Position const GalakrasNpcPos[3] =
    {
        { 1360.96f, -5404.39f, 10.32f, 4.89f }, // Jaina on the ship, facing the portal spot
        { 1431.70f, -4898.23f, 11.34f, 1.75f }, // Jaina / Lor'themar after the beach is taken
        { 1421.77f, -4901.12f, 11.36f, 1.76f }  // Varian / Sylvanas after the beach is taken
    };

    Position const VoljinIronJuggernautPos[3] =
    {
        { 1234.65f, -4402.92f, 25.94f, 0.08f },
        { 1250.27f, -4401.60f, 26.04f, 0.08f },
        { 1331.09f, -4382.75f, 26.04f, 0.24f }
    };

    Position const BaineIronJuggernautPos[3] =
    {
        { 1234.53f, -4407.77f, 25.64f, 0.06f },
        { 1251.90f, -4406.57f, 26.03f, 0.06f },
        { 1337.32f, -4388.00f, 26.13f, 0.22f }
    };

    Position const AysaPos[3] =
    {
        { 1485.46f, -4412.06f, 25.35f, 0.05f }, // first position
        { 1493.71f, -4411.01f, 23.93f, 0.08f }, // position after the intro
        { 1541.17f, -4404.84f, 18.47f, 0.10f }  // next to Ji
    };

    constexpr float BAINE_INTRO_DISTANCE = 100.0f;
    constexpr float AYSA_SEARCH_DISTANCE = 20.0f;

    // Both factions' leaders are spawned at the docks: the ones of the other faction are hidden
    void HideIfOtherFaction(Creature* me, Team team)
    {
        InstanceScript* instance = me->GetInstanceScript();
        if (!instance)
            return;

        uint32 instanceTeam = instance->GetData(DATA_TEAM_IN_INSTANCE);
        if (instanceTeam == ALLIANCE || instanceTeam == HORDE)
            me->SetVisible(instanceTeam == uint32(team));
    }

    void DoInstanceCreatureAction(WorldObject* searcher, uint32 type, int32 action)
    {
        if (InstanceScript* instance = searcher->GetInstanceScript())
            if (Creature* creature = instance->GetCreature(type))
                if (creature->IsAIEnabled())
                    creature->AI()->DoAction(action);
    }
}

// Base of the faction leaders at the docks: passive, kept active for their timed dialogues
struct npc_siege_of_orgrimmar_galakras_leader : public ScriptedAI
{
    npc_siege_of_orgrimmar_galakras_leader(Creature* creature, Team team) : ScriptedAI(creature), _team(team), _secondIntroDone(false) { }

    void InitializeAI() override
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);

        ScriptedAI::InitializeAI();
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        HideIfOtherFaction(me, _team);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
            ExecuteSceneEvent(eventId);
    }

protected:
    virtual void ExecuteSceneEvent(uint32 eventId) = 0;

    // Players start the encounter by talking to Jaina or Lor'themar once the cannons are destroyed (there is no gossip menu
    // for them in the data: the click itself starts it)
    bool HandleStartGossip(Player* player)
    {
        CloseGossipMenuFor(player);

        if (!_secondIntroDone || player->IsInCombat())
            return true;

        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);

        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_START_GALAKRAS, DONE);

        return true;
    }

    void ProcessSecondIntro(Position const& pos, bool enableGossip)
    {
        if (_secondIntroDone)
            return;

        _secondIntroDone = true;
        _events.Reset();
        me->CastStop();

        if (enableGossip)
            me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);

        me->NearTeleportTo(pos);
    }

    void ProcessResetGalakras()
    {
        if (_secondIntroDone)
            me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    EventMap _events;
    Team _team;
    bool _secondIntroDone;
};

// 72302 - Lady Jaina Proudmoore (Galakras)
struct npc_siege_of_orgrimmar_jaina_proudmoore_2 : public npc_siege_of_orgrimmar_galakras_leader
{
    npc_siege_of_orgrimmar_jaina_proudmoore_2(Creature* creature) : npc_siege_of_orgrimmar_galakras_leader(creature, ALLIANCE) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_FIRST_INTRO_GALAKRAS:
                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_1, 5s);
                _events.ScheduleEvent(EVENT_INTRO_2, 15s);
                _events.ScheduleEvent(EVENT_INTRO_3, 25s);
                _events.ScheduleEvent(EVENT_INTRO_4, 29s);
                _events.ScheduleEvent(EVENT_INTRO_5, 30s);
                break;
            case ACTION_SECOND_INTRO_GALAKRAS:
                ProcessSecondIntro(GalakrasNpcPos[1], true);
                break;
            case ACTION_START_GALAKRAS:
                me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_6, 6s);
                _events.ScheduleEvent(EVENT_INTRO_7, 21s);
                break;
            case ACTION_RESET_GALAKRAS:
                ProcessResetGalakras();
                break;
            default:
                break;
        }
    }

    bool OnGossipHello(Player* player) override
    {
        return HandleStartGossip(player);
    }

private:
    void ExecuteSceneEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_INTRO_1:
                Talk(SAY_JAINA_GALAKRAS_INTRO_1);
                break;
            case EVENT_INTRO_2:
                Talk(SAY_JAINA_GALAKRAS_INTRO_2);
                break;
            case EVENT_INTRO_3:
                me->GetMotionMaster()->MovePoint(POINT_FIRST, GalakrasNpcPos[0]);
                break;
            case EVENT_INTRO_4:
                me->SetFacingTo(GalakrasNpcPos[0].GetOrientation());
                break;
            case EVENT_INTRO_5:
                // Summons the Minor Portal to the docks
                DoCastSelf(SPELL_MINOR_PORTAL);
                break;
            case EVENT_INTRO_6:
                Talk(SAY_JAINA_GALAKRAS_INTRO_3);
                break;
            case EVENT_INTRO_7:
                Talk(SAY_JAINA_GALAKRAS_INTRO_4);
                break;
            default:
                break;
        }
    }
};

// 72311 - King Varian Wrynn (Galakras)
struct npc_siege_of_orgrimmar_king_varian_wrynn_2 : public npc_siege_of_orgrimmar_galakras_leader
{
    npc_siege_of_orgrimmar_king_varian_wrynn_2(Creature* creature) : npc_siege_of_orgrimmar_galakras_leader(creature, ALLIANCE) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_FIRST_INTRO_GALAKRAS:
                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_1, 8s);
                _events.ScheduleEvent(EVENT_INTRO_2, 21s);
                break;
            case ACTION_SECOND_INTRO_GALAKRAS:
                ProcessSecondIntro(GalakrasNpcPos[2], false);
                break;
            case ACTION_START_GALAKRAS:
                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_3, 1s);
                _events.ScheduleEvent(EVENT_INTRO_4, 10s);
                _events.ScheduleEvent(EVENT_INTRO_5, 26s);
                _events.ScheduleEvent(EVENT_INTRO_6, 32s);
                break;
            default:
                break;
        }
    }

private:
    void ExecuteSceneEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_INTRO_1:
                Talk(SAY_WRYNN_GALAKRAS_INTRO_1);
                break;
            case EVENT_INTRO_2:
                Talk(SAY_WRYNN_GALAKRAS_INTRO_2);
                break;
            case EVENT_INTRO_3:
                Talk(SAY_WRYNN_GALAKRAS_INTRO_3);
                break;
            case EVENT_INTRO_4:
                Talk(SAY_WRYNN_GALAKRAS_INTRO_4);
                break;
            case EVENT_INTRO_5:
                Talk(SAY_WRYNN_GALAKRAS_INTRO_5);
                break;
            case EVENT_INTRO_6:
                Talk(SAY_WRYNN_GALAKRAS_INTRO_6);
                break;
            default:
                break;
        }
    }
};

// 72560 - Lor'themar Theron (Galakras)
struct npc_siege_of_orgrimmar_lorthemar_theron_2 : public npc_siege_of_orgrimmar_galakras_leader
{
    npc_siege_of_orgrimmar_lorthemar_theron_2(Creature* creature) : npc_siege_of_orgrimmar_galakras_leader(creature, HORDE) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_FIRST_INTRO_GALAKRAS:
                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_1, 8s);
                _events.ScheduleEvent(EVENT_INTRO_2, 13s);
                _events.ScheduleEvent(EVENT_INTRO_3, 24s);
                _events.ScheduleEvent(EVENT_INTRO_4, 36s);
                break;
            case ACTION_SECOND_INTRO_GALAKRAS:
                ProcessSecondIntro(GalakrasNpcPos[1], true);
                break;
            case ACTION_START_GALAKRAS:
                me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_5, 1s);
                _events.ScheduleEvent(EVENT_INTRO_6, 16s);
                _events.ScheduleEvent(EVENT_INTRO_7, 23s);
                _events.ScheduleEvent(EVENT_INTRO_8, 29s);
                break;
            case ACTION_RESET_GALAKRAS:
                ProcessResetGalakras();
                break;
            default:
                break;
        }
    }

    bool OnGossipHello(Player* player) override
    {
        return HandleStartGossip(player);
    }

private:
    void ExecuteSceneEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_INTRO_1:
                Talk(SAY_LORTHEMAR_GALAKRAS_INTRO_1);
                break;
            case EVENT_INTRO_2:
                Talk(SAY_LORTHEMAR_GALAKRAS_INTRO_2);
                break;
            case EVENT_INTRO_3:
                Talk(SAY_LORTHEMAR_GALAKRAS_INTRO_3);
                break;
            case EVENT_INTRO_4:
                Talk(SAY_LORTHEMAR_GALAKRAS_INTRO_4);
                break;
            case EVENT_INTRO_5:
                Talk(SAY_LORTHEMAR_GALAKRAS_INTRO_5);
                break;
            case EVENT_INTRO_6:
                Talk(SAY_LORTHEMAR_GALAKRAS_INTRO_6);
                break;
            case EVENT_INTRO_7:
                Talk(SAY_LORTHEMAR_GALAKRAS_INTRO_7);
                break;
            case EVENT_INTRO_8:
                Talk(SAY_LORTHEMAR_GALAKRAS_INTRO_8);
                break;
            default:
                break;
        }
    }
};

// 72561 - Lady Sylvanas Windrunner (Galakras)
struct npc_siege_of_orgrimmar_sylvanas_windrunner_2 : public npc_siege_of_orgrimmar_galakras_leader
{
    npc_siege_of_orgrimmar_sylvanas_windrunner_2(Creature* creature) : npc_siege_of_orgrimmar_galakras_leader(creature, HORDE) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_FIRST_INTRO_GALAKRAS:
                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_1, 18s);
                _events.ScheduleEvent(EVENT_INTRO_2, 30s);
                _events.ScheduleEvent(EVENT_INTRO_3, 42s);
                _events.ScheduleEvent(EVENT_INTRO_4, 50s);
                break;
            case ACTION_SECOND_INTRO_GALAKRAS:
                ProcessSecondIntro(GalakrasNpcPos[2], false);
                break;
            case ACTION_START_GALAKRAS:
                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_5, 4s);
                _events.ScheduleEvent(EVENT_INTRO_6, 10s);
                break;
            default:
                break;
        }
    }

private:
    void ExecuteSceneEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_INTRO_1:
                Talk(SAY_SYLVANAS_GALAKRAS_INTRO_1);
                break;
            case EVENT_INTRO_2:
                Talk(SAY_SYLVANAS_GALAKRAS_INTRO_2);
                break;
            case EVENT_INTRO_3:
                Talk(SAY_SYLVANAS_GALAKRAS_INTRO_3);
                break;
            case EVENT_INTRO_4:
                Talk(SAY_SYLVANAS_GALAKRAS_INTRO_7);
                break;
            case EVENT_INTRO_5:
                Talk(SAY_SYLVANAS_GALAKRAS_INTRO_4);
                break;
            case EVENT_INTRO_6:
                Talk(SAY_SYLVANAS_GALAKRAS_INTRO_5);
                break;
            default:
                break;
        }
    }
};

// 73909 - Archmage Aethas Sunreaver: opens the Minor Portal to the docks for the Horde
struct npc_siege_of_orgrimmar_aethas_sunreaver : public npc_siege_of_orgrimmar_galakras_leader
{
    npc_siege_of_orgrimmar_aethas_sunreaver(Creature* creature) : npc_siege_of_orgrimmar_galakras_leader(creature, HORDE) { }

    void DoAction(int32 action) override
    {
        if (action != ACTION_FIRST_INTRO_GALAKRAS)
            return;

        _events.Reset();
        _events.ScheduleEvent(EVENT_INTRO_1, 8s);
    }

private:
    void ExecuteSceneEvent(uint32 eventId) override
    {
        if (eventId == EVENT_INTRO_1)
            DoCastSelf(SPELL_MINOR_PORTAL);
    }
};

// 72354 - Dragonmaw Bonecrusher
struct npc_siege_of_orgrimmar_dragonmaw_bonecrusher : public ScriptedAI
{
    npc_siege_of_orgrimmar_dragonmaw_bonecrusher(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_FRACTURE, 8s, 12s);
        _events.ScheduleEvent(EVENT_SHATTERING_ROAR, 2s, 4s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FRACTURE:
                    DoCastAOE(SPELL_FRACTURE_AOE);
                    _events.Repeat(25s, 30s);
                    break;
                case EVENT_SHATTERING_ROAR:
                    DoCastAOE(SPELL_SHATTERING_ROAR);
                    _events.Repeat(12s, 20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 72367 - Dragonmaw Tidal Shaman
struct npc_siege_of_orgrimmar_dragonmaw_tidal_shaman : public ScriptedAI
{
    npc_siege_of_orgrimmar_dragonmaw_tidal_shaman(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CHAIN_HEAL, 5s, 12s);
        _events.ScheduleEvent(EVENT_HEALING_TIDE_TOTEM, 10s, 20s);
        _events.ScheduleEvent(EVENT_TIDAL_WAVE, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TIDAL_WAVE:
                    DoCastAOE(SPELL_TIDAL_WAVE_AOE);
                    _events.Repeat(2s);
                    break;
                case EVENT_HEALING_TIDE_TOTEM:
                    DoCastSelf(SPELL_HEALING_TIDE_TOTEM);
                    _events.Repeat(25s, 35s);
                    break;
                case EVENT_CHAIN_HEAL:
                    // Chain Heal starts on the most injured ally, the caster itself when nobody is hurt
                    if (Unit* target = DoSelectLowestHpFriendly(40.0f))
                        DoCast(target, SPELL_CHAIN_HEAL);
                    else
                        DoCastSelf(SPELL_CHAIN_HEAL);
                    _events.Repeat(10s, 15s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 73086 - Healing Tide Totem
struct npc_siege_of_orgrimmar_healing_tide_totem : public ScriptedAI
{
    npc_siege_of_orgrimmar_healing_tide_totem(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);

        ScriptedAI::InitializeAI();
    }

    void Reset() override
    {
        if (!me->HasAura(SPELL_HEALING_TIDE_AURA))
            DoCastSelf(SPELL_HEALING_TIDE_AURA, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 72350 - Dragonmaw Elite Grunt
struct npc_siege_of_orgrimmar_dragonmaw_elite_grunt : public ScriptedAI
{
    npc_siege_of_orgrimmar_dragonmaw_elite_grunt(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_THROW_AXE, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_THROW_AXE:
                    // Thrown at a random player further than 15 yards
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, -15.0f, true))
                        DoCast(target, SPELL_THROW_AXE);
                    _events.Repeat(7s, 12s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 72351 - Dragonmaw Flagbearer
struct npc_siege_of_orgrimmar_dragonmaw_flagbearer : public ScriptedAI
{
    npc_siege_of_orgrimmar_dragonmaw_flagbearer(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        if (!me->HasAura(SPELL_DRAGONMAW_FLAGBEARER))
            me->AddAura(SPELL_DRAGONMAW_FLAGBEARER, me);
    }
};

// 72358 - Kor'kron Cannon: players blow it up with a Spike Mine, the second Galakras intro starts once all 7 are destroyed
struct npc_siege_of_orgrimmar_korkron_cannon : public ScriptedAI
{
    npc_siege_of_orgrimmar_korkron_cannon(Creature* creature) : ScriptedAI(creature), _isMineActivated(false) { }

    void Reset() override
    {
        if (!_isMineActivated)
            me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    bool OnGossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);

        if (_isMineActivated || player->IsInCombat())
            return true;

        _isMineActivated = true;
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);

        if (Creature* mine = me->SummonCreature(NPC_SPIKE_MINE, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 10s))
            mine->CastSpell(mine, SPELL_SPIKE_MINE_DETONATION, false);

        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_KORKRON_CANNON_DESTROYED, DONE);

        return true;
    }

private:
    bool _isMineActivated;
};

// 221522 - Minor Portal (summoned by Jaina / Aethas): takes players to the docks
struct go_siege_of_orgrimmar_minor_portal : public GameObjectAI
{
    go_siege_of_orgrimmar_minor_portal(GameObject* go) : GameObjectAI(go) { }

    // Returning true keeps the spell-summoned portal from despawning on use
    bool OnGossipHello(Player* player) override
    {
        player->CastSpell(player, SPELL_MINOR_PORTAL_TELEPORT_PLAYER, true);
        return true;
    }
};

// 73942 - Vol'jin (before the Iron Juggernaut)
struct npc_siege_of_orgrimmar_voljin_1 : public ScriptedAI
{
    npc_siege_of_orgrimmar_voljin_1(Creature* creature) : ScriptedAI(creature), _isIntroDone(false), _isFirstStartDone(false) { }

    void InitializeAI() override
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);

        ScriptedAI::InitializeAI();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_IRON_JUGGERNAUT_INTRO:
            {
                if (_isIntroDone)
                    break;

                _isIntroDone = true;

                InstanceScript* instance = me->GetInstanceScript();
                if (!instance || instance->GetBossState(DATA_IRON_JUGGERNAUT) != NOT_STARTED)
                    break;

                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_1, 15s);
                _events.ScheduleEvent(EVENT_INTRO_2, 46s);
                break;
            }
            case ACTION_IRON_JUGGERNAUT_START:
                if (_isFirstStartDone)
                    break;

                _isFirstStartDone = true;
                _events.Reset();
                Talk(SAY_VOLJIN_EVENT_1);
                me->GetMotionMaster()->MovePoint(POINT_FIRST, VoljinIronJuggernautPos[0]);
                break;
            case ACTION_IRON_JUGGERNAUT_DEAD:
                _events.Reset();
                Talk(SAY_VOLJIN_EVENT_2);
                me->GetMotionMaster()->MovePoint(POINT_LAST, VoljinIronJuggernautPos[2]);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_FIRST)
            me->GetMotionMaster()->MovePoint(POINT_SECOND, VoljinIronJuggernautPos[1]);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_INTRO_1:
                    Talk(SAY_VOLJIN_INTRO_1);
                    break;
                case EVENT_INTRO_2:
                    Talk(SAY_VOLJIN_INTRO_2);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _isIntroDone;
    bool _isFirstStartDone;
};

// 73941 - Baine Bloodhoof (before the Iron Juggernaut): starts the intro dialogue with Vol'jin when the raid approaches
struct npc_siege_of_orgrimmar_baine_bloodhoof_1 : public ScriptedAI
{
    npc_siege_of_orgrimmar_baine_bloodhoof_1(Creature* creature) : ScriptedAI(creature), _isIntroDone(false), _isFirstStartDone(false) { }

    void InitializeAI() override
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);

        ScriptedAI::InitializeAI();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_isIntroDone || !who->IsPlayer() || !me->IsWithinDist(who, BAINE_INTRO_DISTANCE))
            return;

        DoAction(ACTION_IRON_JUGGERNAUT_INTRO);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_IRON_JUGGERNAUT_INTRO:
            {
                if (_isIntroDone)
                    break;

                _isIntroDone = true;

                InstanceScript* instance = me->GetInstanceScript();
                if (!instance || instance->GetBossState(DATA_IRON_JUGGERNAUT) != NOT_STARTED)
                    break;

                DoInstanceCreatureAction(me, DATA_VOLJIN_1, ACTION_IRON_JUGGERNAUT_INTRO);

                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_1, 1s);
                _events.ScheduleEvent(EVENT_INTRO_2, 26s);
                _events.ScheduleEvent(EVENT_INTRO_3, 64s);
                break;
            }
            case ACTION_IRON_JUGGERNAUT_START:
                if (_isFirstStartDone)
                    break;

                _isFirstStartDone = true;
                _events.Reset();
                _events.ScheduleEvent(EVENT_INTRO_4, 4s);
                me->GetMotionMaster()->MovePoint(POINT_FIRST, BaineIronJuggernautPos[0]);
                break;
            case ACTION_IRON_JUGGERNAUT_DEAD:
                _events.Reset();
                me->GetMotionMaster()->MovePoint(POINT_LAST, BaineIronJuggernautPos[2]);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_FIRST)
            me->GetMotionMaster()->MovePoint(POINT_SECOND, BaineIronJuggernautPos[1]);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_INTRO_1:
                    Talk(SAY_BAINE_INTRO_1);
                    break;
                case EVENT_INTRO_2:
                    Talk(SAY_BAINE_INTRO_2);
                    break;
                case EVENT_INTRO_3:
                    Talk(SAY_BAINE_INTRO_3);
                    break;
                case EVENT_INTRO_4:
                    Talk(SAY_BAINE_EVENT_1);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _isIntroDone;
    bool _isFirstStartDone;
};

// 72131 - Blind Blademaster: pulling the one next to Aysa Cloudsinger starts her intro
struct npc_siege_of_orgrimmar_blind_blademaster : public ScriptedAI
{
    npc_siege_of_orgrimmar_blind_blademaster(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_BLIND_CLEAVE, 8s, 15s);
        _events.ScheduleEvent(EVENT_SWIFT_STRIKE, 1s, 3s);

        if (Creature* aysa = me->FindNearestCreature(NPC_AYSA_CLOUDSINGER, AYSA_SEARCH_DISTANCE))
            if (aysa->IsAIEnabled())
                aysa->AI()->DoAction(ACTION_AYSA_START_INTRO);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BLIND_CLEAVE:
                    DoCastAOE(SPELL_BLIND_CLEAVE);
                    _events.Repeat(15s, 25s);
                    break;
                case EVENT_SWIFT_STRIKE:
                    DoCastVictim(SPELL_SWIFT_STRIKE);
                    _events.Repeat(2s, 4s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 72438 - Aysa Cloudsinger: Overseer Komak executes Ji Firepaw after 5 minutes unless the raid kills him first
struct npc_siege_of_orgrimmar_aysa_cloudsinger : public ScriptedAI
{
    enum AysaPhases
    {
        PHASE_NONE,         // before the intro and the event
        PHASE_INTRO,        // the intro is done, the event is not started
        PHASE_EVENT,        // Komak is interrogating Ji
        PHASE_JI_KILLED,    // Komak killed Ji, Aysa attacks him
        PHASE_KOMAK_KILLED, // the raid killed Komak in time
        PHASE_EVENT_DONE    // Komak killed Aysa too
    };

    npc_siege_of_orgrimmar_aysa_cloudsinger(Creature* creature) : ScriptedAI(creature), _phase(PHASE_NONE) { }

    void InitializeAI() override
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);

        ScriptedAI::InitializeAI();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_AYSA_START_INTRO:
                if (_phase != PHASE_NONE)
                    break;

                _phase = PHASE_INTRO;
                _events.ScheduleEvent(EVENT_AYSA_INTRO, 1s);
                break;
            case ACTION_AYSA_START_EVENT:
                if (_phase != PHASE_INTRO)
                    break;

                _phase = PHASE_EVENT;
                _events.ScheduleEvent(EVENT_KOMAK_TALK_1, 1s);
                _events.ScheduleEvent(EVENT_KILL_JI_TALK, 5min);
                break;
            case ACTION_AYSA_KOMAK_DIED:
                // Also when the raid kills Komak before the interrogation started
                if (_phase >= PHASE_JI_KILLED)
                    break;

                _phase = PHASE_KOMAK_KILLED;
                _events.Reset();
                me->SetStandState(UNIT_STAND_STATE_STAND);
                me->GetMotionMaster()->MovePoint(POINT_LAST, AysaPos[2]);
                _events.ScheduleEvent(EVENT_AYSA_TALK_3, 8s);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_FIRST && _phase < PHASE_JI_KILLED)
            me->GetMotionMaster()->MovePoint(POINT_SECOND, AysaPos[1]);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_AYSA_INTRO:
                    Talk(SAY_AYSA_EVENT_1);
                    me->SetWalk(false);
                    me->GetMotionMaster()->MovePoint(POINT_FIRST, AysaPos[0]);
                    break;
                case EVENT_KOMAK_TALK_1:
                    if (Creature* komak = GetKomak())
                        komak->AI()->Talk(SAY_KOMAK_EVENT_1);
                    _events.ScheduleEvent(EVENT_KOMAK_TALK_2, 4s);
                    break;
                case EVENT_KOMAK_TALK_2:
                    if (Creature* komak = GetKomak())
                        komak->AI()->Talk(SAY_KOMAK_EVENT_2);
                    _events.ScheduleEvent(EVENT_AYSA_TALK_1, 5s);
                    break;
                case EVENT_AYSA_TALK_1:
                    me->SetStandState(UNIT_STAND_STATE_STAND);
                    Talk(SAY_AYSA_EVENT_2);
                    _events.ScheduleEvent(EVENT_AYSA_TALK_2, 5s);
                    break;
                case EVENT_AYSA_TALK_2:
                    Talk(SAY_AYSA_EVENT_3);
                    break;
                case EVENT_KILL_JI_TALK:
                    KomakTalksBeforeKill();
                    break;
                case EVENT_KILL_JI_KILL:
                    KomakKillsJi();
                    break;
                case EVENT_CHECK_KOMAK_REACHED:
                    if (!KomakKillsAysa())
                        _events.Repeat(1s);
                    break;
                case EVENT_AYSA_TALK_3:
                    Talk(SAY_AYSA_EVENT_6);
                    _events.ScheduleEvent(EVENT_AYSA_TALK_4, 11s);
                    break;
                case EVENT_AYSA_TALK_4:
                    Talk(SAY_AYSA_EVENT_7);
                    // Aysa should carry Ji out of Orgrimmar (a vehicle is missing for that): both leave instead
                    me->DespawnOrUnsummon(10s);
                    if (Creature* ji = GetJi())
                        ji->DespawnOrUnsummon(10s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    Creature* GetKomak()
    {
        Creature* komak = nullptr;
        if (InstanceScript* instance = me->GetInstanceScript())
            komak = instance->GetCreature(DATA_OVERSEER_KOMAK);
        return komak && komak->IsAIEnabled() ? komak : nullptr;
    }

    Creature* GetJi()
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            return instance->GetCreature(DATA_JI_FIREPAW);
        return nullptr;
    }

    void KomakTalksBeforeKill()
    {
        if (_phase != PHASE_EVENT)
            return;

        Creature* komak = GetKomak();
        if (!komak || !komak->IsAlive())
            return;

        // The execution waits while the raid fights Komak
        if (komak->IsInCombat() || komak->IsInEvadeMode())
        {
            _events.ScheduleEvent(EVENT_KILL_JI_TALK, 5s);
            return;
        }

        _phase = PHASE_JI_KILLED;
        komak->AI()->Talk(SAY_KOMAK_EVENT_3);
        _events.ScheduleEvent(EVENT_KILL_JI_KILL, 1s);
    }

    void KomakKillsJi()
    {
        Creature* komak = GetKomak();
        if (!komak || !komak->IsAlive())
            return;

        if (Creature* ji = GetJi())
            if (ji->IsAlive())
                Unit::Kill(komak, ji);

        Talk(SAY_AYSA_EVENT_4);
        me->GetMotionMaster()->MoveChase(komak);
        _events.ScheduleEvent(EVENT_CHECK_KOMAK_REACHED, 1s);
    }

    bool KomakKillsAysa()
    {
        Creature* komak = GetKomak();
        if (!komak || !komak->IsAlive())
            return true;

        if (!komak->IsWithinMeleeRange(me))
            return false;

        _phase = PHASE_EVENT_DONE;
        Talk(SAY_AYSA_EVENT_5);
        Unit::Kill(komak, me);
        return true;
    }

    EventMap _events;
    AysaPhases _phase;
};

// 72454 - Ji Firepaw
struct npc_siege_of_orgrimmar_ji_firepaw : public ScriptedAI
{
    npc_siege_of_orgrimmar_ji_firepaw(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);

        ScriptedAI::InitializeAI();
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 72455 - Overseer Komak
struct npc_siege_of_orgrimmar_overseer_komak : public ScriptedAI
{
    npc_siege_of_orgrimmar_overseer_komak(Creature* creature) : ScriptedAI(creature), _threateningShoutDone(false) { }

    void Reset() override
    {
        _events.Reset();
        _threateningShoutDone = false;
    }

    void JustEngagedWith(Unit* who) override
    {
        DoCast(who, SPELL_CHARGE);
        _events.ScheduleEvent(EVENT_MORTAL_STRIKE, 5s, 8s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_threateningShoutDone || !me->HealthBelowPctDamaged(30, damage))
            return;

        _threateningShoutDone = true;
        DoCastSelf(SPELL_THREATENING_SHOUT);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        DoInstanceCreatureAction(me, DATA_AYSA_CLOUDSINGER, ACTION_AYSA_KOMAK_DIED);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MORTAL_STRIKE:
                    DoCastVictim(SPELL_MORTAL_STRIKE);
                    _events.Repeat(12s, 15s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
    bool _threateningShoutDone;
};

// 72191 - Overlord Runthak
struct npc_siege_of_orgrimmar_overlord_runthak : public ScriptedAI
{
    npc_siege_of_orgrimmar_overlord_runthak(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_BONECRACKER, 8s, 12s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BONECRACKER:
                    DoCastAOE(SPELL_BONECRACKER);
                    _events.Repeat(10s, 20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 72194 - Hellscream Demolisher: a stationary siege engine, hurls boulders while its target is out of melee range
struct npc_siege_of_orgrimmar_hellscream_demolisher : public ScriptedAI
{
    npc_siege_of_orgrimmar_hellscream_demolisher(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void InitializeAI() override
    {
        me->SetBoundingRadius(5.0f);
        me->SetCombatReach(5.0f);

        ScriptedAI::InitializeAI();
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_HURL_BOULDER, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_HURL_BOULDER:
                    if (!me->IsWithinMeleeRange(me->GetVictim()))
                    {
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                            DoCast(target, SPELL_HURL_BOULDER);
                        _events.Repeat(5s);
                    }
                    else
                        _events.Repeat(1s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 72150 - Kor'kron Shadowmage
struct npc_siege_of_orgrimmar_korkron_shadowmage : public ScriptedAI
{
    npc_siege_of_orgrimmar_korkron_shadowmage(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_MIND_SPIKE, 1ms);
        _events.ScheduleEvent(EVENT_SHADOWFLAME, 8s, 12s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MIND_SPIKE:
                    DoCastVictim(SPELL_MIND_SPIKE);
                    _events.Repeat(2s);
                    break;
                case EVENT_SHADOWFLAME:
                    DoCastVictim(SPELL_SHADOWFLAME);
                    _events.Repeat(10s, 15s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 71771 - Kor'kron Arcweaver
struct npc_siege_of_orgrimmar_korkron_arcweaver : public ScriptedAI
{
    npc_siege_of_orgrimmar_korkron_arcweaver(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        // Unstable Blink (143433 / 143471) stays unused: the random blink lands the caster inside the geometry
        _events.ScheduleEvent(EVENT_ARCANE_SHOCK, 1ms);
        _events.ScheduleEvent(EVENT_MAGISTRIKE, 5s, 10s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ARCANE_SHOCK:
                    DoCastVictim(SPELL_ARCANE_SHOCK);
                    _events.Repeat(1500ms);
                    break;
                case EVENT_MAGISTRIKE:
                    DoCastAOE(SPELL_MAGISTRIKE);
                    _events.Repeat(15s, 20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 71772 - Kor'kron Assassin
struct npc_siege_of_orgrimmar_korkron_assassin : public ScriptedAI
{
    npc_siege_of_orgrimmar_korkron_assassin(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();

        if (!me->HasAura(SPELL_STEALTH))
            me->AddAura(SPELL_STEALTH, me);
    }

    void JustEngagedWith(Unit* who) override
    {
        DoCast(who, SPELL_ASSASSINS_MARK, true);
        _events.ScheduleEvent(EVENT_BACKSTAB, 2s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BACKSTAB:
                    if (Unit* victim = me->GetVictim())
                        if (victim->isInBack(me))
                            DoCast(victim, SPELL_BACKSTAB);
                    _events.Repeat(2s, 3s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 147201 - Fracture: one random enemy is stunned and channelled on
class spell_siege_of_orgrimmar_fracture_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FRACTURE_STUN, SPELL_FRACTURE_CHANNEL });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_FRACTURE_STUN, true);
        caster->CastSpell(target, SPELL_FRACTURE_CHANNEL, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siege_of_orgrimmar_fracture_aoe::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_siege_of_orgrimmar_fracture_aoe::HandleHitTarget, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 149187 - Tidal Wave: hits one random enemy
class spell_siege_of_orgrimmar_tidal_wave_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TIDAL_WAVE_DUMMY, SPELL_TIDAL_WAVE_DMG });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_TIDAL_WAVE_DUMMY, true);
        caster->CastSpell(target, SPELL_TIDAL_WAVE_DMG, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siege_of_orgrimmar_tidal_wave_aoe::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_siege_of_orgrimmar_tidal_wave_aoe::HandleHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 9280 - Aysa Cloudsinger's area trigger near Overseer Komak: starts the interrogation
class at_soo_aysa_cloudsinger : public AreaTriggerScript
{
public:
    at_soo_aysa_cloudsinger() : AreaTriggerScript("at_soo_aysa_cloudsinger") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        DoInstanceCreatureAction(player, DATA_AYSA_CLOUDSINGER, ACTION_AYSA_START_EVENT);
        return true;
    }
};

void AddSC_siege_of_orgrimmar_part_2()
{
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_jaina_proudmoore_2);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_king_varian_wrynn_2);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_lorthemar_theron_2);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_sylvanas_windrunner_2);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_aethas_sunreaver);

    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_dragonmaw_bonecrusher);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_dragonmaw_tidal_shaman);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_healing_tide_totem);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_dragonmaw_elite_grunt);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_dragonmaw_flagbearer);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_korkron_cannon);
    RegisterSiegeOfOrgrimmarGameObjectAI(go_siege_of_orgrimmar_minor_portal);

    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_voljin_1);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_baine_bloodhoof_1);

    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_blind_blademaster);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_aysa_cloudsinger);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_ji_firepaw);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_overseer_komak);

    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_overlord_runthak);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_hellscream_demolisher);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_korkron_shadowmage);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_korkron_arcweaver);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_korkron_assassin);

    RegisterSpellScript(spell_siege_of_orgrimmar_fracture_aoe);
    RegisterSpellScript(spell_siege_of_orgrimmar_tidal_wave_aoe);

    new at_soo_aysa_cloudsinger();
}
