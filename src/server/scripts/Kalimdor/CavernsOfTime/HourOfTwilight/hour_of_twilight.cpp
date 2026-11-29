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
#include "hour_of_twilight.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include <array>

enum ThrallSpells
{
    SPELL_LAVA_BURST                = 107980,
    SPELL_GHOST_WOLF                = 2645,
    SPELL_BLOODLUST                 = 103834,
    SPELL_RISING_FIRE_TOTEM         = 108374,
    SPELL_CLEANSE_SPIRIT            = 103550,
    SPELL_WATER_SHELL_CHANNEL       = 103688,

    // Debuffs Thrall suffers or removes
    SPELL_ICY_TOMB_STUN             = 103251,
    SPELL_ENGULFING_TWILIGHT        = 103762,
    SPELL_RIGHTEOUS_SHEAR           = 103151,
    SPELL_TWILIGHT_SHEAR            = 103363
};

enum ThrallTexts
{
    // 54548 - at the entrance
    SAY_ENTRANCE_START              = 0,

    // 55779 - Arcurion
    SAY_ARCURION_ARRIVE             = 0,
    SAY_ARCURION_SHOW_YOURSELF      = 1,
    SAY_ARCURION_ENGAGE             = 2,
    SAY_ARCURION_TORRENT            = 3,
    SAY_ARCURION_DONE               = 4,

    // 54972 - Asira Dawnslayer
    SAY_ASIRA_REVEAL                = 0,
    SAY_ASIRA_ENGAGE                = 1,
    SAY_ASIRA_DONE_1                = 2,
    SAY_ASIRA_DONE_2                = 3,

    // 54634 - on the way down to the Wyrmrest Temple
    SAY_CORRIDOR_MOVE_ON            = 0
};

enum ThrallEvents
{
    EVENT_THRALL_SHOW_YOURSELF      = 1,
    EVENT_THRALL_LAVA_BURST_SERVITOR,
    EVENT_THRALL_LAVA_BURST_BOSS,
    EVENT_THRALL_RISING_FIRE_TOTEM,
    EVENT_THRALL_CLEANSE_SPIRIT,
    EVENT_THRALL_TALK_DONE_1,
    EVENT_THRALL_TALK_DONE_2,
    EVENT_THRALL_LEAVE
};

enum ThrallMisc
{
    GOSSIP_MENU_THRALL_ENTRANCE     = 13015,
    GOSSIP_MENU_THRALL_ARCURION     = 13164,
    GOSSIP_MENU_THRALL_ASIRA        = 13063,

    POINT_ENTRANCE_LEAVE            = 1,
    POINT_ARCURION_FIGHT,
    POINT_ARCURION_LEAVE,
    POINT_CORRIDOR_1,
    POINT_CORRIDOR_2
};

Position const ThrallEntranceLeavePos   = { 4899.00f, 215.70f, 99.20f };
Position const ThrallArcurionFightPos   = { 4789.49f, 80.28f, 71.49f };
Position const ThrallArcurionLeavePos   = { 4717.08f, 30.2465f, 75.1964f };     // Ice Wall Exit Stalker
Position const ThrallCorridorPos1       = { 3711.68f, 286.64f, -99.76f };
Position const ThrallCorridorPos2       = { 3671.92f, 285.59f, -118.63f };
Position const WaterShellPos            = { 3539.34f, 262.37f, -115.97f, 2.424074f };

// 54548, 55779, 54972, 54634, 54971 - Thrall
struct npc_hour_of_twilight_thrall : public ScriptedAI
{
    npc_hour_of_twilight_thrall(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _started(false) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToNPC(true);
        if (me->IsInWorld())
            UpdateVisibility();
    }

    void JustAppeared() override
    {
        UpdateVisibility();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // Thrall carries the Dragon Soul, he must survive
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_started || me->GetEntry() != NPC_THRALL_CORRIDOR || !who->IsPlayer() || !IsShown())
            return;

        if (!me->IsWithinDistInMap(who, 25.0f) || !me->IsWithinLOSInMap(who))
            return;

