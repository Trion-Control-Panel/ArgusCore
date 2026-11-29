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
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Transport.h"

namespace BlackwingDescent::NefariansEnd
{
enum Spells
{
    // Nefarian
    SPELL_INTRO_2_STALKER_TRANSFORM                     = 78750,
    SPELL_INTRO_3_SHRINK_AURA                           = 78753,
    SPELL_INTRO_4_LIFT_OFF_ANIM_KIT                     = 78692,
    SPELL_INTRO_5A_START_FIGHT_PROC                     = 78730,
    SPELL_ELECTRICAL_CHARGE_NEFARIAN                    = 95793,
    SPELL_SHADOW_OF_COWARDICE                           = 79355,
    SPELL_CHILDREN_OF_DEATHWING_NEFARIAN                = 80787,
    SPELL_HAIL_OF_BONES                                 = 78679,
    SPELL_NEFARIAN_PHASE_2_HEALTH_AURA                  = 81582,
    SPELL_SHADOWFLAME_BARRAGE                           = 78621,
    SPELL_BRUSHFIRE_PRE_START_PERIODIC                  = 94630,
    SPELL_BRUSHFIRE_START                               = 79813,
    SPELL_DOMINION_DUMMY                                = 94211,
    SPELL_DOMINION_OVERRIDE_ACTION_BAR                  = 79318,
    SPELL_EXPLOSIVE_CINDERS                             = 79339,
    SPELL_EXPLOSIVE_CINDERS_EXPLOSION                   = 79347,
    SPELL_BERSERK                                       = 26662,

    // Onyxia
    SPELL_PERMANENT_FEIGN_DEATH_1                       = 29266,
    SPELL_ONYXIA_START_FIGHT_1_PERIODIC                 = 81516,
    SPELL_ELECTRICAL_CHARGE_ONYXIA                      = 78949,
    SPELL_ELECTRICAL_OVERLOAD                           = 78999,
    SPELL_LIGHTNING_DISCHARGE                           = 78090,
    SPELL_LIGHTNING_DISCHARGE_VISUAL_LEFT_1             = 81435,
    SPELL_LIGHTNING_DISCHARGE_VISUAL_LEFT_2             = 81436,
    SPELL_LIGHTNING_DISCHARGE_VISUAL_RIGHT_1            = 81437,
    SPELL_LIGHTNING_DISCHARGE_VISUAL_RIGHT_2            = 81438,
    SPELL_LIGHTNING_DISCHARGE_CONE_BACK                 = 77833,
    SPELL_LIGHTNING_DISCHARGE_CONE_FRONT                = 77836,
    SPELL_LIGHTNING_DISCHARGE_DAMAGE                    = 77943,
    SPELL_CHILDREN_OF_DEATHWING_ONYXIA                  = 80785,

    // Nefarian and Onyxia
    SPELL_TAIL_LASH                                     = 77827,
    SPELL_SHADOWFLAME_BREATH                            = 77826,
    SPELL_SHADOW_OF_COWARDICE_DAMAGE                    = 79353,

    // Nefarian's Lightning Machine
    SPELL_ELECTROCUTE                                   = 81198,
    SPELL_ELECTROCUTE_DAMAGE                            = 81272,

    // Animated Bone Warrior
    SPELL_FULL_POWER_NO_REGEN                           = 78120,
    SPELL_ANIMATE_BONES                                 = 78122,
    SPELL_PERMANENT_FEIGN_DEATH_2                       = 70628,
    SPELL_CLEAR_ALL_DEBUFFS                             = 34098,
    SPELL_EMPOWER                                       = 79330,

    // Chromatic Prototype
    SPELL_JUMP_DOWN_TO_PLATFORM                         = 79205,
    SPELL_READY_UNARMED                                 = 94610,
    SPELL_DUMMY_NUKE                                    = 80776,
    SPELL_BLAST_NOVA                                    = 80734,

    // Invisible Stalker (Cataclysm Boss, Ignore Combat, Floating)
    SPELL_INTRO_1_TRANSFORM_VISUAL                      = 78205,
    SPELL_CHAINS_A_STEEL                                = 81159,
    SPELL_CHAINS_B_STEEL                                = 81174,
    SPELL_CHAINS_C_STEEL                                = 81176,
    SPELL_CHAINS_A_LIGHTNING                            = 81158,
    SPELL_CHAINS_B_LIGHTNING                            = 81175,
    SPELL_CHAINS_C_LIGHTNING                            = 81177,

    // Shadowblaze Flashpoint / Shadowblaze
    SPELL_BRUSHFIRE_FLASHPOINT_CONTROL                  = 79392,
    SPELL_BRUSHFIRE_GROWTH                              = 79393,
    SPELL_BRUSHFIRE_BURN_AURA                           = 79396,
    SPELL_BRUSHFIRE_SUMMON                              = 79405,
    SPELL_BRUSHFIRE_CHECK_VALID_LOCATION                = 79401,

    // Dominion Stalker
    SPELL_DOMINION_DETERMINE_FARTHEST_PORTAL_STALKER    = 81664,
    SPELL_DOMINION_PORTAL_TRIGGER                       = 81752,
    SPELL_DOMINION_PORTAL_BEAM                          = 81709,

    // Players
    SPELL_DOMINION_IMMUNITY                             = 95900,
    SPELL_SUMMON_DOMINION_STALKER_NORTH                 = 81665,
    SPELL_SUMMON_DOMINION_STALKER_EAST                  = 81745,
    SPELL_SUMMON_DOMINION_STALKER_SOUTH                 = 81746,
    SPELL_SUMMON_DOMINION_STALKER_WEST                  = 81747,
    SPELL_STOLEN_POWER                                  = 80627
};

static constexpr uint8 DominionStalkerSpellCount = 4;
uint32 const DominionStalkerSummonSpells[DominionStalkerSpellCount] =
{
    SPELL_SUMMON_DOMINION_STALKER_NORTH,
    SPELL_SUMMON_DOMINION_STALKER_EAST,
    SPELL_SUMMON_DOMINION_STALKER_SOUTH,
    SPELL_SUMMON_DOMINION_STALKER_WEST
};

enum Texts
{
    // Nefarian
    SAY_ANNOUNCE_AIR_CRACKLES   = 0,
    SAY_HAIL_OF_BONES           = 1,
    SAY_ONYXIA_DIED             = 2,
    SAY_MOLTEN_LAVA             = 3,
    SAY_LAND_PHASE_THREE        = 4,
    SAY_SHADOWBLAZE_SPARK       = 5,
    SAY_SLAY                    = 6,
    SAY_DEATH                   = 7,
    SAY_DOMINION                = 8,

    // Onyxia
    SAY_ANNOUNCE_WARNING_1      = 0,
    SAY_ANNOUNCE_WARNING_2      = 1,

    // Lord Victor Nefarius
    SAY_INTRO_1                 = 0,
    SAY_INTRO_2                 = 1,
    SAY_INTRO_3                 = 2
};

enum Events
{
    // Nefarian
    EVENT_CHAIN_ONYXIA = 1,
    EVENT_REMOVE_TRANSFORM_AURA,
    EVENT_LIFT_OFF,
    EVENT_ANNOUNCE_AIR_CRACKLES,
    EVENT_PREPARE_LANDING,
    EVENT_LAND_PHASE_ONE,
    EVENT_LANDED,
    EVENT_ENGAGE_PLAYERS,
    EVENT_SAY_ONYXIA_DEAD,
    EVENT_MOVE_TO_CENTER,
    EVENT_LIFTOFF_PHASE_TWO,
    EVENT_SUMMON_CHROMATIC_PROTOTYPES,
    EVENT_LOWER_ELEVATOR,
    EVENT_ELEVATOR_LOWERED,
    EVENT_SHADOWFLAME_BARRAGE,
    EVENT_SAY_PHASE_TWO,
    EVENT_ENTER_PHASE_THREE,
    EVENT_SAY_PHASE_THREE,
    EVENT_LAND_PHASE_THREE,
    EVENT_ELECTROCUTE,
    EVENT_DOMINION,
    EVENT_EXPLOSIVE_CINDERS,
    EVENT_BERSERK,

    // Onyxia
    EVENT_LIGHTNING_DISCHARGE,

    // Nefarian and Onyxia
    EVENT_TAIL_LASH,
    EVENT_SHADOWFLAME_BREATH,

    // Lord Victor Nefarius
    EVENT_TALK_INTRO_2,
    EVENT_TALK_INTRO_3,
    EVENT_CAST_TRANSFORM_VISUAL,
    EVENT_RAISE_ELEVATOR,

