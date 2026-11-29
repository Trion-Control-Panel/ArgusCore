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
#include "terrace_of_endless_spring.h"
#include "Containers.h"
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

enum LeiShiSpells
{
    SPELL_AFRAID                = 123181,
    SPELL_SPRAY                 = 123121,
    SPELL_HIDE                  = 123244,
    SPELL_HIDE_SUMMON           = 123213,   // summons Lei Shi (hidden) 63099
    SPELL_HIDE_STACKS           = 123233,
    SPELL_GET_AWAY              = 123461,
    SPELL_GET_AWAY_DAMAGE       = 123467,
    SPELL_PROTECT               = 123250,
    SPELL_PROTECT_RESPAWN       = 123493,   // inactive Animated Protector
    SPELL_PROTECT_VISUAL        = 123505,   // active Animated Protector
    SPELL_CLOUDED_IMPACT        = 123625,

    // Heroic
    SPELL_SCARY_FOG_CIRCLE      = 123797,
    SPELL_SCARY_FOG_DOT         = 123705,
    SPELL_SCARY_FOG_STACKS      = 123712,

    SPELL_LEI_SHI_TRANSFORM     = 127535
};

enum LeiShiEvents
{
    // Lei Shi
    EVENT_SPRAY                 = 1,
    EVENT_GET_AWAY,
    EVENT_GET_AWAY_CAST,
    EVENT_HIDE,
    EVENT_PROTECT,
    EVENT_CHECK_PROTECTORS,
    EVENT_BERSERK,

    // Lei Shi, after her defeat
    EVENT_OUTRO_1,
    EVENT_OUTRO_2,
    EVENT_OUTRO_3,

    // Lei Shi (hidden)
    EVENT_HIDDEN_SPRAY,

    // Reflection of Lei Shi
    EVENT_RIPPLE_1,
    EVENT_RIPPLE_2,
    EVENT_APPEAR
};

// Values kept clear of the shared ToESActions
enum LeiShiActions
{
    ACTION_ANIMATED_PROTECTOR_DIED  = 100,
    ACTION_TERMINATE_GET_AWAY_PHASE = 101,
    ACTION_TERMINATE_HIDE_PHASE     = 102,
    ACTION_LEI_SHI_APPEAR           = 103,  // sent by the Reflection at the end of the intro (ACTION_LEISHI_INTRO is the silent reload path)
    ACTION_PROTECTOR_ACTIVATE       = 104,
    ACTION_PROTECTOR_DEACTIVATE     = 105
};

enum LeiShiTexts
{
    TALK_AGGRO      = 0,
    TALK_HIDE       = 1,
    TALK_GET_AWAY   = 2,
    TALK_SLAY       = 3,
    TALK_APPEAR     = 4,
    TALK_DEFEATED   = 5,
    TALK_OUTRO_1    = 6,
    TALK_OUTRO_2    = 7,

    // Reflection of Lei Shi
    EMOTE_RIPPLE    = 0,
    EMOTE_RIPPLE_2  = 1
};

enum LeiShiPoints
{
    POINT_OUTRO_1   = 1,
    POINT_OUTRO_2   = 2
};

Position const LeiShiCenterPos = { -1017.93f, -2911.3f, 19.902f, 4.74f };

Position const LeiShiOutroPos[2] =
{
    { -1017.7f, -2864.0f, 30.4f, 4.71f },
    { -1017.8f, -2771.9f, 38.6f, 4.71f }    // where the Reflection of Lei Shi floats
};

Position const LeiShiHidePos[4] =
{
    { -990.678f,  -2890.043f, 19.172f, 3.781f },
    { -994.835f,  -2933.835f, 19.172f, 2.377f },
    { -1041.316f, -2932.84f,  19.172f, 0.733f },
    { -1045.101f, -2890.742f, 19.172f, 5.646f }
};

// Health thresholds of Protect, and how many Animated Protectors each one wakes up
uint8 const ProtectThresholds[4] = { 80, 60, 40, 20 };
uint8 const ProtectorCounts[4] = { 3, 3, 4, 4 };

constexpr uint8 LEI_SHI_DEFEAT_PCT = 2;
constexpr float GET_AWAY_HEALTH_LOSS_PCT = 4.0f;
constexpr float SCARY_FOG_SAFE_DISTANCE = 21.0f;
constexpr uint32 HIDE_STACK_COOLDOWN = 1000;   // SpellAuraOptions ProcCategoryRecovery of 123233

