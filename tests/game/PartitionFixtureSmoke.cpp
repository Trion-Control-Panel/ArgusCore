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

#include "PartitionTestFixture.h"
#include "World.h"
#include <chrono>
#include <set>

// Proves the shared fixture itself (PartitionTestFixture.h) works. Doubles as usage reference.

namespace
{
    // Lets N update hooks wait for each other, so that N interior objects are provably inside
    // Update() at the same time (and therefore on N different threads). Times out instead of
    // hanging the suite if the map were to dispatch them serially.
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
}

TEST_CASE("Partition fixture: map constructs with the configured layout and destructs", "[partition][fixture]")
{
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0, 400.0f, 100.0f);
        Map& map = fixture.GetMap();

        REQUIRE(map.GetId() == PartitionTestMap::FirstMapId);
        REQUIRE(fixture.GetShardCount() == 4);
        REQUIRE(map.GetObjectsStoreShardCount() == 4);
        REQUIRE(MapPartitioningTestAccess::GetCachedLayout(map) != nullptr);
        REQUIRE(MapPartitioningTestAccess::GetCachedLayout(map)->GetPartitionCount() == 4);
        REQUIRE(MapPartitioningTestAccess::GetCachedHaloWidth(map) == 400.0f);
        REQUIRE(MapPartitioningTestAccess::GetCachedMinPopulationForFanout(map) == 0);
        REQUIRE(map.GetVisibilityRange() == 100.0f);
        REQUIRE_FALSE(MapPartitioningTestAccess::IsFanOutOwnershipLive(map));

        // an empty partitioned map survives ticking
        fixture.Tick();
        fixture.Tick(1000);
    }

    // teardown left the globals pristine
    REQUIRE_FALSE(sMapPartitionMgr->IsEnabled());
    REQUIRE(sMapPartitionMgr->GetLayout(PartitionTestMap::FirstMapId) == nullptr);
    REQUIRE_FALSE(sMapPartitionMgr->IsForceDisabled(PartitionTestMap::FirstMapId));
}

TEST_CASE("Partition fixture: shard count follows the layout string", "[partition][fixture]")
{
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 1, "3x3");
        REQUIRE(fixture.GetShardCount() == 9);
    }
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 1, "4x2");
        REQUIRE(fixture.GetShardCount() == 8);
    }
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 1, "1x1");
        REQUIRE(fixture.GetShardCount() == 1);
    }
    {
        // not opted in at all
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 1, "");
        REQUIRE(fixture.GetShardCount() == 1);
        REQUIRE(MapPartitioningTestAccess::GetCachedLayout(fixture.GetMap()) == nullptr);
    }
}

TEST_CASE("Partition fixture: only one fixture at a time and only reserved map ids", "[partition][fixture]")
{
    PartitionTestMap fixture;
    REQUIRE_THROWS_AS(PartitionTestMap(PartitionTestMap::FirstMapId + 2), std::logic_error);
    REQUIRE_THROWS_AS(PartitionTestMap(0), std::logic_error);
}

