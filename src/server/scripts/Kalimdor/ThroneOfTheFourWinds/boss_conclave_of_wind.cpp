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
#include "throne_of_the_four_winds.h"
#include "AreaBoundary.h"
#include "Containers.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace ThroneOfTheFourWinds::ConclaveOfWind
{
enum Spells
{
    // Conclave of Wind
    SPELL_WINDS_PRE_EFFECT_WARNING      = 96508,
    SPELL_POWER_DRAIN                   = 89840,
    SPELL_WIND_DISTANCE_CHECKER         = 85763,
    SPELL_WIND_BOSSES_ALL_DEAD          = 88835,
    SPELL_GATHER_STRENGTH               = 86307,

    // Anshal
    SPELL_PRE_FIGHT_VISUAL_WEST         = 85537,
    SPELL_WITHERING_WINDS               = 85576,
    SPELL_NURTURE                       = 85422,
    SPELL_SOOTHING_BREEZE               = 86205,
    SPELL_TELEPORT_TO_CENTER_WEST       = 89844,
    SPELL_ZEPHYR                        = 84638,
    SPELL_TOXIC_SPORES                  = 86290,

    // Nezir
    SPELL_PRE_FIGHT_VISUAL_NORTH        = 85532,
    SPELL_CHILLING_WINDS                = 85578,
    SPELL_TELEPORT_TO_CENTER_NORTH      = 89843,
    SPELL_WIND_CHILL                    = 84645,
    SPELL_PERMAFROST                    = 86082,
    SPELL_ICE_PATCH                     = 86122,
    SPELL_SLEET_STORM                   = 84644,

    // Rohash
    SPELL_PRE_FIGHT_VISUAL_EAST         = 85538,
    SPELL_DEAFENING_WINDS               = 85573,
    SPELL_SLICING_GALE                  = 86182,
    SPELL_STORM_SHIELD                  = 93059,
    SPELL_SUMMON_TORNADOS               = 86192,
    SPELL_WIND_BLAST                    = 86193,
    SPELL_HURRICANE                     = 84643,
    SPELL_HURRICANE_RIDE_VEHICLE        = 86481,

    // Ravenous Creeper Trigger
    SPELL_NURTURE_VISUAL                = 85428,
    SPELL_NURTURE_SUMMON                = 85429,

    // Ravenous Creeper
    SPELL_AI_CLEAR_TARGET               = 89020
};

enum Events
{
    // Conclave of Wind
    EVENT_PRE_WIND_EFFECT_WARNING = 1,
    EVENT_TELEPORT_TO_CENTER,
    EVENT_REENGAGE_PLAYERS,
    EVENT_ULTIMATE,

    // Anshal
    EVENT_SOOTHING_BREEZE,
    EVENT_NURTURE,
    EVENT_TOXIC_SPORES,

    // Nezir
    EVENT_WIND_CHILL,
    EVENT_PERMAFROST,
    EVENT_ICE_PATCH,

    // Rohash
    EVENT_SLICING_GALE,
    EVENT_STORM_SHIELD,
    EVENT_SUMMON_TORNADOS,
    EVENT_WIND_BLAST,
    EVENT_FINISH_WIND_BLAST,

    // Ravenous Creeper Trigger
    EVENT_SUMMON_RAVENOUS_CREEPER,

    // Ravenous Creeper
    EVENT_ATTACK_PLAYERS
};

enum Actions
{
    ACTION_NO_NEARBY_PLAYER = 1
};

enum Texts
{
    // Conclave of Wind
    SAY_AGGRO                       = 0,
    SAY_OUT_OF_RANGE                = 1,
    SAY_GATHER_STRENGTH             = 2,
    SAY_ANNOUNCE_GATHER_STRENGTH    = 3,
    SAY_SPECIAL_ABILITY             = 4,
    SAY_SLAY                        = 5,

    // Rohash
    SAY_ANNOUNCE_WIND_BLAST         = 6
};

enum SpellVisualKits
{
    SPELL_VISUAL_STORM_SHIELD = 18812
};

enum Data
{
    DATA_WIND_BLAST_TRIGGER     = 0,
    DATA_IS_GATHERING_STRENGTH  = 1
};

static constexpr float MaxHomePositionDistance = 65.0f;

Position const WesternPlatformCenterPosition    = { -48.081f,   1053.930f, 199.572f  };
Position const WindBlastTriggerPosition         = { -111.3979f, 594.4973f, 206.2773f };

// Helpers shared by all creatures of the encounter
namespace ConclaveHandler
{
    bool IsTargetOnPlatform(Position const& platformCenter, Unit const* target)
    {
        // Players on the Fall Catcher are never on a platform
        if (target->GetVehicle())
            return false;

        return target->GetExactDist2d(platformCenter) < MaxHomePositionDistance;
    }

    // When the two other councillors are already gathering strength, the whole Conclave dies at once
    bool KillConclaveIfAllowed(Creature* councillor)
    {
        InstanceScript* instance = councillor->GetInstanceScript();
        if (!instance)
            return false;

        Creature* anshal = instance->GetCreature(DATA_ANSHAL);
        Creature* nezir = instance->GetCreature(DATA_NEZIR);
        Creature* rohash = instance->GetCreature(DATA_ROHASH);
        if (!anshal || !nezir || !rohash || !anshal->IsAIEnabled() || !nezir->IsAIEnabled() || !rohash->IsAIEnabled())
            return false;

        uint8 weakenedCouncillorCount = 0;
        for (Creature* other : { anshal, nezir, rohash })
            if (other != councillor && other->AI()->GetData(DATA_IS_GATHERING_STRENGTH))
                ++weakenedCouncillorCount;

        if (weakenedCouncillorCount != 2)
            return false;

        anshal->KillSelf();
        nezir->KillSelf();
        rohash->KillSelf();
        return true;
    }
}

// Shared behaviour of Anshal, Nezir and Rohash
struct boss_conclave_of_wind_councillor : public BossAI
{
    boss_conclave_of_wind_councillor(Creature* creature, uint32 preFightVisual, uint32 windsSpell, uint32 ultimateSpell, uint32 teleportSpell,
        uint32 djinnEffectData) : BossAI(creature, BOSS_CONCLAVE_OF_WIND), _preFightVisual(preFightVisual), _windsSpell(windsSpell),
        _ultimateSpell(ultimateSpell), _teleportSpell(teleportSpell), _djinnEffectData(djinnEffectData), _isGatheringStrength(false) { }

    virtual void ScheduleAbilities(bool reengage) = 0;
    virtual void ExecuteAbility(uint32 eventId) = 0;

    void JustAppeared() override
    {
        DoCastSelf(SPELL_POWER_DRAIN);
    }

    void AttackStart(Unit* who) override
    {
        if (ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), who))
        {
            BossAI::AttackStart(who);
            events.CancelEvent(EVENT_PRE_WIND_EFFECT_WARNING);
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        me->SetReactState(REACT_AGGRESSIVE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        me->RemoveAurasDueToSpell(_preFightVisual);
        ScheduleAbilities(false);

        if (ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), who))
            Talk(SAY_AGGRO);
        else
            events.ScheduleEvent(EVENT_PRE_WIND_EFFECT_WARNING, 1s);
    }

    void Reset() override
    {
        _Reset();
        _isGatheringStrength = false;
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(_preFightVisual);
    }

    void KilledUnit(Unit* killed) override
    {
        if (killed->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        _EnterEvadeMode(why);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (me->HealthBelowPctDamaged(1, damage) && !_isGatheringStrength)
        {
            if (ConclaveHandler::KillConclaveIfAllowed(me))
                return;

            Talk(SAY_GATHER_STRENGTH);
            Talk(SAY_ANNOUNCE_GATHER_STRENGTH);
            me->InterruptNonMeleeSpells(true);
            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
            DoCastSelf(SPELL_GATHER_STRENGTH);
            events.Reset();
            _isGatheringStrength = true;
        }

        // A councillor only dies together with the other two
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_CONCLAVE_AT_FULL_STRENGTH && _isGatheringStrength)
            me->SetPower(POWER_MANA, 0);

        if (_isGatheringStrength)
            return;

        switch (action)
        {
            case ACTION_NO_NEARBY_PLAYER:
                if (!me->HasAura(_windsSpell))
                {
                    Talk(SAY_OUT_OF_RANGE);
                    me->InterruptNonMeleeSpells(true);
                    DoCastSelf(_windsSpell);
                    me->AttackStop();
                    if (_teleportSpell)
                    {
                        me->StopMoving();
                        events.ScheduleEvent(EVENT_TELEPORT_TO_CENTER, 1s);
                    }
                }
                break;
            case ACTION_PLAYER_LEFT_PLATFORM:
                if (!me->IsInCombat() || me->HasAura(_ultimateSpell))
                    break;
                events.ScheduleEvent(EVENT_PRE_WIND_EFFECT_WARNING, 2s);
                break;
            case ACTION_CONCLAVE_AT_FULL_STRENGTH:
                me->InterruptNonMeleeSpells(true);
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->RemoveAurasDueToSpell(SPELL_WINDS_PRE_EFFECT_WARNING);
                me->RemoveAurasDueToSpell(_windsSpell);
                Talk(SAY_SPECIAL_ABILITY);
                if (_teleportSpell)
                    DoCastSelf(_teleportSpell);
                events.Reset();
                events.ScheduleEvent(EVENT_ULTIMATE, 2s + 500ms);
                break;
            default:
                break;
        }
    }

    void SpellHitTarget(WorldObject* /*target*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_WIND_DISTANCE_CHECKER)
        {
            events.CancelEvent(EVENT_PRE_WIND_EFFECT_WARNING);
            me->RemoveAurasDueToSpell(SPELL_WINDS_PRE_EFFECT_WARNING);
            me->RemoveAurasDueToSpell(_windsSpell);
        }
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_GATHER_STRENGTH)
        {
            _isGatheringStrength = false;
            events.ScheduleEvent(EVENT_REENGAGE_PLAYERS, 1ms);
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_IS_GATHERING_STRENGTH)
            return _isGatheringStrength ? 1 : 0;

        return 0;
    }

    void UpdateAI(uint32 diff) override
    {
        UpdateVictim();

        events.Update(diff);

        // Never chase a target that left the platform
        if (Unit* victim = me->GetVictim())
            if (!ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), victim))
                me->AttackStop();

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_PRE_WIND_EFFECT_WARNING:
                    DoCastSelf(SPELL_WINDS_PRE_EFFECT_WARNING, true);
                    events.Repeat(2s + 500ms);
                    break;
                case EVENT_TELEPORT_TO_CENTER:
                    if (_teleportSpell)
                        DoCastSelf(_teleportSpell);
                    break;
                case EVENT_ULTIMATE:
                    DoCastSelf(_ultimateSpell);
                    if (GameObject* effect = instance->GetGameObject(_djinnEffectData))
                        effect->SetGoState(GO_STATE_ACTIVE);
                    events.ScheduleEvent(EVENT_REENGAGE_PLAYERS, 15s);
                    OnUltimate();
                    break;
                case EVENT_REENGAGE_PLAYERS:
                    if (GameObject* effect = instance->GetGameObject(_djinnEffectData))
                        effect->SetGoState(GO_STATE_READY);
                    me->SetReactState(REACT_AGGRESSIVE);
                    ScheduleAbilities(true);
                    events.ScheduleEvent(EVENT_PRE_WIND_EFFECT_WARNING, 1ms);
                    break;
                default:
                    ExecuteAbility(eventId);
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

    virtual void OnUltimate() { }

protected:
    uint32 _preFightVisual;
    uint32 _windsSpell;
    uint32 _ultimateSpell;
    uint32 _teleportSpell;
    uint32 _djinnEffectData;
    bool _isGatheringStrength;
};

struct boss_anshal : public boss_conclave_of_wind_councillor
{
    boss_anshal(Creature* creature) : boss_conclave_of_wind_councillor(creature, SPELL_PRE_FIGHT_VISUAL_WEST, SPELL_WITHERING_WINDS, SPELL_ZEPHYR,
        SPELL_TELEPORT_TO_CENTER_WEST, DATA_SKYWALL_DJIN_HEALING) { }

    void Reset() override
    {
        boss_conclave_of_wind_councillor::Reset();
        _ravenousCreeperGUIDs.clear();
    }

    void JustDied(Unit* killer) override
    {
        boss_conclave_of_wind_councillor::JustDied(killer);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WIND_CHILL);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        if (summon->GetEntry() == NPC_RAVENOUS_CREEPER)
            _ravenousCreeperGUIDs.insert(summon->GetGUID());
    }

    void ScheduleAbilities(bool reengage) override
    {
        events.ScheduleEvent(EVENT_SOOTHING_BREEZE, reengage ? 16s : 15s + 500ms);
        events.ScheduleEvent(EVENT_NURTURE, reengage ? 35s : 27s);
    }

    void ExecuteAbility(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SOOTHING_BREEZE:
            {
                // Forget the creepers that are gone (the reference erased from the set while iterating it)
                for (auto itr = _ravenousCreeperGUIDs.begin(); itr != _ravenousCreeperGUIDs.end();)
                {
                    if (!ObjectAccessor::GetCreature(*me, *itr))
                        itr = _ravenousCreeperGUIDs.erase(itr);
                    else
                        ++itr;
                }

                if (!_ravenousCreeperGUIDs.empty())
                    if (Creature* creeper = ObjectAccessor::GetCreature(*me, Trinity::Containers::SelectRandomContainerElement(_ravenousCreeperGUIDs)))
                        DoCast(creeper, SPELL_SOOTHING_BREEZE);

                events.Repeat(31s, 33s);
                break;
            }
            case EVENT_NURTURE:
                me->StopMoving();
                DoCastSelf(SPELL_NURTURE);
                events.ScheduleEvent(EVENT_TOXIC_SPORES, 20s + 500ms);
                break;
            case EVENT_TOXIC_SPORES:
                DoCastAOE(SPELL_TOXIC_SPORES, true);
                events.Repeat(20s);
                break;
            default:
                break;
        }
    }

private:
    GuidSet _ravenousCreeperGUIDs;
};

struct boss_nezir : public boss_conclave_of_wind_councillor
{
    boss_nezir(Creature* creature) : boss_conclave_of_wind_councillor(creature, SPELL_PRE_FIGHT_VISUAL_NORTH, SPELL_CHILLING_WINDS, SPELL_SLEET_STORM,
        SPELL_TELEPORT_TO_CENTER_NORTH, DATA_SKYWALL_DJIN_FROST) { }

    void JustDied(Unit* killer) override
    {
        boss_conclave_of_wind_councillor::JustDied(killer);
        DoCastAOE(SPELL_WIND_BOSSES_ALL_DEAD, true);
    }

    void ScheduleAbilities(bool /*reengage*/) override
    {
        events.ScheduleEvent(EVENT_WIND_CHILL, 11s);
        events.ScheduleEvent(EVENT_PERMAFROST, 12s);
        events.ScheduleEvent(EVENT_ICE_PATCH, 14s);
    }

    void ExecuteAbility(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_WIND_CHILL:
                DoCastAOE(SPELL_WIND_CHILL);
                events.Repeat(11s);
                break;
            case EVENT_PERMAFROST:
                if (Unit* target = me->GetVictim())
                {
                    if (ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), target))
                    {
                        me->StopMoving();
                        DoCast(target, SPELL_PERMAFROST);
                    }
                }
                events.Repeat(12s);
                break;
            case EVENT_ICE_PATCH:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, MaxHomePositionDistance, true))
                    if (ConclaveHandler::IsTargetOnPlatform(me->GetHomePosition(), target))
                        DoCast(target, SPELL_ICE_PATCH);
                events.Repeat(14s);
                break;
            default:
                break;
        }
    }
};

