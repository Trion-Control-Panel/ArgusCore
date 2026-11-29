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
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "zulaman.h"

enum JanalaiTexts
{
    SAY_AGGRO                   = 0,
    EMOTE_FRENZY                = 1,
    SAY_FIRE_BOMB               = 2,
    SAY_HATCH_ALL_EGGS          = 3,
    SAY_SUMMON_AMANI_HATCHER    = 4,
    SAY_SLAY                    = 5,
    SAY_DEATH                   = 6
};

enum JanalaiSpells
{
    // Jan'alai
    SPELL_FLAME_BREATH                  = 43140,
    SPELL_FLAME_BREATH_AREA_EFFECT      = 97497,
    SPELL_FRENZY                        = 44779,
    SPELL_TELEPORT_TO_CENTER            = 43098,
    SPELL_SUMMON_ALL_PLAYERS_DUMMY      = 43096,
    SPELL_SUMMON_ALL_PLAYERS            = 43097,
    SPELL_FIRE_BOMB                     = 42621,
    SPELL_FIRE_BOMB_SUMMON_5YD          = 42622,
    SPELL_FIRE_BOMB_SUMMON_10YD         = 42623,
    SPELL_FIRE_BOMB_SUMMON_15YD         = 42624,
    SPELL_FIRE_BOMB_SUMMON_20YD         = 42625,
    SPELL_FIRE_BOMB_SUMMON_25YD         = 42626,
    SPELL_FIRE_BOMB_SUMMON_30YD         = 42627,
    SPELL_FIRE_BOMB_DUMMY_MISSILE       = 42628,
    SPELL_HATCH_ALL_EGGS                = 43144,

    // Fire Bomb (Zul'Aman)
    SPELL_FIRE_BOMB_VISUAL              = 42629,
    SPELL_FIRE_BOMB_AOE_DUMMY           = 42631,
    SPELL_FIRE_BOMB_DAMAGE              = 42630,

    // Amani'shi Hatcher
    SPELL_HATCH_EGGS                    = 42471,

    // Dragonhawk Egg
    SPELL_SUMMON_DRAGONHAWK_HATCHLING   = 42493,

    // World Trigger (Not Immune PC)
    SPELL_FIRE_WALL                     = 43113
};

enum JanalaiEvents
{
    // Jan'alai
    EVENT_FLAME_BREATH = 1,
    EVENT_TELEPORT_TO_CENTER,
    EVENT_SUMMON_ALL_PLAYERS,
    EVENT_FIRE_BOMB,
    EVENT_DETONATE_FIRE_BOMBS,
    EVENT_SUMMON_AMANISHI_HATCHER,

    // Amani'shi Hatcher
    EVENT_MOVE_TO_EGGS,
    EVENT_HATCH_EGGS
};

enum JanalaiMovePoints
{
    POINT_DRAGONHAWK_EGGS_1     = 1,
    POINT_DRAGONHAWK_EGGS_2     = 2
};

enum JanalaiMisc
{
    SUMMON_GROUP_DRAGONHAWK_EGGS    = 0,
    MAX_FLAME_BREATH_AREAS          = 9
};

std::array<Position const, 2> const AmanishiHatcherPath1 =
{
    Position(-55.058918f, 1147.5951f, 18.705215f),
    Position(-35.54627f,  1104.8754f, 18.712082f)
};

std::array<Position const, 2> const AmanishiHatcherPath2 =
{
    Position(-55.04731f,  1153.5928f, 18.705194f),
    Position(-34.785084f, 1192.8384f, 18.71136f)
};

// The World Trigger the hatcher summon spells pick as destination; no 7.3.5 dump spawns it, so the hatchers are summoned here directly
Position const AmanishiHatcherSummonPos = { -80.6288f, 1150.35f, 5.67736f, 5.61996f };
Position const FireWallReferencePos = { -34.719f, 1149.689f };

struct boss_janalai : public BossAI
{
    boss_janalai(Creature* creature) : BossAI(creature, DATA_JANALAI), _frenzied(false), _hatchedAllEggs(false) { }

    void Reset() override
    {
        _Reset();
        _frenzied = false;
        _hatchedAllEggs = false;
    }

