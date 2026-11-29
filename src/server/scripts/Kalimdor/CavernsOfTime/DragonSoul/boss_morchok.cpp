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
#include "dragon_soul.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

enum MorchokTexts
{
    SAY_AGGRO       = 0,
    SAY_DEATH       = 1,
    SAY_GROUND_1    = 2,
    SAY_GROUND_2    = 3,
    SAY_CRYSTAL     = 4,
    SAY_KILL        = 5,
    SAY_KOHCROM     = 6
};

enum MorchokSpells
{
    SPELL_BERSERK                           = 47008,
    SPELL_STOMP                             = 103414,
    SPELL_CRUSH_ARMOR                       = 103687,
    SPELL_RESONATING_CRYSTAL                = 103640,
    SPELL_RESONATING_CRYSTAL_DMG            = 103545,
    SPELL_DANGER                            = 103534,
    SPELL_WARNING                           = 103536,
    SPELL_SAFE                              = 103541,
    SPELL_FURIOUS                           = 103846,
    SPELL_BLACK_BLOOD_OF_THE_EARTH_DUMMY    = 103180,
    SPELL_BLACK_BLOOD_OF_THE_EARTH          = 103851,
    SPELL_EARTHEN_VORTEX                    = 103821,
    SPELL_SUMMON_KOHCROM                    = 109017,
    SPELL_MORCHOK_JUMP                      = 109070,
    SPELL_EARTHS_VENGEANCE                  = 103176
};

enum MorchokEvents
{
    EVENT_BLACK_BLOOD           = 1,
    EVENT_RESONATING_CRYSTAL,
    EVENT_BERSERK,
    EVENT_EARTHEN_VORTEX,
    EVENT_CONTINUE,
    EVENT_STOMP,
    EVENT_CRUSH_ARMOR,
    EVENT_EXPLODE,
    EVENT_UPDATE_HEALTH
};

enum MorchokActions
{
    ACTION_KOHCROM_STOMP                = 1,
    ACTION_KOHCROM_RESONATING_CRYSTAL   = 2,
    ACTION_KOHCROM_EARTHEN_VORTEX       = 3
};

namespace
{
void ApplyMorchokImmunities(Creature* me)
{
    me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
    me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
    me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
    me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
    me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);
    me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
    me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
    me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
    me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
    me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
    me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
    me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_CONFUSE, true);
}

void RemoveCrystalAuras(Unit* unit)
{
    unit->RemoveAurasDueToSpell(SPELL_DANGER);
    unit->RemoveAurasDueToSpell(SPELL_WARNING);
    unit->RemoveAurasDueToSpell(SPELL_SAFE);
}

bool HasCrystalAura(Unit const* unit)
{
    return unit->HasAura(SPELL_DANGER) || unit->HasAura(SPELL_WARNING) || unit->HasAura(SPELL_SAFE);
}

void CastResonatingCrystal(Creature* me)
{
    Position pos = me->GetNearPosition(frand(25.0f, 45.0f), frand(0.0f, float(2 * M_PI)));
    me->CastSpell(pos, SPELL_RESONATING_CRYSTAL, true);
}

// Morchok shrinks as he loses health (down to half his size at 50%)
float GetMorchokScale(Creature const* me)
{
    float pct = me->GetHealthPct();
    if (pct >= 95.0f)
        return 1.0f;
    if (pct <= 50.0f)
        return 0.5f;
    return std::ceil(pct / 5.0f) * 5.0f / 100.0f;
}
}

// 55265 - Morchok
struct boss_morchok : public BossAI
{
    boss_morchok(Creature* creature) : BossAI(creature, BOSS_MORCHOK), _enraged(false), _kohcromSummoned(false)
    {
        ApplyMorchokImmunities(me);
        me->setActive(true);
    }