struct boss_rohash : public boss_conclave_of_wind_councillor
{
    boss_rohash(Creature* creature) : boss_conclave_of_wind_councillor(creature, SPELL_PRE_FIGHT_VISUAL_EAST, SPELL_DEAFENING_WINDS, SPELL_HURRICANE,
        0, DATA_SKYWALL_DJIN_TORNADO)
    {
        // Rohash neither moves nor melees; he only casts
        SetCombatMovement(false);
        me->SetCanMelee(false);
    }

    void Reset() override
    {
        boss_conclave_of_wind_councillor::Reset();
        _windBlastTriggerGUID.Clear();

        // The Wind Blast target circles Rohash so that the cone sweeps the platform
        if (Creature* dummy = DoSummon(NPC_WORLD_TRIGGER_IMMUNE_TO_PC, WindBlastTriggerPosition, 0s, TEMPSUMMON_MANUAL_DESPAWN))
        {
            _windBlastTriggerGUID = dummy->GetGUID();
            dummy->CastSpell(dummy, SPELL_WIND_BLAST_SPEED_BUFF, true);
            dummy->GetMotionMaster()->MoveCirclePath(me->GetPositionX(), me->GetPositionY(), dummy->GetPositionZ(), dummy->GetExactDist2d(me), true, 19);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        if (summon->GetEntry() == NPC_TORNADO)
        {
            summon->SetHomePosition(me->GetPosition());
            summon->GetMotionMaster()->MoveRandom(25.0f);
        }
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        if (type == DATA_WIND_BLAST_TRIGGER)
            return _windBlastTriggerGUID;

        return ObjectGuid::Empty;
    }

    void ScheduleAbilities(bool reengage) override
    {
        events.ScheduleEvent(EVENT_SLICING_GALE, 1s);
        events.ScheduleEvent(EVENT_SUMMON_TORNADOS, reengage ? 17s : 8s);
        events.ScheduleEvent(EVENT_WIND_BLAST, reengage ? 5s : 32s + 500ms);

        if (IsHeroic())
            events.ScheduleEvent(EVENT_STORM_SHIELD, reengage ? 37s + 500ms : 30s + 100ms);
    }

    void OnUltimate() override
    {
        for (ObjectGuid guid : summons)
            if (Creature* creature = ObjectAccessor::GetCreature(*me, guid))
                if (creature->GetEntry() == NPC_TORNADO)
                    creature->DespawnOrUnsummon(4s + 500ms);
    }

    void ExecuteAbility(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SLICING_GALE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, MaxHomePositionDistance, true))
                    DoCast(target, SPELL_SLICING_GALE);
                events.Repeat(2s + 100ms);
                break;
            case EVENT_STORM_SHIELD:
                if (me->GetPower(POWER_MANA) >= 30)
                {
                    me->SendPlaySpellVisualKit(SPELL_VISUAL_STORM_SHIELD, 0, 0);
                    DoCastSelf(SPELL_STORM_SHIELD);
                }
                else
                    events.Repeat(1s);
                break;
            case EVENT_SUMMON_TORNADOS:
                DoCastSelf(SPELL_SUMMON_TORNADOS);
                break;
            case EVENT_WIND_BLAST:
                Talk(SAY_ANNOUNCE_WIND_BLAST);
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                DoCastAOE(SPELL_WIND_BLAST);
                events.RescheduleEvent(EVENT_SLICING_GALE, 12s);
                events.ScheduleEvent(EVENT_FINISH_WIND_BLAST, 11s);
                events.Repeat(60s);
                break;
            case EVENT_FINISH_WIND_BLAST:
                me->SetReactState(REACT_AGGRESSIVE);
                break;
            default:
                break;
        }
    }

