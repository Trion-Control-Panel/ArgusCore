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
#include "blackwing_descent.h"
#include "CommonPredicates.h"
#include "Containers.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace BlackwingDescent::Atramedes
{
enum Spells
{
    // Atramedes
    SPELL_DEVASTATION_TRIGGER               = 78898,
    SPELL_SOUND_BAR                         = 89683,
    SPELL_SONAR_PULSE                       = 77672,
    SPELL_MODULATION                        = 77612,
    SPELL_SEARING_FLAME                     = 77840,
    SPELL_SONIC_BREATH                      = 78075,
    SPELL_SONIC_BREATH_CAST                 = 78098,
    SPELL_TAKE_OFF_ANIM_KIT                 = 86915,
    SPELL_SONAR_PULSE_TRIGGER               = 92519,
    SPELL_SONAR_BOMB                        = 92557,
    SPELL_ROARING_FLAME_BREATH              = 78207,

    // Sonar Pulse
    SPELL_SONAR_PULSE_PERIODIC_TRIGGER      = 77674,

    // Tracking Flames & Reverberating Flame
    SPELL_TRACKING                          = 78092,

    // Reverberating Flame
    SPELL_ROARING_FLAME_BREATH_REVERSE_CAST = 78230,
    SPELL_ROARING_FLAME_SUMMON              = 78272,
    SPELL_AGGRO_CREATOR                     = 63709,
    SPELL_SONIC_FLAMES                      = 78945,
    SPELL_ROARING_FLAME_BREATH_PERIODIC     = 78354,
    SPELL_BUILDING_SPEED_TRIGGER            = 78217,

    // Roaring Flame (ground fire left behind)
    SPELL_ROARING_FLAME_VISUAL              = 78024,
    SPELL_ROARING_FLAME_PERIODIC            = 78018,

    // Lord Victor Nefarius
    SPELL_SUMMON_IMP                        = 92625,
    SPELL_DESTROY_SHIELD                    = 92607,
    SPELL_AURA_OF_DREAD                     = 78494,

    // Obnoxious Fiend
    SPELL_OBNOXIOUS                         = 92677,

    // Ancient Dwarven Shield / player
    SPELL_RESONATING_CLASH_GROUND           = 77611,
    SPELL_RESONATING_CLASH_AIR              = 78168,
    SPELL_RESONATING_CLASH_RESET_ENERGY     = 77709,
    SPELL_NOISY                             = 78897
};

enum Texts
{
    // Atramedes
    SAY_AGGRO                   = 0,
    SAY_ANNOUNCE_SEARING_FLAME  = 1,
    SAY_SEARING_FLAME           = 2,
    SAY_FLIGHT_PHASE            = 3,
    SAY_SLAY                    = 4,
    SAY_DEATH                   = 5,

    // Lord Victor Nefarius
    SAY_INTRO                   = 0,
    SAY_SUMMON_FIEND            = 1,
    SAY_DESTROY_SHIELD          = 2
};

enum Sounds
{
    SOUND_ID_ATRAMEDES_VERTIGO = 20828
};

enum Events
{
    // Atramedes
    EVENT_CLOSE_DOOR = 1,
    EVENT_SONAR_PULSE,
    EVENT_MODULATION,
    EVENT_SEARING_FLAME,
    EVENT_SONIC_BREATH,
    EVENT_LIFTOFF,
    EVENT_LAND,
    EVENT_REENGAGE_PLAYERS,

    // Lord Victor Nefarius
    EVENT_SAY_INTRO,
    EVENT_SUMMON_FIEND,

    // Obnoxious Fiend
    EVENT_FOCUS_PLAYER,
    EVENT_OBNOXIOUS,

    // Reverberating Flame
    EVENT_MOVE_TO_DWARVEN_SHIELD,
    EVENT_CHECK_TRACKING_TARGET
};

enum Actions
{
    // Atramedes (sent by the instance when the Ancient Bell is rung)
    ACTION_START_INTRO              = 0,

    // Lord Victor Nefarius
    ACTION_DESTROY_SHIELD           = 0,
    ACTION_STOP_SUMMONING_FIENDS    = 1,
    ACTION_START_SUMMONING_FIENDS   = 2
};

enum MovePoints
{
    // Atramedes
    POINT_NONE = 0,
    POINT_LIFTOFF,
    POINT_LAND,

    // Reverberating Flame
    POINT_DWARVEN_SHIELD
};

enum Phases
{
    PHASE_GROUND    = 1,
    PHASE_AIR       = 2
};

enum Data
{
    // Setter
    DATA_LAST_USED_ANCIENT_DWARVEN_SHIELD   = 0,
    DATA_ADD_NOISY_PLAYER                   = 1,
    DATA_REMOVE_NOISY_PLAYER                = 2,
    DATA_LAST_SHIELD_USER                   = 3,

    // Getter
    DATA_IS_IN_AIR                          = 0,
    DATA_HAS_NOISY_PLAYER                   = 1
};

Position const LiftoffPosition                  = { 130.655f, -226.637f, 113.21f  };
Position const LandPosition                     = { 124.575f, -224.797f, 75.4534f };
Position const LordVictorNefariusSummonPosition = { 92.91319f, -223.9931f, 96.8985f, 0.0f };

struct AncientDwarvenShieldSpawn
{
    uint32 Entry;
    Position Pos;
};

// The ten Ancient Dwarven Shields along the walls of the Athenaeum (not spawned by the 7.3.5 world data)
AncientDwarvenShieldSpawn const AncientDwarvenShields[] =
{
    { 42956, { 106.283f, -276.951f, 76.7294f, 1.01229f } },
    { 42954, { 108.625f, -171.259f, 76.7299f, 5.02655f } },
    { 42958, { 152.005f, -173.882f, 76.7294f, 4.29351f } },
    { 42947, { 130.481f, -282.245f, 76.7299f, 1.46608f } },
    { 42949, { 153.931f, -276.589f, 76.7299f, 1.88496f } },
    { 41445, { 129.568f, -167.481f, 76.7299f, 4.85202f } },
    { 42960, { 169.575f, -262.495f, 76.7297f, 2.42601f } },
    { 42951, { 169.712f, -186.167f, 76.7297f, 3.89208f } },
    { 42954, { 181.769f, -253.035f, 76.7294f, 2.68781f } },
    { 42956, { 182.734f, -196.465f, 76.7294f, 3.52556f } }
};

struct boss_atramedes : public BossAI
{
    boss_atramedes(Creature* creature) : BossAI(creature, DATA_ATRAMEDES) { }

    void Reset() override
    {
        _Reset();
        _noisyPlayerGUIDs.clear();
        _lastShieldUserGUID.Clear();
        _lastUsedAncientDwarvenShieldGUID.Clear();
        _reverberatingFlameGUID.Clear();
        me->SetDisableGravity(false);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        RespawnShields();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        instance->DoUpdateWorldState(WORLD_STATE_ID_SILENCE_IS_GOLDEN, 0);
        Talk(SAY_AGGRO);
        DoCastSelf(SPELL_DEVASTATION_TRIGGER);
        DoCastSelf(SPELL_SOUND_BAR);
        events.SetPhase(PHASE_GROUND);
        events.ScheduleEvent(EVENT_CLOSE_DOOR, 5s, 0, PHASE_GROUND);
        ScheduleGroundEvents(14s + 500ms, 46s, 24s, 1min + 31s);

        if (IsHeroic())
            DoSummon(NPC_LORD_VICTOR_NEFARIUS_ATRAMEDES, LordVictorNefariusSummonPosition, 0s, TEMPSUMMON_MANUAL_DESPAWN);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        Cleanup();
        summons.DespawnAll();
        DespawnShields();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Cleanup();
        DespawnShields();
        Talk(SAY_DEATH);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY, victim);
    }

    void JustSummoned(Creature* summon) override
    {
        switch (summon->GetEntry())
        {
            case NPC_SONAR_PULSE:
            {
                summons.Summon(summon);
                // The pulse travels away from Atramedes in a straight line and fades out at the end of its path
                ObjectGuid const atramedesGuid = me->GetGUID();
                summon->m_Events.AddEventAtOffset([summon, atramedesGuid]()
                {
                    summon->CastSpell(summon, SPELL_SONAR_PULSE_PERIODIC_TRIGGER);
                    summon->m_Events.AddEventAtOffset([summon, atramedesGuid]()
                    {
                        Creature* atramedes = ObjectAccessor::GetCreature(*summon, atramedesGuid);
                        if (!atramedes)
                        {
                            summon->DespawnOrUnsummon();
                            return;
                        }

                        Position pos = summon->GetPosition();
                        pos.m_positionZ += 2.0f; // avoid hiccups due to uneven terrain
                        float angle = summon->GetAbsoluteAngle(atramedes) - summon->GetOrientation();

                        summon->MovePositionToFirstCollision(pos, 100.0f, angle);
                        summon->GetMotionMaster()->MovePoint(POINT_NONE, pos, false);
                        if (uint32 duration = summon->movespline->Duration())
                            summon->DespawnOrUnsummon(Milliseconds(duration));
                        else
                            summon->DespawnOrUnsummon(1s);
                    }, 800ms);
                }, 400ms);
                break;
            }
            case NPC_TRACKING_FLAMES:
                summons.Summon(summon);
                if (TempSummon* tempSummon = summon->ToTempSummon())
                {
                    if (Unit* summoner = tempSummon->GetSummonerUnit())
                    {
                        summon->CastSpell(summoner, SPELL_TRACKING);
                        summon->GetMotionMaster()->MoveFollow(summoner, 0.0f);
                        me->SetFacingToObject(summon);
                        DoCast(summon, SPELL_SONIC_BREATH_CAST);
                    }
                }
                break;
            case NPC_SONAR_PULSE_BOMB:
                summons.Summon(summon);
                DoCast(summon, SPELL_SONAR_BOMB, true);
                break;
            case NPC_REVERBERATING_FLAME:
                summons.Summon(summon);
                _reverberatingFlameGUID = summon->GetGUID();
                break;
            default:
                summons.Summon(summon);
                break;
        }
    }

    uint32 GetData(uint32 type) const override
    {
        switch (type)
        {
            case DATA_IS_IN_AIR:
                return events.IsInPhase(PHASE_AIR) ? 1 : 0;
            case DATA_HAS_NOISY_PLAYER:
                return _noisyPlayerGUIDs.empty() ? 0 : 1;
            default:
                break;
        }

        return 0;
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        switch (type)
        {
            case DATA_LAST_USED_ANCIENT_DWARVEN_SHIELD:
                _lastUsedAncientDwarvenShieldGUID = guid;
                if (Creature* flame = ObjectAccessor::GetCreature(*me, _reverberatingFlameGUID))
                    if (flame->IsAIEnabled())
                        flame->AI()->SetGUID(guid, DATA_LAST_USED_ANCIENT_DWARVEN_SHIELD);
                break;
            case DATA_ADD_NOISY_PLAYER:
                _noisyPlayerGUIDs.insert(guid);
                break;
            case DATA_REMOVE_NOISY_PLAYER:
                _noisyPlayerGUIDs.erase(guid);
                break;
            case DATA_LAST_SHIELD_USER:
                _lastShieldUserGUID = guid;
                if (Creature* flame = ObjectAccessor::GetCreature(*me, _reverberatingFlameGUID))
                    if (flame->IsAIEnabled())
                        flame->AI()->SetGUID(guid, DATA_LAST_SHIELD_USER);
                break;
            default:
                break;
        }
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        if (type == DATA_LAST_USED_ANCIENT_DWARVEN_SHIELD)
            return _lastUsedAncientDwarvenShieldGUID;

        return ObjectGuid::Empty;
    }

    void MovementInform(uint32 motionType, uint32 pointId) override
    {
        if (motionType != POINT_MOTION_TYPE && motionType != EFFECT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_LIFTOFF:
                me->SetDisableGravity(true);
                Talk(SAY_FLIGHT_PHASE);
                DoCastSelf(SPELL_SONAR_PULSE_TRIGGER);
                DoCastSelf(SPELL_ROARING_FLAME_BREATH);
                events.ScheduleEvent(EVENT_LAND, 31s, 0, PHASE_AIR);
                break;
            case POINT_LAND:
                me->SetDisableGravity(false);
                events.SetPhase(PHASE_GROUND);
                events.ScheduleEvent(EVENT_REENGAGE_PLAYERS, 800ms, 0, PHASE_GROUND);
                ScheduleGroundEvents(14s, 51s, 22s, 1min + 33s);

                if (Creature* nefarius = instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_ATRAMEDES))
                    if (nefarius->IsAIEnabled())
                        nefarius->AI()->DoAction(ACTION_START_SUMMONING_FIENDS);
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        // The 7.3.5 world data spawns Atramedes already landed in the Athenaeum, so the bell only makes him roar
        if (action == ACTION_START_INTRO && !me->IsEngaged())
            me->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if ((me->HasUnitState(UNIT_STATE_CASTING) && !events.IsInPhase(PHASE_AIR)) || me->HasUnitState(UNIT_STATE_STUNNED))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CLOSE_DOOR:
                    if (GameObject* door = instance->GetGameObject(DATA_ATHENAEUM_DOOR))
                        door->SetGoState(GO_STATE_READY);
                    break;
                case EVENT_SONAR_PULSE:
                    DoCastAOE(SPELL_SONAR_PULSE);
                    events.Repeat(11s);
                    break;
                case EVENT_MODULATION:
                    DoCastAOE(SPELL_MODULATION);
                    events.Repeat(22s, 26s);
                    break;
                case EVENT_SEARING_FLAME:
                    Talk(SAY_ANNOUNCE_SEARING_FLAME);
                    Talk(SAY_SEARING_FLAME);
                    me->StopMoving();
                    DoCastSelf(SPELL_SEARING_FLAME);
                    // Patch 4.1: Searing Flame puts Modulation on a 6 seconds cooldown
                    events.RescheduleEvent(EVENT_MODULATION, 6s, 0, PHASE_GROUND);
                    break;
                case EVENT_SONIC_BREATH:
                    DoCastAOE(SPELL_SONIC_BREATH);
                    events.Repeat(42s, 43s);
                    break;
                case EVENT_LIFTOFF:
                    events.SetPhase(PHASE_AIR);
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    DoCastSelf(SPELL_TAKE_OFF_ANIM_KIT);
                    me->GetMotionMaster()->MoveTakeoff(POINT_LIFTOFF, LiftoffPosition);

                    if (Creature* nefarius = instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_ATRAMEDES))
                        if (nefarius->IsAIEnabled())
                            nefarius->AI()->DoAction(ACTION_STOP_SUMMONING_FIENDS);
                    break;
                case EVENT_LAND:
                    me->RemoveAurasDueToSpell(SPELL_SONAR_PULSE_TRIGGER);
                    me->InterruptNonMeleeSpells(true);
                    summons.DespawnEntry(NPC_REVERBERATING_FLAME);
                    _reverberatingFlameGUID.Clear();
                    me->GetMotionMaster()->MoveLand(POINT_LAND, LandPosition, {}, me->GetSpeed(MOVE_RUN) * 3.0f);
                    break;
                case EVENT_REENGAGE_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void ScheduleGroundEvents(Milliseconds sonarPulse, Milliseconds searingFlame, Milliseconds sonicBreath, Milliseconds liftoff)
    {
        events.ScheduleEvent(EVENT_SONAR_PULSE, sonarPulse, 0, PHASE_GROUND);
        events.ScheduleEvent(EVENT_MODULATION, 13s, 0, PHASE_GROUND);
        events.ScheduleEvent(EVENT_SEARING_FLAME, searingFlame, 0, PHASE_GROUND);
        events.ScheduleEvent(EVENT_SONIC_BREATH, sonicBreath, 0, PHASE_GROUND);
        events.ScheduleEvent(EVENT_LIFTOFF, liftoff, 0, PHASE_GROUND);
    }

    void Cleanup()
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_NOISY);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TRACKING);
        if (GameObject* door = instance->GetGameObject(DATA_ATHENAEUM_DOOR))
            door->SetGoState(GO_STATE_ACTIVE);
    }

    void DespawnShields()
    {
        for (ObjectGuid const& guid : _shieldGUIDs)
            if (Creature* shield = ObjectAccessor::GetCreature(*me, guid))
                shield->DespawnOrUnsummon();
        _shieldGUIDs.clear();
    }

    void RespawnShields()
    {
        DespawnShields();
        for (AncientDwarvenShieldSpawn const& spawn : AncientDwarvenShields)
            if (TempSummon* shield = me->SummonCreature(spawn.Entry, spawn.Pos, TEMPSUMMON_MANUAL_DESPAWN))
                _shieldGUIDs.push_back(shield->GetGUID());
    }

    GuidSet _noisyPlayerGUIDs;
    GuidVector _shieldGUIDs;
    ObjectGuid _lastShieldUserGUID;
    ObjectGuid _lastUsedAncientDwarvenShieldGUID;
    ObjectGuid _reverberatingFlameGUID;
};

