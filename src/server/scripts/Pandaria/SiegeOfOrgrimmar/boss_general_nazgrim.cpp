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
#include "siege_of_orgrimmar.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

#include <algorithm>
#include <cmath>
#include <vector>

enum NazgrimTexts
{
    SAY_NAZGRIM_AGGRO_ALLIANCE      = 0,
    SAY_NAZGRIM_AGGRO_HORDE         = 1,
    SAY_NAZGRIM_DEATH_ALLIANCE      = 2,
    SAY_NAZGRIM_DEATH_HORDE         = 5,
    SAY_NAZGRIM_ADDS                = 7,
    SAY_NAZGRIM_ADDS_ALL            = 8,
    SAY_NAZGRIM_INTRO_ALLIANCE      = 9,
    SAY_NAZGRIM_IRON_JUGGERNAUT_DEATH = 11,
    SAY_NAZGRIM_INTRO_HORDE         = 13,
    EMOTE_NAZGRIM_BATTLE_STANCE     = 15,
    EMOTE_NAZGRIM_DEFENSIVE_STANCE  = 16,
    EMOTE_NAZGRIM_BERSERKER_STANCE  = 17
};

enum NazgrimSpells
{
    SPELL_ZERO_MANA_REGEN           = 96301,
    SPELL_BERSERK                   = 26662,

    SPELL_BATTLE_STANCE             = 143589, // periodic energize
    SPELL_BERSERKER_STANCE          = 143594,
    SPELL_DEFENSIVE_STANCE          = 143593, // proc -> 144278 on the attacker -> 143597 energizes Nazgrim

    SPELL_COOLING_OFF               = 143484, // 15 s between two rage abilities

    SPELL_SUNDERING_BLOW            = 143494,
    SPELL_BONECRACKER               = 143638,
    SPELL_EXECUTE                   = 143502,

    // Rage abilities, costs (mana is Nazgrim's rage) 30 / 50 / 70 / 100 from the spell data
    SPELL_HEROIC_SHOCKWAVE          = 143500, // jump -> 143716 damage -> 143713 -> 143715 summons the Aftershocks
    SPELL_KORKRON_BANNER            = 143591, // -> 143501 summons the banner
    SPELL_KORKRON_BANNER_SUMMON     = 143501,
    SPELL_KORKRON_BANNER_AURA       = 143536,
    SPELL_WAR_SONG                  = 143503,
    SPELL_RAVAGER                   = 143872, // summons the Ravager
    SPELL_RAVAGER_AURA              = 143874,

    SPELL_AFTERSHOCK                = 143712,

    // Kor'kron Ironblade
    SPELL_IRONSTORM                 = 143420,
    SPELL_LAST_STAND                = 143427,

    // Kor'kron Arcweaver
    SPELL_ARCANE_SHOCK              = 143432,
    SPELL_MAGISTRIKE                = 143431,
    SPELL_UNSTABLE_BLINK            = 143433,

    // Kor'kron Assassin
    SPELL_ASSASSINS_MARK            = 143480, // fixate
    SPELL_BACKSTAB                  = 143481,
    SPELL_STEALTH                   = 118969,

    // Kor'kron Warshaman
    SPELL_EARTH_SHIELD              = 143475,
    SPELL_EMPOWERED_CHAIN_HEAL      = 143473,
    SPELL_HEALING_TIDE_TOTEM        = 143474,
    SPELL_HEALING_TIDE              = 143477,

    // Kor'kron Sniper
    SPELL_SHOOT                     = 143884,
    SPELL_HUNTERS_MARK              = 143882, // fixate
    SPELL_MULTI_SHOT                = 143887
};

enum NazgrimCreatures
{
    NPC_KORKRON_BANNER              = 71626,
    NPC_NAZGRIM_AFTERSHOCK          = 71697,
    NPC_NAZGRIM_RAVAGER             = 71762,
    NPC_ORGRIMMAR_FAITHFUL          = 71715,
    NPC_KORKRON_IRONBLADE           = 71516,
    NPC_KORKRON_ARCWEAVER           = 71517,
    NPC_KORKRON_ASSASSIN            = 71518,
    NPC_KORKRON_WARSHAMAN           = 71519,
    NPC_KORKRON_SNIPER              = 71656
};

enum NazgrimEvents
{
    EVENT_SWITCH_STANCE             = 1,
    EVENT_SUNDERING_BLOW,
    EVENT_BONECRACKER,
    EVENT_EXECUTE,
    EVENT_RAGE_SPELL,
    EVENT_BERSERK,
    EVENT_SUMMON_ADDS,
    EVENT_CHECK_EVADE,

