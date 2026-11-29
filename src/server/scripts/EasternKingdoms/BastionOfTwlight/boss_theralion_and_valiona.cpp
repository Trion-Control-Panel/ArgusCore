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
#include "bastion_of_twilight.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum TheralionValionaTexts
{
    // Both
    SAY_ARGUE_WITH_SIBLING_1            = 0,
    SAY_ARGUE_WITH_SIBLING_2            = 1,
    SAY_RESPOND_TO_SIBLING              = 5,
    SAY_SLAY                            = 6,
    SAY_DEATH                           = 7,

    // Theralion
    SAY_DAZZLING_DESTRUCTION            = 2,
    SAY_ANNOUNCE_DAZZLING_DESTRUCTION   = 3,
    SAY_ANNOUNCE_ENGULFING_MAGIC        = 4,

    // Valiona
    SAY_ANNOUNCE_BLACKOUT               = 2,
    SAY_ANNOUNCE_DEEP_BREATH            = 3,
    SAY_DEEP_BREATH                     = 4
};

enum TheralionValionaSpells
{
    // Theralion
    SPELL_SHARE_HEALTH_1                            = 90346,
    SPELL_TWILIGHT_BLAST                            = 86369,
    SPELL_DAZZLING_DESTRUCTION_SCRIPT               = 86379,
    SPELL_DAZZLING_DESTRUCTION_TARGETING            = 86380,
    SPELL_DAZZLING_DESTRUCTION_DUMMY                = 86408,
    SPELL_DAZZLING_DESTRUCTION_TWILIGHT_REALM       = 93063,
    SPELL_FABULOUS_FLAMES_TARGETING                 = 86495,
    SPELL_ENGULFING_MAGIC_TARGETING                 = 86607,
    SPELL_ENGULFING_MAGIC_TRIGGERED                 = 86631,
    SPELL_INSTAKILL_VALIONA                         = 95741,

    // Valiona
    SPELL_SHARE_HEALTH_2                            = 90345,
    SPELL_BLACKOUT_DUMMY                            = 86673,
    SPELL_BLACKOUT_DAMAGE                           = 86825,
    SPELL_DEVOURING_FLAMES_TARGETING                = 86832,
    SPELL_DEVOURING_FLAMES                          = 86840,
    SPELL_TWILIGHT_METEORITE_TARGETING              = 88518,
    SPELL_SPEED_BURST                               = 86077,
    SPELL_TRIGGER_BOTTOM_STRAFE                     = 92750,
    SPELL_TRIGGER_MIDDLE_STRAFE                     = 86138,
    SPELL_TRIGGER_TOP_STRAFE                        = 92751,
    SPELL_INSTAKILL_THERALION                       = 95742,

    // Both
    SPELL_TWILIGHT_SHIFT                            = 93053,
    SPELL_TWILIGHT_PROTECTION_BUFF                  = 86415,
    SPELL_SHIFTING_REALITY                          = 93055,
    SPELL_TWILIGHT_SHIFT_ALLY                       = 93064,

    // Valiona dummy
    SPELL_TWILIGHT_FLAMES_TRIGGER                   = 86194,
    SPELL_STRAFE                                    = 86144,
    SPELL_TWILIGHT_ZONE                             = 86210,
    SPELL_SUMMON_TWILIGHT_PORTAL_DUMMY              = 86287,
    SPELL_SUMMON_TWILIGHT_PORTAL                    = 86289,
    SPELL_SUMMON_TWILIGHT_SENTRY_DUMMY              = 93029,
    SPELL_SUMMON_TWILIGHT_SENTRY                    = 93034,
    SPELL_TRIGGER_ACTION_THERALION                  = 88815,

    // Dazzling Destruction Stalker
    SPELL_DAZZLING_DESTRUCTION_STALKER_VISUAL       = 86383,
    SPELL_TRIGGER_ACTION_VALIONA                    = 88816,

    // Unstable Twilight
    SPELL_UNSTABLE_TWILIGHT_DUMMY                   = 86301,
    SPELL_UNSTABLE_TWILIGHT_DAMAGE                  = 86305,

    // Collapsing Twilight Portal
    SPELL_COLLAPSING_TWILIGHT_PORTAL                = 86291,

    // Twilight Sentry
    SPELL_TWILIGHT_RIFT                             = 93017
};

enum TheralionValionaEvents
{
    // Both
    EVENT_TALK_ARGUMENT_1 = 1,
    EVENT_TALK_ARGUMENT_2,
    EVENT_FLY_TO_DESTINATION,
    EVENT_LAND,
    EVENT_ATTACK_PLAYERS,
    EVENT_RESPOND_TO_SIBLING,
    EVENT_BERSERK,

    // Theralion
    EVENT_TWILIGHT_BLAST,
    EVENT_DAZZLING_DESTRUCTION,
    EVENT_FABULOUS_FLAMES,
    EVENT_ENGULFING_MAGIC,

    // Valiona
    EVENT_BLACKOUT,
    EVENT_DEVOURING_FLAMES,
    EVENT_TWILIGHT_METEORITE,
    EVENT_DEEP_BREATH,
    EVENT_FACE_TO_DIRECTION,
    EVENT_FLY_TO_STARTING_POINT,
    EVENT_FLY_TO_OTHER_SIDE,
    EVENT_ANNOUNCE_DEEP_BREATH,

