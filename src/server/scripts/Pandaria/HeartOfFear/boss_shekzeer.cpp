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
#include "heart_of_fear.h"
#include "Containers.h"
#include "CreatureTextMgr.h"
#include "DB2Structure.h"
#include "GameObject.h"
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

enum ShekzeerTexts
{
    SAY_INTRO                       = 0,    // Players enter the Heart of Fear
    SAY_AGGRO                       = 1,
    SAY_SPELL_CRY                   = 2,    // Cry of Terror
    SAY_SPELL_SERVANT               = 3,    // A player becomes a Servant of the Empress
    SAY_RETREAT                     = 4,    // Phase 2: back into the chamber
    SAY_ADVANCE                     = 5,    // Phase 2 over: out of the chamber
    SAY_POWER                       = 6,    // Close to phase 3
    SAY_WIPE                        = 7,
    SAY_SLAY                        = 8,
    SAY_DEATH                       = 9
};

enum ShekzeerShaTexts
{
    SAY_SHA_DEAD_QUEEN              = 0,    // Empress defeated
    SAY_SHA_LEAVING                 = 1,    // Flying away after the Empress is defeated
    SAY_SHA_LAST_PHASE              = 2,    // Phase 3
    SAY_SHA_PREPARE_ADVANCE         = 3     // Phase 2 is about to end
};

enum ShekzeerCreatures
{
    NPC_SHEKZEER_WINDBLADE          = 63589,
    NPC_SHEKZEER_KORTHIK_REAVER     = 63591,
    NPC_SHEKZEER_DISSONANCE_FIELD   = 62847,
    NPC_SHEKZEER_SHA_OF_FEAR        = 63942,
    NPC_SHEKZEER_STICKY_RESIN       = 63730,
    NPC_SHEKZEER_AMBER_TRAP         = 64351,
    NPC_SHEKZEER_HEART_OF_FEAR      = 63445
};

enum ShekzeerSpells
{
    // Grand Empress Shek'zeer, phase 1
    SPELL_SUMMON_DISSONANCE         = 124856,
    SPELL_CORRUPT_DISSONANCE_FIELD  = 126125,   // Heroic only, force-casts 126121 on one Dissonance Field
    SPELL_SHA_ENERGY_POWER_BURN     = 125296,
    SPELL_SHA_ENERGY_DISSONANCE     = 123819,   // Periodically applies 123627 to every enemy, the fields take it off again
    SPELL_CRY_OF_TERROR             = 123788,   // Periodic 123792 triggered by the target
    SPELL_CRY_OF_TERROR_DAMAGE      = 123792,
    SPELL_EYES_OF_THE_EMPRESS       = 123707,
    SPELL_SERVANT_CHARM             = 123723,   // Charm aura, cast by the Empress on the servant
    SPELL_DREAD_SCREECH             = 123735,

    // Phase 3
    SPELL_SHA_ENERGY                = 125464,
    SPELL_CONSUMING_TERROR          = 124849,
    SPELL_VISIONS_OF_DEMISE         = 124862,
    SPELL_VISIONS_OF_DEMISE_FEAR    = 124863,
    SPELL_CALAMITY                  = 124845,
    SPELL_AMASSING_DARKNESS         = 124842,   // Self aura, periodically triggers 124843
    SPELL_AMASSING_DARKNESS_DAMAGE  = 124844,
    SPELL_HEART_OF_FEAR_SUMMON      = 123846,   // Heroic only

    // Set'thik Windblade
    SPELL_FIXATE                    = 125390,
    SPELL_FIXATE_TAUNT              = 125393,   // Cast by the fixated player on the Windblade
    SPELL_ADD_DISPATCH              = 124077,
    SPELL_ADD_SONIC_BLADE           = 125886,
    SPELL_STICKY_RESIN_MISSILE      = 124092,   // Missile, 124095 summons NPC_SHEKZEER_STICKY_RESIN

    // Sticky Resin
    SPELL_STICKY_RESIN_VISUAL       = 124310,
    SPELL_STICKY_RESIN_DEBUFF       = 124097,
    SPELL_BUBBLING_AMBER            = 125719,   // Two resins merged
    SPELL_AMBER_TRAP                = 125826,
    SPELL_RESIN_SPURT               = 124748,

    // Amber Trap
    SPELL_TRAPPED                   = 125822,
    SPELL_FREEZE_ANIM               = 16245,

    // Kor'thik Reaver
    SPELL_POISON_BOMB               = 124777,
    SPELL_TOXIC_SLIME               = 124807,
    SPELL_POISON_DRENCHED_ARMOR     = 124821,

    // Dissonance Field
    SPELL_DISSONANCE_FIELD_PLAYER   = 123627,
    SPELL_DISSONANCE_FIELD_AREA     = 123184,
    SPELL_DISSONANCE_FIELD_AURA     = 123255,
    SPELL_SONIC_DISCHARGE           = 123504,

    // Sha of Fear
    SPELL_SHA_OF_FEAR_GROWTH        = 124905,
    SPELL_ULTIMATE_CORRUPTION       = 125451,

    // Heart of Fear, heroic
    SPELL_HEART_OF_FEAR_VISUAL      = 123840,
    SPELL_HEART_OF_FEAR_BEAM        = 125638,

    SPELL_SHEKZEER_BONUS            = 132199
};

enum ShekzeerEvents
{
    // Shek'zeer
    EVENT_SHEK_CHANGE_PHASE         = 1,    // End of phase 1 (150 sec) or phase 2 (150 sec)
    EVENT_SHEK_LOAD_PHASE,
    EVENT_SHEK_CLOSE_CHAMBER,
    EVENT_SHEK_DISSONANCE_FIELDS,
    EVENT_SHEK_CORRUPT_FIELD,               // Heroic only
    EVENT_SHEK_CRY_OF_TERROR,
    EVENT_SHEK_EYES_OF_THE_EMPRESS,
    EVENT_SHEK_DREAD_SCREECH,
    EVENT_SHEK_SHA_ENERGY,
    EVENT_SHEK_CONSUMING_TERROR,
    EVENT_SHEK_VISIONS_OF_DEMISE,
    EVENT_SHEK_CALAMITY,
    EVENT_SHEK_AMASSING_DARKNESS,
    EVENT_SHEK_SUMMON_HEART,                // Heroic only
    EVENT_SHEK_BERSERK,

