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
#include "end_time.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <algorithm>

enum SylvanasSpells
{
    // Echo of Sylvanas
    SPELL_SUMMON_GHOUL_N            = 100894,
    SPELL_SUMMON_GHOUL_NE           = 100917,
    SPELL_SUMMON_GHOUL_NW           = 100918,
    SPELL_SUMMON_GHOUL_E            = 100919,
    SPELL_SUMMON_GHOUL_W            = 100920,
    SPELL_SUMMON_GHOUL_S            = 100921,
    SPELL_SUMMON_GHOUL_SE           = 100923,
    SPELL_SUMMON_GHOUL_SW           = 100924,
    SPELL_DEATH_GRIP                = 101397,
    SPELL_CALLING_IMMUNITY          = 100686,
    SPELL_SACRIFICE                 = 101348,
    SPELL_SHRIEK_OF_THE_HIGHBORNE   = 101412,
    SPELL_BLACK_ARROW               = 101404,
    SPELL_UNHOLY_SHOT               = 101411,

    // Ghoul (summoner)
    SPELL_GHOUL_CIRCLE              = 100867,
    SPELL_SUMMON_GHOUL              = 101200,
    SPELL_CALLING_SHADOWS           = 105766,

    // Risen Ghoul
    SPELL_WRACKING_PAIN_LINK        = 100862,
    SPELL_WRACKING_PAIN_DAMAGE      = 101221,

    // Blighted Arrows
    SPELL_BLIGHTED_ARROWS_VISUAL    = 101552,
    SPELL_BLIGHTED_ARROWS_EXPLOSION = 100763
};

enum SylvanasEvents
{
    // Echo of Sylvanas
    EVENT_BLACK_ARROW               = 1,
    EVENT_UNHOLY_SHOT,
    EVENT_SHRIEK_OF_THE_HIGHBORNE,
    EVENT_BLIGHTED_ARROWS,
    EVENT_CALLING_OF_THE_HIGHBORNE,
    EVENT_SUMMON_GHOULS,
    EVENT_SACRIFICE,

    // Ghoul (summoner)
    EVENT_SUMMON_RISEN_GHOUL,
    EVENT_CALLING_SHADOWS,

    // Risen Ghoul
    EVENT_WRACKING_PAIN_LINK,

    // Blighted Arrows
    EVENT_EXPLODE
};

enum SylvanasTexts
{
    SAY_AGGRO                       = 0,
    SAY_CALLING_OF_THE_HIGHBORNE    = 1,
    SAY_DEATH                       = 2,
    SAY_SLAY                        = 3
};

enum SylvanasMisc
{
    ACTION_GHOUL_REACHED_SYLVANAS   = 1,
    POINT_SYLVANAS                  = 1,
    PHASE_RANGED                    = 1,
    PHASE_CALLING                   = 2
};

Position const SylvanasCallingPos = { 3840.03f, 914.043f, 56.0167f, 0.0f };

// 54123 - Echo of Sylvanas
struct boss_echo_of_sylvanas : public BossAI
{
    boss_echo_of_sylvanas(Creature* creature) : BossAI(creature, BOSS_ECHO_OF_SYLVANAS), _sacrificeDone(false), _wrackingPainTimer(0) { }

