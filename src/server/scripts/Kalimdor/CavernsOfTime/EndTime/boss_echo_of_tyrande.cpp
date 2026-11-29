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
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

enum TyrandeSpells
{
    // Echo of Tyrande
    SPELL_IN_SHADOW                 = 101841,
    SPELL_MOONBOLT                  = 102193,
    SPELL_STARDUST                  = 102173,
    SPELL_MOONLANCE                 = 102151,
    SPELL_LUNAR_GUIDANCE            = 102472,
    SPELL_TEARS_OF_ELUNE            = 102241,
    SPELL_EYES_OF_THE_GODDESS       = 102181,

    // Moonlance
    SPELL_MOONLANCE_AURA            = 102150,
    SPELL_MOONLANCE_FORK            = 102152,

    // Eye of Elune
    SPELL_PIERCING_GAZE_OF_ELUNE    = 102182
};

enum TyrandeEvents
{
    EVENT_MOONBOLT                  = 1,
    EVENT_STARDUST,
    EVENT_MOONLANCE
};

enum TyrandeMisc
{
    POINT_MOONLANCE_END             = 1,
    POINT_EYE_CIRCLE                = 1
};

constexpr float MoonlanceSplitDistance = 10.0f;
constexpr float MoonlanceForkDistance = 60.0f;
constexpr float MoonlanceForkAngle = 0.52f;
constexpr float EyeOfEluneCircleRadius = 20.0f;

// 54544 - Echo of Tyrande
struct boss_echo_of_tyrande : public BossAI
{
    boss_echo_of_tyrande(Creature* creature) : BossAI(creature, BOSS_ECHO_OF_TYRANDE), _phaseCount(0)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        _Reset();
        _phaseCount = 0;
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        // The shadow only shrouds her until the fight starts
        me->RemoveAurasDueToSpell(SPELL_IN_SHADOW);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        ScheduleCombatEvents();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // 80% and 55%: Lunar Guidance and the Eyes of the Goddess; 30%: Tears of Elune
        if ((_phaseCount == 0 && me->HealthBelowPctDamaged(80, damage)) || (_phaseCount == 1 && me->HealthBelowPctDamaged(55, damage)))
        {
            ++_phaseCount;
            me->InterruptNonMeleeSpells(false);
            DoCastSelf(SPELL_LUNAR_GUIDANCE, true);
            DoCastSelf(SPELL_EYES_OF_THE_GODDESS);
        }
        else if (_phaseCount == 2 && me->HealthBelowPctDamaged(30, damage))
        {
            ++_phaseCount;
            me->InterruptNonMeleeSpells(false);
            DoCastSelf(SPELL_TEARS_OF_ELUNE);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MOONBOLT:
                    DoCastVictim(SPELL_MOONBOLT);
                    events.Repeat(2s, 3s);
                    break;
                case EVENT_STARDUST:
                    DoCastAOE(SPELL_STARDUST);
                    events.Repeat(8s, 12s);
                    break;
                case EVENT_MOONLANCE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                    {
                        me->SetFacingToObject(target);
                        DoCast(target, SPELL_MOONLANCE);
                    }
                    events.Repeat(8s, 12s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ScheduleCombatEvents()
    {
        events.ScheduleEvent(EVENT_MOONBOLT, 1s);
        events.ScheduleEvent(EVENT_MOONLANCE, 5s);
        events.ScheduleEvent(EVENT_STARDUST, 15s);
    }

    uint8 _phaseCount;
};

// 54574 - Moonlance
struct npc_echo_of_tyrande_moonlance : public NullCreatureAI
{
    npc_echo_of_tyrande_moonlance(Creature* creature) : NullCreatureAI(creature), _angle(0.0f) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        // The lance flies away from Tyrande and splits into three after a few yards
        _angle = summoner->GetAbsoluteAngle(me);
        me->SetUninteractible(true);
        DoCastSelf(SPELL_MOONLANCE_AURA, true);

        Position dest = me->GetPosition();
        dest.m_positionX += MoonlanceSplitDistance * std::cos(_angle);
        dest.m_positionY += MoonlanceSplitDistance * std::sin(_angle);
        me->GetMotionMaster()->MovePoint(POINT_MOONLANCE_END, dest, false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_MOONLANCE_END)
            return;

        DoCastSelf(SPELL_MOONLANCE_FORK, true);
        me->DespawnOrUnsummon(100ms);
    }

    void JustSummoned(Creature* summon) override
    {
        float angle = _angle;
        switch (summon->GetEntry())
        {
            case NPC_MOONLANCE_FORK_1:
                angle -= MoonlanceForkAngle;
                break;
            case NPC_MOONLANCE_FORK_3:
                angle += MoonlanceForkAngle;
                break;
            default:
                break;
        }

        angle = Position::NormalizeOrientation(angle);
        summon->SetUninteractible(true);
        summon->CastSpell(summon, SPELL_MOONLANCE_AURA, true);
        Position dest = summon->GetPosition();
        dest.m_positionX += MoonlanceForkDistance * std::cos(angle);
        dest.m_positionY += MoonlanceForkDistance * std::sin(angle);
        summon->GetMotionMaster()->MovePoint(POINT_MOONLANCE_END, dest, false);
        summon->DespawnOrUnsummon(12s);
    }

private:
    float _angle;
};

// 54580, 54581, 54582 - Moonlance (forks)
struct npc_echo_of_tyrande_moonlance_fork : public NullCreatureAI
{
    npc_echo_of_tyrande_moonlance_fork(Creature* creature) : NullCreatureAI(creature) { }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_MOONLANCE_END)
            me->DespawnOrUnsummon();
    }
};

// 54594, 54597 - Eye of Elune
struct npc_echo_of_tyrande_eye_of_elune : public NullCreatureAI
{
    npc_echo_of_tyrande_eye_of_elune(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _center = summoner->GetPosition();
        me->SetUninteractible(true);
        DoCastSelf(SPELL_PIERCING_GAZE_OF_ELUNE, true);
        me->DespawnOrUnsummon(25s);

        // Both eyes start on opposite sides of Tyrande and circle her
        float angle = me->GetEntry() == NPC_EYE_OF_ELUNE_1 ? 0.0f : float(M_PI);
        Position start = _center;
        start.m_positionX += EyeOfEluneCircleRadius * std::cos(angle);
        start.m_positionY += EyeOfEluneCircleRadius * std::sin(angle);
        me->GetMotionMaster()->MovePoint(POINT_EYE_CIRCLE, start, false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_EYE_CIRCLE)
            return;

        me->GetMotionMaster()->MoveCirclePath(_center.GetPositionX(), _center.GetPositionY(), me->GetPositionZ(), EyeOfEluneCircleRadius, true, 16);
    }

private:
    Position _center;
};

void AddSC_boss_echo_of_tyrande()
{
    RegisterEndTimeCreatureAI(boss_echo_of_tyrande);
    RegisterEndTimeCreatureAI(npc_echo_of_tyrande_moonlance);
    RegisterEndTimeCreatureAI(npc_echo_of_tyrande_moonlance_fork);
    RegisterEndTimeCreatureAI(npc_echo_of_tyrande_eye_of_elune);
}
