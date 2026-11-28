/*
 * This file is part of the ArgusCore Project. See AUTHORS file for Copyright information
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

#ifndef TRINITY_PARTITIONTESTFIXTURE_H
#define TRINITY_PARTITIONTESTFIXTURE_H

// Shared fixture for Map Partitioning tests: a REAL Map (no database, no client data) that is
// partitioned, plus a fake world object that can be put on it. See PartitionFixtureSmoke.cpp
// for working usage of everything declared here.
//
// QUICK START
//
//     PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");   // minPopulation 0, halo 400
//     TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);   // active, deep inside shard 0
//     TestWorldObject* b = fixture.AddObject(fixture.PointNearBoundary(1, 50.0f), true);   // boundary object
//     a->SetUpdateHook([](TestWorldObject& self, uint32 /*diff*/) { /* runs on shard 0's worker thread */ });
//     fixture.Tick();                                                   // Map::Update + Map::DelayedUpdate
//     REQUIRE(a->GetUpdateCount() == 1);
//
// RULES (all proven by PartitionFixtureSmoke.cpp)
//
//  - Declare the PartitionTestMap FIRST in the TEST_CASE (it must be destroyed last): its
//    destructor deletes every TestWorldObject still alive and DISCARDS (does not run) pending
//    far-spell callbacks.
//  - Never use REQUIRE/CHECK inside an update hook or a callback that can run on a worker
//    thread (Catch2 v2 assertions are not thread-safe). Record into atomics, assert afterwards.
//  - Only ACTIVE objects drive updates when the map has no players. An object is updated when
//    its cell lies inside the cell area of an active object (radius = the fixture's visibility
//    range, default 100 yards; one cell is 66.67 yards). Inactive objects far from every active
//    object are never updated.
//  - Fan-out dispatch (round 10 ownership model, Map::UpdateFanOut / Map::BuildFanOutPlan): every
//    anchor (player, active object) footprints the grids of its cell-visit area widened by
//    MAX_NUMBER_OF_CELLS + 1 cells; anchors whose footprints come within 2 grids of each other
//    form one component, components are packed onto slots [0, min(GetShardCount(), 254)), and
//    each slot's anchors are visited by ONE pool task (a PartitionWorkerPool thread, or the
//    thread calling Map::Update when it helps in PartitionWorkerPool::Wait). Layout partition
//    lines play no part in it: two anchors next to each other on opposite sides of a partition
//    line share a slot. Inside an update hook, GetLastFanOutShard() is that slot.
//  - Grid ownership is only live during the parallel phase; after Map::Update returns,
//    GetFanOutGridOwner() is nullopt everywhere. Record it from a hook if a test needs it.
//  - Every object in a cell visited by a slot's anchor is updated by that slot, active or not.
//  - Do not delete a TestWorldObject yourself and do not call DestroyObject / RemoveFromMap from
//    a hook. To get rid of an object from inside a hook use the production path
//    (self.GetMap()->AddObjectToRemoveList(&self)); the map deletes it at the next
//    DelayedUpdate and IsAlive(guid) turns false.
//  - Do not put commas in TEST_CASE names (Catch2 treats a comma on the command line as a
//    separator, so such a case cannot be run by name).
//  - Map ids: use PartitionTestMap::FirstMapId .. FirstMapId + MapIdCount - 1. Only one
//    PartitionTestMap may exist at a time (it owns the MapPartitionMgr singleton configuration);
//    build as many as you like one after the other. A second, unpartitioned or differently
//    configured raw Map can be made with PartitionTestMap::EnsureMapEntry() + new Map(...), but
//    remember that the layout is frozen when the Map is constructed.

#include "GameObject.h"
#include "GridDefines.h"
#include "Map.h"
#include "MapPartitioning.h"
#include "Optional.h"
#include "Position.h"
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <string_view>
#include <thread>
#include <unordered_set>
#include <vector>

class PartitionTestMap;

// Fake world object: a GameObject without template/model/AI. Lives in the grid like any
// GameObject (so Map::Update reaches it through ObjectUpdater) and in the objects store (so
// ShardOf / ObjectAccessor / TransferObjectToPartition work on it).
// Create it only through PartitionTestMap::CreateObject / AddObject.
class TestWorldObject final : public GameObject
{
public:
    // Called from Update() on whichever thread updates the object (the slot task of the anchor
    // whose cell visit reached it during a fan-out tick, the thread calling Map::Update otherwise).
    using UpdateHook = std::function<void(TestWorldObject& self, uint32 diff)>;

    // Shard value recorded when Update() ran outside any fan-out context (serial spill pass,
    // non-fan-out tick).
    static constexpr int32 NoFanOutShard = -1;
    // Value of GetLastFanOutShard() before the first Update().
    static constexpr int32 NeverUpdated = -2;

