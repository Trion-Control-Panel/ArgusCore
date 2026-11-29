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
#include "Containers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

#include <algorithm>
#include <vector>

enum ImmerseusSpells
{
    SPELL_BERSERK                   = 145525, // added as an aura: the spell itself is an area effect
    SPELL_ZERO_POWER                = 96301,

    SPELL_SHA_BOLT_AOE              = 143290, // dummy on every enemy, triggers the missile below
    SPELL_SHA_BOLT_MISSILE          = 143293, // missile -> 143295 (damage + summons the Sha Bolt npc)
    SPELL_SHA_SPLASH                = 143297, // periodic damage while standing in a Sha Splash
    SPELL_SHA_SPLASH_AREATRIGGER    = 143298, // areatrigger aura on the Sha Bolt npc

    SPELL_SHA_POOL_AURA             = 143462, // periodic: 143460 damage + 143461 shrink check
    SPELL_SHA_POOL_SHRINK           = 143461,
    SPELL_SHA_POOL_DAMAGE           = 143460,

    SPELL_CORROSIVE_BLAST           = 143436,

    SPELL_SEEPING_SHA               = 143281, // areatrigger aura on the boss
    SPELL_SEEPING_SHA_DAMAGE        = 143286,

    SPELL_SWIRL                     = 143309, // dummy aura on the Swirl Target + areatrigger aura on the boss
    SPELL_SWIRL_AREATRIGGER         = 143410, // areatrigger aura on the ground swirls
    SPELL_SWIRL_DAMAGE              = 143412, // the main swirl beam from the boss
    SPELL_SWIRL_DAMAGE_GROUND       = 143413, // the erupting swirls on the ground

    SPELL_SPLIT                     = 143020,
    SPELL_SPLIT_MISSILE_SHA         = 143022, // -> 143453, summons a Sha Puddle
    SPELL_SPLIT_MISSILE_CONTAMINATED = 143024, // -> 143454, summons a Contaminated Puddle

    SPELL_REFORM                    = 143469,

    SPELL_SHA_RESIDUE               = 143459,
    SPELL_ERUPTING_SHA              = 143498,

    SPELL_CONGEALING                = 143538,
    SPELL_CONGEALING_AURA           = 143540,
    SPELL_PURIFIED_RESIDUE          = 143524,
    SPELL_PURIFIED                  = 143523,
    SPELL_ERUPTING_WATER            = 145377,

    SPELL_SWELLING_CORRUPTION       = 143574, // heroic and above
    SPELL_SHA_CORRUPTION_MISSILE    = 143580, // -> 143581, summons a Congealed Sha
    SPELL_SHA_CORRUPTION            = 143579
};

enum ImmerseusCreatures
{
    NPC_SHA_BOLT                    = 71544,
    NPC_SHA_PUDDLE                  = 71603,
    NPC_CONTAMINATED_PUDDLE         = 71604,
    NPC_PURIFIED_PUDDLE             = 71605,
    NPC_SWIRL                       = 71548,
    NPC_SHA_POOL                    = 71611,
    NPC_CONGEALED_SHA               = 71642
};

// AreaTriggerCreateProperties ids, from the misc values of the SPELL_AURA_AREA_TRIGGER effects
enum ImmerseusAreaTriggers
{
    AT_SEEPING_SHA                  = 1016,
    AT_SHA_SPLASH                   = 1017,
    AT_SWIRL_TARGET                 = 1018,
    AT_SWIRL                        = 1024
};

enum ImmerseusEvents
{
    EVENT_SHA_BOLT                  = 1,
    EVENT_CORROSIVE_BLAST,
    EVENT_SWIRL,
    EVENT_SPLIT,
    EVENT_REFORM,
    EVENT_REFORM_AGGRESSIVE,
    EVENT_CHECK_MELEE,
    EVENT_BERSERK,
    EVENT_SWELLING_CORRUPTION,
    EVENT_COMPLETE_ENCOUNTER
};

enum ImmerseusActions
{
    ACTION_PUDDLE_DIED              = 1,
    ACTION_SPLIT,
    ACTION_REFORM,
    ACTION_MOVE_SWIRL,
    ACTION_MOVE_SHA_BOLT,
    ACTION_SHA_POOL_INCREASE,
    ACTION_SHA_POOL_DECREASE
};

enum ImmerseusMisc
{
    GUID_SHA_POOL                   = 1000, // GetGUID id on the boss (DATA_SWIRL_TARGET is used for the swirl target)
    DATA_SWIRL_TARGET_INDEX         = 1,

    DISPLAY_PURGED                  = 49807
};

enum ImmerseusPhases : uint8
{
    PHASE_IMMERSEUS_BOSS,
    PHASE_IMMERSEUS_ADDS,
    PHASE_IMMERSEUS_DONE
};

constexpr uint32 MAX_PUDDLE_POINTS = 32;
constexpr uint32 MAX_PUDDLES_IN_PHASE = 25;
constexpr uint32 MAX_SWIRL_POINTS = 69;
constexpr uint32 MAX_SWIRL_TARGET_POS = 16;
constexpr float PUDDLE_REACH_DISTANCE = 30.0f;
constexpr float SWIRL_BEAM_WIDTH = 10.0f;

