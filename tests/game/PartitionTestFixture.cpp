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

#include "PartitionTestFixture.h"
#include "DB2Stores.h"
#include "DummyData.h"
#include "GameObjectData.h"
#include "GridDefines.h"
#include "ObjectGuid.h"
#include "StringFormat.h"
#include "World.h"
#include <algorithm>
#include <stdexcept>
#include <string>

namespace
{
    std::atomic<bool> fixtureAlive{ false };
    std::atomic<uint64> nextLowGuid{ 1 };

    // Shared by every TestWorldObject. Several engine paths dereference GetGOInfo() without a
    // null check (e.g. GameObject::ToTransport in Map::RemoveAllObjectsInRemoveList).
    GameObjectTemplate const* GetTestGameObjectTemplate()
    {
        static GameObjectTemplate goTemplate;
        static bool initialized = false;
        if (!initialized)
        {
            initialized = true;
            goTemplate.entry = 1;
            goTemplate.type = GAMEOBJECT_TYPE_GENERIC;
            goTemplate.name = "PartitionTestObject";
            goTemplate.size = 1.0f;
        }

        return &goTemplate;
    }

    float GridLowEdge(uint32 grid)
    {
        return (float(grid) - float(CENTER_GRID_ID)) * SIZE_OF_GRIDS;
    }
}

// ---------------------------------------------------------------------------------------------
// TestWorldObject

TestWorldObject::TestWorldObject(PartitionTestMap* owner, ObjectGuid const& guid, float x, float y) : GameObject(), _owner(owner)
{
    _Create(guid);
    SetEntry(1);
    m_goInfo = GetTestGameObjectTemplate();
    SetMap(&owner->GetMap());
    Relocate(x, y, 0.0f, 0.0f);
    m_stationaryPosition.Relocate(x, y, 0.0f, 0.0f);
}

TestWorldObject::~TestWorldObject()
{
    _owner->Unregister(this);
}

void TestWorldObject::ResetUpdateStats()
{
    _updateCount = 0;
    _lastUpdateThread = std::thread::id();
    _lastFanOutShard = NeverUpdated;
    _maxConcurrentUpdates = 0;
}

void TestWorldObject::AddToWorld()
{
    // GameObject::AddToWorld minus everything that needs a GameObjectTemplate / model.
    if (IsInWorld())
        return;

    GetMap()->AddToObjectsStore<GameObject>(this);
    WorldObject::AddToWorld();
}

void TestWorldObject::RemoveFromWorld()
{
    // GameObject::RemoveFromWorld minus owner / model / linked trap handling.
    if (!IsInWorld())
        return;

    WorldObject::RemoveFromWorld();
    GetMap()->RemoveFromObjectsStore<GameObject>(this);
}

void TestWorldObject::Update(uint32 diff)
{
    uint32 concurrent = ++_concurrentUpdates;
    uint32 seenMax = _maxConcurrentUpdates.load();
    while (concurrent > seenMax && !_maxConcurrentUpdates.compare_exchange_weak(seenMax, concurrent))
    {
    }

    ++_updateCount;
    _lastUpdateThread = std::this_thread::get_id();
    Optional<uint32> shard = GetMap()->CurrentFanOutShardForThisMap();
    _lastFanOutShard = shard ? int32(*shard) : NoFanOutShard;

    // GameObject::Update is deliberately not called (it dereferences the GameObjectTemplate).
    if (_hook)
        _hook(*this, diff);

    --_concurrentUpdates;
}

void TestWorldObject::CleanupsBeforeDelete(bool finalCleanup)
{
    // GameObject::CleanupsBeforeDelete minus SetVignette / RemoveFromOwner.
    WorldObject::CleanupsBeforeDelete(finalCleanup);
}

// ---------------------------------------------------------------------------------------------
// PartitionTestMap

/*static*/ void PartitionTestMap::EnsureMapEntries()
{
    static bool done = false;
    if (done)
        return;
    done = true;

    GetTestGameObjectTemplate();

    // The loader object owns the MapEntry storage sMapStore's index table points into, so it
    // has to live for the rest of the process. All ids are added in one go: adding more later
    // would reallocate the storage under already constructed Maps.
    static UnitTestDataLoader::DB2<MapEntry, &MapEntry::ID> maps(sMapStore);
    {
        auto loader = maps.Loader();
        for (uint32 i = 0; i < MapIdCount; ++i)
        {
            MapEntry& entry = loader.Add();
            entry.ID = FirstMapId + i;
            entry.Directory = "";
            entry.MapName.Str.fill("");
            entry.MapDescription0.Str.fill("");
            entry.MapDescription1.Str.fill("");
            entry.PvpShortDescription.Str.fill("");
            entry.PvpLongDescription.Str.fill("");
            entry.CorpseMapID = -1;
            // -1 = no parent; a zeroed entry would make TerrainMgr::LoadTerrain chase map 0 forever
            entry.ParentMapID = -1;
            entry.CosmeticParentMapID = -1;
            entry.InstanceType = MAP_COMMON;
        }
    }

    // Map::DelayedUpdate dispatches on the per-grid state objects as soon as one grid exists.
    Map::InitStateMachine();
}