TEST_CASE("Partition fixture: objects land in the shard their position belongs to", "[partition][fixture]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    std::vector<TestWorldObject*> objects;
    for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
    {
        Position center = fixture.ShardCenter(shard);
        CAPTURE(shard, center.GetPositionX(), center.GetPositionY());
        REQUIRE(fixture.ShardAt(center) == shard);

        TestWorldObject* obj = fixture.AddObject(center);
        objects.push_back(obj);
        REQUIRE(obj->IsInWorld());
        REQUIRE(obj->IsInGrid());
        REQUIRE(obj->FindMap() == &map);
        REQUIRE(map.ShardOf(obj) == shard);
        REQUIRE(map.GetPartitionIndexForObject(obj) == shard);
        REQUIRE(MapPartitioningTestAccess::HasObjectShardIndex(map, obj->GetGUID()));
        REQUIRE(map.GetGameObject(obj->GetGUID()) == obj);
        REQUIRE(map.GetObjectsStoreShard(shard).Size<GameObject>() == 1);

        // points near the shard's inner edge still belong to it
        REQUIRE(fixture.ShardAt(fixture.PointNearBoundary(shard, 1.0f)) == shard);
        REQUIRE(fixture.ShardAt(fixture.PointNearBoundary(shard, 600.0f)) == shard);

        // geometry helpers agree with the grid maths
        GridCoord grid = PartitionTestMap::GridAt(center);
        Position gridCenter = PartitionTestMap::GridCenter(grid.x_coord, grid.y_coord);
        REQUIRE(PartitionTestMap::GridAt(gridCenter) == grid);
    }

    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 4);
    REQUIRE(fixture.GetAliveObjectCount() == 4);
    // off a fan-out worker nothing is ever cross-partition (round 10: ownership, not layout shards)
    REQUIRE_FALSE(map.IsCrossPartition(objects[0], objects[1]));
    REQUIRE_FALSE(map.IsCrossPartition(objects[0], objects[0]));

    // remove / re-add / destroy
    TestWorldObject* first = objects[0];
    ObjectGuid firstGuid = first->GetGUID();
    fixture.RemoveFromMap(first);
    REQUIRE_FALSE(first->IsInWorld());
    REQUIRE_FALSE(first->IsInGrid());
    REQUIRE(first->FindMap() == nullptr);
    REQUIRE(fixture.IsAlive(firstGuid));
    REQUIRE_FALSE(MapPartitioningTestAccess::HasObjectShardIndex(map, firstGuid));
    REQUIRE(map.GetGameObject(firstGuid) == nullptr);

    REQUIRE(fixture.AddToMap(first));
    REQUIRE(first->IsInWorld());
    REQUIRE(map.ShardOf(first) == 0);

    fixture.DestroyObject(first);
    REQUIRE_FALSE(fixture.IsAlive(firstGuid));
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 3);
    REQUIRE(fixture.GetAliveObjectCount() == 3);

    // an object that was created but never added is cleaned up by the fixture as well
    fixture.CreateObject(fixture.ShardCenter(2), true);
}

TEST_CASE("Partition fixture: one fan-out tick updates every object once with far-apart anchors on distinct concurrent slots", "[partition][fixture]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    std::thread::id const mainThread = std::this_thread::get_id();
    REQUIRE(fixture.GetMainThread() == mainThread);

    // one anchor per shard centre: 16 grids apart, so 4 components packed onto 4 slots
    Rendezvous rendezvous(shardCount);

    std::vector<TestWorldObject*> anchors;
    std::vector<TestWorldObject*> passive;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(shard), true);
        obj->SetUpdateHook([&rendezvous](TestWorldObject& /*self*/, uint32 /*diff*/) { rendezvous.ArriveAndWait(); });
        anchors.push_back(obj);

        // an inactive object 10 yards away is updated because the active one activates its cell
        Position center = fixture.ShardCenter(shard);
        passive.push_back(fixture.AddObject(center.GetPositionX() + 10.0f, center.GetPositionY() + 10.0f, false));
    }

    // inactive and far from every active object: must never be updated
    Position lonelyPos = fixture.PointNearBoundary(2, 3000.0f);
    TestWorldObject* lonely = fixture.AddObject(lonelyPos.GetPositionX(), lonelyPos.GetPositionY() + 3000.0f, false);

    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == shardCount);
    REQUIRE_FALSE(map.HavePlayers());

    fixture.Tick();

    REQUIRE_FALSE(rendezvous.TimedOut.load());
    REQUIRE(rendezvous.Arrived.load() == shardCount);
    REQUIRE(sMapPartitionMgr->HasWorkerPool());
    REQUIRE_FALSE(Map::IsAnyFanOutInProgressOnThisThread());
    REQUIRE_FALSE(MapPartitioningTestAccess::IsFanOutOwnershipLive(map));

    Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
    REQUIRE(stats.Anchors == shardCount);
    REQUIRE(stats.Components == shardCount);
    REQUIRE(stats.SlotsUsed == shardCount);
    REQUIRE(stats.ForeignCellAccesses == 0);
    REQUIRE(stats.SpilledAnchors == 0);

    std::set<std::thread::id> threads;
    std::set<int32> slots;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        CAPTURE(shard);
        REQUIRE(anchors[shard]->GetUpdateCount() == 1);
        REQUIRE(anchors[shard]->GetMaxConcurrentUpdates() == 1);
        REQUIRE(anchors[shard]->GetLastFanOutShard() >= 0);
        REQUIRE(anchors[shard]->GetLastFanOutShard() < int32(shardCount));
        threads.insert(anchors[shard]->GetLastUpdateThread());
        slots.insert(anchors[shard]->GetLastFanOutShard());

        REQUIRE(passive[shard]->GetUpdateCount() == 1);
        REQUIRE(passive[shard]->GetLastFanOutShard() == anchors[shard]->GetLastFanOutShard());
        REQUIRE(passive[shard]->GetLastUpdateThread() == anchors[shard]->GetLastUpdateThread());
    }
    // the rendezvous proves they were inside Update() at the same time, so on distinct threads
    REQUIRE(threads.size() == shardCount);
    REQUIRE(slots.size() == shardCount);

    REQUIRE(lonely->GetUpdateCount() == 0);
    REQUIRE(lonely->GetLastFanOutShard() == TestWorldObject::NeverUpdated);

    // marked cells are reset every tick: a second tick updates everything exactly once more
    fixture.Tick();
    REQUIRE_FALSE(rendezvous.TimedOut.load());
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        CAPTURE(shard);
        REQUIRE(anchors[shard]->GetUpdateCount() == 2);
        REQUIRE(passive[shard]->GetUpdateCount() == 2);
    }
    REQUIRE(lonely->GetUpdateCount() == 0);
}