Position const PuddlePos[MAX_PUDDLE_POINTS] =
{
    { 1455.601318f, 661.137329f, 246.85f },
    { 1461.414551f, 663.377380f, 246.86f },
    { 1474.600830f, 670.615051f, 246.86f },
    { 1488.301758f, 681.498596f, 246.84f },
    { 1507.742065f, 700.772583f, 246.84f },
    { 1513.817261f, 711.771057f, 246.84f },
    { 1519.040283f, 723.025330f, 246.84f },
    { 1522.439209f, 735.315369f, 246.84f },
    { 1523.098755f, 758.624695f, 246.84f },
    { 1522.009155f, 773.242310f, 246.84f },
    { 1518.275269f, 785.543518f, 246.84f },
    { 1511.928223f, 796.272034f, 246.84f },
    { 1491.666260f, 816.293823f, 246.84f },
    { 1481.050903f, 824.383911f, 246.84f },
    { 1469.224731f, 829.512512f, 246.84f },
    { 1459.451416f, 830.224121f, 246.84f },
    { 1447.282104f, 831.876282f, 246.84f },
    { 1432.209229f, 832.271667f, 246.84f },
    { 1415.996948f, 830.680725f, 246.84f },
    { 1400.198120f, 823.627197f, 246.84f },
    { 1377.474243f, 803.850769f, 246.84f },
    { 1368.328491f, 789.614624f, 246.84f },
    { 1364.697388f, 780.012390f, 246.84f },
    { 1361.294556f, 767.282104f, 246.84f },
    { 1360.805664f, 745.632629f, 246.76f },
    { 1361.920898f, 736.954041f, 246.84f },
    { 1365.434937f, 720.942383f, 246.84f },
    { 1372.835083f, 707.264648f, 246.84f },
    { 1391.068726f, 684.659241f, 246.84f },
    { 1397.286499f, 678.322754f, 246.84f },
    { 1409.754395f, 669.343140f, 246.86f },
    { 1420.205566f, 665.879211f, 246.86f }
};

Position const SwirlPos[MAX_SWIRL_POINTS] =
{
    { 1487.464111f, 820.573914f, 246.843847f, 2.851097f },
    { 1483.964111f, 821.693237f, 246.843847f, 2.817499f },
    { 1468.896118f, 826.547729f, 246.844167f, 2.909131f },
    { 1456.378662f, 828.710266f, 246.844213f, 2.979382f },
    { 1439.406494f, 830.934082f, 246.844213f, 3.119882f },
    { 1428.211304f, 830.142212f, 246.844213f, 3.263438f },
    { 1418.107788f, 828.381470f, 246.844213f, 3.382557f },
    { 1402.880737f, 823.863464f, 246.844213f, 3.452806f },
    { 1399.085571f, 818.854919f, 246.844213f, 5.294566f },
    { 1411.434082f, 808.112427f, 246.844213f, 0.178134f },
    { 1422.152222f, 809.762329f, 246.844213f, 6.183375f },
    { 1436.858887f, 807.700134f, 246.844213f, 6.088694f },
    { 1444.952026f, 805.963623f, 246.844213f, 6.055098f },
    { 1456.801147f, 795.857666f, 246.844213f, 4.103389f },
    { 1444.532104f, 794.825623f, 246.844213f, 3.352025f },
    { 1429.040283f, 790.880737f, 246.844213f, 3.461982f },
    { 1410.085205f, 775.187012f, 246.845495f, 4.023979f },
    { 1393.301880f, 765.024414f, 246.845495f, 3.208473f },
    { 1391.872559f, 772.953552f, 246.845495f, 1.217052f },
    { 1386.915649f, 784.558105f, 246.845495f, 2.457110f },
    { 1377.011108f, 773.724792f, 246.845495f, 4.243890f },
    { 1364.892334f, 769.258484f, 246.845495f, 2.915258f },
    { 1365.610352f, 785.148743f, 246.845495f, 1.482780f },
    { 1358.791992f, 738.885864f, 246.844656f, 4.736073f },
    { 1360.505127f, 726.221008f, 246.844656f, 4.946821f },
    { 1368.800781f, 712.329407f, 246.844656f, 5.569902f },
    { 1375.536621f, 717.005432f, 246.844656f, 1.611060f },
    { 1373.879883f, 730.299927f, 246.844656f, 1.507213f },
    { 1381.795410f, 733.744568f, 246.844656f, 5.582122f },
    { 1392.619751f, 728.715088f, 246.844656f, 0.435146f },
    { 1400.361694f, 737.273865f, 246.844656f, 0.899404f },
    { 1418.521362f, 716.076782f, 246.845510f, 5.438570f },
    { 1423.970337f, 703.457825f, 246.852407f, 4.885737f },
    { 1415.678589f, 699.607605f, 246.851675f, 2.845447f },
    { 1407.067871f, 695.299500f, 246.848837f, 4.436752f },
    { 1412.809814f, 687.349426f, 246.849600f, 5.649319f },
    { 1417.447632f, 678.563110f, 246.852484f, 4.546707f },
    { 1403.742798f, 676.551514f, 246.853964f, 3.004273f },
    { 1455.166992f, 669.881775f, 246.856405f, 5.796364f },
    { 1469.832886f, 668.007324f, 246.852448f, 0.218726f },
    { 1481.525024f, 673.573853f, 246.858358f, 0.542484f },
    { 1485.030884f, 685.873596f, 246.845449f, 1.868062f },
    { 1475.905518f, 689.903992f, 246.845999f, 3.285270f },
    { 1461.079590f, 687.039856f, 246.851873f, 3.227237f },
    { 1456.446899f, 695.258850f, 246.853765f, 1.281632f },
    { 1463.775757f, 702.528687f, 246.852346f, 0.609680f },
    { 1466.321899f, 710.755859f, 246.847708f, 2.054377f },
    { 1456.144287f, 712.550476f, 246.851980f, 3.062304f },
    { 1473.011597f, 730.861023f, 246.845693f, 1.052557f },
    { 1477.371216f, 738.282532f, 246.845693f, 0.936493f },
    { 1486.354492f, 740.582092f, 246.845693f, 6.141500f },
    { 1488.745972f, 732.226196f, 246.845693f, 4.516599f },
    { 1489.199829f, 722.414978f, 246.845693f, 5.325995f },
    { 1494.694580f, 719.655029f, 246.845693f, 0.362278f },
    { 1500.481445f, 725.311035f, 246.845693f, 0.930383f },
    { 1507.764038f, 733.761292f, 246.845693f, 0.365333f },
    { 1514.580200f, 730.206177f, 246.845693f, 4.822032f },
    { 1512.615112f, 717.166931f, 246.845693f, 4.504382f },
    { 1524.565308f, 764.396484f, 246.844824f, 1.431730f },
    { 1524.019897f, 777.253967f, 246.844824f, 1.813523f },
    { 1516.852417f, 789.461365f, 246.844824f, 2.864211f },
    { 1511.241699f, 781.535645f, 246.844824f, 4.608231f },
    { 1504.731567f, 777.073181f, 246.844824f, 2.320541f },
    { 1494.234131f, 781.758850f, 246.844824f, 3.218513f },
    { 1487.912109f, 779.528564f, 246.844824f, 3.948496f },
    { 1485.296631f, 766.771729f, 246.844824f, 4.492164f },
    { 1478.048706f, 765.134338f, 246.844824f, 2.363299f },
    { 1461.304810f, 787.290466f, 246.845510f, 2.552668f },
    { 1453.450806f, 791.219910f, 246.845510f, 2.833669f }
};

