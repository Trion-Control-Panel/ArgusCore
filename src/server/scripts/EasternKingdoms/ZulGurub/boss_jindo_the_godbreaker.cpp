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

#include "zulgurub.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellScript.h"

enum Yells
{
    // Jin'do the Godbreaker
    SAY_INTRO                       = 0,
    SAY_AGGRO                       = 1,
    SAY_ANNOUNCE_SHADOWS_OF_HAKKAR  = 2,
    SAY_JINDO_SPIRIT_PHASE          = 3,

    // Spirit of Hakkar
    SAY_HAKKAR_IMPRISONED           = 0,
    SAY_HAKKAR_FREED                = 1,

    // Jin'do the Godbreaker (spirit world)
    SAY_JINDO_DEFEATED              = 0,

    // Shadow of Hakkar
    SAY_SHADOW_DEFEATED             = 0
};

enum Spells
{
    // Jin'do the Godbreaker
    SPELL_DRAIN_SPIRIT_ESSENCE          = 97321,
    SPELL_SPIRIT_WORLD                  = 98861,
    SPELL_VANISH                        = 97002,
    SPELL_SHADOWS_OF_HAKKAR             = 97172,
    SPELL_DEADZONE                      = 97170,
    SPELL_SHADOW_SPIKE                  = 97158,
    SPELL_CALL_SPIRIT                   = 97152,
    SPELL_TRANSFORM                     = 96716,

    // Spirit of Hakkar
    SPELL_HAKKAR_BREAKS_FREE            = 97209,

    // Hakkar's Chains
    SPELL_BRITTLE_BARRIER               = 97417,
    SPELL_HAKKARS_CHAINS                = 97022,
    SPELL_HAKKARS_CHAINS_VISUAL         = 97091,
    SPELL_ARCANE_EXPLOSION_VISUAL       = 97032,

    // Spirit Portal
    SPELL_SUMMON_SPIRIT                 = 97123
};

enum Events
{
    EVENT_TALK_INTRO = 1,
    EVENT_DRAIN_SPIRIT_ESSENCE,
    EVENT_SHADOWS_OF_HAKKAR,
    EVENT_DEADZONE,
    EVENT_ENTER_SPIRIT_WORLD,
    EVENT_TALK_SPIRIT_OF_HAKKAR,
    EVENT_SHADOW_SPIKE,
    EVENT_CALL_SPIRIT
};

enum Phases
{
    PHASE_PRE_FIGHT = 1,
    PHASE_ONE       = 2,
    PHASE_TWO       = 3
};

enum Misc
{
    POINT_ENTER_SPIRIT_WORLD        = 1,
    SOUND_SPIRIT_OF_HAKKAR_LAUGH    = 24245,
    ACTION_DESPAWN_HAKKAR_AND_JINDO = 2,
    HAKKARS_CHAINS_COUNT            = 3
};

Position const JindoPhaseTwoMovePosition                = { -11787.0f,  -1695.73f,  52.95971f, 0.0f      };
Position const JindoTheGodBreakerSpiritWorldSummonPos   = { -11786.32f, -1715.629f, 43.72891f, 1.466077f };
Position const HakkarSummonPos                          = { -11786.46f, -1690.924f, 53.01948f, 1.605703f };

// Two sets of three Hakkar's Chains positions (the 4.3.4 summon data lists the second set twice)
Position const HakkarsChainsPositions[2][HAKKARS_CHAINS_COUNT] =
{
    {
        { -11796.3f, -1659.99f, 53.0936f, 0.0f },
        { -11761.5f, -1649.87f, 52.9657f, 0.0f },
        { -11772.7f, -1676.9f,  53.0477f, 0.0f }
    },
    {
        { -11801.4f, -1678.39f, 53.0471f, 0.0f },
        { -11778.6f, -1659.42f, 53.0633f, 0.0f },
        { -11814.6f, -1652.12f, 52.9663f, 0.0f }
    }
};