// 62983 - Lei Shi
struct boss_lei_shi : public BossAI
{
    boss_lei_shi(Creature* creature) : BossAI(creature, DATA_LEI_SHI), _defeated(false), _introDone(false), _hidden(false), _getAwayPhase(false),
        _shielded(false), _nextSpecialIsGetAway(false), _nextProtect(0), _pendingProtect(0), _hideStackCooldown(0), _getAwayHealthPct(0.0f) { }

    void JustAppeared() override
    {
        BossAI::JustAppeared();

        if (instance->GetBossState(DATA_LEI_SHI) == DONE)
        {
            // The instance hides her and wakes the Sha of Fear after a reload
            ApplyDefeatedState();
            return;
        }

        // Until her Reflection played the intro she is not there yet
        if (instance->GetData(DATA_LEI_INTRO) != DONE)
        {
            me->SetVisible(false);
            me->SetReactState(REACT_PASSIVE);
            me->SetImmuneToPC(true);
        }
    }

    void Reset() override
    {
        if (_defeated)
            return;

        _Reset();
        _hidden = false;
        _getAwayPhase = false;
        _shielded = false;
        _nextProtect = 0;
        _pendingProtect = 0;
        _hideStackCooldown = 0;

        me->RemoveAllAreaTriggers();
        ClearPlayerAuras();

        if (me->IsInWorld())
            ResetProtectors();
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(TALK_AGGRO);

        DoCastSelf(SPELL_AFRAID, true);
        if (IsHeroic())
            DoCastSelf(SPELL_SCARY_FOG_CIRCLE, true);

        _nextSpecialIsGetAway = urand(0, 1) != 0;
        events.ScheduleEvent(EVENT_SPRAY, 400ms);
        events.ScheduleEvent(EVENT_BERSERK, 10min);
        ScheduleSpecialSpell();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_defeated)
            return;

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        ClearPlayerAuras();
        BossAI::EnterEvadeMode(why);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(TALK_SLAY);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_defeated)
        {
            damage = 0;
            return;
        }

        // Lei Shi is not killed: at 2% she comes back to her senses and the encounter is won
        if (me->HealthBelowPctDamaged(LEI_SHI_DEFEAT_PCT, damage))
        {
            damage = 0;
            Defeat();
            return;
        }

        // Each hit that finds her while she hides takes off a stack of Hide, at most once a second
        if (_hidden && !_hideStackCooldown && attacker && attacker->IsControlledByPlayer())
        {
            if (Aura* stacks = me->GetAura(SPELL_HIDE_STACKS))
            {
                _hideStackCooldown = HIDE_STACK_COOLDOWN;
                stacks->ModStackAmount(-1);
            }
        }

        // Get Away! lasts until she lost 4% of her health
        if (_getAwayPhase && me->HasAura(SPELL_GET_AWAY) && me->HealthBelowPctDamaged(int32(_getAwayHealthPct - GET_AWAY_HEALTH_LOSS_PCT), damage))
            me->RemoveAurasDueToSpell(SPELL_GET_AWAY);

        while (_nextProtect < 4 && me->HealthBelowPctDamaged(ProtectThresholds[_nextProtect], damage))
        {
            _pendingProtect = ProtectorCounts[_nextProtect];
            ++_nextProtect;
            events.RescheduleEvent(EVENT_PROTECT, 100ms);
        }
    }

    void OnSpellFailed(SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_GET_AWAY)
            DoAction(ACTION_TERMINATE_GET_AWAY_PHASE);
        else if (spell->Id == SPELL_HIDE)
            DoAction(ACTION_TERMINATE_HIDE_PHASE);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_LEISHI_INTRO:
            case ACTION_LEI_SHI_APPEAR:
                if (_introDone || _defeated)
                    break;

                _introDone = true;
                me->SetVisible(true);
                me->SetImmuneToPC(false);
                me->SetReactState(REACT_AGGRESSIVE);
                if (action == ACTION_LEI_SHI_APPEAR)
                    Talk(TALK_APPEAR);
                break;
            case ACTION_ANIMATED_PROTECTOR_DIED:
                // One dead Animated Protector breaks Protect and puts the others back to sleep
                if (!_shielded)
                    break;
                EndProtect();
                break;
            case ACTION_TERMINATE_GET_AWAY_PHASE:
                if (!_getAwayPhase)
                    break;

                _getAwayPhase = false;
                me->RemoveAllAreaTriggers();
                if (me->IsEngaged() && !_defeated)
                    ScheduleSpecialSpell();
                break;
            case ACTION_TERMINATE_HIDE_PHASE:
                if (!_hidden)
                    break;

                _hidden = false;
                me->RemoveAurasDueToSpell(SPELL_HIDE);
                me->RemoveAurasDueToSpell(SPELL_HIDE_STACKS);
                // Only Lei Shi (hidden) is in the summons
                summons.DespawnAll();
                if (me->IsEngaged() && !_defeated)
                {
                    if (IsHeroic())
                        DoCastSelf(SPELL_SCARY_FOG_CIRCLE, true);
                    ScheduleSpecialSpell();
                }
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_OUTRO_1:
                me->SetFacingTo(LeiShiOutroPos[0].GetOrientation());
                _outroEvents.ScheduleEvent(EVENT_OUTRO_2, 500ms);
                break;
            case POINT_OUTRO_2:
                LeaveForTheShaOfFear();
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _outroEvents.Update(diff);
        while (uint32 eventId = _outroEvents.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_OUTRO_1:
                    Talk(TALK_OUTRO_1);
                    me->SetWalk(true);
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MovePoint(POINT_OUTRO_1, LeiShiOutroPos[0]);
                    break;
                case EVENT_OUTRO_2:
                    Talk(TALK_OUTRO_2);
                    _outroEvents.ScheduleEvent(EVENT_OUTRO_3, 8s);
                    break;
                case EVENT_OUTRO_3:
                    me->SetWalk(false);
                    me->GetMotionMaster()->MovePoint(POINT_OUTRO_2, LeiShiOutroPos[1]);
                    break;
                default:
                    break;
            }
        }

        if (_defeated || !UpdateVictim())
            return;

        if (_hideStackCooldown)
            _hideStackCooldown = _hideStackCooldown > diff ? _hideStackCooldown - diff : 0;

        events.Update(diff);

        // Stunned while hiding: her events wait until she is found
        if (_hidden)
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SPRAY:
                    if (!_getAwayPhase && !me->HasUnitState(UNIT_STATE_CASTING))
                        if (Unit* victim = me->GetVictim())
                            if (victim->GetTypeId() == TYPEID_PLAYER)
                                DoCast(victim, SPELL_SPRAY);
                    events.Repeat(400ms);
                    break;
                case EVENT_GET_AWAY:
                    if (_shielded || me->HasUnitState(UNIT_STATE_CASTING))
                    {
                        events.Repeat(500ms);
                        break;
                    }

                    Talk(TALK_GET_AWAY);
                    me->NearTeleportTo(LeiShiCenterPos);
                    _getAwayPhase = true;
                    _getAwayHealthPct = me->GetHealthPct();
                    events.ScheduleEvent(EVENT_GET_AWAY_CAST, 300ms);
                    break;
                case EVENT_GET_AWAY_CAST:
                    DoCastSelf(SPELL_GET_AWAY);
                    break;
                case EVENT_HIDE:
                    if (_shielded || me->HasUnitState(UNIT_STATE_CASTING))
                    {
                        events.Repeat(500ms);
                        break;
                    }

                    Talk(TALK_HIDE);
                    me->RemoveAurasDueToSpell(SPELL_SCARY_FOG_CIRCLE);
                    _hidden = true;
                    DoCastSelf(SPELL_HIDE);
                    return;
                case EVENT_PROTECT:
                    if (_shielded || _getAwayPhase || me->HasUnitState(UNIT_STATE_CASTING))
                    {
                        events.Repeat(500ms);
                        break;
                    }

                    StartProtect(_pendingProtect);
                    break;
                case EVENT_CHECK_PROTECTORS:
                    // An active protector that left the fight (evade) must not leave her immune forever
                    if (!_shielded)
                        break;
                    if (!HasActiveProtector())
                        EndProtect();
                    else
                        events.Repeat(1s);
                    break;
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_TOES_BERSERK, true);
                    break;
                default:
                    break;
            }

            if (_hidden)
                return;
        }
    }

