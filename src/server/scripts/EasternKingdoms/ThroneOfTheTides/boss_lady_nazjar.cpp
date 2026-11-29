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
#include "Containers.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum NazjarTexts
{
    SAY_AGGRO       = 0,
    SAY_SLAY        = 1,
    SAY_SUMMON_ADDS = 2,
    SAY_DEATH       = 3
};

enum NazjarSpells
{
    // Lady Naz'jar
    SPELL_SUMMON_GEYSER             = 75722,
    SPELL_FUNGAL_SPORES             = 76001,
    SPELL_FUNGAL_SPORES_AURA        = 80564,
    SPELL_SHOCK_BLAST               = 76008,
    SPELL_WATERSPOUT_SUMMON_1       = 90495,
    SPELL_WATERSPOUT_SUMMON_2       = 90497,
    SPELL_WATERSPOUT_SHIELD         = 75683,
    SPELL_ACHIEVEMENT_OLD_FAITHFUL  = 94042, // Serverside spell, only used as criteria asset

    // Waterspout
    SPELL_EJECT_ALL_PASSENGERS      = 63109,
    SPELL_WATERSPOUT_TARGETING      = 90444,
    SPELL_WATERSPOUT                = 90440,

    // Geyser
    SPELL_GEYSER_VISUAL             = 75699,
    SPELL_GEYSER_ERUPTION           = 75700,

    // Naz'jar Honor Guard and Tempest Witch
    SPELL_WATER_WINDOW_BREAK_VISUAL = 75808,
    SPELL_WATER_JUMP_VISUAL         = 74048,
    SPELL_ARC_SLASH                 = 75907,
    SPELL_ENRAGE                    = 75998,
    SPELL_CHAIN_LIGHTNING           = 75813,
    SPELL_LIGHTNING_SURGE           = 75992
};

enum NazjarEvents
{
    // Lady Naz'jar
    EVENT_SUMMON_GEYSER = 1,
    EVENT_FUNGAL_SPORES,
    EVENT_SHOCK_BLAST,
    EVENT_REENGAGE,

    // Naz'jar Honor Guard
    EVENT_ARC_SLASH,

    // Naz'jar Tempest Witch
    EVENT_CHAIN_LIGHTNING,
    EVENT_LIGHTNING_SURGE,

    // Both adds
    EVENT_ATTACK
};

Position const LadyNazjarCenterPosition = { 191.5f, 802.7f, 807.6f, 4.414708f };

Position const LadyNazjarAddPositions[] =
{
    { 249.9375f, 802.25f,   828.8116f, 3.147335f },
    { 191.1979f, 745.6007f, 830.6442f, 1.532863f },
    { 191.8733f, 859.5452f, 831.4933f, 4.705678f }
};

Position const LadyNazjarAddJumpPositions[] =
{
    { 208.7847f, 802.2274f, 808.3681f },
    { 191.4826f, 784.6146f, 808.3681f },
    { 191.8229f, 820.0486f, 808.3681f }
};

struct boss_lady_nazjar : public BossAI
{
    boss_lady_nazjar(Creature* creature) : BossAI(creature, BOSS_LADY_NAZJAR), _waterspoutPhaseCount(0), _killedAdds(0), _isInTransition(false) { }