    ~TestWorldObject();

    // Set before the tick that should use it; not synchronised with a concurrently running Update().
    void SetUpdateHook(UpdateHook hook) { _hook = std::move(hook); }

    // Number of Update() calls since creation / last ResetUpdateStats().
    uint32 GetUpdateCount() const { return _updateCount.load(); }
    // Thread that ran the most recent Update() (default-constructed id if never updated).
    std::thread::id GetLastUpdateThread() const { return _lastUpdateThread.load(); }
    // Map::CurrentFanOutShardForThisMap() as seen inside the most recent Update(), or
    // NoFanOutShard / NeverUpdated.
    int32 GetLastFanOutShard() const { return _lastFanOutShard.load(); }
    // Highest number of threads that were inside this object's Update() at the same time
    // (anything above 1 is a double-dispatch bug in the code under test).
    uint32 GetMaxConcurrentUpdates() const { return _maxConcurrentUpdates.load(); }
    void ResetUpdateStats();

    // Moves the object without any grid/cell bookkeeping (plain Position::Relocate). Use only
    // while the object is NOT in the world, or when the new position is in the same cell, or
    // when a test deliberately wants position and bookkeeping to disagree.
    void TeleportRaw(float x, float y) { Relocate(x, y, 0.0f, 0.0f); }

    void AddToWorld() override;
    void RemoveFromWorld() override;
    void Update(uint32 diff) override;
    void CleanupsBeforeDelete(bool finalCleanup = true) override;

private:
    friend class PartitionTestMap;

    TestWorldObject(PartitionTestMap* owner, ObjectGuid const& guid, float x, float y);

    PartitionTestMap* _owner;
    UpdateHook _hook;
    std::atomic<uint32> _updateCount{ 0 };
    std::atomic<std::thread::id> _lastUpdateThread{ std::thread::id() };
    std::atomic<int32> _lastFanOutShard{ NeverUpdated };
    std::atomic<uint32> _concurrentUpdates{ 0 };
    std::atomic<uint32> _maxConcurrentUpdates{ 0 };
};

// Owns one configured, partitioned, real Map plus every TestWorldObject created through it.
// Construction: seeds sMapStore, saves the sWorld visibility settings, configures
// MapPartitionMgr with "<mapId>:<layout>" (replacing whatever was configured), then constructs
// the Map. Destruction: deletes all objects, unloads and deletes the Map, clears the kill-switch
// for mapId, restores the sWorld settings and resets MapPartitionMgr to its pristine state
// (Configure(false, "", 0, 0) - its previous layouts cannot be read back, and every existing
// test configures it itself anyway). Throws std::logic_error if another PartitionTestMap exists.
class PartitionTestMap
{
public:
    // Map ids reserved for (and seeded in sMapStore by) this fixture.
    static constexpr uint32 FirstMapId = 5000;
    static constexpr uint32 MapIdCount = 64;

    // layout: "<columns>x<rows>" as in Map.Partitioning.MapIds, e.g. "2x2"; "1x1" (or an empty
    //   string, which leaves mapId un-opted-in) gives an unpartitioned map with one shard.
    // minPopulationForFanout: 0 lets Map::Update fan out with zero players.
    // haloWidth: Map.Partitioning.HaloWidth (only IsNearPartitionBoundary reads it).
    // visibilityRange: sWorld CONFIG_MAX_VISIBILITY_DISTANCE_CONTINENT for the lifetime of the
    //   fixture = grid activation radius of active objects.
    explicit PartitionTestMap(uint32 mapId = FirstMapId, std::string_view layout = "2x2", uint32 minPopulationForFanout = 0,
        float haloWidth = 400.0f, float visibilityRange = 100.0f);
    ~PartitionTestMap();

    PartitionTestMap(PartitionTestMap const&) = delete;
    PartitionTestMap& operator=(PartitionTestMap const&) = delete;

    Map& GetMap() { return *_map; }
    Map* operator->() { return _map.get(); }
    uint32 GetMapId() const { return _mapId; }
    uint32 GetShardCount() const;
    // Thread that constructed the fixture (the Catch2 main thread).
    std::thread::id GetMainThread() const { return _mainThread; }

    // ---- geometry (world coordinates; z is always 0) ----

    // Centre of the shard's grid range.
    Position ShardCenter(uint32 shard) const;
    // A point inside `shard`, exactly `distance` yards (must be > 0) away from one of the edges
    // it shares with a neighbouring shard, and centred along the other axis.
    Position PointNearBoundary(uint32 shard, float distance) const;
    // Shard owning a world position (Map::GetPartitionIndexForPosition).
    uint32 ShardAt(float x, float y) const;
    uint32 ShardAt(Position const& pos) const { return ShardAt(pos.GetPositionX(), pos.GetPositionY()); }

