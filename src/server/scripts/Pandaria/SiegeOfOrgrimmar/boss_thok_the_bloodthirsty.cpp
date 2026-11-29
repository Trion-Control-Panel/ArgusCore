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
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

#include <algorithm>
#include <list>
#include <vector>

enum ThokSpells
{
    // Intro
    SPELL_LIGHTNING_CHAIN           = 147987, // Tesla Coil -> Thok while he is chained
    SPELL_KILL_JAILERS              = 147994, // instakill on the Kor'kron Jailers, also removes the Lightning Chain

    SPELL_ZERO_MANA_REGEN           = 96301,
    SPELL_BERSERK                   = 26662,

    SPELL_FEARSOME_ROAR             = 143426, // triggers Panic (143766)
    SPELL_TAIL_LASH                 = 143428,
    SPELL_DEAFENING_SCREECH         = 143343, // effect 2 triggers Acceleration (143411) on Thok
    SPELL_ACCELERATION              = 143411,

    // Forced on the Shock Collar (effect 0, TARGET_UNIT_SRC_AREA_ENTRY), which then casts the damage spell
    SPELL_SHOCK_BLAST_FORCE         = 143706, // -> 143707
    SPELL_CORROSIVE_BLOOD_FORCE     = 143795, // -> 143791
    SPELL_ICY_BLOOD_FORCE           = 143801, // -> 143800
    SPELL_BURNING_BLOOD_FORCE       = 143781, // -> 143782 (dummy) -> 143783 (missile)
    SPELL_BURNING_BLOOD_DUMMY       = 143782,
    SPELL_BURNING_BLOOD_MISSILE     = 143783,

    SPELL_BLOODIED_WOUNDS           = 143451, // periodic dummy, 300 ms
    SPELL_BLOODIED                  = 143452,

    SPELL_BLOOD_FRENZY_KNOCKBACK    = 144067,
    SPELL_BLOOD_FRENZY              = 143440,
    SPELL_BLOOD_FRENZY_SPEED        = 143442,

    SPELL_FIXATE                    = 143445, // 2 s cast, one random enemy

    SPELL_CHOMP_CHECKER             = 126100, // periodic, triggers 126101 (cone dummy)
    SPELL_CHOMP_CHECKER_DUMMY       = 126101,
    SPELL_CHOMP                     = 143465, // the victim casts it on itself, Thok as original caster
    SPELL_CHOMP_PRISONER            = 147996, // control vehicle: the prisoner rides Thok (basepoints = seat + 1)

    SPELL_MENDING                   = 149569, // heroic and above: Thok heals after eating a prisoner

    SPELL_UNLOCKING                 = 143917, // Skeleton Key (item 100948) on a prison

    // Acid / frost / fire breaths
    SPELL_ACID_BREATH               = 143780,
    SPELL_FREEZING_BREATH           = 143773,
    SPELL_SCORCHING_BREATH          = 143767,

    // Prisoners: their spells hit Thok (effect 0, TARGET_UNIT_SRC_AREA_ENTRY) and draw him to them
    SPELL_AKOLIKS_INCANTATION       = 144016,
    SPELL_WATER_OF_PURITY           = 144013,
    SPELL_FIRE_OF_THE_SPIRITS       = 144014,

    // Captive Cave Bat
    SPELL_VAMPIRIC_FRENZY           = 147980,

    // Starved Yeti
    SPELL_WRECKING_BALL_VISUAL      = 147946, // red beam on the destination
    SPELL_WRECKING_BALL             = 147952,
    SPELL_WRECKING_BALL_IMPACT      = 148145
};

enum ThokCreatures
{
    NPC_SHOCK_COLLAR                = 71645,
    NPC_FOOTS_COLLAR                = 73200,
    NPC_KORKRON_JAILER              = 71658, // summoned during Blood Frenzy
    NPC_AKOLIK                      = 71742,
    NPC_SKUMBLADE_CAPTIVE           = 71744,
    NPC_WATERSPEAKER_GORAI          = 71749,
    NPC_INKGILL_CAPTIVE             = 71753,
    NPC_MONTAK                      = 71763,
    NPC_GAI_CHO_REFUGEE             = 71764,
    NPC_CAPTIVE_CAVE_BAT            = 73522, // heroic and above
    NPC_STARVED_YETI_THOK           = 73526  // heroic and above (73184 is the trash yeti of the intro)
};

enum ThokTexts
{
    SAY_DEAFENING_SCREECH           = 0,
    SAY_BLOOD_FRENZY                = 1,

    SAY_PRISONER_DEVOURED           = 0
};

enum ThokEvents
{
    EVENT_FEARSOME_ROAR             = 1,
    EVENT_DEAFENING_SCREECH,
    EVENT_TAIL_LASH,
    EVENT_SHOCK_BLAST,
    EVENT_BLOODIED_CHECK,
    EVENT_BLOOD_FRENZY_INIT,
    EVENT_BLOOD_FRENZY_FIXATE,
    EVENT_BLOOD_FRENZY_MOVE,
    EVENT_BERSERK,

    EVENT_PRISONER_CAST,

    EVENT_WRECKING_BALL,
    EVENT_TESLA_COIL_CHECK
};

enum ThokActions
{
    ACTION_BLOOD_FRENZY             = 1,
    ACTION_SAUROK_OPEN,
    ACTION_YAUNGOL_OPEN,
    ACTION_JINYU_OPEN,
    ACTION_PRISONER_EATEN,
    ACTION_PRISONER_RELEASED,
    ACTION_RELEASE_BEAST
};

enum ThokMisc
{
    DATA_THOK_IS_INTRO              = 1,
    DATA_NPC_NUMBER                 = 2,

