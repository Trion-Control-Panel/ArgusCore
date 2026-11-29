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
#include "deadmines.h"
#include "Containers.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellMgr.h"
#include "SpellScript.h"

enum CookieSpells
{
    SPELL_WHO_IS_THAT                       = 89339,
    SPELL_SATIATED                          = 89267,
    SPELL_NAUSEATED                         = 89732,
    SPELL_CAULDRON                          = 89250,
    SPELL_CAULDRON_VISUAL                   = 89251,
    SPELL_CAULDRON_FIRE                     = 89252,

    SPELL_THROW_FOOD_TARGETING_CORN         = 89268,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_CORN  = 89740,
    SPELL_THROW_FOOD_TARGETING_MELON        = 90561,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_MELON = 90582,
    SPELL_THROW_FOOD_TARGETING_STEAK        = 90562,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_STEAK = 90583,
    SPELL_THROW_FOOD_TARGETING_MYSTERY_MEAT = 90563,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_MM    = 90584,
    SPELL_THROW_FOOD_TARGETING_LOAF         = 90564,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_LOAF  = 90585,
    SPELL_THROW_FOOD_TARGETING_BUN          = 90565,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_BUN   = 90586
};

enum CookieEvents
{
    EVENT_THROW_FOOD                        = 1,
    EVENT_CAULDRON_1,
    EVENT_CAULDRON_2,
    EVENT_MOVE
};

enum CookieMisc
{
    POINT_MOVE                              = 1,
    POINT_CAULDRON                          = 2
};

std::array<uint32, 12> const ThrowFoodSpells =
{
    SPELL_THROW_FOOD_TARGETING_CORN,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_CORN,
    SPELL_THROW_FOOD_TARGETING_MELON,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_MELON,
    SPELL_THROW_FOOD_TARGETING_STEAK,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_STEAK,
    SPELL_THROW_FOOD_TARGETING_MYSTERY_MEAT,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_MM,
    SPELL_THROW_FOOD_TARGETING_LOAF,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_LOAF,
    SPELL_THROW_FOOD_TARGETING_BUN,
    SPELL_THROW_FOOD_TARGETING_ROTTEN_BUN
};

Position const CookieMovePos = { -71.292213f, -819.792297f, 40.51f, 0.04f };
Position const CookieCauldronPos = { -67.435249f, -822.357178f, 40.861347f, 0.0f };

// 47739 - "Captain" Cookie
struct boss_captain_cookie : public BossAI
{
    boss_captain_cookie(Creature* creature) : BossAI(creature, BOSS_CAPTAIN_COOKIE)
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

    void Reset() override
    {
        _Reset();
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetCanMelee(false);
        me->SetUninteractible(true);
        DoCastSelf(SPELL_WHO_IS_THAT, true);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        // Hidden in his pot until the Admiral is dead, then he jumps at whoever comes close
        if (me->IsEngaged() || instance->GetBossState(BOSS_ADMIRAL_RIPSNARL) != DONE)
            return;

        if (who->GetTypeId() != TYPEID_PLAYER || !me->IsWithinDist(who, 5.0f) || !me->IsValidAttackTarget(who))
            return;

        me->SetUninteractible(false);
        AttackStart(who);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        me->RemoveAurasDueToSpell(SPELL_WHO_IS_THAT);
        me->SetUninteractible(false);
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        DoZoneInCombat();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_MOVE, 1s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        BossAI::EnterEvadeMode(why);
    }

