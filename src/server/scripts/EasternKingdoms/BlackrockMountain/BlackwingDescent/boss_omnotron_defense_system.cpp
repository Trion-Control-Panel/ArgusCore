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
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace BlackwingDescent::OmnotronDefenseSystem
{
enum Spells
{
    // Omnotron
    SPELL_CONTROLLER_RECHARGE                   = 78696,
    SPELL_RECHARGING_ELECTRON                   = 78697,
    SPELL_RECHARGING_MAGMATRON                  = 78698,
    SPELL_RECHARGING_ARCANOTRON                 = 78699,
    SPELL_RECHARGING_TOXITRON                   = 78700,

    // Golems
    SPELL_INACTIVE                              = 78726,
    SPELL_POWERED_DOWN                          = 82265,
    SPELL_SHARED_HEALTH                         = 79920,
    SPELL_SHUTTING_DOWN                         = 78746,
    SPELL_ACTIVATED                             = 78740,
    SPELL_INVISIBILITY_AND_STEALTH_DETECTION    = 67236,

    // Electron
    SPELL_ELECTRICAL_DISCHARGE                  = 79879,
    SPELL_UNSTABLE_SHIELD                       = 79900,
    SPELL_STATIC_SHOCK                          = 79912,
    SPELL_LIGHTNING_CONDUCTOR                   = 79888,

    // Magmatron
    SPELL_INCINERATION_SECURITY_MEASURE         = 79023,
    SPELL_ACQUIRING_TARGET                      = 79499,
    SPELL_BARRIER                               = 79582,
    SPELL_BACKDRAFT                             = 79617,

    // Toxitron
    SPELL_CHEMICAL_BOMB                         = 80157,
    SPELL_POISON_PROTOCOL                       = 80053,
    SPELL_POISON_SOAKED_SHELL                   = 79835,
    SPELL_SOAKED_IN_POISON                      = 80011,

    // Arcanotron
    SPELL_POWER_GENERATOR                       = 79624,
    SPELL_POWER_CONVERSION                      = 79729,
    SPELL_ARCANE_ANNIHILATION                   = 79710,

    // Poison Bomb
    SPELL_POISON_BOMB_AURA                      = 80086,
    SPELL_FIXATE_DUMMY                          = 80094,
    SPELL_POISON_BOMB_DAMAGE                    = 80092,
    SPELL_POISON_BOMB_SUMMON_PUDDLE             = 80089,

    // Poison Puddle, Chemical Cloud, Power Generator
    SPELL_POISON_PUDDLE_AURA                    = 80095,
    SPELL_CHEMICAL_CLOUD_AURA_1                 = 80162,
    SPELL_CHEMICAL_CLOUD_AURA_2                 = 80163,
    SPELL_POWER_GENERATOR_NORMAL                = 79628,
    SPELL_OVERCHARGED_POWER_GENERATOR           = 91857,
    SPELL_GROW_STACKER                          = 91861,

    // Lord Victor Nefarius
    SPELL_SHADOW_INFUSION                       = 92048,
    SPELL_SHADOW_TELEPORT                       = 91823,
    SPELL_SHADOW_TELEPORT_BACK                  = 91854,
    SPELL_GRIP_OF_DEATH                         = 91849,
    SPELL_SHADOW_CONDUCTOR                      = 92053,
    SPELL_ENCASING_SHADOWS                      = 92023,
    SPELL_OVERCHARGE                            = 91881
};

enum Texts
{
    // Omnotron
    SAY_ACTIVATE_ELECTRON               = 0,
    SAY_ACTIVATE_TOXITRON               = 1,
    SAY_ACTIVATE_MAGMATRON              = 2,
    SAY_ACTIVATE_ARCANOTRON             = 3,
    SAY_SHIELD_ELECTRON                 = 4,
    SAY_SHIELD_TOXITRON                 = 5,
    SAY_SHIELD_ARCANOTRON               = 6,
    SAY_SHIELD_MAGMATRON                = 7,
    SAY_ACQUIRING_TARGET                = 8,
    SAY_POWERING_DOWN                   = 9,

    // Golems
    SAY_ANNOUNCE_ABILITY_1              = 0,
    SAY_ANNOUNCE_ABILITY_2              = 1,

    // Lord Victor Nefarius
    SAY_INTRO_HEROIC                    = 0,
    SAY_MANIPULATE_LIGHTNING_CONDUCTOR  = 1,
    SAY_PULL_INTO_CHEMICAL_CLOUD        = 2,
    SAY_ROOT_PLAYER_IN_PLACE            = 3,
    SAY_OVERCHARGE_POWER_GENERATOR      = 4
};

enum Events
{
    // Omnotron
    EVENT_LINK_GOLEM_HEALTH = 1,
    EVENT_POWER_UP_FIRST_GOLEM,
    EVENT_TALK_ACTIVATED_GOLEM,

    // Electron
    EVENT_LIGHTNING_CONDUCTOR,
    EVENT_ELECTRICAL_DISCHARGE,
    EVENT_UNSTABLE_SHIELD,

    // Magmatron
    EVENT_INCINERATION_SECURITY_MEASURE,
    EVENT_ACQUIRING_TARGET,
    EVENT_BARRIER,

    // Toxitron
    EVENT_CHEMICAL_BOMB,
    EVENT_POISON_PROTOCOL,
    EVENT_POISON_SOAKED_SHELL,

    // Arcanotron
    EVENT_POWER_GENERATOR,
    EVENT_ARCANE_ANNIHILATION,
    EVENT_POWER_CONVERSION,

    // Lord Victor Nefarius
    EVENT_TALK_INTRO,
    EVENT_TELEPORT_INTO_CHEMICAL_CLOUD,
    EVENT_GRIP_OF_DEATH,
    EVENT_TALK_PULL_PLAYERS_INTO_CHEMICAL_CLOUD,
    EVENT_TELEPORT_BACK,
    EVENT_TALK_MANIPULATE_LIGHTNING_CONDUCTOR,
    EVENT_ENCASING_SHADOWS,
    EVENT_TALK_ROOT_PLAYER,
    EVENT_OVERCHARGE,
    EVENT_TALK_OVERCHARGE_POWER_GENERATOR,
    EVENT_CLEAR_ABILITY_COOLDOWN
};

enum Actions
{
    // Omnotron
    ACTION_GOLEM_ACTIVATED                  = 0,
    ACTION_START_ENCOUNTER                  = 1,
    ACTION_STOP_ENCOUNTER                   = 2,
    ACTION_FINISH_ENCOUNTER                 = 3,
    ACTION_SAY_ACQUIRING_TARGET             = 4,

    // Golems
    ACTION_ACTIVATE_GOLEM                   = 0,
    ACTION_DEACTIVATE_GOLEM                 = 1,

    // Lord Victor Nefarius
    ACTION_CAST_SHADOW_INFUSION             = 0,
    ACTION_CAST_ENCASING_SHADOWS            = 1
};

enum Data
{
    DATA_NEXT_GOLEM_IN_QUEUE                = 0,
    DATA_SAY_GOLEM_SHIELD                   = 0
};

enum MovePoints
{
    POINT_PATROL_FIRST = 1  // POINT_PATROL_FIRST + n is patrol point n
};

Position const LordVictorNefariusSummonPosition = { -302.9167f, -350.4167f, 220.5673f, 4.537856f };

// Patrol of the first golem before the pull (4.3.4 waypoint path)
std::array<Position, 4> const GolemPatrolPath =
{ {
    { -309.773f, -392.986f, 213.949f },
    { -324.78f,  -399.078f, 213.825f },
    { -342.267f, -392.661f, 213.937f },
    { -324.78f,  -399.078f, 213.825f }
} };

struct GolemInfo
{
    uint32 Entry;
    uint32 BossData;
    uint8 ActivateTextId;
    uint8 ShieldTextId;
    uint32 RechargeSpellId;
};

std::array<GolemInfo, 4> const GolemInfos =
{ {
    { NPC_ELECTRON,     DATA_ELECTRON,      SAY_ACTIVATE_ELECTRON,      SAY_SHIELD_ELECTRON,    SPELL_RECHARGING_ELECTRON   },
    { NPC_MAGMATRON,    DATA_MAGMATRON,     SAY_ACTIVATE_MAGMATRON,     SAY_SHIELD_MAGMATRON,   SPELL_RECHARGING_MAGMATRON  },
    { NPC_ARCANOTRON,   DATA_ARCANOTRON,    SAY_ACTIVATE_ARCANOTRON,    SAY_SHIELD_ARCANOTRON,  SPELL_RECHARGING_ARCANOTRON },
    { NPC_TOXITRON,     DATA_TOXITRON,      SAY_ACTIVATE_TOXITRON,      SAY_SHIELD_TOXITRON,    SPELL_RECHARGING_TOXITRON   }
} };

GolemInfo const* GetGolemInfo(uint32 entry)
{
    for (GolemInfo const& info : GolemInfos)
        if (info.Entry == entry)
            return &info;
    return nullptr;
}

// 42186 - Omnotron (invisible controller of the four golems, which are static spawns in 7.3.5)
struct boss_omnotron_defense_system : public BossAI
{
    boss_omnotron_defense_system(Creature* creature) : BossAI(creature, DATA_OMNOTRON_DEFENSE_SYSTEM), _activatedGolemEntry(0)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _activatedGolemEntry = 0;
        _nextGolemGUID.Clear();
        _golemGuids.clear();
        if (instance->GetBossState(DATA_OMNOTRON_DEFENSE_SYSTEM) == DONE)
            return;

        _Reset();
        events.ScheduleEvent(EVENT_LINK_GOLEM_HEALTH, 5s);
        events.ScheduleEvent(EVENT_POWER_UP_FIRST_GOLEM, 10s);
    }

    void JustEngagedWith(Unit* /*target*/) override { }

    ObjectGuid GetGUID(int32 type) const override
    {
        return type == DATA_NEXT_GOLEM_IN_QUEUE ? _nextGolemGUID : ObjectGuid::Empty;
    }

    void SetGUID(ObjectGuid const& guid, int32 type) override
    {
        if (type != DATA_SAY_GOLEM_SHIELD)
            return;

        if (Creature* golem = ObjectAccessor::GetCreature(*me, guid))
            if (GolemInfo const* info = GetGolemInfo(golem->GetEntry()))
                Talk(info->ShieldTextId);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_GOLEM_ACTIVATED:
                // The first activation happens before the pull and is completed by ACTION_START_ENCOUNTER
                if (instance->GetBossState(DATA_OMNOTRON_DEFENSE_SYSTEM) != IN_PROGRESS)
                    break;

                if (Creature* golem = ObjectAccessor::GetCreature(*me, _nextGolemGUID))
                {
                    _activatedGolemEntry = golem->GetEntry();
                    events.ScheduleEvent(EVENT_TALK_ACTIVATED_GOLEM, 1s + 500ms);
                    golem->CastSpell(golem, SPELL_INVISIBILITY_AND_STEALTH_DETECTION, true);
                    golem->CastSpell(golem, SPELL_ACTIVATED);
                    instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, golem, 1);
                }

                SelectNextGolemGUID();
                DoCastSelf(SPELL_CONTROLLER_RECHARGE, true);
                break;
            case ACTION_START_ENCOUNTER:
                if (instance->GetBossState(DATA_OMNOTRON_DEFENSE_SYSTEM) == IN_PROGRESS || _golemGuids.empty())
                    break;

                instance->SetBossState(DATA_OMNOTRON_DEFENSE_SYSTEM, IN_PROGRESS);
                instance->DoUpdateWorldState(WORLD_STATE_ID_STATIC_SHOCK, 0);
                instance->DoUpdateWorldState(WORLD_STATE_ID_POISON_BOMB, 0);
                instance->DoUpdateWorldState(WORLD_STATE_ID_ARCANE_ANNIHILATOR, 0);
                instance->DoUpdateWorldState(WORLD_STATE_ID_FLAMETHROWER, 0);

                if (IsHeroic())
                    DoSummon(NPC_LORD_VICTOR_NEFARIUS_OMNOTRON, LordVictorNefariusSummonPosition, 0s, TEMPSUMMON_MANUAL_DESPAWN);

                for (ObjectGuid const& guid : _golemGuids)
                    if (Creature* golem = ObjectAccessor::GetCreature(*me, guid))
                        if (golem->IsAIEnabled())
                            golem->AI()->DoZoneInCombat();

                // The first golem's activation was held back until the pull, continue the cycle now
                DoAction(ACTION_GOLEM_ACTIVATED);
                break;
            case ACTION_STOP_ENCOUNTER:
                if (instance->GetBossState(DATA_OMNOTRON_DEFENSE_SYSTEM) != IN_PROGRESS)
                    break;

                // The golems are static spawns: they and the controller come back 30 seconds later
                for (ObjectGuid const& guid : _golemGuids)
                {
                    if (Creature* golem = ObjectAccessor::GetCreature(*me, guid))
                    {
                        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, golem);
                        golem->DespawnOrUnsummon(0s, 30s);
                    }
                }

                instance->SetBossState(DATA_OMNOTRON_DEFENSE_SYSTEM, FAIL);
                RemoveDebuffsFromRaid();
                summons.DespawnAll();
                _DespawnAtEvade();
                break;
            case ACTION_FINISH_ENCOUNTER:
                if (instance->GetBossState(DATA_OMNOTRON_DEFENSE_SYSTEM) == DONE)
                    break;

                Talk(SAY_POWERING_DOWN);
                _JustDied();
                for (ObjectGuid const& guid : _golemGuids)
                    if (Creature* golem = ObjectAccessor::GetCreature(*me, guid))
                        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, golem);
                RemoveDebuffsFromRaid();
                break;
            case ACTION_SAY_ACQUIRING_TARGET:
                Talk(SAY_ACQUIRING_TARGET);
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
                case EVENT_LINK_GOLEM_HEALTH:
                    CollectGolems();
                    for (ObjectGuid const& guid : _golemGuids)
                        if (Creature* golem = ObjectAccessor::GetCreature(*me, guid))
                            golem->CastSpell(golem, SPELL_SHARED_HEALTH, true);
                    break;
                case EVENT_POWER_UP_FIRST_GOLEM:
                    // Wait until all four golems are back (they respawn together with the controller after a wipe)
                    CollectGolems();
                    if (_golemGuids.size() < GolemInfos.size())
                    {
                        events.ScheduleEvent(EVENT_LINK_GOLEM_HEALTH, 4s);
                        events.Repeat(5s);
                        break;
                    }
                    // Randomize the golem order for each attempt
                    Trinity::Containers::RandomShuffle(_golemGuids);
                    SelectNextGolemGUID();
                    DoCastSelf(SPELL_CONTROLLER_RECHARGE);
                    break;
                case EVENT_TALK_ACTIVATED_GOLEM:
                    if (GolemInfo const* info = GetGolemInfo(_activatedGolemEntry))
                        Talk(info->ActivateTextId);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void CollectGolems()
    {
        _golemGuids.clear();
        for (GolemInfo const& info : GolemInfos)
            if (Creature* golem = instance->GetCreature(info.BossData))
                if (golem->IsAlive())
                    _golemGuids.push_back(golem->GetGUID());
    }

    void SelectNextGolemGUID()
    {
        if (_golemGuids.empty())
            return;

        _nextGolemGUID = _golemGuids.front();
        _golemGuids.erase(_golemGuids.begin());
        _golemGuids.push_back(_nextGolemGUID);
    }

    void RemoveDebuffsFromRaid()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_LIGHTNING_CONDUCTOR);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SOAKED_IN_POISON);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHADOW_CONDUCTOR);
    }

    GuidVector _golemGuids;
    ObjectGuid _nextGolemGUID;
    uint32 _activatedGolemEntry;
};