    void Reset() override
    {
        _Reset();
        _sacrificeDone = false;
        _wrackingPainTimer = 0;
        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveAurasDueToSpell(SPELL_CALLING_IMMUNITY);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        ScheduleRangedPhase();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    void DoAction(int32 action) override
    {
        // The first ghoul that reaches her is sacrificed together with the rest of the circle
        if (action == ACTION_GHOUL_REACHED_SYLVANAS && events.IsInPhase(PHASE_CALLING) && !_sacrificeDone)
            events.RescheduleEvent(EVENT_SACRIFICE, 1s, 0, PHASE_CALLING);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        // Wracking Pain is checked even while she casts
        if (_wrackingPainTimer)
        {
            if (_wrackingPainTimer <= diff)
            {
                CheckWrackingPain();
                _wrackingPainTimer = 1000;
            }
            else
                _wrackingPainTimer -= diff;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BLACK_ARROW:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_BLACK_ARROW);
                    events.Repeat(15s, 20s);
                    break;
                case EVENT_UNHOLY_SHOT:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_UNHOLY_SHOT);
                    events.Repeat(10s, 15s);
                    break;
                case EVENT_SHRIEK_OF_THE_HIGHBORNE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_SHRIEK_OF_THE_HIGHBORNE);
                    events.Repeat(20s, 25s);
                    break;
                case EVENT_BLIGHTED_ARROWS:
                    if (Unit* target = SelectTarget(SelectTargetMethod::MaxDistance, 0, 100.0f, true))
                        SummonBlightedArrows(target);
                    events.Repeat(15s, 20s);
                    break;
                case EVENT_CALLING_OF_THE_HIGHBORNE:
                    events.SetPhase(PHASE_CALLING);
                    _sacrificeDone = false;
                    Talk(SAY_CALLING_OF_THE_HIGHBORNE);
                    me->InterruptNonMeleeSpells(false);
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->GetMotionMaster()->Clear();
                    me->NearTeleportTo(SylvanasCallingPos);
                    DoCastSelf(SPELL_CALLING_IMMUNITY, true);
                    events.ScheduleEvent(EVENT_SUMMON_GHOULS, 2s, 0, PHASE_CALLING);
                    break;
                case EVENT_SUMMON_GHOULS:
                    for (uint32 spellId : { SPELL_SUMMON_GHOUL_N, SPELL_SUMMON_GHOUL_NE, SPELL_SUMMON_GHOUL_E, SPELL_SUMMON_GHOUL_SE,
                        SPELL_SUMMON_GHOUL_S, SPELL_SUMMON_GHOUL_SW, SPELL_SUMMON_GHOUL_W, SPELL_SUMMON_GHOUL_NW })
                        DoCastSelf(spellId, true);
                    DoCastAOE(SPELL_DEATH_GRIP, true);
                    _wrackingPainTimer = 6000;
                    events.ScheduleEvent(EVENT_SACRIFICE, 35s, 0, PHASE_CALLING);
                    break;
                case EVENT_SACRIFICE:
                    _sacrificeDone = true;
                    _wrackingPainTimer = 0;
                    if (summons.HasEntry(NPC_RISEN_GHOUL))
                        DoCastAOE(SPELL_SACRIFICE);
                    summons.DespawnEntry(NPC_RISEN_GHOUL);
                    summons.DespawnEntry(NPC_GHOUL_SUMMONER);
                    me->RemoveAurasDueToSpell(SPELL_CALLING_IMMUNITY);
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    ScheduleRangedPhase();
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ScheduleRangedPhase()
    {
        events.SetPhase(PHASE_RANGED);
        events.ScheduleEvent(EVENT_UNHOLY_SHOT, 4s, 0, PHASE_RANGED);
        events.ScheduleEvent(EVENT_BLACK_ARROW, 8s, 0, PHASE_RANGED);
        events.ScheduleEvent(EVENT_SHRIEK_OF_THE_HIGHBORNE, 6s, 10s, 0, PHASE_RANGED);
        events.ScheduleEvent(EVENT_BLIGHTED_ARROWS, 12s, 0, PHASE_RANGED);
        events.ScheduleEvent(EVENT_CALLING_OF_THE_HIGHBORNE, 40s, 0, PHASE_RANGED);
    }

    void SummonBlightedArrows(Unit* target)
    {
        // Five arrows in a row behind the target, seen from her
        float const angle = me->GetAbsoluteAngle(target);
        for (int8 i = -1; i <= 3; ++i)
        {
            Position pos = target->GetPosition();
            pos.m_positionX += 4.0f * i * std::cos(angle);
            pos.m_positionY += 4.0f * i * std::sin(angle);
            me->SummonCreature(NPC_BLIGHTED_ARROWS, pos, TEMPSUMMON_TIMED_DESPAWN, 10s);
        }
    }

    void CheckWrackingPain()
    {
        // The risen ghouls are linked to their neighbours; crossing a link hurts
        std::vector<Creature*> ghouls;
        for (ObjectGuid const& guid : summons)
            if (Creature* ghoul = ObjectAccessor::GetCreature(*me, guid))
                if (ghoul->GetEntry() == NPC_RISEN_GHOUL && ghoul->IsAlive())
                    ghouls.push_back(ghoul);

        if (ghouls.size() < 2)
            return;

        std::sort(ghouls.begin(), ghouls.end(), [this](Creature const* a, Creature const* b)
        {
            return me->GetAbsoluteAngle(a) < me->GetAbsoluteAngle(b);
        });

        for (std::size_t i = 0; i < ghouls.size(); ++i)
        {
            Creature* first = ghouls[i];
            Creature* second = ghouls[(i + 1) % ghouls.size()];

            // A killed ghoul breaks the link between its neighbours
            float gap = Position::NormalizeOrientation(me->GetAbsoluteAngle(second) - me->GetAbsoluteAngle(first));
            if (gap > float(M_PI) / 3.0f)
                continue;

            for (MapReference const& ref : me->GetMap()->GetPlayers())
                if (Player* player = ref.GetSource())
                    if (player->IsAlive() && !player->IsGameMaster() && player->IsInBetween(first, second, 1.5f))
                        player->CastSpell(player, SPELL_WRACKING_PAIN_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(first->GetGUID()));
        }
    }

