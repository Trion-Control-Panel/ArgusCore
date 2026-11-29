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
#include "Containers.h"
#include "InstanceScript.h"
#include "lost_city_of_the_tolvir.h"
#include "MotionMaster.h"
#include "MovementTypedefs.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace LostCityOfTheTolvir::HighProphetBarim
{
enum Spells
{
    // High Prophet Barim
    SPELL_FIFTY_LASHINGS                        = 82506,
    SPELL_PLAGUE_OF_AGES                        = 82622,
    SPELL_PLAGUE_OF_AGES_FIRST_LEAP             = 82637,
    SPELL_HEAVENS_FURY                          = 81939,
    SPELL_REPENTANCE                            = 82320,
    SPELL_REPENTANCE_PULL                       = 82168,
    SPELL_REPENTANCE_STUN                       = 81947,
    SPELL_REPENTANCE_KNOCKBACK                  = 82012,
    SPELL_REPENTANCE_PHASE_AURA                 = 82139,
    SPELL_WAIL_OF_DARKNESS                      = 82195,
    SPELL_BLAZE_OF_THE_HEAVENS                  = 91181,

    // Repentance
    SPELL_REPENTANCE_SCRIPT_1                   = 82009,
    SPELL_REPENTANCE_SCRIPT_2                   = 81960,
    SPELL_REPENTANCE_PULL_BACK                  = 82430,

    // Blaze of the Heavens / Veil of Twilight (summoners)
    SPELL_BLAZE_OF_THE_HEAVENS_GROUND_EFFECT    = 91179,
    SPELL_BLAZE_OF_THE_HEAVENS_SUMMON           = 91180,
    SPELL_VEIL_OF_DARKNESS_GROUND_EFFECT        = 82197,
    SPELL_VEIL_OF_DARKNESS_SUMMON               = 82203,

    // Phoenixes
    SPELL_BIRTH                                 = 26586,

    // Blaze of the Heavens
    SPELL_BLAZE_OF_THE_HEAVENS_PERIODIC_AURA    = 95248,
    SPELL_BLAZE_OF_THE_HEAVENS_FLAME            = 91189,
    SPELL_TRANSFORM                             = 95276,

    // Harbinger of Darkness
    SPELL_WAIL_OF_DARKNESS_DAMAGE               = 82533,
    SPELL_SOUL_SEVER                            = 82255,
    SPELL_WAIL_OF_DARKNESS_END                  = 82425,

    // Soul Fragment
    SPELL_SOUL_SEVER_SCRIPT                     = 82220,
    SPELL_SOUL_FRAGMENT_DUMMY                   = 82224,
    SPELL_MERGED_SOULS                          = 82263
};

enum Events
{
    // High Prophet Barim
    EVENT_FIFTY_LASHINGS = 1,
    EVENT_PLAGUE_OF_AGES,
    EVENT_HEAVENS_FURY,
    EVENT_REPENTANCE,
    EVENT_REPENTANCE_PULL,
    EVENT_REPENTANCE_STUN,
    EVENT_REPENTANCE_KNOCKBACK,
    EVENT_BLAZE_OF_THE_HEAVENS,

    // Phoenix summoners
    EVENT_GROUND_VISUAL,
    EVENT_SUMMON_PHOENIX,
    EVENT_REMOVE_ALL_AURAS,

    // Phoenixes
    EVENT_ENGAGE_PLAYERS,
    EVENT_ENABLE_ATTACKS,

    // Blaze of the Heavens
    EVENT_SUMMON_FIRE_TRAIL,

    // Harbinger of Darkness
    EVENT_WAIL_OF_DARKNESS,
    EVENT_SOUL_SEVER,

    // Soul Fragment
    EVENT_MOVE_TO_HARBINGER,
    EVENT_CHECK_DISTANCE,

    // Repentance
    EVENT_REPENTANCE_COPY
};

enum Actions
{
    // High Prophet Barim, Repentance
    ACTION_PULL_PLAYERS_BACK = 1,

    // Blaze of the Heavens
    ACTION_DISABLE_COMBAT = 1,
    ACTION_RESUME_COMBAT
};

enum Texts
{
    // High Prophet Barim
    SAY_AGGRO               = 0,
    SAY_SLAY                = 1,
    SAY_REPENTANCE          = 2,
    SAY_DEATH               = 3,

    // Soul Fragment
    SAY_ANNOUNCE_MERGE_SOUL = 0
};

enum PhaseMisc
{
    // Phase group 391 holds phase 173, the phase Repentance (82139) puts the players into
    PHASE_GROUP_REPENTANCE  = 391
};

bool IsHeroicMode(Creature const* creature)
{
    return creature->GetMap()->IsHeroic() || creature->GetMap()->IsTimewalking();
}

void DespawnPhoenixes(InstanceScript* instance)
{
    for (uint32 data : { DATA_BLAZE_OF_THE_HEAVENS, DATA_HARBINGER_OF_DARKNESS })
    {
        if (Creature* phoenix = instance->GetCreature(data))
        {
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, phoenix);
            phoenix->DespawnOrUnsummon();
        }
    }
}