// Shared behaviour of Electron, Magmatron, Toxitron and Arcanotron
struct npc_omnotron_golem_base : public ScriptedAI
{
    npc_omnotron_golem_base(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _patrolIndex(0)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    virtual void ScheduleAbilities() = 0;

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        if (_instance->GetBossState(DATA_OMNOTRON_DEFENSE_SYSTEM) != DONE)
            DoCastSelf(SPELL_INACTIVE, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (_instance->GetBossState(DATA_OMNOTRON_DEFENSE_SYSTEM) != IN_PROGRESS)
            if (Creature* omnotron = _instance->GetCreature(DATA_OMNOTRON_DEFENSE_SYSTEM))
                if (omnotron->IsAIEnabled())
                    omnotron->AI()->DoAction(ACTION_START_ENCOUNTER);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();

        if (Creature* omnotron = _instance->GetCreature(DATA_OMNOTRON_DEFENSE_SYSTEM))
            if (omnotron->IsAIEnabled())
                omnotron->AI()->DoAction(ACTION_STOP_ENCOUNTER);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        if (Creature* omnotron = _instance->GetCreature(DATA_OMNOTRON_DEFENSE_SYSTEM))
            if (omnotron->IsAIEnabled())
                omnotron->AI()->DoAction(ACTION_FINISH_ENCOUNTER);

        me->SetUninteractible(false);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || pointId < POINT_PATROL_FIRST || me->IsInCombat())
            return;

        // Walk the patrol until the raid pulls
        _patrolIndex = (pointId - POINT_PATROL_FIRST + 1) % GolemPatrolPath.size();
        me->GetMotionMaster()->MovePoint(POINT_PATROL_FIRST + _patrolIndex, GolemPatrolPath[_patrolIndex]);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ACTIVATE_GOLEM:
                me->SetUninteractible(false);
                me->SetReactState(REACT_AGGRESSIVE);
                me->RemoveAurasDueToSpell(SPELL_INACTIVE);
                me->RemoveAurasDueToSpell(SPELL_POWERED_DOWN);

                if (_instance->GetBossState(DATA_OMNOTRON_DEFENSE_SYSTEM) != IN_PROGRESS)
                {
                    me->SetWalk(true);
                    _patrolIndex = 1;
                    me->GetMotionMaster()->MovePoint(POINT_PATROL_FIRST + _patrolIndex, GolemPatrolPath[_patrolIndex]);
                }
                else
                    DoZoneInCombat();

                // The golem is online, the controller can charge the next one
                if (Creature* omnotron = _instance->GetCreature(DATA_OMNOTRON_DEFENSE_SYSTEM))
                    if (omnotron->IsAIEnabled())
                        omnotron->AI()->DoAction(ACTION_GOLEM_ACTIVATED);
                break;
            case ACTION_DEACTIVATE_GOLEM:
                me->SetUninteractible(true);
                _events.Reset();
                break;
            default:
                break;
        }
    }

    void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_ACTIVATED)
            ScheduleAbilities();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
            ExecuteEvent(eventId);
    }

    virtual void ExecuteEvent(uint32 eventId) = 0;