    EVENT_IRONSTORM,
    EVENT_ARCANE_SHOCK,
    EVENT_MAGISTRIKE,
    EVENT_UNSTABLE_BLINK,
    EVENT_BACKSTAB,
    EVENT_EARTH_SHIELD,
    EVENT_EMPOWERED_CHAIN_HEAL,
    EVENT_HEALING_TIDE_TOTEM,
    EVENT_SHOOT,
    EVENT_MULTI_SHOT,

    EVENT_RAVAGER_MOVE
};

enum NazgrimMovePoints
{
    POINT_NAZGRIM_ADDS_POSITION     = 1,
    POINT_NAZGRIM_RAVAGER           = 2
};

enum NazgrimStances : uint8
{
    STANCE_NONE,
    STANCE_BATTLE,
    STANCE_BERSERKER,
    STANCE_DEFENSIVE
};

constexpr uint32 NAZGRIM_MAX_RAGE = 100;
constexpr uint32 NAZGRIM_ADDS_COUNT = 2;
constexpr uint32 NAZGRIM_ADDS_COUNT_HEROIC = 3;
constexpr uint32 NAZGRIM_ADDS_COUNT_LOW_HEALTH = 4;
constexpr uint32 NAZGRIM_ADD_POSITIONS = 5;
constexpr uint32 NAZGRIM_RAVAGER_POSITIONS = 25;
constexpr float NAZGRIM_EVADE_DISTANCE = 95.0f;
constexpr float NAZGRIM_ADD_RANGED_DISTANCE = 30.0f;
constexpr float NAZGRIM_BLINK_DISTANCE_FROM_CENTER = 30.0f;

// Kor'kron spawn point at the room entrances, and the point each one walks to before it attacks
Position const NazgrimAddPos[NAZGRIM_ADD_POSITIONS][2] =
{
    { { 1584.02f, -4591.88f, -66.80f, 5.84f }, { 1588.61f, -4594.49f, -66.73f, 5.78f } },
    { { 1591.88f, -4584.03f, -66.81f, 5.22f }, { 1594.81f, -4590.88f, -66.73f, 5.02f } },
    { { 1559.00f, -4621.40f, -66.92f, 5.76f }, { 1564.27f, -4624.34f, -66.93f, 5.77f } },
    { { 1558.65f, -4634.91f, -67.05f, 0.50f }, { 1563.88f, -4632.72f, -67.05f, 0.37f } },
    { { 1568.02f, -4647.59f, -66.84f, 0.78f }, { 1572.80f, -4642.79f, -66.70f, 0.78f } }
};

Position const NazgrimRavagerPos[NAZGRIM_RAVAGER_POSITIONS] =
{
    { 1643.64f, -4645.60f, -66.79f, 3.44f },
    { 1637.34f, -4647.63f, -66.76f, 3.45f },
    { 1617.09f, -4653.23f, -66.70f, 3.36f },
    { 1597.75f, -4646.55f, -66.66f, 2.10f },
    { 1606.33f, -4636.58f, -66.66f, 0.16f },
    { 1621.81f, -4635.69f, -66.66f, 0.06f },
    { 1633.32f, -4630.58f, -66.71f, 0.86f },
    { 1635.59f, -4622.14f, -66.80f, 1.59f },
    { 1629.13f, -4620.30f, -66.70f, 3.62f },
    { 1617.72f, -4626.42f, -66.66f, 3.50f },
    { 1610.47f, -4629.20f, -66.67f, 3.51f },
    { 1588.71f, -4634.87f, -66.70f, 3.17f },
    { 1576.44f, -4625.86f, -66.68f, 1.82f },
    { 1582.23f, -4621.98f, -66.69f, 0.15f },
    { 1604.74f, -4618.87f, -66.70f, 0.20f },
    { 1617.71f, -4615.71f, -66.68f, 0.27f },
    { 1627.99f, -4606.91f, -66.67f, 1.36f },
    { 1623.68f, -4596.37f, -66.37f, 2.48f },
    { 1609.05f, -4589.64f, -66.62f, 2.87f },
    { 1601.66f, -4595.68f, -66.68f, 4.78f },
    { 1597.47f, -4607.35f, -66.69f, 3.39f },
    { 1584.17f, -4608.35f, -66.68f, 3.33f },
    { 1581.86f, -4619.30f, -66.68f, 4.48f },
    { 1568.73f, -4627.20f, -66.79f, 4.14f },
    { 1567.53f, -4636.09f, -66.87f, 5.06f }
};

