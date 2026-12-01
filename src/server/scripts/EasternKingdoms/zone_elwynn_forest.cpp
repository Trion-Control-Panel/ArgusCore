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
#include "Containers.h"
#include "CreatureAIImpl.h"
#include "CreatureGroups.h"
#include "CrossPartitionGuard.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "ThreatManager.h"

// Runs `action` now, or at the map's serial barrier when `a` and `b` belong to different partitions
template <typename Action>
static void ElwynnDoWithPair(WorldObject* a, WorldObject* b, Action action)
{
    if (!Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair(a->GetMap(), a, b, false, action))
        action(a, b);
}

enum COG_Paths
{
    STORMWIND_PATH  = 644000,
    GOLDSHIRE_PATH  = 644008,
    WOODS_PATH      = 644016,
    HOUSE_PATH      = 644024,
    LISA_PATH       = 645600
};

enum COG_Waypoints
{
    STORMWIND_WAYPOINT  = 57,
    GOLDSHIRE_WAYPOINT  = 32,
    WOODS_WAYPOINT      = 22,
    HOUSE_WAYPOINT      = 35,
    LISA_WAYPOINT       = 4
};

enum COG_Sounds
{
    BANSHEE_DEATH           = 1171,
    BANSHEEPREAGGRO         = 1172,
    CTHUN_YOU_WILL_DIE      = 8585,
    CTHUN_DEATH_IS_CLOSE    = 8580,
    HUMAN_FEMALE_EMOTE_CRY  = 6916,
    GHOSTDEATH              = 3416
};

enum COG_Creatures
{
    NPC_DANA    = 804,
    NPC_CAMERON = 805,
    NPC_JOHN    = 806,
    NPC_LISA    = 807,
    NPC_AARON   = 810,
    NPC_JOSE    = 811
};

enum COG_Events
{
    EVENT_WP_START_GOLDSHIRE    = 1,
    EVENT_WP_START_WOODS        = 2,
    EVENT_WP_START_HOUSE        = 3,
    EVENT_WP_START_LISA         = 4,
    EVENT_PLAY_SOUNDS           = 5,
    EVENT_BEGIN_EVENT           = 6
};

enum COG_GameEvent
{
    GAME_EVENT_CHILDREN_OF_GOLDSHIRE = 76
};

struct npc_cameron : public ScriptedAI
{
    npc_cameron(Creature* creature) : ScriptedAI(creature)
    {
        _started = false;
    }

    static uint32 SoundPicker()
    {
        return RAND(
            BANSHEE_DEATH,
            BANSHEEPREAGGRO,
            CTHUN_YOU_WILL_DIE,
            CTHUN_DEATH_IS_CLOSE,
            HUMAN_FEMALE_EMOTE_CRY,
            GHOSTDEATH
        );
    }

    void MoveTheChildren()
    {
        std::vector<Position> MovePosPositions =
        {
            { -9373.521f, -67.71767f, 69.201965f, 1.117011f },
            { -9374.94f, -62.51654f, 69.201965f, 5.201081f },
            { -9371.013f, -71.20811f, 69.201965f, 1.937315f },
            { -9368.419f, -66.47543f, 69.201965f, 3.141593f },
            { -9372.376f, -65.49946f, 69.201965f, 4.206244f },
            { -9377.477f, -67.8297f, 69.201965f, 0.296706f }
        };

        Trinity::Containers::RandomShuffle(MovePosPositions);

        // first we break formation because children will need to move on their own now
        for (ObjectGuid guid : _childrenGUIDs)
            if (Creature* child = ObjectAccessor::GetCreature(*me, guid))
                if (CreatureGroup* creatureGroup = child->GetFormation())
                    FormationMgr::RemoveCreatureFromGroup(creatureGroup, child);

        // Move each child to an random position
        for (uint32 i = 0; i < _childrenGUIDs.size(); ++i)
        {
            if (Creature* children = ObjectAccessor::GetCreature(*me, _childrenGUIDs[i]))
            {
                children->SetWalk(true);
                children->GetMotionMaster()->MovePoint(0, MovePosPositions[i], true, MovePosPositions[i].GetOrientation());
            }
        }
        me->SetWalk(true);
        me->GetMotionMaster()->MovePoint(0, MovePosPositions.back(), true, MovePosPositions.back().GetOrientation());
    }

