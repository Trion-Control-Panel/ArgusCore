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
#include "bastion_of_twilight.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

enum ChogallTexts
{
    SAY_THERALION_VALIONA_INTRO             = 0,
    SAY_THERALION_VALIONA_DEATH             = 1,
    SAY_ASCENDANT_COUNCIL_INTRO_1           = 2,
    SAY_ASCENDANT_COUNCIL_INTRO_2           = 3,
    SAY_ASCENDANT_COUNCIL_INTRO_3           = 4,
    SAY_INTRO                               = 5,
    SAY_AGGRO                               = 6,
    SAY_ABSORB_FIRE_ELEMENTAL               = 7,
    SAY_ABSORB_SHADOW_LORD                  = 8,
    SAY_ANNOUNCE_SUMMON_CORRUPTING_ADHERENT = 9,
    SAY_SUMMON_CORRUPTING_ADHERENT          = 10,
    SAY_ANNOUNCE_CONVERSION                 = 11,
    SAY_ANNOUNCE_FESTER_BLOOD               = 12,
    SAY_CONSUME_BLOOD_OF_THE_OLD_GODS       = 13,
    SAY_ANNOUNCE_DARKENED_CREATIONS         = 14,
    SAY_DARKENED_CREATIONS                  = 15,
    SAY_SLAY                                = 16,
    SAY_EVADE                               = 17,
    SAY_DEATH_NORMAL                        = 18
};

enum ChogallBroadcastTexts
{
    BROADCAST_TEXT_CORRUPTION_SICKNESS = 52818
};

enum ChogallSpells
{
    // Cho'gall
    SPELL_CORRUPTED_BLOOD                           = 93104,
    SPELL_BOSS_HITTIN_YA                            = 73878,
    SPELL_FURY_OF_CHOGALL                           = 82524,
    SPELL_FLAMES_ORDERS                             = 81171,
    SPELL_SHADOWS_ORDERS                            = 81556,
    SPELL_SUMMON_CORRUPTING_ADHERENT                = 81628,
    SPELL_SUMMON_CORRUPTING_ADHERENT_LEFT           = 81611,
    SPELL_SUMMON_CORRUPTING_ADHERENT_RIGHT          = 81618,
    SPELL_FESTER_BLOOD                              = 82299,
    SPELL_CONVERSION                                = 91303,
    SPELL_WORSHIPPING                               = 91317,
    SPELL_WORSHIPPING_LINKED                        = 92314,
    SPELL_CONSUME_BLOOD_OF_THE_OLD_GODS             = 82630,
    SPELL_CORRUPTED_CHOGALL                         = 95821,
    SPELL_CORRUPTION_ACCELERATED                    = 81836,
    SPELL_CORRUPTION_SICKNESS                       = 81829,
    SPELL_CORRUPTION_MALFORMATION                   = 82125,
    SPELL_CORRUPTION_ABSOLUTE_1                     = 82170,
    SPELL_CORRUPTION_ABSOLUTE_2                     = 82193,
    SPELL_DARKENED_CREATIONS                        = 82414,
    SPELL_SUMMON_SPIKED_TENTACLE_TRIGGER            = 93315,

    // Corrupting Adherent
    SPELL_CORRUPTING_CRASH                          = 81685,
    SPELL_DEPRAVITY                                 = 81713,
    SPELL_SPILLED_BLOOD_OF_THE_OLD_GODS_1           = 81771,
    SPELL_SPILLED_BLOOD_OF_THE_OLD_GODS_2           = 81757,
    SPELL_CONSUME_BLOOD_OF_THE_OLD_GOD_TRIGGERED    = 82659,

    // Portals
    SPELL_FLAMES_ORDERS_SUMMON                      = 81186,
    SPELL_SHADOWS_ORDERS_SUMMON                     = 81558,

    // Elementals
    SPELL_FIRE_POWER                                = 93245,
    SPELL_ABSORB_FIRE_REVERSE_CAST                  = 81233,
    SPELL_SHADOW_POWER                              = 93301,
    SPELL_ABSORB_SHADOW_REVERSE_CAST                = 81565,

    // Malformation
    SPELL_SHADOW_BOLT                               = 82151,

