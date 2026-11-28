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

#include "tc_catch2.h"

#include "DB2Stores.h"
#include "PartitionTestFixture.h"
#include "World.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <set>
#include <string>

// Map Partitioning: configuration and kill-switch behaviour observed on REAL Maps (round 10
// ownership model, see PartitionTestFixture.h).
//
//  - Map.Partitioning.* values are copied by the Map constructor and frozen (review finding F57)
//  - MapPartitionMgr::SetForceDisabled is latched once per tick at the top of Map::Update
//  - re-enabling after a disable window (review findings F56 / F62, MP-052 resync)
//  - the two documented "zero behaviour change" paths: a map id that is not opted in, and an
//    opted-in map below Map.Partitioning.MinPopulationForFanout
//  - many-shard layouts (slot cap, components)
//  - what the Map constructor looks at when deciding to partition (review findings F59 / F93)
//
// How a tick is classified here: GetFanOutEpoch() is bumped once by every Map::BuildFanOutPlan,
// i.e. once per fan-out tick (tests that call BuildFanOutPlan by hand take that into account).
// Inside an update hook, CurrentFanOutShardForThisMap() / GetLastFanOutShard() is the executing
// SLOT, which is not the layout shard: a slot task may also run on the thread calling
// Map::Update (it helps in PartitionWorkerPool::Wait), so "fan-out" is never tested by thread id.
//
// Geometry reminder for a 2x2 layout: the shard edges are the world axes (x == 0 and y == 0);
// shard 0 is (x < 0, y < 0), 1 is (x > 0, y < 0), 2 is (x < 0, y > 0), 3 is (x > 0, y > 0).
// Shard centres are 16 grids apart, so anchors there always form separate components.

namespace
{
    constexpr uint32 MapA = PartitionTestMap::FirstMapId + 20;
    constexpr uint32 MapB = PartitionTestMap::FirstMapId + 21;
    constexpr uint32 MapC = PartitionTestMap::FirstMapId + 22;

    // ARGUS_TEST_STRESS=<n> multiplies the iteration count of the [.stress] cases.
    uint32 StressScale()
    {
        char const* value = std::getenv("ARGUS_TEST_STRESS");
        if (!value)
            return 1;

        long parsed = std::strtol(value, nullptr, 10);
        if (parsed < 1)
            return 1;

        return uint32(parsed > 1000 ? 1000 : parsed);
    }

    // Lets N update hooks wait for each other, so they are provably inside Update() at the same
    // time. Times out (and reports it) instead of hanging the suite.
    struct Rendezvous
    {
        explicit Rendezvous(uint32 expected) : Expected(expected) { }

        void ArriveAndWait()
        {
            ++Arrived;
            auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
            while (Arrived.load() < Expected)
            {
                if (std::chrono::steady_clock::now() > deadline)
                {
                    TimedOut = true;
                    return;
                }
                std::this_thread::yield();
            }
        }

        uint32 Expected;
        std::atomic<uint32> Arrived{ 0 };
        std::atomic<bool> TimedOut{ false };
    };

    // Waits (bounded) until another thread sets the flag. False on timeout.
    bool WaitForFlag(std::atomic<bool> const& flag)
    {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!flag.load())
        {
            if (std::chrono::steady_clock::now() > deadline)
                return false;
            std::this_thread::yield();
        }

        return true;
    }

    // A second real Map next to the fixture's one (the fixture seeded sMapStore already). It
    // cannot hold TestWorldObjects; it is used for what the constructor froze and for whether
    // Map::Update takes the fan-out branch (GetFanOutEpoch is bumped even with no anchor).
    struct RawMap
    {
        explicit RawMap(uint32 mapId, uint32 instanceId = 0, uint32 layerId = 0)
            : Ptr(std::make_unique<Map>(mapId, time_t(300000), instanceId, DIFFICULTY_NONE, layerId)) { }

        ~RawMap() { Ptr->UnloadAll(); }

        void Tick()
        {
            Ptr->Update(1);
            Ptr->DelayedUpdate(1);
        }

        Map& Get() { return *Ptr; }

        std::unique_ptr<Map> Ptr;
    };

    // Number of fan-out ticks (BuildFanOutPlan calls) the map has run.
    uint32 FanOutTicks(Map const& map)
    {
        return MapPartitioningTestAccess::GetFanOutEpoch(map);
    }

    bool UpdatedByFanOut(TestWorldObject const* obj)
    {
        return obj->GetLastFanOutShard() >= 0;
    }

    // Every object was last updated by a fan-out slot, and no two by the same one.
    bool OnDistinctSlots(std::vector<TestWorldObject*> const& objects)
    {
        std::set<int32> slots;
        for (TestWorldObject const* obj : objects)
            if (!UpdatedByFanOut(obj) || !slots.insert(obj->GetLastFanOutShard()).second)
                return false;
        return true;
    }

    // Slot of obj in a plan returned by MapPartitioningTestAccess::BuildFanOutPlan.
    Optional<uint32> SlotIn(std::vector<std::vector<WorldObject*>> const& plan, WorldObject const* obj)
    {
        for (uint32 slot = 0; slot < plan.size(); ++slot)
            if (std::find(plan[slot].begin(), plan[slot].end(), obj) != plan[slot].end())
                return slot;
        return {};
    }

    Position Offset(Position const& pos, float dx, float dy)
    {
        return Position(pos.GetPositionX() + dx, pos.GetPositionY() + dy, 0.0f, 0.0f);
    }

    // Production relocation path (Map::GameObjectRelocation): a move to another cell is queued
    // and applied by Map::MoveAllGameObjectsInMoveList inside the NEXT Map::Update, which is
    // also where a cross-partition transfer is requested (Map::EnqueueCrossPartitionTransferIfNeeded).
    void RequestMove(PartitionTestMap& fixture, TestWorldObject* obj, Position const& dest)
    {
        fixture->GameObjectRelocation(obj, dest.GetPositionX(), dest.GetPositionY(), 0.0f, 0.0f);
    }

    bool IsAt(TestWorldObject const* obj, Position const& pos)
    {
        return obj->GetPositionX() == pos.GetPositionX() && obj->GetPositionY() == pos.GetPositionY();
    }

    uint32 CountStoredGameObjects(Map const& map, uint32 shard)
    {
        return uint32(map.GetObjectsStoreShard(shard).Size<GameObject>());
    }
}

// ---------------------------------------------------------------------------------------------
// Values frozen at Map construction

TEST_CASE("MP/F57 pin: a live map keeps its layout halo width and min population when MapPartitionMgr is reconfigured",
    "[partition][config]")
{
    PartitionTestMap fixture(MapA, "2x2", 0, 400.0f);
    Map& map = fixture.GetMap();

    MapPartitionLayout const* cached = MapPartitioningTestAccess::GetCachedLayout(map);
    REQUIRE(cached != nullptr);
    // an independent copy, not a pointer into the manager
    REQUIRE(cached != sMapPartitionMgr->GetLayout(MapA));

    std::vector<TestWorldObject*> anchors;
    for (uint32 shard = 0; shard < 4; ++shard)
        anchors.push_back(fixture.AddObject(fixture.ShardCenter(shard), true));

    // same map id, different shape, a population threshold that can never be met and another halo
    sMapPartitionMgr->Configure(true, std::to_string(MapA) + ":3x3", 7, 123.0f);

    REQUIRE(sMapPartitionMgr->GetLayout(MapA) != nullptr);
    REQUIRE(sMapPartitionMgr->GetLayout(MapA)->GetPartitionCount() == 9);
    REQUIRE(sMapPartitionMgr->GetMinPopulationForFanout() == 7);
    REQUIRE(sMapPartitionMgr->GetHaloWidth() == 123.0f);

    // the live map did not notice
    REQUIRE(fixture.GetShardCount() == 4);
    REQUIRE(map.GetObjectsStoreShardCount() == 4);
    REQUIRE(MapPartitioningTestAccess::GetCachedLayout(map) == cached);
    REQUIRE(cached->GetPartitionCount() == 4);
    REQUIRE(cached->GetRange(3).MinGridX == 32);
    REQUIRE(cached->GetRange(3).MaxGridX == MAX_NUMBER_OF_GRIDS - 1);
    REQUIRE(MapPartitioningTestAccess::GetCachedHaloWidth(map) == 400.0f);
    REQUIRE(MapPartitioningTestAccess::GetCachedMinPopulationForFanout(map) == 0);

    fixture.Tick();

    // still 2x2 geometry, still fanning out with zero players, still four slots
    REQUIRE(FanOutTicks(map) == 1);
    Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
    REQUIRE(stats.SlotMicros.size() == 4);
    REQUIRE(stats.Components == 4);
    REQUIRE(stats.SlotsUsed == 4);
    for (uint32 shard = 0; shard < 4; ++shard)
    {
        CAPTURE(shard);
        REQUIRE(map.ShardOf(anchors[shard]) == shard);
        REQUIRE(fixture.ShardAt(*anchors[shard]) == shard);
        REQUIRE(anchors[shard]->GetUpdateCount() == 1);
    }
    REQUIRE(OnDistinctSlots(anchors));
}

