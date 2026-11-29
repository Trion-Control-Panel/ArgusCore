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
#include "AreaBoundary.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "vortex_pinnacle.h"

namespace VortexPinnacle::Asaad
{
enum Spells
{
    SPELL_STATIC_CLING                      = 87618,
    SPELL_SOTS_TARGETING                    = 86632,
    SPELL_SUMMON_SKYFALL_STAR               = 96260,
    SPELL_CHAIN_LIGHTNING                   = 87622,
    SPELL_UNSTABLE_GROUNDING_FIELD          = 86911,
    SPELL_SUPREMACY_OF_THE_STORM_TELEPORT   = 87328,
    SPELL_SUPREMACY_OF_THE_STORM            = 86930,
    SPELL_ARCANE_BARRAGE                    = 87845,
    SPELL_SOTS_SUMMON                       = 86658,
    SPELL_SOTS_TRIGGER                      = 86926,
    SPELL_STORM_RUNE_BEAM_AA                = 86981,
    SPELL_STORM_RUNE_BEAM_A                 = 86921,
    SPELL_STORM_RUNE_BEAM_B                 = 86923,
    SPELL_STORM_RUNE_BEAM_C                 = 86925,
    SPELL_SUPREMACY_OF_THE_STORM_SUMMON     = 87518,
    SPELL_GROUNDING_FIELD                   = 87514,
    SPELL_GROUNDING_FIELD_VISUAL_BEAMS      = 87517
};

enum Texts
{
    SAY_AGGRO                               = 0,
    SAY_SUPREMACY_OF_THE_STORM              = 1,
    SAY_ANNOUNCE_UNSTABLE_GROUNDING_FIELD   = 2,
    SAY_DEATH                               = 3
};

enum Events
{
    // Asaad
    EVENT_SUPREMACY_OF_THE_STORM = 1,
    EVENT_SUPREMACY_FAILSAFE,
    EVENT_FALL_DOWN,
    EVENT_SUMMON_SKYFALL_STAR,
    EVENT_CHAIN_LIGHTNING,
    EVENT_STATIC_CLING,

