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
#include "heart_of_fear.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum UnsokSpells
{
    // Amber-Shaper Un'sok
    SPELL_AMBER_SCALPEL             = 121994,   // Channel on the scalpel, triggers 121995 every 250 ms
    SPELL_AMBER_SCALPEL_DAMAGE      = 121995,
    SPELL_CONCENTRATED_MUTATION     = 122556,
    SPELL_DRAW_POWER                = 122547,   // Triggers Grow (122555) every 250 ms for 4 secs
    SPELL_PARASITIC_GROWTH          = 121949,
    SPELL_RESHAPED                  = 122784,   // "You are being transformed" stun, precedes Reshape Life
    SPELL_AMBER_CARAPACE            = 122540,
    SPELL_VOLATILE_AMBER            = 123014,
    SPELL_UNSOK_BONUS               = 132198,

    // Living Amber
    SPELL_LIVING_AMBER_BURST        = 122532,
    SPELL_PERMANENT_FEIGN_DEATH     = 70628,    // Normal: stays down
    SPELL_TEMP_FEIGN_DEATH          = 126009,   // Heroic: reforms unless consumed
    SPELL_RESURRECT_VISUAL          = 58854,
    SPELL_BURNING_AMBER             = 122503,   // Periodic trigger of 122504 (damage around the corpse)

    // Mutated Construct (player and creature)
    SPELL_AMBER_EXPLOSION           = 122398,
    SPELL_SMASH                     = 122960,

    // Amber Monstrosity
    SPELL_MASSIVE_STOMP             = 122408,
    SPELL_MONSTROSITY_EXPLOSION     = 122402,
    SPELL_RIDE_MONSTROSITY          = 43671,
    SPELL_GRAB                      = 122415,
    SPELL_FLING                     = 122413,
    SPELL_FLING_FLYING              = 122420,   // Jump, the engine casts Rough Landing (122457) on arrival

    // Amber Pool Stalker
    SPELL_BUBBLING_AMBER            = 122977,
    SPELL_POOL_DRAW_POWER           = 122551,
    SPELL_BURNING_POOL              = 123020,
    SPELL_VOLATILE_AMBER_HEAL       = 123198,

    // Amber Globule
    SPELL_AMBER_BEACON              = 125502,
    SPELL_AMBERGEDDON               = 125508
};

enum UnsokEvents
{
    // Un'sok
    EVENT_UNSOK_BERSERK             = 1,
    EVENT_UNSOK_AMBER_SCALPEL,
    EVENT_UNSOK_PARASITIC_GROWTH,
    EVENT_UNSOK_RESHAPE_LIFE,
    EVENT_UNSOK_RESHAPE_ACTIVE,
    EVENT_UNSOK_AMBER_GLOBULE,

    // Adds
    EVENT_UNSOK_VOLATILE_AMBER,
    EVENT_UNSOK_AMBER_RESURRECT,
    EVENT_UNSOK_CONSTRUCT_EXPLOSION,
    EVENT_UNSOK_SMASH,
    EVENT_UNSOK_MASSIVE_STOMP,
    EVENT_UNSOK_MONSTROSITY_EXPLOSION,
    EVENT_UNSOK_GRAB,
    EVENT_UNSOK_FLING
};

enum UnsokTexts
{
    TALK_UNSOK_INTRO                = 0,
    TALK_UNSOK_AGGRO                = 1,
    TALK_UNSOK_SCALPEL              = 2,
    TALK_UNSOK_RESHAPE              = 3,
    TALK_UNSOK_RESHAPE2             = 4,
    TALK_UNSOK_PHASE2               = 5,
    TALK_UNSOK_PHASE3               = 6,
    TALK_UNSOK_SLAY                 = 7,
    TALK_UNSOK_DEATH                = 8
};

enum UnsokActions
{
    ACTION_UNSOK_AMBER_POOL         = 1,
    ACTION_UNSOK_END_POOL,
    ACTION_UNSOK_AMBER_CONSUMED,
    ACTION_UNSOK_LAUNCH_LAST_PHASE
};

