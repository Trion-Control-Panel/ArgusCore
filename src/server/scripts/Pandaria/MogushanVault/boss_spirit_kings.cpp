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
#include "CreatureTextMgr.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <array>

enum SpiritKingsSpells
{
    // Qiang
    SPELL_FLANKING_ORDERS       = 117910, // also while vanquished
    SPELL_MASSIVE_ATTACKS       = 117921,
    SPELL_ANNIHILATE            = 117948,
    SPELL_IMPERVIOUS_SHIELD     = 117961, // heroic

    // Subetai
    SPELL_PILLAGE_CHARGE        = 118047, // also while vanquished; the charge itself triggers Pillage (118049) on arrival
    SPELL_VOLLEY_VISUAL         = 118100,
    SPELL_VOLLEY_1              = 118094,
    SPELL_VOLLEY_2              = 118105,
    SPELL_VOLLEY_3              = 118106,
    SPELL_RAIN_OF_ARROWS        = 118122,
    SPELL_PINNED_DOWN           = 118145,
    SPELL_PINNED_DOWN_DOT       = 118135,
    SPELL_PINNING_ARROW_VISUAL  = 118141,
    SPELL_SLEIGHT_OF_HAND       = 118162, // heroic

    // Zian
    SPELL_UNDYING_SHADOWS       = 117506, // also while vanquished
    SPELL_FIXATE                = 118303,
    SPELL_UNDYING_SHADOW_DOT    = 117514,
    SPELL_COALESCING_SHADOW_DOT = 117539,
    SPELL_SHADOW_BLAST          = 117628,
    SPELL_CHARGED_SHADOWS       = 117685,
    SPELL_SHIELD_OF_DARKNESS    = 117697, // heroic

    // Meng
    SPELL_MADDENING_SHOUT       = 117708, // also while vanquished
    SPELL_CRAZED                = 117737,
    SPELL_COWARDICE             = 117756,
    SPELL_COWARDICE_DOT         = 117829,
    SPELL_CRAZY_THOUGHT         = 117833,
    SPELL_DELIRIOUS             = 117837, // heroic

    // Shared
    SPELL_INACTIVE              = 118205,
    SPELL_INACTIVE_STUN         = 118319,
    SPELL_ACTIVATION_VISUAL     = 118212,
    SPELL_SPIRIT_KINGS_BONUS    = 132191,

    // Flanking Mogu
    SPELL_GHOST_VISUAL          = 117904,
    SPELL_TRIGGER_ATTACK        = 117917
};

enum SpiritKingsEvents
{
    // Qiang
    EVENT_FLANKING_MOGU         = 1,
    EVENT_MASSIVE_ATTACK,
    EVENT_ANNIHILATE,
    EVENT_IMPERVIOUS_SHIELD,

    // Subetai
    EVENT_PILLAGE,
    EVENT_VOLLEY_1,
    EVENT_VOLLEY_2,
    EVENT_VOLLEY_3,
    EVENT_RAIN_OF_ARROWS,
    EVENT_SLEIGHT_OF_HAND,

    // Zian
    EVENT_UNDYING_SHADOWS,
    EVENT_SHADOW_BLAST,
    EVENT_CHARGED_SHADOWS,
    EVENT_SHIELD_OF_DARKNESS,

    // Meng
    EVENT_MADDENING_SHOUT,
    EVENT_CRAZED,
    EVENT_CRAZY_THOUGHT,
    EVENT_DELIRIOUS,

    // Controller
    EVENT_FINISH_ENCOUNTER
};

enum QiangTexts
{
    QIANG_AGGRO                 = 0,
    QIANG_DEATH                 = 1,
    QIANG_INTRO                 = 2,
    QIANG_SLAY                  = 3,
    QIANG_SPELL                 = 4
};

enum SubetaiTexts
{
    SUBETAI_AGGRO               = 0,
    SUBETAI_DEATH               = 1,
    SUBETAI_INTRO               = 2,
    SUBETAI_SLAY                = 3,
    SUBETAI_SPELL               = 4
};

enum ZianTexts
{
    ZIAN_AGGRO                  = 0,
    ZIAN_DEATH                  = 1,
    ZIAN_INTRO                  = 2,
    ZIAN_SLAY                   = 3,
    ZIAN_SPELL                  = 4
};

enum MengTexts
{
    MENG_AGGRO                  = 0,
    MENG_DEATH_CRAZED           = 1,
    MENG_DEATH_COWARDICE        = 2,
    MENG_INTRO                  = 3,
    MENG_SLAY                   = 4,
    MENG_SPELL                  = 5
};

enum SpiritKingsMisc
{
    POINT_FLANKING_CHARGE       = 1,
    MAX_UNDYING_SHADOWS         = 3,
    MENG_MAX_MADNESS            = 100   // Meng's personality bar, shown as his energy
};

constexpr uint32 FLANKING_MOGU_COUNT = 48;
constexpr uint32 FLANKING_MOGU_PER_ORDER = 6;
constexpr float FLANKING_MOGU_CHARGE_DIST = 100.0f;
constexpr float PRE_EVENT_SEARCH_RANGE = 200.0f;