private:
    void ScheduleSpecialSpell()
    {
        events.ScheduleEvent(_nextSpecialIsGetAway ? EVENT_GET_AWAY : EVENT_HIDE, 32s);
        _nextSpecialIsGetAway = !_nextSpecialIsGetAway;
    }

    void ClearPlayerAuras()
    {
        for (uint32 spellId : { SPELL_SCARY_FOG_DOT, SPELL_SCARY_FOG_STACKS, SPELL_SPRAY })
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
    }

    void CollectProtectors()
    {
        if (!_protectorSpawnIds.empty())
            return;

        std::list<Creature*> protectors;
        me->GetCreatureListWithEntryInGrid(protectors, NPC_ANIMATED_PROTECTOR, 150.0f);
        for (Creature* protector : protectors)
            if (protector->GetSpawnId())
                _protectorSpawnIds.push_back(protector->GetSpawnId());
    }

    // After a wipe every Animated Protector is back, asleep
    void ResetProtectors()
    {
        CollectProtectors();
        for (ObjectGuid::LowType spawnId : _protectorSpawnIds)
        {
            Creature* protector = me->GetMap()->GetCreatureBySpawnId(spawnId);
            if (!protector)
                me->GetMap()->Respawn(SPAWN_TYPE_CREATURE, spawnId);
            else if (!protector->IsAlive())
                protector->Respawn(true);
            else if (protector->IsAIEnabled())
                protector->AI()->DoAction(ACTION_PROTECTOR_DEACTIVATE);
        }
    }

    bool HasActiveProtector() const
    {
        for (ObjectGuid::LowType spawnId : _protectorSpawnIds)
            if (Creature* protector = me->GetMap()->GetCreatureBySpawnId(spawnId))
                if (protector->IsAlive() && protector->IsInCombat() && !protector->HasAura(SPELL_PROTECT_RESPAWN))
                    return true;
        return false;
    }

    void StartProtect(uint8 count)
    {
        CollectProtectors();

        std::vector<Creature*> sleeping;
        for (ObjectGuid::LowType spawnId : _protectorSpawnIds)
            if (Creature* protector = me->GetMap()->GetCreatureBySpawnId(spawnId))
                if (protector->IsAlive() && protector->HasAura(SPELL_PROTECT_RESPAWN) && protector->IsAIEnabled())
                    sleeping.push_back(protector);

        // Without a protector to kill, Protect could never be broken
        if (sleeping.empty())
            return;

        Trinity::Containers::RandomResize(sleeping, count);
        DoCastSelf(SPELL_PROTECT, true);
        _shielded = true;

        for (Creature* protector : sleeping)
            protector->AI()->DoAction(ACTION_PROTECTOR_ACTIVATE);

        events.ScheduleEvent(EVENT_CHECK_PROTECTORS, 1s);
    }

    void EndProtect()
    {
        _shielded = false;
        me->RemoveAurasDueToSpell(SPELL_PROTECT);
        events.CancelEvent(EVENT_CHECK_PROTECTORS);

        for (ObjectGuid::LowType spawnId : _protectorSpawnIds)
            if (Creature* protector = me->GetMap()->GetCreatureBySpawnId(spawnId))
                if (protector->IsAlive() && protector->IsAIEnabled())
                    protector->AI()->DoAction(ACTION_PROTECTOR_DEACTIVATE);
    }

    void ApplyDefeatedState()
    {
        _defeated = true;
        _hidden = false;
        _getAwayPhase = false;
        _shielded = false;
        events.Reset();
        me->InterruptNonMeleeSpells(true);
        me->RemoveAllAuras();
        me->RemoveAllAreaTriggers();
        me->SetVisible(true);
        me->SetFaction(FACTION_FRIENDLY);
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        me->AttackStop();
        me->CombatStop(true);
        me->SetRegenerateHealth(false);
        DoCastSelf(SPELL_LEI_SHI_TRANSFORM, true);
    }

    void Defeat()
    {
        summons.DespawnAll();
        if (_shielded)
            EndProtect();
        ApplyDefeatedState();

        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        ClearPlayerAuras();
        instance->SetBossState(DATA_LEI_SHI, DONE);

        Talk(TALK_DEFEATED);
        _outroEvents.ScheduleEvent(EVENT_OUTRO_1, 15s);
    }

    // End of the outro: Lei Shi joins her reflection and the way to the Sha of Fear opens
    void LeaveForTheShaOfFear()
    {
        std::list<Creature*> reflections;
        me->GetCreatureListWithEntryInGrid(reflections, NPC_REFLECTION_OF_LEI_SHI, 50.0f);
        if (Creature* reflection = ObjectAccessor::GetCreature(*me, instance->GetGuidData(NPC_REFLECTION_OF_LEI_SHI)))
            reflections.push_back(reflection);
        for (Creature* reflection : reflections)
            reflection->SetVisible(false);

        me->SetVisible(false);

        if (Creature* sha = instance->GetCreature(DATA_SHA_OF_FEAR))
            if (sha->IsAIEnabled())
                sha->AI()->DoAction(ACTION_SHA_INTRO);
    }

    EventMap _outroEvents;
    std::vector<ObjectGuid::LowType> _protectorSpawnIds;
    bool _defeated;
    bool _introDone;
    bool _hidden;
    bool _getAwayPhase;
    bool _shielded;
    bool _nextSpecialIsGetAway;
    uint8 _nextProtect;
    uint8 _pendingProtect;
    uint32 _hideStackCooldown;
    float _getAwayHealthPct;
};

