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
#include "terrace_of_endless_spring.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <iterator>
#include <limits>

enum TsulongSpells
{
    // Night phase
    SPELL_DREAD_SHADOWS             = 122767,   // periodic, triggers 122768 and 125843
    SPELL_DREAD_SHADOWS_DEBUFF      = 122768,
    SPELL_SUNBEAM_DUMMY             = 122782,   // on the Sunbeam, periodically triggers 122789
    SPELL_SUNBEAM_PROTECTION        = 122789,
    SPELL_SHADOW_BREATH             = 122752,
    SPELL_NIGHTMARES                = 122775,   // dummy, the effect value is the missile 122770
    SPELL_SHA_ACTIVE                = 122438,   // night: energize to 100 in 2 min + night sky screen effect

    // Day phase
    SPELL_GOLD_ACTIVE               = 122453,   // day: energize to 100 in 2 min + transform into the gold Tsulong
    SPELL_SUN_BREATH                = 122855,
    SPELL_SUMMON_EMBODIED_TERROR    = 122995,
    SPELL_SUMMON_SHA_PERIODIC       = 122946,   // every 18 s triggers 122952 on the Unstable Sha Targets
    SPELL_SUMMON_SHA_MISSILE        = 122953,
    SPELL_UNLEASHED_SHA_EXPLOSION   = 130008,   // Tsulong killed during the day: the raid dies

    // Heroic
    SPELL_DARK_EXPLOSION            = 130013,
    SPELL_LIGHT_OF_DAY_PERIODIC     = 123816,   // summons The Light of Day (63337) every 25 s (10 HC) / 10 s (25 HC)

    // Embodied Terror
    SPELL_TERRORIZE                 = 123011,
    SPELL_TERRORIZE_TSULONG         = 123012,
    SPELL_TINY_TERROR               = 123038,
    SPELL_TINY_TERROR_EFF           = 123026,
    SPELL_SUMMON_TINY_TERROR        = 123508,

    // Fright Spawn
    SPELL_FRIGHT                    = 123036,

    // Unstable Sha
    SPELL_INSTABILITY_DAMAGE        = 123697,
    SPELL_INSTABILITY_HEAL          = 130078,
    SPELL_UNSTABLE_BOLT             = 122881,
    SPELL_UNSTABLE_BOLT_SELF_DAMAGE = 122907
};

enum TsulongEvents
{
    // Arrival
    EVENT_FLY                       = 1,
    EVENT_FLY_SECOND_LEG,

    // Phase handling
    EVENT_SWITCH_PHASE,
    EVENT_DEFEAT_EVADE,
    EVENT_BERSERK,

    // Night
    EVENT_SPAWN_SUNBEAM,
    EVENT_SHADOW_BREATH,
    EVENT_NIGHTMARES,
    EVENT_DARK_OF_NIGHT,

    // Day
    EVENT_SUN_BREATH,
    EVENT_SUMMON_TERROR,
    EVENT_DAY_WIPE_CHECK,

    // Adds
    EVENT_TERRORIZE,
    EVENT_TERROR_DIE,
    EVENT_FRIGHT,
    EVENT_UNSTABLE_BOLT,
    EVENT_CHECK_TSULONG,
    EVENT_CHECK_SUNBEAM
};

enum TsulongEventGroups
{
    GROUP_NIGHT                     = 1,
    GROUP_DAY                       = 2
};

enum TsulongTexts
{
    SAY_INTRO                       = 0,
    SAY_AGGRO                       = 1,
    SAY_NIGHTMARES                  = 2,
    SAY_NIGHT_TO_DAY                = 3,
    SAY_DAY_TO_NIGHT                = 4,
    SAY_SLAY_DAY                    = 5,
    SAY_SLAY_NIGHT                  = 6,
    SAY_DEFEATED                    = 7,
    SAY_WIPE                        = 8,
    EMOTE_SUNBEAM                   = 9,
    EMOTE_SUMMON_TERROR             = 10,
    EMOTE_TERRORIZE                 = 11
};

