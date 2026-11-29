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
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "Vehicle.h"

namespace BlackwingDescent::Magmaw
{
enum Spells
{
    // Magmaw
    SPELL_BIRTH                                 = 26586,
    SPELL_MAGMA_SPIT_TARGETING                  = 95280,
    SPELL_MAGMA_SPIT_MISSILE                    = 78359,
    SPELL_LAVA_SPEW                             = 77839,
    SPELL_MAGMA_SPIT_MOLTEN_TANTRUM             = 78068,
    SPELL_MANGLE_DAMAGE                         = 89773,
    SPELL_MANGLE_PERIODIC                       = 78412,
    SPELL_MANGLE_TARGETING                      = 92047,
    SPELL_SWELTERING_ARMOR                      = 78199,
    SPELL_PILLAR_OF_FLAME                       = 77998,
    SPELL_PILLAR_OF_FLAME_MISSILE_PERIODIC      = 78006,
    SPELL_MASSIVE_CRASH                         = 88253,
    SPELL_IMPALE_SELF                           = 77907,
    SPELL_EJECT_PASSENGER_3                     = 95204,
    SPELL_EMOTE_MAGMA_LAVA_SPLASH               = 79461,
    SPELL_EMOTE_SPELLCASTDIRECTED               = 20718,

    // Exposed Head of Magmaw
    SPELL_POINT_OF_VULNERABILITY_SHARE_DAMAGE   = 79010,
    SPELL_POINT_OF_VULNERABILITY                = 79011,
    SPELL_RIDE_VEHICLE_EXPOSED_HEAD             = 89743,
    SPELL_QUEST_INVIS_5                         = 95478,
    SPELL_RIDE_VEHICLE_HEAD                     = 94996,

    // Pillar of Flame
    SPELL_PILLAR_OF_FLAME_DUMMY                 = 78017,
    SPELL_PILLAR_OF_FLAME_PERIODIC              = 77970,

    // Magmaw's Pincer
    SPELL_LAUNCH_HOOK_1                         = 77917,
    SPELL_LAUNCH_HOOK_2                         = 77941,
    SPELL_EJECT_PASSENGER_1                     = 77946,

    // Magmaw Spike Stalker
    SPELL_CHAIN_VISUAL_1                        = 77940,
    SPELL_CHAIN_VISUAL_2                        = 77929,
    SPELL_EJECT_PASSENGER                       = 78643,

    // Lava Parasite
    SPELL_LAVA_PARASITE_PROC_AURA               = 78019,
    SPELL_LAVA_PARASITE_RIDE_VEHICLE            = 78020,
    SPELL_PARASITIC_INFECTION_VOMIT             = 78097,
    SPELL_PARASITIC_INFECTION_DAMAGE            = 78941,

    // Nefarian (heroic)
    SPELL_BLAZING_INFERNO                       = 92153,
    SPELL_SHADOW_BREATH_TARGETING               = 95536,
    SPELL_SHADOW_BREATH                         = 92173,

    // Blazing Bone Construct
    SPELL_IGNITION                              = 92119,
    SPELL_FIERY_SLASH                           = 92144,
    SPELL_ARMAGEDDON                            = 92177
};

enum Events
{
    // Magmaw
    EVENT_MAGMA_PROJECTILE = 1,
    EVENT_LAVA_SPEW,
    EVENT_MANGLE,
    EVENT_PREPARE_MASSIVE_CRASH,
    EVENT_MASSIVE_CRASH,
    EVENT_ANNOUNCE_PINCERS_EXPOSED,
    EVENT_IMPALE_SELF,
    EVENT_SHOW_HEAD,
    EVENT_FINISH_IMPALE_SELF,
    EVENT_BERSERK,

    // Nefarian
    EVENT_TALK_HEROIC_INTRO_1,
    EVENT_TALK_HEROIC_INTRO_2,
    EVENT_BLAZING_INFERNO,
    EVENT_SHADOW_BREATH,
    EVENT_TALK_MAGMAW_DEAD,

    // Lava Parasite
    EVENT_PREPARE_PARASITE,
    EVENT_ENGAGE_PLAYERS,

    // Blazing Bone Construct
    EVENT_FIERY_SLASH
};

enum Phases
{
    PHASE_OUT_OF_COMBAT = 1,
    PHASE_COMBAT        = 2,
    PHASE_IMPALED       = 3
};

enum Actions
{
    // Magmaw
    ACTION_IMPALE_MAGMAW            = 0,
    ACTION_ENABLE_MOUNTING          = 1,
    ACTION_DISABLE_MOUNTING         = 2,
    ACTION_EXPOSE_HEAD              = 4,
    ACTION_COVER_HEAD               = 5,

    // Nefarian
    ACTION_SCHEDULE_SHADOW_BREATH   = 0,
    ACTION_MAGMAW_DEAD              = 1
};

enum Texts
{
    // Magmaw
    SAY_ANNOUNCE_LAVA_PARASITES = 0,
    SAY_ANNOUNCE_EXPOSE_PINCERS = 1,
    SAY_ANNOUNCE_EXPOSED_HEAD   = 2,