    // Set'thik Windblade / Kor'thik Reaver
    EVENT_ADD_FIXATE,
    EVENT_ADD_DISPATCH,
    EVENT_ADD_SONIC_BLADE,
    EVENT_ADD_STICKY_RESIN,
    EVENT_ADD_POISON_BOMB,
    EVENT_ADD_TOXIC_SLIME,
    EVENT_ADD_POISON_DRENCHED_ARMOR,
    EVENT_ADD_BAND_OF_VALOR,

    // Sha of Fear
    EVENT_SHA_HIDE,
    EVENT_SHA_LEAVE,

    // Heart of Fear
    EVENT_HEART_ATTACK,
    EVENT_HEART_DESTROY
};

enum ShekzeerActions
{
    ACTION_SHA_APPEAR               = 100,
    ACTION_SHA_RETREAT,
    ACTION_SHA_LAST_PHASE,
    ACTION_SHA_WITHDRAW,
    ACTION_SHA_RESET,
    ACTION_AMASSING_DARKNESS_TICK
};

enum ShekzeerPhases
{
    PHASE_SHEK_NONE                 = 0,    // Not engaged yet
    PHASE_SHEK_ONE                  = 1,
    PHASE_SHEK_TWO                  = 2,    // In the chamber, adds fight
    PHASE_SHEK_THREE                = 3
};

enum ShekzeerPoints
{
    POINT_SHEK_CHAMBER              = 1,
    POINT_SHEK_ATTACK               = 2,
    POINT_SHA_LEAVING               = 3,
    POINT_SHA_HIGH                  = 4
};

enum ShekzeerData
{
    DATA_TRAP_TARGET                = 1
};

constexpr Seconds SHEKZEER_PHASE_DURATION = 150s;
constexpr int32 SHEKZEER_MAX_ENERGY = 150;
constexpr uint8 EYES_OF_THE_EMPRESS_MAX_STACKS = 5;      // SpellAuraOptions CumulativeAura of 123707
constexpr uint8 RESIN_GROWTH_FOR_TRAP = 4;
constexpr uint32 DISPLAYID_AMBER_TRAP = 43958;           // creature_template modelid2 of 64351
constexpr float DISSONANCE_FIELD_RADIUS = 7.0f;          // Radius of 123184
constexpr float SHEKZEER_ROOM_RANGE = 300.0f;

Position const ChamberPos   = { -2478.769f, 1068.421f, 573.1021f, 1.570796f };
Position const AttackPos    = { -2478.769f, 1008.200f, 572.8200f, 4.712389f };
Position const ShaLeavePos  = { -2478.520f, 1013.510f, 569.6300f, 4.712389f };
Position const ShaHighPos   = { -2478.520f, 1013.510f, 770.0000f, 4.712389f };

// Index 0 is a Kor'thik Reaver, the others are Set'thik Windblades
Position const AddSpawnLeft[4] =
{
    { -2360.0f, 1014.0f, 575.90f, 3.141593f },
    { -2352.0f, 1014.0f, 575.90f, 3.141593f },
    { -2352.0f, 1006.0f, 575.90f, 3.141593f },
    { -2352.0f, 1022.0f, 575.90f, 3.141593f }
};

Position const AddSpawnRight[4] =
{
    { -2600.0f, 1014.0f, 575.90f, 0.0f },
    { -2608.0f, 1014.0f, 575.90f, 0.0f },
    { -2608.0f, 1006.0f, 575.90f, 0.0f },
    { -2608.0f, 1022.0f, 575.90f, 0.0f }
};

// No creature_text rows are known for these creatures yet: stay silent instead of logging an error per line
static void ShekzeerTalk(Creature* creature, uint8 group)
{
    if (creature && creature->IsAIEnabled() && sCreatureTextMgr->TextExist(creature->GetEntry(), group))
        creature->AI()->Talk(group);
}

static void DespawnCreaturesInRoom(Creature* source, uint32 entry)
{
    std::list<Creature*> creatures;
    source->GetCreatureListWithEntryInGrid(creatures, entry, SHEKZEER_ROOM_RANGE);
    for (Creature* creature : creatures)
        creature->DespawnOrUnsummon();
}

// Band of Valor: one stack per other living add within 8 yards
static void UpdateBandOfValor(Creature* me)
{
    uint8 stacks = 0;
    for (uint32 entry : { NPC_SHEKZEER_WINDBLADE, NPC_SHEKZEER_KORTHIK_REAVER })
    {
        std::list<Creature*> adds;
        me->GetCreatureListWithEntryInGrid(adds, entry, 8.0f);
        for (Creature* add : adds)
            if (add != me && add->IsAlive())
                ++stacks;
    }

    if (!stacks)
    {
        me->RemoveAurasDueToSpell(SPELL_BAND_OF_VALOR);
        return;
    }

    Aura* aura = me->GetAura(SPELL_BAND_OF_VALOR);
    if (!aura)
        aura = me->AddAura(SPELL_BAND_OF_VALOR, me);
    if (aura && aura->GetStackAmount() != stacks)
        aura->SetStackAmount(stacks);
}

// 62837 - Grand Empress Shek'zeer
struct boss_shekzeer : public BossAI
{
    boss_shekzeer(Creature* creature) : BossAI(creature, DATA_SHEKZEER), _phase(PHASE_SHEK_NONE), _cryCount(0), _advanced(false),
        _introDone(false), _powerWarned(false), _evading(false), _idleCheckTimer(0ms), _powerTimer(0ms), _wipeCheckTimer(0ms) { }