enum TsulongPhases
{
    PHASE_IDLE                      = 0,    // hidden before the Protectors die, or waiting on the terrace to be pulled
    PHASE_FLY,
    PHASE_NIGHT,
    PHASE_DAY,
    PHASE_DEFEATED
};

enum TsulongPoints
{
    POINT_FLY_MIDDLE                = 1,
    POINT_FLY_HOME
};

enum TsulongActions
{
    ACTION_REGEN_COMPLETE           = 10
};

enum TsulongMisc
{
    NPC_SUNBEAM                     = 62849,
    NPC_UNSTABLE_SHA                = 62919,
    NPC_FRIGHT_SPAWN                = 62977,
    NPC_THE_DARK_OF_NIGHT           = 63346,
    NPC_TERRACE_CENTER_TRIGGER      = 63420,    // SLG Generic MoP, spawned at the center of the terrace

    DISPLAY_TSULONG_DAY             = 42533,    // creature_template 62533 / 63025 (the gold Tsulong)

    FACTION_TSULONG_DAY             = 2104,     // player side: hostile to the Sha adds, healable by players
    FACTION_TSULONG_NIGHT           = 1965      // monster side
};

// The Sha of Fear's pavilion, where the first leg of the flight starts (5.4.8 spawn of 62442), the middle of the
// flight and Tsulong's place on the terrace (the reference core's waypoints).
Position const TsulongFlightStartPos  = { -1018.35f, -2786.42f, 55.442f, 4.712f };
Position const TsulongFlightMiddlePos = { -1018.10f, -2947.431f, 50.12f };
Position const TsulongHomePos         = { -1017.841f, -3049.621f, 12.823f, 4.72f };

Position const DarkOfNightPos[] =
{
    // 10 and 25 Heroic
    { -1030.27f, -3087.59f, 12.56f },
    { -987.26f,  -3075.06f, 12.56f },
    { -987.08f,  -3023.25f, 12.56f },
    { -1036.83f, -3013.99f, 12.56f },
    { -1057.35f, -3061.36f, 12.56f },
    // 25 Heroic only
    { -1006.19f, -3086.52f, 12.56f },
    { -979.41f,  -3058.02f, 12.56f },
    { -1012.67f, -3010.40f, 12.56f },
    { -1054.45f, -3033.09f, 12.56f },
    { -1038.71f, -3070.08f, 12.56f }
};

constexpr float SUNBEAM_PROTECTION_RADIUS = 5.0f;   // radius of 122789 in the 7.3.5 LFR data; the other difficulties list 100 yd

// 62442 - Tsulong
// Night: damage him; Day: he fights the Sha on the players' side and must be healed. Health carries over (inverted)
// between the phases, which switch when his energy (Sha Active / Gold Active) reaches 100. He is defeated, never
// killed, by reaching 0 health at night or full health during the day.
struct boss_tsulong : public BossAI
{
    boss_tsulong(Creature* creature) : BossAI(creature, DATA_TSULONG), _phase(PHASE_IDLE), _arrived(false), _defeated(false),
        _exploded(false), _berserk(false), _dayOrientation(0.0f) { }

