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
#include "temple_of_jade_serpent.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

enum LiuSpells
{
    SPELL_POSSESSED_BY_SHA          = 110164,
    SPELL_DUST_VISUAL               = 110518,
    SPELL_SERPENT_STRIKE            = 106823,
    SPELL_SERPENT_KICK              = 106856,
    SPELL_JADE_ESSENCE              = 106797,
    SPELL_JADE_SERPENT_STRIKE       = 106841,
    SPELL_JADE_SERPENT_KICK         = 106864,
    SPELL_SUMMON_JADE_SERPENT       = 106895,
    SPELL_JADE_SOUL                 = 106909,
    SPELL_TRANSFORM_VISUAL          = 74620,

    // Dragon Wave
    SPELL_SERPENT_WAVE_VISUAL       = 106939,
    SPELL_JADE_SERPENT_WAVE_VISUAL  = 107002,
    SPELL_SERPENT_WAVE_PERIODIC     = 106959,
    SPELL_JADE_FIRE_SUMMON          = 107103,

    // Jade Fire
    SPELL_JADE_FIRE_PERIODIC        = 107108,

    // Yu'lon
    SPELL_JADE_FIRE                 = 107045,
    SPELL_CLEANSING_BREATH          = 132387,

    // Trash
    SPELL_SHADOWS_OF_DOUBT          = 110099,
    SPELL_SHATTERED_RESOLVE         = 110125,
    SPELL_SHA_SCREECH               = 122527
};

enum LiuTexts
{
    SAY_AGGRO                       = 0,
    SAY_DEATH                       = 1,
    SAY_JADE_PHASE                  = 2,
    SAY_YU_LON                      = 3,
    SAY_INTRO                       = 4,
    SAY_KILL                        = 5,
    SAY_KILL_2                      = 6
};

enum LiuEvents
{
    EVENT_SERPENT_STRIKE            = 1,
    EVENT_SERPENT_KICK,
    EVENT_SERPENT_WAVE,
    EVENT_SUMMON_YU_LON,
    EVENT_JADE_SOUL,

    // Yu'lon
    EVENT_YU_LON_JADE_FIRE,

    // Dragon Wave
    EVENT_DRAGON_WAVE_JADE_FIRE,

    // Trash
    EVENT_SPELL_1,
    EVENT_SPELL_2
};

enum LiuPhases
{
    PHASE_SERPENT                   = 1,
    PHASE_JADE_SERPENT,
    PHASE_YU_LON,
    PHASE_CLEANSED
};

enum LiuMisc
{
    DISPLAY_INVISIBLE_STALKER       = 11686,
    POINT_DRAGON_WAVE               = 1
};

struct DragonWavePath
{
    Position Start;
    Position End;
};

std::array<DragonWavePath, 4> const DragonWavePaths =
{ {
    { { 932.775f, -2548.743f, 179.821f, 1.254f }, { 939.796f, -2530.586f, 179.941f } },
    { { 940.014f, -2564.114f, 179.821f, 5.978f }, { 957.711f, -2570.030f, 179.941f } },
    { { 925.971f, -2572.423f, 179.821f, 4.395f }, { 919.606f, -2591.245f, 179.941f } },
    { { 918.923f, -2557.356f, 179.821f, 2.821f }, { 901.839f, -2551.843f, 179.941f } }
} };

// 56732 - Liu Flameheart
struct boss_liu_flameheart : public BossAI
{
    boss_liu_flameheart(Creature* creature) : BossAI(creature, BOSS_LIU_FLAMEHEART), _phase(PHASE_SERPENT) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        if (instance->GetBossState(BOSS_LIU_FLAMEHEART) == DONE)
            return;