    // Unstable Twilight
    EVENT_MOVE_RANDOM
};

enum TheralionValionaActions
{
    ACTION_LIFTOFF = 2
};

enum TheralionValionaPhases
{
    PHASE_INTRO     = 1,
    PHASE_GROUND    = 2,
    PHASE_AIR       = 3
};

enum TheralionValionaMisc
{
    ANIM_KIT_LIFTOFF            = 1009,

    POINT_TAKEOFF_DESTINATION   = 1,
    POINT_LAND                  = 2,
    POINT_DEEP_BREATH_1         = 3,
    POINT_DEEP_BREATH_2         = 4,
    POINT_DEEP_BREATH_3         = 5,
    POINT_PREPARE_LAND          = 6,

    SIDE_VALIONA                = 0,
    SIDE_THERALION              = 1
};

Position const TheralionLandingPos = { -740.804f, -683.642f, 831.8898f };

Position const DeepBreathStartingPositions[] =
{
    { -740.6770f, -592.3280f, 859.4559f }, // Valiona's side
    { -740.4340f, -777.5490f, 858.8010f }  // Theralion's side
};

Position const ValionaLandingPositions[] =
{
    { -740.606f, -613.623f, 836.695f }, // Valiona's side
    { -741.128f, -755.234f, 836.695f }  // Theralion's side
};

// Deep Breath lanes, from Valiona's side to Theralion's side
struct DeepBreathLane
{
    Position ValionaSide;
    Position TheralionSide;
};

DeepBreathLane const DeepBreathLanes[] =
{
    { { -725.3699f, -600.2069f, 850.8419f }, { -724.2999f, -769.8679f, 850.0469f } }, // entrance lane
    { { -759.2269f, -603.4240f, 851.0349f }, { -757.4149f, -767.2210f, 849.9219f } }, // exit lane
    { { -740.9379f, -601.6790f, 851.0319f }, { -740.4810f, -770.5540f, 851.1469f } }  // center lane
};

static bool IsInTwilightRealm(WorldObject const* object)
{
    return object->GetPhaseShift().HasPhase(PHASE_ID_TWILIGHT_SHIFT);
}

// 45993 - Theralion
struct boss_theralion : public BossAI
{
    boss_theralion(Creature* creature) : BossAI(creature, BOSS_THERALION_AND_VALIONA), _dazzlingDestructionCount(0) { }

    void Reset() override
    {
        _Reset();
        events.SetPhase(PHASE_INTRO);
        _dazzlingDestructionCount = 0;
        DoCastAOE(SPELL_SHARE_HEALTH_1, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_BERSERK, 10min);

        if (Creature* valiona = instance->GetCreature(DATA_VALIONA))
            if (valiona->IsAIEnabled() && !valiona->IsEngaged())
                valiona->AI()->AttackStart(who);

        if (IsHeroic())
            DoCastSelf(SPELL_TWILIGHT_SHIFT, true);

        // Theralion opens the fight in the air while Valiona tanks on the ground
        DoAction(ACTION_LIFTOFF);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (events.IsInPhase(PHASE_GROUND))
        {
            Talk(SAY_DEATH);
            DoCastSelf(SPELL_INSTAKILL_VALIONA, true);
        }

        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        me->SetDisableGravity(false);
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (!caster || !caster->IsUnit())
            return;

        switch (spellInfo->Id)
        {
            case SPELL_SHARE_HEALTH_2:
                if (!caster->ToUnit()->HasAura(SPELL_SHARE_HEALTH_1))
                    DoCastAOE(SPELL_SHARE_HEALTH_1, true);
                break;
            case SPELL_TRIGGER_ACTION_THERALION:
                events.RescheduleEvent(EVENT_RESPOND_TO_SIBLING, 1s);
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_ARGUMENT_INTRO:
                events.ScheduleEvent(EVENT_TALK_ARGUMENT_1, 8800ms);
                break;
            case ACTION_LIFTOFF:
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->PlayOneShotAnimKitId(ANIM_KIT_LIFTOFF);
                me->SetDisableGravity(true);
                _dazzlingDestructionCount = 0;
                events.SetPhase(PHASE_AIR);
                events.CancelEvent(EVENT_FABULOUS_FLAMES);
                events.CancelEvent(EVENT_ENGULFING_MAGIC);
                events.ScheduleEvent(EVENT_FLY_TO_DESTINATION, 1s);
                events.ScheduleEvent(EVENT_DAZZLING_DESTRUCTION, 1min + 22s);
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_DAZZLING_DESTRUCTION_STALKER:
                PhasingHandler::InheritPhaseShift(summon, me);
                DoCast(summon, SPELL_DAZZLING_DESTRUCTION_DUMMY);
                summon->CastSpell(summon, SPELL_DAZZLING_DESTRUCTION_STALKER_VISUAL, true);
                break;
            case NPC_FABULOUS_FLAMES:
                PhasingHandler::InheritPhaseShift(summon, me);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_TAKEOFF_DESTINATION:
                events.ScheduleEvent(EVENT_TWILIGHT_BLAST, 400ms);
                break;
            case POINT_LAND:
                me->SetDisableGravity(false);
                events.ScheduleEvent(EVENT_ATTACK_PLAYERS, 2s);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !events.IsInPhase(PHASE_INTRO))
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_ARGUMENT_1:
                    Talk(SAY_ARGUE_WITH_SIBLING_1);
                    events.ScheduleEvent(EVENT_TALK_ARGUMENT_2, 11s);
                    break;
                case EVENT_TALK_ARGUMENT_2:
                    Talk(SAY_ARGUE_WITH_SIBLING_2);
                    break;
                case EVENT_FLY_TO_DESTINATION:
                    if (Creature* stalker = me->FindNearestCreature(NPC_THERALION_FLIGHT_TARGET_STALKER, 100.0f))
                        me->GetMotionMaster()->MovePoint(POINT_TAKEOFF_DESTINATION, stalker->GetPosition(), false);
                    else
                        events.ScheduleEvent(EVENT_TWILIGHT_BLAST, 400ms);
                    break;
                case EVENT_TWILIGHT_BLAST:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_TWILIGHT_BLAST);
                    events.Repeat(2400ms);
                    break;
                case EVENT_DAZZLING_DESTRUCTION:
                    // Three Dazzling Destructions, then he lands and Valiona takes off
                    if (_dazzlingDestructionCount == 0)
                    {
                        DoCastAOE(SPELL_DAZZLING_DESTRUCTION_SCRIPT, true);
                        Talk(SAY_DAZZLING_DESTRUCTION);
                        Talk(SAY_ANNOUNCE_DAZZLING_DESTRUCTION);
                        events.CancelEvent(EVENT_TWILIGHT_BLAST);
                    }