// Circle the Swirl Target travels around the boss
G3D::Vector3 const SwirlTargetPos[MAX_SWIRL_TARGET_POS] =
{
    { 1470.927f, 784.5482f, 246.9319f },
    { 1455.533f, 792.9921f, 247.8354f },
    { 1438.079f, 794.902f,  247.8354f },
    { 1421.223f, 789.9871f, 247.8354f },
    { 1407.53f,  778.9958f, 247.8406f },
    { 1399.086f, 763.6014f, 247.8356f },
    { 1397.177f, 746.1475f, 247.8355f },
    { 1402.091f, 729.2913f, 247.8355f },
    { 1413.083f, 715.5989f, 247.8353f },
    { 1428.477f, 707.1551f, 247.8472f },
    { 1445.931f, 705.2451f, 246.932f  },
    { 1462.787f, 710.16f,   247.84f   },
    { 1476.479f, 721.1512f, 247.5257f },
    { 1484.923f, 736.5457f, 247.8356f },
    { 1486.833f, 753.9997f, 246.9326f },
    { 1481.918f, 770.8559f, 247.8356f }
};

namespace
{
    Creature* GetImmerseus(WorldObject const* searcher)
    {
        if (InstanceScript* instance = searcher->GetInstanceScript())
            return instance->GetCreature(DATA_IMMERSEUS);

        return nullptr;
    }

    // The areatrigger auras need server-side create properties that no 7.3.5 dump provides; skip the cast instead of
    // logging an error for every one of the 69 swirls when they are missing.
    bool HasAreaTriggerData(uint32 createPropertiesId)
    {
        return sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ .Id = createPropertiesId, .IsCustom = false }) != nullptr;
    }

    // True when target stands within width of the ray that starts at origin and points at toward
    bool IsOnRay(WorldObject const* target, Position const& origin, Position const& toward, float width)
    {
        float dist = target->GetExactDist2d(origin);
        float angle = origin.GetAbsoluteAngle(toward);
        return (width * width) >= target->GetExactDist2dSq(origin.GetPositionX() + std::cos(angle) * dist, origin.GetPositionY() + std::sin(angle) * dist);
    }
}

// 71543 - Immerseus
struct boss_immerseus : public BossAI
{
    boss_immerseus(Creature* creature) : BossAI(creature, DATA_IMMERSEUS), _phase(PHASE_IMMERSEUS_BOSS), _corruption(100), _activePuddles(0)
    {
        me->setActive(true);
        me->SetDisableGravity(true);
        SetCombatMovement(false);
    }

