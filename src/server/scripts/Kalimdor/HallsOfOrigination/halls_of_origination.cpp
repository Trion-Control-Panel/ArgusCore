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

#include "halls_of_origination.h"
#include "Containers.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

enum SunTouchedServant
{
    SPELL_SEARING_FLAMES        = 74101,
    SPELL_DISPERSE_SERVANT      = 88097,
    SPELL_DISPERSE_SPRITE       = 88100,
    SPELL_FLAME_DISPERSION      = 76160,
    SPELL_PYROGENICS_SPRITE     = 76158,
    SPELL_PYROGENICS_SPRITELING = 76159,

    EVENT_SEARING_FLAMES        = 1
};

// 39366 - Sun-Touched Servant, 39369 - Sun-Touched Sprite, 39370 - Sun-Touched Spriteling
// The Servant and the Sprite do not die: at 1% health they disperse into smaller elementals.
struct npc_hoo_sun_touched_servant : public ScriptedAI
{
    npc_hoo_sun_touched_servant(Creature* creature) : ScriptedAI(creature), _dispersed(false) { }

    void JustAppeared() override
    {
        if (me->GetEntry() == NPC_SUN_TOUCHED_SERVANT)
            return;

        DoCastSelf(me->GetEntry() == NPC_SUN_TOUCHED_SPRITE ? SPELL_PYROGENICS_SPRITE : SPELL_PYROGENICS_SPRITELING, true);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_SEARING_FLAMES, 5s, 7s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo = nullptr*/) override
    {
        if (me->GetEntry() == NPC_SUN_TOUCHED_SPRITELING)
            return;

        if (!_dispersed && me->HealthBelowPctDamaged(1, damage))
        {
            _dispersed = true;
            DoCastSelf(me->GetEntry() == NPC_SUN_TOUCHED_SERVANT ? SPELL_DISPERSE_SERVANT : SPELL_DISPERSE_SPRITE, true);
        }

        // Death comes from spell_hoo_disperse once the Disperse channel ends
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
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
                case EVENT_SEARING_FLAMES:
                    DoCastVictim(SPELL_SEARING_FLAMES);
                    _events.Repeat(8s, 14s);
                    break;
                default:
                    break;
            }
        }
    }

private:
    EventMap _events;
    bool _dispersed;
};

enum VaultOfLightsWarden
{
    // Flame Warden
    SPELL_LAVA_ERUPTION             = 77273,
    SPELL_RAGING_INFERNO            = 77241,

    // Air Warden
    SPELL_WHIRLING_WINDS            = 77316,
    SPELL_WHIRLING_WINDS_PERIODIC   = 77321,
    SPELL_WIND_SHEAR                = 77334,

    // Earth Warden
    SPELL_ROCKWAVE                  = 77234,
    SPELL_IMPALE                    = 77235,

    // Water Warden
    SPELL_AQUA_BOMB                 = 77349,
    SPELL_AQUA_BOMB_PERIODIC        = 77350,
    SPELL_AUTO_GROW                 = 77354,
    SPELL_BUBBLE_BOUND              = 77335,
    SPELL_BUBBLE_BOUND_PERIODIC     = 77336,
    SPELL_BUBBLE_BOUND_SCRIPT       = 77339,

    EVENT_WARDEN_ABILITY_1          = 1,
    EVENT_WARDEN_ABILITY_2,

    NPC_AQUA_BOMB                   = 41264
};

// Common part of the four Vault of Lights wardens. Their death is tracked by the instance (OnUnitDeath).
struct npc_hoo_vault_of_lights_warden : public ScriptedAI
{
    npc_hoo_vault_of_lights_warden(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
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
            ExecuteWardenEvent(eventId);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

protected:
    virtual void ExecuteWardenEvent(uint32 eventId) = 0;

    // Random player in range, falling back to the current victim
    void CastOnRandomPlayer(uint32 spellId, float range)
    {
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, range, true, false))
            DoCast(target, spellId);
        else
            DoCastVictim(spellId);
    }

    EventMap _events;
};

// 39800 - Flame Warden
struct npc_hoo_flame_warden : public npc_hoo_vault_of_lights_warden
{
    npc_hoo_flame_warden(Creature* creature) : npc_hoo_vault_of_lights_warden(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_WARDEN_ABILITY_1, 2s);
        _events.ScheduleEvent(EVENT_WARDEN_ABILITY_2, 5600ms);
    }

    void ExecuteWardenEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_WARDEN_ABILITY_1:
                CastOnRandomPlayer(SPELL_LAVA_ERUPTION, 45.0f);
                _events.Repeat(_events.GetTimeUntilEvent(EVENT_WARDEN_ABILITY_2) > 10s ? 6s : 12s);
                break;
            case EVENT_WARDEN_ABILITY_2:
                DoCastSelf(SPELL_RAGING_INFERNO);
                _events.Repeat(18s);
                break;
            default:
                break;
        }
    }
};

// 39803 - Air Warden
struct npc_hoo_air_warden : public npc_hoo_vault_of_lights_warden
{
    npc_hoo_air_warden(Creature* creature) : npc_hoo_vault_of_lights_warden(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_WARDEN_ABILITY_1, 4800ms);
        _events.ScheduleEvent(EVENT_WARDEN_ABILITY_2, 5600ms);
    }

    void ExecuteWardenEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_WARDEN_ABILITY_1:
                DoCastSelf(SPELL_WHIRLING_WINDS);
                _events.Repeat(12s);
                _events.RescheduleEvent(EVENT_WARDEN_ABILITY_2, 1200ms, 2400ms);
                break;
            case EVENT_WARDEN_ABILITY_2:
                CastOnRandomPlayer(SPELL_WIND_SHEAR, 50.0f);
                break;
            default:
                break;
        }
    }
};