    // Nefarian
    SAY_INTRO_1                 = 0,
    SAY_INTRO_2                 = 1,
    SAY_MAGMAW_LOW_HEALTH       = 2,
    SAY_MAGMAW_DEAD             = 3
};

enum BroadcastTexts
{
    BROADCAST_TEXT_WHISPER_MANGLE = 48488
};

enum VehicleSeats
{
    SEAT_MAGMAWS_PINCER_1           = 0,
    SEAT_MAGMAWS_PINCER_2           = 1,
    SEAT_MANGLE                     = 2,
    SEAT_EXPOSED_HEAD_OF_MAGMAW_2   = 4
};

enum Data
{
    DATA_FREE_PINCER = 0
};

enum MovePoints
{
    POINT_NEFARIAN_INTRO = 1
};

enum EncounterFramePriorities
{
    FRAME_PRIORITY_MAGMAW                   = 1,
    FRAME_PRIORITY_EXPOSED_HEAD_OF_MAGMAW   = 2
};

enum BodyParts : uint8
{
    BODY_PART_EXPOSED_HEAD_1 = 0,
    BODY_PART_EXPOSED_HEAD_2,
    BODY_PART_PINCER_1,
    BODY_PART_PINCER_2,
    MAX_BODY_PARTS
};

Position const ExposedHeadOfMagmawPos   = { -299.0f,    -28.9861f,  191.0293f, 4.118977f };
Position const NefarianIntroSummonPos   = { -390.1042f, 40.88411f,  207.8586f, 0.196609f };

// Nefarian's heroic entrance flight (sniffed spline of the 4.3.4 encounter)
std::array<Position, 7> const NefarianIntroPath =
{ {
    { -413.91f,  36.1371f,  200.583f },
    { -392.278f, 40.4566f,  207.226f },
    { -370.646f, 44.776f,   213.868f },
    { -352.089f, 48.2274f,  221.419f },
    { -329.644f, 42.5504f,  228.185f },
    { -320.22f,  16.8194f,  238.683f },
    { -315.944f, -6.89583f, 246.845f }
} };

struct boss_magmaw : public BossAI
{
    boss_magmaw(Creature* creature) : BossAI(creature, DATA_MAGMAW),
        _magmaProjectileCount(0), _headEngaged(false), _heroicPhaseTwoActive(false)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();
        SetupBody();
        events.SetPhase(PHASE_OUT_OF_COMBAT);
    }

    void JustEngagedWith(Unit* who) override
    {
        // Without a complete body the encounter cannot work, start over with a fresh one
        for (uint8 i = BODY_PART_EXPOSED_HEAD_1; i < MAX_BODY_PARTS; ++i)
        {
            if (!GetBodyPart(BodyParts(i)))
            {
                EnterEvadeMode(EvadeReason::Other);
                return;
            }
        }

        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, FRAME_PRIORITY_MAGMAW);
        instance->DoUpdateWorldState(WORLD_STATE_ID_PARASITE_EVENING, 0);
        me->SetReactState(REACT_AGGRESSIVE);
        _magmaProjectileCount = 0;
        _heroicPhaseTwoActive = !IsHeroic();

        events.SetPhase(PHASE_COMBAT);
        events.ScheduleEvent(EVENT_MAGMA_PROJECTILE, 6s, 0, PHASE_COMBAT);
        events.ScheduleEvent(EVENT_LAVA_SPEW, 19s, 0, PHASE_COMBAT);
        events.ScheduleEvent(EVENT_MANGLE, 1min + 30s, 0, PHASE_COMBAT);
        events.ScheduleEvent(EVENT_BERSERK, 10min);