    void Reset() override
    {
        _Reset();
        KillFrightSpawns();

        _exploded = false;
        _berserk = false;
        _dayOrientation = 0.0f;

        me->SetDisableGravity(true);
        me->SetCanFly(true);
        me->SetMaxPower(POWER_ENERGY, 100);
        me->SetPower(POWER_ENERGY, 0);
        me->ApplySpellImmune(0, IMMUNITY_ID, 29166, true); // Innervate

        if (_defeated || instance->GetBossState(DATA_TSULONG) == DONE)
        {
            ApplyDefeatedState();
            return;
        }

        if (instance->GetBossState(DATA_PROTECTORS) != DONE)
        {
            // He only shows up once the Protectors are dead (ACTION_START_TSULONG_WAYPOINT)
            _phase = PHASE_IDLE;
            _arrived = false;
            me->SetVisible(false);
            me->SetReactState(REACT_PASSIVE);
            me->SetImmuneToPC(true);
            me->SetFaction(FACTION_FRIENDLY);
            return;
        }

        // Protectors dead: waiting on the terrace (after a wipe, or after a reload of the instance)
        _phase = PHASE_IDLE;
        _arrived = true;
        me->RemoveAllAuras();
        me->SetVisible(true);
        me->SetFaction(FACTION_TSULONG_NIGHT);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetHomePosition(TsulongHomePos);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_TSULONG_WAYPOINT:
                if (_arrived || _defeated || _phase == PHASE_FLY)
                    return;

                _phase = PHASE_FLY;
                if (me->GetExactDist(&TsulongFlightStartPos) > 5.0f)
                    me->NearTeleportTo(TsulongFlightStartPos);
                me->SetVisible(true);
                me->SetFaction(FACTION_TSULONG_NIGHT);
                me->SetReactState(REACT_PASSIVE);
                me->SetImmuneToPC(true);
                me->setActive(true);
                Talk(SAY_INTRO);
                events.ScheduleEvent(EVENT_FLY, 5s);
                break;
            case ACTION_REGEN_COMPLETE:
                // Sent from the regen aura's periodic tick: switch outside of the aura handler
                if (!_defeated && (_phase == PHASE_NIGHT || _phase == PHASE_DAY))
                    events.ScheduleEvent(EVENT_SWITCH_PHASE, 0s);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || _phase != PHASE_FLY)
            return;

