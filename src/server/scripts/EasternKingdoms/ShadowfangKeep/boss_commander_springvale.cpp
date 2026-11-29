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
#include "Map.h"
#include "MotionMaster.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"

enum SpringvaleSpells
{
    // Commander Springvale
    SPELL_MALEFIC_STRIKE                    = 93685,
    SPELL_UNHOLY_POWER                      = 93686,
    SPELL_SHIELD_OF_THE_PERFIDIOUS          = 93693,
    SPELL_DESECRATION                       = 93687,
    SPELL_WORD_OF_SHAME                     = 93852,

    // Desecration Stalker
    SPELL_DESECRATION_AURA                  = 93690,
    SPELL_DESECRATION_ARM_AURA              = 67803,

    // Wailing Guardsman
    SPELL_UNHOLY_EMPOWERMENT                = 93844,
    SPELL_SCREAMS_OF_THE_PAST               = 7074,
    SPELL_MORTAL_STRIKE                     = 91801,

    // Tormented Officer
    SPELL_FORSAKEN_ABILITY                  = 7054,
    SPELL_FORSAKEN_ABILITY_DAMAGE           = 7038,
    SPELL_FORSAKEN_ABILITY_ARMOR            = 7039,
    SPELL_FORSAKEN_ABILITY_HEALTH           = 7040,
    SPELL_FORSAKEN_ABILITY_HEAL             = 7041,
    SPELL_FORSAKEN_ABILITY_SPEED            = 7042,
    SPELL_SHIELD_WALL                       = 91463
};

enum SpringvaleTexts
{
    SAY_AGGRO   = 0,
    SAY_ADDS    = 1,
    SAY_SLAY    = 2,
    SAY_DEATH   = 3
};

enum SpringvaleEvents
{
    // Commander Springvale
    EVENT_MALEFIC_STRIKE = 1,
    EVENT_SHIELD_OF_THE_PERFIDIOUS,
    EVENT_DESECRATION,
    EVENT_SUMMON_ADDS,
    EVENT_WORD_OF_SHAME,

    // Wailing Guardsman
    EVENT_UNHOLY_EMPOWERMENT,
    EVENT_SCREAMS_OF_THE_PAST,
    EVENT_MORTAL_STRIKE,

    // Tormented Officer
    EVENT_FORSAKEN_ABILITY
};

enum SpringvaleActions
{
    ACTION_UNHOLY_POWER = 1
};

uint8 constexpr UNHOLY_POWER_MAX_STACKS = 3;

// Heroic additional adds standing next to the Commander
Position const OfficerPos = { -229.681f, 2260.03f, 102.84f, 3.45575f };
Position const GuardsmanPos = { -228.33f, 2254.39f, 102.84f, 3.36848f };

// Heroic reinforcements during the encounter
Position const SpawnPos[] =
{
    { -235.5069f, 2230.76f, 93.70721f, 0.0f }, // Wailing Guardsman
    { -266.2257f, 2270.207f, 96.51828f, 0.0f } // Tormented Officer
};

struct boss_commander_springvale : public BossAI
{
    boss_commander_springvale(Creature* creature) : BossAI(creature, BOSS_COMMANDER_SPRINGVALE), _unholyPowerPending(false) { }