TEST_CASE("MP/F57 pin: disabling Map.Partitioning globally does not stop a live map fanning out but the kill-switch does",
    "[partition][config]")
{
    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();
    Map* mapPtr = &map;

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(3), true);
    std::atomic<int32> bUnsafeForA{ -1 };
    a->SetUpdateHook([mapPtr, b, &bUnsafeForA](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        bUnsafeForA = mapPtr->IsUnsafeForCurrentThreadToTouch(b) ? 1 : 0;
    });

    // what `.reload config` with Map.Partitioning.Enabled = 0 would do
    sMapPartitionMgr->Configure(false, "", 0, 0.0f);
    REQUIRE_FALSE(sMapPartitionMgr->IsEnabled());
    REQUIRE(sMapPartitionMgr->GetLayout(MapA) == nullptr);

    fixture.Tick();

    // the manager says "not partitioned", the live map still is
    REQUIRE(fixture.GetShardCount() == 4);
    REQUIRE(FanOutTicks(map) == 1);
    REQUIRE(OnDistinctSlots({ a, b }));
    REQUIRE(bUnsafeForA.load() == 1);

    // the kill-switch is separate state and is the only thing that reaches a live map
    sMapPartitionMgr->SetForceDisabled(MapA, true);
    fixture.Tick();
    REQUIRE(FanOutTicks(map) == 1);
    REQUIRE(a->GetUpdateCount() == 2);
    REQUIRE(b->GetUpdateCount() == 2);
    REQUIRE(a->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    REQUIRE(b->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    REQUIRE(a->GetLastUpdateThread() == fixture.GetMainThread());
    REQUIRE(b->GetLastUpdateThread() == fixture.GetMainThread());
    REQUIRE(bUnsafeForA.load() == 0);
}

TEST_CASE("Partition config: a map constructed after a reconfiguration sees the new values while the live one keeps the old",
    "[partition][config]")
{
    PartitionTestMap fixture(MapA, "2x2", 0, 400.0f);
    Map& live = fixture.GetMap();

    std::string const config = std::to_string(MapB) + ":3x1," + std::to_string(MapA) + ":4x4";
    sMapPartitionMgr->Configure(true, config, 5, 77.0f);

    {
        // another map id: picks up everything
        RawMap fresh(MapB);
        REQUIRE(MapPartitioningTestAccess::GetShardCount(fresh.Get()) == 3);
        REQUIRE(fresh.Get().GetObjectsStoreShardCount() == 3);
        REQUIRE(MapPartitioningTestAccess::GetCachedLayout(fresh.Get()) != nullptr);
        REQUIRE(MapPartitioningTestAccess::GetCachedLayout(fresh.Get())->GetPartitionCount() == 3);
        REQUIRE(MapPartitioningTestAccess::GetCachedHaloWidth(fresh.Get()) == 77.0f);
        REQUIRE(MapPartitioningTestAccess::GetCachedMinPopulationForFanout(fresh.Get()) == 5);
        // 3 columns, 1 row: the shard only depends on x
        REQUIRE(MapPartitioningTestAccess::GetPartitionIndexForPosition(fresh.Get(), -8000.0f, 8000.0f) == 0);
        REQUIRE(MapPartitioningTestAccess::GetPartitionIndexForPosition(fresh.Get(), 0.0f, -8000.0f) == 1);
        REQUIRE(MapPartitioningTestAccess::GetPartitionIndexForPosition(fresh.Get(), 8000.0f, 8000.0f) == 2);

        // min population 5 with no players: the new map never takes the fan-out branch
        fresh.Tick();
        fresh.Tick();
        REQUIRE(FanOutTicks(fresh.Get()) == 0);
    }

    {
        // the SAME map id (another layer / instance of it): new shape, next to the old one
        RawMap sibling(MapA, 1, 1);
        REQUIRE(MapPartitioningTestAccess::GetShardCount(sibling.Get()) == 16);
        REQUIRE(MapPartitioningTestAccess::GetCachedHaloWidth(sibling.Get()) == 77.0f);
        REQUIRE(fixture.GetShardCount() == 4);
        REQUIRE(MapPartitioningTestAccess::GetCachedHaloWidth(live) == 400.0f);
    }

    // feature switched off: a map constructed now is a plain single-shard map, yet the halo
    // width and min population are still copied (they are cached unconditionally)
    sMapPartitionMgr->Configure(false, config, 9, 55.0f);
    {
        RawMap off(MapA, 2, 2);
        REQUIRE(MapPartitioningTestAccess::GetShardCount(off.Get()) == 1);
        REQUIRE(MapPartitioningTestAccess::GetCachedLayout(off.Get()) == nullptr);
        REQUIRE(MapPartitioningTestAccess::GetCachedHaloWidth(off.Get()) == 55.0f);
        REQUIRE(MapPartitioningTestAccess::GetCachedMinPopulationForFanout(off.Get()) == 9);
        off.Tick();
        REQUIRE(FanOutTicks(off.Get()) == 0);
    }

    // and through all of that the live map kept ticking as a 2x2 map
    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(2), true);
    fixture.Tick();
    REQUIRE(fixture.GetShardCount() == 4);
    REQUIRE(FanOutTicks(live) == 1);
    REQUIRE(UpdatedByFanOut(a));
    REQUIRE(live.GetLastFanOutTickStats().SlotMicros.size() == 4);
}

TEST_CASE("MP/F57 pin: the min population threshold of a live map cannot be lowered by reconfiguring", "[partition][config]")
{
    // one player required, there are none
    PartitionTestMap fixture(MapA, "2x2", 1);
    Map& map = fixture.GetMap();
    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);

    fixture.Tick();
    REQUIRE(FanOutTicks(map) == 0);

    sMapPartitionMgr->Configure(true, std::to_string(MapA) + ":2x2", 0, 400.0f);
    REQUIRE(sMapPartitionMgr->GetMinPopulationForFanout() == 0);

    fixture.Tick();
    fixture.Tick();

    REQUIRE(MapPartitioningTestAccess::GetCachedMinPopulationForFanout(map) == 1);
    REQUIRE(FanOutTicks(map) == 0);
    REQUIRE(a->GetUpdateCount() == 3);
    REQUIRE(a->GetLastUpdateThread() == fixture.GetMainThread());
    REQUIRE(a->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);

    // a map constructed now does fan out
    RawMap fresh(MapA, 1, 1);
    fresh.Tick();
    REQUIRE(FanOutTicks(fresh.Get()) == 1);
}

// ---------------------------------------------------------------------------------------------
// Kill-switch

TEST_CASE("Partition kill-switch: toggled between ticks every tick is entirely fan-out or entirely serial",
    "[partition][config][killswitch]")
{
    // the pool is process-wide and outlives fixtures: start from none, to see it created lazily
    PartitionTestMap::ReleaseSharedWorkerPool();
    REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());

    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();
    std::thread::id const mainThread = fixture.GetMainThread();

    std::vector<TestWorldObject*> anchors;
    std::vector<TestWorldObject*> passive;
    for (uint32 shard = 0; shard < 4; ++shard)
    {
        anchors.push_back(fixture.AddObject(fixture.ShardCenter(shard), true));
        passive.push_back(fixture.AddObject(Offset(fixture.ShardCenter(shard), 10.0f, 10.0f)));
    }
    // a fifth anchor near the x == 0 line, 16 grids from every other one: its own component
    TestWorldObject* nearLine = fixture.AddObject(fixture.PointNearBoundary(1, 50.0f), true);

    // the switch may be set before the map ever ticked
    sMapPartitionMgr->SetForceDisabled(MapA, true);

    uint32 expectedCount = 0;
    uint32 expectedFanOutTicks = 0;
    auto checkSerialTick = [&]
    {
        REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
        REQUIRE(FanOutTicks(map) == expectedFanOutTicks);
        for (uint32 shard = 0; shard < 4; ++shard)
        {
            CAPTURE(shard);
            for (TestWorldObject* obj : { anchors[shard], passive[shard] })
            {
                REQUIRE(obj->GetUpdateCount() == expectedCount);
                REQUIRE(obj->GetLastUpdateThread() == mainThread);
                REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
                REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
            }
        }
        REQUIRE(nearLine->GetUpdateCount() == expectedCount);
        REQUIRE(nearLine->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    };

    auto checkFanOutTick = [&]
    {
        ++expectedFanOutTicks;
        REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
        REQUIRE(FanOutTicks(map) == expectedFanOutTicks);
        Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
        REQUIRE(stats.Anchors == 5);
        REQUIRE(stats.Components == 5);
        REQUIRE(stats.SlotsUsed == 4);
        REQUIRE(stats.ForeignCellAccesses == 0);
        for (uint32 shard = 0; shard < 4; ++shard)
        {
            CAPTURE(shard);
            for (TestWorldObject* obj : { anchors[shard], passive[shard] })
            {
                REQUIRE(obj->GetUpdateCount() == expectedCount);
                REQUIRE(UpdatedByFanOut(obj));
                REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
            }
            // the passive object is updated by the slot whose anchor's cell area covers it
            REQUIRE(passive[shard]->GetLastFanOutShard() == anchors[shard]->GetLastFanOutShard());
            REQUIRE(passive[shard]->GetLastUpdateThread() == anchors[shard]->GetLastUpdateThread());
        }
        REQUIRE(nearLine->GetUpdateCount() == expectedCount);
        REQUIRE(UpdatedByFanOut(nearLine));
    };

    for (uint32 i = 0; i < 3; ++i)
    {
        fixture.Tick();
        ++expectedCount;
        checkSerialTick();
    }
    REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());

    // off -> the very next tick fans out (shared pool created lazily now)
    sMapPartitionMgr->SetForceDisabled(MapA, false);
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map)); // not re-latched yet
    fixture.Tick();
    ++expectedCount;
    checkFanOutTick();
    REQUIRE(sMapPartitionMgr->HasWorkerPool());

    // on -> the very next tick is serial; the pool is kept, idle
    sMapPartitionMgr->SetForceDisabled(MapA, true);
    fixture.Tick();
    ++expectedCount;
    checkSerialTick();
    REQUIRE(sMapPartitionMgr->HasWorkerPool());

    // setting an already set switch, or clearing it twice, changes nothing
    sMapPartitionMgr->SetForceDisabled(MapA, true);
    fixture.Tick();
    ++expectedCount;
    checkSerialTick();

    sMapPartitionMgr->SetForceDisabled(MapA, false);
    sMapPartitionMgr->SetForceDisabled(MapA, false);
    for (uint32 i = 0; i < 3; ++i)
    {
        fixture.Tick();
        ++expectedCount;
        checkFanOutTick();
    }
}