// First Orgrimmar Faithful of the formation in front of Nazgrim: 4 rows of 7 with a gap in the middle (24 in all)
Position const NazgrimFaithfulFirstPos = { 1640.0f, -4645.0f, -66.78f, 5.38f };

Position const NazgrimRoomCenterPos = { 1608.81f, -4629.61f, -66.60f, 0.0f };

namespace
{
    // The Aftershocks and the Ravager are friendly (faction 35) in the template, so their area spells would find no
    // enemies: they fight on Nazgrim's side.
    void SetupNazgrimHelper(Creature* helper, Unit* owner)
    {
        if (owner)
            helper->SetFaction(owner->GetFaction());

        helper->SetReactState(REACT_PASSIVE);
        helper->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        helper->SetUninteractible(true);
        helper->SetImmuneToPC(true);
    }
}

// 71515 - General Nazgrim
struct boss_general_nazgrim : public BossAI
{
    boss_general_nazgrim(Creature* creature) : BossAI(creature, DATA_GENERAL_NAZGRIM), _introDone(false), _lowHealth(false),
        _stance(STANCE_NONE)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _Reset();

        _lowHealth = false;
        _stance = STANCE_NONE;

        // Nazgrim's rage is shown as mana: 0 to 100, no regeneration
        me->SetPowerType(POWER_MANA);
        me->SetMaxPower(POWER_MANA, NAZGRIM_MAX_RAGE);
        me->SetPower(POWER_MANA, 0);
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->AddAura(SPELL_ZERO_MANA_REGEN, me);

        me->SetReactState(REACT_AGGRESSIVE);
        me->SetEmoteState(EMOTE_STATE_READY2H);

