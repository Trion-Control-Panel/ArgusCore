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
#include "CommonPredicates.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum AscendantCouncilTexts
{
    // Councillors
    SAY_ENGAGE                          = 0,
    SAY_ABILITY                         = 1,
    SAY_ANNOUNCE_ABILITY                = 2,
    SAY_SLAY                            = 3,
    SAY_FUSION                          = 4,

    // Elementium Monstrosity
    SAY_SUMMONED                        = 0,
    SAY_LAVA_SEED                       = 1,
    SAY_DEATH                           = 2,

    // Ascendant Council Controller
    SAY_ANNOUNCE_QUAKE_WARNING          = 0,
    SAY_ANNOUNCE_THUNDERSHOCK_WARNING   = 1,

    // Frozen Orb
    SAY_ANNOUNCE_PURSUE_PLAYER          = 0
};

enum AscendantCouncilSpells
{
    // Councillors
    SPELL_CLEAR_ALL_DEBUFFS             = 34098,

    // Feludius
    SPELL_GLACIATE                      = 82746,
    SPELL_FROZEN                        = 82772,
    SPELL_WATER_BOMB                    = 82699,
    SPELL_WATERLOGGED                   = 82762,
    SPELL_HYDRO_LANCE                   = 82752,
    SPELL_HEART_OF_ICE                  = 82665,
    SPELL_FROST_IMBUED                  = 82666,
    SPELL_FROST_EXPLOSION_DND           = 94739,
    SPELL_TELEPORT_RIGHT_BALCONY        = 81799,
    SPELL_TELEPORT_WATER                = 82332,
    SPELL_FROZEN_ORB                    = 92267,

    // Ignacious
    SPELL_AEGIS_OF_FLAME                = 82631,
    SPELL_FLAME_IMBUED                  = 82663,
    SPELL_RISING_FLAMES                 = 82636,
    SPELL_RISING_FLAMES_BUFF            = 82639,
    SPELL_FLAME_TORRENT                 = 82777,
    SPELL_BURNING_BLOOD                 = 82660,
    SPELL_INFERNO_LEAP                  = 82856,
    SPELL_INFERNO_RUSH                  = 82859,
    SPELL_FIRE_EXPLOSION_DND            = 94738,
    SPELL_TELEPORT_LEFT_BALCONY         = 81800,
    SPELL_TELEPORT_FIRE                 = 82331,
    SPELL_FLAME_STRIKE                  = 92212,

    // Arion
    SPELL_TELEPORT_LEFT_FLOOR           = 81796,
    SPELL_CALL_WINDS                    = 83491,
    SPELL_THUNDERSHOCK                  = 83067,
    SPELL_LIGHTNING_ROD                 = 83099,
    SPELL_CHAIN_LIGHTNING_TARGETING     = 83300,
    SPELL_DISPERSE                      = 83087,
    SPELL_LIGHTNING_BLAST               = 83070,
    SPELL_TELEPORT_AIR                  = 82330,
    SPELL_STATIC_OVERLOAD               = 92067,

    // Terrastra
    SPELL_TELEPORT_RIGHT_FLOOR          = 81798,
    SPELL_GROUNDED                      = 83581,
    SPELL_GRAVITY_WELL                  = 83572,
    SPELL_HARDEN_SKIN                   = 83718,
    SPELL_SHATTER                       = 83760,
    SPELL_QUAKE                         = 83565,
    SPELL_ERUPTION_DUMMY                = 83675,
    SPELL_ERUPTION_SUMMON               = 83661,
    SPELL_ERUPTION_DAMAGE               = 83692,
    SPELL_ELEMENTAL_STASIS              = 82285,
    SPELL_TELEPORT_EARTH                = 82329,
    SPELL_GRAVITY_CORE                  = 92075,

    // Elementium Monstrosity
    SPELL_TWILIGHT_EXPLOSION_DND        = 95789,
    SPELL_MERGE_HEALTH                  = 82344,
    SPELL_ELECTRIC_INSTABILITY          = 84526,
    SPELL_ELECTRIC_INSTABILITY_DAMAGE   = 84529,
    SPELL_CRYOGENIC_AURA                = 84918,
    SPELL_LAVA_SEED                     = 84913,
    SPELL_LIQUID_ICE_MOD_SCALE          = 84917,
    SPELL_GRAVITY_CRUSH                 = 84948,

    // Water Bomb
    SPELL_WATER_BOMB_TRIGGERED          = 82700,

    // Inferno Rush
    SPELL_INFERNO_RUSH_AURA             = 88579,

    // Violent Cyclone
    SPELL_CYCLONE_AGGRO                 = 83475,
    SPELL_SWIRLING_WINDS                = 83500,

    // Gravity Well
    SPELL_GRAVITY_WELL_PRE_VISUAL       = 95760,
    SPELL_MAGNETIC_PULL_PERIODIC        = 83579,
    SPELL_MAGNETIC_PULL_SLOW            = 83587,
    SPELL_MAGNETIC_PULL_PULL            = 83583,

    // Eruption
    SPELL_ERUPTION_PRE_VISUAL           = 83662,

    // Ascendant Council Plume Stalker
    SPELL_LAVA_SEED_DUMMY               = 84911,
    SPELL_LAVA_PLUME                    = 84912,

    // Liquid Ice
    SPELL_LIQUID_ICE_TRIGGERED          = 84915,

    // Gravity Crush
    SPELL_GRAVITY_CRUSH_RIDE_VEHICLE    = 84952,

    // Frozen Orb
    SPELL_FROZEN_ORB_TARGETING          = 95883,
    SPELL_FROZEN_ORB_INCREASE_SPEED     = 99250,
    SPELL_FROZEN_ORB_DUMMY              = 92303,
    SPELL_FROST_BEACON                  = 92307,
    SPELL_GLACIATE_FROST_ORB            = 92548,

    // Flame Strike
    SPELL_FLAME_STRIKE_PRE_VISUAL       = 92211,
    SPELL_FLAME_STRIKE_PERIODIC         = 92215
};

enum AscendantCouncilEvents
{
    // Councillors
    EVENT_TALK_ENGAGE = 1,
    EVENT_EXPLOSION_DND,
    EVENT_SWITCH_POSITIONS,
    EVENT_ATTACK_PLAYERS,
    EVENT_TELEPORT_PREPARE_FUSION,
    EVENT_FACE_CONTROLLER,
    EVENT_MOVE_TO_MIDDLE,

    // Feludius
    EVENT_GLACIATE,
    EVENT_HEART_OF_ICE,
    EVENT_WATER_BOMB,
    EVENT_HYDRO_LANCE,
    EVENT_FROZEN_ORB,

    // Ignacious
    EVENT_AEGIS_OF_FLAME,
    EVENT_RISING_FLAMES,
    EVENT_FLAME_TORRENT,
    EVENT_BURNING_BLOOD,
    EVENT_INFERNO_LEAP,
    EVENT_IGNITE_INFERNO_RUSH,
    EVENT_FLAME_STRIKE,

    // Arion
    EVENT_CALL_WINDS,
    EVENT_THUNDERSHOCK,
    EVENT_THUNDERSHOCK_PRE_WARNING,
    EVENT_LIGHTNING_ROD,
    EVENT_CHAIN_LIGHTNING,
    EVENT_DISPERSE,
    EVENT_LIGHTNING_BLAST,
    EVENT_STATIC_OVERLOAD,

    // Terrastra
    EVENT_GRAVITY_WELL,
    EVENT_HARDEN_SKIN,
    EVENT_QUAKE,
    EVENT_QUAKE_PRE_WARNING,
    EVENT_ERUPTION,
    EVENT_GRAVITY_CORE,

    // Elementium Monstrosity
    EVENT_APPLY_PERIODIC_EFFECTS,
    EVENT_LAVA_SEED,
    EVENT_GRAVITY_CRUSH,

    // Ascendant Council Controller
    EVENT_RESET_BOSS_STATE,
    EVENT_SUMMON_ELEMENTIUM_MONSTROSITY,
    EVENT_PREPARE_ULTIMATE_ABILITY,

    // Violent Cyclone
    EVENT_CYCLONE_AGGRO,
    EVENT_MOVE_CYCLONE,

    // Gravity Well
    EVENT_MAGNETIC_PULL,

    // Eruption Target
    EVENT_ERUPTION_DAMAGE,

    // Ascendant Council Plume Stalker
    EVENT_LAVA_PLUME,
    EVENT_CLEAR_LAVA_SEED_DUMMY_AURA,
    EVENT_MOVE_PLUME,