    void WaypointReached(uint32 waypointId, uint32 pathId) override
    {
        switch (pathId)
        {
            case STORMWIND_PATH:
            {
                if (waypointId == STORMWIND_WAYPOINT)
                {
                    me->GetMotionMaster()->MoveRandom(10.f);
                    _events.ScheduleEvent(EVENT_WP_START_GOLDSHIRE, 11min);
                }

                break;
            }
            case GOLDSHIRE_PATH:
            {
                if (waypointId == GOLDSHIRE_WAYPOINT)
                {
                    me->GetMotionMaster()->MoveRandom(10.f);
                    _events.ScheduleEvent(EVENT_WP_START_WOODS, 15min);
                }
                break;
            }
            case WOODS_PATH:
            {
                if (waypointId == WOODS_WAYPOINT)
                {
                    me->GetMotionMaster()->MoveRandom(10.f);
                    _events.ScheduleEvent(EVENT_WP_START_HOUSE, 6min);
                    _events.ScheduleEvent(EVENT_WP_START_LISA, 2s);
                }

                break;
            }
            case HOUSE_PATH:
            {
                if (waypointId == HOUSE_WAYPOINT)
                {
                    // Move childeren at last point
                    MoveTheChildren();

                    // After 30 seconds a random sound should play
                    _events.ScheduleEvent(EVENT_PLAY_SOUNDS, 30s);
                }
                break;
            }
        }
    }