/*static*/ void PartitionTestMap::ReleaseSharedWorkerPool()
{
    // the first call clears the "used since the last call" flag, the second one runs out the idle period
    sMapPartitionMgr->ReleaseIdleWorkerPool(0);
    sMapPartitionMgr->ReleaseIdleWorkerPool(MapPartitionMgr::WORKER_POOL_IDLE_RELEASE_MS);
}

/*static*/ GridCoord PartitionTestMap::GridAt(float x, float y)
{
    CellCoord cell = Trinity::ComputeCellCoord(x, y);
    return GridCoord(cell.x_coord / MAX_NUMBER_OF_CELLS, cell.y_coord / MAX_NUMBER_OF_CELLS);
}

/*static*/ Position PartitionTestMap::GridCenter(uint32 gridX, uint32 gridY)
{
    return Position((GridLowEdge(gridX) + GridLowEdge(gridX + 1)) * 0.5f, (GridLowEdge(gridY) + GridLowEdge(gridY + 1)) * 0.5f, 0.0f, 0.0f);
}

PartitionTestMap::PartitionTestMap(uint32 mapId /*= FirstMapId*/, std::string_view layout /*= "2x2"*/, uint32 minPopulationForFanout /*= 0*/,
    float haloWidth /*= 400.0f*/, float visibilityRange /*= 100.0f*/)
    : _mapId(mapId), _mainThread(std::this_thread::get_id()),
    _savedVisibility(sWorld->getFloatConfig(CONFIG_MAX_VISIBILITY_DISTANCE_CONTINENT)),
    _savedNotifyPeriod(sWorld->getIntConfig(CONFIG_VISIBILITY_NOTIFY_PERIOD_CONTINENT))
{
    if (!IsFixtureMapId(mapId))
        throw std::logic_error("PartitionTestMap: mapId outside [FirstMapId, FirstMapId + MapIdCount)");

    if (fixtureAlive.exchange(true))
        throw std::logic_error("PartitionTestMap: only one instance may exist at a time");

    EnsureMapEntries();

    sWorld->setFloatConfig(CONFIG_MAX_VISIBILITY_DISTANCE_CONTINENT, visibilityRange);
    sWorld->setIntConfig(CONFIG_VISIBILITY_NOTIFY_PERIOD_CONTINENT, 1000);

    // The Map copies layout / halo width / min population in its constructor and never looks at
    // MapPartitionMgr again, so this has to happen first.
    std::string mapIds;
    if (!layout.empty())
        mapIds = Trinity::StringFormat("{}:{}", mapId, layout);
    sMapPartitionMgr->Configure(true, mapIds, minPopulationForFanout, haloWidth);
    sMapPartitionMgr->SetForceDisabled(mapId, false);

    _map = std::make_unique<Map>(mapId, time_t(300000), 0, DIFFICULTY_NONE);
}

PartitionTestMap::~PartitionTestMap()
{
    if (_map)
    {
        // Flush everything that may still hold raw object pointers. Far-spell callbacks are
        // dropped, not run: they may capture locals of a TEST_CASE that is already unwinding.
        MapPartitioningTestAccess::DrainDeferredBuffers(*_map);
        MapPartitioningTestAccess::DiscardFarSpellCallbacks(*_map);
        MapPartitioningTestAccess::RemoveAllObjectsInRemoveList(*_map);

        for (;;)
        {
            TestWorldObject* obj = nullptr;
            {
                std::lock_guard<std::mutex> lock(_objectsLock);
                if (!_objects.empty())
                    obj = *_objects.begin();
            }

            if (!obj)
                break;

            DestroyObject(obj);
        }

        _map->UnloadAll();
        _map.reset();
    }

    sMapPartitionMgr->SetForceDisabled(_mapId, false);
    sMapPartitionMgr->Configure(false, "", 0, 0.0f);
    sWorld->setFloatConfig(CONFIG_MAX_VISIBILITY_DISTANCE_CONTINENT, _savedVisibility);
    sWorld->setIntConfig(CONFIG_VISIBILITY_NOTIFY_PERIOD_CONTINENT, _savedNotifyPeriod);
    fixtureAlive = false;
}

