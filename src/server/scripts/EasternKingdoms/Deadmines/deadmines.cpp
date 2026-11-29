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
#include "deadmines.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Vehicle.h"

/*######
## Defias Cannons on the ship
######*/

enum DefiasCannon
{
    SPELL_CANNONBALL            = 89697,
    SOUND_CANNON_FIRE           = 1400,
    SOUND_DESTROY_DOOR          = 3079,
    EVENT_CANNON_BLAST          = 1
};

// Each cannon spawn shoots at its own Scorch Mark Bunny
std::array<std::pair<Position, Position>, 8> const CannonTargets =
{ {
    { { -30.2622f, -793.069f, 19.237f   }, { 0.512153f, -768.229f, 9.80134f } },
    { { -72.1059f, -786.894f, 39.5538f  }, { -72.559f,  -731.221f, 8.5869f  } },
    { { -58.6424f, -787.132f, 39.3505f  }, { -49.3264f, -730.056f, 9.32048f } },
    { { -82.3142f, -775.5f,   26.8933f  }, { -100.849f, -703.773f, 9.29407f } },
    { { -46.901f,  -783.155f, 18.4898f  }, { -30.6337f, -727.731f, 8.52102f } },
    { { -89.2569f, -782.528f, 17.2564f  }, { -88.4253f, -724.722f, 8.67503f } },
    { { -122.925f, -388.813f, 59.0769f  }, { -91.9409f, -375.307f, 57.9774f } },
    { { -40.0035f, -793.302f, 39.4754f  }, { -12.0556f, -740.252f, 9.10946f } }
} };

// 48266 - Defias Cannon
struct npc_defias_cannon : public ScriptedAI
{
    npc_defias_cannon(Creature* creature) : ScriptedAI(creature), _unmanned(false) { }

    void Reset() override
    {
        SetCombatMovement(false);
        _events.Reset();
        _unmanned = false;
        _events.ScheduleEvent(EVENT_CANNON_BLAST, 3s, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_unmanned)
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_CANNON_BLAST)
                continue;

            // Fired by its crew; once the crew is dead, the cannon can be used by the players
            if (!HasSupporter())
            {
                _unmanned = true;
                me->SetUninteractible(false);
                return;
            }

            if (Creature* target = GetTarget())
                me->CastSpell(target, SPELL_CANNONBALL, false);
            _events.Repeat(3s, 5s);
        }
    }

private:
    bool HasSupporter() const
    {
        return me->FindNearestCreature(NPC_OGRE_HENCHMAN, 7.0f) || me->FindNearestCreature(NPC_DEFIAS_PIRATE, 5.0f);
    }

    Creature* GetTarget()
    {
        if (Creature* target = ObjectAccessor::GetCreature(*me, _targetGUID))
            return target;

        for (auto const& [source, destination] : CannonTargets)
        {
            if (!me->IsInDist(&source, 1.0f))
                continue;

            Creature* target = nullptr;
            std::list<Creature*> bunnies;
            me->GetCreatureListWithEntryInGrid(bunnies, NPC_SCORCH_MARK_BUNNY_JMF, 150.0f);
            for (Creature* bunny : bunnies)
            {
                if (bunny->IsInDist(&destination, 1.0f))
                {
                    target = bunny;
                    break;
                }
            }

            // The world database usually spawns the bunnies already; only add one when it does not
            if (!target)
                target = me->SummonCreature(NPC_SCORCH_MARK_BUNNY_JMF, destination);

            if (target)
                _targetGUID = target->GetGUID();
            return target;
        }

        return nullptr;
    }

    EventMap _events;
    ObjectGuid _targetGUID;
    bool _unmanned;
};

// 16398 - Defias Cannon
struct go_defias_cannon : public GameObjectAI
{
    go_defias_cannon(GameObject* go) : GameObjectAI(go), _instance(go->GetInstanceScript()) { }