// The ring of ghostly Flanking Mogu around the Spirit Kings' room
std::array<Position, FLANKING_MOGU_COUNT> const FlankingMoguPos =
{ {
    { 4195.25f, 1590.85f, 438.841f, 0.12350f },
    { 4194.99f, 1586.06f, 438.841f, 0.26639f },
    { 4193.99f, 1581.04f, 438.840f, 0.39482f },
    { 4195.19f, 1576.21f, 438.840f, 0.52845f },
    { 4196.93f, 1571.99f, 438.839f, 0.64866f },
    { 4200.06f, 1568.31f, 438.839f, 0.77664f },
    { 4203.17f, 1564.49f, 438.837f, 0.90416f },
    { 4206.52f, 1561.59f, 438.837f, 1.01808f },
    { 4209.94f, 1558.79f, 438.836f, 1.12821f },
    { 4213.91f, 1556.73f, 438.837f, 1.23942f },
    { 4217.99f, 1556.02f, 438.839f, 1.34239f },
    { 4222.20f, 1555.52f, 438.839f, 1.44913f },
    { 4226.90f, 1555.01f, 438.839f, 1.56812f },
    { 4231.69f, 1555.00f, 438.839f, 1.68814f },
    { 4236.49f, 1556.31f, 438.838f, 1.81247f },
    { 4241.28f, 1558.22f, 438.837f, 1.94289f },
    { 4245.75f, 1561.11f, 438.837f, 2.07869f },
    { 4250.17f, 1563.56f, 438.837f, 2.20908f },
    { 4253.08f, 1568.12f, 438.839f, 2.34491f },
    { 4255.07f, 1573.32f, 438.840f, 2.48865f },
    { 4257.26f, 1579.05f, 438.840f, 2.66189f },
    { 4257.36f, 1584.80f, 438.841f, 2.82356f },
    { 4258.93f, 1591.29f, 438.841f, 3.03247f },
    { 4259.81f, 1597.36f, 438.841f, 3.21968f },
    { 4265.56f, 1603.04f, 438.842f, 3.35247f },
    { 4264.61f, 1608.74f, 438.843f, 3.49683f },
    { 4263.33f, 1613.64f, 438.841f, 3.62029f },
    { 4260.61f, 1618.46f, 438.842f, 3.75534f },
    { 4257.08f, 1622.41f, 438.845f, 3.88442f },
    { 4253.70f, 1625.77f, 438.845f, 4.00111f },
    { 4250.06f, 1629.08f, 438.844f, 4.12039f },
    { 4245.74f, 1631.66f, 438.843f, 4.24225f },
    { 4241.14f, 1634.23f, 438.846f, 4.36825f },
    { 4236.42f, 1635.51f, 438.847f, 4.48507f },
    { 4231.43f, 1635.73f, 438.849f, 4.60476f },
    { 4226.52f, 1635.65f, 438.851f, 4.72422f },
    { 4221.75f, 1635.25f, 438.851f, 4.84165f },
    { 4217.01f, 1633.81f, 438.853f, 4.96304f },
    { 4211.88f, 1632.07f, 438.853f, 5.09767f },
    { 4207.12f, 1629.80f, 438.851f, 5.22899f },
    { 4202.68f, 1626.57f, 438.851f, 5.36565f },
    { 4198.73f, 1623.16f, 438.850f, 5.49605f },
    { 4195.37f, 1619.05f, 438.849f, 5.62901f },
    { 4192.82f, 1614.57f, 438.849f, 5.75861f },
    { 4190.84f, 1609.64f, 438.847f, 5.89364f },
    { 4190.58f, 1604.28f, 438.850f, 6.02825f },
    { 4192.61f, 1600.68f, 438.844f, 6.11362f },
    { 4195.38f, 1595.63f, 438.841f, 6.25653f }
} };

std::array<uint32, 3> const VolleySpells = { SPELL_VOLLEY_1, SPELL_VOLLEY_2, SPELL_VOLLEY_3 };

// Qiang always comes first; Heroic keeps this order, Normal shuffles the other three
std::array<uint32, 4> const SpiritKingsOrder = { NPC_QIANG, NPC_SUBETAI, NPC_ZIAN, NPC_MENG };

// 60984 - Controller
struct boss_spirit_kings_controller : public BossAI
{
    boss_spirit_kings_controller(Creature* creature) : BossAI(creature, DATA_SPIRIT_KINGS), _order(SpiritKingsOrder),
        _fightInProgress(false), _finishing(false), _activatedCount(0), _vanquishedCount(0), _pendingActivations(0), _introsSaid(0)
    {
        if (!IsHeroic())
            Trinity::Containers::RandomShuffle(_order.begin() + 1, _order.end());
    }

    void Reset() override
    {
        _Reset();

        _fightInProgress = false;
        _finishing = false;
        _activatedCount = 0;
        _vanquishedCount = 0;
        _pendingActivations = 0;
        _introsSaid = 0;
        _flankingGuids.fill(ObjectGuid::Empty);

        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ENTER_COMBAT: // sent by the instance when the encounter goes IN_PROGRESS (Qiang was pulled)
            {
                if (_fightInProgress)
                    break;

                _fightInProgress = true;
                _activatedCount = 1;
                _vanquishedCount = 0;
                _pendingActivations = 0;
                _introsSaid = 0;

                for (uint32 i = 0; i < FLANKING_MOGU_COUNT; ++i)
                    SpawnFlankingMogu(i);

                if (Creature* incoming = GetKing(_order[1]))
                    me->AddAura(SPELL_ACTIVATION_VISUAL, incoming);
                break;
            }
            case ACTION_FLANKING_MOGU:
                LaunchFlankingMogu();
                break;
            case ACTION_ACTIVATE_SPIRIT: // Heroic: a king reached 30%, the next one joins the fight
                if (!_fightInProgress || _activatedCount >= 4)
                    break;

                // At most two kings fight at once: if two already do, the next one waits for a vanquish
                if (_activatedCount == _vanquishedCount + 1)
                    ActivateNextSpirit();
                else
                    ++_pendingActivations;
                break;
            case ACTION_SPIRIT_KILLED:
            {
                if (!_fightInProgress || _finishing)
                    break;

                ++_vanquishedCount;
                if (_vanquishedCount >= 4)
                {
                    // Deferred: this is reached from the last king's DamageTaken, which must not kill him itself
                    _finishing = true;
                    events.ScheduleEvent(EVENT_FINISH_ENCOUNTER, 500ms);
                }
                else if (_activatedCount <= _vanquishedCount)
                    ActivateNextSpirit();
                else if (_pendingActivations && _activatedCount == _vanquishedCount + 1)
                {
                    --_pendingActivations;
                    ActivateNextSpirit();
                }
                break;
            }
            case ACTION_SAY_INTRO_FOR_NEXT_SPIRIT_IF_ANY:
            {
                if (!_fightInProgress || _vanquishedCount + 1 >= 4)
                    break;

                uint8 const nextIndex = _vanquishedCount + 1;
                if (_introsSaid & (1 << nextIndex))
                    break;

                _introsSaid |= (1 << nextIndex);
                if (Creature* incoming = GetKing(_order[nextIndex]))
                    if (incoming->IsAIEnabled())
                        incoming->AI()->DoAction(ACTION_SAY_INTRO_FOR_NEXT_SPIRIT_IF_ANY);
                break;
            }
            case ACTION_REACH_HOME: // a king evaded: the raid wiped
                ResetEncounter();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
            if (eventId == EVENT_FINISH_ENCOUNTER)
                FinishEncounter();
    }

private:
    Creature* GetKing(uint32 entry) const
    {
        return ObjectAccessor::GetCreature(*me, instance->GetGuidData(entry));
    }

