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
#include "shadopan_monastery.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

enum GuCloudstrikeSpells
{
    // Gu Cloudstrike
    SPELL_LIGHTNING_PURGE           = 114927,
    SPELL_INVOKE_LIGHTNING          = 106984,
    SPELL_CHARGING_SOUL             = 110945,
    SPELL_OVERCHARGED_SOUL          = 110852,
    SPELL_OVERCHARGED_SOUL_DAMAGE   = 111129,

    // Azure Serpent
    SPELL_LIGHTNING_SHIELDED        = 123496,
    SPELL_STATIC_FIELD              = 106923,
    SPELL_LIGHTNING_BREATH          = 102573,
    SPELL_MAGNETIC_SHROUD           = 107140
};

enum GuCloudstrikeEvents
{
    // Gu Cloudstrike
    EVENT_INVOKE_LIGHTNING          = 1,
    EVENT_OVERCHARGED_SOUL,

    // Azure Serpent
    EVENT_SERPENT_MOVE,
    EVENT_STATIC_FIELD,
    EVENT_LIGHTNING_BREATH,
    EVENT_MAGNETIC_SHROUD
};

enum GuCloudstrikePhases
{
    PHASE_GU_ONE                    = 1,
    PHASE_GU_CHARGING,
    PHASE_GU_OVERCHARGED
};

enum AzureSerpentPhases
{
    PHASE_SERPENT_IDLE              = 0,
    PHASE_SERPENT_FLYING,
    PHASE_SERPENT_STATIC_FIELD,
    PHASE_SERPENT_LANDED
};

enum GuCloudstrikeMisc
{
    AZURE_SERPENT_FLIGHT_POINTS     = 3,
    POINT_SERPENT_LANDING           = 4
};

// The serpent circles the courtyard (points 1..3), then lands next to Gu when he starts charging his soul
Position const AzureSerpentPath[AZURE_SERPENT_FLIGHT_POINTS] =
{
    { 3835.01f, 2906.63f, 753.33f, 0.0f },
    { 3850.37f, 2738.14f, 814.84f, 0.0f },
    { 3758.79f, 2692.08f, 778.60f, 0.0f }
};

Position const AzureSerpentLandingPos = { 3736.37f, 2680.89f, 778.60f, 0.0f };

// 56747 - Gu Cloudstrike
struct boss_gu_cloudstrike : public BossAI
{
    boss_gu_cloudstrike(Creature* creature) : BossAI(creature, BOSS_GU_CLOUDSTRIKE), _introDone(false), _phase(PHASE_GU_ONE) { }

    void Reset() override
    {
        _Reset();
        _phase = PHASE_GU_ONE;
        me->RemoveAurasDueToSpell(SPELL_CHARGING_SOUL);
        me->RemoveAurasDueToSpell(SPELL_OVERCHARGED_SOUL);
        me->SetReactState(REACT_AGGRESSIVE);

        if (Creature* serpent = instance->GetCreature(DATA_AZURE_SERPENT))
            if (serpent->IsAIEnabled())
                serpent->AI()->DoAction(ACTION_AZURE_SERPENT_RESET);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_INVOKE_LIGHTNING, 5s, 10s);

        if (Creature* serpent = instance->GetCreature(DATA_AZURE_SERPENT))
            if (serpent->IsAIEnabled())
                serpent->AI()->DoAction(ACTION_AZURE_SERPENT_ENGAGE);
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
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_phase != PHASE_GU_ONE || !me->HealthBelowPctDamaged(50, damage))
            return;

        // Gu stops fighting and pours his soul into the Azure Serpent
        _phase = PHASE_GU_CHARGING;
        events.CancelEvent(EVENT_INVOKE_LIGHTNING);
        me->InterruptNonMeleeSpells(false);
        me->SetReactState(REACT_PASSIVE);
        me->AttackStop();
        DoCastSelf(SPELL_CHARGING_SOUL, true);

        if (Creature* serpent = instance->GetCreature(DATA_AZURE_SERPENT))
            if (serpent->IsAIEnabled())
                serpent->AI()->DoAction(ACTION_AZURE_SERPENT_PHASE_TWO);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_GU_INTRO:
                // Gu purges the guardians that stand at his side before the players arrive
                if (_introDone || instance->GetBossState(BOSS_GU_CLOUDSTRIKE) == DONE)
                    break;
                _introDone = true;
                DoCastSelf(SPELL_LIGHTNING_PURGE);
                break;
            case ACTION_GU_PHASE_THREE:
                // The serpent is dead: its energy flows back into Gu
                if (_phase != PHASE_GU_CHARGING)
                    break;
                _phase = PHASE_GU_OVERCHARGED;
                me->RemoveAurasDueToSpell(SPELL_CHARGING_SOUL);
                DoCastSelf(SPELL_OVERCHARGED_SOUL, true);
                me->SetReactState(REACT_AGGRESSIVE);
                events.ScheduleEvent(EVENT_OVERCHARGED_SOUL, 2500ms);
                break;
            default:
                break;
        }
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_INVOKE_LIGHTNING:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    DoCast(target, SPELL_INVOKE_LIGHTNING);
                events.Repeat(5s, 10s);
                break;
            case EVENT_OVERCHARGED_SOUL:
                DoCastSelf(SPELL_OVERCHARGED_SOUL_DAMAGE, true);
                events.Repeat(2500ms);
                break;
            default:
                break;
        }
    }

private:
    bool _introDone;
    uint8 _phase;
};

