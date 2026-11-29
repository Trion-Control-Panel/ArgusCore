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

// The Lost Isles (map 648, zone 4720), main island: from Cluster Cluck to Warchief's Emissary, when the goblins leave
// for Orgrimmar. The first island is in zone_lost_isles.cpp. Most of this part of the chain is plain quest data plus the
// phases 180-185 set up in the world database; the scripts below are only the pieces the engine cannot do from data.

#include "ScriptMgr.h"
#include "CrossPartitionGuard.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "Vehicle.h"

#include <list>

namespace
{
// Map Partitioning: `action(a, b)` runs at once when this thread may touch both objects, otherwise at the serial barrier
// with both found again by GUID (dropped if either has left the world by then). The action captures values only.
template <typename Action>
void DoWithPair(WorldObject* a, WorldObject* b, Action action)
{
    if (!Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair(a->GetMap(), a, b, false, action))
        action(a, b);
}

// Kill credit for `player`, on the thread that may touch it
void CreditPlayer(WorldObject* from, Player* player, uint32 creditEntry)
{
    DoWithPair(from, player, [creditEntry](WorldObject* /*from*/, WorldObject* target)
    {
        target->ToPlayer()->KilledMonsterCredit(creditEntry);
    });
}

// `creature` despawns after `delay`, on the thread that may touch it
void DespawnFrom(WorldObject* from, Creature* creature, Milliseconds delay)
{
    DoWithPair(from, creature, [delay](WorldObject* /*from*/, WorldObject* target)
    {
        target->ToCreature()->DespawnOrUnsummon(delay);
    });
}

// The first player sitting in `vehicle`
Player* GetPlayerPassenger(Unit* vehicle)
{
    if (Vehicle* kit = vehicle->GetVehicleKit())
        for (auto const& [seatId, seat] : kit->Seats)
            if (seat.Passenger.Guid.IsPlayer())
                return ObjectAccessor::GetPlayer(*vehicle, seat.Passenger.Guid);
    return nullptr;
}
}

/*######
## Cluster Cluck (24671)
######*/

enum ClusterCluck
{
    QUEST_CLUSTER_CLUCK                 = 24671,
    NPC_WILD_CLUCKER                    = 38111,
    NPC_CLUSTER_CLUCK_KILL_CREDIT       = 38117
};

// 71170 - Remote Control Fireworks: cast by the player on a Wild Clucker (spellclick, or the quest item)
class spell_lost_isles_remote_control_fireworks : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* clucker = GetHitCreature();
        if (!player || !clucker || clucker->GetEntry() != NPC_WILD_CLUCKER || !clucker->IsAlive())
            return;

        if (player->GetQuestStatus(QUEST_CLUSTER_CLUCK) != QUEST_STATUS_INCOMPLETE)
            return;

        player->KilledMonsterCredit(NPC_CLUSTER_CLUCK_KILL_CREDIT);
        // The bird is caught: it leaves and comes back with its spawn timer
        DespawnFrom(player, clucker, 1s);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_remote_control_fireworks::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

/*######
## Town-In-A-Box: Under Attack (24901)
######*/

enum TownInABoxUnderAttack
{
    NPC_BC_ELIMINATOR                   = 38526,
    NPC_TOWN_IN_A_BOX_KILL_CREDIT       = 38536
};

// 38531 - Oomlot Warrior: counts for the player manning a B.C. Eliminator cannon when the cannon kills it
struct npc_lost_isles_oomlot_warrior : public ScriptedAI
{
    npc_lost_isles_oomlot_warrior(Creature* creature) : ScriptedAI(creature) { }

    void JustDied(Unit* killer) override
    {
        if (!killer)
            return;

        Unit* cannon = killer->GetEntry() == NPC_BC_ELIMINATOR ? killer : killer->GetVehicleBase();
        if (!cannon || cannon->GetEntry() != NPC_BC_ELIMINATOR)
            return;

        if (Player* player = GetPlayerPassenger(cannon))
            CreditPlayer(me, player, NPC_TOWN_IN_A_BOX_KILL_CREDIT);
    }
};

/*######
## Zombies vs. Super Booster Rocket Boots (24942)
######*/

enum RocketBoots
{
    QUEST_ZOMBIES_VS_ROCKET_BOOTS       = 24942,
    NPC_SUPER_BOOSTER_ROCKET_BOOTS      = 38802,
    NPC_GOBLIN_ZOMBIE                   = 38753,
    NPC_ZOMBIES_KILL_CREDIT             = 38807,

    SPELL_ROCKET_BOOTS_DAMAGE_TRIGGER   = 72885,
    SPELL_ROCKET_BOOTS_SUMMON           = 72889
};