    // Gravity Crush
    EVENT_MOVE_UP,

    // Frozen Orb
    EVENT_PURSUE_TARGET,
    EVENT_INCREASE_SPEED
};

enum AscendantCouncilPhases
{
    // Ascendant Council Controller and the balcony councillors
    PHASE_FELUDIUS_IGNACIOUS        = 1,
    PHASE_ARION_TERRASTRA           = 2,
    PHASE_ELEMENTIUM_MONSTROSITY    = 3
};

enum AscendantCouncilActions
{
    // Ascendant Council Controller
    ACTION_START_ENCOUNTER = 1,
    ACTION_STOP_ENCOUNTER,
    ACTION_SWITCH_COUNCILLORS,
    ACTION_UNITE_COUNCILLORS,
    ACTION_FINISH_ENCOUNTER,
    ACTION_PREPARE_ULTIMATE_ABILITY,

    // Councillors
    ACTION_CHANGE_PLACES,
    ACTION_PREPARE_FUSION,
    ACTION_SCHEDULE_HEROIC_ABILITY,
    ACTION_DESPAWN,

    // Ignacious
    ACTION_CAST_INFERNO_RUSH,

    // Arion
    ACTION_CAST_LIGHTNING_BLAST
};

enum AscendantCouncilMisc
{
    POINT_NONE = 0
};

Position const ArionMiddlePosition      = { -1007.961f, -582.0203f, 831.9003f };
Position const TerrastraMiddlePosition  = { -1009.37f,  -583.4302f, 831.901f  };
Position const FeludiusMiddlePosition   = { -1007.965f, -583.4254f, 831.901f  };
Position const IgnaciousMiddlePosition  = { -1009.373f, -582.0148f, 831.9003f };

// After a wipe the councillors return 30 seconds later; after the fusion they stay gone until a wipe calls them back
static constexpr Seconds CouncillorWipeRespawnDelay = 30s;
static constexpr Seconds CouncillorFusionRespawnDelay = 1h;

static constexpr uint32 CouncillorDataTypes[] = { DATA_FELUDIUS, DATA_IGNACIOUS, DATA_ARION, DATA_TERRASTRA };

static void DoActionOnController(InstanceScript* instance, int32 action)
{
    if (!instance)
        return;

    if (Creature* controller = instance->GetCreature(DATA_ASCENDANT_COUNCIL_CONTROLLER))
        if (controller->IsAIEnabled())
            controller->AI()->DoAction(action);
}

// Shared behaviour of the four councillors: they can never die and are handled by the controller
struct AscendantCouncillorAI : public ScriptedAI
{
    AscendantCouncillorAI(Creature* creature, Position const& middlePosition) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(me),
        _middlePosition(middlePosition) { }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();

        // The councillors are static spawns. Once the council is defeated they must not come back for this lockout.
        if (_instance && _instance->GetBossState(BOSS_ASCENDANT_COUNCIL) == DONE)
            me->DespawnOrUnsummon(0s, Seconds(WEEK));
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        DoActionOnController(_instance, ACTION_STOP_ENCOUNTER);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        // The councillors cannot be killed; the fight moves on when their health drops low enough
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void DespawnCouncillor(Seconds respawnDelay)
    {
        _summons.DespawnAll();
        me->DespawnOrUnsummon(0s, respawnDelay);
    }

protected:
    void FaceController()
    {
        if (Creature* controller = _instance->GetCreature(DATA_ASCENDANT_COUNCIL_CONTROLLER))
            me->SetFacingToObject(controller);
    }

    void MoveToMiddle()
    {
        Talk(SAY_FUSION);
        me->GetMotionMaster()->MovePoint(POINT_NONE, _middlePosition, true);
    }

    EventMap _events;
    InstanceScript* _instance;
    SummonList _summons;
    Position const _middlePosition;
};

// 43691 - Ascendant Council Controller
struct boss_ascendant_council_controller : public BossAI
{
    boss_ascendant_council_controller(Creature* creature) : BossAI(creature, BOSS_ASCENDANT_COUNCIL) { }

    bool CanAIAttack(Unit const* /*victim*/) const override { return false; }

    void Reset() override
    {
        events.Reset();
        events.SetPhase(PHASE_FELUDIUS_IGNACIOUS);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_ENCOUNTER:
                if (instance->GetBossState(BOSS_ASCENDANT_COUNCIL) == IN_PROGRESS || instance->GetBossState(BOSS_ASCENDANT_COUNCIL) == DONE)
                    break;

                instance->SetBossState(BOSS_ASCENDANT_COUNCIL, IN_PROGRESS);
                instance->DoUpdateWorldState(WORLD_STATE_ID_ELEMENTARY, 0);
                events.Reset();
                events.SetPhase(PHASE_FELUDIUS_IGNACIOUS);

                if (Creature* feludius = instance->GetCreature(DATA_FELUDIUS))
                {
                    DoZoneInCombat(feludius);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, feludius, 3);
                }

                if (Creature* ignacious = instance->GetCreature(DATA_IGNACIOUS))
                {
                    DoZoneInCombat(ignacious);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, ignacious, 4);
                }

                for (uint32 dataType : { uint32(DATA_ARION), uint32(DATA_TERRASTRA) })
                {
                    if (Creature* councillor = instance->GetCreature(dataType))
                    {
                        DoZoneInCombat(councillor);
                        if (IsHeroic() && councillor->IsAIEnabled())
                            councillor->AI()->DoAction(ACTION_SCHEDULE_HEROIC_ABILITY);
                    }
                }

                events.ScheduleEvent(EVENT_PREPARE_ULTIMATE_ABILITY, 15s, 0, PHASE_FELUDIUS_IGNACIOUS);
                break;
            case ACTION_STOP_ENCOUNTER:
                if (instance->GetBossState(BOSS_ASCENDANT_COUNCIL) != IN_PROGRESS)
                    break;

                for (uint32 dataType : CouncillorDataTypes)
                {
                    if (Creature* councillor = instance->GetCreature(dataType))
                    {
                        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, councillor);
                        if (AscendantCouncillorAI* ai = CAST_AI(AscendantCouncillorAI, councillor->AI()))
                            ai->DespawnCouncillor(CouncillorWipeRespawnDelay);
                    }
                }

                if (Creature* elementiumMonstrosity = instance->GetCreature(DATA_ELEMENTIUM_MONSTROSITY))
                {
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, elementiumMonstrosity);
                    elementiumMonstrosity->DespawnOrUnsummon();
                }

                RemoveAurasFromPlayers();
                instance->SetBossState(BOSS_ASCENDANT_COUNCIL, FAIL);
                events.Reset();
                events.SetPhase(PHASE_FELUDIUS_IGNACIOUS);
                events.ScheduleEvent(EVENT_RESET_BOSS_STATE, CouncillorWipeRespawnDelay);
                break;
            case ACTION_SWITCH_COUNCILLORS:
                if (!events.IsInPhase(PHASE_FELUDIUS_IGNACIOUS))
                    break;

                for (uint32 dataType : { uint32(DATA_FELUDIUS), uint32(DATA_IGNACIOUS) })
                {
                    if (Creature* councillor = instance->GetCreature(dataType))
                    {
                        if (!councillor->IsAIEnabled())
                            continue;

                        councillor->AI()->DoAction(ACTION_CHANGE_PLACES);
                        if (IsHeroic())
                            councillor->AI()->DoAction(ACTION_SCHEDULE_HEROIC_ABILITY);
                    }
                }

                for (uint32 dataType : { uint32(DATA_ARION), uint32(DATA_TERRASTRA) })
                    if (Creature* councillor = instance->GetCreature(dataType))
                        if (councillor->IsAIEnabled())
                            councillor->AI()->DoAction(ACTION_CHANGE_PLACES);

                events.CancelEvent(EVENT_PREPARE_ULTIMATE_ABILITY);
                events.SetPhase(PHASE_ARION_TERRASTRA);
                break;
            case ACTION_UNITE_COUNCILLORS:
                if (!events.IsInPhase(PHASE_ARION_TERRASTRA))
                    break;

                for (uint32 dataType : CouncillorDataTypes)
                    if (Creature* councillor = instance->GetCreature(dataType))
                        if (councillor->IsAIEnabled())
                            councillor->AI()->DoAction(ACTION_PREPARE_FUSION);

                events.ScheduleEvent(EVENT_SUMMON_ELEMENTIUM_MONSTROSITY, 14s + 500ms);
                events.SetPhase(PHASE_ELEMENTIUM_MONSTROSITY);
                break;
            case ACTION_FINISH_ENCOUNTER:
                if (Creature* elementiumMonstrosity = instance->GetCreature(DATA_ELEMENTIUM_MONSTROSITY))
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, elementiumMonstrosity);

                RemoveAurasFromPlayers();
                instance->SetBossState(BOSS_ASCENDANT_COUNCIL, DONE);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_RESET_BOSS_STATE:
                    instance->SetBossState(BOSS_ASCENDANT_COUNCIL, NOT_STARTED);
                    instance->SetData(DATA_RESPAWN_COUNCILLORS, 0);
                    break;
                case EVENT_SUMMON_ELEMENTIUM_MONSTROSITY:
                    for (uint32 dataType : CouncillorDataTypes)
                        if (Creature* councillor = instance->GetCreature(dataType))
                            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, councillor);

                    me->SummonCreature(NPC_ELEMENTIUM_MONSTROSITY, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);
                    break;
                case EVENT_PREPARE_ULTIMATE_ABILITY:
                    if (events.IsInPhase(PHASE_FELUDIUS_IGNACIOUS))
                    {
                        for (uint32 dataType : { uint32(DATA_FELUDIUS), uint32(DATA_IGNACIOUS) })
                            if (Creature* councillor = instance->GetCreature(dataType))
                                if (councillor->IsAIEnabled())
                                    councillor->AI()->DoAction(ACTION_PREPARE_ULTIMATE_ABILITY);

                        events.Repeat(30s);
                    }
                    break;
                default:
                    break;
            }
        }
    }

