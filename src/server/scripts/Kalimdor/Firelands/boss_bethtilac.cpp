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
#include "firelands.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum BethtilacSpells
{
    SPELL_EMBER_FLARE_WEB           = 98934, // upper phase, hits the web
    SPELL_EMBER_FLARE_GROUND        = 99859, // lower phase
    SPELL_VENOM_RAIN                = 99333,
    SPELL_SPIDERWEB_FILAMENT_DOWN   = 98149,
    SPELL_SPIDERWEB_FILAMENT_ANY    = 98623,
    SPELL_TEMPERAMENT               = 98958,
    SPELL_SMOLDERING_DEVASTATION    = 99052,
    SPELL_BURNING_ACID              = 98471,
    SPELL_FIERY_WEB_SPIN            = 97202,
    SPELL_BOILING_SPATTER           = 99463,
    SPELL_FIXATE                    = 99526,
    SPELL_FIXATE_BROODLING          = 99999,
    SPELL_VOLATILE_BURST            = 99990,
    SPELL_THE_WIDOW_KISS            = 99476,
    SPELL_FRENZY                    = 99497,
    SPELL_ZERO_POWER                = 96301,
    SPELL_CONSUME_DRONE             = 99304,
    SPELL_ENERGIZE                  = 99211, // Drone
    SPELL_VOLATILE_POISON           = 99276
};

enum BethtilacCreatures
{
    NPC_CINDERWEB_SPINNER       = 52524,
    NPC_CINDERWEB_DRONE         = 52581,
    NPC_CINDERWEB_SPIDERLING    = 52447,
    NPC_ENGORGED_BROODLING      = 53745,
    NPC_SPIDERWEB_FILAMENT      = 53082
};

enum BethtilacEvents
{
    EVENT_CHECK_WEB             = 1,
    EVENT_EMBER_FLARE,
    EVENT_FILAMENT,
    EVENT_ENERGY,
    EVENT_BURNING_ACID,
    EVENT_FIERY_WEB_SPIN,
    EVENT_THE_WIDOW_KISS,
    EVENT_FRENZY,
    EVENT_GO_DOWN,
    EVENT_REFILL_ENERGY,
    EVENT_BOILING_SPATTER,
    EVENT_SUMMON_DRONE,
    EVENT_SUMMON_SPIDERLINGS,
    EVENT_SUMMON_BROODLING,
    EVENT_SUMMON_SPIDERLING,
    EVENT_CHECK_DRONE,
    EVENT_CHECK_SPIDERLING,
    EVENT_CHECK_TARGET,
    EVENT_FIXATE,
    EVENT_FIXATE_OFF
};

enum BethtilacMisc
{
    POINT_HIGH                  = 1,
    POINT_DOWN                  = 3,

    PHASE_WEB                   = 0,
    PHASE_GROUND                = 1,

    MAX_ENERGY                  = 9000,
    ENERGY_PER_SECOND           = 100,
    DEVASTATIONS_BEFORE_GROUND  = 3
};

// Everything above this height is the web, everything below it the floor of the Widow's lair
float const WebHeight = 100.0f;
float const GroundHeight = 74.05f;

Position const HighPos = { 58.05f, 379.35f, 111.0f, 3.91f };
Position const AddsPos[9] =
{
    { 24.691f, 298.297f, 81.54f, 0.0f },       // spiderlings
    { 134.570f, 360.037f, 85.420f, 0.0f },     // spiderlings
    { 86.338f, 442.826f, 76.72f, 0.0f },       // spiderlings
    { 11.773f, 479.865f, 78.51f, 0.0f },       // drone
    { 48.428f, 376.85f, 106.8785f, 0.0f },     // spiderweb filament
    { 41.594f, 378.043f, 74.05f, 0.0f },       // center of the room
    { 55.301f, 375.729f, 111.0f, 0.94f },      // web landing spots
    { 75.372f, 374.039f, 111.0f, 2.18f },
    { 59.665f, 406.437f, 111.0f, 5.02f }
};

static bool IsOnWeb(WorldObject const* object)
{
    return object->GetPositionZ() > WebHeight;
}

// Selects a player on the ground (ground = true) or in the web, optionally without the given aura
struct BethtilacPositionSelector
{
    BethtilacPositionSelector(bool ground, uint32 spellId) : _ground(ground), _spellId(spellId) { }

    bool operator()(Unit const* target) const
    {
        if (!target->IsPlayer())
            return false;

        if (_spellId && target->HasAura(_spellId))
            return false;

        return _ground ? !IsOnWeb(target) : IsOnWeb(target);
    }

private:
    bool _ground;
    uint32 _spellId;
};