    void Reset() override
    {
        if (instance->GetBossState(DATA_IMMERSEUS) == DONE)
        {
            _phase = PHASE_IMMERSEUS_DONE;
            SetPurified();
            return;
        }

        _Reset();

        _phase = PHASE_IMMERSEUS_BOSS;
        _corruption = 100;
        _activePuddles = 0;
        _shaPoolGuid.Clear();
        _swirlTargetGuid.Clear();

        me->SetPowerType(POWER_MANA);
        me->SetMaxPower(POWER_MANA, 100);
        me->SetPower(POWER_MANA, 100);
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->AddAura(SPELL_ZERO_POWER, me);

        me->SetReactState(REACT_DEFENSIVE);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
        me->SetImmuneToPC(false);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void AttackStart(Unit* who) override
    {
        // The puddles follow the boss' walk state, keep it running
        me->SetWalk(false);
        BossAI::AttackStart(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        ScheduleBossPhaseEvents(20s, 10s);
        events.ScheduleEvent(EVENT_BERSERK, 10min);

        if (HasAreaTriggerData(AT_SEEPING_SHA))
            me->AddAura(SPELL_SEEPING_SHA, me);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        DoZoneInCombat();
    }

    void JustSummoned(Creature* summon) override
    {
        // Only the Congealed Sha fights; the puddles, bolts and swirls must not be zoned into combat
        summons.Summon(summon);

        if (summon->GetEntry() == NPC_CONGEALED_SHA && me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        BossAI::SummonedCreatureDespawn(summon);

        if (_phase != PHASE_IMMERSEUS_ADDS || _activePuddles == 0)
            return;

        switch (summon->GetEntry())
        {
            case NPC_SHA_PUDDLE:
            case NPC_CONTAMINATED_PUDDLE:
            case NPC_PURIFIED_PUDDLE:
                break;
            default:
                return;
        }

        if (--_activePuddles > 0)
            return;

        events.RescheduleEvent(EVENT_REFORM, 3s);

        // Remove the aura from the Sha Pool before it despawns, for the shrink animation
        if (Creature* shaPool = ObjectAccessor::GetCreature(*me, _shaPoolGuid))
            shaPool->RemoveAurasDueToSpell(SPELL_SHA_POOL_AURA);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_PUDDLE_DIED:
                if (_corruption > 0)
                    --_corruption;
                break;
            case ACTION_SPLIT:
                Split();
                break;
            case ACTION_REFORM:
                Reform();
                break;
            default:
                break;
        }
    }

    ObjectGuid GetGUID(int32 id) const override
    {
        switch (id)
        {
            case GUID_SHA_POOL:
                return _shaPoolGuid;
            case DATA_SWIRL_TARGET:
                return _swirlTargetGuid;
            default:
                return ObjectGuid::Empty;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage < me->GetHealth())
            return;

        // Immerseus never dies: at zero health it splits, the encounter ends when the corruption is gone
        damage = 0;

        if (_phase != PHASE_IMMERSEUS_BOSS || _corruption == 0)
            return;

        _phase = PHASE_IMMERSEUS_ADDS;

        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        me->CastStop();
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);

        summons.DespawnEntry(NPC_SWIRL_TARGET);
        summons.DespawnEntry(NPC_SWIRL);
        _swirlTargetGuid.Clear();

        events.CancelEvent(EVENT_SHA_BOLT);
        events.CancelEvent(EVENT_CORROSIVE_BLAST);
        events.CancelEvent(EVENT_SWIRL);
        events.CancelEvent(EVENT_CHECK_MELEE);
        events.CancelEvent(EVENT_SWELLING_CORRUPTION);

        events.ScheduleEvent(EVENT_SPLIT, 100ms);

        summons.DoAction(ACTION_MOVE_SHA_BOLT, EntryCheckPredicate(NPC_SHA_BOLT));
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BERSERK:
                    me->AddAura(SPELL_BERSERK, me);
                    break;
                case EVENT_CHECK_MELEE:
                    if (Unit* victim = me->GetVictim())
                        if (!me->IsWithinMeleeRange(victim))
                            DoCast(victim, SPELL_CORROSIVE_BLAST);
                    events.Repeat(5s);
                    break;
                case EVENT_SHA_BOLT:
                    DoCastAOE(SPELL_SHA_BOLT_AOE);
                    events.Repeat(7s, 20s);
                    break;
                case EVENT_CORROSIVE_BLAST:
                    DoCastVictim(SPELL_CORROSIVE_BLAST);
                    events.Repeat(35s, 40s);
                    break;
                case EVENT_SWIRL:
                    StartSwirl();
                    events.Repeat(50s);
                    break;
                case EVENT_SPLIT:
                    DoCastSelf(SPELL_SPLIT);
                    break;
                case EVENT_REFORM:
                    DoCastSelf(SPELL_REFORM);
                    break;
                case EVENT_REFORM_AGGRESSIVE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_SWELLING_CORRUPTION:
                    DoSwellingCorruption();
                    events.Repeat(75s);
                    break;
                case EVENT_COMPLETE_ENCOUNTER:
                    CompleteEncounter();
                    return;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void ScheduleBossPhaseEvents(Milliseconds swirlTimer, Milliseconds firstSwellingCorruption)
    {
        events.ScheduleEvent(EVENT_SHA_BOLT, 6s, 20s);
        events.ScheduleEvent(EVENT_CORROSIVE_BLAST, 10s);
        events.ScheduleEvent(EVENT_SWIRL, swirlTimer);
        events.ScheduleEvent(EVENT_CHECK_MELEE, 5s);

        if (IsHeroicOrHigher())
            events.ScheduleEvent(EVENT_SWELLING_CORRUPTION, firstSwellingCorruption);
    }

    void StartSwirl()
    {
        uint32 index = urand(0, MAX_SWIRL_TARGET_POS - 1);
        Position pos(SwirlTargetPos[index].x, SwirlTargetPos[index].y, SwirlTargetPos[index].z);

        Creature* swirlTarget = me->SummonCreature(NPC_SWIRL_TARGET, pos, TEMPSUMMON_TIMED_DESPAWN, 15s);
        if (!swirlTarget)
            return;

        _swirlTargetGuid = swirlTarget->GetGUID();

        for (Position const& swirlPos : SwirlPos)
            me->SummonCreature(NPC_SWIRL, swirlPos, TEMPSUMMON_TIMED_DESPAWN, 13s);

        swirlTarget->AI()->SetData(DATA_SWIRL_TARGET_INDEX, index);
        DoCast(swirlTarget, SPELL_SWIRL);
    }

    void DoSwellingCorruption()
    {
        int32 stacks = me->GetPower(POWER_MANA) / 2;
        if (stacks <= 0)
            return;

        me->CastSpell(me, SPELL_SWELLING_CORRUPTION, CastSpellExtraArgs(true).AddSpellMod(SPELLVALUE_AURA_STACK, stacks));
    }

    void EnableShaPool(bool enable)
    {
        if (enable)
        {
            Position pos = me->GetPosition();
            pos.m_positionZ += 1.0f;

            if (Creature* shaPool = me->SummonCreature(NPC_SHA_POOL, pos))
                _shaPoolGuid = shaPool->GetGUID();
        }
        else
        {
            summons.DespawnEntry(NPC_SHA_POOL);
            _shaPoolGuid.Clear();
        }
    }

    void Split()
    {
        int32 corruptionLevel = me->GetPower(POWER_MANA);
        if (corruptionLevel <= 0)
        {
            events.ScheduleEvent(EVENT_COMPLETE_ENCOUNTER, 0s);
            return;
        }

        // Share of hostile Sha Puddles and healable Contaminated Puddles
        uint32 shaPuddles = 0;
        if (corruptionLevel >= 80)
            shaPuddles = 20;
        else if (corruptionLevel > 25)
            shaPuddles = uint32(corruptionLevel) / 4;
        else
            shaPuddles = 5;

        std::vector<Position> points(std::begin(PuddlePos), std::end(PuddlePos));
        Trinity::Containers::RandomResize(points, MAX_PUDDLES_IN_PHASE);

        _activePuddles = uint32(points.size());

        uint32 count = 0;
        for (Position const& point : points)
        {
            uint32 spellId = count < shaPuddles ? SPELL_SPLIT_MISSILE_SHA : SPELL_SPLIT_MISSILE_CONTAMINATED;
            me->CastSpell(point, spellId, true);
            ++count;
        }

        if (IsHeroicOrHigher())
        {
            EnableShaPool(true);
            me->RemoveAurasDueToSpell(SPELL_SEEPING_SHA);
        }

        me->RemoveAurasDueToSpell(SPELL_SWELLING_CORRUPTION);
        me->SetImmuneToPC(true, true);

        events.ScheduleEvent(EVENT_REFORM, 60s);
    }

    void Reform()
    {
        me->RemoveAurasDueToSpell(SPELL_SPLIT);

        if (_corruption == 0)
        {
            events.ScheduleEvent(EVENT_COMPLETE_ENCOUNTER, 0s);
            return;
        }

        _phase = PHASE_IMMERSEUS_BOSS;
        _activePuddles = 0;

        summons.DespawnEntry(NPC_SHA_PUDDLE);
        summons.DespawnEntry(NPC_CONTAMINATED_PUDDLE);

        EnableShaPool(false);

        me->SetPower(POWER_MANA, int32(_corruption));
        me->SetHealth(me->CountPctFromMaxHealth(int32(_corruption)));

        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
        me->SetImmuneToPC(false, true);

        if (HasAreaTriggerData(AT_SEEPING_SHA))
            me->AddAura(SPELL_SEEPING_SHA, me);

        ScheduleBossPhaseEvents(48500ms, 17s);
        events.ScheduleEvent(EVENT_REFORM_AGGRESSIVE, 1500ms);
    }

    void SetPurified()
    {
        me->SetDisplayId(DISPLAY_PURGED);
        me->SetReactState(REACT_PASSIVE);
        me->SetFaction(FACTION_FRIENDLY);
    }

    void CompleteEncounter()
    {
        _phase = PHASE_IMMERSEUS_DONE;

        events.Reset();
        summons.DespawnAll();
        _shaPoolGuid.Clear();
        _swirlTargetGuid.Clear();

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        // Tears of the Vale: the instance script resolves the chest of the current difficulty
        ObjectGuid chestGuid = instance->GetGuidData(DATA_TEARS_OF_THE_VALE);
        if (!chestGuid.IsEmpty())
            instance->DoRespawnGameObject(chestGuid, 24h);

        instance->SetBossState(DATA_IMMERSEUS, DONE);

        me->RemoveAllAuras();
        me->AttackStop();
        SetPurified();
        me->GetThreatManager().ClearAllThreat();
        me->CombatStop(true);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
        me->SetImmuneToPC(false);
    }

    uint8 _phase;
    uint32 _corruption;
    uint32 _activePuddles;
    ObjectGuid _shaPoolGuid;
    ObjectGuid _swirlTargetGuid;
};

// Shared movement of the Sha and Contaminated Puddles: walk to Immerseus and act once they reach it
struct npc_immerseus_puddle_base : public ScriptedAI
{
    explicit npc_immerseus_puddle_base(Creature* creature) : ScriptedAI(creature), _checkTimer(2000), _destinationReached(false)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_destinationReached)
            return;

        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }

