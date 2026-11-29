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
#include "hour_of_twilight.h"
#include "Containers.h"
#include "DynamicObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

enum AsiraSpells
{
    SPELL_MARK_OF_SILENCE               = 102726,
    SPELL_THROW_KNIFE                   = 103597,
    SPELL_CHOKING_SMOKE_BOMB            = 103558,
    SPELL_CHOKING_SMOKE_BOMB_DAMAGE     = 103790,
    SPELL_BLADE_BARRIER                 = 103419,
    SPELL_LESSER_BLADE_BARRIER          = 103562,

    // Rising Fire Totem
    SPELL_RISING_FIRE                   = 103813
};

enum AsiraTexts
{
    SAY_INTRO_1                         = 0,
    SAY_INTRO_2                         = 1,
    SAY_AGGRO                           = 2,
    SAY_SMOKE_BOMB                      = 3,
    SAY_SLAY                            = 4,
    SAY_DEATH                           = 5
};

enum AsiraEvents
{
    // Intro
    EVENT_INTRO_2                       = 1,
    EVENT_JUMP_DOWN,

    // Fight
    EVENT_MARK_OF_SILENCE,
    EVENT_CHOKING_SMOKE_BOMB,
    EVENT_BLADE_BARRIER,
    EVENT_CHECK_PLAYERS
};

enum AsiraMisc
{
    POINT_JUMP_DOWN                     = 1
};

// 54968 - Asira Dawnslayer
struct boss_asira_dawnslayer : public BossAI
{
    boss_asira_dawnslayer(Creature* creature) : BossAI(creature, BOSS_ASIRA_DAWNSLAYER), _revealed(false), _bladeBarrier(false) { }

    void Reset() override
    {
        _Reset();
        _bladeBarrier = false;
        UpdateRevealState();
    }

    void JustAppeared() override
    {
        UpdateRevealState();
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_BOSS_REVEAL || _revealed || instance->GetBossState(BOSS_ASIRA_DAWNSLAYER) == DONE)
            return;

