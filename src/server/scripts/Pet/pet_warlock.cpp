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
 * Scriptnames of files in this file should be prefixed with "npc_pet_warl_".
 */

#include "ScriptMgr.h"
#include "CellImpl.h"
#include "GridNotifiersImpl.h"
#include "ObjectAccessor.h"
#include "PetAI.h"

enum WarlockPetSpells
{
    SPELL_WARLOCK_DOOM          = 603,
    SPELL_WARLOCK_FEL_FIREBOLT  = 104318,
    SPELL_WARLOCK_EYE_LASER     = 205231
};

enum WarlockPetMisc
{
    // How often an idle demon looks for a target again. A server pacing value, not client data.
    WILD_IMP_RETRY_INTERVAL     = 250,
    DARKGLARE_SEARCH_INTERVAL   = 500
};

// 103673 - Darkglare (Summon Darkglare, Affliction cooldown): fires Eye Laser at any nearby
// enemy affected by Doom - the actual damage/refresh targeting is entirely handled by
// spell_warl_eye_laser's own area-target-select override in spell_warlock.cpp (clears the
// default target list and refills it with every Doom-afflicted enemy within range), so this
// AI only needs to find one valid Doom target to start the cast. Confirmed via two
// independent reference sources (identical implementations). Deliberately does not call PetAI::UpdateAI() -
// Darkglare has no melee/movement behavior in either reference, it only ever casts.
// Translated Unit::GetAttackableUnitListInRange (doesn't exist in ArgusCore) to the
// established Trinity::AnyUnfriendlyUnitInObjectRangeCheck/UnitListSearcher idiom already used
// elsewhere this session (e.g. Monk's Expel Harm), and the old
// CastSpell(target, id, triggered, item, aura, originalCasterGuid) overload (doesn't exist) to
// CastSpellExtraArgs::SetOriginalCaster.
// Pacing: Eye Laser has a 2 s cast time in the client data (SpellMisc CastingTimeIndex 5) and no
// cooldown, and both references cast it as a normal, non-triggered spell. The cast time is the
// pacing: one laser per 2 s, about six over the 12 s the Darkglare lives. Nothing is done while
// a cast is running, and the grid search only runs every DARKGLARE_SEARCH_INTERVAL otherwise.
struct npc_pet_warlock_darkglare : public PetAI
{
    npc_pet_warlock_darkglare(Creature* creature) : PetAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_searchTimer > diff)
        {
            _searchTimer -= diff;
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        _searchTimer = DARKGLARE_SEARCH_INTERVAL;

        Unit* owner = me->GetOwner();
        if (!owner)
            return;

        std::list<Unit*> nearby;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck checker(owner, owner, 100.0f);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(owner, nearby, checker);
        Cell::VisitAllObjects(owner, searcher, 100.0f);

        for (Unit* target : nearby)
        {
            if (target->HasAura(SPELL_WARLOCK_DOOM, owner->GetGUID()))
            {
                me->CastSpell(target, SPELL_WARLOCK_EYE_LASER, CastSpellExtraArgs().SetOriginalCaster(owner->GetGUID()));
                break;
            }
        }
    }

private:
    uint32 _searchTimer = 0;
};

// 55659 - Wild Imp (Hand of Gul'dan 104317, Impending Doom 196271)
// 99737 - Wild Imp (Improved Dreadstalkers 196273 / 196274)
// Casts Fel Firebolt (104318: 2 s cast time, 40 yd, no power cost in SpellPower) at its owner's
// target for as long as it lives; the lifetime is the duration of the summon spell, nothing here
// counts casts. Both references have this AI (same code), and like them it does not call
// PetAI::UpdateAI(): the imp only casts. The owner is the original caster, as in the references
// and as for the Darkglare, so the bolt uses the owner's spell power (the imp has none of its own
// here). The imp is a guardian of a player and may live on a partitioned map: the AI only reads
// its owner's target and casts from itself, it never calls into the owner or the target.
struct npc_pet_warlock_wild_imp : public PetAI
{
    npc_pet_warlock_wild_imp(Creature* creature) : PetAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_retryTimer > diff)
        {
            _retryTimer -= diff;
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        _retryTimer = WILD_IMP_RETRY_INTERVAL;

        Unit* owner = me->GetOwner();
        if (!owner)
            return;

        // keep the current target until the owner selects another valid one
        Unit* target = ObjectAccessor::GetUnit(*me, _targetGUID);
        ObjectGuid ownerTargetGUID = owner->GetTarget();
        if (!ownerTargetGUID.IsEmpty() && ownerTargetGUID != _targetGUID)
            if (Unit* ownerTarget = ObjectAccessor::GetUnit(*me, ownerTargetGUID))
                if (me->IsValidAttackTarget(ownerTarget))
                    target = ownerTarget;

        if (!target || !me->IsValidAttackTarget(target))
            return;

        _targetGUID = target->GetGUID();
        me->CastSpell(target, SPELL_WARLOCK_FEL_FIREBOLT, CastSpellExtraArgs().SetOriginalCaster(owner->GetGUID()));
    }

private:
    ObjectGuid _targetGUID;
    uint32 _retryTimer = 0;
};

void AddSC_warlock_pet_scripts()
{
    RegisterCreatureAI(npc_pet_warlock_darkglare);
    RegisterCreatureAI(npc_pet_warlock_wild_imp);
}
