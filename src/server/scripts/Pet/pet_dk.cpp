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

/*
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "npc_pet_dk_".
 */

#include "ScriptMgr.h"
#include "CellImpl.h"
#include "CombatAI.h"
#include "GridNotifiersImpl.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"

enum DeathKnightSpells
{
    SPELL_DK_SUMMON_GARGOYLE_1      = 49206,
    SPELL_DK_SUMMON_GARGOYLE_2      = 50514,
    SPELL_DK_DISMISS_GARGOYLE       = 50515,
    SPELL_DK_SANCTUARY              = 54661,
    SPELL_DK_BLOODWORM_BURST        = 197509,
    SPELL_DK_BLOODWORM_LIFETIME     = 198494,
    SPELL_DK_VALKYR_STRIKE          = 198715,
    SPELL_DK_SKULKER_SHOT           = 212423
};

enum DeathKnightPetMisc
{
    // How often an idle minion looks for a target again. A server pacing value, not client data.
    MINION_SEARCH_INTERVAL          = 250
};

struct npc_pet_dk_ebon_gargoyle : CasterAI
{
    npc_pet_dk_ebon_gargoyle(Creature* creature) : CasterAI(creature) { }

    void InitializeAI() override
    {
        CasterAI::InitializeAI();
        ObjectGuid ownerGuid = me->GetOwnerGUID();
        if (!ownerGuid)
            return;

        // Find victim of Summon Gargoyle spell
        std::list<Unit*> targets;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck u_check(me, me, 30.0f);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(me, targets, u_check);
        Cell::VisitAllObjects(me, searcher, 30.0f);
        for (Unit* target : targets)
        {
            if (target->HasAura(SPELL_DK_SUMMON_GARGOYLE_1, ownerGuid))
            {
                me->Attack(target, false);
                break;
            }
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        // Stop Feeding Gargoyle when it dies
        if (Unit* owner = me->GetOwner())
            owner->RemoveAurasDueToSpell(SPELL_DK_SUMMON_GARGOYLE_2);
    }

    // Fly away when dismissed
    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_DK_DISMISS_GARGOYLE || !me->IsAlive())
            return;

        Unit* owner = me->GetOwner();
        if (!owner || owner != caster)
            return;

        // Stop Fighting
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);

        // Sanctuary
        me->CastSpell(me, SPELL_DK_SANCTUARY, true);
        me->SetReactState(REACT_PASSIVE);

        //! HACK: Creature's can't have MOVEMENTFLAG_FLYING
        // Fly Away
        me->SetCanFly(true);
        me->SetSpeedRate(MOVE_FLIGHT, 0.75f);
        me->SetSpeedRate(MOVE_RUN, 0.75f);
        float x = me->GetPositionX() + 20 * std::cos(me->GetOrientation());
        float y = me->GetPositionY() + 20 * std::sin(me->GetOrientation());
        float z = me->GetPositionZ() + 40;
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MovePoint(0, x, y, z);

        // Despawn as soon as possible
        me->DespawnOrUnsummon(Seconds(4));
    }
};

struct npc_pet_dk_guardian : public AggressorAI
{
    npc_pet_dk_guardian(Creature* creature) : AggressorAI(creature) { }

    bool CanAIAttack(Unit const* target) const override
    {
        if (!target)
            return false;
        Unit* owner = me->GetOwner();
        if (owner && !target->IsInCombatWith(owner))
            return false;
        return AggressorAI::CanAIAttack(target);
    }
};

// The enemy a Death Knight's minion should be on: the one its owner is attacking, else the one he
// has selected while in combat. Only reads the owner.
static Unit* SelectOwnerTarget(Creature const* me)
{
    Unit* owner = me->GetOwner();
    if (!owner)
        return nullptr;

    Unit* target = owner->GetVictim();
    if (!target && owner->IsInCombat())
        target = ObjectAccessor::GetUnit(*me, owner->GetTarget());

    return target && me->IsValidAttackTarget(target) ? target : nullptr;
}