protected:
    void ReportShield()
    {
        if (Creature* omnotron = _instance->GetCreature(DATA_OMNOTRON_DEFENSE_SYSTEM))
            if (omnotron->IsAIEnabled())
                omnotron->AI()->SetGUID(me->GetGUID(), DATA_SAY_GOLEM_SHIELD);
    }

    void NotifyNefarius(int32 action)
    {
        if (!IsHeroic())
            return;

        if (Creature* nefarius = _instance->GetCreature(DATA_LORD_VICTOR_NEFARIUS_OMNOTRON))
            if (nefarius->IsAIEnabled())
                nefarius->AI()->DoAction(action);
    }

    EventMap _events;
    InstanceScript* _instance;
    uint8 _patrolIndex;
};

// 42179 - Electron
struct npc_omnotron_electron : public npc_omnotron_golem_base
{
    npc_omnotron_electron(Creature* creature) : npc_omnotron_golem_base(creature) { }

    void ScheduleAbilities() override
    {
        _events.ScheduleEvent(EVENT_LIGHTNING_CONDUCTOR, 16s);
        _events.ScheduleEvent(EVENT_ELECTRICAL_DISCHARGE, 6s);
        _events.ScheduleEvent(EVENT_UNSTABLE_SHIELD, IsHeroic() ? 40s : 50s);
    }

