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
#include "GridNotifiers.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include <algorithm>
#include <set>
#include <vector>

enum FallenProtectorsRookTexts
{
    SAY_ROOK_AGGRO          = 0,
    SAY_ROOK_DEATH          = 1,
    SAY_ROOK_KILL           = 5,
    SAY_ROOK_KICK           = 6,
    SAY_ROOK_MEASURES       = 7,
    SAY_ROOK_LOTUS          = 8
};

enum FallenProtectorsHeTexts
{
    SAY_HE_AGGRO            = 0,
    SAY_HE_MEASURES         = 1,
    SAY_HE_LOTUS            = 2
};

enum FallenProtectorsSunTexts
{
    SAY_SUN_AGGRO           = 0,
    SAY_SUN_DEATH           = 1,
    SAY_SUN_KILL            = 3,
    SAY_SUN_RESET           = 4,
    SAY_SUN_CALAMITY        = 5,
    SAY_SUN_MEASURES        = 6,
    SAY_SUN_LOTUS           = 7
};

enum FallenProtectorsSpells
{
    SPELL_BOND_OF_THE_GOLDEN_LOTUS      = 143497,
    SPELL_BERSERK                       = 26662,

    // Rook Stonetoe
    SPELL_VENGEFUL_STRIKES              = 144396,
    SPELL_CORRUPTED_BREW_AOE            = 143019,
    SPELL_CORRUPTED_BREW_MISSILE_1      = 143021,
    SPELL_CORRUPTED_BREW_MISSILE_2      = 145608,
    SPELL_CORRUPTED_BREW_MISSILE_3      = 145609,
    SPELL_CORRUPTED_BREW_MISSILE_4      = 145610,
    SPELL_CORRUPTED_BREW_MISSILE_5      = 145611,
    SPELL_CORRUPTED_BREW_MISSILE_6      = 145612,
    SPELL_CORRUPTED_BREW_MISSILE_7      = 145615,
    SPELL_CORRUPTED_BREW_MISSILE_8      = 145617,
    SPELL_CLASH_AOE                     = 143027,
    SPELL_CLASH_JUMP                    = 143028, // Rook; Corruption Kick (143007) is its jump arrival spell
    SPELL_CLASH_CHARGE                  = 143030, // player
    SPELL_MISERY_SORROW_AND_GLOOM       = 143955,

    // Embodied Misery, Sorrow and Gloom
    SPELL_SHARED_TORMENT                = 145655,
    SPELL_DEFILED_GROUND                = 143961,
    SPELL_DEFILED_GROUND_AURA           = 143959,
    SPELL_INFERNO_STRIKE                = 143962,
    SPELL_CORRUPTION_SHOCK_AOE          = 143958,

    // He Softfoot
    SPELL_SHADOWSTEP_DUMMY              = 143262,
    SPELL_SHADOWSTEP                    = 143048,
    SPELL_SHADOWSTEP_BACK               = 143267,
    SPELL_SHADOWSTEP_FIXATE             = 143285,
    SPELL_GARROTE                       = 143198,
    SPELL_GOUGE                         = 143330,
    SPELL_GOUGE_DMG                     = 143301,
    SPELL_GOUGE_KNOCKBACK               = 143331,
    SPELL_NOXIOUS_POISON                = 143225,
    SPELL_NOXIOUS_POISON_AREATRIGGER    = 143235,
    SPELL_NOXIOUS_POISON_AURA           = 143239,
    SPELL_INSTANT_POISON                = 143210,
    SPELL_MARK_OF_ANGUISH_VISUAL        = 143812, // on He while Embodied Anguish is up
    SPELL_MARK_OF_ANGUISH_AOE           = 143822, // picks the first Mark of Anguish target
    SPELL_MARK_OF_ANGUISH               = 143840, // on the player: root, periodic damage, override spell 143842
    SPELL_MARK_OF_ANGUISH_DMG           = 144365,
    SPELL_SHADOW_WEAKNESS               = 144079, // proc aura on Embodied Anguish
    SPELL_SHADOW_WEAKNESS_AOE           = 144081, // one stack on every player when the Mark is passed
    SPELL_SHADOW_WEAKNESS_DEBUFF        = 144176,
    SPELL_DEBILITATION                  = 147383,

    // Sun Tenderheart
    SPELL_SHA_SEAR                      = 143423,
    SPELL_SHADOW_WORD_BANE              = 143446,
    SPELL_SHADOW_WORD_BANE_JUMP         = 143438,
    SPELL_SHADOW_WORD_BANE_DMG          = 143434,
    SPELL_CALAMITY                      = 143491,
    SPELL_CALAMITY_DMG                  = 143493,
    SPELL_DARK_MEDITATION_AREATRIGGER   = 143546,
    SPELL_MEDITATIVE_FIELD              = 143564,
    SPELL_DARK_MEDITATION_VISUAL        = 143843,
    SPELL_DARK_MEDITATION_DMG           = 143559,

    // Embodied Despair and Desperation, Despair and Desperation Spawns
    SPELL_MANIFEST_DESPAIR              = 143746,
    SPELL_MANIFEST_DESPERATION          = 144504,
    SPELL_SPIRIT_BOUND_PERIODIC         = 143724,
    SPELL_SPIRIT_BOUND_SHARE            = 143723
};

enum FallenProtectorsCreatures
{
    NPC_EMBODIED_MISERY         = 71476,
    NPC_EMBODIED_SORROW         = 71481,
    NPC_EMBODIED_GLOOM          = 71477,
    NPC_EMBODIED_ANGUISH        = 71478,
    NPC_EMBODIED_DESPAIR        = 71474,
    NPC_EMBODIED_DESPERATION    = 71482,
    NPC_DESPAIR_SPAWN           = 71712,
    NPC_DESPERATION_SPAWN       = 71993
};

enum FallenProtectorsEvents
{
    EVENT_BOND_OF_GOLDEN_LOTUS_END  = 1,
    EVENT_BERSERK,
    EVENT_AGGRO,

    // Rook Stonetoe
    EVENT_VENGEFUL_STRIKES,
    EVENT_CORRUPTED_BREW,
    EVENT_CLASH,

    // Embodied Misery, Sorrow and Gloom
    EVENT_DEFILED_GROUND,
    EVENT_INFERNO_STRIKE,
    EVENT_CORRUPTION_SHOCK,

    // He Softfoot
    EVENT_GOUGE,
    EVENT_SHADOWSTEP,
    EVENT_SHADOWSTEP_BACK,
    EVENT_RESET_REACT_STATE,
    EVENT_POISON,

    // Embodied Anguish
    EVENT_MARK_OF_ANGUISH,
    EVENT_MARK_OF_ANGUISH_TARGET_CHANGED,
    EVENT_CHECK_MARK_OF_ANGUISH_TARGET,

    // Sun Tenderheart
    EVENT_SHA_SEAR,
    EVENT_CALAMITY,
    EVENT_SHADOW_WORD_BANE,
    EVENT_DARK_MEDITATION,
    EVENT_DARK_MEDITATION_DMG,

    // Embodied Despair and Desperation
    EVENT_MANIFEST
};

