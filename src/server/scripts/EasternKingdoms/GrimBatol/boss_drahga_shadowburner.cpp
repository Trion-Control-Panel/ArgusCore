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
#include "grim_batol.h"
#include "Containers.h"
#include "GameEventMgr.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "ThreatManager.h"

enum DrahgaSpells
{
    // Drahga Shadowburner
    SPELL_BURNING_SHADOWBOLT                = 75245,
    SPELL_BURNING_SHADOWBOLT_DUMMY          = 75246,
    SPELL_INVOCATION_OF_FLAME_SUMMON        = 75218,
    SPELL_TWILIGHT_PROTECTION               = 76303,
    SPELL_RIDE_VEHICLE                      = 43671,
    SPELL_WEAR_CHRISTMAS_HAT_GREEN_SELF_DND = 61401,
    SPELL_ENGULFING_FLAMES                  = 74040, // Battered Red Drake bombardment, must not hurt the boss

    // Invocation of Flame Stalker
    SPELL_INVOCATION_OF_FLAME_PERIODIC      = 75222,
    SPELL_INVOCATION_OF_FLAME_VISUAL        = 75232,

    // Invoked Flaming Spirit
    SPELL_INVOKED_FLAME                     = 75235,
    SPELL_FLAMING_FIXATE                    = 82850,

    // Valiona
    SPELL_TWILIGHT_SHIFT                    = 75328,
    SPELL_SHREDDING_SWIPE                   = 75271,
    SPELL_DEVOURING_FLAMES_AOE              = 90945,
    SPELL_DEVOURING_FLAMES                  = 90950,
    SPELL_VALIONAS_FLAME                    = 75321,

    // Seeping Twilight
    SPELL_SEEPING_TWILIGHT_VISUAL           = 75318,
    SPELL_SEEPING_TWILIGHT_PERIODIC         = 75274
};

enum DrahgaTexts
{
    // Drahga Shadowburner
    SAY_AGGRO                           = 0,
    SAY_ANNOUNCE_INVOCATION_OF_FLAME    = 1,
    SAY_INVOCATION_OF_FLAME             = 2,
    SAY_VALIONA_INTRO                   = 3,
    SAY_SLAY                            = 4,
    SAY_DEATH                           = 5,

    // Valiona
    SAY_VALIONA_AGGRO                   = 0,
    SAY_ANNOUNCE_DEVOURING_FLAMES       = 1,
    SAY_VALIONA_FLEE                    = 2
};

enum DrahgaEvents
{
    // Drahga Shadowburner
    EVENT_BURNING_SHADOWBOLT = 1,
    EVENT_INVOCATION_OF_FLAME,

    // Valiona
    EVENT_MOVE_INTRO,
    EVENT_SHREDDING_SWIPE,
    EVENT_DEVOURING_FLAMES,

    // Invoked Flaming Spirit
    EVENT_CHASE_PLAYER
};

enum DrahgaPhases
{
    PHASE_ONE = 1,
    PHASE_TWO,
    PHASE_THREE
};

enum DrahgaActions
{
    // Drahga Shadowburner
    ACTION_SCHEDULE_EVENTS      = 1,
    ACTION_ENTER_PHASE_THREE,

    // Valiona
    ACTION_DESPAWN
};

enum DrahgaMovePoints
{
    POINT_DRAHGA_BORDER = 1,
    POINT_INTRO_1,
    POINT_INTRO_2,
    POINT_LAND,
    POINT_TAKEOFF,
    POINT_FLEE
};

constexpr uint16 GAME_EVENT_WINTER_VEIL = 2;

Position const DrahgaPos        = { -402.139f, -668.642f, 266.1214f };
Position const ValionaSummonPos = { -377.974f, -668.2292f, 195.078f, 0.3316126f };
Position const ValionaPos1      = { -376.5573f, -662.6962f, 263.1957f };
Position const ValionaPos2      = { -438.9549f, -697.1077f, 284.6884f };
Position const LandingPos       = { -434.099f, -702.906f, 268.767f };
Position const FleePos          = { -364.273f, -646.503f, 286.193f };

