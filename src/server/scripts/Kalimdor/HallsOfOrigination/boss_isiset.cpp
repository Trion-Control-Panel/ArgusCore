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
#include "halls_of_origination.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"

namespace HallsOfOrigination::Isiset
{
enum Spells
{
    SPELL_SUPERNOVA                         = 74136,
    SPELL_SUPERNOVA_EFFECT                  = 74137,

    // Astral Rain
    SPELL_ASTRAL_RAIN_CONTROLLER            = 74381,
    SPELL_ASTRAL_RAIN_1                     = 74134,
    SPELL_ASTRAL_RAIN_2                     = 74365,
    SPELL_ASTRAL_RAIN_3                     = 74371,

    // Celestial Call (familiars)
    SPELL_ASTRAL_FAMILIAR_CONTROLLER        = 74383,
    SPELL_CELESTIAL_CALL_1                  = 74362,
    SPELL_CELESTIAL_CALL_2                  = 74355,
    SPELL_CELESTIAL_CALL_3                  = 74364,

    // Veil of Sky (mana shield)
    SPELL_MANA_SHIELD_CONTROLLER            = 74382,
    SPELL_VEIL_OF_SKY_1                     = 74133,
    SPELL_VEIL_OF_SKY_2                     = 74372,
    SPELL_VEIL_OF_SKY_3                     = 74373,
    SPELL_VEIL_OF_SKY_DAMAGE                = 79370,

    // Mirror images (at 66% and 33%)
    SPELL_MIRROR_IMAGE_STARRY_SKY_SPAWNER   = 69941,
    SPELL_MIRROR_IMAGE_STARRY_SKY_N         = 69936,
    SPELL_MIRROR_IMAGE_STARRY_SKY_E         = 69939,
    SPELL_MIRROR_IMAGE_STARRY_SKY_W         = 69940,
    SPELL_ASTRAL_SHIFT                      = 74312,
    SPELL_ASTRAL_SHIFT_EXPLOSION            = 74333,
    SPELL_MIRROR_IMAGE_SPAWNER              = 74264,
    SPELL_MIRROR_IMAGE_N                    = 74263,
    SPELL_MIRROR_IMAGE_E                    = 74262,
    SPELL_MIRROR_IMAGE_W                    = 74261,
    SPELL_ADDS_STATE_VISUAL                 = 74289,
    SPELL_STARFALL_STATE_VISUAL             = 74265,
    SPELL_IMAGE_EXPLOSION                   = 74301,

    // Celestial Familiar
    SPELL_ORB_VISUAL                        = 74356,
    SPELL_ARCANE_BARRAGE                    = 74374,

    // Heroic: Call of Sky summons a Spatial Flux
    SPELL_CALL_OF_SKY                       = 90750
};

enum Texts
{
    SAY_AGGRO                               = 0,
    SAY_SUPERNOVA                           = 1,
    SAY_SUPERNOVA_WARNING                   = 2,
    SAY_PLAYER_KILL                         = 3,
    SAY_DEATH                               = 4
};

enum Events
{
    EVENT_SUPERNOVA = 1,
    EVENT_ASTRAL_RAIN,
    EVENT_ASTRAL_FAMILIAR,
    EVENT_VEIL_OF_SKY,
    EVENT_IMAGES_ATTACK,
    EVENT_DESPAWN_IMAGES,

    EVENT_ORB_ADD_VISUAL,
    EVENT_ORB_SET_AGGRESSIVE,
    EVENT_ORB_ARCANE_BARRAGE,