        RemoveEncounterAuras();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        // _Reset despawned the previous Orgrimmar Faithful: put a fresh formation back
        if (me->IsInWorld())
            SummonOrgrimmarFaithful();
    }

    void JustAppeared() override
    {
        BossAI::JustAppeared();

        if (!summons.HasEntry(NPC_ORGRIMMAR_FAITHFUL) && instance->GetBossState(DATA_GENERAL_NAZGRIM) != DONE)
            SummonOrgrimmarFaithful();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        TalkByTeam(SAY_NAZGRIM_AGGRO_ALLIANCE, SAY_NAZGRIM_AGGRO_HORDE);

        events.ScheduleEvent(EVENT_BERSERK, 10min);
        events.ScheduleEvent(EVENT_SWITCH_STANCE, 1s);
        events.ScheduleEvent(EVENT_SUNDERING_BLOW, 8s);
        events.ScheduleEvent(EVENT_BONECRACKER, 20s);
        events.ScheduleEvent(EVENT_RAGE_SPELL, 1s);
        events.ScheduleEvent(EVENT_SUMMON_ADDS, 45s);
        events.ScheduleEvent(EVENT_CHECK_EVADE, 5s);

        // 5.4 heroic-only mechanics: heroic and mythic, as in the other Siege of Orgrimmar bosses
        if (IsHeroicOrHigher())
            events.ScheduleEvent(EVENT_EXECUTE, 18s);

        // The Orgrimmar Faithful join the fight
        for (ObjectGuid const& guid : summons)
        {
            if (guid.GetEntry() != NPC_ORGRIMMAR_FAITHFUL)
                continue;

            if (Creature* faithful = ObjectAccessor::GetCreature(*me, guid))
                if (faithful->IsAlive() && !faithful->IsInCombat())
                    faithful->AI()->AttackStart(who);
        }

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        DoZoneInCombat();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_introDone && who->IsPlayer() && me->IsWithinDist(who, 80.0f))
        {
            _introDone = true;
            TalkByTeam(SAY_NAZGRIM_INTRO_ALLIANCE, SAY_NAZGRIM_INTRO_HORDE);
        }

        // No proximity aggro: he is pulled by attacking him or one of the Orgrimmar Faithful
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        // Only the Kor'kron waves fight; the Faithful are summoned out of combat and the banner, Ravager and
        // Aftershocks must not be zoned in
        switch (summon->GetEntry())
        {
            case NPC_KORKRON_IRONBLADE:
            case NPC_KORKRON_ARCWEAVER:
            case NPC_KORKRON_ASSASSIN:
            case NPC_KORKRON_WARSHAMAN:
            case NPC_KORKRON_SNIPER:
                if (me->IsEngaged())
                    DoZoneInCombat(summon);
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();

        TalkByTeam(SAY_NAZGRIM_DEATH_ALLIANCE, SAY_NAZGRIM_DEATH_HORDE);
        RemoveEncounterAuras();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_IRON_JUGGERNAUT_DEAD)
            return;

        scheduler.Schedule(4s, [this](TaskContext /*context*/)
        {
            Talk(SAY_NAZGRIM_IRON_JUGGERNAUT_DEATH);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        // The Iron Juggernaut line is said out of combat
        scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (!_lowHealth && me->HealthBelowPct(10))
        {
            _lowHealth = true;
            Talk(SAY_NAZGRIM_ADDS_ALL);
            SummonKorkron(NAZGRIM_ADDS_COUNT_LOW_HEALTH);
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            ExecuteEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_BERSERK:
                DoCastSelf(SPELL_BERSERK, true);
                break;
            case EVENT_SWITCH_STANCE:
                SwitchStance();
                events.ScheduleEvent(EVENT_SWITCH_STANCE, 60s);
                break;
            case EVENT_SUNDERING_BLOW:
                DoCastVictim(SPELL_SUNDERING_BLOW, true);
                events.ScheduleEvent(EVENT_SUNDERING_BLOW, 8s);
                break;
            case EVENT_BONECRACKER:
                // The target count per difficulty comes from the spell data
                DoCastSelf(SPELL_BONECRACKER);
                events.ScheduleEvent(EVENT_BONECRACKER, 30s);
                break;
            case EVENT_EXECUTE:
                DoCastVictim(SPELL_EXECUTE);
                events.ScheduleEvent(EVENT_EXECUTE, 18s);
                break;
            case EVENT_RAGE_SPELL:
                DoRageSpell();
                events.ScheduleEvent(EVENT_RAGE_SPELL, 1s);
                break;
            case EVENT_SUMMON_ADDS:
                Talk(SAY_NAZGRIM_ADDS);
                SummonKorkron(IsHeroicOrHigher() ? NAZGRIM_ADDS_COUNT_HEROIC : NAZGRIM_ADDS_COUNT);
                events.ScheduleEvent(EVENT_SUMMON_ADDS, 45s);
                break;
            case EVENT_CHECK_EVADE:
                if (me->GetExactDist(me->GetHomePosition()) >= NAZGRIM_EVADE_DISTANCE)
                {
                    EnterEvadeMode(EvadeReason::Boundary);
                    return;
                }
                events.ScheduleEvent(EVENT_CHECK_EVADE, 5s);
                break;
            default:
                break;
        }
    }

private:
    void TalkByTeam(uint8 allianceGroup, uint8 hordeGroup)
    {
        switch (instance->GetData(DATA_TEAM_IN_INSTANCE))
        {
            case ALLIANCE:
                Talk(allianceGroup);
                break;
            case HORDE:
                Talk(hordeGroup);
                break;
            default:
                break;
        }
    }

    void SummonOrgrimmarFaithful()
    {
        Position pos = NazgrimFaithfulFirstPos;

        for (uint8 row = 0; row < 4; ++row)
        {
            for (uint8 column = 0; column < 7; ++column)
            {
                if (column != 3)
                    me->SummonCreature(NPC_ORGRIMMAR_FAITHFUL, pos);

                pos.m_positionX -= 4.0f;
                pos.m_positionY -= 3.0f;
            }

            pos.m_positionX += 24.0f;
            pos.m_positionY += 28.0f;
        }
    }

    void SwitchStance()
    {
        switch (_stance)
        {
            case STANCE_BATTLE:
                me->RemoveAurasDueToSpell(SPELL_BATTLE_STANCE);
                DoCastSelf(SPELL_BERSERKER_STANCE, true);
                Talk(EMOTE_NAZGRIM_BERSERKER_STANCE);
                _stance = STANCE_BERSERKER;
                break;
            case STANCE_BERSERKER:
                me->RemoveAurasDueToSpell(SPELL_BERSERKER_STANCE);
                DoCastSelf(SPELL_DEFENSIVE_STANCE, true);
                Talk(EMOTE_NAZGRIM_DEFENSIVE_STANCE);
                _stance = STANCE_DEFENSIVE;
                break;
            case STANCE_DEFENSIVE:
            default:
                me->RemoveAurasDueToSpell(SPELL_DEFENSIVE_STANCE);
                DoCastSelf(SPELL_BATTLE_STANCE, true);
                Talk(EMOTE_NAZGRIM_BATTLE_STANCE);
                _stance = STANCE_BATTLE;
                break;
        }
    }

    void DoRageSpell()
    {
        if (me->HasAura(SPELL_COOLING_OFF))
            return;

        uint32 spellId = 0;
        Unit* target = nullptr;
        int32 rage = me->GetPower(POWER_MANA);

        if (rage >= 100)
        {
            spellId = SPELL_RAVAGER;
            target = me->GetVictim();
        }
        else if (rage >= 70)
        {
            spellId = SPELL_WAR_SONG;
            target = me;
        }
        else if (rage >= 50)
        {
            spellId = SPELL_KORKRON_BANNER;
            target = me;
        }
        else if (rage >= 30)
        {
            // A ranged player when there is one
            spellId = SPELL_HEROIC_SHOCKWAVE;
            target = SelectTarget(SelectTargetMethod::Random, 0, -20.0f, true);
            if (!target)
                target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
        }

        if (spellId && target && DoCast(target, spellId) == SPELL_CAST_OK)
            me->AddAura(SPELL_COOLING_OFF, me);
    }

    void SummonKorkron(uint32 count)
    {
        std::vector<uint32> entries = { NPC_KORKRON_IRONBLADE, NPC_KORKRON_ASSASSIN, NPC_KORKRON_ARCWEAVER, NPC_KORKRON_WARSHAMAN };
        if (IsHeroicOrHigher())
            entries.push_back(NPC_KORKRON_SNIPER);
        Trinity::Containers::RandomResize(entries, count);

        std::vector<uint32> positions = { 0, 1, 2, 3, 4 };
        Trinity::Containers::RandomResize(positions, entries.size());

        for (std::size_t i = 0; i < entries.size() && i < positions.size(); ++i)
            if (Creature* add = me->SummonCreature(entries[i], NazgrimAddPos[positions[i]][0]))
                add->GetMotionMaster()->MovePoint(POINT_NAZGRIM_ADDS_POSITION, NazgrimAddPos[positions[i]][1]);
    }

    void RemoveEncounterAuras()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ASSASSINS_MARK);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_HUNTERS_MARK);
    }

    bool _introDone;
    bool _lowHealth;
    NazgrimStances _stance;
};