    // Darkened Creation
    SPELL_DARKENED_CREATION_SUMMON_VISUAL           = 82452,
    SPELL_TRANSFORM_EYE_TENTACLE                    = 82451,
    SPELL_VOID_ZONE_VISUAL                          = 82397,
    SPELL_DEBILITATING_BEAM                         = 82411
};

enum ChogallEvents
{
    // Cho'gall
    EVENT_FURY_OF_CHOGALL = 1,
    EVENT_FLAMES_ORDER,
    EVENT_SHADOWS_ORDERS,
    EVENT_SUMMON_CORRUPTING_ADHERENT,
    EVENT_FESTER_BLOOD,
    EVENT_CONVERSION,
    EVENT_CONSUME_BLOOD_OF_THE_OLD_GOD,
    EVENT_CHECK_BLOOD_OF_THE_OLD_GOD_BUFF,
    EVENT_DARKENED_CREATIONS,
    EVENT_SUMMON_SPIKED_TENTACLE,
    EVENT_BERSERK,

    // Corrupting Adherent, Blood of the Old God, Spiked Tentacle
    EVENT_ENGAGE_PLAYERS,
    EVENT_CORRUPTING_CRASH,
    EVENT_DEPRAVITY,

    // Portals
    EVENT_SUMMON_ELEMENTAL,
    EVENT_PREPARE_DESPAWN,

    // Elementals
    EVENT_ABSORB_ELEMENTAL,

    // Malformation
    EVENT_SHADOW_BOLT,

    // Darkened Creation
    EVENT_TRANSFORM,
    EVENT_DEBILITATING_BEAM
};

enum ChogallPhases
{
    PHASE_1 = 1,
    PHASE_2 = 2
};

enum ChogallData
{
    DATA_ELEMENTAL_POWER_STACKS = 0
};

enum ChogallCorruption
{
    MAX_CORRUPTION                  = 100,
    CORRUPTION_ACHIEVEMENT_CAP      = 30,

    CORRUPTION_LEVEL_ACCELERATED    = 25,
    CORRUPTION_LEVEL_SICKNESS       = 50,
    CORRUPTION_LEVEL_MALFORMATION   = 75,
    CORRUPTION_LEVEL_ABSOLUTE       = 100
};

enum ChogallMisc
{
    SEAT_MALFORMATION           = 0
};

namespace ChogallCorruptionHandler
{
    // The corruption effect for the first threshold that is reached or passed by this increase
    static uint32 GetSpellIdForCorruptionLevel(uint32 power, uint32 additionalPower)
    {
        for (uint32 i = power; i <= power + additionalPower; ++i)
        {
            switch (i)
            {
                case CORRUPTION_LEVEL_ACCELERATED:
                    return SPELL_CORRUPTION_ACCELERATED;
                case CORRUPTION_LEVEL_SICKNESS:
                    return SPELL_CORRUPTION_SICKNESS;
                case CORRUPTION_LEVEL_MALFORMATION:
                    return SPELL_CORRUPTION_MALFORMATION;
                case CORRUPTION_LEVEL_ABSOLUTE:
                    return SPELL_CORRUPTION_ABSOLUTE_1;
                default:
                    break;
            }
        }

        return 0;
    }

    static void AddCorruption(Unit* target, uint32 corruptionAmount)
    {
        uint32 power = uint32(std::max(0, target->GetPower(POWER_ALTERNATE_POWER)));
        if (power >= MAX_CORRUPTION)
            return;

        if (uint32 spellId = GetSpellIdForCorruptionLevel(power, corruptionAmount))
        {
            target->CastSpell(target, spellId, true);
            if (spellId == SPELL_CORRUPTION_ABSOLUTE_1)
                target->CastSpell(target, SPELL_CORRUPTION_ABSOLUTE_2, true);
        }

        power = std::min<uint32>(power + corruptionAmount, MAX_CORRUPTION);
        target->SetPower(POWER_ALTERNATE_POWER, int32(power));

        // The Abyss Will Gaze Back Into You fails once a player passes 30 corruption
        if (power > CORRUPTION_ACHIEVEMENT_CAP)
            if (InstanceScript* instance = target->GetInstanceScript())
                if (!instance->instance->GetWorldStateValue(WORLD_STATE_ID_THE_ABYSS_WILL_GAZE_BACK_INTO_YOU))
                    instance->DoUpdateWorldState(WORLD_STATE_ID_THE_ABYSS_WILL_GAZE_BACK_INTO_YOU, 1);
    }
}