    void Reset() override
    {
        _Reset();
        _phase = PHASE_SHEK_NONE;
        _cryCount = 0;
        _advanced = false;
        _introDone = false;
        _powerWarned = false;
        _evading = false;
        _idleCheckTimer = 1s;
        _powerTimer = 0ms;
        _wipeCheckTimer = 0ms;
        _amassingTargets.clear();

        // Waits hidden in her chamber until the way to her is clear
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetDisplayId(DISPLAYID_INVISIBLE);
        // The energy bar only counts down the 150 sec of phase 1
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->SetMaxPower(POWER_ENERGY, SHEKZEER_MAX_ENERGY);
        me->SetPower(POWER_ENERGY, SHEKZEER_MAX_ENERGY);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_introDone && who->IsPlayer() && me->IsWithinDist(who, 240.0f))
        {
            _introDone = true;
            ShekzeerTalk(me, SAY_INTRO);
        }

        BossAI::MoveInLineOfSight(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        if (instance->GetBossState(DATA_SHEKZEER) != IN_PROGRESS)
            return;

        ShekzeerTalk(me, SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();

        _phase = PHASE_SHEK_ONE;
        _wipeCheckTimer = 2s;
        StartPhaseOneEvents();
        events.ScheduleEvent(EVENT_SHEK_BERSERK, IsHeroic() ? 15min : 8min);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            ShekzeerTalk(me, SAY_SLAY);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        ShekzeerTalk(me, SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        CleanupEncounter();

        if (Creature* sha = GetShaOfFear())
            sha->AI()->DoAction(ACTION_SHA_WITHDRAW);

        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                DoCast(player, SPELL_SHEKZEER_BONUS, true);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (_evading || !me->IsAlive())
            return;

        _evading = true;
        if (_phase != PHASE_SHEK_NONE)
            ShekzeerTalk(me, SAY_WIPE);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        CleanupEncounter();
        summons.DespawnAll();

        if (Creature* sha = GetShaOfFear())
            sha->AI()->DoAction(ACTION_SHA_RESET);

        // Respawns hidden in the chamber and comes out again; sets the encounter to FAIL
        _DespawnAtEvade();
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (_phase != PHASE_SHEK_TWO)
            return;

        if (summon->GetEntry() != NPC_SHEKZEER_WINDBLADE && summon->GetEntry() != NPC_SHEKZEER_KORTHIK_REAVER)
            return;

        for (ObjectGuid const& guid : summons)
        {
            if (guid == summon->GetGUID())
                continue;

            if (Creature* add = ObjectAccessor::GetCreature(*me, guid))
                if (add->IsAlive() && (add->GetEntry() == NPC_SHEKZEER_WINDBLADE || add->GetEntry() == NPC_SHEKZEER_KORTHIK_REAVER))
                    return;
        }

        // All adds are dead: phase 2 ends at once
        events.CancelEvent(EVENT_SHEK_CHANGE_PHASE);
        events.CancelEvent(EVENT_SHEK_LOAD_PHASE);
        StartAdvance();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_phase != PHASE_SHEK_ONE)
            return;

        if (!_powerWarned && me->HealthBelowPctDamaged(31, damage))
        {
            _powerWarned = true;
            ShekzeerTalk(me, SAY_POWER);
        }

        if (me->HealthBelowPctDamaged(30, damage))
            StartPhaseThree();
    }

    void DoAction(int32 action) override
    {
        if (!me->IsAlive())
            return;

        switch (action)
        {
            case ACTION_SHEKZEER_COMBAT:
                if (!_advanced && CanAdvance())
                    StartAdvance();
                break;
            case ACTION_AMASSING_DARKNESS_TICK:
                HandleAmassingDarkness();
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_SHEK_CHAMBER:
                if (_phase == PHASE_SHEK_TWO)
                    OnChamberReached();
                break;
            case POINT_SHEK_ATTACK:
                OnAttackPositionReached();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        // Before the pull: come out of the chamber once the trash is dead and Un'sok is defeated
        if (!_advanced)
        {
            if (_idleCheckTimer <= Milliseconds(diff))
            {
                _idleCheckTimer = 2s;
                if (CanAdvance())
                    StartAdvance();
            }
            else
                _idleCheckTimer -= Milliseconds(diff);
            return;
        }

        if (!UpdateVictim())
            return;

        // Not blocked by casts: wipe check, and the phase 1 energy countdown
        if (_wipeCheckTimer > 0ms)
        {
            if (_wipeCheckTimer <= Milliseconds(diff))
            {
                _wipeCheckTimer = 2s;
                if (!HasFreePlayerAlive())
                {
                    EnterEvadeMode(EvadeReason::NoHostiles);
                    return;
                }
            }
            else
                _wipeCheckTimer -= Milliseconds(diff);
        }

        if (_phase == PHASE_SHEK_ONE && _powerTimer > 0ms)
        {
            if (_powerTimer <= Milliseconds(diff))
            {
                _powerTimer = 1s;
                me->ModifyPower(POWER_ENERGY, -1);
            }
            else
                _powerTimer -= Milliseconds(diff);
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            ExecuteShekzeerEvent(eventId);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    bool CheckTrash() const
    {
        return !me->FindNearestCreature(NPC_KORTHIK_WARSINGER, 200.0f)
            && !me->FindNearestCreature(NPC_ZARTHIK_AUGURER, 200.0f)
            && !me->FindNearestCreature(NPC_SETTHIK_WINDBLADE_TRASH, 200.0f);
    }

    bool CanAdvance() const
    {
        return CheckTrash() && instance->CheckRequiredBosses(DATA_SHEKZEER);
    }

    // Wipe once nobody is left who is alive and not a Servant of the Empress
    bool HasFreePlayerAlive() const
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && !player->IsGameMaster() && !player->HasAura(SPELL_SERVANT_CHARM))
                    return true;
        return false;
    }

    Creature* GetShaOfFear() const
    {
        return me->FindNearestCreature(NPC_SHEKZEER_SHA_OF_FEAR, SHEKZEER_ROOM_RANGE);
    }

    // The chamber is not spawned in any reference dump: every use is optional
    void SetChamberState(GOState state)
    {
        if (GameObject* chamber = instance->instance->GetGameObject(instance->GetGuidData(GOB_EMPRESS_CHAMBER)))
            if (chamber->GetGoState() != GO_STATE_DESTROYED)
                chamber->SetGoState(state);
    }

    void StartPhaseOneEvents()
    {
        _cryCount = 0;
        _powerTimer = 1s;
        me->SetPower(POWER_ENERGY, SHEKZEER_MAX_ENERGY);

        events.ScheduleEvent(EVENT_SHEK_DREAD_SCREECH, 6s);
        events.ScheduleEvent(EVENT_SHEK_EYES_OF_THE_EMPRESS, 10s, 15s);
        events.ScheduleEvent(EVENT_SHEK_DISSONANCE_FIELDS, 30s);
        events.ScheduleEvent(EVENT_SHEK_CRY_OF_TERROR, 25s);
        events.ScheduleEvent(EVENT_SHEK_CLOSE_CHAMBER, 5s);
        events.ScheduleEvent(EVENT_SHEK_CHANGE_PHASE, SHEKZEER_PHASE_DURATION);
    }

    void CancelPhaseOneEvents()
    {
        events.CancelEvent(EVENT_SHEK_DREAD_SCREECH);
        events.CancelEvent(EVENT_SHEK_DISSONANCE_FIELDS);
        events.CancelEvent(EVENT_SHEK_CORRUPT_FIELD);
        events.CancelEvent(EVENT_SHEK_CRY_OF_TERROR);
        events.CancelEvent(EVENT_SHEK_CHANGE_PHASE);
        events.CancelEvent(EVENT_SHEK_LOAD_PHASE);
        _powerTimer = 0ms;
    }

    // Out of the chamber: at the first pull, and at the end of every phase 2
    void StartAdvance()
    {
        _advanced = true;
        me->RestoreDisplayId();
        SetChamberState(GO_STATE_ACTIVE);

        if (Creature* sha = GetShaOfFear())
            sha->AI()->DoAction(ACTION_SHA_APPEAR);

        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(POINT_SHEK_ATTACK, AttackPos, true, AttackPos.GetOrientation());
    }

    void OnAttackPositionReached()
    {
        me->SetUninteractible(false);

        if (_phase == PHASE_SHEK_NONE)
        {
            // Waits for the raid to pull her
            me->SetReactState(REACT_DEFENSIVE);
            return;
        }

        if (_phase != PHASE_SHEK_TWO)
            return;

        _phase = PHASE_SHEK_ONE;
        me->SetReactState(REACT_AGGRESSIVE);
        ShekzeerTalk(me, SAY_ADVANCE);
        StartPhaseOneEvents();
    }

    void StartRetreat()
    {
        CancelPhaseOneEvents();
        events.CancelEvent(EVENT_SHEK_EYES_OF_THE_EMPRESS);
        _phase = PHASE_SHEK_TWO;

        me->InterruptNonMeleeSpells(false);
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        ShekzeerTalk(me, SAY_RETREAT);

        if (Creature* sha = GetShaOfFear())
            sha->AI()->DoAction(ACTION_SHA_RETREAT);

        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(POINT_SHEK_CHAMBER, ChamberPos, true, ChamberPos.GetOrientation());
    }

    void OnChamberReached()
    {
        me->SetDisplayId(DISPLAYID_INVISIBLE);
        SetChamberState(GO_STATE_READY);

        for (uint8 i = 0; i < 4; ++i)
        {
            uint32 entry = i ? NPC_SHEKZEER_WINDBLADE : NPC_SHEKZEER_KORTHIK_REAVER;
            me->SummonCreature(entry, AddSpawnLeft[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
            me->SummonCreature(entry, AddSpawnRight[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s);
        }

        events.ScheduleEvent(EVENT_SHEK_CHANGE_PHASE, SHEKZEER_PHASE_DURATION);
    }

    void StartPhaseThree()
    {
        CancelPhaseOneEvents();
        _phase = PHASE_SHEK_THREE;
        me->SetPower(POWER_ENERGY, SHEKZEER_MAX_ENERGY);

        // Eyes of the Empress keeps running in phase 3
        events.ScheduleEvent(EVENT_SHEK_AMASSING_DARKNESS, 2s);
        events.ScheduleEvent(EVENT_SHEK_VISIONS_OF_DEMISE, 6s);
        events.ScheduleEvent(EVENT_SHEK_CALAMITY, 10s);
        events.ScheduleEvent(EVENT_SHEK_SHA_ENERGY, 15s);
        events.ScheduleEvent(EVENT_SHEK_CONSUMING_TERROR, 20s);
        if (IsHeroic())
            events.ScheduleEvent(EVENT_SHEK_SUMMON_HEART, 10s, 15s);

        SetChamberState(GO_STATE_DESTROYED);

        if (Creature* sha = GetShaOfFear())
            sha->AI()->DoAction(ACTION_SHA_LAST_PHASE);
    }

    Unit* SelectCryOfTerrorTarget()
    {
        Unit* victim = me->GetVictim();
        Unit* target = SelectTarget(SelectTargetMethod::Random, 0, [victim](Unit* unit)
        {
            Player* player = unit->ToPlayer();
            if (!player || unit == victim || player->HasAura(SPELL_CRY_OF_TERROR))
                return false;

            ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry();
            return spec && spec->GetFlags().HasFlag(ChrSpecializationFlag::Ranged);
        });

        if (!target)
            target = SelectTarget(SelectTargetMethod::Random, 1, 0.0f, true);

        return target;
    }

    // Every tick of 124842: the afflicted players are hit, and the darkness spreads to one more player
    void HandleAmassingDarkness()
    {
        for (auto itr = _amassingTargets.begin(); itr != _amassingTargets.end();)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, *itr);
            if (!player || !player->IsAlive())
            {
                itr = _amassingTargets.erase(itr);
                continue;
            }

            DoCast(player, SPELL_AMASSING_DARKNESS_DAMAGE, true);
            ++itr;
        }

        std::vector<Player*> candidates;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player* player = ref.GetSource())
                if (player->IsAlive() && !player->IsGameMaster() && !player->HasAura(SPELL_SERVANT_CHARM)
                    && !_amassingTargets.count(player->GetGUID()))
                    candidates.push_back(player);

        if (!candidates.empty())
            _amassingTargets.insert(Trinity::Containers::SelectRandomContainerElement(candidates)->GetGUID());
    }

    void CleanupEncounter()
    {
        _amassingTargets.clear();

        // Free the Servants of the Empress (charm and servant buffs) and clear every other encounter aura
        uint32 const playerAuras[] =
        {
            SPELL_SERVANT_CHARM, SPELL_CONVERT_SERVANT, SPELL_EYES_OF_THE_EMPRESS, SPELL_CRY_OF_TERROR, SPELL_VISIONS_OF_DEMISE,
            SPELL_VISIONS_OF_DEMISE_FEAR, SPELL_STICKY_RESIN_DEBUFF, SPELL_TRAPPED, SPELL_FREEZE_ANIM, SPELL_DISSONANCE_FIELD_PLAYER,
            SPELL_DISSONANCE_FIELD_AREA
        };
        for (uint32 spellId : playerAuras)
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);

        // Not summoned by the Empress herself
        DespawnCreaturesInRoom(me, NPC_SHEKZEER_STICKY_RESIN);
        DespawnCreaturesInRoom(me, NPC_SHEKZEER_AMBER_TRAP);
    }

    void ExecuteShekzeerEvent(uint32 eventId)
    {
        switch (eventId)
        {
            case EVENT_SHEK_CHANGE_PHASE:
                if (_phase == PHASE_SHEK_ONE)
                    SetChamberState(GO_STATE_ACTIVE);
                else if (_phase == PHASE_SHEK_TWO)
                    if (Creature* sha = GetShaOfFear())
                        ShekzeerTalk(sha, SAY_SHA_PREPARE_ADVANCE);
                events.ScheduleEvent(EVENT_SHEK_LOAD_PHASE, 5s);
                break;
            case EVENT_SHEK_LOAD_PHASE:
                if (_phase == PHASE_SHEK_ONE)
                    StartRetreat();
                else if (_phase == PHASE_SHEK_TWO)
                    StartAdvance();
                break;
            case EVENT_SHEK_CLOSE_CHAMBER:
                SetChamberState(GO_STATE_READY);
                break;
            case EVENT_SHEK_EYES_OF_THE_EMPRESS:
                if (Unit* victim = me->GetVictim())
                    DoCast(victim, SPELL_EYES_OF_THE_EMPRESS, true);
                events.Repeat(10s, 15s);
                break;
            case EVENT_SHEK_DREAD_SCREECH:
                DoCastAOE(SPELL_DREAD_SCREECH);
                events.Repeat(6s);
                break;
            case EVENT_SHEK_DISSONANCE_FIELDS:
                // Only once the previous fields are gone
                if (me->FindNearestCreature(NPC_SHEKZEER_DISSONANCE_FIELD, SHEKZEER_ROOM_RANGE))
                {
                    events.Repeat(1s);
                    break;
                }

                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                {
                    DoCast(target, SPELL_SUMMON_DISSONANCE, true);
                    DoCast(target, SPELL_SUMMON_DISSONANCE, true);
                    DoCastSelf(SPELL_SHA_ENERGY_POWER_BURN, true);
                    DoCastSelf(SPELL_SHA_ENERGY_DISSONANCE, true);
                }
                events.Repeat(30s);
                if (IsHeroic())
                    events.ScheduleEvent(EVENT_SHEK_CORRUPT_FIELD, 10s, 20s);
                break;
            case EVENT_SHEK_CORRUPT_FIELD:
                DoCastSelf(SPELL_CORRUPT_DISSONANCE_FIELD, true);
                break;
            case EVENT_SHEK_CRY_OF_TERROR:
                if (Unit* target = SelectCryOfTerrorTarget())
                {
                    me->AddAura(SPELL_CRY_OF_TERROR, target);
                    ShekzeerTalk(me, SAY_SPELL_CRY);
                }
                if (++_cryCount < 4)
                    events.Repeat(25s);
                break;
            case EVENT_SHEK_SHA_ENERGY:
                DoCastAOE(SPELL_SHA_ENERGY);
                events.Repeat(5s, 15s);
                break;
            case EVENT_SHEK_CONSUMING_TERROR:
                DoCastAOE(SPELL_CONSUMING_TERROR);
                events.Repeat(30s, 40s);
                break;
            case EVENT_SHEK_VISIONS_OF_DEMISE:
                DoCastAOE(SPELL_VISIONS_OF_DEMISE);
                events.Repeat(15s, 20s);
                break;
            case EVENT_SHEK_CALAMITY:
                DoCastAOE(SPELL_CALAMITY);
                events.Repeat(6s, 10s);
                break;
            case EVENT_SHEK_AMASSING_DARKNESS:
                DoCastSelf(SPELL_AMASSING_DARKNESS, true);
                break;
            case EVENT_SHEK_SUMMON_HEART:
                // One Heart of Fear at a time
                if (me->FindNearestCreature(NPC_SHEKZEER_HEART_OF_FEAR, 100.0f))
                    events.Repeat(5s);
                else
                {
                    DoCastSelf(SPELL_HEART_OF_FEAR_SUMMON);
                    events.Repeat(10s, 15s);
                }
                break;
            case EVENT_SHEK_BERSERK:
                DoCastSelf(SPELL_HOF_BERSERK, true);
                break;
            default:
                break;
        }
    }

    uint8 _phase;
    uint8 _cryCount;
    bool _advanced;
    bool _introDone;
    bool _powerWarned;
    bool _evading;
    Milliseconds _idleCheckTimer;
    Milliseconds _powerTimer;
    Milliseconds _wipeCheckTimer;
    GuidSet _amassingTargets;
};

// 63589 - Set'thik Windblade
struct npc_shekzeer_setthik_windblade : public ScriptedAI
{
    npc_shekzeer_setthik_windblade(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_FIXATE, 500ms);
        _events.ScheduleEvent(EVENT_ADD_BAND_OF_VALOR, 1s);
        _events.ScheduleEvent(EVENT_ADD_DISPATCH, 7s);
        _events.ScheduleEvent(EVENT_ADD_STICKY_RESIN, 15s);
        _events.ScheduleEvent(EVENT_ADD_SONIC_BLADE, 22s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        // Encased in an Amber Trap
        if (me->HasAura(SPELL_TRAPPED))
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ADD_FIXATE:
                    DoCastAOE(SPELL_FIXATE, true);
                    break;
                case EVENT_ADD_BAND_OF_VALOR:
                    UpdateBandOfValor(me);
                    _events.Repeat(1s);
                    break;
                case EVENT_ADD_DISPATCH:
                    DoCastSelf(SPELL_ADD_DISPATCH);
                    _events.Repeat(14s);
                    break;
                case EVENT_ADD_SONIC_BLADE:
                    DoCastVictim(SPELL_ADD_SONIC_BLADE, true);
                    _events.Repeat(20s, 25s);
                    break;
                case EVENT_ADD_STICKY_RESIN:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_STICKY_RESIN_MISSILE);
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
    EventMap _events;
};

// 63591 - Kor'thik Reaver
struct npc_shekzeer_korthik_reaver : public ScriptedAI
{
    npc_shekzeer_korthik_reaver(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ADD_BAND_OF_VALOR, 1s);
        _events.ScheduleEvent(EVENT_ADD_POISON_BOMB, 10s);
        _events.ScheduleEvent(EVENT_ADD_TOXIC_SLIME, 14s);
        _events.ScheduleEvent(EVENT_ADD_POISON_DRENCHED_ARMOR, 21s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (me->HasAura(SPELL_TRAPPED))
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ADD_BAND_OF_VALOR:
                    UpdateBandOfValor(me);
                    _events.Repeat(1s);
                    break;
                case EVENT_ADD_POISON_BOMB:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_POISON_BOMB, true);
                    _events.Repeat(7s, 8s);
                    break;
                case EVENT_ADD_TOXIC_SLIME:
                    DoCastVictim(SPELL_TOXIC_SLIME);
                    _events.Repeat(14s);
                    break;
                case EVENT_ADD_POISON_DRENCHED_ARMOR:
                    DoCastVictim(SPELL_POISON_DRENCHED_ARMOR, true);
                    _events.Repeat(21s);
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
};

// 63730 - Sticky Resin
// A player without resin picks it up; a player carrying resin merges it into the pool, and a pool fed
// RESIN_GROWTH_FOR_TRAP more times becomes an Amber Trap that encases the next add walking into it.
struct npc_shekzeer_sticky_resin : public ScriptedAI
{
    enum ResinState : uint8
    {
        RESIN_SMALL,
        RESIN_MERGED,
        RESIN_TRAP
    };