// Common part of the Kor'kron waves: they walk in from the entrances passive, then attack
struct npc_general_nazgrim_korkron_add : public ScriptedAI
{
    npc_general_nazgrim_korkron_add(Creature* creature) : ScriptedAI(creature), _summons(creature)
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_NAZGRIM_ADDS_POSITION)
        {
            me->SetReactState(REACT_AGGRESSIVE);
            OnArrived();
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        _summons.DespawnAll();
        me->DespawnOrUnsummon(3s);
    }

protected:
    virtual void OnArrived() { }

    // The casters stay at range but come closer when they lose line of sight
    bool MoveIntoLineOfSight(Unit* victim)
    {
        if (!victim || me->isMoving())
            return false;

        if (!me->IsWithinDistInMap(victim, NAZGRIM_ADD_RANGED_DISTANCE))
        {
            me->GetMotionMaster()->MoveChase(victim, NAZGRIM_ADD_RANGED_DISTANCE);
            return true;
        }

        if (!me->IsWithinLOSInMap(victim))
        {
            me->GetMotionMaster()->MoveChase(victim);
            return true;
        }

        return false;
    }

    EventMap _events;
    SummonList _summons;
};

// 71516 - Kor'kron Ironblade
struct npc_general_nazgrim_korkron_ironblade : public npc_general_nazgrim_korkron_add
{
    npc_general_nazgrim_korkron_ironblade(Creature* creature) : npc_general_nazgrim_korkron_add(creature), _lastStandDone(false) { }

    void Reset() override
    {
        npc_general_nazgrim_korkron_add::Reset();
        _lastStandDone = false;
    }

    void OnSpellFailed(SpellInfo const* spellInfo) override
    {
        // Interrupted: try again soon
        if (spellInfo->Id == SPELL_IRONSTORM)
            _events.RescheduleEvent(EVENT_IRONSTORM, 3s, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (!_lastStandDone && me->HealthBelowPct(50))
        {
            _lastStandDone = true;
            me->InterruptNonMeleeSpells(false);
            DoCastSelf(SPELL_LAST_STAND);
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING | UNIT_STATE_CONTROLLED))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_IRONSTORM:
                    DoCastSelf(SPELL_IRONSTORM);
                    break;
                default:
                    break;
            }
        }
    }