struct boss_drahga_shadowburner : public BossAI
{
    boss_drahga_shadowburner(Creature* creature) : BossAI(creature, BOSS_DRAHGA_SHADOWBURNER) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        me->ApplySpellImmune(0, IMMUNITY_ID, SPELL_ENGULFING_FLAMES, true);
        if (sGameEventMgr->IsActiveEvent(GAME_EVENT_WINTER_VEIL))
            DoCastSelf(SPELL_WEAR_CHRISTMAS_HAT_GREEN_SELF_DND, true);
    }

    void Reset() override
    {
        _Reset();
        me->RemoveUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        events.SetPhase(PHASE_ONE);
        events.ScheduleEvent(EVENT_BURNING_SHADOWBOLT, 3s);
        events.ScheduleEvent(EVENT_INVOCATION_OF_FLAME, 10s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        if (Creature* valiona = instance->GetCreature(DATA_VALIONA))
            if (valiona->IsAIEnabled())
                valiona->AI()->DoAction(ACTION_DESPAWN);
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_VALIONA)
            return;

        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_INVOCATION_OF_FLAME_STALKER:
                summon->CastSpell(summon, SPELL_INVOCATION_OF_FLAME_PERIODIC, true);
                summon->CastSpell(summon, SPELL_INVOCATION_OF_FLAME_VISUAL, true);
                break;
            case NPC_DEVOURING_FLAMES:
                // Valiona breathes towards the stalker placed under a player
                if (Creature* valiona = instance->GetCreature(DATA_VALIONA))
                {
                    valiona->SetFacingToObject(summon);
                    if (valiona->IsAIEnabled())
                        valiona->AI()->Talk(SAY_ANNOUNCE_DEVOURING_FLAMES);
                    valiona->CastSpell(summon, SPELL_DEVOURING_FLAMES);
                }
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (events.IsInPhase(PHASE_ONE) && me->HealthBelowPctDamaged(30, damage))
        {
            // Calls Valiona and jumps on her back
            events.SetPhase(PHASE_TWO);
            events.Reset();
            me->InterruptNonMeleeSpells(false);
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MovePoint(POINT_DRAHGA_BORDER, DrahgaPos);
            if (Creature* valiona = me->SummonCreature(NPC_VALIONA, ValionaSummonPos, TEMPSUMMON_MANUAL_DESPAWN))
            {
                valiona->SetHover(true);
                valiona->SetDisableGravity(true);
            }
        }

        // Drahga may not die before Valiona abandons him
        if (damage >= me->GetHealth() && !events.IsInPhase(PHASE_THREE))
            damage = me->GetHealth() - 1;
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || pointId != POINT_DRAHGA_BORDER)
            return;

        Talk(SAY_VALIONA_INTRO);
        if (Creature* valiona = instance->GetCreature(DATA_VALIONA))
            DoCast(valiona, SPELL_RIDE_VEHICLE, true);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_SCHEDULE_EVENTS:
                events.ScheduleEvent(EVENT_INVOCATION_OF_FLAME, 1ms);
                events.ScheduleEvent(EVENT_BURNING_SHADOWBOLT, 1ms);
                break;
            case ACTION_ENTER_PHASE_THREE:
                events.SetPhase(PHASE_THREE);
                me->SetReactState(REACT_AGGRESSIVE);
                break;
            default:
                break;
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
                case EVENT_BURNING_SHADOWBOLT:
                    DoCastAOE(SPELL_BURNING_SHADOWBOLT);
                    events.Repeat(2s + 500ms);
                    break;
                case EVENT_INVOCATION_OF_FLAME:
                    Talk(SAY_ANNOUNCE_INVOCATION_OF_FLAME);
                    Talk(SAY_INVOCATION_OF_FLAME);
                    DoCastSelf(SPELL_INVOCATION_OF_FLAME_SUMMON);
                    events.Repeat(29s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }
};