    void OnGameEvent(bool start, uint16 eventId) override
    {
        if (start && eventId == GAME_EVENT_CHILDREN_OF_GOLDSHIRE)
        {
            // Start event at 7 am
            // Begin pathing
            _events.ScheduleEvent(EVENT_BEGIN_EVENT, 2s);
            _started = true;
        }
        else if (!start && eventId == GAME_EVENT_CHILDREN_OF_GOLDSHIRE)
        {
            // Reset event at 8 am
            _started = false;
            _events.Reset();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_started)
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_WP_START_GOLDSHIRE:
                    me->GetMotionMaster()->MovePath(GOLDSHIRE_PATH, false);
                    break;
                case EVENT_WP_START_WOODS:
                    me->GetMotionMaster()->MovePath(WOODS_PATH, false);
                    break;
                case EVENT_WP_START_HOUSE:
                    me->GetMotionMaster()->MovePath(HOUSE_PATH, false);
                    break;
                case EVENT_WP_START_LISA:
                    for (ObjectGuid guid : _childrenGUIDs)
                    {
                        if (Creature* child = ObjectAccessor::GetCreature(*me, guid))
                        {
                            if (child->GetEntry() == NPC_LISA)
                            {
                                child->GetMotionMaster()->MovePath(LISA_PATH, false);
                                break;
                            }
                        }
                    }
                    break;
                case EVENT_PLAY_SOUNDS:
                    me->PlayDistanceSound(SoundPicker());
                    break;
                case EVENT_BEGIN_EVENT:
                {
                    _childrenGUIDs.clear();

                    // Get all childeren's guid's.
                    if (Creature* dana = me->FindNearestCreature(NPC_DANA, 25.0f))
                        _childrenGUIDs.push_back(dana->GetGUID());

                    if (Creature* john = me->FindNearestCreature(NPC_JOHN, 25.0f))
                        _childrenGUIDs.push_back(john->GetGUID());

                    if (Creature* lisa = me->FindNearestCreature(NPC_LISA, 25.0f))
                        _childrenGUIDs.push_back(lisa->GetGUID());

                    if (Creature* aaron = me->FindNearestCreature(NPC_AARON, 25.0f))
                        _childrenGUIDs.push_back(aaron->GetGUID());

                    if (Creature* jose = me->FindNearestCreature(NPC_JOSE, 25.0f))
                        _childrenGUIDs.push_back(jose->GetGUID());

                    // If Formation was disbanded, remake.
                    if (!me->GetFormation()->IsFormed())
                        for (ObjectGuid guid : _childrenGUIDs)
                            if (Creature* child = ObjectAccessor::GetCreature(*me, guid))
                                child->SearchFormation();

                    // Start movement
                    me->GetMotionMaster()->MovePath(STORMWIND_PATH, false);

                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _started;
    GuidVector _childrenGUIDs;
};

/*
 * Northshire Valley ambient battle: Stormwind Infantry (49869) and Blackrock
 * Battle Worg (49871) fight each other indefinitely.  Combat is fully script-driven
 * via explicit AttackStart calls -- no faction change on the worg.  Keeping the worg
 * at its default neutral faction (32) means no Stormwind NPCs (guards, free infantry)
 * ever auto-aggro it.  Both AIs bypass UpdateVictim() while paired so SelectVictim's
 * faction-hostility check (IsValidAttackTarget CvC) does not force an evade.
 * Damage from the opposing NPC is clamped at 65% HP so each fight shows ~35% visible
 * HP loss.  Both sides are healed to full when a new pair forms.  EnterEvadeMode is
 * intentionally avoided -- evade puts the defender in UNIT_STATE_EVADING which can
 * block re-pairing with a freshly respawned attacker; AttackStop + reschedule is
 * used instead.  Each worg targets an unpaired infantry (no active victim) to
 * prevent stacking.  Player attacks are not protected.
 *
 * References: SkyFire 5.4.8, TrinityCore-Cata zone_elwynn_forest.cpp
 */

enum Northshire
{
    NPC_STORMWIND_INFANTRY_E    = 49869,
    NPC_BLACKROCK_BATTLE_WORG_E = 49871,

    NORTHSHIRE_AI_HEALTH_MIN    = 65,   // immune below 65% HP -- visible ~35% HP loss per fight

    EVENT_NORTHSHIRE_FIND_ENEMY      = 1,
    EVENT_NORTHSHIRE_WORG_GROWL      = 2,
    EVENT_NORTHSHIRE_INFANTRY_CLEAVE = 3,

    POINT_NORTHSHIRE_WORG_CONTACT    = 1,

    SAY_INFANTRY_NEED_HEAL           = 0,     // "I could use a heal, brother!" and three more

    SPELL_WORG_GROWL            = 2649,  // cosmetic snarl on victim
    SPELL_INFANTRY_CLEAVE       = 16044, // melee cleave used by Kalimdor warrior-type humanoids
};

// how far in front of its infantry a paired worg stands
static constexpr float NORTHSHIRE_WORG_CONTACT_DIST = 2.5f;

// 49869 - Stormwind Infantry
struct npc_stormwind_infantry_northshire : public ScriptedAI
{
    npc_stormwind_infantry_northshire(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetSheath(SHEATH_STATE_UNARMED);
        _events.Reset();
    }

    void AttackStart(Unit* who) override
    {
        AttackStartNoMove(who);
        // Restart spell cycle on every new pairing; CancelEvent prevents stacking
        // if AttackStart is somehow called again before Reset clears the queue.
        _events.CancelEvent(EVENT_NORTHSHIRE_INFANTRY_CLEAVE);
        _events.ScheduleEvent(EVENT_NORTHSHIRE_INFANTRY_CLEAVE, randtime(5s, 12s));
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (attacker && attacker->GetEntry() == NPC_BLACKROCK_BATTLE_WORG_E)
        {
            uint64 const floor = me->CountPctFromMaxHealth(NORTHSHIRE_AI_HEALTH_MIN);
            if (me->GetHealth() <= floor)
                damage = 0;
            else
                damage = std::min<uint32>(damage, uint32(me->GetHealth() - floor));
        }
    }

    // No UpdateVictim() -- intentional (TC Cata pattern).
    // m_attacking is set when the worg calls AttackStart on us; DoMeleeAttackIfReady
    // uses GetVictim() == m_attacking internally and is a no-op if null.
    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_NORTHSHIRE_INFANTRY_CLEAVE:
                    if (me->GetVictim())
                        DoCastVictim(SPELL_INFANTRY_CLEAVE);
                    _events.ScheduleEvent(EVENT_NORTHSHIRE_INFANTRY_CLEAVE, randtime(8s, 15s));
                    break;
                default:
                    break;
            }
        }
        me->DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

// 49871 - Blackrock Battle Worg
struct npc_blackrock_battle_worg : public ScriptedAI
{
    npc_blackrock_battle_worg(Creature* creature)
        : ScriptedAI(creature), _isAttackingInfantry(false) { }