    void JustAppeared() override
    {
        me->SummonCreatureGroup(SUMMON_GROUP_DRAGONHAWK_EGGS);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        events.ScheduleEvent(EVENT_FLAME_BREATH, 7s);
        events.ScheduleEvent(EVENT_SUMMON_AMANISHI_HATCHER, 12s);
        events.ScheduleEvent(EVENT_TELEPORT_TO_CENTER, 55s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        // Despawn and respawn so that the eggs are summoned again by JustAppeared
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        _DespawnAtEvade();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (damage >= me->GetHealth())
            return;

        if (!_frenzied && me->HealthBelowPctDamaged(20, damage))
        {
            _frenzied = true;
            DoCastSelf(SPELL_FRENZY, true);
            Talk(EMOTE_FRENZY);
        }

        if (!_hatchedAllEggs && me->HealthBelowPctDamaged(35, damage))
        {
            _hatchedAllEggs = true;
            DoCastAOE(SPELL_HATCH_ALL_EGGS, true);
            Talk(SAY_HATCH_ALL_EGGS);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        switch (summon->GetEntry())
        {
            case NPC_FIRE_BOMB:
                DoCast(summon, SPELL_FIRE_BOMB_DUMMY_MISSILE, true);
                break;
            case NPC_AMANISHI_HATCHER_1:
            case NPC_AMANISHI_HATCHER_2:
                summon->SetCorpseDelay(4);
                break;
            case NPC_AMANI_DRAGONHAWK_HATCHLING:
                summon->SetCorpseDelay(4);
                if (me->IsEngaged())
                    DoZoneInCombat(summon);
                break;
            default:
                break;
        }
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
                case EVENT_FLAME_BREATH:
                    // Flame Breath only targets non-tanks
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true, false))
                    {
                        me->SetFacingToObject(target);
                        DoCast(target, SPELL_FLAME_BREATH);
                    }
                    events.Repeat(8s);
                    break;
                case EVENT_TELEPORT_TO_CENTER:
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    Talk(SAY_FIRE_BOMB);
                    DoCastSelf(SPELL_TELEPORT_TO_CENTER);
                    events.ScheduleEvent(EVENT_SUMMON_ALL_PLAYERS, 1s);
                    events.ScheduleEvent(EVENT_FIRE_BOMB, 2s + 500ms);
                    events.RescheduleEvent(EVENT_FLAME_BREATH, 16s);
                    events.Repeat(30s);
                    break;
                case EVENT_SUMMON_ALL_PLAYERS:
                    DoCastAOE(SPELL_SUMMON_ALL_PLAYERS_DUMMY);
                    break;
                case EVENT_FIRE_BOMB:
                {
                    DoCastSelf(SPELL_FIRE_BOMB);
                    me->SetReactState(REACT_AGGRESSIVE);
                    events.ScheduleEvent(EVENT_DETONATE_FIRE_BOMBS, 10s);

                    // The four outer triggers raise the fire walls; the one in the middle of the platform does not
                    std::list<Creature*> triggers;
                    me->GetCreatureListWithEntryInGrid(triggers, NPC_WORLD_TRIGGER_NOT_IMMUNE_PC, 30.0f);
                    for (Creature* trigger : triggers)
                        if (FireWallReferencePos.GetExactDist2d(trigger) > 10.0f)
                            trigger->CastSpell(trigger, SPELL_FIRE_WALL);
                    break;
                }
                case EVENT_DETONATE_FIRE_BOMBS:
                {
                    GuidVector bombs;
                    for (ObjectGuid const& guid : summons)
                        if (guid.GetEntry() == NPC_FIRE_BOMB)
                            bombs.push_back(guid);

                    for (ObjectGuid const& guid : bombs)
                    {
                        if (Creature* bomb = ObjectAccessor::GetCreature(*me, guid))
                        {
                            bomb->CastSpell(bomb, SPELL_FIRE_BOMB_AOE_DUMMY);
                            bomb->CastSpell(bomb, SPELL_FIRE_BOMB_DAMAGE);
                            bomb->RemoveAllAuras();
                            bomb->DespawnOrUnsummon(4s);
                        }
                    }
                    break;
                }
                case EVENT_SUMMON_AMANISHI_HATCHER:
                {
                    if (_hatchedAllEggs)
                        break;

                    bool const missingHatcher1 = !summons.HasEntry(NPC_AMANISHI_HATCHER_1);
                    bool const missingHatcher2 = !summons.HasEntry(NPC_AMANISHI_HATCHER_2);
                    if (missingHatcher1 || missingHatcher2)
                    {
                        Talk(SAY_SUMMON_AMANI_HATCHER);
                        if (missingHatcher1)
                            me->SummonCreature(NPC_AMANISHI_HATCHER_1, AmanishiHatcherSummonPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 4s);
                        if (missingHatcher2)
                            me->SummonCreature(NPC_AMANISHI_HATCHER_2, AmanishiHatcherSummonPos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 4s);
                        events.Repeat(60s);
                    }
                    else
                        events.Repeat(30s);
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
    bool _frenzied;
    bool _hatchedAllEggs;
};

struct npc_janalai_amanishi_hatcher : public PassiveAI
{
    npc_janalai_amanishi_hatcher(Creature* creature) : PassiveAI(creature) { }

    bool IsFirstHatcher() const { return me->GetEntry() == NPC_AMANISHI_HATCHER_1; }

    void JustAppeared() override
    {
        me->GetMotionMaster()->MovePoint(POINT_DRAGONHAWK_EGGS_1, IsFirstHatcher() ? AmanishiHatcherPath1[0] : AmanishiHatcherPath2[0]);
    }

    void MovementInform(uint32 motionType, uint32 pointId) override
    {
        if (motionType != POINT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_DRAGONHAWK_EGGS_1:
                _events.ScheduleEvent(EVENT_MOVE_TO_EGGS, 1s + 500ms);
                break;
            case POINT_DRAGONHAWK_EGGS_2:
                _events.ScheduleEvent(EVENT_HATCH_EGGS, 1ms);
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
                case EVENT_MOVE_TO_EGGS:
                {
                    // Each hatcher works its own side, but goes to the other one once its own eggs are gone
                    Position const& ownSide = IsFirstHatcher() ? AmanishiHatcherPath1[1] : AmanishiHatcherPath2[1];
                    Position const& otherSide = IsFirstHatcher() ? AmanishiHatcherPath2[1] : AmanishiHatcherPath1[1];
                    Creature* egg = me->FindNearestCreature(NPC_DRAGONHAWK_EGG, 100.0f);
                    if (!egg || egg->GetExactDist2d(ownSide) < egg->GetExactDist2d(otherSide))
                        me->GetMotionMaster()->MovePoint(POINT_DRAGONHAWK_EGGS_2, ownSide);
                    else
                        me->GetMotionMaster()->MovePoint(POINT_DRAGONHAWK_EGGS_2, otherSide);
                    break;
                }
                case EVENT_HATCH_EGGS:
                    DoCastAOE(SPELL_HATCH_EGGS);
                    _events.Repeat(5s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
};

// 43140 - Flame Breath
class spell_janalai_flame_breath : public SpellScript
{
    void ModifyDestination(SpellDestination& dest)
    {
        // The breath goes 30 yards straight ahead, it does not follow the target
        Unit* caster = GetCaster();
        float const orientation = caster->GetOrientation();
        dest.Relocate({ caster->GetPositionX() + std::cos(orientation) * 30.0f, caster->GetPositionY() + std::sin(orientation) * 30.0f,
            caster->GetPositionZ() });
        GetSpell()->m_targets.RemoveObjectTarget();
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_janalai_flame_breath::ModifyDestination, EFFECT_0, TARGET_DEST_TARGET_ENEMY);
    }
};

class spell_janalai_flame_breath_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FLAME_BREATH_AREA_EFFECT });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // One fire patch per tick, 4 yards apart along the breath
        Position const casterPosition = GetTarget()->GetPosition();
        for (uint32 i = 0; i < _castDestinations.size(); ++i)
        {
            _castDestinations[i] = casterPosition;
            _castDestinations[i].m_positionX += std::cos(casterPosition.GetOrientation()) * (4.0f * i);
            _castDestinations[i].m_positionY += std::sin(casterPosition.GetOrientation()) * (4.0f * i);
        }
    }

