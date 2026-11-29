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
#include "GridNotifiers.h"
#include "InstanceScript.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum Text
{
    YELL_AGGRO                     = 0,
    YELL_KILL                      = 1,
    YELL_EVOLVED_ZEALOT            = 2,
    YELL_DEATH                     = 3,
    EMOTE_EVOLVED_ZEALOT           = 4
};

enum Spells
{
    // Corla
    SPELL_EVOLUTION                = 75610,
    SPELL_DRAIN_ESSENSE            = 75645,
    SPELL_TWILIGHT_EVOLUTION       = 75732,
    SPELL_DARK_COMMAND             = 75823,

    // Twilight Zealot
    SPELL_NETHER_BEAM_PERIODIC     = 75706,
    SPELL_NETHER_BEAM_VISUAL       = 75677,
    SPELL_EVOLUTION_STACKS         = 75697,
    SPELL_GRIEVOUS_WHIRL           = 76524,
    SPELL_SHADOW_STRIKE            = 82362,
    SPELL_INVISIBILITY_DETECTION   = 18950,
    SPELL_FORCE_BLAST              = 76522,
    SPELL_GRAVITY_STRIKE           = 76561
};

enum Events
{
    // Corla
    EVENT_DRAIN_ESSENSE            = 1,
    EVENT_EVOLUTION,
    EVENT_DARK_COMMAND,

    // Twilight Zealot
    EVENT_GRIEVOUS_WHIRL,
    EVENT_SHADOW_STRIKE,
    EVENT_INVISIBILITY_DETECTION,
    EVENT_FORCE_BLAST,
    EVENT_GRAVITY_STRIKE
};

enum Phases
{
    PHASE_OUT_OF_COMBAT            = 1,
    PHASE_IN_COMBAT                = 2
};

enum Misc
{
    ACTION_START_EVOLUTION         = 0,
    ACTION_EVOLVE                  = 1,
    DATA_ARRESTED_DEVELOPMENT      = 0,
    SPELL_VISUAL_KIT_EVOLUTION_WARNING = 16957
};

Position const TwilightZealotSummonPositions[] =
{
    { 585.0278f, 982.8993f, 155.4369f, 1.500983f },
    { 561.9618f, 983.0191f, 155.4369f, 1.553343f },
    { 573.4844f, 978.5851f, 155.4369f, 1.570796f } // Heroic only
};

struct boss_corla : public BossAI
{
    boss_corla(Creature* creature) : BossAI(creature, DATA_CORLA), _killedZealots(0) { }

    void Reset() override
    {
        _Reset();
        _killedZealots = 0;
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        events.SetPhase(PHASE_OUT_OF_COMBAT);
        events.ScheduleEvent(EVENT_DRAIN_ESSENSE, 1s, 0, PHASE_OUT_OF_COMBAT);

        // The zealots are not spawned by the world database: Corla brings them, two in normal and three in heroic
        if (!me->FindNearestCreature(NPC_TWILIGHT_ZEALOT, 50.0f))
            for (uint8 i = 0; i < (IsHeroic() ? 3 : 2); ++i)
                DoSummon(NPC_TWILIGHT_ZEALOT, TwilightZealotSummonPositions[i], 0s, TEMPSUMMON_MANUAL_DESPAWN);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(YELL_AGGRO);
        me->CastStop();

        events.SetPhase(PHASE_IN_COMBAT);
        events.ScheduleEvent(EVENT_DARK_COMMAND, 24s, 0, PHASE_IN_COMBAT);

        for (ObjectGuid const& guid : summons)
            if (Creature* zealot = ObjectAccessor::GetCreature(*me, guid))
                if (zealot->IsAlive() && zealot->IsAIEnabled())
                    zealot->AI()->DoAction(ACTION_START_EVOLUTION);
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
        ClearPlayerAuras();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(YELL_DEATH);
        ClearPlayerAuras();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() == NPC_TWILIGHT_ZEALOT || summon->GetEntry() == NPC_EVOLVED_TWILIGHT_ZEALOT)
            ++_killedZealots;
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_ARRESTED_DEVELOPMENT)
            return _killedZealots >= 3 ? 1 : 0;

        return 0;
    }

    void UpdateAI(uint32 diff) override
    {
        bool const inCombat = events.IsInPhase(PHASE_IN_COMBAT);

        if (inCombat && !UpdateVictim())
            return;

        events.Update(diff);

        if (inCombat && me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_DRAIN_ESSENSE:
                    DoCastSelf(SPELL_DRAIN_ESSENSE);
                    events.Repeat(19s);
                    events.ScheduleEvent(EVENT_EVOLUTION, 17s, 0, PHASE_OUT_OF_COMBAT);
                    break;
                case EVENT_EVOLUTION:
                    me->CastStop();
                    DoCastSelf(SPELL_EVOLUTION);
                    break;
                case EVENT_DARK_COMMAND:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, false))
                        DoCast(target, SPELL_DARK_COMMAND);
                    events.Repeat(23s, 28s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void ClearPlayerAuras()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DARK_COMMAND);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_EVOLUTION_STACKS);
    }

    uint8 _killedZealots;
};

struct npc_corla_twilight_zealot : public ScriptedAI
{
    npc_corla_twilight_zealot(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->SetReactState(REACT_PASSIVE);
    }