    bool OnGossipHello(Player* player) override
    {
        GameObject* ironCladDoor = _instance ? _instance->GetGameObject(DATA_IRON_CLAD_DOOR) : nullptr;
        if (!ironCladDoor)
            ironCladDoor = me->FindNearestGameObject(GO_IRON_CLAD_DOOR, 30.0f);
        if (!ironCladDoor || ironCladDoor->GetGoState() != GO_STATE_READY)
            return true;

        me->SetGoState(GO_STATE_ACTIVE);
        me->PlayDistanceSound(SOUND_CANNON_FIRE, player);
        ironCladDoor->SetGoState(GO_STATE_DESTROYED);
        ironCladDoor->PlayDistanceSound(SOUND_DESTROY_DOOR, player);

        // The defias guarding the door rush out to see what happened
        MoveCreatureInside(NPC_DEFIAS_SHADOWGUARD);
        MoveCreatureInside(NPC_DEFIAS_ENFORCER);
        MoveCreatureInside(NPC_DEFIAS_BLOODWIZARD);
        return true;
    }

private:
    void MoveCreatureInside(uint32 entry)
    {
        if (Creature* defias = me->FindNearestCreature(entry, 20.0f))
        {
            defias->SetWalk(false);
            defias->GetMotionMaster()->MovePoint(0, -102.7f, -655.9f, defias->GetPositionZ());
        }
    }

    InstanceScript* _instance;
};

/*######
## Goblin engineers behind the heavy door to the foundry
######*/

enum GoblinEngineer
{
    SPELL_COSMETIC_COWER        = 78087,
    SPELL_FEIGN_DEATH           = 57626,
    SAY_ENGINEER_FLEE           = 0
};