    void SpawnFlankingMogu(uint32 slot)
    {
        if (slot >= FLANKING_MOGU_COUNT)
            return;

        if (Creature* mogu = me->SummonCreature(NPC_FLANKING_MOGU, FlankingMoguPos[slot]))
        {
            _flankingGuids[slot] = mogu->GetGUID();
            mogu->SetReactState(REACT_PASSIVE);
            mogu->AddAura(SPELL_GHOST_VISUAL, mogu);
        }
    }

    // Six neighbouring ghosts of the ring become solid and charge straight across the room
    void LaunchFlankingMogu()
    {
        if (!_fightInProgress)
            return;

        uint32 const first = urand(0, FLANKING_MOGU_COUNT - 1);
        float const orientation = FlankingMoguPos[(first + FLANKING_MOGU_PER_ORDER / 2) % FLANKING_MOGU_COUNT].GetOrientation();

        for (uint32 i = 0; i < FLANKING_MOGU_PER_ORDER; ++i)
        {
            uint32 const slot = (first + i) % FLANKING_MOGU_COUNT;
            Creature* mogu = ObjectAccessor::GetCreature(*me, _flankingGuids[slot]);
            if (!mogu)
                continue;

            mogu->RemoveAurasDueToSpell(SPELL_GHOST_VISUAL);
            mogu->AddAura(SPELL_TRIGGER_ATTACK, mogu);

            Position dest = mogu->GetPosition();
            dest.m_positionX += FLANKING_MOGU_CHARGE_DIST * std::cos(orientation);
            dest.m_positionY += FLANKING_MOGU_CHARGE_DIST * std::sin(orientation);
            mogu->GetMotionMaster()->MovePoint(POINT_FLANKING_CHARGE, dest, false);
            mogu->DespawnOrUnsummon(15s);

            // A new ghost takes the charging one's place in the ring
            SpawnFlankingMogu(slot);
        }
    }

    void ActivateNextSpirit()
    {
        if (_activatedCount >= 4)
            return;

        if (Creature* spirit = GetKing(_order[_activatedCount]))
            if (spirit->IsAIEnabled())
                spirit->AI()->DoAction(ACTION_ENTER_COMBAT);

        ++_activatedCount;

        if (_activatedCount < 4)
            if (Creature* incoming = GetKing(_order[_activatedCount]))
                me->AddAura(SPELL_ACTIVATION_VISUAL, incoming);
    }

    void CleanupPlayers()
    {
        // Removing Maddening Shout also restores the players' faction (SPELL_AURA_MOD_FACTION)
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MADDENING_SHOUT);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PINNED_DOWN);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_PINNED_DOWN_DOT);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FIXATE);
    }

    void FinishEncounter()
    {
        _fightInProgress = false;

        instance->SetBossState(DATA_SPIRIT_KINGS, DONE);
        CleanupPlayers();

        for (uint32 entry : _order)
        {
            Creature* spirit = GetKing(entry);
            if (!spirit || !spirit->IsAlive())
                continue;

            spirit->LowerPlayerDamageReq(spirit->GetMaxHealth());
            spirit->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            spirit->SetUninteractible(false);
            spirit->RemoveAurasDueToSpell(SPELL_INACTIVE);

            Unit* killer = spirit->IsAIEnabled() ? spirit->AI()->SelectTarget(SelectTargetMethod::MaxThreat) : nullptr;
            Unit::Kill(killer ? killer : me, spirit);
        }

        me->GetMap()->DoOnPlayers([this](Player* player)
        {
            me->CastSpell(player, SPELL_SPIRIT_KINGS_BONUS, true);
        });

        summons.DespawnAll();

        if (Creature* cho = GetClosestCreatureWithEntry(me, NPC_LOREWALKER_CHO, 200.0f))
        {
            if (cho->IsAIEnabled())
            {
                cho->AI()->DoAction(ACTION_CONTINUE_ESCORT);
                cho->AI()->DoAction(ACTION_RUN);
            }
        }
    }

    void ResetEncounter()
    {
        if (!_fightInProgress || _finishing)
            return;

        // Cleared first: the kings evaded below report back here
        _fightInProgress = false;

        instance->SetBossState(DATA_SPIRIT_KINGS, FAIL);
        CleanupPlayers();

        for (uint32 entry : SpiritKingsOrder)
        {
            Creature* spirit = GetKing(entry);
            if (!spirit || !spirit->IsAlive())
                continue;

            spirit->RemoveAurasDueToSpell(SPELL_ACTIVATION_VISUAL);
            if (spirit->IsAIEnabled() && spirit->IsEngaged())
                spirit->AI()->EnterEvadeMode(EvadeReason::Other);
        }

        Reset();
    }

    std::array<uint32, 4> _order;
    std::array<ObjectGuid, FLANKING_MOGU_COUNT> _flankingGuids;
    bool _fightInProgress;
    bool _finishing;
    uint8 _activatedCount;
    uint8 _vanquishedCount;
    uint8 _pendingActivations;
    uint8 _introsSaid;
};