        switch (id)
        {
            case POINT_FLY_MIDDLE:
                events.ScheduleEvent(EVENT_FLY_SECOND_LEG, 0s);
                break;
            case POINT_FLY_HOME:
                _phase = PHASE_IDLE;
                _arrived = true;
                me->SetHomePosition(TsulongHomePos);
                me->SetFacingTo(TsulongHomePos.GetOrientation());
                me->SetImmuneToPC(false);
                me->SetReactState(REACT_AGGRESSIVE);
                break;
            default:
                break;
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        if (!_arrived || _defeated)
        {
            EnterEvadeMode(EvadeReason::Other);
            return;
        }

        BossAI::JustEngagedWith(who);
        if (me->IsInEvadeMode())
            return;

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(SAY_AGGRO);
        DoZoneInCombat();
        me->SetFullHealth();
        SetPhase(PHASE_NIGHT);
        // The hard enrage hits when the third night starts (2 min per phase)
        events.ScheduleEvent(EVENT_BERSERK, 8min);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(_phase == PHASE_DAY ? SAY_SLAY_DAY : SAY_SLAY_NIGHT);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_TERRORIZE_TSULONG)
            Talk(EMOTE_TERRORIZE);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_defeated || me->IsInEvadeMode())
        {
            damage = 0;
            return;
        }

        if (_phase == PHASE_DAY)
        {
            // Killed by the Sha during the day: the Sha inside him is unleashed on the raid
            if (damage >= me->GetHealth())
            {
                damage = 0;
                if (!_exploded && attacker != me)
                {
                    _exploded = true;
                    summons.DespawnAll();
                    DoCastAOE(SPELL_UNLEASHED_SHA_EXPLOSION, true);
                }
            }
        }
        else if (_phase == PHASE_NIGHT)
        {
            if (damage >= me->GetHealth() || me->HealthBelowPctDamaged(1, damage))
            {
                damage = 0;
                HandleDefeat();
            }
        }
    }

    void HealReceived(Unit* /*healer*/, uint32& heal) override
    {
        if (_phase == PHASE_DAY && !_defeated && me->HealthAbovePctHealed(99, heal))
            HandleDefeat();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (!_defeated && _arrived)
        {
            Talk(SAY_WIPE);
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        }

        summons.DespawnAll();
        KillFrightSpawns();
        BossAI::EnterEvadeMode(why);
    }

    void JustReachedHome() override
    {
        _JustReachedHome();
    }

    void JustDied(Unit* /*killer*/) override
    {
        // Not part of the fight (the boss is defeated, not killed): only reached through an instakill / GM command
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        KillFrightSpawns();
        if (!_defeated)
        {
            _defeated = true;
            _JustDied();
        }
        else
            summons.DespawnAll();
    }

    void UpdateAI(uint32 diff) override
    {
        switch (_phase)
        {
            case PHASE_FLY:
            case PHASE_DEFEATED:
                events.Update(diff);
                while (uint32 eventId = events.ExecuteEvent())
                    ExecuteEvent(eventId);
                return;
            case PHASE_NIGHT:
                if (!UpdateVictim())
                    return;
                break;
            case PHASE_DAY:
                break;
            default:
                // Idle on the terrace: the pull goes through JustEngagedWith
                UpdateVictim();
                return;
        }

        events.Update(diff);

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
            case EVENT_FLY:
                me->GetMotionMaster()->MovePoint(POINT_FLY_MIDDLE, TsulongFlightMiddlePos, false);
                break;
            case EVENT_FLY_SECOND_LEG:
                me->GetMotionMaster()->MovePoint(POINT_FLY_HOME, TsulongHomePos, false, TsulongHomePos.GetOrientation());
                break;
            case EVENT_SWITCH_PHASE:
                if (_phase == PHASE_NIGHT)
                    SetPhase(PHASE_DAY);
                else if (_phase == PHASE_DAY)
                    SetPhase(PHASE_NIGHT);
                break;
            case EVENT_DEFEAT_EVADE:
                // Ends the combat; Reset() keeps him in the defeated state since the encounter is DONE
                EnterEvadeMode(EvadeReason::Other);
                break;
            case EVENT_BERSERK:
                _berserk = true;
                DoCastSelf(SPELL_TOES_BERSERK, true);
                break;
            case EVENT_SPAWN_SUNBEAM:
            {
                summons.DespawnEntry(NPC_SUNBEAM);
                Talk(EMOTE_SUNBEAM);

                WorldObject* center = GetClosestCreatureWithEntry(me, NPC_TERRACE_CENTER_TRIGGER, 200.0f);
                Position pos = center ? center->GetRandomNearPosition(15.0f) : me->GetRandomNearPosition(15.0f);
                me->SummonCreature(NPC_SUNBEAM, pos, TEMPSUMMON_MANUAL_DESPAWN);

                if (IsHeroic())
                    events.ScheduleEvent(EVENT_DARK_OF_NIGHT, 10s, GROUP_NIGHT);
                events.ScheduleEvent(EVENT_SPAWN_SUNBEAM, 30s, GROUP_NIGHT);
                break;
            }
            case EVENT_SHADOW_BREATH:
                DoCastVictim(SPELL_SHADOW_BREATH);
                events.ScheduleEvent(EVENT_SHADOW_BREATH, 25s, 30s, GROUP_NIGHT);
                break;
            case EVENT_NIGHTMARES:
                Talk(SAY_NIGHTMARES);
                DoCastSelf(SPELL_NIGHTMARES, true);
                events.ScheduleEvent(EVENT_NIGHTMARES, 15s, GROUP_NIGHT);
                break;
            case EVENT_DARK_OF_NIGHT:
            {
                size_t count = me->GetMap()->Is25ManRaid() ? std::size(DarkOfNightPos) : 5;
                for (size_t i = 0; i < count; ++i)
                    me->SummonCreature(NPC_THE_DARK_OF_NIGHT, DarkOfNightPos[i], TEMPSUMMON_MANUAL_DESPAWN);
                break;
            }
            case EVENT_SUN_BREATH:
                me->SetFacingTo(_dayOrientation);
                DoCastSelf(SPELL_SUN_BREATH);
                events.ScheduleEvent(EVENT_SUN_BREATH, 29s, GROUP_DAY);
                break;
            case EVENT_SUMMON_TERROR:
                Talk(EMOTE_SUMMON_TERROR);
                DoCastSelf(SPELL_SUMMON_EMBODIED_TERROR, true);
                events.ScheduleEvent(EVENT_SUMMON_TERROR, 37s, GROUP_DAY);
                break;
            case EVENT_DAY_WIPE_CHECK:
                // During the day he has no victim, so UpdateVictim() cannot detect a wipe
                if (!me->GetCombatManager().HasPvECombatWithPlayers() || !IsAnyPlayerAliveNearby())
                {
                    EnterEvadeMode(EvadeReason::NoHostiles);
                    return;
                }
                events.ScheduleEvent(EVENT_DAY_WIPE_CHECK, 2s, GROUP_DAY);
                break;
            default:
                break;
        }
    }