// 48439 - Goblin Engineer
// 48280 - Goblin Craftsman
struct npc_goblin_engineer : public ScriptedAI
{
    npc_goblin_engineer(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        // Those trapped behind the heavy door cower, the others lie dead in the foundry
        if (me->FindNearestGameObject(GO_HEAVY_DOOR_2, 20.0f))
            me->AddAura(SPELL_COSMETIC_COWER, me);
        else
            me->AddAura(SPELL_FEIGN_DEATH, me);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 17154 - Heavy Door
struct go_heavy_door : public GameObjectAI
{
    go_heavy_door(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* /*player*/) override
    {
        FreeEngineers(NPC_GOBLIN_ENGINEER);
        FreeEngineers(NPC_GOBLIN_CRAFTSMAN);
        // Let the door open normally
        return false;
    }

private:
    void FreeEngineers(uint32 entry)
    {
        std::list<Creature*> engineers;
        me->GetCreatureListWithEntryInGrid(engineers, entry, 50.0f);
        for (Creature* engineer : engineers)
        {
            if (!engineer->IsAlive() || !engineer->HasAura(SPELL_COSMETIC_COWER))
                continue;

            engineer->RemoveAurasDueToSpell(SPELL_COSMETIC_COWER);
            engineer->GetMotionMaster()->MoveCharge(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 5.0f);
            engineer->DespawnOrUnsummon(3s);
            if (engineer->IsAIEnabled())
                engineer->AI()->Talk(SAY_ENGINEER_FLEE);
        }
    }
};

/*######
## Vision of the Past (Westfall quest scene, phase 231)
######*/

enum VisionOfThePast
{
    EVENT_START_MOVEMENT        = 1,
    EVENT_REWARD_PASSENGER,
    EVENT_EXIT_VISION,

    ACTION_VANCLEEF_DEAD        = 2,
    SAY_VISION_INTRO            = 0,
    SPELL_QUEST_CREDIT          = 79620,
    POINT_VISION_END            = 1
};

Position const VisionEntryPos = { -97.6376f, -690.562f, 24.3914f, 0.0f };
Position const VisionLeavePos = { -19.5636f, -377.193f, 60.8038f, 0.0f };

std::array<Position, 6> const VisionPath =
{ {
    { -96.52084f, -701.3229f, 26.23725f },
    { -72.3125f,  -732.9184f, 34.70948f },
    { -40.28125f, -763.783f,  43.5428f  },
    { -2.125f,    -818.7014f, 57.0428f  },
    { -27.65799f, -850.7101f, 57.0428f  },
    { -63.17188f, -829.3177f, 47.68164f }
} };

// 42693 - Vision of the Past
struct npc_vision_of_the_past : public ScriptedAI
{
    npc_vision_of_the_past(Creature* creature) : ScriptedAI(creature) { }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_VISION_END)
            return;

        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_VISION_OF_THE_PAST, IN_PROGRESS);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_VANCLEEF_DEAD)
            _events.ScheduleEvent(EVENT_REWARD_PASSENGER, 3s);
    }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        if (apply)
        {
            who->SetCanFly(true);
            who->SetDisableGravity(true);

            me->SetCanFly(true);
            me->SetDisableGravity(true);
            me->NearTeleportTo(VisionEntryPos);

            Talk(SAY_VISION_INTRO, who);
            _events.ScheduleEvent(EVENT_START_MOVEMENT, 3s);
        }
        else
        {
            who->SetCanFly(false);
            who->SetDisableGravity(false);
            who->NearTeleportTo(VisionLeavePos);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_START_MOVEMENT:
                    me->GetMotionMaster()->LaunchMoveSpline([](Movement::MoveSplineInit& init)
                    {
                        Movement::PointsArray path;
                        // MoveSplineInit replaces the first point with the current position
                        path.emplace_back(VisionEntryPos.GetPositionX(), VisionEntryPos.GetPositionY(), VisionEntryPos.GetPositionZ());
                        for (Position const& pos : VisionPath)
                            path.emplace_back(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
                        init.MovebyPath(path);
                        init.SetFly();
                        init.SetSmooth();
                    }, POINT_VISION_END, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
                    break;
                case EVENT_REWARD_PASSENGER:
                    if (Unit* passenger = GetPassenger())
                    {
                        me->NearTeleportTo(VisionLeavePos);
                        passenger->CastSpell(passenger, SPELL_QUEST_CREDIT, true);
                    }
                    _events.ScheduleEvent(EVENT_EXIT_VISION, 1s);
                    break;
                case EVENT_EXIT_VISION:
                    if (Unit* passenger = GetPassenger())
                        passenger->ExitVehicle();
                    if (InstanceScript* instance = me->GetInstanceScript())
                        instance->SetData(DATA_VISION_OF_THE_PAST, SPECIAL);
                    me->DespawnOrUnsummon(1s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    Unit* GetPassenger() const
    {
        if (Vehicle* vehicle = me->GetVehicleKit())
            return vehicle->GetPassenger(0);
        return nullptr;
    }

    EventMap _events;
};

/*######
## Vision of the Past actors
######*/

enum VisionActors
{
    // Edwin VanCleef
    SAY_VANCLEEF_INTRO          = 0,
    SAY_VANCLEEF_COMBAT_1       = 1,
    SAY_VANCLEEF_COMBAT_2       = 3,
    SAY_VANCLEEF_COMBAT_3       = 4,

    // Alliance Warrior
    SAY_WARRIOR_INTRO           = 0,
    SAY_WARRIOR_COMBAT_START    = 1,
    SAY_WARRIOR_VICTORY         = 2,
    SAY_WARRIOR_BACK_TO_HILL    = 3,

    // Vanessa VanCleef
    SAY_VANESSA_FATHER          = 0,

    ACTION_VANESSA_RUNS_TO_EDWIN = 3,
    ACTION_COMBAT_END           = 4,

    EVENT_ACTOR_START_COMBAT    = 1,
    EVENT_ACTOR_SAY_COMBAT_START,
    EVENT_ACTOR_SAY_OUTRO,
    EVENT_ACTOR_CAST,
    EVENT_ACTOR_RUN_TO_EDWIN,
    EVENT_ACTOR_SAY_FATHER,

    SPELL_DM_FIREBALL           = 11921,
    SPELL_DM_FROSTBOLT          = 12675,
    SPELL_DM_ARCANE_SHOT        = 78754
};

// Base for the five Alliance heroes; they only fight Edwin VanCleef, never the players
struct npc_dm_vision_actor : public ScriptedAI
{
    npc_dm_vision_actor(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
    }

protected:
    Creature* GetActor(uint32 type) const
    {
        return _instance ? _instance->GetCreature(type) : nullptr;
    }

    void AttackEdwin()
    {
        if (Creature* edwin = GetActor(DATA_EDWIN_VANCLEEF))
        {
            if (!edwin->IsAlive())
                return;

            me->SetReactState(REACT_AGGRESSIVE);
            AttackStart(edwin);
        }
    }

    InstanceScript* _instance;
    EventMap _events;
};

// 42697 - Edwin VanCleef
struct npc_dm_edwin_vancleef : public npc_dm_vision_actor
{
    npc_dm_edwin_vancleef(Creature* creature) : npc_dm_vision_actor(creature), _phase(0) { }

    void Reset() override
    {
        npc_dm_vision_actor::Reset();
        _phase = 0;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_phase == 0 && me->HealthBelowPctDamaged(75, damage))
        {
            _phase = 1;
            Talk(SAY_VANCLEEF_COMBAT_1);
        }
        else if (_phase == 1 && me->HealthBelowPctDamaged(50, damage))
        {
            _phase = 2;
            Talk(SAY_VANCLEEF_COMBAT_2);
        }
        else if (_phase == 2 && me->HealthBelowPctDamaged(25, damage))
        {
            _phase = 3;
            Talk(SAY_VANCLEEF_COMBAT_3);
        }
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_VISION_START_FIGHT)
            _events.ScheduleEvent(EVENT_ACTOR_START_COMBAT, 8s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* warrior = GetActor(DATA_ALLIANCE_WARRIOR))
            if (warrior->IsAIEnabled())
                warrior->AI()->DoAction(ACTION_COMBAT_END);

        if (Creature* vanessa = GetActor(DATA_VANESSA_VANCLEEF_VISION))
            if (vanessa->IsAIEnabled())
                vanessa->AI()->DoAction(ACTION_VANESSA_RUNS_TO_EDWIN);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_ACTOR_START_COMBAT)
                continue;

            if (Creature* warrior = GetActor(DATA_ALLIANCE_WARRIOR))
            {
                Talk(SAY_VANCLEEF_INTRO);
                me->SetReactState(REACT_AGGRESSIVE);
                AttackStart(warrior);
            }
        }

        UpdateVictim();
    }