// 56754 - Azure Serpent
struct npc_azure_serpent : public ScriptedAI
{
    npc_azure_serpent(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _phase(PHASE_SERPENT_IDLE),
        _nextPoint(0) { }

    void Reset() override
    {
        _events.Reset();
        _phase = PHASE_SERPENT_IDLE;
        _nextPoint = 0;

        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        if (!me->HasAura(SPELL_LIGHTNING_SHIELDED))
            DoCastSelf(SPELL_LIGHTNING_SHIELDED, true);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Creature* gu = _instance->GetCreature(BOSS_GU_CLOUDSTRIKE))
            if (gu->IsAIEnabled())
                gu->AI()->DoAction(ACTION_GU_PHASE_THREE);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_AZURE_SERPENT_ENGAGE:
                if (_phase != PHASE_SERPENT_IDLE)
                    break;
                _phase = PHASE_SERPENT_FLYING;
                _events.ScheduleEvent(EVENT_SERPENT_MOVE, 100ms);
                break;
            case ACTION_AZURE_SERPENT_PHASE_TWO:
                if (!me->IsAlive() || _phase == PHASE_SERPENT_LANDED)
                    break;
                // Also valid while still flying the opening circuit: the landing replaces the rest of the path
                _phase = PHASE_SERPENT_LANDED;
                _events.Reset();
                _events.ScheduleEvent(EVENT_MAGNETIC_SHROUD, 10s, 15s);
                _events.ScheduleEvent(EVENT_LIGHTNING_BREATH, 2500ms, 7500ms);
                me->RemoveAurasDueToSpell(SPELL_LIGHTNING_SHIELDED);
                me->SetReactState(REACT_AGGRESSIVE);
                me->GetMotionMaster()->MovePoint(POINT_SERPENT_LANDING, AzureSerpentLandingPos, false);
                DoZoneInCombat();
                break;
            case ACTION_AZURE_SERPENT_RESET:
                if (!me->IsAlive())
                    me->Respawn(true);
                else
                {
                    me->CombatStop(true);
                    me->GetThreatManager().ClearAllThreat();
                    me->GetMotionMaster()->Clear();
                    me->NearTeleportTo(me->GetHomePosition());
                    Reset();
                }
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || _phase != PHASE_SERPENT_FLYING)
            return;

        if (id < AZURE_SERPENT_FLIGHT_POINTS)
        {
            _nextPoint = id;
            _events.ScheduleEvent(EVENT_SERPENT_MOVE, 500ms);
        }
        else if (id == AZURE_SERPENT_FLIGHT_POINTS)
        {
            // Circuit done: the serpent hovers over the courtyard and charges the ground
            _phase = PHASE_SERPENT_STATIC_FIELD;
            _events.ScheduleEvent(EVENT_STATIC_FIELD, 10s);
            DoZoneInCombat();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_phase == PHASE_SERPENT_IDLE)
            return;

        _events.Update(diff);

        if (_phase == PHASE_SERPENT_FLYING)
        {
            if (_events.ExecuteEvent() == EVENT_SERPENT_MOVE && _nextPoint < AZURE_SERPENT_FLIGHT_POINTS)
                me->GetMotionMaster()->MovePoint(_nextPoint + 1, AzureSerpentPath[_nextPoint], false);
            return;
        }

        if (!UpdateVictim())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_STATIC_FIELD:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_STATIC_FIELD);
                    _events.Repeat(10s);
                    break;
                case EVENT_MAGNETIC_SHROUD:
                    DoCastSelf(SPELL_MAGNETIC_SHROUD);
                    _events.Repeat(10s, 15s);
                    break;
                case EVENT_LIGHTNING_BREATH:
                    if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat, 0, 0.0f, true))
                    {
                        me->SetFacingToObject(target);
                        DoCastSelf(SPELL_LIGHTNING_BREATH);
                    }
                    _events.Repeat(7500ms, 12500ms);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    uint8 _phase;
    uint32 _nextPoint;
};

// 7656 - Gu Cloudstrike's courtyard
class at_gu_intro : public AreaTriggerScript
{
public:
    at_gu_intro() : AreaTriggerScript("at_gu_intro") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/) override
    {
        if (player->IsGameMaster())
            return false;

        if (InstanceScript* instance = player->GetInstanceScript())
            if (Creature* gu = instance->GetCreature(BOSS_GU_CLOUDSTRIKE))
                if (gu->IsAIEnabled())
                    gu->AI()->DoAction(ACTION_GU_INTRO);

        return false;
    }
};

// 114927 - Lightning Purge
class spell_gu_cloudstrike_lightning_purge : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Both area-entry effects have no target condition of their own: only the Shado-Pan Guardians are purged
        targets.remove_if([](WorldObject* target) { return target->GetEntry() != NPC_SHADO_PAN_GUARDIAN; });
    }

    void HandleDespawn(SpellEffIndex /*effIndex*/)
    {
        if (Creature* guardian = GetHitCreature())
            guardian->DespawnOrUnsummon(2s, Seconds(WEEK));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_gu_cloudstrike_lightning_purge::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_gu_cloudstrike_lightning_purge::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_gu_cloudstrike_lightning_purge::HandleDespawn, EFFECT_1, SPELL_EFFECT_APPLY_AURA);
    }
};

void AddSC_boss_gu_cloudstrike()
{
    RegisterShadopanMonasteryCreatureAI(boss_gu_cloudstrike);
    RegisterShadopanMonasteryCreatureAI(npc_azure_serpent);
    new at_gu_intro();
    RegisterSpellScript(spell_gu_cloudstrike_lightning_purge);
}