// 52498 - Beth'tilac
struct boss_bethtilac : public BossAI
{
    boss_bethtilac(Creature* creature) : BossAI(creature, DATA_BETH_TILAC), _phase(PHASE_WEB), _devastationCount(0), _side(0)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _Reset();
        DoCastSelf(SPELL_ZERO_POWER, true);
        me->SetReactState(REACT_PASSIVE);
        _phase = PHASE_WEB;
        _devastationCount = 0;
        _side = 0;
        me->SetMaxPower(POWER_MANA, MAX_ENERGY);
        me->SetPower(POWER_MANA, MAX_ENERGY);
        me->SetCanFly(true);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        if (!_EnterEvadeMode(why))
            return;

        me->GetMotionMaster()->MoveJump(me->GetHomePosition(), 40.0f, 40.0f);
        Reset();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        _phase = PHASE_WEB;
        _devastationCount = 0;
        _side = 0;
        me->RemoveAurasByType(SPELL_AURA_MOD_TAUNT);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->GetMotionMaster()->MovePoint(POINT_HIGH, HighPos);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_HIGH)
            return;

        me->RemoveAurasByType(SPELL_AURA_MOD_TAUNT);
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetCanFly(false);
        me->SetDisableGravity(false);

        events.ScheduleEvent(EVENT_CHECK_WEB, 5s);
        events.ScheduleEvent(EVENT_FILAMENT, 6s);
        events.ScheduleEvent(EVENT_SUMMON_DRONE, 60s);
        events.ScheduleEvent(EVENT_SUMMON_SPIDERLINGS, 30s);
        events.ScheduleEvent(EVENT_EMBER_FLARE, 7s, 8s);
        events.ScheduleEvent(EVENT_ENERGY, 1s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        CastFirelandsSmouldering(me);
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
                case EVENT_CHECK_WEB:
                {
                    // While she is up in the web she only fights the players up there; with nobody in the web she rains venom on the floor
                    bool anyoneOnWeb = false;
                    for (MapReference const& ref : instance->instance->GetPlayers())
                    {
                        Player* player = ref.GetSource();
                        if (player && player->IsAlive() && !player->IsGameMaster() && IsOnWeb(player) && me->IsWithinDist(player, 60.0f))
                        {
                            anyoneOnWeb = true;
                            break;
                        }
                    }

                    if (!anyoneOnWeb)
                        DoCastAOE(SPELL_VENOM_RAIN);
                    else if (Unit* victim = me->GetVictim())
                        if (!IsOnWeb(victim))
                            ModifyThreatByPercent(victim, -100);

                    events.Repeat(5s);
                    break;
                }
                case EVENT_EMBER_FLARE:
                    DoCastAOE(_phase == PHASE_WEB ? SPELL_EMBER_FLARE_WEB : SPELL_EMBER_FLARE_GROUND);
                    events.Repeat(6s, 7s);
                    break;
                case EVENT_FILAMENT:
                    for (uint8 i = 0; i < RAID_MODE<uint8>(2, 4, 2, 4); ++i)
                        if (Creature* filament = me->SummonCreature(NPC_SPIDERWEB_FILAMENT, AddsPos[4].GetPositionX() + irand(-8, 8),
                            AddsPos[4].GetPositionY() + irand(-8, 8), AddsPos[4].GetPositionZ(), 0.0f))
                            filament->SetCanFly(true);
                    events.Repeat(20s, 25s);
                    break;
                case EVENT_SUMMON_DRONE:
                    if (Creature* drone = me->SummonCreature(NPC_CINDERWEB_DRONE, AddsPos[3]))
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, BethtilacPositionSelector(true, 0)))
                            drone->AI()->AttackStart(target);
                    events.Repeat(60s);
                    break;
                case EVENT_SUMMON_SPIDERLINGS:
                    _side = urand(0, 2);
                    for (uint8 i = 0; i < 8; ++i)
                        events.ScheduleEvent(EVENT_SUMMON_SPIDERLING, Milliseconds(i * 500 + 1));
                    if (IsHeroic())
                        for (uint8 i = 0; i < RAID_MODE<uint8>(1, 2, 1, 2); ++i)
                            events.ScheduleEvent(EVENT_SUMMON_BROODLING, Milliseconds(i * 1000 + 1));
                    events.Repeat(30s);
                    break;
                case EVENT_SUMMON_SPIDERLING:
                    if (Creature* spiderling = me->SummonCreature(NPC_CINDERWEB_SPIDERLING, AddsPos[_side]))
                        spiderling->GetMotionMaster()->MovePoint(0, AddsPos[5]);
                    break;
                case EVENT_SUMMON_BROODLING:
                    if (Creature* broodling = me->SummonCreature(NPC_ENGORGED_BROODLING, AddsPos[_side]))
                    {
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, BethtilacPositionSelector(true, 0)))
                        {
                            broodling->CastSpell(target, SPELL_FIXATE_BROODLING, true);
                            broodling->GetMotionMaster()->MoveFollow(target, 0.0f, 0.0f);
                        }
                    }
                    break;
                case EVENT_REFILL_ENERGY:
                    me->SetPower(POWER_MANA, MAX_ENERGY);
                    break;
                case EVENT_ENERGY:
                {
                    uint32 energy = me->GetPower(POWER_MANA);
                    energy = energy > ENERGY_PER_SECOND ? energy - ENERGY_PER_SECOND : 0;
                    me->SetPower(POWER_MANA, energy);
                    if (energy)
                    {
                        events.Repeat(1s);
                        break;
                    }

                    // Out of fire energy: Smoldering Devastation; after the third one she drops to the floor for good
                    DoCastAOE(SPELL_SMOLDERING_DEVASTATION);
                    if (++_devastationCount < DEVASTATIONS_BEFORE_GROUND)
                    {
                        events.RescheduleEvent(EVENT_FILAMENT, 23s);
                        events.RescheduleEvent(EVENT_CHECK_WEB, 12s);
                        events.RescheduleEvent(EVENT_EMBER_FLARE, 14s);
                        events.ScheduleEvent(EVENT_REFILL_ENERGY, 8s);
                        events.ScheduleEvent(EVENT_ENERGY, 10s);
                    }
                    else
                    {
                        events.CancelEvent(EVENT_FILAMENT);
                        events.CancelEvent(EVENT_CHECK_WEB);
                        events.CancelEvent(EVENT_SUMMON_DRONE);
                        events.CancelEvent(EVENT_SUMMON_SPIDERLINGS);
                        events.RescheduleEvent(EVENT_EMBER_FLARE, 15s);
                        events.ScheduleEvent(EVENT_GO_DOWN, 10s);
                    }
                    break;
                }
                case EVENT_GO_DOWN:
                    _phase = PHASE_GROUND;
                    me->GetMotionMaster()->MoveJump(AddsPos[5], 40.0f, 40.0f);
                    events.ScheduleEvent(EVENT_FRENZY, 10s);
                    events.ScheduleEvent(EVENT_THE_WIDOW_KISS, 32s);
                    // The web burns away: nobody stays up there
                    for (MapReference const& ref : instance->instance->GetPlayers())
                        if (Player* player = ref.GetSource())
                            if (IsOnWeb(player))
                                player->NearTeleportTo(AddsPos[5].GetPositionX(), AddsPos[5].GetPositionY(), AddsPos[5].GetPositionZ(), 0.0f);
                    break;
                case EVENT_FRENZY:
                    DoCastSelf(SPELL_FRENZY);
                    events.Repeat(7s);
                    break;
                case EVENT_THE_WIDOW_KISS:
                    DoCastVictim(SPELL_THE_WIDOW_KISS);
                    events.Repeat(34s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    uint8 _phase;
    uint8 _devastationCount;
    uint8 _side;
};