    void Reset() override
    {
        _Reset();
        me->SetObjectScale(1.0f);
        me->SetReactState(REACT_AGGRESSIVE);
        CleanUp();
        _enraged = false;
        _kohcromSummoned = false;
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        Talk(SAY_AGGRO);
        CleanUp();
        events.ScheduleEvent(EVENT_STOMP, 12s, 14s);
        events.ScheduleEvent(EVENT_EARTHEN_VORTEX, 56s, 60s);
        events.ScheduleEvent(EVENT_RESONATING_CRYSTAL, 19s, 20s);
        events.ScheduleEvent(EVENT_BERSERK, 7min);
        if (!IsHeroic())
            events.ScheduleEvent(EVENT_CRUSH_ARMOR, 6s, 12s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
        CleanUp();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        CleanUp();
        me->SetObjectScale(1.0f);
        BossAI::EnterEvadeMode(why);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_KILL);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& /*damage*/, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        float scale = GetMorchokScale(me);
        me->SetObjectScale(scale);
        if (Creature* kohcrom = instance->GetCreature(DATA_KOHCROM))
            kohcrom->SetObjectScale(scale);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (me->GetDistance(me->GetHomePosition()) > 500.0f)
        {
            EnterEvadeMode(EvadeReason::Boundary);
            return;
        }

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (IsHeroic() && !_kohcromSummoned && me->HealthBelowPct(90))
        {
            _kohcromSummoned = true;
            events.Reset();
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();
            Talk(SAY_KOHCROM);
            DoCastSelf(SPELL_MORCHOK_JUMP);
            DoCastSelf(SPELL_SUMMON_KOHCROM, true);
            events.ScheduleEvent(EVENT_EARTHEN_VORTEX, 56s, 60s);
            events.ScheduleEvent(EVENT_CONTINUE, 5s);
            events.ScheduleEvent(EVENT_UPDATE_HEALTH, 8s);
            events.ScheduleEvent(EVENT_BERSERK, 7min);
            return;
        }

        if (!_enraged && me->HealthBelowPct(20))
        {
            _enraged = true;
            DoCastSelf(SPELL_FURIOUS);
            return;
        }

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_UPDATE_HEALTH:
                    // Morchok and Kohcrom share their health pool
                    if (Creature* kohcrom = instance->GetCreature(DATA_KOHCROM))
                    {
                        if (kohcrom->IsAlive())
                        {
                            uint64 health = std::min((me->GetHealth() + kohcrom->GetHealth()) / 2, me->GetMaxHealth());
                            if (health > 1)
                            {
                                me->SetHealth(health);
                                kohcrom->SetHealth(std::min(health, kohcrom->GetMaxHealth()));
                            }
                        }
                    }
                    events.Repeat(3s);
                    break;
                case EVENT_BERSERK:
                    DoCastSelf(SPELL_BERSERK);
                    break;
                case EVENT_CRUSH_ARMOR:
                    DoCastVictim(SPELL_CRUSH_ARMOR);
                    events.Repeat(12s, 15s);
                    break;
                case EVENT_STOMP:
                    // no stomp shortly before the vortex
                    if (events.GetTimeUntilEvent(EVENT_EARTHEN_VORTEX) <= 7s)
                        break;
                    DoCastSelf(SPELL_STOMP);
                    events.Repeat(12s, 14s);
                    if (_kohcromSummoned)
                        if (Creature* kohcrom = instance->GetCreature(DATA_KOHCROM))
                            kohcrom->AI()->DoAction(ACTION_KOHCROM_STOMP);
                    break;
                case EVENT_RESONATING_CRYSTAL:
                    if (events.GetTimeUntilEvent(EVENT_EARTHEN_VORTEX) <= 17s)
                        break;
                    Talk(SAY_CRYSTAL);
                    CastResonatingCrystal(me);
                    events.Repeat(20s, 25s);
                    if (_kohcromSummoned)
                        if (Creature* kohcrom = instance->GetCreature(DATA_KOHCROM))
                            kohcrom->AI()->DoAction(ACTION_KOHCROM_RESONATING_CRYSTAL);
                    break;
                case EVENT_EARTHEN_VORTEX:
                    Talk(SAY_GROUND_1);
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    events.CancelEvent(EVENT_RESONATING_CRYSTAL);
                    events.CancelEvent(EVENT_STOMP);
                    events.CancelEvent(EVENT_CRUSH_ARMOR);
                    DoCastAOE(SPELL_EARTHEN_VORTEX, true);
                    DoCastSelf(SPELL_EARTHS_VENGEANCE);
                    if (_kohcromSummoned)
                        if (Creature* kohcrom = instance->GetCreature(DATA_KOHCROM))
                            kohcrom->AI()->DoAction(ACTION_KOHCROM_EARTHEN_VORTEX);
                    events.ScheduleEvent(EVENT_BLACK_BLOOD, 5s);
                    events.Repeat(94s, 97s);
                    break;
                case EVENT_BLACK_BLOOD:
                    Talk(SAY_GROUND_2);
                    DoCastSelf(SPELL_BLACK_BLOOD_OF_THE_EARTH);
                    events.ScheduleEvent(EVENT_CONTINUE, 18s);
                    break;
                case EVENT_CONTINUE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
                    events.ScheduleEvent(EVENT_STOMP, 18s);
                    events.ScheduleEvent(EVENT_RESONATING_CRYSTAL, 25s);
                    if (!IsHeroic())
                        events.ScheduleEvent(EVENT_CRUSH_ARMOR, 6s, 12s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    // Removes the crystal warnings and the walls left by Earth's Vengeance
    void CleanUp()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DANGER);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WARNING);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SAFE);

        std::list<GameObject*> walls;
        me->GetGameObjectListWithEntryInGrid(walls, GO_INNER_WALL, 100.0f);
        for (GameObject* wall : walls)
            wall->DespawnOrUnsummon();
    }

    bool _enraged;
    bool _kohcromSummoned;
};