        if (IsHeroic())
            DoSummon(NPC_NEFARIAN_MAGMAW, NefarianIntroSummonPos, 0s, TEMPSUMMON_MANUAL_DESPAWN);
    }

    void PassengerBoarded(Unit* passenger, int8 seatId, bool apply) override
    {
        if (!passenger || seatId != SEAT_MANGLE)
            return;

        if (apply)
        {
            passenger->CastSpell(passenger, SPELL_MANGLE_PERIODIC, true);
            passenger->CastSpell(passenger, SPELL_SWELTERING_ARMOR, true);

            if (Player* player = passenger->ToPlayer())
                player->Whisper(BROADCAST_TEXT_WHISPER_MANGLE, player, true);
        }
        else
        {
            passenger->RemoveAurasDueToSpell(SPELL_MANGLE_DAMAGE);
            passenger->RemoveAurasDueToSpell(SPELL_MANGLE_PERIODIC);
        }
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        Creature* head = GetBodyPart(BODY_PART_EXPOSED_HEAD_1);
        if (_headEngaged && head)
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, head);
        _headEngaged = false;

        EjectAllPassengers();

        instance->SetBossState(DATA_MAGMAW, FAIL);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PARASITIC_INFECTION_VOMIT);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PARASITIC_INFECTION_DAMAGE);
        if (head)
            head->DespawnOrUnsummon();
        summons.DespawnAll();

        if (Creature* nefarian = instance->GetCreature(DATA_NEFARIAN_MAGMAW))
            nefarian->DespawnOrUnsummon();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* head = GetBodyPart(BODY_PART_EXPOSED_HEAD_1))
        {
            if (_headEngaged)
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, head);
            head->DespawnOrUnsummon();
        }

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PARASITIC_INFECTION_VOMIT);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PARASITIC_INFECTION_DAMAGE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        if (Creature* nefarian = instance->GetCreature(DATA_NEFARIAN_MAGMAW))
            if (nefarian->IsAIEnabled())
                nefarian->AI()->DoAction(ACTION_MAGMAW_DEAD);

        _JustDied();
    }

    void JustSummoned(Creature* summon) override
    {
        switch (summon->GetEntry())
        {
            case NPC_PILLAR_OF_FLAME:
                summon->CastSpell(summon, SPELL_PILLAR_OF_FLAME_DUMMY);
                summon->SetDisplayFromModel(0);
                summon->DespawnOrUnsummon(7s);
                Talk(SAY_ANNOUNCE_LAVA_PARASITES);
                summons.Summon(summon);
                break;
            case NPC_NEFARIAN_MAGMAW:
            case NPC_EXPOSED_HEAD_OF_MAGMAW:
                // Nefarian leaves on his own; the head is despawned explicitly
                break;
            default:
                summons.Summon(summon);
                break;
        }
    }

    ObjectGuid GetGUID(int32 type) const override
    {
        if (type != DATA_FREE_PINCER)
            return ObjectGuid::Empty;

        for (BodyParts part : { BODY_PART_PINCER_1, BODY_PART_PINCER_2 })
            if (Creature* pincer = GetBodyPart(part))
                if (pincer->GetVehicleKit() && pincer->GetVehicleKit()->GetAvailableSeatCount())
                    return pincer->GetGUID();

        return ObjectGuid::Empty;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_heroicPhaseTwoActive && me->HealthBelowPctDamaged(30, damage))
        {
            if (Creature* nefarian = instance->GetCreature(DATA_NEFARIAN_MAGMAW))
                if (nefarian->IsAIEnabled())
                    nefarian->AI()->DoAction(ACTION_SCHEDULE_SHADOW_BREATH);
            _heroicPhaseTwoActive = true;
        }

        // Eject everyone before dying so nobody is left inside the lava
        if (damage >= me->GetHealth())
            EjectAllPassengers();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_IMPALE_MAGMAW:
                if (events.IsInPhase(PHASE_IMPALED))
                    break;
                events.SetPhase(PHASE_IMPALED);
                me->InterruptNonMeleeSpells(true);
                me->RemoveAurasDueToSpell(SPELL_MASSIVE_CRASH);
                me->RemoveAurasDueToSpell(SPELL_PILLAR_OF_FLAME_MISSILE_PERIODIC);
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->ReleaseSpellFocus(nullptr, false);

                if (Creature* spikeStalker = me->FindNearestCreature(NPC_MAGMAW_SPIKE_STALKER, 60.0f))
                    me->SetFacingToObject(spikeStalker);

                events.ScheduleEvent(EVENT_IMPALE_SELF, 1s, 0, PHASE_IMPALED);
                break;
            case ACTION_ENABLE_MOUNTING:
                me->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
                me->SetUnitFlag2(UNIT_FLAG2_INTERACT_WHILE_HOSTILE);

                if (Creature* head = GetBodyPart(BODY_PART_EXPOSED_HEAD_1))
                    head->CastSpell(head, SPELL_RIDE_VEHICLE_HEAD, true);

                for (BodyParts part : { BODY_PART_PINCER_1, BODY_PART_PINCER_2 })
                    if (Creature* pincer = GetBodyPart(part))
                        pincer->CastSpell(pincer, SPELL_EJECT_PASSENGER_1, true);
                events.ScheduleEvent(EVENT_ANNOUNCE_PINCERS_EXPOSED, 1s, 0, PHASE_COMBAT);
                break;
            case ACTION_DISABLE_MOUNTING:
                me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
                me->RemoveUnitFlag2(UNIT_FLAG2_INTERACT_WHILE_HOSTILE);

                if (events.IsInPhase(PHASE_COMBAT))
                {
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_LAVA_SPEW, 1ms, 0, PHASE_COMBAT);
                }
                break;
            case ACTION_EXPOSE_HEAD:
                DoCastSelf(SPELL_EJECT_PASSENGER_3, true);
                Talk(SAY_ANNOUNCE_EXPOSED_HEAD);
                instance->SendEncounterUnit(ENCOUNTER_FRAME_UPDATE_PRIORITY, me);
                me->RemoveAurasDueToSpell(SPELL_CHAIN_VISUAL_1);
                me->RemoveAurasDueToSpell(SPELL_CHAIN_VISUAL_2);
                break;
            case ACTION_COVER_HEAD:
                events.SetPhase(PHASE_COMBAT);
                events.ScheduleEvent(EVENT_FINISH_IMPALE_SELF, 3s, 0, PHASE_COMBAT);

                if (Creature* head = GetBodyPart(BODY_PART_EXPOSED_HEAD_1))
                {
                    head->CastSpell(head, SPELL_RIDE_VEHICLE_EXPOSED_HEAD, true);
                    head->SetUninteractible(true);
                }
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !events.IsInPhase(PHASE_IMPALED))
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING) && !events.IsInPhase(PHASE_IMPALED))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MAGMA_PROJECTILE:
                    if (_magmaProjectileCount < 4)
                    {
                        // Magma Spit on several players; Molten Tantrum when nobody is in melee range
                        if (me->GetVictim() && me->GetVictim()->IsWithinMeleeRange(me))
                            DoCastAOE(SPELL_MAGMA_SPIT_TARGETING);
                        else
                            DoCastAOE(SPELL_MAGMA_SPIT_MOLTEN_TANTRUM);

                        ++_magmaProjectileCount;
                        events.Repeat(6s);
                    }
                    else
                    {
                        DoCastAOE(SPELL_PILLAR_OF_FLAME);
                        _magmaProjectileCount = 0;
                        events.Repeat(8s);
                    }
                    break;
                case EVENT_LAVA_SPEW:
                    DoCastAOE(SPELL_LAVA_SPEW);
                    events.RescheduleEvent(EVENT_MAGMA_PROJECTILE, 6s, 0, PHASE_COMBAT);
                    events.Repeat(24s);
                    break;
                case EVENT_MANGLE:
                    if (SelectTarget(SelectTargetMethod::Random, 0, NonTankTargetSelector(me)))
                        DoCastAOE(SPELL_MANGLE_TARGETING);

                    events.CancelEvent(EVENT_MAGMA_PROJECTILE);
                    events.CancelEvent(EVENT_LAVA_SPEW);
                    events.ScheduleEvent(EVENT_PREPARE_MASSIVE_CRASH, 3s + 500ms, 0, PHASE_COMBAT);
                    events.Repeat(1min + 35s);
                    break;
                case EVENT_PREPARE_MASSIVE_CRASH:
                {
                    ObjectGuid const guid = instance->GetGuidData(DATA_PREPARE_MASSIVE_CRASH_AND_GET_TARGET_GUID);
                    Creature* stalker = !guid.IsEmpty() ? ObjectAccessor::GetCreature(*me, guid) : nullptr;
                    if (stalker)
                    {
                        me->AttackStop();
                        me->SetReactState(REACT_PASSIVE);
                        me->ReleaseSpellFocus(nullptr, false);
                        me->SetFacingToObject(stalker, true);
                        events.ScheduleEvent(EVENT_MASSIVE_CRASH, 5s, 0, PHASE_COMBAT);
                    }
                    else
                    {
                        // No crash target: resume the normal rotation instead of standing still until the next Mangle
                        events.ScheduleEvent(EVENT_LAVA_SPEW, 1ms, 0, PHASE_COMBAT);
                    }
                    break;
                }
                case EVENT_MASSIVE_CRASH:
                    DoCast(SPELL_MASSIVE_CRASH);
                    for (BodyParts part : { BODY_PART_PINCER_1, BODY_PART_PINCER_2 })
                        if (Creature* pincer = GetBodyPart(part))
                            pincer->CastSpell(pincer, SPELL_EJECT_PASSENGER_1, true);
                    break;
                case EVENT_ANNOUNCE_PINCERS_EXPOSED:
                    Talk(SAY_ANNOUNCE_EXPOSE_PINCERS);
                    break;
                case EVENT_IMPALE_SELF:
                    DoCastSelf(SPELL_IMPALE_SELF);
                    events.ScheduleEvent(EVENT_SHOW_HEAD, 5s, 0, PHASE_IMPALED);
                    break;
                case EVENT_SHOW_HEAD:
                    if (Creature* head = GetBodyPart(BODY_PART_EXPOSED_HEAD_1))
                    {
                        if (!_headEngaged)
                        {
                            instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, head, FRAME_PRIORITY_EXPOSED_HEAD_OF_MAGMAW);
                            _headEngaged = true;
                        }
                        head->CastSpell(head, SPELL_RIDE_VEHICLE_HEAD, true);
                        head->SetUninteractible(false);
                    }
                    break;
                case EVENT_FINISH_IMPALE_SELF:
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_LAVA_SPEW, 1ms, 0, PHASE_COMBAT);
                    events.ScheduleEvent(EVENT_MAGMA_PROJECTILE, 4s, 0, PHASE_COMBAT);
                    break;
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                default:
                    break;
            }
        }
    }

