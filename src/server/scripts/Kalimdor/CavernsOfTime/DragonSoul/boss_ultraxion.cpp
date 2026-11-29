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
#include "Containers.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum UltraxionTexts
{
    // Ultraxion
    SAY_INTRO_1     = 0,
    SAY_INTRO_2     = 1,
    SAY_DEATH       = 2,
    SAY_KILL        = 3,
    SAY_TWILIGHT    = 4,
    SAY_UNSTABLE    = 5,
    SAY_ERUPTION    = 6
};

enum UltraxionSpells
{
    SPELL_UNSTABLE_MONSTROSITY_1            = 106372,
    SPELL_UNSTABLE_MONSTROSITY_2            = 106376,
    SPELL_UNSTABLE_MONSTROSITY_3            = 106377,
    SPELL_UNSTABLE_MONSTROSITY_4            = 106378,
    SPELL_UNSTABLE_MONSTROSITY_5            = 106379,
    SPELL_UNSTABLE_MONSTROSITY_6            = 106380,
    SPELL_TWILIGHT_INSTABILITY_DMG          = 106375,

    SPELL_TWILIGHT_SHIFT_AOE                = 106369,
    SPELL_TWILIGHT_SHIFT                    = 106368,
    SPELL_HEROIC_WILL_AOE                   = 105554,
    SPELL_HEROIC_WILL                       = 106108,
    SPELL_FADED_INTO_TWILIGHT               = 105927,
    SPELL_COSMETIC_INTRO_TRIGGER            = 109397,
    SPELL_COSMETIC_LIGHT_0                  = 105592,
    SPELL_COSMETIC_LIGHT_1                  = 109405,
    SPELL_COSMETIC_LIGHT_2                  = 109406,

    SPELL_HOUR_OF_TWILIGHT                  = 106371,
    SPELL_LOOMING_DARKNESS_DUMMY            = 106498,

    SPELL_FADING_LIGHT_KILL                 = 105926,
    SPELL_FADING_LIGHT_AOE                  = 109075,

    SPELL_TWILIGHT_BURST                    = 106415,
    SPELL_TWILIGHT_ERUPTION                 = 106388,

    SPELL_LAST_DEFENDER_OF_AZEROTH          = 106182,
    SPELL_LAST_DEFENDER_OF_AZEROTH_DRUID    = 106224,
    SPELL_LAST_DEFENDER_OF_AZEROTH_PALADIN  = 106226,
    SPELL_LAST_DEFENDER_OF_AZEROTH_DK       = 106227,
    SPELL_LAST_DEFENDER_OF_AZEROTH_WARRIOR  = 106080,
    SPELL_LAST_DEFENDER_OF_AZEROTH_MONK     = 129873,

    SPELL_GIFT_OF_LIFE_AURA                 = 105896,
    SPELL_GIFT_OF_LIFE                      = 106042,
    SPELL_ESSENCE_OF_DREAMS_AURA            = 105900,
    SPELL_ESSENCE_OF_DREAMS_HEAL            = 105996,
    SPELL_ESSENCE_OF_DREAMS                 = 106049,
    SPELL_SOURCE_OF_MAGIC_AURA              = 105903,
    SPELL_SOURCE_OF_MAGIC                   = 106050,
    SPELL_TIMELOOP                          = 105984,
    SPELL_TIMELOOP_HEAL                     = 105992
};

enum UltraxionEvents
{
    EVENT_CHARGING_UP           = 1,
    EVENT_MOVE,
    EVENT_TALK_1,
    EVENT_END_INTRO,
    EVENT_UNSTABLE_MONSTROSITY,
    EVENT_HOUR_OF_TWILIGHT,
    EVENT_CHECK_TARGET,
    EVENT_CHECK_SHIFT,
    EVENT_THRALL,
    EVENT_ALEXSTRASZA,
    EVENT_YSERA,
    EVENT_KALECGOS,
    EVENT_NOZDORMU
};

enum UltraxionMisc
{
    NPC_TWILIGHT_ASSAULTER      = 57281,

    ACTION_TWILIGHT_ERUPTION    = 10
};

