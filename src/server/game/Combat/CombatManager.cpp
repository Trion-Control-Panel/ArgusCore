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

#include "CombatManager.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "Map.h"
#include "MapUtils.h"
#include "ObjectAccessor.h"
#include "Player.h"

/*static*/ bool CombatManager::CanBeginCombat(Unit const* a, Unit const* b)
{
    // Checks combat validity before initial reference creation.
    // For the combat to be valid...
    // ...the two units need to be different
    if (a == b)
        return false;
    // ...the two units need to be in the world
    if (!a->IsInWorld() || !b->IsInWorld())
        return false;
    // ...the two units need to both be alive
    if (!a->IsAlive() || !b->IsAlive())
        return false;
    // ...the two units need to be on the same map
    if (a->GetMap() != b->GetMap())
        return false;
    // ...the two units need to be in the same phase
    if (!WorldObject::InSamePhase(a, b))
        return false;
    if (a->HasUnitState(UNIT_STATE_EVADE) || b->HasUnitState(UNIT_STATE_EVADE))
        return false;
    if (a->HasUnitState(UNIT_STATE_IN_FLIGHT) || b->HasUnitState(UNIT_STATE_IN_FLIGHT))
        return false;
    // ... both units must be allowed to enter combat
    if (a->IsCombatDisallowed() || b->IsCombatDisallowed())
        return false;
    if (a->IsFriendlyTo(b) || b->IsFriendlyTo(a))
        return false;
    Player const* playerA = a->GetCharmerOrOwnerPlayerOrPlayerItself();
    Player const* playerB = b->GetCharmerOrOwnerPlayerOrPlayerItself();
    // ...neither of the two units must be (owned by) a player with .gm on
    if ((playerA && playerA->IsGameMaster()) || (playerB && playerB->IsGameMaster()))
        return false;
    return true;
}