private:
    enum
    {
        SPELL_BERSERK = 26662
    };

    void EjectAllPassengers()
    {
        DoCastSelf(SPELL_EJECT_PASSENGER_3, true);
        for (BodyParts part : { BODY_PART_PINCER_1, BODY_PART_PINCER_2 })
            if (Creature* pincer = GetBodyPart(part))
                pincer->CastSpell(pincer, SPELL_EJECT_PASSENGER_1, true);
    }

    void SetupBody()
    {
        // Pincers (players ride them during Massive Crash), the attackable exposed head that shares damage with Magmaw
        // and the invisible dummy head that stays in its seat
        Creature* pincer1 = DoSummon(NPC_MAGMAWS_PINCER_1, me->GetPosition(), 0s, TEMPSUMMON_MANUAL_DESPAWN);
        if (pincer1)
        {
            pincer1->EnterVehicle(me, SEAT_MAGMAWS_PINCER_1);
            pincer1->SetDisplayFromModel(2);
            _bodyPartGUIDs[BODY_PART_PINCER_1] = pincer1->GetGUID();
        }

        Creature* pincer2 = DoSummon(NPC_MAGMAWS_PINCER_2, me->GetPosition(), 0s, TEMPSUMMON_MANUAL_DESPAWN);
        if (pincer2)
        {
            pincer2->EnterVehicle(me, SEAT_MAGMAWS_PINCER_2);
            pincer2->SetDisplayFromModel(2);
            _bodyPartGUIDs[BODY_PART_PINCER_2] = pincer2->GetGUID();
        }

        Creature* exposedHead1 = DoSummon(NPC_EXPOSED_HEAD_OF_MAGMAW, ExposedHeadOfMagmawPos, 0s, TEMPSUMMON_MANUAL_DESPAWN);
        Creature* exposedHead2 = DoSummon(NPC_EXPOSED_HEAD_OF_MAGMAW_2, me->GetPosition(), 0s, TEMPSUMMON_MANUAL_DESPAWN);

        if (!exposedHead1 || !exposedHead2)
        {
            if (exposedHead1)
                exposedHead1->DespawnOrUnsummon();
            summons.DespawnAll();
            return;
        }

        _bodyPartGUIDs[BODY_PART_EXPOSED_HEAD_1] = exposedHead1->GetGUID();
        _bodyPartGUIDs[BODY_PART_EXPOSED_HEAD_2] = exposedHead2->GetGUID();

        exposedHead1->SetReactState(REACT_PASSIVE);
        exposedHead2->SetReactState(REACT_PASSIVE);
        exposedHead1->SetUninteractible(true);

        exposedHead2->EnterVehicle(me, SEAT_EXPOSED_HEAD_OF_MAGMAW_2);
        DoCastSelf(SPELL_BIRTH);

        // First the real exposed head is linked ...
        exposedHead1->CastSpell(me, SPELL_POINT_OF_VULNERABILITY_SHARE_DAMAGE);
        exposedHead1->CastSpell(exposedHead1, SPELL_POINT_OF_VULNERABILITY);
        exposedHead1->CastSpell(exposedHead2, SPELL_POINT_OF_VULNERABILITY_SHARE_DAMAGE);
        // ... then the dummy head ...
        exposedHead2->CastSpell(me, SPELL_POINT_OF_VULNERABILITY_SHARE_DAMAGE);
        exposedHead2->CastSpell(exposedHead2, SPELL_POINT_OF_VULNERABILITY);
        // ... and Magmaw himself
        DoCast(exposedHead2, SPELL_POINT_OF_VULNERABILITY_SHARE_DAMAGE);
        DoCast(exposedHead1, SPELL_POINT_OF_VULNERABILITY_SHARE_DAMAGE);

        exposedHead2->CastSpell(exposedHead2, SPELL_QUEST_INVIS_5);

        ObjectGuid const magmawGuid = me->GetGUID();
        Unit* head = exposedHead1;
        head->m_Events.AddEventAtOffset([head, magmawGuid]()
        {
            if (Unit* magmaw = ObjectAccessor::GetUnit(*head, magmawGuid))
                head->CastSpell(magmaw, SPELL_RIDE_VEHICLE_EXPOSED_HEAD, true);
        }, 1s + 200ms);
    }

    Creature* GetBodyPart(BodyParts part) const
    {
        return ObjectAccessor::GetCreature(*me, _bodyPartGUIDs[part]);
    }

    std::array<ObjectGuid, MAX_BODY_PARTS> _bodyPartGUIDs;
    uint8 _magmaProjectileCount;
    bool _headEngaged;
    bool _heroicPhaseTwoActive;
};