    void SpellHitTarget(WorldObject* /*target*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_LIGHTNING_CONDUCTOR)
            NotifyNefarius(ACTION_CAST_SHADOW_INFUSION);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_LIGHTNING_CONDUCTOR:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                {
                    Talk(SAY_ANNOUNCE_ABILITY_1, target);
                    DoCast(target, SPELL_LIGHTNING_CONDUCTOR);
                }
                _events.Repeat(21s);
                break;
            case EVENT_ELECTRICAL_DISCHARGE:
                DoCastAOE(SPELL_ELECTRICAL_DISCHARGE_TRIGGER);
                _events.Repeat(6s);
                break;
            case EVENT_UNSTABLE_SHIELD:
                DoCastSelf(SPELL_UNSTABLE_SHIELD);
                Talk(SAY_ANNOUNCE_ABILITY_2);
                ReportShield();
                break;
            default:
                break;
        }
    }

private:
    enum
    {
        SPELL_ELECTRICAL_DISCHARGE_TRIGGER = 95499
    };
};

// 42178 - Magmatron
struct npc_omnotron_magmatron : public npc_omnotron_golem_base
{
    npc_omnotron_magmatron(Creature* creature) : npc_omnotron_golem_base(creature) { }

    void ScheduleAbilities() override
    {
        _events.ScheduleEvent(EVENT_INCINERATION_SECURITY_MEASURE, 10s + 500ms);
        _events.ScheduleEvent(EVENT_ACQUIRING_TARGET, 21s);
        _events.ScheduleEvent(EVENT_BARRIER, IsHeroic() ? 40s : 50s);
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_ACQUIRING_TARGET || !target)
            return;

        Talk(SAY_ANNOUNCE_ABILITY_1, target);
        if (Creature* omnotron = _instance->GetCreature(DATA_OMNOTRON_DEFENSE_SYSTEM))
            if (omnotron->IsAIEnabled())
                omnotron->AI()->DoAction(ACTION_SAY_ACQUIRING_TARGET);

        NotifyNefarius(ACTION_CAST_ENCASING_SHADOWS);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_INCINERATION_SECURITY_MEASURE:
                DoCastAOE(SPELL_INCINERATION_SECURITY_MEASURE);
                _events.Repeat(26s + 500ms);
                break;
            case EVENT_ACQUIRING_TARGET:
                DoCastAOE(SPELL_ACQUIRING_TARGET, true);
                _events.Repeat(26s);
                break;
            case EVENT_BARRIER:
                DoCastSelf(SPELL_BARRIER);
                ReportShield();
                break;
            default:
                break;
        }
    }
};

// 42180 - Toxitron
struct npc_omnotron_toxitron : public npc_omnotron_golem_base
{
    npc_omnotron_toxitron(Creature* creature) : npc_omnotron_golem_base(creature) { }

    void ScheduleAbilities() override
    {
        _events.ScheduleEvent(EVENT_CHEMICAL_BOMB, 27s);
        _events.ScheduleEvent(EVENT_POISON_PROTOCOL, 16s);
        _events.ScheduleEvent(EVENT_POISON_SOAKED_SHELL, IsHeroic() ? 30s : 40s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_CHEMICAL_BOMB:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_CHEMICAL_BOMB);
                _events.Repeat(30s);
                break;
            case EVENT_POISON_PROTOCOL:
                me->StopMoving();
                DoCastSelf(SPELL_POISON_PROTOCOL);
                break;
            case EVENT_POISON_SOAKED_SHELL:
                DoCastSelf(SPELL_POISON_SOAKED_SHELL);
                Talk(SAY_ANNOUNCE_ABILITY_1);
                ReportShield();
                break;
            default:
                break;
        }
    }
};

// 42166 - Arcanotron
struct npc_omnotron_arcanotron : public npc_omnotron_golem_base
{
    npc_omnotron_arcanotron(Creature* creature) : npc_omnotron_golem_base(creature) { }

    void ScheduleAbilities() override
    {
        _events.ScheduleEvent(EVENT_POWER_GENERATOR, 16s);
        _events.ScheduleEvent(EVENT_ARCANE_ANNIHILATION, 3s + 300ms);
        _events.ScheduleEvent(EVENT_POWER_CONVERSION, IsHeroic() ? 40s : 50s);
    }

    void SpellHitTarget(WorldObject* /*target*/, SpellInfo const* spellInfo) override
    {
        // Achieve-a-tron: an Arcane Annihilator that is not interrupted
        if (spellInfo->Id == SPELL_ARCANE_ANNIHILATION)
            if (!me->GetMap()->GetWorldStateValue(WORLD_STATE_ID_ARCANE_ANNIHILATOR))
                _instance->DoUpdateWorldState(WORLD_STATE_ID_ARCANE_ANNIHILATOR, 1);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_POWER_GENERATOR:
                DoCastAOE(SPELL_POWER_GENERATOR);
                _events.Repeat(20s);
                break;
            case EVENT_ARCANE_ANNIHILATION:
                // 10-player: one target; the 25-player difficulty of the spell hits an area around Arcanotron
                if (!Is25ManRaid())
                {
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_ARCANE_ANNIHILATION);
                }
                else
                    DoCastAOE(SPELL_ARCANE_ANNIHILATION);
                _events.Repeat(6s, 7s);
                break;
            case EVENT_POWER_CONVERSION:
                DoCastSelf(SPELL_POWER_CONVERSION);
                Talk(SAY_ANNOUNCE_ABILITY_1);
                ReportShield();
                break;
            default:
                break;
        }
    }
};

