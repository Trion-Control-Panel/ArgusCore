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
#include "deadmines.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"

enum FoeReaperSpells
{
    SPELL_ENERGIZE                  = 89132,
    SPELL_ENERGIZED                 = 91733,
    SPELL_ON_FIRE                   = 91737,

    SPELL_OVERDRIVE                 = 88481,
    SPELL_HARVEST                   = 88495,
    SPELL_HARVEST_AURA              = 88497,
    SPELL_REAPER_STRIKE             = 88490,
    SPELL_SAFETY_RESTRICTIONS       = 88522,
    SPELL_SUMMON_MOLTEN_SLAG        = 91839
};

enum FoeReaperEvents
{
    EVENT_START                     = 1,
    EVENT_START_2,
    EVENT_SAFETY_OFF_LINE,
    EVENT_OVERDRIVE,
    EVENT_HARVEST,
    EVENT_HARVEST_SWEEP,
    EVENT_REAPER_STRIKE,
    EVENT_SWITCH_TARGET,
    EVENT_MOLTEN_SLAG,
    EVENT_START_ATTACK
};

enum FoeReaperTexts
{
    SAY_CAST_OVERDRIVE              = 0,
    SAY_DEATH                       = 1,
    SAY_KILL                        = 2,
    SAY_EVENT_START                 = 3,
    SAY_HARVEST_SWEEP               = 4,
    SAY_SAFETY_RESTRICTIONS         = 6
};

enum FoeReaperMisc
{
    DATA_PROTOTYPE_PRODIGY          = 1,
    POINT_HARVEST                   = 1,
    ENERGIZE_HITS_TO_START          = 4
};

Position const DefiasReaperSpawnPos[] =
{
    { -229.72f, -590.37f, 19.38f, 0.71f },
    { -229.67f, -565.75f, 19.38f, 5.98f },
    { -205.53f, -552.74f, 19.38f, 4.53f },
    { -182.74f, -565.96f, 19.38f, 3.35f }
};

Position const PrototypeReaperSpawnPos = { -200.499f, -553.946f, 51.2295f, 4.32651f };
Position const MoltenSlagPos = { -213.21f, -576.85f, 20.97f, 0.0f };

// 43778 - Foe Reaper 5000
struct boss_foe_reaper_5000 : public BossAI
{
    boss_foe_reaper_5000(Creature* creature) : BossAI(creature, BOSS_FOE_REAPER_5000), _energizeHits(0), _safetyOffLine(false),
        _prototypeProdigy(true) { }

    void Reset() override
    {
        _Reset();
        _energizeHits = 0;
        _safetyOffLine = false;
        _prototypeProdigy = true;

        // Dormant until the Defias Reapers around the foundry have energized it
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUnitFlag(UNIT_FLAG_STUNNED);
        me->SetImmuneToPC(true);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, 100);
        me->SetPower(POWER_ENERGY, 100);
        if (!me->HasAura(SPELL_OFF_LINE))
            DoCastSelf(SPELL_OFF_LINE, true);

        DespawnDefiasReapers();
        for (Position const& pos : DefiasReaperSpawnPos)
            me->SummonCreature(NPC_DEFIAS_REAPER, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);

