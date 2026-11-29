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
#include "Containers.h"
#include "DB2Structure.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum ShadopanMonasterySpells
{
    // Shado-Pan Ambusher
    SPELL_COSMETIC_STEALTH          = 91194,
    SPELL_FLIP_OUT                  = 128248,

    // Shado-Pan archers
    SPELL_ICE_ARROW                 = 126114,

    // Slain Shado-Pan Defender
    SPELL_PURIFICATION_RITUAL       = 111690,
    SPELL_APPARITIONS_SHIELD        = 112060,

    // Residual Hatred
    SPELL_CURSE_OF_AGONY            = 112999,
    SPELL_RING_OF_MALICE            = 112932,
    SPELL_SHADOW_BOLT               = 112998,

    // Vestige of Hatred
    SPELL_BLACK_CLEAVE              = 113020,
    SPELL_DEATH_GRIP                = 113021,
    SPELL_TOUCH_OF_WEAKNESS         = 113022,

    // Fragment of Hatred
    SPELL_SINISTER_STRIKE           = 112931,
    SPELL_VOLLEY_OF_HATRED          = 112911,

    // Explosive
    SPELL_EXPLOSION                 = 106966
};

enum ShadopanMonasteryEvents
{
    // Shado-Pan Ambusher
    EVENT_FLIP_OUT                  = 1,

    // Shado-Pan archers
    EVENT_SHOOT,

    // Residual Hatred
    EVENT_CURSE_OF_AGONY,
    EVENT_RING_OF_MALICE,
    EVENT_SHADOW_BOLT,

    // Vestige of Hatred
    EVENT_BLACK_CLEAVE,
    EVENT_DEATH_GRIP,
    EVENT_TOUCH_OF_WEAKNESS,

    // Fragment of Hatred
    EVENT_SINISTER_STRIKE,
    EVENT_VOLLEY_OF_HATRED
};

enum ShadopanMonasteryMisc
{
    POINT_AMBUSH_JUMP               = 1,

    AREATRIGGER_ICE_ARCHERS_BEGIN   = 8271,
    AREATRIGGER_ICE_ARCHERS_END     = 8272,
    AREATRIGGER_FIRE_ARCHERS_BEGIN  = 7121,
    AREATRIGGER_FIRE_ARCHERS_END    = 7126
};

// 59752 - Shado-Pan Ambusher
struct npc_shadopan_ambusher : public ScriptedAI
{
    npc_shadopan_ambusher(Creature* creature) : ScriptedAI(creature), _ambushed(false) { }

    void JustAppeared() override
    {
        ScriptedAI::JustAppeared();
        DoCastSelf(SPELL_COSMETIC_STEALTH, true);
    }

    void Reset() override
    {
        _events.Reset();
        _ambushed = false;
        _ambushTarget.Clear();
        if (me->IsInWorld() && !me->HasAura(SPELL_COSMETIC_STEALTH))
            DoCastSelf(SPELL_COSMETIC_STEALTH, true);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_ambushed || me->IsEngaged())
        {
            ScriptedAI::MoveInLineOfSight(who);
            return;
        }

        // Only a player can spring the ambush (the reference reacted to any unit that came close)
        Player* player = who->ToPlayer();
        if (!player || player->IsGameMaster() || !me->IsValidAttackTarget(player) || !me->IsWithinDistInMap(player, 35.0f)
            || !me->IsWithinLOSInMap(player))
            return;

        _ambushed = true;
        _ambushTarget = player->GetGUID();
        me->RemoveAurasDueToSpell(SPELL_COSMETIC_STEALTH);
        me->GetMotionMaster()->MoveJump(player->GetPositionX() + frand(-2.0f, 2.0f), player->GetPositionY() + frand(-2.0f, 2.0f),
            player->GetPositionZ(), 20.0f, 20.0f, POINT_AMBUSH_JUMP);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != POINT_AMBUSH_JUMP)
            return;

        if (Unit* target = ObjectAccessor::GetUnit(*me, _ambushTarget))
            if (me->IsValidAttackTarget(target))
                AttackStart(target);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        me->RemoveAurasDueToSpell(SPELL_COSMETIC_STEALTH);
        _events.ScheduleEvent(EVENT_FLIP_OUT, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_FLIP_OUT)
        {
            // The ambusher flips out and goes after a random enemy
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
            {
                ResetThreatList();
                AddThreat(target, 1000000.0f);
                DoCastSelf(SPELL_FLIP_OUT, true);
            }
            _events.Repeat(3s, 5s);
        }
    }

