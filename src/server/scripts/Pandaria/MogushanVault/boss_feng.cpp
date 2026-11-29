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
#include "mogu_shan_vault.h"
#include "Containers.h"
#include "GameObject.h"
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
#include <algorithm>
#include <array>
#include <cmath>

enum FengSpells
{
    // Shared
    SPELL_SPIRIT_BOLT                   = 118530,
    SPELL_STRENGTH_OF_SPIRIT            = 116363,   // Heroic: cast at every phase change
    SPELL_DRAW_ESSENCE                  = 121631,
    SPELL_NULLIFICATION_BARRIER_PLAYERS = 115811,   // Override aura given by the Nullification Barrier gameobject
    SPELL_NULLIFICATION_BARRIER_IMMUNE  = 115856,   // Magic immunity, also worn by the encounter's adds

    // Feng's phase visuals
    SPELL_SPIRIT_OF_THE_FIST            = 115743,
    SPELL_SPIRIT_OF_THE_SPEAR           = 115740,
    SPELL_SPIRIT_OF_THE_STAFF           = 115742,
    SPELL_SPIRIT_OF_THE_SHIELD          = 115741,

    // Spirit of the Fist
    SPELL_LIGHTNING_LASH                = 131788,
    SPELL_LIGHTNING_FISTS               = 116157,
    SPELL_EPICENTER                     = 116018,
    SPELL_EPICENTER_DAMAGE              = 116040,

    // Spirit of the Spear
    SPELL_FLAMING_SPEAR                 = 116942,
    SPELL_WILDFIRE_SPARK                = 116784,
    SPELL_WILDFIRE_SPARK_MISSILE        = 116586,
    SPELL_WILDFIRE_SPARK_FIRE_AURA      = 116717,
    SPELL_ARCHIMONDES_FIRE              = 116787,
    SPELL_DRAW_FLAME                    = 116711,
    SPELL_WILDFIRE_INFUSION_STACK       = 116821,
    SPELL_WILDFIRE_INFUSION             = 116817,

    // Spirit of the Staff
    SPELL_ARCANE_SHOCK                  = 131790,
    SPELL_ARCANE_VELOCITY               = 116364,
    SPELL_ARCANE_VELOCITY_DAMAGE        = 116365,
    SPELL_ARCANE_RESONANCE              = 116417,

    // Spirit of the Shield (Heroic)
    SPELL_SHADOWBURN                    = 131792,
    SPELL_SIPHONING_SHIELD              = 118071,
    SPELL_CHAINS_OF_SHADOW              = 118783,

    // Shroud of Reversal
    SPELL_SHROUD_OF_REVERSAL            = 115911,   // Cast by the player holding the Shroud on an ally
    SPELL_SHROUD_OF_REVERSAL_OVERRIDE   = 115972,   // Override aura given by the Shroud of Reversal gameobject

    SPELL_REVERSAL_EPICENTER            = 118300,
    SPELL_REVERSAL_LIGHTNING_FISTS      = 118302,
    SPELL_REVERSAL_ARCANE_RESONANCE     = 118304,
    SPELL_REVERSAL_ARCANE_VELOCITY      = 118305,
    SPELL_REVERSAL_WILDFIRE_SPARK       = 118307,
    SPELL_REVERSAL_FLAMING_SPEAR        = 118308,
    SPELL_REVERSAL_SIPHONING_SHIELD     = 118471,
    SPELL_REVERSAL_SHADOWBURN           = 132296,
    SPELL_REVERSAL_LIGHTNING_LASH       = 132297,
    SPELL_REVERSAL_ARCANE_SHOCK         = 132298,

    // Phase controller visuals
    SPELL_PHASE_TRANSITION_FIST         = 105032,
    SPELL_PHASE_TRANSITION_SPEAR        = 118485,
    SPELL_PHASE_TRANSITION_STAFF        = 118486,
    SPELL_PHASE_TRANSITION_SHIELD       = 117303,

    // Lightning Charge
    SPELL_LIGHTNING_CHARGE              = 116374,
    SPELL_LIGHTNING_FISTS_VISUAL        = 116225,

    // Siphoning Shield
    SPELL_SUMMON_SIPHONING_SHIELD       = 117203,
    SPELL_SIPHONING_SHIELD_DISARM       = 121296,   // Removes the shield from Feng's arm while it is thrown
    SPELL_SIPHONING_SHIELD_DISPLAY      = 117763,
    SPELL_SIPHONING_SHIELD_VISUAL       = 117240,
    SPELL_SUMMON_SOUL_FRAGMENT          = 117717,
    SPELL_LIGHTNING_BEAM_CHANNEL        = 45537,

    // Soul Fragment
    SPELL_STOLEN_SOUL_VISUAL            = 32395
};

enum FengEvents
{
    EVENT_DOT_ATTACK            = 1,
    EVENT_RE_ATTACK,
    EVENT_SPIRIT_BOLTS,

    EVENT_LIGHTNING_FISTS,
    EVENT_EPICENTER,

    EVENT_WILDFIRE_SPARK,
    EVENT_DRAW_FLAME,

    EVENT_ARCANE_VELOCITY,
    EVENT_ARCANE_RESONANCE,

    EVENT_SIPHONING_SHIELD,
    EVENT_CHAINS_OF_SHADOW,