enum FallenProtectorsMisc
{
    // GetData / DoAction / SetGUID ids shared by the scripts of this file
    DATA_CASTING_LOW_HEALTH             = 1,
    DATA_ABILITY_COUNT,
    ACTION_OTHER_BOSS_BEGINS_MEASURES,
    ACTION_OTHER_BOSS_ENDS_MEASURES,
    ACTION_PREPARE_SHADOWSTEP_BACK,
    ACTION_VENGEFUL_STRIKES_FAILED,
    ACTION_SPAWNS_SYNC_HP,
    GUID_MARK_OF_ANGUISH,
    GUID_FIXATE_TARGET
};

constexpr float FALLEN_PROTECTORS_EVADE_DISTANCE = 65.0f;
constexpr Milliseconds FALLEN_PROTECTORS_EVADE_CHECK = 5s;
constexpr Milliseconds FALLEN_PROTECTORS_BERSERK = 10min;

// Embodied Misery / Sorrow / Gloom (and Anguish) appear in the air above the room and jump down
Position const EmbodiedStonetoePos[6] =
{
    { 1201.225f, 1018.279f, 452.1667f, 0.04791985f }, // Embodied Misery (and Anguish), in the air
    { 1201.640f, 1009.629f, 452.1667f, 0.04791985f }, // Embodied Sorrow, in the air
    { 1208.924f, 1014.313f, 452.1667f, 0.04791985f }, // Embodied Gloom, in the air
    { 1203.120f, 1011.185f, 418.1869f, 1.138274f   }, // Embodied Misery (and Anguish), on the ground
    { 1228.698f, 1038.337f, 418.0633f, 3.502512f   }, // Embodied Sorrow, on the ground
    { 1195.622f, 1037.929f, 418.0638f, 5.916756f   }  // Embodied Gloom, on the ground
};

Position const EmbodiedDespairPos = { 1205.122f, 1007.743f, 418.0642f, 1.267296f };
Position const EmbodiedDesperationPos = { 1220.946f, 1055.802f, 417.523224f, 4.353518f };

// Rook Stonetoe, He Softfoot and Sun Tenderheart share one encounter: each reaching 1 health starts Bond of the Golden Lotus
// unless the two others are already casting it, in which case all three die. Each one breaks off at 66% and 33% health for
// a "Desperate Measures" phase that lasts until its embodied adds are dead.
struct fallen_protectorAI : public BossAI
{
    explicit fallen_protectorAI(Creature* creature) : BossAI(creature, DATA_FALLEN_PROTECTORS),
        _isCastingLowHealth(false), _phase(0), _isInMeasures(false), _abilityCount(0), _evadeTimer(FALLEN_PROTECTORS_EVADE_CHECK) { }

    void Reset() override
    {
        _Reset();

        me->SetUninteractible(false);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_DEFENSIVE);

        _isCastingLowHealth = false;
        _measureNpcs.clear();
        _phase = 0;
        _isInMeasures = false;
        _abilityCount = 0;
        _evadeTimer = FALLEN_PROTECTORS_EVADE_CHECK;
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        if (!me->IsEngaged()) // sequence break (Immerseus not done): already evading
            return;

        bool isFirstAggro = true;
        for (Creature* other : GetOtherBosses())
        {
            if (!other->IsInCombat())
                DoZoneInCombat(other);
            else
                isFirstAggro = false;
        }

        if (isFirstAggro)
            DoFirstAggro();

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        DoZoneInCombat();
    }

    uint32 GetData(uint32 type) const override
    {
        switch (type)
        {
            case DATA_CASTING_LOW_HEALTH:
                return _isCastingLowHealth ? 1 : 0;
            case DATA_ABILITY_COUNT:
                return _abilityCount;
            default:
                break;
        }
        return 0;
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (me->GetHealth() > damage)
            return;

        if (_isCastingLowHealth)
        {
            damage = uint32(me->GetHealth() - 1);
            return;
        }

        if (!AreOthersCastingLowHealth())
        {
            DoBondOfGoldenLotus();
            _isCastingLowHealth = true;
            damage = uint32(me->GetHealth() - 1);

            me->CastStop();
            DoCastSelf(SPELL_BOND_OF_THE_GOLDEN_LOTUS);
            events.ScheduleEvent(EVENT_BOND_OF_GOLDEN_LOTUS_END, 15s);
            return;
        }

        // the two others are at 1 health too: all three die together
        Unit* killer = attacker ? attacker : me;
        for (Creature* other : GetOtherBosses())
            if (other->IsAlive())
                Unit::Kill(killer, other);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (!_isInMeasures)
            return;

        _measureNpcs.erase(summon->GetEntry());
        if (_measureNpcs.empty())
            EndMeasures();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_OTHER_BOSS_BEGINS_MEASURES:
                OtherBossBeginsMeasures();
                break;
            case ACTION_OTHER_BOSS_ENDS_MEASURES:
                OtherBossEndsMeasures();
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _JustDied();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (_evadeTimer <= Milliseconds(diff))
        {
            _evadeTimer = FALLEN_PROTECTORS_EVADE_CHECK;
            if (me->GetExactDist(&me->GetHomePosition()) >= FALLEN_PROTECTORS_EVADE_DISTANCE)
            {
                for (Creature* other : GetOtherBosses())
                    if (other->IsAIEnabled())
                        other->AI()->EnterEvadeMode(EvadeReason::Boundary);

                EnterEvadeMode(EvadeReason::Boundary);
                return;
            }
        }
        else
            _evadeTimer -= Milliseconds(diff);

        if (CheckPhase())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BOND_OF_GOLDEN_LOTUS_END:
                    _isCastingLowHealth = false;
                    break;
                case EVENT_BERSERK:
                    for (Creature* protector : GetAllBosses())
                        protector->AddAura(SPELL_BERSERK, protector);
                    break;
                default:
                    ExecuteProtectorEvent(eventId);
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    virtual void ExecuteProtectorEvent(uint32 eventId) = 0;
    virtual void DoFirstAggro() = 0;
    virtual void DoBondOfGoldenLotus() = 0;
    virtual void DoBeginMeasures() = 0;
    virtual void DoEndMeasures() = 0;
    virtual void OtherBossBeginsMeasures() = 0;
    virtual void OtherBossEndsMeasures() = 0;

    void AddMeasureNpc(uint32 entry) { _measureNpcs.insert(entry); }
    void IncreaseAbilityCount() { ++_abilityCount; }

    bool IsHeroicMode() const { return me->GetMap()->IsHeroicOrHigher(); }

    std::vector<Creature*> GetAllBosses() const
    {
        std::vector<Creature*> bosses;
        for (uint32 type : { DATA_ROOK_STONETOE, DATA_HE_SOFTFOOT, DATA_SUN_TENDERHEART })
            if (Creature* protector = instance->GetCreature(type))
                bosses.push_back(protector);
        return bosses;
    }

    std::vector<Creature*> GetOtherBosses() const
    {
        std::vector<Creature*> bosses = GetAllBosses();
        bosses.erase(std::remove(bosses.begin(), bosses.end(), me), bosses.end());
        return bosses;
    }

private:
    bool CheckPhase()
    {
        // never break off into Desperate Measures while at 1 health waiting for Bond of the Golden Lotus
        if (_isCastingLowHealth || _isInMeasures)
            return false;

        if ((_phase == 0 && me->GetHealthPct() < 66.0f) || (_phase == 2 && me->GetHealthPct() < 33.0f))
        {
            ++_phase;
            BeginMeasures();
            return true;
        }

        return false;
    }

    bool AreOthersCastingLowHealth() const
    {
        for (Creature* other : GetOtherBosses())
            if (other->IsAIEnabled() && other->AI()->GetData(DATA_CASTING_LOW_HEALTH) == 0)
                return false;

        return true;
    }

    void BeginMeasures()
    {
        _isInMeasures = true;
        NotifyOtherBossesForMeasures(true);

        _abilityCount = 0;

        me->SetUninteractible(true);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetImmuneToPC(true, true);
        me->AttackStop();
        me->StopMoving();
        me->InterruptNonMeleeSpells(true);
        me->SetReactState(REACT_PASSIVE);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        DoBeginMeasures();
    }

    void EndMeasures()
    {
        _isInMeasures = false;
        NotifyOtherBossesForMeasures(false);

        ++_phase;
        me->SetUninteractible(false);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetImmuneToPC(false);
        me->SetReactState(REACT_AGGRESSIVE);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

        DoEndMeasures();
    }

    void NotifyOtherBossesForMeasures(bool isInMeasures)
    {
        for (Creature* other : GetOtherBosses())
            if (other->IsAIEnabled())
                other->AI()->DoAction(isInMeasures ? ACTION_OTHER_BOSS_BEGINS_MEASURES : ACTION_OTHER_BOSS_ENDS_MEASURES);
    }

    bool _isCastingLowHealth;
    std::set<uint32> _measureNpcs;
    uint8 _phase;
    bool _isInMeasures;
    uint32 _abilityCount;
    Milliseconds _evadeTimer;
};