// 49427 - Nefarian (heroic Magmaw)
struct npc_magmaw_nefarian : public ScriptedAI
{
    npc_magmaw_nefarian(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->GetMotionMaster()->LaunchMoveSpline([](Movement::MoveSplineInit& init)
        {
            Movement::PointsArray path;
            for (Position const& point : NefarianIntroPath)
                path.emplace_back(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());
            init.MovebyPath(path);
            init.SetFly();
        }, POINT_NEFARIAN_INTRO);

        _events.ScheduleEvent(EVENT_TALK_HEROIC_INTRO_1, 11s);
        _events.ScheduleEvent(EVENT_BLAZING_INFERNO, 27s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_SCHEDULE_SHADOW_BREATH:
                Talk(SAY_MAGMAW_LOW_HEALTH);
                _events.ScheduleEvent(EVENT_SHADOW_BREATH, 9s);
                break;
            case ACTION_MAGMAW_DEAD:
                _events.Reset();
                _events.ScheduleEvent(EVENT_TALK_MAGMAW_DEAD, 2s + 400ms);
                me->DespawnOrUnsummon(6s);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_HEROIC_INTRO_1:
                    Talk(SAY_INTRO_1);
                    _events.ScheduleEvent(EVENT_TALK_HEROIC_INTRO_2, 16s);
                    break;
                case EVENT_TALK_HEROIC_INTRO_2:
                    Talk(SAY_INTRO_2);
                    break;
                case EVENT_BLAZING_INFERNO:
                    // The 4.3.4 targeting spell (94317) does not exist in 7.3.5: pick the target here, preferring
                    // players away from Magmaw (hotfix 2011-03-16)
                    if (Unit* target = SelectBlazingInfernoTarget())
                        DoCast(target, SPELL_BLAZING_INFERNO, true);
                    _events.Repeat(36s);
                    break;
                case EVENT_SHADOW_BREATH:
                    DoCastAOE(SPELL_SHADOW_BREATH_TARGETING);
                    _events.Repeat(1s + 200ms);
                    break;
                case EVENT_TALK_MAGMAW_DEAD:
                    Talk(SAY_MAGMAW_DEAD);
                    break;
                default:
                    break;
            }
        }
    }