    void Reset() override
    {
        _isAttackingInfantry = false;
        _infantryGUID.Clear();
        _events.Reset();
        _events.ScheduleEvent(EVENT_NORTHSHIRE_FIND_ENEMY, 1s);
        _events.ScheduleEvent(EVENT_NORTHSHIRE_WORG_GROWL, randtime(8s, 18s));
    }

    // Stationary only -- no chase generator, no pathfinding, no CanNotReachTarget evade.
    void AttackStart(Unit* who) override
    {
        AttackStartNoMove(who);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!attacker)
            return;

        if (attacker->GetEntry() == NPC_STORMWIND_INFANTRY_E)
        {
            uint64 const floor = me->CountPctFromMaxHealth(NORTHSHIRE_AI_HEALTH_MIN);
            if (me->GetHealth() <= floor)
                damage = 0;
            else
                damage = std::min<uint32>(damage, uint32(me->GetHealth() - floor));
        }
        else
        {
            // Player or pet attack: allow the kill. Clearing the flag lets
            // UpdateVictim() pick them up so the worg fights back.
            _isAttackingInfantry = false;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_NORTHSHIRE_FIND_ENEMY:
                {
                    // Prefer infantry that has no attacker yet so each worg gets a unique target.
                    std::list<Creature*> infantryList;
                    me->GetCreatureListWithEntryInGrid(infantryList, NPC_STORMWIND_INFANTRY_E, 20.0f);

                    Creature* target = nullptr;
                    for (Creature* infantry : infantryList)
                        if (infantry->IsAlive() && !infantry->GetVictim())
                        {
                            target = infantry;
                            break;
                        }

                    if (!target)
                    {
                        _events.ScheduleEvent(EVENT_NORTHSHIRE_FIND_ENEMY, 3s);
                        break;
                    }

                    // Full heal on both sides so each fight starts fresh.
                    me->SetFullHealth();
                    target->SetFullHealth();

                    _isAttackingInfantry = true;
                    _infantryGUID = target->GetGUID();
                    AttackStart(target);
                    if (target->IsAIEnabled())
                        target->AI()->AttackStart(me);

                    // Neither side chases, and the worg has wandered since it spawned (spawn MovementType 1): without
                    // this the swings fail the melee range and facing checks and the pair just stands there.
                    // The infantry spawns face the spot their worg belongs to.
                    Position contact = target->GetPosition();
                    contact.m_positionX += NORTHSHIRE_WORG_CONTACT_DIST * std::cos(target->GetOrientation());
                    contact.m_positionY += NORTHSHIRE_WORG_CONTACT_DIST * std::sin(target->GetOrientation());
                    if (me->GetExactDist2d(&contact) > 0.5f)
                        me->GetMotionMaster()->MovePoint(POINT_NORTHSHIRE_WORG_CONTACT, contact, false);
                    else
                        FaceEachOther();
                    break;
                }
                case EVENT_NORTHSHIRE_WORG_GROWL:
                    if (me->GetVictim())
                        DoCastVictim(SPELL_WORG_GROWL);
                    _events.ScheduleEvent(EVENT_NORTHSHIRE_WORG_GROWL, randtime(8s, 18s));
                    break;
                default:
                    break;
            }
        }

        // TC Cata pattern: when _isAttackingInfantry is true the short-circuit prevents
        // UpdateVictim() from running, so SelectVictim() never triggers an evade on our
        // non-hostile faction pair. When not paired, UpdateVictim() handles player targets.
        if (!_isAttackingInfantry && !UpdateVictim())
            return;

        if (_isAttackingInfantry)
        {
            Creature* infantry = ObjectAccessor::GetCreature(*me, _infantryGUID);
            if (!infantry || !infantry->IsAlive())
            {
                _isAttackingInfantry = false;
                me->AttackStop();
                _events.ScheduleEvent(EVENT_NORTHSHIRE_FIND_ENEMY, 3s);
                return;
            }
        }

        me->DoMeleeAttackIfReady();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_NORTHSHIRE_WORG_CONTACT && _isAttackingInfantry)
            FaceEachOther();
    }