    // ---- objects ----

    // Creates an object bound to this map at (x, y) but does NOT add it to the world. Safe to
    // call from a worker thread (e.g. inside an update hook).
    TestWorldObject* CreateObject(float x, float y, bool active = false);
    TestWorldObject* CreateObject(Position const& pos, bool active = false) { return CreateObject(pos.GetPositionX(), pos.GetPositionY(), active); }
    // CreateObject + AddToMap. Main thread only.
    TestWorldObject* AddObject(float x, float y, bool active = false);
    TestWorldObject* AddObject(Position const& pos, bool active = false) { return AddObject(pos.GetPositionX(), pos.GetPositionY(), active); }
    // Map::AddToMap<GameObject>. Returns its result. May be called from a hook (then the map may
    // defer the insert to the DelayedUpdate barrier, exactly as in production).
    bool AddToMap(TestWorldObject* obj);
    // Takes the object out of the world and grid (Map::RemoveFromMap(obj, false)); it stays
    // alive, owned by the fixture, and can be added again with AddToMap. A no-op for an object
    // that is in no grid (never added, or its deferred add is still pending). Main thread only.
    void RemoveFromMap(TestWorldObject* obj);
    // Removes (if needed) and deletes the object right now. Main thread only.
    void DestroyObject(TestWorldObject* obj);
    // False once the object was deleted, by DestroyObject or by the map itself (e.g.
    // Map::AddObjectToRemoveList + DelayedUpdate). Keep the guid, not the pointer.
    bool IsAlive(ObjectGuid const& guid) const;
    size_t GetAliveObjectCount() const;

    // ---- ticking ----

    // Map::Update(diff) followed by Map::DelayedUpdate(diff).
    void Tick(uint32 diff = 1);
    void UpdateOnly(uint32 diff = 1) { _map->Update(diff); }
    void DelayedUpdateOnly(uint32 diff = 1) { _map->DelayedUpdate(diff); }

    // ---- static helpers ----

    // Makes sure sMapStore has entries for [FirstMapId, FirstMapId + MapIdCount) and that the
    // grid state machine is initialised. Called by the constructor; call it yourself only when
    // constructing a raw Map without a PartitionTestMap.
    static void EnsureMapEntries();
    static bool IsFixtureMapId(uint32 mapId) { return mapId >= FirstMapId && mapId < FirstMapId + MapIdCount; }

    // Drops the process-wide fan-out pool (MapPartitionMgr::ReleaseIdleWorkerPool as after a full
    // idle period). The pool outlives fixtures; call this before a test that needs to see it
    // created, or to measure the process without its threads.
    static void ReleaseSharedWorkerPool();
    // Grid (Map::Visit / BuildFanOutPlan coordinates) holding a world position.
    static GridCoord GridAt(float x, float y);
    static GridCoord GridAt(Position const& pos) { return GridAt(pos.GetPositionX(), pos.GetPositionY()); }
    // World position of the centre of a grid.
    static Position GridCenter(uint32 gridX, uint32 gridY);

private:
    friend class TestWorldObject;

    void Unregister(TestWorldObject* obj);

    uint32 _mapId;
    std::thread::id _mainThread;
    std::unique_ptr<Map> _map;

    mutable std::mutex _objectsLock;
    std::unordered_set<TestWorldObject*> _objects;
    std::unordered_set<ObjectGuid> _aliveGuids;

    // saved global state
    float _savedVisibility;
    uint32 _savedNotifyPeriod;
};

// Befriended by Map (the single production line added for these tests). Everything here is a
// thin, direct window on a private member - no logic of its own.
class MapPartitioningTestAccess
{
public:
    // RAII: for its lifetime the CALLING thread looks exactly like the PartitionWorkerPool
    // worker executing `shard`'s fan-out task of `map` (Map::FanOutShardScope). Lets a
    // single-threaded test exercise every "am I on a worker" branch: CurrentFanOutShardForThisMap,
    // IsUnsafeForCurrentThreadToTouch, the PerShardDeferredBuffer pushes in AddUpdateObject /
    // AddObjectToRemoveList / AddToActive / AddToMap deferral, CrossPartitionGuard, ...
    // Do not nest; do not call Map::Update inside one.
    class ShardScope
    {
    public:
        ShardScope(Map& map, uint32 shard) : _scope(&map, shard) { }

    private:
        Map::FanOutShardScope _scope;
    };

    static uint32 GetShardCount(Map const& map) { return map.GetShardCount(); }
    static uint32 GetPartitionIndexForPosition(Map const& map, float x, float y) { return map.GetPartitionIndexForPosition(x, y); }
    static uint32 GetPartitionIndexForGrid(Map const& map, uint32 gridX, uint32 gridY) { return map.GetPartitionIndexForGrid(gridX, gridY); }
    // The Map's frozen private copy of its layout; nullptr for a map that was not opted in.
    static MapPartitionLayout const* GetCachedLayout(Map const& map);
    static float GetCachedHaloWidth(Map const& map) { return map._cachedHaloWidth; }
    static uint32 GetCachedMinPopulationForFanout(Map const& map) { return map._cachedMinPopulationForFanout; }

