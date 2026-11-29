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
#include "blackrock_caverns.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"

enum Text
{
    YELL_AGGRO                          = 0,
    YELL_KILL                           = 1,
    YELL_QUICKSILVER_ARMOR              = 2,
    YELL_DEATH                          = 3,
    EMOTE_QUICKSILVER_ARMOR             = 4
};

enum Spells
{
    SPELL_QUICKSILVER_ARMOR                         = 75854,
    SPELL_QUICKSILVER_ARMOR_DAMAGE_REDUCTION        = 75842,
    SPELL_SUPERHEATED_QUICKSILVER_ARMOR_PROC_AURA   = 76015,
    SPELL_SUPERHEATED_QUICKSILVER_ARMOR             = 75846,
    SPELL_HEAT_WAVE                                 = 75851,
    SPELL_CLEAVE                                    = 15284,
    SPELL_BOUND_FLAMES                              = 93499,
    SPELL_LAVA_SPOUT                                = 76007,
    SPELL_TRANSFORM                                 = 93750
};

enum Events
{
    EVENT_CLEAVE                        = 1,
    EVENT_ADD_ATTACK                    = 2
};

enum Misc
{
    ACTION_ANNOUNCE_SUPERHEATED_ARMOR   = 0
};

// The invisible stalker standing in the lava fountain in the middle of the room
Position const InvisibleStalkerLavaFountainPos = { 237.2951f, 784.7761f, 95.99241f };

struct boss_karsh_steelbender : public BossAI
{
    boss_karsh_steelbender(Creature* creature) : BossAI(creature, DATA_KARSH_STEELBENDER) { }

    void Reset() override
    {
        _Reset();
        DoCastSelf(SPELL_QUICKSILVER_ARMOR, true);
        DoCastSelf(SPELL_QUICKSILVER_ARMOR_DAMAGE_REDUCTION, true);
        DoCastSelf(SPELL_SUPERHEATED_QUICKSILVER_ARMOR_PROC_AURA, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(YELL_AGGRO);
        events.ScheduleEvent(EVENT_CLEAVE, 10s, 12s);
    }

    void KilledUnit(Unit* who) override
    {
        if (who->GetTypeId() == TYPEID_PLAYER)
            Talk(YELL_KILL);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        Talk(YELL_DEATH);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        // Bound Flames rise from the lava and only attack two seconds later
        if (summon->GetEntry() == NPC_BOUND_FLAMES)
        {
            summon->SetCorpseDelay(6);
            summon->SetReactState(REACT_PASSIVE);
            _pendingAdds.push_back(summon->GetGUID());
            events.ScheduleEvent(EVENT_ADD_ATTACK, 2s);
        }
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_ANNOUNCE_SUPERHEATED_ARMOR)
        {
            Talk(YELL_QUICKSILVER_ARMOR);
            Talk(EMOTE_QUICKSILVER_ARMOR);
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
                case EVENT_CLEAVE:
                    DoCastVictim(SPELL_CLEAVE);
                    events.Repeat(10s, 12s);
                    break;
                case EVENT_ADD_ATTACK:
                    for (ObjectGuid const& guid : _pendingAdds)
                    {
                        if (Creature* add = ObjectAccessor::GetCreature(*me, guid))
                        {
                            add->SetReactState(REACT_AGGRESSIVE);
                            if (add->IsAIEnabled())
                                add->AI()->DoZoneInCombat();
                        }
                    }
                    _pendingAdds.clear();
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    GuidVector _pendingAdds;
};

// 75854 - Quicksilver Armor: standing in the lava fountain superheats Karsh's armor
class spell_karsh_quicksilver_armor : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_QUICKSILVER_ARMOR_DAMAGE_REDUCTION, SPELL_SUPERHEATED_QUICKSILVER_ARMOR, SPELL_TRANSFORM });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (!target->IsInCombat())
            return;

        if (Creature* stalker = target->FindNearestCreature(NPC_INVISIBLE_STALKER, 5.0f - target->GetCombatReach(), true))
        {
            if (stalker->GetExactDist2d(InvisibleStalkerLavaFountainPos) < 1.0f)
            {
                target->RemoveAurasDueToSpell(SPELL_QUICKSILVER_ARMOR_DAMAGE_REDUCTION);
                target->CastSpell(target, SPELL_TRANSFORM, true);
                target->CastSpell(target, SPELL_SUPERHEATED_QUICKSILVER_ARMOR, true);
            }
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_karsh_quicksilver_armor::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 75846 - Superheated Quicksilver Armor: every stack makes the Heat Wave pulse stronger
class spell_karsh_superheated_quicksilver_armor : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HEAT_WAVE });
    }

    void HandleHeatWave()
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        if (Aura* superheatedArmor = target->GetAura(SPELL_SUPERHEATED_QUICKSILVER_ARMOR))
        {
            SpellInfo const* heatWave = sSpellMgr->AssertSpellInfo(SPELL_HEAT_WAVE, target->GetMap()->GetDifficultyID());
            int32 bp = heatWave->GetEffect(EFFECT_0).CalcValue(target) * superheatedArmor->GetStackAmount();
            target->CastSpell(target, SPELL_HEAT_WAVE, CastSpellExtraArgs(true).AddSpellBP0(bp));
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_karsh_superheated_quicksilver_armor::HandleHeatWave);
    }
};