Position const UltraxionCrystalPos[2] =
{
    { -1756.24f, -2385.01f, 340.807f, 0.0f },
    { -1755.99f, -2395.31f, 340.803f, 0.0f }
};

namespace
{
uint32 const UltraxionEncounterAuras[] =
{
    SPELL_TWILIGHT_SHIFT, SPELL_HEROIC_WILL, SPELL_GIFT_OF_LIFE_AURA, SPELL_ESSENCE_OF_DREAMS_AURA, SPELL_SOURCE_OF_MAGIC_AURA, SPELL_TIMELOOP,
    SPELL_LAST_DEFENDER_OF_AZEROTH_DK, SPELL_LAST_DEFENDER_OF_AZEROTH_PALADIN, SPELL_LAST_DEFENDER_OF_AZEROTH_DRUID,
    SPELL_LAST_DEFENDER_OF_AZEROTH_WARRIOR, SPELL_LAST_DEFENDER_OF_AZEROTH_MONK, SPELL_LOOMING_DARKNESS_DUMMY
};

uint32 const SummitAspects[] =
{
    NPC_THRALL_1, NPC_YSERA_THE_AWAKENED, NPC_ALEXTRASZA_THE_LIFE_BINDER, NPC_NOZDORMU_THE_TIMELESS_ONE, NPC_KALECGOS
};

// Players protected by Heroic Will are outside the twilight realm
bool HasHeroicWill(WorldObject* object)
{
    Unit* unit = object->ToUnit();
    return !unit || unit->HasAura(SPELL_HEROIC_WILL);
}

bool IsTankOrHealer(Player* player)
{
    ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry();
    return spec && (spec->GetRole() == ChrSpecializationRole::Tank || spec->GetRole() == ChrSpecializationRole::Healer);
}
}

// 55294 - Ultraxion
struct boss_ultraxion : public BossAI
{
    boss_ultraxion(Creature* creature) : BossAI(creature, BOSS_ULTRAXION), _unstableCount(0)
    {
        SetCombatMovement(false);
    }