void CombatReference::EndCombat(bool bypassPartitionGuard /*= false*/)
{
    // Cross-partition guard (Stage 5b, ARGUSCORE_FIXES.md) - the real combat-end funnel point:
    // touches BOTH units' ThreatManager (ClearThreat) and CombatManager (PurgeReference) state,
    // both units' AI (JustExitedCombat), and deletes `this`. Matches
    // CombatManager::SetInCombatWith's own pre-existing guard (Piece 2, predates this session) as
    // closely as possible - same IsCrossPartition/AddFarSpellCallback/bypassPartitionGuard shape -
    // plus the CurrentFanOutShardForThisMap() gate Stage 5a's review found necessary (see
    // Unit::SetMinion's own comment, Unit.cpp, for the full reasoning: bare IsCrossPartition
    // can't tell "on a live fan-out worker thread" from "in the serial teardown phase", and a
    // defer taken in the latter can never be drained before something gets deleted). EndCombat is
    // very plausibly reachable from unit-death teardown (EndAllPvECombat/EndAllPvPCombat via
    // Unit::JustDied-family cleanup), so this gate is not optional defense-in-depth here the way
    // it was for some Stage 5a periodic-tick guards - it is load-bearing.
    //
    // Does NOT capture the raw `this` pointer for replay, unlike most of this pattern's other
    // uses: EndCombat's own `delete this` at the bottom is the ONLY deletion path for a
    // CombatReference anywhere in this subsystem (verified - no other `delete` site exists), so
    // `this` can't be freed out from under a naive capture by anything OTHER than another
    // EndCombat call - but nothing prevents a DIFFERENT caller from ending this exact same
    // logical combat relationship (a second, independent EndCombat() call on this reference,
    // e.g. from EndAllPvECombat racing this deferred one) before this replay runs. Capturing GUIDs
    // and re-resolving the CURRENT reference between the two units via
    // GetPvECombatRefs()/GetPvPCombatRefs() at replay time - rather than trusting a stale `this` -
    // makes that race a safe no-op (nothing left to end) instead of a second delete on a pointer
    // that may already be dangling.
    //
    // The replay looks the reference up on first's side and falls back to second's. Since MP-008 no caller
    // pre-erases one side before a deferring EndCombat, so the fallback is only a safety net.
    // CORRECTED in a full-branch code-review deep-dive (ARGUSCORE_FIXES.md) - the check below used
    // to be IsCrossPartition(first, second) (the SAME "wrong anchor" bug class
    // Map::IsUnsafeForCurrentThreadToTouch's own doc comment, Map.h, was built to close for
    // ForwardThreatForAssistingMe/ProcSkillsAndAuras). That answers "are these two mutually
    // cross-partition from EACH OTHER", not "is it safe for the thread ACTUALLY executing this
    // code right now to touch either one" - EndCombat is routinely called by a THIRD PARTY
    // reaching into `first`/`second` from its own thread (confirmed reachable:
    // Spell::EffectSanctuary's `unitTarget->CombatStop(...)`, called from the CASTER's thread on
    // a `unitTarget` whose combat partners could both agree with each other while both disagreeing
    // with the caster's own shard). Fixed by checking IsUnsafeForCurrentThreadToTouch on EACH side
    // independently instead - no anchor object needed, so it doesn't matter whether the real
    // reaching-in caller is `first`, `second`, or a stranger like `unitTarget` above.
    if (!bypassPartitionGuard)
    {
        if (Map* map = first->GetMap(); map->IsUnsafeForCurrentThreadToTouch(first) || map->IsUnsafeForCurrentThreadToTouch(second))
        {
            ObjectGuid firstGuid = first->GetGUID();
            ObjectGuid secondGuid = second->GetGUID();
            bool isPvP = _isPvP;
            map->AddFarSpellCallback([firstGuid, secondGuid, isPvP](Map* map)
            {
                Unit* first = ObjectAccessor::GetUnit(map, firstGuid);
                if (!first || !first->IsInWorld())
                    return;

                Unit* second = ObjectAccessor::GetUnit(map, secondGuid);
                if (!second || !second->IsInWorld())
                    return;

                map->ResolveCrossPartitionPair(first, second);

                CombatReference* currentRef = isPvP
                    ? static_cast<CombatReference*>(Trinity::Containers::MapGetValuePtr(first->GetCombatManager().GetPvPCombatRefs(), secondGuid))
                    : Trinity::Containers::MapGetValuePtr(first->GetCombatManager().GetPvECombatRefs(), secondGuid);

                if (!currentRef)
                {
                    currentRef = isPvP
                        ? static_cast<CombatReference*>(Trinity::Containers::MapGetValuePtr(second->GetCombatManager().GetPvPCombatRefs(), firstGuid))
                        : Trinity::Containers::MapGetValuePtr(second->GetCombatManager().GetPvECombatRefs(), firstGuid);
                }

                if (currentRef)
                    currentRef->EndCombat(/*bypassPartitionGuard=*/true);
            });
            return;
        }
    }

    // sequencing matters here - AI might do nasty stuff, so make sure refs are in a consistent state before you hand off!

    // first, get rid of any threat that still exists...
    // (bypass: both sides were proven safe above, the threat half must not defer on its own)
    first->GetThreatManager().ClearThreat(second, /*bypassPartitionGuard=*/true);
    second->GetThreatManager().ClearThreat(first, /*bypassPartitionGuard=*/true);

    // ...then, remove the references from both managers...
    first->GetCombatManager().PurgeReference(second->GetGUID(), _isPvP);
    second->GetCombatManager().PurgeReference(first->GetGUID(), _isPvP);

    // ...update the combat state, which will potentially remove IN_COMBAT...
    bool const needFirstAI = first->GetCombatManager().UpdateOwnerCombatState();
    bool const needSecondAI = second->GetCombatManager().UpdateOwnerCombatState();

    // ...and if that happened, also notify the AI of it...
    if (needFirstAI)
        if (UnitAI* firstAI = first->GetAI())
            firstAI->JustExitedCombat();
    if (needSecondAI)
        if (UnitAI* secondAI = second->GetAI())
            secondAI->JustExitedCombat();

    // ...and finally clean up the reference object
    delete this;
}

