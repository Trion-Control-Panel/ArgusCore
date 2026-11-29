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
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "AreaTriggerDataStore.h"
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
#include "TaskScheduler.h"
#include "TemporarySummon.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>

enum MalkorokSpells
{
    SPELL_ZERO_POWER                    = 96301,
    SPELL_ERADICATE                     = 143916, // berserk

    SPELL_ANCIENT_MIASMA                = 142861, // heal absorb on the raid, turns the absorbed healing into Ancient Barrier
    SPELL_ANCIENT_MIASMA_DAMAGE         = 142906,
    SPELL_ANCIENT_MIASMA_CENTER         = 143018, // visual on the central miasma
    SPELL_ANCIENT_MIASMA_GATHER         = 143042, // cast by the outer miasmas when Blood Rage begins
    SPELL_ANCIENT_MIASMA_TO_BOSS        = 143983, // from the outer miasmas to the boss when Blood Rage begins
    SPELL_ANCIENT_MIASMA_RELEASE        = 149440, // cast by the outer miasmas when Blood Rage ends
    SPELL_ANCIENT_MIASMA_EXPEL          = 149443, // from the boss to every miasma when Blood Rage ends
    SPELL_EXPEL_MIASMA                  = 143199,

    SPELL_ANCIENT_BARRIER               = 142862,
    SPELL_WEAK_ANCIENT_BARRIER          = 142863,
    SPELL_MIDDLE_ANCIENT_BARRIER        = 142864,
    SPELL_STRONG_ANCIENT_BARRIER        = 142865,

    SPELL_BLOOD_RAGE                    = 142879, // burns 5 energy per second, melee replaced by 142890
    SPELL_RELENTLESS_ASSAULT            = 143261,
    SPELL_FATAL_STRIKES                 = 146254,

    SPELL_SEISMIC_SLAM                  = 142851,
    SPELL_SEISMIC_SLAM_DAMAGE           = 142849,
    SPELL_SEISMIC_SLAM_SUMMON           = 143586, // heroic and above: summons a Living Corruption

    SPELL_ARCING_SMASH_JUMP             = 142898, // jump to the centre of the room (spell_target_position)
    SPELL_ARCING_SMASH_CHANNEL          = 143805, // the boss' wind-up while the Arcing Smash npc casts
    SPELL_ARCING_SMASH_DAMAGE           = 142815, // cast by the Arcing Smash npc in the direction it faces

    SPELL_BREATH_OF_YSHAARJ             = 142842, // dummy on the Arcing Smash npcs
    SPELL_BREATH_OF_YSHAARJ_DAMAGE      = 142816, // cast by each Arcing Smash npc in the direction it faces

    SPELL_IMPLODING_ENERGY_AURA         = 144069, // visual on the Implosion npc
    SPELL_IMPLODING_ENERGY_DAMAGE       = 142986, // soaked by the players standing in the implosion
    SPELL_IMPLODING_ENERGY_RAID         = 142987, // raid damage when nobody soaked

    SPELL_DISPLACED_ENERGY              = 142913,
    SPELL_DISPLACED_ENERGY_DAMAGE       = 142928,

    SPELL_ESSENCE_OF_YSHAARJ            = 143846, // heroic and above, periodic: 143848
    SPELL_ESSENCE_OF_YSHAARJ_MISSILE    = 143848,
    SPELL_ESSENCE_OF_YSHAARJ_AREATRIGGER = 143850,
    SPELL_ESSENCE_OF_YSHAARJ_DAMAGE     = 143857,
    SPELL_ESSENCE_OF_YSHAARJ_EXPLODE    = 143913,

    SPELL_LANGUISH_AREATRIGGER          = 142989,
    SPELL_LANGUISH                      = 143919
};

enum MalkorokCreatures
{
    NPC_ARCING_SMASH                    = 71455,
    NPC_IMPLOSION                       = 71470,
    NPC_ANCIENT_MIASMA                  = 71513,
    NPC_LIVING_CORRUPTION               = 71644
};

// AreaTriggerCreateProperties ids, from the misc values of 143850 (SPELL_EFFECT_CREATE_AREATRIGGER) and 142989 (SPELL_AURA_AREA_TRIGGER)
enum MalkorokAreaTriggers
{
    AT_ESSENCE_OF_YSHAARJ               = 1048,
    AT_LANGUISH                         = 1051
};