    POINT_THOK_POS                  = 1,
    POINT_PRISONER,
    POINT_OUT_OF_PRISON,
    POINT_YETI_JUMP,
    POINT_WRECKING_BALL,

    SEAT_SHOCK_COLLAR               = 0,
    SEAT_RIGHT_FOOT                 = 4,
    SEAT_LEFT_FOOT                  = 5,
    SEAT_FACE                       = 6,

    THOK_POWER_MAX                  = 100,
    BLOODIED_PLAYERS_COUNT_10       = 5,
    BLOODIED_PLAYERS_COUNT_25       = 15,
    SCREECH_TRIPLE_DAMAGE_STACKS    = 30
};

enum ThokPhases : uint8
{
    PHASE_NONE,
    PHASE_NORMAL,
    PHASE_ACID,
    PHASE_FROST,
    PHASE_FIRE,
    PHASE_FRENZY
};

enum ThokPrisoners : uint8
{
    PRISONER_AKOLIK                 = 0,
    PRISONER_GORAI                  = 1,
    PRISONER_MONTAK                 = 2,

    MAX_PRISONERS                   = 3
};

// Thok fills 100 energy in 12 seconds; every stack of Acceleration takes 2 seconds off, down to 1 second
constexpr uint32 ENERGY_UPDATE_TIMER = 500;
constexpr uint32 DEFAULT_ENERGY_REGEN_DURATION = 12000;
constexpr uint32 MINIMUM_ENERGY_REGEN_DURATION = 1000;
constexpr float BLOODIED_RANGE = 10.0f;

constexpr uint32 CAPTIVE_CAVE_BATS_COUNT = 7;
constexpr uint32 WRECKING_BALL_POS_COUNT = 8;
constexpr uint32 SKUMBLADE_CAPTIVE_COUNT = 4;
constexpr uint32 INKGILL_CAPTIVE_COUNT = 5;
constexpr uint32 GAI_CHO_CAPTIVE_COUNT = 3;

Position const CaptiveCaveBatPos[CAPTIVE_CAVE_BATS_COUNT] =
{
    { 1278.523f, -5191.788f, -280.8389f, 2.180029f },
    { 1260.793f, -5212.596f, -276.4608f, 1.922045f },
    { 1263.5f,   -5214.085f, -259.1307f, 1.941185f },
    { 1255.297f, -5211.448f, -259.1628f, 1.874746f },
    { 1280.135f, -5199.753f, -280.7762f, 2.147932f },
    { 1279.668f, -5200.719f, -272.6732f, 2.138875f },
    { 1280.45f,  -5200.299f, -251.0793f, 2.147595f }
};

Position const WreckingBallPos[WRECKING_BALL_POS_COUNT] =
{
    { 1165.089722f, -5056.974121f, -290.45f, 3.885522f },
    { 1136.564819f, -5100.233398f, -290.45f, 4.554421f },
    { 1148.650146f, -5152.220703f, -290.45f, 5.299671f },
    { 1192.260132f, -5181.404297f, -290.45f, 6.273988f },
    { 1245.067261f, -5168.517090f, -290.45f, 0.699406f },
    { 1273.747681f, -5122.564941f, -290.44f, 1.313326f },
    { 1266.348022f, -5071.812500f, -290.50f, 2.079967f },
    { 1219.368896f, -5044.836914f, -290.44f, 3.005437f }
};

Position const ThokPos = { 1183.07f, -5125.92f, -289.94f, 0.58f };
Position const StarvedYetiPos = { 1273.469f, -5200.588f, -232.0436f, 2.026163f };
Position const JailerPos = { 1295.988f, -5050.776f, -290.38f, 3.70f };

// [prisoner][0] in the prison, [1] after the release
Position const PrisonersPos[MAX_PRISONERS][2] =
{
    { { 1311.245f, -5145.018f, -288.02f, 3.118788f }, { 1275.661f, -5124.638f, -290.44f, 2.799044f } }, // Akolik
    { { 1228.625f, -4995.946f, -288.35f, 4.3426f   }, { 1218.651f, -5040.521f, -290.34f, 4.5910f   } }, // Waterspeaker Gorai
    { { 1089.359f, -5087.655f, -288.42f, 6.054901f }, { 1133.783f, -5096.753f, -290.40f, 6.069799f } }  // Montak
};

Position const SkumbladePos[SKUMBLADE_CAPTIVE_COUNT][2] =
{
    { { 1314.161f, -5118.792f, -288.5541f, 2.954293f }, { 1276.336f, -5137.182f, -290.1734f, 2.820425f } },
    { { 1319.276f, -5131.729f, -288.3864f, 2.235062f }, { 1278.192f, -5131.603f, -290.1211f, 2.820425f } },
    { { 1322.847f, -5118.474f, -288.832f,  1.456779f }, { 1273.7095f, -5130.111f, -290.449f, 2.805153f } },
    { { 1318.3f,   -5147.077f, -288.0766f, 3.108934f }, { 1279.9f,   -5121.639f, -290.1472f, 2.799044f } }
};

Position const InkgillPos[INKGILL_CAPTIVE_COUNT][2] =
{
    { { 1231.823f, -5000.554f, -288.4443f, 1.753894f  }, { 1228.401f, -5038.873f, -290.0691f, 4.600235f } },
    { { 1225.957f, -5001.205f, -288.2832f, 1.100402f  }, { 1223.537f, -5038.280f, -290.0912f, 4.591072f } },
    { { 1220.72f,  -4993.896f, -288.1514f, 0.136699f  }, { 1220.93f,  -5037.962f, -290.1045f, 4.591072f } },
    { { 1236.137f, -4996.323f, -288.5711f, 2.5672f    }, { 1217.957f, -5036.330f, -290.0172f, 4.5910f   } },
    { { 1222.25f,  -4997.592f, -288.1912f, 0.5543658f }, { 1214.96f,  -5037.903f, -290.1876f, 4.591072f } }
};