    void Reset() override
    {
        _Reset();
        _unstableCount = 0;
        me->SetVisible(false);
        me->SetUninteractible(true);
        me->SetImmuneToAll(true);
        me->SetReactState(REACT_PASSIVE);
        RemoveEncounterAuras();
        DeleteCrystals();

        for (uint32 entry : SummitAspects)
        {
            if (Creature* aspect = me->FindNearestCreature(entry, 300.0f))
            {
                aspect->CastStop();
                aspect->RemoveAllAuras();
                if (entry == NPC_THRALL_1)
                    aspect->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            }
        }
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        RemoveEncounterAuras();
        DeleteCrystals();
        _DespawnAtEvade(15s);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_ULTRAXION:
                if (instance->GetBossState(BOSS_ULTRAXION) == DONE || events.IsInPhase(1) || me->IsInCombat())
                    return;
                events.Reset();
                events.SetPhase(1);
                if (Creature* thrall = me->FindNearestCreature(NPC_THRALL_1, 300.0f))
                    thrall->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
                events.ScheduleEvent(EVENT_CHARGING_UP, 1s);
                break;
            case ACTION_TWILIGHT_ERUPTION:
                // the raid failed to soak Hour of Twilight
                _unstableCount = 6;
                events.RescheduleEvent(EVENT_UNSTABLE_MONSTROSITY, 1s);
                break;
            default:
                break;
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        _unstableCount = 0;

        DoCastAOE(SPELL_TWILIGHT_SHIFT_AOE, true);
        DoCastAOE(SPELL_HEROIC_WILL_AOE, true);

        events.ScheduleEvent(EVENT_UNSTABLE_MONSTROSITY, 1s);
        events.ScheduleEvent(EVENT_HOUR_OF_TWILIGHT, 45s);
        events.ScheduleEvent(EVENT_CHECK_TARGET, 4s);
        events.ScheduleEvent(EVENT_CHECK_SHIFT, 2s);
        events.ScheduleEvent(EVENT_THRALL, 5s);
        events.ScheduleEvent(EVENT_ALEXSTRASZA, 80s);
        events.ScheduleEvent(EVENT_YSERA, 155s);
        events.ScheduleEvent(EVENT_KALECGOS, 215s);
        events.ScheduleEvent(EVENT_NOZDORMU, 5min);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
        RemoveEncounterAuras();
        DeleteCrystals();
        me->SetCanFly(false);
        me->SetDisableGravity(false);

        for (uint32 entry : SummitAspects)
        {
            if (Creature* aspect = me->FindNearestCreature(entry, 300.0f))
            {
                aspect->InterruptNonMeleeSpells(true);
                aspect->RemoveAllAuras();
            }
        }
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_KILL);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!events.IsInPhase(1) && !UpdateVictim())
            return;

        events.Update(diff);

        // Ultraxion only fights players inside the twilight realm
        if (Unit* victim = me->GetVictim())
            if (victim->HasAura(SPELL_HEROIC_WILL))
                if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat, 0, [](Unit* unit) { return !unit->HasAura(SPELL_HEROIC_WILL); }))
                    AttackStart(target);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHARGING_UP:
                    if (Creature* thrall = me->FindNearestCreature(NPC_THRALL_1, 300.0f))
                        thrall->CastSpell(thrall, SPELL_WARD_OF_EARTH);
                    if (Creature* ysera = me->FindNearestCreature(NPC_YSERA_THE_AWAKENED, 300.0f))
                        ysera->CastSpell(ysera, SPELL_WARD_OF_DREAMS);
                    if (Creature* alexstrasza = me->FindNearestCreature(NPC_ALEXTRASZA_THE_LIFE_BINDER, 300.0f))
                        alexstrasza->CastSpell(alexstrasza, SPELL_WARD_OF_LIFE);
                    if (Creature* nozdormu = me->FindNearestCreature(NPC_NOZDORMU_THE_TIMELESS_ONE, 300.0f))
                        nozdormu->CastSpell(nozdormu, SPELL_WARD_OF_TIME);
                    if (Creature* kalecgos = me->FindNearestCreature(NPC_KALECGOS, 300.0f))
                        kalecgos->CastSpell(kalecgos, SPELL_WARD_OF_MAGIC);
                    events.ScheduleEvent(EVENT_MOVE, 12s, 0, 1);
                    break;
                case EVENT_MOVE:
                    me->SetVisible(true);
                    me->GetMotionMaster()->MovePoint(1, DSUltraxionPos[1]);
                    DoCastSelf(SPELL_COSMETIC_INTRO_TRIGGER, true);
                    Talk(SAY_INTRO_1);
                    events.ScheduleEvent(EVENT_TALK_1, 13s, 0, 1);
                    break;
                case EVENT_TALK_1:
                    Talk(SAY_INTRO_2);
                    events.ScheduleEvent(EVENT_END_INTRO, 10s, 0, 1);
                    break;
                case EVENT_END_INTRO:
                    events.SetPhase(0);
                    me->RemoveAurasDueToSpell(SPELL_COSMETIC_INTRO_TRIGGER);
                    me->SetUninteractible(false);
                    me->SetImmuneToAll(false);
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoZoneInCombat();
                    return;
                case EVENT_CHECK_TARGET:
                    // nobody in melee range: Twilight Burst
                    if (Unit* victim = me->GetVictim())
                        if (!me->IsWithinMeleeRange(victim))
                            DoCastAOE(SPELL_TWILIGHT_BURST);
                    events.Repeat(4s);
                    break;
                case EVENT_CHECK_SHIFT:
                    // players who released or were resurrected are shifted back into the twilight realm
                    for (MapReference const& ref : me->GetMap()->GetPlayers())
                    {
                        Player* player = ref.GetSource();
                        if (player && player->IsAlive() && !player->IsGameMaster() && !player->HasAura(SPELL_TWILIGHT_SHIFT)
                            && !player->HasAura(SPELL_HEROIC_WILL))
                        {
                            DoCastAOE(SPELL_TWILIGHT_SHIFT_AOE, true);
                            DoCastAOE(SPELL_HEROIC_WILL_AOE, true);
                            break;
                        }
                    }
                    events.Repeat(2s);
                    break;
                case EVENT_THRALL:
                    if (Creature* thrall = me->FindNearestCreature(NPC_THRALL_1, 300.0f))
                        thrall->CastSpell(thrall, SPELL_LAST_DEFENDER_OF_AZEROTH, true);
                    break;
                case EVENT_ALEXSTRASZA:
                    if (Creature* alexstrasza = me->FindNearestCreature(NPC_ALEXTRASZA_THE_LIFE_BINDER, 300.0f))
                        SpawnCrystals(alexstrasza, SPELL_GIFT_OF_LIFE);
                    break;
                case EVENT_YSERA:
                    if (Creature* ysera = me->FindNearestCreature(NPC_YSERA_THE_AWAKENED, 300.0f))
                        SpawnCrystals(ysera, SPELL_ESSENCE_OF_DREAMS);
                    break;
                case EVENT_KALECGOS:
                    if (Creature* kalecgos = me->FindNearestCreature(NPC_KALECGOS, 300.0f))
                        SpawnCrystals(kalecgos, SPELL_SOURCE_OF_MAGIC);
                    break;
                case EVENT_NOZDORMU:
                    if (Creature* nozdormu = me->FindNearestCreature(NPC_NOZDORMU_THE_TIMELESS_ONE, 300.0f))
                        nozdormu->CastSpell(nozdormu, SPELL_TIMELOOP, true);
                    break;
                case EVENT_UNSTABLE_MONSTROSITY:
                {
                    // the instability speeds up every minute; after six minutes Ultraxion erupts
                    static constexpr uint32 MonstrositySpells[6] =
                    {
                        SPELL_UNSTABLE_MONSTROSITY_1, SPELL_UNSTABLE_MONSTROSITY_2, SPELL_UNSTABLE_MONSTROSITY_3,
                        SPELL_UNSTABLE_MONSTROSITY_4, SPELL_UNSTABLE_MONSTROSITY_5, SPELL_UNSTABLE_MONSTROSITY_6
                    };
                    if (_unstableCount > 0 && _unstableCount <= 6)
                        me->RemoveAurasDueToSpell(MonstrositySpells[_unstableCount - 1]);

                    if (_unstableCount >= 6)
                    {
                        Talk(SAY_ERUPTION);
                        DoCastAOE(SPELL_TWILIGHT_ERUPTION);
                        break;
                    }

                    if (_unstableCount == 3)
                        Talk(SAY_UNSTABLE);
                    DoCastSelf(MonstrositySpells[_unstableCount], true);
                    ++_unstableCount;
                    events.Repeat(1min);
                    break;
                }
                case EVENT_HOUR_OF_TWILIGHT:
                    Talk(SAY_TWILIGHT);
                    DoCastSelf(SPELL_HOUR_OF_TWILIGHT);
                    events.Repeat(45s);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    // the Aspects drop one crystal, two in 25 player raids
    void SpawnCrystals(Creature* aspect, uint32 spellId)
    {
        if (me->GetMap()->Is25ManRaid())
        {
            aspect->CastSpell(UltraxionCrystalPos[0], spellId, true);
            aspect->CastSpell(UltraxionCrystalPos[1], spellId, true);
        }
        else
            aspect->CastSpell(UltraxionCrystalPos[urand(0, 1)], spellId, true);
    }

    void DeleteCrystals()
    {
        std::list<GameObject*> crystals;
        for (uint32 entry : { 209873u, 209874u, 209875u })  // Gift of Life, Essence of Dreams, Source of Magic
            me->GetGameObjectListWithEntryInGrid(crystals, entry, 300.0f);
        for (GameObject* crystal : crystals)
            crystal->DespawnOrUnsummon();
    }

    void RemoveEncounterAuras()
    {
        for (uint32 spellId : UltraxionEncounterAuras)
            instance->DoRemoveAurasDueToSpellOnPlayers(spellId);
    }

    uint8 _unstableCount;
};