TEST_CASE("Partition kill-switch: engaged from a worker hook mid-tick the running tick stays guarded and the next one is serial",
    "[partition][config][killswitch]")
{
    PartitionTestMap fixture(MapA, "2x2", 0, 400.0f);
    Map& map = fixture.GetMap();
    Map* mapPtr = &map;
    std::thread::id const mainThread = fixture.GetMainThread();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(1), true);
    Position const nearLinePos = fixture.PointNearBoundary(2, 50.0f);

    fixture.Tick();
    REQUIRE(FanOutTicks(map) == 1);
    REQUIRE(map.IsNearPartitionBoundary(nearLinePos.GetPositionX(), nearLinePos.GetPositionY(), 400.0f));

    struct Observed
    {
        std::atomic<int32> Unsafe{ -1 };
        std::atomic<int32> Cross{ -1 };
        std::atomic<int32> NearBoundaryLive{ -1 };
        std::atomic<int32> Latched{ -1 };
        std::atomic<int32> Live{ -1 };
    };

    Rendezvous bothInside(2);
    std::atomic<bool> switched{ false };
    std::atomic<bool> waitTimedOut{ false };
    Observed onWorker;

    // a's slot presses the switch while b's slot is provably inside Update()
    a->SetUpdateHook([&bothInside, &switched](TestWorldObject& self, uint32 /*diff*/)
    {
        bothInside.ArriveAndWait();
        sMapPartitionMgr->SetForceDisabled(self.GetMapId(), true);
        switched = true;
    });
    // ... and b's slot looks at the guards AFTER the switch was pressed
    b->SetUpdateHook([&bothInside, &switched, &waitTimedOut, &onWorker, mapPtr, a, nearLinePos](TestWorldObject& self, uint32 /*diff*/)
    {
        bothInside.ArriveAndWait();
        if (!WaitForFlag(switched))
            waitTimedOut = true;
        onWorker.Unsafe = mapPtr->IsUnsafeForCurrentThreadToTouch(a) ? 1 : 0;
        onWorker.Cross = mapPtr->IsCrossPartition(&self, a) ? 1 : 0;
        onWorker.NearBoundaryLive = mapPtr->IsNearPartitionBoundary(nearLinePos.GetPositionX(), nearLinePos.GetPositionY(), 400.0f) ? 1 : 0;
        onWorker.Latched = MapPartitioningTestAccess::IsTickForceDisabled(*mapPtr) ? 1 : 0;
        onWorker.Live = sMapPartitionMgr->IsForceDisabled(mapPtr->GetId()) ? 1 : 0;
    });

    fixture.Tick();

    REQUIRE_FALSE(bothInside.TimedOut.load());
    REQUIRE_FALSE(waitTimedOut.load());
    REQUIRE(switched.load());

    // the tick in flight: latched value untouched, guards on the other slot still armed
    REQUIRE(onWorker.Live.load() == 1);
    REQUIRE(onWorker.Latched.load() == 0);
    REQUIRE(onWorker.Unsafe.load() == 1);
    REQUIRE(onWorker.Cross.load() == 1);
    // IsNearPartitionBoundary is one of the deliberately LIVE readers
    REQUIRE(onWorker.NearBoundaryLive.load() == 0);

    REQUIRE(FanOutTicks(map) == 2);
    REQUIRE(a->GetUpdateCount() == 2);
    REQUIRE(b->GetUpdateCount() == 2);
    REQUIRE(OnDistinctSlots({ a, b }));
    REQUIRE(a->GetLastUpdateThread() != b->GetLastUpdateThread());
    REQUIRE(map.GetLastFanOutTickStats().ForeignCellAccesses == 0);
    // nothing re-latched behind the tick's back
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));

    // the next tick is serial
    a->SetUpdateHook({});
    b->SetUpdateHook({});
    fixture.Tick();

    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(FanOutTicks(map) == 2);
    for (TestWorldObject* obj : { a, b })
    {
        REQUIRE(obj->GetUpdateCount() == 3);
        REQUIRE(obj->GetLastUpdateThread() == mainThread);
        REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
        REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
    }
}

TEST_CASE("Partition kill-switch: engaged from a worker hook the same worker still defers its foreign insert to the barrier",
    "[partition][config][killswitch]")
{
    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();
    PartitionTestMap* fixturePtr = &fixture;
    std::thread::id const mainThread = fixture.GetMainThread();

    Position const home = fixture.ShardCenter(0);
    Position const foreign = fixture.ShardCenter(1);
    TestWorldObject* presser = fixture.AddObject(home, true);
    // owns (and keeps loaded) the grids around `foreign`, so the only reason left to defer is
    // "another slot's grid"
    TestWorldObject* neighbour = fixture.AddObject(foreign, true);

    fixture.Tick();
    REQUIRE(UpdatedByFanOut(presser));
    REQUIRE(map.IsGridLoaded(Offset(foreign, 10.0f, 10.0f)));

    std::atomic<TestWorldObject*> foreignObj{ nullptr };
    std::atomic<TestWorldObject*> homeObj{ nullptr };
    std::atomic<int32> foreignAddResult{ -1 };
    std::atomic<int32> foreignInWorldAtOnce{ -1 };
    std::atomic<int32> homeAddResult{ -1 };
    std::atomic<int32> homeInWorldAtOnce{ -1 };
    std::atomic<int32> hookSlot{ -1 };
    std::atomic<bool> done{ false };

    presser->SetUpdateHook([=, &foreignObj, &homeObj, &foreignAddResult, &foreignInWorldAtOnce, &homeAddResult, &homeInWorldAtOnce, &hookSlot,
        &done](TestWorldObject& self, uint32 /*diff*/)
    {
        if (done.exchange(true))
            return;

        sMapPartitionMgr->SetForceDisabled(self.GetMapId(), true);
        hookSlot = self.GetMap()->CurrentFanOutShardForThisMap() ? int32(*self.GetMap()->CurrentFanOutShardForThisMap()) : -1;

        // into the neighbour's grids, which its own slot may be walking right now
        TestWorldObject* other = fixturePtr->CreateObject(Offset(foreign, 10.0f, 10.0f));
        foreignAddResult = fixturePtr->AddToMap(other) ? 1 : 0;
        foreignInWorldAtOnce = other->IsInWorld() ? 1 : 0;
        foreignObj = other;

        // into grids this slot owns, already loaded: nothing to defer
        TestWorldObject* own = fixturePtr->CreateObject(Offset(home, 10.0f, 10.0f));
        homeAddResult = fixturePtr->AddToMap(own) ? 1 : 0;
        homeInWorldAtOnce = own->IsInWorld() ? 1 : 0;
        homeObj = own;
    });

    fixture.UpdateOnly();

    REQUIRE(done.load());
    REQUIRE(hookSlot.load() >= 0);
    REQUIRE(sMapPartitionMgr->IsForceDisabled(MapA));
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    TestWorldObject* other = foreignObj.load();
    TestWorldObject* own = homeObj.load();
    REQUIRE(other != nullptr);
    REQUIRE(own != nullptr);

    // the switch had already been pressed, and the insert was deferred all the same
    REQUIRE(foreignAddResult.load() == 1);
    REQUIRE(foreignInWorldAtOnce.load() == 0);
    REQUIRE_FALSE(other->IsInWorld());
    REQUIRE(MapPartitioningTestAccess::IsPendingDeferredAdd(map, other));
    REQUIRE(CountStoredGameObjects(map, 1) == 1);
    // ... while the own-grid insert went straight in
    REQUIRE(homeAddResult.load() == 1);
    REQUIRE(homeInWorldAtOnce.load() == 1);
    REQUIRE(map.ShardOf(own) == 0);

    // the barrier of that tick replays it although the switch is engaged by then
    fixture.DelayedUpdateOnly();
    REQUIRE(other->IsInWorld());
    REQUIRE(MapPartitioningTestAccess::GetPendingDeferredAddCount(map) == 0);
    REQUIRE(map.ShardOf(other) == 1);
    REQUIRE(CountStoredGameObjects(map, 0) == 2);
    REQUIRE(CountStoredGameObjects(map, 1) == 2);
    REQUIRE(map.GetGameObject(other->GetGUID()) == other);
    REQUIRE(other->GetUpdateCount() == 0);

    // and the serial tick that follows updates it like any other object
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(other->GetUpdateCount() == 1);
    REQUIRE(other->GetLastUpdateThread() == mainThread);
    REQUIRE(other->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    REQUIRE(neighbour->GetLastUpdateThread() == mainThread);
}

TEST_CASE("Partition kill-switch: cleared from a hook during a serial tick the running tick stays serial and the next one fans out",
    "[partition][config][killswitch]")
{
    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();

    sMapPartitionMgr->SetForceDisabled(MapA, true);

    std::vector<TestWorldObject*> objects;
    for (uint32 shard = 0; shard < 4; ++shard)
        objects.push_back(fixture.AddObject(fixture.ShardCenter(shard), true));

    // whichever object the serial pass reaches first clears the switch; every object records
    // what the switch looked like when it ran and whether it ran inside a fan-out slot
    std::atomic<uint32> ranWithSwitchCleared{ 0 };
    std::atomic<uint32> ranInFanOut{ 0 };
    for (TestWorldObject* obj : objects)
    {
        obj->SetUpdateHook([&ranWithSwitchCleared, &ranInFanOut](TestWorldObject& self, uint32 /*diff*/)
        {
            if (self.GetMap()->CurrentFanOutShardForThisMap())
                ++ranInFanOut;
            if (!sMapPartitionMgr->IsForceDisabled(self.GetMapId()))
                ++ranWithSwitchCleared;
            sMapPartitionMgr->SetForceDisabled(self.GetMapId(), false);
        });
    }

    fixture.Tick();

    // three of the four ran after the switch had been cleared, still serially
    REQUIRE(ranWithSwitchCleared.load() == 3);
    REQUIRE(ranInFanOut.load() == 0);
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(FanOutTicks(map) == 0);
    for (TestWorldObject* obj : objects)
    {
        REQUIRE(obj->GetUpdateCount() == 1);
        REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
        REQUIRE(obj->GetLastUpdateThread() == fixture.GetMainThread());
    }

    fixture.Tick();

    REQUIRE(ranInFanOut.load() == 4);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(FanOutTicks(map) == 1);
    for (TestWorldObject* obj : objects)
        REQUIRE(obj->GetUpdateCount() == 2);
    REQUIRE(OnDistinctSlots(objects));
}

TEST_CASE("Partition kill-switch: guards read the latch while container sizing and bookkeeping never change",
    "[partition][config][killswitch]")
{
    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(1), true);
    // inactive, not near either anchor: its grid is owned by nobody
    TestWorldObject* edge = fixture.AddObject(fixture.PointNearBoundary(3, 100.0f));
    ObjectGuid const aGuid = a->GetGUID();
    ObjectGuid const bGuid = b->GetGUID();

    fixture.Tick();
    REQUIRE(map.IsNearPartitionBoundary(edge->GetPositionX(), edge->GetPositionY(), 400.0f));

    // the verdicts of a worker of slot(a), with the ownership a plan for { a, b } produces
    auto workerVerdicts = [&map, a, b, edge]
    {
        std::vector<std::vector<WorldObject*>> plan = MapPartitioningTestAccess::BuildFanOutPlan(map, std::vector<WorldObject*>{ a, b });
        Optional<uint32> slotA = SlotIn(plan, a);
        Optional<uint32> slotB = SlotIn(plan, b);
        std::vector<int32> verdicts;
        if (slotA && slotB && *slotA != *slotB)
        {
            MapPartitioningTestAccess::ShardScope scope(map, *slotA);
            verdicts.push_back(map.IsUnsafeForCurrentThreadToTouch(a) ? 1 : 0);
            verdicts.push_back(map.IsUnsafeForCurrentThreadToTouch(b) ? 1 : 0);
            verdicts.push_back(map.IsUnsafeForCurrentThreadToTouch(edge) ? 1 : 0);
            verdicts.push_back(map.IsCrossPartition(a, b) ? 1 : 0);
        }
        MapPartitioningTestAccess::EndFanOutOwnership(map);
        return verdicts;
    };
    std::vector<int32> const armed = { 0, 1, 1, 1 };
    std::vector<int32> const disarmed = { 0, 0, 0, 0 };

    REQUIRE(workerVerdicts() == armed);
    // off a worker nothing is ever unsafe
    REQUIRE_FALSE(map.IsCrossPartition(a, b));
    REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(b));

    sMapPartitionMgr->SetForceDisabled(MapA, true);

    // before the next Map::Update: latched readers unchanged, live readers already off
    REQUIRE(workerVerdicts() == armed);
    REQUIRE_FALSE(map.IsNearPartitionBoundary(edge->GetPositionX(), edge->GetPositionY(), 400.0f));

    fixture.Tick();

    // latched: every guard reports "nothing to defer", even with a live ownership
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(workerVerdicts() == disarmed);

    // ... but the shard count, the per-shard stores and the bookkeeping are left alone
    REQUIRE(fixture.GetShardCount() == 4);
    REQUIRE(map.GetObjectsStoreShardCount() == 4);
    REQUIRE(map.ShardOf(a) == 0);
    REQUIRE(map.ShardOf(b) == 1);
    REQUIRE(map.ShardOf(edge) == 3);
    REQUIRE(CountStoredGameObjects(map, 0) == 1);
    REQUIRE(CountStoredGameObjects(map, 1) == 1);
    REQUIRE(CountStoredGameObjects(map, 2) == 0);
    REQUIRE(CountStoredGameObjects(map, 3) == 1);
    REQUIRE(map.GetGameObject(aGuid) == a);
    REQUIRE(map.GetGameObject(bGuid) == b);
    REQUIRE(MapPartitioningTestAccess::GetPartitionIndexForPosition(map, 8000.0f, 8000.0f) == 3);

    // cleared: the latch still says disabled until the next Update
    sMapPartitionMgr->SetForceDisabled(MapA, false);
    REQUIRE(workerVerdicts() == disarmed);
    REQUIRE(map.IsNearPartitionBoundary(edge->GetPositionX(), edge->GetPositionY(), 400.0f));

    fixture.Tick();
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(workerVerdicts() == armed);
}

