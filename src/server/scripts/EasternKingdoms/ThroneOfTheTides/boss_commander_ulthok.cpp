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
#include "throne_of_the_tides.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum UlthokTexts
{
    SAY_AGGRO           = 0,
    SAY_WHISPER_AGGRO   = 1,
    SAY_SLAY            = 2,
    SAY_WHISPER_SLAY    = 3,
    SAY_DEATH           = 4,
    SAY_WHISPER_DEATH   = 5
};

enum UlthokSpells
{
    SPELL_ULTHOK_VO_AGGRO       = 94481,
    SPELL_ULTHOK_VO_SLAY        = 94483,
    SPELL_ULTHOK_VO_DEATH       = 94484,
    SPELL_SQUEEZE               = 76026,
    SPELL_SQUEEZE_RIDE_VEHICLE  = 76038,
    SPELL_ENRAGE                = 76100,
    SPELL_CURSE_OF_FATIGUE      = 76094,
    SPELL_DARK_FISSURE          = 76047,

    // Dark Fissure
    SPELL_DARK_FISSURE_AURA     = 76066,
    SPELL_DARK_FISSURE_AURA_HC  = 91371  // Heroic: the fissure keeps growing
};

enum UlthokEvents
{
    EVENT_ROAR_EMOTE = 1,
    EVENT_READY_ULTHOK,
    EVENT_SQUEEZE,
    EVENT_ENRAGE,
    EVENT_CURSE_OF_FATIGUE,
    EVENT_DARK_FISSURE
};

struct boss_commander_ulthok : public BossAI
{
    boss_commander_ulthok(Creature* creature) : BossAI(creature, BOSS_COMMANDER_ULTHOK) { }

    void Reset() override
    {
        _Reset();

        // Commander Ulthok only crashes into his hall after Lady Naz'jar's death
        if (instance->GetBossState(BOSS_LADY_NAZJAR) != DONE)
        {
            me->SetVisible(false);
            me->SetImmuneToAll(true);
            me->SetReactState(REACT_PASSIVE);
        }
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_ULTHOK_ARRIVE || me->IsVisible())
            return;

        me->SetVisible(true);
        events.ScheduleEvent(EVENT_ROAR_EMOTE, 1s);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        DoCastAOE(SPELL_ULTHOK_VO_AGGRO, true);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        events.ScheduleEvent(EVENT_DARK_FISSURE, 7s);
        events.ScheduleEvent(EVENT_SQUEEZE, 13s + 200ms);
        events.ScheduleEvent(EVENT_CURSE_OF_FATIGUE, 13s);
        events.ScheduleEvent(EVENT_ENRAGE, 32s, 33s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (!victim->IsPlayer())
            return;

        Talk(SAY_SLAY);
        DoCastAOE(SPELL_ULTHOK_VO_SLAY, true);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        CleanupEncounter();
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
        DoCastAOE(SPELL_ULTHOK_VO_DEATH, true);
        CleanupEncounter();
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        if (summon->GetEntry() == NPC_DARK_FISSURE)
            summon->CastSpell(summon, IsHeroic() ? SPELL_DARK_FISSURE_AURA_HC : SPELL_DARK_FISSURE_AURA, true);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        Unit* unitTarget = target->ToUnit();
        if (!unitTarget)
            return;

        switch (spellInfo->Id)
        {
            case SPELL_ULTHOK_VO_AGGRO:
                Talk(SAY_WHISPER_AGGRO, unitTarget);
                break;
            case SPELL_ULTHOK_VO_SLAY:
                Talk(SAY_WHISPER_SLAY, unitTarget);
                break;
            case SPELL_ULTHOK_VO_DEATH:
                Talk(SAY_WHISPER_DEATH, unitTarget);
                break;
            case SPELL_SQUEEZE:
                // The squeezed player is held in Ulthok's hand
                unitTarget->CastSpell(me, SPELL_SQUEEZE_RIDE_VEHICLE, true);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
        {
            // Arrival: roar, then become attackable
            events.Update(diff);
            while (uint32 eventId = events.ExecuteEvent())
            {
                if (eventId == EVENT_ROAR_EMOTE)
                {
                    me->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
                    events.ScheduleEvent(EVENT_READY_ULTHOK, 4s);
                }
                else if (eventId == EVENT_READY_ULTHOK)
                {
                    me->SetEmoteState(EMOTE_STATE_READY_UNARMED);
                    me->SetImmuneToAll(false);
                    me->SetReactState(REACT_AGGRESSIVE);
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
                case EVENT_DARK_FISSURE:
                    DoCastSelf(SPELL_DARK_FISSURE);
                    events.Repeat(20s, 23s);
                    break;
                case EVENT_SQUEEZE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, NonTankTargetSelector(me)))
                        DoCast(target, SPELL_SQUEEZE);
                    events.Repeat(20s);
                    break;
                case EVENT_CURSE_OF_FATIGUE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_CURSE_OF_FATIGUE);
                    events.Repeat(18s, 23s);
                    break;
                case EVENT_ENRAGE:
                    DoCastSelf(SPELL_ENRAGE);
                    events.Repeat(32s, 33s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void CleanupEncounter()
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SQUEEZE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CURSE_OF_FATIGUE);
    }
};

// 91371 - Dark Fissure (heroic)
class spell_ulthok_dark_fissure : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // The triggered damage uses a 200 yard radius; scale it down to the fissure, which grows with every tick
        PreventDefaultAction();
        Unit* target = GetTarget();
        target->CastSpell(target, aurEff->GetSpellEffectInfo().TriggerSpell,
            CastSpellExtraArgs(aurEff).SetOriginalCaster(target->GetGUID()).AddSpellMod(SPELLVALUE_RADIUS_MOD, target->GetObjectScale() * 0.03f));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_ulthok_dark_fissure::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

void AddSC_boss_commander_ulthok()
{
    RegisterThroneOfTheTidesCreatureAI(boss_commander_ulthok);
    RegisterSpellScript(spell_ulthok_dark_fissure);
}