enum MalkorokEvents
{
    EVENT_BERSERK                       = 1,
    EVENT_SEISMIC_SLAM,
    EVENT_ARCING_SMASH,
    EVENT_ARCING_SMASH_END,
    EVENT_BREATH_OF_YSHAARJ,
    EVENT_CLEAR_ARCING_SMASH,
    EVENT_IMPLODING_ENERGY,
    EVENT_BLOOD_RAGE,
    EVENT_DISPLACED_ENERGY,
    EVENT_EXPEL_MIASMA_FALLBACK
};

enum MalkorokActions
{
    ACTION_ENDLESS_RAGE                 = 1,
    ACTION_EXPEL_MIASMA
};

enum MalkorokPhases : uint8
{
    PHASE_NONE                          = 0,
    PHASE_MIGHT_OF_THE_KORKRON,
    PHASE_ENDLESS_RAGE,
    PHASE_EXPEL_MIASMA
};

constexpr int32 MALKOROK_ENERGY_MAX = 100;
constexpr uint32 ENERGY_TICK = 1000;            // ms
constexpr uint32 ENERGY_TICKS_TO_FULL = 140;    // 100 energy in 140 seconds of Might of the Kor'kron
constexpr uint32 EVADE_CHECK_TIMER = 5000;

// Map::Is25ManRaid() is never true on the 7.3.5 raid difficulties, so the 10-player values apply
constexpr uint32 IMPLODING_ENERGY_COUNT_10 = 3;
constexpr uint32 IMPLODING_ENERGY_COUNT_25 = 7;
constexpr uint32 ESSENCE_OF_YSHAARJ_COUNT_10 = 2;
constexpr uint32 ESSENCE_OF_YSHAARJ_COUNT_25 = 5;

constexpr float EVADE_DISTANCE = 45.0f;
constexpr float IMPLODING_ENERGY_MIN_DIST = 20.0f;
constexpr float IMPLODING_ENERGY_MAX_DIST = 30.0f;
constexpr float SEISMIC_SLAM_MIN_DIST = 15.0f;
constexpr float LANGUISH_RANGE = 3.0f;
constexpr float LANGUISH_SEARCH_RANGE = 30.0f;

// Energy at which the abilities of Might of the Kor'kron are used: three Arcing Smashes, then Breath of Y'Shaarj, twice
constexpr float SeismicSlamEnergy[] = { 4.0f, 18.0f, 32.0f, 54.0f, 68.0f, 82.0f };
constexpr float ArcingSmashEnergy[] = { 10.0f, 25.0f, 40.0f, 60.0f, 75.0f, 90.0f };
constexpr float BreathOfYshaarjEnergy[] = { 48.0f, 98.0f };

// Centre of the room, where Malkorok stands
Position const MalkorokCenterPos = { 1914.38f, -4950.57f, -198.96f, 3.77f };

Position const AncientMiasmaPos[] =
{
    { 1914.38f, -4950.57f, -198.96f, 3.77f }, // centre
    { 1897.40f, -4962.41f, -198.86f, 0.54f },
    { 1932.11f, -4961.39f, -198.99f, 2.07f },
    { 1926.67f, -4934.21f, -198.99f, 2.32f }
};

namespace
{
    // The areatrigger spells need server-side create properties that no 7.3.5 dump provides; skip them when missing
    bool HasAreaTriggerData(uint32 createPropertiesId)
    {
        return sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ .Id = createPropertiesId, .IsCustom = false }) != nullptr;
    }

    // The helper npcs are friendly (faction 35) in the template: give them the boss' faction so their spells hit the players
    void SetupBossHelper(Creature* helper, WorldObject* summoner)
    {
        if (Unit* summonerUnit = summoner ? summoner->ToUnit() : nullptr)
            helper->SetFaction(summonerUnit->GetFaction());

        helper->SetReactState(REACT_PASSIVE);
        helper->SetUninteractible(true);
    }
}

// 71454 - Malkorok
struct boss_malkorok : public BossAI
{
    boss_malkorok(Creature* creature) : BossAI(creature, DATA_MALKOROK), _combatAuras(creature), _phase(PHASE_NONE),
        _energyTicks(0), _energyTimer(ENERGY_TICK), _evadeCheckTimer(EVADE_CHECK_TIMER), _seismicSlamCount(0), _arcingSmashCount(0),
        _breathOfYshaarjCount(0)
    {
        me->setActive(true);
    }