// 43324 - Cho'gall
struct boss_chogall : public BossAI
{
    boss_chogall(Creature* creature) : BossAI(creature, BOSS_CHOGALL), _elementalPowerStacks(0), _firstDarkenedCreations(true) { }

    void Reset() override
    {
        _Reset();
        _elementalPowerStacks = 0;
        _firstDarkenedCreations = true;
        DoCastSelf(SPELL_BOSS_HITTIN_YA, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        instance->DoUpdateWorldState(WORLD_STATE_ID_THE_ABYSS_WILL_GAZE_BACK_INTO_YOU, 0);
        DoCastSelf(SPELL_CORRUPTED_BLOOD);
        events.SetPhase(PHASE_1);
        events.ScheduleEvent(EVENT_FURY_OF_CHOGALL, 33s);
        events.ScheduleEvent(EVENT_FLAMES_ORDER, 6s + 100ms, 0, PHASE_1);
        events.ScheduleEvent(EVENT_SHADOWS_ORDERS, 20s + 800ms, 0, PHASE_1);
        events.ScheduleEvent(EVENT_SUMMON_CORRUPTING_ADHERENT, 39s, 0, PHASE_1);
        events.ScheduleEvent(EVENT_CONVERSION, 11s, 0, PHASE_1);
        events.ScheduleEvent(EVENT_BERSERK, 10min);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        Talk(SAY_EVADE);

        if (Creature* corruption = instance->GetCreature(DATA_CORRUPTION))
            corruption->RemoveAllAuras();

        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        if (Creature* corruption = instance->GetCreature(DATA_CORRUPTION))
            corruption->RemoveAllAuras();

        Talk(SAY_DEATH_NORMAL);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        switch (spellInfo->Id)
        {
            case SPELL_ABSORB_FIRE_REVERSE_CAST:
                Talk(SAY_ABSORB_FIRE_ELEMENTAL);
                break;
            case SPELL_ABSORB_SHADOW_REVERSE_CAST:
                if (roll_chance_i(20))
                    Talk(SAY_ABSORB_SHADOW_LORD);
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_TALK_THERALION_AND_VALIONA_INTRO:
                Talk(SAY_THERALION_VALIONA_INTRO);
                break;
            case ACTION_TALK_THERALION_AND_VALIONA_DEAD:
                Talk(SAY_THERALION_VALIONA_DEATH);
                break;
            case ACTION_TALK_ASCENDANT_COUNCIL_INTRO_1:
                Talk(SAY_ASCENDANT_COUNCIL_INTRO_1);
                break;
            case ACTION_TALK_ASCENDANT_COUNCIL_INTRO_2:
                Talk(SAY_ASCENDANT_COUNCIL_INTRO_2);
                break;
            case ACTION_TALK_ASCENDANT_COUNCIL_INTRO_3:
                Talk(SAY_ASCENDANT_COUNCIL_INTRO_3);
                break;
            case ACTION_TALK_CHOGALL_INTRO:
                Talk(SAY_INTRO);
                break;
            default:
                break;
        }
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger || !apply)
            return;

        // The absorbed elemental hands its remaining power stacks over to Cho'gall
        uint32 spellId = passenger->GetEntry() == NPC_FIRE_ELEMENTAL ? SPELL_FIRE_POWER : SPELL_SHADOW_POWER;
        if (Aura* aura = passenger->GetAura(spellId))
        {
            _elementalPowerStacks = aura->GetStackAmount();
            aura->Remove();
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_ELEMENTAL_POWER_STACKS)
            return _elementalPowerStacks;

        return 0;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (!events.IsInPhase(PHASE_2) && me->HealthBelowPctDamaged(25, damage))
        {
            events.SetPhase(PHASE_2);
            events.ScheduleEvent(EVENT_CONSUME_BLOOD_OF_THE_OLD_GOD, 1ms, 0, PHASE_2);
        }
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
                case EVENT_FURY_OF_CHOGALL:
                    DoCastVictim(SPELL_FURY_OF_CHOGALL);
                    events.Repeat(47s);
                    break;
                case EVENT_FLAMES_ORDER:
                    DoCastSelf(SPELL_FLAMES_ORDERS);
                    events.Repeat(40s);
                    break;
                case EVENT_SHADOWS_ORDERS:
                    DoCastSelf(SPELL_SHADOWS_ORDERS);
                    events.Repeat(40s);
                    break;
                case EVENT_SUMMON_CORRUPTING_ADHERENT:
                    Talk(SAY_ANNOUNCE_SUMMON_CORRUPTING_ADHERENT);
                    Talk(SAY_SUMMON_CORRUPTING_ADHERENT);
                    DoCastAOE(SPELL_SUMMON_CORRUPTING_ADHERENT);
                    events.Repeat(1min + 32s + 300ms);
                    events.ScheduleEvent(EVENT_FESTER_BLOOD, 39s, 0, PHASE_1);
                    break;
                case EVENT_FESTER_BLOOD:
                    Talk(SAY_ANNOUNCE_FESTER_BLOOD);
                    DoCastAOE(SPELL_FESTER_BLOOD);
                    break;
                case EVENT_CONVERSION:
                    Talk(SAY_ANNOUNCE_CONVERSION);
                    DoCastAOE(SPELL_CONVERSION);
                    events.Repeat(21s, 25s);
                    break;
                case EVENT_CONSUME_BLOOD_OF_THE_OLD_GOD:
                    Talk(SAY_CONSUME_BLOOD_OF_THE_OLD_GODS);
                    me->StopMoving();
                    DoCastAOE(SPELL_CONSUME_BLOOD_OF_THE_OLD_GODS);
                    events.ScheduleEvent(EVENT_CHECK_BLOOD_OF_THE_OLD_GOD_BUFF, 5s + 100ms, 0, PHASE_2);
                    events.ScheduleEvent(EVENT_DARKENED_CREATIONS, 6s, 0, PHASE_2);
                    if (IsHeroic())
                        events.ScheduleEvent(EVENT_SUMMON_SPIKED_TENTACLE, 16s + 800ms, 0, PHASE_2);
                    break;
                case EVENT_CHECK_BLOOD_OF_THE_OLD_GOD_BUFF:
                    // Phase two can start before any Corrupting Adherent was summoned; Cho'gall still gets the buff
                    if (!me->HasAura(SPELL_CONSUME_BLOOD_OF_THE_OLD_GOD_TRIGGERED))
                        DoCastSelf(SPELL_CONSUME_BLOOD_OF_THE_OLD_GOD_TRIGGERED);
                    break;
                case EVENT_DARKENED_CREATIONS:
                    if (_firstDarkenedCreations)
                        _firstDarkenedCreations = false;
                    else
                    {
                        Talk(SAY_ANNOUNCE_DARKENED_CREATIONS);
                        Talk(SAY_DARKENED_CREATIONS);
                    }

                    DoCastAOE(SPELL_DARKENED_CREATIONS);
                    events.Repeat(IsHeroic() ? 40s : 30s);
                    break;
                case EVENT_SUMMON_SPIKED_TENTACLE:
                    DoCastAOE(SPELL_SUMMON_SPIKED_TENTACLE_TRIGGER);
                    events.Repeat(20s);
                    break;
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    uint8 _elementalPowerStacks;
    bool _firstDarkenedCreations;
};

// 43622 - Corrupting Adherent
struct npc_chogall_corrupting_adherent : public ScriptedAI
{
    npc_chogall_corrupting_adherent(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoZoneInCombat();
        me->SetCorpseDelay(HOUR);
        DoCastSelf(SPELL_BOSS_HITTIN_YA, true);
        _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 2s);
        _events.ScheduleEvent(EVENT_CORRUPTING_CRASH, Is25ManRaid() ? 6s : 10s);
        _events.ScheduleEvent(EVENT_DEPRAVITY, 8s, 9s);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        // Cho'gall drinks the blood of the adherent in phase two
        if (spellInfo->Id == SPELL_CONSUME_BLOOD_OF_THE_OLD_GODS)
        {
            _events.Reset();
            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
            me->DespawnOrUnsummon(6s + 750ms);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        DoCastSelf(SPELL_SPILLED_BLOOD_OF_THE_OLD_GODS_1, true);
        Creature* owner = me;
        me->m_Events.AddEventAtOffset([owner]()
        {
            owner->CastSpell(owner, SPELL_SPILLED_BLOOD_OF_THE_OLD_GODS_2, true);
        }, 5100ms);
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
                case EVENT_ENGAGE_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* target = me->SelectNearbyTarget(nullptr, 100.0f))
                        AttackStart(target);
                    break;
                case EVENT_CORRUPTING_CRASH:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_CORRUPTING_CRASH);
                    _events.Repeat(6s);
                    break;
                case EVENT_DEPRAVITY:
                    DoCastAOE(SPELL_DEPRAVITY);
                    if (Is25ManRaid())
                        _events.Repeat(5s, 6s);
                    else
                        _events.Repeat(11s, 12s);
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

// 43707 - Blood of the Old God
struct npc_chogall_blood_of_the_old_god : public ScriptedAI
{
    npc_chogall_blood_of_the_old_god(Creature* creature) : ScriptedAI(creature), _instance(me->GetInstanceScript())
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        if (_instance)
            if (Creature* chogall = _instance->GetCreature(BOSS_CHOGALL))
                if (chogall->IsAIEnabled())
                    chogall->AI()->JustSummoned(me);

        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 2s + 200ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(2s + 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_ENGAGE_PLAYERS)
            {
                // Each blood fixates a random player
                me->SetReactState(REACT_AGGRESSIVE);
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                {
                    AddThreat(target, 100000000.0f);
                    AttackStart(target);
                }
            }
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
};

// 43393 - Fire Portal, 43603 - Shadow Portal
struct npc_chogall_portal : public ScriptedAI
{
    npc_chogall_portal(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_SUMMON_ELEMENTAL, 6s + 100ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SUMMON_ELEMENTAL:
                    DoCastSelf(me->GetEntry() == NPC_FIRE_PORTAL ? SPELL_FLAMES_ORDERS_SUMMON : SPELL_SHADOWS_ORDERS_SUMMON);
                    _events.ScheduleEvent(EVENT_PREPARE_DESPAWN, 5s + 800ms);
                    break;
                case EVENT_PREPARE_DESPAWN:
                    me->RemoveAllAuras();
                    me->DespawnOrUnsummon(1s + 200ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 43406 - Fire Elemental, 43592 - Shadow Lord
struct npc_chogall_elemental : public PassiveAI
{
    npc_chogall_elemental(Creature* creature) : PassiveAI(creature), _instance(me->GetInstanceScript()) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoZoneInCombat();
        if (_instance)
            if (Creature* chogall = _instance->GetCreature(BOSS_CHOGALL))
                if (chogall->IsAIEnabled())
                    chogall->AI()->JustSummoned(me);

        // Ten stacks of power; every 10% of health lost removes one
        uint32 spellId = me->GetEntry() == NPC_FIRE_ELEMENTAL ? SPELL_FIRE_POWER : SPELL_SHADOW_POWER;
        me->CastSpell(me, spellId, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_AURA_STACK, 10));

        _events.ScheduleEvent(EVENT_ABSORB_ELEMENTAL, 10s + 500ms);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_ABSORB_ELEMENTAL || !_instance)
                continue;

            Creature* chogall = _instance->GetCreature(BOSS_CHOGALL);
            if (!chogall)
                continue;

            if (chogall->HasUnitState(UNIT_STATE_CASTING))
            {
                _events.Repeat(1s);
                continue;
            }

            chogall->StopMoving();
            DoCastSelf(me->GetEntry() == NPC_FIRE_ELEMENTAL ? SPELL_ABSORB_FIRE_REVERSE_CAST : SPELL_ABSORB_SHADOW_REVERSE_CAST);
            me->DespawnOrUnsummon(2s + 600ms);
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
};

// 43888 - Malformation
struct npc_chogall_malformation : public ScriptedAI
{
    npc_chogall_malformation(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_SHADOW_BOLT, 1s + 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_SHADOW_BOLT)
            {
                DoCastAOE(SPELL_SHADOW_BOLT);
                _events.Repeat(2s);
            }
        }
    }

private:
    EventMap _events;
};