private:
    void SetPhase(TsulongPhases newPhase)
    {
        TsulongPhases oldPhase = _phase;
        _phase = newPhase;

        if (newPhase == PHASE_DAY)
        {
            events.CancelEventGroup(GROUP_NIGHT);

            Unit* victim = me->GetVictim();
            _dayOrientation = victim ? me->GetAbsoluteAngle(victim) : me->GetOrientation();

            me->RemoveAllAuras();
            if (_berserk)
                DoCastSelf(SPELL_TOES_BERSERK, true);

            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
            me->SetFaction(FACTION_TSULONG_DAY);
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MoveIdle();
            me->StopMoving();
            me->SetFacingTo(_dayOrientation);
            me->SetPower(POWER_ENERGY, 0);

            summons.DespawnEntry(NPC_THE_DARK_OF_NIGHT);

            DoCastSelf(SPELL_GOLD_ACTIVE, true);
            DoCastSelf(SPELL_SUMMON_SHA_PERIODIC, true);
            if (IsHeroic())
                DoCastSelf(SPELL_LIGHT_OF_DAY_PERIODIC, true);

            events.ScheduleEvent(EVENT_SUMMON_TERROR, 5s, GROUP_DAY);
            events.ScheduleEvent(EVENT_SUN_BREATH, 6s, GROUP_DAY);
            events.ScheduleEvent(EVENT_DAY_WIPE_CHECK, 2s, GROUP_DAY);

            Talk(SAY_NIGHT_TO_DAY);
            InvertHealth();
            return;
        }

        // Night
        events.CancelEventGroup(GROUP_DAY);

        me->RemoveAllAuras();
        if (_berserk)
            DoCastSelf(SPELL_TOES_BERSERK, true);

        me->SetFaction(FACTION_TSULONG_NIGHT);
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetPower(POWER_ENERGY, 0);

        DoCastSelf(SPELL_SHA_ACTIVE, true);
        DoCastSelf(SPELL_DREAD_SHADOWS, true);

        events.ScheduleEvent(EVENT_SPAWN_SUNBEAM, 2s, GROUP_NIGHT);
        events.ScheduleEvent(EVENT_SHADOW_BREATH, 10s, GROUP_NIGHT);
        events.ScheduleEvent(EVENT_NIGHTMARES, 15s, 16s, GROUP_NIGHT);

        if (oldPhase == PHASE_DAY)
        {
            Talk(SAY_DAY_TO_NIGHT);
            InvertHealth();
            me->GetMotionMaster()->Clear();
            if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat, 0))
                AttackStart(target);
        }
    }

    // What he lacks at the end of a phase is what he has at the start of the next one
    void InvertHealth()
    {
        uint64 missing = me->GetMaxHealth() - me->GetHealth();
        me->SetHealth(std::max<uint64>(missing, 1));
    }

    void HandleDefeat()
    {
        if (_defeated)
            return;

        _defeated = true;
        Talk(SAY_DEFEATED);

        events.Reset();
        scheduler.CancelAll();
        summons.DespawnAll();
        KillFrightSpawns();

        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->SetFaction(FACTION_FRIENDLY);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->SetBossState(DATA_TSULONG, DONE);

        // Called from the damage/heal hooks: leave combat on the next update
        _phase = PHASE_DEFEATED;
        events.ScheduleEvent(EVENT_DEFEAT_EVADE, 0s);
    }

    void ApplyDefeatedState()
    {
        _phase = PHASE_DEFEATED;
        _defeated = true;
        _arrived = true;

        me->RemoveAllAuras();
        me->SetVisible(true);
        me->SetFaction(FACTION_FRIENDLY);
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->SetUnitFlag(UnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED));
        me->SetDisplayId(DISPLAY_TSULONG_DAY);
        me->SetPower(POWER_ENERGY, 0);
    }

    bool IsAnyPlayerAliveNearby() const
    {
        bool found = false;
        me->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (!found && player->IsAlive() && !player->IsGameMaster() && player->IsWithinDist(me, 100.0f))
                found = true;
        });
        return found;
    }

    void KillFrightSpawns()
    {
        std::list<Creature*> frightSpawns;
        me->GetCreatureListWithEntryInGrid(frightSpawns, NPC_FRIGHT_SPAWN, 500.0f);
        for (Creature* frightSpawn : frightSpawns)
            frightSpawn->DespawnOrUnsummon();
    }

    TsulongPhases _phase;
    bool _arrived;
    bool _defeated;
    bool _exploded;
    bool _berserk;
    float _dayOrientation;
};