private:
    void FaceEachOther()
    {
        Creature* infantry = ObjectAccessor::GetCreature(*me, _infantryGUID);
        if (!infantry)
            return;

        ElwynnDoWithPair(me, infantry, [](WorldObject* worg, WorldObject* soldier)
        {
            worg->ToCreature()->SetFacingToObject(soldier);
            soldier->ToCreature()->SetFacingToObject(worg);
        });
    }

    EventMap _events;
    ObjectGuid _infantryGUID;
    bool _isAttackingInfantry;
};

// Northshire Abbey: Brother Paxton heals the infantry fighting the Blackrock worgs
enum BrotherPaxton
{
    SPELL_PAXTON_PRAYER_OF_HEALING  = 93091,
    SPELL_PAXTON_RENEW              = 93094,
    SPELL_PAXTON_FLASH_HEAL         = 17843,

    SAY_PAXTON_HEAL                 = 0,

    EVENT_PAXTON_HEAL               = 1
};

// 951 - Brother Paxton
struct npc_brother_paxton : public ScriptedAI
{
    npc_brother_paxton(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_PAXTON_HEAL, 2s, 4s);
        _talkCooldown = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        _talkCooldown = _talkCooldown > diff ? _talkCooldown - diff : 0;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_PAXTON_HEAL)
                continue;

            _events.Repeat(3s, 5s);

            Unit* target = DoSelectBelowHpPctFriendlyWithEntry(NPC_STORMWIND_INFANTRY_E, 30.0f, 85);
            if (!target)
                continue;

            uint32 spellId = SPELL_PAXTON_FLASH_HEAL;
            if (!target->HasAura(SPELL_PAXTON_RENEW, me->GetGUID()))
                spellId = SPELL_PAXTON_RENEW;
            else if (roll_chance_i(25))
                spellId = SPELL_PAXTON_PRAYER_OF_HEALING;

            if (spellId == SPELL_PAXTON_PRAYER_OF_HEALING)
                DoCastSelf(spellId);
            else
                ElwynnDoWithPair(me, target, [spellId](WorldObject* paxton, WorldObject* infantry)
                {
                    paxton->ToCreature()->CastSpell(infantry->ToUnit(), spellId);
                });

            if (!_talkCooldown && roll_chance_i(30))
            {
                // the infantry asks first; its lines were bound to per-spawn SmartAI rows that never load because
                // the template uses a C++ script
                if (Creature* infantry = target->ToCreature())
                    ElwynnDoWithPair(me, infantry, [](WorldObject* /*paxton*/, WorldObject* soldier)
                    {
                        if (soldier->ToCreature()->IsAIEnabled())
                            soldier->ToCreature()->AI()->Talk(SAY_INFANTRY_NEED_HEAL);
                    });

                Talk(SAY_PAXTON_HEAL, target);
                _talkCooldown = 15 * IN_MILLISECONDS;
            }
        }

        UpdateVictim();
    }

private:
    EventMap _events;
    uint32 _talkCooldown = 0;
};

// Quest 176 - Wanted: Hogger
enum WantedHogger
{
    NPC_HOGGER                      = 448,
    NPC_GENERAL_HAMMOND_CLAY        = 65153,
    NPC_HIGH_SORCERER_ANDROMATH     = 46941,
    NPC_RAGAMUFFIN                  = 46943,

    SPELL_RUSHING_CHARGE            = 6268,
    SPELL_HEAD_BUTT                 = 6730,
    SPELL_PIERCE_ARMOR              = 6016,
    SPELL_VICIOUS_SLICE             = 87337,
    SPELL_SUMMON_MINIONS            = 87366,
    SPELL_EATING                    = 87351,
    SPELL_UPSET_STOMACH             = 87352,
    SPELL_TELEPORT_VISUAL_ONLY_1    = 64446,
    SPELL_TELEPORT_VISUAL_ONLY_2    = 87459,

    DISPLAYID_HAMMOND_CLAY_MOUNT    = 2410,