// 62995 - Animated Protector
struct npc_lei_shi_animated_protector : public ScriptedAI
{
    npc_lei_shi_animated_protector(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void JustAppeared() override
    {
        Deactivate();
    }

    void Reset() override
    {
        if (me->IsInWorld())
            Deactivate();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_PROTECTOR_ACTIVATE:
                me->RemoveAurasDueToSpell(SPELL_PROTECT_RESPAWN);
                me->SetFullHealth();
                me->SetUninteractible(false);
                me->SetImmuneToPC(false);
                me->SetReactState(REACT_AGGRESSIVE);
                DoCastSelf(SPELL_PROTECT_VISUAL, true);
                DoZoneInCombat();
                break;
            case ACTION_PROTECTOR_DEACTIVATE:
                me->CombatStop(true);
                Deactivate();
                break;
            default:
                break;
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* leiShi = _instance->GetCreature(DATA_LEI_SHI))
            if (leiShi->IsAIEnabled())
                leiShi->AI()->DoAction(ACTION_ANIMATED_PROTECTOR_DIED);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        UpdateVictim();
    }

private:
    void Deactivate()
    {
        me->RemoveAurasDueToSpell(SPELL_PROTECT_VISUAL);
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        me->SetImmuneToPC(true);
        if (me->IsAlive())
            DoCastSelf(SPELL_PROTECT_RESPAWN, true);
    }