private:
    void RemoveAurasFromPlayers()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_STATIC_OVERLOAD);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GRAVITY_CORE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SWIRLING_WINDS);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GROUNDED);
    }
};

// 43687 - Feludius
struct npc_feludius : public AscendantCouncillorAI
{
    npc_feludius(Creature* creature) : AscendantCouncillorAI(creature, FeludiusMiddlePosition) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoActionOnController(_instance, ACTION_START_ENCOUNTER);

        Talk(SAY_ENGAGE);
        _events.ScheduleEvent(EVENT_HEART_OF_ICE, 15s + 500ms);
        _events.ScheduleEvent(EVENT_HYDRO_LANCE, 8s + 500ms);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType damageType, SpellInfo const* spellInfo) override
    {
        // Flame Imbued players deal double damage to the frost councillor
        if (attacker && attacker->HasAura(SPELL_FLAME_IMBUED))
            damage *= 2;

        if (me->HealthBelowPctDamaged(25, damage))
            DoActionOnController(_instance, ACTION_SWITCH_COUNCILLORS);

        AscendantCouncillorAI::DamageTaken(attacker, damage, damageType, spellInfo);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_CHANGE_PLACES:
                _events.Reset();
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->CastStop();
                _events.ScheduleEvent(EVENT_EXPLOSION_DND, 2s + 700ms);
                break;
            case ACTION_PREPARE_FUSION:
                _events.Reset();
                me->SetWalk(true);
                me->CastStop();
                _summons.DespawnAll();
                _events.ScheduleEvent(EVENT_TELEPORT_PREPARE_FUSION, 1s + 200ms);
                break;
            case ACTION_SCHEDULE_HEROIC_ABILITY:
                _events.ScheduleEvent(EVENT_FROZEN_ORB, 24s);
                break;
            case ACTION_PREPARE_ULTIMATE_ABILITY:
                _events.ScheduleEvent(EVENT_WATER_BOMB, 2s);
                _events.ScheduleEvent(EVENT_GLACIATE, 15s);
                break;
            default:
                break;
        }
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
                case EVENT_GLACIATE:
                    Talk(SAY_ABILITY);
                    Talk(SAY_ANNOUNCE_ABILITY);
                    DoCastAOE(SPELL_GLACIATE);
                    break;
                case EVENT_HEART_OF_ICE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, NonTankTargetSelector(me)))
                        DoCast(target, SPELL_HEART_OF_ICE);
                    _events.Repeat(24s);
                    break;
                case EVENT_WATER_BOMB:
                    SummonWaterBombs();
                    DoCastAOE(SPELL_WATER_BOMB);
                    break;
                case EVENT_HYDRO_LANCE:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, NonTankTargetSelector(me)))
                        DoCast(target, SPELL_HYDRO_LANCE);
                    _events.Repeat(13s);
                    break;
                case EVENT_EXPLOSION_DND:
                    DoCastSelf(SPELL_FROST_EXPLOSION_DND);
                    _events.ScheduleEvent(EVENT_SWITCH_POSITIONS, 1s + 200ms);
                    break;
                case EVENT_SWITCH_POSITIONS:
                    DoCastSelf(SPELL_TELEPORT_RIGHT_BALCONY);
                    DoCastSelf(SPELL_CLEAR_ALL_DEBUFFS);
                    break;
                case EVENT_TELEPORT_PREPARE_FUSION:
                    DoCastSelf(SPELL_TELEPORT_WATER);
                    _events.ScheduleEvent(EVENT_FACE_CONTROLLER, 100ms);
                    _events.ScheduleEvent(EVENT_MOVE_TO_MIDDLE, 6s + 300ms);
                    break;
                case EVENT_FACE_CONTROLLER:
                    FaceController();
                    break;
                case EVENT_MOVE_TO_MIDDLE:
                    MoveToMiddle();
                    break;
                case EVENT_FROZEN_ORB:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_FROZEN_ORB);
                    _events.Repeat(20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    // Water Bomb (82697 and 82675) is serverside in the 4.3.4 data and missing from 7.3.5:
    // two bombs land within 5 yards of every player within 100 yards and stay for 30 seconds.
    void SummonWaterBombs()
    {
        std::vector<Player*> players;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (player->IsAlive() && !player->IsGameMaster() && me->IsWithinDist(player, 100.0f) && me->IsValidAttackTarget(player))
                players.push_back(player);
        }

        for (Player* player : players)
            for (uint8 i = 0; i < 2; ++i)
                me->SummonCreature(NPC_WATER_BOMB, me->GetRandomPoint(*player, 5.0f), TEMPSUMMON_TIMED_DESPAWN, 30s);
    }
};

// 43686 - Ignacious
struct npc_ignacious : public AscendantCouncillorAI
{
    npc_ignacious(Creature* creature) : AscendantCouncillorAI(creature, IgnaciousMiddlePosition) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoActionOnController(_instance, ACTION_START_ENCOUNTER);