Position const GaichoPos[GAI_CHO_CAPTIVE_COUNT][2] =
{
    { { 1091.905f, -5081.665f, -288.6278f, 5.608939f }, { 1130.083f, -5096.790f, -290.1282f, 6.103397f } },
    { { 1094.582f, -5088.113f, -287.8883f, 5.498443f }, { 1129.364f, -5100.679f, -290.1301f, 6.100343f } },
    { { 1088.113f, -5092.963f, -288.2752f, 5.436639f }, { 1130.882f, -5092.471f, -290.1244f, 6.100343f } }
};

namespace
{
    Creature* GetThok(WorldObject const* searcher)
    {
        if (InstanceScript* instance = searcher->GetInstanceScript())
            return instance->GetCreature(DATA_THOK_THE_BLOODTHIRSTY);

        return nullptr;
    }

    // Players under 50% health that are not bloodied yet
    struct BloodiedSelector
    {
        bool operator()(Unit const* target) const
        {
            return target && target->IsPlayer() && target->GetHealthPct() < 50.0f && !target->HasAura(SPELL_BLOODIED);
        }
    };
}

// 71529 - Thok the Bloodthirsty
struct boss_thok_the_bloodthirsty : public BossAI
{
    boss_thok_the_bloodthirsty(Creature* creature) : BossAI(creature, DATA_THOK_THE_BLOODTHIRSTY), _phase(PHASE_NONE), _isInIntro(true),
        _setupPending(false), _batsReleased(false), _yetiReleased(false), _regenActive(false), _fullPowerReached(false), _energy(0.0f),
        _energyTimer(ENERGY_UPDATE_TIMER), _energyRegenDuration(DEFAULT_ENERGY_REGEN_DURATION), _openedPrisons(0)
    {
        me->setActive(true);
        me->SetBoundingRadius(6.0f);
        me->SetCombatReach(18.0f);

        // Chained in his cage until the instance reports the intro (ACTION_THOK_THE_BLOODTHIRSTY_INTRO)
        SetAttackable(false);
    }

    void Reset() override
    {
        _Reset();

        _phase = PHASE_NONE;
        _fixateGuid.Clear();
        _prisonerGuid.Clear();
        _batsReleased = false;
        _yetiReleased = false;
        _openedPrisons = 0;

        me->SetPowerType(POWER_MANA);
        me->SetMaxPower(POWER_MANA, THOK_POWER_MAX);
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->AddAura(SPELL_ZERO_MANA_REGEN, me);
        _regenActive = false;
        ResetEnergy();

        me->SetReactState(REACT_DEFENSIVE);

        ResetPrisons();
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLOODIED);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        // The collars and the prisoners are summoned from UpdateAI: Reset also runs while the creature is being created
        _setupPending = true;
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        _phase = PHASE_NORMAL;
        _regenActive = true;

        events.ScheduleEvent(EVENT_FEARSOME_ROAR, 11s);
        events.ScheduleEvent(EVENT_TAIL_LASH, 8s);
        events.ScheduleEvent(EVENT_SHOCK_BLAST, 5s);
        events.ScheduleEvent(EVENT_BLOODIED_CHECK, 2s);
        events.ScheduleEvent(EVENT_BERSERK, 10min);