        if (IsHeroic())
        {
            if (Creature* prototype = ObjectAccessor::GetCreature(*me, _prototypeGUID))
                prototype->DespawnOrUnsummon();

            if (Creature* prototype = me->SummonCreature(NPC_PROTOTYPE_REAPER, PrototypeReaperSpawnPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s))
                _prototypeGUID = prototype->GetGUID();
        }
    }

    void JustSummoned(Creature* summon) override
    {
        // The Defias Reapers and the Prototype Reaper are handled separately, they are not part of the fight
        if (summon->GetEntry() == NPC_FOE_REAPER_TARGETING_BUNNY)
            summons.Summon(summon);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_REAPER_STRIKE, 10s);
        events.ScheduleEvent(EVENT_OVERDRIVE, 11s);
        events.ScheduleEvent(EVENT_HARVEST, 25s);
        if (IsHeroic())
            events.ScheduleEvent(EVENT_MOLTEN_SLAG, 15s);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        DespawnDefiasReapers();

        if (Creature* prototype = ObjectAccessor::GetCreature(*me, _prototypeGUID))
            prototype->DespawnOrUnsummon();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_KILL);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_PROTOTYPE_PRODIGY)
            return (IsHeroic() && _prototypeProdigy) ? 1 : 0;

        return 0;
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_ENERGIZE || me->IsEngaged())
            return;

        if (++_energizeHits == ENERGIZE_HITS_TO_START)
            events.ScheduleEvent(EVENT_START, 100ms);
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        if (id != POINT_HARVEST)
            return;

        me->RemoveAurasDueToSpell(SPELL_HARVEST_AURA);
        events.ScheduleEvent(EVENT_START_ATTACK, 1s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_safetyOffLine && me->HealthBelowPctDamaged(30, damage))
        {
            _safetyOffLine = true;
            events.ScheduleEvent(EVENT_SAFETY_OFF_LINE, 0s);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        // The start sequence runs before the boss is engaged
        if (!me->IsEngaged())
        {
            while (uint32 eventId = events.ExecuteEvent())
                ExecuteEvent(eventId);
            return;
        }

        if (!UpdateVictim())
            return;

        UpdatePrototypeProdigy();

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_START:
                Talk(SAY_EVENT_START);
                me->AddAura(SPELL_ENERGIZED, me);
                me->TextEmote("A stray jolt from the Foe Reaper has disrupted the foundry controls!", nullptr, true);
                events.ScheduleEvent(EVENT_START_2, 5s);
                break;
            case EVENT_START_2:
                me->TextEmote("The monster slag begins to bubble furiously!", nullptr, true);
                me->SetFullHealth();
                me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                me->RemoveUnitFlag(UNIT_FLAG_STUNNED);
                me->SetImmuneToPC(false);
                me->SetReactState(REACT_AGGRESSIVE);
                me->RemoveAurasDueToSpell(SPELL_ENERGIZED);
                me->RemoveAurasDueToSpell(SPELL_OFF_LINE);
                DoZoneInCombat();
                break;
            case EVENT_START_ATTACK:
                me->RemoveAurasDueToSpell(SPELL_HARVEST_AURA);
                me->SetReactState(REACT_AGGRESSIVE);
                if (Unit* victim = me->SelectVictim())
                    AttackStart(victim);
                break;
            case EVENT_OVERDRIVE:
                me->TextEmote("|TInterface\\Icons\\ability_whirlwind.blp:20|tFoe Reaper 5000 begins to activate |cFFFF0000|Hspell:88481|h[Overdrive]|h|r!",
                    nullptr, true);
                me->AddAura(SPELL_OVERDRIVE, me);
                events.ScheduleEvent(EVENT_SWITCH_TARGET, 1500ms);
                events.Repeat(45s);
                break;
            case EVENT_SWITCH_TARGET:
                // While in Overdrive the Foe Reaper flails around between random targets
                if (!me->HasAura(SPELL_OVERDRIVE))
                    break;
                if (Unit* victim = SelectTarget(SelectTargetMethod::Random, 0, 150.0f, true))
                    AttackStart(victim);
                events.Repeat(1500ms);
                break;
            case EVENT_HARVEST:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 150.0f, true))
                    DoCast(target, SPELL_HARVEST);
                events.RescheduleEvent(EVENT_HARVEST_SWEEP, 5500ms);
                break;
            case EVENT_HARVEST_SWEEP:
                if (Creature* harvestTarget = me->FindNearestCreature(NPC_FOE_REAPER_TARGETING_BUNNY, 200.0f))
                {
                    Talk(SAY_HARVEST_SWEEP);
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MoveCharge(harvestTarget->GetPositionX(), harvestTarget->GetPositionY(), harvestTarget->GetPositionZ(), 5.0f,
                        POINT_HARVEST);
                    harvestTarget->DespawnOrUnsummon(8500ms);
                }
                events.ScheduleEvent(EVENT_START_ATTACK, 8s);
                events.RescheduleEvent(EVENT_HARVEST, 45s);
                break;
            case EVENT_REAPER_STRIKE:
                if (Unit* victim = me->GetVictim())
                    if (me->IsWithinDist(victim, 25.0f))
                        DoCast(victim, SPELL_REAPER_STRIKE);
                events.Repeat(9s, 12s);
                break;
            case EVENT_MOLTEN_SLAG:
                me->TextEmote("The monster slag begins to bubble furiously!", nullptr, true);
                me->CastSpell(MoltenSlagPos, SPELL_SUMMON_MOLTEN_SLAG, false);
                events.Repeat(20s);
                break;
            case EVENT_SAFETY_OFF_LINE:
                Talk(SAY_SAFETY_RESTRICTIONS);
                DoCastSelf(SPELL_SAFETY_RESTRICTIONS);
                break;
            default:
                break;
        }
    }