    npc_shekzeer_sticky_resin(Creature* creature) : ScriptedAI(creature), _state(RESIN_SMALL), _growth(0), _checkTimer(1s) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        _state = RESIN_SMALL;
        _growth = 0;
        _checkTimer = 1s;
        DoCastSelf(SPELL_STICKY_RESIN_VISUAL, true);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_checkTimer > Milliseconds(diff))
        {
            _checkTimer -= Milliseconds(diff);
            return;
        }

        _checkTimer = 250ms;

        if (_state == RESIN_TRAP)
        {
            Creature* add = me->FindNearestCreature(NPC_SHEKZEER_WINDBLADE, 1.5f);
            if (!add)
                add = me->FindNearestCreature(NPC_SHEKZEER_KORTHIK_REAVER, 1.5f);

            if (add && !add->HasAura(SPELL_TRAPPED))
            {
                if (TempSummon* trap = me->SummonCreature(NPC_SHEKZEER_AMBER_TRAP, add->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
                    trap->AI()->SetGUID(add->GetGUID(), DATA_TRAP_TARGET);
                me->DespawnOrUnsummon();
            }
            return;
        }

        Player* player = me->SelectNearestPlayer(1.0f);
        if (!player || !player->IsAlive())
            return;

        bool carrying = player->HasAura(SPELL_STICKY_RESIN_DEBUFF);
        if (_state == RESIN_SMALL)
        {
            if (!carrying)
            {
                // Picked up
                player->AddAura(SPELL_STICKY_RESIN_DEBUFF, player);
                me->DespawnOrUnsummon();
                return;
            }

            player->RemoveAurasDueToSpell(SPELL_STICKY_RESIN_DEBUFF);
            me->RemoveAurasDueToSpell(SPELL_STICKY_RESIN_VISUAL);
            DoCastSelf(SPELL_BUBBLING_AMBER, true);
            _state = RESIN_MERGED;
            _checkTimer = 1s;
            return;
        }

        // Merged pool: only grows from players carrying resin
        if (!carrying)
            return;

        player->RemoveAurasDueToSpell(SPELL_STICKY_RESIN_DEBUFF);
        ++_growth;
        DoCastSelf(SPELL_RESIN_SPURT, true);
        _checkTimer = 1s;

        if (_growth >= RESIN_GROWTH_FOR_TRAP)
        {
            me->RemoveAurasDueToSpell(SPELL_BUBBLING_AMBER);
            DoCastSelf(SPELL_AMBER_TRAP, true);
            _state = RESIN_TRAP;
        }
    }

private:
    ResinState _state;
    uint8 _growth;
    Milliseconds _checkTimer;
};

// 64351 - Amber Trap
struct npc_shekzeer_amber_trap : public ScriptedAI
{
    npc_shekzeer_amber_trap(Creature* creature) : ScriptedAI(creature), _checkTimer(500ms) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        me->SetDisplayId(DISPLAYID_AMBER_TRAP);
        me->AddAura(SPELL_AMBER_TRAP, me);
        _checkTimer = 500ms;
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != DATA_TRAP_TARGET)
            return;