    // Unstable Grounding Field
    EVENT_MOVE_TO_NEXT_CORNER,
    EVENT_LINK_STORM_TARGETS,
    EVENT_FINISH_TRIANGLE
};

enum MovePoints
{
    POINT_TRIANGLE_1    = 0,
    POINT_TRIANGLE_2    = 1,
    POINT_TRIANGLE_3    = 2
};

enum Data
{
    DATA_RANDOM_STORM_TARGET    = 0,
    DATA_PREVIOUS_STORM_TARGET  = 0,
    DATA_STORM_TARGET_1         = 0,
    DATA_STORM_TARGET_2         = 1,
    DATA_STORM_TARGET_3         = 2
};

enum Misc
{
    // Start event of the "Static Shock" criteria (15984, failed by a Static Cling hit)
    GAME_EVENT_ENABLE_ACHIEVEMENT = 26429
};

constexpr float TRIANGLE_Z = 646.7143f;
constexpr float TRIANGLE_TOP_Z = 654.7143f;
constexpr uint8 MaxStormTargetTrios = 13;
constexpr uint8 MaxStormTargetTrianglePoints = 3;

std::array<Position, MaxStormTargetTrios * MaxStormTargetTrianglePoints> const StormTargetSummonPositions =
{
    Position(-633.771f, 490.976f, TRIANGLE_Z, 3.141593f),
    Position(-625.688f, 501.934f, TRIANGLE_Z, 3.141593f),
    Position(-620.226f, 490.892f, TRIANGLE_Z, 3.141593f),
    Position(-649.906f, 494.905f, TRIANGLE_Z, 3.141593f),
    Position(-643.214f, 503.953f, TRIANGLE_Z, 3.141593f),
    Position(-640.542f, 487.474f, TRIANGLE_Z, 3.141593f),
    Position(-637.839f, 516.186f, TRIANGLE_Z, 1.099557f),
    Position(-634.068f, 507.51f,  TRIANGLE_Z, 1.099557f),
    Position(-650.894f, 509.323f, TRIANGLE_Z, 1.099557f),
    Position(-637.01f,  530.09f,  TRIANGLE_Z, 1.099557f),
    Position(-632.167f, 521.153f, TRIANGLE_Z, 1.099557f),
    Position(-646.939f, 519.566f, TRIANGLE_Z, 1.099557f),
    Position(-628.512f, 516.988f, TRIANGLE_Z, 1.099557f),
    Position(-622.184f, 507.908f, TRIANGLE_Z, 1.099557f),
    Position(-633.148f, 499.762f, TRIANGLE_Z, 1.099557f),
    Position(-615.528f, 515.944f, TRIANGLE_Z, 1.099557f),
    Position(-609.41f,  504.675f, TRIANGLE_Z, 1.099557f),
    Position(-618.748f, 501.946f, TRIANGLE_Z, 1.099557f),
    Position(-600.986f, 522.576f, TRIANGLE_Z, 1.099557f),
    Position(-594.96f,  507.582f, TRIANGLE_Z, 1.099557f),
    Position(-605.094f, 509.141f, TRIANGLE_Z, 1.099557f),
    Position(-617.269f, 521.168f, TRIANGLE_Z, 0.0f),
    Position(-606.75f,  530.002f, TRIANGLE_Z, 0.0f),
    Position(-608.832f, 515.175f, TRIANGLE_Z, 0.0f),
    Position(-627.957f, 529.927f, TRIANGLE_Z, 0.0f),
    Position(-616.997f, 530.564f, TRIANGLE_Z, 0.0f),
    Position(-621.91f,  517.644f, TRIANGLE_Z, 0.0f),
    Position(-604.839f, 485.186f, TRIANGLE_Z, 3.141593f),
    Position(-616.885f, 496.186f, TRIANGLE_Z, 3.141593f),
    Position(-606.833f, 500.078f, TRIANGLE_Z, 3.141593f),
    Position(-600.387f, 482.604f, TRIANGLE_Z, 3.141593f),
    Position(-602.899f, 497.245f, TRIANGLE_Z, 3.141593f),
    Position(-592.599f, 500.392f, TRIANGLE_Z, 3.141593f),
    Position(-622.946f, 483.113f, TRIANGLE_Z, 3.141593f),
    Position(-613.104f, 488.776f, TRIANGLE_Z, 3.141593f),
    Position(-606.915f, 477.097f, TRIANGLE_Z, 3.141593f),
    Position(-640.717f, 480.623f, TRIANGLE_Z, 3.141593f),
    Position(-627.049f, 486.917f, TRIANGLE_Z, 3.141593f),
    Position(-623.059f, 476.104f, TRIANGLE_Z, 3.141593f)
};

constexpr std::array<uint32, MaxStormTargetTrianglePoints> StormRuneBeamSpellsGroundingField =
{
    SPELL_STORM_RUNE_BEAM_AA,
    SPELL_STORM_RUNE_BEAM_B,
    SPELL_STORM_RUNE_BEAM_C
};

constexpr std::array<uint32, MaxStormTargetTrianglePoints> StormRuneBeamSpellsStormTarget =
{
    SPELL_STORM_RUNE_BEAM_A,
    SPELL_STORM_RUNE_BEAM_B,
    SPELL_STORM_RUNE_BEAM_C
};

// Triangle spanned by the three storm targets Asaad currently uses
bool GetStormTriangle(Creature* asaad, std::array<Position, MaxStormTargetTrianglePoints>& points)
{
    if (!asaad->IsAIEnabled())
        return false;

    for (uint8 i = 0; i < MaxStormTargetTrianglePoints; ++i)
    {
        Creature* stormTarget = ObjectAccessor::GetCreature(*asaad, asaad->AI()->GetGUID(DATA_STORM_TARGET_1 + i));
        if (!stormTarget)
            return false;
        points[i] = stormTarget->GetPosition();
    }

    return true;
}

// 43875 - Asaad
struct boss_asaad : public BossAI
{
    boss_asaad(Creature* creature) : BossAI(creature, BOSS_ASAAD), _selectedStormTargetTrio(0), _stormTargetTrioIndex(0) { }

