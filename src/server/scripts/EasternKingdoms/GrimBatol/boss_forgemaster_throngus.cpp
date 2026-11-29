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
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "VehicleDefines.h"

enum ThrongusSpells
{
    SPELL_MIGHTY_STOMP                              = 74984,
    SPELL_PICK_WEAPON                               = 75000,
    SPELL_PERSONAL_PHALANX                          = 74908,
    SPELL_PERSONAL_PHALANX_SUMMON_FIXATE_TRIGGER    = 74914,
    SPELL_SHIELD_VISUAL                             = 94588,
    SPELL_FIXATE_EFFECT                             = 75071,
    SPELL_FLAMING_SHIELD                            = 90819,
    SPELL_BURNING_DUAL_BLADES                       = 74981,
    SPELL_DISORIENTING_ROAR                         = 74976,
    SPELL_BURNING_FLAMES                            = 90759,
    SPELL_ENCUMBERED                                = 75007,
    SPELL_IMPALING_SLAM                             = 75056,

    // Cave In Stalker
    SPELL_CAVE_IN_VISUAL                            = 74987,
    SPELL_CAVE_IN_PERIODIC                          = 74990
};

enum ThrongusEvents
{
    EVENT_MIGHTY_STOMP = 1,
    EVENT_PICK_WEAPON,
    EVENT_FIXATE_PLAYER,
    EVENT_FIXATE_EFFECT,
    EVENT_FLAMING_SHIELD,
    EVENT_DISORIENTING_ROAR,
    EVENT_IMPALING_SLAM
};

enum ThrongusActions
{
    ACTION_START_PHALANX = 1,
    ACTION_END_PHALANX
};

enum ThrongusWeapons : uint8
{
    WEAPON_PERSONAL_PHALANX = 0,
    WEAPON_DUAL_BLADES      = 1,
    WEAPON_MACE             = 2,
    WEAPON_NONE             = 3
};

// Item entries shown while the weapon aura is active
enum ThrongusWeaponItems
{
    ITEM_THRONGUS_SWORD = 64435,
    ITEM_THRONGUS_MACE  = 49737
};

enum ThrongusTexts
{
    SAY_AGGRO                       = 0,
    SAY_PERSONAL_PHALANX            = 1,
    SAY_MACE                        = 2,
    SAY_DUAL_BLADES                 = 3,
    SAY_ANNOUNCE_PERSONAL_PHALANX   = 4,
    SAY_ANNOUNCE_MACE               = 5,
    SAY_ANNOUNCE_DUAL_BLADES        = 6,
    SAY_ANNOUNCE_IMPALE             = 7,
    SAY_SLAY                        = 8,
    SAY_DEATH                       = 9
};

struct boss_forgemaster_throngus : public BossAI
{
    boss_forgemaster_throngus(Creature* creature) : BossAI(creature, BOSS_FORGEMASTER_THRONGUS), _lastWeapon(WEAPON_NONE) { }

    void Reset() override
    {
        _Reset();
        _lastWeapon = WEAPON_NONE;
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO, who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        events.ScheduleEvent(EVENT_MIGHTY_STOMP, 7s);
        events.ScheduleEvent(EVENT_PICK_WEAPON, 10s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void JustDied(Unit* killer) override
    {
        _JustDied();
        Talk(SAY_DEATH, killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_PICK_WEAPON)
            PickWeapon();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_PHALANX:
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                break;
            case ACTION_END_PHALANX:
                me->SetReactState(REACT_AGGRESSIVE);
                me->RemoveAurasDueToSpell(SPELL_FLAMING_SHIELD);
                events.CancelEvent(EVENT_FIXATE_PLAYER);
                summons.DespawnEntry(NPC_FIXATE_STALKER);
                break;
            default:
                break;
        }
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (apply && passenger)
            Talk(SAY_ANNOUNCE_IMPALE, passenger);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_FIXATE_STALKER:
                events.ScheduleEvent(EVENT_FIXATE_EFFECT, 400ms);
                break;
            case NPC_CAVE_IN_STALKER:
                summon->CastSpell(summon, SPELL_CAVE_IN_VISUAL);
                summon->CastSpell(summon, SPELL_CAVE_IN_PERIODIC, true);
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

        // Behind the shield he keeps turning towards the fixated player while channeling
        bool phalanx = me->HasAura(SPELL_PERSONAL_PHALANX);
        if (me->HasUnitState(UNIT_STATE_CASTING) && !phalanx)
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MIGHTY_STOMP:
                    if (!phalanx)
                        DoCastAOE(SPELL_MIGHTY_STOMP, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                    events.Repeat(49s);
                    break;
                case EVENT_PICK_WEAPON:
                    DoCastSelf(SPELL_PICK_WEAPON);
                    events.Repeat(35s + 500ms);
                    break;
                case EVENT_FIXATE_PLAYER:
                    if (phalanx)
                    {
                        summons.DespawnEntry(NPC_FIXATE_STALKER);
                        DoCastAOE(SPELL_PERSONAL_PHALANX_SUMMON_FIXATE_TRIGGER, true);
                        events.Repeat(8s + 500ms);
                    }
                    break;
                case EVENT_FIXATE_EFFECT:
                    if (Creature* stalker = me->FindNearestCreature(NPC_FIXATE_STALKER, 500.0f, true))
                        DoCast(stalker, SPELL_FIXATE_EFFECT);
                    break;
                case EVENT_FLAMING_SHIELD:
                    DoCastSelf(SPELL_FLAMING_SHIELD, true);
                    break;
                case EVENT_DISORIENTING_ROAR:
                    if (me->HasAura(SPELL_BURNING_DUAL_BLADES))
                    {
                        DoCastAOE(SPELL_DISORIENTING_ROAR, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_AURA_STACK, IsHeroic() ? 3 : 1));
                        events.Repeat(22s);
                    }
                    break;
                case EVENT_IMPALING_SLAM:
                    if (me->HasAura(SPELL_ENCUMBERED))
                    {
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, NonTankTargetSelector(me, true)))
                            DoCast(target, SPELL_IMPALING_SLAM);
                        events.Repeat(15s + 500ms);
                    }
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING) && !phalanx)
                return;
        }
    }