// 41445, 42947, 42949, 42951, 42954, 42956, 42958, 42960 - Ancient Dwarven Shield
struct npc_atramedes_ancient_dwarven_shield : public NullCreatureAI
{
    npc_atramedes_ancient_dwarven_shield(Creature* creature) : NullCreatureAI(creature), _instance(me->GetInstanceScript()) { }

    void JustAppeared() override
    {
        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(4s);
    }

    // The 7.3.5 template gives the shields a gossip flag rather than a spell click, so the shield is used through gossip
    bool OnGossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);

        Creature* atramedes = _instance ? _instance->GetCreature(DATA_ATRAMEDES) : nullptr;
        if (!atramedes || !atramedes->IsEngaged() || !atramedes->IsAIEnabled() || me->HasUnitFlag(UNIT_FLAG_UNINTERACTIBLE))
            return true;

        if (atramedes->AI()->GetData(DATA_IS_IN_AIR))
            player->CastSpell(player, SPELL_RESONATING_CLASH_AIR, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(me->GetGUID()));
        else
            DoCastSelf(SPELL_RESONATING_CLASH_GROUND);

        // Clears the sound of everyone around the shield (the spell click of the 4.3.4 data)
        DoCastSelf(SPELL_RESONATING_CLASH_RESET_ENERGY, true);

        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        return true;
    }