// 72891 - Super Booster Rocket Boots (quest item): put the boots on
class spell_lost_isles_super_booster_rocket_boots : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetVehicleBase())
            return;

        if (player->GetQuestStatus(QUEST_ZOMBIES_VS_ROCKET_BOOTS) != QUEST_STATUS_INCOMPLETE)
            return;

        player->CastSpell(player, SPELL_ROCKET_BOOTS_SUMMON, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_super_booster_rocket_boots::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 72889 - Zombies vs. Super Booster Rocket Boots: Summon Spell. Effect 0 summons and seats the player in the boots,
// effect 1 (dummy on the caster) starts the stomping damage.
class spell_lost_isles_rocket_boots_summon : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_ROCKET_BOOTS_DAMAGE_TRIGGER, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_rocket_boots_summon::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 72885 - Zombies vs. Super Booster Rocket Boots: Damage - Trigger. Lasts while the player wears the boots; once the
// quest is complete the player steps out of them.
class spell_lost_isles_rocket_boots_damage_trigger : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        Unit* boots = target->GetVehicleBase();
        if (!boots || boots->GetEntry() != NPC_SUPER_BOOSTER_ROCKET_BOOTS)
        {
            PreventDefaultAction();
            Remove();
            return;
        }

        Player* player = target->ToPlayer();
        if (player && player->GetQuestStatus(QUEST_ZOMBIES_VS_ROCKET_BOOTS) != QUEST_STATUS_INCOMPLETE)
        {
            PreventDefaultAction();
            Remove();
            // Not from inside the aura tick: the player's own event queue, on its own thread
            player->m_Events.AddEventAtOffset([player]()
            {
                player->ExitVehicle();
            }, 500ms);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_lost_isles_rocket_boots_damage_trigger::HandlePeriodic, EFFECT_0,
            SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 72886 - Zombies vs. Super Booster Rocket Boots: Damage - Effect. Only the Goblin Zombies under the boots are hit,
// and each one it kills counts for the wearer.
class spell_lost_isles_rocket_boots_damage : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* object)
        {
            Creature* creature = object->ToCreature();
            return !creature || creature->GetEntry() != NPC_GOBLIN_ZOMBIE || !creature->IsAlive();
        });
    }

    void HandleAfterHit()
    {
        Unit* target = GetHitUnit();
        if (!target || target->IsAlive())
            return;

        if (Player* player = GetCaster()->GetCharmerOrOwnerPlayerOrPlayerItself())
            CreditPlayer(GetCaster(), player, NPC_ZOMBIES_KILL_CREDIT);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lost_isles_rocket_boots_damage::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENTRY);
        AfterHit += SpellHitFn(spell_lost_isles_rocket_boots_damage::HandleAfterHit);
    }
};

// 38802 - Super Booster Rocket Boots: gone once the wearer steps out
struct npc_lost_isles_super_booster_rocket_boots : public ScriptedAI
{
    npc_lost_isles_super_booster_rocket_boots(Creature* creature) : ScriptedAI(creature) { }

    void PassengerBoarded(Unit* /*passenger*/, int8 /*seatId*/, bool apply) override
    {
        if (!apply)
            me->DespawnOrUnsummon(1s);
    }
};

/*######
## Volcanoth! (24958)
######*/

enum Volcanoth
{
    QUEST_VOLCANOTH                     = 24958,
    NPC_VOLCANOTH_KILL_CREDIT           = 38868,

    SPELL_VOLCANIC_BREATH               = 73097,

    EVENT_VOLCANIC_BREATH               = 1
};

// 38855 - Volcanoth. The quest objective is the Volcanoth! Kill Credit, which the beast itself does not give: on its
// death every player nearby who is on the quest gets it.
struct npc_lost_isles_volcanoth : public ScriptedAI
{
    npc_lost_isles_volcanoth(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_VOLCANIC_BREATH, 5s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 60.0f);
        for (Player* player : players)
            if (player->GetQuestStatus(QUEST_VOLCANOTH) == QUEST_STATUS_INCOMPLETE)
                CreditPlayer(me, player, NPC_VOLCANOTH_KILL_CREDIT);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_VOLCANIC_BREATH)
        {
            DoCastVictim(SPELL_VOLCANIC_BREATH);
            _events.Repeat(12s);
        }
    }

private:
    EventMap _events;
};

/*######
## Morale Boost (25122)
######*/

enum MoraleBoost
{
    QUEST_MORALE_BOOST                  = 25122,
    NPC_ACE                             = 38441,
    NPC_IZZY                            = 38647,
    NPC_GOBBER                          = 38746,
    NPC_GOBLIN_SURVIVOR                 = 38409
};