// 43612 - High Prophet Barim
struct boss_high_prophet_barim : public BossAI
{
    boss_high_prophet_barim(Creature* creature) : BossAI(creature, BOSS_HIGH_PROPHET_BARIM), _repentanceStarted(false) { }

    void Reset() override
    {
        _Reset();
        _repentanceStarted = false;
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        events.ScheduleEvent(EVENT_FIFTY_LASHINGS, 8s);
        events.ScheduleEvent(EVENT_PLAGUE_OF_AGES, 8s);
        events.ScheduleEvent(EVENT_HEAVENS_FURY, 10s);
        if (IsHeroicMode(me))
            events.ScheduleEvent(EVENT_BLAZE_OF_THE_HEAVENS, 6s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        Talk(SAY_DEATH);
        DespawnPhoenixes(instance);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SOUL_SEVER);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_REPENTANCE_PHASE_AURA);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        DespawnPhoenixes(instance);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SOUL_SEVER);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_REPENTANCE_PHASE_AURA);
        BossAI::EnterEvadeMode(why);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void JustSummoned(Creature* summon) override
    {
        // The phoenixes engage on their own after their birth animation
        summons.Summon(summon);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!_repentanceStarted && me->HealthBelowPctDamaged(50, damage))
        {
            _repentanceStarted = true;
            events.Reset();
            events.ScheduleEvent(EVENT_REPENTANCE, 1ms);
        }
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_PULL_PLAYERS_BACK)
            return;

        me->RemoveAurasDueToSpell(SPELL_REPENTANCE);
        me->SetReactState(REACT_AGGRESSIVE);
        summons.DespawnEntry(NPC_SOUL_FRAGMENT);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SOUL_SEVER);
        summons.DoAction(ACTION_PULL_PLAYERS_BACK, EntryCheckPredicate(NPC_REPENTANCE));

        if (Creature* blaze = instance->GetCreature(DATA_BLAZE_OF_THE_HEAVENS))
            if (blaze->IsAIEnabled())
                blaze->AI()->DoAction(ACTION_RESUME_COMBAT);

        if (Unit* victim = me->GetVictim())
            AttackStart(victim);

        events.ScheduleEvent(EVENT_FIFTY_LASHINGS, 2s);
        events.ScheduleEvent(EVENT_PLAGUE_OF_AGES, 2s);
        events.ScheduleEvent(EVENT_HEAVENS_FURY, 3500ms);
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
                case EVENT_FIFTY_LASHINGS:
                    DoCastSelf(SPELL_FIFTY_LASHINGS);
                    events.Repeat(34s);
                    break;
                case EVENT_PLAGUE_OF_AGES:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 40.0f, true, false))
                        DoCast(target, SPELL_PLAGUE_OF_AGES);
                    else
                        DoCastVictim(SPELL_PLAGUE_OF_AGES);
                    events.Repeat(25s);
                    break;
                case EVENT_HEAVENS_FURY:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true, false))
                        DoCast(target, SPELL_HEAVENS_FURY);
                    else
                        DoCastVictim(SPELL_HEAVENS_FURY);
                    events.Repeat(23s);
                    break;
                case EVENT_REPENTANCE:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->StopMoving();
                    DoCastSelf(SPELL_REPENTANCE);
                    events.ScheduleEvent(EVENT_REPENTANCE_PULL, 1s);
                    if (Creature* blaze = instance->GetCreature(DATA_BLAZE_OF_THE_HEAVENS))
                        if (blaze->IsAIEnabled())
                            blaze->AI()->DoAction(ACTION_DISABLE_COMBAT);
                    break;
                case EVENT_REPENTANCE_PULL:
                    Talk(SAY_REPENTANCE);
                    DoCastSelf(SPELL_REPENTANCE_PULL);
                    events.ScheduleEvent(EVENT_REPENTANCE_STUN, 1s);
                    break;
                case EVENT_REPENTANCE_STUN:
                    DoCastAOE(SPELL_REPENTANCE_STUN);
                    events.ScheduleEvent(EVENT_REPENTANCE_KNOCKBACK, 6s);
                    break;
                case EVENT_REPENTANCE_KNOCKBACK:
                    DoCastAOE(SPELL_REPENTANCE_KNOCKBACK);
                    DoCastAOE(SPELL_REPENTANCE_PHASE_AURA);
                    DoCastSelf(SPELL_WAIL_OF_DARKNESS);
                    // A passive phoenix does not evade on its own
                    if (Creature* blaze = instance->GetCreature(DATA_BLAZE_OF_THE_HEAVENS))
                        if (blaze->IsAIEnabled() && blaze->HasReactState(REACT_PASSIVE))
                            blaze->AI()->EnterEvadeMode();
                    break;
                case EVENT_BLAZE_OF_THE_HEAVENS:
                    DoCastSelf(SPELL_BLAZE_OF_THE_HEAVENS);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool _repentanceStarted;
};