enum UnsokCreatures
{
    NPC_AMBER_SCALPEL               = 62510,
    NPC_LIVING_AMBER                = 62691,
    NPC_MUTATED_CONSTRUCT           = 62701,
    NPC_AMBER_MONSTROSITY           = 62711,
    NPC_AMBER_POOL_STALKER          = 62762,
    NPC_AMBER_GLOBULE               = 64283
};

enum UnsokMisc
{
    POINT_UNSOK_ROOM_CENTER         = 1,
    DATA_UNSOK_GRAB_TARGET          = 1,
    FACTION_AMBER_SCALPEL           = 2577,     // Faction Reshape Life gives to mutated players
    MAX_LIVING_AMBER                = 7,
    UNSOK_WILLPOWER_DRAIN           = 2         // Willpower lost by each mutated player every second
};

Position const AmberMonstrosityPos  = { -2549.87f, 770.0f, 582.92f, 0.0f };
Position const UnsokRoomCenterPos   = { -2479.44f, 700.0f, 580.10f, 0.0f };

// The four amber pools in the corners of the Amber Research Sanctum
Position const AmberPoolPos[4] =
{
    { -2409.33f, 630.0f, 582.92f, 0.0f },
    { -2549.87f, 770.0f, 582.92f, 0.0f },
    { -2409.33f, 770.0f, 582.92f, 0.0f },
    { -2549.87f, 630.0f, 582.92f, 0.0f }
};

static bool IsValidUnsokPlayer(Player const* player)
{
    return player && player->IsAlive() && !player->IsGameMaster();
}

// 62511 - Amber-Shaper Un'sok
struct boss_unsok : public BossAI
{
    boss_unsok(Creature* creature) : BossAI(creature, DATA_UNSOK), _phase(0), _introDone(false), _mutatedTasksStarted(false), _lastPhaseLaunched(false)
    {
    }

    void Reset() override
    {
        _Reset();
        _phase = 0;
        _reshapedGuid.Clear();
        _scalpelTargetGuid.Clear();
        _mutatedTasksStarted = false;
        _lastPhaseLaunched = false;
        me->SetReactState(REACT_AGGRESSIVE);
    }

    bool IsTrashAlive() const
    {
        return GetClosestCreatureWithEntry(me, NPC_COAGULATED_AMBER, 200.0f) || GetClosestCreatureWithEntry(me, NPC_COAGULATED_AMBER2, 200.0f)
            || GetClosestCreatureWithEntry(me, NPC_SRATHIK_POOLTENDER, 200.0f);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_introDone && who->GetTypeId() == TYPEID_PLAYER && !who->ToPlayer()->IsGameMaster() && me->IsWithinDistInMap(who, 40.0f))
        {
            _introDone = true;
            Talk(TALK_UNSOK_INTRO);
        }