private:
    InstanceScript* _instance;
};

// 49580 - Lord Victor Nefarius (heroic)
struct npc_atramedes_lord_victor_nefarius : public NullCreatureAI
{
    npc_atramedes_lord_victor_nefarius(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_AURA_OF_DREAD, true);
        _events.ScheduleEvent(EVENT_SAY_INTRO, 10s);
        _events.ScheduleEvent(EVENT_SUMMON_FIEND, 30s);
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
                case EVENT_SAY_INTRO:
                    Talk(SAY_INTRO);
                    break;
                case EVENT_SUMMON_FIEND:
                    Talk(SAY_SUMMON_FIEND);
                    DoCastSelf(SPELL_SUMMON_IMP);
                    _events.Repeat(35s);
                    break;
                default:
                    break;
            }
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_DESTROY_SHIELD:
                Talk(SAY_DESTROY_SHIELD);
                DoCastAOE(SPELL_DESTROY_SHIELD);
                break;
            case ACTION_STOP_SUMMONING_FIENDS:
                _events.CancelEvent(EVENT_SUMMON_FIEND);
                break;
            case ACTION_START_SUMMONING_FIENDS:
                _events.RescheduleEvent(EVENT_SUMMON_FIEND, 30s);
                break;
            default:
                break;
        }
    }