// 109176 - Twilight Instability
class spell_ultraxion_twilight_instability : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(HasHeroicWill);
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_TWILIGHT_INSTABILITY_DMG, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_twilight_instability::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_ultraxion_twilight_instability::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 106415 - Twilight Burst
class spell_ultraxion_twilight_burst : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if(HasHeroicWill);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_twilight_burst::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_twilight_burst::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 103327 - Hour of Twilight
class spell_ultraxion_hour_of_twilight_dmg : public SpellScript
{
    void FilterDamage(std::list<WorldObject*>& targets)
    {
        targets.remove_if(HasHeroicWill);

        // too few soakers: Ultraxion erupts
        size_t minSoakers = 1;
        switch (GetCaster()->GetMap()->GetDifficultyID())
        {
            case DIFFICULTY_10_HC: minSoakers = 2; break;
            case DIFFICULTY_25_N:  minSoakers = 3; break;
            case DIFFICULTY_25_HC: minSoakers = 5; break;
            default: break;
        }

        if (targets.size() < minSoakers)
            if (Creature* ultraxion = GetCaster()->ToCreature())
                if (ultraxion->IsAIEnabled())
                    ultraxion->AI()->DoAction(ACTION_TWILIGHT_ERUPTION);
    }

    void FilterLoomingDarkness(std::list<WorldObject*>& targets)
    {
        // effect 1 is an instant kill: only soakers still marked by Looming Darkness on heroic
        targets.remove_if(HasHeroicWill);
        if (!GetCaster()->GetMap()->IsHeroic())
            targets.clear();
        else
            targets.remove_if([](WorldObject* object) { return !object->ToUnit()->HasAura(SPELL_LOOMING_DARKNESS_DUMMY); });
    }