        _targetGuid = guid;
        if (Unit* target = ObjectAccessor::GetUnit(*me, _targetGuid))
        {
            me->AddAura(SPELL_FREEZE_ANIM, target);
            me->AddAura(SPELL_TRAPPED, target);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        Release();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_checkTimer > Milliseconds(diff))
        {
            _checkTimer -= Milliseconds(diff);
            return;
        }

        _checkTimer = 500ms;

        Unit* target = ObjectAccessor::GetUnit(*me, _targetGuid);
        if (!target || !target->IsAlive())
        {
            Release();
            me->DespawnOrUnsummon();
        }
    }

private:
    void Release()
    {
        if (Unit* target = ObjectAccessor::GetUnit(*me, _targetGuid))
        {
            target->RemoveAurasDueToSpell(SPELL_TRAPPED, me->GetGUID());
            target->RemoveAurasDueToSpell(SPELL_FREEZE_ANIM, me->GetGUID());
        }
        _targetGuid.Clear();
    }

    ObjectGuid _targetGuid;
    Milliseconds _checkTimer;
};

// 62847 - Dissonance Field
struct npc_shekzeer_dissonance_field : public ScriptedAI
{
    npc_shekzeer_dissonance_field(Creature* creature) : ScriptedAI(creature), _checkTimer(1s), _discharged(false) { }