private:
    EventMap _events;
    bool _ambushed;
    ObjectGuid _ambushTarget;
};

// 64549 - Shado-Pan Ice Archer, 56767 - Shado-Pan Fire Archer
struct npc_shadopan_archery : public ScriptedAI
{
    npc_shadopan_archery(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        // The archers shoot from far above the paths, out of reach of the players' visibility updates
        me->setActive(true);
        _events.Reset();
        _events.ScheduleEvent(EVENT_SHOOT, 2s, 4s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() != EVENT_SHOOT)
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
        {
            _events.Repeat(1s);
            return;
        }

        uint32 archery = _instance->GetData(DATA_ARCHERY);
        if (archery == ARCHERY_ICE_ARCHERS && me->GetEntry() == NPC_SHADO_PAN_ICE_ARCHER)
        {
            // The ice archers rain arrows on the practice targets along the path
            if (Creature* target = SelectArcheryTarget())
                DoCast(target, SPELL_ICE_ARROW);
            _events.Repeat(2s, 4s);
        }
        else if (archery == ARCHERY_FIRE_ARCHERS && me->GetEntry() == NPC_SHADO_PAN_FIRE_ARCHER)
        {
            // The fire archers shoot at the players crossing the courtyard
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 150.0f);
            players.remove_if([](Player const* player) { return player->IsGameMaster(); });
            if (!players.empty())
                DoCast(Trinity::Containers::SelectRandomContainerElement(players), SPELL_ICE_ARROW);
            _events.Repeat(5s, 10s);
        }
        else
            _events.Repeat(5s);
    }

private:
    Creature* SelectArcheryTarget()
    {
        if (_targets.empty())
        {
            std::list<Creature*> targets;
            me->GetCreatureListWithEntryInGrid(targets, NPC_ICE_ARROW_TARGET, 250.0f);
            for (Creature* target : targets)
                _targets.push_back(target->GetGUID());
        }

        if (_targets.empty())
            return nullptr;

        return ObjectAccessor::GetCreature(*me, Trinity::Containers::SelectRandomContainerElement(_targets));
    }

    InstanceScript* _instance;
    EventMap _events;
    std::vector<ObjectGuid> _targets;
};