    void JustDied(Unit* killer) override
    {
        // The note from Vanessa (heroic) is dropped by the instance script once this encounter is done
        BossAI::JustDied(killer);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_MOVE)
            events.ScheduleEvent(EVENT_CAULDRON_1, 2s);
    }

    void ExecuteEvent(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_MOVE:
                me->GetMotionMaster()->MovePoint(POINT_MOVE, CookieMovePos);
                break;
            case EVENT_CAULDRON_1:
                me->CastSpell(CookieCauldronPos, SPELL_CAULDRON, true);
                events.ScheduleEvent(EVENT_CAULDRON_2, 2s);
                break;
            case EVENT_CAULDRON_2:
                if (Creature* cauldron = me->FindNearestCreature(NPC_COOKIES_CAULDRON, 20.0f))
                    me->GetMotionMaster()->MoveJump(cauldron->GetPosition(), 5.0f, 10.0f, POINT_CAULDRON);
                events.ScheduleEvent(EVENT_THROW_FOOD, 3s);
                break;
            case EVENT_THROW_FOOD:
                DoCastAOE(Trinity::Containers::SelectRandomContainerElement(ThrowFoodSpells));
                events.Repeat(4s);
                break;
            default:
                break;
        }
    }
};

// 47754 - Cookie's Cauldron
struct npc_captain_cookie_cauldron : public ScriptedAI
{
    npc_captain_cookie_cauldron(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetUninteractible(true);
    }

    void Reset() override
    {
        DoCastSelf(SPELL_CAULDRON_VISUAL, true);
        DoCastSelf(SPELL_CAULDRON_FIRE);
        me->SetUnitFlag(UNIT_FLAG_STUNNED);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 48006, 48294, 48296, 48297, 48300, 48301 - Corn, Melon, Steak, Mystery Meat, Bread Loaf, Bun
// 48276, 48293, 48295, 48298, 48299, 48302 - the rotten versions of the same food
struct npc_captain_cookie_food : public ScriptedAI
{
    npc_captain_cookie_food(Creature* creature, uint32 spellId) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _spellId(spellId) { }

    bool OnGossipHello(Player* player) override
    {
        if (!_instance || _instance->GetBossState(BOSS_CAPTAIN_COOKIE) != IN_PROGRESS)
            return true;

        player->CastSpell(player, _spellId, true);
        me->DespawnOrUnsummon();
        return true;
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (_instance && _instance->GetBossState(BOSS_CAPTAIN_COOKIE) != IN_PROGRESS)
            me->DespawnOrUnsummon();
    }

private:
    InstanceScript* _instance;
    uint32 _spellId;
};

struct npc_captain_cookie_good_food : public npc_captain_cookie_food
{
    npc_captain_cookie_good_food(Creature* creature) : npc_captain_cookie_food(creature, SPELL_SATIATED) { }
};

struct npc_captain_cookie_bad_food : public npc_captain_cookie_food
{
    npc_captain_cookie_bad_food(Creature* creature) : npc_captain_cookie_food(creature, SPELL_NAUSEATED) { }
};

// 89267 - Satiated
class spell_captain_cookie_setiated : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            target->RemoveAuraFromStack(SPELL_NAUSEATED);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_captain_cookie_setiated::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 89732 - Nauseated
class spell_captain_cookie_nauseated : public SpellScript
{
    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            target->RemoveAuraFromStack(SPELL_SATIATED);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_captain_cookie_nauseated::HandleScript, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 89268, 89740, 90561 - 90565, 90582 - 90586 - Throw Food Targeting
class spell_captain_cookie_throw_food_targeting : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // One piece of food per throw
        Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        // The food missile to throw is stored in the base points of the targeting spell
        uint32 spellId = uint32(GetEffectValue());
        if (!sSpellMgr->GetSpellInfo(spellId, GetCastDifficulty()))
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetHitUnit(), spellId, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_captain_cookie_throw_food_targeting::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_captain_cookie_throw_food_targeting::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_boss_captain_cookie()
{
    RegisterDeadminesCreatureAI(boss_captain_cookie);
    RegisterDeadminesCreatureAI(npc_captain_cookie_cauldron);
    RegisterDeadminesCreatureAI(npc_captain_cookie_good_food);
    RegisterDeadminesCreatureAI(npc_captain_cookie_bad_food);
    RegisterSpellScript(spell_captain_cookie_setiated);
    RegisterSpellScript(spell_captain_cookie_nauseated);
    RegisterSpellScript(spell_captain_cookie_throw_food_targeting);
}
