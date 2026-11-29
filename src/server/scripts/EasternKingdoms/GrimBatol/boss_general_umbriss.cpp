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
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum UmbrissSpells
{
    // General Umbriss
    SPELL_BLEEDING_WOUND                = 74846,
    SPELL_BLITZ_SUMMON_TRIGGER          = 74668,
    SPELL_BLITZ                         = 74670,
    SPELL_GROUND_SIEGE_SUMMON_TRIGGER   = 74640,
    SPELL_GROUND_SIEGE                  = 74634,
    SPELL_FRENZY                        = 74853,
    SPELL_ENGULFING_FLAMES              = 74040, // Battered Red Drake bombardment, must not hurt the boss

    // Troggs
    SPELL_CLAW_PUNCTURE                 = 76507,
    SPELL_MODGUDS_MALADY                = 74837,
    SPELL_MODGUDS_MALICE                = 74699,
    SPELL_MODGUDS_MALICE_SPREAD         = 90170
};

enum UmbrissEvents
{
    // General Umbriss
    EVENT_BLEEDING_WOUND = 1,
    EVENT_BLITZ,
    EVENT_GROUND_SIEGE,
    EVENT_SUMMON_SKARDYN,

    // Skardyn
    EVENT_ATTACK_PLAYER,
    EVENT_CLAW_PUNCTURE
};

enum UmbrissTexts
{
    SAY_BOMBARDMENT             = 0,
    SAY_AGGRO                   = 1,
    SAY_SUMMON_SKARDYN          = 2,
    SAY_SLAY                    = 3,
    SAY_ANNOUNCE_BLITZ          = 4,
    SAY_ANNOUNCE_GROUND_SIEGE   = 5,
    SAY_ANNOUNCE_FRENZY         = 6
};

enum UmbrissMovePoints
{
    POINT_SKARDYN_SUMMON = 1
};

Position const MalignantTroggSummonPosition = { -705.4689f, -485.3758f, 281.0951f, 1.265874f };
Position const MalignantTroggMovePosition   = { -691.993f, -456.1111f, 268.7674f };

Position const TroggDwellerSummonPositions[3] =
{
    { -723.0738f, -488.2023f, 292.2519f, 1.432476f  },
    { -749.5168f, -469.0633f, 309.0818f, 0.5629198f },
    { -697.3342f, -486.9066f, 281.0173f, 1.33856f   }
};

Position const TroggDwellerMovePositions[3] =
{
    { -718.5313f, -443.1129f, 268.7674f },
    { -729.0295f, -443.5573f, 268.7674f },
    { -693.0521f, -458.2517f, 268.7674f }
};

struct boss_general_umbriss : public BossAI
{
    boss_general_umbriss(Creature* creature) : BossAI(creature, BOSS_GENERAL_UMBRISS), _frenzyCasted(false) { }