    // Corla despawns her zealots when she evades, so they never evade on their own
    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (Creature* corla = _instance->GetCreature(DATA_CORLA))
            if (!corla->IsInCombat() && corla->IsAIEnabled())
                corla->AI()->DoZoneInCombat();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_EVOLUTION:
                DoCastSelf(SPELL_NETHER_BEAM_PERIODIC);
                break;
            case ACTION_EVOLVE:
                me->RemoveAllAuras();
                me->SetReactState(REACT_AGGRESSIVE);
                me->UpdateEntry(NPC_EVOLVED_TWILIGHT_ZEALOT);
                DoZoneInCombat();
                _events.ScheduleEvent(EVENT_GRIEVOUS_WHIRL, 1ms);
                _events.ScheduleEvent(EVENT_SHADOW_STRIKE, 50ms);
                _events.ScheduleEvent(EVENT_INVISIBILITY_DETECTION, 2s);
                _events.ScheduleEvent(EVENT_FORCE_BLAST, 2s);
                _events.ScheduleEvent(EVENT_GRAVITY_STRIKE, 3s);
                break;
            default:
                break;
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
                case EVENT_GRIEVOUS_WHIRL:
                    DoCastAOE(SPELL_GRIEVOUS_WHIRL);
                    _events.Repeat(16s, 19s);
                    break;
                case EVENT_SHADOW_STRIKE:
                    DoCastVictim(SPELL_SHADOW_STRIKE);
                    _events.Repeat(14s, 17s);
                    break;
                case EVENT_INVISIBILITY_DETECTION:
                    DoCastSelf(SPELL_INVISIBILITY_DETECTION, true);
                    break;
                case EVENT_FORCE_BLAST:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_FORCE_BLAST);
                    _events.Repeat(14s, 17s);
                    break;
                case EVENT_GRAVITY_STRIKE:
                    DoCastVictim(SPELL_GRAVITY_STRIKE);
                    _events.Repeat(10s, 11s);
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

// 75676 - Nether Beam: the first player standing in the beam takes the Evolution stack, otherwise the zealot does
class spell_corla_nether_beam : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_NETHER_BEAM_VISUAL, SPELL_EVOLUTION_STACKS });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return target->GetTypeId() != TYPEID_PLAYER; });

        Unit* caster = GetCaster();
        if (targets.empty())
        {
            AddEvolutionStack(caster);
            return;
        }

        if (targets.size() > 1)
        {
            targets.sort(Trinity::ObjectDistanceOrderPred(caster));
            targets.resize(1);
        }
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        AddEvolutionStack(GetHitUnit());
    }

    static void AddEvolutionStack(Unit* target)
    {
        target->CastSpell(target, SPELL_NETHER_BEAM_VISUAL, true);
        target->CastSpell(target, SPELL_EVOLUTION_STACKS, true);

        if (Aura const* aura = target->GetAura(SPELL_EVOLUTION_STACKS))
            if (aura->GetStackAmount() >= 75)
                target->SendPlaySpellVisualKit(SPELL_VISUAL_KIT_EVOLUTION_WARNING, 0, 0);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_corla_nether_beam::FilterTargets, EFFECT_0, TARGET_UNIT_CONE_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_corla_nether_beam::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 75697 - Evolution: at full stacks a zealot evolves and a player is turned into a twilight agent
class spell_corla_evolution : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TWILIGHT_EVOLUTION });
    }

    void HandleEvolve()
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        Aura* aura = target->GetAura(GetSpellInfo()->Id);
        if (!aura || aura->GetStackAmount() < GetSpellInfo()->StackAmount)
            return;

        InstanceScript* instance = target->GetInstanceScript();
        if (!instance)
            return;

        if (Creature* corla = instance->GetCreature(DATA_CORLA))
        {
            if (corla->IsAIEnabled())
                corla->AI()->Talk(YELL_EVOLVED_ZEALOT);

            if (Creature* creature = target->ToCreature())
            {
                if (creature->GetEntry() == NPC_TWILIGHT_ZEALOT && creature->IsAIEnabled())
                {
                    if (corla->IsAIEnabled())
                        corla->AI()->Talk(EMOTE_EVOLVED_ZEALOT);
                    creature->AI()->DoAction(ACTION_EVOLVE);
                }
            }
            else if (target->GetTypeId() == TYPEID_PLAYER)
                corla->CastSpell(target, SPELL_TWILIGHT_EVOLUTION, true);
        }

        aura->Remove();
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_corla_evolution::HandleEvolve);
    }
};

class achievement_arrested_development : public AchievementCriteriaScript
{
    public:
        achievement_arrested_development() : AchievementCriteriaScript("achievement_arrested_development") { }

        bool OnCheck(Player* /*source*/, Unit* target) override
        {
            if (!target || !target->IsAIEnabled())
                return false;

            return target->GetAI()->GetData(DATA_ARRESTED_DEVELOPMENT) != 0;
        }
};

void AddSC_boss_corla()
{
    RegisterBlackrockCavernsCreatureAI(boss_corla);
    RegisterBlackrockCavernsCreatureAI(npc_corla_twilight_zealot);
    RegisterSpellScript(spell_corla_nether_beam);
    RegisterSpellScript(spell_corla_evolution);
    new achievement_arrested_development();
}