// 62849 - Sunbeam
struct npc_tsulong_sunbeam : public ScriptedAI
{
    npc_tsulong_sunbeam(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetObjectScale(5.0f);
        DoCastSelf(SPELL_SUNBEAM_DUMMY, true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 62969 - Embodied Terror
struct npc_tsulong_embodied_terror : public ScriptedAI
{
    npc_tsulong_embodied_terror(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _dying(false) { }

    void Reset() override
    {
        _events.Reset();
        _dying = false;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_TERRORIZE, 3s, 6s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_dying)
        {
            damage = 0;
            return;
        }

        if (damage < me->GetHealth())
            return;

        // Stay alive until Summon Tiny Terror has ticked (dead units lose the aura before it ticks)
        damage = 0;
        _dying = true;
        _events.Reset();
        me->InterruptNonMeleeSpells(false);
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true, true);
        DoCastSelf(SPELL_TINY_TERROR, true);
        _events.ScheduleEvent(EVENT_TERROR_DIE, 3500ms);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_TINY_TERROR_EFF)
            for (uint8 i = 0; i < 5; ++i)
                DoCastSelf(SPELL_SUMMON_TINY_TERROR, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_dying)
        {
            _events.Update(diff);
            if (_events.ExecuteEvent() == EVENT_TERROR_DIE)
            {
                me->KillSelf();
                me->DespawnOrUnsummon(5s);
            }
            return;
        }

        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_TERRORIZE)
        {
            // Only while Tsulong is being fought; one cast per Terror
            if (_instance && _instance->GetBossState(DATA_TSULONG) == IN_PROGRESS)
            {
                DoCastSelf(SPELL_TERRORIZE, true);
                DoCastSelf(SPELL_TERRORIZE_TSULONG, true);
            }
            else
                _events.ScheduleEvent(EVENT_TERRORIZE, 1s);
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _dying;
};

// 62977 - Fright Spawn
struct npc_tsulong_fright_spawn : public ScriptedAI
{
    npc_tsulong_fright_spawn(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_FRIGHT, 3s, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_FRIGHT)
        {
            DoCastSelf(SPELL_FRIGHT);
            _events.ScheduleEvent(EVENT_FRIGHT, 8s, 10s);
        }
    }

private:
    EventMap _events;
};

// 62919 - Unstable Sha
// Walks to Tsulong and explodes on him: damage during the day, heal during the night.
struct npc_tsulong_unstable_sha : public ScriptedAI
{
    npc_tsulong_unstable_sha(Creature* creature) : ScriptedAI(creature), _done(false) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_UNSTABLE_BOLT, 2s, 6s);
        _events.ScheduleEvent(EVENT_CHECK_TSULONG, 500ms);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _tsulongGUID = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(true);
        me->SetSpeedRate(MOVE_WALK, 0.7f);
        me->SetSpeedRate(MOVE_RUN, 0.7f);
        DoZoneInCombat();