    void Reset() override
    {
        _Reset();
        me->RemoveAllAreaTriggers();

        _phase = PHASE_NONE;
        ResetEnergy();
        _evadeCheckTimer = EVADE_CHECK_TIMER;

        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, MALKOROK_ENERGY_MAX);
        me->SetPower(POWER_ENERGY, 0);
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->AddAura(SPELL_ZERO_POWER, me);

        me->RemoveAurasDueToSpell(SPELL_RELENTLESS_ASSAULT);
        me->RemoveAurasDueToSpell(SPELL_BLOOD_RAGE);
        me->RemoveAurasDueToSpell(SPELL_FATAL_STRIKES);
        me->RemoveAurasDueToSpell(SPELL_ESSENCE_OF_YSHAARJ);

        RemoveInstanceAuras();
        SpawnMiasmas();

        me->SetReactState(REACT_DEFENSIVE);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        me->SetReactState(REACT_AGGRESSIVE);
        me->AddAura(SPELL_FATAL_STRIKES, me);

        if (IsHeroicOrHigher() && HasAreaTriggerData(AT_ESSENCE_OF_YSHAARJ))
            DoCastSelf(SPELL_ESSENCE_OF_YSHAARJ, true);

        events.ScheduleEvent(EVENT_BERSERK, 6min);

        StartMightOfTheKorkron();

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        DoZoneInCombat();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        me->RemoveAllAreaTriggers();
        RemoveInstanceAuras();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void JustSummoned(Creature* summon) override
    {
        // Only the Living Corruption fights; the miasmas, smashes and implosions must not be zoned into combat
        summons.Summon(summon);

        if (summon->GetEntry() == NPC_LIVING_CORRUPTION && me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == EVENT_JUMP && _phase == PHASE_MIGHT_OF_THE_KORKRON)
            DoArcingSmash();
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_EXPEL_MIASMA && _phase == PHASE_EXPEL_MIASMA)
            StartMightOfTheKorkron();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (CheckEvade(diff))
            return;

        events.Update(diff);
        UpdateEnergy(diff);
        _combatAuras.UpdateCombatAuras(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_phase == PHASE_ENDLESS_RAGE)
        {
            if (!me->HasAura(SPELL_BLOOD_RAGE))
            {
                // Blood Rage did not go through: try again, the phase only ends once it has burnt all the energy
                DoCastSelf(SPELL_BLOOD_RAGE);
                return;
            }

            if (me->GetPower(POWER_ENERGY) <= 0)
            {
                ExpelMiasma();
                return;
            }
        }

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BERSERK:
                    DoCastAOE(SPELL_ERADICATE);
                    break;
                case EVENT_SEISMIC_SLAM:
                    DoCastAOE(SPELL_SEISMIC_SLAM);
                    break;
                case EVENT_ARCING_SMASH:
                    if (me->GetExactDist2d(MalkorokCenterPos) > 2.0f)
                        DoCastSelf(SPELL_ARCING_SMASH_JUMP);
                    else
                        DoArcingSmash();
                    break;
                case EVENT_ARCING_SMASH_END:
                    if (_phase == PHASE_MIGHT_OF_THE_KORKRON)
                        me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_BREATH_OF_YSHAARJ:
                    DoCastAOE(SPELL_BREATH_OF_YSHAARJ);
                    events.ScheduleEvent(EVENT_CLEAR_ARCING_SMASH, 5s);
                    break;
                case EVENT_CLEAR_ARCING_SMASH:
                    summons.DespawnEntry(NPC_ARCING_SMASH);
                    break;
                case EVENT_IMPLODING_ENERGY:
                    DoImplodingEnergy();
                    break;
                case EVENT_BLOOD_RAGE:
                    StartBloodRage();
                    break;
                case EVENT_DISPLACED_ENERGY:
                    DoCastAOE(SPELL_DISPLACED_ENERGY);
                    events.Repeat(11s);
                    break;
                case EVENT_EXPEL_MIASMA_FALLBACK:
                    // Expel Miasma was interrupted or never finished
                    if (_phase == PHASE_EXPEL_MIASMA)
                        StartMightOfTheKorkron();
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ResetEnergy()
    {
        _energyTicks = 0;
        _energyTimer = ENERGY_TICK;
        _seismicSlamCount = 0;
        _arcingSmashCount = 0;
        _breathOfYshaarjCount = 0;
    }