        _events.ScheduleEvent(EVENT_TALK_ENGAGE, 5s);
        _events.ScheduleEvent(EVENT_FLAME_TORRENT, 8s + 500ms);
        _events.ScheduleEvent(EVENT_BURNING_BLOOD, 30s);
    }

    void JustSummoned(Creature* summon) override
    {
        AscendantCouncillorAI::JustSummoned(summon);

        if (summon->GetEntry() == NPC_INFERNO_RUSH)
            _infernoRushGUIDs.push_back(summon->GetGUID());
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType damageType, SpellInfo const* spellInfo) override
    {
        // Frost Imbued players deal double damage to the fire councillor
        if (attacker && attacker->HasAura(SPELL_FROST_IMBUED))
            damage *= 2;

        if (me->HealthBelowPctDamaged(25, damage))
            DoActionOnController(_instance, ACTION_SWITCH_COUNCILLORS);

        AscendantCouncillorAI::DamageTaken(attacker, damage, damageType, spellInfo);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_AEGIS_OF_FLAME)
            Talk(SAY_ABILITY);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_CAST_INFERNO_RUSH:
            {
                Unit* target = me->GetVictim();
                if (Unit* previousVictim = ObjectAccessor::GetUnit(*me, _lastVictimGuid))
                    target = previousVictim;

                if (!target)
                    break;

                // Inferno Rush summon (88578) is serverside: a fire patch every 6 yards on the way back to the tank, for 45 seconds
                _infernoRushGUIDs.clear();
                float distance = me->GetDistance(target);
                float angle = me->GetAbsoluteAngle(target);
                Position const pos = me->GetPosition();
                for (uint32 i = 6; float(i) < distance; i += 6)
                {
                    float x = pos.GetPositionX() + std::cos(angle) * float(i);
                    float y = pos.GetPositionY() + std::sin(angle) * float(i);
                    float z = me->GetMapHeight(x, y, pos.GetPositionZ());
                    me->SummonCreature(NPC_INFERNO_RUSH, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 45s);
                }

                DoCast(target, SPELL_INFERNO_RUSH, true);
                _events.ScheduleEvent(EVENT_IGNITE_INFERNO_RUSH, 2s);
                break;
            }
            case ACTION_CHANGE_PLACES:
                _events.Reset();
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->CastStop();
                _events.ScheduleEvent(EVENT_EXPLOSION_DND, 2s + 700ms);
                break;
            case ACTION_PREPARE_FUSION:
                _events.Reset();
                me->SetWalk(true);
                me->CastStop();
                _summons.DespawnAll();
                _events.ScheduleEvent(EVENT_TELEPORT_PREPARE_FUSION, 1s + 200ms);
                break;
            case ACTION_SCHEDULE_HEROIC_ABILITY:
                _events.ScheduleEvent(EVENT_FLAME_STRIKE, 32s);
                break;
            case ACTION_PREPARE_ULTIMATE_ABILITY:
                _events.ScheduleEvent(EVENT_INFERNO_LEAP, 500ms);
                _events.ScheduleEvent(EVENT_AEGIS_OF_FLAME, 16s + 500ms);
                if (Aura* aura = me->GetAura(SPELL_RISING_FLAMES))
                    if (_events.GetTimeUntilEvent(EVENT_FLAME_TORRENT) < Milliseconds(aura->GetDuration()))
                        _events.RescheduleEvent(EVENT_FLAME_TORRENT, Milliseconds(aura->GetDuration()) + 1s);
                break;
            default:
                break;
        }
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
                case EVENT_TALK_ENGAGE:
                    Talk(SAY_ENGAGE);
                    break;
                case EVENT_AEGIS_OF_FLAME:
                    // Wait until Ignacious has finished his Inferno Leap
                    if (me->HasReactState(REACT_PASSIVE))
                    {
                        _events.Repeat(1s);
                        break;
                    }

                    if (SelectTarget(SelectTargetMethod::Random, 0, NonTankTargetSelector(me)))
                    {
                        DoCastSelf(SPELL_AEGIS_OF_FLAME);
                        _events.ScheduleEvent(EVENT_RISING_FLAMES, 3s + 500ms);
                    }
                    break;
                case EVENT_RISING_FLAMES:
                    Talk(SAY_ANNOUNCE_ABILITY);
                    me->StopMoving();
                    DoCastSelf(SPELL_RISING_FLAMES);
                    break;
                case EVENT_FLAME_TORRENT:
                    if (_events.GetTimeUntilEvent(EVENT_AEGIS_OF_FLAME) < 3s || _events.GetTimeUntilEvent(EVENT_RISING_FLAMES) < 3500ms
                        || me->GetSpellHistory()->HasCooldown(SPELL_FLAME_TORRENT) || me->HasReactState(REACT_PASSIVE))
                    {
                        _events.Repeat(1s);
                        break;
                    }

                    me->StopMoving();
                    DoCastSelf(SPELL_FLAME_TORRENT);
                    _events.Repeat(10s);
                    break;
                case EVENT_BURNING_BLOOD:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, NonTankTargetSelector(me)))
                        DoCast(target, SPELL_BURNING_BLOOD);
                    _events.Repeat(21s);
                    break;
                case EVENT_INFERNO_LEAP:
                    if (me->GetSpellHistory()->HasCooldown(SPELL_INFERNO_LEAP))
                    {
                        _events.Repeat(1s);
                        break;
                    }

                    if (Unit* target = SelectTarget(SelectTargetMethod::MaxDistance, 0, 60.0f, true))
                    {
                        if (Unit* victim = me->GetVictim())
                            _lastVictimGuid = victim->GetGUID();

                        me->AttackStop();
                        me->SetReactState(REACT_PASSIVE);
                        DoCast(target, SPELL_INFERNO_LEAP);
                    }
                    break;
                case EVENT_IGNITE_INFERNO_RUSH:
                    for (ObjectGuid guid : _infernoRushGUIDs)
                        if (Creature* infernoRush = ObjectAccessor::GetCreature(*me, guid))
                            infernoRush->CastSpell(infernoRush, SPELL_INFERNO_RUSH_AURA);

                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_EXPLOSION_DND:
                    DoCastSelf(SPELL_FIRE_EXPLOSION_DND);
                    _events.ScheduleEvent(EVENT_SWITCH_POSITIONS, 1s + 200ms);
                    break;
                case EVENT_SWITCH_POSITIONS:
                    DoCastSelf(SPELL_TELEPORT_LEFT_BALCONY);
                    DoCastSelf(SPELL_CLEAR_ALL_DEBUFFS);
                    break;
                case EVENT_TELEPORT_PREPARE_FUSION:
                    DoCastSelf(SPELL_TELEPORT_FIRE);
                    _events.ScheduleEvent(EVENT_FACE_CONTROLLER, 100ms);
                    _events.ScheduleEvent(EVENT_MOVE_TO_MIDDLE, 9s + 900ms);
                    break;
                case EVENT_FACE_CONTROLLER:
                    FaceController();
                    break;
                case EVENT_MOVE_TO_MIDDLE:
                    MoveToMiddle();
                    break;
                case EVENT_FLAME_STRIKE:
                    // Flame Strike targeting (92080, 92081) is serverside: a Flame Strike lands under a random player
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 500.0f, true))
                        me->SummonCreature(NPC_FLAME_STRIKE, target->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);
                    _events.Repeat(20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    ObjectGuid _lastVictimGuid;
    GuidVector _infernoRushGUIDs;
};

// 43688 - Arion
struct npc_arion : public AscendantCouncillorAI
{
    npc_arion(Creature* creature) : AscendantCouncillorAI(creature, ArionMiddlePosition) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.Reset();
        _events.SetPhase(PHASE_FELUDIUS_IGNACIOUS);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType damageType, SpellInfo const* spellInfo) override
    {
        if (me->HealthBelowPctDamaged(25, damage))
            DoActionOnController(_instance, ACTION_UNITE_COUNCILLORS);

        AscendantCouncillorAI::DamageTaken(attacker, damage, damageType, spellInfo);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_CHANGE_PLACES:
                _events.CancelEvent(EVENT_STATIC_OVERLOAD);
                _events.ScheduleEvent(EVENT_TALK_ENGAGE, 1ms);
                _events.ScheduleEvent(EVENT_SWITCH_POSITIONS, 3s);
                break;
            case ACTION_CAST_LIGHTNING_BLAST:
                _events.ScheduleEvent(EVENT_LIGHTNING_BLAST, 2s);
                break;
            case ACTION_PREPARE_FUSION:
                _events.Reset();
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->CastStop();
                me->SetWalk(true);
                _summons.DespawnAll();
                DoCastSelf(SPELL_CLEAR_ALL_DEBUFFS);
                _events.ScheduleEvent(EVENT_TELEPORT_PREPARE_FUSION, 1s + 200ms);
                break;
            case ACTION_SCHEDULE_HEROIC_ABILITY:
                _events.ScheduleEvent(EVENT_STATIC_OVERLOAD, 19s + 700ms);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        // On the balcony Arion has no victim but still has to follow the controller
        if (!UpdateVictim() && !_events.IsInPhase(PHASE_FELUDIUS_IGNACIOUS))
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_ENGAGE:
                    Talk(SAY_ENGAGE);
                    break;
                case EVENT_SWITCH_POSITIONS:
                    _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 2);
                    DoCastSelf(SPELL_TELEPORT_LEFT_FLOOR);
                    _events.ScheduleEvent(EVENT_ATTACK_PLAYERS, 100ms);
                    break;
                case EVENT_ATTACK_PLAYERS:
                    _events.SetPhase(PHASE_ARION_TERRASTRA);
                    _events.ScheduleEvent(EVENT_CALL_WINDS, 9s + 300ms);
                    _events.ScheduleEvent(EVENT_THUNDERSHOCK_PRE_WARNING, 55s + 700ms);
                    _events.ScheduleEvent(EVENT_LIGHTNING_ROD, 17s + 900ms);
                    _events.ScheduleEvent(EVENT_DISPERSE, 20s + 500ms);
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoZoneInCombat();
                    break;
                case EVENT_CALL_WINDS:
                    Talk(SAY_ABILITY);
                    DoCastSelf(SPELL_CALL_WINDS);
                    _events.Repeat(31s + 500ms);
                    break;
                case EVENT_THUNDERSHOCK:
                    Talk(SAY_ANNOUNCE_ABILITY);
                    DoCastAOE(SPELL_THUNDERSHOCK);
                    break;
                case EVENT_THUNDERSHOCK_PRE_WARNING:
                    if (Creature* controller = _instance->GetCreature(DATA_ASCENDANT_COUNCIL_CONTROLLER))
                        if (controller->IsAIEnabled())
                            controller->AI()->Talk(SAY_ANNOUNCE_THUNDERSHOCK_WARNING);
                    _events.Repeat(1min);
                    _events.ScheduleEvent(EVENT_THUNDERSHOCK, 10s);
                    break;
                case EVENT_LIGHTNING_ROD:
                    DoCastAOE(SPELL_LIGHTNING_ROD);
                    _events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, 8s, 10s);
                    _events.Repeat(19s + 400ms);
                    break;
                case EVENT_CHAIN_LIGHTNING:
                    DoCastAOE(SPELL_CHAIN_LIGHTNING_TARGETING);
                    break;
                case EVENT_DISPERSE:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    DoCastAOE(SPELL_DISPERSE);
                    _events.Repeat(24s);
                    break;
                case EVENT_LIGHTNING_BLAST:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    DoCastAOE(SPELL_LIGHTNING_BLAST);
                    break;
                case EVENT_TELEPORT_PREPARE_FUSION:
                    DoCastSelf(SPELL_TELEPORT_AIR);
                    _events.ScheduleEvent(EVENT_FACE_CONTROLLER, 100ms);
                    _events.ScheduleEvent(EVENT_MOVE_TO_MIDDLE, 200ms);
                    break;
                case EVENT_FACE_CONTROLLER:
                    FaceController();
                    break;
                case EVENT_MOVE_TO_MIDDLE:
                    MoveToMiddle();
                    break;
                case EVENT_STATIC_OVERLOAD:
                    DoCastAOE(SPELL_STATIC_OVERLOAD, true);
                    _events.Repeat(20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }
};

