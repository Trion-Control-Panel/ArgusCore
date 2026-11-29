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
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "vortex_pinnacle.h"

namespace VortexPinnacle::GrandVizierErtan
{
enum Spells
{
    SPELL_STORMS_EDGE_PERIODIC      = 86295,
    SPELL_LIGHTNING_BOLT            = 86331,
    SPELL_SUMMON_TEMPEST            = 86340,
    SPELL_STORMS_EDGE_VISUAL        = 86329,
    SPELL_STORMS_EDGE_PERIODIC_2    = 86310,
    SPELL_STORMS_EDGE_TRIGGERED_1   = 86284,
    SPELL_STORMS_EDGE_SCRIPT        = 86299
};

enum Texts
{
    SAY_AGGRO                   = 0,
    SAY_ANNOUNCE_STORMS_EDGE    = 1
};

enum Events
{
    // Grand Vizier Ertan
    EVENT_SUMMON_TEMPEST = 1,
    EVENT_STORMS_EDGE,
    EVENT_STORMS_EDGE_AURA,
    EVENT_END_STORMS_EDGE,
    EVENT_LIGHTNING_BOLT,

    // Ertan's Vortex
    EVENT_MOVE_POINT
};

enum Actions
{
    ACTION_STORMS_EDGE = 1
};

enum Points
{
    POINT_NONE      = 0,
    POINT_ROTATE    = 1 // POINT_ROTATE + index of the ring point the vortex moves to
};

constexpr uint8 MaxVortexPoints = 8;

Position const ErtansVortexPoints[MaxVortexPoints] =
{
    { -744.889f,  3.98611f, 635.6728f }, // South
    { -737.552f,  21.592f,  635.6728f }, // South-West
    { -719.802f,  28.8351f, 635.6728f }, // West
    { -702.144f,  21.9878f, 635.6728f }, // North-West
    { -694.911f,  4.16493f, 635.6728f }, // North
    { -702.212f, -13.6806f, 635.6728f }, // North-East
    { -719.934f, -20.9497f, 635.6728f }, // East
    { -737.649f, -13.5347f, 635.6728f }  // South-East
};

Position const ErtansVortexMiddlePoints[MaxVortexPoints] =
{
    { -724.3819f,  2.915083f,   635.6728f }, // South
    { -724.0161f,  6.648534f,   635.6728f }, // South-West
    { -721.1381f,  9.082433f,   635.6728f }, // West
    { -716.7177f,  8.423817f,   635.6728f }, // North-West
    { -714.6548f,  5.146466f,   635.6728f }, // North
    { -715.2417f,  1.857746f,   635.6728f }, // North-East
    { -718.2345f, -0.4830246f,  635.6728f }, // East
    { -721.9816f, -0.05864143f, 635.6728f }  // South-East
};

// 43878 - Grand Vizier Ertan
struct boss_grand_vizier_ertan : public BossAI
{
    boss_grand_vizier_ertan(Creature* creature) : BossAI(creature, BOSS_GRAND_VIZIER_ERTAN) { }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        DoCastSelf(SPELL_STORMS_EDGE_PERIODIC);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(SAY_AGGRO);

        // The cyclone shield: eight vortexes circling Ertan
        for (uint8 i = 0; i < MaxVortexPoints; ++i)
        {
            if (Creature* vortex = DoSummon(NPC_ERTANS_VORTEX, ErtansVortexPoints[i], 0s, TEMPSUMMON_MANUAL_DESPAWN))
            {
                uint8 next = (i + 1) % MaxVortexPoints;
                vortex->GetMotionMaster()->MovePoint(POINT_ROTATE + next, ErtansVortexPoints[next]);
            }
        }

        events.ScheduleEvent(EVENT_STORMS_EDGE, 24s);
        events.ScheduleEvent(EVENT_LIGHTNING_BOLT, 1ms);
        if (IsHeroic() || IsTimewalking())
            events.ScheduleEvent(EVENT_SUMMON_TEMPEST, 16s, 17s);
    }