        if (Unit* tsulong = summoner->ToUnit())
            me->GetMotionMaster()->MoveFollow(tsulong, 0.0f, 0.0f);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_done)
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHECK_TSULONG:
                {
                    Creature* tsulong = ObjectAccessor::GetCreature(*me, _tsulongGUID);
                    if (!tsulong || !tsulong->IsAlive())
                    {
                        _done = true;
                        me->DespawnOrUnsummon();
                        return;
                    }

                    if (me->IsWithinDist(tsulong, 1.0f))
                    {
                        if (tsulong->HasAura(SPELL_GOLD_ACTIVE))
                            DoCast(tsulong, SPELL_INSTABILITY_DAMAGE, true);
                        else if (tsulong->HasAura(SPELL_SHA_ACTIVE))
                            DoCast(tsulong, SPELL_INSTABILITY_HEAL, true);

                        _done = true;
                        me->DespawnOrUnsummon(100ms);
                        return;
                    }

                    _events.ScheduleEvent(EVENT_CHECK_TSULONG, 500ms);
                    break;
                }
                case EVENT_UNSTABLE_BOLT:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_UNSTABLE_BOLT);
                    _events.ScheduleEvent(EVENT_UNSTABLE_BOLT, 4s);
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
    ObjectGuid _tsulongGUID;
    bool _done;
};

// 63346 - The Dark of Night (Heroic)
// Walks to the nearest Sunbeam and puts it out.
struct npc_tsulong_dark_of_night : public ScriptedAI
{
    npc_tsulong_dark_of_night(Creature* creature) : ScriptedAI(creature), _done(false) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetSpeedRate(MOVE_WALK, 0.7f);
        me->SetSpeedRate(MOVE_RUN, 0.7f);
        _events.Reset();
        _events.ScheduleEvent(EVENT_CHECK_SUNBEAM, 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_done)
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_CHECK_SUNBEAM)
            return;

        _events.ScheduleEvent(EVENT_CHECK_SUNBEAM, 500ms);

        Creature* beam = GetClosestCreatureWithEntry(me, NPC_SUNBEAM, 200.0f);
        if (!beam)
            return;

        if (me->IsWithinDist(beam, 1.0f))
        {
            _done = true;
            DoCastAOE(SPELL_DARK_EXPLOSION, true);
            beam->DespawnOrUnsummon(100ms);
            me->DespawnOrUnsummon(100ms);
            return;
        }

        if (beam->GetGUID() != _beamGUID)
        {
            _beamGUID = beam->GetGUID();
            me->GetMotionMaster()->MoveFollow(beam, 0.0f, 0.0f);
        }
    }

private:
    EventMap _events;
    ObjectGuid _beamGUID;
    bool _done;
};