struct boss_jindo_the_godbreaker : public BossAI
{
    boss_jindo_the_godbreaker(Creature* creature) : BossAI(creature, DATA_JINDO), _brokenChainsCount(0) { }

    void Reset() override
    {
        _Reset();
        _brokenChainsCount = 0;
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetUninteractible(false);
        events.SetPhase(PHASE_PRE_FIGHT);
        events.ScheduleEvent(EVENT_DRAIN_SPIRIT_ESSENCE, 1s, 0, PHASE_PRE_FIGHT);

        // Jin'do stays out of reach until two of the four high priests are dead
        if (instance->GetData(DATA_DEFEATED_HIGH_PRIESTS) < 2)
        {
            me->SetImmuneToAll(true);
            me->SetUninteractible(true);
        }
        else
            me->RemoveAurasDueToSpell(SPELL_COSMETIC_ALPHA_STATE_25);
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        SetupEncounter();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(SAY_AGGRO);
        events.SetPhase(PHASE_ONE);
        events.ScheduleEvent(EVENT_SHADOWS_OF_HAKKAR, 21s, 0, PHASE_ONE);
        events.ScheduleEvent(EVENT_DEADZONE, 13s, 0, PHASE_ONE);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SPIRIT_WORLD);
        summons.DespawnAll();
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        // The outro still needs the Spirit of Hakkar and the spirit-world Jin'do, so the summons are not despawned here
        events.Reset();
        instance->SetBossState(DATA_JINDO, DONE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        DoCastSelf(SPELL_TRANSFORM, true);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (events.IsInPhase(PHASE_TWO) || !me->HealthBelowPctDamaged(70, damage))
            return;

        events.SetPhase(PHASE_TWO);
        me->InterruptNonMeleeSpells(true);
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MovePoint(POINT_ENTER_SPIRIT_WORLD, JindoPhaseTwoMovePosition);
        Talk(SAY_JINDO_SPIRIT_PHASE);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_ENTER_SPIRIT_WORLD)
            return;