// 60701 - Zian of the Endless Shadow
// 60708 - Meng the Demented
// 60709 - Qiang the Merciless
// 60710 - Subetai the Swift
struct boss_spirit_kings : public ScriptedAI
{
    boss_spirit_kings(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _summons(creature),
        _vanquished(false), _lowLife(false), _qiangIntroDone(false), _shadowCount(0), _preEventTimer(0), _madnessTimer(0) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();

        _vanquished = false;
        _lowLife = false;
        _shadowCount = 0;
        _preEventTimer = 1000;
        _madnessTimer = 500;

        me->SetReactState(REACT_AGGRESSIVE);
        me->SetCanMelee(true);

        if (me->GetEntry() == NPC_MENG)
            ResetMeng();

        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        if (me->GetEntry() == NPC_QIANG)
            Activate();
        else if (!me->IsInEvadeMode()) // an evading king goes inactive once he is home
            SetInactive();
    }

    void JustReachedHome() override
    {
        if (me->GetEntry() != NPC_QIANG)
            SetInactive();
    }

    void JustEngagedWith(Unit* who) override
    {
        if (me->GetEntry() == NPC_QIANG)
        {
            // Qiang cannot be fought before Gara'jal is dead or while Lorewalker Cho's pre-event is still running
            if (!_instance->CheckRequiredBosses(DATA_SPIRIT_KINGS, who->ToPlayer()) || IsPreEventRunning())
            {
                EnterEvadeMode(EvadeReason::SequenceBreak);
                return;
            }

            _instance->SetBossState(DATA_SPIRIT_KINGS, IN_PROGRESS);
        }

        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        me->RemoveAurasDueToSpell(SPELL_ACTIVATION_VISUAL);

        switch (me->GetEntry())
        {
            case NPC_QIANG:
                TalkIfAny(QIANG_AGGRO);
                _events.ScheduleEvent(EVENT_FLANKING_MOGU, 40s);
                _events.ScheduleEvent(EVENT_MASSIVE_ATTACK, 3500ms);
                _events.ScheduleEvent(EVENT_ANNIHILATE, 15s, 20s);
                if (IsHeroic())
                    _events.ScheduleEvent(EVENT_IMPERVIOUS_SHIELD, 50s);
                break;
            case NPC_SUBETAI:
                TalkIfAny(SUBETAI_AGGRO);
                _events.ScheduleEvent(EVENT_PILLAGE, 30s);
                _events.ScheduleEvent(EVENT_VOLLEY_1, 15s, 20s);
                _events.ScheduleEvent(EVENT_RAIN_OF_ARROWS, 45s);
                if (IsHeroic())
                    _events.ScheduleEvent(EVENT_SLEIGHT_OF_HAND, 50s);
                break;
            case NPC_ZIAN:
                TalkIfAny(ZIAN_AGGRO);
                _events.ScheduleEvent(EVENT_UNDYING_SHADOWS, 30s);
                _events.ScheduleEvent(EVENT_SHADOW_BLAST, 15s);
                _events.ScheduleEvent(EVENT_CHARGED_SHADOWS, 10s);
                if (IsHeroic())
                    _events.ScheduleEvent(EVENT_SHIELD_OF_DARKNESS, 50s);
                break;
            case NPC_MENG:
                TalkIfAny(MENG_AGGRO);
                ResetMeng();
                _events.ScheduleEvent(EVENT_MADDENING_SHOUT, 21s);
                _events.ScheduleEvent(EVENT_CRAZED, 1s);
                _events.ScheduleEvent(EVENT_CRAZY_THOUGHT, 10s);
                if (IsHeroic())
                    _events.ScheduleEvent(EVENT_DELIRIOUS, 50s);
                break;
            default:
                break;
        }
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        ScriptedAI::EnterEvadeMode(why);

        // A king leaving combat means the raid wiped: the controller resets the whole encounter
        if (Creature* controller = GetController())
            if (controller->IsAIEnabled())
                controller->AI()->DoAction(ACTION_REACH_HOME);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ENTER_COMBAT: // activated by the controller
                Activate();
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
                break;
            case ACTION_SAY_INTRO_FOR_NEXT_SPIRIT_IF_ANY:
                switch (me->GetEntry())
                {
                    case NPC_SUBETAI:
                        TalkIfAny(SUBETAI_INTRO);
                        break;
                    case NPC_ZIAN:
                        TalkIfAny(ZIAN_INTRO);
                        break;
                    case NPC_MENG:
                        TalkIfAny(MENG_INTRO);
                        break;
                    default:
                        break;
                }
                break;
            default:
                break;
        }
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        if (summon->GetEntry() == NPC_UNDYING_SHADOW)
            ++_shadowCount;
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);

        if (summon->GetEntry() == NPC_UNDYING_SHADOW && _shadowCount)
            --_shadowCount;
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_vanquished)
        {
            damage = 0;
            return;
        }

        if (IsHeroic() && !_lowLife && me->HealthBelowPctDamaged(30, damage))
        {
            _lowLife = true;
            if (Creature* controller = GetController())
                if (controller->IsAIEnabled())
                    controller->AI()->DoAction(ACTION_ACTIVATE_SPIRIT);
        }

        if (me->HealthBelowPctDamaged(5, damage))
        {
            damage = 0;
            Vanquish();
            return;
        }

        if (me->HealthBelowPctDamaged(10, damage))
            if (Creature* controller = GetController())
                if (controller->IsAIEnabled())
                    controller->AI()->DoAction(ACTION_SAY_INTRO_FOR_NEXT_SPIRIT_IF_ANY);

        // Cowardice: part of the damage Meng takes is reflected onto the attacker over 5 sec, scaling with his madness
        if (attacker && attacker != me && damage && me->HasAura(SPELL_COWARDICE))
        {
            int32 total = CalculatePct(int32(damage), me->GetPower(POWER_ENERGY));
            if (AuraEffect const* dot = attacker->GetAuraEffect(SPELL_COWARDICE_DOT, EFFECT_0, me->GetGUID()))
                total += dot->GetAmount() * int32(dot->GetRemainingTicks());

            if (int32 perTick = total / 5)
                me->CastSpell(attacker, SPELL_COWARDICE_DOT, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(perTick));
        }
    }

    void KilledUnit(Unit* victim) override
    {
        if (!victim->IsPlayer())
            return;

        switch (me->GetEntry())
        {
            case NPC_QIANG:
                TalkIfAny(QIANG_SLAY);
                break;
            case NPC_SUBETAI:
                TalkIfAny(SUBETAI_SLAY);
                break;
            case NPC_ZIAN:
                TalkIfAny(ZIAN_SLAY);
                break;
            case NPC_MENG:
                TalkIfAny(MENG_SLAY);
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        _summons.DespawnAll();
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsEngaged())
        {
            if (me->GetEntry() == NPC_QIANG)
            {
                if (_preEventTimer <= diff)
                {
                    _preEventTimer = 1000;
                    UpdatePreEventState();
                }
                else
                    _preEventTimer -= diff;
            }
            return;
        }

        if (!UpdateVictim())
            return;

        if (me->GetEntry() == NPC_MENG && !_vanquished)
        {
            if (_madnessTimer <= diff)
            {
                _madnessTimer = 500;
                UpdateMadness();
            }
            else
                _madnessTimer -= diff;
        }

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            ExecuteEvent(eventId);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void TalkIfAny(uint8 group)
    {
        if (sCreatureTextMgr->TextExist(me->GetEntry(), group))
            Talk(group);
    }

    Creature* GetController() const
    {
        return ObjectAccessor::GetCreature(*me, _instance->GetGuidData(NPC_SPIRIT_GUID_CONTROLER));
    }

    // The intro versions of the kings fought during Lorewalker Cho's pre-event; Meng is the last one to fall
    bool IsPreEventRunning()
    {
        return GetClosestCreatureWithEntry(me, MOB_MENG, PRE_EVENT_SEARCH_RANGE) != nullptr;
    }

    // Qiang stays unattackable while the pre-event runs, and greets the raid once it is over
    void UpdatePreEventState()
    {
        if (_instance->GetBossState(DATA_SPIRIT_KINGS) == DONE)
            return;

        if (IsPreEventRunning())
        {
            if (!me->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE))
            {
                me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                me->SetReactState(REACT_PASSIVE);
            }
            return;
        }

        if (me->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE))
        {
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetReactState(REACT_AGGRESSIVE);
        }

        if (!_qiangIntroDone && me->SelectNearestPlayer(50.0f))
        {
            _qiangIntroDone = true;
            TalkIfAny(QIANG_INTRO);
        }
    }

    void SetInactive()
    {
        DoCastSelf(SPELL_INACTIVE, true);
        DoCastSelf(SPELL_INACTIVE_STUN, true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    void Activate()
    {
        me->RemoveAurasDueToSpell(SPELL_INACTIVE);
        me->RemoveAurasDueToSpell(SPELL_INACTIVE_STUN);
        me->RemoveAurasDueToSpell(SPELL_ACTIVATION_VISUAL);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->RemoveUnitFlag(UNIT_FLAG_STUNNED);
        me->SetUninteractible(false);
        me->SetFaction(FACTION_MONSTER);
    }

    void ResetMeng()
    {
        me->RemoveAurasDueToSpell(SPELL_CRAZED);
        me->RemoveAurasDueToSpell(SPELL_COWARDICE);
        me->GetMotionMaster()->Remove(FLEEING_MOTION_TYPE);
        RestoreSpeed();

        // The bar only moves through Crazed/Cowardice ticks and Crazy Thought, never through regeneration
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, MENG_MAX_MADNESS);
        me->SetPower(POWER_ENERGY, 0);
    }

    void RestoreSpeed()
    {
        me->SetSpeedRate(MOVE_RUN, me->GetCreatureTemplate()->speed_run);
        me->SetSpeedRate(MOVE_WALK, me->GetCreatureTemplate()->speed_walk);
    }

    void UpdateMadness()
    {
        bool const crazed = me->HasAura(SPELL_CRAZED);
        if (!crazed && !me->HasAura(SPELL_COWARDICE))
            return;

        int32 const madness = std::min<int32>(me->GetPower(POWER_ENERGY) + 1, MENG_MAX_MADNESS);
        if (madness >= MENG_MAX_MADNESS)
        {
            me->SetPower(POWER_ENERGY, 0);
            if (crazed)
                EnterCowardice();
            else
                EnterCrazed();
            return;
        }

        me->SetPower(POWER_ENERGY, madness);
        UpdateMadnessAmounts();
    }

    // Crazed: up to +200% damage done; Cowardice: up to 100% of the damage taken reflected
    void UpdateMadnessAmounts()
    {
        int32 const madness = me->GetPower(POWER_ENERGY);

        if (AuraEffect* crazed = me->GetAuraEffect(SPELL_CRAZED, EFFECT_1))
            crazed->ChangeAmount(madness * 2);

        if (AuraEffect* cowardice = me->GetAuraEffect(SPELL_COWARDICE, EFFECT_1))
            cowardice->ChangeAmount(madness);
    }

    void EnterCrazed()
    {
        me->RemoveAurasDueToSpell(SPELL_COWARDICE);
        DoCastSelf(SPELL_CRAZED, true);
        me->GetMotionMaster()->Remove(FLEEING_MOTION_TYPE);
        RestoreSpeed();
        UpdateMadnessAmounts();

        if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat))
            AttackStart(target);
    }

    void EnterCowardice()
    {
        me->RemoveAurasDueToSpell(SPELL_CRAZED);
        DoCastSelf(SPELL_COWARDICE, true);
        me->SetSpeedRate(MOVE_RUN, 0.5f);
        me->SetSpeedRate(MOVE_WALK, 0.5f);
        UpdateMadnessAmounts();

        Unit* fleeFrom = me->GetVictim();
        if (!fleeFrom)
            fleeFrom = SelectTarget(SelectTargetMethod::MaxThreat);
        if (fleeFrom)
            me->GetMotionMaster()->MoveFleeing(fleeFrom);
    }

    // At 5% a king is vanquished: he stops fighting but keeps using one ability until all four are defeated
    void Vanquish()
    {
        _vanquished = true;

        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->AddAura(SPELL_INACTIVE, me);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->SetCanMelee(false);
        me->GetThreatManager().ResetAllThreat();
        me->GetMotionMaster()->Remove(FLEEING_MOTION_TYPE);
        me->StopMoving();
        me->GetMotionMaster()->MoveIdle();

        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        _events.Reset();

        switch (me->GetEntry())
        {
            case NPC_QIANG:
                TalkIfAny(QIANG_DEATH);
                _events.ScheduleEvent(EVENT_FLANKING_MOGU, 75s);
                break;
            case NPC_SUBETAI:
                TalkIfAny(SUBETAI_DEATH);
                _events.ScheduleEvent(EVENT_PILLAGE, 30s);
                break;
            case NPC_ZIAN:
                TalkIfAny(ZIAN_DEATH);
                _events.ScheduleEvent(EVENT_UNDYING_SHADOWS, 30s);
                break;
            case NPC_MENG:
                TalkIfAny(me->HasAura(SPELL_CRAZED) ? MENG_DEATH_CRAZED : MENG_DEATH_COWARDICE);
                me->RemoveAurasDueToSpell(SPELL_CRAZED);
                me->RemoveAurasDueToSpell(SPELL_COWARDICE);
                RestoreSpeed();
                _events.ScheduleEvent(EVENT_MADDENING_SHOUT, 35s);
                break;
            default:
                break;
        }

        // Last: on the fourth king this makes the controller end the encounter
        if (Creature* controller = GetController())
            if (controller->IsAIEnabled())
                controller->AI()->DoAction(ACTION_SPIRIT_KILLED);
    }

    Unit* SelectSpellTarget()
    {
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 2))
            return target;
        return SelectTarget(SelectTargetMethod::Random, 0);
    }

    void ExecuteEvent(uint32 eventId)
    {
        switch (eventId)
        {
            // Qiang
            case EVENT_FLANKING_MOGU:
                DoCastSelf(SPELL_FLANKING_ORDERS);
                if (Creature* controller = GetController())
                {
                    if (controller->IsAIEnabled())
                    {
                        controller->AI()->DoAction(ACTION_FLANKING_MOGU);
                        // Two groups charge at once in Heroic
                        if (IsHeroic())
                            controller->AI()->DoAction(ACTION_FLANKING_MOGU);
                    }
                }
                TalkIfAny(QIANG_SPELL);
                _events.Repeat(_vanquished ? 75s : 40s);
                break;
            case EVENT_MASSIVE_ATTACK:
                if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat))
                    DoCast(target, SPELL_MASSIVE_ATTACKS);
                _events.Repeat(3500ms);
                break;
            case EVENT_ANNIHILATE:
                DoCastSelf(SPELL_ANNIHILATE);
                _events.Repeat(15s, 20s);
                break;
            case EVENT_IMPERVIOUS_SHIELD:
                DoCastSelf(SPELL_IMPERVIOUS_SHIELD, true);
                _events.Repeat(45s, 50s);
                break;
            // Subetai
            case EVENT_PILLAGE:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0))
                {
                    DoCast(target, SPELL_PILLAGE_CHARGE);
                    TalkIfAny(SUBETAI_SPELL);
                }
                _events.Repeat(30s);
                break;
            case EVENT_VOLLEY_1:
            case EVENT_VOLLEY_2:
            case EVENT_VOLLEY_3:
                DoCastSelf(VolleySpells[eventId - EVENT_VOLLEY_1]);
                if (eventId == EVENT_VOLLEY_3)
                    _events.ScheduleEvent(EVENT_VOLLEY_1, 15s, 20s);
                else
                    _events.ScheduleEvent(eventId + 1, 50ms);
                break;
            case EVENT_RAIN_OF_ARROWS:
                if (Unit* target = SelectSpellTarget())
                    DoCast(target, SPELL_RAIN_OF_ARROWS);
                _events.Repeat(45s);
                break;
            case EVENT_SLEIGHT_OF_HAND:
                DoCastSelf(SPELL_SLEIGHT_OF_HAND, true);
                _events.Repeat(45s, 55s);
                break;
            // Zian
            case EVENT_UNDYING_SHADOWS:
            {
                if (_shadowCount >= MAX_UNDYING_SHADOWS)
                {
                    _events.Repeat(45s);
                    break;
                }

                Unit* target = SelectTarget(SelectTargetMethod::Random, 0, [](Unit* unit)
                {
                    return unit->IsPlayer() && unit->IsAlive() && !unit->HasAura(SPELL_FIXATE);
                });

                if (!target)
                {
                    _events.Repeat(10s);
                    break;
                }

                DoCast(target, SPELL_UNDYING_SHADOWS);
                TalkIfAny(ZIAN_SPELL);
                _events.Repeat(45s);
                break;
            }
            case EVENT_SHADOW_BLAST:
                if (Unit* target = SelectSpellTarget())
                    DoCast(target, SPELL_SHADOW_BLAST);
                _events.Repeat(15s);
                break;
            case EVENT_CHARGED_SHADOWS:
                if (Unit* target = SelectSpellTarget())
                    DoCast(target, SPELL_CHARGED_SHADOWS);
                _events.Repeat(15s);
                break;
            case EVENT_SHIELD_OF_DARKNESS:
                // Its charges (per difficulty) and the Darkness proc come from the spell's client data
                DoCastSelf(SPELL_SHIELD_OF_DARKNESS, true);
                _events.Repeat(45s, 55s);
                break;
            // Meng
            case EVENT_MADDENING_SHOUT:
                DoCastSelf(SPELL_MADDENING_SHOUT);
                TalkIfAny(MENG_SPELL);
                _events.Repeat(47s);
                break;
            case EVENT_CRAZED:
                EnterCrazed();
                break;
            case EVENT_CRAZY_THOUGHT:
                // The spell's own energize effect raises the madness bar by 10
                DoCastSelf(SPELL_CRAZY_THOUGHT);
                _events.Repeat(15s);
                break;
            case EVENT_DELIRIOUS:
                DoCastSelf(SPELL_DELIRIOUS, true);
                _events.Repeat(45s, 55s);
                break;
            default:
                break;
        }
    }

    InstanceScript* _instance;
    EventMap _events;
    SummonList _summons;
    bool _vanquished;
    bool _lowLife;
    bool _qiangIntroDone;
    uint8 _shadowCount;
    uint32 _preEventTimer;
    uint32 _madnessTimer;
};