// 71475 - Rook Stonetoe
struct boss_rook_stonetoe : public fallen_protectorAI
{
    explicit boss_rook_stonetoe(Creature* creature) : fallen_protectorAI(creature), _pausedClash(Milliseconds::max()) { }

    void Reset() override
    {
        fallen_protectorAI::Reset();
        _pausedClash = Milliseconds::max();
    }

    void JustEngagedWith(Unit* who) override
    {
        fallen_protectorAI::JustEngagedWith(who);

        events.ScheduleEvent(EVENT_VENGEFUL_STRIKES, 8s);
        events.ScheduleEvent(EVENT_CORRUPTED_BREW, 18s);
        events.ScheduleEvent(EVENT_CLASH, 45s);
        events.ScheduleEvent(EVENT_BERSERK, FALLEN_PROTECTORS_BERSERK);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_ROOK_KILL);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_VENGEFUL_STRIKES_FAILED)
            events.RescheduleEvent(EVENT_VENGEFUL_STRIKES, 3s, 5s);
        else
            fallen_protectorAI::DoAction(action);
    }

    void JustDied(Unit* killer) override
    {
        fallen_protectorAI::JustDied(killer);
        Talk(SAY_ROOK_DEATH);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        // Clash: Corruption Kick is cast by the jump itself on arrival
        if (type == EFFECT_MOTION_TYPE && id == EVENT_JUMP)
            Talk(SAY_ROOK_KICK);
    }

protected:
    void ExecuteProtectorEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_VENGEFUL_STRIKES:
                if (Unit* victim = me->GetVictim())
                {
                    if (me->IsWithinMeleeRange(victim))
                    {
                        DoCastVictim(SPELL_VENGEFUL_STRIKES);
                        events.ScheduleEvent(EVENT_VENGEFUL_STRIKES, 20s);
                    }
                    else
                        events.ScheduleEvent(EVENT_VENGEFUL_STRIKES, 3s);
                }
                break;
            case EVENT_CORRUPTED_BREW:
                IncreaseAbilityCount();
                DoCastAOE(SPELL_CORRUPTED_BREW_AOE, true);
                events.ScheduleEvent(EVENT_CORRUPTED_BREW, 11s);
                break;
            case EVENT_CLASH:
                DoCastAOE(SPELL_CLASH_AOE);
                events.ScheduleEvent(EVENT_CLASH, 46s);
                break;
            case EVENT_AGGRO:
                me->SetReactState(REACT_AGGRESSIVE);
                events.ScheduleEvent(EVENT_VENGEFUL_STRIKES, 7500ms);
                events.ScheduleEvent(EVENT_CORRUPTED_BREW, 17s);
                events.ScheduleEvent(EVENT_CLASH, 45s);
                break;
            default:
                break;
        }
    }

    void DoFirstAggro() override
    {
        Talk(SAY_ROOK_AGGRO);
    }

    void DoBondOfGoldenLotus() override
    {
        Talk(SAY_ROOK_LOTUS);
    }

    void DoBeginMeasures() override
    {
        Talk(SAY_ROOK_MEASURES);

        events.CancelEvent(EVENT_VENGEFUL_STRIKES);
        events.CancelEvent(EVENT_CORRUPTED_BREW);
        events.CancelEvent(EVENT_CLASH);
        _pausedClash = Milliseconds::max();

        DoCastSelf(SPELL_MISERY_SORROW_AND_GLOOM, true);

        static constexpr uint32 Entries[3] = { NPC_EMBODIED_MISERY, NPC_EMBODIED_SORROW, NPC_EMBODIED_GLOOM };
        for (uint8 i = 0; i < 3; ++i)
        {
            if (Creature* embodied = me->SummonCreature(Entries[i], EmbodiedStonetoePos[i]))
            {
                AddMeasureNpc(embodied->GetEntry());
                Position const& landPos = EmbodiedStonetoePos[i + 3];
                embodied->GetMotionMaster()->MoveJump(landPos.GetPositionX(), landPos.GetPositionY(), landPos.GetPositionZ() + 0.1f, 40.0f, 20.0f);
            }
        }
    }

    void DoEndMeasures() override
    {
        me->RemoveAurasDueToSpell(SPELL_MISERY_SORROW_AND_GLOOM);

        me->SetReactState(REACT_PASSIVE);
        events.ScheduleEvent(EVENT_AGGRO, 5s);
    }

    void OtherBossBeginsMeasures() override
    {
        // outside heroic difficulties Clash is held while another protector is in Desperate Measures
        if (IsHeroicMode())
            return;

        Milliseconds remaining = events.GetTimeUntilEvent(EVENT_CLASH);
        if (remaining == Milliseconds::max())
            return;

        _pausedClash = remaining;
        events.CancelEvent(EVENT_CLASH);
    }

    void OtherBossEndsMeasures() override
    {
        if (IsHeroicMode() || _pausedClash == Milliseconds::max())
            return;

        events.ScheduleEvent(EVENT_CLASH, std::max(_pausedClash, Milliseconds(1)));
        _pausedClash = Milliseconds::max();
    }

private:
    Milliseconds _pausedClash;
};

// 71479 - He Softfoot
struct boss_he_softfoot : public fallen_protectorAI
{
    explicit boss_he_softfoot(Creature* creature) : fallen_protectorAI(creature) { }

    void Reset() override
    {
        fallen_protectorAI::Reset();
        RemoveEncounterAuras();
        _mainTargetGUID.Clear();
        _fixateTargetGUID.Clear();
    }