    void Reset() override
    {
        _Reset();
        _selectedStormTargetTrio = 0;
        _stormTargetTrioIndex = 0;
        for (auto& trio : _stormTargetData)
            trio.fill(ObjectGuid::Empty);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);

        for (uint8 i = 0; i < StormTargetSummonPositions.size(); ++i)
            if (Creature* stormTarget = me->SummonCreature(NPC_STORM_TARGET, StormTargetSummonPositions[i], TEMPSUMMON_MANUAL_DESPAWN))
                _stormTargetData[i / MaxStormTargetTrianglePoints][i % MaxStormTargetTrianglePoints] = stormTarget->GetGUID();

        ScheduleFightEvents(10s, 14s, 18s);
        instance->TriggerGameEvent(GAME_EVENT_ENABLE_ACHIEVEMENT);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        FallDown();
        _JustDied();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        FallDown();
        BossAI::EnterEvadeMode(why);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_UNSTABLE_GROUNDING_FIELD:
                events.CancelEvent(EVENT_SUPREMACY_FAILSAFE);
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                Talk(SAY_ANNOUNCE_UNSTABLE_GROUNDING_FIELD, summon);
                Talk(SAY_SUPREMACY_OF_THE_STORM, summon);
                DoCast(summon, SPELL_UNSTABLE_GROUNDING_FIELD);
                // The grounding field never forms if its path is broken
                events.ScheduleEvent(EVENT_SUPREMACY_FAILSAFE, 15s);
                break;
            case NPC_GROUNDING_FIELD_ASAAD:
                events.CancelEvent(EVENT_SUPREMACY_FAILSAFE);
                me->InterruptNonMeleeSpells(true);
                DoCastAOE(SPELL_SUPREMACY_OF_THE_STORM_TELEPORT);
                DoCastSelf(SPELL_SUPREMACY_OF_THE_STORM);
                me->SetDisableGravity(true);
                me->SetHover(true);
                events.ScheduleEvent(EVENT_FALL_DOWN, 7s);
                ScheduleFightEvents(12s, 25s, 33s);
                break;
            case NPC_SKYFALL_STAR:
                summon->CastSpell(nullptr, SPELL_ARCANE_BARRAGE);
                break;
            default:
                break;
        }
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type != DATA_RANDOM_STORM_TARGET)
            return;

        for (uint8 i = 0; i < _stormTargetData.size(); ++i)
        {
            for (uint8 j = 0; j < _stormTargetData[i].size(); ++j)
            {
                if (_stormTargetData[i][j] == guid)
                {
                    _selectedStormTargetTrio = i;
                    _stormTargetTrioIndex = j;
                    return;
                }
            }
        }
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        switch (type)
        {
            case DATA_STORM_TARGET_1:
            case DATA_STORM_TARGET_2:
            case DATA_STORM_TARGET_3:
                return _stormTargetData[_selectedStormTargetTrio][(_stormTargetTrioIndex + type) % MaxStormTargetTrianglePoints];
            default:
                return ObjectGuid::Empty;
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
                case EVENT_SUPREMACY_OF_THE_STORM:
                    events.Reset();
                    DoCastAOE(SPELL_SOTS_TARGETING, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                    events.ScheduleEvent(EVENT_SUPREMACY_FAILSAFE, 5s);
                    break;
                case EVENT_SUPREMACY_FAILSAFE:
                    // No grounding field could be placed: resume the fight
                    summons.DespawnEntry(NPC_UNSTABLE_GROUNDING_FIELD);
                    me->InterruptNonMeleeSpells(false);
                    FallDown();
                    ScheduleFightEvents(5s, 10s, 20s);
                    break;
                case EVENT_FALL_DOWN:
                    FallDown();
                    summons.DespawnEntry(NPC_GROUNDING_FIELD_ASAAD);
                    break;
                case EVENT_SUMMON_SKYFALL_STAR:
                    DoCastSelf(SPELL_SUMMON_SKYFALL_STAR);
                    events.Repeat(12s);
                    break;
                case EVENT_CHAIN_LIGHTNING:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 30.0f, true))
                        DoCast(target, SPELL_CHAIN_LIGHTNING);
                    break;
                case EVENT_STATIC_CLING:
                    DoCastAOE(SPELL_STATIC_CLING);
                    events.Repeat(17s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ScheduleFightEvents(Milliseconds skyfallStar, Milliseconds chainLightning, Milliseconds supremacy)
    {
        events.ScheduleEvent(EVENT_SUMMON_SKYFALL_STAR, skyfallStar);
        if (IsHeroic() || IsTimewalking())
            events.ScheduleEvent(EVENT_STATIC_CLING, skyfallStar);
        events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, chainLightning);
        events.ScheduleEvent(EVENT_SUPREMACY_OF_THE_STORM, supremacy);
    }

    void FallDown()
    {
        if (!me->IsGravityDisabled())
            return;

        me->SetDisableGravity(false);
        me->SetHover(false);
        me->SetReactState(REACT_AGGRESSIVE);
        if (Unit* victim = me->GetVictim())
            AttackStart(victim);
    }

    std::array<std::array<ObjectGuid, MaxStormTargetTrianglePoints>, MaxStormTargetTrios> _stormTargetData;
    uint8 _selectedStormTargetTrio;
    uint8 _stormTargetTrioIndex;
};