// 44045 - Darkened Creation
struct npc_chogall_darkened_creation : public ScriptedAI
{
    npc_chogall_darkened_creation(Creature* creature) : ScriptedAI(creature), _instance(me->GetInstanceScript())
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        if (_instance)
            if (Creature* chogall = _instance->GetCreature(BOSS_CHOGALL))
                if (chogall->IsAIEnabled())
                    chogall->AI()->JustSummoned(me);

        DoCastSelf(SPELL_DARKENED_CREATION_SUMMON_VISUAL);
        _events.ScheduleEvent(EVENT_TRANSFORM, 3s + 500ms);
        me->SetCorpseDelay(4);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TRANSFORM:
                    DoCastSelf(SPELL_TRANSFORM_EYE_TENTACLE);
                    DoCastSelf(SPELL_VOID_ZONE_VISUAL);
                    me->SetUninteractible(false);
                    if (me->IsSummon())
                        _events.ScheduleEvent(EVENT_DEBILITATING_BEAM, 1s + 300ms);
                    break;
                case EVENT_DEBILITATING_BEAM:
                    // The tentacle beams the player it was summoned on
                    if (Unit* target = me->ToTempSummon()->GetSummonerUnit())
                    {
                        me->SetFacingToObject(target);
                        DoCast(target, SPELL_DEBILITATING_BEAM);
                    }
                    _events.Repeat(1s + 500ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
};

// 50264 - Spiked Tentacle
struct npc_chogall_spiked_tentacle : public ScriptedAI
{
    npc_chogall_spiked_tentacle(Creature* creature) : ScriptedAI(creature), _instance(me->GetInstanceScript())
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        if (_instance)
            if (Creature* chogall = _instance->GetCreature(BOSS_CHOGALL))
                if (chogall->IsAIEnabled())
                    chogall->AI()->JustSummoned(me);

        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 2s + 200ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(4s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
            if (eventId == EVENT_ENGAGE_PLAYERS)
                me->SetReactState(REACT_AGGRESSIVE);
    }

private:
    EventMap _events;
    InstanceScript* _instance;
};

// 81233 - Absorb Fire Reverse Cast, 81565 - Absorb Shadow Reverse Cast
class spell_chogall_absorb_elemental_reverse_cast : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex effIndex)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_chogall_absorb_elemental_reverse_cast::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 81196 - Absorb Fire, 81566 - Absorb Shadow
class spell_chogall_absorb_elemental : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex effIndex)
    {
        // The elemental boards Cho'gall
        if (Unit* caster = GetCaster())
            GetHitUnit()->CastSpell(caster, uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_chogall_absorb_elemental::HandleScriptEffect, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_chogall_absorb_elemental_aura : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // Heroic: effect 0 is a periodic dummy that empowers Cho'gall with the stacks the elemental still had.
        // On normal difficulty the effect is a plain periodic trigger and needs nothing extra.
        if (aurEff->GetAuraType() != SPELL_AURA_PERIODIC_DUMMY)
            return;

        Unit* target = GetTarget();
        InstanceScript* instance = target->GetInstanceScript();
        if (!instance)
            return;

        Creature* chogall = instance->GetCreature(BOSS_CHOGALL);
        if (!chogall || !chogall->IsAIEnabled())
            return;

        if (uint32 stacks = chogall->AI()->GetData(DATA_ELEMENTAL_POWER_STACKS))
            target->CastSpell(target, aurEff->GetSpellEffectInfo().TriggerSpell, CastSpellExtraArgs(true).AddSpellMod(SPELLVALUE_AURA_STACK, int32(stacks)));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_chogall_absorb_elemental_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_ANY);
    }
};