    bool _sacrificeDone;
    uint32 _wrackingPainTimer;
};

// 54197 - Ghoul (summoner of a Risen Ghoul)
struct npc_echo_of_sylvanas_ghoul_summoner : public NullCreatureAI
{
    npc_echo_of_sylvanas_ghoul_summoner(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetUninteractible(true);
        DoCastSelf(SPELL_GHOUL_CIRCLE, true);
        _events.ScheduleEvent(EVENT_SUMMON_RISEN_GHOUL, 1s);
        _events.ScheduleEvent(EVENT_CALLING_SHADOWS, 7s);
        me->DespawnOrUnsummon(40s);
    }

    void JustSummoned(Creature* summon) override
    {
        // The risen ghoul belongs to Sylvanas' circle
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* sylvanas = instance->GetCreature(BOSS_ECHO_OF_SYLVANAS))
                if (sylvanas->IsAIEnabled())
                    sylvanas->AI()->JustSummoned(summon);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SUMMON_RISEN_GHOUL:
                    DoCastSelf(SPELL_SUMMON_GHOUL, true);
                    break;
                case EVENT_CALLING_SHADOWS:
                    DoCastSelf(SPELL_CALLING_SHADOWS, true);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 54191 - Risen Ghoul
struct npc_echo_of_sylvanas_risen_ghoul : public ScriptedAI
{
    npc_echo_of_sylvanas_risen_ghoul(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetCanMelee(false);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        _events.ScheduleEvent(EVENT_WRACKING_PAIN_LINK, 4s);
    }

    void AttackStart(Unit* /*who*/) override { }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_SYLVANAS)
            if (Creature* sylvanas = _instance->GetCreature(BOSS_ECHO_OF_SYLVANAS))
                if (sylvanas->IsAIEnabled())
                    sylvanas->AI()->DoAction(ACTION_GHOUL_REACHED_SYLVANAS);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_WRACKING_PAIN_LINK:
                    DoCastSelf(SPELL_WRACKING_PAIN_LINK, true);
                    // They slowly close the circle on Sylvanas
                    if (Creature* sylvanas = _instance->GetCreature(BOSS_ECHO_OF_SYLVANAS))
                    {
                        me->SetWalk(true);
                        me->GetMotionMaster()->MovePoint(POINT_SYLVANAS, sylvanas->GetPosition());
                    }
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

// 54403 - Blighted Arrows
struct npc_echo_of_sylvanas_blighted_arrows : public NullCreatureAI
{
    npc_echo_of_sylvanas_blighted_arrows(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetUninteractible(true);
        DoCastSelf(SPELL_BLIGHTED_ARROWS_VISUAL, true);
        _events.ScheduleEvent(EVENT_EXPLODE, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_EXPLODE)
        {
            me->RemoveAurasDueToSpell(SPELL_BLIGHTED_ARROWS_VISUAL);
            DoCastAOE(SPELL_BLIGHTED_ARROWS_EXPLOSION, true);
            me->DespawnOrUnsummon(2s);
        }
    }

private:
    EventMap _events;
};

// 100865 - Wracking Pain (link between the risen ghouls)
class spell_echo_of_sylvanas_wracking_pain_link : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return target->GetEntry() != NPC_RISEN_GHOUL; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_echo_of_sylvanas_wracking_pain_link::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ALLY);
    }
};

void AddSC_boss_echo_of_sylvanas()
{
    RegisterEndTimeCreatureAI(boss_echo_of_sylvanas);
    RegisterEndTimeCreatureAI(npc_echo_of_sylvanas_ghoul_summoner);
    RegisterEndTimeCreatureAI(npc_echo_of_sylvanas_risen_ghoul);
    RegisterEndTimeCreatureAI(npc_echo_of_sylvanas_blighted_arrows);
    RegisterSpellScript(spell_echo_of_sylvanas_wracking_pain_link);
}