class spell_karsh_superheated_quicksilver_armor_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_QUICKSILVER_ARMOR_DAMAGE_REDUCTION, SPELL_LAVA_SPOUT, SPELL_BOUND_FLAMES, SPELL_TRANSFORM });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* creature = GetTarget()->ToCreature())
            if (creature->IsAIEnabled())
                creature->AI()->DoAction(ACTION_ANNOUNCE_SUPERHEATED_ARMOR);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(SPELL_TRANSFORM);
        if (!target->IsAlive() || !target->IsInCombat())
            return;

        target->CastSpell(target, SPELL_QUICKSILVER_ARMOR_DAMAGE_REDUCTION, true);

        // When the armor cools down, lava erupts from the pools around the room
        std::list<Creature*> stalkers;
        target->GetCreatureListWithEntryInGrid(stalkers, NPC_INVISIBLE_STALKER, 100.0f);
        for (Creature* stalker : stalkers)
            stalker->CastSpell(stalker, SPELL_LAVA_SPOUT, true);

        if (target->GetMap()->IsHeroic())
            target->CastSpell(target, SPELL_BOUND_FLAMES, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_karsh_superheated_quicksilver_armor_aura::AfterApply, EFFECT_1, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN,
            AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_karsh_superheated_quicksilver_armor_aura::AfterRemove, EFFECT_1, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 76015 - Superheated Quicksilver Armor: melee hits burn for more with every stack
class spell_karsh_superheated_quicksilver_armor_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUPERHEATED_QUICKSILVER_ARMOR });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetProcTarget() && GetTarget()->HasAura(SPELL_SUPERHEATED_QUICKSILVER_ARMOR);
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();
        Aura* superheatedArmor = target->GetAura(SPELL_SUPERHEATED_QUICKSILVER_ARMOR);
        if (!superheatedArmor)
            return;

        SpellInfo const* burningMetal = sSpellMgr->GetSpellInfo(aurEff->GetSpellEffectInfo().TriggerSpell, target->GetMap()->GetDifficultyID());
        if (!burningMetal)
            return;

        int32 bp = burningMetal->GetEffect(EFFECT_0).CalcValue(target) * superheatedArmor->GetStackAmount();
        target->CastSpell(eventInfo.GetProcTarget(), burningMetal->Id, CastSpellExtraArgs(aurEff).AddSpellBP0(bp));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_karsh_superheated_quicksilver_armor_proc::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_karsh_superheated_quicksilver_armor_proc::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

class achievement_too_hot_to_handle : public AchievementCriteriaScript
{
    public:
        achievement_too_hot_to_handle() : AchievementCriteriaScript("achievement_too_hot_to_handle") { }

        bool OnCheck(Player* /*source*/, Unit* target) override
        {
            if (!target)
                return false;

            Aura const* aura = target->GetAura(SPELL_SUPERHEATED_QUICKSILVER_ARMOR);
            return aura && aura->GetStackAmount() >= 15;
        }
};

void AddSC_boss_karsh_steelbender()
{
    RegisterBlackrockCavernsCreatureAI(boss_karsh_steelbender);
    RegisterSpellScript(spell_karsh_quicksilver_armor);
    RegisterSpellAndAuraScriptPair(spell_karsh_superheated_quicksilver_armor, spell_karsh_superheated_quicksilver_armor_aura);
    RegisterSpellScript(spell_karsh_superheated_quicksilver_armor_proc);
    new achievement_too_hot_to_handle();
}