    void HandlePeriodicTick(AuraEffect const* aurEff)
    {
        uint32 const tickNumber = aurEff->GetTickNumber();
        if (!tickNumber || tickNumber > _castDestinations.size())
            return;

        GetTarget()->CastSpell(_castDestinations[tickNumber - 1], SPELL_FLAME_BREATH_AREA_EFFECT, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_janalai_flame_breath_aura::AfterApply, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_janalai_flame_breath_aura::HandlePeriodicTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    std::array<Position, MAX_FLAME_BREATH_AREAS> _castDestinations;
};

// 43096 - Summon All Players
class spell_janalai_summon_all_players : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_ALL_PLAYERS });
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_SUMMON_ALL_PLAYERS, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_janalai_summon_all_players::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 42621 - Fire Bomb
class spell_janalai_fire_bomb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
            {
                SPELL_FIRE_BOMB_SUMMON_5YD,
                SPELL_FIRE_BOMB_SUMMON_10YD,
                SPELL_FIRE_BOMB_SUMMON_15YD,
                SPELL_FIRE_BOMB_SUMMON_20YD,
                SPELL_FIRE_BOMB_SUMMON_25YD,
                SPELL_FIRE_BOMB_SUMMON_30YD
            });
    }

    void HandlePeriodicTick(AuraEffect const* aurEff)
    {
        // Bombs are thrown further out as the aura ticks
        Unit* target = GetTarget();
        uint32 const tick = aurEff->GetTickNumber();

        if (tick < 5)
            target->CastSpell(target, SPELL_FIRE_BOMB_SUMMON_5YD, true);
        else if (tick < 10)
            target->CastSpell(target, SPELL_FIRE_BOMB_SUMMON_10YD, true);
        else if (tick < 20)
            target->CastSpell(target, SPELL_FIRE_BOMB_SUMMON_15YD, true);
        else if (tick < 30)
            target->CastSpell(target, SPELL_FIRE_BOMB_SUMMON_20YD, true);
        else if (tick < 40)
            target->CastSpell(target, SPELL_FIRE_BOMB_SUMMON_25YD, true);
        else if (tick < 50)
            target->CastSpell(target, SPELL_FIRE_BOMB_SUMMON_30YD, true);
        else
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_janalai_fire_bomb::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 42628 - Fire Bomb
class spell_janalai_fire_bomb_dummy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FIRE_BOMB_VISUAL });
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->CastSpell(GetHitUnit(), SPELL_FIRE_BOMB_VISUAL, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_janalai_fire_bomb_dummy::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 43144 - Hatch All Eggs
class spell_janalai_hatch_all_eggs : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_DRAGONHAWK_HATCHLING });
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        if (Creature* egg = GetHitCreature())
            egg->CastSpell(egg, SPELL_SUMMON_DRAGONHAWK_HATCHLING, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_janalai_hatch_all_eggs::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 42471 - Hatch Eggs
class spell_janalai_hatch_eggs : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUMMON_DRAGONHAWK_HATCHLING });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // A hatcher hatches the three closest eggs at a time
        targets.sort(Trinity::ObjectDistanceOrderPred(GetCaster()));
        if (targets.size() > 3)
            targets.resize(3);
    }

    void HandleDummyEffect(SpellEffIndex /*effIndex*/)
    {
        if (Creature* egg = GetHitCreature())
            egg->CastSpell(egg, SPELL_SUMMON_DRAGONHAWK_HATCHLING, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_janalai_hatch_eggs::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_janalai_hatch_eggs::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_boss_janalai()
{
    RegisterZulAmanCreatureAI(boss_janalai);
    RegisterZulAmanCreatureAI(npc_janalai_amanishi_hatcher);
    RegisterSpellAndAuraScriptPair(spell_janalai_flame_breath, spell_janalai_flame_breath_aura);
    RegisterSpellScript(spell_janalai_summon_all_players);
    RegisterSpellScript(spell_janalai_fire_bomb);
    RegisterSpellScript(spell_janalai_fire_bomb_dummy);
    RegisterSpellScript(spell_janalai_hatch_all_eggs);
    RegisterSpellScript(spell_janalai_hatch_eggs);
}