// 60958 - Pinning Arrow
struct npc_spirit_kings_pinning_arrow : public ScriptedAI
{
    npc_spirit_kings_pinning_arrow(Creature* creature) : ScriptedAI(creature), _checkTimer(500) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetCanMelee(false);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Unit* player = summoner->ToUnit();
        if (!player)
            return;

        // Pinned Down (118145) turns the player into a vehicle the arrow rides
        _playerGuid = player->GetGUID();
        me->EnterVehicle(player);
        me->AddAura(SPELL_PINNING_ARROW_VISUAL, me);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Unit* player = ObjectAccessor::GetUnit(*me, _playerGuid))
        {
            player->RemoveAurasDueToSpell(SPELL_PINNED_DOWN_DOT);
            player->RemoveAurasDueToSpell(SPELL_PINNED_DOWN);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }

        _checkTimer = 500;

        Unit* player = ObjectAccessor::GetUnit(*me, _playerGuid);
        if (!player || !player->IsAlive() || !player->HasAura(SPELL_PINNED_DOWN))
        {
            me->DespawnOrUnsummon();
            return;
        }

        // The arrow must stay killable while it rides the player
        if (me->GetVehicle() && me->IsUninteractible())
            me->SetUninteractible(false);
    }

private:
    ObjectGuid _playerGuid;
    uint32 _checkTimer;
};