        me->SetFacingTo(1.570796f);
        me->SetUninteractible(true);
        events.ScheduleEvent(EVENT_ENTER_SPIRIT_WORLD, 1s, 0, PHASE_TWO);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_JINDO_TRIGGER:
            case NPC_SPIRIT_OF_HAKKAR:
            case NPC_SHADOW_OF_HAKKAR:
                summon->SetReactState(REACT_PASSIVE);
                break;
            case NPC_HAKKARS_CHAINS:
                summon->SetReactState(REACT_PASSIVE);
                summon->CastSpell(summon, SPELL_HAKKARS_CHAINS_VISUAL, true);
                summon->CastSpell(summon, SPELL_BRITTLE_BARRIER, true);
                summon->CastSpell(summon, SPELL_HAKKARS_CHAINS);
                summon->SetUninteractible(false);
                break;
            case NPC_TWISTED_SPIRIT:
                // Called by a Spirit Portal (forwarded by the instance script)
                if (summon->IsAIEnabled())
                    summon->AI()->DoZoneInCombat();
                break;
            default:
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_HAKKARS_CHAINS)
            return;

        summon->DespawnOrUnsummon(2s + 500ms);
        ++_brokenChainsCount;

        Creature* spirit = GetInstanceCreature(DATA_SPIRIT_OF_HAKKAR);
        if (!spirit)
            return;

        if (_brokenChainsCount < HAKKARS_CHAINS_COUNT)
        {
            spirit->PlayDirectSound(SOUND_SPIRIT_OF_HAKKAR_LAUGH);
            return;
        }

        // All chains broken: Hakkar breaks free and destroys Jin'do
        for (ObjectGuid const& guid : summons)
        {
            if (Creature* creature = ObjectAccessor::GetCreature(*me, guid))
            {
                switch (creature->GetEntry())
                {
                    case NPC_JINDO_TRIGGER:
                    case NPC_SPIRIT_OF_HAKKAR:
                    case NPC_SHADOW_OF_HAKKAR:
                    case NPC_HAKKARS_CHAINS:
                        break;
                    default:
                        if (creature->IsAlive())
                            creature->KillSelf();
                        creature->DespawnOrUnsummon(1s);
                        break;
                }
            }
        }

        if (spirit->IsAIEnabled())
            spirit->AI()->Talk(SAY_HAKKAR_FREED);
        spirit->CastSpell(spirit, SPELL_HAKKAR_BREAKS_FREE);

        spirit->m_Events.AddEventAtOffset([spirit]()
        {
            spirit->SetFacingTo(4.712389f);
        }, 1s + 500ms);

        ObjectGuid jindoGuid = me->GetGUID();
        spirit->m_Events.AddEventAtOffset([spirit, jindoGuid]()
        {
            spirit->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
            if (Creature* jindo = ObjectAccessor::GetCreature(*spirit, jindoGuid))
                if (jindo->IsAIEnabled())
                    jindo->AI()->DoAction(ACTION_DESPAWN_HAKKAR_AND_JINDO);
        }, 19s + 500ms);

        if (Creature* shadow = GetInstanceCreature(DATA_SHADOW_OF_HAKKAR))
        {
            shadow->m_Events.AddEventAtOffset([shadow]()
            {
                if (shadow->IsAIEnabled())
                    shadow->AI()->Talk(SAY_SHADOW_DEFEATED);
            }, 22s + 100ms);
            shadow->DespawnOrUnsummon(28s);
        }

        if (Creature* spiritJindo = GetInstanceCreature(DATA_JINDOR_TRIGGER))
        {
            spiritJindo->InterruptNonMeleeSpells(true);
            spiritJindo->m_Events.AddEventAtOffset([spiritJindo]()
            {
                if (spiritJindo->IsAIEnabled())
                    spiritJindo->AI()->Talk(SAY_JINDO_DEFEATED);
            }, 18s + 500ms);
        }

        me->SetUninteractible(false);
        me->KillSelf();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_TRIGGER_JINDO_INTRO:
                if (!me->IsAlive() || !me->IsUninteractible())
                    break;

                me->SetImmuneToAll(false);
                me->SetUninteractible(false);
                me->RemoveAurasDueToSpell(SPELL_COSMETIC_ALPHA_STATE_25);
                events.ScheduleEvent(EVENT_TALK_INTRO, 11s, 0, PHASE_PRE_FIGHT);
                break;
            case ACTION_DESPAWN_HAKKAR_AND_JINDO:
                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SPIRIT_WORLD);
                summons.DespawnEntry(NPC_JINDO_TRIGGER);
                summons.DespawnEntry(NPC_SPIRIT_OF_HAKKAR);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!events.IsInPhase(PHASE_PRE_FIGHT) && !UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_INTRO:
                    Talk(SAY_INTRO);
                    break;
                case EVENT_DRAIN_SPIRIT_ESSENCE:
                    DoCastSelf(SPELL_DRAIN_SPIRIT_ESSENCE);
                    events.Repeat(20s);
                    break;
                case EVENT_SHADOWS_OF_HAKKAR:
                    DoCastSelf(SPELL_SHADOWS_OF_HAKKAR);
                    Talk(SAY_ANNOUNCE_SHADOWS_OF_HAKKAR);
                    events.Repeat(19s, 20s);
                    break;
                case EVENT_DEADZONE:
                    DoCastSelf(SPELL_DEADZONE);
                    events.Repeat(19s, 20s);
                    break;
                case EVENT_ENTER_SPIRIT_WORLD:
                    // Keep every player on the threat list while Jin'do himself is out of reach
                    DoZoneInCombat();
                    DoCastAOE(SPELL_SPIRIT_WORLD);
                    DoCastSelf(SPELL_VANISH);
                    events.ScheduleEvent(EVENT_TALK_SPIRIT_OF_HAKKAR, 5s, 0, PHASE_TWO);
                    events.ScheduleEvent(EVENT_SHADOW_SPIKE, 2s + 500ms, 0, PHASE_TWO);
                    events.ScheduleEvent(EVENT_CALL_SPIRIT, 6s, 0, PHASE_TWO);
                    break;
                case EVENT_TALK_SPIRIT_OF_HAKKAR:
                    if (Creature* hakkar = GetInstanceCreature(DATA_SPIRIT_OF_HAKKAR))
                        if (hakkar->IsAIEnabled())
                            hakkar->AI()->Talk(SAY_HAKKAR_IMPRISONED);
                    break;
                case EVENT_SHADOW_SPIKE:
                    if (Creature* spiritJindo = GetInstanceCreature(DATA_JINDOR_TRIGGER))
                        spiritJindo->CastSpell(spiritJindo, SPELL_SHADOW_SPIKE);
                    events.Repeat(3s + 500ms);
                    break;
                case EVENT_CALL_SPIRIT:
                    if (Creature* spiritJindo = GetInstanceCreature(DATA_JINDOR_TRIGGER))
                        spiritJindo->CastSpell(spiritJindo, SPELL_CALL_SPIRIT);
                    events.Repeat(11s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    Creature* GetInstanceCreature(uint32 type) const
    {
        return ObjectAccessor::GetCreature(*me, instance->GetGuidData(type));
    }

    void SetupEncounter()
    {
        if (Creature* spiritJindo = DoSummon(NPC_JINDO_TRIGGER, JindoTheGodBreakerSpiritWorldSummonPos, 0s, TEMPSUMMON_MANUAL_DESPAWN))
            spiritJindo->SetReactState(REACT_PASSIVE);

        DoSummon(NPC_SPIRIT_OF_HAKKAR, HakkarSummonPos, 0s, TEMPSUMMON_MANUAL_DESPAWN);
        DoSummon(NPC_SHADOW_OF_HAKKAR, HakkarSummonPos, 0s, TEMPSUMMON_MANUAL_DESPAWN);

        for (Position const& pos : HakkarsChainsPositions[urand(0, 1)])
            DoSummon(NPC_HAKKARS_CHAINS, pos, 0s, TEMPSUMMON_MANUAL_DESPAWN);
    }

    uint8 _brokenChainsCount;
};