    void FilterSoakers(std::list<WorldObject*>& targets)
    {
        targets.remove_if(HasHeroicWill);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_hour_of_twilight_dmg::FilterDamage, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_hour_of_twilight_dmg::FilterLoomingDarkness, EFFECT_1,
            TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_hour_of_twilight_dmg::FilterSoakers, EFFECT_2, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 105925, 109075 - Fading Light
class spell_ultraxion_fading_light_aura : public AuraScript
{
    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        int32 duration = int32(urand(caster->GetMap()->IsHeroic() ? 3000 : 5000, 9000));
        GetAura()->SetMaxDuration(duration);
        GetAura()->SetDuration(duration);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        // still in the twilight realm: killed; protected by Heroic Will: pulled into it
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_TWILIGHT_SHIFT))
            target->CastSpell(target, SPELL_FADING_LIGHT_KILL, true);
        else if (target->HasAura(SPELL_HEROIC_WILL))
        {
            target->CastSpell(target, SPELL_TWILIGHT_SHIFT, true);
            target->CastSpell(target, SPELL_FADED_INTO_TWILIGHT, true);
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_ultraxion_fading_light_aura::OnApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_ultraxion_fading_light_aura::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_ultraxion_fading_light : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // damage dealers only, never the current tank
        targets.remove_if([](WorldObject* object)
        {
            Player* player = object->ToPlayer();
            return !player || IsTankOrHealer(player);
        });

        if (Creature* ultraxion = GetCaster()->ToCreature())
            if (Unit* tank = ultraxion->GetVictim())
                targets.remove(tank);

        size_t count = 1;
        switch (GetCaster()->GetMap()->GetDifficultyID())
        {
            case DIFFICULTY_10_HC: count = 2; break;
            case DIFFICULTY_25_N:  count = 3; break;
            case DIFFICULTY_25_HC: count = 6; break;
            default: break;
        }
        Trinity::Containers::RandomResize(targets, count);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_FADING_LIGHT_AOE)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_fading_light::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 110327 - Last Defender of Azeroth
class spell_ultraxion_last_defender_of_azeroth_dummy : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetHitUnit()->ToPlayer();
        if (!player)
            return;

