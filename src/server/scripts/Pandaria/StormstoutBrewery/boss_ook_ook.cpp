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
#include "stormstout_brewery.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include <cmath>

enum OokOokSpells
{
    SPELL_GOING_BANANAS             = 106651,
    SPELL_GROUND_POUND              = 106807,

    // Hozen Hollerer
    SPELL_BARREL_TOSS_SUMMON        = 106848,

    // Rolling Barrel
    SPELL_ROLLING_BARREL_COSMETIC   = 106647,
    SPELL_BREW_EXPLOSION_HOSTILE    = 107351,
    SPELL_BREW_EXPLOSION_OOK_OOK    = 106784,
    SPELL_BREW_EXPLOSION_PLAYER     = 106648
};

enum OokOokTexts
{
    SAY_INTRO                       = 0,
    SAY_AGGRO                       = 1,
    SAY_SPELL                       = 2,
    EMOTE_GOING_BANANAS             = 3,
    SAY_DEATH                       = 4
};

enum OokOokEvents
{
    EVENT_GROUND_POUND              = 1,
    EVENT_GROUND_POUND_END,

    // Hozen Hollerer
    EVENT_BARREL_TOSS,

    // Rolling Barrel
    EVENT_BARREL_ARM,
    EVENT_BARREL_CHECK,
    EVENT_BARREL_EXPIRE
};

enum OokOokMisc
{
    POINT_OOK_OOK_JUMP              = 1,
    POINT_BARREL_END                = 1,
    GOING_BANANAS_MAX               = 3
};

Position const OokOokJumpPos = { -755.68f, 1351.83f, 146.92f, 1.82f };
float const BarrelFloorZ = 146.79f;

// 56637 - Ook-Ook
struct boss_ook_ook : public BossAI
{
    boss_ook_ook(Creature* creature) : BossAI(creature, BOSS_OOK_OOK), _introDone(false), _goingBananas(0) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();

        // Already called down by the Hozen Party in an earlier session of this instance
        if (instance->GetData(DATA_HOZEN_SLAIN) >= HOZEN_SLAIN_FOR_OOK_OOK)
        {
            _introDone = true;
            me->NearTeleportTo(OokOokJumpPos);
            me->SetHomePosition(OokOokJumpPos);
            return;
        }

        me->SetImmuneToPC(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _Reset();
        _goingBananas = 0;
        me->RemoveUnitFlag2(UNIT_FLAG2_CANNOT_TURN);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_OOK_OOK_INTRO || _introDone)
            return;

        _introDone = true;
        Talk(SAY_INTRO);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetHomePosition(OokOokJumpPos);
        me->GetMotionMaster()->MoveJump(OokOokJumpPos, 25.0f, 25.0f, POINT_OOK_OOK_JUMP);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_GROUND_POUND, 8s, 14s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // Going Bananas at 90%, 60% and 30% health
        if (_goingBananas >= GOING_BANANAS_MAX || !me->HealthBelowPctDamaged(90 - 30 * _goingBananas, damage))
            return;

        ++_goingBananas;
        DoCastSelf(SPELL_GOING_BANANAS, true);
        Talk(SAY_SPELL);
        Talk(EMOTE_GOING_BANANAS);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        me->RemoveUnitFlag2(UNIT_FLAG2_CANNOT_TURN);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_GROUND_POUND:
                // Ground Pound hits a cone in front: the facing is locked on the tank for the whole pound
                if (Unit* victim = me->GetVictim())
                {
                    me->SetFacingToObject(victim);
                    me->SetUnitFlag2(UNIT_FLAG2_CANNOT_TURN);
                    DoCastSelf(SPELL_GROUND_POUND);
                    Talk(SAY_SPELL);
                    events.ScheduleEvent(EVENT_GROUND_POUND_END, 4500ms);
                }
                events.Repeat(10s, 14s);
                break;
            case EVENT_GROUND_POUND_END:
                me->RemoveUnitFlag2(UNIT_FLAG2_CANNOT_TURN);
                break;
            default:
                break;
        }
    }

private:
    bool _introDone;
    uint8 _goingBananas;
};