        if (IsHeroicOrHigher())
        {
            for (Position const& pos : CaptiveCaveBatPos)
                me->SummonCreature(NPC_CAPTIVE_CAVE_BAT, pos);

            me->SummonCreature(NPC_STARVED_YETI_THOK, StarvedYetiPos);
        }

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
    }

    void JustSummoned(Creature* summon) override
    {
        // Only the Kor'kron Jailer fights right away; the collars, prisoners and caged beasts stay out of combat
        summons.Summon(summon);

        if (summon->GetEntry() == NPC_KORKRON_JAILER && me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();

        _regenActive = false;
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLOODIED);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_THOK_THE_BLOODTHIRSTY_INTRO:
                KillJailersIntro();
                break;
            case ACTION_BLOOD_FRENZY:
                if (!me->IsEngaged() || _phase == PHASE_NONE || _phase == PHASE_FRENZY)
                    return;
                _phase = PHASE_FRENZY;
                events.ScheduleEvent(EVENT_BLOOD_FRENZY_INIT, 1ms);
                break;
            case ACTION_SAUROK_OPEN:
                OpenPrison(PRISONER_AKOLIK);
                break;
            case ACTION_JINYU_OPEN:
                OpenPrison(PRISONER_GORAI);
                break;
            case ACTION_YAUNGOL_OPEN:
                OpenPrison(PRISONER_MONTAK);
                break;
            default:
                break;
        }
    }

    uint32 GetData(uint32 type) const override
    {
        if (type == DATA_THOK_IS_INTRO)
            return _isInIntro ? 1 : 0;

        return 0;
    }

    // Called by the Chomp aura on Thok when the prisoner has been eaten
    void PrisonerEaten(Creature* prisoner)
    {
        Unit::Kill(me, prisoner);

        if (IsHeroicOrHigher())
            DoCastSelf(SPELL_MENDING, true);

        // Akolik (saurok) gives acid, Waterspeaker Gorai (jinyu) frost, Montak (yaungol) fire
        switch (prisoner->GetEntry())
        {
            case NPC_AKOLIK:
                ContinueAttackingWithPhase(PHASE_ACID);
                break;
            case NPC_WATERSPEAKER_GORAI:
                ContinueAttackingWithPhase(PHASE_FROST);
                break;
            case NPC_MONTAK:
                ContinueAttackingWithPhase(PHASE_FIRE);
                break;
            default:
                ContinueAttackingWithPhase(PHASE_NORMAL);
                break;
        }
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        switch (spellInfo->Id)
        {
            case SPELL_AKOLIKS_INCANTATION:
            case SPELL_WATER_OF_PURITY:
            case SPELL_FIRE_OF_THE_SPIRITS:
                // A freed prisoner draws Thok out of his Blood Frenzy
                if (_phase == PHASE_FRENZY && _prisonerGuid.IsEmpty() && caster->IsCreature())
                    AttackPrisoner(caster->ToCreature());
                break;
            default:
                break;
        }
    }

    void SpellHitTarget(WorldObject* target, SpellInfo const* spellInfo) override
    {
        Unit* unitTarget = target->ToUnit();
        if (!unitTarget)
            return;

        switch (spellInfo->Id)
        {
            case SPELL_FIXATE:
                // Fixate (143445) has its own beam, so no Fixate dummy (146581) is cast
                DoCastSelf(SPELL_BLOOD_FRENZY, true);
                _fixateGuid = unitTarget->GetGUID();
                break;
            case SPELL_CHOMP_CHECKER_DUMMY:
                unitTarget->CastSpell(unitTarget, SPELL_CHOMP, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(me->GetGUID()));
                break;
            default:
                break;
        }
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_DEAFENING_SCREECH)
            ResetEnergy();
    }

    void OnSpellFailed(SpellInfo const* spellInfo) override
    {
        // An interrupted screech restarts the energy bar instead of leaving Thok stuck at full energy
        if (spellInfo->Id == SPELL_DEAFENING_SCREECH)
            ResetEnergy();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_THOK_POS:
                SetAttackable(true);
                break;
            case POINT_PRISONER:
                EatPrisoner();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_setupPending && me->IsInWorld())
        {
            _setupPending = false;
            SummonEncounterNpcs();
        }

        if (!UpdateVictim())
            return;

        UpdateEnergy(diff);

        events.Update(diff);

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
            case EVENT_FEARSOME_ROAR:
                DoBreath();
                events.Repeat(11s);
                break;
            case EVENT_DEAFENING_SCREECH:
                Talk(SAY_DEAFENING_SCREECH);
                if (DoCastAOE(SPELL_DEAFENING_SCREECH) != SPELL_CAST_OK)
                    ResetEnergy();
                break;
            case EVENT_TAIL_LASH:
                DoCastSelf(SPELL_TAIL_LASH);
                events.Repeat(15s);
                break;
            case EVENT_SHOCK_BLAST:
                DoShockBlast();
                events.Repeat(5s);
                break;
            case EVENT_BLOODIED_CHECK:
                DoBloodiedCheck();
                events.Repeat(2s);
                break;
            case EVENT_BLOOD_FRENZY_INIT:
                BloodFrenzyInit();
                events.ScheduleEvent(EVENT_BLOOD_FRENZY_FIXATE, 5s);
                break;
            case EVENT_BLOOD_FRENZY_FIXATE:
                DoCastAOE(SPELL_FIXATE);
                events.ScheduleEvent(EVENT_BLOOD_FRENZY_MOVE, 2s);
                events.Repeat(14s);
                break;
            case EVENT_BLOOD_FRENZY_MOVE:
                BloodFrenzyMove();
                break;
            default:
                break;
        }
    }