private:
    Unit* SelectBlazingInfernoTarget() const
    {
        InstanceScript* instance = me->GetInstanceScript();
        Creature* magmaw = instance ? instance->GetCreature(DATA_MAGMAW) : nullptr;
        if (!magmaw)
            return nullptr;

        std::vector<Unit*> near;
        std::vector<Unit*> far;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (!player || !player->IsAlive() || player->IsGameMaster() || player->GetVehicle() || !magmaw->IsWithinDist(player, 200.0f))
                continue;

            if (player->GetExactDist2d(magmaw) < magmaw->GetCombatReach() + 15.0f)
                near.push_back(player);
            else
                far.push_back(player);
        }

        if (!far.empty())
            return Trinity::Containers::SelectRandomContainerElement(far);
        if (!near.empty())
            return Trinity::Containers::SelectRandomContainerElement(near);
        return nullptr;
    }

    EventMap _events;
};

// 41806, 42321 - Lava Parasite
struct npc_magmaw_lava_parasite : public ScriptedAI
{
    npc_magmaw_lava_parasite(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        me->GetMotionMaster()->MoveFall();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_PREPARE_PARASITE, 1s + 700ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        me->DespawnOrUnsummon(2s + 500ms);
    }

    void UpdateAI(uint32 diff) override
    {
        UpdateVictim();

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_PREPARE_PARASITE:
                    DoCastSelf(SPELL_LAVA_PARASITE_PROC_AURA);
                    _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 2s);
                    break;
                case EVENT_ENGAGE_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoZoneInCombat();
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 49416 - Blazing Bone Construct
struct npc_magmaw_blazing_bone_construct : public ScriptedAI
{
    npc_magmaw_blazing_bone_construct(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()),
        _armageddonTriggered(false)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetSpeed(MOVE_RUN, 10.0f);
        if (_instance && _instance->GetBossState(DATA_MAGMAW) == IN_PROGRESS)
        {
            for (uint8 i = 0; i < 20; ++i)
            {
                Position const pos = me->GetRandomNearPosition(10.0f);
                me->CastSpell(pos, SPELL_IGNITION, true);
            }
            _events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 1s);
        }
        else
            me->DespawnOrUnsummon();
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_IGNITION)
            return;

        summon->m_Events.AddEventAtOffset([summon]()
        {
            summon->GetMotionMaster()->MoveCirclePath(summon->GetPositionX(), summon->GetPositionY(), summon->GetPositionZ(), 4.0f,
                urand(0, 1) != 0, 7);
        }, 4s + 500ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        me->DespawnOrUnsummon(2s + 500ms);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_armageddonTriggered && me->HealthBelowPctDamaged(20, damage))
        {
            _armageddonTriggered = true;
            DoCastSelf(SPELL_ARMAGEDDON);
        }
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
                case EVENT_ENGAGE_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoZoneInCombat();
                    _events.ScheduleEvent(EVENT_FIERY_SLASH, 2s);
                    break;
                case EVENT_FIERY_SLASH:
                    DoCastVictim(SPELL_FIERY_SLASH);
                    _events.Repeat(2s, 8s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
    bool _armageddonTriggered;
};

bool IsOnVehicle(WorldObject const* object)
{
    Unit const* unit = object->ToUnit();
    return !unit || unit->GetVehicle();
}