protected:
    void OnArrived() override
    {
        _events.ScheduleEvent(EVENT_IRONSTORM, 6s, 10s);
    }

private:
    bool _lastStandDone;
};

// 71517 - Kor'kron Arcweaver
struct npc_general_nazgrim_korkron_arcweaver : public npc_general_nazgrim_korkron_add
{
    npc_general_nazgrim_korkron_arcweaver(Creature* creature) : npc_general_nazgrim_korkron_add(creature) { }

    void AttackStart(Unit* who) override
    {
        AttackStartCaster(who, NAZGRIM_ADD_RANGED_DISTANCE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (MoveIntoLineOfSight(me->GetVictim()))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ARCANE_SHOCK:
                    DoCastVictim(SPELL_ARCANE_SHOCK);
                    _events.ScheduleEvent(EVENT_ARCANE_SHOCK, 1500ms);
                    break;
                case EVENT_MAGISTRIKE:
                    // Lands on a unit target's position: it needs a target
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_MAGISTRIKE);
                    _events.ScheduleEvent(EVENT_MAGISTRIKE, 15s, 20s);
                    break;
                case EVENT_UNSTABLE_BLINK:
                    DoCastSelf(SPELL_UNSTABLE_BLINK);
                    _events.ScheduleEvent(EVENT_UNSTABLE_BLINK, 20s, 25s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    void OnArrived() override
    {
        _events.ScheduleEvent(EVENT_ARCANE_SHOCK, 1s);
        _events.ScheduleEvent(EVENT_MAGISTRIKE, 5s);
        _events.ScheduleEvent(EVENT_UNSTABLE_BLINK, 20s, 25s);
    }
};

// 71518 - Kor'kron Assassin
struct npc_general_nazgrim_korkron_assassin : public npc_general_nazgrim_korkron_add
{
    npc_general_nazgrim_korkron_assassin(Creature* creature) : npc_general_nazgrim_korkron_add(creature)
    {
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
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
                case EVENT_BACKSTAB:
                    if (Unit* victim = me->GetVictim())
                        if (victim->isInBack(me))
                            DoCast(victim, SPELL_BACKSTAB);
                    _events.ScheduleEvent(EVENT_BACKSTAB, 2s);
                    break;
                default:
                    break;
            }
        }
    }

protected:
    void OnArrived() override
    {
        // Assassin's Mark fixates the assassin on its target
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
        {
            me->AddAura(SPELL_ASSASSINS_MARK, target);
            me->AddAura(SPELL_STEALTH, me);
            AttackStart(target);
        }

        _events.ScheduleEvent(EVENT_BACKSTAB, 2s);
    }
};

// 71519 - Kor'kron Warshaman
struct npc_general_nazgrim_korkron_warshaman : public npc_general_nazgrim_korkron_add
{
    npc_general_nazgrim_korkron_warshaman(Creature* creature) : npc_general_nazgrim_korkron_add(creature) { }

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
                case EVENT_EARTH_SHIELD:
                    DoCast(SelectEarthShieldTarget(), SPELL_EARTH_SHIELD);
                    _events.ScheduleEvent(EVENT_EARTH_SHIELD, 40s);
                    break;
                case EVENT_EMPOWERED_CHAIN_HEAL:
                    DoCastSelf(SPELL_EMPOWERED_CHAIN_HEAL);
                    _events.ScheduleEvent(EVENT_EMPOWERED_CHAIN_HEAL, 15s);
                    break;
                case EVENT_HEALING_TIDE_TOTEM:
                    DoCastSelf(SPELL_HEALING_TIDE_TOTEM);
                    _events.ScheduleEvent(EVENT_HEALING_TIDE_TOTEM, 20s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    void OnArrived() override
    {
        _events.ScheduleEvent(EVENT_EARTH_SHIELD, 5s);
        _events.ScheduleEvent(EVENT_EMPOWERED_CHAIN_HEAL, 15s);
        _events.ScheduleEvent(EVENT_HEALING_TIDE_TOTEM, 20s);
    }

private:
    // The nearest ally within 20 yards that has no Earth Shield yet, the shaman itself otherwise
    Unit* SelectEarthShieldTarget()
    {
        Unit* target = me;
        float bestDist = 0.0f;
        for (Creature* ally : DoFindFriendlyMissingBuff(20.0f, SPELL_EARTH_SHIELD))
        {
            if (ally == me)
                continue;

            float dist = me->GetExactDist(ally);
            if (target == me || dist < bestDist)
            {
                target = ally;
                bestDist = dist;
            }
        }

        return target;
    }
};

// 71656 - Kor'kron Sniper (mythic)
struct npc_general_nazgrim_korkron_sniper : public npc_general_nazgrim_korkron_add
{
    npc_general_nazgrim_korkron_sniper(Creature* creature) : npc_general_nazgrim_korkron_add(creature) { }