    InstanceScript* _instance;
};

// 63099 - Lei Shi (hidden): sprays random players from where Lei Shi hides
struct npc_lei_shi_hidden : public ScriptedAI
{
    npc_lei_shi_hidden(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
        SetCombatMovement(false);
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_HIDDEN_SPRAY, 400ms);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_HIDDEN_SPRAY)
            return;

        if (!me->HasUnitState(UNIT_STATE_CASTING))
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                DoCast(target, SPELL_SPRAY);

        _events.Repeat(400ms);
    }

private:
    EventMap _events;
};

// 71095 - Reflection of Lei Shi
struct npc_lei_shi_reflection : public ScriptedAI
{
    npc_lei_shi_reflection(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _introStarted(false) { }

    void DoAction(int32 action) override
    {
        if (action != ACTION_LEISHI_INTRO || _introStarted)
            return;

        _introStarted = true;
        _events.ScheduleEvent(EVENT_RIPPLE_1, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_RIPPLE_1:
                    DoCastSelf(SPELL_CLOUDED_IMPACT);
                    Talk(EMOTE_RIPPLE);
                    _events.ScheduleEvent(EVENT_RIPPLE_2, 14s);
                    break;
                case EVENT_RIPPLE_2:
                    DoCastSelf(SPELL_CLOUDED_IMPACT);
                    Talk(EMOTE_RIPPLE_2);
                    _events.ScheduleEvent(EVENT_APPEAR, 10s);
                    break;
                case EVENT_APPEAR:
                    if (Creature* leiShi = _instance->GetCreature(DATA_LEI_SHI))
                        if (leiShi->IsAIEnabled())
                            leiShi->AI()->DoAction(ACTION_LEI_SHI_APPEAR);
                    break;
                default:
                    break;
            }
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _introStarted;
};

// 123244 - Hide
class spell_lei_shi_hide : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HIDE_STACKS, SPELL_HIDE_SUMMON });
    }

    // Lei Shi is found with area damage: she must stay attackable for implicit (area) targets, the invisibility hides her from tab-targeting
    void PreventUnattackable(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        PreventDefaultAction();
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->NearTeleportTo(LeiShiHidePos[urand(0, 3)]);
        target->CastSpell(target, SPELL_HIDE_STACKS, true);
        if (Aura* stacks = target->GetAura(SPELL_HIDE_STACKS))
            stacks->SetStackAmount(uint8(std::max<uint32>(1, stacks->GetSpellInfo()->StackAmount)));
        target->CastSpell(target, SPELL_HIDE_SUMMON, true);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_HIDE_STACKS);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_lei_shi_hide::PreventUnattackable, EFFECT_2, SPELL_AURA_MOD_UNATTACKABLE, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_lei_shi_hide::PreventUnattackable, EFFECT_2, SPELL_AURA_MOD_UNATTACKABLE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectApply += AuraEffectApplyFn(spell_lei_shi_hide::HandleApply, EFFECT_1, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_lei_shi_hide::HandleRemove, EFFECT_1, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// 123233 - Hide (stacks)
class spell_lei_shi_hide_stacks : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* leiShi = GetTarget()->ToCreature())
            if (leiShi->IsAIEnabled())
                leiShi->AI()->DoAction(ACTION_TERMINATE_HIDE_PHASE);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_lei_shi_hide_stacks::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 123461 - Get Away!