    // Chromatic Prototype
    EVENT_JUMP_DOWN_TO_PLATFORM,
    EVENT_READY_PROTOTYPE,
    EVENT_DUMMY_NUKE,
    EVENT_BLAST_NOVA,
    EVENT_DISENGAGE_PLAYERS
};

enum Phases
{
    PHASE_ONE   = 1,
    PHASE_TWO   = 2,
    PHASE_THREE = 3
};

enum Actions
{
    // Nefarian
    ACTION_START_INTRO              = 1,
    ACTION_ONYXIA_ENGAGED           = 2,
    ACTION_ONYXIA_DIED              = 3,

    // Onyxia
    ACTION_REANIMATED               = 1,
    ACTION_UPDATE_ELECTRICAL_CHARGE = 2,
    ACTION_NEFARIAN_LANDED          = 3,

    // Lord Victor Nefarius
    ACTION_START_NEFARIUS_INTRO     = 1,

    // Chromatic Prototype
    ACTION_DISENGAGE_PLAYERS        = 1,

    // Shadowblaze Flashpoint / Shadowblaze
    ACTION_SPREAD_FLAMES            = 2
};

enum TransportStopFrames
{
    TRANSPORT_STOP_FRAME_LOWERED    = 0,
    TRANSPORT_STOP_FRAME_RAISED     = 1
};

enum MovePoints
{
    // Nefarian
    POINT_NONE              = 0,
    POINT_LIFTOFF           = 1,
    POINT_PREPARE_LANDING   = 2,
    POINT_LAND              = 3,
    POINT_ELEVATOR_CENTER   = 4,

    // Chromatic Prototype
    POINT_JUMP_DOWN         = 1
};

enum EncounterFrames
{
    FRAME_INDEX_CHROMATIC_PROTOTYPE = 1,
    FRAME_INDEX_ONYXIA              = 2,
    FRAME_INDEX_NEFARIAN            = 3
};

enum Misc
{
    SOUND_ID_ROAR = 7274
};

struct OnyxiaChainData
{
    Position ComparisonPosition;
    uint32 ChainSpellId;
    uint32 LightningSpellId;
};

OnyxiaChainData const OnyxiaChainInfo[] =
{
    { { -141.3331f, -224.6247f }, SPELL_CHAINS_A_STEEL, SPELL_CHAINS_A_LIGHTNING },
    { { -90.35625f, -253.4714f }, SPELL_CHAINS_B_STEEL, SPELL_CHAINS_B_LIGHTNING },
    { { -90.22045f, -195.6071f }, SPELL_CHAINS_C_STEEL, SPELL_CHAINS_C_LIGHTNING }
};

// Floor of the Onyxia elevator relative to the elevator gameobject (the 4.3.4 summon positions on the lowered elevator
// against the 7.3.5 gameobject spawn at z -6.868)
float const ElevatorFloorOffsetZ = -0.462353f;

Position const OnyxiaSpawnPosition                              = { -107.324f,    -224.6647f,   0.0f,      3.141593f };
Position const NefarianSummonPosition                           = { -166.655f,    -224.602f,    40.48163f, 0.0f };
Position const NefarianLiftOffPosition                          = { -162.076f,    -224.604f,    57.9262f   };
Position const NefarianElevatorPrepareLandPositionPhaseOne      = { -107.255753f, -223.944778f, 17.38522f  };
Position const NefarianElevatorLandPhaseOnePosition             = { -106.899124f, -225.162415f, 6.488089f  };
Position const NefarianElevatorCenterPosition                   = { -106.209747f, -224.530594f, 6.488089f  };
Position const NefarianElevatorLiftOffPosition                  = { -107.205688f, -224.597412f, 35.630280f };
Position const NefarianElevatorPrepareLandPositionPhaseThree    = { -107.238045f, -224.599579f, 17.629690f };
Position const NefarianElevatorLandPhaseThreePosition           = { -107.238045f, -224.599579f, 6.488089f  };

// Nefarian circles the room above the elevator while he waits for Onyxia to engage
Position const NefarianCircleCenter = { -107.0f, -224.6f, 93.0f };
float const NefarianCircleRadius = 67.0f;
uint8 const NefarianCircleSteps = 16;
float const NefarianCircleSpeed = 14.0f;

static constexpr uint8 MaxChromaticPrototypes = 3;
Position const ChromaticPrototypeSummonPositions[MaxChromaticPrototypes] =
{
    { -183.972f,  -225.163f,  43.17013f, 0.05235988f },
    { -63.20486f, -135.6719f, 65.17735f, 4.29351f },
    { -62.87326f, -312.467f,  65.01746f, 2.007129f }
};

Position const ChromaticPrototypeMovePositions[MaxChromaticPrototypes] =
{
    { -164.7852f, -224.4054f, 40.39833f },
    { -73.10334f, -156.7224f, 65.5925f  },
    { -72.80968f, -292.0725f, 65.65186f }
};

// Jump destinations as offsets on the elevator
Position const ChromaticPrototypeJumpPositions[MaxChromaticPrototypes] =
{
    { 40.50549f,  -0.06254366f, 9.92507f  },
    { -20.47418f, -34.21686f,   9.925069f },
    { -20.44454f,  34.39596f,   9.925069f }
};

GameObject* GetElevator(InstanceScript* instance)
{
    return instance ? instance->GetGameObject(DATA_BLACKWING_ELEVATOR_ONYXIA) : nullptr;
}

// Moves a creature onto the elevator floor at its current x/y and makes it a passenger, so whatever it summons afterwards
// is created as an elevator passenger and rides it up and down
void BoardElevator(Creature* passenger, GameObject* elevator)
{
    if (!passenger || !elevator || passenger->GetTransport())
        return;

    TransportBase* transport = elevator->ToTransportBase();
    if (!transport)
        return;

    float x = passenger->GetPositionX();
    float y = passenger->GetPositionY();
    float z = elevator->GetPositionZ() + ElevatorFloorOffsetZ;
    float o = passenger->GetOrientation();
    transport->CalculatePassengerOffset(x, y, z, &o);
    passenger->m_movementInfo.transport.pos.Relocate(x, y, z, o);
    passenger->SetTransportHomePosition(x, y, z, o);
    transport->AddPassenger(passenger);

    transport->CalculatePassengerPosition(x, y, z, &o);
    transport->UpdatePassengerPosition(passenger->GetMap(), passenger, x, y, z, o, true);
}

void SetElevatorStopFrame(GameObject* elevator, TransportStopFrames frame)
{
    if (elevator)
        elevator->SetGoState(GOState(GO_STATE_TRANSPORT_ACTIVE + AsUnderlyingType(frame)));
}

struct boss_nefarians_end : public BossAI
{
    boss_nefarians_end(Creature* creature) : BossAI(creature, DATA_NEFARIANS_END),
        _elevatorLowered(false), _introStarted(false), _nextElectrocuteHealthPercentage(90), _deadChromaticPrototypes(0)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void JustAppeared() override
    {
        events.Reset();
        events.SetPhase(PHASE_ONE);
        _elevatorLowered = false;
        _introStarted = false;
        _nextElectrocuteHealthPercentage = 90;
        _deadChromaticPrototypes = 0;
        me->SetReactState(REACT_PASSIVE);

        if (instance->GetBossState(DATA_NEFARIANS_END) == DONE)
            return;

        if (!instance->GetData(DATA_NEFARIANS_END_INTRO_DONE))
        {
            // The static spawn stays hidden until Lord Victor Nefarius raises him from the throne
            me->SetVisible(false);
            me->SetUninteractible(true);
            me->SetImmuneToAll(true);
            return;
        }

        // Respawn after a wipe: circle above the room, Onyxia stands reanimated on the elevator
        me->SetVisible(true);
        me->SetDisableGravity(true);
        me->SetUninteractible(false);
        me->SetImmuneToAll(false);
        StartCircling();
        DoCastSelf(SPELL_INTRO_5A_START_FIGHT_PROC);
        SpawnOnyxia();
    }