    void JustSummoned(Creature* summon) override
    {
        // The vortexes are untargetable stalkers, only the Tempest joins the fight
        if (summon->GetEntry() == NPC_ERTANS_VORTEX)
            summons.Summon(summon);
        else
            BossAI::JustSummoned(summon);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _JustDied();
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
                case EVENT_SUMMON_TEMPEST:
                    DoCastSelf(SPELL_SUMMON_TEMPEST);
                    events.Repeat(17s);
                    break;
                case EVENT_STORMS_EDGE:
                    Talk(SAY_ANNOUNCE_STORMS_EDGE);
                    DoCastSelf(SPELL_STORMS_EDGE_VISUAL);
                    summons.DoAction(ACTION_STORMS_EDGE, EntryCheckPredicate(NPC_ERTANS_VORTEX), MaxVortexPoints);
                    events.ScheduleEvent(EVENT_STORMS_EDGE_AURA, 3s);
                    events.Repeat(31s);
                    break;
                case EVENT_STORMS_EDGE_AURA:
                    me->RemoveAurasDueToSpell(SPELL_STORMS_EDGE_PERIODIC);
                    DoCastSelf(SPELL_STORMS_EDGE_PERIODIC_2);
                    events.ScheduleEvent(EVENT_END_STORMS_EDGE, 6s);
                    break;
                case EVENT_END_STORMS_EDGE:
                    me->RemoveAurasDueToSpell(SPELL_STORMS_EDGE_PERIODIC_2);
                    DoCastSelf(SPELL_STORMS_EDGE_PERIODIC);
                    break;
                case EVENT_LIGHTNING_BOLT:
                    DoCastVictim(SPELL_LIGHTNING_BOLT);
                    events.Repeat(2400ms);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }
};

// 46007 - Ertan's Vortex
struct npc_ertan_ertans_vortex : public NullCreatureAI
{
    npc_ertan_ertans_vortex(Creature* creature) : NullCreatureAI(creature), _nextPoint(0) { }

    void DoAction(int32 action) override
    {
        if (action != ACTION_STORMS_EDGE)
            return;

        // Collapse towards Ertan, then return to the ring
        me->GetMotionMaster()->MovePoint(POINT_NONE, ErtansVortexMiddlePoints[_nextPoint]);
        _events.ScheduleEvent(EVENT_MOVE_POINT, 9s);
    }

    void MovementInform(uint32 movementType, uint32 pointId) override
    {
        if (movementType != POINT_MOTION_TYPE || pointId < POINT_ROTATE)
            return;

        _nextPoint = (pointId - POINT_ROTATE + 1) % MaxVortexPoints;
        _events.ScheduleEvent(EVENT_MOVE_POINT, 1ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_MOVE_POINT)
            me->GetMotionMaster()->MovePoint(POINT_ROTATE + _nextPoint, ErtansVortexPoints[_nextPoint]);
    }

private:
    EventMap _events;
    uint8 _nextPoint;
};

// 86284, 86311 - Storm's Edge: players outside the shield (86284) or everybody (86311) get hit through a vortex
class spell_ertan_storms_edge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_STORMS_EDGE_SCRIPT });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster)
            return;

        if (GetSpellInfo()->Id == SPELL_STORMS_EDGE_TRIGGERED_1 && caster->GetExactDist2d(target) <= float(GetEffectValue()))
            return;

        target->CastSpell(target, SPELL_STORMS_EDGE_SCRIPT, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ertan_storms_edge::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 86299 - Storm's Edge: the hit vortex strikes the player
class spell_ertan_storms_edge_script : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            GetHitUnit()->CastSpell(caster, uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ertan_storms_edge_script::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};
}

void AddSC_boss_grand_vizier_ertan()
{
    using namespace VortexPinnacle::GrandVizierErtan;
    RegisterVortexPinnacleCreatureAI(boss_grand_vizier_ertan);
    RegisterVortexPinnacleCreatureAI(npc_ertan_ertans_vortex);
    RegisterSpellScript(spell_ertan_storms_edge);
    RegisterSpellScript(spell_ertan_storms_edge_script);
}