// 49226 - Lord Victor Nefarius (heroic Omnotron)
struct npc_lord_victor_nefarius_omnotron : public PassiveAI
{
    npc_lord_victor_nefarius_omnotron(Creature* creature) : PassiveAI(creature), _abilitiesOnCooldown(false) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_TALK_INTRO, 4s + 700ms);
    }

    void JustSummoned(Creature* summon) override
    {
        // Lord Victor Nefarius only manipulates one ability at a time
        if (_abilitiesOnCooldown)
            return;

        switch (summon->GetEntry())
        {
            case NPC_CHEMICAL_CLOUD:
                _events.ScheduleEvent(EVENT_TELEPORT_INTO_CHEMICAL_CLOUD, 2s);
                StartCooldown();
                break;
            case NPC_POWER_GENERATOR:
                _events.ScheduleEvent(EVENT_OVERCHARGE, 10s);
                StartCooldown();
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        if (_abilitiesOnCooldown)
            return;

        switch (action)
        {
            case ACTION_CAST_SHADOW_INFUSION:
                DoCastAOE(SPELL_SHADOW_INFUSION);
                _events.ScheduleEvent(EVENT_TALK_MANIPULATE_LIGHTNING_CONDUCTOR, 6s);
                StartCooldown();
                break;
            case ACTION_CAST_ENCASING_SHADOWS:
                _events.ScheduleEvent(EVENT_ENCASING_SHADOWS, 300ms);
                StartCooldown();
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
                case EVENT_TALK_INTRO:
                    Talk(SAY_INTRO_HEROIC);
                    break;
                case EVENT_TELEPORT_INTO_CHEMICAL_CLOUD:
                    DoCastSelf(SPELL_SHADOW_TELEPORT);
                    _events.ScheduleEvent(EVENT_GRIP_OF_DEATH, 100ms);
                    break;
                case EVENT_GRIP_OF_DEATH:
                    DoCastAOE(SPELL_GRIP_OF_DEATH);
                    _events.ScheduleEvent(EVENT_TALK_PULL_PLAYERS_INTO_CHEMICAL_CLOUD, 2s);
                    break;
                case EVENT_TALK_PULL_PLAYERS_INTO_CHEMICAL_CLOUD:
                    Talk(SAY_PULL_INTO_CHEMICAL_CLOUD);
                    _events.ScheduleEvent(EVENT_TELEPORT_BACK, 1s + 300ms);
                    break;
                case EVENT_TELEPORT_BACK:
                    DoCastSelf(SPELL_SHADOW_TELEPORT_BACK);
                    break;
                case EVENT_TALK_MANIPULATE_LIGHTNING_CONDUCTOR:
                    Talk(SAY_MANIPULATE_LIGHTNING_CONDUCTOR);
                    break;
                case EVENT_ENCASING_SHADOWS:
                    DoCastAOE(SPELL_ENCASING_SHADOWS);
                    _events.ScheduleEvent(EVENT_TALK_ROOT_PLAYER, 5s);
                    break;
                case EVENT_TALK_ROOT_PLAYER:
                    Talk(SAY_ROOT_PLAYER_IN_PLACE);
                    break;
                case EVENT_OVERCHARGE:
                    DoCastAOE(SPELL_OVERCHARGE);
                    _events.ScheduleEvent(EVENT_TALK_OVERCHARGE_POWER_GENERATOR, 5s + 400ms);
                    break;
                case EVENT_TALK_OVERCHARGE_POWER_GENERATOR:
                    Talk(SAY_OVERCHARGE_POWER_GENERATOR);
                    break;
                case EVENT_CLEAR_ABILITY_COOLDOWN:
                    _abilitiesOnCooldown = false;
                    break;
                default:
                    break;
            }
        }
    }