    void Reset() override
    {
        // Must not get immune flags: they would also stop its own spells from hitting players
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetRegenerateHealth(false);
        SetCombatMovement(false);
        _checkTimer = 1s;
        _discharged = false;
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_DISSONANCE_FIELD_AURA, true);
    }

    // Only loses resonance through UpdateAI below
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_discharged)
            return;

        if (_checkTimer > Milliseconds(diff))
        {
            _checkTimer -= Milliseconds(diff);
            return;
        }

        _checkTimer = 1s;

        // Every player casting drains it, twice as much from inside the field; Cry of Terror inside the field drains it too
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 200.0f);

        uint32 drain = 0;
        for (Player* player : players)
        {
            bool inside = player->GetDistance2d(me) < DISSONANCE_FIELD_RADIUS;
            if (player->HasUnitState(UNIT_STATE_CASTING) || player->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL))
                drain += inside ? 2 : 1;

            if (inside && player->HasAura(SPELL_CRY_OF_TERROR))
                ++drain;
        }

        if (!drain)
            return;

        if (drain < me->GetHealth())
        {
            me->ModifyHealth(-int64(drain));
            return;
        }

        _discharged = true;
        DoCastAOE(SPELL_SONIC_DISCHARGE, true);
        me->DespawnOrUnsummon(500ms);
    }