    // Siphoning Shield
    EVENT_SHIELD_CAST_SOULS,
    EVENT_SHIELD_CHECK_SOULS,
    EVENT_SHIELD_BACK,
    EVENT_SHIELD_DESTROY,
    EVENT_SHIELD_BARRIER,

    // Soul Fragment
    EVENT_SOUL_WALK,
    EVENT_SOUL_GROW,

    // Lightning Charge
    EVENT_CHARGE_CHECK_PLAYERS
};

enum FengPhases
{
    FENG_PHASE_NONE             = 0,
    FENG_PHASE_FIST             = 1,
    FENG_PHASE_SPEAR            = 2,
    FENG_PHASE_STAFF            = 3,
    FENG_PHASE_SHIELD           = 4
};

enum FengEquipment
{
    EQUIP_FENG_FISTS            = 82769,
    EQUIP_FENG_SPEAR            = 82770,
    EQUIP_FENG_STAFF            = 82771,
    EQUIP_FENG_AXE              = 61887,
    EQUIP_FENG_SHIELD           = 82767
};

enum FengMisc
{
    // Siphoning Shield / Soul Fragment actions (local to this file)
    ACTION_SOUL_HOME            = 100,
    ACTION_SOUL_REMOVE          = 101,

    // Feng's GetGUID id: the player chosen for Wildfire Spark / Arcane Resonance
    DATA_FENG_SPELL_TARGET      = 1,

    POINT_LIGHTNING_CHARGE_END  = 1,
    POINT_SOUL_REACHED_SHIELD   = 1,
    POINT_SPARK_REACHED_FENG    = 1,

    DISPLAY_INVISIBLE_SHIELD    = 11686     // First model of the Siphoning Shield creature_template (invisible trigger model)
};

// Point Feng walks to before siphoning each statue, in phase order
Position const FengPhasePositions[4] =
{
    { 4063.26f, 1320.50f, 466.30f, 5.5014f },   // Fist
    { 4021.17f, 1320.50f, 466.30f, 3.9306f },   // Spear
    { 4021.17f, 1362.80f, 466.30f, 2.0378f },   // Staff
    { 4063.26f, 1362.80f, 466.30f, 0.7772f }    // Shield
};

uint32 const FengStatues[4]          = { GOB_FIST_STATUE, GOB_SPEAR_STATUE, GOB_STAFF_STATUE, GOB_SHIELD_STATUE };
uint32 const FengControllerVisuals[4] = { SPELL_PHASE_TRANSITION_FIST, SPELL_PHASE_TRANSITION_SPEAR, SPELL_PHASE_TRANSITION_STAFF,
    SPELL_PHASE_TRANSITION_SHIELD };
uint32 const FengSpiritVisuals[4]    = { SPELL_SPIRIT_OF_THE_FIST, SPELL_SPIRIT_OF_THE_SPEAR, SPELL_SPIRIT_OF_THE_STAFF, SPELL_SPIRIT_OF_THE_SHIELD };

// Spell that hit a player protected by Shroud of Reversal -> reversal granted to the Shroud's caster
std::pair<uint32, uint32> const FengReversals[] =
{
    { SPELL_EPICENTER,              SPELL_REVERSAL_EPICENTER            },
    { SPELL_EPICENTER_DAMAGE,       SPELL_REVERSAL_EPICENTER            },
    { SPELL_LIGHTNING_FISTS,        SPELL_REVERSAL_LIGHTNING_FISTS      },
    { SPELL_LIGHTNING_CHARGE,       SPELL_REVERSAL_LIGHTNING_FISTS      },
    { SPELL_ARCANE_RESONANCE,       SPELL_REVERSAL_ARCANE_RESONANCE     },
    { SPELL_ARCANE_VELOCITY,        SPELL_REVERSAL_ARCANE_VELOCITY      },
    { SPELL_ARCANE_VELOCITY_DAMAGE, SPELL_REVERSAL_ARCANE_VELOCITY      },
    { SPELL_WILDFIRE_SPARK,         SPELL_REVERSAL_WILDFIRE_SPARK       },
    { SPELL_FLAMING_SPEAR,          SPELL_REVERSAL_FLAMING_SPEAR        },
    { SPELL_SHADOWBURN,             SPELL_REVERSAL_SHADOWBURN           },
    { SPELL_LIGHTNING_LASH,         SPELL_REVERSAL_LIGHTNING_LASH       },
    { SPELL_ARCANE_SHOCK,           SPELL_REVERSAL_ARCANE_SHOCK         },
    { SPELL_SIPHONING_SHIELD,       SPELL_REVERSAL_SIPHONING_SHIELD     }
};

Position const FengCenterPos = { 4041.979980f, 1341.859985f, 466.388000f, 3.140160f };

float const FengPlatformHalfSize = 37.0f;       // Feng evades when he leaves this square around his spawn point
float const FengAttackerMinX     = 4009.0f;     // Damage from attackers outside the platform is ignored
float const FengAttackerMaxX     = 4076.0f;