        _started = true;
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        Talk(SAY_CORRIDOR_MOVE_ON, who);
        DoCastSelf(SPELL_GHOST_WOLF);
        me->GetMotionMaster()->MovePoint(POINT_CORRIDOR_1, ThrallCorridorPos1);
    }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 /*gossipListId*/) override
    {
        uint32 expectedMenu = 0;
        switch (me->GetEntry())
        {
            case NPC_THRALL_ENTRANCE:
                expectedMenu = GOSSIP_MENU_THRALL_ENTRANCE;
                break;
            case NPC_THRALL_ARCURION:
                expectedMenu = GOSSIP_MENU_THRALL_ARCURION;
                break;
            case NPC_THRALL_ASIRA:
                expectedMenu = GOSSIP_MENU_THRALL_ASIRA;
                break;
            default:
                return false;
        }

        if (menuId != expectedMenu)
            return false;

        CloseGossipMenuFor(player);
        if (_started || player->IsInCombat())
            return true;

        _started = true;
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);

        switch (me->GetEntry())
        {
            case NPC_THRALL_ENTRANCE:
                Talk(SAY_ENTRANCE_START, player);
                DoCastSelf(SPELL_GHOST_WOLF);
                me->GetMotionMaster()->MovePoint(POINT_ENTRANCE_LEAVE, ThrallEntranceLeavePos);
                break;
            case NPC_THRALL_ARCURION:
                me->GetMotionMaster()->MovePoint(POINT_ARCURION_FIGHT, ThrallArcurionFightPos);
                break;
            case NPC_THRALL_ASIRA:
                Talk(SAY_ASIRA_REVEAL, player);
                if (Creature* asira = _instance->GetCreature(BOSS_ASIRA_DAWNSLAYER))
                    asira->AI()->DoAction(ACTION_BOSS_REVEAL);
                break;
            default:
                break;
        }

        return true;
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_ENTRANCE_LEAVE:
            case POINT_ARCURION_LEAVE:
            case POINT_CORRIDOR_2:
                me->DespawnOrUnsummon();
                break;
            case POINT_ARCURION_FIGHT:
                me->SetHomePosition(ThrallArcurionFightPos);
                Talk(SAY_ARCURION_ARRIVE);
                _events.ScheduleEvent(EVENT_THRALL_SHOW_YOURSELF, 4s);
                break;
            case POINT_CORRIDOR_1:
                me->GetMotionMaster()->MovePoint(POINT_CORRIDOR_2, ThrallCorridorPos2);
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_THRALL_REFRESH:
                UpdateVisibility();
                break;
            case ACTION_THRALL_ENCOUNTER_START:
                me->SetImmuneToNPC(false);
                switch (me->GetEntry())
                {
                    case NPC_THRALL_ARCURION:
                        Talk(SAY_ARCURION_ENGAGE);
                        _events.ScheduleEvent(EVENT_THRALL_LAVA_BURST_SERVITOR, 6s);
                        break;
                    case NPC_THRALL_ASIRA:
                        Talk(SAY_ASIRA_ENGAGE);
                        _events.ScheduleEvent(EVENT_THRALL_LAVA_BURST_BOSS, 1s);
                        _events.ScheduleEvent(EVENT_THRALL_RISING_FIRE_TOTEM, 15s);
                        break;
                    case NPC_THRALL_BENEDICTUS:
                        _events.ScheduleEvent(EVENT_THRALL_LAVA_BURST_BOSS, 1s);
                        _events.ScheduleEvent(EVENT_THRALL_CLEANSE_SPIRIT, 12s);
                        break;
                    default:
                        break;
                }
                break;
            case ACTION_THRALL_ENCOUNTER_RESET:
                LeaveEncounter();
                me->GetMotionMaster()->MoveTargetedHome();
                break;
            case ACTION_THRALL_ENCOUNTER_DONE:
                LeaveEncounter();
                if (me->GetEntry() == NPC_THRALL_ARCURION)
                {
                    _events.ScheduleEvent(EVENT_THRALL_TALK_DONE_1, 2s);
                    _events.ScheduleEvent(EVENT_THRALL_LEAVE, 8s);
                }
                else if (me->GetEntry() == NPC_THRALL_ASIRA)
                {
                    _events.ScheduleEvent(EVENT_THRALL_TALK_DONE_1, 2s);
                    _events.ScheduleEvent(EVENT_THRALL_TALK_DONE_2, 8s);
                    _events.ScheduleEvent(EVENT_THRALL_LEAVE, 14s);
                }
                break;
            case ACTION_THRALL_ARCURION_TORRENT:
                Talk(SAY_ARCURION_TORRENT);
                DoCastSelf(SPELL_BLOODLUST, true);
                _events.CancelEvent(EVENT_THRALL_LAVA_BURST_SERVITOR);
                _events.ScheduleEvent(EVENT_THRALL_LAVA_BURST_BOSS, 1s);
                break;
            case ACTION_THRALL_WAVE_OF_VIRTUE:
                // Those who stand in the Water Shell are not swept away
                if (Creature* waterShell = me->SummonCreature(NPC_WATER_SHELL, WaterShellPos, TEMPSUMMON_TIMED_DESPAWN, 20s))
                    DoCast(waterShell, SPELL_WATER_SHELL_CHANNEL, true);
                break;
            case ACTION_THRALL_TWILIGHT_EPIPHANY:
                _events.Reset();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_THRALL_SHOW_YOURSELF:
                    Talk(SAY_ARCURION_SHOW_YOURSELF);
                    if (Creature* arcurion = _instance->GetCreature(BOSS_ARCURION))
                        arcurion->AI()->DoAction(ACTION_BOSS_REVEAL);
                    break;
                case EVENT_THRALL_LAVA_BURST_SERVITOR:
                    if (Creature* servitor = FindFrozenServitor())
                        DoCast(servitor, SPELL_LAVA_BURST);
                    _events.Repeat(2s);
                    break;
                case EVENT_THRALL_LAVA_BURST_BOSS:
                    if (Creature* boss = GetCurrentBoss())
                        if (boss->IsAlive() && boss->IsInCombat())
                            DoCast(boss, SPELL_LAVA_BURST);
                    _events.Repeat(me->GetEntry() == NPC_THRALL_ARCURION ? 1s : 3s);
                    break;
                case EVENT_THRALL_RISING_FIRE_TOTEM:
                    if (Player* player = SelectRandomPlayer(40.0f, [](Player const*) { return true; }))
                        DoCast(player, SPELL_RISING_FIRE_TOTEM);
                    _events.Repeat(15s);
                    break;
                case EVENT_THRALL_CLEANSE_SPIRIT:
                    if (Player* player = SelectRandomPlayer(60.0f, [](Player const* target)
                        {
                            return target->HasAura(SPELL_RIGHTEOUS_SHEAR) || target->HasAura(SPELL_TWILIGHT_SHEAR);
                        }))
                        DoCast(player, SPELL_CLEANSE_SPIRIT);
                    _events.Repeat(12s);
                    break;
                case EVENT_THRALL_TALK_DONE_1:
                    Talk(me->GetEntry() == NPC_THRALL_ARCURION ? SAY_ARCURION_DONE : SAY_ASIRA_DONE_1);
                    break;
                case EVENT_THRALL_TALK_DONE_2:
                    Talk(SAY_ASIRA_DONE_2);
                    break;
                case EVENT_THRALL_LEAVE:
                    if (me->GetEntry() == NPC_THRALL_ARCURION)
                    {
                        DoCastSelf(SPELL_GHOST_WOLF);
                        me->GetMotionMaster()->MovePoint(POINT_ARCURION_LEAVE, ThrallArcurionLeavePos);
                    }
                    else
                        me->DespawnOrUnsummon();
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool IsShown() const
    {
        switch (me->GetEntry())
        {
            case NPC_THRALL_ASIRA:
                return _instance->GetBossState(BOSS_ARCURION) == DONE;
            case NPC_THRALL_CORRIDOR:
            case NPC_THRALL_BENEDICTUS:
                return _instance->GetBossState(BOSS_ASIRA_DAWNSLAYER) == DONE;
            default:
                return true;
        }
    }

    void UpdateVisibility()
    {
        me->SetVisible(IsShown());
    }

    void LeaveEncounter()
    {
        _events.Reset();
        me->RemoveAurasDueToSpell(SPELL_ICY_TOMB_STUN);
        me->RemoveAurasDueToSpell(SPELL_ENGULFING_TWILIGHT);
        me->RemoveAurasDueToSpell(SPELL_BLOODLUST);
        me->InterruptNonMeleeSpells(false);
        me->CombatStop(true);
        me->SetImmuneToNPC(true);
    }

    Creature* GetCurrentBoss() const
    {
        switch (me->GetEntry())
        {
            case NPC_THRALL_ARCURION:
                return _instance->GetCreature(BOSS_ARCURION);
            case NPC_THRALL_ASIRA:
                return _instance->GetCreature(BOSS_ASIRA_DAWNSLAYER);
            case NPC_THRALL_BENEDICTUS:
                return _instance->GetCreature(BOSS_ARCHBISHOP_BENEDICTUS);
            default:
                return nullptr;
        }
    }

    // Only the servitors Arcurion calls in fight, the ones frozen in the cliffs are scenery
    Creature* FindFrozenServitor() const
    {
        std::list<Creature*> servitors;
        me->GetCreatureListWithEntryInGrid(servitors, NPC_FROZEN_SERVITOR_ARCURION, 100.0f);
        servitors.remove_if([](Creature const* servitor) { return !servitor->IsSummon() || !servitor->IsAlive(); });
        if (servitors.empty())
            return nullptr;

        servitors.sort(Trinity::ObjectDistanceOrderPred(me));
        return servitors.front();
    }

    template <typename Predicate>
    Player* SelectRandomPlayer(float range, Predicate predicate) const
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, range);
        players.remove_if([&predicate](Player const* player) { return !player->IsAlive() || player->IsGameMaster() || !predicate(player); });
        if (players.empty())
            return nullptr;

        return Trinity::Containers::SelectRandomContainerElement(players);
    }

    InstanceScript* _instance;
    EventMap _events;
    bool _started;
};