        DoCastSelf(SPELL_POSSESSED_BY_SHA, true);
        DoCastSelf(SPELL_DUST_VISUAL, true);
        Talk(SAY_INTRO);
    }

    void Reset() override
    {
        _Reset();

        me->ApplySpellImmune(0, IMMUNITY_DAMAGE, SPELL_SCHOOL_MASK_ALL, false);
        me->SetUninteractible(false);
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->RemoveAurasDueToSpell(SPELL_JADE_ESSENCE);
        me->RemoveAurasDueToSpell(SPELL_JADE_SOUL);

        if (instance->GetBossState(BOSS_LIU_FLAMEHEART) == DONE)
        {
            _phase = PHASE_CLEANSED;
            return;
        }

        _phase = PHASE_SERPENT;
        me->SetReactState(REACT_AGGRESSIVE);
        if (!me->HasAura(SPELL_POSSESSED_BY_SHA))
            DoCastSelf(SPELL_POSSESSED_BY_SHA, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_SERPENT_STRIKE, 5s);
        events.ScheduleEvent(EVENT_SERPENT_KICK, 5s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_phase == PHASE_CLEANSED)
            return;

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(urand(0, 1) ? SAY_KILL : SAY_KILL_2);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_phase == PHASE_SERPENT && me->HealthBelowPctDamaged(70, damage))
        {
            _phase = PHASE_JADE_SERPENT;
            DoCastSelf(SPELL_JADE_ESSENCE, true);
            Talk(SAY_JADE_PHASE);
            events.Reset();
            events.ScheduleEvent(EVENT_SERPENT_STRIKE, 5s);
            events.ScheduleEvent(EVENT_SERPENT_KICK, 10s);
        }
        else if (_phase == PHASE_JADE_SERPENT && me->HealthBelowPctDamaged(30, damage))
        {
            _phase = PHASE_YU_LON;
            Talk(SAY_YU_LON);
            events.Reset();
            events.ScheduleEvent(EVENT_SUMMON_YU_LON, 500ms);
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* killer) override
    {
        BossAI::SummonedCreatureDies(summon, killer);

        if (summon->GetEntry() == NPC_YU_LON && _phase == PHASE_YU_LON)
            Cleanse();
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SERPENT_STRIKE:
            {
                bool jade = _phase == PHASE_JADE_SERPENT;
                DoCastVictim(jade ? SPELL_JADE_SERPENT_STRIKE : SPELL_SERPENT_STRIKE);

                // The strike throws back everyone standing next to her
                Position const origin = me->GetPosition();
                me->GetMap()->DoOnPlayers([this, &origin](Player* player)
                {
                    if (player->IsAlive() && !player->IsGameMaster() && player->GetExactDist2d(me) < 10.0f)
                        player->KnockbackFrom(origin, 10.0f, 10.0f);
                });

                events.ScheduleEvent(EVENT_SERPENT_WAVE, 4s);
                events.Repeat(10s);
                break;
            }
            case EVENT_SERPENT_KICK:
                DoCastVictim(_phase == PHASE_JADE_SERPENT ? SPELL_JADE_SERPENT_KICK : SPELL_SERPENT_KICK);
                events.Repeat(10s);
                break;
            case EVENT_SERPENT_WAVE:
            {
                bool jade = _phase == PHASE_JADE_SERPENT;
                for (DragonWavePath const& path : DragonWavePaths)
                {
                    TempSummon* wave = me->SummonCreature(NPC_DRAGON_WAVE, path.Start, TEMPSUMMON_TIMED_DESPAWN, 3200ms);
                    if (!wave)
                        continue;

                    wave->SetDisplayId(DISPLAY_INVISIBLE_STALKER);
                    wave->CastSpell(wave, jade ? SPELL_JADE_SERPENT_WAVE_VISUAL : SPELL_SERPENT_WAVE_VISUAL, true);
                    wave->CastSpell(wave, SPELL_SERPENT_WAVE_PERIODIC, true);
                    wave->GetMotionMaster()->MovePoint(POINT_DRAGON_WAVE, path.End);
                    if (jade && wave->IsAIEnabled())
                        wave->AI()->DoAction(ACTION_DRAGON_WAVE_JADE);
                }
                break;
            }
            case EVENT_SUMMON_YU_LON:
                DoCastSelf(SPELL_SUMMON_JADE_SERPENT, true);
                DoCastSelf(SPELL_JADE_SOUL, true);
                me->SetUninteractible(true);
                me->ApplySpellImmune(0, IMMUNITY_DAMAGE, SPELL_SCHOOL_MASK_ALL, true);
                me->SetReactState(REACT_PASSIVE);
                me->AttackStop();
                me->SetControlled(true, UNIT_STATE_ROOT);
                events.ScheduleEvent(EVENT_JADE_SOUL, 3s);
                break;
            case EVENT_JADE_SOUL:
                DoCastSelf(SPELL_JADE_SOUL, true);
                events.Repeat(2500ms);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_phase == PHASE_CLEANSED)
            return;

        BossAI::UpdateAI(diff);
    }