uint32 PartitionTestMap::GetShardCount() const
{
    return MapPartitioningTestAccess::GetShardCount(*_map);
}

Position PartitionTestMap::ShardCenter(uint32 shard) const
{
    MapPartitionLayout const* layout = MapPartitioningTestAccess::GetCachedLayout(*_map);
    if (!layout || shard >= layout->GetPartitionCount())
        throw std::logic_error("PartitionTestMap::ShardCenter: no such shard");

    PartitionGridRange const& range = layout->GetRange(shard);
    float x = (GridLowEdge(range.MinGridX) + GridLowEdge(range.MaxGridX + 1)) * 0.5f;
    float y = (GridLowEdge(range.MinGridY) + GridLowEdge(range.MaxGridY + 1)) * 0.5f;
    return Position(x, y, 0.0f, 0.0f);
}

Position PartitionTestMap::PointNearBoundary(uint32 shard, float distance) const
{
    MapPartitionLayout const* layout = MapPartitioningTestAccess::GetCachedLayout(*_map);
    if (!layout || shard >= layout->GetPartitionCount())
        throw std::logic_error("PartitionTestMap::PointNearBoundary: no such shard");

    PartitionGridRange const& range = layout->GetRange(shard);
    Position center = ShardCenter(shard);
    if (range.MinGridX > 0)
        return Position(GridLowEdge(range.MinGridX) + distance, center.GetPositionY(), 0.0f, 0.0f);
    if (range.MaxGridX + 1 < MAX_NUMBER_OF_GRIDS)
        return Position(GridLowEdge(range.MaxGridX + 1) - distance, center.GetPositionY(), 0.0f, 0.0f);
    if (range.MinGridY > 0)
        return Position(center.GetPositionX(), GridLowEdge(range.MinGridY) + distance, 0.0f, 0.0f);
    if (range.MaxGridY + 1 < MAX_NUMBER_OF_GRIDS)
        return Position(center.GetPositionX(), GridLowEdge(range.MaxGridY + 1) - distance, 0.0f, 0.0f);

    throw std::logic_error("PartitionTestMap::PointNearBoundary: shard has no neighbour");
}

uint32 PartitionTestMap::ShardAt(float x, float y) const
{
    return MapPartitioningTestAccess::GetPartitionIndexForPosition(*_map, x, y);
}

TestWorldObject* PartitionTestMap::CreateObject(float x, float y, bool active /*= false*/)
{
    ObjectGuid guid = ObjectGuid::Create<HighGuid::GameObject>(_mapId, 1, nextLowGuid++);
    TestWorldObject* obj = new TestWorldObject(this, guid, x, y);
    if (active)
        obj->setActive(true);

    std::lock_guard<std::mutex> lock(_objectsLock);
    _objects.insert(obj);
    _aliveGuids.insert(guid);
    return obj;
}

TestWorldObject* PartitionTestMap::AddObject(float x, float y, bool active /*= false*/)
{
    TestWorldObject* obj = CreateObject(x, y, active);
    AddToMap(obj);
    return obj;
}

bool PartitionTestMap::AddToMap(TestWorldObject* obj)
{
    if (!obj->FindMap())
        obj->SetMap(_map.get());

    return _map->AddToMap(static_cast<GameObject*>(obj));
}

void PartitionTestMap::RemoveFromMap(TestWorldObject* obj)
{
    // MP-083: Map::RemoveFromMap asserts on an object that is in no grid unless its AddToMap is
    // still pending (never added, or deferred and forgotten by ForgetObject): nothing to undo then.
    if (obj->FindMap() && obj->IsInGrid())
        _map->RemoveFromMap(static_cast<GameObject*>(obj), false);
}

void PartitionTestMap::DestroyObject(TestWorldObject* obj)
{
    MapPartitioningTestAccess::ForgetObject(*_map, obj);
    RemoveFromMap(obj);
    delete obj;
}

bool PartitionTestMap::IsAlive(ObjectGuid const& guid) const
{
    std::lock_guard<std::mutex> lock(_objectsLock);
    return _aliveGuids.count(guid) != 0;
}

size_t PartitionTestMap::GetAliveObjectCount() const
{
    std::lock_guard<std::mutex> lock(_objectsLock);
    return _objects.size();
}