enum TrashSpells
{
    // Frozen Servitor, Crystalline Elemental
    SPELL_ICY_BOULDER_TRASH         = 105433,
    SPELL_IMPALE                    = 104019,

    // Twilight's Hammer in the canyon
    SPELL_STEALTH                   = 102921,
    SPELL_GARROTE                   = 102925,
    SPELL_BACKSTAB                  = 102924,
    SPELL_EVISCERATE                = 102967,
    SPELL_STAGGERING_BLOW           = 103000,
    SPELL_CLEAVE                    = 103001,
    SPELL_MORTAL_STRIKE             = 103002,
    SPELL_SHOOT                     = 102978,
    SPELL_DISENGAGE                 = 102975,
    SPELL_ICE_ARROW                 = 108443,
    SPELL_BASH                      = 102990,
    SPELL_BEATDOWN                  = 102989,
    SPELL_MIND_FLAY                 = 103024,
    SPELL_HUNGERING_SHADOWS         = 103021,

    // Faceless on the way down to the Wyrmrest Temple
    SPELL_TENTACLE_SMASH            = 102848,
    SPELL_SQUEEZE_LIFELESS          = 102861,
    SPELL_SEEKING_SHADOWS           = 102984,
    SPELL_SHADOW_VOLLEY             = 102992,
    SPELL_SHADOW_BORE               = 102995
};