// 95280 - Magma Spit
class spell_magmaw_magma_spit : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGMA_SPIT_MISSILE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(IsOnVehicle);
        if (targets.empty())
            return;

        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 8 : 3);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGMA_SPIT_MISSILE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_magmaw_magma_spit::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_magmaw_magma_spit::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 92047 - Mangle
class spell_magmaw_mangle : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MANGLE_DAMAGE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Only Magmaw's current victim is mangled
        Unit* victim = GetCaster()->GetVictim();
        targets.remove_if([victim](WorldObject const* target) { return target != victim; });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MANGLE_DAMAGE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_magmaw_mangle::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_magmaw_mangle::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 78017 - Pillar of Flame
class spell_magmaw_pillar_of_flame_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PILLAR_OF_FLAME_MISSILE_PERIODIC, SPELL_PILLAR_OF_FLAME_PERIODIC });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        // Magmaw (the hit unit) lobs the missile at the pillar, which erupts two seconds later
        GetHitUnit()->CastSpell(GetHitUnit(), SPELL_PILLAR_OF_FLAME_MISSILE_PERIODIC);
        Unit* caster = GetCaster();
        caster->m_Events.AddEventAtOffset([caster]()
        {
            caster->CastSpell(caster, SPELL_PILLAR_OF_FLAME_PERIODIC);
        }, 2s);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_magmaw_pillar_of_flame_dummy::HandleHit, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 77998 - Pillar of Flame
class spell_magmaw_pillar_of_flame_forcecast : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(IsOnVehicle);
        if (targets.empty())
            return;

        // Hotfix (2010-12-21): Magmaw's Pillar of Flame now prefers targets further than 15 yards away
        Unit* caster = GetCaster();
        std::list<WorldObject*> farTargets = targets;
        farTargets.remove_if([caster](WorldObject const* target)
        {
            return target->GetExactDist2d(caster) < caster->GetCombatReach() + 15.0f;
        });
        if (!farTargets.empty())
            targets = farTargets;

        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_magmaw_pillar_of_flame_forcecast::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 77901 - Ride Vehicle (spell click on Magmaw puts the player on a free pincer)
class spell_magmaw_ride_vehicle : public SpellScript
{
    void SetTarget(WorldObject*& target)
    {
        target = nullptr;
        InstanceScript* instance = GetCaster()->GetInstanceScript();
        if (!instance)
            return;

        if (Creature* magmaw = instance->GetCreature(DATA_MAGMAW))
            if (magmaw->IsAIEnabled())
                target = ObjectAccessor::GetCreature(*GetCaster(), magmaw->AI()->GetGUID(DATA_FREE_PINCER));
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_magmaw_ride_vehicle::SetTarget, EFFECT_0, TARGET_UNIT_TARGET_ANY);
    }
};

// 77917, 77941 - Launch Hook
class spell_magmaw_launch_hook : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LAUNCH_HOOK_1, SPELL_LAUNCH_HOOK_2, SPELL_CHAIN_VISUAL_1, SPELL_CHAIN_VISUAL_2, SPELL_EJECT_PASSENGER });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Both hooks are in the spike: Magmaw is chained down and impales himself
        Unit* target = GetTarget();
        if (!target->HasAura(SPELL_LAUNCH_HOOK_1) || !target->HasAura(SPELL_LAUNCH_HOOK_2))
            return;

        if (InstanceScript* instance = target->GetInstanceScript())
            if (Creature* magmaw = instance->GetCreature(DATA_MAGMAW))
                if (magmaw->IsAIEnabled())
                    magmaw->AI()->DoAction(ACTION_IMPALE_MAGMAW);

        target->RemoveAurasDueToSpell(SPELL_LAUNCH_HOOK_1);
        target->RemoveAurasDueToSpell(SPELL_LAUNCH_HOOK_2);
        target->CastSpell(target, SPELL_CHAIN_VISUAL_1);
        target->CastSpell(target, SPELL_CHAIN_VISUAL_2);
        target->CastSpell(target, SPELL_EJECT_PASSENGER);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_magmaw_launch_hook::AfterApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 78643 - Eject Passenger