TEST_CASE("Partition kill-switch: it is per map id covers every live Map of that id and survives reconfiguration",
    "[partition][config][killswitch]")
{
    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();
    // a second layer of the same continent
    RawMap layer(MapA, 1, 1);
    REQUIRE(MapPartitioningTestAccess::GetShardCount(layer.Get()) == 4);

    // other ids (opted in or not, existing or not) do not matter
    sMapPartitionMgr->SetForceDisabled(MapB, true);
    sMapPartitionMgr->SetForceDisabled(4000000, true);
    REQUIRE(sMapPartitionMgr->IsForceDisabled(MapB));
    REQUIRE(sMapPartitionMgr->IsForceDisabled(4000000));
    REQUIRE_FALSE(sMapPartitionMgr->IsForceDisabled(MapA));

    sMapPartitionMgr->SetForceDisabled(MapA, true);

    // Configure() does not own the switch: neither a reload nor a global disable clears it
    sMapPartitionMgr->Configure(false, "", 0, 0.0f);
    REQUIRE(sMapPartitionMgr->IsForceDisabled(MapA));
    sMapPartitionMgr->Configure(true, std::to_string(MapA) + ":2x2", 0, 400.0f);
    REQUIRE(sMapPartitionMgr->IsForceDisabled(MapA));

    fixture.Tick();
    layer.Tick();
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(layer.Get()));
    REQUIRE(FanOutTicks(map) == 0);
    REQUIRE(FanOutTicks(layer.Get()) == 0);

    {
        // a Map constructed while the switch is engaged is still built with its shards, it just
        // never fans out
        RawMap born(MapA, 2, 2);
        REQUIRE(MapPartitioningTestAccess::GetShardCount(born.Get()) == 4);
        born.Tick();
        REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(born.Get()));
        REQUIRE(FanOutTicks(born.Get()) == 0);
    }

    sMapPartitionMgr->SetForceDisabled(MapA, false);
    // clearing one id leaves the others
    REQUIRE(sMapPartitionMgr->IsForceDisabled(MapB));

    fixture.Tick();
    layer.Tick();
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(layer.Get()));
    REQUIRE(FanOutTicks(map) == 1);
    REQUIRE(FanOutTicks(layer.Get()) == 1);

    sMapPartitionMgr->SetForceDisabled(MapB, false);
    sMapPartitionMgr->SetForceDisabled(4000000, false);
    REQUIRE_FALSE(sMapPartitionMgr->IsForceDisabled(MapB));
    REQUIRE_FALSE(sMapPartitionMgr->IsForceDisabled(4000000));
}

namespace
{
    // Ticks while another thread flips the kill-switch as fast as it can; every tick must be
    // entirely fan-out (one BuildFanOutPlan, every object updated by a slot) or entirely serial.
    void RunKillSwitchToggledFromAnotherThread(uint32 ticks)
    {
        PartitionTestMap fixture(MapA, "2x2", 0);
        Map& map = fixture.GetMap();
        std::thread::id const mainThread = fixture.GetMainThread();

        std::vector<TestWorldObject*> objects;
        for (uint32 shard = 0; shard < 4; ++shard)
            objects.push_back(fixture.AddObject(fixture.ShardCenter(shard), true));
        objects.push_back(fixture.AddObject(fixture.PointNearBoundary(0, 20.0f), true));

        uint32 fanOutTicks = 0;
        uint32 serialTicks = 0;
        uint32 violations = 0;
        std::string firstViolation;
        uint32 expectedCount = 0;

        auto tickAndCheck = [&]
        {
            uint32 const epochBefore = FanOutTicks(map);
            fixture.Tick();
            ++expectedCount;

            bool const latched = MapPartitioningTestAccess::IsTickForceDisabled(map);
            ++(latched ? serialTicks : fanOutTicks);

            auto violation = [&](char const* what, uint32 index)
            {
                if (!violations++)
                    firstViolation = std::string(what) + " object " + std::to_string(index) + " tick " + std::to_string(expectedCount)
                        + (latched ? " (serial)" : " (fan-out)");
            };

            if (FanOutTicks(map) != epochBefore + (latched ? 0u : 1u))
                violation("fan-out epoch", 99);
            if (!latched && map.GetLastFanOutTickStats().ForeignCellAccesses != 0)
                violation("foreign cell access", 99);

            for (uint32 index = 0; index < objects.size(); ++index)
            {
                TestWorldObject* obj = objects[index];
                if (obj->GetUpdateCount() != expectedCount)
                    violation("update count", index);
                if (obj->GetMaxConcurrentUpdates() != 1)
                    violation("concurrent update", index);
                if (latched)
                {
                    if (obj->GetLastUpdateThread() != mainThread || obj->GetLastFanOutShard() != TestWorldObject::NoFanOutShard)
                        violation("slot update in a serial tick", index);
                }
                else if (!UpdatedByFanOut(obj))
                    violation("serial update in a fan-out tick", index);
            }
        };

        // both modes are covered deterministically before the racing part starts
        tickAndCheck();
        sMapPartitionMgr->SetForceDisabled(MapA, true);
        tickAndCheck();
        sMapPartitionMgr->SetForceDisabled(MapA, false);
        REQUIRE(fanOutTicks == 1);
        REQUIRE(serialTicks == 1);
        REQUIRE(violations == 0);

        std::atomic<bool> stop{ false };
        std::atomic<uint64> toggles{ 0 };
        std::thread toggler([&stop, &toggles]
        {
            bool value = false;
            while (!stop.load())
            {
                value = !value;
                sMapPartitionMgr->SetForceDisabled(MapA, value);
                ++toggles;
                std::this_thread::yield();
            }
        });

        for (uint32 i = 0; i < ticks; ++i)
            tickAndCheck();

        stop = true;
        toggler.join();
        sMapPartitionMgr->SetForceDisabled(MapA, false);

        INFO("fan-out ticks " << fanOutTicks << ", serial ticks " << serialTicks << ", toggles " << toggles.load());
        INFO("first violation: " << firstViolation);
        REQUIRE(violations == 0);
        REQUIRE(fanOutTicks + serialTicks == ticks + 2);

        // and the map is fully usable afterwards (the switch is cleared, latched at the next Update)
        tickAndCheck();
        tickAndCheck();
        REQUIRE(violations == 0);
        REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    }
}