    void JustEngagedWith(Unit* who) override
    {
        // Attacking Nefarian while Onyxia is not engaged must not start anything
        if (instance->GetBossState(DATA_NEFARIANS_END) != IN_PROGRESS)
        {
            me->GetThreatManager().ClearAllThreat();
            me->CombatStop();
            return;
        }

        BossAI::JustEngagedWith(who);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (!_EnterEvadeMode())
            return;

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        // An elevator still on its way down is raised again once it has arrived
        if (events.IsInPhase(PHASE_TWO) && !_elevatorLowered)
            instance->SetData(DATA_RESET_ELEVATOR, uint32(events.GetTimeUntilEvent(EVENT_ELEVATOR_LOWERED).count()));
        else
            SetElevatorStopFrame(GetElevator(instance), TRANSPORT_STOP_FRAME_RAISED);

        if (Creature* onyxia = instance->GetCreature(DATA_ONYXIA))
        {
            if (onyxia->IsAlive())
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, onyxia);
            onyxia->DespawnOrUnsummon();
        }

        for (ObjectGuid const& guid : summons)
            if (Creature* summon = ObjectAccessor::GetCreature(*me, guid))
                if (summon->GetEntry() == NPC_CHROMATIC_PROTOTYPE && summon->IsAlive())
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, summon);