    void AttackStart(Unit* who) override
    {
        AttackStartCaster(who, NAZGRIM_ADD_RANGED_DISTANCE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (MoveIntoLineOfSight(me->GetVictim()))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHOOT:
                    if (Unit* target = GetMarkedTarget())
                        DoCast(target, SPELL_SHOOT);
                    _events.ScheduleEvent(EVENT_SHOOT, 3s);
                    break;
                case EVENT_MULTI_SHOT:
                    if (Unit* target = GetMarkedTarget())
                        DoCast(target, SPELL_MULTI_SHOT);
                    _events.ScheduleEvent(EVENT_MULTI_SHOT, 25s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    void OnArrived() override
    {
        MarkTarget();

        _events.ScheduleEvent(EVENT_SHOOT, 1ms);
        _events.ScheduleEvent(EVENT_MULTI_SHOT, 10s);
    }

private:
    void MarkTarget()
    {
        _targetGuid.Clear();

        // Hunter's Mark fixates the sniper on its target
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
        {
            _targetGuid = target->GetGUID();
            me->AddAura(SPELL_HUNTERS_MARK, target);
        }
    }

    // The marked player, or a new one when the previous one died
    Unit* GetMarkedTarget()
    {
        Unit* target = ObjectAccessor::GetUnit(*me, _targetGuid);
        if (!target || !target->IsAlive())
        {
            MarkTarget();
            target = ObjectAccessor::GetUnit(*me, _targetGuid);
        }

        if (target)
            me->SetFacingToObject(target);

        return target;
    }

    ObjectGuid _targetGuid;
};

// 71610 - Healing Tide Totem
struct npc_general_nazgrim_healing_tide_totem : public ScriptedAI
{
    npc_general_nazgrim_healing_tide_totem(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->AddAura(SPELL_HEALING_TIDE, me);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71697 - General Nazgrim (Aftershock)
struct npc_general_nazgrim_aftershock : public ScriptedAI
{
    npc_general_nazgrim_aftershock(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // Summoned at a player by Heroic Shockwave: the line runs from there toward Nazgrim, who just landed
        InstanceScript* instance = me->GetInstanceScript();
        Creature* nazgrim = instance ? instance->GetCreature(DATA_GENERAL_NAZGRIM) : nullptr;
        if (!nazgrim)
            return;

        SetupNazgrimHelper(me, nazgrim);

        float angle = me->GetAbsoluteAngle(nazgrim);
        me->SetOrientation(angle);
        me->SetFacingTo(angle);

        DoCastAOE(SPELL_AFTERSHOCK);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71762 - General Nazgrim (Ravager)
struct npc_general_nazgrim_ravager : public ScriptedAI
{
    npc_general_nazgrim_ravager(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        SetupNazgrimHelper(me, summoner ? summoner->ToUnit() : nullptr);

        me->SetSpeedRate(MOVE_RUN, 0.3f);
        me->AddAura(SPELL_RAVAGER_AURA, me);

        _events.ScheduleEvent(EVENT_RAVAGER_MOVE, 1s);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_NAZGRIM_RAVAGER)
            _events.ScheduleEvent(EVENT_RAVAGER_MOVE, 1ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_RAVAGER_MOVE)
                me->GetMotionMaster()->MovePoint(POINT_NAZGRIM_RAVAGER, Trinity::Containers::SelectRandomContainerElement(NazgrimRavagerPos));
        }
    }

private:
    EventMap _events;
};

// 71626 - Kor'kron Banner
struct npc_general_nazgrim_korkron_banner : public ScriptedAI
{
    npc_general_nazgrim_korkron_banner(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->AddAura(SPELL_KORKRON_BANNER_AURA, me);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(1s);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71715 - Orgrimmar Faithful
struct npc_general_nazgrim_orgrimmar_faithful : public ScriptedAI
{
    npc_general_nazgrim_orgrimmar_faithful(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_DEFENSIVE);
        me->SetEmoteState(EMOTE_STATE_READY2H);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        // Pulling one of the Faithful pulls Nazgrim
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* nazgrim = instance->GetCreature(DATA_GENERAL_NAZGRIM))
                if (nazgrim->IsAlive() && !nazgrim->IsInCombat())
                    DoZoneInCombat(nazgrim);
    }
};

// 143494 - Sundering Blow
class spell_general_nazgrim_sundering_blow : public SpellScript
{
    void HandleEnergize(SpellEffIndex /*effIndex*/)
    {
        // 5 rage per Sundering Blow stack on the target
        uint8 stacks = 1;
        if (Unit* victim = GetCaster()->GetVictim())
            if (Aura const* aura = victim->GetAura(SPELL_SUNDERING_BLOW))
                stacks = aura->GetStackAmount();

        SetEffectValue(GetEffectValue() * stacks);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_general_nazgrim_sundering_blow::HandleEnergize, EFFECT_2, SPELL_EFFECT_ENERGIZE);
    }
};

// 143713 - Heroic Shockwave
class spell_general_nazgrim_heroic_shockwave_force : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The Aftershocks start at players, ranged ones (beyond 15 yards) when there are enough of them
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer(); });

        Unit* caster = GetCaster();
        std::list<WorldObject*> ranged;
        for (WorldObject* target : targets)
            if (!caster->IsWithinDist(target, 15.0f))
                ranged.push_back(target);

        if (ranged.size() >= std::max<uint32>(GetSpellInfo()->MaxAffectedTargets, 1))
            targets.swap(ranged);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_general_nazgrim_heroic_shockwave_force::FilterTargets, EFFECT_0,
            TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 143593 - Defensive Stance
class spell_general_nazgrim_defensive_stance : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        // The attacker under Sundering Blow does not feed Nazgrim's rage; the 1 s proc cooldown is in the spell data
        Unit* actor = eventInfo.GetActor();
        return actor && !actor->HasAura(SPELL_SUNDERING_BLOW);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_general_nazgrim_defensive_stance::CheckProc);
    }
};