        uint32 spellId = 0;
        switch (player->GetPrimarySpecialization())
        {
            case ChrSpecialization::WarriorProtection: spellId = SPELL_LAST_DEFENDER_OF_AZEROTH_WARRIOR; break;
            case ChrSpecialization::PaladinProtection: spellId = SPELL_LAST_DEFENDER_OF_AZEROTH_PALADIN; break;
            case ChrSpecialization::DeathKnightBlood:  spellId = SPELL_LAST_DEFENDER_OF_AZEROTH_DK; break;
            case ChrSpecialization::DruidGuardian:     spellId = SPELL_LAST_DEFENDER_OF_AZEROTH_DRUID; break;
            case ChrSpecialization::MonkBrewmaster:    spellId = SPELL_LAST_DEFENDER_OF_AZEROTH_MONK; break;
            default: return;
        }
        player->CastSpell(player, spellId, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ultraxion_last_defender_of_azeroth_dummy::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 109397 - Ultraxion Intro Cosmetic Lightning
class spell_ultraxion_cosmetic_lightning : public AuraScript
{
    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        static constexpr uint32 LightningSpells[3] = { SPELL_COSMETIC_LIGHT_0, SPELL_COSMETIC_LIGHT_1, SPELL_COSMETIC_LIGHT_2 };
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, LightningSpells[urand(0, 2)], true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_ultraxion_cosmetic_lightning::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 105592, 109405, 109406 - Lightning Cosmetic
class spell_ultraxion_cosmetic_intro : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* object)
        {
            return object->GetEntry() != NPC_TWILIGHT_ASSAULTER || !object->IsWithinLOSInMap(caster);
        });
        if (targets.size() > 5)
            Trinity::Containers::RandomResize(targets, urand(3, 5));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_cosmetic_intro::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 105984 - Timeloop
class spell_ultraxion_time_loop : public AuraScript
{
    bool Load() override
    {
        return GetUnitOwner()->GetTypeId() == TYPEID_PLAYER;
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void Absorb(AuraEffect* aurEff, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        // a killing blow is absorbed once and the player is healed to full
        Unit* victim = GetTarget();
        if (dmgInfo.GetDamage() < victim->GetHealth())
        {
            absorbAmount = 0;
            return;
        }

        absorbAmount = dmgInfo.GetDamage();
        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, int32(victim->GetMaxHealth()));
        victim->CastSpell(victim, SPELL_TIMELOOP_HEAL, args);
        Remove();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_ultraxion_time_loop::CalculateAmount, EFFECT_1, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_ultraxion_time_loop::Absorb, EFFECT_1);
    }
};

// 105900 - Essence of Dreams
class spell_ultraxion_essence_of_dreams : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        HealInfo* healInfo = eventInfo.GetHealInfo();
        return healInfo && healInfo->GetHeal() && healInfo->GetSpellInfo() && healInfo->GetSpellInfo()->Id != SPELL_ESSENCE_OF_DREAMS_HEAL;
    }

    void OnProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        // the healing done is copied and split among the players around the healer
        Unit* target = GetTarget();
        std::list<Player*> players;
        target->GetPlayerListInGrid(players, 50.0f);
        if (players.empty())
            return;

        int32 amount = int32(eventInfo.GetHealInfo()->GetHeal() * 2 / players.size());
        if (amount <= 0)
            return;

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, amount);
        target->CastSpell(target, SPELL_ESSENCE_OF_DREAMS_HEAL, args);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_ultraxion_essence_of_dreams::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_ultraxion_essence_of_dreams::OnProc, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

void AddSC_boss_ultraxion()
{
    RegisterDragonSoulCreatureAI(boss_ultraxion);
    RegisterSpellScript(spell_ultraxion_twilight_instability);
    RegisterSpellScript(spell_ultraxion_twilight_burst);
    RegisterSpellScript(spell_ultraxion_hour_of_twilight_dmg);
    RegisterSpellAndAuraScriptPair(spell_ultraxion_fading_light, spell_ultraxion_fading_light_aura);
    RegisterSpellScript(spell_ultraxion_last_defender_of_azeroth_dummy);
    RegisterSpellScript(spell_ultraxion_cosmetic_lightning);
    RegisterSpellScript(spell_ultraxion_cosmetic_intro);
    RegisterSpellScript(spell_ultraxion_time_loop);
    RegisterSpellScript(spell_ultraxion_essence_of_dreams);
}