        _checkTimer = 1000;

        Creature* immerseus = GetImmerseus(me);
        if (!immerseus)
            return;

        if (me->GetExactDist(immerseus) <= PUDDLE_REACH_DISTANCE)
        {
            _destinationReached = true;

            me->GetMotionMaster()->Clear();
            me->StopMoving();

            IncreaseShaPool(immerseus);
            OnReachedImmerseus(immerseus);

            me->DespawnOrUnsummon(100ms);
            return;
        }

        // Not started yet, or stopped by a root or stun
        if (me->movespline->Finalized())
            me->GetMotionMaster()->MovePoint(0, immerseus->GetPosition(), false);
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon(1s);
    }

protected:
    virtual void OnReachedImmerseus(Creature* /*immerseus*/) { }

    bool IsDestinationReached() const { return _destinationReached; }

private:
    void IncreaseShaPool(Creature* immerseus)
    {
        if (!IsHeroicOrHigher())
            return;

        if (Creature* shaPool = ObjectAccessor::GetCreature(*me, immerseus->AI()->GetGUID(GUID_SHA_POOL)))
            shaPool->AI()->DoAction(ACTION_SHA_POOL_INCREASE);
    }

    uint32 _checkTimer;
    bool _destinationReached;
};

// 71604 - Contaminated Puddle
struct npc_immerseus_contaminated_puddle : public npc_immerseus_puddle_base
{
    explicit npc_immerseus_contaminated_puddle(Creature* creature) : npc_immerseus_puddle_base(creature), _healed(false), _healCheckTimer(1000) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->AddAura(SPELL_CONGEALING, me);
        me->SetHealth(me->CountPctFromMaxHealth(10));
    }

    void UpdateAI(uint32 diff) override
    {
        npc_immerseus_puddle_base::UpdateAI(diff);

        if (_healed || IsDestinationReached())
            return;

        if (_healCheckTimer > diff)
        {
            _healCheckTimer -= diff;
            return;
        }

        _healCheckTimer = 1000;

        if (!me->IsFullHealth())
            return;

        _healed = true;

        me->RemoveAurasDueToSpell(SPELL_CONGEALING);
        me->RemoveAurasDueToSpell(SPELL_CONGEALING_AURA);
        me->AddAura(SPELL_PURIFIED, me);

        DoCastAOE(SPELL_PURIFIED_RESIDUE, true);

        me->UpdateEntry(NPC_PURIFIED_PUDDLE);
    }