enum TrashCreatureIds
{
    NPC_FROZEN_SERVITOR             = 54555,
    NPC_CRYSTALLINE_ELEMENTAL       = 55559,
    NPC_TWILIGHT_ASSASSIN           = 55106,
    NPC_TWILIGHT_RANGER             = 55107,
    NPC_TWILIGHT_SHADOW_WALKER      = 55109,
    NPC_TWILIGHT_THUG               = 55111,
    NPC_TWILIGHT_BRUISER            = 55112,
    NPC_FACELESS_BRUTE              = 54632,
    NPC_FACELESS_SHADOW_WEAVER      = 54633,
    NPC_SHADOW_BORER                = 54686
};

enum class TrashTarget : uint8
{
    Victim,
    Random,
    Self,
    SelfInMelee     // only while the victim stands in melee range
};

struct TrashAbility
{
    uint32 Entry;
    uint32 SpellId;
    TrashTarget Target;
    uint32 FirstMin;
    uint32 FirstMax;
    uint32 RepeatMin;
    uint32 RepeatMax;
};

constexpr std::array<TrashAbility, 18> TrashAbilities =
{ {
    { NPC_FROZEN_SERVITOR,          SPELL_ICY_BOULDER_TRASH,    TrashTarget::Random,        3000,   7000,   3000,   7000    },
    { NPC_CRYSTALLINE_ELEMENTAL,    SPELL_IMPALE,               TrashTarget::Random,        3000,   7000,   3000,   7000    },
    { NPC_TWILIGHT_ASSASSIN,        SPELL_EVISCERATE,           TrashTarget::Victim,        6000,   6000,   25000,  25000   },
    { NPC_TWILIGHT_BRUISER,         SPELL_CLEAVE,               TrashTarget::Victim,        3000,   3000,   5000,   7000    },
    { NPC_TWILIGHT_BRUISER,         SPELL_STAGGERING_BLOW,      TrashTarget::Victim,        4000,   4000,   10000,  12000   },
    { NPC_TWILIGHT_BRUISER,         SPELL_MORTAL_STRIKE,        TrashTarget::Victim,        7000,   7000,   10000,  12000   },
    { NPC_TWILIGHT_RANGER,          SPELL_SHOOT,                TrashTarget::Victim,        1000,   1000,   2000,   2000    },
    { NPC_TWILIGHT_RANGER,          SPELL_ICE_ARROW,            TrashTarget::Random,        3000,   7000,   7000,   10000   },
    { NPC_TWILIGHT_RANGER,          SPELL_DISENGAGE,            TrashTarget::SelfInMelee,   2000,   2000,   15000,  15000   },
    { NPC_TWILIGHT_THUG,            SPELL_BASH,                 TrashTarget::Random,        3000,   7000,   3000,   7000    },
    { NPC_TWILIGHT_THUG,            SPELL_BEATDOWN,             TrashTarget::Self,          10000,  10000,  15000,  15000   },
    { NPC_TWILIGHT_SHADOW_WALKER,   SPELL_MIND_FLAY,            TrashTarget::Random,        2000,   5000,   3000,   7000    },
    { NPC_TWILIGHT_SHADOW_WALKER,   SPELL_HUNGERING_SHADOWS,    TrashTarget::Self,          10000,  10000,  6000,   6000    },
    { NPC_FACELESS_BRUTE,           SPELL_TENTACLE_SMASH,       TrashTarget::Victim,        2000,   5000,   8000,   12000   },
    { NPC_FACELESS_BRUTE,           SPELL_SQUEEZE_LIFELESS,     TrashTarget::Victim,        10000,  10000,  15000,  20000   },
    { NPC_FACELESS_SHADOW_WEAVER,   SPELL_SEEKING_SHADOWS,      TrashTarget::Random,        2000,   5000,   5000,   5000    },
    { NPC_FACELESS_SHADOW_WEAVER,   SPELL_SHADOW_VOLLEY,        TrashTarget::Self,          7000,   10000,  5000,   5000    },
    { NPC_SHADOW_BORER,             SPELL_SHADOW_BORE,          TrashTarget::Random,        2000,   5000,   12000,  15000   }
} };