// NOW GUARDED at the call site (code-review deep-dive fix, ARGUSCORE_FIXES.md) - was previously
// deliberately left unguarded (Phase 5, §B) as "the hot re-engage fast path," reached via
// CombatManager::SetInCombatWith's own early-return for an ALREADY-existing reference, before
// Piece 2's guard was ever reached. Writes `_suppressFirst`/`_suppressSecond` on this shared
// reference and calls UpdateOwnerCombatState() on BOTH `first` and `second`, so it needs first/
// second to genuinely be co-scheduled this tick to be safe without its own synchronization.
//
// History: a Stage 7 recheck corrected an earlier (wrong) justification pointing at
// Map::ClassifyForFanOut's ShardOf-vs-live-position bookkeeping check, replacing it with a
// geometric argument (two parallel-ticked interior-classified units are never closer than
// roughly 2x the classification probe width) - real, but explicitly caveated as "SHRINKS as
// [Visibility.Distance.Continents] is raised... not a proven-safe invariant," and left unguarded
// pending a deliberate choice between guarding the hot path or proving a tighter config ceiling.
// Resolved by guarding: SetInCombatWith's "already in combat, refresh" fast path now checks
// IsCrossPartition(_owner, who) before ever reaching RefreshTimer()/Refresh() (see its own
// comment), reusing the same bypassPartitionGuard mechanism Piece 2 already established rather
// than relying on the geometric margin holding at every possible config value.
void CombatReference::Refresh()
{
    bool needFirstAI = false, needSecondAI = false;
    if (_suppressFirst)
    {
        _suppressFirst = false;
        needFirstAI = first->GetCombatManager().UpdateOwnerCombatState();
    }
    if (_suppressSecond)
    {
        _suppressSecond = false;
        needSecondAI = second->GetCombatManager().UpdateOwnerCombatState();
    }

    if (needFirstAI)
        CombatManager::NotifyAICombat(first, second);
    if (needSecondAI)
        CombatManager::NotifyAICombat(second, first);
}

void CombatReference::SuppressFor(Unit* who)
{
    Suppress(who);
    if (who->GetCombatManager().UpdateOwnerCombatState())
        if (UnitAI* ai = who->GetAI())
            ai->JustExitedCombat();
}

bool PvPCombatReference::Update(uint32 tdiff)
{
    if (_combatTimer <= tdiff)
        return false;
    _combatTimer -= tdiff;
    return true;
}

void PvPCombatReference::RefreshTimer()
{
    _combatTimer = PVP_COMBAT_TIMEOUT;
}

CombatManager::CombatManager(Unit* owner) : _owner(owner)
{
}

CombatManager::~CombatManager()
{
    ASSERT(_pveRefs.empty(), "CombatManager::~CombatManager - %s: we still have %zu PvE combat references, one of them is with %s", _owner->GetGUID().ToString().c_str(), _pveRefs.size(), _pveRefs.begin()->first.ToString().c_str());
    ASSERT(_pvpRefs.empty(), "CombatManager::~CombatManager - %s: we still have %zu PvP combat references, one of them is with %s", _owner->GetGUID().ToString().c_str(), _pvpRefs.size(), _pvpRefs.begin()->first.ToString().c_str());
}

// MP-008: true when ref->EndCombat() would defer to the serial barrier. Callers that pre-erase their own
// map entry must not do so in that case, or the reference stays registered on the partner's side only.
static bool WouldDeferEndCombat(CombatReference const* ref)
{
    Map* map = ref->first->GetMap();
    return map->IsUnsafeForCurrentThreadToTouch(ref->first) || map->IsUnsafeForCurrentThreadToTouch(ref->second);
}

void CombatManager::Update(uint32 tdiff)
{
    auto it = _pvpRefs.begin(), end = _pvpRefs.end();
    while (it != end)
    {
        PvPCombatReference* const ref = it->second;
        if (ref->first == _owner && !ref->Update(tdiff)) // only update if we're the first unit involved (otherwise double decrement)
        {
            if (WouldDeferEndCombat(ref))
            {
                // MP-008: keep the ref registered on both sides and end it at the barrier, but only if
                // no refresh (queued earlier or run serially since) restarted the timer in the meantime
                ref->_combatTimer = 0;
                ObjectGuid firstGuid = ref->first->GetGUID();
                ObjectGuid secondGuid = ref->second->GetGUID();
                _owner->GetMap()->AddFarSpellCallback([firstGuid, secondGuid](Map* map)
                {
                    Unit* first = ObjectAccessor::GetUnit(map, firstGuid);
                    if (!first || !first->IsInWorld())
                        return;

                    PvPCombatReference* currentRef = Trinity::Containers::MapGetValuePtr(first->GetCombatManager()._pvpRefs, secondGuid);
                    if (currentRef && currentRef->first == first && currentRef->_combatTimer == 0)
                        currentRef->EndCombat(/*bypassPartitionGuard=*/true);
                });
                ++it;
                continue;
            }

            it = _pvpRefs.erase(it), end = _pvpRefs.end(); // remove it from our refs first to prevent invalidation
            ref->EndCombat(); // this will remove it from the other side
        }
        else
            ++it;
    }
}