TEST_CASE("Partition kill-switch: toggled from another thread every tick is entirely fan-out or entirely serial",
    "[partition][config][killswitch]")
{
#if defined(__SANITIZE_THREAD__)
    RunKillSwitchToggledFromAnotherThread(100);
#else
    RunKillSwitchToggledFromAnotherThread(300);
#endif
}

TEST_CASE("Partition kill-switch: long run toggled from another thread every tick is entirely fan-out or entirely serial",
    "[partition-hidden][config][killswitch][.stress]")
{
    RunKillSwitchToggledFromAnotherThread(4000 * StressScale());
}

// ---------------------------------------------------------------------------------------------
// Re-enabling after a disable window

TEST_CASE("Partition kill-switch: objects added while disabled fan out with consistent bookkeeping once re-enabled",
    "[partition][config][killswitch]")
{
    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* before = fixture.AddObject(fixture.ShardCenter(0), true);
    fixture.Tick();

    sMapPartitionMgr->SetForceDisabled(MapA, true);
    fixture.Tick();

    // added during the window: from the main thread, and from an update hook
    TestWorldObject* added = fixture.AddObject(fixture.ShardCenter(2), true);
    TestWorldObject* addedPassive = fixture.AddObject(Offset(fixture.ShardCenter(2), 10.0f, 10.0f));
    TestWorldObject* addedEdge = fixture.AddObject(fixture.PointNearBoundary(3, 20.0f), true);
    TestWorldObject* fromHook = fixture.CreateObject(fixture.ShardCenter(1), true);
    std::atomic<int32> hookAddResult{ -1 };
    PartitionTestMap* fixturePtr = &fixture;
    before->SetUpdateHook([fixturePtr, fromHook, &hookAddResult](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        if (hookAddResult.load() == -1)
            hookAddResult = fixturePtr->AddToMap(fromHook) ? 1 : 0;
    });

    fixture.Tick();
    REQUIRE(hookAddResult.load() == 1);
    // a serial tick has no fan-out context, so the insert was not deferred
    REQUIRE(fromHook->IsInWorld());

    // bookkeeping was maintained through the window
    REQUIRE(map.ShardOf(added) == 2);
    REQUIRE(map.ShardOf(addedPassive) == 2);
    REQUIRE(map.ShardOf(addedEdge) == 3);
    REQUIRE(map.ShardOf(fromHook) == 1);
    REQUIRE(CountStoredGameObjects(map, 0) == 1);
    REQUIRE(CountStoredGameObjects(map, 1) == 1);
    REQUIRE(CountStoredGameObjects(map, 2) == 2);
    REQUIRE(CountStoredGameObjects(map, 3) == 1);

    before->SetUpdateHook({});
    sMapPartitionMgr->SetForceDisabled(MapA, false);
    fixture.Tick();

    REQUIRE(FanOutTicks(map) == 2);
    REQUIRE(map.GetLastFanOutTickStats().Anchors == 4);
    REQUIRE(map.GetLastFanOutTickStats().Components == 4);
    REQUIRE(OnDistinctSlots({ before, added, fromHook, addedEdge }));
    REQUIRE(addedPassive->GetLastFanOutShard() == added->GetLastFanOutShard());
    for (TestWorldObject* obj : { before, added, addedPassive, addedEdge, fromHook })
        REQUIRE(map.ShardOf(obj) == fixture.ShardAt(*obj));
}

// Control for the two disable-window cases below: the very same moves, with the switch never
// engaged, end with bookkeeping and grid ownership agreeing with the new position.
TEST_CASE("Partition config: with partitioning enabled an object crossing a shard edge is re-homed at the barrier",
    "[partition][config][killswitch]")
{
    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();
    Map* mapPtr = &map;

    Position const from = fixture.ShardCenter(0);
    Position const to = fixture.ShardCenter(1);

    TestWorldObject* anchor0 = fixture.AddObject(Offset(from, 0.0f, 60.0f), true);
    TestWorldObject* anchor1 = fixture.AddObject(Offset(to, 0.0f, 60.0f), true);
    TestWorldObject* activeMover = fixture.AddObject(from, true);
    TestWorldObject* passiveMover = fixture.AddObject(Offset(from, 10.0f, 10.0f));
    Position const passiveTo = Offset(to, 10.0f, 10.0f);
    REQUIRE(map.IsGridLoaded(passiveTo));

    fixture.Tick();
    REQUIRE(UpdatedByFanOut(passiveMover));
    REQUIRE(passiveMover->GetLastFanOutShard() == anchor0->GetLastFanOutShard());
    REQUIRE(activeMover->GetLastFanOutShard() == anchor0->GetLastFanOutShard());

    RequestMove(fixture, activeMover, to);
    RequestMove(fixture, passiveMover, passiveTo);

    // Map::Update applies the queued moves; the transfer is only requested
    fixture.UpdateOnly();
    REQUIRE(IsAt(activeMover, to));
    REQUIRE(IsAt(passiveMover, passiveTo));
    REQUIRE(map.ShardOf(activeMover) == 0);
    REQUIRE(map.ShardOf(passiveMover) == 0);

    // the barrier re-homes both
    fixture.DelayedUpdateOnly();
    REQUIRE(map.ShardOf(activeMover) == 1);
    REQUIRE(map.ShardOf(passiveMover) == 1);
    REQUIRE(map.GetGameObject(activeMover->GetGUID()) == activeMover);
    REQUIRE(map.GetGameObject(passiveMover->GetGUID()) == passiveMover);
    REQUIRE(CountStoredGameObjects(map, 0) == 1);
    REQUIRE(CountStoredGameObjects(map, 1) == 3);

    // seen from anchor0's slot, the moved object is now off limits; from anchor1's it is its own
    std::atomic<int32> unsafeFromSlot0{ -1 };
    std::atomic<int32> unsafeFromSlot1{ -1 };
    anchor0->SetUpdateHook([mapPtr, passiveMover, &unsafeFromSlot0](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        unsafeFromSlot0 = mapPtr->IsUnsafeForCurrentThreadToTouch(passiveMover) ? 1 : 0;
    });
    anchor1->SetUpdateHook([mapPtr, passiveMover, &unsafeFromSlot1](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        unsafeFromSlot1 = mapPtr->IsUnsafeForCurrentThreadToTouch(passiveMover) ? 1 : 0;
    });

    fixture.Tick();
    REQUIRE(OnDistinctSlots({ anchor0, anchor1 }));
    REQUIRE(activeMover->GetLastFanOutShard() == anchor1->GetLastFanOutShard());
    REQUIRE(passiveMover->GetLastFanOutShard() == anchor1->GetLastFanOutShard());
    REQUIRE(unsafeFromSlot0.load() == 1);
    REQUIRE(unsafeFromSlot1.load() == 0);
}

TEST_CASE("MP/F62 MP-052 an active object that crossed a shard edge while the kill-switch was engaged is re-homed once re-enabled",
    "[partition][config][killswitch]")
{
    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();

    Position const from = fixture.ShardCenter(0);
    Position const to = fixture.ShardCenter(1);
    TestWorldObject* mover = fixture.AddObject(from, true);

    fixture.Tick();
    REQUIRE(UpdatedByFanOut(mover));

    sMapPartitionMgr->SetForceDisabled(MapA, true);
    fixture.Tick();

    RequestMove(fixture, mover, to);
    fixture.Tick();
    fixture.Tick();
    REQUIRE(IsAt(mover, to));
    REQUIRE(mover->IsInWorld());
    REQUIRE(fixture.ShardAt(*mover) == 1);
    // no transfer is queued while the switch is engaged
    REQUIRE(map.ShardOf(mover) == 0);

    sMapPartitionMgr->SetForceDisabled(MapA, false);
    fixture.Tick();
    fixture.Tick();
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(mover->GetUpdateCount() == 6);

    // MP-052: the first Map::Update with the switch released resyncs the bookkeeping
    REQUIRE(map.ShardOf(mover) == 1);
    REQUIRE(UpdatedByFanOut(mover));
    REQUIRE(CountStoredGameObjects(map, 0) == 0);
    REQUIRE(CountStoredGameObjects(map, 1) == 1);
    REQUIRE(map.GetGameObject(mover->GetGUID()) == mover);
}