namespace
{
GameObject* GetInstanceGameObject(InstanceScript* instance, uint32 entry)
{
    return instance->instance->GetGameObject(instance->GetGuidData(entry));
}

Creature* GetInstanceCreature(InstanceScript* instance, uint32 entry)
{
    return instance->instance->GetCreature(instance->GetGuidData(entry));
}

// When a spell of Feng hits a player protected by Shroud of Reversal, the Shroud's caster may reverse it
void TryGrantReversal(Unit* target, uint32 spellId)
{
    Aura* shroud = target->GetAura(SPELL_SHROUD_OF_REVERSAL);
    if (!shroud)
        return;

    Unit* shroudCaster = shroud->GetCaster();
    if (!shroudCaster)
        return;

    auto itr = std::find_if(std::begin(FengReversals), std::end(FengReversals), [spellId](std::pair<uint32, uint32> const& reversal)
    {
        return reversal.first == spellId;
    });

    if (itr == std::end(FengReversals))
        return;

    // Only one reversal at a time
    for (std::pair<uint32, uint32> const& reversal : FengReversals)
        if (shroudCaster->HasAura(reversal.second))
            return;

    shroudCaster->CastSpell(shroudCaster, itr->second, true);
}
}

// 60009 - Feng the Accursed
struct boss_feng : public BossAI
{
    boss_feng(Creature* creature) : BossAI(creature, DATA_FENG), _waitingForPhase(false), _phase(FENG_PHASE_NONE), _nextPhasePct(95),
        _dotSpellId(0)
    {
        _availableStatues.fill(true);
    }

    void Reset() override
    {
        BossAI::Reset();
        ResetEncounter();
        me->SetReactState(REACT_PASSIVE);

        if (GameObject* inversion = GetInstanceGameObject(instance, GOB_INVERSION))
            inversion->Respawn();

        if (GameObject* cancel = GetInstanceGameObject(instance, GOB_CANCEL))
            cancel->Respawn();
    }

    void JustEngagedWith(Unit* who) override
    {
        if (!IsAttackerOnPlatform(who))
        {
            EnterEvadeMode(EvadeReason::Other);
            return;
        }

        BossAI::JustEngagedWith(who);
        if (instance->GetBossState(DATA_FENG) != IN_PROGRESS)
            return;

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        me->SetReactState(REACT_AGGRESSIVE);
        events.ScheduleEvent(EVENT_SPIRIT_BOLTS, 25s, 35s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        CleanupPlayers();

        if (GameObject* inversion = GetInstanceGameObject(instance, GOB_INVERSION))
            inversion->Delete();

        if (GameObject* cancel = GetInstanceGameObject(instance, GOB_CANCEL))
            cancel->Delete();

        // Lorewalker Cho waits at Feng's door during the fight
        if (Creature* lorewalkerCho = me->FindNearestCreature(NPC_LOREWALKER_CHO, 100.0f))
        {
            if (lorewalkerCho->IsAIEnabled() &&
                lorewalkerCho->GetPositionX() >= 3994.0f && lorewalkerCho->GetPositionX() <= 3996.0f &&
                lorewalkerCho->GetPositionY() >= 1339.0f && lorewalkerCho->GetPositionY() <= 1341.0f &&
                lorewalkerCho->GetPositionZ() >= 460.0f && lorewalkerCho->GetPositionZ() <= 463.0f)
            {
                lorewalkerCho->AI()->Talk(9);
                lorewalkerCho->AI()->DoAction(ACTION_CONTINUE_ESCORT);
            }
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || !_waitingForPhase)
            return;

        if (id >= FENG_PHASE_FIST && id <= FENG_PHASE_SHIELD)
            PrepareNewPhase(uint8(id));
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_SPARK:
                me->AddAura(SPELL_WILDFIRE_INFUSION_STACK, me);
                break;
            case ACTION_SCHEDULE_SHIELD:
                // The shield may come back after Feng already moved to another statue
                if (_phase == FENG_PHASE_SHIELD && !_waitingForPhase)
                    events.ScheduleEvent(EVENT_SIPHONING_SHIELD, 30s);
                break;
            default:
                break;
        }
    }

    ObjectGuid GetGUID(int32 id) const override
    {
        if (id == DATA_FENG_SPELL_TARGET)
            return _spellTargetGuid;

        return ObjectGuid::Empty;
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (Unit* unitTarget = target->ToUnit())
            TryGrantReversal(unitTarget, spellInfo->Id);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (attacker && (!IsAttackerOnPlatform(attacker) || attacker->GetEntry() == NPC_WILDFIRE_SPARK))
        {
            damage = 0;
            return;
        }

        if (!_nextPhasePct || _waitingForPhase || !me->HealthBelowPctDamaged(_nextPhasePct, damage))
            return;

        StartPhaseTransition();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_waitingForPhase)
        {
            // Passive while walking to the statue: only keeps the evade check of UpdateVictim
            UpdateVictim();
            return;
        }

        if (me->IsEngaged() && !IsOnPlatform(me))
        {
            EnterEvadeMode(EvadeReason::Boundary);
            return;
        }

