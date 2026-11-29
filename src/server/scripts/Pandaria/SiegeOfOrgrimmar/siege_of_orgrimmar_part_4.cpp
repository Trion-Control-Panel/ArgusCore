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

// Siege of Orgrimmar - Downfall trash: the Siegeworks gate, the Klaxxi before the Paragons, the Kor'kron and Y'Shaarj
// trash before Garrosh Hellscream, and the Siegecrafter Blackfuse intro areatrigger

#include "ScriptMgr.h"
#include "siege_of_orgrimmar.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

namespace
{
    enum SOOPart4Creatures
    {
        NPC_SOO_RESONATING_AMBER        = 72966,
        NPC_SOO_HARBINGER_OF_YSHAARJ    = 73452
    };

    enum SOOPart4Spells
    {
        // Gate-Crasher Sav'ah
        SPELL_SAVAH_ENRAGE                  = 61369,
        SPELL_SAVAH_BRUTAL_HEMORRHAGE       = 148375,
        SPELL_SAVAH_PREMEDITATED_SLAUGHTER  = 148391,

        // Grand Master Alchemist Ki'xen
        SPELL_KIXEN_ALCHEMICAL_MASTERY      = 148456,

        // Kor'thik Honor Guard
        SPELL_HONOR_GUARD_PIERCE            = 146556,
        SPELL_FRENZIED_ASSAULT_AOE          = 146531, // dummy on every player: picks the jump target
        SPELL_FRENZIED_ASSAULT_JUMP         = 146527, // triggers 146536 on landing

        // Sra'thik Amber-Master
        SPELL_AMBER_BLAST                   = 146511,
        SPELL_RESONATING_AMBER_AOE          = 146499, // dummy on one player
        SPELL_RESONATING_AMBER_SUMMON       = 146455, // summons 72966 at the target
        SPELL_RESONATING_AMBER_AURA         = 146454, // areatrigger 1230 on the amber
        SPELL_AMBER_GROWTH                  = 146501, // periodic 146502 (scale) on the amber

        // Kovok
        SPELL_KOVOK_GROUND_SLAM             = 146621,
        SPELL_KOVOK_MIGHTY_CLEAVE           = 146605,
        SPELL_KOVOK_POISON_BLAST            = 146606,

        // Kor'kron Reaper
        SPELL_REAPER_CHARGE                 = 147640, // triggers Reaping Whirlwind 147642 on arrival
        SPELL_REAPER_REAPER                 = 147644,

        // Ichor of Y'Shaarj
        SPELL_EMPOWERING_CORRUPTION         = 147564,

        // Harbinger of Y'Shaarj
        SPELL_GRASP_OF_YSHAARJ              = 147647, // up to 5 players
        SPELL_GRASP_OF_YSHAARJ_SUMMON       = 147648, // summons a Manifestation (73454) near the target
        SPELL_YSHAARJ_TOUCHED               = 147553,

        // Manifestation
        SPELL_BOUND_YSHAARJ_POWER           = 147754
    };

    enum SOOPart4Events
    {
        EVENT_BRUTAL_HEMORRHAGE = 1,
        EVENT_PREMEDITATED_SLAUGHTER,
        EVENT_ALCHEMICAL_MASTERY,
        EVENT_PIERCE,
        EVENT_FRENZIED_ASSAULT,
        EVENT_AMBER_BLAST,
        EVENT_RESONATING_AMBER,
        EVENT_GROUND_SLAM,
        EVENT_MIGHTY_CLEAVE,
        EVENT_POISON_BLAST,
        EVENT_REAPER_CHARGE,
        EVENT_REAPER,
        EVENT_EMPOWERING_CORRUPTION,
        EVENT_GRASP_OF_YSHAARJ,
        EVENT_YSHAARJ_TOUCHED
    };

    // Gate-Crasher Sav'ah enrages once below this health
    constexpr int32 SAVAH_ENRAGE_PCT = 30;

    // The Kor'kron Reaper prefers to charge players at least this far away
    constexpr float REAPER_CHARGE_MIN_DISTANCE = 15.0f;
}

// 73670 - Gate-Crasher Sav'ah
struct npc_siege_of_orgrimmar_gatecrusher_savah : public ScriptedAI
{
    npc_siege_of_orgrimmar_gatecrusher_savah(Creature* creature) : ScriptedAI(creature), _enraged(false) { }