TEST_CASE("MP/F56 after a disable window the cross-thread guard follows the slot that really updates the object",
    "[partition][config][killswitch]")
{
    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();
    Map* mapPtr = &map;

    Position const from = fixture.ShardCenter(0);
    Position const to = fixture.ShardCenter(1);

    TestWorldObject* anchor0 = fixture.AddObject(from, true);
    TestWorldObject* anchor1 = fixture.AddObject(to, true);
    // an ordinary inactive object, updated through anchor cell visits only
    TestWorldObject* mover = fixture.AddObject(Offset(from, 10.0f, 10.0f));
    Position const moverTo = Offset(to, 10.0f, 10.0f);
    REQUIRE(map.IsGridLoaded(moverTo));

    fixture.Tick();
    REQUIRE(mover->GetLastFanOutShard() == anchor0->GetLastFanOutShard());

    sMapPartitionMgr->SetForceDisabled(MapA, true);
    fixture.Tick();

    RequestMove(fixture, mover, moverTo);
    fixture.Tick();
    fixture.Tick();
    REQUIRE(IsAt(mover, moverTo));
    REQUIRE(mover->IsInWorld());

    sMapPartitionMgr->SetForceDisabled(MapA, false);

    std::atomic<int32> unsafeFromSlot0{ -1 };
    std::atomic<int32> unsafeFromSlot1{ -1 };
    anchor0->SetUpdateHook([mapPtr, mover, &unsafeFromSlot0](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        unsafeFromSlot0 = mapPtr->IsUnsafeForCurrentThreadToTouch(mover) ? 1 : 0;
    });
    anchor1->SetUpdateHook([mapPtr, mover, &unsafeFromSlot1](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        unsafeFromSlot1 = mapPtr->IsUnsafeForCurrentThreadToTouch(mover) ? 1 : 0;
    });

    fixture.Tick();

    // the object lives in anchor1's grids, so anchor1's slot is the one that updates it ...
    REQUIRE(OnDistinctSlots({ anchor0, anchor1 }));
    REQUIRE(mover->GetUpdateCount() == 5);
    REQUIRE(mover->GetLastFanOutShard() == anchor1->GetLastFanOutShard());
    REQUIRE(mover->GetLastUpdateThread() == anchor1->GetLastUpdateThread());
    // ... and the guard answers by grid ownership: off limits for anchor0's slot, own for anchor1's
    REQUIRE(unsafeFromSlot0.load() == 1);
    REQUIRE(unsafeFromSlot1.load() == 0);
    // MP-052 also brought the bookkeeping back in line
    REQUIRE(map.ShardOf(mover) == 1);
}

TEST_CASE("Partition kill-switch: after a disable window the next grid change with the switch cleared leaves bookkeeping correct",
    "[partition][config][killswitch]")
{
    PartitionTestMap fixture(MapA, "2x2", 0);
    Map& map = fixture.GetMap();

    Position const from = fixture.ShardCenter(0);
    Position const to = fixture.ShardCenter(1);
    TestWorldObject* mover = fixture.AddObject(from, true);

    sMapPartitionMgr->SetForceDisabled(MapA, true);
    fixture.Tick();
    RequestMove(fixture, mover, to);
    fixture.Tick();
    REQUIRE(IsAt(mover, to));

    sMapPartitionMgr->SetForceDisabled(MapA, false);
    fixture.Tick();

    // into another grid of shard 1 (the transfer check only runs on a grid change)
    Position const further = Offset(to, 1.5f * SIZE_OF_GRIDS, 0.0f);
    REQUIRE(fixture.ShardAt(further) == 1);
    REQUIRE(Trinity::ComputeGridCoord(further.GetPositionX(), further.GetPositionY()).x_coord
        != Trinity::ComputeGridCoord(to.GetPositionX(), to.GetPositionY()).x_coord);
    RequestMove(fixture, mover, further);
    fixture.Tick();
    REQUIRE(IsAt(mover, further));
    REQUIRE(map.ShardOf(mover) == 1);
    REQUIRE(CountStoredGameObjects(map, 0) == 0);
    REQUIRE(CountStoredGameObjects(map, 1) == 1);

    fixture.Tick();
    REQUIRE(UpdatedByFanOut(mover));
    REQUIRE(map.GetLastFanOutTickStats().SpilledAnchors == 0);
}

// ---------------------------------------------------------------------------------------------
// The two zero-behaviour-change paths

TEST_CASE("Partition config: a map id that is not opted in is a plain single-shard map", "[partition][config]")
{
    // another id is opted in, partitioning is globally enabled, min population is 0
    auto variant = GENERATE(as<std::string>{}, "", "1x1");
    CAPTURE(variant);

    PartitionTestMap fixture(MapA, variant, 0, 400.0f);
    Map& map = fixture.GetMap();
    std::thread::id const mainThread = fixture.GetMainThread();

    REQUIRE(sMapPartitionMgr->IsEnabled());
    REQUIRE(fixture.GetShardCount() == 1);
    REQUIRE(map.GetObjectsStoreShardCount() == 1);
    // the only difference between the two variants: a 1x1 entry does cache a (one range) layout
    REQUIRE((MapPartitioningTestAccess::GetCachedLayout(map) != nullptr) == (variant == "1x1"));

    // positions that would be four shards and a line neighbour on a 2x2 map
    std::vector<TestWorldObject*> objects;
    objects.push_back(fixture.AddObject(-8500.0f, -8500.0f, true));
    objects.push_back(fixture.AddObject(8500.0f, -8500.0f, true));
    objects.push_back(fixture.AddObject(-8500.0f, 8500.0f, true));
    objects.push_back(fixture.AddObject(8500.0f, 8500.0f, true));
    objects.push_back(fixture.AddObject(10.0f, 8500.0f, true));
    objects.push_back(fixture.AddObject(-8490.0f, -8490.0f, false));

    for (TestWorldObject* obj : objects)
    {
        REQUIRE(map.ShardOf(obj) == 0);
        REQUIRE(map.GetPartitionIndexForObject(obj) == 0);
        REQUIRE_FALSE(map.IsNearPartitionBoundary(obj->GetPositionX(), obj->GetPositionY(), 400.0f));
    }
    REQUIRE(CountStoredGameObjects(map, 0) == objects.size());
    REQUIRE_FALSE(map.IsCrossPartition(objects[0], objects[3]));

    for (uint32 tick = 1; tick <= 5; ++tick)
    {
        // the kill-switch is irrelevant on such a map, in either position
        sMapPartitionMgr->SetForceDisabled(MapA, tick == 3);
        fixture.Tick();

        CAPTURE(tick);
        REQUIRE(FanOutTicks(map) == 0);
        for (TestWorldObject* obj : objects)
        {
            REQUIRE(obj->GetUpdateCount() == tick);
            REQUIRE(obj->GetLastUpdateThread() == mainThread);
            REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
            REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
        }
    }

    // even a thread that claims to be a slot worker gets "safe" for everything, and its
    // inserts are not deferred
    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(objects[3]));
        REQUIRE_FALSE(map.IsCrossPartition(objects[0], objects[3]));
        REQUIRE_FALSE(map.WouldDeferAddToMapAt(8500.0f, 8510.0f));
        TestWorldObject* late = fixture.CreateObject(8500.0f, 8510.0f);
        REQUIRE(fixture.AddToMap(late));
        REQUIRE(late->IsInWorld());
    }

    // cross-"boundary" movement needs no transfer and queues no barrier work
    RequestMove(fixture, objects[0], Position(8500.0f, -8400.0f, 0.0f, 0.0f));
    fixture.UpdateOnly();
    REQUIRE(objects[0]->GetPositionX() == 8500.0f);
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    REQUIRE(map.ShardOf(objects[0]) == 0);
}

namespace
{
    // What one object looked like while a fixed scenario ran on a map that must not fan out.
    struct ObjectTrace
    {
        std::vector<uint32> UpdateCountAfterTick;
        bool EveryUpdateOnMainThread = true;
        bool EveryUpdateWithoutFanOutShard = true;
        uint32 MaxConcurrentUpdates = 0;
        bool Alive = false;
        bool InWorld = false;
        float X = 0.0f;
        float Y = 0.0f;

        bool operator==(ObjectTrace const& right) const
        {
            return UpdateCountAfterTick == right.UpdateCountAfterTick && EveryUpdateOnMainThread == right.EveryUpdateOnMainThread
                && EveryUpdateWithoutFanOutShard == right.EveryUpdateWithoutFanOutShard && MaxConcurrentUpdates == right.MaxConcurrentUpdates
                && Alive == right.Alive && InWorld == right.InWorld && X == right.X && Y == right.Y;
        }
    };

    struct ScenarioTrace
    {
        std::vector<ObjectTrace> Objects;
        uint32 FanOutTicks = 0;
        uint32 FarCallbackRuns = 0;
        bool FarCallbackOnMainThread = false;
        bool HookAddSucceededImmediately = false;
        size_t AliveObjects = 0;
        size_t ActiveNonPlayers = 0;
        size_t StoredGameObjects = 0;
    };

    enum ScenarioObject : uint32
    {
        SCN_ACTIVE_SW       = 0,    // active, removes nothing, queues a far callback on tick 1
        SCN_ACTIVE_SE       = 1,    // active, adds SCN_HOOK_ADDED on tick 2, is moved across x == 0 before tick 3
        SCN_ACTIVE_EDGE     = 2,    // active, 100 yards from the x == 0 line
        SCN_PASSIVE_NEAR    = 3,    // inactive, in SCN_ACTIVE_SW's cell area
        SCN_PASSIVE_LONELY  = 4,    // inactive, far from every active object: never updated
        SCN_SELF_REMOVER    = 5,    // active, puts itself on the remove list on tick 2
        SCN_HOOK_ADDED      = 6,    // inactive, created before the run, added to the map by a hook
        SCN_COUNT
    };

    constexpr uint32 ScenarioTicks = 4;