// 46492 - Unstable Grounding Field: draws the triangle of the grounding field between three storm targets
struct npc_asaad_unstable_grounding_field : public NullCreatureAI
{
    npc_asaad_unstable_grounding_field(Creature* creature) : NullCreatureAI(creature), _instance(creature->GetInstanceScript()), _stormTargetIndex(0) { }

    void JustAppeared() override
    {
        DoCastAOE(SPELL_SOTS_TRIGGER);

        if (!_instance)
            return;

        if (Creature* asaad = _instance->GetCreature(BOSS_ASAAD))
        {
            if (asaad->IsAIEnabled())
            {
                for (uint8 i = 0; i < MaxStormTargetTrianglePoints; ++i)
                    _stormTargetGUIDs[i] = asaad->AI()->GetGUID(DATA_STORM_TARGET_1 + i);
                _events.ScheduleEvent(EVENT_MOVE_TO_NEXT_CORNER, 400ms);
            }
        }
    }

    void MovementInform(uint32 motionType, uint32 pointId) override
    {
        if (motionType != POINT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_TRIANGLE_1:
            case POINT_TRIANGLE_2:
                _events.ScheduleEvent(EVENT_LINK_STORM_TARGETS, 800ms);
                _events.ScheduleEvent(EVENT_MOVE_TO_NEXT_CORNER, 2s);
                break;
            case POINT_TRIANGLE_3:
                _events.ScheduleEvent(EVENT_LINK_STORM_TARGETS, 800ms);
                _events.ScheduleEvent(EVENT_FINISH_TRIANGLE, 400ms);
                break;
            default:
                break;
        }
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        if (type == DATA_PREVIOUS_STORM_TARGET && _stormTargetIndex > 0)
            return _stormTargetGUIDs[_stormTargetIndex - 1];

        return ObjectGuid::Empty;
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_GROUNDING_FIELD_ASAAD)
            return;

        if (_instance)
            if (Creature* asaad = _instance->GetCreature(BOSS_ASAAD))
                if (asaad->IsAIEnabled())
                    asaad->AI()->JustSummoned(summon);

        summon->CastSpell(summon, SPELL_GROUNDING_FIELD);
        summon->CastSpell(summon, SPELL_GROUNDING_FIELD_VISUAL_BEAMS);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MOVE_TO_NEXT_CORNER:
                    if (_stormTargetIndex >= MaxStormTargetTrianglePoints)
                        break;

