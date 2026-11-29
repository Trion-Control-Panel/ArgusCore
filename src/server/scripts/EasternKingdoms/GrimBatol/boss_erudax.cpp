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
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum ErudaxSpells
{
    // Erudax
    SPELL_BINDING_SHADOWS                       = 79466,
    SPELL_ENFEEBLING_BLOW                       = 75789,
    SPELL_SHADOW_GALE_TRIGGER                   = 75656,
    SPELL_SHADOW_GALE                           = 75664,
    SPELL_SUMMON_FACELESS_CORRUPTOR             = 75704,
    SPELL_SHIELD_OF_NIGHTMARES                  = 75809,

    // Shadow Gale Controller
    SPELL_SUMMON_SHADOW_GALE_STALKER            = 75655,

    // Shadow Gale Stalker
    SPELL_SHADOW_GALE_TRIGGER_RUN_SPEED_TRIGGER = 75675,

    // Faceless Corruptor
    SPELL_TWILIGHT_CORRUPTION                   = 75520,
    SPELL_UMBRAL_MENDING                        = 75763,
    SPELL_SIPHON_ESSENCE                        = 75755,

    // Alexstrasza's Egg
    SPELL_SUMMON_TWILIGHT_HATCHLING             = 91058,

    // Twilight Hatchling
    SPELL_TWILIGHT_BLAST_PERIODIC               = 76192
};

enum ErudaxTexts
{
    SAY_AGGRO                           = 0,
    SAY_ANNOUNCE_SHADOW_GALE            = 1,
    SAY_SHADOW_GALE                     = 2,
    SAY_FACELESS_CORRUPTORS             = 3,
    SAY_ANNOUNCE_SHIELD_OF_NIGHTMARES   = 4,
    SAY_SLAY                            = 5,
    SAY_DEATH                           = 6
};

enum ErudaxEvents
{
    // Erudax
    EVENT_BINDING_SHADOWS = 1,
    EVENT_ENFEEBLING_BLOW,
    EVENT_SHADOW_GALE,
    EVENT_CAST_SHADOW_GALE,
    EVENT_SUMMON_FACELESS_CORRUPTOR,
    EVENT_SHIELD_OF_NIGHTMARES,

    // Faceless Corruptor
    EVENT_TWILIGHT_CORRUPTION,
    EVENT_UMBRAL_MENDING,
    EVENT_ATTACK_PLAYER,
    EVENT_SIPHON_ESSENCE
};

enum ErudaxActions
{
    ACTION_FINISH_CORRUPTION = 1
};

enum ErudaxMovePoints
{
    POINT_PATH_1 = 1,
    POINT_PATH_2,
    POINT_PATH_3
};

// Both corruptors leave the portal and walk to opposite ends of the egg ledge
Position const FacelessCorruptorPortalPosition = { -631.403f, -828.541f, 236.366f, 3.14159f };

Position const FacelessCorruptorPath1[] =
{
    { -656.2604f, -833.0052f, 234.1771f },
    { -701.7274f, -833.2674f, 232.4126f },
    { -729.4792f, -865.7899f, 232.5132f }
};

Position const FacelessCorruptorPath2[] =
{
    { -660.3993f, -824.5052f, 233.6518f },
    { -699.3420f, -818.5434f, 232.4729f },
    { -728.7292f, -791.1129f, 232.4201f }
};

struct boss_erudax : public BossAI
{
    boss_erudax(Creature* creature) : BossAI(creature, BOSS_ERUDAX) { }