private:
    void SetAttackable(bool attackable)
    {
        if (attackable)
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        else
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);

        me->SetImmuneToPC(!attackable);
    }

    void SummonEncounterNpcs()
    {
        if (!me->IsAlive() || instance->GetBossState(DATA_THOK_THE_BLOODTHIRSTY) == DONE)
            return;

        if (Creature* collar = me->SummonCreature(NPC_SHOCK_COLLAR, me->GetPosition()))
            collar->EnterVehicle(me, SEAT_SHOCK_COLLAR);

        if (Creature* collar = me->SummonCreature(NPC_FOOTS_COLLAR, me->GetPosition()))
            collar->EnterVehicle(me, SEAT_RIGHT_FOOT);

        if (Creature* collar = me->SummonCreature(NPC_FOOTS_COLLAR, me->GetPosition()))
            collar->EnterVehicle(me, SEAT_LEFT_FOOT);

        me->SummonCreature(NPC_AKOLIK, PrisonersPos[PRISONER_AKOLIK][0]);
        me->SummonCreature(NPC_WATERSPEAKER_GORAI, PrisonersPos[PRISONER_GORAI][0]);
        me->SummonCreature(NPC_MONTAK, PrisonersPos[PRISONER_MONTAK][0]);

        for (uint32 i = 0; i < SKUMBLADE_CAPTIVE_COUNT; ++i)
            if (Creature* captive = me->SummonCreature(NPC_SKUMBLADE_CAPTIVE, SkumbladePos[i][0]))
                if (captive->IsAIEnabled())
                    captive->AI()->SetData(DATA_NPC_NUMBER, i);

        for (uint32 i = 0; i < INKGILL_CAPTIVE_COUNT; ++i)
            if (Creature* captive = me->SummonCreature(NPC_INKGILL_CAPTIVE, InkgillPos[i][0]))
                if (captive->IsAIEnabled())
                    captive->AI()->SetData(DATA_NPC_NUMBER, i);

        for (uint32 i = 0; i < GAI_CHO_CAPTIVE_COUNT; ++i)
            if (Creature* captive = me->SummonCreature(NPC_GAI_CHO_REFUGEE, GaichoPos[i][0]))
                if (captive->IsAIEnabled())
                    captive->AI()->SetData(DATA_NPC_NUMBER, i);
    }

    void KillJailersIntro()
    {
        if (!_isInIntro)
            return;

        _isInIntro = false;

        me->RemoveAurasDueToSpell(SPELL_LIGHTNING_CHAIN);
        DoCastAOE(SPELL_KILL_JAILERS, true);

        // Thok's cage
        if (GameObject* door = GetClosestGameObjectWithEntry(me, GO_TREX_DOOR, 100.0f))
            door->SetGoState(GO_STATE_ACTIVE);

        me->SetHomePosition(ThokPos);
        me->GetMotionMaster()->MovePoint(POINT_THOK_POS, ThokPos);
    }

    void ResetEnergy()
    {
        _energy = 0.0f;
        _energyTimer = ENERGY_UPDATE_TIMER;
        _fullPowerReached = false;

        uint32 decrease = 0;
        if (Aura const* acceleration = me->GetAura(SPELL_ACCELERATION))
            decrease = acceleration->GetStackAmount() * 2000;

        _energyRegenDuration = decrease + MINIMUM_ENERGY_REGEN_DURATION >= DEFAULT_ENERGY_REGEN_DURATION ?
            MINIMUM_ENERGY_REGEN_DURATION : DEFAULT_ENERGY_REGEN_DURATION - decrease;

        me->SetPower(POWER_MANA, 0);
    }

    void UpdateEnergy(uint32 diff)
    {
        if (!_regenActive)
            return;

        if (_energyTimer > diff)
        {
            _energyTimer -= diff;
            return;
        }

        _energyTimer = ENERGY_UPDATE_TIMER;

        // The screech starts on the update after the bar is full
        if (_energy >= float(THOK_POWER_MAX))
        {
            if (!_fullPowerReached)
            {
                _fullPowerReached = true;
                events.RescheduleEvent(EVENT_DEAFENING_SCREECH, 1ms);
            }
            return;
        }

        _energy = std::min(float(THOK_POWER_MAX), _energy + float(THOK_POWER_MAX) * ENERGY_UPDATE_TIMER / _energyRegenDuration);
        me->SetPower(POWER_MANA, int32(_energy));
    }

    void DoBreath()
    {
        switch (_phase)
        {
            case PHASE_NORMAL:
                DoCastVictim(SPELL_FEARSOME_ROAR);
                break;
            case PHASE_ACID:
                DoCastVictim(SPELL_ACID_BREATH);
                break;
            case PHASE_FROST:
                DoCastVictim(SPELL_FREEZING_BREATH);
                break;
            case PHASE_FIRE:
                DoCastVictim(SPELL_SCORCHING_BREATH);
                break;
            default:
                break;
        }
    }

    void DoShockBlast()
    {
        switch (_phase)
        {
            case PHASE_NORMAL:
                DoCastAOE(SPELL_SHOCK_BLAST_FORCE, true);
                break;
            case PHASE_ACID:
                DoCastAOE(SPELL_CORROSIVE_BLOOD_FORCE, true);
                break;
            case PHASE_FROST:
                DoCastAOE(SPELL_ICY_BLOOD_FORCE, true);
                break;
            case PHASE_FIRE:
                DoCastAOE(SPELL_BURNING_BLOOD_FORCE, true);
                break;
            default:
                break;
        }
    }

    void DoBloodiedCheck()
    {
        std::list<Unit*> targets;
        SelectTargetList(targets, 25, SelectTargetMethod::Random, 0, BloodiedSelector());

        for (Unit* target : targets)
            me->AddAura(SPELL_BLOODIED, target);
    }

    void BloodFrenzyInit()
    {
        Talk(SAY_BLOOD_FRENZY);

        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();

        _regenActive = false;

        events.CancelEvent(EVENT_FEARSOME_ROAR);
        events.CancelEvent(EVENT_TAIL_LASH);
        events.CancelEvent(EVENT_BLOODIED_CHECK);
        events.CancelEvent(EVENT_DEAFENING_SCREECH);

        me->RemoveAurasDueToSpell(SPELL_ACCELERATION);
        ResetEnergy();

        DoCastSelf(SPELL_BLOOD_FRENZY_KNOCKBACK);

        me->SummonCreature(NPC_KORKRON_JAILER, JailerPos);
    }

    void BloodFrenzyMove()
    {
        if (Unit* target = ObjectAccessor::GetUnit(*me, _fixateGuid))
        {
            me->SetFacingToObject(target);
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MoveFollow(target, 0.0f);
        }

        if (!me->HasAura(SPELL_CHOMP_CHECKER))
            me->AddAura(SPELL_CHOMP_CHECKER, me);
    }

    void ResetPrisons()
    {
        for (uint32 data : { DATA_SAUROK_PRISON_1, DATA_SAUROK_PRISON_2, DATA_YAUNGOL_PRISON_1, DATA_YAUNGOL_PRISON_2,
            DATA_JINYU_PRISON_1, DATA_JINYU_PRISON_2 })
            if (GameObject* prison = instance->GetGameObject(data))
                prison->SetGoState(GO_STATE_READY);
    }

    void OpenPrison(ThokPrisoners prisoner)
    {
        if (!me->IsEngaged() || (_openedPrisons & (1 << prisoner)))
            return;

        _openedPrisons |= 1 << prisoner;

        uint32 prisonerEntry = 0;
        uint32 captiveEntry = 0;
        std::pair<uint32, uint32> prisons;
        switch (prisoner)
        {
            case PRISONER_AKOLIK:
                prisonerEntry = NPC_AKOLIK;
                captiveEntry = NPC_SKUMBLADE_CAPTIVE;
                prisons = { DATA_SAUROK_PRISON_1, DATA_SAUROK_PRISON_2 };
                break;
            case PRISONER_GORAI:
                prisonerEntry = NPC_WATERSPEAKER_GORAI;
                captiveEntry = NPC_INKGILL_CAPTIVE;
                prisons = { DATA_JINYU_PRISON_1, DATA_JINYU_PRISON_2 };
                break;
            case PRISONER_MONTAK:
                prisonerEntry = NPC_MONTAK;
                captiveEntry = NPC_GAI_CHO_REFUGEE;
                prisons = { DATA_YAUNGOL_PRISON_1, DATA_YAUNGOL_PRISON_2 };
                break;
            default:
                return;
        }

        for (uint32 data : { prisons.first, prisons.second })
            if (GameObject* prison = instance->GetGameObject(data))
                prison->SetGoState(GO_STATE_ACTIVE);

        summons.DoAction(ACTION_PRISONER_RELEASED, EntryCheckPredicate(prisonerEntry));
        summons.DoAction(ACTION_PRISONER_RELEASED, EntryCheckPredicate(captiveEntry));
    }

    void AttackPrisoner(Creature* prisoner)
    {
        _prisonerGuid = prisoner->GetGUID();

        events.CancelEvent(EVENT_BLOOD_FRENZY_FIXATE);
        events.CancelEvent(EVENT_BLOOD_FRENZY_MOVE);

        me->RemoveAurasDueToSpell(SPELL_CHOMP_CHECKER);
        me->RemoveAurasDueToSpell(SPELL_BLOOD_FRENZY);
        me->RemoveAurasDueToSpell(SPELL_BLOOD_FRENZY_SPEED);

        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(POINT_PRISONER, prisoner->GetPosition());
    }

    void EatPrisoner()
    {
        Creature* prisoner = ObjectAccessor::GetCreature(*me, _prisonerGuid);
        if (!prisoner || !prisoner->IsAlive())
        {
            // The prisoner is gone: go back to the fixate cycle
            _prisonerGuid.Clear();
            events.ScheduleEvent(EVENT_BLOOD_FRENZY_FIXATE, 1s);
            return;
        }

        if (prisoner->IsAIEnabled())
            prisoner->AI()->Talk(SAY_PRISONER_DEVOURED);

        // Control vehicle basepoints are the seat + 1
        prisoner->CastSpell(me, SPELL_CHOMP_PRISONER, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(SEAT_FACE + 1));
    }

    void ContinueAttackingWithPhase(ThokPhases phase)
    {
        _prisonerGuid.Clear();
        _phase = phase;

        me->SetReactState(REACT_AGGRESSIVE);
        me->GetMotionMaster()->Clear();
        if (Unit* victim = me->SelectVictim())
            AttackStart(victim);

        _regenActive = true;

        ReleaseBeast();

        events.ScheduleEvent(EVENT_FEARSOME_ROAR, 11s);
        events.ScheduleEvent(EVENT_TAIL_LASH, 8s);
        events.ScheduleEvent(EVENT_BLOODIED_CHECK, 2s);
    }

    // Heroic and above: the first prisoner eaten frees the cave bats, the second one the yeti
    void ReleaseBeast()
    {
        if (!IsHeroicOrHigher())
            return;

        if (!_batsReleased)
        {
            _batsReleased = true;
            summons.DoAction(ACTION_RELEASE_BEAST, EntryCheckPredicate(NPC_CAPTIVE_CAVE_BAT));
        }
        else if (!_yetiReleased)
        {
            _yetiReleased = true;
            summons.DoAction(ACTION_RELEASE_BEAST, EntryCheckPredicate(NPC_STARVED_YETI_THOK));
        }
    }

    ThokPhases _phase;
    bool _isInIntro;
    bool _setupPending;
    bool _batsReleased;
    bool _yetiReleased;
    bool _regenActive;
    bool _fullPowerReached;
    float _energy;
    uint32 _energyTimer;
    uint32 _energyRegenDuration;
    uint8 _openedPrisons;
    ObjectGuid _fixateGuid;
    ObjectGuid _prisonerGuid;
};