class spell_magmaw_eject_passenger : public SpellScript
{
    void EjectPassenger(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        target->m_Events.AddEventAtOffset([target]()
        {
            target->CastSpell(target, SPELL_EJECT_PASSENGER_1, true);
        }, 3s + 500ms);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_magmaw_eject_passenger::EjectPassenger, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 78019 - Lava Parasite
class spell_magmaw_lava_parasite : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LAVA_PARASITE_RIDE_VEHICLE, SPELL_PARASITIC_INFECTION_DAMAGE, SPELL_PARASITIC_INFECTION_VOMIT });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* parasite = GetTarget();
        Unit* target = eventInfo.GetProcTarget();
        if (!target || !target->IsPlayer())
            return;

        // Hotfix (2010-12-21): a player cannot be infested by more than 3 parasites at once. In 4.3.4 the parasites
        // occupied seats of a vehicle kit put on the players by a spell that no longer exists in 7.3.5, so when the
        // player has no kit the infection is applied directly and capped by counting the parasites' infections.
        if (Vehicle* vehicle = target->GetVehicleKit())
        {
            if (!vehicle->GetAvailableSeatCount())
                return;
            parasite->CastSpell(target, SPELL_LAVA_PARASITE_RIDE_VEHICLE, true);
        }
        else
        {
            uint32 infections = 0;
            for (auto const& [spellId, aura] : target->GetAppliedAuras())
                if (spellId == SPELL_PARASITIC_INFECTION_DAMAGE)
                    ++infections;
            if (infections >= 3)
                return;
        }

        parasite->CastSpell(target, SPELL_PARASITIC_INFECTION_DAMAGE, true);
        parasite->CastSpell(target, SPELL_PARASITIC_INFECTION_VOMIT, true);

        if (InstanceScript* instance = parasite->GetInstanceScript())
            if (!parasite->GetMap()->GetWorldStateValue(WORLD_STATE_ID_PARASITE_EVENING))
                instance->DoUpdateWorldState(WORLD_STATE_ID_PARASITE_EVENING, 1);

        // The parasite is consumed by the infection
        if (Creature* creature = parasite->ToCreature())
        {
            creature->AttackStop();
            creature->SetReactState(REACT_PASSIVE);
            creature->RemoveAurasDueToSpell(SPELL_LAVA_PARASITE_PROC_AURA);
            creature->DespawnOrUnsummon(4s);
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_magmaw_lava_parasite::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 77969 - Lava Parasite
class spell_magmaw_lava_parasite_summon : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        // The parasites are spat up into the air out of the pillar and fall down
        dest.RelocateOffset({ 0.0f, 0.0f, frand(13.0f, 15.0f), 0.0f });
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_magmaw_lava_parasite_summon::SetDest, EFFECT_0, TARGET_DEST_DEST_RANDOM);
    }
};

// 95536 - Shadow Breath
class spell_magmaw_shadow_breath_targeting : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOW_BREATH });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(IsOnVehicle);
        if (targets.size() < 2)
            return;

        Trinity::Containers::RandomResize(targets, 2);
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_SHADOW_BREATH);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_magmaw_shadow_breath_targeting::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_magmaw_shadow_breath_targeting::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 88253 - Massive Crash
class spell_magmaw_massive_crash : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* magmaw = GetTarget()->ToCreature())
            if (magmaw->IsAIEnabled())
                magmaw->AI()->DoAction(ACTION_ENABLE_MOUNTING);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* magmaw = GetTarget()->ToCreature())
            if (magmaw->IsAIEnabled())
                magmaw->AI()->DoAction(ACTION_DISABLE_MOUNTING);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_magmaw_massive_crash::AfterApply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_magmaw_massive_crash::AfterRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 77907 - Impale Self
class spell_magmaw_impale_self : public AuraScript
{
    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* magmaw = GetTarget()->ToCreature())
            if (magmaw->IsAIEnabled())
                magmaw->AI()->DoAction(ACTION_EXPOSE_HEAD);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* magmaw = GetTarget()->ToCreature())
            if (magmaw->IsAIEnabled())
                magmaw->AI()->DoAction(ACTION_COVER_HEAD);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_magmaw_impale_self::AfterApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_magmaw_impale_self::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 88200 - Captured
class spell_magmaw_captured : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EMOTE_MAGMA_LAVA_SPLASH, SPELL_EMOTE_SPELLCASTDIRECTED });
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        GetTarget()->CastSpell(GetTarget(), RAND(SPELL_EMOTE_MAGMA_LAVA_SPLASH, SPELL_EMOTE_SPELLCASTDIRECTED), true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_magmaw_captured::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};
}

void AddSC_boss_magmaw()
{
    using namespace BlackwingDescent;
    using namespace BlackwingDescent::Magmaw;
    RegisterBlackwingDescentCreatureAI(boss_magmaw);
    RegisterBlackwingDescentCreatureAI(npc_magmaw_nefarian);
    RegisterBlackwingDescentCreatureAI(npc_magmaw_lava_parasite);
    RegisterBlackwingDescentCreatureAI(npc_magmaw_blazing_bone_construct);
    RegisterSpellScript(spell_magmaw_magma_spit);
    RegisterSpellScript(spell_magmaw_mangle);
    RegisterSpellScript(spell_magmaw_pillar_of_flame_dummy);
    RegisterSpellScript(spell_magmaw_pillar_of_flame_forcecast);
    RegisterSpellScript(spell_magmaw_ride_vehicle);
    RegisterSpellScript(spell_magmaw_launch_hook);
    RegisterSpellScript(spell_magmaw_eject_passenger);
    RegisterSpellScript(spell_magmaw_lava_parasite);
    RegisterSpellScript(spell_magmaw_lava_parasite_summon);
    RegisterSpellScript(spell_magmaw_shadow_breath_targeting);
    RegisterSpellScript(spell_magmaw_massive_crash);
    RegisterSpellScript(spell_magmaw_impale_self);
    RegisterSpellScript(spell_magmaw_captured);
}