                    DoCastAOE(SPELL_DAZZLING_DESTRUCTION_TARGETING, true);
                    if (++_dazzlingDestructionCount < 3)
                        events.Repeat(4700ms);
                    else
                        events.ScheduleEvent(EVENT_LAND, 4s);
                    break;
                case EVENT_RESPOND_TO_SIBLING:
                    Talk(SAY_RESPOND_TO_SIBLING);
                    break;
                case EVENT_LAND:
                    events.SetPhase(PHASE_GROUND);
                    me->GetMotionMaster()->MoveLand(POINT_LAND, TheralionLandingPos, {}, me->GetSpeed(MOVE_RUN) * 2.67f);
                    if (Creature* valiona = instance->GetCreature(DATA_VALIONA))
                        if (valiona->IsAIEnabled())
                            valiona->AI()->DoAction(ACTION_LIFTOFF);
                    break;
                case EVENT_ATTACK_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* target = me->GetVictim())
                        AttackStart(target);
                    events.ScheduleEvent(EVENT_FABULOUS_FLAMES, 3600ms);
                    events.ScheduleEvent(EVENT_ENGULFING_MAGIC, 12s);
                    break;
                case EVENT_FABULOUS_FLAMES:
                    DoCastAOE(SPELL_FABULOUS_FLAMES_TARGETING);
                    events.Repeat(15700ms);
                    break;
                case EVENT_ENGULFING_MAGIC:
                    DoCastAOE(SPELL_ENGULFING_MAGIC_TARGETING);
                    Talk(SAY_ANNOUNCE_ENGULFING_MAGIC);
                    events.Repeat(40s);
                    break;
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    uint8 _dazzlingDestructionCount;
};

// 45992 - Valiona
struct boss_valiona : public BossAI
{
    boss_valiona(Creature* creature) : BossAI(creature, BOSS_THERALION_AND_VALIONA), _deepBreathCount(0), _currentRoomSide(SIDE_VALIONA), _currentLane(0) { }