// 60731 - Undying Shadows
struct npc_spirit_kings_undying_shadow : public ScriptedAI
{
    npc_spirit_kings_undying_shadow(Creature* creature) : ScriptedAI(creature), _coalescing(false), _coalesceTimer(0), _fixateTimer(0),
        _scale(1.0f) { }

    static constexpr uint32 COALESCE_DURATION = 30000;

    void Reset() override { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetCanMelee(false);
        _scale = me->GetObjectScale();

        DoCastSelf(SPELL_UNDYING_SHADOW_DOT, true);
        DoZoneInCombat();
        FixateOn(SelectTarget(SelectTargetMethod::MinDistance, 0, 0.0f, true));
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        me->DespawnOrUnsummon();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_coalescing)
        {
            damage = 0;
            return;
        }

        if (damage < me->GetHealth())
            return;

        // "Killing" an Undying Shadow only makes it coalesce for 30 sec
        damage = 0;
        _coalescing = true;
        _coalesceTimer = COALESCE_DURATION;

        ClearFixate();
        me->RemoveAurasDueToSpell(SPELL_UNDYING_SHADOW_DOT);
        me->AddAura(SPELL_COALESCING_SHADOW_DOT, me);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_coalescing)
        {
            if (_coalesceTimer <= diff)
            {
                Reform();
                return;
            }

            _coalesceTimer -= diff;
            // It shrinks while coalescing; Coalescing Shadows' radius follows the scale
            me->SetObjectScale(_scale * float(_coalesceTimer) / float(COALESCE_DURATION));
            return;
        }

        if (!UpdateVictim())
            return;

        if (_fixateTimer <= diff)
        {
            _fixateTimer = 1000;

            Unit* target = ObjectAccessor::GetUnit(*me, _targetGuid);
            if (!target || !target->IsAlive())
                FixateOn(SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true));
            else if (!target->HasAura(SPELL_FIXATE, me->GetGUID()))
                me->AddAura(SPELL_FIXATE, target);
        }
        else
            _fixateTimer -= diff;
    }