        BossAI::UpdateAI(diff);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_DOT_ATTACK:
                if (_dotSpellId)
                    DoCastVictim(_dotSpellId);
                events.ScheduleEvent(EVENT_DOT_ATTACK, 12500ms);
                break;
            case EVENT_RE_ATTACK:
                me->SetReactState(REACT_AGGRESSIVE);
                if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat))
                    AttackStart(target);
                break;
            case EVENT_SPIRIT_BOLTS:
                DoCastSelf(SPELL_SPIRIT_BOLT, true);
                events.ScheduleEvent(EVENT_SPIRIT_BOLTS, 25s, 35s);
                break;
            // Spirit of the Fist
            case EVENT_LIGHTNING_FISTS:
                DoCastSelf(SPELL_LIGHTNING_FISTS);
                events.ScheduleEvent(EVENT_LIGHTNING_FISTS, 20s);
                break;
            case EVENT_EPICENTER:
                DoCastSelf(SPELL_EPICENTER);
                events.ScheduleEvent(EVENT_EPICENTER, 35s);
                break;
            // Spirit of the Spear
            case EVENT_WILDFIRE_SPARK:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                {
                    _spellTargetGuid = target->GetGUID();
                    DoCastSelf(SPELL_WILDFIRE_SPARK);
                }
                events.ScheduleEvent(EVENT_WILDFIRE_SPARK, 25s, 35s);
                break;
            case EVENT_DRAW_FLAME:
                DoCastSelf(SPELL_DRAW_FLAME);
                events.ScheduleEvent(EVENT_DRAW_FLAME, 60s);
                break;
            // Spirit of the Staff
            case EVENT_ARCANE_VELOCITY:
                DoCastSelf(SPELL_ARCANE_VELOCITY);
                events.ScheduleEvent(EVENT_ARCANE_VELOCITY, 15s);
                break;
            case EVENT_ARCANE_RESONANCE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 2, 0.0f, true))
                {
                    _spellTargetGuid = target->GetGUID();
                    DoCastSelf(SPELL_ARCANE_RESONANCE, true);
                }
                events.ScheduleEvent(EVENT_ARCANE_RESONANCE, 40s);
                break;
            // Spirit of the Shield
            case EVENT_SIPHONING_SHIELD:
                DoCastSelf(SPELL_SUMMON_SIPHONING_SHIELD, true);
                break;
            case EVENT_CHAINS_OF_SHADOW:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_CHAINS_OF_SHADOW, true);
                events.ScheduleEvent(EVENT_CHAINS_OF_SHADOW, 30s, 40s);
                break;
            default:
                break;
        }
    }