        BossAI::MoveInLineOfSight(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        // The amber trash of the sanctum must be cleared first
        if (IsTrashAlive())
        {
            EnterEvadeMode(EvadeReason::SequenceBreak);
            return;
        }

        BossAI::JustEngagedWith(who);
        if (!me->IsInCombat())
            return;

        _phase = 1;
        Talk(TALK_UNSOK_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        SummonMissingPools();

        events.ScheduleEvent(EVENT_UNSOK_BERSERK, 9min);
        events.ScheduleEvent(EVENT_UNSOK_AMBER_SCALPEL, 15s);
        events.ScheduleEvent(EVENT_UNSOK_PARASITIC_GROWTH, 10s);
        events.ScheduleEvent(EVENT_UNSOK_RESHAPE_LIFE, 40s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        CleanupEncounter();
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        Talk(TALK_UNSOK_DEATH);
        CleanupEncounter();
        BossAI::JustDied(killer);

        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                DoCast(player, SPELL_UNSOK_BONUS, true);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(TALK_UNSOK_SLAY);
    }

    void JustSummoned(Creature* summon) override
    {
        switch (summon->GetEntry())
        {
            case NPC_AMBER_SCALPEL:
                summons.Summon(summon);
                if (Player* target = ObjectAccessor::GetPlayer(*me, _scalpelTargetGuid))
                    summon->GetMotionMaster()->MoveFollow(target, 0.0f);
                Talk(TALK_UNSOK_SCALPEL);
                DoCast(summon, SPELL_AMBER_SCALPEL, true);
                break;
            case NPC_AMBER_POOL_STALKER:
            case NPC_AMBER_GLOBULE:
                // Not fighting creatures
                summons.Summon(summon);
                break;
            default:
                BossAI::JustSummoned(summon);
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        // The Amber Monstrosity just died: Un'sok walks to the room center and draws power from the pools
        if (summon->GetEntry() != NPC_AMBER_MONSTROSITY || _phase != 2)
            return;

        _phase = 3;
        Talk(TALK_UNSOK_PHASE3);
        events.CancelEvent(EVENT_UNSOK_AMBER_SCALPEL);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();

        ForEachPool(ACTION_UNSOK_AMBER_POOL);

        me->GetMotionMaster()->MovePoint(POINT_UNSOK_ROOM_CENTER, UnsokRoomCenterPos);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_UNSOK_ROOM_CENTER)
            DoCastSelf(SPELL_DRAW_POWER);
    }

    void DoAction(int32 action) override
    {
        // Sent by Draw Power: the third phase really begins here
        if (action != ACTION_UNSOK_LAUNCH_LAST_PHASE || _phase != 3 || _lastPhaseLaunched)
            return;

        _lastPhaseLaunched = true;
        me->RemoveAurasDueToSpell(SPELL_AMBER_CARAPACE);
        me->SetReactState(REACT_AGGRESSIVE);
        DoCastSelf(SPELL_CONCENTRATED_MUTATION, true);
        events.RescheduleEvent(EVENT_UNSOK_RESHAPE_LIFE, 15s);
        if (IsHeroic())
            events.ScheduleEvent(EVENT_UNSOK_AMBER_GLOBULE, 15s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_phase == 1 && me->HealthBelowPctDamaged(70, damage))
        {
            _phase = 2;
            Talk(TALK_UNSOK_PHASE2);
            DoCastSelf(SPELL_AMBER_CARAPACE, true);
            me->SummonCreature(NPC_AMBER_MONSTROSITY, AmberMonstrosityPos);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        // Willpower and Amber Explosion of the mutated players do not wait for Un'sok's own casts
        scheduler.Update(diff);
        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_UNSOK_AMBER_SCALPEL:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true))
                    {
                        _scalpelTargetGuid = target->GetGUID();
                        if (TempSummon* scalpel = me->SummonCreature(NPC_AMBER_SCALPEL, target->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 11s))
                            scalpel->SetFaction(FACTION_AMBER_SCALPEL);
                    }
                    events.ScheduleEvent(EVENT_UNSOK_AMBER_SCALPEL, 50s);
                    break;
                case EVENT_UNSOK_PARASITIC_GROWTH:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true))
                        DoCast(target, SPELL_PARASITIC_GROWTH, true);
                    events.ScheduleEvent(EVENT_UNSOK_PARASITIC_GROWTH, 50s);
                    break;
                case EVENT_UNSOK_RESHAPE_LIFE:
                    if (Unit* target = SelectReshapeTarget())
                    {
                        _reshapedGuid = target->GetGUID();
                        Talk(TALK_UNSOK_RESHAPE);
                        DoCast(target, SPELL_RESHAPED);
                        events.ScheduleEvent(EVENT_UNSOK_RESHAPE_ACTIVE, 1800ms);
                    }
                    if (_phase < 3)
                        events.ScheduleEvent(EVENT_UNSOK_RESHAPE_LIFE, 50s);
                    break;
                case EVENT_UNSOK_RESHAPE_ACTIVE:
                    if (Player* target = ObjectAccessor::GetPlayer(*me, _reshapedGuid))
                    {
                        // Reshape Life only aims at Un'sok's channel target, which he does not have here: apply it directly
                        if (target->IsAlive() && !target->HasAura(SPELL_RESHAPE_LIFE) && me->AddAura(SPELL_RESHAPE_LIFE, target))
                        {
                            Talk(TALK_UNSOK_RESHAPE2);
                            target->SetPower(POWER_ALTERNATE_POWER, target->GetMaxPower(POWER_ALTERNATE_POWER));
                            StartMutatedTasks();
                        }
                    }
                    _reshapedGuid.Clear();
                    break;
                case EVENT_UNSOK_AMBER_GLOBULE:
                {
                    std::vector<uint8> pools = { 0, 1, 2, 3 };
                    Trinity::Containers::RandomResize(pools, 2);
                    for (uint8 pool : pools)
                        me->SummonCreature(NPC_AMBER_GLOBULE, AmberPoolPos[pool]);
                    events.ScheduleEvent(EVENT_UNSOK_AMBER_GLOBULE, 30s, 45s);
                    break;
                }
                case EVENT_UNSOK_BERSERK:
                    DoCastSelf(SPELL_HOF_BERSERK, true);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    Unit* SelectReshapeTarget()
    {
        // Phase 1: only the current tank
        if (_phase == 1)
        {
            Unit* victim = me->GetVictim();
            if (victim && victim->GetTypeId() == TYPEID_PLAYER && !victim->HasAura(SPELL_RESHAPE_LIFE))
                return victim;
            return nullptr;
        }

        return SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true, true, -int32(SPELL_RESHAPE_LIFE));
    }

    void StartMutatedTasks()
    {
        if (_mutatedTasksStarted)
            return;

        _mutatedTasksStarted = true;

        // Every second each mutated player loses willpower. Out of willpower, the player dies and the construct goes rogue.
        scheduler.Schedule(1s, [this](TaskContext context)
        {
            for (MapReference const& ref : me->GetMap()->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (!IsValidUnsokPlayer(player) || !player->HasAura(SPELL_RESHAPE_LIFE))
                    continue;

                player->ModifyPower(POWER_ALTERNATE_POWER, -UNSOK_WILLPOWER_DRAIN);
                if (player->GetPower(POWER_ALTERNATE_POWER) <= 0)
                {
                    Position const pos = player->GetPosition();
                    Unit::Kill(me, player);
                    me->SummonCreature(NPC_MUTATED_CONSTRUCT, pos);
                }
            }
            context.Repeat(1s);
        });

        // Against their will, mutated players begin to cast Amber Explosion; Struggle for Control or Amber Strike interrupts it
        scheduler.Schedule(5s, 15s, [this](TaskContext context)
        {
            std::vector<Player*> mutated;
            for (MapReference const& ref : me->GetMap()->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (IsValidUnsokPlayer(player) && player->HasAura(SPELL_RESHAPE_LIFE))
                    mutated.push_back(player);
            }

            if (!mutated.empty())
            {
                Player* player = Trinity::Containers::SelectRandomContainerElement(mutated);
                player->CastSpell(player, SPELL_AMBER_EXPLOSION, CastSpellExtraArgs(TriggerCastFlags(TRIGGERED_IGNORE_GCD
                    | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS)));
            }
            context.Repeat(5s, 15s);
        });
    }

    void SummonMissingPools()
    {
        // No dump spawns the pool stalkers: summon them at the four pools if they are absent
        if (GetClosestCreatureWithEntry(me, NPC_AMBER_POOL_STALKER, 200.0f))
            return;

        for (Position const& pos : AmberPoolPos)
            me->SummonCreature(NPC_AMBER_POOL_STALKER, pos);
    }

    void ForEachPool(int32 action)
    {
        std::list<Creature*> pools;
        GetCreatureListWithEntryInGrid(pools, me, NPC_AMBER_POOL_STALKER, 200.0f);
        for (Creature* pool : pools)
            if (pool->IsAIEnabled())
                pool->AI()->DoAction(action);
    }

    void CleanupEncounter()
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_RESHAPE_LIFE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PARASITIC_GROWTH);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_AMBER_BEACON);
        ForEachPool(ACTION_UNSOK_END_POOL);
    }

    uint8 _phase;
    ObjectGuid _reshapedGuid;
    ObjectGuid _scalpelTargetGuid;
    bool _introDone;
    bool _mutatedTasksStarted;
    bool _lastPhaseLaunched;
};