// 53082 - Spiderweb Filament
struct npc_bethtilac_spiderweb_filament : public ScriptedAI
{
    npc_bethtilac_spiderweb_filament(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    void JustSummoned(Creature* summon) override
    {
        if (me->IsInCombat())
            DoZoneInCombat(summon);
    }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        // Climbing the filament takes the player up into the web
        if (clicker->IsPlayer())
        {
            Position const& pos = AddsPos[urand(6, 8)];
            clicker->NearTeleportTo(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
        }

        me->DespawnOrUnsummon();
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Creature* owner = summoner ? summoner->ToCreature() : nullptr;
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (owner->GetEntry() == NPC_BETH_TILAC)
        {
            // Beth'tilac lowers a Cinderweb Spinner on the filament
            if (Creature* spinner = owner->SummonCreature(NPC_CINDERWEB_SPINNER, me->GetPosition()))
            {
                spinner->SetCanFly(true);
                DoCast(spinner, SPELL_SPIDERWEB_FILAMENT_ANY, true);
                spinner->CastSpell(spinner, SPELL_TEMPERAMENT, true);
                spinner->GetMotionMaster()->MovePoint(0, spinner->GetPositionX(), spinner->GetPositionY(), GroundHeight + 5.0f);
            }
        }
        else if (owner->GetEntry() == NPC_CINDERWEB_SPINNER)
        {
            // The spinner was pulled down: the filament it hung on drops to the floor and can be climbed
            DoCastSelf(SPELL_SPIDERWEB_FILAMENT_DOWN, true);
            me->GetMotionMaster()->MovePoint(POINT_DOWN, me->GetPositionX(), me->GetPositionY(), GroundHeight);
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_DOWN)
            return;

        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(false);
        me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!_instance || _instance->GetBossState(DATA_BETH_TILAC) != IN_PROGRESS)
            me->DespawnOrUnsummon();
    }

private:
    InstanceScript* _instance;
};