// 57773 - Kohcrom
struct npc_morchok_kohcrom : public ScriptedAI
{
    npc_morchok_kohcrom(Creature* creature) : ScriptedAI(creature), _enraged(false)
    {
        ApplyMorchokImmunities(me);
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        _events.Reset();
        _enraged = false;
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        DoCastSelf(SPELL_MORCHOK_JUMP, true);
        DoZoneInCombat();
        _events.ScheduleEvent(EVENT_CONTINUE, 5s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_KOHCROM_STOMP:
                _events.ScheduleEvent(EVENT_STOMP, 4s, 6s);
                break;
            case ACTION_KOHCROM_RESONATING_CRYSTAL:
                _events.ScheduleEvent(EVENT_RESONATING_CRYSTAL, 4s, 6s);
                break;
            case ACTION_KOHCROM_EARTHEN_VORTEX:
                _events.ScheduleEvent(EVENT_EARTHEN_VORTEX, 1ms);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (!UpdateVictim())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (!_enraged && me->HealthBelowPct(20))
        {
            _enraged = true;
            DoCastSelf(SPELL_FURIOUS);
            return;
        }

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_STOMP:
                    DoCastSelf(SPELL_STOMP);
                    break;
                case EVENT_RESONATING_CRYSTAL:
                    CastResonatingCrystal(me);
                    break;
                case EVENT_EARTHEN_VORTEX:
                    me->SetReactState(REACT_PASSIVE);
                    me->AttackStop();
                    DoCastAOE(SPELL_EARTHEN_VORTEX, true);
                    DoCastSelf(SPELL_EARTHS_VENGEANCE);
                    _events.ScheduleEvent(EVENT_BLACK_BLOOD, 5s);
                    break;
                case EVENT_BLACK_BLOOD:
                    DoCastSelf(SPELL_BLACK_BLOOD_OF_THE_EARTH);
                    _events.ScheduleEvent(EVENT_CONTINUE, 18s);
                    break;
                case EVENT_CONTINUE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    if (Unit* victim = me->GetVictim())
                        AttackStart(victim);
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
    bool _enraged;
};

// 55346 - Resonating Crystal
struct npc_morchok_resonating_crystal : public ScriptedAI
{
    npc_morchok_resonating_crystal(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        _events.ScheduleEvent(EVENT_EXPLODE, 10s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_EXPLODE)
        {
            me->RemoveAurasDueToSpell(SPELL_RESONATING_CRYSTAL);
            DoCastAOE(SPELL_RESONATING_CRYSTAL_DMG);
            for (MapReference const& ref : me->GetMap()->GetPlayers())
                if (Player* player = ref.GetSource())
                    RemoveCrystalAuras(player);
            me->DespawnOrUnsummon(500ms);
        }
    }

private:
    EventMap _events;
};

// 103528 - Target Selection
class spell_morchok_target_selected : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // the closest 3 (7 in 25 player raids) players are linked to the crystal
        uint32 maxSize = GetCaster()->GetMap()->Is25ManRaid() ? 7 : 3;
        targets.sort(Trinity::ObjectDistanceOrderPred(GetCaster()));
        for (WorldObject* target : targets)
        {
            if (_linkedTargets.size() >= maxSize)
                break;
            _linkedTargets.push_back(target->GetGUID());
        }
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (std::find(_linkedTargets.begin(), _linkedTargets.end(), target->GetGUID()) == _linkedTargets.end())
        {
            RemoveCrystalAuras(target);
            return;
        }

        float dist = caster->GetDistance(target);
        if (dist > 30.0f)
            caster->CastSpell(target, SPELL_DANGER, true);
        else if (dist > 15.0f)
            caster->CastSpell(target, SPELL_WARNING, true);
        else
            caster->CastSpell(target, SPELL_SAFE, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_morchok_target_selected::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_morchok_target_selected::HandleScript, EFFECT_1, SPELL_EFFECT_DUMMY);
    }