private:
    void FixateOn(Unit* target)
    {
        if (!target)
            return;

        _targetGuid = target->GetGUID();
        // Added directly: the spell's own targeting would fixate every enemy within 12 yards
        me->AddAura(SPELL_FIXATE, target);
        _fixateTimer = 1000;
    }

    void ClearFixate()
    {
        if (Unit* target = ObjectAccessor::GetUnit(*me, _targetGuid))
            target->RemoveAurasDueToSpell(SPELL_FIXATE, me->GetGUID());
        _targetGuid.Clear();
    }

    void Reform()
    {
        _coalescing = false;
        _coalesceTimer = 0;

        me->RemoveAurasDueToSpell(SPELL_COALESCING_SHADOW_DOT);
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(false);
        me->SetObjectScale(_scale);
        me->SetFullHealth();
        me->SetReactState(REACT_AGGRESSIVE);

        DoCastSelf(SPELL_UNDYING_SHADOW_DOT, true);
        DoZoneInCombat();
        FixateOn(SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true));
    }

    bool _coalescing;
    uint32 _coalesceTimer;
    uint32 _fixateTimer;
    float _scale;
    ObjectGuid _targetGuid;
};

// 117921 - Massive Attack
class spell_spirit_kings_massive_attacks : public SpellScript
{
    bool Load() override
    {
        _targetCount = 1;
        return true;
    }