    // Hogger
    SAY_HOGGER_AGGRO                = 0,
    SAY_HOGGER_HELP                 = 1,
    SAY_HOGGER_SURRENDER            = 2,
    SAY_HOGGER_STUNNED              = 3,
    SAY_HOGGER_EATING               = 4,
    SAY_HOGGER_GRR                  = 5,
    SAY_HOGGER_NO                   = 6,

    // General Hammond Clay
    SAY_HAMMOND_HOLD_YOUR_BLADE     = 0,
    SAY_HAMMOND_EXPLANATION         = 1,
    SAY_HAMMOND_CUSTODY             = 2,
    SAY_HAMMOND_STOCKADES           = 3,

    // Ragamuffin
    SAY_RAGAMUFFIN_CLAY             = 0,
    SAY_RAGAMUFFIN_WOW              = 1,

    EVENT_HOGGER_HEAD_BUTT          = 1,
    EVENT_HOGGER_PIERCE_ARMOR       = 2,
    EVENT_HOGGER_VICIOUS_SLICE      = 3,
    EVENT_HOGGER_MOVE_TO_MEAT       = 4,
    EVENT_HOGGER_MAKE_AGGRESSIVE    = 5,
    EVENT_HOGGER_FACE_HAMMOND       = 6,
    EVENT_HOGGER_GRR                = 7,
    EVENT_HOGGER_NO                 = 8,
    EVENT_HOGGER_TELEPORT           = 9,
    EVENT_HOGGER_DESPAWN            = 10,

    EVENT_HAMMOND_WALK              = 1,
    EVENT_HAMMOND_RAGAMUFFIN_CLAY   = 2,
    EVENT_HAMMOND_RAGAMUFFIN_WOW    = 3,
    EVENT_HAMMOND_DISMOUNT          = 4,
    EVENT_HAMMOND_EXPLANATION       = 5,
    EVENT_HAMMOND_CUSTODY           = 6,
    EVENT_HAMMOND_STOCKADES         = 7,
    EVENT_HAMMOND_TELEPORT          = 8,

    POINT_HOGGER_EAT_MEAT           = 1,
    POINT_HOGGER_SURRENDER          = 2
};

Position const HoggerMeatPos = { -10145.12f, 667.582f, 37.53608f };
Position const HoggerSurrenderPos = { -10136.9f, 670.009f, 36.03682f };
Position const HammondClaySpawnPos = { -10125.35f, 650.7324f, 36.05776f, 2.0420f };
Position const HammondClayRidePos = { -10131.25f, 662.1973f, 36.05776f };
Position const HammondClayWalkPos = { -10135.73f, 668.389f, 35.74807f };

// 448 - Hogger
struct npc_hogger : public ScriptedAI
{
    npc_hogger(Creature* creature) : ScriptedAI(creature), _summons(creature), _calledForHelp(false), _defeated(false) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        _calledForHelp = false;
        _defeated = false;
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetImmuneToPC(false);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        // the surrender scene keeps running out of combat
        if (_defeated)
            return;