    EVENT_IMAGE_ASTRAL_RAIN_ABILITY,
    EVENT_IMAGE_ARCANE_BARRAGE_ABILITY,
    EVENT_IMAGE_VEIL_OF_SKY_ABILITY
};

enum Actions
{
    ACTION_IMAGES_SET_AGGRESSIVE = 1,
    ACTION_MIRROR_IMAGE_DIED,
    ACTION_IMAGES_SET_PASSIVE,
    ACTION_IMAGES_DESPAWN
};

// Picks the spell variant of the current phase (1..3), or 0 when the image of that ability has been destroyed.
uint32 SelectPhaseSpell(Unit* caster, uint32 aliveData, uint32 phase1Spell, uint32 phase2Spell, uint32 phase3Spell)
{
    InstanceScript* instance = caster->GetInstanceScript();
    if (!instance || !instance->GetData(aliveData))
        return 0;

    switch (instance->GetData(DATA_ISISET_PHASE))
    {
        case 1: return phase1Spell;
        case 2: return phase2Spell;
        case 3: return phase3Spell;
        default: return 0;
    }
}

// 39587 - Isiset
struct boss_isiset : public BossAI
{
    boss_isiset(Creature* creature) : BossAI(creature, BOSS_ISISET), _transitionPhase(false), _mirrorImageDied(false) { }

    void Reset() override
    {
        _Reset();

        me->SetReactState(REACT_AGGRESSIVE);
        _transitionPhase = false;
        _mirrorImageDied = false;
        instance->SetData(DATA_ISISET_PHASE, 1);
        instance->SetData(DATA_ISISET_ASTRAL_RAIN_ALIVE, 1);
        instance->SetData(DATA_ISISET_CELESTIAL_CALL_ALIVE, 1);
        instance->SetData(DATA_ISISET_VEIL_OF_SKY_ALIVE, 1);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(SAY_AGGRO);
        if (IsHeroic())
            DoCastSelf(SPELL_CALL_OF_SKY);
        RescheduleEvents();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (_transitionPhase)
            return;

        uint32 phase = instance->GetData(DATA_ISISET_PHASE);
        if ((phase == 1 && me->HealthBelowPctDamaged(66, damage)) || (phase == 2 && me->HealthBelowPctDamaged(33, damage)))
            StartMirrorImagePhase();
    }

    void DoAction(int32 action) override
    {
        // Only the first destroyed image ends the transition
        if (action != ACTION_MIRROR_IMAGE_DIED || _mirrorImageDied)
            return;

        _mirrorImageDied = true;
        summons.DoAction(ACTION_IMAGES_SET_PASSIVE, DummyEntryCheckPredicate());
        events.ScheduleEvent(EVENT_DESPAWN_IMAGES, 2s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_PLAYER_KILL);
    }