    // Might of the Kor'kron: the energy fills in 140 seconds and drives the ability rotation; Blood Rage at full energy
    void UpdateEnergy(uint32 diff)
    {
        if (_phase != PHASE_MIGHT_OF_THE_KORKRON || _energyTicks >= ENERGY_TICKS_TO_FULL)
            return;

        if (_energyTimer > diff)
        {
            _energyTimer -= diff;
            return;
        }

        _energyTimer = ENERGY_TICK;
        ++_energyTicks;

        float energy = float(_energyTicks) * float(MALKOROK_ENERGY_MAX) / float(ENERGY_TICKS_TO_FULL);
        me->SetPower(POWER_ENERGY, int32(energy));

        // The abilities are queued as events so that they wait for the current cast instead of being dropped
        if (_seismicSlamCount < std::size(SeismicSlamEnergy) && energy >= SeismicSlamEnergy[_seismicSlamCount])
        {
            ++_seismicSlamCount;
            events.ScheduleEvent(EVENT_SEISMIC_SLAM, 0s);
        }

        if (_arcingSmashCount < std::size(ArcingSmashEnergy) && energy >= ArcingSmashEnergy[_arcingSmashCount])
        {
            ++_arcingSmashCount;
            events.ScheduleEvent(EVENT_ARCING_SMASH, 0s);
        }

        if (_breathOfYshaarjCount < std::size(BreathOfYshaarjEnergy) && energy >= BreathOfYshaarjEnergy[_breathOfYshaarjCount])
        {
            ++_breathOfYshaarjCount;
            events.ScheduleEvent(EVENT_BREATH_OF_YSHAARJ, 0s);
        }

        if (_energyTicks >= ENERGY_TICKS_TO_FULL)
        {
            me->SetPower(POWER_ENERGY, MALKOROK_ENERGY_MAX);
            events.ScheduleEvent(EVENT_BLOOD_RAGE, 0s);
        }
    }

    bool CheckEvade(uint32 diff)
    {
        if (_evadeCheckTimer > diff)
        {
            _evadeCheckTimer -= diff;
            return false;
        }

        _evadeCheckTimer = EVADE_CHECK_TIMER;

        if (me->GetExactDist(me->GetHomePosition()) < EVADE_DISTANCE)
            return false;

        EnterEvadeMode(EvadeReason::Boundary);
        return true;
    }

    void SpawnMiasmas()
    {
        for (Position const& pos : AncientMiasmaPos)
            me->SummonCreature(NPC_ANCIENT_MIASMA, pos);
    }

    void ActivateMiasma(bool activate)
    {
        if (activate)
        {
            DoCastAOE(SPELL_ANCIENT_MIASMA, true);
            DoCastAOE(SPELL_ANCIENT_MIASMA_DAMAGE, true);

            _combatAuras.RegisterCombatAura(SPELL_ANCIENT_MIASMA);
            _combatAuras.RegisterCombatAura(SPELL_ANCIENT_MIASMA_DAMAGE);
        }
        else
        {
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ANCIENT_MIASMA, true);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ANCIENT_MIASMA_DAMAGE, true);