        ScriptedAI::EnterEvadeMode(why);
    }

    void JustEngagedWith(Unit* who) override
    {
        Talk(SAY_HOGGER_AGGRO);
        DoCast(who, SPELL_RUSHING_CHARGE);
        _events.ScheduleEvent(EVENT_HOGGER_HEAD_BUTT, 1300ms, 3700ms);
        _events.ScheduleEvent(EVENT_HOGGER_PIERCE_ARMOR, 4800ms, 6s);
        _events.ScheduleEvent(EVENT_HOGGER_VICIOUS_SLICE, 5s);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_defeated)
        {
            damage = 0;
            return;
        }

        // Hogger is never killed: he surrenders at 1 HP and the general takes him away
        if (damage >= me->GetHealth())
        {
            damage = me->GetHealth() - 1;
            Surrender();
            return;
        }

        if (!_calledForHelp && me->HealthBelowPctDamaged(50, damage))
        {
            _calledForHelp = true;
            Talk(SAY_HOGGER_HELP);
            DoCastSelf(SPELL_SUMMON_MINIONS);
            _events.ScheduleEvent(EVENT_HOGGER_MOVE_TO_MEAT, 4s);
        }
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        // Eating procs Upset Stomach when Hogger is hit while eating
        if (spellInfo->Id != SPELL_UPSET_STOMACH || _defeated)
            return;

        _events.CancelEvent(EVENT_HOGGER_MAKE_AGGRESSIVE);
        me->RemoveAurasDueToSpell(SPELL_EATING);
        me->SetReactState(REACT_AGGRESSIVE);
        Talk(SAY_HOGGER_STUNNED);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_HOGGER_EAT_MEAT:
                if (_defeated)
                    break;
                DoCastSelf(SPELL_EATING);
                _events.ScheduleEvent(EVENT_HOGGER_MAKE_AGGRESSIVE, 12s);
                break;
            case POINT_HOGGER_SURRENDER:
                StartCustodyScene();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_defeated && !UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_HOGGER_HEAD_BUTT:
                    DoCastVictim(SPELL_HEAD_BUTT);
                    _events.Repeat(12s, 16s);
                    break;
                case EVENT_HOGGER_PIERCE_ARMOR:
                    DoCastVictim(SPELL_PIERCE_ARMOR);
                    _events.Repeat(15s, 20s);
                    break;
                case EVENT_HOGGER_VICIOUS_SLICE:
                    DoCastVictim(SPELL_VICIOUS_SLICE);
                    _events.Repeat(11s, 12s);
                    break;
                case EVENT_HOGGER_MOVE_TO_MEAT:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    Talk(SAY_HOGGER_EATING);
                    me->GetMotionMaster()->MovePoint(POINT_HOGGER_EAT_MEAT, HoggerMeatPos);
                    break;
                case EVENT_HOGGER_MAKE_AGGRESSIVE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_HOGGER_FACE_HAMMOND:
                    if (Creature* hammond = me->FindNearestCreature(NPC_GENERAL_HAMMOND_CLAY, 30.0f, true))
                        me->SetFacingToObject(hammond);
                    break;
                case EVENT_HOGGER_GRR:
                    Talk(SAY_HOGGER_GRR);
                    break;
                case EVENT_HOGGER_NO:
                    Talk(SAY_HOGGER_NO);
                    break;
                case EVENT_HOGGER_TELEPORT:
                    DoCastSelf(SPELL_TELEPORT_VISUAL_ONLY_1, true);
                    _events.ScheduleEvent(EVENT_HOGGER_DESPAWN, 1s);
                    break;
                case EVENT_HOGGER_DESPAWN:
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
    void Surrender()
    {
        _defeated = true;
        CreditAttackers();

        _events.Reset();
        _summons.DespawnAll();
        me->RemoveAllAuras();
        me->SetRegenerateHealth(false);
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        me->CombatStop(true);

        Talk(SAY_HOGGER_SURRENDER);
        me->SetWalk(true);
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(POINT_HOGGER_SURRENDER, HoggerSurrenderPos);
    }

    // Hogger is never killed, so everyone fighting him gets the kill credit by hand
    void CreditAttackers()
    {
        std::vector<ObjectGuid> players;
        for (ThreatReference const* ref : me->GetThreatManager().GetUnsortedThreatList())
            if (Player* player = ref->GetVictim()->GetCharmerOrOwnerPlayerOrPlayerItself())
                players.push_back(player->GetGUID());

        for (ObjectGuid const& guid : players)
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                ElwynnDoWithPair(me, player, [](WorldObject* hogger, WorldObject* target)
                {
                    target->ToPlayer()->KilledMonsterCredit(NPC_HOGGER, hogger->GetGUID());
                });
    }

    // General Hammond Clay runs his own half of the scene (npc_general_hammond_clay)
    void StartCustodyScene()
    {
        me->SummonCreature(NPC_GENERAL_HAMMOND_CLAY, HammondClaySpawnPos, TEMPSUMMON_TIMED_DESPAWN, 45s);

        _events.ScheduleEvent(EVENT_HOGGER_FACE_HAMMOND, 9500ms);
        _events.ScheduleEvent(EVENT_HOGGER_GRR, 12500ms);
        _events.ScheduleEvent(EVENT_HOGGER_NO, 25s);
        _events.ScheduleEvent(EVENT_HOGGER_TELEPORT, 35s);
    }

    EventMap _events;
    SummonList _summons;
    bool _calledForHelp;
    bool _defeated;
};