protected:
    void OnReachedImmerseus(Creature* immerseus) override
    {
        if (_healed)
            immerseus->AI()->DoAction(ACTION_PUDDLE_DIED);
        else
            DoCastAOE(SPELL_ERUPTING_WATER, true);
    }

private:
    bool _healed;
    uint32 _healCheckTimer;
};

// 71603 - Sha Puddle
struct npc_immerseus_sha_puddle : public npc_immerseus_puddle_base
{
    explicit npc_immerseus_sha_puddle(Creature* creature) : npc_immerseus_puddle_base(creature)
    {
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_CONFUSE, true);

        me->ModifyAuraState(AURA_STATE_RAID_ENCOUNTER, true);
    }

    void JustDied(Unit* killer) override
    {
        DoCastAOE(SPELL_SHA_RESIDUE, true);

        if (Creature* immerseus = GetImmerseus(me))
            immerseus->AI()->DoAction(ACTION_PUDDLE_DIED);

        npc_immerseus_puddle_base::JustDied(killer);
    }

protected:
    void OnReachedImmerseus(Creature* /*immerseus*/) override
    {
        DoCastAOE(SPELL_ERUPTING_SHA, true);
    }
};

// 71544 - Sha Bolt
struct npc_immerseus_sha_bolt : public ScriptedAI
{
    explicit npc_immerseus_sha_bolt(Creature* creature) : ScriptedAI(creature), _checkTimer(1000), _movingToBoss(false)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        if (HasAreaTriggerData(AT_SHA_SPLASH))
            DoCastSelf(SPELL_SHA_SPLASH_AREATRIGGER, true);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_MOVE_SHA_BOLT || _movingToBoss)
            return;

        _movingToBoss = true;

        if (Creature* immerseus = GetImmerseus(me))
            me->GetMotionMaster()->MoveFollow(immerseus, 0.0f);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_movingToBoss)
            return;

        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }

        _checkTimer = 1000;

        if (Creature* immerseus = GetImmerseus(me))
        {
            if (me->GetExactDist(immerseus) <= PUDDLE_REACH_DISTANCE)
            {
                _movingToBoss = false;
                me->GetMotionMaster()->Clear();
                me->DespawnOrUnsummon(100ms);
            }
        }
    }

private:
    uint32 _checkTimer;
    bool _movingToBoss;
};