    void Reset() override
    {
        _Reset();
        _frenzyCasted = false;
        me->ApplySpellImmune(0, IMMUNITY_ID, SPELL_ENGULFING_FLAMES, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        events.ScheduleEvent(EVENT_SUMMON_SKARDYN, 6s);
        events.ScheduleEvent(EVENT_BLEEDING_WOUND, 11s);
        events.ScheduleEvent(EVENT_BLITZ, 16s);
        events.ScheduleEvent(EVENT_GROUND_SIEGE, 25s + 500ms);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_BLITZ_STALKER:
                me->StopMoving();
                me->SetFacingToObject(summon);
                DoCast(summon, SPELL_BLITZ);
                break;
            case NPC_GROUND_SIEGE_STALKER:
                me->SetFacingToObject(summon);
                DoCast(summon, SPELL_GROUND_SIEGE);
                Talk(SAY_ANNOUNCE_GROUND_SIEGE);
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_frenzyCasted && me->HealthBelowPctDamaged(30, damage))
        {
            _frenzyCasted = true;
            DoCastSelf(SPELL_FRENZY, true);
            Talk(SAY_ANNOUNCE_FRENZY);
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
                case EVENT_BLEEDING_WOUND:
                    DoCastVictim(SPELL_BLEEDING_WOUND);
                    events.Repeat(10s + 500ms);
                    break;
                case EVENT_BLITZ:
                    DoCastAOE(SPELL_BLITZ_SUMMON_TRIGGER, true);
                    events.Repeat(23s);
                    break;
                case EVENT_GROUND_SIEGE:
                    DoCastAOE(SPELL_GROUND_SIEGE_SUMMON_TRIGGER, true);
                    events.Repeat(23s);
                    break;
                case EVENT_SUMMON_SKARDYN:
                    // One Malignant Trogg and three Trogg Dwellers, only when the previous wave is dead
                    summons.RemoveNotExisting();
                    if (!summons.HasEntry(NPC_MALIGNANT_TROGG) && !summons.HasEntry(NPC_TROGG_DWELLER))
                    {
                        Talk(SAY_SUMMON_SKARDYN);
                        if (Creature* malignantTrogg = DoSummon(NPC_MALIGNANT_TROGG, MalignantTroggSummonPosition, 5s))
                            malignantTrogg->GetMotionMaster()->MovePoint(POINT_SKARDYN_SUMMON, MalignantTroggMovePosition, false);
                        for (uint8 i = 0; i < 3; ++i)
                            if (Creature* troggDweller = DoSummon(NPC_TROGG_DWELLER, TroggDwellerSummonPositions[i], 5s))
                                troggDweller->GetMotionMaster()->MovePoint(POINT_SKARDYN_SUMMON, TroggDwellerMovePositions[i], false);
                    }
                    events.Repeat(23s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool _frenzyCasted;
};

// Malignant Trogg and Trogg Dweller
struct npc_umbriss_skardyn : public ScriptedAI
{
    npc_umbriss_skardyn(Creature* creature) : ScriptedAI(creature), _infected(false) { }

    void JustAppeared() override
    {
        // The Malignant Trogg carries Modgud's Malice from the start
        if (me->GetEntry() == NPC_MALIGNANT_TROGG)
            DoCastSelf(SPELL_MODGUDS_MALICE, true);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_SKARDYN_SUMMON)
            _events.ScheduleEvent(EVENT_ATTACK_PLAYER, 1ms);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_MODGUDS_MALICE)
            _infected = true;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CLAW_PUNCTURE, 6s, 7s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        // An infected trogg bursts and passes the malice on to General Umbriss and the other troggs
        if (_infected || me->HasAura(SPELL_MODGUDS_MALICE))
        {
            DoCastAOE(SPELL_MODGUDS_MALADY, true);
            DoCastAOE(SPELL_MODGUDS_MALICE_SPREAD, true);
        }
        me->DespawnOrUnsummon(5s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->IsEngaged() && !UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ATTACK_PLAYER:
                    if (Player* player = me->SelectNearestPlayer(100.0f))
                        AttackStart(player);
                    break;
                case EVENT_CLAW_PUNCTURE:
                    DoCastVictim(SPELL_CLAW_PUNCTURE);
                    _events.Repeat(6s, 7s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _infected;
};

// 74668 - Blitz Summon Trigger
class spell_umbriss_summon_blitz_trigger : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleSummon(SpellEffIndex effIndex)
    {
        // The chosen player places the Blitz Stalker under himself
        PreventHitDefaultEffect(effIndex);
        Unit* target = GetHitUnit();
        target->CastSpell(target, GetEffectInfo(effIndex).TriggerSpell, true);
        if (Creature* umbriss = GetCaster()->ToCreature())
            if (umbriss->IsAIEnabled())
                umbriss->AI()->Talk(SAY_ANNOUNCE_BLITZ, target);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_umbriss_summon_blitz_trigger::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_umbriss_summon_blitz_trigger::HandleSummon, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

// 74640 - Ground Siege Summon Trigger
class spell_umbriss_summon_ground_siege_trigger : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleSummon(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        GetHitUnit()->CastSpell(GetHitUnit(), GetEffectInfo(effIndex).TriggerSpell, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_umbriss_summon_ground_siege_trigger::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_umbriss_summon_ground_siege_trigger::HandleSummon, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

// 74846 - Bleeding Wound
class spell_umbriss_bleeding_wound : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // The wound closes once the target is healed to 90%
        if (GetTarget()->GetHealthPct() >= 90.0f)
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_umbriss_bleeding_wound::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

void AddSC_boss_general_umbriss()
{
    RegisterGrimBatolCreatureAI(boss_general_umbriss);
    RegisterGrimBatolCreatureAI(npc_umbriss_skardyn);
    RegisterSpellScript(spell_umbriss_summon_blitz_trigger);
    RegisterSpellScript(spell_umbriss_summon_ground_siege_trigger);
    RegisterSpellScript(spell_umbriss_bleeding_wound);
}