    void Reset() override
    {
        _Reset();
        _waterspoutPhaseCount = 0;
        _killedAdds = 0;
        _isInTransition = false;
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        ScheduleCombatEvents();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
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
        CleanupEncounter();
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_GEYSER:
                summon->CastSpell(summon, SPELL_GEYSER_VISUAL);
                summon->m_Events.AddEventAtOffset([summon]()
                {
                    summon->RemoveAllAuras();
                    summon->CastSpell(summon, SPELL_GEYSER_ERUPTION);
                }, 6s);
                break;
            case NPC_WATERSPOUT:
                // The spout charges a player other than Naz'jar's victim and drags everyone it touches along
                summon->SetReactState(REACT_PASSIVE);
                summon->CastSpell(summon, SPELL_WATERSPOUT, true);
                summon->CastSpell(summon, SPELL_WATERSPOUT_TARGETING);
                summon->m_Events.AddEventAtOffset([summon]()
                {
                    summon->CastSpell(summon, SPELL_EJECT_ALL_PASSENGERS);
                    summon->RemoveAllAuras();
                    summon->DespawnOrUnsummon(5s);
                }, 20s + 500ms);
                break;
            default:
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* killer) override
    {
        if (summon->GetEntry() != NPC_NAZJAR_HONOR_GUARD && summon->GetEntry() != NPC_NAZJAR_TEMPEST_WITCH)
            return;

        // Old Faithful: an add killed by an erupting geyser
        if (killer && killer->GetEntry() == NPC_GEYSER)
            instance->DoUpdateCriteria(CriteriaType::BeSpellTarget, SPELL_ACHIEVEMENT_OLD_FAITHFUL, 0, summon);

        ++_killedAdds;
        if (_killedAdds == 3 && _isInTransition)
            events.RescheduleEvent(EVENT_REENGAGE, 1ms);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // Both add phases have to happen before she can die
        if (damage >= me->GetHealth() && (_waterspoutPhaseCount < 2 || _isInTransition))
            damage = me->GetHealth() - 1;

        if (_isInTransition)
            return;

        if ((_waterspoutPhaseCount == 0 && me->HealthBelowPctDamaged(60, damage))
            || (_waterspoutPhaseCount == 1 && me->HealthBelowPctDamaged(30, damage)))
            StartTransition();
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
                case EVENT_SUMMON_GEYSER:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_SUMMON_GEYSER);
                    events.Repeat(11s, 16s);
                    break;
                case EVENT_FUNGAL_SPORES:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_FUNGAL_SPORES);
                    events.Repeat(13s, 19s);
                    break;
                case EVENT_SHOCK_BLAST:
                    DoCastVictim(SPELL_SHOCK_BLAST);
                    events.Repeat(15s, 16s);
                    break;
                case EVENT_REENGAGE:
                    me->RemoveAurasDueToSpell(SPELL_WATERSPOUT_SHIELD);
                    me->RemoveAurasDueToSpell(SPELL_WATERSPOUT_SUMMON_1);
                    me->RemoveAurasDueToSpell(SPELL_WATERSPOUT_SUMMON_2);
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    _isInTransition = false;
                    ScheduleCombatEvents();
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ScheduleCombatEvents()
    {
        events.ScheduleEvent(EVENT_SUMMON_GEYSER, 11s, 16s);
        events.ScheduleEvent(EVENT_FUNGAL_SPORES, 13s, 19s);
        events.ScheduleEvent(EVENT_SHOCK_BLAST, 13s, 16s);
    }

    void StartTransition()
    {
        _isInTransition = true;
        ++_waterspoutPhaseCount;
        _killedAdds = 0;

        events.Reset();
        me->InterruptNonMeleeSpells(true);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->StopMoving();
        me->NearTeleportTo(LadyNazjarCenterPosition);
        Talk(SAY_SUMMON_ADDS);

        if (IsHeroic())
        {
            DoCastSelf(SPELL_WATERSPOUT_SUMMON_1, true);
            DoCastSelf(SPELL_WATERSPOUT_SUMMON_2, true);
        }
        DoCastSelf(SPELL_WATERSPOUT_SHIELD, true);
        events.ScheduleEvent(EVENT_REENGAGE, 1min + 1s + 500ms);

        // One honor guard and two tempest witches break through the windows
        for (uint8 i = 0; i < 3; ++i)
        {
            Creature* invader = DoSummon(i == 0 ? NPC_NAZJAR_HONOR_GUARD : NPC_NAZJAR_TEMPEST_WITCH, LadyNazjarAddPositions[i], 4s);
            if (!invader)
                continue;

            invader->SetReactState(REACT_PASSIVE);
            invader->SetDisableGravity(true);
            invader->CastSpell(invader, SPELL_WATER_WINDOW_BREAK_VISUAL);
            invader->GetMotionMaster()->MoveJump(LadyNazjarAddJumpPositions[i], 16.0f, 11.0f);
        }
    }

    void CleanupEncounter()
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FUNGAL_SPORES_AURA);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_LIGHTNING_SURGE);
    }

    uint8 _waterspoutPhaseCount;
    uint8 _killedAdds;
    bool _isInTransition;
};