private:
    Milliseconds _checkTimer;
    bool _discharged;
};

// 63942 - Sha of Fear (Heart of Fear, Shek'zeer encounter)
struct npc_shekzeer_sha_of_fear : public ScriptedAI
{
    npc_shekzeer_sha_of_fear(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        me->SetDisplayId(DISPLAYID_INVISIBLE);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        damage = 0;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_SHA_APPEAR:
                _events.CancelEvent(EVENT_SHA_HIDE);
                me->RestoreDisplayId();
                DoCastSelf(SPELL_SHA_OF_FEAR_GROWTH, true);
                break;
            case ACTION_SHA_RETREAT:
                me->RemoveAurasDueToSpell(SPELL_SHA_OF_FEAR_GROWTH);
                _events.ScheduleEvent(EVENT_SHA_HIDE, 2s);
                break;
            case ACTION_SHA_LAST_PHASE:
                if (Creature* shekzeer = _instance->GetCreature(DATA_SHEKZEER))
                    DoCast(shekzeer, SPELL_ULTIMATE_CORRUPTION, true);
                ShekzeerTalk(me, SAY_SHA_LAST_PHASE);
                break;
            case ACTION_SHA_WITHDRAW:
                ShekzeerTalk(me, SAY_SHA_DEAD_QUEEN);
                _events.ScheduleEvent(EVENT_SHA_LEAVE, 3s);
                break;
            case ACTION_SHA_RESET:
                _events.Reset();
                me->RemoveAllAuras();
                me->SetDisplayId(DISPLAYID_INVISIBLE);
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (id)
        {
            case POINT_SHA_LEAVING:
                me->SetCanFly(true);
                me->SetDisableGravity(true);
                me->GetMotionMaster()->MovePoint(POINT_SHA_HIGH, ShaHighPos, false);
                break;
            case POINT_SHA_HIGH:
                // The ceiling is not spawned in any reference dump
                if (GameObject* ceiling = _instance->instance->GetGameObject(_instance->GetGuidData(GOB_MANTID_QUEEN_CEIL)))
                    ceiling->SetGoState(GO_STATE_ACTIVE);
                me->DespawnOrUnsummon(1s);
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
                case EVENT_SHA_HIDE:
                    me->SetDisplayId(DISPLAYID_INVISIBLE);
                    break;
                case EVENT_SHA_LEAVE:
                    ShekzeerTalk(me, SAY_SHA_LEAVING);
                    me->GetMotionMaster()->MovePoint(POINT_SHA_LEAVING, ShaLeavePos);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

// 63445 - Heart of Fear (heroic phase 3)
struct npc_shekzeer_heart_of_fear : public ScriptedAI
{
    npc_shekzeer_heart_of_fear(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetUninteractible(true);
        SetCombatMovement(false);
        if (!me->HasAura(SPELL_HEART_OF_FEAR_VISUAL))
            DoCastSelf(SPELL_HEART_OF_FEAR_VISUAL, true);

        _events.ScheduleEvent(EVENT_HEART_ATTACK, 3s);
        _events.ScheduleEvent(EVENT_HEART_DESTROY, 10s, 20s);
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
                case EVENT_HEART_ATTACK:
                {
                    std::list<Player*> players;
                    me->GetPlayerListInGrid(players, 200.0f);
                    if (!players.empty())
                        DoCast(Trinity::Containers::SelectRandomContainerElement(players), SPELL_HEART_OF_FEAR_BEAM, true);
                    _events.Repeat(2s, 3s);
                    break;
                }
                case EVENT_HEART_DESTROY:
                    _events.Reset();
                    me->RemoveAurasDueToSpell(SPELL_HEART_OF_FEAR_VISUAL);
                    me->DespawnOrUnsummon(1s);
                    return;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 123707 - Eyes of the Empress
class spell_shekzeer_eyes_of_the_empress : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CONVERT_SERVANT, SPELL_SERVANT_CHARM });
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target || !target->IsPlayer() || target->HasAura(SPELL_SERVANT_CHARM))
            return;

        Aura* eyes = target->GetAura(GetSpellInfo()->Id, caster->GetGUID());
        if (!eyes || eyes->GetStackAmount() < EYES_OF_THE_EMPRESS_MAX_STACKS)
            return;

        // The player turns into a Servant; 123713 removes the stacks and makes the Empress charm the player
        target->CastSpell(caster, SPELL_CONVERT_SERVANT, true);
        ShekzeerTalk(caster->ToCreature(), SAY_SPELL_SERVANT);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_shekzeer_eyes_of_the_empress::HandleAfterHit);
    }
};