// 52524 - Cinderweb Spinner
struct npc_bethtilac_cinderweb_spinner : public ScriptedAI
{
    npc_bethtilac_cinderweb_spinner(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _taunted(false)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_BURNING_ACID, 7s, 15s);
        if (IsHeroic())
            _events.ScheduleEvent(EVENT_FIERY_WEB_SPIN, 5s, 15s);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _ownerGUID = summoner ? summoner->GetGUID() : ObjectGuid::Empty;
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->SetCanFly(false);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (_taunted)
            return;

        if (!spellInfo->HasEffect(SPELL_EFFECT_ATTACK_ME) && !spellInfo->HasAura(SPELL_AURA_MOD_TAUNT))
            return;

        // Taunting a spinner pulls it down; its filament is left hanging for the players to climb
        _taunted = true;
        me->SetReactState(REACT_AGGRESSIVE);
        if (Creature* owner = ObjectAccessor::GetCreature(*me, _ownerGUID))
        {
            if (owner->GetEntry() == NPC_BETH_TILAC)
            {
                if (Creature* filament = me->SummonCreature(NPC_SPIDERWEB_FILAMENT, owner->GetPositionX(), owner->GetPositionY(), owner->GetPositionZ(), 0.0f,
                    TEMPSUMMON_TIMED_DESPAWN, 15s))
                {
                    filament->SetCanFly(true);
                    owner->CastSpell(filament, SPELL_SPIDERWEB_FILAMENT_ANY, true);
                }
            }
        }

        _events.CancelEvent(EVENT_FIERY_WEB_SPIN);
        me->InterruptNonMeleeSpells(false);
        me->RemoveAurasDueToSpell(SPELL_SPIDERWEB_FILAMENT_ANY);
        me->RemoveAurasDueToSpell(SPELL_TEMPERAMENT);
        me->SetCanFly(false);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_instance || _instance->GetBossState(DATA_BETH_TILAC) != IN_PROGRESS)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BURNING_ACID:
                    DoCastAOE(SPELL_BURNING_ACID);
                    _events.Repeat(7s, 15s);
                    break;
                case EVENT_FIERY_WEB_SPIN:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, BethtilacPositionSelector(true, SPELL_FIERY_WEB_SPIN)))
                        DoCast(target, SPELL_FIERY_WEB_SPIN);
                    _events.Repeat(25s, 30s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    ObjectGuid _ownerGUID;
    bool _taunted;
};