void PartitionTestMap::Tick(uint32 diff /*= 1*/)
{
    _map->Update(diff);
    _map->DelayedUpdate(diff);
}

void PartitionTestMap::Unregister(TestWorldObject* obj)
{
    std::lock_guard<std::mutex> lock(_objectsLock);
    _objects.erase(obj);
    _aliveGuids.erase(obj->GetGUID());
}

// ---------------------------------------------------------------------------------------------
// MapPartitioningTestAccess

/*static*/ MapPartitionLayout const* MapPartitioningTestAccess::GetCachedLayout(Map const& map)
{
    return map._cachedPartitionLayout ? &*map._cachedPartitionLayout : nullptr;
}

/*static*/ std::vector<std::vector<WorldObject*>> MapPartitioningTestAccess::BuildFanOutPlan(Map& map, std::vector<PlanAnchor> const& anchors)
{
    std::vector<Map::FanOutAnchor> fanOutAnchors;
    fanOutAnchors.reserve(anchors.size());
    for (PlanAnchor const& anchor : anchors)
        fanOutAnchors.push_back({ anchor.Object, anchor.Group });

    Map::FanOutPlan plan;
    map.BuildFanOutPlan(fanOutAnchors, plan);
    // BuildFanOutPlan marks empty slots done; a test plan treats every slot as still running.
    std::vector<std::vector<WorldObject*>> slots(plan.SlotAnchors.size());
    for (uint32 slot = 0; slot < plan.SlotAnchors.size(); ++slot)
    {
        map._fanOutSlotDone[slot].store(false);
        for (Map::FanOutSlotAnchor const& anchor : plan.SlotAnchors[slot])
            slots[slot].push_back(anchor.Object);
    }
    return slots;
}

/*static*/ std::vector<std::vector<WorldObject*>> MapPartitioningTestAccess::BuildFanOutPlan(Map& map, std::vector<WorldObject*> const& objects)
{
    std::vector<PlanAnchor> anchors;
    anchors.reserve(objects.size());
    for (uint32 i = 0; i < objects.size(); ++i)
        anchors.push_back({ objects[i], i });
    return BuildFanOutPlan(map, anchors);
}

/*static*/ uint32 MapPartitioningTestAccess::CountOwnedGrids(Map const& map, uint32 slot)
{
    uint32 count = 0;
    for (uint32 x = 0; x < MAX_NUMBER_OF_GRIDS; ++x)
        for (uint32 y = 0; y < MAX_NUMBER_OF_GRIDS; ++y)
            if (Optional<uint32> owner = map.GetFanOutGridOwner(x, y); owner && *owner == slot)
                ++count;
    return count;
}

/*static*/ size_t MapPartitioningTestAccess::GetPendingDeferredAddCount(Map& map)
{
    std::lock_guard<std::mutex> lock(map._pendingDeferredAddsLock);
    return map._pendingDeferredAdds.size();
}

/*static*/ bool MapPartitioningTestAccess::IsPendingDeferredAdd(Map& map, WorldObject* obj)
{
    std::lock_guard<std::mutex> lock(map._pendingDeferredAddsLock);
    return map._pendingDeferredAdds.count(obj) != 0;
}

/*static*/ size_t MapPartitioningTestAccess::DrainFarSpellCallbacks(Map& map)
{
    size_t count = 0;
    Map::FarSpellCallback* callback;
    while (map._farSpellCallbacks.Dequeue(callback))
    {
        (*callback)(&map);
        delete callback;
        ++count;
    }

    return count;
}

/*static*/ size_t MapPartitioningTestAccess::DiscardFarSpellCallbacks(Map& map)
{
    size_t count = 0;
    Map::FarSpellCallback* callback;
    while (map._farSpellCallbacks.Dequeue(callback))
    {
        delete callback;
        ++count;
    }

    return count;
}

/*static*/ bool MapPartitioningTestAccess::HasObjectShardIndex(Map const& map, ObjectGuid const& guid)
{
    std::shared_lock<std::shared_mutex> lock(map._objectShardIndexLock);
    return map._objectShardIndex.count(guid) != 0;
}

/*static*/ void MapPartitioningTestAccess::ForgetObject(Map& map, WorldObject* obj)
{
    map.i_objectsToRemove.erase(obj);
    {
        std::lock_guard<std::mutex> lock(map._pendingDeferredAddsLock);
        map._pendingDeferredAdds.erase(obj);
    }
    for (std::vector<WorldObject*>& spilled : map._tickSpilledAnchors)
        spilled.erase(std::remove(spilled.begin(), spilled.end(), obj), spilled.end());
}