TEST_CASE("Partition fixture: below the population threshold nothing fans out", "[partition][fixture]")
{
    // one player required, none present
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 1);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(3), true);

    fixture.Tick();

    REQUIRE_FALSE(MapPartitioningTestAccess::IsFanOutOwnershipLive(map));
    REQUIRE(MapPartitioningTestAccess::GetFanOutEpoch(map) == 0);
    for (TestWorldObject* obj : { a, b })
    {
        REQUIRE(obj->GetUpdateCount() == 1);
        REQUIRE(obj->GetLastUpdateThread() == fixture.GetMainThread());
        REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    }
}

TEST_CASE("Partition fixture: kill-switch is latched by Map::Update and cleared on teardown", "[partition][fixture]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 3;
    {
        PartitionTestMap fixture(mapId, "2x2", 0);
        Map& map = fixture.GetMap();
        TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);

        fixture.Tick();
        REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
        REQUIRE(a->GetLastFanOutShard() >= 0);
        uint32 const epoch = MapPartitioningTestAccess::GetFanOutEpoch(map);
        REQUIRE(epoch != 0);

        sMapPartitionMgr->SetForceDisabled(mapId, true);
        // not latched until the next Update
        REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));

        fixture.Tick();
        REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
        REQUIRE(a->GetUpdateCount() == 2);
        REQUIRE(a->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
        REQUIRE(a->GetLastUpdateThread() == fixture.GetMainThread());
        // no plan was built for the serial tick
        REQUIRE(MapPartitioningTestAccess::GetFanOutEpoch(map) == epoch);
    }
    REQUIRE_FALSE(sMapPartitionMgr->IsForceDisabled(mapId));
}

TEST_CASE("Partition fixture: ShardScope impersonates a worker and deferred work can be drained by hand", "[partition][fixture]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* victim = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* other = fixture.AddObject(fixture.ShardCenter(1));
    ObjectGuid victimGuid = victim->GetGUID();

    REQUIRE_FALSE(map.CurrentFanOutShardForThisMap().has_value());
    REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(other));

    {
        // a bare scope with no ownership live: nothing is owned, so everything is unsafe
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        REQUIRE(map.CurrentFanOutShardForThisMap() == Optional<uint32>(0));
        REQUIRE(Map::IsAnyFanOutInProgressOnThisThread());
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(victim));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(other));
    }

    // a plan built by hand: victim and other are 16 grids apart, so they get different slots
    std::vector<std::vector<WorldObject*>> slots = MapPartitioningTestAccess::BuildFanOutPlan(map, std::vector<WorldObject*>{ victim, other });
    REQUIRE(MapPartitioningTestAccess::IsFanOutOwnershipLive(map));
    uint32 victimSlot = uint32(slots.size());
    uint32 otherSlot = uint32(slots.size());
    for (uint32 slot = 0; slot < slots.size(); ++slot)
    {
        for (WorldObject* obj : slots[slot])
        {
            if (obj == victim)
                victimSlot = slot;
            if (obj == other)
                otherSlot = slot;
        }
    }
    REQUIRE(victimSlot < slots.size());
    REQUIRE(otherSlot < slots.size());
    REQUIRE(victimSlot != otherSlot);
    GridCoord victimGrid = PartitionTestMap::GridAt(victim->GetPositionX(), victim->GetPositionY());
    REQUIRE(map.GetFanOutGridOwner(victimGrid.x_coord, victimGrid.y_coord) == Optional<uint32>(victimSlot));

    {
        MapPartitioningTestAccess::ShardScope scope(map, victimSlot);
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(victim));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(other));
        REQUIRE(map.IsCrossPartition(victim, other));
        REQUIRE_FALSE(map.IsCrossPartition(victim, victim));

        // from the owning "worker" the remove request only reaches the per-shard buffer
        map.AddObjectToRemoveList(victim);
        REQUIRE_FALSE(MapPartitioningTestAccess::IsInRemoveList(map, victim));
    }
    MapPartitioningTestAccess::EndFanOutOwnership(map);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsFanOutOwnershipLive(map));
    REQUIRE_FALSE(map.GetFanOutGridOwner(victimGrid.x_coord, victimGrid.y_coord).has_value());

    REQUIRE_FALSE(Map::IsAnyFanOutInProgressOnThisThread());
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, victim));
    REQUIRE(fixture.IsAlive(victimGuid));

    // far-spell callbacks: drained in order, exactly once
    std::vector<int> order;
    map.AddFarSpellCallback([&order](Map* /*map*/) { order.push_back(1); });
    map.AddFarSpellCallback([&order](Map* /*map*/) { order.push_back(2); });
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 2);
    REQUIRE(order == std::vector<int>{ 1, 2 });
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);

    map.AddFarSpellCallback([&order](Map* /*map*/) { order.push_back(3); });
    REQUIRE(MapPartitioningTestAccess::DiscardFarSpellCallbacks(map) == 1);
    REQUIRE(order.size() == 2);

    // the barrier deletes the object through the map; the fixture notices
    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE(fixture.GetAliveObjectCount() == 1);

}