// 73198 - Tesla Coil: chains Thok in his cage until the intro
struct npc_thok_the_bloodthirsty_tesla_coil : public ScriptedAI
{
    npc_thok_the_bloodthirsty_tesla_coil(Creature* creature) : ScriptedAI(creature), _done(false)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_TESLA_COIL_CHECK, 1s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_done)
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_TESLA_COIL_CHECK)
            return;

        // The coils stand 40-70 yards from Thok's spawn point in the cage
        Creature* thok = GetClosestCreatureWithEntry(me, NPC_THOK_THE_BLOODTHIRSTY, 150.0f);
        if (!thok || !thok->IsAIEnabled())
        {
            _events.Repeat(1s);
            return;
        }

        _done = true;
        if (thok->AI()->GetData(DATA_THOK_IS_INTRO))
            DoCast(thok, SPELL_LIGHTNING_CHAIN);
    }

private:
    EventMap _events;
    bool _done;
};

// 71645 - Shock Collar, 73200 - Foots Collar: passengers of Thok, only the Shock Collar casts (forced by Thok)
struct npc_thok_the_bloodthirsty_collar : public ScriptedAI
{
    npc_thok_the_bloodthirsty_collar(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetImmuneToPC(true);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 71742 - Akolik, 71749 - Waterspeaker Gorai, 71763 - Montak
struct npc_thok_the_bloodthirsty_prisoner : public ScriptedAI
{
    npc_thok_the_bloodthirsty_prisoner(Creature* creature) : ScriptedAI(creature), _prisoner(MAX_PRISONERS), _spellId(0)
    {
        me->SetReactState(REACT_PASSIVE);

        switch (me->GetEntry())
        {
            case NPC_AKOLIK:
                _prisoner = PRISONER_AKOLIK;
                _spellId = SPELL_AKOLIKS_INCANTATION;
                break;
            case NPC_WATERSPEAKER_GORAI:
                _prisoner = PRISONER_GORAI;
                _spellId = SPELL_WATER_OF_PURITY;
                break;
            case NPC_MONTAK:
                _prisoner = PRISONER_MONTAK;
                _spellId = SPELL_FIRE_OF_THE_SPIRITS;
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_PRISONER_RELEASED || _prisoner >= MAX_PRISONERS)
            return;

        me->GetMotionMaster()->MovePoint(POINT_OUT_OF_PRISON, PrisonersPos[_prisoner][1]);

        // The reference plays its lines first (3 for Akolik, 1 for the others; no text source has them), then casts
        _events.ScheduleEvent(EVENT_PRISONER_CAST, _prisoner == PRISONER_AKOLIK ? 16s : 6s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_PRISONER_CAST)
        {
            // Riding Thok's mouth: about to be eaten
            if (me->GetVehicle())
                return;

            DoCastSelf(_spellId);
            // Thok may still be busy with another prisoner: keep calling him (Akolik's SmartAI repeated it every 12-15 s)
            _events.Repeat(12s, 15s);
        }
    }

private:
    EventMap _events;
    ThokPrisoners _prisoner;
    uint32 _spellId;
};

// 71744 - Skumblade Captive, 71753 - Inkgill Captive, 71764 - Gai-Cho Refugee
struct npc_thok_the_bloodthirsty_captive : public ScriptedAI
{
    npc_thok_the_bloodthirsty_captive(Creature* creature) : ScriptedAI(creature), _npcNumber(0)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == DATA_NPC_NUMBER)
            _npcNumber = data;
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_PRISONER_RELEASED)
            return;