// 93245 - Fire Power, 93301 - Shadow Power
class spell_chogall_elemental_power : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        uint8 stackAmount = uint8(std::ceil(GetTarget()->GetHealthPct() / 10.0f));
        if (stackAmount && GetStackAmount() > stackAmount)
            SetStackAmount(stackAmount);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_chogall_elemental_power::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 81628 - Summon Corrupting Adherent
class spell_chogall_summon_corrupted_adherent : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_CORRUPTING_ADHERENT_LEFT, SPELL_SUMMON_CORRUPTING_ADHERENT_RIGHT });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        // 25 player heroic summons one adherent on each side, otherwise a random side
        if (caster->GetMap()->Is25ManRaid() && caster->GetMap()->IsHeroic())
        {
            caster->CastSpell(caster, SPELL_SUMMON_CORRUPTING_ADHERENT_LEFT, true);
            caster->CastSpell(caster, SPELL_SUMMON_CORRUPTING_ADHERENT_RIGHT, true);
        }
        else
            caster->CastSpell(caster, urand(0, 1) ? SPELL_SUMMON_CORRUPTING_ADHERENT_LEFT : SPELL_SUMMON_CORRUPTING_ADHERENT_RIGHT, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_chogall_summon_corrupted_adherent::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 82299 - Fester Blood: effect 0 for living adherents, effect 1 for dead ones
class spell_chogall_fester_blood : public SpellScript
{
    void FilterAliveTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            return !unit || unit->IsAlive();
        });
    }

    void FilterDeadTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            return !unit || !unit->IsAlive();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_chogall_fester_blood::FilterAliveTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_chogall_fester_blood::FilterDeadTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 82337 - Fester Blood