        summons.DespawnAll();
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_EXPLOSIVE_CINDERS);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DOMINION_OVERRIDE_ACTION_BAR);
        _DespawnAtEvade(30s);
    }

    void KilledUnit(Unit* who) override
    {
        if (who->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_EXPLOSIVE_CINDERS);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DOMINION_OVERRIDE_ACTION_BAR);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        // Many short lived summons: keep the list clean
        summons.RemoveNotExisting();

        if (summon->GetEntry() == NPC_DOMINION_STALKER)
            summon->CastSpell(summon, SPELL_DOMINION_DETERMINE_FARTHEST_PORTAL_STALKER);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_LIFTOFF:
            {
                me->SetImmuneToAll(false);
                DoCastSelf(SPELL_INTRO_5A_START_FIGHT_PROC);
                StartCircling();

                if (Creature* machine = instance->GetCreature(DATA_NEFARIANS_LIGHTNING_MACHINE))
                    machine->CastSpell(machine, SPELL_ELECTROCUTE);

                if (Creature* onyxia = instance->GetCreature(DATA_ONYXIA))
                    if (onyxia->IsAIEnabled())
                        onyxia->AI()->DoAction(ACTION_REANIMATED);

                // The steel chains holding Onyxia turn into lightning
                std::list<Creature*> stalkers;
                me->GetCreatureListWithEntryInGrid(stalkers, NPC_INVISIBLE_STALKER_CATACLYSM_BOSS, 250.0f);
                for (Creature* stalker : stalkers)
                {
                    for (OnyxiaChainData const& data : OnyxiaChainInfo)
                    {
                        if (stalker->GetExactDist2d(data.ComparisonPosition) < 1.0f)
                        {
                            stalker->InterruptNonMeleeSpells(true);
                            stalker->CastSpell(stalker, data.LightningSpellId);
                        }
                    }
                }
                break;
            }
            case POINT_PREPARE_LANDING:
                if (events.IsInPhase(PHASE_ONE))
                    events.ScheduleEvent(EVENT_LAND_PHASE_ONE, 200ms, 0, PHASE_ONE);
                else if (events.IsInPhase(PHASE_THREE))
                    events.ScheduleEvent(EVENT_LAND_PHASE_THREE, 200ms, 0, PHASE_THREE);
                break;
            case POINT_LAND:
                events.ScheduleEvent(EVENT_LANDED, 400ms);
                break;
            case POINT_ELEVATOR_CENTER:
                events.ScheduleEvent(EVENT_LIFTOFF_PHASE_TWO, 1s, 0, PHASE_TWO);
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        // Nefarian cannot die before the elevator is raised again
        if (damage >= me->GetHealth() && !events.IsInPhase(PHASE_THREE))
            damage = me->GetHealth() > 1 ? me->GetHealth() - 1 : 0;

        if (damage >= me->GetHealth() || !_nextElectrocuteHealthPercentage)
            return;

        if (me->HealthBelowPctDamaged(_nextElectrocuteHealthPercentage, damage))
        {
            Talk(SAY_ANNOUNCE_AIR_CRACKLES);
            events.ScheduleEvent(EVENT_ELECTROCUTE, 5s);
            _nextElectrocuteHealthPercentage -= 10;
        }
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        switch (spell->Id)
        {
            case SPELL_BRUSHFIRE_START:
                Talk(SAY_SHADOWBLAZE_SPARK);
                break;
            case SPELL_DOMINION_OVERRIDE_ACTION_BAR:
                Talk(SAY_DOMINION);
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_INTRO:
                StartIntro();
                break;
            case ACTION_ONYXIA_ENGAGED:
                Talk(SAY_HAIL_OF_BONES);
                DoCastSelf(SPELL_ELECTRICAL_CHARGE_NEFARIAN);
                DoCastSelf(SPELL_HAIL_OF_BONES);
                events.ScheduleEvent(EVENT_PREPARE_LANDING, 24s, 0, PHASE_ONE);
                events.ScheduleEvent(EVENT_BERSERK, 10min + 30s);
                break;
            case ACTION_ONYXIA_DIED:
                events.ScheduleEvent(EVENT_SAY_ONYXIA_DEAD, 1ms, 0, PHASE_ONE);
                break;
            default:
                break;
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() != NPC_CHROMATIC_PROTOTYPE)
            return;

        // Heroic: phase three begins with the first dead prototype; otherwise when all three are down
        if (IsHeroic() || ++_deadChromaticPrototypes >= MaxChromaticPrototypes)
            events.ScheduleEvent(EVENT_ENTER_PHASE_THREE, 1ms, 0, PHASE_TWO);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() && !events.IsInPhase(PHASE_ONE))
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHAIN_ONYXIA:
                {
                    std::list<Creature*> stalkers;
                    me->GetCreatureListWithEntryInGrid(stalkers, NPC_INVISIBLE_STALKER_CATACLYSM_BOSS, 250.0f);
                    for (Creature* stalker : stalkers)
                        for (OnyxiaChainData const& data : OnyxiaChainInfo)
                            if (stalker->GetExactDist2d(data.ComparisonPosition) < 1.0f)
                                stalker->CastSpell(stalker, data.ChainSpellId);
                    break;
                }
                case EVENT_REMOVE_TRANSFORM_AURA:
                    me->RemoveAurasDueToSpell(SPELL_INTRO_2_STALKER_TRANSFORM);
                    me->SetUninteractible(false);
                    me->SetDisableGravity(true);
                    events.ScheduleEvent(EVENT_LIFT_OFF, 2s, 0, PHASE_ONE);
                    break;
                case EVENT_LIFT_OFF:
                    DoCastSelf(SPELL_INTRO_4_LIFT_OFF_ANIM_KIT);
                    me->RemoveAurasDueToSpell(SPELL_INTRO_3_SHRINK_AURA);
                    events.ScheduleEvent(EVENT_ANNOUNCE_AIR_CRACKLES, 8s + 500ms, 0, PHASE_ONE);
                    break;
                case EVENT_ANNOUNCE_AIR_CRACKLES:
                    Talk(SAY_ANNOUNCE_AIR_CRACKLES);
                    me->GetMotionMaster()->MovePoint(POINT_LIFTOFF, NefarianLiftOffPosition, false);
                    break;
                case EVENT_PREPARE_LANDING:
                    me->GetMotionMaster()->MovePoint(POINT_PREPARE_LANDING, events.IsInPhase(PHASE_ONE) ?
                        NefarianElevatorPrepareLandPositionPhaseOne : NefarianElevatorPrepareLandPositionPhaseThree, false);
                    break;
                case EVENT_LAND_PHASE_ONE:
                    me->GetMotionMaster()->MoveLand(POINT_LAND, NefarianElevatorLandPhaseOnePosition);
                    break;
                case EVENT_LANDED:
                    me->SetDisableGravity(false);
                    if (events.IsInPhase(PHASE_ONE))
                    {
                        DoCastSelf(SPELL_SHADOW_OF_COWARDICE);
                        DoZoneInCombat();
                        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, FRAME_INDEX_NEFARIAN);
                        events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 2s, 0, PHASE_ONE);
                        if (Creature* onyxia = instance->GetCreature(DATA_ONYXIA))
                            if (onyxia->IsAIEnabled())
                                onyxia->AI()->DoAction(ACTION_NEFARIAN_LANDED);
                    }
                    else if (events.IsInPhase(PHASE_THREE))
                        events.ScheduleEvent(EVENT_ENGAGE_PLAYERS, 2s, 0, PHASE_THREE);
                    break;
                case EVENT_ENGAGE_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (events.IsInPhase(PHASE_ONE))
                    {
                        DoCastSelf(SPELL_CHILDREN_OF_DEATHWING_NEFARIAN);
                        if (Creature* onyxia = instance->GetCreature(DATA_ONYXIA))
                            onyxia->CastSpell(onyxia, SPELL_CHILDREN_OF_DEATHWING_ONYXIA, true);

                        events.ScheduleEvent(EVENT_TAIL_LASH, 18s, 0, PHASE_ONE);
                        events.ScheduleEvent(EVENT_SHADOWFLAME_BREATH, 9s, 10s, 0, PHASE_ONE);
                        if (IsHeroic())
                            events.ScheduleEvent(EVENT_DOMINION, 13s, 0, PHASE_ONE);
                    }
                    else if (events.IsInPhase(PHASE_THREE))
                    {
                        DoCastSelf(SPELL_SHADOW_OF_COWARDICE);
                        DoCastSelf(SPELL_BRUSHFIRE_PRE_START_PERIODIC);
                        events.ScheduleEvent(EVENT_SHADOWFLAME_BREATH, 9s, 0, PHASE_THREE);
                        events.ScheduleEvent(EVENT_TAIL_LASH, 1s, 0, PHASE_THREE);
                    }
                    break;
                case EVENT_TAIL_LASH:
                    DoCastSelf(SPELL_TAIL_LASH);
                    if (events.IsInPhase(PHASE_ONE))
                        events.Repeat(5s);
                    else if (events.IsInPhase(PHASE_THREE))
                        events.Repeat(15s, 22s);
                    break;
                case EVENT_SHADOWFLAME_BREATH:
                    DoCastVictim(SPELL_SHADOWFLAME_BREATH);
                    if (events.IsInPhase(PHASE_ONE))
                        events.Repeat(9s, 14s);
                    else if (events.IsInPhase(PHASE_THREE))
                        events.Repeat(17s, 22s);
                    break;
                case EVENT_SAY_ONYXIA_DEAD:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    me->RemoveAurasDueToSpell(SPELL_CHILDREN_OF_DEATHWING_NEFARIAN);
                    me->RemoveAurasDueToSpell(SPELL_ELECTRICAL_CHARGE_NEFARIAN);
                    me->RemoveAurasDueToSpell(SPELL_SHADOW_OF_COWARDICE);
                    Talk(SAY_ONYXIA_DIED);
                    events.SetPhase(PHASE_TWO);
                    events.ScheduleEvent(EVENT_MOVE_TO_CENTER, 2s, 0, PHASE_TWO);
                    break;
                case EVENT_MOVE_TO_CENTER:
                    me->GetMotionMaster()->MovePoint(POINT_ELEVATOR_CENTER, NefarianElevatorCenterPosition);
                    break;
                case EVENT_LIFTOFF_PHASE_TWO:
                    DoCastSelf(SPELL_NEFARIAN_PHASE_2_HEALTH_AURA);
                    me->SetDisableGravity(true);
                    me->GetMotionMaster()->MovePoint(POINT_NONE, NefarianElevatorLiftOffPosition, false);
                    events.ScheduleEvent(EVENT_SUMMON_CHROMATIC_PROTOTYPES, 400ms, 0, PHASE_TWO);
                    events.ScheduleEvent(EVENT_LOWER_ELEVATOR, 800ms, 0, PHASE_TWO);
                    events.ScheduleEvent(EVENT_SAY_PHASE_TWO, 4s + 800ms, 0, PHASE_TWO);
                    events.ScheduleEvent(EVENT_ENTER_PHASE_THREE, 2min + 30s, 0, PHASE_TWO);
                    events.ScheduleEvent(EVENT_SHADOWFLAME_BARRAGE, 2s + 500ms, 0, PHASE_TWO);
                    if (IsHeroic())
                        events.ScheduleEvent(EVENT_EXPLOSIVE_CINDERS, 2s, 0, PHASE_TWO);
                    break;
                case EVENT_SUMMON_CHROMATIC_PROTOTYPES:
                    for (uint8 i = 0; i < MaxChromaticPrototypes; ++i)
                    {
                        if (Creature* prototype = me->SummonCreature(NPC_CHROMATIC_PROTOTYPE, ChromaticPrototypeSummonPositions[i],
                            TEMPSUMMON_CORPSE_TIMED_DESPAWN, 4s))
                        {
                            Position const point = ChromaticPrototypeMovePositions[i];
                            prototype->m_Events.AddEventAtOffset([prototype, point]()
                            {
                                prototype->GetMotionMaster()->MovePoint(POINT_JUMP_DOWN, point);
                            }, 800ms);
                        }
                    }
                    break;
                case EVENT_LOWER_ELEVATOR:
                    SetElevatorStopFrame(GetElevator(instance), TRANSPORT_STOP_FRAME_LOWERED);
                    events.ScheduleEvent(EVENT_ELEVATOR_LOWERED, 9s, 0, PHASE_TWO);
                    break;
                case EVENT_ELEVATOR_LOWERED:
                    _elevatorLowered = true;
                    break;
                case EVENT_SHADOWFLAME_BARRAGE:
                    DoCastAOE(SPELL_SHADOWFLAME_BARRAGE);
                    events.Repeat(2s + 500ms);
                    break;
                case EVENT_SAY_PHASE_TWO:
                    Talk(SAY_MOLTEN_LAVA);
                    break;
                case EVENT_ENTER_PHASE_THREE:
                    if (!_elevatorLowered)
                    {
                        events.Repeat(1s);
                        break;
                    }
                    EnterPhaseThree();
                    break;
                case EVENT_SAY_PHASE_THREE:
                    Talk(SAY_LAND_PHASE_THREE);
                    break;
                case EVENT_LAND_PHASE_THREE:
                    // Keeping it in the Family: Nefarian must already be below 50% when he lands for the last time
                    if (me->GetHealthPct() > 50.0f)
                        instance->DoUpdateWorldState(WORLD_STATE_ID_KEEPING_IT_IN_THE_FAMILY, 0);

                    me->RemoveAurasDueToSpell(SPELL_NEFARIAN_PHASE_2_HEALTH_AURA);
                    me->GetMotionMaster()->MoveLand(POINT_LAND, NefarianElevatorLandPhaseThreePosition);
                    break;
                case EVENT_ELECTROCUTE:
                    if (Creature* machine = instance->GetCreature(DATA_NEFARIANS_LIGHTNING_MACHINE))
                    {
                        machine->CastSpell(machine, SPELL_ELECTROCUTE);
                        machine->CastSpell(machine, SPELL_ELECTROCUTE_DAMAGE);
                    }

                    if (Creature* onyxia = instance->GetCreature(DATA_ONYXIA))
                        if (Aura* charge = onyxia->GetAura(SPELL_ELECTRICAL_CHARGE_ONYXIA))
                            charge->ModStackAmount(17, AURA_REMOVE_BY_DEFAULT, false);
                    break;
                case EVENT_DOMINION:
                    DoCastAOE(SPELL_DOMINION_DUMMY);
                    events.Repeat(15s);
                    break;
                case EVENT_EXPLOSIVE_CINDERS:
                    DoCastAOE(SPELL_EXPLOSIVE_CINDERS);
                    events.Repeat(15s);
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
    void StartIntro()
    {
        if (_introStarted || instance->GetBossState(DATA_NEFARIANS_END) == DONE)
            return;

        _introStarted = true;
        me->NearTeleportTo(NefarianSummonPosition);
        me->SetVisible(true);
        me->SetDisableGravity(false);
        DoCastSelf(SPELL_INTRO_2_STALKER_TRANSFORM);
        DoCastSelf(SPELL_INTRO_3_SHRINK_AURA);
        events.ScheduleEvent(EVENT_CHAIN_ONYXIA, 1s, 0, PHASE_ONE);
        events.ScheduleEvent(EVENT_REMOVE_TRANSFORM_AURA, 26s + 700ms, 0, PHASE_ONE);
        SpawnOnyxia();
    }

    void StartCircling()
    {
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveCirclePath(NefarianCircleCenter.GetPositionX(), NefarianCircleCenter.GetPositionY(),
            NefarianCircleCenter.GetPositionZ(), NefarianCircleRadius, false, NefarianCircleSteps, {}, NefarianCircleSpeed);
    }

    // Onyxia is summoned by the Controller Stalker riding the elevator, which makes her an elevator passenger from the start
    void SpawnOnyxia()
    {
        if (instance->GetCreature(DATA_ONYXIA))
            return;

        GameObject* elevator = GetElevator(instance);
        Creature* controller = instance->GetCreature(DATA_CONTROLLER_STALKER);
        if (!elevator || !controller)
            return;

        BoardElevator(controller, elevator);

        Position pos = OnyxiaSpawnPosition;
        pos.m_positionZ = elevator->GetPositionZ() + ElevatorFloorOffsetZ;
        controller->SummonCreature(NPC_ONYXIA, pos, TEMPSUMMON_MANUAL_DESPAWN);
    }

    void EnterPhaseThree()
    {
        if (events.IsInPhase(PHASE_THREE))
            return;

        events.SetPhase(PHASE_THREE);
        events.ScheduleEvent(EVENT_SAY_PHASE_THREE, 14s + 700ms);
        events.ScheduleEvent(EVENT_PREPARE_LANDING, 15s + 500ms, 0, PHASE_THREE);
        SetElevatorStopFrame(GetElevator(instance), TRANSPORT_STOP_FRAME_RAISED);

        for (ObjectGuid const& guid : summons)
            if (Creature* creature = ObjectAccessor::GetCreature(*me, guid))
                if (creature->GetEntry() == NPC_CHROMATIC_PROTOTYPE && creature->IsAlive() && creature->IsAIEnabled())
                    creature->AI()->DoAction(ACTION_DISENGAGE_PLAYERS);
    }

    bool _elevatorLowered;
    bool _introStarted;
    uint8 _nextElectrocuteHealthPercentage;
    uint8 _deadChromaticPrototypes;
};