            _combatAuras.UnregisterCombatAura(SPELL_ANCIENT_MIASMA);
            _combatAuras.UnregisterCombatAura(SPELL_ANCIENT_MIASMA_DAMAGE);
        }
    }

    void RemoveInstanceAuras()
    {
        ActivateMiasma(false);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ANCIENT_BARRIER, true);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_LANGUISH, true);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DISPLACED_ENERGY, true);
    }

    void DoArcingSmash()
    {
        Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
        if (!target)
            return;

        // The Arcing Smash npc faces the target from the centre and casts the cone; Breath of Y'Shaarj later follows the same lines
        Position smashPos = MalkorokCenterPos;
        smashPos.SetOrientation(MalkorokCenterPos.GetAbsoluteAngle(target));
        me->SummonCreature(NPC_ARCING_SMASH, smashPos);

        // Stand still facing the smash during the wind-up
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->Clear();
        me->StopMoving();
        me->SetFacingTo(smashPos.GetOrientation());

        DoCastSelf(SPELL_ARCING_SMASH_CHANNEL, true);

        events.ScheduleEvent(EVENT_ARCING_SMASH_END, 3500ms);
        events.ScheduleEvent(EVENT_IMPLODING_ENERGY, 5s);
    }

    // The implosions appear 20-30 yards from the centre, spread around it
    void DoImplodingEnergy()
    {
        uint32 count = me->GetMap()->Is25ManRaid() ? IMPLODING_ENERGY_COUNT_25 : IMPLODING_ENERGY_COUNT_10;
        float firstAngle = frand(0.0f, 2.0f * float(M_PI));
        float angleStep = 2.0f * float(M_PI) / float(count + 1);

        for (uint32 i = 0; i < count; ++i)
        {
            float angle = firstAngle + angleStep * float(i);
            float dist = frand(IMPLODING_ENERGY_MIN_DIST, IMPLODING_ENERGY_MAX_DIST);
            float x = MalkorokCenterPos.GetPositionX() + dist * std::cos(angle);
            float y = MalkorokCenterPos.GetPositionY() + dist * std::sin(angle);
            float z = MalkorokCenterPos.GetPositionZ() + 1.0f;
            me->UpdateGroundPositionZ(x, y, z);

            me->SummonCreature(NPC_IMPLOSION, Position(x, y, z), TEMPSUMMON_TIMED_DESPAWN, 10s);
        }
    }

    void StartMightOfTheKorkron()
    {
        events.CancelEvent(EVENT_EXPEL_MIASMA_FALLBACK);

        bool firstPhase = _phase == PHASE_NONE;
        _phase = PHASE_MIGHT_OF_THE_KORKRON;

        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveAurasDueToSpell(SPELL_BLOOD_RAGE);
        me->AddAura(SPELL_FATAL_STRIKES, me);

        // Every Blood Rage after the first one makes Malkorok stronger
        if (!firstPhase)
            me->AddAura(SPELL_RELENTLESS_ASSAULT, me);

        ResetEnergy();
        me->SetPower(POWER_ENERGY, 0);

        ActivateMiasma(true);
    }

    void StartBloodRage()
    {
        if (_phase != PHASE_MIGHT_OF_THE_KORKRON)
            return;

        _phase = PHASE_ENDLESS_RAGE;

        events.CancelEvent(EVENT_SEISMIC_SLAM);
        events.CancelEvent(EVENT_ARCING_SMASH);
        events.CancelEvent(EVENT_ARCING_SMASH_END);
        events.CancelEvent(EVENT_BREATH_OF_YSHAARJ);
        events.CancelEvent(EVENT_IMPLODING_ENERGY);

        me->SetReactState(REACT_AGGRESSIVE);
        me->RemoveAurasDueToSpell(SPELL_FATAL_STRIKES);

        summons.DoAction(ACTION_ENDLESS_RAGE, EntryCheckPredicate(NPC_ANCIENT_MIASMA));
        ActivateMiasma(false);

        events.ScheduleEvent(EVENT_DISPLACED_ENERGY, 3500ms);

        DoCastSelf(SPELL_BLOOD_RAGE);
    }

    void ExpelMiasma()
    {
        _phase = PHASE_EXPEL_MIASMA;

        events.CancelEvent(EVENT_DISPLACED_ENERGY);

        DoCastAOE(SPELL_ANCIENT_MIASMA_EXPEL, true);
        DoCastSelf(SPELL_EXPEL_MIASMA);

        // OnSpellCast starts the next phase; this only covers a cast that never finishes
        events.ScheduleEvent(EVENT_EXPEL_MIASMA_FALLBACK, 6s);
    }

    SiegeOfOrgrimmar::CombatAuraHelper _combatAuras;
    uint8 _phase;
    uint32 _energyTicks;
    uint32 _energyTimer;
    uint32 _evadeCheckTimer;
    uint32 _seismicSlamCount;
    uint32 _arcingSmashCount;
    uint32 _breathOfYshaarjCount;
};

// 71513 - Ancient Miasma
struct npc_malkorok_ancient_miasma : public ScriptedAI
{
    explicit npc_malkorok_ancient_miasma(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetImmuneToPC(true);
    }