private:
    void DespawnDefiasReapers()
    {
        std::list<Creature*> reapers;
        me->GetCreatureListWithEntryInGrid(reapers, NPC_DEFIAS_REAPER, 250.0f);
        for (Creature* reaper : reapers)
            reaper->DespawnOrUnsummon();
    }

    void UpdatePrototypeProdigy()
    {
        if (!_prototypeProdigy || !IsHeroic())
            return;

        Creature* prototype = ObjectAccessor::GetCreature(*me, _prototypeGUID);
        if (!prototype || !prototype->IsAlive() || prototype->HealthBelowPct(90))
            _prototypeProdigy = false;
    }

    ObjectGuid _prototypeGUID;
    uint8 _energizeHits;
    bool _safetyOffLine;
    bool _prototypeProdigy;
};

// 47403 - Defias Reaper
// 47404 - Defias Watcher
struct npc_defias_watcher : public ScriptedAI
{
    npc_defias_watcher(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _energized(false) { }

    void Reset() override
    {
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, 100);
        me->SetPower(POWER_ENERGY, 100);

        if (_energized)
        {
            if (!me->HasAura(SPELL_ON_FIRE))
                me->AddAura(SPELL_ON_FIRE, me);
            me->SetFaction(FACTION_FRIENDLY);
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_energized || !damage)
            return;

        // At 10% the machine breaks down, catches fire and discharges into the Foe Reaper
        if (me->HealthBelowPctDamaged(10, damage))
        {
            damage = 0;
            Energize();
        }
    }

private:
    void Energize()
    {
        _energized = true;
        me->SetRegenerateHealth(false);
        me->SetFaction(FACTION_FRIENDLY);
        me->CombatStop(true);
        me->AddAura(SPELL_ON_FIRE, me);

        Creature* reaper = _instance ? _instance->GetCreature(BOSS_FOE_REAPER_5000) : nullptr;
        if (!reaper)
            reaper = me->FindNearestCreature(NPC_FOE_REAPER_5000, 200.0f);
        if (reaper)
            me->CastSpell(reaper, SPELL_ENERGIZE, true);
    }

    InstanceScript* _instance;
    bool _energized;
};

// 16210 - Prototype Prodigy (Foe Reaper 5000)
class achievement_prototype_reaper : public AchievementCriteriaScript
{
public:
    achievement_prototype_reaper() : AchievementCriteriaScript("achievement_prototype_reaper") { }

    bool OnCheck(Player* /*source*/, Unit* target) override
    {
        if (!target || !target->IsAIEnabled())
            return false;

        return target->GetAI()->GetData(DATA_PROTOTYPE_PRODIGY) != 0;
    }
};

void AddSC_boss_foe_reaper_5000()
{
    RegisterDeadminesCreatureAI(boss_foe_reaper_5000);
    RegisterDeadminesCreatureAI(npc_defias_watcher);
    new achievement_prototype_reaper();
}