private:
    uint8 _phase;
};

// 42699 - Alliance Warrior
struct npc_dm_alliance_warrior : public npc_dm_vision_actor
{
    npc_dm_alliance_warrior(Creature* creature) : npc_dm_vision_actor(creature) { }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_VISION_START_FIGHT:
                Talk(SAY_WARRIOR_INTRO);
                _events.ScheduleEvent(EVENT_ACTOR_SAY_COMBAT_START, 4s);
                break;
            case ACTION_COMBAT_END:
                Talk(SAY_WARRIOR_VICTORY);
                _events.ScheduleEvent(EVENT_ACTOR_SAY_OUTRO, 3s);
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
                case EVENT_ACTOR_SAY_COMBAT_START:
                    Talk(SAY_WARRIOR_COMBAT_START);
                    _events.ScheduleEvent(EVENT_ACTOR_START_COMBAT, 5s);
                    break;
                case EVENT_ACTOR_START_COMBAT:
                    AttackEdwin();
                    break;
                case EVENT_ACTOR_SAY_OUTRO:
                    Talk(SAY_WARRIOR_BACK_TO_HILL);
                    // The heroes and the remaining Defias leave the scene; the static spawns come back for the next vision
                    for (uint32 entry : { NPC_ALLIANCE_HUNTER, NPC_ALLIANCE_ROGUE, NPC_ALLIANCE_MAGE, NPC_ALLIANCE_PRIEST, NPC_DEFIAS_BLACKGUARD })
                    {
                        std::list<Creature*> creatures;
                        me->GetCreatureListWithEntryInGrid(creatures, entry, 100.0f);
                        for (Creature* creature : creatures)
                            creature->DespawnOrUnsummon(0s, 30s);
                    }
                    me->DespawnOrUnsummon(0s, 30s);
                    return;
                default:
                    break;
            }
        }

        UpdateVictim();
    }
};

// 42700 - Alliance Rogue
struct npc_dm_alliance_rogue : public npc_dm_vision_actor
{
    npc_dm_alliance_rogue(Creature* creature) : npc_dm_vision_actor(creature) { }

    void DoAction(int32 action) override
    {
        if (action == ACTION_VISION_START_FIGHT)
            _events.ScheduleEvent(EVENT_ACTOR_START_COMBAT, 10s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
            if (eventId == EVENT_ACTOR_START_COMBAT)
                AttackEdwin();

        UpdateVictim();
    }
};

// 42702 - Alliance Mage
// 42701 - Alliance Hunter
struct npc_dm_alliance_caster : public npc_dm_vision_actor
{
    npc_dm_alliance_caster(Creature* creature, bool mage) : npc_dm_vision_actor(creature), _mage(mage), _inCombat(false) { }