// 123713 - Servant of the Empress
class spell_shekzeer_servant_of_the_empress : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SERVANT_CHARM });
    }

    // Effect 0 hits the Empress (conditions): she charms the casting player
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            GetHitUnit()->CastSpell(caster, SPELL_SERVANT_CHARM, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_shekzeer_servant_of_the_empress::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 123792 - Cry of Terror
class spell_shekzeer_cry_of_terror : public SpellScript
{
    // Cast by the afflicted player: standing in a Dissonance Field keeps the raid from being hit
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->FindNearestCreature(NPC_SHEKZEER_DISSONANCE_FIELD, DISSONANCE_FIELD_RADIUS))
            return;

        targets.remove_if([caster](WorldObject* target) { return target != caster; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shekzeer_cry_of_terror::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 124843 - Amassing Darkness
class spell_shekzeer_amassing_darkness : public SpellScript
{
    void HandleAfterCast()
    {
        if (Creature* caster = Object::ToCreature(GetCaster()))
            if (caster->IsAIEnabled())
                caster->AI()->DoAction(ACTION_AMASSING_DARKNESS_TICK);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_shekzeer_amassing_darkness::HandleAfterCast);
    }
};

// 124845 - Calamity
class spell_shekzeer_calamity : public SpellScript
{
    // Effect 1 targets an unknown entry: no conditions are known for it, so it must not hit everything around
    void FilterEntryTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();
    }

    void HandleDamage(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (Unit* target = GetHitUnit())
            SetHitDamage(int32(target->CountPctFromCurHealth(GetEffectValue())));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shekzeer_calamity::FilterEntryTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectLaunchTarget += SpellEffectFn(spell_shekzeer_calamity::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 124862 - Visions of Demise
class spell_shekzeer_visions_of_demise : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !target->IsPlayer(); });

        Map* map = GetCaster()->GetMap();
        Trinity::Containers::RandomResize(targets, (map->Is25ManRaid() || map->IsLFR()) ? 5 : 2);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shekzeer_visions_of_demise::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// Keeps one random player as the only target of every effect of a spell
class spell_shekzeer_single_player_target : public SpellScript
{
protected:
    void SelectSinglePlayer(std::list<WorldObject*>& targets)
    {
        if (_targetGuid.IsEmpty())
        {
            targets.remove_if([](WorldObject* target) { return !target->IsPlayer(); });
            if (!targets.empty())
                _targetGuid = Trinity::Containers::SelectRandomContainerElement(targets)->GetGUID();
        }

        ObjectGuid targetGuid = _targetGuid;
        targets.remove_if([targetGuid](WorldObject* target) { return target->GetGUID() != targetGuid; });
    }

private:
    ObjectGuid _targetGuid;
};

// 125390 - Fixate
class spell_shekzeer_fixate : public spell_shekzeer_single_player_target
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIXATE_TAUNT });
    }

    // The chosen player makes the Windblade fixate on him
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            GetHitUnit()->CastSpell(caster, SPELL_FIXATE_TAUNT, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shekzeer_fixate::SelectSinglePlayer, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shekzeer_fixate::SelectSinglePlayer, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_shekzeer_fixate::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 123735 - Dread Screech
class spell_shekzeer_dread_screech : public spell_shekzeer_single_player_target
{
    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shekzeer_dread_screech::SelectSinglePlayer, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shekzeer_dread_screech::SelectSinglePlayer, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 126125 - Corrupt Dissonance Field
class spell_shekzeer_corrupt_dissonance_field : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Creature* creature = target->ToCreature();
            return !creature || creature->GetEntry() != NPC_SHEKZEER_DISSONANCE_FIELD || !creature->IsAlive();
        });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_shekzeer_corrupt_dissonance_field::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

void AddSC_boss_shekzeer()
{
    RegisterHeartOfFearCreatureAI(boss_shekzeer);
    RegisterHeartOfFearCreatureAI(npc_shekzeer_setthik_windblade);
    RegisterHeartOfFearCreatureAI(npc_shekzeer_korthik_reaver);
    RegisterHeartOfFearCreatureAI(npc_shekzeer_sticky_resin);
    RegisterHeartOfFearCreatureAI(npc_shekzeer_amber_trap);
    RegisterHeartOfFearCreatureAI(npc_shekzeer_dissonance_field);
    RegisterHeartOfFearCreatureAI(npc_shekzeer_sha_of_fear);
    RegisterHeartOfFearCreatureAI(npc_shekzeer_heart_of_fear);
    RegisterSpellScript(spell_shekzeer_eyes_of_the_empress);
    RegisterSpellScript(spell_shekzeer_servant_of_the_empress);
    RegisterSpellScript(spell_shekzeer_cry_of_terror);
    RegisterSpellScript(spell_shekzeer_amassing_darkness);
    RegisterSpellScript(spell_shekzeer_calamity);
    RegisterSpellScript(spell_shekzeer_visions_of_demise);
    RegisterSpellScript(spell_shekzeer_fixate);
    RegisterSpellScript(spell_shekzeer_dread_screech);
    RegisterSpellScript(spell_shekzeer_corrupt_dissonance_field);
}
