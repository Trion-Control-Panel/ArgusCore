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
#include "shadowfang_keep.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

enum SilverlaineTexts
{
    SAY_AGGRO   = 0,
    SAY_DEATH   = 1,
    SAY_SLAY    = 2
};

enum SilverlaineEvents
{
    // Baron Silverlaine
    EVENT_VEIL_OF_SHADOW = 1,
    EVENT_CURSED_VEIL,
    EVENT_SUMMON_WORGEN_SPIRIT,

    // Odo the Blindwatcher
    EVENT_HOWLING_RAGE,
    EVENT_BLINDING_SHADOWS,

    // Wolf Master Nandos
    EVENT_CLAW,

    // Razorclaw the Butcher
    EVENT_SPECTRAL_RUSH,

    // Rethilgore
    EVENT_SOUL_DRAIN
};

enum SilverlaineActions
{
    ACTION_DESPAWN = 0
};

enum SilverlaineSpells
{
    SPELL_VEIL_OF_SHADOWS                               = 23224,
    SPELL_CURSED_VEIL                                   = 93956,
    SPELL_SUMMON_WORGEN_SPIRIT                          = 93857,

    SPELL_SUMMON_SPIRIT_OF_WOLF_MASTER_NANDOS_DUMMY     = 93896,
    SPELL_SUMMON_SPIRIT_OF_WOLF_MASTER_NANDOS_SUMMON    = 93899,
    SPELL_SUMMON_SPIRIT_OF_ODO_THE_BLINDWATCHER_DUMMY   = 93859,
    SPELL_SUMMON_SPIRIT_OF_ODO_THE_BLINDWATCHER_SUMMON  = 93864,
    SPELL_SUMMON_SPIRIT_OF_RAZORCLAW_THE_BUTCHER_DUMMY  = 93921,
    SPELL_SUMMON_SPIRIT_OF_RAZORCLAW_THE_BUTCHER_SUMMON = 93924,
    SPELL_SUMMON_SPIRIT_OF_RETHILGORE_DUMMY             = 93925,
    SPELL_SUMMON_SPIRIT_OF_RETHILGORE_SUMMON            = 93927,

    // Odo the Blindwatcher
    SPELL_HOWLING_RAGE                                  = 93931,
    SPELL_BLINDING_SHADOWS                              = 93952,

    // Wolf Master Nandos
    SPELL_CLAW                                          = 93861,
    SPELL_SUMMON_LUPINE_SPECTRE                         = 94199,

    // Razorclaw the Butcher
    SPELL_SPECTRAL_RUSH                                 = 93914,

    // Rethilgore
    SPELL_SOUL_DRAIN                                    = 93863
};

struct boss_baron_silverlaine : public BossAI
{
    boss_baron_silverlaine(Creature* creature) : BossAI(creature, BOSS_BARON_SILVERLAINE), _summonedSpiritCounter(0) { }

    void Reset() override
    {
        _Reset();
        _summonedSpiritCounter = 0;

        // Two (normal) or three (heroic) of the four worgen spirits are called during one attempt, in random order
        _worgenSummonSpells =
        {
            SPELL_SUMMON_SPIRIT_OF_WOLF_MASTER_NANDOS_DUMMY,
            SPELL_SUMMON_SPIRIT_OF_ODO_THE_BLINDWATCHER_DUMMY,
            SPELL_SUMMON_SPIRIT_OF_RAZORCLAW_THE_BUTCHER_DUMMY,
            SPELL_SUMMON_SPIRIT_OF_RETHILGORE_DUMMY
        };
        Trinity::Containers::RandomShuffle(_worgenSummonSpells);
        _worgenSummonSpells.resize(IsHeroic() ? 3 : 2);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);

        if (IsHeroic())
            events.ScheduleEvent(EVENT_CURSED_VEIL, 5s);
        else
            events.ScheduleEvent(EVENT_VEIL_OF_SHADOW, 5s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        DespawnWorgenSpirits();
        _JustDied();
    }

    void KilledUnit(Unit* target) override
    {
        if (target->IsPlayer())
            Talk(SAY_SLAY);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        DespawnWorgenSpirits();
        BossAI::EnterEvadeMode(why);
    }