    void JustEngagedWith(Unit* who) override
    {
        fallen_protectorAI::JustEngagedWith(who);

        events.ScheduleEvent(EVENT_GOUGE, 25s);
        events.ScheduleEvent(EVENT_SHADOWSTEP, 9s);
        events.ScheduleEvent(EVENT_POISON, 5s, 15s);
    }

    void AttackStart(Unit* victim) override
    {
        if (victim && !_fixateTargetGUID.IsEmpty() && victim->GetGUID() != _fixateTargetGUID)
        {
            _fixateTargetGUID.Clear();
            me->InterruptSpell(CURRENT_CHANNELED_SPELL);
        }

        fallen_protectorAI::AttackStart(victim);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == GUID_FIXATE_TARGET)
            _fixateTargetGUID = guid;
    }

    void JustDied(Unit* killer) override
    {
        fallen_protectorAI::JustDied(killer);
        RemoveEncounterAuras();
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_PREPARE_SHADOWSTEP_BACK)
            events.ScheduleEvent(EVENT_SHADOWSTEP_BACK, 1s);
        else
            fallen_protectorAI::DoAction(action);
    }

protected:
    void ExecuteProtectorEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_GOUGE:
                DoCastVictim(SPELL_GOUGE);
                events.ScheduleEvent(EVENT_GOUGE, 30s);
                break;
            case EVENT_SHADOWSTEP:
            {
                Unit* victim = me->GetVictim();
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, [victim](Unit* target)
                {
                    return target->IsPlayer() && target != victim && !target->HasAura(SPELL_GARROTE);
                }))
                    DoCast(target, SPELL_SHADOWSTEP_DUMMY);
                events.ScheduleEvent(EVENT_SHADOWSTEP, 30s);
                break;
            }
            case EVENT_SHADOWSTEP_BACK:
                if (Unit* victim = me->GetVictim())
                {
                    _mainTargetGUID = victim->GetGUID();
                    DoCast(victim, SPELL_SHADOWSTEP_BACK, true);
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    events.ScheduleEvent(EVENT_RESET_REACT_STATE, 3s);
                }
                break;
            case EVENT_RESET_REACT_STATE:
                me->SetReactState(REACT_AGGRESSIVE);
                if (Unit* oldVictim = ObjectAccessor::GetUnit(*me, _mainTargetGUID))
                    AttackStart(oldVictim);
                _mainTargetGUID.Clear();
                break;
            case EVENT_POISON:
                UsePoisons();
                break;
            case EVENT_AGGRO:
                me->SetReactState(REACT_AGGRESSIVE);
                events.ScheduleEvent(EVENT_SHADOWSTEP, 800ms);
                events.ScheduleEvent(EVENT_GOUGE, 23s);
                events.ScheduleEvent(EVENT_POISON, 5s, 15s);
                break;
            default:
                break;
        }
    }

    void DoFirstAggro() override
    {
        Talk(SAY_HE_AGGRO);
    }

    void DoBondOfGoldenLotus() override
    {
        Talk(SAY_HE_LOTUS);
    }

    void DoBeginMeasures() override
    {
        Talk(SAY_HE_MEASURES);

        me->RemoveAreaTrigger(SPELL_NOXIOUS_POISON_AREATRIGGER);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GARROTE);
        me->RemoveAurasDueToSpell(SPELL_NOXIOUS_POISON);
        me->RemoveAurasDueToSpell(SPELL_INSTANT_POISON);

        events.CancelEvent(EVENT_GOUGE);
        events.CancelEvent(EVENT_SHADOWSTEP);
        events.CancelEvent(EVENT_POISON);

        DoCastSelf(SPELL_MARK_OF_ANGUISH_VISUAL, true);

        if (Creature* anguish = me->SummonCreature(NPC_EMBODIED_ANGUISH, EmbodiedStonetoePos[0]))
        {
            AddMeasureNpc(anguish->GetEntry());
            Position const& landPos = EmbodiedStonetoePos[3];
            anguish->GetMotionMaster()->MoveJump(landPos.GetPositionX(), landPos.GetPositionY(), landPos.GetPositionZ() + 0.1f, 40.0f, 20.0f);
        }
    }

    void DoEndMeasures() override
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MARK_OF_ANGUISH);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHADOW_WEAKNESS_DEBUFF);
        me->RemoveAurasDueToSpell(SPELL_MARK_OF_ANGUISH_VISUAL);

        me->SetReactState(REACT_PASSIVE);
        events.ScheduleEvent(EVENT_AGGRO, 5s);
    }

    void OtherBossBeginsMeasures() override
    {
        if (IsHeroicMode())
            return;

        me->RemoveAurasDueToSpell(SPELL_NOXIOUS_POISON);
        me->RemoveAurasDueToSpell(SPELL_INSTANT_POISON);
    }

    void OtherBossEndsMeasures() override
    {
        if (!IsHeroicMode())
            UsePoisons();
    }

private:
    void UsePoisons()
    {
        uint32 nextPoison = urand(0, 1) ? SPELL_INSTANT_POISON : SPELL_NOXIOUS_POISON;
        uint32 previousPoison = nextPoison == SPELL_INSTANT_POISON ? SPELL_NOXIOUS_POISON : SPELL_INSTANT_POISON;

        DoCastSelf(nextPoison);
        me->RemoveAurasDueToSpell(previousPoison);
    }

    void RemoveEncounterAuras()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GARROTE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MARK_OF_ANGUISH);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHADOW_WEAKNESS_DEBUFF);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEBILITATION);
        me->RemoveAllAreaTriggers();
    }

    ObjectGuid _mainTargetGUID;
    ObjectGuid _fixateTargetGUID;
};

// 71480 - Sun Tenderheart
struct boss_sun_tenderheart : public fallen_protectorAI
{
    explicit boss_sun_tenderheart(Creature* creature) : fallen_protectorAI(creature), _pausedCalamity(Milliseconds::max())
    {
        SetCombatMovement(false);
        me->SetCanMelee(false);
    }

    void Reset() override
    {
        fallen_protectorAI::Reset();

        // Sha Sear can be interrupted
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_INTERRUPT, false);
        _pausedCalamity = Milliseconds::max();