private:
    static bool IsOnPlatform(WorldObject const* object)
    {
        return std::abs(object->GetPositionX() - FengCenterPos.GetPositionX()) <= FengPlatformHalfSize
            && std::abs(object->GetPositionY() - FengCenterPos.GetPositionY()) <= FengPlatformHalfSize;
    }

    static bool IsAttackerOnPlatform(WorldObject const* attacker)
    {
        return attacker->GetPositionX() >= FengAttackerMinX && attacker->GetPositionX() <= FengAttackerMaxX;
    }

    void SetStatueActive(uint8 phase, bool active)
    {
        GameObject* statue = GetInstanceGameObject(instance, FengStatues[phase - 1]);
        if (!statue)
            return;

        if (active)
            statue->SetGoState(GO_STATE_ACTIVE);
        else if (GameObjectData const* data = statue->GetGameObjectData())
            statue->SetGoState(data->goState);
        else
            statue->SetGoState(GO_STATE_READY);
    }

    void CleanupPlayers()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FLAMING_SPEAR);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_NULLIFICATION_BARRIER_PLAYERS);

        // The reversals give the Shroud back when they expire: remove them first
        for (std::pair<uint32, uint32> const& reversal : FengReversals)
            instance->DoRemoveAurasDueToSpellOnPlayers(reversal.second);

        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHROUD_OF_REVERSAL_OVERRIDE);
    }

    void ResetEncounter()
    {
        for (uint32 visual : FengSpiritVisuals)
            me->RemoveAurasDueToSpell(visual);

        SetEquipmentSlots(false, EQUIP_UNEQUIP, EQUIP_UNEQUIP, EQUIP_NO_CHANGE);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, false);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, false);

        CleanupPlayers();

        for (uint8 phase = FENG_PHASE_FIST; phase <= FENG_PHASE_SHIELD; ++phase)
            SetStatueActive(phase, false);

        _waitingForPhase = false;
        _phase = FENG_PHASE_NONE;
        _nextPhasePct = 95;
        _dotSpellId = 0;
        _availableStatues.fill(true);
        _controllerGuid.Clear();
        _spellTargetGuid.Clear();
    }

    void StartPhaseTransition()
    {
        events.Reset();
        _waitingForPhase = true;

        me->InterruptNonMeleeSpells(true);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();

        uint8 newPhase = FENG_PHASE_NONE;
        if (!IsHeroic())
        {
            // Normal: the statues are siphoned in a fixed order
            newPhase = _phase + 1;
        }
        else
        {
            // Heroic: the closest statue not siphoned yet
            float bestDist = 0.0f;
            for (uint8 i = 0; i < 4; ++i)
            {
                if (!_availableStatues[i])
                    continue;

                float dist = me->GetDistance(FengPhasePositions[i]);
                if (newPhase == FENG_PHASE_NONE || dist < bestDist)
                {
                    bestDist = dist;
                    newPhase = i + 1;
                }
            }
        }

        if (newPhase < FENG_PHASE_FIST || newPhase > FENG_PHASE_SHIELD)
        {
            _waitingForPhase = false;
            _nextPhasePct = 0;
            me->SetReactState(REACT_AGGRESSIVE);
            return;
        }

        _availableStatues[newPhase - 1] = false;

        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(newPhase, FengPhasePositions[newPhase - 1]);

        if (TempSummon* controller = me->SummonCreature(NPC_PHASE_CONTROLER, FengPhasePositions[newPhase - 1], TEMPSUMMON_MANUAL_DESPAWN))
        {
            controller->SetReactState(REACT_PASSIVE);
            controller->AddAura(FengControllerVisuals[newPhase - 1], controller);
            _controllerGuid = controller->GetGUID();
        }

        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);

        uint32 reduction = IsHeroic() ? 25 : 32;
        _nextPhasePct = _nextPhasePct > reduction ? _nextPhasePct - reduction : 0;
    }

    void LeaveCurrentPhase()
    {
        switch (_phase)
        {
            case FENG_PHASE_SPEAR:
                summons.DespawnEntry(NPC_WILDFIRE_SPARK);
                me->RemoveAurasDueToSpell(SPELL_WILDFIRE_INFUSION_STACK);
                me->RemoveAurasDueToSpell(SPELL_WILDFIRE_INFUSION);
                break;
            case FENG_PHASE_SHIELD:
                if (Creature* shield = GetInstanceCreature(instance, NPC_SIPHONING_SHIELD))
                    if (shield->IsAIEnabled())
                        shield->AI()->DoAction(ACTION_SOUL_REMOVE);
                summons.DespawnEntry(NPC_SIPHONING_SHIELD);
                me->RemoveAurasDueToSpell(SPELL_SIPHONING_SHIELD_DISARM);
                me->RemoveAurasDueToSpell(SPELL_LIGHTNING_BEAM_CHANNEL);
                break;
            default:
                break;
        }

        if (_phase != FENG_PHASE_NONE)
            SetStatueActive(_phase, false);
    }

    void PrepareNewPhase(uint8 newPhase)
    {
        events.Reset();
        events.ScheduleEvent(EVENT_DOT_ATTACK, 15s);
        events.ScheduleEvent(EVENT_RE_ATTACK, 500ms);
        events.ScheduleEvent(EVENT_SPIRIT_BOLTS, 25s, 35s);

        me->GetMotionMaster()->Clear();

        if (IsHeroic())
            DoCastSelf(SPELL_STRENGTH_OF_SPIRIT);

        if (Creature* controller = ObjectAccessor::GetCreature(*me, _controllerGuid))
        {
            DoCast(controller, SPELL_DRAW_ESSENCE, true);
            controller->DespawnOrUnsummon(3s);
        }
        _controllerGuid.Clear();

        LeaveCurrentPhase();
        SetStatueActive(newPhase, true);

        for (uint32 visual : FengSpiritVisuals)
            me->RemoveAurasDueToSpell(visual);
        me->AddAura(FengSpiritVisuals[newPhase - 1], me);

        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, false);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, false);

        switch (newPhase)
        {
            case FENG_PHASE_FIST:
                _dotSpellId = SPELL_LIGHTNING_LASH;
                events.ScheduleEvent(EVENT_LIGHTNING_FISTS, 20s);
                events.ScheduleEvent(EVENT_EPICENTER, 35s);
                SetEquipmentSlots(false, EQUIP_FENG_FISTS, EQUIP_FENG_FISTS, EQUIP_NO_CHANGE);
                break;
            case FENG_PHASE_SPEAR:
                _dotSpellId = SPELL_FLAMING_SPEAR;
                events.ScheduleEvent(EVENT_WILDFIRE_SPARK, 30s);
                events.ScheduleEvent(EVENT_DRAW_FLAME, 40s);
                SetEquipmentSlots(false, EQUIP_FENG_SPEAR, EQUIP_UNEQUIP, EQUIP_NO_CHANGE);
                break;
            case FENG_PHASE_STAFF:
                _dotSpellId = SPELL_ARCANE_SHOCK;
                events.ScheduleEvent(EVENT_ARCANE_VELOCITY, 25s);
                events.ScheduleEvent(EVENT_ARCANE_RESONANCE, 40s);
                SetEquipmentSlots(false, EQUIP_FENG_STAFF, EQUIP_UNEQUIP, EQUIP_NO_CHANGE);
                break;
            case FENG_PHASE_SHIELD:
                _dotSpellId = SPELL_SHADOWBURN;
                events.ScheduleEvent(EVENT_SIPHONING_SHIELD, 5s);
                events.ScheduleEvent(EVENT_CHAINS_OF_SHADOW, 45s);
                SetEquipmentSlots(false, EQUIP_FENG_AXE, EQUIP_FENG_SHIELD, EQUIP_NO_CHANGE);
                break;
            default:
                break;
        }

        _waitingForPhase = false;
        _phase = newPhase;
    }

    bool _waitingForPhase;
    uint8 _phase;
    uint32 _nextPhasePct;
    uint32 _dotSpellId;
    std::array<bool, 4> _availableStatues;
    ObjectGuid _controllerGuid;
    ObjectGuid _spellTargetGuid;
};