    void DespawnWorgenSpirits()
    {
        for (uint32 entry : { NPC_WOLF_MASTER_NANDOS, NPC_ODO_THE_BLINDWATCHER, NPC_RAZORCLAW_THE_BUTCHER, NPC_RETHILGORE })
        {
            EntryCheckPredicate pred(entry);
            summons.DoAction(ACTION_DESPAWN, pred);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        switch (summon->GetEntry())
        {
            case NPC_WORGEN_SPIRIT_ODO:
                summon->CastSpell(summon, SPELL_SUMMON_SPIRIT_OF_ODO_THE_BLINDWATCHER_SUMMON);
                break;
            case NPC_WORGEN_SPIRIT_RAZORCLAW:
                summon->CastSpell(summon, SPELL_SUMMON_SPIRIT_OF_RAZORCLAW_THE_BUTCHER_SUMMON);
                break;
            case NPC_WORGEN_SPIRIT_NANDOS:
                summon->CastSpell(summon, SPELL_SUMMON_SPIRIT_OF_WOLF_MASTER_NANDOS_SUMMON);
                break;
            case NPC_WORGEN_SPIRIT_RETHILGORE:
                summon->CastSpell(summon, SPELL_SUMMON_SPIRIT_OF_RETHILGORE_SUMMON);
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        static constexpr uint8 HeroicThresholds[] = { 90, 60, 30 };
        static constexpr uint8 NormalThresholds[] = { 75, 35 };

        uint8 const* thresholds = IsHeroic() ? HeroicThresholds : NormalThresholds;
        uint8 thresholdCount = IsHeroic() ? 3 : 2;

        if (_summonedSpiritCounter >= thresholdCount)
            return;

        if (me->HealthBelowPctDamaged(thresholds[_summonedSpiritCounter], damage))
        {
            ++_summonedSpiritCounter;
            events.ScheduleEvent(EVENT_SUMMON_WORGEN_SPIRIT, 1ms);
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
                case EVENT_VEIL_OF_SHADOW:
                    DoCastVictim(SPELL_VEIL_OF_SHADOWS);
                    events.Repeat(17s);
                    break;
                case EVENT_CURSED_VEIL:
                    DoCastAOE(SPELL_CURSED_VEIL);
                    events.Repeat(27s);
                    break;
                case EVENT_SUMMON_WORGEN_SPIRIT:
                {
                    if (_worgenSummonSpells.empty())
                        break;

                    int32 bp0 = int32(_worgenSummonSpells.front());
                    _worgenSummonSpells.erase(_worgenSummonSpells.begin());
                    DoCastAOE(SPELL_SUMMON_WORGEN_SPIRIT, CastSpellExtraArgs().AddSpellBP0(bp0));
                    break;
                }
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    std::vector<uint32> _worgenSummonSpells;
    uint8 _summonedSpiritCounter;
};

// 50851 - Wolf Master Nandos, 50857 - Odo the Blindwatcher, 50869 - Razorclaw the Butcher, 50834 - Rethilgore
struct npc_sfk_worgen_spirit : public ScriptedAI
{
    npc_sfk_worgen_spirit(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(me) { }

    void JustAppeared() override
    {
        if (!_instance)
            return;

        // Summoned by the spirit marker, not by the Baron himself: hand ourselves over so the Baron despawns us on wipe
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        if (Creature* silverlaine = _instance->GetCreature(BOSS_BARON_SILVERLAINE))
            if (silverlaine->IsAIEnabled())
                silverlaine->AI()->JustSummoned(me);

        DoZoneInCombat();

        switch (me->GetEntry())
        {
            case NPC_WOLF_MASTER_NANDOS:
                for (uint8 i = 0; i < 3; ++i)
                    DoCastSelf(SPELL_SUMMON_LUPINE_SPECTRE, true);
                _events.ScheduleEvent(EVENT_CLAW, 7s);
                break;
            case NPC_ODO_THE_BLINDWATCHER:
                _events.ScheduleEvent(EVENT_HOWLING_RAGE, 5s);
                _events.ScheduleEvent(EVENT_BLINDING_SHADOWS, 5s);
                break;
            case NPC_RAZORCLAW_THE_BUTCHER:
                _events.ScheduleEvent(EVENT_SPECTRAL_RUSH, 4s);
                break;
            case NPC_RETHILGORE:
                _events.ScheduleEvent(EVENT_SOUL_DRAIN, 8s);
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _summons.DespawnAll();
        me->DespawnOrUnsummon(5s);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        if (me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_DESPAWN)
            return;

        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _summons.DespawnAll();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CLAW:
                    DoCastVictim(SPELL_CLAW);
                    _events.Repeat(6s, 7s);
                    break;
                case EVENT_HOWLING_RAGE:
                    DoCastAOE(SPELL_HOWLING_RAGE);
                    _events.Repeat(11s);
                    break;
                case EVENT_BLINDING_SHADOWS:
                    DoCastVictim(SPELL_BLINDING_SHADOWS);
                    _events.Repeat(14s);
                    break;
                case EVENT_SPECTRAL_RUSH:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true, false))
                        DoCast(target, SPELL_SPECTRAL_RUSH);
                    else
                        DoCastVictim(SPELL_SPECTRAL_RUSH);
                    _events.Repeat(11s);
                    break;
                case EVENT_SOUL_DRAIN:
                    DoCastVictim(SPELL_SOUL_DRAIN);
                    _events.Repeat(13s);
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
};

// 93857 - Summon Worgen Spirit
class spell_sfk_summon_worgen_spirit : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        // EffectBasePoints carries the spirit summoning spell, chosen by the Baron through BP0
        GetCaster()->CastSpell(GetCaster(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sfk_summon_worgen_spirit::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

void AddSC_boss_baron_silverlaine()
{
    RegisterShadowfangKeepCreatureAI(boss_baron_silverlaine);
    RegisterShadowfangKeepCreatureAI(npc_sfk_worgen_spirit);
    RegisterSpellScript(spell_sfk_summon_worgen_spirit);
}