        _revealed = true;
        me->SetVisible(true);
        Talk(SAY_INTRO_1);
        _introEvents.ScheduleEvent(EVENT_INTRO_2, 5s);
        _introEvents.ScheduleEvent(EVENT_JUMP_DOWN, 11s);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != EFFECT_MOTION_TYPE || pointId != POINT_JUMP_DOWN)
            return;

        // She fights down in the canyon from now on
        me->SetHomePosition(me->GetPosition());
        SetAttackable();
        if (Player* player = me->SelectNearestPlayer(100.0f))
            AttackStart(player);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return target->GetEntry() != NPC_THRALL_ASIRA && BossAI::CanAIAttack(target);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_ASIRA))
            thrall->AI()->DoAction(ACTION_THRALL_ENCOUNTER_START);

        events.ScheduleEvent(EVENT_MARK_OF_SILENCE, 1s);
        events.ScheduleEvent(EVENT_CHOKING_SMOKE_BOMB, 10s);
        events.ScheduleEvent(EVENT_CHECK_PLAYERS, 2s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_bladeBarrier || !me->HealthBelowPctDamaged(30, damage))
            return;

        _bladeBarrier = true;
        events.ScheduleEvent(EVENT_BLADE_BARRIER, 500ms);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MARK_OF_SILENCE);
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_ASIRA))
            thrall->AI()->DoAction(ACTION_THRALL_ENCOUNTER_RESET);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MARK_OF_SILENCE);
        if (Creature* thrall = instance->GetCreature(DATA_THRALL_ASIRA))
            thrall->AI()->DoAction(ACTION_THRALL_ENCOUNTER_DONE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
        {
            _introEvents.Update(diff);
            while (uint32 eventId = _introEvents.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_INTRO_2:
                        Talk(SAY_INTRO_2);
                        break;
                    case EVENT_JUMP_DOWN:
                        JumpDown();
                        break;
                    default:
                        break;
                }
            }
        }

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MARK_OF_SILENCE:
                    // Target selection is done by spell_asira_mark_of_silence
                    DoCastAOE(SPELL_MARK_OF_SILENCE);
                    events.Repeat(25s);
                    break;
                case EVENT_CHOKING_SMOKE_BOMB:
                    Talk(SAY_SMOKE_BOMB);
                    DoCastSelf(SPELL_CHOKING_SMOKE_BOMB);
                    events.Repeat(20s);
                    break;
                case EVENT_BLADE_BARRIER:
                    DoCastSelf(SPELL_BLADE_BARRIER);
                    break;
                case EVENT_CHECK_PLAYERS:
                    if (!me->SelectNearestPlayer(100.0f))
                    {
                        EnterEvadeMode(EvadeReason::NoHostiles);
                        return;
                    }
                    events.Repeat(2s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void UpdateRevealState()
    {
        if (_revealed)
        {
            SetAttackable();
            return;
        }

        // Asira waits on the cliffs above the canyon until Thrall arrives
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToPC(true);
        me->SetUninteractible(true);
        if (me->IsInWorld())
            me->SetVisible(false);
    }

    void SetAttackable()
    {
        me->SetUninteractible(false);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void JumpDown()
    {
        Creature* thrall = instance->GetCreature(DATA_THRALL_ASIRA);
        if (!thrall)
        {
            MovementInform(EFFECT_MOTION_TYPE, POINT_JUMP_DOWN);
            return;
        }

        Position const landing = thrall->GetNearPosition(10.0f, thrall->GetRelativeAngle(me));
        me->GetMotionMaster()->MoveJump(landing, 20.0f, 15.0f, POINT_JUMP_DOWN);
    }

    EventMap _introEvents;
    bool _revealed;
    bool _bladeBarrier;
};

// 55474 - Rising Fire Totem
struct npc_asira_rising_fire_totem : public ScriptedAI
{
    npc_asira_rising_fire_totem(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_RISING_FIRE, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 102726 - Mark of Silence
class spell_asira_mark_of_silence : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });

        // Asira marks someone else than the one she is fighting
        if (targets.size() > 1)
            if (Unit* victim = GetCaster()->GetVictim())
                targets.remove(victim);

        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_asira_mark_of_silence::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_asira_mark_of_silence_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_THROW_KNIFE });
    }

    // Casting a spell while marked draws a knife, which hits the first player standing in between
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();

        Unit* caster = GetCaster();
        Unit* marked = GetTarget();
        if (!caster || !caster->IsAlive())
            return;

        std::list<Player*> players;
        caster->GetPlayerListInGrid(players, caster->GetDistance(marked) + 5.0f);
        players.remove_if([caster, marked](Player const* player)
        {
            return player == marked || !player->IsAlive() || !player->IsInBetween(caster, marked, 4.0f);
        });

        Unit* target = marked;
        if (!players.empty())
        {
            players.sort(Trinity::ObjectDistanceOrderPred(caster));
            target = players.front();
        }

        caster->CastSpell(target, SPELL_THROW_KNIFE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_asira_mark_of_silence_aura::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 103558 - Choking Smoke Bomb
class spell_asira_choking_smoke_bomb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CHOKING_SMOKE_BOMB_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        Unit* caster = GetCaster();
        if (!caster)
            return;

        // The smoke hurts and blinds those standing in the cloud
        if (DynamicObject* smoke = caster->GetDynObject(SPELL_CHOKING_SMOKE_BOMB))
            caster->CastSpell(smoke->GetPosition(), SPELL_CHOKING_SMOKE_BOMB_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_asira_choking_smoke_bomb::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 103419 - Blade Barrier
// 103562 - Lesser Blade Barrier
class spell_asira_blade_barrier : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LESSER_BLADE_BARRIER });
    }

    // Every hit below the barrier's strength is absorbed in full, a stronger one breaks it
    void HandleAbsorb(AuraEffect* aurEff, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        PreventDefaultAction();

        if (dmgInfo.GetDamage() <= uint32(aurEff->GetBaseAmount()))
        {
            absorbAmount = dmgInfo.GetDamage();
            dmgInfo.AbsorbDamage(absorbAmount);
            return;
        }

        absorbAmount = 0;
        Unit* target = GetTarget();
        bool const fullBarrier = GetId() == SPELL_BLADE_BARRIER;
        Remove(AURA_REMOVE_BY_ENEMY_SPELL);
        if (fullBarrier)
            target->CastSpell(target, SPELL_LESSER_BLADE_BARRIER, true);
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_asira_blade_barrier::HandleAbsorb, EFFECT_0);
    }
};

void AddSC_boss_asira_dawnslayer()
{
    RegisterHourOfTwilightAI(boss_asira_dawnslayer);
    RegisterHourOfTwilightAI(npc_asira_rising_fire_totem);
    RegisterSpellAndAuraScriptPair(spell_asira_mark_of_silence, spell_asira_mark_of_silence_aura);
    RegisterSpellScript(spell_asira_choking_smoke_bomb);
    RegisterSpellScript(spell_asira_blade_barrier);
}