// 60241 - Lightning Charge: runs 100 yards straight ahead, hitting every player it passes once
struct npc_feng_lightning_charge : public ScriptedAI
{
    npc_feng_lightning_charge(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _hitPlayers.clear();

        me->SetReactState(REACT_PASSIVE);
        me->AddAura(SPELL_NULLIFICATION_BARRIER_IMMUNE, me);
        me->AddAura(SPELL_LIGHTNING_FISTS_VISUAL, me);

        float x = me->GetPositionX() + 100.0f * std::cos(me->GetOrientation());
        float y = me->GetPositionY() + 100.0f * std::sin(me->GetOrientation());
        me->GetMotionMaster()->MoveCharge(x, y, me->GetPositionZ(), 24.0f, POINT_LIGHTNING_CHARGE_END);

        _events.ScheduleEvent(EVENT_CHARGE_CHECK_PLAYERS, 200ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_LIGHTNING_CHARGE_END)
            me->DespawnOrUnsummon();
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        if (Unit* unitTarget = target->ToUnit())
            TryGrantReversal(unitTarget, spellInfo->Id);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId != EVENT_CHARGE_CHECK_PLAYERS)
                continue;

            std::list<Player*> players;
            GetPlayerListInGrid(players, me, 5.0f);

            for (Player* player : players)
                if (_hitPlayers.insert(player->GetGUID()).second)
                    DoCast(player, SPELL_LIGHTNING_CHARGE, true);

            _events.Repeat(200ms);
        }
    }

private:
    EventMap _events;
    GuidSet _hitPlayers;
};

// 60438 - Wildfire Spark: wanders until Draw Flame pulls it into Feng's weapon
struct npc_feng_wildfire_spark : public ScriptedAI
{
    npc_feng_wildfire_spark(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _drawn(false) { }

    void Reset() override
    {
        _drawn = false;
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_WILDFIRE_SPARK_FIRE_AURA, true);
        DoCastSelf(SPELL_ARCHIMONDES_FIRE, true);
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveRandom(5.0f);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_DRAW_FLAME || _drawn)
            return;

        _drawn = true;
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(POINT_SPARK_REACHED_FENG, caster->GetPosition(), true, {}, 5.0f);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_SPARK_REACHED_FENG)
            return;

        if (Creature* feng = _instance->GetCreature(DATA_FENG))
            if (feng->IsAIEnabled())
                feng->AI()->DoAction(ACTION_SPARK);

        me->DespawnOrUnsummon(500ms);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (_instance->GetBossState(DATA_FENG) != IN_PROGRESS)
            me->DespawnOrUnsummon();
    }

private:
    InstanceScript* _instance;
    bool _drawn;
};