// 71550 - Swirl Target
struct npc_immerseus_swirl_target : public ScriptedAI
{
    explicit npc_immerseus_swirl_target(Creature* creature) : ScriptedAI(creature), _index(0)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
        me->SetImmuneToPC(true);
        me->SetDisableGravity(true);
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type == DATA_SWIRL_TARGET_INDEX && value < MAX_SWIRL_TARGET_POS)
            _index = value;
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_MOVE_SWIRL)
            return;

        uint32 index = _index;
        me->GetMotionMaster()->LaunchMoveSpline([index](Movement::MoveSplineInit& init)
        {
            // One full lap around the boss, starting from the spawn point
            for (int32 i = int32(index); i >= 0; --i)
                init.Path().push_back(SwirlTargetPos[i]);

            for (uint32 i = MAX_SWIRL_TARGET_POS - 1; i > index; --i)
                init.Path().push_back(SwirlTargetPos[i]);

            init.SetCyclic();
            init.SetSmooth();
            init.SetFly();
            init.SetVelocity(15.0f);
        });
    }

private:
    uint32 _index;
};

// 71548 - Swirl
struct npc_immerseus_swirl : public ScriptedAI
{
    explicit npc_immerseus_swirl(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
        me->SetImmuneToPC(true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        if (HasAreaTriggerData(AT_SWIRL))
            DoCastSelf(SPELL_SWIRL_AREATRIGGER);

        me->GetMotionMaster()->MoveRandom(100.0f);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71611 - Sha Pool
struct npc_immerseus_sha_pool : public ScriptedAI
{
    static constexpr float MAX_SCALE = 200.0f;
    static constexpr float MIN_SCALE = 30.0f;

    explicit npc_immerseus_sha_pool(Creature* creature) : ScriptedAI(creature), _scale(MIN_SCALE)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetObjectScale(_scale);
        DoCastSelf(SPELL_SHA_POOL_AURA, true);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_SHA_POOL_INCREASE)
            _scale = std::min(_scale + 5.0f, MAX_SCALE);
        else if (action == ACTION_SHA_POOL_DECREASE)
            _scale = std::max(_scale - 10.0f, MIN_SCALE);
        else
            return;

        me->SetObjectScale(_scale);
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    float _scale;
};

// 143290 - Sha Bolt
class spell_immerseus_sha_bolt_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHA_BOLT_MISSILE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_SHA_BOLT_MISSILE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_sha_bolt_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143020 - Split
class spell_immerseus_split : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Creature* caster = GetCaster()->ToCreature())
            if (caster->IsAIEnabled())
                caster->AI()->DoAction(ACTION_SPLIT);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_split::HandleScript, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 143469 - Reform
class spell_immerseus_reform : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Creature* caster = GetCaster()->ToCreature())
            if (caster->IsAIEnabled())
                caster->AI()->DoAction(ACTION_REFORM);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_reform::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 143538 - Congealing
// Keeps one stack of 143540 (slow) per 10% health of the Contaminated Puddle, up to 7
class spell_immerseus_congealing : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CONGEALING_AURA });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* owner = GetUnitOwner();
        uint8 stacks = uint8(std::min(int32(owner->GetHealthPct() / 10.0f), 7));

        if (Aura* aura = owner->GetAura(SPELL_CONGEALING_AURA))
        {
            if (stacks == 0)
                aura->Remove();
            else if (aura->GetStackAmount() != stacks)
                aura->SetStackAmount(stacks);
        }
        else if (stacks > 0)
        {
            if (Aura* newAura = owner->AddAura(SPELL_CONGEALING_AURA, owner))
                newAura->SetStackAmount(stacks);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_immerseus_congealing::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 143309 - Swirl
class spell_immerseus_swirl : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* swirlTarget = GetTarget()->ToCreature())
            if (swirlTarget->IsAIEnabled())
                swirlTarget->AI()->DoAction(ACTION_MOVE_SWIRL);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_immerseus_swirl::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 143412 - Swirl
// 143413 - Swirl
// Deals damage on the first tick only; while the aura lasts the player cannot be hit by that swirl again, removed after 4 seconds
class spell_immerseus_swirl_damage : public AuraScript
{
    void HandlePeriodic(AuraEffect const* aurEff)
    {
        if (aurEff->GetTickNumber() > 1)
            PreventDefaultAction();

        if (aurEff->GetTickNumber() * uint32(std::max(aurEff->GetPeriod(), 1)) >= 4000)
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_immerseus_swirl_damage::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 143436 - Corrosive Blast
class spell_immerseus_corrosive_blast : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* target)
        {
            return !target->IsPlayer() || !caster->isInFront(target, float(M_PI) / 6.0f);
        });

        // The tank is always hit
        if (Unit* victim = GetExplTargetUnit())
        {
            targets.remove(victim);
            targets.push_back(victim);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_immerseus_corrosive_blast::FilterTargets, EFFECT_0,
            TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_immerseus_corrosive_blast::FilterTargets, EFFECT_1,
            TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
    }
};

// 143498 - Erupting Sha
// 145377 - Erupting Water
// Damage scales with the puddle's remaining corruption: health for a Sha Puddle, missing health for a Contaminated one
class spell_immerseus_erupting_sha : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        float modDamage = 1.0f;

        switch (caster->GetEntry())
        {
            case NPC_CONTAMINATED_PUDDLE:
            case NPC_PURIFIED_PUDDLE:
                modDamage = (100.0f - caster->GetHealthPct()) / 100.0f;
                break;
            case NPC_SHA_PUDDLE:
                modDamage = caster->GetHealthPct() / 100.0f;
                break;
            default:
                return;
        }

        modDamage = std::clamp(modDamage, 0.1f, 1.0f);
        if (modDamage < 1.0f)
            SetHitDamage(int32(GetHitDamage() * modDamage));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_immerseus_erupting_sha::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 143574 - Swelling Corruption