private:
    // Yu'lon is defeated: the sha leaves Liu and the encounter is over
    void Cleanse()
    {
        _phase = PHASE_CLEANSED;
        events.Reset();
        summons.DespawnAll();

        me->RemoveAurasDueToSpell(SPELL_JADE_ESSENCE);
        me->RemoveAurasDueToSpell(SPELL_JADE_SOUL);
        me->RemoveAurasDueToSpell(SPELL_POSSESSED_BY_SHA);
        DoCastSelf(SPELL_TRANSFORM_VISUAL, true);
        Talk(SAY_DEATH);

        me->ApplySpellImmune(0, IMMUNITY_DAMAGE, SPELL_SCHOOL_MASK_ALL, false);
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->SetFaction(FACTION_FRIENDLY);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->CombatStop(true);
        me->GetThreatManager().ClearAllThreat();
        me->SetUninteractible(false);

        instance->SetBossState(BOSS_LIU_FLAMEHEART, DONE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    uint8 _phase;
};

// 56762 - Yu'lon
struct npc_yu_lon : public ScriptedAI
{
    npc_yu_lon(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_YU_LON_JADE_FIRE, 100ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(SPELL_CLEANSING_BREATH, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_YU_LON_JADE_FIRE)
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                DoCast(target, SPELL_JADE_FIRE);
            _events.Repeat(1700ms);
        }
    }

private:
    EventMap _events;
};

// 56789 - Dragon Wave: in the Jade Serpent phase the wave leaves Jade Fire behind
struct npc_liu_dragon_wave : public ScriptedAI
{
    npc_liu_dragon_wave(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_DRAGON_WAVE_JADE)
            _events.ScheduleEvent(EVENT_DRAGON_WAVE_JADE_FIRE, 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_DRAGON_WAVE_JADE_FIRE)
        {
            DoCastSelf(SPELL_JADE_FIRE_SUMMON, true);
            _events.Repeat(1s);
        }
    }

private:
    EventMap _events;
};

// 56893 - Jade Fire
struct npc_liu_jade_fire : public ScriptedAI
{
    npc_liu_jade_fire(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetFaction(FACTION_MONSTER);
        me->SetDisplayId(DISPLAY_INVISIBLE_STALKER);
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_JADE_FIRE_PERIODIC, true);
        me->DespawnOrUnsummon(5s);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 57109 - Minion of Doubt
struct npc_minion_of_doubt : public ScriptedAI
{
    npc_minion_of_doubt(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SPELL_1, 2s);
        _events.ScheduleEvent(EVENT_SPELL_2, 4s);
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
                case EVENT_SPELL_1:
                    DoCastVictim(SPELL_SHADOWS_OF_DOUBT);
                    _events.Repeat(5s);
                    break;
                case EVENT_SPELL_2:
                    DoCastVictim(SPELL_SHATTERED_RESOLVE);
                    _events.Repeat(5s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 58319, 59598 - Lesser Sha
struct npc_lesser_sha : public ScriptedAI
{
    npc_lesser_sha(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SPELL_1, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_SPELL_1)
        {
            DoCastVictim(SPELL_SHA_SCREECH);
            _events.Repeat(5s);
        }
    }

private:
    EventMap _events;
};

void AddSC_boss_liu_flameheart()
{
    RegisterTempleOfJadeSerpentCreatureAI(boss_liu_flameheart);
    RegisterTempleOfJadeSerpentCreatureAI(npc_yu_lon);
    RegisterTempleOfJadeSerpentCreatureAI(npc_liu_dragon_wave);
    RegisterTempleOfJadeSerpentCreatureAI(npc_liu_jade_fire);
    RegisterTempleOfJadeSerpentCreatureAI(npc_minion_of_doubt);
    RegisterTempleOfJadeSerpentCreatureAI(npc_lesser_sha);
}