class spell_chogall_fester_blood_summon : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex effIndex)
    {
        Unit* target = GetHitUnit();
        uint32 spellId = uint32(GetEffectInfo(effIndex).BasePoints);
        for (uint8 i = 0; i < 4; ++i)
            target->CastSpell(target, spellId, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_chogall_fester_blood_summon::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 91303 - Conversion
class spell_chogall_conversion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WORSHIPPING });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 4 : 2);
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        target->CastStop();
        target->StopMoving();
        if (Unit* caster = GetCaster())
            target->SetFacingToObject(caster, true);

        target->CastSpell(target, SPELL_WORSHIPPING, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_chogall_conversion::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_chogall_conversion::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 91317 - Worshipping
class spell_chogall_worshipping : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WORSHIPPING_LINKED });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_WORSHIPPING_LINKED, true);
        target->SetControlled(true, UNIT_STATE_ROOT);

        if (InstanceScript* instance = target->GetInstanceScript())
            if (Creature* chogall = instance->GetCreature(BOSS_CHOGALL))
                target->SetFacingToObject(chogall, true);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(SPELL_WORSHIPPING_LINKED);
        target->SetControlled(false, UNIT_STATE_ROOT);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_chogall_worshipping::AfterApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_chogall_worshipping::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 82630 - Consume Blood of the Old God