// 43817 - Repentance: the copy a player leaves behind while his spirit is pulled into the shadow realm
struct npc_barim_repentance : public NullCreatureAI
{
    npc_barim_repentance(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        PhasingHandler::AddPhaseGroup(me, PHASE_GROUP_REPENTANCE, true);
        DoCastSelf(SPELL_REPENTANCE_SCRIPT_1);
        _events.ScheduleEvent(EVENT_REPENTANCE_COPY, 2s);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_PULL_PLAYERS_BACK)
            return;

        DoCastAOE(SPELL_REPENTANCE_PULL_BACK);
        me->DespawnOrUnsummon(1500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_REPENTANCE_COPY)
            DoCastSelf(SPELL_REPENTANCE_SCRIPT_2);
    }

private:
    EventMap _events;
};

// 48904 - Blaze of the Heavens (summoner), 43926 - Veil of Twilight
struct npc_barim_phoenix_summoner : public NullCreatureAI
{
    npc_barim_phoenix_summoner(Creature* creature) : NullCreatureAI(creature), _summonBlaze(creature->GetEntry() == NPC_BLAZE_OF_THE_HEAVENS_SUMMONER) { }

    void JustAppeared() override
    {
        _events.ScheduleEvent(EVENT_GROUND_VISUAL, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GROUND_VISUAL:
                    DoCastSelf(_summonBlaze ? SPELL_BLAZE_OF_THE_HEAVENS_GROUND_EFFECT : SPELL_VEIL_OF_DARKNESS_GROUND_EFFECT);
                    _events.ScheduleEvent(EVENT_SUMMON_PHOENIX, 1s);
                    break;
                case EVENT_SUMMON_PHOENIX:
                    DoCastSelf(_summonBlaze ? SPELL_BLAZE_OF_THE_HEAVENS_SUMMON : SPELL_VEIL_OF_DARKNESS_SUMMON);
                    _events.ScheduleEvent(EVENT_REMOVE_ALL_AURAS, 5s);
                    break;
                case EVENT_REMOVE_ALL_AURAS:
                    me->RemoveAllAuras();
                    me->DespawnOrUnsummon(5s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _summonBlaze;
};

// 43927 - Harbinger of Darkness: killing it ends Repentance
struct npc_barim_harbinger_of_darkness : public ScriptedAI
{
    npc_barim_harbinger_of_darkness(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        DoZoneInCombat();
        DoCastSelf(SPELL_BIRTH);
        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 2);
        _events.ScheduleEvent(EVENT_ENABLE_ATTACKS, 2500ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_WAIL_OF_DARKNESS_END, true);
        me->DespawnOrUnsummon(1500ms);

        if (!_instance)
            return;

        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        if (Creature* barim = _instance->GetCreature(BOSS_HIGH_PROPHET_BARIM))
            if (barim->IsAIEnabled())
                barim->AI()->DoAction(ACTION_PULL_PLAYERS_BACK);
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
                case EVENT_ENABLE_ATTACKS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    _events.ScheduleEvent(EVENT_WAIL_OF_DARKNESS, 5s);
                    _events.ScheduleEvent(EVENT_SOUL_SEVER, 3500ms);
                    break;
                case EVENT_WAIL_OF_DARKNESS:
                    DoCastAOE(SPELL_WAIL_OF_DARKNESS_DAMAGE);
                    _events.Repeat(2500ms);
                    break;
                case EVENT_SOUL_SEVER:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true, false))
                        DoCast(target, SPELL_SOUL_SEVER);
                    else
                        DoCastVictim(SPELL_SOUL_SEVER);
                    _events.Repeat(11s);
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
    InstanceScript* _instance;
};

// 48906 - Blaze of the Heavens (heroic): turns into an egg instead of dying and is reborn when healed back to full
struct npc_barim_blaze_of_the_heavens : public ScriptedAI
{
    npc_barim_blaze_of_the_heavens(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _transformed(false) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_BIRTH);
        _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 1s);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 2);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        ScriptedAI::EnterEvadeMode(why);
        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _events.Reset();
    }

    void JustSummoned(Creature* summon) override
    {
        // Fire trails: cleaned up by Barim and visible from inside Repentance as well
        if (_instance)
            if (Creature* barim = _instance->GetCreature(BOSS_HIGH_PROPHET_BARIM))
                if (barim->IsAIEnabled())
                    barim->AI()->JustSummoned(summon);

        PhasingHandler::AddPhaseGroup(summon, PHASE_GROUP_REPENTANCE, true);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (damage < me->GetHealth())
            return;

        if (!_transformed)
        {
            _transformed = true;
            DoCastSelf(SPELL_TRANSFORM);
            _events.CancelEvent(EVENT_SUMMON_FIRE_TRAIL);
            me->RemoveAurasDueToSpell(SPELL_BLAZE_OF_THE_HEAVENS_PERIODIC_AURA);
            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
        }

        // The Blaze of the Heavens cannot die
        damage = me->GetHealth() - 1;
    }

    void HealReceived(Unit* /*healer*/, uint32& heal) override
    {
        if (_transformed && me->HealthAbovePctHealed(99, heal))
        {
            _transformed = false;
            me->RemoveAurasDueToSpell(SPELL_TRANSFORM);
            DoCastSelf(SPELL_BIRTH);
            _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 1s);
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_DISABLE_COMBAT:
                me->SetHomePosition(me->GetPosition());
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                _events.CancelEvent(EVENT_SUMMON_FIRE_TRAIL);
                me->RemoveAurasDueToSpell(SPELL_BLAZE_OF_THE_HEAVENS_PERIODIC_AURA);
                break;
            case ACTION_RESUME_COMBAT:
                if (!_transformed)
                    _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 1ms);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_transformed)
            UpdateVictim();

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENGAGE_PLAYERS:
                    DoZoneInCombat();
                    _events.ScheduleEvent(EVENT_ENABLE_ATTACKS, 500ms);
                    break;
                case EVENT_ENABLE_ATTACKS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    DoCastSelf(SPELL_BLAZE_OF_THE_HEAVENS_PERIODIC_AURA);
                    _events.ScheduleEvent(EVENT_SUMMON_FIRE_TRAIL, 1s);
                    break;
                case EVENT_SUMMON_FIRE_TRAIL:
                    DoCastSelf(SPELL_BLAZE_OF_THE_HEAVENS_FLAME);
                    _events.Repeat(5s, 6s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
    bool _transformed;
};