bool CombatManager::HasPvECombat() const
{
    for (auto const& [guid, ref] : _pveRefs)
        if (!ref->IsSuppressedFor(_owner))
            return true;
    return false;
}

bool CombatManager::HasPvECombatWithPlayers() const
{
    for (std::pair<ObjectGuid const, CombatReference*> const& reference : _pveRefs)
        if (!reference.second->IsSuppressedFor(_owner) && reference.second->GetOther(_owner)->GetTypeId() == TYPEID_PLAYER)
            return true;

    return false;
}

bool CombatManager::HasPvPCombat() const
{
    for (auto const& pair : _pvpRefs)
        if (!pair.second->IsSuppressedFor(_owner))
            return true;
    return false;
}

Unit* CombatManager::GetAnyTarget() const
{
    for (auto const& pair : _pveRefs)
        if (!pair.second->IsSuppressedFor(_owner))
            return pair.second->GetOther(_owner);
    for (auto const& pair : _pvpRefs)
        if (!pair.second->IsSuppressedFor(_owner))
            return pair.second->GetOther(_owner);
    return nullptr;
}

bool CombatManager::SetInCombatWith(Unit* who, bool addSecondUnitSuppressed, bool bypassPartitionGuard)
{
    // Cross-partition guard: creating a reference, RefreshTimer and Refresh all write state shared by
    // both units (ref maps, the reference itself, UpdateOwnerCombatState on both sides), so when either
    // side is unsafe for the executing thread the whole call is replayed at the serial barrier.
    // The return value still has to be "IsInCombatWith right now":
    //  - MP-024: an unsafe side's ref maps are never read here. References are registered on both units
    //    (and MP-008 keeps it that way across deferred EndCombat), so the safe side's maps give the answer.
    //  - when both sides are unsafe (third-party caller) nothing may be read: report false, the replay decides.
    // The replay passes bypassPartitionGuard=true so it can never re-defer.
    if (!bypassPartitionGuard)
    {
        Map* map = _owner->GetMap();
        bool const ownerUnsafe = map->IsUnsafeForCurrentThreadToTouch(_owner);
        bool const whoUnsafe = map->IsUnsafeForCurrentThreadToTouch(who);
        if (ownerUnsafe || whoUnsafe)
        {
            bool existing = false;
            if (!ownerUnsafe)
                existing = IsInCombatWith(who->GetGUID());
            else if (!whoUnsafe)
                existing = who->GetCombatManager().IsInCombatWith(_owner->GetGUID());

            // no reference yet: nothing to defer if combat cannot begin at all (flag reads only, known deferred item)
            if (!existing && !(ownerUnsafe && whoUnsafe) && !CombatManager::CanBeginCombat(_owner, who))
                return false;

            ObjectGuid ownerGuid = _owner->GetGUID();
            ObjectGuid whoGuid = who->GetGUID();
            map->AddFarSpellCallback([ownerGuid, whoGuid, addSecondUnitSuppressed](Map* map)
            {
                Unit* owner = ObjectAccessor::GetUnit(map, ownerGuid);
                if (!owner || !owner->IsInWorld())
                    return;

                Unit* who = ObjectAccessor::GetUnit(map, whoGuid);
                if (!who || !who->IsInWorld())
                    return;

                map->ResolveCrossPartitionPair(owner, who);
                owner->GetCombatManager().SetInCombatWith(who, addSecondUnitSuppressed, /*bypassPartitionGuard=*/true);
            });
            // true only for an already existing reference; a new one does not exist before the replay
            return existing;
        }
    }

    // Are we already in combat? If yes, refresh pvp combat
    if (PvPCombatReference* existingPvpRef = Trinity::Containers::MapGetValuePtr(_pvpRefs, who->GetGUID()))
    {
        existingPvpRef->RefreshTimer();
        existingPvpRef->Refresh();
        return true;
    }
    if (CombatReference* existingPveRef = Trinity::Containers::MapGetValuePtr(_pveRefs, who->GetGUID()))
    {
        existingPveRef->Refresh();
        return true;
    }

    // Otherwise, check validity...
    if (!CombatManager::CanBeginCombat(_owner, who))
        return false;

    // ...then create new reference
    CombatReference* ref;
    if (_owner->IsControlledByPlayer() && who->IsControlledByPlayer())
        ref = new PvPCombatReference(_owner, who);
    else
        ref = new CombatReference(_owner, who);

    if (addSecondUnitSuppressed)
        ref->Suppress(who);

    // ...and insert it into both managers
    PutReference(who->GetGUID(), ref);
    who->GetCombatManager().PutReference(_owner->GetGUID(), ref);

    // now, sequencing is important - first we update the combat state, which will set both units in combat and do non-AI combat start stuff
    bool const needSelfAI  = UpdateOwnerCombatState();
    bool const needOtherAI = who->GetCombatManager().UpdateOwnerCombatState();

    // then, we finally notify the AI (if necessary) and let it safely do whatever it feels like
    if (needSelfAI)
        NotifyAICombat(_owner, who);
    if (needOtherAI)
        NotifyAICombat(who, _owner);
    return IsInCombatWith(who);
}