    void Reset() override
    {
        _Reset();
        _unholyPowerPending = false;
        if (IsHeroic())
        {
            DoSummon(NPC_WAILING_GUARDSMAN, GuardsmanPos, 4s, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
            DoSummon(NPC_TORMENTED_OFFICER, OfficerPos, 4s, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        instance->DoUpdateWorldState(WORLD_STATE_TO_THE_GROUND, 0);
        events.ScheduleEvent(EVENT_MALEFIC_STRIKE, 5s);
        events.ScheduleEvent(EVENT_DESECRATION, 9s + 500ms);
        if (IsHeroic())
            events.ScheduleEvent(EVENT_SUMMON_ADDS, 41s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEATH);
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WORD_OF_SHAME);
    }

    void KilledUnit(Unit* target) override
    {
        if (target->IsPlayer())
            Talk(SAY_SLAY);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WORD_OF_SHAME);
        BossAI::EnterEvadeMode(why);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        switch (summon->GetEntry())
        {
            case NPC_TORMENTED_OFFICER:
            case NPC_WAILING_GUARDSMAN:
                if (me->IsEngaged())
                {
                    summon->GetMotionMaster()->MovePoint(0, me->GetPosition(), true);
                    DoZoneInCombat(summon);
                }
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_UNHOLY_POWER || _unholyPowerPending)
            return;

        // Three charges of Unholy Power are consumed by Shield of the Perfidious, or on heroic randomly by Word of Shame
        _unholyPowerPending = true;
        if (IsHeroic() && roll_chance_i(50))
            events.ScheduleEvent(EVENT_WORD_OF_SHAME, 1s);
        else
            events.ScheduleEvent(EVENT_SHIELD_OF_THE_PERFIDIOUS, 1s);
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
                case EVENT_MALEFIC_STRIKE:
                    DoCastVictim(SPELL_MALEFIC_STRIKE);
                    events.Repeat(5s, 6s);
                    break;
                case EVENT_SHIELD_OF_THE_PERFIDIOUS:
                {
                    // The torrent is channeled towards one of the two Shield of the Perfidious Focus spawned in the room
                    std::list<Creature*> foci;
                    me->GetCreatureListWithEntryInGrid(foci, NPC_SHIELD_FOCUS, 50.0f);
                    if (foci.empty())
                    {
                        _unholyPowerPending = false;
                        break;
                    }

                    Creature* focus = Trinity::Containers::SelectRandomContainerElement(foci);
                    me->RemoveAurasDueToSpell(SPELL_UNHOLY_POWER);
                    _unholyPowerPending = false;
                    me->StopMoving();
                    me->SetFacingToObject(focus);
                    DoCast(focus, SPELL_SHIELD_OF_THE_PERFIDIOUS);
                    break;
                }
                case EVENT_DESECRATION:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_DESECRATION);
                    events.Repeat(28s);
                    break;
                case EVENT_SUMMON_ADDS:
                    Talk(SAY_ADDS);
                    DoSummon(NPC_WAILING_GUARDSMAN, SpawnPos[0], 4s, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                    DoSummon(NPC_TORMENTED_OFFICER, SpawnPos[1], 4s, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                    events.Repeat(41s);
                    break;
                case EVENT_WORD_OF_SHAME:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true, true, -int32(SPELL_WORD_OF_SHAME)))
                    {
                        me->RemoveAurasDueToSpell(SPELL_UNHOLY_POWER);
                        _unholyPowerPending = false;
                        DoCast(target, SPELL_WORD_OF_SHAME, true);
                    }
                    else
                        events.ScheduleEvent(EVENT_SHIELD_OF_THE_PERFIDIOUS, 1ms);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool _unholyPowerPending;
};

// 50503 - Desecration Stalker
struct npc_sfk_desecration_stalker : public ScriptedAI
{
    npc_sfk_desecration_stalker(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_DESECRATION_ARM_AURA, true);
        DoCastSelf(SPELL_DESECRATION_AURA, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 50613 - Wailing Guardsman
struct npc_sfk_wailing_guardsman : public ScriptedAI
{
    npc_sfk_wailing_guardsman(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* who) override
    {
        if (Creature* tormentedOfficer = me->FindNearestCreature(NPC_TORMENTED_OFFICER, 20.0f))
            if (tormentedOfficer->IsAIEnabled() && !tormentedOfficer->IsEngaged())
                tormentedOfficer->AI()->AttackStart(who);

        _events.ScheduleEvent(EVENT_MORTAL_STRIKE, 11s);
        _events.ScheduleEvent(EVENT_SCREAMS_OF_THE_PAST, 14s);
        _events.ScheduleEvent(EVENT_UNHOLY_EMPOWERMENT, 28s, 30s);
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
                case EVENT_MORTAL_STRIKE:
                    DoCastVictim(SPELL_MORTAL_STRIKE);
                    _events.Repeat(12s);
                    break;
                case EVENT_SCREAMS_OF_THE_PAST:
                    DoCastAOE(SPELL_SCREAMS_OF_THE_PAST);
                    break;
                case EVENT_UNHOLY_EMPOWERMENT:
                    if (_instance)
                        if (Creature* springvale = _instance->GetCreature(BOSS_COMMANDER_SPRINGVALE))
                            if (springvale->IsAlive())
                                DoCast(springvale, SPELL_UNHOLY_EMPOWERMENT);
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
};

// 50615 - Tormented Officer
struct npc_sfk_tormented_officer : public ScriptedAI
{
    npc_sfk_tormented_officer(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _shielded(false) { }

    void Reset() override
    {
        _events.Reset();
        _shielded = false;
    }

    void JustEngagedWith(Unit* who) override
    {
        if (Creature* wailingGuardsman = me->FindNearestCreature(NPC_WAILING_GUARDSMAN, 20.0f))
            if (wailingGuardsman->IsAIEnabled() && !wailingGuardsman->IsEngaged())
                wailingGuardsman->AI()->AttackStart(who);

        _events.ScheduleEvent(EVENT_UNHOLY_EMPOWERMENT, 28s, 30s);
        _events.ScheduleEvent(EVENT_FORSAKEN_ABILITY, 17s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_shielded && me->HealthBelowPctDamaged(20, damage))
        {
            _shielded = true;
            DoCastSelf(SPELL_SHIELD_WALL);
        }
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
                case EVENT_FORSAKEN_ABILITY:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_FORSAKEN_ABILITY);
                    break;
                case EVENT_UNHOLY_EMPOWERMENT:
                    if (_instance)
                        if (Creature* springvale = _instance->GetCreature(BOSS_COMMANDER_SPRINGVALE))
                            if (springvale->IsAlive())
                                DoCast(springvale, SPELL_UNHOLY_EMPOWERMENT);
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
    bool _shielded;
};

// 7054 - Forsaken Ability
class spell_sfk_forsaken_ability : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_FORSAKEN_ABILITY_DAMAGE,
            SPELL_FORSAKEN_ABILITY_ARMOR,
            SPELL_FORSAKEN_ABILITY_HEALTH,
            SPELL_FORSAKEN_ABILITY_HEAL,
            SPELL_FORSAKEN_ABILITY_SPEED
        });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        static constexpr uint32 Abilities[] =
        {
            SPELL_FORSAKEN_ABILITY_DAMAGE,
            SPELL_FORSAKEN_ABILITY_ARMOR,
            SPELL_FORSAKEN_ABILITY_HEALTH,
            SPELL_FORSAKEN_ABILITY_HEAL,
            SPELL_FORSAKEN_ABILITY_SPEED
        };

        Unit* target = GetTarget();
        target->CastSpell(target, Trinity::Containers::SelectRandomContainerElement(Abilities), CastSpellExtraArgs(aurEff).SetOriginalCaster(GetCasterGUID()));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sfk_forsaken_ability::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 93686 - Unholy Power
class spell_sfk_unholy_power : public SpellScript
{
    void HandleStacks()
    {
        Creature* target = GetHitCreature();
        if (!target || !target->IsAIEnabled())
            return;

        if (Aura* aura = target->GetAura(SPELL_UNHOLY_POWER))
            if (aura->GetStackAmount() >= UNHOLY_POWER_MAX_STACKS)
                target->AI()->DoAction(ACTION_UNHOLY_POWER);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sfk_unholy_power::HandleStacks);
    }
};

// 93844 - Unholy Empowerment
class spell_sfk_unholy_empowerment : public SpellScript
{
    void HandleAchievement()
    {
        // To the Ground!: fails as soon as the Commander is empowered by one of his adds
        Creature* target = GetHitCreature();
        if (!target || target->GetEntry() != NPC_COMMANDER_SPRINGVALE)
            return;

        if (InstanceScript* instance = target->GetInstanceScript())
            if (!instance->instance->GetWorldStateValue(WORLD_STATE_TO_THE_GROUND))
                instance->DoUpdateWorldState(WORLD_STATE_TO_THE_GROUND, 1);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sfk_unholy_empowerment::HandleAchievement);
    }
};

void AddSC_boss_commander_springvale()
{
    RegisterShadowfangKeepCreatureAI(boss_commander_springvale);
    RegisterShadowfangKeepCreatureAI(npc_sfk_desecration_stalker);
    RegisterShadowfangKeepCreatureAI(npc_sfk_wailing_guardsman);
    RegisterShadowfangKeepCreatureAI(npc_sfk_tormented_officer);
    RegisterSpellScript(spell_sfk_forsaken_ability);
    RegisterSpellScript(spell_sfk_unholy_power);
    RegisterSpellScript(spell_sfk_unholy_empowerment);
}