private:
    void StartCooldown()
    {
        _abilitiesOnCooldown = true;
        _events.ScheduleEvent(EVENT_CLEAR_ABILITY_COOLDOWN, 30s);
    }

    EventMap _events;
    bool _abilitiesOnCooldown;
};

// 42897 - Poison Bomb
struct npc_omnotron_poison_bomb : public ScriptedAI
{
    npc_omnotron_poison_bomb(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        // 4.3.4 had the aura in creature_template_addon
        DoCastSelf(SPELL_POISON_BOMB_AURA, true);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        DoZoneInCombat();

        // Fixate a random player, preferably one more than 10 yards away from Toxitron
        std::list<Unit*> targets;
        SelectTargetList(targets, 25, SelectTargetMethod::Random, 0, 100.0f, true);
        if (targets.empty())
            return;

        std::list<Unit*> farTargets = targets;
        farTargets.remove_if([summoner](Unit const* target) { return target->GetExactDist2d(summoner) < 10.0f; });
        if (!farTargets.empty())
            targets = farTargets;

        Unit* target = Trinity::Containers::SelectRandomContainerElement(targets);
        DoCast(target, SPELL_FIXATE_DUMMY, true);
        AddThreat(target, 500000.0f);
        me->GetThreatManager().FixateTarget(target);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(2s + 500ms);
    }
};

// 42920 - Poison Puddle, 42934 - Chemical Cloud, 42733 - Power Generator
struct npc_omnotron_ground_effect : public NullCreatureAI
{
    npc_omnotron_ground_effect(Creature* creature) : NullCreatureAI(creature) { }

    void JustAppeared() override
    {
        // 4.3.4 had these auras in creature_template_addon
        switch (me->GetEntry())
        {
            case NPC_POISON_PUDDLE:
                DoCastSelf(SPELL_POISON_PUDDLE_AURA, true);
                break;
            case NPC_CHEMICAL_CLOUD:
                DoCastSelf(SPELL_CHEMICAL_CLOUD_AURA_1, true);
                DoCastSelf(SPELL_CHEMICAL_CLOUD_AURA_2, true);
                break;
            case NPC_POWER_GENERATOR:
                DoCastSelf(SPELL_POWER_GENERATOR_NORMAL, true);
                break;
            default:
                break;
        }
    }
};