// 56783 - Hozen Hollerer
struct npc_sb_hozen_hollerer : public ScriptedAI
{
    npc_sb_hozen_hollerer(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        _events.Reset();
        _events.ScheduleEvent(EVENT_BARREL_TOSS, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_BARREL_TOSS)
            return;

        // The hollerers only roll barrels into the arena while Ook-Ook is fighting
        if (_instance->GetBossState(BOSS_OOK_OOK) != IN_PROGRESS)
        {
            _events.Repeat(2s);
            return;
        }

        // The hollerers stand on the balconies: the barrel lands on the arena floor in front of them
        float const distance = frand(5.0f, 10.0f);
        float const orientation = me->GetOrientation();
        Position const dest(me->GetPositionX() + distance * std::cos(orientation), me->GetPositionY() + distance * std::sin(orientation),
            BarrelFloorZ, orientation);
        me->CastSpell(dest, SPELL_BARREL_TOSS_SUMMON, true);

        _events.Repeat(GetBarrelTimer());
    }

private:
    // The angrier Ook-Ook gets, the faster the barrels come
    Milliseconds GetBarrelTimer() const
    {
        uint32 stacks = 0;
        if (Creature* ookOok = _instance->GetCreature(BOSS_OOK_OOK))
            stacks = ookOok->GetAuraCount(SPELL_GOING_BANANAS);

        switch (stacks)
        {
            case 0:
                return randtime(10s, 14s);
            case 1:
                return randtime(8s, 12s);
            case 2:
                return randtime(6s, 10s);
            default:
                return randtime(4s, 7s);
        }
    }

    InstanceScript* _instance;
    EventMap _events;
};

// 56682 - Rolling Barrel
struct npc_sb_rolling_barrel : public ScriptedAI
{
    npc_sb_rolling_barrel(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _armed(false), _exploded(false) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_ROLLING_BARREL_COSMETIC, true);

        // Roll straight ahead, in the direction the hollerer threw the barrel, until something is in the way
        float const relativeAngle = Position::NormalizeOrientation(summoner->GetOrientation() - me->GetOrientation());
        Position const end = me->GetFirstCollisionPosition(60.0f, relativeAngle);
        me->GetMotionMaster()->MovePoint(POINT_BARREL_END, end, false);

        _events.ScheduleEvent(EVENT_BARREL_ARM, 1500ms);
        _events.ScheduleEvent(EVENT_BARREL_CHECK, 250ms);
        _events.ScheduleEvent(EVENT_BARREL_EXPIRE, 25s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_BARREL_END)
            Explode();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_exploded)
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BARREL_ARM:
                    _armed = true;
                    break;
                case EVENT_BARREL_CHECK:
                    if (_armed && HasHitSomething())
                    {
                        Explode();
                        return;
                    }
                    _events.Repeat(250ms);
                    break;
                case EVENT_BARREL_EXPIRE:
                    Explode();
                    return;
                default:
                    break;
            }
        }
    }

private:
    bool HasHitSomething() const
    {
        if (Creature* ookOok = _instance->GetCreature(BOSS_OOK_OOK))
            if (ookOok->IsAlive() && me->IsWithinDist(ookOok, 1.0f))
                return true;

        if (Player* player = me->SelectNearestPlayer(1.5f))
            if (player->IsAlive() && !player->IsGameMaster())
                return true;

        // The barrel toss bunnies line the walls of the arena
        return GetClosestCreatureWithEntry(me, NPC_BARREL_TOSS_BUNNY, 2.0f) != nullptr;
    }

    // Both explosions are restricted by conditions: the hostile one only hits Ook-Ook, the other one only players
    void Explode()
    {
        if (_exploded)
            return;

        _exploded = true;
        me->StopMoving();
        DoCastSelf(SPELL_BREW_EXPLOSION_HOSTILE, true);
        DoCastSelf(SPELL_BREW_EXPLOSION_OOK_OOK, true);
        DoCastSelf(SPELL_BREW_EXPLOSION_PLAYER, true);
        me->RemoveAurasDueToSpell(SPELL_ROLLING_BARREL_COSMETIC);
        me->DespawnOrUnsummon(500ms);
    }

    InstanceScript* _instance;
    EventMap _events;
    bool _armed;
    bool _exploded;
};

void AddSC_boss_ook_ook()
{
    RegisterStormstoutBreweryCreatureAI(boss_ook_ook);
    RegisterStormstoutBreweryCreatureAI(npc_sb_hozen_hollerer);
    RegisterStormstoutBreweryCreatureAI(npc_sb_rolling_barrel);
}