TEST_CASE("Partition fixture: objects survive long ticks and grids are not unloaded under them", "[partition][fixture]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* active = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* inactive = fixture.AddObject(fixture.ShardCenter(3), false);
    ObjectGuid activeGuid = active->GetGUID();
    ObjectGuid inactiveGuid = inactive->GetGUID();

    // far beyond any grid expiry / idle timer
    for (uint32 i = 0; i < 10; ++i)
        fixture.Tick(10 * MINUTE * IN_MILLISECONDS);

    REQUIRE(fixture.IsAlive(activeGuid));
    REQUIRE(fixture.IsAlive(inactiveGuid));
    REQUIRE(active->IsInWorld());
    REQUIRE(inactive->IsInWorld());
    REQUIRE(map.IsGridLoaded(active->GetPositionX(), active->GetPositionY()));
    REQUIRE(active->GetUpdateCount() == 10);
    REQUIRE(inactive->GetUpdateCount() == 0);
}

TEST_CASE("Partition fixture: pending work at teardown does not crash", "[partition][fixture]")
{
    bool ran = false;
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
        Map& map = fixture.GetMap();
        TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
        // no ownership is live under the scope below: b's removal becomes a far callback (MP-017) and
        // c's add is deferred (MP-019); both are dropped by the fixture's teardown
        TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(1), true);
        TestWorldObject* c = fixture.CreateObject(fixture.ShardCenter(2), true);
        fixture.Tick();

        map.AddFarSpellCallback([&ran](Map* /*map*/) { ran = true; });
        map.AddObjectToRemoveList(a);
        {
            MapPartitioningTestAccess::ShardScope scope(map, 1);
            map.AddObjectToRemoveList(b);
            // deferred insert: destination shard differs from the impersonated one
            REQUIRE(fixture.AddToMap(c));
            REQUIRE_FALSE(c->IsInWorld());
        }
    }
    REQUIRE_FALSE(ran);
}

TEST_CASE("Partition fixture: a second map can be built after the first is destroyed", "[partition][fixture]")
{
    for (uint32 round = 0; round < 3; ++round)
    {
        CAPTURE(round);
        // same id twice, then a different one; alternating layouts
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + (round == 2 ? 5 : 4), round == 1 ? "3x3" : "2x2", 0);
        REQUIRE(fixture.GetShardCount() == (round == 1 ? 9u : 4u));

        std::vector<TestWorldObject*> objects;
        for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
            objects.push_back(fixture.AddObject(fixture.ShardCenter(shard), true));

        fixture.Tick();

        std::set<int32> slots;
        for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
        {
            CAPTURE(shard);
            REQUIRE(objects[shard]->GetUpdateCount() == 1);
            REQUIRE(objects[shard]->GetLastFanOutShard() >= 0);
            slots.insert(objects[shard]->GetLastFanOutShard());
        }
        // shard centres are far apart: one slot each
        REQUIRE(slots.size() == fixture.GetShardCount());
    }
}