// Shared landing logic of the adds that jump in through the windows
struct npc_nazjar_invader_base : public ScriptedAI
{
    npc_nazjar_invader_base(Creature* creature) : ScriptedAI(creature) { }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != EVENT_JUMP)
            return;

        me->RemoveAurasDueToSpell(SPELL_WATER_JUMP_VISUAL);
        me->SetDisableGravity(false);
        _events.ScheduleEvent(EVENT_ATTACK, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_ATTACK)
        {
            me->SetReactState(REACT_AGGRESSIVE);
            DoZoneInCombat();
        }
    }

protected:
    EventMap _events;
};

struct npc_nazjar_honor_guard : public npc_nazjar_invader_base
{
    npc_nazjar_honor_guard(Creature* creature) : npc_nazjar_invader_base(creature), _enraged(false) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _combatEvents.ScheduleEvent(EVENT_ARC_SLASH, 5s, 6s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_enraged && me->HealthBelowPctDamaged(35, damage))
        {
            _enraged = true;
            DoCastSelf(SPELL_ENRAGE, true);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        npc_nazjar_invader_base::UpdateAI(diff);

        if (!UpdateVictim())
            return;

        _combatEvents.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_combatEvents.ExecuteEvent() == EVENT_ARC_SLASH)
        {
            DoCastAOE(SPELL_ARC_SLASH);
            _combatEvents.Repeat(5s, 6s);
        }
    }

private:
    EventMap _combatEvents;
    bool _enraged;
};

struct npc_nazjar_tempest_witch : public npc_nazjar_invader_base
{
    npc_nazjar_tempest_witch(Creature* creature) : npc_nazjar_invader_base(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _combatEvents.ScheduleEvent(EVENT_CHAIN_LIGHTNING, 1s, 2s);
        _combatEvents.ScheduleEvent(EVENT_LIGHTNING_SURGE, 14s, 16s);
    }

    void UpdateAI(uint32 diff) override
    {
        npc_nazjar_invader_base::UpdateAI(diff);

        if (!UpdateVictim())
            return;

        _combatEvents.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _combatEvents.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHAIN_LIGHTNING:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_CHAIN_LIGHTNING);
                    _combatEvents.Repeat(2s + 500ms);
                    break;
                case EVENT_LIGHTNING_SURGE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_LIGHTNING_SURGE);
                    _combatEvents.Repeat(14s, 16s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _combatEvents;
};

// 90484 - Waterspout
class spell_nazjar_waterspout : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ uint32(spellInfo->GetEffect(EFFECT_0).BasePoints) });
    }

    void HandleScript(SpellEffIndex effIndex)
    {
        // Whoever the spout touches boards it
        if (Unit* caster = GetCaster())
            GetHitUnit()->CastSpell(caster, uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nazjar_waterspout::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 90444 - Waterspout
class spell_nazjar_waterspout_targeting : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } })
            && ValidateSpellInfo({ uint32(spellInfo->GetEffect(EFFECT_0).BasePoints) });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Never Lady Naz'jar's current victim, and only one player
        if (InstanceScript* instance = GetCaster()->GetInstanceScript())
            if (Creature* nazjar = instance->GetCreature(BOSS_LADY_NAZJAR))
                targets.remove_if([nazjar](WorldObject const* obj) { return nazjar->GetVictim() == obj; });

        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleScript(SpellEffIndex effIndex)
    {
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nazjar_waterspout_targeting::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_nazjar_waterspout_targeting::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

void AddSC_boss_lady_nazjar()
{
    RegisterThroneOfTheTidesCreatureAI(boss_lady_nazjar);
    RegisterThroneOfTheTidesCreatureAI(npc_nazjar_honor_guard);
    RegisterThroneOfTheTidesCreatureAI(npc_nazjar_tempest_witch);
    RegisterSpellScript(spell_nazjar_waterspout);
    RegisterSpellScript(spell_nazjar_waterspout_targeting);
}