// 43934 - Soul Fragment: walks to the Harbinger of Darkness and heals it on arrival
struct npc_barim_soul_fragment : public NullCreatureAI
{
    npc_barim_soul_fragment(Creature* creature) : NullCreatureAI(creature), _instance(creature->GetInstanceScript()) { }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_SOUL_SEVER_SCRIPT);
        DoCastSelf(SPELL_REPENTANCE_SCRIPT_2);
        DoCastAOE(SPELL_SOUL_FRAGMENT_DUMMY);
        _events.ScheduleEvent(EVENT_MOVE_TO_HARBINGER, 5s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MOVE_TO_HARBINGER:
                case EVENT_CHECK_DISTANCE:
                {
                    Creature* harbinger = _instance ? _instance->GetCreature(DATA_HARBINGER_OF_DARKNESS) : nullptr;
                    if (!harbinger || !harbinger->IsAlive())
                    {
                        me->DespawnOrUnsummon();
                        return;
                    }

                    if (eventId == EVENT_CHECK_DISTANCE && me->IsWithinCombatRange(harbinger, 1.0f))
                    {
                        Talk(SAY_ANNOUNCE_MERGE_SOUL);
                        me->CastStop();
                        DoCastAOE(SPELL_MERGED_SOULS, true);
                        me->DespawnOrUnsummon(1s);
                        return;
                    }

                    me->GetMotionMaster()->MovePoint(0, harbinger->GetPosition());
                    _events.ScheduleEvent(EVENT_CHECK_DISTANCE, 1s);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
};

// 82637, 82640 - Plague of Ages: jumps to a player that does not carry the plague yet
class spell_barim_plague_of_ages : public SpellScript
{
public:
    explicit spell_barim_plague_of_ages(std::vector<uint32> excludeSpellIds) : _excludeSpellIds(std::move(excludeSpellIds)) { }

private:
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([&](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            if (!unit)
                return true;

            for (uint32 spellId : _excludeSpellIds)
                if (unit->HasAura(spellId))
                    return true;

            return false;
        });

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_barim_plague_of_ages::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ALLY);
    }

    std::vector<uint32> _excludeSpellIds;
};