// 52581 - Cinderweb Drone
struct npc_bethtilac_cinderweb_drone : public ScriptedAI
{
    npc_bethtilac_cinderweb_drone(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        DoCastSelf(SPELL_ZERO_POWER, true);
        me->SetMaxPower(POWER_MANA, 90);
        me->SetPower(POWER_MANA, 90);
        DoCastSelf(SPELL_ENERGIZE, true);
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_BURNING_ACID, 7s, 15s);
        _events.ScheduleEvent(EVENT_BOILING_SPATTER, 14s, 20s);
        _events.ScheduleEvent(EVENT_CHECK_TARGET, 2s);
        _events.ScheduleEvent(EVENT_CHECK_SPIDERLING, 3s);
        if (IsHeroic())
            _events.ScheduleEvent(EVENT_FIXATE, 12s, 15s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        // Legendary staff questline: the drone leaves Obsidian-Flecked Chitin behind
        for (uint8 i = 0; i < 3; ++i)
            DoCastSelf(SPELL_CREATE_CHITINOUS_FRAGMENT, true);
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
                case EVENT_FIXATE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, BethtilacPositionSelector(true, 0)))
                    {
                        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
                        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
                        ResetThreatList();
                        DoCast(target, SPELL_FIXATE, true);
                        AddThreat(target, 1000000.0f);
                        AttackStart(target);
                        _events.ScheduleEvent(EVENT_FIXATE_OFF, 10s);
                    }
                    break;
                case EVENT_FIXATE_OFF:
                    ResetThreatList();
                    me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, false);
                    me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, false);
                    break;
                case EVENT_BOILING_SPATTER:
                    DoCastSelf(SPELL_BOILING_SPATTER);
                    _events.Repeat(15s, 20s);
                    break;
                case EVENT_BURNING_ACID:
                    DoCastAOE(SPELL_BURNING_ACID);
                    _events.Repeat(10s, 15s);
                    break;
                case EVENT_CHECK_TARGET:
                    // The drones stay on the floor
                    if (Unit* victim = me->GetVictim())
                        if (IsOnWeb(victim))
                            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, BethtilacPositionSelector(true, 0)))
                                AttackStart(target);
                    _events.Repeat(2s);
                    break;
                case EVENT_CHECK_SPIDERLING:
                    if (Creature* spiderling = me->FindNearestCreature(NPC_CINDERWEB_SPIDERLING, 8.0f))
                        DoCast(spiderling, SPELL_CONSUME_DRONE, true);
                    _events.Repeat(3s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 52447 - Cinderweb Spiderling
struct npc_bethtilac_cinderweb_spiderling : public ScriptedAI
{
    npc_bethtilac_cinderweb_spiderling(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // The spiderlings crawl towards the closest drone to feed it
        _events.ScheduleEvent(EVENT_CHECK_DRONE, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_CHECK_DRONE)
                continue;

            Creature* drone = ObjectAccessor::GetCreature(*me, _droneGUID);
            if (!drone || !drone->IsAlive())
            {
                if (Creature* target = me->FindNearestCreature(NPC_CINDERWEB_DRONE, 500.0f))
                {
                    _droneGUID = target->GetGUID();
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MoveFollow(target, 0.0f, 0.0f);
                }
                else if (!me->isMoving())
                {
                    _droneGUID.Clear();
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MovePoint(0, AddsPos[5]);
                }
            }
            _events.Repeat(2s);
        }
    }

private:
    EventMap _events;
    ObjectGuid _droneGUID;
};

// 53745 - Engorged Broodling
struct npc_bethtilac_engorged_broodling : public ScriptedAI
{
    npc_bethtilac_engorged_broodling(Creature* creature) : ScriptedAI(creature), _burst(false)
    {
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
        me->SetReactState(REACT_PASSIVE);
        me->SetSpeedRate(MOVE_RUN, 2.0f);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        // Bursts as soon as it reaches a player
        if (!_burst && me->SelectNearestPlayer(3.0f))
        {
            _burst = true;
            DoCastAOE(SPELL_VOLATILE_BURST);
            DoCastSelf(SPELL_VOLATILE_POISON, true);
            me->DespawnOrUnsummon(30s);
        }
    }

private:
    bool _burst;
};

// 99052 - Smoldering Devastation
class spell_bethtilac_smoldering_devastation : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Only those still in the web burn
        targets.remove_if([](WorldObject* target) { return !IsOnWeb(target); });
    }

    void HandleAfterCast()
    {
        // Legendary staff questline: the burst charges the Dull Chitinous Focus
        std::list<Creature*> foci;
        GetCaster()->GetCreatureListWithEntryInGrid(foci, NPC_DULL_CHITINOUS_FOCUS, 100.0f);
        for (Creature* focus : foci)
        {
            focus->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            focus->SetUninteractible(false);
            focus->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            focus->CastSpell(focus, SPELL_TRANSFORM_CHARGED_CHITINOUS_FOCUS, true);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_bethtilac_smoldering_devastation::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        AfterCast += SpellCastFn(spell_bethtilac_smoldering_devastation::HandleAfterCast);
    }
};

// 98934 - Ember Flare
class spell_bethtilac_ember_flare : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // While Beth'tilac is up in the web, the flare only burns the web
        targets.remove_if([](WorldObject* target) { return !IsOnWeb(target); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_bethtilac_ember_flare::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 98471 - Burning Acid
class spell_bethtilac_burning_acid : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The spiders on the floor only spit at the floor
        targets.remove_if([](WorldObject* target) { return IsOnWeb(target); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_bethtilac_burning_acid::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

void AddSC_boss_bethtilac()
{
    RegisterFirelandsAI(boss_bethtilac);
    RegisterFirelandsAI(npc_bethtilac_spiderweb_filament);
    RegisterFirelandsAI(npc_bethtilac_cinderweb_spinner);
    RegisterFirelandsAI(npc_bethtilac_cinderweb_drone);
    RegisterFirelandsAI(npc_bethtilac_cinderweb_spiderling);
    RegisterFirelandsAI(npc_bethtilac_engorged_broodling);
    RegisterSpellScript(spell_bethtilac_smoldering_devastation);
    RegisterSpellScript(spell_bethtilac_ember_flare);
    RegisterSpellScript(spell_bethtilac_burning_acid);
}