        DespawnSpawns();
        me->RemoveAllAreaTriggers();
    }

    void JustEngagedWith(Unit* who) override
    {
        fallen_protectorAI::JustEngagedWith(who);

        events.ScheduleEvent(EVENT_SHA_SEAR, 500ms, 2s);
        events.ScheduleEvent(EVENT_SHADOW_WORD_BANE, 15s);
        events.ScheduleEvent(EVENT_CALAMITY, 31s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        fallen_protectorAI::EnterEvadeMode(why);
        Talk(SAY_SUN_RESET);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            Talk(SAY_SUN_KILL);
    }

    void JustDied(Unit* killer) override
    {
        fallen_protectorAI::JustDied(killer);
        Talk(SAY_SUN_DEATH);

        DespawnSpawns();
        me->RemoveAllAreaTriggers();
    }

protected:
    void ExecuteProtectorEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_SHA_SEAR:
                DoCastAOE(SPELL_SHA_SEAR);
                events.ScheduleEvent(EVENT_SHA_SEAR, 5s, 7s);
                break;
            case EVENT_SHADOW_WORD_BANE:
                DoCastAOE(SPELL_SHADOW_WORD_BANE);
                events.ScheduleEvent(EVENT_SHADOW_WORD_BANE, 25s);
                break;
            case EVENT_CALAMITY:
                Talk(SAY_SUN_CALAMITY);
                DoCastAOE(SPELL_CALAMITY);
                IncreaseAbilityCount();
                events.ScheduleEvent(EVENT_CALAMITY, 39s);
                break;
            case EVENT_DARK_MEDITATION:
                Talk(SAY_SUN_MEASURES);
                me->AddAura(SPELL_DARK_MEDITATION_VISUAL, me);
                DoCastSelf(SPELL_DARK_MEDITATION_AREATRIGGER);

                if (Creature* despair = me->SummonCreature(NPC_EMBODIED_DESPAIR, EmbodiedDespairPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 1s))
                    AddMeasureNpc(despair->GetEntry());
                if (Creature* desperation = me->SummonCreature(NPC_EMBODIED_DESPERATION, EmbodiedDesperationPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 1s))
                    AddMeasureNpc(desperation->GetEntry());

                events.ScheduleEvent(EVENT_DARK_MEDITATION_DMG, 1s);
                break;
            case EVENT_DARK_MEDITATION_DMG:
                DoCastAOE(SPELL_DARK_MEDITATION_DMG, true);
                events.ScheduleEvent(EVENT_DARK_MEDITATION_DMG, 1s);
                break;
            case EVENT_AGGRO:
                me->SetReactState(REACT_AGGRESSIVE);
                events.ScheduleEvent(EVENT_SHA_SEAR, 1s, 3s);
                events.ScheduleEvent(EVENT_SHADOW_WORD_BANE, 10s);
                events.ScheduleEvent(EVENT_CALAMITY, 2s, 39s);
                break;
            default:
                break;
        }
    }

    void DoFirstAggro() override
    {
        Talk(SAY_SUN_AGGRO);
    }

    void DoBondOfGoldenLotus() override
    {
        Talk(SAY_SUN_LOTUS);
    }

    void DoBeginMeasures() override
    {
        events.CancelEvent(EVENT_SHA_SEAR);
        events.CancelEvent(EVENT_CALAMITY);
        events.CancelEvent(EVENT_SHADOW_WORD_BANE);
        _pausedCalamity = Milliseconds::max();

        events.ScheduleEvent(EVENT_DARK_MEDITATION, 1ms);
    }

    void DoEndMeasures() override
    {
        events.CancelEvent(EVENT_DARK_MEDITATION_DMG);

        me->RemoveAurasDueToSpell(SPELL_DARK_MEDITATION_VISUAL);
        me->RemoveAurasDueToSpell(SPELL_DARK_MEDITATION_AREATRIGGER);
        me->RemoveAreaTrigger(SPELL_DARK_MEDITATION_AREATRIGGER);

        me->SetReactState(REACT_PASSIVE);
        events.ScheduleEvent(EVENT_AGGRO, 5s);
    }

    void OtherBossBeginsMeasures() override
    {
        // outside heroic difficulties Calamity is held while another protector is in Desperate Measures
        if (IsHeroicMode())
            return;

        Milliseconds remaining = events.GetTimeUntilEvent(EVENT_CALAMITY);
        if (remaining == Milliseconds::max())
            return;

        _pausedCalamity = remaining;
        events.CancelEvent(EVENT_CALAMITY);
    }

    void OtherBossEndsMeasures() override
    {
        if (IsHeroicMode() || _pausedCalamity == Milliseconds::max())
            return;

        events.ScheduleEvent(EVENT_CALAMITY, std::max(_pausedCalamity, Milliseconds(1)));
        _pausedCalamity = Milliseconds::max();
    }

private:
    void DespawnSpawns()
    {
        for (uint32 entry : { NPC_DESPAIR_SPAWN, NPC_DESPERATION_SPAWN })
        {
            std::list<Creature*> spawns;
            me->GetCreatureListWithEntryInGrid(spawns, entry, 200.0f);
            for (Creature* spawn : spawns)
                spawn->DespawnOrUnsummon();
        }
    }

    Milliseconds _pausedCalamity;
};

// Embodied Misery - 71476, Embodied Sorrow - 71481, Embodied Gloom - 71477
struct npc_rook_stonetoe_embodiedAI : public ScriptedAI
{
    explicit npc_rook_stonetoe_embodiedAI(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        events.Reset();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != EVENT_JUMP)
            return;

        events.ScheduleEvent(EVENT_AGGRO, 4s);

        if (me->GetMap()->IsHeroicOrHigher())
            DoCastAOE(SPELL_SHARED_TORMENT, true);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
    }

    void JustDied(Unit* /*killer*/) override
    {
        events.Reset();
        me->DespawnOrUnsummon(1s);

        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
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
            ExecuteEmbodiedEvent(eventId);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    virtual void ExecuteEmbodiedEvent(uint32 eventId) = 0;

    InstanceScript* _instance;
    EventMap events;
};

// 71476 - Embodied Misery
struct npc_rook_stonetoe_embodied_misery : public npc_rook_stonetoe_embodiedAI
{
    explicit npc_rook_stonetoe_embodied_misery(Creature* creature) : npc_rook_stonetoe_embodiedAI(creature) { }

    void ExecuteEmbodiedEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_AGGRO:
                me->SetReactState(REACT_AGGRESSIVE);
                events.ScheduleEvent(EVENT_DEFILED_GROUND, 3s);
                break;
            case EVENT_DEFILED_GROUND:
                DoCastVictim(SPELL_DEFILED_GROUND);
                events.ScheduleEvent(EVENT_DEFILED_GROUND, 10500ms);
                break;
            default:
                break;
        }
    }
};

// 71481 - Embodied Sorrow
struct npc_rook_stonetoe_embodied_sorrow : public npc_rook_stonetoe_embodiedAI
{
    explicit npc_rook_stonetoe_embodied_sorrow(Creature* creature) : npc_rook_stonetoe_embodiedAI(creature)
    {
        me->SetCanMelee(false);
    }

    void ExecuteEmbodiedEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_AGGRO:
                me->SetReactState(REACT_AGGRESSIVE);
                events.ScheduleEvent(EVENT_INFERNO_STRIKE, 2s);
                break;
            case EVENT_INFERNO_STRIKE:
                // the tooltip says "at his highest threat target"
                DoCastVictim(SPELL_INFERNO_STRIKE);
                events.ScheduleEvent(EVENT_INFERNO_STRIKE, 10s);
                break;
            default:
                break;
        }
    }
};

// 71477 - Embodied Gloom
struct npc_rook_stonetoe_embodied_gloom : public npc_rook_stonetoe_embodiedAI
{
    explicit npc_rook_stonetoe_embodied_gloom(Creature* creature) : npc_rook_stonetoe_embodiedAI(creature)
    {
        me->SetCanMelee(false);
    }

    void Reset() override
    {
        npc_rook_stonetoe_embodiedAI::Reset();
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_INTERRUPT, false);
    }

    void ExecuteEmbodiedEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_AGGRO:
                me->SetReactState(REACT_AGGRESSIVE);
                events.ScheduleEvent(EVENT_CORRUPTION_SHOCK, 1s);
                break;
            case EVENT_CORRUPTION_SHOCK:
                DoCastAOE(SPELL_CORRUPTION_SHOCK_AOE);
                events.ScheduleEvent(EVENT_CORRUPTION_SHOCK, 3s, 5s);
                break;
            default:
                break;
        }
    }
};