// 80086 - Poison Bomb
class spell_omnotron_poison_bomb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_POISON_BOMB_DAMAGE, SPELL_POISON_BOMB_SUMMON_PUDDLE });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        // The bomb reaches a player: in 4.3.4 it triggered Quiet Suicide (3617), which no longer exists in 7.3.5,
        // and exploded when hit by it
        PreventDefaultAction();

        Unit* bomb = GetTarget();
        Remove();

        if (InstanceScript* instance = bomb->GetInstanceScript())
            if (!bomb->GetMap()->GetWorldStateValue(WORLD_STATE_ID_POISON_BOMB))
                instance->DoUpdateWorldState(WORLD_STATE_ID_POISON_BOMB, 1);

        bomb->CastSpell(bomb, SPELL_POISON_BOMB_DAMAGE, true);
        bomb->CastSpell(bomb, SPELL_POISON_BOMB_SUMMON_PUDDLE, true);
        bomb->KillSelf();
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_omnotron_poison_bomb::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 78696 - Controller Recharge
class spell_omnotron_controller_recharge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RECHARGING_ELECTRON, SPELL_RECHARGING_MAGMATRON, SPELL_RECHARGING_TOXITRON, SPELL_RECHARGING_ARCANOTRON });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Only the next golem in the queue is charged
        ObjectGuid golemGuid;
        if (Creature* omnotron = GetCaster()->ToCreature())
            if (omnotron->IsAIEnabled())
                golemGuid = omnotron->AI()->GetGUID(DATA_NEXT_GOLEM_IN_QUEUE);

        targets.remove_if([golemGuid](WorldObject const* target) { return target->GetGUID() != golemGuid; });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        if (GolemInfo const* info = GetGolemInfo(GetHitUnit()->GetEntry()))
            GetCaster()->CastSpell(GetCaster(), info->RechargeSpellId);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_omnotron_controller_recharge::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_omnotron_controller_recharge::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 78697, 78698, 78699, 78700 - Recharging
class spell_omnotron_recharging : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Creature* golem = GetTarget()->ToCreature())
            if (golem->IsAIEnabled())
                golem->AI()->DoAction(ACTION_ACTIVATE_GOLEM);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_omnotron_recharging::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_ENERGIZE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 78740 - Activated
class spell_omnotron_activated : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHUTTING_DOWN });
    }

    void HandleTick(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* caster = GetCaster();
        if (caster && caster->GetVictim())
            caster->CastSpell(caster->GetVictim(), aurEff->GetSpellEffectInfo().TriggerSpell,
                TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_POWER_COST));
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_SHUTTING_DOWN);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_omnotron_activated::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_omnotron_activated::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 78726 - Inactive
class spell_omnotron_inactive : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_POWERED_DOWN });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        target->CastSpell(target, SPELL_POWERED_DOWN, true);
        if (Creature* golem = target->ToCreature())
            if (golem->IsAIEnabled())
                golem->AI()->DoAction(ACTION_DEACTIVATE_GOLEM);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_omnotron_inactive::HandleScriptEffect, EFFECT_2, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 95499 - Electrical Discharge Trigger
class spell_omnotron_electrical_discharge_trigger : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_omnotron_electrical_discharge_trigger::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_omnotron_electrical_discharge_trigger::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 79879 - Electrical Discharge
class spell_omnotron_electrical_discharge : public SpellScript
{
    void HandleDamageBonus(SpellEffIndex /*effIndex*/)
    {
        // Every jump of the chain deals 20% more damage
        int32 damage = GetHitDamage();
        AddPct(damage, _chainTargetCount * 20);
        SetHitDamage(damage);
        ++_chainTargetCount;
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_omnotron_electrical_discharge::HandleDamageBonus, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    uint8 _chainTargetCount = 0;
};

// 79900 - Unstable Shield
class spell_omnotron_unstable_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_STATIC_SHOCK });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetDamageInfo() && eventInfo.GetDamageInfo()->GetAttacker();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* golem = GetTarget();
        golem->CastSpell(eventInfo.GetDamageInfo()->GetAttacker(), SPELL_STATIC_SHOCK, aurEff);

        if (InstanceScript* instance = golem->GetInstanceScript())
            if (!golem->GetMap()->GetWorldStateValue(WORLD_STATE_ID_STATIC_SHOCK))
                instance->DoUpdateWorldState(WORLD_STATE_ID_STATIC_SHOCK, 1);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_omnotron_unstable_shield::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_omnotron_unstable_shield::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 79499 - Acquiring Target