struct npc_nefarians_end_onyxia : public ScriptedAI
{
    npc_nefarians_end_onyxia(Creature* creature) : ScriptedAI(creature), _instance(me->GetInstanceScript()), _allowDeath(false),
        _chargeWarningLevel(0)
    {
        // The elevator has no navmesh of its own
        me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
    }

    void JustAppeared() override
    {
        if (!me->HasAura(SPELL_PERMANENT_FEIGN_DEATH_1))
            DoCastSelf(SPELL_PERMANENT_FEIGN_DEATH_1, true);

        if (_instance && _instance->GetData(DATA_NEFARIANS_END_INTRO_DONE))
            DoAction(ACTION_REANIMATED);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (!_instance)
            return;

        if (_instance->GetBossState(DATA_NEFARIANS_END) != IN_PROGRESS)
        {
            _instance->SetBossState(DATA_NEFARIANS_END, IN_PROGRESS);
            _instance->DoUpdateWorldState(WORLD_STATE_ID_KEEPING_IT_IN_THE_FAMILY, 1);
        }

        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, FRAME_INDEX_ONYXIA);

        if (Creature* nefarian = _instance->GetCreature(DATA_NEFARIANS_END))
            if (nefarian->IsAIEnabled())
                nefarian->AI()->DoAction(ACTION_ONYXIA_ENGAGED);

        me->RemoveAurasDueToSpell(SPELL_ONYXIA_START_FIGHT_1_PERIODIC);
        DoCastSelf(SPELL_ELECTRICAL_CHARGE_ONYXIA);
        _events.ScheduleEvent(EVENT_TAIL_LASH, 20s);
        _events.ScheduleEvent(EVENT_SHADOWFLAME_BREATH, 11s, 12s);
        _events.ScheduleEvent(EVENT_LIGHTNING_DISCHARGE, 22s);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        if (_instance)
            if (Creature* nefarian = _instance->GetCreature(DATA_NEFARIANS_END))
                if (nefarian->IsAIEnabled())
                    nefarian->AI()->EnterEvadeMode();
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (_instance)
        {
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
            if (Creature* nefarian = _instance->GetCreature(DATA_NEFARIANS_END))
                if (nefarian->IsAIEnabled())
                    nefarian->AI()->DoAction(ACTION_ONYXIA_DIED);
        }

        me->DespawnOrUnsummon(19s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_REANIMATED:
                me->RemoveAurasDueToSpell(SPELL_PERMANENT_FEIGN_DEATH_1);
                me->SetImmuneToAll(false);
                me->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
                me->PlayDirectSound(SOUND_ID_ROAR);
                me->SetReactState(REACT_AGGRESSIVE);
                DoCastSelf(SPELL_ONYXIA_START_FIGHT_1_PERIODIC);
                break;
            case ACTION_UPDATE_ELECTRICAL_CHARGE:
                if (Aura* chargeAura = me->GetAura(SPELL_ELECTRICAL_CHARGE_ONYXIA))
                {
                    uint8 stacks = chargeAura->GetStackAmount();
                    if (stacks >= chargeAura->GetSpellInfo()->StackAmount)
                    {
                        DoCastAOE(SPELL_ELECTRICAL_OVERLOAD);
                        stacks = 1;
                        _chargeWarningLevel = 0;
                        chargeAura->SetStackAmount(stacks);
                    }

                    if (stacks >= 80 && _chargeWarningLevel != 2)
                    {
                        Talk(SAY_ANNOUNCE_WARNING_2);
                        _chargeWarningLevel = 2;
                    }
                    else if (stacks >= 50 && _chargeWarningLevel == 0)
                    {
                        Talk(SAY_ANNOUNCE_WARNING_1);
                        _chargeWarningLevel = 1;
                    }

                    me->SetPower(POWER_ALTERNATE_POWER, stacks - 1);
                }
                break;
            case ACTION_NEFARIAN_LANDED:
                _allowDeath = true;
                break;
            default:
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        // Onyxia cannot die before Nefarian has landed
        if (damage >= me->GetHealth() && !_allowDeath)
            damage = me->GetHealth() > 1 ? me->GetHealth() - 1 : 0;
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_LIGHTNING_DISCHARGE_CONE_FRONT)
            DoCastAOE(SPELL_LIGHTNING_DISCHARGE_DAMAGE);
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
                case EVENT_TAIL_LASH:
                    DoCastSelf(SPELL_TAIL_LASH);
                    _events.Repeat(17s, 18s);
                    break;
                case EVENT_SHADOWFLAME_BREATH:
                    DoCastVictim(SPELL_SHADOWFLAME_BREATH);
                    _events.Repeat(13s, 17s);
                    break;
                case EVENT_LIGHTNING_DISCHARGE:
                    DoCastSelf(SPELL_LIGHTNING_DISCHARGE);
                    _events.Repeat(22s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _allowDeath;
    uint8 _chargeWarningLevel;
};

struct npc_nefarians_end_lord_victor_nefarius : public PassiveAI
{
    npc_nefarians_end_lord_victor_nefarius(Creature* creature) : PassiveAI(creature), _instance(me->GetInstanceScript()), _started(false) { }

    void JustAppeared() override
    {
        // Once the intro has been played he is gone for the rest of the instance's lifetime
        if (_instance && (_instance->GetData(DATA_NEFARIANS_END_INTRO_DONE) || _instance->GetBossState(DATA_NEFARIANS_END) == DONE))
            me->SetVisible(false);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_START_NEFARIUS_INTRO || _started || !_instance)
            return;

        if (_instance->GetData(DATA_NEFARIANS_END_INTRO_DONE) || !_instance->GetData(DATA_NEFARIAN_AVAILABLE))
            return;

        _started = true;
        Talk(SAY_INTRO_1);
        if (Creature* nefarian = _instance->GetCreature(DATA_NEFARIANS_END))
            if (nefarian->IsAIEnabled())
                nefarian->AI()->DoAction(ACTION_START_INTRO);

        _events.ScheduleEvent(EVENT_TALK_INTRO_2, 22s);
        _events.ScheduleEvent(EVENT_RAISE_ELEVATOR, 20s + 500ms);
        _events.ScheduleEvent(EVENT_CAST_TRANSFORM_VISUAL, 26s + 700ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_INTRO_2:
                    Talk(SAY_INTRO_2);
                    _events.ScheduleEvent(EVENT_TALK_INTRO_3, 11s);
                    break;
                case EVENT_TALK_INTRO_3:
                    Talk(SAY_INTRO_3);
                    _instance->SetData(DATA_NEFARIANS_END_INTRO_DONE, 1);
                    me->SetVisible(false);
                    break;
                case EVENT_RAISE_ELEVATOR:
                    SetElevatorStopFrame(GetElevator(_instance), TRANSPORT_STOP_FRAME_RAISED);
                    break;
                case EVENT_CAST_TRANSFORM_VISUAL:
                    if (Creature* stalker = me->FindNearestCreature(NPC_INVISIBLE_STALKER_CATACLYSM_BOSS, 1.0f))
                        stalker->CastSpell(stalker, SPELL_INTRO_1_TRANSFORM_VISUAL);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _started;
};

struct npc_nefarians_end_animated_bone_warrior : public ScriptedAI
{
    npc_nefarians_end_animated_bone_warrior(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        // The elevator has no navmesh of its own
        me->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
    }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_FULL_POWER_NO_REGEN);
        DoCastSelf(SPELL_ANIMATE_BONES);