// 62701 - Mutated Construct (left behind by a player whose willpower ran out)
struct npc_unsok_mutated_construct : public ScriptedAI
{
    npc_unsok_mutated_construct(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        events.ScheduleEvent(EVENT_UNSOK_SMASH, 2s);
        events.ScheduleEvent(EVENT_UNSOK_CONSTRUCT_EXPLOSION, 30s);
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
                case EVENT_UNSOK_SMASH:
                    DoCastVictim(SPELL_SMASH);
                    events.ScheduleEvent(EVENT_UNSOK_SMASH, 2s);
                    break;
                case EVENT_UNSOK_CONSTRUCT_EXPLOSION:
                    DoCastSelf(SPELL_AMBER_EXPLOSION);
                    events.ScheduleEvent(EVENT_UNSOK_CONSTRUCT_EXPLOSION, 30s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap events;
};

// 62711 - Amber Monstrosity
struct npc_unsok_amber_monstrosity : public ScriptedAI
{
    npc_unsok_amber_monstrosity(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        events.Reset();
        _grabTargetGuid.Clear();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        events.ScheduleEvent(EVENT_UNSOK_MASSIVE_STOMP, 5s);
        events.ScheduleEvent(EVENT_UNSOK_GRAB, 10s);
        events.ScheduleEvent(EVENT_UNSOK_MONSTROSITY_EXPLOSION, 20s);
    }

    ObjectGuid GetGUID(int32 id) const override
    {
        return id == DATA_UNSOK_GRAB_TARGET ? _grabTargetGuid : ObjectGuid::Empty;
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
                case EVENT_UNSOK_MASSIVE_STOMP:
                    DoCastSelf(SPELL_MASSIVE_STOMP);
                    events.ScheduleEvent(EVENT_UNSOK_MASSIVE_STOMP, 20s);
                    break;
                case EVENT_UNSOK_MONSTROSITY_EXPLOSION:
                    DoCastSelf(SPELL_MONSTROSITY_EXPLOSION);
                    events.ScheduleEvent(EVENT_UNSOK_MONSTROSITY_EXPLOSION, 50s);
                    break;
                case EVENT_UNSOK_GRAB:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 5.0f, true))
                    {
                        _grabTargetGuid = target->GetGUID();
                        DoCast(target, SPELL_GRAB, true);
                        events.ScheduleEvent(EVENT_UNSOK_FLING, 4s);
                    }
                    events.ScheduleEvent(EVENT_UNSOK_GRAB, 40s);
                    break;
                case EVENT_UNSOK_FLING:
                    if (Unit* target = ObjectAccessor::GetUnit(*me, _grabTargetGuid))
                        DoCast(target, SPELL_FLING, true);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    EventMap events;
    ObjectGuid _grabTargetGuid;
};

// 62691 - Living Amber
struct npc_unsok_living_amber : public ScriptedAI
{
    npc_unsok_living_amber(Creature* creature) : ScriptedAI(creature), _feigning(false) { }