private:
    EventMap _events;
};

// 49740 - Obnoxious Fiend
// The 4.3.4 fiend rides its victim through a player vehicle aura (92647) that does not exist in 7.3.5, so it chases a
// random player instead and keeps raising that player's sound with Obnoxious.
struct npc_atramedes_obnoxious_fiend : public ScriptedAI
{
    npc_atramedes_obnoxious_fiend(Creature* creature) : ScriptedAI(creature) { }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(2s);
    }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_FOCUS_PLAYER, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        UpdateVictim();

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FOCUS_PLAYER:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                    {
                        AddThreat(target, 50000000.0f);
                        AttackStart(target);
                    }
                    me->SetReactState(REACT_AGGRESSIVE);
                    _events.ScheduleEvent(EVENT_OBNOXIOUS, 2s + 500ms);
                    break;
                case EVENT_OBNOXIOUS:
                    if (Unit* victim = me->GetVictim())
                        if (me->IsWithinMeleeRange(victim))
                            DoCast(victim, SPELL_OBNOXIOUS);
                    _events.Repeat(2s + 500ms);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 41962 - Reverberating Flame
struct npc_atramedes_reverberating_flame : public NullCreatureAI
{
    npc_atramedes_reverberating_flame(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        // Template auras of the 4.3.4 data: the trail of fire and the speed build-up
        DoCastSelf(SPELL_ROARING_FLAME_BREATH_PERIODIC, true);
        DoCastSelf(SPELL_BUILDING_SPEED_TRIGGER, true);
        DoCastSelf(SPELL_ROARING_FLAME_BREATH_REVERSE_CAST);
        DoCastSelf(SPELL_AGGRO_CREATOR);
        if (Unit* target = summoner->ToUnit())
            TrackTarget(target);
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        switch (type)
        {
            case DATA_LAST_USED_ANCIENT_DWARVEN_SHIELD:
                _lastUsedDwarvenShieldGUID = guid;

                me->InterruptNonMeleeSpells(true);
                me->GetMotionMaster()->Clear();
                me->StopMoving();
                me->SetTarget(ObjectGuid::Empty);
                _events.Reset();
                _events.ScheduleEvent(EVENT_MOVE_TO_DWARVEN_SHIELD, 2s);
                break;
            case DATA_LAST_SHIELD_USER:
                _lastUsedDwarvenShieldUserGUID = guid;
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 motionType, uint32 pointId) override
    {
        if (motionType != POINT_MOTION_TYPE || pointId != POINT_DWARVEN_SHIELD)
            return;

        DoCastSelf(SPELL_SONIC_FLAMES);
        Unit* target = ObjectAccessor::GetUnit(*me, _lastUsedDwarvenShieldUserGUID);
        if (!target || !target->IsAlive())
            target = me->SelectNearestPlayer(100.0f);

        if (target)
            TrackTarget(target);

        _lastUsedDwarvenShieldUserGUID.Clear();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MOVE_TO_DWARVEN_SHIELD:
                    if (Creature* shield = ObjectAccessor::GetCreature(*me, _lastUsedDwarvenShieldGUID))
                        me->GetMotionMaster()->MovePoint(POINT_DWARVEN_SHIELD, shield->GetPosition());
                    _lastUsedDwarvenShieldGUID.Clear();
                    break;
                case EVENT_CHECK_TRACKING_TARGET:
                {
                    Unit* target = ObjectAccessor::GetUnit(*me, me->GetTarget());
                    if (!target || !target->IsAlive())
                    {
                        if (Player* player = me->SelectNearestPlayer(100.0f))
                            TrackTarget(player);
                    }
                    else
                        _events.Repeat(500ms);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    void TrackTarget(Unit* target)
    {
        DoCast(target, SPELL_TRACKING);
        me->GetMotionMaster()->MoveFollow(target, 0.0f);
        me->SetTarget(target->GetGUID());
        _events.ScheduleEvent(EVENT_CHECK_TRACKING_TARGET, 500ms);
    }

    EventMap _events;
    ObjectGuid _lastUsedDwarvenShieldGUID;
    ObjectGuid _lastUsedDwarvenShieldUserGUID;
};

// 42001 - Reverberating Flame (the burning patch left by the Roaring Flame Breath trail)
struct npc_atramedes_roaring_flame : public NullCreatureAI
{
    npc_atramedes_roaring_flame(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_ROARING_FLAME_VISUAL, true);
        DoCastSelf(SPELL_ROARING_FLAME_PERIODIC, true);

        // Summoned by the Reverberating Flame, so hand it to Atramedes to be cleaned up with the encounter
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* atramedes = instance->GetCreature(DATA_ATRAMEDES))
                if (atramedes->IsAIEnabled())
                    atramedes->AI()->JustSummoned(me);
    }
};

// 77612 - Modulation
class spell_atramedes_modulation : public SpellScript
{
    void ChangeDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        // Every point of sound adds 1% damage
        int32 damage = GetHitDamage();
        AddPct(damage, target->GetPower(POWER_ALTERNATE_POWER));
        SetHitDamage(damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_atramedes_modulation::ChangeDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 78230 - Roaring Flame Breath Reverse Cast
class spell_atramedes_roaring_flame_breath_reverse_cast : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
            GetHitUnit()->CastSpell(caster, uint32(GetEffectInfo(effIndex).CalcValue()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_atramedes_roaring_flame_breath_reverse_cast::HandleScriptEffect, EFFECT_0,
            SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 78221 - Roaring Flame Breath
class spell_atramedes_roaring_flame_breath : public AuraScript
{
    void HandleTick(AuraEffect const* aurEff)
    {
        // The flame burns around itself, not around Atramedes
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), aurEff->GetSpellEffectInfo().TriggerSpell, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_atramedes_roaring_flame_breath::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 78431 - Roaring Flame Breath Fire Periodic
class spell_atramedes_roaring_flame_breath_fire_periodic : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ROARING_FLAME_SUMMON });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Leave a burning patch behind unless one is already burning here
        if (targets.empty())
            GetCaster()->CastSpell(GetCaster(), SPELL_ROARING_FLAME_SUMMON, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_atramedes_roaring_flame_breath_fire_periodic::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 77611 - Resonating Clash
class spell_atramedes_resonating_clash_ground : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex effIndex)
    {
        Unit* caster = GetCaster();
        Creature* target = GetHitCreature();
        if (!target || !caster || !target->IsAIEnabled())
            return;

        target->AI()->SetGUID(caster->GetGUID(), DATA_LAST_USED_ANCIENT_DWARVEN_SHIELD);
        target->CastSpell(target, uint32(GetEffectInfo(effIndex).CalcValue()), true);
        target->PlayDirectSound(SOUND_ID_ATRAMEDES_VERTIGO);

        // Atramedes is immune to interrupt mechanics, so the clash interrupts him directly
        target->InterruptNonMeleeSpells(true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_atramedes_resonating_clash_ground::HandleScriptEffect, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 78168 - Resonating Clash
class spell_atramedes_resonating_clash_air : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Creature* target = GetHitCreature();
        if (!target || !caster || !target->IsAIEnabled())
            return;

        if (Unit* shield = GetOriginalCaster())
            target->AI()->SetGUID(shield->GetGUID(), DATA_LAST_USED_ANCIENT_DWARVEN_SHIELD);

        target->AI()->SetGUID(caster->GetGUID(), DATA_LAST_SHIELD_USER);
        target->PlayDirectSound(SOUND_ID_ATRAMEDES_VERTIGO);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_atramedes_resonating_clash_air::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 77709 - Resonating Clash
class spell_atramedes_resonating_clash : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex effIndex)
    {
        GetHitUnit()->RemoveAurasDueToSpell(uint32(GetEffectInfo(effIndex).CalcValue()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_atramedes_resonating_clash::HandleScriptEffect, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 88824 - Sound Bar
class spell_atramedes_sound_bar : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_NOISY });
    }

    void HandleNoisyAura(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        InstanceScript* instance = target->GetInstanceScript();
        if (!instance)
            return;

        if (target->GetPower(POWER_ALTERNATE_POWER) >= target->GetMaxPower(POWER_ALTERNATE_POWER))
        {
            if (!target->HasAura(SPELL_NOISY))
                if (Creature* atramedes = instance->GetCreature(DATA_ATRAMEDES))
                    if (atramedes->IsAIEnabled())
                        atramedes->AI()->SetGUID(target->GetGUID(), DATA_ADD_NOISY_PLAYER);

            target->CastSpell(target, SPELL_NOISY, aurEff);
        }

        // Silence is Golden fails as soon as anyone's sound bar goes over 50%
        if (target->GetPower(POWER_ALTERNATE_POWER) > 50)
            if (!instance->instance->GetWorldStateValue(WORLD_STATE_ID_SILENCE_IS_GOLDEN))
                instance->DoUpdateWorldState(WORLD_STATE_ID_SILENCE_IS_GOLDEN, 1);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_atramedes_sound_bar::HandleNoisyAura, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 78897 - Noisy!
class spell_atramedes_noisy : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (InstanceScript* instance = GetTarget()->GetInstanceScript())
            if (Creature* atramedes = instance->GetCreature(DATA_ATRAMEDES))
                if (atramedes->IsAIEnabled())
                    atramedes->AI()->SetGUID(GetTarget()->GetGUID(), DATA_REMOVE_NOISY_PLAYER);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_atramedes_noisy::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 77717 - Vertigo
class spell_atramedes_vertigo : public AuraScript
{
    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        // Once the stun wears off Atramedes burns the shield that was used
        Unit* target = GetTarget();
        target->CastSpell(target, uint32(aurEff->GetSpellEffectInfo().CalcValue()), true);

        if (InstanceScript* instance = target->GetInstanceScript())
            if (Creature* nefarius = instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_ATRAMEDES))
                if (nefarius->IsAIEnabled())
                    nefarius->AI()->DoAction(ACTION_DESTROY_SHIELD);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_atramedes_vertigo::AfterRemove, EFFECT_1, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 78864 - Sonic Flames
class spell_atramedes_sonic_flames : public SpellScript
{
    void SetTarget(WorldObject*& target)
    {
        if (InstanceScript* instance = GetCaster()->GetInstanceScript())
            if (Creature* atramedes = instance->GetCreature(DATA_ATRAMEDES))
                if (atramedes->IsAIEnabled())
                    if (Creature* shield = ObjectAccessor::GetCreature(*GetCaster(), atramedes->AI()->GetGUID(DATA_LAST_USED_ANCIENT_DWARVEN_SHIELD)))
                        target = shield;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_atramedes_sonic_flames::SetTarget, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

class spell_atramedes_sonic_flames_aura : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        PreventDefaultAction();
        caster->CastSpell(GetTarget(), aurEff->GetSpellEffectInfo().TriggerSpell, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_atramedes_sonic_flames_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 78898 - Devastation Trigger
class spell_atramedes_devastation_trigger : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // Devastation only fires while someone is Noisy!
        if (Creature* target = GetTarget()->ToCreature())
            if (!target->IsAIEnabled() || !target->AI()->GetData(DATA_HAS_NOISY_PLAYER))
                PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_atramedes_devastation_trigger::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 78075 - Sonic Breath
class spell_atramedes_sonic_breath : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        // Never the tank, one random other player
        std::list<WorldObject*> copy = targets;
        targets.remove_if(Trinity::Predicates::IsVictimOf(GetCaster()));
        if (targets.empty())
            targets = copy;

        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_atramedes_sonic_breath::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 92607 - Destroy Shield
class spell_atramedes_destroy_shield : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Only shields that are still usable
        targets.remove_if([](WorldObject const* obj)
        {
            Unit const* unit = obj->ToUnit();
            return !unit || unit->HasUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        });

        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_atramedes_destroy_shield::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};
}

void AddSC_boss_atramedes()
{
    using namespace BlackwingDescent;
    using namespace BlackwingDescent::Atramedes;
    RegisterBlackwingDescentCreatureAI(boss_atramedes);
    RegisterBlackwingDescentCreatureAI(npc_atramedes_ancient_dwarven_shield);
    RegisterBlackwingDescentCreatureAI(npc_atramedes_lord_victor_nefarius);
    RegisterBlackwingDescentCreatureAI(npc_atramedes_obnoxious_fiend);
    RegisterBlackwingDescentCreatureAI(npc_atramedes_reverberating_flame);
    RegisterBlackwingDescentCreatureAI(npc_atramedes_roaring_flame);
    RegisterSpellScript(spell_atramedes_modulation);
    RegisterSpellScript(spell_atramedes_roaring_flame_breath_reverse_cast);
    RegisterSpellScript(spell_atramedes_roaring_flame_breath);
    RegisterSpellScript(spell_atramedes_roaring_flame_breath_fire_periodic);
    RegisterSpellScript(spell_atramedes_resonating_clash_ground);
    RegisterSpellScript(spell_atramedes_resonating_clash_air);
    RegisterSpellScript(spell_atramedes_resonating_clash);
    RegisterSpellScript(spell_atramedes_sound_bar);
    RegisterSpellScript(spell_atramedes_noisy);
    RegisterSpellScript(spell_atramedes_vertigo);
    RegisterSpellAndAuraScriptPair(spell_atramedes_sonic_flames, spell_atramedes_sonic_flames_aura);
    RegisterSpellScript(spell_atramedes_devastation_trigger);
    RegisterSpellScript(spell_atramedes_sonic_breath);
    RegisterSpellScript(spell_atramedes_destroy_shield);
}