private:
    ObjectGuid _windBlastTriggerGUID;
};

struct npc_conclave_of_wind_ravenous_creeper_trigger : public ScriptedAI
{
    npc_conclave_of_wind_ravenous_creeper_trigger(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_NURTURE_VISUAL);
        _events.ScheduleEvent(EVENT_SUMMON_RAVENOUS_CREEPER, 8s + 250ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
            if (eventId == EVENT_SUMMON_RAVENOUS_CREEPER)
                DoCastSelf(SPELL_NURTURE_SUMMON, true);
    }

private:
    EventMap _events;
};

CircleBoundary const AnshalPlatformCircle(Position(-47.953f, 1053.439f), MaxHomePositionDistance);
CreatureBoundary const AnshalPlatformBoundary = { &AnshalPlatformCircle };

struct npc_conclave_of_wind_ravenous_creeper : public ScriptedAI
{
    npc_conclave_of_wind_ravenous_creeper(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        SetBoundary(&AnshalPlatformBoundary);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_ATTACK_PLAYERS, 1s + 500ms);
    }

    void AttackStart(Unit* who) override
    {
        if (ConclaveHandler::IsTargetOnPlatform(WesternPlatformCenterPosition, who))
            ScriptedAI::AttackStart(who);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_AI_CLEAR_TARGET)
            if (Unit* unitTarget = target->ToUnit())
                ModifyThreatByPercent(unitTarget, -100);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_ATTACK_PLAYERS)
            {
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
            }
        }

        UpdateVictim();
    }