        switch (me->GetEntry())
        {
            case NPC_SKUMBLADE_CAPTIVE:
                if (_npcNumber < SKUMBLADE_CAPTIVE_COUNT)
                    me->GetMotionMaster()->MovePoint(POINT_OUT_OF_PRISON, SkumbladePos[_npcNumber][1]);
                break;
            case NPC_INKGILL_CAPTIVE:
                if (_npcNumber < INKGILL_CAPTIVE_COUNT)
                    me->GetMotionMaster()->MovePoint(POINT_OUT_OF_PRISON, InkgillPos[_npcNumber][1]);
                break;
            case NPC_GAI_CHO_REFUGEE:
                if (_npcNumber < GAI_CHO_CAPTIVE_COUNT)
                    me->GetMotionMaster()->MovePoint(POINT_OUT_OF_PRISON, GaichoPos[_npcNumber][1]);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    uint32 _npcNumber;
};

// 73522 - Captive Cave Bat (heroic and above): freed after the first prisoner is eaten
struct npc_thok_the_bloodthirsty_captive_cave_bat : public ScriptedAI
{
    npc_thok_the_bloodthirsty_captive_cave_bat(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_RELEASE_BEAST)
            return;

        me->SetReactState(REACT_AGGRESSIVE);
        // Added directly: its effects use TARGET_UNIT_SRC_AREA_ENTRY and would otherwise land on every unit around the bat
        me->AddAura(SPELL_VAMPIRIC_FRENZY, me);
        DoZoneInCombat();
    }
};

// 73526 - Starved Yeti (heroic and above): freed after the second prisoner is eaten, charges across the room
struct npc_thok_the_bloodthirsty_starved_yeti : public ScriptedAI
{
    npc_thok_the_bloodthirsty_starved_yeti(Creature* creature) : ScriptedAI(creature), _released(false)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _events.Reset();
        _nextWreckingBallPos = WreckingBallPos[0];
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_RELEASE_BEAST || _released)
            return;

        _released = true;
        DoZoneInCombat();
        me->GetMotionMaster()->MoveJump(WreckingBallPos[4], 42.0f, 20.0f, POINT_YETI_JUMP);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_YETI_JUMP:
                _events.ScheduleEvent(EVENT_WRECKING_BALL, 4s);
                break;
            case POINT_WRECKING_BALL:
                DoCastSelf(SPELL_WRECKING_BALL_IMPACT, true);
                // 15 seconds stunned by the impact, then 4 more
                _events.ScheduleEvent(EVENT_WRECKING_BALL, 19s);
                break;
            default:
                break;
        }
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_WRECKING_BALL)
            me->GetMotionMaster()->MoveCharge(_nextWreckingBallPos.GetPositionX(), _nextWreckingBallPos.GetPositionY(),
                _nextWreckingBallPos.GetPositionZ(), 42.0f, POINT_WRECKING_BALL);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_WRECKING_BALL)
        {
            SelectWreckingBallPosition();

            if (Creature* trigger = me->SummonCreature(WORLD_TRIGGER, _nextWreckingBallPos, TEMPSUMMON_TIMED_DESPAWN, 6s))
                trigger->AddAura(SPELL_WRECKING_BALL_VISUAL, trigger);

            DoCastSelf(SPELL_WRECKING_BALL);
        }
    }

private:
    // One of the three positions farthest from the yeti
    void SelectWreckingBallPosition()
    {
        std::vector<Position> positions(std::begin(WreckingBallPos), std::end(WreckingBallPos));
        std::sort(positions.begin(), positions.end(), [this](Position const& a, Position const& b)
        {
            return me->GetExactDist2dSq(a) > me->GetExactDist2dSq(b);
        });
        positions.resize(3);

        _nextWreckingBallPos = Trinity::Containers::SelectRandomContainerElement(positions);
    }

    EventMap _events;
    Position _nextWreckingBallPos;
    bool _released;
};