    std::vector<ObjectGuid> _linkedTargets;
};

// 103545 - Resonating Crystal
class spell_morchok_resonating_crystal_dmg : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // only the players linked to the crystal are hit
        targets.remove_if([](WorldObject* object)
        {
            Unit* unit = object->ToUnit();
            return !unit || !HasCrystalAura(unit);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_morchok_resonating_crystal_dmg::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_morchok_resonating_crystal_dmg::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_morchok_resonating_crystal_dmg::FilterTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 103851 - Black Blood of the Earth
class spell_morchok_black_blood_of_the_earth : public AuraScript
{
    void HandlePeriodicTick(AuraEffect const* aurEff)
    {
        // the black blood spreads out in a ring that grows each tick
        Unit* caster = GetCaster();
        if (!caster)
            return;

        float radius = float(aurEff->GetTickNumber()) * 3.0f;
        for (float angle = 0.0f; angle < 2 * M_PI; angle += 0.3f)
            caster->CastSpell(caster->GetNearPosition(radius, angle), SPELL_BLACK_BLOOD_OF_THE_EARTH_DUMMY, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_morchok_black_blood_of_the_earth::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 103785 - Black Blood of the Earth
class spell_morchok_black_blood_of_the_earth_dmg : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* aurEff = caster->GetAuraEffect(SPELL_BLACK_BLOOD_OF_THE_EARTH, EFFECT_0))
        {
            float distance = float(aurEff->GetTickNumber() + 1) * 4.0f;
            targets.remove_if([caster, distance](WorldObject* target) { return caster->GetDistance2d(target) > distance; });
        }

        // players hiding behind a crystal wall are safe
        std::list<GameObject*> walls;
        caster->GetGameObjectListWithEntryInGrid(walls, GO_INNER_WALL, 100.0f);
        for (GameObject* wall : walls)
            targets.remove_if([caster, wall](WorldObject* target) { return wall->IsInBetween(caster, target, 3.0f); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_morchok_black_blood_of_the_earth_dmg::FilterTargets, EFFECT_0,
            TARGET_UNIT_DEST_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_morchok_black_blood_of_the_earth_dmg::FilterTargets, EFFECT_1,
            TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 103414 - Stomp
class spell_morchok_stomp : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        _targetCount = uint32(targets.size());
        targets.sort(Trinity::ObjectDistanceOrderPred(GetCaster()));
        for (WorldObject* target : targets)
        {
            if (_closestTargets.size() >= 2)
                break;
            _closestTargets.push_back(target->GetGUID());
        }
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        // the damage is split between all targets, the two closest take a double share
        if (!_targetCount)
            return;

        uint32 damage = uint32(GetHitDamage()) / _targetCount;
        if (std::find(_closestTargets.begin(), _closestTargets.end(), GetHitUnit()->GetGUID()) != _closestTargets.end())
            damage *= 2;
        SetHitDamage(damage);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_morchok_stomp::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_morchok_stomp::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    uint32 _targetCount = 0;
    std::vector<ObjectGuid> _closestTargets;
};

void AddSC_boss_morchok()
{
    RegisterDragonSoulCreatureAI(boss_morchok);
    RegisterDragonSoulCreatureAI(npc_morchok_kohcrom);
    RegisterDragonSoulCreatureAI(npc_morchok_resonating_crystal);
    RegisterSpellScript(spell_morchok_target_selected);
    RegisterSpellScript(spell_morchok_resonating_crystal_dmg);
    RegisterSpellScript(spell_morchok_black_blood_of_the_earth);
    RegisterSpellScript(spell_morchok_black_blood_of_the_earth_dmg);
    RegisterSpellScript(spell_morchok_stomp);
}