// 143501 - Kor'kron Banner
class spell_general_nazgrim_korkron_banner : public SpellScript
{
    void HandleSummon(SpellEffIndex effIndex)
    {
        // The summon properties (830) make the banner a guardian, whose level and health would follow Nazgrim's:
        // summon a plain creature that lasts as long as the spell
        PreventHitDefaultEffect(effIndex);

        WorldLocation const* dest = GetHitDest();
        if (!dest)
            return;

        int32 duration = GetSpellInfo()->GetDuration();
        GetCaster()->SummonCreature(NPC_KORKRON_BANNER, *dest, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(duration > 0 ? duration : 60000));
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_general_nazgrim_korkron_banner::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

// 143433 - Unstable Blink
class spell_general_nazgrim_unstable_blink : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        // Somewhere on a circle around the middle of the room instead of next to the caster
        Unit* caster = GetCaster();
        float angle = frand(0.0f, 2.0f * float(M_PI));
        float x = NazgrimRoomCenterPos.GetPositionX() + NAZGRIM_BLINK_DISTANCE_FROM_CENTER * std::cos(angle);
        float y = NazgrimRoomCenterPos.GetPositionY() + NAZGRIM_BLINK_DISTANCE_FROM_CENTER * std::sin(angle);
        float z = NazgrimRoomCenterPos.GetPositionZ() + 1.0f;
        caster->UpdateGroundPositionZ(x, y, z);

        dest.Relocate({ x, y, z, caster->GetOrientation() });
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_general_nazgrim_unstable_blink::SetDest, EFFECT_0, TARGET_DEST_CASTER_RADIUS);
    }
};

void AddSC_boss_general_nazgrim()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_general_nazgrim);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_general_nazgrim_korkron_ironblade);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_general_nazgrim_korkron_arcweaver);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_general_nazgrim_korkron_assassin);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_general_nazgrim_korkron_warshaman);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_general_nazgrim_korkron_sniper);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_general_nazgrim_healing_tide_totem);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_general_nazgrim_aftershock);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_general_nazgrim_ravager);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_general_nazgrim_korkron_banner);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_general_nazgrim_orgrimmar_faithful);

    RegisterSpellScript(spell_general_nazgrim_sundering_blow);
    RegisterSpellScript(spell_general_nazgrim_heroic_shockwave_force);
    RegisterSpellScript(spell_general_nazgrim_defensive_stance);
    RegisterSpellScript(spell_general_nazgrim_korkron_banner);
    RegisterSpellScript(spell_general_nazgrim_unstable_blink);
}