// 143343 - Deafening Screech: triple damage from 30 stacks of Acceleration on heroic and above
class spell_thok_the_bloodthirsty_deafening_screech : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (!caster->GetMap()->IsHeroicOrHigher())
            return;

        if (Aura const* acceleration = caster->GetAura(SPELL_ACCELERATION))
            if (acceleration->GetStackAmount() >= SCREECH_TRIPLE_DAMAGE_STACKS)
                pctMod *= 3.0f;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_thok_the_bloodthirsty_deafening_screech::CalculateDamage);
    }
};

// 143452 - Bloodied
class spell_thok_the_bloodthirsty_bloodied : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BLOODIED_WOUNDS });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_BLOODIED_WOUNDS, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_BLOODIED_WOUNDS);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_thok_the_bloodthirsty_bloodied::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_thok_the_bloodthirsty_bloodied::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 143451 - Bloodied Wounds: ends above 50% health; enough bloodied players close together send Thok into a Blood Frenzy
class spell_thok_the_bloodthirsty_bloodied_wounds : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->GetHealthPct() >= 50.0f)
        {
            target->RemoveAurasDueToSpell(SPELL_BLOODIED);
            return;
        }

        std::list<Player*> players;
        target->GetPlayerListInGrid(players, BLOODIED_RANGE);
        uint32 bloodied = uint32(std::count_if(players.begin(), players.end(), [](Player const* player)
        {
            return player->HasAura(SPELL_BLOODIED);
        }));

        // Is25ManRaid() is false on every 7.3.5 difficulty (14-17): the 10-player count applies
        uint32 required = target->GetMap()->Is25ManRaid() ? BLOODIED_PLAYERS_COUNT_25 : BLOODIED_PLAYERS_COUNT_10;
        if (bloodied < required)
            return;

        if (Creature* thok = GetThok(target))
            if (thok->IsAIEnabled())
                thok->AI()->DoAction(ACTION_BLOOD_FRENZY);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_thok_the_bloodthirsty_bloodied_wounds::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 147996 - Chomp: the prisoner rides Thok for 3 seconds, then is eaten
class spell_thok_the_bloodthirsty_chomp_prisoner : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Creature* thok = GetTarget()->ToCreature();
        Creature* prisoner = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (!thok || !prisoner || !thok->IsAlive() || !prisoner->IsAlive())
            return;

        if (boss_thok_the_bloodthirsty* thokAI = CAST_AI(boss_thok_the_bloodthirsty, thok->AI()))
            thokAI->PrisonerEaten(prisoner);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_thok_the_bloodthirsty_chomp_prisoner::HandleRemove, EFFECT_0, SPELL_AURA_CONTROL_VEHICLE,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 143782 - Burning Blood: the dummy carries the missile in its basepoints
class spell_thok_the_bloodthirsty_burning_blood : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BURNING_BLOOD_MISSILE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_BURNING_BLOOD_MISSILE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_thok_the_bloodthirsty_burning_blood::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143917 - Unlocking (Skeleton Key): opens the prison it is used on, and releases its prisoner during the encounter
class spell_thok_the_bloodthirsty_unlocking : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GameObject* prison = GetHitGObj();
        if (!prison)
            return;

        InstanceScript* instance = prison->GetInstanceScript();
        if (!instance || instance->GetBossState(DATA_THOK_THE_BLOODTHIRSTY) != IN_PROGRESS)
            return;

        Creature* thok = instance->GetCreature(DATA_THOK_THE_BLOODTHIRSTY);
        if (!thok || !thok->IsAIEnabled())
            return;

        switch (prison->GetEntry())
        {
            case GO_SAUROK_PRISON_1:
            case GO_SAUROK_PRISON_2:
                thok->AI()->DoAction(ACTION_SAUROK_OPEN);
                break;
            case GO_YAUNGOL_PRISON_1:
            case GO_YAUNGOL_PRISON_2:
                thok->AI()->DoAction(ACTION_YAUNGOL_OPEN);
                break;
            case GO_JINYU_PRISON_1:
            case GO_JINYU_PRISON_2:
                thok->AI()->DoAction(ACTION_JINYU_OPEN);
                break;
            default:
                break;
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_thok_the_bloodthirsty_unlocking::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 222046 222047 - Saurok Prison, 223005 223006 - Yaungol Prison, 222010 222011 - Jinyu Prison
// The prisons are doors: never let a plain use (or the open-lock of the Skeleton Key) toggle them. Thok opens both halves
// when spell_thok_the_bloodthirsty_unlocking reports the key, and closes them on reset.
struct go_thok_the_bloodthirsty_prison : public GameObjectAI
{
    go_thok_the_bloodthirsty_prison(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* /*player*/) override
    {
        return true;
    }
};

void AddSC_boss_thok_the_bloodthirsty()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_thok_the_bloodthirsty);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_thok_the_bloodthirsty_tesla_coil);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_thok_the_bloodthirsty_collar);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_thok_the_bloodthirsty_prisoner);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_thok_the_bloodthirsty_captive);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_thok_the_bloodthirsty_captive_cave_bat);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_thok_the_bloodthirsty_starved_yeti);

    RegisterSpellScript(spell_thok_the_bloodthirsty_deafening_screech);
    RegisterSpellScript(spell_thok_the_bloodthirsty_bloodied);
    RegisterSpellScript(spell_thok_the_bloodthirsty_bloodied_wounds);
    RegisterSpellScript(spell_thok_the_bloodthirsty_chomp_prisoner);
    RegisterSpellScript(spell_thok_the_bloodthirsty_burning_blood);
    RegisterSpellScript(spell_thok_the_bloodthirsty_unlocking);

    RegisterSiegeOfOrgrimmarGameObjectAI(go_thok_the_bloodthirsty_prison);
}
