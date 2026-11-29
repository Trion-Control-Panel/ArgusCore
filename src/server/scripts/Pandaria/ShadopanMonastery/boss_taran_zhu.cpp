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
#include "shadopan_monastery.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"

enum TaranZhuSpells
{
    SPELL_SHA_CORRUPTION            = 131530,
    SPELL_RISING_HATE               = 107356,
    SPELL_RING_OF_MALICE            = 131521,
    SPELL_SHA_BLAST                 = 114999,
    SPELL_SUMMON_GRIPPING_HATRED    = 115002,

    // Gripping Hatred
    SPELL_POOL_OF_SHADOWS           = 112929,
    SPELL_GRIP_OF_HATE              = 115010,
    SPELL_GRIP_OF_HATE_PULL         = 64431
};

enum TaranZhuEvents
{
    EVENT_RISING_HATE               = 1,
    EVENT_RING_OF_MALICE,
    EVENT_SHA_BLAST,
    EVENT_SUMMON_GRIPPING_HATRED,

    // Gripping Hatred
    EVENT_GRIP_OF_HATE
};

// 56884 - Taran Zhu
struct boss_taran_zhu : public BossAI
{
    boss_taran_zhu(Creature* creature) : BossAI(creature, BOSS_TARAN_ZHU), _defeated(false) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        if (instance->GetBossState(BOSS_TARAN_ZHU) == DONE)
            ApplyDefeatedState();
        else
            DoCastSelf(SPELL_SHA_CORRUPTION, true);
    }

    void Reset() override
    {
        if (_defeated)
            return;

        _Reset();
        if (me->IsInWorld() && !me->HasAura(SPELL_SHA_CORRUPTION))
            DoCastSelf(SPELL_SHA_CORRUPTION, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_RISING_HATE, 25s, 35s);
        events.ScheduleEvent(EVENT_RING_OF_MALICE, 7500ms, 12500ms);
        events.ScheduleEvent(EVENT_SUMMON_GRIPPING_HATRED, 10s, 15s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_defeated)
            return;

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_defeated)
        {
            damage = 0;
            return;
        }

        if (damage < me->GetHealth())
            return;

        // Taran Zhu is not killed: the sha is driven out of him and he yields
        damage = 0;
        events.Reset();
        summons.DespawnAll();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        ApplyDefeatedState();
        instance->SetBossState(BOSS_TARAN_ZHU, DONE);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_RISING_HATE:
                DoCastSelf(SPELL_RISING_HATE);
                events.Repeat(10s, 15s);
                break;
            case EVENT_RING_OF_MALICE:
                DoCastSelf(SPELL_RING_OF_MALICE, true);
                // Sha Blast is only used while the Ring of Malice is up
                events.RescheduleEvent(EVENT_SHA_BLAST, 2s, 4s);
                events.Repeat(27500ms, 32500ms);
                break;
            case EVENT_SHA_BLAST:
                if (!me->HasAura(SPELL_RING_OF_MALICE))
                    break;
                if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat, 0, 0.0f, true))
                    DoCast(target, SPELL_SHA_BLAST);
                events.Repeat(2500ms, 5s);
                break;
            case EVENT_SUMMON_GRIPPING_HATRED:
                DoCastSelf(SPELL_SUMMON_GRIPPING_HATRED);
                events.Repeat(20s, 30s);
                break;
            default:
                break;
        }
    }

private:
    void ApplyDefeatedState()
    {
        _defeated = true;
        me->InterruptNonMeleeSpells(true);
        me->RemoveAllAuras();
        me->SetFaction(FACTION_FRIENDLY);
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->AttackStop();
        me->CombatStop(true);
        me->SetFullHealth();
    }

    bool _defeated;
};

// 59804 - Gripping Hatred
struct npc_gripping_hatred : public ScriptedAI
{
    npc_gripping_hatred(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        DoCastSelf(SPELL_POOL_OF_SHADOWS, true);
        _events.ScheduleEvent(EVENT_GRIP_OF_HATE, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_GRIP_OF_HATE)
            return;

        // It keeps pulling the players in for as long as it lives
        if (me->HasUnitState(UNIT_STATE_CASTING))
        {
            _events.Repeat(500ms);
            return;
        }

        DoCastAOE(SPELL_GRIP_OF_HATE);
        _events.Repeat(1s);
    }

private:
    EventMap _events;
};

// 107085 - Hatred
class spell_taran_zhu_hate : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HAZE_OF_HATE, SPELL_HAZE_OF_HATE_VISUAL });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // A full Hatred bar (UnitPowerBar 113) clouds the player's mind
        Unit* target = GetTarget();
        int32 maxPower = target->GetMaxPower(POWER_ALTERNATE_POWER);
        if (maxPower <= 0 || target->GetPower(POWER_ALTERNATE_POWER) < maxPower || target->HasAura(SPELL_HAZE_OF_HATE))
            return;

        target->CastSpell(target, SPELL_HAZE_OF_HATE, true);
        target->CastSpell(target, SPELL_HAZE_OF_HATE_VISUAL, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_taran_zhu_hate::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 107200 - Meditate
class spell_taran_zhu_meditation : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // A completed meditation empties the Hatred bar
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        target->SetPower(POWER_ALTERNATE_POWER, 0);
        target->RemoveAurasDueToSpell(SPELL_HAZE_OF_HATE);
        target->RemoveAurasDueToSpell(SPELL_HAZE_OF_HATE_VISUAL);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_taran_zhu_meditation::HandleRemove, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 115010 - Grip of Hate
class spell_taran_zhu_grip_of_hate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GRIP_OF_HATE_PULL });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        // Every player hit leaps to the Gripping Hatred
        if (Unit* caster = GetCaster())
            if (Unit* target = GetHitUnit())
                target->CastSpell(caster, SPELL_GRIP_OF_HATE_PULL, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_taran_zhu_grip_of_hate::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

void AddSC_boss_taran_zhu()
{
    RegisterShadopanMonasteryCreatureAI(boss_taran_zhu);
    RegisterShadopanMonasteryCreatureAI(npc_gripping_hatred);
    RegisterSpellScript(spell_taran_zhu_hate);
    RegisterSpellScript(spell_taran_zhu_meditation);
    RegisterSpellScript(spell_taran_zhu_grip_of_hate);
}