// 43689 - Terrastra
struct npc_terrastra : public AscendantCouncillorAI
{
    npc_terrastra(Creature* creature) : AscendantCouncillorAI(creature, TerrastraMiddlePosition) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.Reset();
        _events.SetPhase(PHASE_FELUDIUS_IGNACIOUS);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType damageType, SpellInfo const* spellInfo) override
    {
        if (me->HealthBelowPctDamaged(25, damage))
            DoActionOnController(_instance, ACTION_UNITE_COUNCILLORS);

        AscendantCouncillorAI::DamageTaken(attacker, damage, damageType, spellInfo);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_CHANGE_PLACES:
                _events.CancelEvent(EVENT_GRAVITY_CORE);
                _events.ScheduleEvent(EVENT_TALK_ENGAGE, 3s + 100ms);
                _events.ScheduleEvent(EVENT_SWITCH_POSITIONS, 3s);
                break;
            case ACTION_PREPARE_FUSION:
                _events.Reset();
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                me->CastStop();
                me->SetWalk(true);
                _summons.DespawnAll();
                DoCastAOE(SPELL_ELEMENTAL_STASIS);
                DoCastSelf(SPELL_CLEAR_ALL_DEBUFFS);
                _events.ScheduleEvent(EVENT_TELEPORT_PREPARE_FUSION, 1s + 200ms);
                break;
            case ACTION_SCHEDULE_HEROIC_ABILITY:
                _events.ScheduleEvent(EVENT_GRAVITY_CORE, 22s + 700ms);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        // On the balcony Terrastra has no victim but still has to follow the controller
        if (!UpdateVictim() && !_events.IsInPhase(PHASE_FELUDIUS_IGNACIOUS))
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_TALK_ENGAGE:
                    Talk(SAY_ENGAGE);
                    break;
                case EVENT_SWITCH_POSITIONS:
                    _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 2);
                    DoCastSelf(SPELL_TELEPORT_RIGHT_FLOOR);
                    _events.ScheduleEvent(EVENT_ATTACK_PLAYERS, 100ms);
                    break;
                case EVENT_ATTACK_PLAYERS:
                    _events.SetPhase(PHASE_ARION_TERRASTRA);
                    _events.ScheduleEvent(EVENT_GRAVITY_WELL, 6s + 900ms);
                    _events.ScheduleEvent(EVENT_HARDEN_SKIN, 22s + 700ms);
                    _events.ScheduleEvent(EVENT_QUAKE_PRE_WARNING, 19s + 200ms);
                    _events.ScheduleEvent(EVENT_QUAKE, 27s + 500ms);
                    _events.ScheduleEvent(EVENT_ERUPTION, 9s + 300ms);
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoZoneInCombat();
                    break;
                case EVENT_GRAVITY_WELL:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_GRAVITY_WELL);
                    _events.Repeat(17s);
                    break;
                case EVENT_HARDEN_SKIN:
                    DoCastSelf(SPELL_HARDEN_SKIN);
                    _events.Repeat(43s + 800ms);
                    break;
                case EVENT_QUAKE:
                    Talk(SAY_ANNOUNCE_ABILITY);
                    Talk(SAY_ABILITY);
                    DoCastAOE(SPELL_QUAKE);
                    _events.Repeat(1min + 8s);
                    _events.ScheduleEvent(EVENT_QUAKE_PRE_WARNING, 59s + 700ms);
                    break;
                case EVENT_QUAKE_PRE_WARNING:
                    if (Creature* controller = _instance->GetCreature(DATA_ASCENDANT_COUNCIL_CONTROLLER))
                        if (controller->IsAIEnabled())
                            controller->AI()->Talk(SAY_ANNOUNCE_QUAKE_WARNING);
                    break;
                case EVENT_ERUPTION:
                    DoCastSelf(SPELL_ERUPTION_DUMMY);
                    _events.Repeat(17s);
                    break;
                case EVENT_TELEPORT_PREPARE_FUSION:
                    DoCastSelf(SPELL_TELEPORT_EARTH);
                    _events.ScheduleEvent(EVENT_FACE_CONTROLLER, 200ms);
                    _events.ScheduleEvent(EVENT_MOVE_TO_MIDDLE, 3s + 900ms);
                    break;
                case EVENT_FACE_CONTROLLER:
                    FaceController();
                    break;
                case EVENT_MOVE_TO_MIDDLE:
                    MoveToMiddle();
                    break;
                case EVENT_GRAVITY_CORE:
                    DoCastAOE(SPELL_GRAVITY_CORE, true);
                    _events.Repeat(20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }
};

// 43735 - Elementium Monstrosity
struct npc_elementium_monstrosity : public ScriptedAI
{
    npc_elementium_monstrosity(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(me), _mergedHealth(0),
        _mergedTargets(0), _liquidIceCount(0)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _summons.DespawnAll();
        DoActionOnController(_instance, ACTION_STOP_ENCOUNTER);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoZoneInCombat();
        DoCastSelf(SPELL_TWILIGHT_EXPLOSION_DND);
        DoCastSelf(SPELL_MERGE_HEALTH);
        Talk(SAY_SUMMONED);
        _events.ScheduleEvent(EVENT_APPLY_PERIODIC_EFFECTS, 1s + 500ms);
        _events.ScheduleEvent(EVENT_ATTACK_PLAYERS, 3s + 800ms);
        _events.ScheduleEvent(EVENT_LAVA_SEED, 19s + 700ms);
        _events.ScheduleEvent(EVENT_GRAVITY_CRUSH, 32s + 900ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoActionOnController(_instance, ACTION_FINISH_ENCOUNTER);
        _summons.DespawnAll();
        Talk(SAY_DEATH);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SLAY);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        // Elementary: the monstrosity may never leave more than one Liquid Ice behind
        if (summon->GetEntry() == NPC_LIQUID_ICE)
            if (++_liquidIceCount == 2 && _instance)
                _instance->DoUpdateWorldState(WORLD_STATE_ID_ELEMENTARY, 1);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_MERGE_HEALTH)
            return;

        Creature* councillor = target->ToCreature();
        if (!councillor)
            return;

        _mergedHealth += councillor->GetHealth();
        ++_mergedTargets;

        // Static spawns: keep them away for the rest of the fight, a wipe brings them back through the controller
        if (AscendantCouncillorAI* ai = CAST_AI(AscendantCouncillorAI, councillor->AI()))
            ai->DespawnCouncillor(CouncillorFusionRespawnDelay);
        else
            councillor->DespawnOrUnsummon(0s, CouncillorFusionRespawnDelay);