    void JustDied(Unit* /*killer*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _JustDied();
        Talk(SAY_DEATH);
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
                case EVENT_ASTRAL_RAIN:
                    DoCastSelf(SPELL_ASTRAL_RAIN_CONTROLLER);
                    events.Repeat(15s, 19s);
                    break;
                case EVENT_ASTRAL_FAMILIAR:
                    DoCastSelf(SPELL_ASTRAL_FAMILIAR_CONTROLLER);
                    events.Repeat(26s, 30s);
                    break;
                case EVENT_VEIL_OF_SKY:
                    DoCastSelf(SPELL_MANA_SHIELD_CONTROLLER);
                    events.Repeat(20s, 25s);
                    break;
                case EVENT_SUPERNOVA:
                    DoCastSelf(SPELL_SUPERNOVA);
                    Talk(SAY_SUPERNOVA);
                    Talk(SAY_SUPERNOVA_WARNING);
                    events.Repeat(45s, 50s);
                    break;
                case EVENT_IMAGES_ATTACK:
                    summons.DoAction(ACTION_IMAGES_SET_AGGRESSIVE, DummyEntryCheckPredicate());
                    break;
                case EVENT_DESPAWN_IMAGES:
                    summons.DoAction(ACTION_IMAGES_DESPAWN, DummyEntryCheckPredicate());
                    instance->SetData(DATA_ISISET_PHASE, instance->GetData(DATA_ISISET_PHASE) + 1);
                    _transitionPhase = false;
                    me->RemoveAurasDueToSpell(SPELL_ASTRAL_SHIFT);
                    RescheduleEvents();
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    void RescheduleEvents()
    {
        events.Reset();
        if (instance->GetData(DATA_ISISET_ASTRAL_RAIN_ALIVE))
            events.ScheduleEvent(EVENT_ASTRAL_RAIN, 4s, 6s);
        if (instance->GetData(DATA_ISISET_CELESTIAL_CALL_ALIVE))
            events.ScheduleEvent(EVENT_ASTRAL_FAMILIAR, 7s);
        if (instance->GetData(DATA_ISISET_VEIL_OF_SKY_ALIVE))
            events.ScheduleEvent(EVENT_VEIL_OF_SKY, 8s, 10s);
        events.ScheduleEvent(EVENT_SUPERNOVA, 12s, 17s);
    }

    void StartMirrorImagePhase()
    {
        _transitionPhase = true;
        _mirrorImageDied = false;
        events.Reset();

        DoCastSelf(SPELL_ASTRAL_SHIFT, true);
        DoCastSelf(SPELL_ASTRAL_SHIFT_EXPLOSION, true);
        DoCastSelf(SPELL_MIRROR_IMAGE_STARRY_SKY_SPAWNER, true);
        DoCastSelf(SPELL_MIRROR_IMAGE_SPAWNER, true);

        events.ScheduleEvent(EVENT_IMAGES_ATTACK, 2s);
    }

    bool _transitionPhase;
    bool _mirrorImageDied;
};

// 39795 - Celestial Familiar
struct npc_isiset_celestial_familiar : public ScriptedAI
{
    npc_isiset_celestial_familiar(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.Reset();
        _events.ScheduleEvent(EVENT_ORB_ADD_VISUAL, 1s);
        _events.ScheduleEvent(EVENT_ORB_SET_AGGRESSIVE, 2s);
        _events.ScheduleEvent(EVENT_ORB_ARCANE_BARRAGE, 4s, 6s);
        DoZoneInCombat();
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
                case EVENT_ORB_ADD_VISUAL:
                    DoCastSelf(SPELL_ORB_VISUAL);
                    break;
                case EVENT_ORB_SET_AGGRESSIVE:
                    me->SetReactState(REACT_AGGRESSIVE);
                    break;
                case EVENT_ORB_ARCANE_BARRAGE:
                    DoCastSelf(SPELL_ARCANE_BARRAGE);
                    _events.Repeat(6s, 7s);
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

// 39720 - Astral Rain, 39721 - Celestial Call, 39722 - Veil of Sky
struct npc_isiset_mirror_image : public ScriptedAI
{
    npc_isiset_mirror_image(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _events.Reset();

        switch (me->GetEntry())
        {
            case NPC_ASTRAL_RAIN:
                _events.ScheduleEvent(EVENT_IMAGE_ASTRAL_RAIN_ABILITY, 3s, 5s);
                DoCastSelf(SPELL_STARFALL_STATE_VISUAL);
                break;
            case NPC_CELESTIAL_CALL:
                _events.ScheduleEvent(EVENT_IMAGE_ARCANE_BARRAGE_ABILITY, 6s);
                DoCastSelf(SPELL_ADDS_STATE_VISUAL);
                break;
            case NPC_VEIL_OF_SKY:
                _events.ScheduleEvent(EVENT_IMAGE_VEIL_OF_SKY_ABILITY, 8s, 9s);
                break;
            default:
                break;
        }
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        if (_instance)
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        // Only one image explodes, the others turn passive and are despawned by Isiset
        if (me->GetReactState() != REACT_AGGRESSIVE || me->GetHealth() > damage)
            return;

        me->SetReactState(REACT_PASSIVE);
        damage = me->GetHealth() - 1;
        DoCastSelf(SPELL_IMAGE_EXPLOSION);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_IMAGES_SET_AGGRESSIVE:
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                    AttackStart(target);
                break;
            case ACTION_IMAGES_SET_PASSIVE:
                me->SetReactState(REACT_PASSIVE);
                me->AttackStop();
                break;
            case ACTION_IMAGES_DESPAWN:
                if (_instance)
                    _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                me->DespawnOrUnsummon();
                break;
            default:
                break;
        }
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
                case EVENT_IMAGE_ASTRAL_RAIN_ABILITY:
                    DoCastSelf(SPELL_ASTRAL_RAIN_CONTROLLER);
                    _events.Repeat(16s, 19s);
                    break;
                case EVENT_IMAGE_ARCANE_BARRAGE_ABILITY:
                    DoCastSelf(SPELL_ARCANE_BARRAGE);
                    _events.Repeat(8s, 10s);
                    break;
                case EVENT_IMAGE_VEIL_OF_SKY_ABILITY:
                    DoCastSelf(SPELL_VEIL_OF_SKY_1); // The image casts the shield directly, not the controller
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
};

// 74381 - Astral Rain Controller Spell
class spell_isiset_astral_rain_controller : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ASTRAL_RAIN_1, SPELL_ASTRAL_RAIN_2, SPELL_ASTRAL_RAIN_3 });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (uint32 spellId = SelectPhaseSpell(caster, DATA_ISISET_ASTRAL_RAIN_ALIVE, SPELL_ASTRAL_RAIN_1, SPELL_ASTRAL_RAIN_2, SPELL_ASTRAL_RAIN_3))
            caster->CastSpell(caster, spellId, true);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_isiset_astral_rain_controller::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 74382 - Mana Shield Controller Spell
class spell_isiset_mana_shield_controller : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VEIL_OF_SKY_1, SPELL_VEIL_OF_SKY_2, SPELL_VEIL_OF_SKY_3 });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (uint32 spellId = SelectPhaseSpell(caster, DATA_ISISET_VEIL_OF_SKY_ALIVE, SPELL_VEIL_OF_SKY_1, SPELL_VEIL_OF_SKY_2, SPELL_VEIL_OF_SKY_3))
            caster->CastSpell(caster, spellId);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_isiset_mana_shield_controller::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 74383 - Astral Familiar Controller Spell
class spell_isiset_astral_familiar_controller : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CELESTIAL_CALL_1, SPELL_CELESTIAL_CALL_2, SPELL_CELESTIAL_CALL_3 });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (uint32 spellId = SelectPhaseSpell(caster, DATA_ISISET_CELESTIAL_CALL_ALIVE, SPELL_CELESTIAL_CALL_1, SPELL_CELESTIAL_CALL_2, SPELL_CELESTIAL_CALL_3))
            caster->CastSpell(caster, spellId, true);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_isiset_astral_familiar_controller::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 74133, 74372, 74373 - Veil of Sky
class spell_isiset_veil_of_sky : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_VEIL_OF_SKY_DAMAGE }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void Trigger(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        // Reflects a part of the absorbed direct spell damage back to the attacker
        Unit* attacker = dmgInfo.GetAttacker();
        if (!attacker || dmgInfo.GetDamageType() != SPELL_DIRECT_DAMAGE)
            return;

        int32 damage = CalculatePct(absorbAmount, GetSpellInfo()->GetEffect(EFFECT_1).CalcValue());
        if (damage <= 0)
            return;

        GetTarget()->CastSpell(attacker, SPELL_VEIL_OF_SKY_DAMAGE, CastSpellExtraArgs(true).AddSpellBP0(damage));
    }

    void Register() override
    {
        AfterEffectManaShield += AuraEffectManaShieldFn(spell_isiset_veil_of_sky::Trigger, EFFECT_0);
    }
};

// 74137 - Supernova (disorient), 76670 - Supernova (damage): only players looking at Isiset are hit
class spell_isiset_supernova : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([caster](WorldObject* object)
        {
            Unit* unit = object->ToUnit();
            return !unit || !unit->IsCharmedOwnedByPlayerOrPlayer() || !unit->isInFront(caster, 2.5f);
        });
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_SUPERNOVA_EFFECT)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_isiset_supernova::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        else
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_isiset_supernova::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 69941 - Mirror Image (starry sky visuals)
class spell_isiset_mirror_image_starry_sky_spawner : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MIRROR_IMAGE_STARRY_SKY_N, SPELL_MIRROR_IMAGE_STARRY_SKY_E, SPELL_MIRROR_IMAGE_STARRY_SKY_W });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        InstanceScript* instance = caster->GetInstanceScript();
        if (!instance)
            return;

        if (instance->GetData(DATA_ISISET_CELESTIAL_CALL_ALIVE))
            caster->CastSpell(caster, SPELL_MIRROR_IMAGE_STARRY_SKY_N, true);
        if (instance->GetData(DATA_ISISET_ASTRAL_RAIN_ALIVE))
            caster->CastSpell(caster, SPELL_MIRROR_IMAGE_STARRY_SKY_E, true);
        if (instance->GetData(DATA_ISISET_VEIL_OF_SKY_ALIVE))
            caster->CastSpell(caster, SPELL_MIRROR_IMAGE_STARRY_SKY_W, true);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_isiset_mirror_image_starry_sky_spawner::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 74264 - Mirror Image (the three images)
class spell_isiset_mirror_image_spawner : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MIRROR_IMAGE_N, SPELL_MIRROR_IMAGE_E, SPELL_MIRROR_IMAGE_W });
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        InstanceScript* instance = caster->GetInstanceScript();
        if (!instance)
            return;

        if (instance->GetData(DATA_ISISET_CELESTIAL_CALL_ALIVE))
            caster->CastSpell(caster, SPELL_MIRROR_IMAGE_N, true);
        if (instance->GetData(DATA_ISISET_ASTRAL_RAIN_ALIVE))
            caster->CastSpell(caster, SPELL_MIRROR_IMAGE_E, true);
        if (instance->GetData(DATA_ISISET_VEIL_OF_SKY_ALIVE))
            caster->CastSpell(caster, SPELL_MIRROR_IMAGE_W, true);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_isiset_mirror_image_spawner::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 74301 - Image Explosion: the destroyed image removes its ability for the rest of the fight
class spell_isiset_image_explosion : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        InstanceScript* instance = caster->GetInstanceScript();
        if (!instance)
            return;

        switch (caster->GetEntry())
        {
            case NPC_ASTRAL_RAIN:
                instance->SetData(DATA_ISISET_ASTRAL_RAIN_ALIVE, 0);
                break;
            case NPC_CELESTIAL_CALL:
                instance->SetData(DATA_ISISET_CELESTIAL_CALL_ALIVE, 0);
                break;
            case NPC_VEIL_OF_SKY:
                instance->SetData(DATA_ISISET_VEIL_OF_SKY_ALIVE, 0);
                break;
            default:
                break;
        }

        if (Creature* isiset = instance->GetCreature(BOSS_ISISET))
            if (isiset->IsAIEnabled())
                isiset->AI()->DoAction(ACTION_MIRROR_IMAGE_DIED);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_isiset_image_explosion::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 90755 - Call of Sky (heroic, triggered by 90750): summons a Spatial Flux at the impact point
class spell_isiset_call_of_sky : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        WorldLocation const* dest = GetHitDest();
        if (!dest)
            return;

        if (InstanceScript* instance = GetCaster()->GetInstanceScript())
            if (Creature* isiset = instance->GetCreature(BOSS_ISISET))
                isiset->SummonCreature(NPC_ISISET_SPATIAL_FLUX, dest->GetPositionX(), dest->GetPositionY(), dest->GetPositionZ(), 2.775074f,
                    TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 5s);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_isiset_call_of_sky::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_boss_isiset()
{
    using namespace HallsOfOrigination::Isiset;
    RegisterHallsOfOriginationCreatureAI(boss_isiset);
    RegisterHallsOfOriginationCreatureAI(npc_isiset_celestial_familiar);
    RegisterHallsOfOriginationCreatureAI(npc_isiset_mirror_image);
    RegisterSpellScript(spell_isiset_astral_rain_controller);
    RegisterSpellScript(spell_isiset_mana_shield_controller);
    RegisterSpellScript(spell_isiset_astral_familiar_controller);
    RegisterSpellScript(spell_isiset_veil_of_sky);
    RegisterSpellScript(spell_isiset_supernova);
    RegisterSpellScript(spell_isiset_mirror_image_starry_sky_spawner);
    RegisterSpellScript(spell_isiset_mirror_image_spawner);
    RegisterSpellScript(spell_isiset_image_explosion);
    RegisterSpellScript(spell_isiset_call_of_sky);
}