// 81960, 82009, 82220 - Repentance / Soul Sever: the hit player casts the copy spell from EFFECT_0 on the caster
class spell_barim_repentance_script : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Player* player = GetHitPlayer())
            player->CastSpell(GetCaster(), uint32(GetEffectInfo().CalcValue()), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_barim_repentance_script::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 82168 - Repentance: players land in front of Barim instead of inside him
class spell_barim_repentance_pull : public SpellScript
{
    void HandlePull(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* barim = GetCaster();
        Player* player = GetHitPlayer();
        if (!barim || !player)
            return;

        float angle = barim->GetAbsoluteAngle(player);
        float distance = barim->GetCombatReach() * 2.0f;
        Position pos(barim->GetPositionX() + std::cos(angle) * distance, barim->GetPositionY() + std::sin(angle) * distance, barim->GetPositionZ());

        float speedXY = float(GetEffectInfo().MiscValue) * 0.1f;
        if (speedXY <= 0.0f)
            return;

        float speedZ = player->GetExactDist(pos) / speedXY * 0.5f * Movement::gravity;
        player->GetMotionMaster()->MoveJump(pos, speedXY, speedZ);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_barim_repentance_pull::HandlePull, EFFECT_0, SPELL_EFFECT_PULL_TOWARDS);
    }
};

// 81947 - Repentance: the periodic copy summon must only fire once per player
class spell_barim_repentance_stun : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (AuraEffect* effect = GetEffect(EFFECT_1))
            effect->SetPeriodic(false);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_barim_repentance_stun::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};
}

void AddSC_boss_high_prophet_barim()
{
    using namespace LostCityOfTheTolvir::HighProphetBarim;
    RegisterLostCityOfTheTolvirAI(boss_high_prophet_barim);
    RegisterLostCityOfTheTolvirAI(npc_barim_repentance);
    RegisterLostCityOfTheTolvirAI(npc_barim_phoenix_summoner);
    RegisterLostCityOfTheTolvirAI(npc_barim_harbinger_of_darkness);
    RegisterLostCityOfTheTolvirAI(npc_barim_blaze_of_the_heavens);
    RegisterLostCityOfTheTolvirAI(npc_barim_soul_fragment);
    RegisterSpellScriptWithArgs(spell_barim_plague_of_ages, "spell_barim_plague_of_ages_first", std::vector<uint32>{ SPELL_PLAGUE_OF_AGES });
    RegisterSpellScriptWithArgs(spell_barim_plague_of_ages, "spell_barim_plague_of_ages_second",
        std::vector<uint32>{ SPELL_PLAGUE_OF_AGES, SPELL_PLAGUE_OF_AGES_FIRST_LEAP });
    RegisterSpellScript(spell_barim_repentance_script);
    RegisterSpellScript(spell_barim_repentance_pull);
    RegisterSpellScript(spell_barim_repentance_stun);
}