    void Reset() override
    {
        events.Reset();
        _feigning = false;
        DoCastSelf(SPELL_CORROSIVE_AURA, true);
    }

    void DoAction(int32 action) override
    {
        // A mutated construct absorbed the pool left by this ooze
        if (action == ACTION_UNSOK_AMBER_CONSUMED && _feigning)
        {
            me->RemoveAurasDueToSpell(SPELL_BURNING_AMBER);
            events.CancelEvent(EVENT_UNSOK_AMBER_RESURRECT);
            me->DespawnOrUnsummon(1s);
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_feigning)
        {
            damage = 0;
            return;
        }

        if (damage < me->GetHealth())
            return;

        // False death: the ooze bursts and leaves a pool of Burning Amber that mutated constructs can consume
        damage = me->GetHealth() - 1;
        _feigning = true;
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->RemoveAurasDueToSpell(SPELL_CORROSIVE_AURA);
        me->SetUninteractible(true);
        DoCastSelf(SPELL_LIVING_AMBER_BURST, true);
        DoCastSelf(IsHeroic() ? SPELL_TEMP_FEIGN_DEATH : SPELL_PERMANENT_FEIGN_DEATH, true);
        DoCastSelf(SPELL_BURNING_AMBER, true);

        if (IsHeroic())
            events.ScheduleEvent(EVENT_UNSOK_AMBER_RESURRECT, 30s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_feigning)
        {
            events.Update(diff);
            if (events.ExecuteEvent() == EVENT_UNSOK_AMBER_RESURRECT)
            {
                // Heroic: an unconsumed pool reforms into a Living Amber
                _feigning = false;
                me->RemoveAurasDueToSpell(SPELL_BURNING_AMBER);
                me->RemoveAurasDueToSpell(SPELL_TEMP_FEIGN_DEATH);
                me->SetUninteractible(false);
                me->SetFullHealth();
                DoCastSelf(SPELL_RESURRECT_VISUAL, true);
                DoCastSelf(SPELL_CORROSIVE_AURA, true);
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
            }
            return;
        }

        if (!UpdateVictim())
            return;
    }

private:
    EventMap events;
    bool _feigning;
};

// 62762 - Amber Pool Stalker
struct npc_unsok_amber_pool_stalker : public ScriptedAI
{
    npc_unsok_amber_pool_stalker(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_UNSOK_AMBER_POOL)
        {
            DoCastSelf(SPELL_BUBBLING_AMBER, true);
            if (Creature* unsok = me->GetInstanceScript() ? me->GetInstanceScript()->GetCreature(DATA_UNSOK) : nullptr)
                DoCast(unsok, SPELL_POOL_DRAW_POWER, true);

            events.ScheduleEvent(EVENT_UNSOK_VOLATILE_AMBER, 8s);
        }
        else if (action == ACTION_UNSOK_END_POOL)
        {
            me->RemoveAllAuras();
            events.Reset();
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_VOLATILE_AMBER);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->HasAura(SPELL_BUBBLING_AMBER))
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (events.ExecuteEvent() == EVENT_UNSOK_VOLATILE_AMBER)
        {
            std::vector<Player*> targets;
            for (MapReference const& ref : me->GetMap()->GetPlayers())
            {
                Player* player = ref.GetSource();
                if (IsValidUnsokPlayer(player) && me->IsWithinDistInMap(player, 200.0f))
                    targets.push_back(player);
            }

            if (!targets.empty())
            {
                DoCast(Trinity::Containers::SelectRandomContainerElement(targets), SPELL_VOLATILE_AMBER);
                DoCastSelf(SPELL_BURNING_POOL, true);
            }

            events.ScheduleEvent(EVENT_UNSOK_VOLATILE_AMBER, 3s);
        }
    }