private:
    // Shield, swords or mace, never the same weapon twice in a row
    void PickWeapon()
    {
        std::vector<uint8> weapons;
        for (uint8 weapon : { WEAPON_PERSONAL_PHALANX, WEAPON_DUAL_BLADES, WEAPON_MACE })
            if (weapon != _lastWeapon)
                weapons.push_back(weapon);

        _lastWeapon = Trinity::Containers::SelectRandomContainerElement(weapons);
        switch (_lastWeapon)
        {
            case WEAPON_PERSONAL_PHALANX:
                DoCastSelf(SPELL_PERSONAL_PHALANX, true);
                DoCastSelf(SPELL_SHIELD_VISUAL, true);
                Talk(SAY_PERSONAL_PHALANX);
                Talk(SAY_ANNOUNCE_PERSONAL_PHALANX);
                events.RescheduleEvent(EVENT_FIXATE_PLAYER, 1s);
                if (IsHeroic())
                    events.ScheduleEvent(EVENT_FLAMING_SHIELD, 3s);
                break;
            case WEAPON_DUAL_BLADES:
                DoCastSelf(SPELL_BURNING_DUAL_BLADES, true);
                Talk(SAY_DUAL_BLADES);
                Talk(SAY_ANNOUNCE_DUAL_BLADES);
                events.RescheduleEvent(EVENT_DISORIENTING_ROAR, 5s);
                if (IsHeroic())
                    DoCastSelf(SPELL_BURNING_FLAMES, true);
                break;
            case WEAPON_MACE:
                DoCastSelf(SPELL_ENCUMBERED, true);
                Talk(SAY_MACE);
                Talk(SAY_ANNOUNCE_MACE);
                events.RescheduleEvent(EVENT_IMPALING_SLAM, 6s);
                break;
            default:
                break;
        }
    }

    uint8 _lastWeapon;
};

// 74984 - Mighty Stomp
// 74914 - Personal Phalanx
class spell_throngus_force_cast_on_random_target : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex effIndex)
    {
        // The chosen player summons the stalker (cave in, fixate) at his own position
        PreventHitDefaultEffect(effIndex);
        GetHitUnit()->CastSpell(GetHitUnit(), GetEffectInfo(effIndex).TriggerSpell, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_throngus_force_cast_on_random_target::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_throngus_force_cast_on_random_target::HandleHit, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

// 74908 - Personal Phalanx
class spell_throngus_personal_phalanx : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* throngus = GetTarget()->ToCreature())
            if (throngus->IsAIEnabled())
                throngus->AI()->DoAction(ACTION_START_PHALANX);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* throngus = GetTarget()->ToCreature())
            if (throngus->IsAIEnabled())
                throngus->AI()->DoAction(ACTION_END_PHALANX);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_throngus_personal_phalanx::AfterApply, EFFECT_2, SPELL_AURA_MOD_PACIFY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_throngus_personal_phalanx::AfterRemove, EFFECT_2, SPELL_AURA_MOD_PACIFY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 74981 - Dual Blades
class spell_throngus_burning_dual_blades : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->SetCanDualWield(true);
        target->SetVirtualItem(0, ITEM_THRONGUS_SWORD);
        target->SetVirtualItem(1, ITEM_THRONGUS_SWORD);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->SetCanDualWield(false);
        target->SetVirtualItem(0, 0);
        target->SetVirtualItem(1, 0);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_throngus_burning_dual_blades::AfterApply, EFFECT_0, SPELL_AURA_MOD_HIT_CHANCE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_throngus_burning_dual_blades::AfterRemove, EFFECT_0, SPELL_AURA_MOD_HIT_CHANCE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 74976 - Disorienting Roar
class spell_throngus_disorienting_roar : public AuraScript
{
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        // Every action the player takes sheds one stack
        GetAura()->ModStackAmount(-1);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_throngus_disorienting_roar::HandleProc, EFFECT_0, SPELL_AURA_MOD_SPEED_SLOW_ALL);
    }
};

// 75007 - Encumbered
class spell_throngus_encumbered : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->SetVirtualItem(0, ITEM_THRONGUS_MACE);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->SetVirtualItem(0, 0);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_throngus_encumbered::AfterApply, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_throngus_encumbered::AfterRemove, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 75056 - Impaling Slam
class spell_throngus_impaling_slam : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // The impaled player is carried on Throngus' mace (the serverside ride spell of effect 1 is not in the client data)
        if (Unit* caster = GetCaster())
            GetTarget()->CastSpell(caster, VEHICLE_SPELL_RIDE_HARDCODED, true);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTarget()->GetVehicleBase())
            GetTarget()->ExitVehicle();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_throngus_impaling_slam::AfterApply, EFFECT_2, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_throngus_impaling_slam::AfterRemove, EFFECT_2, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_forgemaster_throngus()
{
    RegisterGrimBatolCreatureAI(boss_forgemaster_throngus);
    RegisterSpellScript(spell_throngus_force_cast_on_random_target);
    RegisterSpellScript(spell_throngus_personal_phalanx);
    RegisterSpellScript(spell_throngus_burning_dual_blades);
    RegisterSpellScript(spell_throngus_disorienting_roar);
    RegisterSpellScript(spell_throngus_encumbered);
    RegisterSpellScript(spell_throngus_impaling_slam);
}