// 71478 - Embodied Anguish
struct npc_he_softfoot_embodied_anguish : public ScriptedAI
{
    explicit npc_he_softfoot_embodied_anguish(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        events.Reset();
        _targetGUID.Clear();

        me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, true);
        me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_ATTACK_ME, true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->AddAura(SPELL_SHADOW_WEAKNESS, me);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        events.ScheduleEvent(EVENT_AGGRO, 3s);
        events.ScheduleEvent(EVENT_MARK_OF_ANGUISH, 1ms);

        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id != GUID_MARK_OF_ANGUISH)
            return;

        // passing the Mark (not the first pick) puts one Shadow Weakness on every player
        if (!_targetGUID.IsEmpty())
            DoCastAOE(SPELL_SHADOW_WEAKNESS_AOE, true);

        _targetGUID = guid;

        events.CancelEvent(EVENT_CHECK_MARK_OF_ANGUISH_TARGET);
        events.ScheduleEvent(EVENT_MARK_OF_ANGUISH_TARGET_CHANGED, 500ms);
    }

    void JustDied(Unit* /*killer*/) override
    {
        events.Reset();
        me->DespawnOrUnsummon(1s);

        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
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
                case EVENT_AGGRO:
                    me->SetReactState(REACT_AGGRESSIVE);
                    FixateOnTarget();
                    break;
                case EVENT_MARK_OF_ANGUISH:
                    DoCastAOE(SPELL_MARK_OF_ANGUISH_AOE);
                    break;
                case EVENT_MARK_OF_ANGUISH_TARGET_CHANGED:
                    me->CastStop();
                    ResetThreatList();
                    if (!me->HasReactState(REACT_PASSIVE))
                        FixateOnTarget();
                    events.ScheduleEvent(EVENT_CHECK_MARK_OF_ANGUISH_TARGET, 1s);
                    break;
                case EVENT_CHECK_MARK_OF_ANGUISH_TARGET:
                {
                    Player* target = ObjectAccessor::GetPlayer(*me, _targetGUID);
                    if (!target || !target->IsAlive())
                    {
                        _targetGUID.Clear();
                        me->CastStop();
                        ResetThreatList();
                        events.ScheduleEvent(EVENT_MARK_OF_ANGUISH, 1s);
                        break;
                    }

                    if (!target->HasAura(SPELL_MARK_OF_ANGUISH, me->GetGUID()))
                        DoCast(target, SPELL_MARK_OF_ANGUISH, true);

                    events.ScheduleEvent(EVENT_CHECK_MARK_OF_ANGUISH_TARGET, 1s);
                    break;
                }
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void FixateOnTarget()
    {
        if (Player* target = ObjectAccessor::GetPlayer(*me, _targetGUID))
        {
            AddThreat(target, 10000000.0f);
            AttackStart(target);
        }
    }

    InstanceScript* _instance;
    EventMap events;
    ObjectGuid _targetGUID;
};

// Embodied Despair - 71474, Embodied Desperation - 71482
struct npc_sun_tenderheart_embodiedAI : public ScriptedAI
{
    npc_sun_tenderheart_embodiedAI(Creature* creature, uint32 manifestSpellId) : ScriptedAI(creature),
        _instance(creature->GetInstanceScript()), _summons(creature), _manifestSpellId(manifestSpellId)
    {
        SetCombatMovement(false);
        me->SetCanMelee(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        events.Reset();
        _summons.DespawnAll();
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        events.ScheduleEvent(EVENT_MANIFEST, 1s);
        DoCastSelf(_manifestSpellId, true);
        me->AddAura(SPELL_SPIRIT_BOUND_PERIODIC, me);
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);

        if (me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_SPAWNS_SYNC_HP)
            return;

        for (ObjectGuid const& guid : _summons)
            if (Creature* spawn = ObjectAccessor::GetCreature(*me, guid))
                if (spawn->IsAlive())
                    spawn->SetHealth(std::min(me->GetHealth(), spawn->GetMaxHealth()));
    }

    void JustDied(Unit* /*killer*/) override
    {
        events.Reset();
        _summons.DespawnAll();

        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        me->DespawnOrUnsummon(3s);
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
            if (eventId == EVENT_MANIFEST)
            {
                DoCastSelf(_manifestSpellId);
                events.ScheduleEvent(EVENT_MANIFEST, 9s);
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    InstanceScript* _instance;
    EventMap events;
    SummonList _summons;
    uint32 _manifestSpellId;
};

// 71474 - Embodied Despair
struct npc_sun_tenderheart_embodied_despair : public npc_sun_tenderheart_embodiedAI
{
    explicit npc_sun_tenderheart_embodied_despair(Creature* creature) : npc_sun_tenderheart_embodiedAI(creature, SPELL_MANIFEST_DESPAIR) { }
};

// 71482 - Embodied Desperation
struct npc_sun_tenderheart_embodied_desperation : public npc_sun_tenderheart_embodiedAI
{
    explicit npc_sun_tenderheart_embodied_desperation(Creature* creature) : npc_sun_tenderheart_embodiedAI(creature, SPELL_MANIFEST_DESPERATION) { }
};

// Despair Spawn - 71712, Desperation Spawn - 71993
struct npc_sun_tenderheart_spawn : public ScriptedAI
{
    explicit npc_sun_tenderheart_spawn(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        events.Reset();
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Unit* owner = summoner->ToUnit())
        {
            me->SetHealth(std::min(owner->GetHealth(), me->GetMaxHealth()));
            // damage taken by the spawn is shared with the embodied add that manifested it
            owner->CastSpell(me, SPELL_SPIRIT_BOUND_SHARE, true);
        }

        events.ScheduleEvent(EVENT_AGGRO, 2s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        events.Reset();
        me->DespawnOrUnsummon(3s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
            if (eventId == EVENT_AGGRO)
                me->SetReactState(REACT_AGGRESSIVE);
    }

private:
    EventMap events;
};

// 143491 - Calamity
class spell_sun_tenderheart_calamity : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CALAMITY_DMG, SPELL_SHADOW_WORD_BANE_DMG });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        target->RemoveAurasDueToSpell(SPELL_SHADOW_WORD_BANE_DMG);

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(GetSpell());

        // heroic: every Calamity after the first strikes for 10% more maximum health (143493 effect 1)
        Creature* creature = caster->ToCreature();
        if (creature && creature->GetMap()->IsHeroicOrHigher() && creature->IsAIEnabled())
        {
            uint32 calamityCount = creature->AI()->GetData(DATA_ABILITY_COUNT);
            if (calamityCount > 1)
            {
                if (SpellInfo const* damageInfo = sSpellMgr->GetSpellInfo(SPELL_CALAMITY_DMG, caster->GetMap()->GetDifficultyID()))
                {
                    if (damageInfo->GetEffects().size() > EFFECT_1)
                    {
                        int32 basePct = damageInfo->GetEffect(EFFECT_0).CalcValue(caster);
                        int32 stepPct = damageInfo->GetEffect(EFFECT_1).CalcValue(caster);
                        args.AddSpellBP0(basePct + stepPct * int32(calamityCount - 1));
                    }
                }
            }
        }