    // Same world coordinates, same actions, whatever the layout: the only thing that varies
    // between runs is how the map was configured.
    ScenarioTrace RunSerialScenario(PartitionTestMap& fixture)
    {
        Map& map = fixture.GetMap();
        Map* mapPtr = &map;
        PartitionTestMap* fixturePtr = &fixture;
        std::thread::id const mainThread = fixture.GetMainThread();

        ScenarioTrace trace;
        trace.Objects.resize(SCN_COUNT);

        std::vector<TestWorldObject*> objects(SCN_COUNT);
        objects[SCN_ACTIVE_SW] = fixture.AddObject(-8500.0f, -8500.0f, true);
        objects[SCN_ACTIVE_SE] = fixture.AddObject(8500.0f, -8500.0f, true);
        objects[SCN_ACTIVE_EDGE] = fixture.AddObject(100.0f, 8500.0f, true);
        objects[SCN_PASSIVE_NEAR] = fixture.AddObject(-8490.0f, -8490.0f, false);
        objects[SCN_PASSIVE_LONELY] = fixture.AddObject(-8500.0f, 8500.0f, false);
        objects[SCN_SELF_REMOVER] = fixture.AddObject(8500.0f, 8500.0f, true);
        objects[SCN_HOOK_ADDED] = fixture.CreateObject(8500.0f, -8440.0f, false);

        std::vector<ObjectGuid> guids;
        for (TestWorldObject* obj : objects)
            guids.push_back(obj->GetGUID());

        // written from hooks; on a correct run every hook is on the main thread, but they are
        // atomics so that a wrong run is reported instead of racing
        std::vector<std::atomic<uint32>> offMainThread(SCN_COUNT);
        std::vector<std::atomic<uint32>> withFanOutShard(SCN_COUNT);
        // counted here and not read from the object: one of them is deleted half way
        std::vector<std::atomic<uint32>> updates(SCN_COUNT);
        std::atomic<uint32> tickNumber{ 0 };
        std::atomic<uint32> farCallbackRuns{ 0 };
        std::atomic<uint32> farCallbackOffMain{ 0 };
        std::atomic<int32> hookAddInWorld{ -1 };
        TestWorldObject* toAdd = objects[SCN_HOOK_ADDED];

        for (uint32 index = 0; index < SCN_COUNT; ++index)
        {
            objects[index]->SetUpdateHook([=, &offMainThread, &withFanOutShard, &updates, &tickNumber, &farCallbackRuns, &farCallbackOffMain,
                &hookAddInWorld](TestWorldObject& self, uint32 /*diff*/)
            {
                ++updates[index];
                if (std::this_thread::get_id() != mainThread)
                    ++offMainThread[index];
                if (mapPtr->CurrentFanOutShardForThisMap().has_value() || Map::IsAnyFanOutInProgressOnThisThread())
                    ++withFanOutShard[index];

                uint32 const tick = tickNumber.load();
                if (index == SCN_ACTIVE_SW && tick == 1)
                {
                    mapPtr->AddFarSpellCallback([mainThread, &farCallbackRuns, &farCallbackOffMain](Map* /*map*/)
                    {
                        ++farCallbackRuns;
                        if (std::this_thread::get_id() != mainThread)
                            ++farCallbackOffMain;
                    });
                }
                else if (index == SCN_ACTIVE_SE && tick == 2)
                {
                    bool const added = fixturePtr->AddToMap(toAdd);
                    hookAddInWorld = (added && toAdd->IsInWorld()) ? 1 : 0;
                }
                else if (index == SCN_SELF_REMOVER && tick == 2)
                    mapPtr->AddObjectToRemoveList(&self);
            });
        }

        for (uint32 tick = 1; tick <= ScenarioTicks; ++tick)
        {
            tickNumber = tick;
            if (tick == 3)
                RequestMove(fixture, objects[SCN_ACTIVE_SE], Position(-8000.0f, -8500.0f, 0.0f, 0.0f));

            fixture.Tick();

            // whether an object inserted into a cell during that cell's own visit is still
            // reached in the same tick is not what this test is about
            if (tick == 2)
                updates[SCN_HOOK_ADDED] = 0;

            for (uint32 index = 0; index < SCN_COUNT; ++index)
                trace.Objects[index].UpdateCountAfterTick.push_back(updates[index].load());
        }

        for (uint32 index = 0; index < SCN_COUNT; ++index)
        {
            ObjectTrace& out = trace.Objects[index];
            out.EveryUpdateOnMainThread = offMainThread[index].load() == 0;
            out.EveryUpdateWithoutFanOutShard = withFanOutShard[index].load() == 0;
            out.Alive = fixture.IsAlive(guids[index]);
            if (out.Alive)
            {
                out.MaxConcurrentUpdates = objects[index]->GetMaxConcurrentUpdates();
                out.InWorld = objects[index]->IsInWorld();
                out.X = objects[index]->GetPositionX();
                out.Y = objects[index]->GetPositionY();
            }
        }

        trace.FanOutTicks = FanOutTicks(map);
        trace.FarCallbackRuns = farCallbackRuns.load();
        trace.FarCallbackOnMainThread = farCallbackOffMain.load() == 0;
        trace.HookAddSucceededImmediately = hookAddInWorld.load() == 1;
        trace.AliveObjects = fixture.GetAliveObjectCount();
        trace.ActiveNonPlayers = MapPartitioningTestAccess::GetActiveNonPlayersSize(map);
        trace.StoredGameObjects = map.GetObjectsStoreSize<GameObject>();
        return trace;
    }

    struct SerialVariant
    {
        char const* Name;
        char const* Layout;
        uint32 MinPopulation;
        bool KillSwitch;
    };
}

TEST_CASE("Partition config: not opted in and opted in below the population threshold behave identically object by object",
    "[partition][config]")
{
    // absolute expectations, taken from the map that has nothing to do with partitioning
    ScenarioTrace reference;
    {
        PartitionTestMap fixture(MapA, "", 0);
        reference = RunSerialScenario(fixture);
    }

    REQUIRE(reference.FanOutTicks == 0);
    REQUIRE(reference.FarCallbackRuns == 1);
    REQUIRE(reference.FarCallbackOnMainThread);
    REQUIRE(reference.HookAddSucceededImmediately);
    REQUIRE(reference.AliveObjects == SCN_COUNT - 1);
    REQUIRE(reference.ActiveNonPlayers == 3);
    REQUIRE(reference.StoredGameObjects == SCN_COUNT - 1);
    REQUIRE(reference.Objects[SCN_ACTIVE_SW].UpdateCountAfterTick == std::vector<uint32>{ 1, 2, 3, 4 });
    REQUIRE(reference.Objects[SCN_ACTIVE_SE].UpdateCountAfterTick == std::vector<uint32>{ 1, 2, 3, 4 });
    REQUIRE(reference.Objects[SCN_ACTIVE_EDGE].UpdateCountAfterTick == std::vector<uint32>{ 1, 2, 3, 4 });
    REQUIRE(reference.Objects[SCN_PASSIVE_NEAR].UpdateCountAfterTick == std::vector<uint32>{ 1, 2, 3, 4 });
    REQUIRE(reference.Objects[SCN_PASSIVE_LONELY].UpdateCountAfterTick == std::vector<uint32>{ 0, 0, 0, 0 });
    // updated on ticks 1 and 2, deleted by the barrier of tick 2
    REQUIRE(reference.Objects[SCN_SELF_REMOVER].UpdateCountAfterTick == std::vector<uint32>{ 1, 2, 2, 2 });
    REQUIRE_FALSE(reference.Objects[SCN_SELF_REMOVER].Alive);
    // in the world from tick 2; SCN_ACTIVE_SE (its only activator) moves away during tick 3
    REQUIRE(reference.Objects[SCN_HOOK_ADDED].UpdateCountAfterTick == std::vector<uint32>{ 0, 0, 1, 1 });
    REQUIRE(reference.Objects[SCN_HOOK_ADDED].InWorld);
    REQUIRE(reference.Objects[SCN_ACTIVE_SE].X == -8000.0f);
    REQUIRE(reference.Objects[SCN_ACTIVE_SE].Y == -8500.0f);
    for (uint32 index = 0; index < SCN_COUNT; ++index)
    {
        CAPTURE(index);
        REQUIRE(reference.Objects[index].EveryUpdateOnMainThread);
        REQUIRE(reference.Objects[index].EveryUpdateWithoutFanOutShard);
        REQUIRE(reference.Objects[index].MaxConcurrentUpdates <= 1);
    }

    SerialVariant const variants[] =
    {
        { "1x1 entry",                          "1x1",   0, false },
        { "2x2 below min population",           "2x2",   1, false },
        { "3x3 below min population",           "3x3",   1, false },
        { "8x8 below min population",           "8x8",   1, false },
        { "2x2 kill-switch engaged",            "2x2",   0, true  },
    };

    for (SerialVariant const& variant : variants)
    {
        CAPTURE(variant.Name);
        ScenarioTrace trace;
        {
            PartitionTestMap fixture(MapA, variant.Layout, variant.MinPopulation);
            if (variant.KillSwitch)
                sMapPartitionMgr->SetForceDisabled(MapA, true);
            trace = RunSerialScenario(fixture);
        }

        CHECK(trace.FanOutTicks == reference.FanOutTicks);
        CHECK(trace.FarCallbackRuns == reference.FarCallbackRuns);
        CHECK(trace.FarCallbackOnMainThread == reference.FarCallbackOnMainThread);
        CHECK(trace.HookAddSucceededImmediately == reference.HookAddSucceededImmediately);
        CHECK(trace.AliveObjects == reference.AliveObjects);
        CHECK(trace.ActiveNonPlayers == reference.ActiveNonPlayers);
        CHECK(trace.StoredGameObjects == reference.StoredGameObjects);
        for (uint32 index = 0; index < SCN_COUNT; ++index)
        {
            CAPTURE(index);
            CHECK(trace.Objects[index].UpdateCountAfterTick == reference.Objects[index].UpdateCountAfterTick);
            CHECK(trace.Objects[index] == reference.Objects[index]);
        }
    }
}