private:
    EventMap events;
};

// 64283 - Amber Globule (heroic)
struct npc_unsok_amber_globule : public ScriptedAI
{
    npc_unsok_amber_globule(Creature* creature) : ScriptedAI(creature), _exploded(false), _checkTimer(250) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        PickTarget();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_exploded)
            return;

        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }
        _checkTimer = 250;

        // Two globules touching cancel each other out
        std::list<Creature*> globules;
        GetCreatureListWithEntryInGrid(globules, me, NPC_AMBER_GLOBULE, 1.5f);
        for (Creature* globule : globules)
        {
            if (globule == me)
                continue;

            Finish(0s);
            globule->DespawnOrUnsummon();
            return;
        }

        Player* target = ObjectAccessor::GetPlayer(*me, _targetGuid);
        if (!IsValidUnsokPlayer(target))
        {
            PickTarget();
            return;
        }

        if (target->IsWithinDist2d(me, 1.5f))
        {
            DoCastSelf(SPELL_AMBERGEDDON, true);
            Finish(3s);
        }
    }

private:
    void Finish(Milliseconds despawnDelay)
    {
        _exploded = true;
        me->GetMotionMaster()->Clear();
        if (Player* target = ObjectAccessor::GetPlayer(*me, _targetGuid))
            target->RemoveAurasDueToSpell(SPELL_AMBER_BEACON, me->GetGUID());
        me->DespawnOrUnsummon(despawnDelay);
    }

    // Home in on a player, preferring one no other globule is already chasing
    void PickTarget()
    {
        _targetGuid.Clear();
        me->GetMotionMaster()->Clear();

        std::vector<Player*> unmarked;
        std::vector<Player*> marked;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (!IsValidUnsokPlayer(player) || !me->IsWithinDistInMap(player, 200.0f))
                continue;

            if (player->HasAura(SPELL_AMBER_BEACON))
                marked.push_back(player);
            else
                unmarked.push_back(player);
        }

        std::vector<Player*>& pool = unmarked.empty() ? marked : unmarked;
        if (pool.empty())
        {
            // Nobody left to chase: wipe
            _exploded = true;
            me->DespawnOrUnsummon();
            return;
        }

        Player* target = Trinity::Containers::SelectRandomContainerElement(pool);
        _targetGuid = target->GetGUID();
        DoCast(target, SPELL_AMBER_BEACON, true);
        me->GetMotionMaster()->MoveFollow(target, 0.0f);
    }

    ObjectGuid _targetGuid;
    bool _exploded;
    uint32 _checkTimer;
};