// 60627 - Siphoning Shield (heroic): steals Soul Fragments from players, heals Feng for each one that reaches it
struct npc_feng_siphoning_shield : public ScriptedAI
{
    npc_feng_siphoning_shield(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->SetDisplayId(DISPLAY_INVISIBLE_SHIELD);
    }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);

        if (Creature* feng = _instance->GetCreature(DATA_FENG))
            me->SetFacingToObject(feng);

        me->AddAura(SPELL_SIPHONING_SHIELD_DISPLAY, me);
        me->AddAura(SPELL_SIPHONING_SHIELD_VISUAL, me);
        me->AddAura(SPELL_NULLIFICATION_BARRIER_IMMUNE, me);

        _events.ScheduleEvent(EVENT_SHIELD_BARRIER, 6s);
        _events.ScheduleEvent(EVENT_SHIELD_CAST_SOULS, 2s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_SOUL_HOME:
                if (Creature* feng = _instance->GetCreature(DATA_FENG))
                    if (feng->IsAlive())
                        feng->ModifyHealth(int64(feng->CountPctFromMaxHealth(Is25ManRaid() ? 5 : 10)));
                break;
            case ACTION_SOUL_REMOVE:
            {
                std::list<Creature*> souls;
                GetCreatureListWithEntryInGrid(souls, me, NPC_SOUL_FRAGMENT, 200.0f);
                for (Creature* soul : souls)
                    soul->DespawnOrUnsummon(1s);
                break;
            }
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
                case EVENT_SHIELD_CAST_SOULS:
                {
                    std::list<Player*> players;
                    GetPlayerListInGrid(players, me, 150.0f);
                    players.remove_if([](Player const* player) { return player->IsGameMaster(); });
                    Trinity::Containers::RandomResize(players, Is25ManRaid() ? 10 : 5);

                    // The fragments are summoned by the players themselves
                    for (Player* player : players)
                        player->CastSpell(player, SPELL_SUMMON_SOUL_FRAGMENT, true);

                    _events.ScheduleEvent(EVENT_SHIELD_CHECK_SOULS, 10s);
                    break;
                }
                case EVENT_SHIELD_CHECK_SOULS:
                {
                    std::list<Creature*> souls;
                    GetCreatureListWithEntryInGrid(souls, me, NPC_SOUL_FRAGMENT, 200.0f);

                    if (souls.empty())
                    {
                        me->RemoveAurasDueToSpell(SPELL_SIPHONING_SHIELD_VISUAL);
                        _events.ScheduleEvent(EVENT_SHIELD_BACK, 2s);
                    }
                    else
                        _events.ScheduleEvent(EVENT_SHIELD_CHECK_SOULS, 1s);
                    break;
                }
                case EVENT_SHIELD_BACK:
                    if (Creature* feng = _instance->GetCreature(DATA_FENG))
                        DoCast(feng, SPELL_LIGHTNING_BEAM_CHANNEL, true);
                    _events.ScheduleEvent(EVENT_SHIELD_DESTROY, 200ms);
                    break;
                case EVENT_SHIELD_DESTROY:
                    me->RemoveAurasDueToSpell(SPELL_SIPHONING_SHIELD_DISPLAY);
                    if (Creature* feng = _instance->GetCreature(DATA_FENG))
                    {
                        // The shield is back on Feng's arm
                        feng->RemoveAurasDueToSpell(SPELL_SIPHONING_SHIELD_DISARM);
                        feng->RemoveAurasDueToSpell(SPELL_LIGHTNING_BEAM_CHANNEL);
                        if (feng->IsAIEnabled())
                            feng->AI()->DoAction(ACTION_SCHEDULE_SHIELD);
                    }
                    me->DespawnOrUnsummon();
                    return;
                case EVENT_SHIELD_BARRIER:
                    me->AddAura(SPELL_NULLIFICATION_BARRIER_IMMUNE, me);
                    _events.ScheduleEvent(EVENT_SHIELD_BARRIER, 6s);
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

// 60781 - Soul Fragment: a copy of its player that slowly walks to the Siphoning Shield
struct npc_feng_soul_fragment : public ScriptedAI
{
    npc_feng_soul_fragment(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _scale(0.1f) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->AddAura(SPELL_STOLEN_SOUL_VISUAL, me);

        if (TempSummon* summon = me->ToTempSummon())
            if (Unit* owner = summon->GetSummonerUnit())
                me->SetDisplayId(owner->GetDisplayId());

        _scale = 0.1f;
        me->SetObjectScale(_scale);

        if (Creature* shield = GetInstanceCreature(_instance, NPC_SIPHONING_SHIELD))
            shield->CastSpell(me, SPELL_LIGHTNING_BEAM_CHANNEL, true);

        me->AddAura(SPELL_NULLIFICATION_BARRIER_IMMUNE, me);
        _events.ScheduleEvent(EVENT_SOUL_WALK, 2s);
        _events.ScheduleEvent(EVENT_SOUL_GROW, 100ms);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_SOUL_REACHED_SHIELD)
            return;

        if (Creature* shield = GetInstanceCreature(_instance, NPC_SIPHONING_SHIELD))
            if (shield->IsAIEnabled())
                shield->AI()->DoAction(ACTION_SOUL_HOME);

        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SOUL_WALK:
                    if (Creature* shield = GetInstanceCreature(_instance, NPC_SIPHONING_SHIELD))
                    {
                        me->SetWalk(true);
                        me->GetMotionMaster()->MovePoint(POINT_SOUL_REACHED_SHIELD, shield->GetPosition());
                    }
                    break;
                case EVENT_SOUL_GROW:
                    if (_scale < 1.5f)
                    {
                        _scale += 0.1f;
                        me->SetObjectScale(_scale);
                        _events.ScheduleEvent(EVENT_SOUL_GROW, 100ms);
                    }
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    InstanceScript* _instance;
    float _scale;
};

// 116040 - Epicenter (damage): lower the farther the target is from Feng
class spell_feng_epicenter : public SpellScript
{
    PrepareSpellScript(spell_feng_epicenter);

    void HandleDamage()
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        float distance = GetCaster()->GetExactDist2d(target);
        SetHitDamage(int32(GetHitDamage() * std::max(0.0f, 1.0f - distance / 100.0f)));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_feng_epicenter::HandleDamage);
    }
};

// 116784 - Wildfire Spark, 116417 - Arcane Resonance
// Both reach every enemy around Feng in the client data; Feng puts them on a single player (picked in boss_feng).
class spell_feng_single_target : public SpellScript
{
    PrepareSpellScript(spell_feng_single_target);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (!_chosen)
        {
            ObjectGuid wanted;
            if (Creature* caster = GetCaster()->ToCreature())
                if (caster->IsAIEnabled())
                    wanted = caster->AI()->GetGUID(DATA_FENG_SPELL_TARGET);

            auto itr = std::find_if(targets.begin(), targets.end(), [&wanted](WorldObject const* target)
            {
                return target->GetGUID() == wanted;
            });

            if (itr != targets.end())
                _chosen = (*itr)->GetGUID();
            else
            {
                targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
                if (!targets.empty())
                    _chosen = Trinity::Containers::SelectRandomContainerElement(targets)->GetGUID();
            }
        }

        targets.remove_if([this](WorldObject const* target) { return target->GetGUID() != _chosen; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_feng_single_target::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }

    ObjectGuid _chosen;
};

// 116583 - Wildfire Spark (explosion, triggered on the marked player by 116784)
class spell_feng_wildfire_spark_explosion : public SpellScript
{
    PrepareSpellScript(spell_feng_wildfire_spark_explosion);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        // The player explodes, Feng owns the sparks
        Unit* player = GetCaster();
        Unit* feng = GetOriginalCaster();
        if (!feng)
            return;