// 63337 - The Light of Day (Heroic)
// The click casts 123716 on the clicker (npc_spellclick_spells); the orb is then used up.
struct npc_tsulong_light_of_day : public ScriptedAI
{
    npc_tsulong_light_of_day(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void OnSpellClick(Unit* /*clicker*/, bool spellClickHandled) override
    {
        if (spellClickHandled)
            me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 125843 - Dread Shadows (secondary trigger of 122767; an entry target without targets of its own)
class spell_tsulong_dread_shadows_damage : public SpellScript
{
    PrepareSpellScript(spell_tsulong_dread_shadows_damage);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tsulong_dread_shadows_damage::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tsulong_dread_shadows_damage::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 122768 - Dread Shadows (players standing in a Sunbeam are immune)
class spell_tsulong_dread_shadows : public SpellScript
{
    PrepareSpellScript(spell_tsulong_dread_shadows);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || unit->HasAura(SPELL_SUNBEAM_PROTECTION);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tsulong_dread_shadows::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tsulong_dread_shadows::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 122789 - Sunbeam
class spell_tsulong_sunbeam : public SpellScript
{
    PrepareSpellScript(spell_tsulong_sunbeam);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target)
        {
            return !caster->IsWithinDist(target, SUNBEAM_PROTECTION_RADIUS);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tsulong_sunbeam::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

class spell_tsulong_sunbeam_aura : public AuraScript
{
    PrepareAuraScript(spell_tsulong_sunbeam_aura);

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_DREAD_SHADOWS_DEBUFF);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_tsulong_sunbeam_aura::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 122438 - Sha Active, 122453 - Gold Active
class spell_tsulong_sha_regen : public AuraScript
{
    PrepareAuraScript(spell_tsulong_sha_regen);

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Creature* tsulong = GetUnitOwner()->ToCreature();
        if (!tsulong || !tsulong->IsAIEnabled())
            return;

        if (tsulong->GetPower(POWER_ENERGY) >= tsulong->GetMaxPower(POWER_ENERGY))
            tsulong->AI()->DoAction(ACTION_REGEN_COMPLETE);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_tsulong_sha_regen::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_ENERGIZE);
    }
};

// 122775 - Nightmares (1 target, 3 in 25 player; the farthest first)
class spell_tsulong_nightmares : public SpellScript
{
    PrepareSpellScript(spell_tsulong_nightmares);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.sort(Trinity::ObjectDistanceOrderPred(caster, false));

        std::size_t maxTargets = caster->GetMap()->Is25ManRaid() ? 3 : 1;
        if (targets.size() > maxTargets)
            targets.resize(maxTargets);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tsulong_nightmares::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_tsulong_nightmares::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 122952 - Summon Unstable Sha (targets the Unstable Sha Targets, 62962, via conditions)
class spell_tsulong_summon_unstable_sha : public SpellScript
{
    PrepareSpellScript(spell_tsulong_summon_unstable_sha);

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_SUMMON_SHA_MISSILE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_tsulong_summon_unstable_sha::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 123011 - Terrorize (2 targets, 5 in 25 player)
class spell_tsulong_terrorize : public SpellScript
{
    PrepareSpellScript(spell_tsulong_terrorize);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        std::size_t maxTargets = GetCaster()->GetMap()->Is25ManRaid() ? 5 : 2;
        Trinity::Containers::RandomResize(targets, maxTargets);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_tsulong_terrorize::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 123018 - Terrorize (percent of the target's current health, at least 10000)
class spell_tsulong_terrorize_damage : public SpellScript
{
    PrepareSpellScript(spell_tsulong_terrorize_damage);

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        uint64 damage = std::max<uint64>(target->CountPctFromCurHealth(GetEffectValue()), 10000);
        SetHitDamage(int32(std::min<uint64>(damage, uint64(std::numeric_limits<int32>::max()))));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_tsulong_terrorize_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 122881 - Unstable Bolt (costs the Unstable Sha 15% of its health)
class spell_tsulong_unstable_bolt : public SpellScript
{
    PrepareSpellScript(spell_tsulong_unstable_bolt);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNSTABLE_BOLT_SELF_DAMAGE });
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_UNSTABLE_BOLT_SELF_DAMAGE, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_tsulong_unstable_bolt::HandleAfterCast);
    }
};

void AddSC_boss_tsulong()
{
    RegisterTerraceOfEndlessSpringCreatureAI(boss_tsulong);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_tsulong_sunbeam);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_tsulong_embodied_terror);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_tsulong_fright_spawn);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_tsulong_unstable_sha);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_tsulong_dark_of_night);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_tsulong_light_of_day);
    RegisterSpellScript(spell_tsulong_dread_shadows_damage);
    RegisterSpellScript(spell_tsulong_dread_shadows);
    RegisterSpellAndAuraScriptPair(spell_tsulong_sunbeam, spell_tsulong_sunbeam_aura);
    RegisterSpellScript(spell_tsulong_sha_regen);
    RegisterSpellScript(spell_tsulong_nightmares);
    RegisterSpellScript(spell_tsulong_summon_unstable_sha);
    RegisterSpellScript(spell_tsulong_terrorize);
    RegisterSpellScript(spell_tsulong_terrorize_damage);
    RegisterSpellScript(spell_tsulong_unstable_bolt);
}