class spell_chogall_consume_blood_of_the_old_god : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CONSUME_BLOOD_OF_THE_OLD_GOD_TRIGGERED });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_CONSUME_BLOOD_OF_THE_OLD_GOD_TRIGGERED, true);
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // Living and dead adherents get two separate periodic auras; effect 0 already handles both,
        // so the second one must not trigger a second time
        PreventDefaultAction();
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_chogall_consume_blood_of_the_old_god::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL,
            AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_chogall_consume_blood_of_the_old_god::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 82659 - Consume Blood of the Old God
class spell_chogall_consume_blood_of_the_old_god_triggered : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CORRUPTED_CHOGALL });
    }

    void HandleScriptEffect(SpellEffIndex effIndex)
    {
        Unit* target = GetHitUnit();
        target->CastSpell(target, uint32(GetEffectInfo(effIndex).BasePoints), true);
        target->CastSpell(target, SPELL_CORRUPTED_CHOGALL, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_chogall_consume_blood_of_the_old_god_triggered::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Every ability that adds corruption to the players hit
class spell_chogall_corruption_script_effect : public SpellScript
{
public:
    spell_chogall_corruption_script_effect(uint32 corruptionAmount, SpellEffIndex effIndex) : _corruptionAmount(corruptionAmount), _effIndex(effIndex) { }

private:
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        ChogallCorruptionHandler::AddCorruption(GetHitUnit(), _corruptionAmount);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_chogall_corruption_script_effect::HandleScriptEffect, _effIndex, SPELL_EFFECT_SCRIPT_EFFECT);
    }

    uint32 _corruptionAmount;
    SpellEffIndex _effIndex;
};