        caster->CastSpell(target, SPELL_CALAMITY_DMG, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sun_tenderheart_calamity::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143446 - Shadow Word: Bane
class spell_sun_tenderheart_shadow_word_bane : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOW_WORD_BANE_DMG });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_SHADOW_WORD_BANE_DMG, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_sun_tenderheart_shadow_word_bane::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143438 - Shadow Word: Bane (jump to the next target)
class spell_sun_tenderheart_shadow_word_bane_jump : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOW_WORD_BANE_DMG });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* source = GetExplTargetUnit();
        if (!source)
            return;

        targets.remove(source);
        targets.remove_if(Trinity::UnitAuraCheck(true, SPELL_SHADOW_WORD_BANE_DMG));

        // the debuff that jumped does not jump again
        if (!targets.empty())
            if (AuraEffect* jumps = source->GetAuraEffect(SPELL_SHADOW_WORD_BANE_DMG, EFFECT_0, GetCaster()->GetGUID()))
                jumps->SetAmount(0);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        // effect 0 of the new debuff carries the jumps that are left
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_SHADOW_WORD_BANE_DMG, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(GetEffectValue()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sun_tenderheart_shadow_word_bane_jump::FilterTargets, EFFECT_0,
            TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sun_tenderheart_shadow_word_bane_jump::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143434 - Shadow Word: Bane (periodic damage; effect 0 holds the number of jumps left)
class spell_sun_tenderheart_shadow_word_bane_dmg : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOW_WORD_BANE_JUMP });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        AuraEffect const* jumps = GetEffect(EFFECT_0);
        if (!jumps || jumps->GetAmount() <= 0)
            return;

        Unit* caster = GetCaster();
        Unit* owner = GetUnitOwner();
        if (!caster || !owner)
            return;

        caster->CastSpell(owner, SPELL_SHADOW_WORD_BANE_JUMP, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellBP0(jumps->GetAmount() - 1));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sun_tenderheart_shadow_word_bane_dmg::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 143019 - Corrupted Brew
class spell_rook_stonetoe_corrupted_brew_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CORRUPTED_BREW_MISSILE_1, SPELL_CORRUPTED_BREW_MISSILE_2, SPELL_CORRUPTED_BREW_MISSILE_3,
            SPELL_CORRUPTED_BREW_MISSILE_4, SPELL_CORRUPTED_BREW_MISSILE_5, SPELL_CORRUPTED_BREW_MISSILE_6, SPELL_CORRUPTED_BREW_MISSILE_7,
            SPELL_CORRUPTED_BREW_MISSILE_8 });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, GetMissileSpellId(), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rook_stonetoe_corrupted_brew_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

private:
    // heroic: the brew travels faster as the fight goes on
    uint32 GetMissileSpellId() const
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->GetMap()->IsHeroicOrHigher() || !caster->IsAIEnabled())
            return SPELL_CORRUPTED_BREW_MISSILE_1;

        uint32 brewCount = caster->AI()->GetData(DATA_ABILITY_COUNT);
        if (brewCount < 3)
            return SPELL_CORRUPTED_BREW_MISSILE_1;
        if (brewCount < 5)
            return SPELL_CORRUPTED_BREW_MISSILE_2;
        if (brewCount < 7)
            return SPELL_CORRUPTED_BREW_MISSILE_3;
        if (brewCount < 9)
            return SPELL_CORRUPTED_BREW_MISSILE_4;
        if (brewCount < 11)
            return SPELL_CORRUPTED_BREW_MISSILE_5;
        if (brewCount < 13)
            return SPELL_CORRUPTED_BREW_MISSILE_6;
        if (brewCount < 15)
            return SPELL_CORRUPTED_BREW_MISSILE_7;
        return SPELL_CORRUPTED_BREW_MISSILE_8;
    }
};

// 143962 - Inferno Strike
class spell_rook_stonetoe_inferno_strike : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        // "divides m2 * m1 Fire damage among all targets": effect 1 is split by spell_custom_attr (SPELL_ATTR0_CU_SHARE_DAMAGE)
        SetHitDamage(GetHitDamage() * GetEffectInfo(EFFECT_0).CalcValue(GetCaster()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rook_stonetoe_inferno_strike::HandleDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 143027 - Clash
class spell_rook_stonetoe_clash_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CLASH_JUMP, SPELL_CLASH_CHARGE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        // Rook and the target meet halfway
        Position center = caster->GetFirstCollisionPosition(caster->GetDistance(target) / 2.0f, caster->GetRelativeAngle(target));
        center.m_positionZ += 0.1f;

        caster->CastSpell(center, SPELL_CLASH_JUMP, true);
        target->CastSpell(center, SPELL_CLASH_CHARGE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rook_stonetoe_clash_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143958 - Corruption Shock
class spell_rook_stonetoe_corruption_shock_aoe : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        // effect 0 base points hold the missile spell (144020)
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, uint32(GetEffectValue()), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_rook_stonetoe_corruption_shock_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 145655 - Shared Torment
class spell_rook_stonetoe_shared_torment : public SpellScript
{
    void FilterTarget()
    {
        // the health link exists only on difficulties whose effect 0 is an aura (TARGET_UNIT_SRC_AREA_ENTRY); keep it to the other embodied adds
        Unit* target = GetHitUnit();
        if (!target || target == GetCaster())
        {
            PreventHitAura();
            return;
        }

        switch (target->GetEntry())
        {
            case NPC_EMBODIED_MISERY:
            case NPC_EMBODIED_SORROW:
            case NPC_EMBODIED_GLOOM:
                break;
            default:
                PreventHitAura();
                break;
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_rook_stonetoe_shared_torment::FilterTarget);
    }
};

// 143330 - Gouge
class spell_he_softfoot_gouge : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GOUGE_DMG, SPELL_GOUGE_KNOCKBACK, SPELL_SHADOWSTEP_FIXATE });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_UNIT;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* he = GetCaster()->ToCreature();
        Unit* target = GetHitUnit();
        if (!target || !he->IsAIEnabled())
            return;

        // a target facing away is knocked back instead
        if (target->isInBack(he))
        {
            he->CastSpell(target, SPELL_GOUGE_KNOCKBACK, true);
            return;
        }

        he->CastSpell(target, SPELL_GOUGE_DMG, true);

        // then He turns on someone else
        CreatureAI* ai = he->AI();
        if (Unit* newTarget = ai->SelectTarget(SelectTargetMethod::Random, 0, [target](Unit* candidate)
        {
            return candidate->IsPlayer() && candidate != target;
        }))
        {
            he->GetThreatManager().ResetAllThreat();
            he->GetThreatManager().AddThreat(newTarget, 10000000.0f);
            ai->AttackStart(newTarget);
            he->CastSpell(newTarget, SPELL_SHADOWSTEP_FIXATE, true);
            ai->SetGUID(newTarget->GetGUID(), GUID_FIXATE_TARGET);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_he_softfoot_gouge::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143262 - Shadowstep
class spell_he_softfoot_shadowstep : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOWSTEP });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_UNIT;
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Creature* he = GetCaster()->ToCreature();
        if (Unit* target = GetHitUnit())
            he->CastSpell(target, SPELL_SHADOWSTEP, true);

        if (he->IsAIEnabled())
            he->AI()->DoAction(ACTION_PREPARE_SHADOWSTEP_BACK);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_he_softfoot_shadowstep::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 143822 - Mark of Anguish (first target)