bool CombatManager::IsInCombatWith(ObjectGuid const& guid) const
{
    return (_pveRefs.find(guid) != _pveRefs.end()) || (_pvpRefs.find(guid) != _pvpRefs.end());
}

bool CombatManager::IsInCombatWith(Unit const* who) const
{
    return IsInCombatWith(who->GetGUID());
}

void CombatManager::InheritCombatStatesFrom(Unit const* who, bool bypassPartitionGuard /*= false*/)
{
    // MP-063: this walks who's ref maps and dereferences its references, so both units must be safe
    // for the executing thread; otherwise replay the whole call at the serial barrier.
    if (!bypassPartitionGuard)
    {
        if (Map* map = _owner->GetMap(); map->IsUnsafeForCurrentThreadToTouch(_owner) || map->IsUnsafeForCurrentThreadToTouch(who))
        {
            ObjectGuid ownerGuid = _owner->GetGUID();
            ObjectGuid whoGuid = who->GetGUID();
            map->AddFarSpellCallback([ownerGuid, whoGuid](Map* map)
            {
                Unit* owner = ObjectAccessor::GetUnit(map, ownerGuid);
                if (!owner || !owner->IsInWorld())
                    return;

                Unit* who = ObjectAccessor::GetUnit(map, whoGuid);
                if (!who || !who->IsInWorld())
                    return;

                owner->GetCombatManager().InheritCombatStatesFrom(who, /*bypassPartitionGuard=*/true);
            });
            return;
        }
    }

    CombatManager const& mgr = who->GetCombatManager();
    for (auto& ref : mgr._pveRefs)
    {
        if (!IsInCombatWith(ref.first))
        {
            Unit* target = ref.second->GetOther(who);
            if ((_owner->IsImmuneToPC() && target->HasUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED)) ||
                (_owner->IsImmuneToNPC() && !target->HasUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED)))
                continue;
            SetInCombatWith(target);
        }
    }
    for (auto& ref : mgr._pvpRefs)
    {
        Unit* target = ref.second->GetOther(who);
        if ((_owner->IsImmuneToPC() && target->HasUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED)) ||
            (_owner->IsImmuneToNPC() && !target->HasUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED)))
            continue;
        SetInCombatWith(target);
    }
}

void CombatManager::EndCombatBeyondRange(float range, bool includingPvP)
{
    auto it = _pveRefs.begin(), end = _pveRefs.end();
    while (it != end)
    {
        CombatReference* const ref = it->second;
        if (!ref->first->IsWithinDistInMap(ref->second, range))
        {
            if (WouldDeferEndCombat(ref))
            {
                ref->EndCombat(); // MP-008: defers and touches nothing, the ref stays registered on both sides
                ++it;
                continue;
            }

            it = _pveRefs.erase(it), end = _pveRefs.end(); // erase manually here to avoid iterator invalidation
            ref->EndCombat();
        }
        else
            ++it;
    }

    if (!includingPvP)
        return;

    auto it2 = _pvpRefs.begin(), end2 = _pvpRefs.end();
    while (it2 != end2)
    {
        CombatReference* const ref = it2->second;
        if (!ref->first->IsWithinDistInMap(ref->second, range))
        {
            if (WouldDeferEndCombat(ref))
            {
                ref->EndCombat(); // MP-008: defers and touches nothing, the ref stays registered on both sides
                ++it2;
                continue;
            }

            it2 = _pvpRefs.erase(it2), end2 = _pvpRefs.end(); // erase manually here to avoid iterator invalidation
            ref->EndCombat();
        }
        else
            ++it2;
    }
}