// 97158 - Shadow Spike
class spell_jindo_shadow_spike : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jindo_shadow_spike::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 97152 - Call Spirit
class spell_jindo_call_spirit : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_SPIRIT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), SPELL_SUMMON_SPIRIT, false);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jindo_call_spirit::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 97252 - Body Slam
class spell_jindo_body_slam : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BRITTLE_BARRIER, SPELL_ARCANE_EXPLOSION_VISUAL });
    }

    void BreakBarriers(std::list<WorldObject*>& targets)
    {
        // A Gurubashi Spirit landing on Hakkar's Chains shatters their Brittle Barrier. This has to happen at target selection:
        // while the barrier is up the chains are immune to the slam itself.
        for (WorldObject* target : targets)
        {
            Creature* chains = target->ToCreature();
            if (!chains || chains->GetEntry() != NPC_HAKKARS_CHAINS || !chains->HasAura(SPELL_BRITTLE_BARRIER))
                continue;

            chains->RemoveAurasDueToSpell(SPELL_BRITTLE_BARRIER);
            chains->CastSpell(chains, SPELL_ARCANE_EXPLOSION_VISUAL, true);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_jindo_body_slam::BreakBarriers, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
    }
};

void AddSC_boss_jindo_the_godbreaker()
{
    RegisterZulGurubCreatureAI(boss_jindo_the_godbreaker);
    RegisterSpellScript(spell_jindo_shadow_spike);
    RegisterSpellScript(spell_jindo_call_spirit);
    RegisterSpellScript(spell_jindo_body_slam);
}