        if (_mergedTargets == 4)
        {
            me->SetHealth(std::min<uint64>(_mergedHealth, me->GetMaxHealth()));
            if (_instance)
                _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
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
                case EVENT_ATTACK_PLAYERS:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_APPLY_PERIODIC_EFFECTS:
                    DoCastSelf(SPELL_ELECTRIC_INSTABILITY);
                    DoCastSelf(SPELL_CRYOGENIC_AURA);
                    break;
                case EVENT_LAVA_SEED:
                    Talk(SAY_LAVA_SEED);
                    DoCastAOE(SPELL_LAVA_SEED);
                    _events.Repeat(21s + 700ms);
                    break;
                case EVENT_GRAVITY_CRUSH:
                    me->StopMoving();
                    DoCastAOE(SPELL_GRAVITY_CRUSH);
                    _events.Repeat(24s, 28s);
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
    InstanceScript* _instance;
    SummonList _summons;
    uint64 _mergedHealth;
    uint8 _mergedTargets;
    uint8 _liquidIceCount;
};

// 44747 - Violent Cyclone
struct npc_ascendant_council_violent_cyclone : public ScriptedAI
{
    npc_ascendant_council_violent_cyclone(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetWalk(true);
        _events.ScheduleEvent(EVENT_CYCLONE_AGGRO, 2s + 300ms);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        // The cyclone wanders between the Ascendant Council Target Stalkers so it stays in the middle of the room
        if (spellInfo->Id == SPELL_CYCLONE_AGGRO)
        {
            _targetPositions.push_back(target->GetPosition());
            _events.RescheduleEvent(EVENT_MOVE_CYCLONE, 100ms);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CYCLONE_AGGRO:
                    DoCastAOE(SPELL_CYCLONE_AGGRO);
                    break;
                case EVENT_MOVE_CYCLONE:
                {
                    std::vector<Position> potentialDestinations;
                    for (Position const& pos : _targetPositions)
                        if (me->GetDistance(pos) > 30.0f)
                            potentialDestinations.push_back(pos);

                    if (!potentialDestinations.empty())
                        me->GetMotionMaster()->MovePoint(POINT_NONE, Trinity::Containers::SelectRandomContainerElement(potentialDestinations), true);

                    _events.Repeat(10s, 14s);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    std::vector<Position> _targetPositions;
};

// 44824 - Gravity Well
struct npc_ascendant_council_gravity_well : public ScriptedAI
{
    npc_ascendant_council_gravity_well(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_GRAVITY_WELL_PRE_VISUAL);
        _events.ScheduleEvent(EVENT_MAGNETIC_PULL, 3s + 400ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_MAGNETIC_PULL)
            {
                me->RemoveAurasDueToSpell(SPELL_GRAVITY_WELL_PRE_VISUAL);
                DoCastSelf(SPELL_MAGNETIC_PULL_PERIODIC);
                DoCastSelf(SPELL_MAGNETIC_PULL_SLOW);
            }
        }
    }

private:
    EventMap _events;
};

// 44845 - Eruption Target
struct npc_ascendant_council_eruption_target : public ScriptedAI
{
    npc_ascendant_council_eruption_target(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _summonerGUID = summoner ? summoner->GetGUID() : ObjectGuid::Empty;
        DoCastSelf(SPELL_ERUPTION_PRE_VISUAL);
        _events.ScheduleEvent(EVENT_ERUPTION_DAMAGE, 3s + 900ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_ERUPTION_DAMAGE)
            {
                me->RemoveAurasDueToSpell(SPELL_ERUPTION_PRE_VISUAL);
                me->DespawnOrUnsummon(6s + 400ms);
                if (Unit* summoner = ObjectAccessor::GetUnit(*me, _summonerGUID))
                    summoner->CastSpell(me, SPELL_ERUPTION_DAMAGE, true);
            }
        }
    }

private:
    EventMap _events;
    ObjectGuid _summonerGUID;
};

// 45420 - Ascendant Council Plume Stalker
struct npc_ascendant_council_plume_stalker : public NullCreatureAI
{
    npc_ascendant_council_plume_stalker(Creature* creature) : NullCreatureAI(creature) { }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_LAVA_SEED_DUMMY)
        {
            me->StopMoving();
            _events.ScheduleEvent(EVENT_LAVA_PLUME, 1s + 100ms);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_LAVA_PLUME:
                    DoCastAOE(SPELL_LAVA_PLUME);
                    _events.ScheduleEvent(EVENT_CLEAR_LAVA_SEED_DUMMY_AURA, 1s + 100ms);
                    _events.ScheduleEvent(EVENT_MOVE_PLUME, 2s + 300ms);
                    break;
                case EVENT_CLEAR_LAVA_SEED_DUMMY_AURA:
                    me->RemoveAurasDueToSpell(SPELL_LAVA_SEED_DUMMY);
                    break;
                case EVENT_MOVE_PLUME:
                {
                    Position pos = me->GetHomePosition();
                    me->MovePosition(pos, 5.0f, frand(0.0f, float(M_PI * 2)));
                    me->GetMotionMaster()->MovePoint(POINT_NONE, pos, true);
                    break;
                }
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 45476 - Gravity Crush
struct npc_ascendant_council_gravity_crush : public ScriptedAI
{
    npc_ascendant_council_gravity_crush(Creature* creature) : ScriptedAI(creature), _instance(me->GetInstanceScript()) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (!summoner || !summoner->IsUnit())
            return;

        // The crushed player rides the vehicle that lifts him into the air
        summoner->ToUnit()->CastSpell(me, SPELL_GRAVITY_CRUSH_RIDE_VEHICLE, true);
        _events.ScheduleEvent(EVENT_MOVE_UP, 1s + 200ms);

        if (_instance)
            if (Creature* elementiumMonstrosity = _instance->GetCreature(DATA_ELEMENTIUM_MONSTROSITY))
                if (elementiumMonstrosity->IsAIEnabled())
                    elementiumMonstrosity->AI()->JustSummoned(me);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_MOVE_UP)
            {
                Position pos = me->GetPosition();
                pos.m_positionZ += 30.0f;
                me->GetMotionMaster()->MovePoint(POINT_NONE, pos, false);
            }
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
};

// 49518 - Frozen Orb
struct npc_ascendant_council_frozen_orb : public ScriptedAI
{
    npc_ascendant_council_frozen_orb(Creature* creature) : ScriptedAI(creature), _instance(me->GetInstanceScript())
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastAOE(SPELL_FROZEN_ORB_TARGETING);
        if (_instance)
            if (Creature* feludius = _instance->GetCreature(DATA_FELUDIUS))
                if (feludius->IsAIEnabled())
                    feludius->AI()->JustSummoned(me);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        switch (spellInfo->Id)
        {
            case SPELL_FROZEN_ORB_TARGETING:
                _targetGUID = target->GetGUID();
                _events.ScheduleEvent(EVENT_PURSUE_TARGET, 2s);
                break;
            case SPELL_FROZEN_ORB_DUMMY:
                // The orb caught its target
                if (target->GetGUID() == _targetGUID)
                {
                    _events.Reset();
                    me->GetMotionMaster()->Clear();
                    me->RemoveAllAuras();
                    DoCastAOE(SPELL_GLACIATE_FROST_ORB);
                    me->DespawnOrUnsummon(1s + 900ms);
                }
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
                case EVENT_PURSUE_TARGET:
                    if (Unit* target = ObjectAccessor::GetUnit(*me, _targetGUID))
                    {
                        Talk(SAY_ANNOUNCE_PURSUE_PLAYER, target);
                        DoCast(target, SPELL_FROST_BEACON, true);
                        me->GetMotionMaster()->MoveFollow(target, 0.0f, {}, {}, true);
                        _events.ScheduleEvent(EVENT_INCREASE_SPEED, 1s);
                    }
                    break;
                case EVENT_INCREASE_SPEED:
                    DoCastSelf(SPELL_FROZEN_ORB_INCREASE_SPEED, true);
                    _events.Repeat(1s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
    ObjectGuid _targetGUID;
};

// 49432 - Flame Strike
struct npc_ascendant_council_flame_strike : public NullCreatureAI
{
    npc_ascendant_council_flame_strike(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        DoCastAOE(SPELL_FLAME_STRIKE_PRE_VISUAL);
        if (summoner && summoner->IsUnit())
            summoner->ToUnit()->CastSpell(me, SPELL_FLAME_STRIKE);
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_FLAME_STRIKE)
        {
            me->RemoveAurasDueToSpell(SPELL_FLAME_STRIKE_PRE_VISUAL);
            DoCastAOE(SPELL_FLAME_STRIKE_PERIODIC);
        }
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* /*spellInfo*/) override
    {
        // A Frozen Orb that rolls into the fire is destroyed together with the Flame Strike
        Creature* frozenOrb = target->ToCreature();
        if (!frozenOrb || frozenOrb->GetEntry() != NPC_FROZEN_ORB)
            return;

        frozenOrb->GetMotionMaster()->Clear();
        frozenOrb->RemoveAllAuras();
        frozenOrb->DespawnOrUnsummon(2s + 300ms);
        me->RemoveAllAuras();
        me->DespawnOrUnsummon(2s + 300ms);
    }
};

// 82699 - Water Bomb
class spell_feludius_water_bomb : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WATER_BOMB_TRIGGERED });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Creature* target = GetHitCreature())
        {
            target->CastSpell(target, SPELL_WATER_BOMB_TRIGGERED, true);
            target->DespawnOrUnsummon(2s);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_feludius_water_bomb::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 82746 - Glaciate
class spell_feludius_glaciate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WATERLOGGED, SPELL_FROZEN });
    }

    void ChangeDamage(SpellEffIndex /*effIndex*/)
    {
        // Damage drops with the distance to Feludius
        if (Unit* caster = GetCaster())
        {
            float distance = GetHitUnit()->GetDistance(caster);
            uint32 damageLossPerYard = caster->GetMap()->IsHeroic() ? 25000 : 20000;
            int32 damage = std::max(10000, int32(GetHitDamage() - damageLossPerYard * distance));
            SetHitDamage(damage);
        }
    }

    void FreezeTarget(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        Unit* caster = GetCaster();
        if (caster && target->HasAura(SPELL_WATERLOGGED))
        {
            caster->CastSpell(target, SPELL_FROZEN, true);
            target->RemoveAurasDueToSpell(SPELL_WATERLOGGED);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_feludius_glaciate::ChangeDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectHitTarget += SpellEffectFn(spell_feludius_glaciate::FreezeTarget, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 82665 - Heart of Ice, 82660 - Burning Blood
class spell_ascendant_council_imbue_debuff : public AuraScript
{
public:
    spell_ascendant_council_imbue_debuff(uint32 imbueSpellId, uint32 opposingSpellId) : _imbueSpellId(imbueSpellId), _opposingSpellId(opposingSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _imbueSpellId, _opposingSpellId });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Heart of Ice and Burning Blood cancel each other out
        GetTarget()->RemoveAurasDueToSpell(_opposingSpellId);
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        GetTarget()->CastSpell(GetTarget(), _imbueSpellId, CastSpellExtraArgs(aurEff));

        // The damage grows by 10% on every tick
        if (AuraEffect* effect = GetEffect(EFFECT_0))
            effect->SetAmount(effect->GetAmount() + CalculatePct(effect->GetAmount(), 10));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_ascendant_council_imbue_debuff::AfterApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE,
            AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_ascendant_council_imbue_debuff::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE);
    }

    uint32 _imbueSpellId;
    uint32 _opposingSpellId;
};