TEST_CASE("Partition config: what does differ between a map that is not opted in and one below the population threshold",
    "[partition][config]")
{
    // The serial update path is shared, but an opted-in map below the threshold is still a
    // sharded map: its containers are split and its bookkeeping is per shard. The thread guards
    // are inert, because no thread ever carries a fan-out context.
    PartitionTestMap fixture(MapA, "2x2", 1, 400.0f);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(3), true);

    fixture.Tick();

    REQUIRE(FanOutTicks(map) == 0);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(fixture.GetShardCount() == 4);
    REQUIRE(map.ShardOf(a) == 0);
    REQUIRE(map.ShardOf(b) == 3);
    REQUIRE(CountStoredGameObjects(map, 0) == 1);
    REQUIRE(CountStoredGameObjects(map, 3) == 1);
    REQUIRE_FALSE(map.IsCrossPartition(a, b));
    REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(b));
    REQUIRE(a->GetLastUpdateThread() == fixture.GetMainThread());
    REQUIRE(b->GetLastUpdateThread() == fixture.GetMainThread());

    // crossing a shard edge still re-homes the object through the barrier queue
    RequestMove(fixture, a, fixture.ShardCenter(1));
    fixture.UpdateOnly();
    REQUIRE(map.ShardOf(a) == 0);
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
    REQUIRE(map.ShardOf(a) == 1);
}

// ---------------------------------------------------------------------------------------------
// Many shards

TEST_CASE("Partition config: a layout beyond the per-axis or per-map partition limit is rejected and the map stays single-shard",
    "[partition][config]")
{
    // MAX_MAP_PARTITIONS_PER_AXIS (21) and MAX_MAP_PARTITIONS_PER_MAP (64), MapPartitioning.h
    auto layout = GENERATE(as<std::string>{}, "16x16", "22x1", "1x22", "9x8", "65x1");
    CAPTURE(layout);

    PartitionTestMap fixture(MapA, layout, 0);
    REQUIRE(sMapPartitionMgr->GetLayout(MapA) == nullptr);
    REQUIRE(fixture.GetShardCount() == 1);
    REQUIRE(MapPartitioningTestAccess::GetCachedLayout(fixture.GetMap()) == nullptr);

    TestWorldObject* obj = fixture.AddObject(Position(100.0f, 100.0f, 0.0f, 0.0f), true);
    fixture.Tick();
    REQUIRE(FanOutTicks(fixture.GetMap()) == 0);
    REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
}

TEST_CASE("Partition config: an 8x8 layout runs one anchor per shard as 64 components on 64 distinct slots",
    "[partition][config]")
{
    // the largest legal square layout: shards 8 grids wide, so shard centre anchors leave 4 unowned
    // grids between their footprints (more than the 3 grid gap) and stay separate components
    PartitionTestMap fixture(MapA, "8x8", 0);
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    REQUIRE(shardCount == 64);
    REQUIRE(map.GetObjectsStoreShardCount() == 64);

    std::vector<TestWorldObject*> objects;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        Position const center = fixture.ShardCenter(shard);
        REQUIRE(fixture.ShardAt(center) == shard);
        objects.push_back(fixture.AddObject(center, true));
    }

    for (uint32 tick = 1; tick <= 2; ++tick)
    {
        fixture.Tick();

        CAPTURE(tick);
        Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
        REQUIRE(stats.SlotMicros.size() == 64);
        REQUIRE(stats.Anchors == 64);
        REQUIRE(stats.Components == 64);
        REQUIRE(stats.SlotsUsed == 64);
        REQUIRE(stats.ForeignCellAccesses == 0);
        REQUIRE(OnDistinctSlots(objects));
        uint32 wrong = 0;
        for (uint32 shard = 0; shard < shardCount; ++shard)
            if (objects[shard]->GetUpdateCount() != tick || objects[shard]->GetMaxConcurrentUpdates() != 1 || map.ShardOf(objects[shard]) != shard)
                ++wrong;
        REQUIRE(wrong == 0);
    }

    // and the kill-switch works on it like on any other layout
    sMapPartitionMgr->SetForceDisabled(MapA, true);
    fixture.Tick();
    uint32 notSerial = 0;
    for (TestWorldObject* obj : objects)
        if (obj->GetUpdateCount() != 3 || obj->GetLastUpdateThread() != fixture.GetMainThread()
            || obj->GetLastFanOutShard() != TestWorldObject::NoFanOutShard)
            ++notSerial;
    REQUIRE(notSerial == 0);
}

TEST_CASE("Partition config: a 21x1 layout packs anchors 3 to 4 grids apart into one component on one slot",
    "[partition][config]")
{
    // the largest legal per-axis split: columns 3 or 4 grids wide, so neighbouring shard centre
    // anchors' footprints touch and the whole row chains into one component
    PartitionTestMap fixture(MapA, "21x1", 0);
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    REQUIRE(shardCount == 21);

    std::vector<TestWorldObject*> objects;
    for (uint32 shard = 0; shard < shardCount; ++shard)
        objects.push_back(fixture.AddObject(fixture.ShardCenter(shard), true));

    fixture.Tick();

    Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
    REQUIRE(stats.SlotMicros.size() == 21);
    REQUIRE(stats.Anchors == 21);
    REQUIRE(stats.Components == 1);
    REQUIRE(stats.LargestComponentAnchors == 21);
    REQUIRE(stats.SlotsUsed == 1);
    REQUIRE(stats.ForeignCellAccesses == 0);
    for (TestWorldObject* obj : objects)
    {
        REQUIRE(obj->GetUpdateCount() == 1);
        REQUIRE(UpdatedByFanOut(obj));
        REQUIRE(obj->GetLastFanOutShard() == objects[0]->GetLastFanOutShard());
    }
}

TEST_CASE("Partition config: non-square and uneven layouts construct tick and fan out with the expected components",
    "[partition][config]")
{
    struct Shape
    {
        char const* Layout;
        uint32 Shards;
        uint32 Components; // one anchor per shard centre; with the 3 grid gap shards 4 grids wide chain into one component
    };

    auto shape = GENERATE(Shape{ "16x1", 16, 1 }, Shape{ "1x16", 16, 1 }, Shape{ "3x5", 15, 15 }, Shape{ "2x1", 2, 2 }, Shape{ "5x7", 35, 35 });
    CAPTURE(shape.Layout);

    PartitionTestMap fixture(MapB, shape.Layout, 0);
    Map& map = fixture.GetMap();
    REQUIRE(fixture.GetShardCount() == shape.Shards);

    std::vector<TestWorldObject*> objects;
    for (uint32 shard = 0; shard < shape.Shards; ++shard)
        objects.push_back(fixture.AddObject(fixture.ShardCenter(shard), true));

    fixture.Tick();
    fixture.Tick();

    Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
    REQUIRE(stats.SlotMicros.size() == shape.Shards);
    REQUIRE(stats.Components == shape.Components);
    REQUIRE(stats.SlotsUsed == shape.Components);
    REQUIRE(stats.ForeignCellAccesses == 0);
    for (uint32 shard = 0; shard < shape.Shards; ++shard)
    {
        CAPTURE(shard);
        REQUIRE(fixture.ShardAt(*objects[shard]) == shard);
        REQUIRE(map.ShardOf(objects[shard]) == shard);
        REQUIRE(objects[shard]->GetUpdateCount() == 2);
        REQUIRE(UpdatedByFanOut(objects[shard]));
        REQUIRE(objects[shard]->GetMaxConcurrentUpdates() == 1);
    }
    if (shape.Components == shape.Shards)
        REQUIRE(OnDistinctSlots(objects));
    REQUIRE(CountStoredGameObjects(map, shape.Shards - 1) == 1);
}

// ---------------------------------------------------------------------------------------------
// What the Map constructor looks at (review findings F59 / F93)

// Map::Map (Map.cpp) partitions an id with a configured layout when its MapEntry is an open-world
// map (MP-049; the instance-type side is pinned by PartitionRegression.cpp's MP/F59 MP/F93 case).
// This case pins that instance id, difficulty and layer play no role.
TEST_CASE("MP/F59 pin: the Map constructor partitions on the map id alone whatever the instance id difficulty or layer",
    "[partition][config]")
{
    PartitionTestMap fixture(MapC, "2x2", 0);
    REQUIRE(sMapStore.AssertEntry(MapC)->InstanceType == MAP_COMMON);

    struct Identity
    {
        uint32 InstanceId;
        Difficulty SpawnMode;
        uint32 LayerId;
    };

    Identity const identities[] =
    {
        { 0,    DIFFICULTY_NONE,    0 },
        { 1,    DIFFICULTY_NONE,    1 },
        { 4242, DIFFICULTY_NORMAL,  0 },
        { 77,   DIFFICULTY_HEROIC,  3 },
    };

    for (Identity const& identity : identities)
    {
        CAPTURE(identity.InstanceId, identity.LayerId);
        std::unique_ptr<Map> map = std::make_unique<Map>(MapC, time_t(300000), identity.InstanceId, identity.SpawnMode, identity.LayerId);
        CHECK(MapPartitioningTestAccess::GetShardCount(*map) == 4);
        CHECK(map->GetObjectsStoreShardCount() == 4);
        CHECK(MapPartitioningTestAccess::GetCachedLayout(*map) != nullptr);

        map->Update(1);
        map->DelayedUpdate(1);
        // the fan-out branch was taken
        CHECK(FanOutTicks(*map) == 1);
        map->UnloadAll();
    }

    // the manager hands out a layout for any id it was given, existing in Map.db2 or not
    sMapPartitionMgr->Configure(true, "4000001:2x2", 0, 400.0f);
    REQUIRE(sMapStore.LookupEntry(4000001) == nullptr);
    REQUIRE(sMapPartitionMgr->GetLayout(4000001) != nullptr);
}