        me->m_Events.AddEventAtOffset([this]()
        {
            me->SetReactState(REACT_AGGRESSIVE);
            if (me->IsAIEnabled())
                DoZoneInCombat();
        }, 800ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(4s);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        // No victim updates while the bones lie in feign death
        if (me->IsUninteractible())
            return;

        UpdateVictim();
    }
};

struct npc_nefarians_end_chromatic_prototype : public PassiveAI
{
    npc_nefarians_end_chromatic_prototype(Creature* creature) : PassiveAI(creature), _instance(me->GetInstanceScript()) { }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_JUMP_DOWN)
            _events.ScheduleEvent(EVENT_JUMP_DOWN_TO_PLATFORM, 1s + 200ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_DISENGAGE_PLAYERS)
            return;

        me->InterruptNonMeleeSpells(true);
        me->SetHomePosition(me->GetPosition());
        me->GetThreatManager().ClearAllThreat();
        me->CombatStop();
        _events.Reset();
        _events.ScheduleEvent(EVENT_DISENGAGE_PLAYERS, 3s + 700ms);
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
                case EVENT_JUMP_DOWN_TO_PLATFORM:
                    DoCastAOE(SPELL_JUMP_DOWN_TO_PLATFORM);
                    _events.ScheduleEvent(EVENT_READY_PROTOTYPE, 5s);
                    break;
                case EVENT_READY_PROTOTYPE:
                    DoZoneInCombat();
                    if (_instance)
                        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, FRAME_INDEX_CHROMATIC_PROTOTYPE);
                    DoCastSelf(SPELL_READY_UNARMED);
                    DoCastSelf(SPELL_DUMMY_NUKE);
                    _events.ScheduleEvent(EVENT_DUMMY_NUKE, 1s);
                    _events.ScheduleEvent(EVENT_BLAST_NOVA, 3s + 500ms);
                    break;
                case EVENT_DUMMY_NUKE:
                    DoCastSelf(SPELL_DUMMY_NUKE);
                    _events.Repeat(1s);
                    break;
                case EVENT_BLAST_NOVA:
                    DoCastAOE(SPELL_BLAST_NOVA);
                    _events.Repeat(13s);
                    break;
                case EVENT_DISENGAGE_PLAYERS:
                    if (_instance)
                        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                    me->DespawnOrUnsummon(5s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

struct npc_nefarians_end_shadowblaze : public NullCreatureAI
{
    npc_nefarians_end_shadowblaze(Creature* creature) : NullCreatureAI(creature), _summonedByController(false),
        _instance(me->GetInstanceScript()) { }

    void JustAppeared() override
    {
        if (me->GetEntry() == NPC_SHADOWBLAZE_FLASHPOINT)
            DoCastSelf(SPELL_BRUSHFIRE_FLASHPOINT_CONTROL);
        else
            DoCastSelf(SPELL_BRUSHFIRE_CHECK_VALID_LOCATION);

        DoCastSelf(SPELL_BRUSHFIRE_BURN_AURA);
        DoCastSelf(SPELL_BRUSHFIRE_GROWTH);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (summoner->GetEntry() == NPC_SHADOWBLAZE_FLASHPOINT)
            _summonedByController = true;

        // Flames spread by other flames still belong to the encounter
        if (_instance)
            if (Creature* nefarian = _instance->GetCreature(DATA_NEFARIANS_END))
                if (nefarian->IsAIEnabled() && summoner != nefarian)
                    nefarian->AI()->JustSummoned(me);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_BRUSHFIRE_CHECK_VALID_LOCATION)
            _controllerStalkerPosition = target->GetPosition();
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_SPREAD_FLAMES)
            return;

        float z = me->GetPositionZ();
        if (z >= 13.0f) // a controller spawned on a pillar must not spread flames into the air
            z = 8.472f;

        if (!_summonedByController && me->GetEntry() != NPC_SHADOWBLAZE_FLASHPOINT)
        {
            // Grow towards the side that faces away from the elevator center
            float angle = me->GetAbsoluteAngle(_controllerStalkerPosition) - float(M_PI / 2.5f);
            Position const comparePos(me->GetPositionX() + std::cos(angle) * 20.0f, me->GetPositionY() + std::sin(angle) * 20.0f);

            Position summonPos = me->GetPosition();
            float const offsets[3] = { -5.0f, 0.0f, 5.0f };
            for (float offsetX : offsets)
            {
                float x = me->GetPositionX() + offsetX;
                for (float offsetY : offsets)
                {
                    float y = me->GetPositionY() + offsetY;
                    if (Position(x, y).GetExactDist2d(comparePos) < summonPos.GetExactDist2d(comparePos))
                        summonPos = Position(x, y);
                }
            }

            me->CastSpell(Position(summonPos.GetPositionX(), summonPos.GetPositionY(), z), SPELL_BRUSHFIRE_SUMMON, true);
        }
        else if (me->GetEntry() == NPC_SHADOWBLAZE_FLASHPOINT)
        {
            me->CastSpell(Position(me->GetPositionX() - 5.0f, me->GetPositionY(), z), SPELL_BRUSHFIRE_SUMMON, true);
            me->CastSpell(Position(me->GetPositionX(), me->GetPositionY() + 5.0f, z), SPELL_BRUSHFIRE_SUMMON, true);
        }
        else
            me->CastSpell(Position(me->GetPositionX() + 5.0f, me->GetPositionY() + 5.0f, z), SPELL_BRUSHFIRE_SUMMON, true);
    }

private:
    Position _controllerStalkerPosition;
    bool _summonedByController;
    InstanceScript* _instance;
};