    void Reset() override
    {
        npc_dm_vision_actor::Reset();
        _inCombat = false;
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_VISION_START_FIGHT)
            _events.ScheduleEvent(EVENT_ACTOR_START_COMBAT, 10s);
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
                case EVENT_ACTOR_START_COMBAT:
                    _inCombat = true;
                    _events.ScheduleEvent(EVENT_ACTOR_CAST, 1s);
                    break;
                case EVENT_ACTOR_CAST:
                {
                    if (!_inCombat)
                        break;

                    Creature* edwin = GetActor(DATA_EDWIN_VANCLEEF);
                    if (!edwin || !edwin->IsAlive())
                    {
                        _inCombat = false;
                        break;
                    }

                    me->SetTarget(edwin->GetGUID());
                    if (_mage)
                        DoCast(edwin, urand(0, 1) ? SPELL_DM_FIREBALL : SPELL_DM_FROSTBOLT);
                    else
                        DoCast(edwin, SPELL_DM_ARCANE_SHOT);
                    _events.Repeat(1s);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    bool _mage;
    bool _inCombat;
};

struct npc_dm_alliance_mage : public npc_dm_alliance_caster
{
    npc_dm_alliance_mage(Creature* creature) : npc_dm_alliance_caster(creature, true) { }
};

struct npc_dm_alliance_hunter : public npc_dm_alliance_caster
{
    npc_dm_alliance_hunter(Creature* creature) : npc_dm_alliance_caster(creature, false) { }
};

// 42703 - Alliance Priest
struct npc_dm_alliance_priest : public npc_dm_vision_actor
{
    npc_dm_alliance_priest(Creature* creature) : npc_dm_vision_actor(creature) { }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 42371 - Vanessa VanCleef
struct npc_dm_vanessa_vancleef : public npc_dm_vision_actor
{
    npc_dm_vanessa_vancleef(Creature* creature) : npc_dm_vision_actor(creature) { }

    void DoAction(int32 action) override
    {
        if (action == ACTION_VANESSA_RUNS_TO_EDWIN)
        {
            _events.ScheduleEvent(EVENT_ACTOR_RUN_TO_EDWIN, 9s);
            _events.ScheduleEvent(EVENT_ACTOR_SAY_FATHER, 15s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ACTOR_RUN_TO_EDWIN:
                    if (Creature* edwin = GetActor(DATA_EDWIN_VANCLEEF))
                        me->GetMotionMaster()->MoveCloserAndStop(0, edwin, 0.7f);
                    break;
                case EVENT_ACTOR_SAY_FATHER:
                {
                    Talk(SAY_VANESSA_FATHER);
                    std::list<Creature*> visions;
                    me->GetCreatureListWithEntryInGrid(visions, NPC_VISION_OF_THE_PAST, 240.0f);
                    for (Creature* vision : visions)
                        if (vision->IsAIEnabled())
                            vision->AI()->DoAction(ACTION_VANCLEEF_DEAD);
                    break;
                }
                default:
                    break;
            }
        }
    }
};

void AddSC_deadmines()
{
    RegisterDeadminesCreatureAI(npc_defias_cannon);
    RegisterDeadminesGameObjectAI(go_defias_cannon);
    RegisterDeadminesCreatureAI(npc_goblin_engineer);
    RegisterDeadminesGameObjectAI(go_heavy_door);
    RegisterDeadminesCreatureAI(npc_vision_of_the_past);
    RegisterDeadminesCreatureAI(npc_dm_edwin_vancleef);
    RegisterDeadminesCreatureAI(npc_dm_alliance_warrior);
    RegisterDeadminesCreatureAI(npc_dm_alliance_rogue);
    RegisterDeadminesCreatureAI(npc_dm_alliance_mage);
    RegisterDeadminesCreatureAI(npc_dm_alliance_hunter);
    RegisterDeadminesCreatureAI(npc_dm_alliance_priest);
    RegisterDeadminesCreatureAI(npc_dm_vanessa_vancleef);
}