class spell_he_softfoot_mark_of_anguish_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DEBILITATION });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        GetCaster()->AddAura(SPELL_DEBILITATION, target);

        if (Creature* anguish = GetCaster()->ToCreature())
            if (anguish->IsAIEnabled())
                anguish->AI()->SetGUID(target->GetGUID(), GUID_MARK_OF_ANGUISH);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_he_softfoot_mark_of_anguish_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143842 - Mark of Anguish (cast by the marked player to pass the Mark)
class spell_he_softfoot_mark_of_anguish_transfer : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MARK_OF_ANGUISH, SPELL_DEBILITATION });
    }

    void HandleHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        Aura* mark = caster->GetAura(SPELL_MARK_OF_ANGUISH);
        if (!mark)
            return;

        caster->AddAura(SPELL_DEBILITATION, target);

        if (Unit* anguish = mark->GetCaster())
            if (Creature* anguishCreature = anguish->ToCreature())
                if (anguishCreature->IsAIEnabled())
                    anguishCreature->AI()->SetGUID(target->GetGUID(), GUID_MARK_OF_ANGUISH);

        mark->Remove();
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_he_softfoot_mark_of_anguish_transfer::HandleHit);
    }
};

// 144081 - Shadow Weakness (one stack on every player when the Mark is passed)
class spell_he_softfoot_shadow_weakness_aoe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOW_WEAKNESS_DEBUFF });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_SHADOW_WEAKNESS_DEBUFF, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_he_softfoot_shadow_weakness_aoe::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 143840 - Mark of Anguish (periodic damage on the marked player)
class spell_he_softfoot_mark_of_anguish : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MARK_OF_ANGUISH_DMG });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        // Shadow Weakness (144176, mechanic damage taken) increases this damage through the engine
        if (Unit* owner = GetUnitOwner())
            owner->CastSpell(owner, SPELL_MARK_OF_ANGUISH_DMG, CastSpellExtraArgs(aurEff).SetOriginalCaster(GetCasterGUID()));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_he_softfoot_mark_of_anguish::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 144079 - Shadow Weakness (Embodied Anguish's melee applies the debuff)
class spell_he_softfoot_shadow_weakness : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOW_WEAKNESS_DEBUFF });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        Unit* actor = eventInfo.GetActor();
        Unit* target = eventInfo.GetActionTarget();
        if (!actor || !target)
            return;

        actor->CastSpell(target, SPELL_SHADOW_WEAKNESS_DEBUFF, CastSpellExtraArgs(aurEff));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_he_softfoot_shadow_weakness::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 144396 - Vengeful Strikes
class spell_rook_stonetoe_vengeful_strikes : public AuraScript
{
    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // an interrupted channel is retried sooner
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            if (Creature* rook = caster->ToCreature())
                if (rook->IsAIEnabled())
                    rook->AI()->DoAction(ACTION_VENGEFUL_STRIKES_FAILED);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_rook_stonetoe_vengeful_strikes::OnRemove, EFFECT_2, SPELL_AURA_PERIODIC_TRIGGER_SPELL,
            AURA_EFFECT_HANDLE_REAL);
    }
};

// 143724 - Spirit Bound (keeps the Despair / Desperation Spawns at their creator's health)
class spell_sun_tenderheart_spirit_bound : public AuraScript
{
    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // the triggered spell (143755) is not in the 7.3.5 client data
        PreventDefaultAction();

        if (Creature* owner = GetUnitOwner()->ToCreature())
            if (owner->IsAIEnabled())
                owner->AI()->DoAction(ACTION_SPAWNS_SYNC_HP);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sun_tenderheart_spirit_bound::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 143546 - Dark Meditation (Meditative Field)
struct at_sun_tenderheart_dark_meditation : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (unit->IsPlayer())
                caster->AddAura(SPELL_MEDITATIVE_FIELD, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_MEDITATIVE_FIELD, at->GetCasterGuid());
    }
};

// 143235 - Noxious Poison (poison pool)
struct at_he_softfoot_noxious_poison : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (unit->IsPlayer())
                caster->AddAura(SPELL_NOXIOUS_POISON_AURA, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_NOXIOUS_POISON_AURA, at->GetCasterGuid());
    }
};

// 143960 - Defiled Ground
struct at_rook_stonetoe_defiled_ground : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->IsPlayer() && !unit->HasAura(SPELL_DEFILED_GROUND_AURA))
            unit->AddAura(SPELL_DEFILED_GROUND_AURA, unit);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_DEFILED_GROUND_AURA);
    }
};

void AddSC_boss_fallen_protectors()
{
    RegisterSiegeOfOrgrimmarCreatureAI(boss_rook_stonetoe);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_he_softfoot);
    RegisterSiegeOfOrgrimmarCreatureAI(boss_sun_tenderheart);

    RegisterSiegeOfOrgrimmarCreatureAI(npc_rook_stonetoe_embodied_misery);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_rook_stonetoe_embodied_sorrow);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_rook_stonetoe_embodied_gloom);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_he_softfoot_embodied_anguish);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sun_tenderheart_embodied_despair);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sun_tenderheart_embodied_desperation);
    RegisterSiegeOfOrgrimmarCreatureAI(npc_sun_tenderheart_spawn);

    RegisterSpellScript(spell_sun_tenderheart_calamity);
    RegisterSpellScript(spell_sun_tenderheart_shadow_word_bane);
    RegisterSpellScript(spell_sun_tenderheart_shadow_word_bane_jump);
    RegisterSpellScript(spell_sun_tenderheart_shadow_word_bane_dmg);
    RegisterSpellScript(spell_sun_tenderheart_spirit_bound);

    RegisterSpellScript(spell_rook_stonetoe_corrupted_brew_aoe);
    RegisterSpellScript(spell_rook_stonetoe_inferno_strike);
    RegisterSpellScript(spell_rook_stonetoe_clash_aoe);
    RegisterSpellScript(spell_rook_stonetoe_corruption_shock_aoe);
    RegisterSpellScript(spell_rook_stonetoe_shared_torment);
    RegisterSpellScript(spell_rook_stonetoe_vengeful_strikes);

    RegisterSpellScript(spell_he_softfoot_gouge);
    RegisterSpellScript(spell_he_softfoot_shadowstep);
    RegisterSpellScript(spell_he_softfoot_mark_of_anguish_aoe);
    RegisterSpellScript(spell_he_softfoot_mark_of_anguish_transfer);
    RegisterSpellScript(spell_he_softfoot_shadow_weakness_aoe);
    RegisterSpellScript(spell_he_softfoot_mark_of_anguish);
    RegisterSpellScript(spell_he_softfoot_shadow_weakness);

    RegisterAreaTriggerAI(at_sun_tenderheart_dark_meditation);
    RegisterAreaTriggerAI(at_he_softfoot_noxious_poison);
    RegisterAreaTriggerAI(at_rook_stonetoe_defiled_ground);
}