private:
    EventMap _events;
};

// 96508 - Winds Pre-effect Warning
class spell_conclave_of_wind_winds_pre_effect_warning : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Nobody answered the distance checker before the warning ran out
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Creature* councillor = Object::ToCreature(GetCaster()))
            if (councillor->IsAIEnabled())
                councillor->AI()->DoAction(ACTION_NO_NEARBY_PLAYER);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_conclave_of_wind_winds_pre_effect_warning::AfterRemove, EFFECT_0,
            SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 89843 - Teleport To Center (North)
// 89844 - Teleport To Center (West)
class spell_conclave_of_wind_teleport_to_center : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        if (Creature* creature = GetCaster()->ToCreature())
            dest.Relocate(creature->GetHomePosition());
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_conclave_of_wind_teleport_to_center::SetDest, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

WorldObject* GetWindBlastTrigger(Unit* caster)
{
    InstanceScript* instance = caster->GetInstanceScript();
    if (!instance)
        return nullptr;

    Creature* rohash = instance->GetCreature(DATA_ROHASH);
    if (!rohash || !rohash->IsAIEnabled())
        return nullptr;

    return ObjectAccessor::GetCreature(*caster, rohash->AI()->GetGUID(DATA_WIND_BLAST_TRIGGER));
}

// 86193 - Wind Blast
class spell_conclave_of_wind_wind_blast : public SpellScript
{
    void SetTarget(WorldObject*& target)
    {
        if (WorldObject* trigger = GetWindBlastTrigger(GetCaster()))
            target = trigger;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_conclave_of_wind_wind_blast::SetTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

class spell_conclave_of_wind_wind_blast_aura : public AuraScript
{
    void HandleTick(AuraEffect const* aurEff)
    {
        // The channel triggers its spell from Rohash, not from the trigger it is aimed at
        PreventDefaultAction();
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, aurEff->GetSpellEffectInfo().TriggerSpell, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_conclave_of_wind_wind_blast_aura::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 85480 - Wind Blast
class spell_conclave_of_wind_wind_blast_triggered : public SpellScript
{
    void SetTarget(WorldObject*& target)
    {
        if (WorldObject* trigger = GetWindBlastTrigger(GetCaster()))
            target = trigger;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_conclave_of_wind_wind_blast_triggered::SetTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

// 85483 - Wind Blast
class spell_conclave_of_wind_wind_blast_effect : public SpellScript
{
    void CopyTargets(std::list<WorldObject*>& targets)
    {
        _targets = targets;
    }

    void StoreTargets(std::list<WorldObject*>& targets)
    {
        // The damage effect hits the same players as the knockback
        targets = _targets;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_conclave_of_wind_wind_blast_effect::CopyTargets, EFFECT_0,
            TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_conclave_of_wind_wind_blast_effect::StoreTargets, EFFECT_1,
            TARGET_UNIT_CONE_CASTER_TO_DEST_ENTRY);
    }

    std::list<WorldObject*> _targets;
};

// 86498 - Hurricane
class spell_conclave_of_wind_hurricane : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HURRICANE_RIDE_VEHICLE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), SPELL_HURRICANE_RIDE_VEHICLE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_conclave_of_wind_hurricane::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 86481 - Hurricane
class spell_conclave_of_wind_hurricane_ride_vehicle : public SpellScript
{
    void SetTarget(WorldObject*& target)
    {
        if (InstanceScript* instance = GetCaster()->GetInstanceScript())
            if (Creature* hurricane = ObjectAccessor::GetCreature(*GetCaster(), instance->GetGuidData(DATA_FREE_HURRICANE_VEHICLE)))
                target = hurricane;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_conclave_of_wind_hurricane_ride_vehicle::SetTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

// 86290 - Toxic Spores
class spell_conclave_of_wind_toxic_spores : public SpellScript
{
    void HandleForceCast(SpellEffIndex effIndex)
    {
        // Cast as non-triggered so that the client and its addons see the cast
        PreventHitDefaultEffect(effIndex);
        GetHitUnit()->CastSpell(GetHitUnit(), GetSpellInfo()->GetEffect(effIndex).TriggerSpell);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_conclave_of_wind_toxic_spores::HandleForceCast, EFFECT_0, SPELL_EFFECT_FORCE_CAST);
    }
};

// 86367 - Sleet Storm
class spell_conclave_of_wind_sleet_storm : public SpellScript
{
    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = uint32(targets.size());
    }

    void SplitDamage()
    {
        if (!_targetCount)
            return;

        SetHitDamage(GetHitDamage() / int32(_targetCount));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_conclave_of_wind_sleet_storm::CountTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnHit += SpellHitFn(spell_conclave_of_wind_sleet_storm::SplitDamage);
    }

    uint32 _targetCount = 0;
};
}

void AddSC_boss_conclave_of_wind()
{
    using namespace ThroneOfTheFourWinds::ConclaveOfWind;
    RegisterThroneOfTheFourWindsCreatureAI(boss_anshal);
    RegisterThroneOfTheFourWindsCreatureAI(boss_nezir);
    RegisterThroneOfTheFourWindsCreatureAI(boss_rohash);
    RegisterThroneOfTheFourWindsCreatureAI(npc_conclave_of_wind_ravenous_creeper_trigger);
    RegisterThroneOfTheFourWindsCreatureAI(npc_conclave_of_wind_ravenous_creeper);
    RegisterSpellScript(spell_conclave_of_wind_winds_pre_effect_warning);
    RegisterSpellScript(spell_conclave_of_wind_teleport_to_center);
    RegisterSpellAndAuraScriptPair(spell_conclave_of_wind_wind_blast, spell_conclave_of_wind_wind_blast_aura);
    RegisterSpellScript(spell_conclave_of_wind_wind_blast_triggered);
    RegisterSpellScript(spell_conclave_of_wind_wind_blast_effect);
    RegisterSpellScript(spell_conclave_of_wind_hurricane);
    RegisterSpellScript(spell_conclave_of_wind_hurricane_ride_vehicle);
    RegisterSpellScript(spell_conclave_of_wind_toxic_spores);
    RegisterSpellScript(spell_conclave_of_wind_sleet_storm);
}