// 65153 - General Hammond Clay (summoned by Hogger)
struct npc_general_hammond_clay : public ScriptedAI
{
    npc_general_hammond_clay(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _hoggerGUID = summoner->GetGUID();

        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        DoCastSelf(SPELL_TELEPORT_VISUAL_ONLY_1, true);
        me->Mount(DISPLAYID_HAMMOND_CLAY_MOUNT);
        me->HandleEmoteCommand(EMOTE_ONESHOT_SHOUT);
        Talk(SAY_HAMMOND_HOLD_YOUR_BLADE);

        _events.ScheduleEvent(EVENT_HAMMOND_WALK, 1s);
        _events.ScheduleEvent(EVENT_HAMMOND_RAGAMUFFIN_CLAY, 3s);
        _events.ScheduleEvent(EVENT_HAMMOND_RAGAMUFFIN_WOW, 5500ms);
        _events.ScheduleEvent(EVENT_HAMMOND_DISMOUNT, 9500ms);
        _events.ScheduleEvent(EVENT_HAMMOND_EXPLANATION, 15500ms);
        _events.ScheduleEvent(EVENT_HAMMOND_CUSTODY, 23s);
        _events.ScheduleEvent(EVENT_HAMMOND_STOCKADES, 28s);
        _events.ScheduleEvent(EVENT_HAMMOND_TELEPORT, 35s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_HAMMOND_WALK:
                    me->SetWalk(true);
                    me->GetMotionMaster()->MovePoint(0, HammondClayRidePos);
                    break;
                case EVENT_HAMMOND_RAGAMUFFIN_CLAY:
                    RagamuffinTalk(SAY_RAGAMUFFIN_CLAY, 0);
                    break;
                case EVENT_HAMMOND_RAGAMUFFIN_WOW:
                    RagamuffinTalk(SAY_RAGAMUFFIN_WOW, 1);
                    break;
                case EVENT_HAMMOND_DISMOUNT:
                    me->Dismount();
                    me->GetMotionMaster()->MovePoint(0, HammondClayWalkPos);
                    break;
                case EVENT_HAMMOND_EXPLANATION:
                    if (Creature* hogger = ObjectAccessor::GetCreature(*me, _hoggerGUID))
                        me->SetFacingToObject(hogger);
                    Talk(SAY_HAMMOND_EXPLANATION);
                    me->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
                    break;
                case EVENT_HAMMOND_CUSTODY:
                    Talk(SAY_HAMMOND_CUSTODY);
                    me->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
                    break;
                case EVENT_HAMMOND_STOCKADES:
                    if (Creature* andromath = me->FindNearestCreature(NPC_HIGH_SORCERER_ANDROMATH, 30.0f, true))
                        me->SetFacingToObject(andromath);
                    Talk(SAY_HAMMOND_STOCKADES);
                    me->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
                    break;
                case EVENT_HAMMOND_TELEPORT:
                    DoCastSelf(SPELL_TELEPORT_VISUAL_ONLY_2, true);
                    me->DespawnOrUnsummon(1s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    // the two Ragamuffins watching the scene are static spawns next to the cage
    void RagamuffinTalk(uint8 textGroup, size_t index)
    {
        std::list<Creature*> ragamuffins;
        me->GetCreatureListWithEntryInGrid(ragamuffins, NPC_RAGAMUFFIN, 30.0f);
        if (ragamuffins.size() <= index)
            return;

        Creature* ragamuffin = *std::next(ragamuffins.begin(), index);
        ElwynnDoWithPair(me, ragamuffin, [textGroup](WorldObject* hammond, WorldObject* target)
        {
            Creature* child = target->ToCreature();
            child->SetFacingToObject(hammond);
            if (CreatureAI* ai = child->AI())
                ai->Talk(textGroup);
        });
    }

    EventMap _events;
    ObjectGuid _hoggerGUID;
};

void AddSC_elwynn_forest()
{
    RegisterCreatureAI(npc_cameron);
    RegisterCreatureAI(npc_stormwind_infantry_northshire);
    RegisterCreatureAI(npc_blackrock_battle_worg);
    RegisterCreatureAI(npc_brother_paxton);
    RegisterCreatureAI(npc_hogger);
    RegisterCreatureAI(npc_general_hammond_clay);
}
