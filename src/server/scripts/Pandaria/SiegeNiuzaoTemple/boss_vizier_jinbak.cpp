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
#include "siege_of_niuzao_temple.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"

enum JinbakTexts
{
    SAY_INTRO                       = 0,
    SAY_AGGRO                       = 1,
    SAY_DETONATE                    = 2,
    SAY_KILL                        = 3,
    SAY_DEATH                       = 4
};

enum JinbakSpells
{
    SPELL_SUMMON_GLOBULES           = 119990,
    SPELL_DETONATE_COSMETIC         = 120095,
    SPELL_DETONATE                  = 120001,
    SPELL_DETONATE_DAMAGE           = 120002,
    SPELL_SAP_PUDDLE                = 119939,
    SPELL_GROW                      = 120865
};

enum JinbakEvents
{
    EVENT_SUMMON_GLOBULES           = 1,
    EVENT_DETONATE,

    // Sap Globule
    EVENT_MOVE_TO_PUDDLE
};

enum JinbakMisc
{
    POINT_PUDDLE                    = 1
};

// Radius of an ungrown Sap Puddle; every Grow stack makes it larger
constexpr float SapPuddleBaseRadius = 4.0f;

// 61567 - Vizier Jin'bak
struct boss_vizier_jinbak : public BossAI
{
    boss_vizier_jinbak(Creature* creature) : BossAI(creature, BOSS_VIZIER_JINBAK), _introDone(false) { }

    void Reset() override
    {
        _Reset();
        if (me->IsInWorld())
            PreparePuddle();
    }

    void JustAppeared() override
    {
        PreparePuddle();
    }

    void JustReachedHome() override
    {
        BossAI::JustReachedHome();
        PreparePuddle();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_introDone && who->IsPlayer() && me->IsWithinDistInMap(who, 40.0f))
        {
            _introDone = true;
            Talk(SAY_INTRO);
        }

        BossAI::MoveInLineOfSight(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        me->InterruptNonMeleeSpells(true);
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        events.ScheduleEvent(EVENT_SUMMON_GLOBULES, 15s);
        events.ScheduleEvent(EVENT_DETONATE, 30s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_KILL);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SUMMON_GLOBULES:
                DoCastSelf(SPELL_SUMMON_GLOBULES);
                events.ScheduleEvent(EVENT_SUMMON_GLOBULES, 45s);
                break;
            case EVENT_DETONATE:
                if (Creature* puddle = instance->GetCreature(DATA_SAP_PUDDLE))
                {
                    Talk(SAY_DETONATE);
                    DoCast(puddle, SPELL_DETONATE);
                }
                events.ScheduleEvent(EVENT_DETONATE, 45s);
                break;
            default:
                break;
        }
    }

private:
    // Out of combat the vizier channels his cosmetic Detonate on an ungrown puddle
    void PreparePuddle()
    {
        Creature* puddle = instance->GetCreature(DATA_SAP_PUDDLE);
        if (!puddle || !me->IsAlive())
            return;

        puddle->RemoveAurasDueToSpell(SPELL_GROW);
        DoCast(puddle, SPELL_DETONATE_COSMETIC);
    }

    bool _introDone;
};

// 61613 - Sap Puddle (Jin'bak's)
struct npc_jinbak_sap_puddle : public ScriptedAI
{
    npc_jinbak_sap_puddle(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        if (!me->HasAura(SPELL_SAP_PUDDLE))
            DoCastSelf(SPELL_SAP_PUDDLE, true);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!me->HasAura(SPELL_SAP_PUDDLE))
            DoCastSelf(SPELL_SAP_PUDDLE, true);
    }
};

// 61623 - Sap Globule: crawls into the puddle and makes it grow
struct npc_sap_globule : public ScriptedAI
{
    npc_sap_globule(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _congealed(false) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        me->SetWalk(true);
        _events.ScheduleEvent(EVENT_MOVE_TO_PUDDLE, 1s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_PUDDLE || _congealed)
            return;

        _congealed = true;
        if (Creature* puddle = _instance ? _instance->GetCreature(DATA_SAP_PUDDLE) : nullptr)
            puddle->AddAura(SPELL_GROW, puddle);
        me->DespawnOrUnsummon(100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_MOVE_TO_PUDDLE)
            return;

        if (Creature* puddle = _instance ? _instance->GetCreature(DATA_SAP_PUDDLE) : nullptr)
            me->GetMotionMaster()->MovePoint(POINT_PUDDLE, puddle->GetPosition());
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _congealed;
};

// Only the players actually standing in the puddle are touched; its size follows its Grow stacks
static void FilterPlayersInPuddle(Unit* puddle, std::list<WorldObject*>& targets)
{
    float radius = SapPuddleBaseRadius * puddle->GetObjectScale();
    targets.remove_if([puddle, radius](WorldObject* target)
    {
        return !target->IsPlayer() || !puddle->IsWithinDist2d(target, radius);
    });
}

// 119941 - Sap Residue
class spell_jinbak_sap_residue : public SpellScript
{
    PrepareSpellScript(spell_jinbak_sap_residue);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        FilterPlayersInPuddle(GetCaster(), targets);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_jinbak_sap_residue::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 120070 - Sap Residue: every player touching the puddle soaks up part of it
class spell_jinbak_sap_residue_shrink : public SpellScript
{
    PrepareSpellScript(spell_jinbak_sap_residue_shrink);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        FilterPlayersInPuddle(GetCaster(), targets);
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* puddle = GetCaster();
        if (Aura* grow = puddle->GetAura(SPELL_GROW))
        {
            if (grow->GetStackAmount() > 1)
                grow->ModStackAmount(-1);
            else
                grow->Remove();
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_jinbak_sap_residue_shrink::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_jinbak_sap_residue_shrink::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 120001 - Detonate: every tick the puddle explodes and shrinks back to its base size
class spell_jinbak_detonate : public AuraScript
{
    PrepareAuraScript(spell_jinbak_detonate);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DETONATE_DAMAGE, SPELL_GROW });
    }

    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* puddle = GetTarget();
        puddle->CastSpell(puddle, SPELL_DETONATE_DAMAGE, true);
        puddle->RemoveAurasDueToSpell(SPELL_GROW);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_jinbak_detonate::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

void AddSC_boss_vizier_jinbak()
{
    RegisterSiegeOfNiuzaoTempleCreatureAI(boss_vizier_jinbak);
    RegisterSiegeOfNiuzaoTempleCreatureAI(npc_jinbak_sap_puddle);
    RegisterSiegeOfNiuzaoTempleCreatureAI(npc_sap_globule);
    RegisterSpellScript(spell_jinbak_sap_residue);
    RegisterSpellScript(spell_jinbak_sap_residue_shrink);
    RegisterSpellScript(spell_jinbak_detonate);
}