class spell_immerseus_swelling_corruption : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHA_CORRUPTION_MISSILE, SPELL_SHA_CORRUPTION });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* owner = GetUnitOwner();
        Unit* attacker = eventInfo.GetActor();
        if (!attacker || attacker == owner)
            return;

        owner->CastSpell(owner, SPELL_SHA_CORRUPTION_MISSILE, true);
        owner->CastSpell(attacker, SPELL_SHA_CORRUPTION, true);

        aurEff->GetBase()->ModStackAmount(-1);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_immerseus_swelling_corruption::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 143462 - Sha Pool
class spell_immerseus_sha_pool : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            if (Creature* shaPool = caster->ToCreature())
                if (shaPool->IsAIEnabled())
                    shaPool->AI()->DoAction(ACTION_SHA_POOL_INCREASE);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_immerseus_sha_pool::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 143460 - Sha Pool
// The damage radius follows the pool's current scale
class spell_immerseus_sha_pool_damage : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        float radius = 0.6f * caster->GetObjectScale();
        targets.remove_if([caster, radius](WorldObject* target)
        {
            return caster->GetExactDist2d(target) > radius;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_immerseus_sha_pool_damage::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 143461 - Sha Pool
// Every player standing in the pool shrinks it
class spell_immerseus_sha_pool_shrink : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->IsCreature();
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        float radius = 0.6f * caster->GetObjectScale();
        targets.remove_if([caster, radius](WorldObject* target)
        {
            return !target->IsPlayer() || caster->GetExactDist2d(target) > radius;
        });
    }

    void HandleHit()
    {
        Creature* shaPool = GetCaster()->ToCreature();
        if (shaPool->IsAIEnabled())
            shaPool->AI()->DoAction(ACTION_SHA_POOL_DECREASE);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_immerseus_sha_pool_shrink::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnHit += SpellHitFn(spell_immerseus_sha_pool_shrink::HandleHit);
    }
};

// 143298 - Sha Splash (areatrigger 1017)
struct at_immerseus_sha_splash : public AreaTriggerAI
{
    explicit at_immerseus_sha_splash(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->IsPlayer() && !unit->HasAura(SPELL_SHA_SPLASH))
            unit->CastSpell(unit, SPELL_SHA_SPLASH, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_SHA_SPLASH);
    }
};

// 143410 - Swirl (areatrigger 1024)
struct at_immerseus_swirl : public AreaTriggerAI
{
    explicit at_immerseus_swirl(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->IsPlayer() && !unit->HasAura(SPELL_SWIRL_DAMAGE_GROUND))
            unit->CastSpell(unit, SPELL_SWIRL_DAMAGE_GROUND, true);
    }
};

// 143309 - Swirl (areatrigger 1018): hits players on the line from Immerseus through the Swirl Target
struct at_immerseus_swirl_target : public AreaTriggerAI
{
    explicit at_immerseus_swirl_target(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer() || unit->HasAura(SPELL_SWIRL_DAMAGE))
            return;

        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsCreature() || !caster->IsAIEnabled())
            return;

        Creature* swirlTarget = ObjectAccessor::GetCreature(*caster, caster->ToCreature()->AI()->GetGUID(DATA_SWIRL_TARGET));
        if (!swirlTarget)
            return;

        if (IsOnRay(unit, caster->GetPosition(), swirlTarget->GetPosition(), SWIRL_BEAM_WIDTH))
            caster->CastSpell(unit, SPELL_SWIRL_DAMAGE, true);
    }
};

// 143281 - Seeping Sha (areatrigger 1016)
struct at_immerseus_seeping_sha : public AreaTriggerAI
{
    explicit at_immerseus_seeping_sha(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer() || unit->HasAura(SPELL_SEEPING_SHA_DAMAGE))
            return;

        if (Unit* caster = at->GetCaster())
            caster->CastSpell(unit, SPELL_SEEPING_SHA_DAMAGE, true);
    }
};

void AddSC_boss_immerseus()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_immerseus);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_immerseus_contaminated_puddle);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_immerseus_sha_puddle);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_immerseus_sha_bolt);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_immerseus_swirl_target);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_immerseus_swirl);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_immerseus_sha_pool);

    RegisterSpellScript(spell_immerseus_sha_bolt_aoe);
    RegisterSpellScript(spell_immerseus_split);
    RegisterSpellScript(spell_immerseus_reform);
    RegisterSpellScript(spell_immerseus_congealing);
    RegisterSpellScript(spell_immerseus_swirl);
    RegisterSpellScript(spell_immerseus_swirl_damage);
    RegisterSpellScript(spell_immerseus_corrosive_blast);
    RegisterSpellScript(spell_immerseus_erupting_sha);
    RegisterSpellScript(spell_immerseus_swelling_corruption);
    RegisterSpellScript(spell_immerseus_sha_pool);
    RegisterSpellScript(spell_immerseus_sha_pool_damage);
    RegisterSpellScript(spell_immerseus_sha_pool_shrink);

    RegisterAreaTriggerAI(at_immerseus_sha_splash);
    RegisterAreaTriggerAI(at_immerseus_swirl);
    RegisterAreaTriggerAI(at_immerseus_swirl_target);
    RegisterAreaTriggerAI(at_immerseus_seeping_sha);
}