// 78949, 95793 - Electrical Charge
class spell_nefarians_end_electrical_charge : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Creature* target = GetTarget()->ToCreature();
        InstanceScript* instance = GetTarget()->GetInstanceScript();
        if (!target || !instance)
            return;

        switch (target->GetEntry())
        {
            case BOSS_NEFARIAN:
                // Nefarian on the ground feeds Onyxia's charge
                if (target->GetReactState() == REACT_AGGRESSIVE)
                    if (Creature* onyxia = instance->GetCreature(DATA_ONYXIA))
                        if (Aura* charge = onyxia->GetAura(SPELL_ELECTRICAL_CHARGE_ONYXIA))
                            charge->ModStackAmount(1, AURA_REMOVE_BY_EXPIRE, false);
                break;
            case NPC_ONYXIA:
                GetAura()->ModStackAmount(1, AURA_REMOVE_BY_EXPIRE, false);
                if (target->IsAIEnabled())
                    target->AI()->DoAction(ACTION_UPDATE_ELECTRICAL_CHARGE);
                break;
            default:
                break;
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nefarians_end_electrical_charge::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 77832 - Lightning Discharge
class spell_nefarians_end_lightning_discharge_triggered_periodic_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_LIGHTNING_DISCHARGE_VISUAL_LEFT_1,
            SPELL_LIGHTNING_DISCHARGE_VISUAL_LEFT_2,
            SPELL_LIGHTNING_DISCHARGE_VISUAL_RIGHT_1,
            SPELL_LIGHTNING_DISCHARGE_VISUAL_RIGHT_2,
            SPELL_LIGHTNING_DISCHARGE_CONE_BACK
        });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        for (uint8 i = 0; i < 4; ++i)
        {
            target->CastSpell(target, SPELL_LIGHTNING_DISCHARGE_VISUAL_LEFT_1, true);
            target->CastSpell(target, SPELL_LIGHTNING_DISCHARGE_VISUAL_LEFT_2, true);
            target->CastSpell(target, SPELL_LIGHTNING_DISCHARGE_VISUAL_RIGHT_1, true);
            target->CastSpell(target, SPELL_LIGHTNING_DISCHARGE_VISUAL_RIGHT_2, true);
        }

        target->CastSpell(target, SPELL_LIGHTNING_DISCHARGE_CONE_BACK, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nefarians_end_lightning_discharge_triggered_periodic_aura::HandlePeriodic,
            EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 77833, 77836 - Lightning Discharge (front and back cones are safe: hit units are briefly immune to the damage)
class spell_nefarians_end_lightning_discharge_cone : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LIGHTNING_DISCHARGE_DAMAGE });
    }

    void HandleImmunity(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        target->ApplySpellImmune(0, IMMUNITY_ID, SPELL_LIGHTNING_DISCHARGE_DAMAGE, true);
        target->m_Events.AddEventAtOffset([target]()
        {
            target->ApplySpellImmune(0, IMMUNITY_ID, SPELL_LIGHTNING_DISCHARGE_DAMAGE, false);
        }, 500ms);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_nefarians_end_lightning_discharge_cone::HandleImmunity, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 77943 - Lightning Discharge
class spell_nefarians_end_lightning_discharge_damage : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        SpellInfo const* spell = GetSpellInfo();
        Unit* caster = GetCaster();
        targets.remove_if([spell, caster](WorldObject const* obj)
        {
            Unit const* target = obj->ToUnit();
            return !target || target->IsImmunedToSpell(spell, caster);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nefarians_end_lightning_discharge_damage::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 80785, 80787 - Children of Deathwing
class spell_nefarians_end_children_of_deathwing : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        uint32 type = GetId() == SPELL_CHILDREN_OF_DEATHWING_NEFARIAN ? DATA_ONYXIA : DATA_NEFARIANS_END;
        if (InstanceScript* instance = target->GetInstanceScript())
            if (Creature* sibling = instance->GetCreature(type))
                if (sibling->IsAlive() && target->GetExactDist2d(sibling) <= 50.0f)
                    target->CastSpell(target, uint32(aurEff->GetSpellEffectInfo().BasePoints), true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nefarians_end_children_of_deathwing::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 78122 - Animate Bones (each tick drains the bone warrior's energy through the triggered spell's power cost)
class spell_nefarians_end_animate_bones : public AuraScript
{
    void HandlePeriodicTick(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), aurEff->GetSpellEffectInfo().TriggerSpell, TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_POWER_COST));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nefarians_end_animate_bones::HandlePeriodicTick, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 78123 - Animate Bones (out of energy: the bones collapse)
class spell_nefarians_end_animate_bones_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PERMANENT_FEIGN_DEATH_2, SPELL_CLEAR_ALL_DEBUFFS, SPELL_EMPOWER });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Creature* target = GetHitCreature();
        if (!target || target->GetPower(POWER_ENERGY) > 1)
            return;

        target->RemoveAurasDueToSpell(SPELL_FULL_POWER_NO_REGEN);
        target->RemoveAurasDueToSpell(SPELL_ANIMATE_BONES);
        target->RemoveAurasDueToSpell(SPELL_EMPOWER);
        target->CastSpell(target, SPELL_CLEAR_ALL_DEBUFFS, true);
        target->AttackStop();
        target->GetThreatManager().ClearAllThreat();
        target->SetReactState(REACT_PASSIVE);
        target->SetUninteractible(true);
        target->CastSpell(target, SPELL_PERMANENT_FEIGN_DEATH_2);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nefarians_end_animate_bones_dummy::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void ReanimateBoneWarrior(Creature* target, uint32 animateSpellId, bool clearDebuffs)
{
    if (target->HasAura(SPELL_PERMANENT_FEIGN_DEATH_2))
    {
        target->RemoveAurasDueToSpell(SPELL_PERMANENT_FEIGN_DEATH_2);
        target->SetUninteractible(false);
        target->SetReactState(REACT_AGGRESSIVE);
        if (target->IsAIEnabled())
            target->AI()->DoZoneInCombat();
    }

    if (clearDebuffs)
        target->CastSpell(target, SPELL_CLEAR_ALL_DEBUFFS, true);
    target->CastSpell(target, SPELL_FULL_POWER_NO_REGEN);
    target->CastSpell(target, animateSpellId);
}

// 77826 - Shadowflame Breath (reanimates the bone warriors in the cone)
class spell_nefarians_end_shadowflame_breath : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PERMANENT_FEIGN_DEATH_2, SPELL_FULL_POWER_NO_REGEN });
    }

    void HandleHit(SpellEffIndex effIndex)
    {
        if (Creature* target = GetHitCreature())
            ReanimateBoneWarrior(target, uint32(GetEffectInfo(effIndex).BasePoints), false);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nefarians_end_shadowflame_breath::HandleHit, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 81007 - Shadowblaze
class spell_nefarians_end_shadowblaze : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PERMANENT_FEIGN_DEATH_2, SPELL_FULL_POWER_NO_REGEN, SPELL_CLEAR_ALL_DEBUFFS });
    }

    void HandleHit(SpellEffIndex effIndex)
    {
        if (Creature* target = GetHitCreature())
            ReanimateBoneWarrior(target, uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nefarians_end_shadowblaze::HandleHit, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 79205 - Jump down to platform
class spell_nefarians_end_jump_down_to_platform : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        GameObject* elevator = GetElevator(GetCaster()->GetInstanceScript());
        if (!elevator)
            return;

        // The sniffed destinations are elevator offsets; resolve them against the elevator's resting (lowered) position,
        // where it arrives while the prototypes jump
        Position const& stationary = elevator->GetStationaryPosition();
        Position pos;
        bool found = false;
        for (Position const& offset : ChromaticPrototypeJumpPositions)
        {
            float x = offset.GetPositionX(), y = offset.GetPositionY(), z = offset.GetPositionZ();
            TransportBase::CalculatePassengerPosition(x, y, z, nullptr, stationary.GetPositionX(), stationary.GetPositionY(),
                stationary.GetPositionZ(), elevator->GetOrientation());
            Position candidate(x, y, z);
            if (!found || GetCaster()->GetExactDist2d(candidate) < GetCaster()->GetExactDist2d(pos))
            {
                pos = candidate;
                found = true;
            }
        }

        dest.Relocate(pos);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_nefarians_end_jump_down_to_platform::SetDest, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

// 80963 - Shadow of Cowardice (punishes players standing on the raised part of the elevator)
class spell_nefarians_end_shadow_of_cowardice : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOW_OF_COWARDICE_DAMAGE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (caster && target && target->GetTransport() && target->GetTransOffsetZ() > 9.5f)
            caster->CastSpell(target, SPELL_SHADOW_OF_COWARDICE_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nefarians_end_shadow_of_cowardice::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 81517 - Onyxia Start Fight 2 Effect (players stepping onto the elevator wake Onyxia)
class spell_nefarians_end_onyxia_start_fight_2_effect : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOW_OF_COWARDICE_DAMAGE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return target->GetTransGUID().IsEmpty(); });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !target)
            return;

        if (caster->IsAIEnabled() && !caster->IsInCombat())
            caster->AI()->DoZoneInCombat();

        if (target->GetTransOffsetZ() > 9.5f)
            caster->CastSpell(target, SPELL_SHADOW_OF_COWARDICE_DAMAGE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nefarians_end_onyxia_start_fight_2_effect::FilterTargets,
            EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_nefarians_end_onyxia_start_fight_2_effect::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 79329 - Empowering Strikes
class spell_nefarians_end_empowering_strikes : public AuraScript
{
    void HandlePeriodicTick(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), aurEff->GetSpellEffectInfo().TriggerSpell, TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_CASTER_AURAS));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nefarians_end_empowering_strikes::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 94630 - Brushfire Pre-Start Periodic (sparks come faster and faster: tick 1, then every 6, 5, 4, 3, 2 ticks)
class spell_nefarians_end_brushfire_pre_start_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BRUSHFIRE_START });
    }

    void HandlePeriodicTick(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (++_ticksSinceLastTrigger < _nextTriggerTickNumber)
            return;

        target->CastSpell(target, SPELL_BRUSHFIRE_START, true);
        _ticksSinceLastTrigger = 0;
        _nextTriggerTickNumber = _nextTriggerTickNumber == 1 ? 6 : std::max<uint8>(2, _nextTriggerTickNumber - 1);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nefarians_end_brushfire_pre_start_periodic::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    uint8 _nextTriggerTickNumber = 1;
    uint8 _ticksSinceLastTrigger = 0;
};

// 79813 - Brushfire Start
class spell_nefarians_end_brushfire_start : public SpellScript
{
    void HandleDummyEffect(SpellEffIndex effIndex)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nefarians_end_brushfire_start::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 79393 - Brushfire Growth
class spell_nefarians_end_brushfire_growth : public AuraScript
{
    void HandlePeriodicTick(AuraEffect const* /*aurEff*/)
    {
        if (Creature* creature = GetTarget()->ToCreature())
            if (creature->IsAIEnabled())
                creature->AI()->DoAction(ACTION_SPREAD_FLAMES);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nefarians_end_brushfire_growth::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 94211 - Dominion
class spell_nefarians_end_dominion_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DOMINION_OVERRIDE_ACTION_BAR });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (targets.empty())
            return;