    void Reset() override
    {
        if (IsCenterMiasma() && !me->HasAura(SPELL_ANCIENT_MIASMA_CENTER))
            me->AddAura(SPELL_ANCIENT_MIASMA_CENTER, me);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = 0;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_ENDLESS_RAGE:
                if (IsCenterMiasma())
                    me->RemoveAurasDueToSpell(SPELL_ANCIENT_MIASMA_CENTER);
                else
                {
                    DoCastSelf(SPELL_ANCIENT_MIASMA_TO_BOSS, true);
                    DoCastSelf(SPELL_ANCIENT_MIASMA_GATHER);
                }
                break;
            case ACTION_EXPEL_MIASMA:
                if (IsCenterMiasma())
                    me->AddAura(SPELL_ANCIENT_MIASMA_CENTER, me);
                else
                    DoCastSelf(SPELL_ANCIENT_MIASMA_RELEASE);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    bool IsCenterMiasma() const
    {
        return me->GetExactDist2d(AncientMiasmaPos[0]) <= 2.0f;
    }
};

// 71455 - Arcing Smash
struct npc_malkorok_arcing_smash : public ScriptedAI
{
    explicit npc_malkorok_arcing_smash(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        SetupBossHelper(me, summoner);
        DoCastSelf(SPELL_ARCING_SMASH_DAMAGE);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71470 - Implosion
struct npc_malkorok_implosion : public ScriptedAI
{
    explicit npc_malkorok_implosion(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        SetupBossHelper(me, summoner);
        me->AddAura(SPELL_IMPLODING_ENERGY_AURA, me);

        _scheduler.Schedule(4s, [this](TaskContext /*context*/)
        {
            DoCastAOE(SPELL_IMPLODING_ENERGY_DAMAGE, true);
            me->DespawnOrUnsummon(1s);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 71644 - Living Corruption
struct npc_malkorok_living_corruption : public ScriptedAI
{
    explicit npc_malkorok_living_corruption(Creature* creature) : ScriptedAI(creature), _active(false), _languishTimer(1000)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _scheduler.Schedule(2s, [this](TaskContext /*context*/)
        {
            _active = true;

            if (HasAreaTriggerData(AT_LANGUISH))
                me->AddAura(SPELL_LANGUISH_AREATRIGGER, me);

            me->SetReactState(REACT_AGGRESSIVE);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        if (!_active)
            return;

        if (_languishTimer > diff)
        {
            _languishTimer -= diff;
            return;
        }

        _languishTimer = 1000;
        UpdateLanguish();
    }

private:
    // Languish follows the players within 3 yards and leaves the ones who step away
    void UpdateLanguish()
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, LANGUISH_SEARCH_RANGE);

        for (Player* player : players)
        {
            if (me->GetExactDist(player) <= LANGUISH_RANGE)
            {
                if (!player->HasAura(SPELL_LANGUISH, me->GetGUID()))
                    me->AddAura(SPELL_LANGUISH, player);
            }
            else
                player->RemoveAurasDueToSpell(SPELL_LANGUISH, me->GetGUID());
        }
    }

    TaskScheduler _scheduler;
    bool _active;
    uint32 _languishTimer;
};

// 142851 - Seismic Slam
class spell_malkorok_seismic_slam : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SEISMIC_SLAM_DAMAGE, SPELL_SEISMIC_SLAM_SUMMON });
    }

    // Prefers the players out of melee range; the spell's max target count then picks among them
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([](WorldObject* target) { return !target->IsPlayer(); });

        bool hasRangedTarget = std::any_of(targets.begin(), targets.end(), [caster](WorldObject* target)
        {
            return caster->GetExactDist2d(target) > SEISMIC_SLAM_MIN_DIST;
        });

        if (hasRangedTarget)
            targets.remove_if([caster](WorldObject* target) { return caster->GetExactDist2d(target) <= SEISMIC_SLAM_MIN_DIST; });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), SPELL_SEISMIC_SLAM_DAMAGE, true);

        if (caster->GetMap()->IsHeroicOrHigher())
            caster->CastSpell(GetHitUnit(), SPELL_SEISMIC_SLAM_SUMMON, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_malkorok_seismic_slam::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_malkorok_seismic_slam::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 142842 - Breath of Y'Shaarj
class spell_malkorok_breath_of_yshaarj : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BREATH_OF_YSHAARJ_DAMAGE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        // Each Arcing Smash npc breathes along the line it smashed
        Unit* smash = GetHitUnit();
        smash->CastSpell(smash, SPELL_BREATH_OF_YSHAARJ_DAMAGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_malkorok_breath_of_yshaarj::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 142986 - Imploding Energy
class spell_malkorok_imploding_energy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_IMPLODING_ENERGY_RAID });
    }

    // Nobody soaked the implosion: it hits the whole raid
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            GetCaster()->CastSpell(GetCaster(), SPELL_IMPLODING_ENERGY_RAID, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_malkorok_imploding_energy::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 144069 - Imploding Energy
// Kept as the implosion's visual; its periodic trigger 149306 is not in the 7.3.5 data
class spell_malkorok_imploding_energy_aura : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_malkorok_imploding_energy_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 149443 - Ancient Miasma
class spell_malkorok_ancient_miasma_expel : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Creature* miasma = GetHitCreature())
            if (miasma->IsAIEnabled())
                miasma->AI()->DoAction(ACTION_EXPEL_MIASMA);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_malkorok_ancient_miasma_expel::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 142861 - Ancient Miasma