// Cross-partition guard (code-review deep-dive, round 6, ARGUSCORE_FIXES.md) - factored out
// because SuppressPvPCombat/EndAllPvECombat/RevalidateCombat/EndAllPvPCombat all read `_owner`'s
// own _pvpRefs/_pveRefs containers (and, for EndAllPvECombat, transitively `_owner`'s ThreatManager
// containers via RemoveMeFromThreatLists/ClearAllThreat) directly, before any of their own
// per-entry funnel points (CombatReference::EndCombat, ThreatReference::UnregisterAndFree) get a
// chance to guard anything. All four are reachable on a foreign unit from a third party's own
// thread: Unit::CombatStop (itself now guarded at its own entry, but that only protects CombatStop's
// own m_attackers access - EndAllPvECombat/EndAllPvPCombat/SuppressPvPCombat are also reachable
// directly via Unit::SetImmuneToAll's `m_combatManager.EndAllCombat()`, itself called as
// `target->SetImmuneToAll(true)` from spell scripts (spell_generic.cpp, SpellEffects.cpp) running on
// the caster's own thread against a cross-partition `target`), and RevalidateCombat via
// Unit::RemoveCharmedBy. Guarding each of these four at their own true entry, rather than chasing
// every caller individually, protects all of them uniformly - a plain UnitFilter* function pointer
// (stateless, globally stable) is trivially safe to capture by value across the defer.
template <typename Func>
static bool GuardCombatManagerContainerAccess(Unit* owner, bool bypassPartitionGuard, Func&& deferredCall)
{
    if (bypassPartitionGuard)
        return false;
    Map* map = owner->GetMap();
    if (!map->IsUnsafeForCurrentThreadToTouch(owner))
        return false;
    ObjectGuid ownerGuid = owner->GetGUID();
    map->AddFarSpellCallback([ownerGuid, deferredCall = std::forward<Func>(deferredCall)](Map* map)
    {
        Unit* owner = ObjectAccessor::GetUnit(map, ownerGuid);
        if (!owner || !owner->IsInWorld())
            return;
        deferredCall(owner);
    });
    return true;
}

void CombatManager::SuppressPvPCombat(UnitFilter* unitFilter /*= nullptr*/, bool bypassPartitionGuard /*= false*/)
{
    if (GuardCombatManagerContainerAccess(_owner, bypassPartitionGuard, [unitFilter](Unit* owner)
        {
            owner->GetCombatManager().SuppressPvPCombat(unitFilter, /*bypassPartitionGuard=*/true);
        }))
        return;

    for (auto const& [guid, combatRef] : _pvpRefs)
        if (!unitFilter || unitFilter(combatRef->GetOther(_owner)))
            combatRef->Suppress(_owner);

    if (UpdateOwnerCombatState())
        if (UnitAI* ownerAI = _owner->GetAI())
            ownerAI->JustExitedCombat();
}

void CombatManager::EndAllPvECombat(UnitFilter* unitFilter /*= nullptr*/, bool bypassPartitionGuard /*= false*/)
{
    if (GuardCombatManagerContainerAccess(_owner, bypassPartitionGuard, [unitFilter](Unit* owner)
        {
            owner->GetCombatManager().EndAllPvECombat(unitFilter, /*bypassPartitionGuard=*/true);
        }))
        return;

    // cannot have threat without combat
    _owner->GetThreatManager().RemoveMeFromThreatLists(unitFilter);
    _owner->GetThreatManager().ClearAllThreat(/*bypassPartitionGuard=*/true); // _owner proven safe above

    std::vector<CombatReference*> combatReferencesToRemove;
    combatReferencesToRemove.reserve(_pveRefs.size());
    for (auto const& [guid, combatRef] : _pveRefs)
        if (!unitFilter || unitFilter(combatRef->GetOther(_owner)))
            combatReferencesToRemove.push_back(combatRef);

    for (CombatReference* combatRef : combatReferencesToRemove)
        combatRef->EndCombat();
}