// Minions that only cast one spell at their owner's target for as long as they live: the lifetime
// is the duration of the summon spell. The owner is the original caster, so the spell scales with
// the Death Knight (these minions have no attack power of their own here). They may live on a
// partitioned map: the AI only reads its owner's target and casts from itself.
struct npc_pet_dk_caster_minion : public CreatureAI
{
    npc_pet_dk_caster_minion(Creature* creature, uint32 spellId) : CreatureAI(creature), _spellId(spellId) { }

    void UpdateAI(uint32 diff) override
    {
        if (_searchTimer > diff)
        {
            _searchTimer -= diff;
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        _searchTimer = MINION_SEARCH_INTERVAL;

        Unit* owner = me->GetOwner();
        Unit* target = SelectOwnerTarget(me);
        if (!owner || !target)
            return;

        me->CastSpell(target, _spellId, CastSpellExtraArgs().SetOriginalCaster(owner->GetGUID()));
    }

private:
    uint32 _spellId;
    uint32 _searchTimer = 0;
};

// 100876 - Val'kyr Battlemaiden (Dark Arbiter 207349)
// Casts Val'kyr Strike (198715: 2 sec cast, 40 yd). Her damage bonus from the Runic Power her
// Death Knight spends is Shadow Empowerment, see spell_dk_valkyr_strike.
struct npc_pet_dk_valkyr_battlemaiden : public npc_pet_dk_caster_minion
{
    npc_pet_dk_valkyr_battlemaiden(Creature* creature) : npc_pet_dk_caster_minion(creature, SPELL_DK_VALKYR_STRIKE) { }
};

// 99541 - Risen Skulker (All Will Serve 194916, summoned by Raise Skulker 196910)
// Casts Skulker Shot (212423: 2 sec cast).
struct npc_pet_dk_risen_skulker : public npc_pet_dk_caster_minion
{
    npc_pet_dk_risen_skulker(Creature* creature) : npc_pet_dk_caster_minion(creature, SPELL_DK_SKULKER_SHOT) { }
};

// 99773 - Bloodworm (Bloodworms 195679, summoned by 196361)
// "Bloodworms deal minor damage to your target for $198494d and then burst, healing you [...]. If
// you drop below $s2% health, your Bloodworms will immediately burst and heal you."
// 198494 is the 15 sec marker on the worm: it runs out, or the health trigger of the talent
// removes it (197531). Either way the worm then bursts (197509, which kills it and heals its
// master, see spell_dk_bloodworm_burst).
struct npc_pet_dk_bloodworm : public CreatureAI
{
    npc_pet_dk_bloodworm(Creature* creature) : CreatureAI(creature) { }

    void JustAppeared() override
    {
        CreatureAI::JustAppeared();
        me->CastSpell(me, SPELL_DK_BLOODWORM_LIFETIME, true);
        _lifetimeStarted = true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_lifetimeStarted && !me->HasAura(SPELL_DK_BLOODWORM_LIFETIME))
        {
            _lifetimeStarted = false;
            me->CastSpell(me, SPELL_DK_BLOODWORM_BURST, true);
            return;
        }

        if (_searchTimer > diff)
        {
            _searchTimer -= diff;
            return;
        }

        _searchTimer = MINION_SEARCH_INTERVAL;

        Unit* victim = me->GetVictim();
        if (victim && me->IsValidAttackTarget(victim))
            return;

        if (Unit* target = SelectOwnerTarget(me))
            AttackStart(target);
    }

private:
    bool _lifetimeStarted = false;
    uint32 _searchTimer = 0;
};

void AddSC_deathknight_pet_scripts()
{
    RegisterCreatureAI(npc_pet_dk_ebon_gargoyle);
    RegisterCreatureAI(npc_pet_dk_guardian);
    RegisterCreatureAI(npc_pet_dk_valkyr_battlemaiden);
    RegisterCreatureAI(npc_pet_dk_risen_skulker);
    RegisterCreatureAI(npc_pet_dk_bloodworm);
}