// 39801 - Earth Warden
struct npc_hoo_earth_warden : public npc_hoo_vault_of_lights_warden
{
    npc_hoo_earth_warden(Creature* creature) : npc_hoo_vault_of_lights_warden(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_WARDEN_ABILITY_1, 6s);
        _events.ScheduleEvent(EVENT_WARDEN_ABILITY_2, 10s);
    }

    void ExecuteWardenEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_WARDEN_ABILITY_1:
                CastOnRandomPlayer(SPELL_ROCKWAVE, 50.0f);
                _events.Repeat(13s);
                break;
            case EVENT_WARDEN_ABILITY_2:
                DoCastVictim(SPELL_IMPALE);
                _events.Repeat(20s);
                break;
            default:
                break;
        }
    }
};

// 39802 - Water Warden
struct npc_hoo_water_warden : public npc_hoo_vault_of_lights_warden
{
    npc_hoo_water_warden(Creature* creature) : npc_hoo_vault_of_lights_warden(creature) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        DoCastSelf(SPELL_AQUA_BOMB);
        _events.ScheduleEvent(EVENT_WARDEN_ABILITY_1, 10s);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() != NPC_AQUA_BOMB)
            return;

        summon->CastSpell(summon, SPELL_AUTO_GROW, true);
        summon->CastSpell(summon, SPELL_AQUA_BOMB_PERIODIC, true);
    }

    void ExecuteWardenEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_WARDEN_ABILITY_1:
                DoCastAOE(SPELL_BUBBLE_BOUND, CastSpellExtraArgs().AddSpellMod(SPELLVALUE_MAX_TARGETS, 1));
                _events.Repeat(16s);
                break;
            default:
                break;
        }
    }
};

// 41245 - Whirling Winds (Air Warden)
struct npc_hoo_whirling_winds : public ScriptedAI
{
    npc_hoo_whirling_winds(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetDisplayFromModel(0);
    }

    void JustAppeared() override
    {
        DoCastSelf(SPELL_WHIRLING_WINDS_PERIODIC, true);
        DoZoneInCombat();
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        UpdateVictim();
    }
};

// 41257 - Water Bubble (Water Warden): destroying it frees the trapped player
struct npc_hoo_water_bubble : public NullCreatureAI
{
    npc_hoo_water_bubble(Creature* creature) : NullCreatureAI(creature) { }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(SPELL_BUBBLE_BOUND_SCRIPT, true);
        me->DespawnOrUnsummon(2s);
    }
};

 // 207669 - The Maker's Lift Controller
struct go_hoo_the_makers_lift_controller : public GameObjectAI
{
    go_hoo_the_makers_lift_controller(GameObject* go) : GameObjectAI(go), _instance(nullptr) { }

    void InitializeAI() override
    {
        _instance = me->GetInstanceScript();
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        ClearGossipMenuFor(player);
        player->PlayerTalkClass->SendCloseGossip();

        if (GameObject* elevator = _instance->GetGameObject(DATA_LIFT_OF_THE_MAKERS))
            elevator->SetGoState(GOState(GO_STATE_TRANSPORT_ACTIVE + gossipListId));

        return false;
    }
private:
    InstanceScript* _instance;
};

// 88097, 88100 - Disperse: the elemental splits once the channel ends
class spell_hoo_disperse : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FLAME_DISPERSION });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || !target->IsAlive())
            return;

        target->CastSpell(target, SPELL_FLAME_DISPERSION, true);
        target->KillSelf();
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_hoo_disperse::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 77335 - Bubble Bound: never picks an already trapped player
class spell_hoo_bubble_bound : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject const* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || unit->HasAura(SPELL_BUBBLE_BOUND_PERIODIC);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hoo_bubble_bound::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 77339 - Bubble Bound (cast by the dying Water Bubble): frees the player that summoned the bubble
class spell_hoo_bubble_bound_script : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        TempSummon* summon = GetHitUnit()->ToTempSummon();
        if (!summon)
            return;

        if (Unit* summoner = summon->GetSummonerUnit())
            summoner->RemoveAurasDueToSpell(SPELL_BUBBLE_BOUND_PERIODIC, ObjectGuid::Empty, 0, AURA_REMOVE_BY_CANCEL);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hoo_bubble_bound_script::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

void AddSC_halls_of_origination()
{
    RegisterHallsOfOriginationGameObjectAI(go_hoo_the_makers_lift_controller);
    RegisterHallsOfOriginationCreatureAI(npc_hoo_sun_touched_servant);
    RegisterHallsOfOriginationCreatureAI(npc_hoo_flame_warden);
    RegisterHallsOfOriginationCreatureAI(npc_hoo_air_warden);
    RegisterHallsOfOriginationCreatureAI(npc_hoo_earth_warden);
    RegisterHallsOfOriginationCreatureAI(npc_hoo_water_warden);
    RegisterHallsOfOriginationCreatureAI(npc_hoo_whirling_winds);
    RegisterHallsOfOriginationCreatureAI(npc_hoo_water_bubble);
    RegisterSpellScript(spell_hoo_disperse);
    RegisterSpellScript(spell_hoo_bubble_bound);
    RegisterSpellScript(spell_hoo_bubble_bound_script);
}