// Absorbs all healing taken and turns it into an Ancient Barrier, up to the target's maximum health
class spell_malkorok_ancient_miasma : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ANCIENT_BARRIER });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        // Infinite heal absorb, the hook below absorbs every heal
        amount = -1;
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, HealInfo& healInfo, uint32& absorbAmount)
    {
        absorbAmount = healInfo.GetHeal();
    }

    void HandleAfterAbsorb(AuraEffect* /*aurEff*/, HealInfo& /*healInfo*/, uint32& absorbAmount)
    {
        if (!absorbAmount)
            return;

        Unit* owner = GetUnitOwner();
        int32 maxHealth = int32(std::min<uint64>(owner->GetMaxHealth(), uint64(std::numeric_limits<int32>::max())));

        if (AuraEffect* barrier = owner->GetAuraEffect(SPELL_ANCIENT_BARRIER, EFFECT_0))
        {
            int32 newAmount = int32(std::min<int64>(int64(barrier->GetAmount()) + absorbAmount, maxHealth));
            if (newAmount != barrier->GetAmount())
                barrier->ChangeAmount(newAmount);
        }
        else
        {
            int32 amount = int32(std::min<int64>(absorbAmount, maxHealth));
            owner->CastSpell(owner, SPELL_ANCIENT_BARRIER, CastSpellExtraArgs(true).AddSpellBP0(amount));
        }
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_malkorok_ancient_miasma::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_HEAL_ABSORB);
        OnEffectAbsorbHeal += AuraEffectAbsorbHealFn(spell_malkorok_ancient_miasma::HandleAbsorb, EFFECT_0);
        AfterEffectAbsorbHeal += AuraEffectAbsorbHealFn(spell_malkorok_ancient_miasma::HandleAfterAbsorb, EFFECT_0);
    }
};

// 142862 - Ancient Barrier
// Shows the weak, middle or strong barrier visual depending on how full the shield is
class spell_malkorok_ancient_barrier : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_WEAK_ANCIENT_BARRIER, SPELL_MIDDLE_ANCIENT_BARRIER, SPELL_STRONG_ANCIENT_BARRIER });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* owner = GetUnitOwner();
        uint64 maxHealth = owner->GetMaxHealth();
        AuraEffect* shield = GetEffect(EFFECT_0);
        if (!maxHealth || !shield)
            return;

        int32 amount = std::max(shield->GetAmount(), 0);
        float pct = 100.0f * float(amount) / float(maxHealth);
        uint32 visualSpellId = pct >= 90.0f ? SPELL_STRONG_ANCIENT_BARRIER : (pct >= 20.0f ? SPELL_MIDDLE_ANCIENT_BARRIER : SPELL_WEAK_ANCIENT_BARRIER);

        if (visualSpellId != _visualSpellId)
        {
            if (_visualSpellId)
                owner->RemoveAurasDueToSpell(_visualSpellId);

            owner->AddAura(visualSpellId, owner);
            _visualSpellId = visualSpellId;
        }

        // The visual's tooltip shows the remaining shield
        if (AuraEffect* visual = owner->GetAuraEffect(_visualSpellId, EFFECT_0))
            if (visual->GetAmount() != amount)
                visual->ChangeAmount(amount);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (_visualSpellId)
            GetTarget()->RemoveAurasDueToSpell(_visualSpellId);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_malkorok_ancient_barrier::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_malkorok_ancient_barrier::HandleRemove, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    uint32 _visualSpellId = 0;
};

// 142913 - Displaced Energy
class spell_malkorok_displaced_energy : public SpellScript
{
    // Never the tank; the spell's max target count picks among the others
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* victim = GetCaster()->GetVictim();
        targets.remove_if([victim](WorldObject* target)
        {
            return !target->IsPlayer() || target == victim;
        });
    }

    void Register() override
    {
        // All effects share the hook, so they are selected together and land on the same players
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_malkorok_displaced_energy::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 142913 - Displaced Energy
// Explodes on the players around the bearer when it expires or is dispelled
class spell_malkorok_displaced_energy_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DISPLACED_ENERGY_DAMAGE });
    }

    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode != AURA_REMOVE_BY_EXPIRE && removeMode != AURA_REMOVE_BY_ENEMY_SPELL)
            return;

        if (!GetCaster())
            return;

        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DISPLACED_ENERGY_DAMAGE, CastSpellExtraArgs(aurEff).SetOriginalCaster(GetCasterGUID()));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_malkorok_displaced_energy_aura::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 143846 - Essence of Y'Shaarj