// 82666 - Frost Imbued, 82663 - Flame Imbued
class spell_ascendant_council_imbued : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        uint32 spellId = GetSpellInfo()->Id;
        targets.remove_if([spellId](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            return !unit || unit->HasAura(spellId);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ascendant_council_imbued::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

class spell_ascendant_council_imbued_aura : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        // The imbue fades once its owner moves more than 10 yards away from the player that spread it
        if (Unit* caster = GetCaster())
            return GetTarget()->GetDistance(caster) > 10.0f;

        return true;
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        Remove();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_ascendant_council_imbued_aura::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_ascendant_council_imbued_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 95883 - Frozen Orb
class spell_feludius_frozen_orb_targeting : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_feludius_frozen_orb_targeting::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 82636 - Rising Flames
class spell_ignacious_rising_flames : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RISING_FLAMES_BUFF });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_RISING_FLAMES_BUFF, CastSpellExtraArgs(aurEff));
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_RISING_FLAMES_BUFF);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_ignacious_rising_flames::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_ignacious_rising_flames::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 82857 - Inferno Leap
class spell_ignacious_inferno_leap : public SpellScript
{
    void HandleInfernoRush()
    {
        if (Creature* caster = GetCaster()->ToCreature())
            if (caster->IsAIEnabled())
                caster->AI()->DoAction(ACTION_CAST_INFERNO_RUSH);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_ignacious_inferno_leap::HandleInfernoRush);
    }
};

// 82860 - Inferno Rush
class spell_ignacious_inferno_rush : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WATERLOGGED, SPELL_FROZEN });
    }

    void HandleAuraRemoval(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        target->RemoveAurasDueToSpell(SPELL_FROZEN);
        target->RemoveAurasDueToSpell(SPELL_WATERLOGGED);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ignacious_inferno_rush::HandleAuraRemoval, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 83498 - Lashing Winds
class spell_arion_lashing_winds : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SWIRLING_WINDS, SPELL_GROUNDED });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
        {
            Unit* target = GetHitUnit();
            caster->CastSpell(target, SPELL_SWIRLING_WINDS, true);
            target->RemoveAurasDueToSpell(SPELL_GROUNDED);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_arion_lashing_winds::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 83067 - Thundershock
class spell_arion_thundershock : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GROUNDED });
    }

    void ChangeDamage(SpellEffIndex /*effIndex*/)
    {
        if (GetHitUnit()->HasAura(SPELL_GROUNDED))
            SetHitDamage(CalculatePct(GetHitDamage(), 1));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_arion_thundershock::ChangeDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 83099 - Lightning Rod
class spell_arion_lightning_rod : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 3 : 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_arion_lightning_rod::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 83300 - Chain Lightning
class spell_arion_chain_lightning_targeting : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LIGHTNING_ROD });
    }

    void HandleHit(SpellEffIndex effIndex)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target->HasAura(SPELL_LIGHTNING_ROD))
            return;

        caster->CastSpell(target, uint32(GetEffectInfo(effIndex).BasePoints), true);
        target->RemoveAurasDueToSpell(SPELL_LIGHTNING_ROD);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_arion_chain_lightning_targeting::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 83087 - Disperse
class spell_arion_disperse : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Arion blinks to a Target Stalker at least 10 yards away
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target) { return caster->GetDistance(target) < 10.0f; });

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleHit(SpellEffIndex effIndex)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(GetHitUnit(), uint32(GetEffectInfo(effIndex).BasePoints), true);
        if (Creature* creature = caster->ToCreature())
            if (creature->IsAIEnabled())
                creature->AI()->DoAction(ACTION_CAST_LIGHTNING_BLAST);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_arion_disperse::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_arion_disperse::HandleHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 83070 - Lightning Blast, 94731 - Lightning Blast: only Arion's current victim is hit
class spell_arion_lightning_blast : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Trinity::Predicates::IsVictimOf isVictim(GetCaster());
        targets.remove_if([&isVictim](WorldObject const* target) { return !isVictim(target); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_arion_lightning_blast::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 92067 - Static Overload, 92075 - Gravity Core: never on a player that already carries the other debuff
class spell_ascendant_council_heroic_debuff : public SpellScript
{
public:
    explicit spell_ascendant_council_heroic_debuff(uint32 excludedSpellId) : _excludedSpellId(excludedSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _excludedSpellId });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        uint32 excludedSpellId = _excludedSpellId;
        targets.remove_if([excludedSpellId](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            return !unit || unit->HasAura(excludedSpellId);
        });

        if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ascendant_council_heroic_debuff::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }

    uint32 _excludedSpellId;
};

// 92068 - Static Overload, 92076 - Gravity Core: the two debuffs cancel each other out
class spell_ascendant_council_heroic_debuff_triggered : public SpellScript
{
public:
    spell_ascendant_council_heroic_debuff_triggered(uint32 casterSpellId, uint32 targetSpellId) : _casterSpellId(casterSpellId),
        _targetSpellId(targetSpellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _casterSpellId, _targetSpellId });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            caster->RemoveAurasDueToSpell(_casterSpellId);

        GetHitUnit()->RemoveAurasDueToSpell(_targetSpellId);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ascendant_council_heroic_debuff_triggered::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }

    uint32 _casterSpellId;
    uint32 _targetSpellId;
};

// 83578 - Gravity Well
class spell_terrastra_gravity_well : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGNETIC_PULL_PULL, SPELL_SWIRLING_WINDS });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster)
            return;

        if (!target->HasAura(SPELL_MAGNETIC_PULL_PULL))
            caster->CastSpell(target, SPELL_MAGNETIC_PULL_PULL, true);

        target->RemoveAurasDueToSpell(SPELL_SWIRLING_WINDS);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_terrastra_gravity_well::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 83718 - Harden Skin
