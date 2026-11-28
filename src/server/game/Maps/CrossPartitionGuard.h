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

#ifndef CrossPartitionGuard_h__
#define CrossPartitionGuard_h__

#include "Map.h"
#include "ObjectAccessor.h"
#include <concepts>
#include <utility>

// Map Partitioning cross-partition guard-and-defer helper (ARGUSCORE_FIXES.md, Stage 10
// code-review deep-dive follow-up) - the "check IsCrossPartition, capture GUIDs, AddFarSpellCallback,
// re-resolve, check IsInWorld, ResolveCrossPartitionPair, replay with bypassPartitionGuard=true"
// shape is hand-copied roughly 15-20 times across ThreatManager.cpp/CombatManager.cpp/Unit.cpp/
// KillRewarder.cpp/Spell.cpp, flagged as duplication risk by three separate independent review
// passes - one hand-copied instance (Spell.cpp's original ForwardThreatForAssistingMe/
// ProcSkillsAndAuras call-site guards, since fixed) got a real detail wrong
// (`m_caster->ToUnit()` returning null for a GameObject/trap caster, silently disabling the guard
// for exactly the case it was meant to cover).
//
// Deliberately a free function template, NOT a Map member - Map.h only forward-declares
// WorldObject/Unit/etc. to keep its own compile-time dependency footprint small (several existing
// comments in that file protect this), and this helper genuinely needs full definitions
// (ObjectAccessor::GetWorldObject, ->GetGUID(), ->IsInWorld()) to do its job. Living in its own
// header, included only by the .cpp files that actually use it, keeps Map.h itself untouched.
//
// NOT retrofitted onto the ~15-20 existing, already independently-reviewed call sites - that is a
// broad refactor of stable, working code, a materially different (and larger) undertaking than
// adding new shared infrastructure, and deliberately left as a separate, dedicated task rather
// than being folded into this one. New guards should prefer this helper over hand-copying the
// pattern; a couple of this session's own call sites were migrated to it as a working
// demonstration (grep `GuardAndDeferCrossPartitionPair` for the current list).
namespace Trinity::MapPartitioning
{
    // Returns true if the call was deferred (the caller should stop/return now, exactly like every
    // hand-written guard's own `return`/`return true`/`return false` after enqueuing); false if it
    // is safe to proceed synchronously right now (the caller's own logic continues unaffected).
    //
    // Only ever checks/defers when `bypassPartitionGuard` is false - the caller's own guarded
    // function MUST accept and thread through a bypassPartitionGuard parameter itself (the same
    // shape as every existing guard in this pattern - see e.g. Unit::SetMinion/SetCharm,
    // CombatManager::SetInCombatWith), so that the deferred replay below (which always passes
    // bypassPartitionGuard=true through `onReady`'s own caller) can never re-check and re-defer
    // into an infinite AddFarSpellCallback loop for a pair Map::ResolveCrossPartitionPair can't
    // actually unify (both sides non-transferable, e.g. two Players).
    //
    // `onReady(a, b)` is called at the serial barrier with the freshly re-resolved pair, both confirmed
    // in-world. Both parameters are WorldObject* (ObjectAccessor::GetWorldObject is the one lookup that
    // covers every GUID high-type generically); callers needing a more specific type call
    // ->ToUnit()/->ToCreature()/etc. themselves inside `onReady`.
    //
    // MP-061: the pair is pinned to one partition (Map::ResolveCrossPartitionPair) before `onReady` only when
    // the caller passes CrossPartitionPin::Yes. Ask for it only when the operation creates a lasting link
    // between the two; a teardown or one-off call must not re-home an object as its relationship ends.
    //
    // MP-062: if either side has left the world by the time of the replay, `onReady` is NOT called and the
    // operation is dropped. That is only acceptable for operations that add state. An operation that clears
    // a link between the two (raw pointers, GUID fields) must use the overload taking `onDropped(a, b)` and
    // clean up the surviving side there; each pointer is null when that side is gone or no longer in world.
    //
    // `onReady`/`onDropped` must be copyable (they are stored inside a std::function via AddFarSpellCallback)
    // - in practice this means capturing only value types/GUIDs, never raw live pointers.
    enum class CrossPartitionPin : bool
    {
        No,
        Yes
    };

    template <typename Callback, typename DroppedCallback>
        requires std::invocable<DroppedCallback&, WorldObject*, WorldObject*>
    bool GuardAndDeferCrossPartitionPair(Map* map, WorldObject* a, WorldObject* b, bool bypassPartitionGuard, Callback&& onReady,
        DroppedCallback&& onDropped, CrossPartitionPin pin = CrossPartitionPin::No)
    {
        // Each side is checked against the executing thread, not against the other side: the caller may be a
        // third party running on a thread that owns neither.
        if (bypassPartitionGuard || (!map->IsUnsafeForCurrentThreadToTouch(a) && !map->IsUnsafeForCurrentThreadToTouch(b)))
            return false;

        ObjectGuid aGuid = a->GetGUID();
        ObjectGuid bGuid = b->GetGUID();
        map->AddFarSpellCallback([aGuid, bGuid, pin, onReady = std::forward<Callback>(onReady),
            onDropped = std::forward<DroppedCallback>(onDropped)](Map* map) mutable
        {
            WorldObject* a = ObjectAccessor::GetWorldObject(map, aGuid);
            if (a && !a->IsInWorld())
                a = nullptr;

            WorldObject* b = ObjectAccessor::GetWorldObject(map, bGuid);
            if (b && !b->IsInWorld())
                b = nullptr;

            if (!a || !b)
            {
                onDropped(a, b);
                return;
            }

            if (pin == CrossPartitionPin::Yes)
                map->ResolveCrossPartitionPair(a, b);
            onReady(a, b);
        });
        return true;
    }

    template <typename Callback>
    bool GuardAndDeferCrossPartitionPair(Map* map, WorldObject* a, WorldObject* b, bool bypassPartitionGuard, Callback&& onReady,
        CrossPartitionPin pin = CrossPartitionPin::No)
    {
        return GuardAndDeferCrossPartitionPair(map, a, b, bypassPartitionGuard, std::forward<Callback>(onReady),
            [](WorldObject*, WorldObject*) { }, pin);
    }
}

#endif // CrossPartitionGuard_h__