    void Reset() override
    {
        _events.Reset();
        _enraged = false;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_BRUTAL_HEMORRHAGE, 8s);
        _events.ScheduleEvent(EVENT_PREMEDITATED_SLAUGHTER, 10s, 12s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_enraged && me->HealthBelowPctDamaged(SAVAH_ENRAGE_PCT, damage))
        {
            _enraged = true;
            DoCastSelf(SPELL_SAVAH_ENRAGE, true);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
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
                case EVENT_BRUTAL_HEMORRHAGE:
                    DoCastVictim(SPELL_SAVAH_BRUTAL_HEMORRHAGE);
                    _events.Repeat(15s);
                    break;
                case EVENT_PREMEDITATED_SLAUGHTER:
                    DoCastVictim(SPELL_SAVAH_PREMEDITATED_SLAUGHTER);
                    _events.Repeat(10s, 22s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
    bool _enraged;
};

// 73696 - Grand Master Alchemist Ki'xen
struct npc_siege_of_orgrimmar_grandmaster_alchemist_kixen : public ScriptedAI
{
    npc_siege_of_orgrimmar_grandmaster_alchemist_kixen(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ALCHEMICAL_MASTERY, 5s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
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
                case EVENT_ALCHEMICAL_MASTERY:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_KIXEN_ALCHEMICAL_MASTERY);
                    _events.Repeat(10s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 72954 - Kor'thik Honor Guard
struct npc_siege_of_orgrimmar_korthik_honor_guard : public ScriptedAI
{
    npc_siege_of_orgrimmar_korthik_honor_guard(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_PIERCE, 5s);
        _events.ScheduleEvent(EVENT_FRENZIED_ASSAULT, 10s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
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
                case EVENT_PIERCE:
                    DoCastVictim(SPELL_HONOR_GUARD_PIERCE);
                    _events.Repeat(15s);
                    break;
                case EVENT_FRENZIED_ASSAULT:
                    DoCastAOE(SPELL_FRENZIED_ASSAULT_AOE);
                    _events.Repeat(30s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 72929 - Sra'thik Amber-Master
struct npc_siege_of_orgrimmar_srathik_amber_master : public ScriptedAI
{
    npc_siege_of_orgrimmar_srathik_amber_master(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_AMBER_BLAST, 1s);
        _events.ScheduleEvent(EVENT_RESONATING_AMBER, 6s);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        if (summon->GetEntry() == NPC_SOO_RESONATING_AMBER)
            DoCast(summon, SPELL_AMBER_GROWTH);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        _summons.DespawnAll();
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
                case EVENT_AMBER_BLAST:
                    DoCastVictim(SPELL_AMBER_BLAST);
                    _events.Repeat(3s);
                    break;
                case EVENT_RESONATING_AMBER:
                    DoCastAOE(SPELL_RESONATING_AMBER_AOE);
                    _events.RescheduleEvent(EVENT_AMBER_BLAST, 3s);
                    _events.Repeat(16s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
    SummonList _summons;
};

// 72966 - Resonating Amber
struct npc_siege_of_orgrimmar_resonating_amber : public ScriptedAI
{
    npc_siege_of_orgrimmar_resonating_amber(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetImmuneToPC(true);

        ScriptedAI::InitializeAI();
    }

    void Reset() override
    {
        if (!me->HasAura(SPELL_RESONATING_AMBER_AURA))
            me->AddAura(SPELL_RESONATING_AMBER_AURA, me);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 72927 - Kovok
struct npc_siege_of_orgrimmar_kovok : public ScriptedAI
{
    npc_siege_of_orgrimmar_kovok(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->SetBoundingRadius(4.0f);
        me->SetCombatReach(7.56f);

        ScriptedAI::InitializeAI();
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_GROUND_SLAM, 7s);
        _events.ScheduleEvent(EVENT_MIGHTY_CLEAVE, 4s);
        _events.ScheduleEvent(EVENT_POISON_BLAST, 10s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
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
                case EVENT_GROUND_SLAM:
                    DoCastAOE(SPELL_KOVOK_GROUND_SLAM);
                    _events.Repeat(20s);
                    break;
                case EVENT_MIGHTY_CLEAVE:
                    DoCastVictim(SPELL_KOVOK_MIGHTY_CLEAVE);
                    _events.Repeat(11s);
                    break;
                case EVENT_POISON_BLAST:
                    DoCastAOE(SPELL_KOVOK_POISON_BLAST);
                    _events.Repeat(20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 73414 - Kor'kron Reaper
struct npc_siege_of_orgrimmar_korkron_reaper : public ScriptedAI
{
    npc_siege_of_orgrimmar_korkron_reaper(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_REAPER_CHARGE, 1s);
        _events.ScheduleEvent(EVENT_REAPER, 7s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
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
                case EVENT_REAPER_CHARGE:
                {
                    // A negative distance selects targets outside that range
                    Unit* target = SelectTarget(SelectTargetMethod::Random, 0, -REAPER_CHARGE_MIN_DISTANCE, true);
                    if (!target)
                        target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
                    if (target)
                        DoCast(target, SPELL_REAPER_CHARGE);
                    _events.Repeat(30s);
                    break;
                }
                case EVENT_REAPER:
                    DoCastVictim(SPELL_REAPER_REAPER);
                    _events.Repeat(20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 73415 - Ichor of Y'Shaarj
struct npc_siege_of_orgrimmar_ichor_of_yshaarj : public ScriptedAI
{
    npc_siege_of_orgrimmar_ichor_of_yshaarj(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_EMPOWERING_CORRUPTION, 15s, 40s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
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
                case EVENT_EMPOWERING_CORRUPTION:
                    DoCastAOE(SPELL_EMPOWERING_CORRUPTION);
                    _events.Repeat(15s, 40s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
};

// 73452 - Harbinger of Y'Shaarj
struct npc_siege_of_orgrimmar_harbinger_of_yshaarj : public ScriptedAI
{
    npc_siege_of_orgrimmar_harbinger_of_yshaarj(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_GRASP_OF_YSHAARJ, 10s);
        _events.ScheduleEvent(EVENT_YSHAARJ_TOUCHED, 15s);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        if (me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        _summons.DespawnAll();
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
                case EVENT_GRASP_OF_YSHAARJ:
                    DoCastAOE(SPELL_GRASP_OF_YSHAARJ);
                    _events.Repeat(25s);
                    break;
                case EVENT_YSHAARJ_TOUCHED:
                    DoCastSelf(SPELL_YSHAARJ_TOUCHED);
                    _events.Repeat(30s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap _events;
    SummonList _summons;
};

// 73454 - Manifestation: cannot die while bound to the Harbinger that summoned it (it despawns with the Harbinger)
struct npc_siege_of_orgrimmar_manifestation : public ScriptedAI
{
    npc_siege_of_orgrimmar_manifestation(Creature* creature) : ScriptedAI(creature), _isUnkillable(false) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Creature* harbinger = summoner->ToCreature();
        if (!harbinger || harbinger->GetEntry() != NPC_SOO_HARBINGER_OF_YSHAARJ)
            return;

        _isUnkillable = true;
        harbinger->AddAura(SPELL_BOUND_YSHAARJ_POWER, me);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_isUnkillable && damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

private:
    bool _isUnkillable;
};

// 146531 - Frenzied Assault: the Honor Guard leaps to one random player
class spell_siege_of_orgrimmar_frenzied_assault_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FRENZIED_ASSAULT_JUMP });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The spell has no target cap and a map-wide radius: keep a single jump target
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_FRENZIED_ASSAULT_JUMP, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siege_of_orgrimmar_frenzied_assault_aoe::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_siege_of_orgrimmar_frenzied_assault_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 146499 - Resonating Amber
class spell_siege_of_orgrimmar_resonating_amber_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RESONATING_AMBER_SUMMON });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_RESONATING_AMBER_SUMMON, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_siege_of_orgrimmar_resonating_amber_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 147564 - Empowering Corruption: only friendly creatures are empowered
class spell_siege_of_orgrimmar_empowering_corruption : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target)
        {
            return !target->IsCreature() || !caster->IsFriendlyTo(target->ToUnit());
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siege_of_orgrimmar_empowering_corruption::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siege_of_orgrimmar_empowering_corruption::FilterTargets, EFFECT_1,
            TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_siege_of_orgrimmar_empowering_corruption::FilterTargets, EFFECT_2,
            TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 147647 - Grasp of Y'Shaarj
class spell_siege_of_orgrimmar_grasp_of_yshaarj : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GRASP_OF_YSHAARJ_SUMMON });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_GRASP_OF_YSHAARJ_SUMMON, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_siege_of_orgrimmar_grasp_of_yshaarj::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 9638 - Siegecrafter Blackfuse intro, at the Siegeworks entrance
class at_soo_siegecrafter_blackfuse_intro : public AreaTriggerScript
{
public:
    at_soo_siegecrafter_blackfuse_intro() : AreaTriggerScript("at_soo_siegecrafter_blackfuse_intro") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/) override
    {
        InstanceScript* instance = player->GetInstanceScript();
        if (!instance)
            return true;

        if (instance->GetBossState(DATA_THOK_THE_BLOODTHIRSTY) != DONE || instance->GetBossState(DATA_SIEGECRAFTER_BLACKFUSE) == DONE)
            return true;

        if (instance->GetData(DATA_BLACKFUSE_INTRO) != DONE)
            instance->SetData(DATA_BLACKFUSE_INTRO, DONE);

        return true;
    }
};

void AddSC_siege_of_orgrimmar_part_4()
{
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_gatecrusher_savah);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_grandmaster_alchemist_kixen);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_korthik_honor_guard);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_srathik_amber_master);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_resonating_amber);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_kovok);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_korkron_reaper);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_ichor_of_yshaarj);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_harbinger_of_yshaarj);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_siege_of_orgrimmar_manifestation);

    RegisterSpellScript(spell_siege_of_orgrimmar_frenzied_assault_aoe);
    RegisterSpellScript(spell_siege_of_orgrimmar_resonating_amber_aoe);
    RegisterSpellScript(spell_siege_of_orgrimmar_empowering_corruption);
    RegisterSpellScript(spell_siege_of_orgrimmar_grasp_of_yshaarj);

    new at_soo_siegecrafter_blackfuse_intro();
}