class spell_lei_shi_get_away : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* leiShi = GetTarget()->ToCreature())
            if (leiShi->IsAIEnabled())
                leiShi->AI()->DoAction(ACTION_TERMINATE_GET_AWAY_PHASE);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_lei_shi_get_away::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 123467 - Get Away!
class spell_lei_shi_get_away_damage : public SpellScript
{
    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Player* target = GetHitPlayer();
        if (!caster || !target)
            return;

        // Players fighting their way towards Lei Shi take half damage
        if (target->isMoving() && !target->HasUnitMovementFlag(MOVEMENTFLAG_BACKWARD) && target->isInFront(caster))
            SetHitDamage(GetHitDamage() / 2);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lei_shi_get_away_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 123705 - Scary Fog
class spell_lei_shi_scary_fog : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The fog hurts everybody who keeps away from Lei Shi
        targets.clear();

        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->GetMap()->DoOnPlayers([&](Player* player)
        {
            if (player->IsAlive() && !player->IsGameMaster() && player->GetExactDist2d(caster) >= SCARY_FOG_SAFE_DISTANCE)
                targets.push_back(player);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lei_shi_scary_fog::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_lei_shi_scary_fog_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SCARY_FOG_STACKS });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_SCARY_FOG_STACKS, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_lei_shi_scary_fog_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 123712 - Scary Fog (stacks)
class spell_lei_shi_scary_fog_stacks : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Each player stacks the debuff on itself only
        targets.clear();
        if (Unit* caster = GetCaster())
            targets.push_back(caster);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_lei_shi_scary_fog_stacks::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

void AddSC_boss_lei_shi()
{
    RegisterTerraceOfEndlessSpringCreatureAI(boss_lei_shi);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_lei_shi_animated_protector);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_lei_shi_hidden);
    RegisterTerraceOfEndlessSpringCreatureAI(npc_lei_shi_reflection);
    RegisterSpellScript(spell_lei_shi_hide);
    RegisterSpellScript(spell_lei_shi_hide_stacks);
    RegisterSpellScript(spell_lei_shi_get_away);
    RegisterSpellScript(spell_lei_shi_get_away_damage);
    RegisterSpellAndAuraScriptPair(spell_lei_shi_scary_fog, spell_lei_shi_scary_fog_aura);
    RegisterSpellScript(spell_lei_shi_scary_fog_stacks);
}