                    me->InterruptNonMeleeSpells(true);
                    DoCastSelf(StormRuneBeamSpellsGroundingField[_stormTargetIndex]);
                    if (Creature* stormTarget = ObjectAccessor::GetCreature(*me, _stormTargetGUIDs[(_stormTargetIndex + 1) % MaxStormTargetTrianglePoints]))
                    {
                        _stormTargetPositions[_stormTargetIndex] = stormTarget->GetPosition();
                        // The rune beams have no attribute that allows moving while channeling
                        me->ClearUnitState(UNIT_STATE_CASTING);
                        me->GetMotionMaster()->MovePoint(POINT_TRIANGLE_1 + _stormTargetIndex, _stormTargetPositions[_stormTargetIndex], true, 5.0f);
                    }
                    ++_stormTargetIndex;
                    break;
                case EVENT_LINK_STORM_TARGETS:
                    if (_stormTargetIndex == 0)
                        break;

                    if (Creature* stormTarget = ObjectAccessor::GetCreature(*me, _stormTargetGUIDs[_stormTargetIndex % MaxStormTargetTrianglePoints]))
                        stormTarget->CastSpell(stormTarget, StormRuneBeamSpellsStormTarget[_stormTargetIndex - 1]);
                    break;
                case EVENT_FINISH_TRIANGLE:
                {
                    float centerX = 0.0f;
                    float centerY = 0.0f;
                    for (Position const& corner : _stormTargetPositions)
                    {
                        centerX += corner.GetPositionX() / MaxStormTargetTrianglePoints;
                        centerY += corner.GetPositionY() / MaxStormTargetTrianglePoints;
                    }
                    me->CastSpell(Position(centerX, centerY, TRIANGLE_TOP_Z), SPELL_SUPREMACY_OF_THE_STORM_SUMMON);
                    me->DespawnOrUnsummon(1s);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    std::array<ObjectGuid, MaxStormTargetTrianglePoints> _stormTargetGUIDs;
    std::array<Position, MaxStormTargetTrianglePoints> _stormTargetPositions;
    uint8 _stormTargetIndex;
};

// 86632 - SOTS Targeting: a storm target at least 20 yards away from Asaad starts the grounding field
class spell_asaad_sots_targeting : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_UNIT;
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SOTS_SUMMON });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([&](WorldObject const* target)
        {
            return GetCaster()->GetExactDist2d(target) <= 20.0f;
        });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        caster->AI()->SetGUID(GetHitUnit()->GetGUID(), DATA_RANDOM_STORM_TARGET);
        GetHitUnit()->CastSpell(nullptr, SPELL_SOTS_SUMMON);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_asaad_sots_targeting::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_asaad_sots_targeting::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 86926 - SOTS Trigger: hands the Unstable Grounding Field to Asaad
class spell_asaad_sots_trigger : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (!caster)
            return;

        if (Creature* asaad = GetHitCreature())
            if (asaad->IsAIEnabled())
                asaad->AI()->JustSummoned(caster);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_asaad_sots_trigger::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 86921, 86923, 86925 - Storm Rune Beam: a storm target beams to the previous corner of the triangle