void CombatManager::RevalidateCombat(bool bypassPartitionGuard /*= false*/)
{
    if (GuardCombatManagerContainerAccess(_owner, bypassPartitionGuard, [](Unit* owner)
        {
            owner->GetCombatManager().RevalidateCombat(/*bypassPartitionGuard=*/true);
        }))
        return;

    auto it = _pveRefs.begin(), end = _pveRefs.end();
    while (it != end)
    {
        CombatReference* const ref = it->second;
        if (!CanBeginCombat(_owner, ref->GetOther(_owner)))
        {
            if (WouldDeferEndCombat(ref))
            {
                ref->EndCombat(); // MP-008: defers and touches nothing, the ref stays registered on both sides
                ++it;
                continue;
            }

            it = _pveRefs.erase(it), end = _pveRefs.end(); // erase manually here to avoid iterator invalidation
            ref->EndCombat();
        }
        else
            ++it;
    }

    auto it2 = _pvpRefs.begin(), end2 = _pvpRefs.end();
    while (it2 != end2)
    {
        CombatReference* const ref = it2->second;
        if (!CanBeginCombat(_owner, ref->GetOther(_owner)))
        {
            if (WouldDeferEndCombat(ref))
            {
                ref->EndCombat(); // MP-008: defers and touches nothing, the ref stays registered on both sides
                ++it2;
                continue;
            }

            it2 = _pvpRefs.erase(it2), end2 = _pvpRefs.end(); // erase manually here to avoid iterator invalidation
            ref->EndCombat();
        }
        else
            ++it2;
    }
}

void CombatManager::EndAllPvPCombat(UnitFilter* unitFilter /*= nullptr*/, bool bypassPartitionGuard /*= false*/)
{
    if (GuardCombatManagerContainerAccess(_owner, bypassPartitionGuard, [unitFilter](Unit* owner)
        {
            owner->GetCombatManager().EndAllPvPCombat(unitFilter, /*bypassPartitionGuard=*/true);
        }))
        return;

    std::vector<CombatReference*> combatReferencesToRemove;
    combatReferencesToRemove.reserve(_pvpRefs.size());
    for (auto const& [guid, combatRef] : _pvpRefs)
        if (!unitFilter || unitFilter(combatRef->GetOther(_owner)))
            combatReferencesToRemove.push_back(combatRef);

    for (CombatReference* combatRef : combatReferencesToRemove)
        combatRef->EndCombat();
}

/*static*/ void CombatManager::NotifyAICombat(Unit* me, Unit* other)
{
    if (UnitAI* ai = me->GetAI())
        ai->JustEnteredCombat(other);
}

void CombatManager::PutReference(ObjectGuid const& guid, CombatReference* ref)
{
    if (ref->_isPvP)
    {
        auto& inMap = _pvpRefs[guid];
        ASSERT(!inMap, "Duplicate combat state at %p being inserted for %s vs %s - memory leak!", ref, _owner->GetGUID().ToString().c_str(), guid.ToString().c_str());
        inMap = static_cast<PvPCombatReference*>(ref);
    }
    else
    {
        auto& inMap = _pveRefs[guid];
        ASSERT(!inMap, "Duplicate combat state at %p being inserted for %s vs %s - memory leak!", ref, _owner->GetGUID().ToString().c_str(), guid.ToString().c_str());
        inMap = ref;
    }
}

void CombatManager::PurgeReference(ObjectGuid const& guid, bool pvp)
{
    if (pvp)
        _pvpRefs.erase(guid);
    else
        _pveRefs.erase(guid);
}

bool CombatManager::UpdateOwnerCombatState() const
{
    bool const combatState = HasCombat();
    if (combatState == _owner->IsInCombat())
        return false;

    if (combatState)
    {
        _owner->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
        _owner->AtEnterCombat();
        if (_owner->GetTypeId() != TYPEID_UNIT)
            _owner->AtEngage(GetAnyTarget());
    }
    else
    {
        _owner->RemoveUnitFlag(UNIT_FLAG_IN_COMBAT);
        _owner->AtExitCombat();
        if (_owner->GetTypeId() != TYPEID_UNIT)
            _owner->AtDisengage();
    }

    if (Unit* master = _owner->GetCharmerOrOwner())
    {
        // MP-025: the master can tick in another shard; its flag recompute is idempotent, so run it at the barrier
        if (Map* map = _owner->FindMap(); map && map->IsUnsafeForCurrentThreadToTouch(master))
        {
            ObjectGuid masterGuid = master->GetGUID();
            map->AddFarSpellCallback([masterGuid](Map* map)
            {
                Unit* master = ObjectAccessor::GetUnit(map, masterGuid);
                if (master && master->IsInWorld())
                    master->UpdatePetCombatState();
            });
        }
        else
            master->UpdatePetCombatState();
    }

    return true;
}