    void Reset() override
    {
        _Reset();
        _shadowGaleStalkerGUID.Clear();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        instance->DoUpdateWorldState(WORLD_STATE_DONT_NEED_TO_BREAK_EGGS, 0);

        events.ScheduleEvent(EVENT_BINDING_SHADOWS, 10s + 500ms);
        events.ScheduleEvent(EVENT_ENFEEBLING_BLOW, 19s);
        events.ScheduleEvent(EVENT_SHADOW_GALE, 26s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_SHADOW_GALE_STALKER:
                // Cast on the next update so the stalker exists client side first
                _shadowGaleStalkerGUID = summon->GetGUID();
                events.ScheduleEvent(EVENT_CAST_SHADOW_GALE, 1ms);
                break;
            case NPC_TWILIGHT_HATCHLING:
                summon->CastSpell(summon, SPELL_TWILIGHT_BLAST_PERIODIC, true);
                break;
            default:
                break;
        }
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        // The blow only repeats when it was interrupted
        if (spellInfo->Id == SPELL_ENFEEBLING_BLOW)
            events.CancelEvent(EVENT_ENFEEBLING_BLOW);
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
                case EVENT_BINDING_SHADOWS:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_BINDING_SHADOWS);
                    events.Repeat(23s);
                    break;
                case EVENT_ENFEEBLING_BLOW:
                    events.Repeat(10s);
                    DoCastVictim(SPELL_ENFEEBLING_BLOW);
                    break;
                case EVENT_SHADOW_GALE:
                    DoCastSelf(SPELL_SHADOW_GALE_TRIGGER);
                    events.ScheduleEvent(EVENT_SUMMON_FACELESS_CORRUPTOR, 18s);
                    events.RescheduleEvent(EVENT_BINDING_SHADOWS, 20s, 22s);
                    events.RescheduleEvent(EVENT_ENFEEBLING_BLOW, 21s);
                    events.Repeat(55s);
                    break;
                case EVENT_CAST_SHADOW_GALE:
                    if (Creature* stalker = ObjectAccessor::GetCreature(*me, _shadowGaleStalkerGUID))
                    {
                        Talk(SAY_SHADOW_GALE);
                        Talk(SAY_ANNOUNCE_SHADOW_GALE);
                        stalker->CastSpell(stalker, SPELL_SHADOW_GALE_TRIGGER_RUN_SPEED_TRIGGER, true);
                        DoCast(stalker, SPELL_SHADOW_GALE);
                    }
                    break;
                case EVENT_SUMMON_FACELESS_CORRUPTOR:
                    Talk(SAY_FACELESS_CORRUPTORS);
                    DoCastSelf(SPELL_SUMMON_FACELESS_CORRUPTOR, true);
                    DoSummon(NPC_FACELESS_CORRUPTOR_2, FacelessCorruptorPortalPosition, 5s);
                    if (IsHeroic())
                        events.ScheduleEvent(EVENT_SHIELD_OF_NIGHTMARES, 19s);
                    break;
                case EVENT_SHIELD_OF_NIGHTMARES:
                    for (ObjectGuid const& guid : summons)
                    {
                        if (guid.GetEntry() != NPC_FACELESS_CORRUPTOR_1 && guid.GetEntry() != NPC_FACELESS_CORRUPTOR_2)
                            continue;

                        if (Creature* corruptor = ObjectAccessor::GetCreature(*me, guid))
                        {
                            if (corruptor->IsAlive())
                            {
                                Talk(SAY_ANNOUNCE_SHIELD_OF_NIGHTMARES, corruptor);
                                DoCastAOE(SPELL_SHIELD_OF_NIGHTMARES);
                                break;
                            }
                        }
                    }
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    ObjectGuid _shadowGaleStalkerGUID;
};