// 62510 - Amber Scalpel (Un'sok summons it on a player, makes it follow and channels on it)
struct npc_unsok_amber_scalpel : public ScriptedAI
{
    npc_unsok_amber_scalpel(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 121995 - Amber Scalpel (periodic damage): leaves Living Amber behind the scalpel
class spell_unsok_amber_scalpel : public SpellScript
{
    void HandleAfterCast()
    {
        // The periodic tick is cast either by Un'sok (channel) or by the scalpel itself; Un'sok always summons, so the boss tracks the ambers
        Unit* caster = GetCaster();
        Creature* unsok = nullptr;
        Creature* scalpel = nullptr;
        if (caster->GetEntry() == NPC_AMBER_SCALPEL)
        {
            scalpel = caster->ToCreature();
            if (InstanceScript* instance = caster->GetInstanceScript())
                unsok = instance->GetCreature(DATA_UNSOK);
        }
        else if (caster->GetEntry() == NPC_UNSOK)
        {
            unsok = caster->ToCreature();
            scalpel = GetClosestCreatureWithEntry(caster, NPC_AMBER_SCALPEL, 200.0f);
        }

        if (!unsok || !scalpel)
            return;

        // Living Amber that burst into a pool no longer count towards the limit
        std::list<Creature*> ambers;
        GetCreatureListWithEntryInGrid(ambers, unsok, NPC_LIVING_AMBER, 200.0f);
        uint32 activeAmbers = 0;
        for (Creature* amber : ambers)
            if (!amber->HasAura(SPELL_PERMANENT_FEIGN_DEATH) && !amber->HasAura(SPELL_TEMP_FEIGN_DEATH))
                ++activeAmbers;

        if (activeAmbers < MAX_LIVING_AMBER && roll_chance_i(50))
            unsok->SummonCreature(NPC_LIVING_AMBER, scalpel->GetPosition());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_unsok_amber_scalpel::HandleAfterCast);
    }
};

// 123156 - Consume Amber
class spell_unsok_consume_amber : public SpellScript
{
    Creature* FindBurningAmber() const
    {
        std::list<Creature*> ambers;
        GetCreatureListWithEntryInGrid(ambers, GetCaster(), NPC_LIVING_AMBER, 3.0f);
        for (Creature* amber : ambers)
            if (amber->HasAura(SPELL_BURNING_AMBER))
                return amber;
        return nullptr;
    }

    SpellCastResult CheckCast()
    {
        return FindBurningAmber() ? SPELL_CAST_OK : SPELL_FAILED_INCORRECT_AREA;
    }