        for (uint8 i = 0; i < 4; ++i)
        {
            Position pos(player->GetPositionX() + frand(-3.0f, 3.0f), player->GetPositionY() + frand(-3.0f, 3.0f), player->GetPositionZ());
            feng->CastSpell(pos, SPELL_WILDFIRE_SPARK_MISSILE, true);
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_feng_wildfire_spark_explosion::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 116821 - Wildfire Infusion (stacks)
class spell_feng_wildfire_infusion_stacks : public AuraScript
{
    PrepareAuraScript(spell_feng_wildfire_infusion_stacks);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WILDFIRE_INFUSION });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->AddAura(SPELL_WILDFIRE_INFUSION, GetTarget());
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_WILDFIRE_INFUSION);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_feng_wildfire_infusion_stacks::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_feng_wildfire_infusion_stacks::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 116816 - Wildfire Infusion (damage): each proc uses one stack
class spell_feng_wildfire_infusion : public SpellScript
{
    PrepareSpellScript(spell_feng_wildfire_infusion);

    void HandleAfterCast()
    {
        if (Aura* stacks = GetCaster()->GetAura(SPELL_WILDFIRE_INFUSION_STACK))
            stacks->ModStackAmount(-1);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_feng_wildfire_infusion::HandleAfterCast);
    }
};

// 116365 - Arcane Velocity (damage): slightly higher the farther the target is from Feng
class spell_feng_arcane_velocity : public SpellScript
{
    PrepareSpellScript(spell_feng_arcane_velocity);

    void HandleDamage()
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        // Up to +1/19.5 of the base damage at 60 yards, the same ratio as the reference's per-difficulty values
        float distance = std::min(GetCaster()->GetExactDist2d(target), 60.0f);
        int32 damage = GetHitDamage();
        SetHitDamage(damage + int32(damage / 19.5f * distance / 60.0f));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_feng_arcane_velocity::HandleDamage);
    }
};

// 116434 - Arcane Resonance (damage, cast by the resonating player): multiplied by the number of players hit
class spell_feng_arcane_resonance : public SpellScript
{
    PrepareSpellScript(spell_feng_arcane_resonance);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject const* target) { return target == caster || !target->IsPlayer(); });
        _targetCount = uint32(targets.size());
    }

    void HandleDamage()
    {
        SetHitDamage(GetHitDamage() * int32(_targetCount));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_feng_arcane_resonance::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnHit += SpellHitFn(spell_feng_arcane_resonance::HandleDamage);
    }

    uint32 _targetCount = 0;
};

// 118300, 118302, 118304, 118305, 118307, 118308, 118471, 132296, 132297, 132298 - Reversal: ...
// The reversal replaces the Shroud of Reversal button while it lasts, and gives it back when it expires during the fight
class spell_feng_reversal : public AuraScript
{
    PrepareAuraScript(spell_feng_reversal);

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_SHROUD_OF_REVERSAL_OVERRIDE);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (!target->IsAlive())
            return;

        InstanceScript* instance = target->GetInstanceScript();
        if (!instance || instance->GetBossState(DATA_FENG) != IN_PROGRESS)
            return;

        target->CastSpell(target, SPELL_SHROUD_OF_REVERSAL_OVERRIDE, true);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_feng_reversal::OnApply, EFFECT_0, SPELL_AURA_OVERRIDE_SPELLS, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_feng_reversal::OnRemove, EFFECT_0, SPELL_AURA_OVERRIDE_SPELLS, AURA_EFFECT_HANDLE_REAL);
    }
};

// 118530 - Spirit Bolt: 3 players, 8 in 25-player raids
class spell_feng_spirit_bolt : public SpellScript
{
    PrepareSpellScript(spell_feng_spirit_bolt);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });
        Trinity::Containers::RandomResize(targets, GetCaster()->GetMap()->Is25ManRaid() ? 8 : 3);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_feng_spirit_bolt::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 115817 - Nullification Barrier (player ability): also dispels the Soul Fragments of the Siphoning Shield
class spell_feng_nullification_barrier : public SpellScript
{
    PrepareSpellScript(spell_feng_nullification_barrier);

    void HandleAfterCast()
    {
        if (Creature* shield = GetCaster()->FindNearestCreature(NPC_SIPHONING_SHIELD, 200.0f))
            if (shield->IsAIEnabled())
                shield->AI()->DoAction(ACTION_SOUL_REMOVE);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_feng_nullification_barrier::HandleAfterCast);
    }
};

void AddSC_boss_feng()
{
    RegisterMogushanVaultCreatureAI(boss_feng);
    RegisterMogushanVaultCreatureAI(npc_feng_lightning_charge);
    RegisterMogushanVaultCreatureAI(npc_feng_wildfire_spark);
    RegisterMogushanVaultCreatureAI(npc_feng_siphoning_shield);
    RegisterMogushanVaultCreatureAI(npc_feng_soul_fragment);
    RegisterSpellScript(spell_feng_epicenter);
    RegisterSpellScript(spell_feng_single_target);
    RegisterSpellScript(spell_feng_wildfire_spark_explosion);
    RegisterSpellScript(spell_feng_wildfire_infusion_stacks);
    RegisterSpellScript(spell_feng_wildfire_infusion);
    RegisterSpellScript(spell_feng_arcane_velocity);
    RegisterSpellScript(spell_feng_arcane_resonance);
    RegisterSpellScript(spell_feng_reversal);
    RegisterSpellScript(spell_feng_spirit_bolt);
    RegisterSpellScript(spell_feng_nullification_barrier);
}