class spell_omnotron_acquiring_target : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!targets.empty())
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->StopMoving();
        GetCaster()->CastSpell(GetHitUnit(), uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_omnotron_acquiring_target::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_omnotron_acquiring_target::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 79501 - Acquiring Target
class spell_omnotron_acquiring_target_periodic : public AuraScript
{
    void HandleTick(AuraEffect const* aurEff)
    {
        // Magmatron's Flamethrower comes from Magmatron, not from the marked player
        PreventDefaultAction();
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), aurEff->GetSpellEffectInfo().TriggerSpell, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_omnotron_acquiring_target_periodic::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 79582 - Barrier
class spell_omnotron_barrier : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BACKDRAFT });
    }

    void HandleAbsorbRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Broken by damage: Backdraft
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_ENEMY_SPELL)
            if (Unit* caster = GetCaster())
                caster->CastSpell(caster, SPELL_BACKDRAFT, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_omnotron_barrier::HandleAbsorbRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 92050 - Shadow Infusion
class spell_omnotron_shadow_infusion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOW_CONDUCTOR, SPELL_LIGHTNING_CONDUCTOR });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        target->RemoveAurasDueToSpell(SPELL_LIGHTNING_CONDUCTOR);
        target->CastSpell(target, SPELL_SHADOW_CONDUCTOR, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_omnotron_shadow_infusion::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 92051 - Shadow Conductor
class spell_omnotron_shadow_conductor : public SpellScript
{
    void ChangeDamage(SpellEffIndex /*effIndex*/)
    {
        // The further away the other players are, the more they are hit (4.3.4 value: 6000 per 2 yards)
        float const distanceMultiplier = std::max(GetCaster()->GetExactDist2d(GetHitUnit()) * 0.5f, 1.0f);
        SetEffectValue(int32(6000 * distanceMultiplier));
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_omnotron_shadow_conductor::ChangeDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 91881 - Overcharge
class spell_omnotron_overcharge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_POWER_GENERATOR_NORMAL, SPELL_OVERCHARGED_POWER_GENERATOR, SPELL_GROW_STACKER });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Creature* target = GetHitCreature();
        if (!target)
            return;

        target->RemoveAurasDueToSpell(SPELL_POWER_GENERATOR_NORMAL);
        target->CastSpell(target, SPELL_OVERCHARGED_POWER_GENERATOR, true);
        target->CastSpell(target, SPELL_GROW_STACKER);

        // Arcane Blowback (91880) does not exist in 7.3.5: the overcharged generator just burns out
        target->m_Events.AddEventAtOffset([target]()
        {
            target->RemoveAllAuras();
            target->DespawnOrUnsummon(1s);
        }, 8s);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_omnotron_overcharge::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 91857 - Overcharged Power Generator
class spell_omnotron_overcharged_power_generator : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // The pulse grows with the generator
        PreventDefaultAction();
        Unit* target = GetTarget();
        target->CastSpell(nullptr, aurEff->GetSpellEffectInfo().TriggerSpell,
            CastSpellExtraArgs(aurEff).SetOriginalCaster(target->GetGUID()).AddSpellMod(SPELLVALUE_RADIUS_MOD, target->GetObjectScale()));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_omnotron_overcharged_power_generator::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 79504 - Flamethrower
class spell_omnotron_flamethrower : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Achieve-a-tron: the Flamethrower hits more than one player
        if (targets.size() < 2)
            return;

        if (InstanceScript* instance = GetCaster()->GetInstanceScript())
            if (!GetCaster()->GetMap()->GetWorldStateValue(WORLD_STATE_ID_FLAMETHROWER))
                instance->DoUpdateWorldState(WORLD_STATE_ID_FLAMETHROWER, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_omnotron_flamethrower::FilterTargets, EFFECT_0, TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
    }
};
}

void AddSC_boss_omnotron_defense_system()
{
    using namespace BlackwingDescent;
    using namespace BlackwingDescent::OmnotronDefenseSystem;
    RegisterBlackwingDescentCreatureAI(boss_omnotron_defense_system);
    RegisterBlackwingDescentCreatureAI(npc_omnotron_electron);
    RegisterBlackwingDescentCreatureAI(npc_omnotron_magmatron);
    RegisterBlackwingDescentCreatureAI(npc_omnotron_toxitron);
    RegisterBlackwingDescentCreatureAI(npc_omnotron_arcanotron);
    RegisterBlackwingDescentCreatureAI(npc_lord_victor_nefarius_omnotron);
    RegisterBlackwingDescentCreatureAI(npc_omnotron_poison_bomb);
    RegisterBlackwingDescentCreatureAI(npc_omnotron_ground_effect);
    RegisterSpellScript(spell_omnotron_poison_bomb);
    RegisterSpellScript(spell_omnotron_controller_recharge);
    RegisterSpellScript(spell_omnotron_recharging);
    RegisterSpellScript(spell_omnotron_activated);
    RegisterSpellScript(spell_omnotron_inactive);
    RegisterSpellScript(spell_omnotron_electrical_discharge_trigger);
    RegisterSpellScript(spell_omnotron_electrical_discharge);
    RegisterSpellScript(spell_omnotron_unstable_shield);
    RegisterSpellScript(spell_omnotron_acquiring_target);
    RegisterSpellScript(spell_omnotron_acquiring_target_periodic);
    RegisterSpellScript(spell_omnotron_barrier);
    RegisterSpellScript(spell_omnotron_shadow_infusion);
    RegisterSpellScript(spell_omnotron_shadow_conductor);
    RegisterSpellScript(spell_omnotron_overcharge);
    RegisterSpellScript(spell_omnotron_overcharged_power_generator);
    RegisterSpellScript(spell_omnotron_flamethrower);
}