    void Reset() override
    {
        _Reset();
        events.SetPhase(PHASE_INTRO);
        _deepBreathCount = 0;
        _currentRoomSide = SIDE_VALIONA;
        DoCastAOE(SPELL_SHARE_HEALTH_2, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.SetPhase(PHASE_GROUND);
        events.ScheduleEvent(EVENT_BLACKOUT, 10500ms);
        events.ScheduleEvent(EVENT_DEVOURING_FLAMES, 25s);
        events.ScheduleEvent(EVENT_BERSERK, 10min);

        if (IsHeroic())
            DoCastSelf(SPELL_TWILIGHT_SHIFT, true);

        if (Creature* valionaDummy = ObjectAccessor::GetCreature(*me, instance->GetGuidData(DATA_VALIONA_AURA_DUMMY)))
        {
            valionaDummy->AddAura(SPELL_SUMMON_TWILIGHT_PORTAL_DUMMY, valionaDummy);

            if (IsHeroic())
            {
                valionaDummy->CastSpell(valionaDummy, SPELL_TWILIGHT_ZONE);
                valionaDummy->CastSpell(valionaDummy, SPELL_SUMMON_TWILIGHT_SENTRY_DUMMY);
            }
        }

        if (Creature* theralion = instance->GetCreature(DATA_THERALION))
            if (theralion->IsAIEnabled() && !theralion->IsEngaged())
                theralion->AI()->AttackStart(who);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (events.IsInPhase(PHASE_GROUND))
        {
            Talk(SAY_DEATH);
            DoCastSelf(SPELL_INSTAKILL_THERALION, true);
        }

        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        me->SetDisableGravity(false);
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (!caster || !caster->IsUnit())
            return;

        switch (spellInfo->Id)
        {
            case SPELL_SHARE_HEALTH_1:
                if (!caster->ToUnit()->HasAura(SPELL_SHARE_HEALTH_2))
                    DoCastAOE(SPELL_SHARE_HEALTH_2, true);
                break;
            case SPELL_TRIGGER_ACTION_VALIONA:
                events.RescheduleEvent(EVENT_RESPOND_TO_SIBLING, 1s);
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_ARGUMENT_INTRO:
                events.ScheduleEvent(EVENT_TALK_ARGUMENT_1, 4s);
                break;
            case ACTION_LIFTOFF:
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                events.SetPhase(PHASE_AIR);
                events.CancelEvent(EVENT_BLACKOUT);
                events.CancelEvent(EVENT_DEVOURING_FLAMES);
                me->PlayOneShotAnimKitId(ANIM_KIT_LIFTOFF);
                me->SetDisableGravity(true);
                _deepBreathCount = 0;
                events.ScheduleEvent(EVENT_FLY_TO_DESTINATION, 1s);
                events.ScheduleEvent(EVENT_DEEP_BREATH, 1min + 25s + 100ms);
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_CONVECTIVE_FLAMES:
                me->SetFacingToObject(summon);
                DoCast(summon, SPELL_DEVOURING_FLAMES);
                break;
            case NPC_COLLAPSING_TWILIGHT_PORTAL:
                if (Creature* valionaDummy = ObjectAccessor::GetCreature(*me, instance->GetGuidData(DATA_VALIONA_AURA_DUMMY)))
                    PhasingHandler::InheritPhaseShift(summon, valionaDummy);

                summon->CastSpell(summon, SPELL_COLLAPSING_TWILIGHT_PORTAL, true);
                summon->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
                summon->SetUninteractible(false);
                break;
            case NPC_TWILIGHT_SENTRY:
                if (Creature* valionaDummy = ObjectAccessor::GetCreature(*me, instance->GetGuidData(DATA_VALIONA_AURA_DUMMY)))
                    PhasingHandler::InheritPhaseShift(summon, valionaDummy);
                break;
            case NPC_TWILIGHT_RIFT:
                PhasingHandler::InheritPhaseShift(summon, me);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_TAKEOFF_DESTINATION:
                events.ScheduleEvent(EVENT_TWILIGHT_METEORITE, 2s);
                break;
            case POINT_LAND:
                me->SetDisableGravity(false);
                events.ScheduleEvent(EVENT_ATTACK_PLAYERS, 2s);
                events.ScheduleEvent(EVENT_BLACKOUT, 10500ms);
                events.ScheduleEvent(EVENT_DEVOURING_FLAMES, 25s);
                break;
            case POINT_DEEP_BREATH_1:
                events.ScheduleEvent(EVENT_FACE_TO_DIRECTION, 1s);
                break;
            case POINT_DEEP_BREATH_2:
                events.ScheduleEvent(EVENT_FLY_TO_OTHER_SIDE, 3800ms);
                break;
            case POINT_DEEP_BREATH_3:
                me->RemoveAurasDueToSpell(SPELL_SPEED_BURST);
                me->RemoveAurasDueToSpell(SPELL_TRIGGER_BOTTOM_STRAFE);
                me->RemoveAurasDueToSpell(SPELL_TRIGGER_MIDDLE_STRAFE);
                me->RemoveAurasDueToSpell(SPELL_TRIGGER_TOP_STRAFE);
                events.ScheduleEvent(EVENT_DEEP_BREATH, 1s);
                break;
            case POINT_PREPARE_LAND:
                events.ScheduleEvent(EVENT_LAND, 1s);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !events.IsInPhase(PHASE_INTRO))
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_ARGUMENT_1:
                    Talk(SAY_ARGUE_WITH_SIBLING_1);
                    events.ScheduleEvent(EVENT_TALK_ARGUMENT_2, 11s);
                    break;
                case EVENT_TALK_ARGUMENT_2:
                    Talk(SAY_ARGUE_WITH_SIBLING_2);
                    break;
                case EVENT_BLACKOUT:
                    DoCastAOE(SPELL_BLACKOUT_DUMMY, true);
                    Talk(SAY_ANNOUNCE_BLACKOUT);
                    events.Repeat(46s);
                    break;
                case EVENT_DEVOURING_FLAMES:
                    DoCastAOE(SPELL_DEVOURING_FLAMES_TARGETING, true);
                    events.Repeat(41s);
                    break;
                case EVENT_FLY_TO_DESTINATION:
                {
                    Position pos = me->GetPosition();
                    pos.m_positionZ += 25.0f;
                    me->GetMotionMaster()->MovePoint(POINT_TAKEOFF_DESTINATION, pos, false);
                    break;
                }
                case EVENT_TWILIGHT_METEORITE:
                    DoCastAOE(SPELL_TWILIGHT_METEORITE_TARGETING, true);
                    events.Repeat(1200ms);
                    break;
                case EVENT_DEEP_BREATH:
                    // Three Deep Breath passes over the hall, then she lands on the side she ended on
                    if (_deepBreathCount == 0)
                    {
                        events.CancelEvent(EVENT_TWILIGHT_METEORITE);
                        me->CastStop();
                        _currentRoomSide = me->GetDistance(DeepBreathStartingPositions[SIDE_THERALION])
                            <= me->GetDistance(DeepBreathStartingPositions[SIDE_VALIONA])
                            ? SIDE_THERALION : SIDE_VALIONA;
                    }

                    if (_deepBreathCount < 3)
                    {
                        me->GetMotionMaster()->MovePoint(POINT_DEEP_BREATH_1, DeepBreathStartingPositions[_currentRoomSide], false);
                        ++_deepBreathCount;
                    }
                    else
                        me->GetMotionMaster()->MovePoint(POINT_PREPARE_LAND, DeepBreathStartingPositions[_currentRoomSide], false);
                    break;
                case EVENT_RESPOND_TO_SIBLING:
                    Talk(SAY_RESPOND_TO_SIBLING);
                    break;
                case EVENT_FACE_TO_DIRECTION:
                    _currentLane = urand(0, std::size(DeepBreathLanes) - 1);
                    me->SetFacingTo(me->GetAbsoluteAngle(LaneStart()));
                    events.ScheduleEvent(EVENT_ANNOUNCE_DEEP_BREATH, 200ms);
                    events.ScheduleEvent(EVENT_FLY_TO_STARTING_POINT, 1700ms);
                    break;
                case EVENT_ANNOUNCE_DEEP_BREATH:
                    Talk(SAY_ANNOUNCE_DEEP_BREATH);
                    if (_deepBreathCount == 1)
                        Talk(SAY_DEEP_BREATH);
                    break;
                case EVENT_FLY_TO_STARTING_POINT:
                    me->GetMotionMaster()->MovePoint(POINT_DEEP_BREATH_2, LaneStart(), false);
                    break;
                case EVENT_FLY_TO_OTHER_SIDE:
                    DoCastSelf(SPELL_SPEED_BURST);
                    if (me->GetPositionX() < -730.0f && me->GetPositionX() > -750.0f)
                        DoCastSelf(SPELL_TRIGGER_MIDDLE_STRAFE, true);
                    else if (me->GetPositionX() < -750.0f)
                        DoCastSelf(SPELL_TRIGGER_BOTTOM_STRAFE, true);
                    else
                        DoCastSelf(SPELL_TRIGGER_TOP_STRAFE, true);

                    me->GetMotionMaster()->MovePoint(POINT_DEEP_BREATH_3, LaneEnd(), false);
                    _currentRoomSide = _currentRoomSide == SIDE_THERALION ? SIDE_VALIONA : SIDE_THERALION;
                    break;
                case EVENT_LAND:
                    events.SetPhase(PHASE_GROUND);
                    me->GetMotionMaster()->MoveLand(POINT_LAND, ValionaLandingPositions[_currentRoomSide], {}, me->GetSpeed(MOVE_RUN) * 2.67f);
                    if (Creature* theralion = instance->GetCreature(DATA_THERALION))
                        if (theralion->IsAIEnabled())
                            theralion->AI()->DoAction(ACTION_LIFTOFF);
                    break;
                case EVENT_ATTACK_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* target = me->GetVictim())
                        AttackStart(target);
                    break;
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    // The lane end on the side she currently stands on
    Position const& LaneStart() const
    {
        DeepBreathLane const& lane = DeepBreathLanes[_currentLane];
        return _currentRoomSide == SIDE_THERALION ? lane.TheralionSide : lane.ValionaSide;
    }

    Position const& LaneEnd() const
    {
        DeepBreathLane const& lane = DeepBreathLanes[_currentLane];
        return _currentRoomSide == SIDE_THERALION ? lane.ValionaSide : lane.TheralionSide;
    }

    uint8 _deepBreathCount;
    uint8 _currentRoomSide;
    uint8 _currentLane;
};

// 46304 - Unstable Twilight
struct npc_theralion_and_valiona_unstable_twilight : public ScriptedAI
{
    npc_theralion_and_valiona_unstable_twilight(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_MOVE_RANDOM, 1ms, 1s);
    }