    void HandleAfterCast()
    {
        if (Creature* amber = FindBurningAmber())
            if (amber->IsAIEnabled())
                amber->AI()->DoAction(ACTION_UNSOK_AMBER_CONSUMED);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_unsok_consume_amber::CheckCast);
        AfterCast += SpellCastFn(spell_unsok_consume_amber::HandleAfterCast);
    }
};

// 123060 - Break Free
class spell_unsok_break_free : public SpellScript
{
    SpellCastResult CheckCast()
    {
        // Only usable once the transformed body is below 20% health
        if (!GetCaster()->HasAura(SPELL_RESHAPE_LIFE) || !GetCaster()->HealthBelowPct(20))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return SPELL_CAST_OK;
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->RemoveAurasDueToSpell(SPELL_RESHAPE_LIFE);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_unsok_break_free::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_unsok_break_free::HandleHit, EFFECT_0, SPELL_EFFECT_INTERRUPT_CAST);
    }
};

// 122415 - Grab
class spell_unsok_grab : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RIDE_MONSTROSITY });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        // The grabbed player is put on the Amber Monstrosity's vehicle seat
        GetHitUnit()->CastSpell(GetCaster(), SPELL_RIDE_MONSTROSITY, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_unsok_grab::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 122413 - Fling
class spell_unsok_fling : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FLING_FLYING });
    }

    void HandleLaunch(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        Unit* thrown = ObjectAccessor::GetUnit(*caster, caster->AI()->GetGUID(DATA_UNSOK_GRAB_TARGET));
        caster->RemoveAurasDueToSpell(SPELL_RIDE_MONSTROSITY);
        if (!thrown)
            return;

        thrown->RemoveAurasDueToSpell(SPELL_RIDE_MONSTROSITY);

        // Hurl the grabbed player at another player
        std::vector<Player*> destinations;
        for (MapReference const& ref : caster->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (IsValidUnsokPlayer(player) && player != thrown && caster->IsWithinDistInMap(player, 200.0f))
                destinations.push_back(player);
        }

        if (!destinations.empty())
            thrown->CastSpell(Trinity::Containers::SelectRandomContainerElement(destinations), SPELL_FLING_FLYING, true);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_unsok_fling::HandleLaunch, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 122547 - Draw Power
class spell_unsok_draw_power : public SpellScript
{
    void HandleAfterCast()
    {
        if (Creature* caster = GetCaster()->ToCreature())
            if (caster->IsAIEnabled())
                caster->AI()->DoAction(ACTION_UNSOK_LAUNCH_LAST_PHASE);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_unsok_draw_power::HandleAfterCast);
    }
};

// 123014 - Volatile Amber: mutated constructs are healed instead of damaged
class spell_unsok_volatile_amber : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VOLATILE_AMBER_HEAL });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target->HasAura(SPELL_RESHAPE_LIFE))
            return;

        SetHitDamage(0);
        target->CastSpell(target, SPELL_VOLATILE_AMBER_HEAL, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_unsok_volatile_amber::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

void AddSC_boss_unsok()
{
    RegisterHeartOfFearCreatureAI(boss_unsok);
    RegisterHeartOfFearCreatureAI(npc_unsok_mutated_construct);
    RegisterHeartOfFearCreatureAI(npc_unsok_amber_monstrosity);
    RegisterHeartOfFearCreatureAI(npc_unsok_living_amber);
    RegisterHeartOfFearCreatureAI(npc_unsok_amber_pool_stalker);
    RegisterHeartOfFearCreatureAI(npc_unsok_amber_globule);
    RegisterHeartOfFearCreatureAI(npc_unsok_amber_scalpel);
    RegisterSpellScript(spell_unsok_amber_scalpel);
    RegisterSpellScript(spell_unsok_consume_amber);
    RegisterSpellScript(spell_unsok_break_free);
    RegisterSpellScript(spell_unsok_grab);
    RegisterSpellScript(spell_unsok_fling);
    RegisterSpellScript(spell_unsok_draw_power);
    RegisterSpellScript(spell_unsok_volatile_amber);
}