// Effect 0 launches one essence; effect 2 (its trigger 143847 is not in the 7.3.5 data) launches the others
class spell_malkorok_essence_of_yshaarj : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ESSENCE_OF_YSHAARJ_MISSILE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();

        Unit* owner = GetUnitOwner();
        uint32 count = owner->GetMap()->Is25ManRaid() ? ESSENCE_OF_YSHAARJ_COUNT_25 : ESSENCE_OF_YSHAARJ_COUNT_10;

        for (uint32 i = 1; i < count; ++i)
            owner->CastSpell(owner, SPELL_ESSENCE_OF_YSHAARJ_MISSILE, CastSpellExtraArgs(aurEff));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_malkorok_essence_of_yshaarj::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 143848 - Essence of Y'Shaarj
class spell_malkorok_essence_of_yshaarj_missile : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ESSENCE_OF_YSHAARJ_AREATRIGGER });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        // The missile can still land after a wipe
        InstanceScript* instance = GetCaster()->GetInstanceScript();
        if (!instance || instance->GetBossState(DATA_MALKOROK) != IN_PROGRESS)
            return;

        if (WorldLocation const* dest = GetHitDest())
            GetCaster()->CastSpell(*dest, SPELL_ESSENCE_OF_YSHAARJ_AREATRIGGER, true);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_malkorok_essence_of_yshaarj_missile::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143857 - Essence of Y'Shaarj
class spell_malkorok_essence_of_yshaarj_damage : public SpellScript
{
    void HandleBeforeHit(SpellMissInfo /*missInfo*/)
    {
        // The essence breaks the Ancient Barrier
        if (Unit* target = GetHitUnit())
            target->RemoveAurasDueToSpell(SPELL_ANCIENT_BARRIER);
    }

    void Register() override
    {
        BeforeHit += BeforeSpellHitFn(spell_malkorok_essence_of_yshaarj_damage::HandleBeforeHit);
    }
};

// 143850 - Essence of Y'Shaarj (areatrigger 1048): explodes on the first player who touches it
struct at_malkorok_essence_of_yshaarj : public AreaTriggerAI
{
    explicit at_malkorok_essence_of_yshaarj(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _exploded(false) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (_exploded || !unit->IsPlayer())
            return;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        _exploded = true;
        caster->CastSpell(unit, SPELL_ESSENCE_OF_YSHAARJ_DAMAGE, true);
        caster->CastSpell(at->GetPosition(), SPELL_ESSENCE_OF_YSHAARJ_EXPLODE, true);
        at->Remove();
    }

    void OnUpdate(uint32 /*diff*/) override
    {
        if (_exploded)
            return;

        if (InstanceScript* instance = at->GetInstanceScript())
        {
            if (instance->GetBossState(DATA_MALKOROK) != IN_PROGRESS)
            {
                _exploded = true;
                at->Remove();
            }
        }
    }

private:
    bool _exploded;
};

void AddSC_boss_malkorok()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_malkorok);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_malkorok_ancient_miasma);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_malkorok_arcing_smash);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_malkorok_implosion);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_malkorok_living_corruption);

    RegisterSpellScript(spell_malkorok_seismic_slam);
    RegisterSpellScript(spell_malkorok_breath_of_yshaarj);
    RegisterSpellScript(spell_malkorok_imploding_energy);
    RegisterSpellScript(spell_malkorok_imploding_energy_aura);
    RegisterSpellScript(spell_malkorok_ancient_miasma_expel);
    RegisterSpellScript(spell_malkorok_ancient_miasma);
    RegisterSpellScript(spell_malkorok_ancient_barrier);
    RegisterSpellAndAuraScriptPair(spell_malkorok_displaced_energy, spell_malkorok_displaced_energy_aura);
    RegisterSpellScript(spell_malkorok_essence_of_yshaarj);
    RegisterSpellScript(spell_malkorok_essence_of_yshaarj_missile);
    RegisterSpellScript(spell_malkorok_essence_of_yshaarj_damage);

    RegisterAreaTriggerAI(at_malkorok_essence_of_yshaarj);
}