    // ---- per-tick state latched by Map::Update ----

    // The kill-switch value latched at the top of the last Map::Update.
    static bool IsTickForceDisabled(Map const& map) { return map._tickForceDisabled; }
    static void SetTickForceDisabled(Map& map, bool value) { map._tickForceDisabled = value; }

    // ---- fan-out ownership (round 10) ----

    // One anchor for BuildFanOutPlan: anchors sharing a group always land in one component.
    struct PlanAnchor
    {
        WorldObject* Object;
        uint32 Group;
    };
    // Runs Map::BuildFanOutPlan exactly as Map::UpdateFanOut does (it also fills
    // GetLastFanOutTickStats' plan counters) and leaves the ownership LIVE, as during a parallel
    // phase, so ShardScope + IsUnsafeForCurrentThreadToTouch / GetFanOutGridOwner /
    // WouldDeferAddToMapAt can be examined single-threaded. Every slot is marked "still running".
    // Call EndFanOutOwnership afterwards (before the next Map::Update). Returns the per-slot anchors.
    static std::vector<std::vector<WorldObject*>> BuildFanOutPlan(Map& map, std::vector<PlanAnchor> const& anchors);
    // Same, one group per object (like active non-player objects in Map::UpdateFanOut).
    static std::vector<std::vector<WorldObject*>> BuildFanOutPlan(Map& map, std::vector<WorldObject*> const& objects);
    static void EndFanOutOwnership(Map& map) { map.EndFanOutOwnership(); }
    static bool IsFanOutOwnershipLive(Map const& map) { return map._fanOutOwnershipLive; }
    static uint32 GetFanOutEpoch(Map const& map) { return map._fanOutEpoch; }
    // Marks a slot finished (its grids become readable to every other slot) or running again.
    static void SetFanOutSlotDone(Map& map, uint32 slot, bool done) { map._fanOutSlotDone[slot].store(done); }
    static bool IsCurrentWorkerAllowedToRead(Map const& map, uint32 gridX, uint32 gridY) { return map.IsCurrentWorkerAllowedToRead(gridX, gridY); }
    // Number of grids owned by `slot` in the live ownership (0 when not live).
    static uint32 CountOwnedGrids(Map const& map, uint32 slot);

    // ---- MP-083 deferred adds ----

    static size_t GetPendingDeferredAddCount(Map& map);
    static bool IsPendingDeferredAdd(Map& map, WorldObject* obj);

    // ---- deferred work ----

    // Map::DrainDeferredBuffers: merges every PerShardDeferredBuffer into its real container.
    static void DrainDeferredBuffers(Map& map) { map.DrainDeferredBuffers(); }
    // Runs ONLY the far-spell callback queue (the first step of Map::DelayedUpdate), in queue
    // order, including callbacks enqueued while draining. Returns how many ran.
    static size_t DrainFarSpellCallbacks(Map& map);
    // Deletes queued far-spell callbacks without running them. Returns how many were dropped.
    static size_t DiscardFarSpellCallbacks(Map& map);
    static void RemoveAllObjectsInRemoveList(Map& map) { map.RemoveAllObjectsInRemoveList(); }

    // ---- container peeks (main thread, or under a ShardScope with nothing else running) ----

    static bool IsInUpdateObjects(Map const& map, Object* obj) { return map._updateObjects.count(obj) != 0; }
    static size_t GetUpdateObjectsSize(Map const& map) { return map._updateObjects.size(); }
    static bool IsInRemoveList(Map const& map, WorldObject* obj) { return map.i_objectsToRemove.count(obj) != 0; }
    static size_t GetRemoveListSize(Map const& map) { return map.i_objectsToRemove.size(); }
    static bool IsInActiveNonPlayers(Map const& map, WorldObject* obj) { return map.m_activeNonPlayers.count(obj) != 0; }
    static size_t GetActiveNonPlayersSize(Map const& map) { return map.m_activeNonPlayers.size(); }
    // True if the object's guid has an _objectShardIndex entry (i.e. it is in the objects store).
    static bool HasObjectShardIndex(Map const& map, ObjectGuid const& guid);
    // Erases obj from the pending-remove list, the pending deferred adds and the spilled anchors
    // (used by PartitionTestMap::DestroyObject so that deleting it leaves no dangling pointer behind).
    static void ForgetObject(Map& map, WorldObject* obj);
};

#endif // TRINITY_PARTITIONTESTFIXTURE_H