// 58803 - Residual Hatred, 58807 - Vestige of Hatred, 58810 - Fragment of Hatred
struct npc_shadopan_hatred : public ScriptedAI
{
    npc_shadopan_hatred(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        switch (me->GetEntry())
        {
            case NPC_RESIDUAL_HATRED:
                _events.ScheduleEvent(EVENT_CURSE_OF_AGONY, 1s, 5s);
                _events.ScheduleEvent(EVENT_RING_OF_MALICE, 12500ms, 15s);
                _events.ScheduleEvent(EVENT_SHADOW_BOLT, 2500ms, 10s);
                break;
            case NPC_VESTIGE_OF_HATRED:
                _events.ScheduleEvent(EVENT_BLACK_CLEAVE, 15s);
                _events.ScheduleEvent(EVENT_DEATH_GRIP, 7500ms, 12500ms);
                _events.ScheduleEvent(EVENT_TOUCH_OF_WEAKNESS, 20s, 25s);
                break;
            default:
                _events.ScheduleEvent(EVENT_SINISTER_STRIKE, 2500ms, 10s);
                _events.ScheduleEvent(EVENT_VOLLEY_OF_HATRED, 7500ms, 12500ms);
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        // While the apparitions of the fallen defenders shield them, the hatreds cannot be harmed
        if (me->HasAura(SPELL_APPARITIONS_SHIELD))
            damage = 0;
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
                case EVENT_CURSE_OF_AGONY:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_CURSE_OF_AGONY);
                    _events.Repeat(1s, 5s);
                    break;
                case EVENT_RING_OF_MALICE:
                    DoCastSelf(SPELL_RING_OF_MALICE);
                    _events.Repeat(12500ms, 15s);
                    break;
                case EVENT_SHADOW_BOLT:
                    DoCastVictim(SPELL_SHADOW_BOLT);
                    _events.Repeat(2500ms, 10s);
                    break;
                case EVENT_BLACK_CLEAVE:
                    DoCastVictim(SPELL_BLACK_CLEAVE);
                    _events.Repeat(15s);
                    break;
                case EVENT_DEATH_GRIP:
                    if (Unit* target = SelectTarget(SelectTargetMethod::MaxDistance, 0, 0.0f, true))
                        DoCast(target, SPELL_DEATH_GRIP);
                    _events.Repeat(7500ms, 12500ms);
                    break;
                case EVENT_TOUCH_OF_WEAKNESS:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                        DoCast(target, SPELL_TOUCH_OF_WEAKNESS);
                    _events.Repeat(20s, 25s);
                    break;
                case EVENT_SINISTER_STRIKE:
                    DoCastVictim(SPELL_SINISTER_STRIKE);
                    _events.Repeat(2500ms, 10s);
                    break;
                case EVENT_VOLLEY_OF_HATRED:
                    DoCastAOE(SPELL_VOLLEY_OF_HATRED);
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
    EventMap _events;
};

// 115055 - Explosive
class spell_shadopan_explosion : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EXPLOSION });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // The carrier blows up when it dies
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_EXPLOSION, true);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_shadopan_explosion::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 111698 - Apparitions
class spell_shadopan_apparitions : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_PURIFICATION_RITUAL }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();

        Unit* target = GetTarget();

        // Once the fallen defender has been purified, its apparitions stop shielding the hatreds around it
        if (target->HasAura(SPELL_PURIFICATION_RITUAL))
        {
            Remove();
            return;
        }

        std::list<Creature*> hatreds;
        target->GetCreatureListWithEntryInGrid(hatreds, NPC_RESIDUAL_HATRED, 20.0f);
        target->GetCreatureListWithEntryInGrid(hatreds, NPC_VESTIGE_OF_HATRED, 20.0f);
        target->GetCreatureListWithEntryInGrid(hatreds, NPC_FRAGMENT_OF_HATRED, 20.0f);

        uint32 shieldSpell = aurEff->GetSpellEffectInfo().TriggerSpell;
        for (Creature* hatred : hatreds)
            if (hatred->IsAlive())
                hatred->CastSpell(hatred, shieldSpell, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_shadopan_apparitions::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 8271, 8272, 7121, 7126 - archery ranges
class areatrigger_at_shadopan_archery : public AreaTriggerScript
{
public:
    areatrigger_at_shadopan_archery() : AreaTriggerScript("areatrigger_at_shadopan_archery") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger) override
    {
        InstanceScript* instance = player->GetInstanceScript();
        if (!instance || player->IsGameMaster())
            return false;

        switch (trigger->ID)
        {
            case AREATRIGGER_ICE_ARCHERS_BEGIN:
                instance->SetData(DATA_ARCHERY, ARCHERY_ICE_ARCHERS);
                break;
            case AREATRIGGER_FIRE_ARCHERS_BEGIN:
                instance->SetData(DATA_ARCHERY, ARCHERY_FIRE_ARCHERS);
                break;
            case AREATRIGGER_ICE_ARCHERS_END:
            case AREATRIGGER_FIRE_ARCHERS_END:
                instance->SetData(DATA_ARCHERY, ARCHERY_NONE);
                break;
            default:
                break;
        }

        return false;
    }
};

void AddSC_shadopan_monastery()
{
    RegisterShadopanMonasteryCreatureAI(npc_shadopan_ambusher);
    RegisterShadopanMonasteryCreatureAI(npc_shadopan_archery);
    RegisterShadopanMonasteryCreatureAI(npc_shadopan_hatred);
    RegisterSpellScript(spell_shadopan_explosion);
    RegisterSpellScript(spell_shadopan_apparitions);
    new areatrigger_at_shadopan_archery();
}