struct npc_drahga_valiona : public ScriptedAI
{
    npc_drahga_valiona(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(me), _finished(false) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetSpeedRate(MOVE_FLIGHT, 0.64285f);
        me->SetDisableGravity(true);
        me->SetHover(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger)
            return;

        if (apply)
        {
            passenger->CastSpell(passenger, SPELL_TWILIGHT_PROTECTION, true);
            passenger->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
            _events.ScheduleEvent(EVENT_MOVE_INTRO, 5s);
        }
        else
        {
            passenger->RemoveAurasDueToSpell(SPELL_TWILIGHT_PROTECTION);
            passenger->RemoveUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        if (summon->GetEntry() == NPC_SEEPING_TWILIGHT)
        {
            summon->CastSpell(summon, SPELL_SEEPING_TWILIGHT_VISUAL, true);
            summon->CastSpell(summon, SPELL_SEEPING_TWILIGHT_PERIODIC, true);
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_INTRO_1:
                me->SetImmuneToPC(false);
                DoZoneInCombat();
                _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
                me->GetMotionMaster()->MovePoint(POINT_INTRO_2, ValionaPos2);
                break;
            case POINT_INTRO_2:
                me->GetMotionMaster()->MoveLand(POINT_LAND, LandingPos);
                break;
            case POINT_LAND:
                me->SetDisableGravity(false);
                me->SetHover(false);
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
                if (Creature* drahga = _instance->GetCreature(BOSS_DRAHGA_SHADOWBURNER))
                    if (drahga->IsAIEnabled())
                        drahga->AI()->DoAction(ACTION_SCHEDULE_EVENTS);
                _events.ScheduleEvent(EVENT_SHREDDING_SWIPE, 1s);
                _events.ScheduleEvent(EVENT_DEVOURING_FLAMES, 15s + 500ms);
                break;
            case POINT_TAKEOFF:
                me->GetMotionMaster()->MovePoint(POINT_FLEE, FleePos);
                break;
            case POINT_FLEE:
                _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                me->DespawnOrUnsummon();
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // Valiona never dies here: at 20% she drops Drahga and flies off
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;

        if (_finished || !me->HealthBelowPctDamaged(20, damage))
            return;

        _finished = true;
        Talk(SAY_VALIONA_FLEE);
        _events.Reset();
        me->InterruptNonMeleeSpells(true);
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_TWILIGHT_SHIFT, true);
        me->RemoveAurasDueToSpell(SPELL_RIDE_VEHICLE);
        me->SetDisableGravity(true);
        me->SetHover(true);

        Position pos = me->GetPosition();
        pos.m_positionZ += 12.0f;
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveTakeoff(POINT_TAKEOFF, pos);

        if (Creature* drahga = _instance->GetCreature(BOSS_DRAHGA_SHADOWBURNER))
            if (drahga->IsAIEnabled())
                drahga->AI()->DoAction(ACTION_ENTER_PHASE_THREE);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        // Drahga's evade despawns Valiona
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_DESPAWN)
            return;

        _summons.DespawnAll();
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        me->DespawnOrUnsummon(100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        UpdateVictim();

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MOVE_INTRO:
                    Talk(SAY_VALIONA_AGGRO);
                    me->GetMotionMaster()->MovePoint(POINT_INTRO_1, ValionaPos1);
                    break;
                case EVENT_SHREDDING_SWIPE:
                    DoCastVictim(SPELL_SHREDDING_SWIPE);
                    _events.Repeat(25s);
                    break;
                case EVENT_DEVOURING_FLAMES:
                    if (IsHeroic())
                        DoCastAOE(SPELL_DEVOURING_FLAMES_AOE, true);
                    else if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_VALIONAS_FLAME);
                    _events.Repeat(25s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    SummonList _summons;
    bool _finished;
};

struct npc_drahga_invoked_flaming_spirit : public ScriptedAI
{
    npc_drahga_invoked_flaming_spirit(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(true);
        DoCastSelf(SPELL_INVOKED_FLAME, true);
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_CHASE_PLAYER, 2s);
    }

    void DamageDealt(Unit* /*victim*/, uint32& /*damage*/, DamageEffectType damageType) override
    {
        // Supernova consumes the spirit
        if (damageType == SPELL_DIRECT_DAMAGE)
            me->KillSelf();
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(3s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_CHASE_PLAYER)
        {
            // Walks after one player until it reaches him
            me->SetReactState(REACT_AGGRESSIVE);
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
            {
                DoCast(target, SPELL_FLAMING_FIXATE, true);
                me->GetThreatManager().FixateTarget(target);
                me->GetMotionMaster()->MoveChase(target);
            }
        }
    }

private:
    EventMap _events;
};

// 75245 - Burning Shadowbolt
class spell_drahga_burning_shadowbolt : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BURNING_SHADOWBOLT_DUMMY });
    }

    void CastDummySpell(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_BURNING_SHADOWBOLT_DUMMY, true);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_drahga_burning_shadowbolt::CastDummySpell, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 90945 - Devouring Flames
class spell_drahga_devouring_flames_aoe : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Only one player gets the stalker, otherwise Valiona would breathe once per player
        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_drahga_devouring_flames_aoe::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 90949 - Devouring Flames
class spell_drahga_devouring_flames : public SpellScript
{
    void ChangeDamage()
    {
        // Damage drops by 3% per yard of distance from Valiona
        Unit* caster = GetCaster();
        float distance = GetHitUnit()->GetDistance(caster) * 3.0f;
        int32 damageReduction = CalculatePct(GetHitDamage(), std::min(distance, 100.0f));
        SetHitDamage(GetHitDamage() - damageReduction);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_drahga_devouring_flames::ChangeDamage);
    }
};

void AddSC_boss_drahga_shadowburner()
{
    RegisterGrimBatolCreatureAI(boss_drahga_shadowburner);
    RegisterGrimBatolCreatureAI(npc_drahga_valiona);
    RegisterGrimBatolCreatureAI(npc_drahga_invoked_flaming_spirit);
    RegisterSpellScript(spell_drahga_burning_shadowbolt);
    RegisterSpellScript(spell_drahga_devouring_flames_aoe);
    RegisterSpellScript(spell_drahga_devouring_flames);
}