// 82235 - Corruption: Sickness
class spell_chogall_corruption_sickness : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
            player->Whisper(BROADCAST_TEXT_CORRUPTION_SICKNESS, player, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_chogall_corruption_sickness::AfterApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 82125 - Corruption: Malformation
class spell_chogall_corruption_malformation : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // A Malformation grows out of the player and rides on him
        Unit* target = GetTarget();
        if (InstanceScript* instance = target->GetInstanceScript())
            if (Creature* chogall = instance->GetCreature(BOSS_CHOGALL))
                if (Creature* malformation = chogall->SummonCreature(NPC_MALFORMATION, target->GetPosition()))
                    malformation->EnterVehicle(target);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Vehicle* vehicle = GetTarget()->GetVehicleKit())
            if (Unit* passenger = vehicle->GetPassenger(SEAT_MALFORMATION))
                if (Creature* creature = passenger->ToCreature())
                    creature->DespawnOrUnsummon();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_chogall_corruption_malformation::AfterApply, EFFECT_0, SPELL_AURA_SET_VEHICLE_ID, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_chogall_corruption_malformation::OnRemove, EFFECT_0, SPELL_AURA_SET_VEHICLE_ID, AURA_EFFECT_HANDLE_REAL);
    }
};

// 82151 - Shadow Bolt: the Malformation never shoots its own host
class spell_chogall_shadow_bolt : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* vehicleBase = GetCaster()->GetVehicleBase();
        targets.remove_if([vehicleBase](WorldObject const* target) { return vehicleBase && target == vehicleBase; });

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_chogall_shadow_bolt::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 82411 - Debilitating Beam
class spell_chogall_debilitating_beam : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        ChogallCorruptionHandler::AddCorruption(GetTarget(), 2);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_chogall_debilitating_beam::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

void AddSC_boss_chogall()
{
    RegisterBastionOfTwilightCreatureAI(boss_chogall);
    RegisterBastionOfTwilightCreatureAI(npc_chogall_corrupting_adherent);
    RegisterBastionOfTwilightCreatureAI(npc_chogall_blood_of_the_old_god);
    RegisterBastionOfTwilightCreatureAI(npc_chogall_portal);
    RegisterBastionOfTwilightCreatureAI(npc_chogall_elemental);
    RegisterBastionOfTwilightCreatureAI(npc_chogall_malformation);
    RegisterBastionOfTwilightCreatureAI(npc_chogall_darkened_creation);
    RegisterBastionOfTwilightCreatureAI(npc_chogall_spiked_tentacle);
    RegisterSpellScript(spell_chogall_absorb_elemental_reverse_cast);
    RegisterSpellAndAuraScriptPair(spell_chogall_absorb_elemental, spell_chogall_absorb_elemental_aura);
    RegisterSpellScript(spell_chogall_elemental_power);
    RegisterSpellScript(spell_chogall_summon_corrupted_adherent);
    RegisterSpellScript(spell_chogall_fester_blood);
    RegisterSpellScript(spell_chogall_fester_blood_summon);
    RegisterSpellScript(spell_chogall_conversion);
    RegisterSpellScript(spell_chogall_worshipping);
    RegisterSpellScript(spell_chogall_consume_blood_of_the_old_god);
    RegisterSpellScript(spell_chogall_consume_blood_of_the_old_god_triggered);
    RegisterSpellScriptWithArgs(spell_chogall_corruption_script_effect, "spell_chogall_corrupting_crash", 10u, EFFECT_1);
    RegisterSpellScriptWithArgs(spell_chogall_corruption_script_effect, "spell_chogall_depravity", 10u, EFFECT_1);
    RegisterSpellScriptWithArgs(spell_chogall_corruption_script_effect, "spell_chogall_spilled_blood_of_the_old_god", 5u, EFFECT_1);
    RegisterSpellScriptWithArgs(spell_chogall_corruption_script_effect, "spell_chogall_corruption_sickness_script_effect", 5u, EFFECT_1);
    RegisterSpellScriptWithArgs(spell_chogall_corruption_script_effect, "spell_chogall_sprayed_corruption", 5u, EFFECT_1);
    RegisterSpellScriptWithArgs(spell_chogall_corruption_script_effect, "spell_chogall_corruption_of_the_old_god", 1u, EFFECT_1);
    RegisterSpellScriptWithArgs(spell_chogall_corruption_script_effect, "spell_chogall_corruption_accelerated", 2u, EFFECT_0);
    RegisterSpellScriptWithArgs(spell_chogall_corruption_script_effect, "spell_chogall_corrupted_bite", 2u, EFFECT_0);
    RegisterSpellScript(spell_chogall_corruption_sickness);
    RegisterSpellScript(spell_chogall_corruption_malformation);
    RegisterSpellScript(spell_chogall_shadow_bolt);
    RegisterSpellScript(spell_chogall_debilitating_beam);
}