class spell_terrastra_harden_skin : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_SHATTER }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void OnAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        absorbAmount = CalculatePct(dmgInfo.GetDamage(), GetEffectInfo(EFFECT_2).BasePoints);
        _absorbedDamage += absorbAmount;
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        // Dispelling the shield shatters it and releases the damage it took
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_ENEMY_SPELL)
            GetTarget()->CastSpell(nullptr, SPELL_SHATTER, CastSpellExtraArgs(aurEff).AddSpellBP0(int32(_absorbedDamage)));
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_terrastra_harden_skin::OnAbsorb, EFFECT_1);
        AfterEffectRemove += AuraEffectRemoveFn(spell_terrastra_harden_skin::AfterRemove, EFFECT_1, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }

    uint32 _absorbedDamage = 0;
};

// 83565 - Quake: players lifted by Swirling Winds are safe
class spell_terrastra_quake : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SWIRLING_WINDS });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            return !unit || unit->HasAura(SPELL_SWIRLING_WINDS);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_terrastra_quake::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 83675 - Eruption: five eruptions in a half circle in front of Terrastra
class spell_terrastra_eruption : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ERUPTION_SUMMON });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        float angle = caster->GetOrientation();
        float const step = float(M_PI) / 2.5f;
        float const dist = caster->GetCombatReach();
        float const z = caster->GetPositionZ();
        for (uint8 i = 0; i < 5; ++i)
        {
            float x = caster->GetPositionX() + std::cos(angle + i * step) * dist;
            float y = caster->GetPositionY() + std::sin(angle + i * step) * dist;
            caster->CastSpell(Position(x, y, caster->GetMapHeight(x, y, z)), SPELL_ERUPTION_SUMMON, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_terrastra_eruption::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 84913 - Lava Seed
class spell_elementium_monstrosity_lava_seed : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LAVA_SEED_DUMMY });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        target->CastSpell(target, SPELL_LAVA_SEED_DUMMY);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_elementium_monstrosity_lava_seed::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 84918 - Cryogenic Aura
class spell_elementium_monstrosity_cryogenic_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_LIQUID_ICE_MOD_SCALE, SPELL_LIQUID_ICE_TRIGGERED });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // Standing in Liquid Ice makes it grow, otherwise a new patch forms under the monstrosity.
        // The summon spell (84916) is serverside, so the patch is summoned directly.
        Unit* target = GetTarget();
        if (Aura* aura = target->GetAura(SPELL_LIQUID_ICE_TRIGGERED))
        {
            if (Unit* liquidIce = aura->GetCaster())
                target->CastSpell(liquidIce, SPELL_LIQUID_ICE_MOD_SCALE, true);
        }
        else
            target->SummonCreature(NPC_LIQUID_ICE, target->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_elementium_monstrosity_cryogenic_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 84914 - Liquid Ice: the damage radius follows the size of the patch
class spell_elementium_monstrosity_liquid_ice : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        int32 radiusMod = int32(target->GetObjectScale() * 500);
        target->CastSpell(nullptr, aurEff->GetSpellEffectInfo().TriggerSpell, CastSpellExtraArgs(aurEff).SetOriginalCaster(target->GetGUID())
            .AddSpellMod(SPELLVALUE_RADIUS_MOD, radiusMod));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_elementium_monstrosity_liquid_ice::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 84527 - Electric Instability: one more target every 20 seconds
class spell_elementium_monstrosity_electric_instability : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ELECTRIC_INSTABILITY, SPELL_ELECTRIC_INSTABILITY_DAMAGE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        uint32 size = 1;
        if (AuraEffect const* aurEff = GetCaster()->GetAuraEffect(SPELL_ELECTRIC_INSTABILITY, EFFECT_0))
            size += aurEff->GetTickNumber() / 20;

        if (targets.size() > size)
            Trinity::Containers::RandomResize(targets, size);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_ELECTRIC_INSTABILITY_DAMAGE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_elementium_monstrosity_electric_instability::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_elementium_monstrosity_electric_instability::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 84948 - Gravity Crush
class spell_elementium_monstrosity_gravity_crush : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Never the tank
        Trinity::Predicates::IsVictimOf isVictim(GetCaster());
        targets.remove_if(isVictim);

        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 3 : 1);
    }

    void HandleSummon(SpellEffIndex effIndex)
    {
        // The force cast spell (84947) is serverside: the crushed player summons the Gravity Crush vehicle himself
        PreventHitDefaultEffect(effIndex);
        Unit* target = GetHitUnit();
        target->SummonCreature(NPC_GRAVITY_CRUSH, target->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 6500ms);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_elementium_monstrosity_gravity_crush::FilterTargets, EFFECT_ALL,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_elementium_monstrosity_gravity_crush::HandleSummon, EFFECT_2, SPELL_EFFECT_FORCE_CAST);
    }
};

void AddSC_boss_ascendant_council()
{
    RegisterBastionOfTwilightCreatureAI(boss_ascendant_council_controller);
    RegisterBastionOfTwilightCreatureAI(npc_feludius);
    RegisterBastionOfTwilightCreatureAI(npc_ignacious);
    RegisterBastionOfTwilightCreatureAI(npc_arion);
    RegisterBastionOfTwilightCreatureAI(npc_terrastra);
    RegisterBastionOfTwilightCreatureAI(npc_elementium_monstrosity);
    RegisterBastionOfTwilightCreatureAI(npc_ascendant_council_violent_cyclone);
    RegisterBastionOfTwilightCreatureAI(npc_ascendant_council_gravity_well);
    RegisterBastionOfTwilightCreatureAI(npc_ascendant_council_eruption_target);
    RegisterBastionOfTwilightCreatureAI(npc_ascendant_council_plume_stalker);
    RegisterBastionOfTwilightCreatureAI(npc_ascendant_council_gravity_crush);
    RegisterBastionOfTwilightCreatureAI(npc_ascendant_council_frozen_orb);
    RegisterBastionOfTwilightCreatureAI(npc_ascendant_council_flame_strike);
    RegisterSpellScript(spell_feludius_water_bomb);
    RegisterSpellScript(spell_feludius_glaciate);
    RegisterSpellScriptWithArgs(spell_ascendant_council_imbue_debuff, "spell_feludius_heart_of_ice", SPELL_FROST_IMBUED, SPELL_BURNING_BLOOD);
    RegisterSpellScriptWithArgs(spell_ascendant_council_imbue_debuff, "spell_ignacious_burning_blood", SPELL_FLAME_IMBUED, SPELL_HEART_OF_ICE);
    RegisterSpellAndAuraScriptPairWithArgs(spell_ascendant_council_imbued, spell_ascendant_council_imbued_aura, "spell_ascendant_council_imbued");
    RegisterSpellScript(spell_feludius_frozen_orb_targeting);
    RegisterSpellScript(spell_ignacious_rising_flames);
    RegisterSpellScript(spell_ignacious_inferno_leap);
    RegisterSpellScript(spell_ignacious_inferno_rush);
    RegisterSpellScript(spell_arion_lashing_winds);
    RegisterSpellScript(spell_arion_thundershock);
    RegisterSpellScript(spell_arion_lightning_rod);
    RegisterSpellScript(spell_arion_chain_lightning_targeting);
    RegisterSpellScript(spell_arion_disperse);
    RegisterSpellScript(spell_arion_lightning_blast);
    RegisterSpellScriptWithArgs(spell_ascendant_council_heroic_debuff, "spell_arion_static_overload", SPELL_GRAVITY_CORE);
    RegisterSpellScriptWithArgs(spell_ascendant_council_heroic_debuff, "spell_terrastra_gravity_core", SPELL_STATIC_OVERLOAD);
    RegisterSpellScriptWithArgs(spell_ascendant_council_heroic_debuff_triggered, "spell_arion_static_overload_triggered", SPELL_STATIC_OVERLOAD,
        SPELL_GRAVITY_CORE);
    RegisterSpellScriptWithArgs(spell_ascendant_council_heroic_debuff_triggered, "spell_terrastra_gravity_core_triggered", SPELL_GRAVITY_CORE,
        SPELL_STATIC_OVERLOAD);
    RegisterSpellScript(spell_terrastra_gravity_well);
    RegisterSpellScript(spell_terrastra_harden_skin);
    RegisterSpellScript(spell_terrastra_quake);
    RegisterSpellScript(spell_terrastra_eruption);
    RegisterSpellScript(spell_elementium_monstrosity_lava_seed);
    RegisterSpellScript(spell_elementium_monstrosity_cryogenic_aura);
    RegisterSpellScript(spell_elementium_monstrosity_liquid_ice);
    RegisterSpellScript(spell_elementium_monstrosity_electric_instability);
    RegisterSpellScript(spell_elementium_monstrosity_gravity_crush);
}