        int32 const size = caster->GetMap()->Is25ManRaid() ? 5 : 2;
        caster->CastSpell(caster, SPELL_DOMINION_OVERRIDE_ACTION_BAR, CastSpellExtraArgs(true).AddSpellMod(SPELLVALUE_MAX_TARGETS, size));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nefarians_end_dominion_dummy::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 79318 - Dominion
class spell_nefarians_end_dominion : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_SUMMON_DOMINION_STALKER_NORTH,
            SPELL_SUMMON_DOMINION_STALKER_SOUTH,
            SPELL_SUMMON_DOMINION_STALKER_EAST,
            SPELL_SUMMON_DOMINION_STALKER_WEST,
            SPELL_DOMINION_IMMUNITY
        });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        for (uint32 spellId : DominionStalkerSummonSpells)
            target->CastSpell(target, spellId, true);

        target->CastSpell(target, SPELL_DOMINION_IMMUNITY, true);
        target->SetPvpFlag(UNIT_BYTE2_FLAG_UNK1);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(SPELL_DOMINION_IMMUNITY);
        target->RemovePvpFlag(UNIT_BYTE2_FLAG_UNK1);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_nefarians_end_dominion::AfterApply, EFFECT_0, SPELL_AURA_OVERRIDE_SPELLS, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_nefarians_end_dominion::AfterRemove, EFFECT_0, SPELL_AURA_OVERRIDE_SPELLS, AURA_EFFECT_HANDLE_REAL);
    }
};

// 81664 - Dominion Determine Farthest Portal Stalker (of the four stalkers summoned per player only the farthest stays)
class spell_nefarians_end_determine_farthest_portal_stalker : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DOMINION_PORTAL_TRIGGER });
    }

    void HandlePeriodicTick(AuraEffect const* /*aurEff*/)
    {
        TempSummon* target = GetTarget()->ToTempSummon();
        if (!target)
            return;

        WorldObject* summoner = target->GetSummoner();
        if (!summoner)
        {
            target->DespawnOrUnsummon();
            return;
        }

        std::list<Creature*> portalStalkers;
        target->GetCreatureListWithEntryInGrid(portalStalkers, NPC_DOMINION_STALKER, 100.0f);

        bool farthest = true;
        for (Creature* stalker : portalStalkers)
        {
            TempSummon* summon = stalker->ToTempSummon();
            if (!summon || summon == target || summon->GetSummonerGUID() != target->GetSummonerGUID())
                continue;

            if (summon->GetExactDist2d(summoner) > target->GetExactDist2d(summoner))
                farthest = false;
        }

        if (farthest)
        {
            target->CastSpell(target, SPELL_DOMINION_PORTAL_TRIGGER);
            Remove();
        }
        else
            target->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nefarians_end_determine_farthest_portal_stalker::HandlePeriodicTick,
            EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 81752 - Dominion Portal Trigger (the dominated player walks into the portal and dies there)
class spell_nefarians_end_dominion_portal_trigger : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DOMINION_PORTAL_BEAM });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        Unit* caster = GetCaster();
        if (!target || !caster)
            return;

        caster->CastSpell(caster, SPELL_DOMINION_PORTAL_BEAM);

        Movement::MoveSplineInit init(target);
        init.SetWalk(true);
        init.SetVelocity(3.5f);
        init.MoveTo(caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ(), false);
        int32 const duration = init.Launch();

        ObjectGuid const portalGuid = caster->GetGUID();
        target->m_Events.AddEventAtOffset([target, portalGuid]()
        {
            if (target->IsAlive() && target->HasAura(SPELL_DOMINION_OVERRIDE_ACTION_BAR))
                target->KillSelf();

            if (Creature* portal = ObjectAccessor::GetCreature(*target, portalGuid))
                portal->DespawnOrUnsummon();
        }, Milliseconds(std::max(duration, 0)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nefarians_end_dominion_portal_trigger::HandleHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 79323 - Free Your Mind
class spell_nefarians_end_free_your_mind : public AuraScript
{
    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->RemoveAurasDueToSpell(uint32(aurEff->GetAmount()));
        target->StopMoving();
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_nefarians_end_free_your_mind::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 79319 - Siphon Power
class spell_nefarians_end_siphon_power : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_STOLEN_POWER });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), SPELL_STOLEN_POWER);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nefarians_end_siphon_power::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 79339 - Explosive Cinders
class spell_nefarians_end_explosive_cinders : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EXPLOSIVE_CINDERS_EXPLOSION });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            GetTarget()->CastSpell(GetTarget(), SPELL_EXPLOSIVE_CINDERS_EXPLOSION, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_nefarians_end_explosive_cinders::AfterRemove,
            EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 203254 - Orb of Culmination
struct go_nefarians_end_orb_of_culmination : public GameObjectAI
{
    go_nefarians_end_orb_of_culmination(GameObject* go) : GameObjectAI(go), _instance(go->GetInstanceScript()) { }

    bool OnGossipHello(Player* player) override
    {
        // Only once the other five encounters are done
        if (!_instance || !_instance->GetData(DATA_NEFARIAN_AVAILABLE) || _instance->GetData(DATA_NEFARIANS_END_INTRO_DONE))
            return true;

        if (Creature* stalker = _instance->GetCreature(DATA_INVISIBLE_STALKER))
            stalker->RemoveAllAuras();

        if (Creature* nefarius = _instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_NEFARIANS_END))
            if (nefarius->IsAIEnabled())
                nefarius->AI()->DoAction(ACTION_START_NEFARIUS_INTRO);

        CloseGossipMenuFor(player);
        me->DespawnOrUnsummon();
        return true;
    }

private:
    InstanceScript* _instance;
};
}

void AddSC_boss_nefarians_end()
{
    using namespace BlackwingDescent;
    using namespace BlackwingDescent::NefariansEnd;
    RegisterBlackwingDescentCreatureAI(boss_nefarians_end);
    RegisterBlackwingDescentCreatureAI(npc_nefarians_end_onyxia);
    RegisterBlackwingDescentCreatureAI(npc_nefarians_end_lord_victor_nefarius);
    RegisterBlackwingDescentCreatureAI(npc_nefarians_end_animated_bone_warrior);
    RegisterBlackwingDescentCreatureAI(npc_nefarians_end_chromatic_prototype);
    RegisterBlackwingDescentCreatureAI(npc_nefarians_end_shadowblaze);
    RegisterSpellScript(spell_nefarians_end_electrical_charge);
    RegisterSpellScript(spell_nefarians_end_lightning_discharge_triggered_periodic_aura);
    RegisterSpellScript(spell_nefarians_end_lightning_discharge_cone);
    RegisterSpellScript(spell_nefarians_end_lightning_discharge_damage);
    RegisterSpellScript(spell_nefarians_end_children_of_deathwing);
    RegisterSpellScript(spell_nefarians_end_animate_bones);
    RegisterSpellScript(spell_nefarians_end_animate_bones_dummy);
    RegisterSpellScript(spell_nefarians_end_shadowflame_breath);
    RegisterSpellScript(spell_nefarians_end_shadowblaze);
    RegisterSpellScript(spell_nefarians_end_jump_down_to_platform);
    RegisterSpellScript(spell_nefarians_end_shadow_of_cowardice);
    RegisterSpellScript(spell_nefarians_end_onyxia_start_fight_2_effect);
    RegisterSpellScript(spell_nefarians_end_empowering_strikes);
    RegisterSpellScript(spell_nefarians_end_brushfire_pre_start_periodic);
    RegisterSpellScript(spell_nefarians_end_brushfire_start);
    RegisterSpellScript(spell_nefarians_end_brushfire_growth);
    RegisterSpellScript(spell_nefarians_end_dominion_dummy);
    RegisterSpellScript(spell_nefarians_end_dominion);
    RegisterSpellScript(spell_nefarians_end_determine_farthest_portal_stalker);
    RegisterSpellScript(spell_nefarians_end_dominion_portal_trigger);
    RegisterSpellScript(spell_nefarians_end_free_your_mind);
    RegisterSpellScript(spell_nefarians_end_siphon_power);
    RegisterSpellScript(spell_nefarians_end_explosive_cinders);
    RegisterGameObjectAI(go_nefarians_end_orb_of_culmination);
}