struct npc_erudax_faceless_corruptor : public ScriptedAI
{
    npc_erudax_faceless_corruptor(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetCorpseDelay(5);
        me->GetMotionMaster()->MovePoint(POINT_PATH_1, GetPath()[0], true);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        me->DespawnOrUnsummon();
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_PATH_1:
                me->GetMotionMaster()->MovePoint(POINT_PATH_2, GetPath()[1]);
                break;
            case POINT_PATH_2:
                me->GetMotionMaster()->MovePoint(POINT_PATH_3, GetPath()[2]);
                break;
            case POINT_PATH_3:
                _events.ScheduleEvent(EVENT_TWILIGHT_CORRUPTION, 1s);
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_FINISH_CORRUPTION)
            _events.ScheduleEvent(EVENT_UMBRAL_MENDING, 400ms);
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
                case EVENT_TWILIGHT_CORRUPTION:
                    // Corrupting an egg fails "Don't Need to Break Eggs to Make an Omelet"
                    _instance->DoUpdateWorldState(WORLD_STATE_DONT_NEED_TO_BREAK_EGGS, 1);
                    DoCastAOE(SPELL_TWILIGHT_CORRUPTION);
                    break;
                case EVENT_UMBRAL_MENDING:
                    DoCastAOE(SPELL_UMBRAL_MENDING);
                    _events.ScheduleEvent(EVENT_ATTACK_PLAYER, 3s);
                    _events.ScheduleEvent(EVENT_SIPHON_ESSENCE, 5s);
                    break;
                case EVENT_ATTACK_PLAYER:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Player* player = me->SelectNearestPlayer(100.0f))
                        AttackStart(player);
                    break;
                case EVENT_SIPHON_ESSENCE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_SIPHON_ESSENCE);
                    _events.Repeat(11s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    Position const* GetPath() const
    {
        return me->GetEntry() == NPC_FACELESS_CORRUPTOR_1 ? FacelessCorruptorPath1 : FacelessCorruptorPath2;
    }

    InstanceScript* _instance;
    EventMap _events;
};

// 75656 - Shadow Gale Trigger
class spell_erudax_shadow_gale_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_SHADOW_GALE_STALKER });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        // The controller places the gale's eye somewhere in the room
        GetHitUnit()->CastSpell(GetHitUnit(), SPELL_SUMMON_SHADOW_GALE_STALKER, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_erudax_shadow_gale_trigger::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 75692 - Shadow Gale
class spell_erudax_shadow_gale : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Players standing in the eye of the gale (the stalker, whichever side of the periodic trigger casts this) are safe
        Unit* caster = GetCaster();
        WorldObject* eye = caster;
        if (caster->GetEntry() != NPC_SHADOW_GALE_STALKER)
            eye = caster->FindNearestCreature(NPC_SHADOW_GALE_STALKER, 200.0f);
        if (eye)
            targets.remove_if([eye](WorldObject const* target) { return target->GetExactDist2d(eye) <= 5.0f; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_erudax_shadow_gale::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_erudax_shadow_gale::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 75694 - Shadow Gale
class spell_erudax_shadow_gale_aura : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target) { return target->GetExactDist2d(caster) <= 5.0f; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_erudax_shadow_gale_aura::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 75520 - Twilight Corruption
class spell_erudax_twilight_corruption : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Only the closest egg
        if (targets.size() < 2)
            return;

        targets.sort(Trinity::ObjectDistanceOrderPred(GetCaster(), true));
        targets.resize(1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_erudax_twilight_corruption::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

class spell_erudax_twilight_corruption_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_TWILIGHT_HATCHLING });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        // The corrupted egg hatches and the corruptor turns on the players
        if (Creature* corruptor = Object::ToCreature(GetCaster()))
            if (corruptor->IsAIEnabled())
                corruptor->AI()->DoAction(ACTION_FINISH_CORRUPTION);

        GetTarget()->CastSpell(GetTarget(), SPELL_SUMMON_TWILIGHT_HATCHLING, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_erudax_twilight_corruption_aura::AfterRemove,
            EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_erudax()
{
    RegisterGrimBatolCreatureAI(boss_erudax);
    RegisterGrimBatolCreatureAI(npc_erudax_faceless_corruptor);
    RegisterSpellScript(spell_erudax_shadow_gale_trigger);
    RegisterSpellScript(spell_erudax_shadow_gale);
    RegisterSpellScript(spell_erudax_shadow_gale_aura);
    RegisterSpellAndAuraScriptPair(spell_erudax_twilight_corruption, spell_erudax_twilight_corruption_aura);
}