    void CountTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = std::max<uint32>(1, uint32(targets.size()));
    }

    // The damage is split between everyone in front of Qiang
    void SplitDamage(SpellEffIndex /*effIndex*/)
    {
        SetHitDamage(GetHitDamage() / int32(_targetCount));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_spirit_kings_massive_attacks::CountTargets, EFFECT_0, TARGET_UNIT_CONE_180_DEG_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_spirit_kings_massive_attacks::SplitDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    uint32 _targetCount = 1;
};

// 118094 - Volley (1), 118105 - Volley (2), 118106 - Volley (3)
class spell_spirit_kings_volley : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VOLLEY_VISUAL });
    }

    // Arrows rain along the whole cone in front of Subetai
    void HandleLaunch(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        float coneAngle = DegToRad(GetSpellInfo()->ConeAngle);
        if (coneAngle <= 0.0f)
        {
            switch (GetSpellInfo()->Id)
            {
                case SPELL_VOLLEY_1:
                    coneAngle = float(M_PI) / 1.5f;
                    break;
                case SPELL_VOLLEY_2:
                    coneAngle = float(M_PI) / 4.0f;
                    break;
                default:
                    coneAngle = float(M_PI) / 6.0f;
                    break;
            }
        }

        float const startAngle = caster->GetOrientation() - coneAngle / 2.0f;
        float const maxAngle = caster->GetOrientation() + coneAngle / 2.0f;

        for (float angle = startAngle; angle <= maxAngle; angle += 0.1f)
        {
            Position const dest(caster->GetPositionX() + 100.0f * std::cos(angle), caster->GetPositionY() + 100.0f * std::sin(angle),
                caster->GetPositionZ());
            caster->CastSpell(dest, SPELL_VOLLEY_VISUAL, true);
        }
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_spirit_kings_volley::HandleLaunch, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 118145 - Pinned Down
class spell_spirit_kings_pinned_down : public SpellScript
{
    void HandleAfterHit()
    {
        // The Pinning Arrow boards the player (made a vehicle by this aura) in its IsSummonedBy
        if (Unit* target = GetHitUnit())
            target->SummonCreature(NPC_PINNING_ARROW, target->GetPosition(), TEMPSUMMON_CORPSE_DESPAWN);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_spirit_kings_pinned_down::HandleAfterHit);
    }
};

// 117708 - Maddening Shout
class spell_spirit_kings_maddening_shout : public AuraScript
{
    // Only damage done by other players wears the shout off
    void HandleAbsorb(AuraEffect const* /*aurEff*/, DamageInfo const& dmgInfo, uint32& absorbAmount)
    {
        Unit* attacker = dmgInfo.GetAttacker();
        if (!attacker || !attacker->IsPlayer())
            absorbAmount = 0;
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->AttackStop();
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_spirit_kings_maddening_shout::HandleAbsorb, EFFECT_0);
        OnEffectRemove += AuraEffectRemoveFn(spell_spirit_kings_maddening_shout::HandleRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 117558 - Coalescing Shadows
class spell_spirit_kings_coalescing_shadows : public SpellScript
{
    // The radius shrinks with the coalescing shadow
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        float const maxDist = 10.0f * caster->GetObjectScale();
        targets.remove_if([caster, maxDist](WorldObject* target)
        {
            return target->GetExactDist2d(caster) >= maxDist;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_spirit_kings_coalescing_shadows::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

void AddSC_boss_spirit_kings()
{
    RegisterMogushanVaultCreatureAI(boss_spirit_kings_controller);
    RegisterMogushanVaultCreatureAI(boss_spirit_kings);
    RegisterMogushanVaultCreatureAI(npc_spirit_kings_pinning_arrow);
    RegisterMogushanVaultCreatureAI(npc_spirit_kings_undying_shadow);
    RegisterSpellScript(spell_spirit_kings_massive_attacks);
    RegisterSpellScript(spell_spirit_kings_volley);
    RegisterSpellScript(spell_spirit_kings_pinned_down);
    RegisterSpellScript(spell_spirit_kings_maddening_shout);
    RegisterSpellScript(spell_spirit_kings_coalescing_shadows);
}