// 73583 - Kaja'Cola Zero-One (quest item): each friend who drinks one counts once for the objective of their entry
class spell_lost_isles_kaja_cola_zero_one : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* target = GetHitCreature();
        if (!player || !target || !target->IsAlive())
            return;

        if (player->GetQuestStatus(QUEST_MORALE_BOOST) != QUEST_STATUS_INCOMPLETE)
            return;

        switch (target->GetEntry())
        {
            case NPC_ACE:
            case NPC_IZZY:
            case NPC_GOBBER:
                player->KilledMonsterCredit(target->GetEntry());
                break;
            case NPC_GOBLIN_SURVIVOR:
                player->KilledMonsterCredit(NPC_GOBLIN_SURVIVOR);
                // The survivor runs off, so the same one cannot be counted twice
                DespawnFrom(player, target, 3s);
                break;
            default:
                break;
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_kaja_cola_zero_one::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

/*######
## Escape Velocity (25214)
######*/

enum EscapeVelocity
{
    QUEST_ESCAPE_VELOCITY               = 25214,
    NPC_CAPTURED_GOBLIN                 = 39456,

    SPELL_ESCAPE_VELOCITY_CAGE          = 73926,
    SPELL_ESCAPE_VELOCITY_ROCKETS       = 73948,

    POINT_ESCAPE_VELOCITY_UP            = 1
};

// 73947 - Escape Velocity: On Interact (spellclick on a Captured Goblin): the goblin rockets out of its cage
class spell_lost_isles_escape_velocity_interact : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* goblin = GetHitCreature();
        if (!player || !goblin || goblin->GetEntry() != NPC_CAPTURED_GOBLIN || !goblin->HasAura(SPELL_ESCAPE_VELOCITY_CAGE))
            return;

        if (player->GetQuestStatus(QUEST_ESCAPE_VELOCITY) != QUEST_STATUS_INCOMPLETE)
            return;

        player->KilledMonsterCredit(NPC_CAPTURED_GOBLIN);

        DoWithPair(player, goblin, [](WorldObject* /*player*/, WorldObject* target)
        {
            Creature* freed = target->ToCreature();
            freed->RemoveAurasDueToSpell(SPELL_ESCAPE_VELOCITY_CAGE);
            freed->CastSpell(freed, SPELL_ESCAPE_VELOCITY_ROCKETS, true);
            freed->SetDisableGravity(true);
            freed->GetMotionMaster()->MovePoint(POINT_ESCAPE_VELOCITY_UP, freed->GetPositionX(), freed->GetPositionY(),
                freed->GetPositionZ() + 40.0f, false);
            freed->DespawnOrUnsummon(4s);
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lost_isles_escape_velocity_interact::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

/*######
## Warchief's Emissary (25266)
######*/

enum WarchiefsEmissary
{
    SPELL_TELEPORT_AND_BIND_TO_ORGRIMMAR    = 74029
};

// 25266 - Warchief's Emissary: Thrall sends the player to Orgrimmar. The 7.3.5 data has no gossip for Thrall here,
// so the teleport (74029, which also binds the hearthstone and drops the phase 185 aura) follows the quest accept.
class quest_lost_isles_warchiefs_emissary : public QuestScript
{
public:
    quest_lost_isles_warchiefs_emissary() : QuestScript("quest_lost_isles_warchiefs_emissary") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus != QUEST_STATUS_INCOMPLETE || player->GetMapId() != 648)
            return;

        // The player's own event queue: leave Thrall's quest window closed before the teleport
        player->m_Events.AddEventAtOffset([player]()
        {
            if (player->GetMapId() == 648 && player->IsAlive())
                player->CastSpell(player, SPELL_TELEPORT_AND_BIND_TO_ORGRIMMAR, true);
        }, 3s);
    }
};

void AddSC_lost_isles_main()
{
    RegisterSpellScript(spell_lost_isles_remote_control_fireworks);
    RegisterCreatureAI(npc_lost_isles_oomlot_warrior);
    RegisterSpellScript(spell_lost_isles_super_booster_rocket_boots);
    RegisterSpellScript(spell_lost_isles_rocket_boots_summon);
    RegisterSpellScript(spell_lost_isles_rocket_boots_damage_trigger);
    RegisterSpellScript(spell_lost_isles_rocket_boots_damage);
    RegisterCreatureAI(npc_lost_isles_super_booster_rocket_boots);
    RegisterCreatureAI(npc_lost_isles_volcanoth);
    RegisterSpellScript(spell_lost_isles_kaja_cola_zero_one);
    RegisterSpellScript(spell_lost_isles_escape_velocity_interact);
    new quest_lost_isles_warchiefs_emissary();
}