    void SpellHitTarget(WorldObject* /*target*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_UNSTABLE_TWILIGHT_DUMMY)
            return;

        // A player touched the orb: it explodes and goes away
        _events.Reset();
        me->RemoveAllAuras();
        DoCastAOE(SPELL_UNSTABLE_TWILIGHT_DAMAGE, true);
        me->DespawnOrUnsummon(2500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MOVE_RANDOM:
                {
                    Position pos = me->GetHomePosition();
                    float angle = frand(0.0f, float(M_PI * 2));
                    pos.m_positionX += std::cos(angle) * 5.0f;
                    pos.m_positionY += std::sin(angle) * 5.0f;
                    me->GetMotionMaster()->MovePoint(0, pos, true);
                    _events.Repeat(1s);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 50008 - Twilight Sentry
struct npc_theralion_and_valiona_twilight_sentry : public PassiveAI
{
    npc_theralion_and_valiona_twilight_sentry(Creature* creature) : PassiveAI(creature), _summons(me) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_TWILIGHT_RIFT);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(5s);
        _summons.DespawnAll();
    }

private:
    SummonList _summons;
};

// 86408 - Dazzling Destruction
class spell_theralion_dazzling_destruction_dummy : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || !unit->HasAura(SPELL_DAZZLING_DESTRUCTION_STALKER_VISUAL);
        });
    }

    void HandleHit(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_theralion_dazzling_destruction_dummy::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_theralion_dazzling_destruction_dummy::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 86406 - Dazzling Destruction
class spell_theralion_dazzling_destruction : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DAZZLING_DESTRUCTION_TWILIGHT_REALM, SPELL_TRIGGER_ACTION_VALIONA });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(IsInTwilightRealm);
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), SPELL_TRIGGER_ACTION_VALIONA, true);
    }

    void HandleStalker(SpellEffIndex effIndex)
    {
        // The stalker that is about to expire also detonates into the twilight realm
        TempSummon* stalker = GetHitUnit()->ToTempSummon();
        if (!stalker || stalker->GetTimer() > 5s)
            return;

        stalker->RemoveAllAuras();
        stalker->CastSpell(stalker, SPELL_DAZZLING_DESTRUCTION_TWILIGHT_REALM, true);
        uint32 spellId = uint32(GetEffectInfo(effIndex).BasePoints);
        stalker->m_Events.AddEventAtOffset([stalker, spellId]()
        {
            stalker->CastSpell(stalker, spellId, true);
        }, 100ms);
    }

    void HandleProtection(SpellEffIndex effIndex)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_theralion_dazzling_destruction::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_theralion_dazzling_destruction::FilterTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_theralion_dazzling_destruction::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectHitTarget += SpellEffectFn(spell_theralion_dazzling_destruction::HandleStalker, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
        OnEffectHitTarget += SpellEffectFn(spell_theralion_dazzling_destruction::HandleProtection, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 93063 - Dazzling Destruction
class spell_theralion_dazzling_destruction_twilight_realm : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !IsInTwilightRealm(target); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_theralion_dazzling_destruction_twilight_realm::FilterTargets, EFFECT_0,
            TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 86495 - Fabulous Flames
class spell_theralion_fabulous_flames_targeting : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() <= 1)
            return;

        targets.remove_if(IsInTwilightRealm);
        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_theralion_fabulous_flames_targeting::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_theralion_fabulous_flames_targeting::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 86607 - Engulfing Magic
class spell_theralion_engulfing_magic_targeting : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() <= 1)
            return;

        // Hunters, warriors and death knights and the current Twilight Meteorite target are skipped
        targets.remove_if([](WorldObject const* object)
        {
            Unit const* target = object->ToUnit();
            if (!target)
                return true;

            uint8 targetClass = target->GetClass();
            return targetClass == CLASS_HUNTER || targetClass == CLASS_WARRIOR || targetClass == CLASS_DEATH_KNIGHT
                || target->HasAura(SPELL_TWILIGHT_METEORITE_TARGETING);
        });

        if (targets.empty())
            return;

        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 3 : 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_theralion_engulfing_magic_targeting::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 86622 - Engulfing Magic
class spell_theralion_engulfing_magic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ENGULFING_MAGIC_TRIGGERED });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        int32 amount = 0;
        if (HealInfo* healInfo = eventInfo.GetHealInfo())
            amount += int32(healInfo->GetHeal());
        if (DamageInfo* damageInfo = eventInfo.GetDamageInfo())
            amount += int32(damageInfo->GetDamage());

        // The victim of the debuff hurts everyone around it with what it deals or heals
        if (amount)
            GetTarget()->CastSpell(GetTarget(), SPELL_ENGULFING_MAGIC_TRIGGERED, CastSpellExtraArgs(aurEff).AddSpellBP0(amount));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_theralion_engulfing_magic::HandleProc, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
    }
};

// 86673 - Blackout
class spell_valiona_blackout_dummy : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(IsInTwilightRealm);
        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_valiona_blackout_dummy::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_valiona_blackout_dummy::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 86788 - Blackout
class spell_valiona_blackout : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BLACKOUT_DAMAGE });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode == AURA_REMOVE_BY_ENEMY_SPELL || removeMode == AURA_REMOVE_BY_EXPIRE)
            GetTarget()->CastSpell(GetTarget(), SPELL_BLACKOUT_DAMAGE, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_valiona_blackout::AfterRemove, EFFECT_0, SPELL_AURA_SCHOOL_HEAL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 86825 - Blackout, 86014 - Twilight Meteorite: the damage is split between the players hit
class spell_bot_split_damage : public SpellScript
{
public:
    explicit spell_bot_split_damage(Targets targetType) : _targetType(targetType) { }

private:
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = uint32(targets.size());
    }

    void SplitDamage()
    {
        if (_targetCount > 1)
            SetHitDamage(GetHitDamage() / int32(_targetCount));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_bot_split_damage::CountTargets, EFFECT_0, _targetType);
        OnHit += SpellHitFn(spell_bot_split_damage::SplitDamage);
    }

    Targets _targetType;
    uint32 _targetCount = 0;
};

// 86844 - Devouring Flames: damage drops with the distance to Valiona
class spell_valiona_devouring_flames : public SpellScript
{
    void ChangeDamage()
    {
        if (Unit* caster = GetCaster())
        {
            int32 reduction = CalculatePct(GetHitDamage(), std::min(100.0f, GetHitUnit()->GetDistance(caster)));
            SetHitDamage(GetHitDamage() - reduction);
        }
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_valiona_devouring_flames::ChangeDamage);
    }
};

// 86832 - Devouring Flames
class spell_valiona_devouring_flames_targeting : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(IsInTwilightRealm);
        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_valiona_devouring_flames_targeting::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 88518 - Twilight Meteorite
class spell_valiona_twilight_meteorite_targeting : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Never Theralion's current victim and never someone in the twilight realm
        Unit* theralionVictim = nullptr;
        if (InstanceScript* instance = GetCaster()->GetInstanceScript())
            if (Creature* theralion = instance->GetCreature(DATA_THERALION))
                theralionVictim = theralion->GetVictim();

        targets.remove_if([theralionVictim](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            return !unit || unit == theralionVictim || IsInTwilightRealm(unit);
        });

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_valiona_twilight_meteorite_targeting::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_valiona_twilight_meteorite_targeting::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 86136, 86138, 86139, 86144 - Strafe: the Twilight Flames run along one lane of Valiona dummies
class spell_valiona_strafe : public SpellScript
{
    void SetTarget(WorldObject*& target)
    {
        Unit* caster = GetCaster();

        std::list<Creature*> dummies;
        caster->GetCreatureListWithEntryInGrid(dummies, NPC_VALIONA_DUMMY, 20.0f);
        dummies.remove_if([caster](Creature const* dummy)
        {
            if (dummy == caster || dummy->HasAura(SPELL_TWILIGHT_FLAMES_TRIGGER))
                return true;

            float casterX = caster->GetPositionX();
            float dummyX = dummy->GetPositionX();
            if (casterX < -750.0f && dummyX < -750.0f)                                          // top lane
                return false;
            if (casterX > -730.0f && dummyX > -730.0f)                                          // bottom lane
                return false;
            if (casterX < -737.0f && dummyX < -737.0f && casterX > -744.0f && dummyX > -744.0f) // middle lane
                return false;
            return true;
        });

        dummies.sort(Trinity::ObjectDistanceOrderPred(caster, true));
        if (!dummies.empty())
            target = dummies.front();
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_valiona_strafe::SetTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

class spell_valiona_strafe_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TWILIGHT_FLAMES_TRIGGER, SPELL_STRAFE });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_TWILIGHT_FLAMES_TRIGGER, true);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Pass the strafe on to the next dummy of the lane
        Unit* target = GetTarget();
        if (GetCaster() && GetCaster() != target)
            target->CastSpell(target, SPELL_STRAFE, true);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_valiona_strafe_aura::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_valiona_strafe_aura::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 86287 - Summon Twilight Portal
class spell_valiona_summon_twilight_portal : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_TWILIGHT_PORTAL });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // At most three portals out of the twilight realm at the same time
        InstanceScript* instance = GetTarget()->GetInstanceScript();
        if (!instance || instance->GetData(DATA_COLLAPSING_TWILIGHT_PORTAL_COUNT) > 2)
            return;

        if (Creature* valionaDummy = ObjectAccessor::GetCreature(*GetTarget(), instance->GetGuidData(DATA_RANDOM_VALIONA_DUMMY)))
            valionaDummy->CastSpell(valionaDummy, SPELL_SUMMON_TWILIGHT_PORTAL, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_valiona_summon_twilight_portal::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 93029 - Summon Twilight Sentry
class spell_valiona_summon_twilight_sentry : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_TWILIGHT_SENTRY });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        InstanceScript* instance = GetTarget()->GetInstanceScript();
        if (!instance)
            return;

        if (Creature* valionaDummy = ObjectAccessor::GetCreature(*GetTarget(), instance->GetGuidData(DATA_RANDOM_VALIONA_DUMMY)))
            valionaDummy->CastSpell(valionaDummy, SPELL_SUMMON_TWILIGHT_SENTRY, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_valiona_summon_twilight_sentry::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 86199 - Twilight Flames
class spell_valiona_twilight_flames : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TRIGGER_ACTION_THERALION });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(IsInTwilightRealm);
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_TRIGGER_ACTION_THERALION, true);
    }

    void HandleScript(SpellEffIndex effIndex)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_valiona_twilight_flames::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_valiona_twilight_flames::FilterTargets, EFFECT_2, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_valiona_twilight_flames::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectHitTarget += SpellEffectFn(spell_valiona_twilight_flames::HandleScript, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 86228 - Twilight Flames (twilight realm side)
class spell_valiona_twilight_flame_twilight_realm : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            return !unit || unit->HasAura(SPELL_TWILIGHT_PROTECTION_BUFF) || !IsInTwilightRealm(unit);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_valiona_twilight_flame_twilight_realm::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 93051 - Twilight Shift
class spell_theralion_and_valiona_twilight_shift : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TWILIGHT_PROTECTION_BUFF, SPELL_SHIFTING_REALITY, SPELL_TWILIGHT_SHIFT_ALLY });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        // Five stacks push the target into the twilight realm
        Unit* target = GetHitUnit();
        Aura* aura = target->GetAura(GetSpellInfo()->Id);
        if (!aura || aura->GetStackAmount() < 5)
            return;

        target->CastSpell(target, SPELL_TWILIGHT_PROTECTION_BUFF, true);
        target->CastSpell(target, SPELL_SHIFTING_REALITY, true);
        target->CastSpell(target, SPELL_TWILIGHT_SHIFT_ALLY, true);
        target->RemoveAurasDueToSpell(GetSpellInfo()->Id);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_theralion_and_valiona_twilight_shift::HandleScript, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 86202, 88436 - Twilight Shift
class spell_theralion_and_valiona_twilight_shift_phase : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(IsInTwilightRealm);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_theralion_and_valiona_twilight_shift_phase::FilterTargets, EFFECT_ALL,
            TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 93064 - Twilight Shift
class spell_theralion_and_valiona_twilight_shift_phase_ally : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(IsInTwilightRealm);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_theralion_and_valiona_twilight_shift_phase_ally::FilterTargets, EFFECT_ALL,
            TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 86293 - Twilight Shift (spell click on a Collapsing Twilight Portal)
class spell_theralion_and_valiona_twilight_shift_spellclick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TWILIGHT_SHIFT_ALLY });
    }

    void HandleScript(SpellEffIndex effIndex)
    {
        Unit* target = GetHitUnit();
        target->RemoveAurasDueToSpell(uint32(GetEffectInfo(effIndex).BasePoints));
        target->RemoveAurasDueToSpell(SPELL_TWILIGHT_SHIFT_ALLY);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_theralion_and_valiona_twilight_shift_spellclick::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        OnEffectHitTarget += SpellEffectFn(spell_theralion_and_valiona_twilight_shift_spellclick::HandleScript, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 93055 - Shifting Reality
class spell_theralion_and_valiona_shifting_reality : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TWILIGHT_PROTECTION_BUFF, SPELL_TWILIGHT_SHIFT_ALLY });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        target->CastSpell(target, SPELL_TWILIGHT_PROTECTION_BUFF, true);
        target->CastSpell(target, SPELL_TWILIGHT_SHIFT_ALLY, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_theralion_and_valiona_shifting_reality::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 86291 - Collapsing Twilight Portal: the portal shrinks until it closes
class spell_theralion_and_valiona_collapsing_twilight_portal : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->GetObjectScale() >= 1.03f)
            target->SetObjectScale(target->GetObjectScale() - 0.03f);
    }

    void AfterApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        uint32 ticks = 0;
        if (AuraEffect* periodic = GetAura()->GetEffect(EFFECT_0))
            ticks = periodic->GetTotalTicks();

        if (AuraEffect* scale = GetAura()->GetEffect(EFFECT_1))
            scale->ChangeAmount(aurEff->GetAmount() * int32(ticks));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_theralion_and_valiona_collapsing_twilight_portal::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectApply += AuraEffectApplyFn(spell_theralion_and_valiona_collapsing_twilight_portal::AfterApply, EFFECT_1, SPELL_AURA_MOD_SCALE,
            AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_theralion_and_valiona()
{
    RegisterBastionOfTwilightCreatureAI(boss_theralion);
    RegisterBastionOfTwilightCreatureAI(boss_valiona);
    RegisterBastionOfTwilightCreatureAI(npc_theralion_and_valiona_unstable_twilight);
    RegisterBastionOfTwilightCreatureAI(npc_theralion_and_valiona_twilight_sentry);
    RegisterSpellScript(spell_theralion_dazzling_destruction_dummy);
    RegisterSpellScript(spell_theralion_dazzling_destruction);
    RegisterSpellScript(spell_theralion_dazzling_destruction_twilight_realm);
    RegisterSpellScript(spell_theralion_fabulous_flames_targeting);
    RegisterSpellScript(spell_theralion_engulfing_magic_targeting);
    RegisterSpellScript(spell_theralion_engulfing_magic);
    RegisterSpellScript(spell_valiona_blackout_dummy);
    RegisterSpellScript(spell_valiona_blackout);
    RegisterSpellScriptWithArgs(spell_bot_split_damage, "spell_valiona_blackout_damage", TARGET_UNIT_SRC_AREA_ALLY);
    RegisterSpellScriptWithArgs(spell_bot_split_damage, "spell_valiona_twilight_meteorite", TARGET_UNIT_DEST_AREA_ENEMY);
    RegisterSpellScript(spell_valiona_devouring_flames);
    RegisterSpellScript(spell_valiona_devouring_flames_targeting);
    RegisterSpellScript(spell_valiona_twilight_meteorite_targeting);
    RegisterSpellAndAuraScriptPair(spell_valiona_strafe, spell_valiona_strafe_aura);
    RegisterSpellScript(spell_valiona_summon_twilight_portal);
    RegisterSpellScript(spell_valiona_summon_twilight_sentry);
    RegisterSpellScript(spell_valiona_twilight_flames);
    RegisterSpellScript(spell_valiona_twilight_flame_twilight_realm);
    RegisterSpellScript(spell_theralion_and_valiona_twilight_shift);
    RegisterSpellScript(spell_theralion_and_valiona_twilight_shift_phase);
    RegisterSpellScript(spell_theralion_and_valiona_twilight_shift_phase_ally);
    RegisterSpellScript(spell_theralion_and_valiona_twilight_shift_spellclick);
    RegisterSpellScript(spell_theralion_and_valiona_shifting_reality);
    RegisterSpellScript(spell_theralion_and_valiona_collapsing_twilight_portal);
}