class spell_asaad_storm_rune_beam : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_UNIT && GetCaster()->GetEntry() != NPC_UNSTABLE_GROUNDING_FIELD;
    }

    void SetTarget(WorldObject*& target)
    {
        if (Creature* groundingField = GetCaster()->FindNearestCreature(NPC_UNSTABLE_GROUNDING_FIELD, 5.0f))
            if (groundingField->IsAIEnabled())
                if (Creature* previous = ObjectAccessor::GetCreature(*GetCaster(), groundingField->AI()->GetGUID(DATA_PREVIOUS_STORM_TARGET)))
                    target = previous;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_asaad_storm_rune_beam::SetTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

// 87517 - Grounding Field Visual Beams: beams to the three corners of the triangle
class spell_asaad_grounding_field_visual_beams : public SpellScript
{
    void SetTarget(WorldObject*& target, uint8 corner)
    {
        InstanceScript* instance = GetCaster()->GetInstanceScript();
        if (!instance)
            return;

        if (Creature* asaad = instance->GetCreature(BOSS_ASAAD))
            if (asaad->IsAIEnabled())
                if (Creature* stormTarget = ObjectAccessor::GetCreature(*GetCaster(), asaad->AI()->GetGUID(DATA_STORM_TARGET_1 + corner)))
                    target = stormTarget;
    }

    void SetTarget1(WorldObject*& target) { SetTarget(target, 0); }
    void SetTarget2(WorldObject*& target) { SetTarget(target, 1); }
    void SetTarget3(WorldObject*& target) { SetTarget(target, 2); }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_asaad_grounding_field_visual_beams::SetTarget1, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_asaad_grounding_field_visual_beams::SetTarget2, EFFECT_1, TARGET_UNIT_NEARBY_ENTRY);
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_asaad_grounding_field_visual_beams::SetTarget3, EFFECT_2, TARGET_UNIT_NEARBY_ENTRY);
    }
};

class spell_asaad_grounding_field_visual_beams_aura : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->InterruptNonMeleeSpells(true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_asaad_grounding_field_visual_beams_aura::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY,
            AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_asaad_grounding_field_visual_beams_aura::AfterRemove, EFFECT_1, SPELL_AURA_DUMMY,
            AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_asaad_grounding_field_visual_beams_aura::AfterRemove, EFFECT_2, SPELL_AURA_DUMMY,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 87474 - Grounding Field: only players inside the triangle are protected
class spell_asaad_grounding_field : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        InstanceScript* instance = GetCaster()->GetInstanceScript();
        Creature* asaad = instance ? instance->GetCreature(BOSS_ASAAD) : nullptr;
        std::array<Position, MaxStormTargetTrianglePoints> points;
        if (!asaad || !GetStormTriangle(asaad, points))
            return;

        TriangleBoundary boundary(points[0], points[1], points[2]);
        targets.remove_if([&boundary](WorldObject const* target)
        {
            return !boundary.IsWithinBoundary(target);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_asaad_grounding_field::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 87618 - Static Cling: players in the air are not affected
class spell_asaad_static_cling : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target)
        {
            Player const* player = target->ToPlayer();
            return !player || player->HasUnitMovementFlag(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_asaad_static_cling::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 86715 - Supremacy of the Storm (visual): five random storm targets light up
class spell_asaad_supremacy_of_the_storm_visual : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() > 5)
            Trinity::Containers::RandomResize(targets, 5);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_asaad_supremacy_of_the_storm_visual::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 87553 - Supremacy of the Storm: everybody outside the grounding field is hit
class spell_asaad_supremacy_of_the_storm_damage : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_UNIT;
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        std::array<Position, MaxStormTargetTrianglePoints> points;
        if (!GetStormTriangle(GetCaster()->ToCreature(), points))
            return;

        TriangleBoundary boundary(points[0], points[1], points[2]);
        targets.remove_if([&boundary](WorldObject const* target)
        {
            return boundary.IsWithinBoundary(target);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_asaad_supremacy_of_the_storm_damage::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
    }
};
}

void AddSC_boss_asaad()
{
    using namespace VortexPinnacle::Asaad;
    RegisterVortexPinnacleCreatureAI(boss_asaad);
    RegisterVortexPinnacleCreatureAI(npc_asaad_unstable_grounding_field);
    RegisterSpellScript(spell_asaad_sots_targeting);
    RegisterSpellScript(spell_asaad_sots_trigger);
    RegisterSpellScript(spell_asaad_storm_rune_beam);
    RegisterSpellAndAuraScriptPair(spell_asaad_grounding_field_visual_beams, spell_asaad_grounding_field_visual_beams_aura);
    RegisterSpellScript(spell_asaad_grounding_field);
    RegisterSpellScript(spell_asaad_static_cling);
    RegisterSpellScript(spell_asaad_supremacy_of_the_storm_visual);
    RegisterSpellScript(spell_asaad_supremacy_of_the_storm_damage);
}