// 54555, 55559, 55106, 55107, 55109, 55111, 55112, 54632, 54633, 54686 - Hour of Twilight trash
struct npc_hour_of_twilight_trash : public ScriptedAI
{
    npc_hour_of_twilight_trash(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        if (me->GetEntry() == NPC_TWILIGHT_ASSASSIN)
            DoCastSelf(SPELL_STEALTH, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        // The assassins open from stealth
        if (me->GetEntry() == NPC_TWILIGHT_ASSASSIN)
        {
            DoCast(who, SPELL_GARROTE, true);
            DoCast(who, SPELL_BACKSTAB, true);
        }

        for (std::size_t i = 0; i < TrashAbilities.size(); ++i)
        {
            TrashAbility const& ability = TrashAbilities[i];
            if (ability.Entry == me->GetEntry())
                _events.ScheduleEvent(uint32(i + 1), Milliseconds(ability.FirstMin), Milliseconds(ability.FirstMax));
        }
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
            TrashAbility const& ability = TrashAbilities[eventId - 1];
            switch (ability.Target)
            {
                case TrashTarget::Victim:
                    DoCastVictim(ability.SpellId);
                    break;
                case TrashTarget::Random:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, ability.SpellId);
                    break;
                case TrashTarget::Self:
                    DoCastSelf(ability.SpellId);
                    break;
                case TrashTarget::SelfInMelee:
                    if (me->GetVictim() && me->IsWithinMeleeRange(me->GetVictim()))
                        DoCastSelf(ability.SpellId);
                    break;
            }

            _events.ScheduleEvent(eventId, Milliseconds(ability.RepeatMin), Milliseconds(ability.RepeatMax));

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

void AddSC_hour_of_twilight()
{
    RegisterHourOfTwilightAI(npc_hour_of_twilight_thrall);
    RegisterHourOfTwilightAI(npc_hour_of_twilight_trash);
}
