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

// Object and map lifecycle under the round 10 fan-out: MP-083 deferred adds that are removed
// before their replay, deferred operations whose endpoints disappear, kill-switch cycles with
// objects moving while disabled (MP-046 / MP-052), and the shared pool's idle release (MP-080).

#include "tc_catch2.h"

#include "PartitionTestFixture.h"
#include "ObjectAccessor.h"
#include "CrossPartitionGuard.h"
#include <atomic>
#include <chrono>
#include <thread>
#include <fstream>
#include <set>
#include <string>
#include <vector>

namespace
{
    using Access = MapPartitioningTestAccess;

    constexpr uint32 Row = 20;

    uint32 ReadProcStatus(char const* key)
    {
        std::ifstream status("/proc/self/status");
        std::string line;
        std::string prefix = std::string(key) + ":";
        while (std::getline(status, line))
            if (line.compare(0, prefix.size(), prefix) == 0)
                return uint32(std::stoul(line.substr(prefix.size())));
        return 0;
    }

    // Everything the bookkeeping must agree on after a serial barrier.
    void CheckBookkeeping(PartitionTestMap& fixture, std::vector<TestWorldObject*> const& objects)
    {
        Map& map = fixture.GetMap();
        std::vector<size_t> expected(fixture.GetShardCount(), 0);
        for (TestWorldObject* obj : objects)
        {
            CAPTURE(obj->GetPositionX(), obj->GetPositionY());
            REQUIRE(obj->IsInWorld());
            uint32 shard = map.GetPartitionIndexForObject(obj);
            REQUIRE(map.ShardOf(obj) == shard);
            REQUIRE(Access::HasObjectShardIndex(map, obj->GetGUID()));
            REQUIRE(map.GetGameObject(obj->GetGUID()) == obj);
            ++expected[shard];
        }
        for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
        {
            CAPTURE(shard);
            REQUIRE(map.GetObjectsStoreShard(shard).Size<GameObject>() == expected[shard]);
        }
    }
}

TEST_CASE("Lifecycle: MP-083 a deferred AddToMap removed before its replay is consumed without assert and leaves nothing pending", "[partition][lifecycle]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor = fixture.AddObject(PartitionTestMap::GridCenter(20, Row), true);
    Position const target = PartitionTestMap::GridCenter(50, 50); // not loaded, owned by nobody
    REQUIRE_FALSE(map.IsGridLoaded(target));

    std::atomic<uint32> ran{ 0 };
    std::atomic<uint32> wrong{ 0 };
    TestWorldObject* spawned = nullptr;
    ObjectGuid spawnedGuid;
    TestWorldObject* kept = nullptr;
    bool spawn = false;
    anchor->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (!spawn || !self.GetMap()->CurrentFanOutShardForThisMap())
            return;
        spawn = false;
        ++ran;

        // removed in the same tick, before the barrier replays the add
        spawned = fixture.CreateObject(target, false);
        spawnedGuid = spawned->GetGUID();
        if (!fixture.AddToMap(spawned) || spawned->IsInWorld() || !Access::IsPendingDeferredAdd(*self.GetMap(), spawned))
            ++wrong;
        self.GetMap()->AddObjectToRemoveList(spawned);

        // deferred and left alone: replayed at the barrier
        kept = fixture.CreateObject(target.GetPositionX() + 10.0f, target.GetPositionY(), false);
        if (!fixture.AddToMap(kept) || kept->IsInWorld())
            ++wrong;
    });

    SECTION("step by step through the barrier")
    {
        spawn = true;
        fixture.UpdateOnly();
        REQUIRE(ran.load() == 1);
        REQUIRE(wrong.load() == 0);
        REQUIRE(Access::GetPendingDeferredAddCount(map) == 2);
        REQUIRE(Access::IsInRemoveList(map, spawned)); // the worker buffer was drained after the join

        // the replay of the removed object is a no-op; the other one enters the world
        REQUIRE(Access::DrainFarSpellCallbacks(map) == 2);
        REQUIRE(kept->IsInWorld());
        REQUIRE_FALSE(Access::IsPendingDeferredAdd(map, kept));
        REQUIRE(Access::IsPendingDeferredAdd(map, spawned));
        REQUIRE_FALSE(spawned->IsInWorld());

        // the removal consumes the pending entry instead of asserting in RemoveFromGrid
        Access::RemoveAllObjectsInRemoveList(map);
        REQUIRE(Access::GetPendingDeferredAddCount(map) == 0);
        REQUIRE_FALSE(fixture.IsAlive(spawnedGuid));

        fixture.DelayedUpdateOnly();
        REQUIRE(Access::GetPendingDeferredAddCount(map) == 0);
    }

    SECTION("through a full tick")
    {
        spawn = true;
        fixture.Tick();
        REQUIRE(ran.load() == 1);
        REQUIRE(wrong.load() == 0);
        REQUIRE_FALSE(fixture.IsAlive(spawnedGuid));
        REQUIRE(kept->IsInWorld());
        REQUIRE(Access::GetPendingDeferredAddCount(map) == 0);

        // the map keeps working
        fixture.Tick();
        REQUIRE(anchor->GetUpdateCount() == 2);
    }
}

TEST_CASE("Lifecycle: an object removed by its owning slot and by another slot in the same tick is deleted once", "[partition][lifecycle]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(PartitionTestMap::GridCenter(20, Row), true);
    TestWorldObject* b = fixture.AddObject(PartitionTestMap::GridCenter(27, Row), true);
    TestWorldObject* victim = fixture.AddObject(b->GetPositionX() + 20.0f, b->GetPositionY(), false);
    ObjectGuid victimGuid = victim->GetGUID();

    bool fromA = false;
    bool fromB = false;
    std::atomic<uint32> aUnsafeSeen{ 0 };
    a->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (!fromA)
            return;
        fromA = false;
        // victim belongs to b's slot: MP-017 turns this into a far callback
        if (self.GetMap()->IsUnsafeForCurrentThreadToTouch(victim))
            ++aUnsafeSeen;
        self.GetMap()->AddObjectToRemoveList(victim);
    });
    b->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (!fromB)
            return;
        fromB = false;
        self.GetMap()->AddObjectToRemoveList(victim);
    });

    SECTION("both slots")
    {
        fromA = fromB = true;
        fixture.Tick();
        REQUIRE(aUnsafeSeen.load() == 1);
        // (whether a's request became a far callback depends on the order of the two slots: see the BUG case below)
        REQUIRE_FALSE(fixture.IsAlive(victimGuid));
        REQUIRE(Access::GetRemoveListSize(map) == 0);
    }

    SECTION("only the foreign slot")
    {
        fromA = true;
        fixture.Tick();
        REQUIRE(aUnsafeSeen.load() == 1);
        // replayed serially at this tick's barrier and deleted in the same DelayedUpdate
        REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    }

    fixture.Tick();
    REQUIRE(a->GetUpdateCount() == 2);
    REQUIRE(b->GetUpdateCount() == 2);
}

// MP-017 hole: Map::AddObjectToRemoveList defers a foreign slot's request only while the object
// IsInWorld(). Once the owning slot has removed it in the same tick (CleanupsBeforeDelete took it out
// of the world, but it is still in its grid until the barrier), a request from another slot skips the
// guard and runs SetDestroyedObject + CleanupsBeforeDelete on an object that slot does not own, while
// the owner may still be inside its cell visits (for a Creature that is the whole Unit teardown).
// Suggested fix: guard on (IsInWorld() || IsInGrid()) && IsUnsafeForCurrentThreadToTouch(obj); the
// registered cell stays valid until the barrier. This case forces the order and expects the deferral.
TEST_CASE("BUG MP-017 a removal request from a foreign slot after the owner already removed the object is not deferred",
    "[partition][lifecycle][bug]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(PartitionTestMap::GridCenter(20, Row), true);
    TestWorldObject* b = fixture.AddObject(PartitionTestMap::GridCenter(27, Row), true);
    TestWorldObject* victim = fixture.AddObject(b->GetPositionX() + 20.0f, b->GetPositionY(), false);
    ObjectGuid victimGuid = victim->GetGUID();

    std::atomic<bool> ownerRemoved{ false };
    std::atomic<bool> timedOut{ false };
    std::atomic<uint32> foreignSawInWorld{ 2 };
    bool go = false;
    b->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (!go)
            return;
        self.GetMap()->AddObjectToRemoveList(victim);
        ownerRemoved = true;
    });
    a->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (!go)
            return;
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!ownerRemoved.load())
        {
            if (std::chrono::steady_clock::now() > deadline)
            {
                timedOut = true;
                return;
            }
            std::this_thread::yield();
        }
        foreignSawInWorld = victim->IsInWorld() ? 1 : 0;
        self.GetMap()->AddObjectToRemoveList(victim);
    });

    go = true;
    fixture.Tick();
    go = false;

    REQUIRE_FALSE(timedOut.load());
    REQUIRE(a->GetLastFanOutShard() != b->GetLastFanOutShard());
    REQUIRE(foreignSawInWorld.load() == 0);
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    // the foreign slot must not have run the teardown itself
    CHECK(map.GetLastFanOutTickStats().DeferredFromWorkers >= 1);
}

TEST_CASE("Lifecycle: a guarded cross-slot pair whose endpoint is removed before the replay is dropped", "[partition][lifecycle]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(PartitionTestMap::GridCenter(20, Row), true);
    TestWorldObject* b = fixture.AddObject(PartitionTestMap::GridCenter(27, Row), true);
    TestWorldObject* partner = fixture.AddObject(b->GetPositionX() - 20.0f, b->GetPositionY(), false);
    TestWorldObject* survivor = fixture.AddObject(b->GetPositionX() + 20.0f, b->GetPositionY(), false);

    std::atomic<uint32> deferred{ 0 };
    std::atomic<uint32> ready{ 0 };
    std::atomic<uint32> droppedWithSurvivor{ 0 };
    std::atomic<uint32> droppedOther{ 0 };
    bool go = false;
    a->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (!go)
            return;
        for (TestWorldObject* other : { partner, survivor })
        {
            bool wasDeferred = Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair(self.GetMap(), &self, other, false,
                [&](WorldObject*, WorldObject*) { ++ready; },
                [&, aSelf = static_cast<WorldObject*>(&self)](WorldObject* l, WorldObject* r)
                {
                    if (l == aSelf && !r)
                        ++droppedWithSurvivor;
                    else
                        ++droppedOther;
                });
            if (wasDeferred)
                ++deferred;
        }
    });
    b->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (go)
            self.GetMap()->AddObjectToRemoveList(partner); // partner's owner removes it in the same tick
    });

    go = true;
    ObjectGuid partnerGuid = partner->GetGUID();
    fixture.Tick();
    go = false;

    REQUIRE(deferred.load() == 2);
    REQUIRE(ready.load() == 1);              // survivor: both still in world at the replay
    REQUIRE(droppedWithSurvivor.load() == 1); // partner: left the world before the replay
    REQUIRE(droppedOther.load() == 0);
    REQUIRE_FALSE(fixture.IsAlive(partnerGuid));
    REQUIRE(map.GetLastFanOutTickStats().ForeignCellAccesses == 0);

    // a GUID captured in one tick and replayed after the object was deleted resolves to nothing
    ObjectGuid survivorGuid = survivor->GetGUID();
    map.AddObjectToRemoveList(survivor);
    fixture.Tick();
    bool resolved = true;
    map.AddFarSpellCallback([&resolved, survivorGuid](Map* m) { resolved = m->GetGameObject(survivorGuid) != nullptr; });
    fixture.Tick();
    REQUIRE_FALSE(resolved);
}

TEST_CASE("Lifecycle: MP-046 repeated disable move enable cycles keep ownership and shard bookkeeping consistent with positions", "[partition][lifecycle]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 9;
    PartitionTestMap fixture(mapId, "2x2", 0);
    Map& map = fixture.GetMap();

    // anchors near every partition line and corner, each with two passive companions
    std::vector<Position> homes{ Position(-200.0f, -200.0f), Position(250.0f, 260.0f), Position(-8000.0f, 300.0f), Position(9000.0f, -9000.0f) };
    std::vector<TestWorldObject*> anchors;
    std::vector<TestWorldObject*> objects;
    for (Position const& home : homes)
    {
        TestWorldObject* anchor = fixture.AddObject(home, true);
        anchors.push_back(anchor);
        objects.push_back(anchor);
        objects.push_back(fixture.AddObject(home.GetPositionX() + 25.0f, home.GetPositionY(), false));
        objects.push_back(fixture.AddObject(home.GetPositionX(), home.GetPositionY() + 25.0f, false));
    }

    std::atomic<uint32> fanOutUpdates{ 0 };
    std::atomic<uint32> violations{ 0 };
    for (TestWorldObject* obj : objects)
    {
        obj->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            Map* m = self.GetMap();
            Optional<uint32> slot = m->CurrentFanOutShardForThisMap();
            if (!slot)
                return;
            ++fanOutUpdates;
            GridCoord grid = PartitionTestMap::GridAt(self.GetPositionX(), self.GetPositionY());
            if (m->GetFanOutGridOwner(grid.x_coord, grid.y_coord) != slot || m->IsUnsafeForCurrentThreadToTouch(&self))
                ++violations;
        });
    }

    fixture.Tick();
    CheckBookkeeping(fixture, objects);

    for (uint32 cycle = 0; cycle < 6; ++cycle)
    {
        CAPTURE(cycle);
        sMapPartitionMgr->SetForceDisabled(mapId, true);
        fixture.Tick();
        REQUIRE(Access::IsTickForceDisabled(map));

        // mirror every group across the partition lines while the switch is on
        for (TestWorldObject* obj : objects)
        {
            float x = -obj->GetPositionX() + (cycle % 2 ? 7.0f : -7.0f);
            float y = (cycle % 3 == 0) ? -obj->GetPositionY() : obj->GetPositionY();
            map.GameObjectRelocation(obj, x, y, 0.0f, 0.0f);
        }
        fixture.Tick(); // move lists run; no transfer is queued while disabled
        fixture.Tick(); // and they stay still one more tick

        uint32 const before = fanOutUpdates.load();
        sMapPartitionMgr->SetForceDisabled(mapId, false);
        fixture.Tick(); // MP-052 resync at the top, then a fan-out tick
        REQUIRE_FALSE(Access::IsTickForceDisabled(map));
        REQUIRE(fanOutUpdates.load() > before);
        REQUIRE(map.GetLastFanOutTickStats().ForeignCellAccesses == 0);
        REQUIRE(map.GetLastFanOutTickStats().SpilledAnchors == 0);
        CheckBookkeeping(fixture, objects);

        // and a move while enabled is re-homed at the barrier as before
        TestWorldObject* walker = objects[1 + cycle % objects.size() / 2 * 2];
        map.GameObjectRelocation(walker, -walker->GetPositionX(), walker->GetPositionY(), 0.0f, 0.0f);
        fixture.Tick();
        fixture.Tick();
        CheckBookkeeping(fixture, objects);
    }

    REQUIRE(violations.load() == 0);
}

TEST_CASE("Lifecycle: MP-080 maps built and destroyed in sequence share one pool that is released after a full idle period", "[partition][lifecycle][pool]")
{
    PartitionTestMap::ReleaseSharedWorkerPool();
    REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());
    uint32 const threadsWithoutPool = ReadProcStatus("Threads");
    uint32 const budget = MapPartitionMgr::GetWorkerThreadBudget();
    REQUIRE(budget >= 1);
    uint32 threadsAfterFirstRound = 0;

    char const* const layouts[] = { "2x2", "3x3", "4x4", "2x2", "8x8" };
    for (uint32 round = 0; round < std::size(layouts); ++round)
    {
        CAPTURE(round, layouts[round]);
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 10 + round, layouts[round], 0);
        std::vector<TestWorldObject*> anchors;
        for (uint32 i = 0; i < 4; ++i)
            anchors.push_back(fixture.AddObject(PartitionTestMap::GridCenter(10 + i * 12, Row + (i % 2) * 12), true));

        for (uint32 tick = 0; tick < 3; ++tick)
            fixture.Tick();

        // The first fan-out tick starts the pool; later rounds reuse it, so the thread count must not grow again. (The first map
        // can also start one lazy helper thread of its own, e.g. when the test runs alone in its process, so round 0 checks >=.)
        REQUIRE(sMapPartitionMgr->HasWorkerPool());
        uint32 const threadsNow = ReadProcStatus("Threads");
        REQUIRE(threadsNow >= threadsWithoutPool + budget);
        if (round == 0)
            threadsAfterFirstRound = threadsNow;
        else
            REQUIRE(threadsNow == threadsAfterFirstRound);
        std::set<int32> slots;
        for (TestWorldObject* anchor : anchors)
        {
            REQUIRE(anchor->GetUpdateCount() == 3);
            slots.insert(anchor->GetLastFanOutShard());
        }
        REQUIRE(slots.size() == anchors.size());
        REQUIRE(fixture->GetLastFanOutTickStats().SlotsUsed == anchors.size());
    }

    // the pool outlives the maps; MapManager's per-world-tick call releases it only after a full idle period
    REQUIRE(sMapPartitionMgr->HasWorkerPool());
    sMapPartitionMgr->ReleaseIdleWorkerPool(MapPartitionMgr::WORKER_POOL_IDLE_RELEASE_MS); // used since the last call: only resets
    REQUIRE(sMapPartitionMgr->HasWorkerPool());
    sMapPartitionMgr->ReleaseIdleWorkerPool(MapPartitionMgr::WORKER_POOL_IDLE_RELEASE_MS - 1);
    REQUIRE(sMapPartitionMgr->HasWorkerPool());
    // Exactly the pool's threads go away. (Compared with the count just before the release, not with threadsWithoutPool:
    // a process-wide helper thread started lazily by some other subsystem during this test is not the pool's.)
    uint32 const threadsWithPool = ReadProcStatus("Threads");
    REQUIRE(threadsWithPool >= threadsWithoutPool + budget);
    sMapPartitionMgr->ReleaseIdleWorkerPool(1);
    REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());
    // pthread_join returns once the thread has cleared its tid, which can be before the kernel drops it from the process's
    // "Threads" count; poll briefly instead of reading once.
    uint32 threadsAfterRelease = ReadProcStatus("Threads");
    for (uint32 attempt = 0; attempt < 200 && threadsAfterRelease > threadsWithPool - budget; ++attempt)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        threadsAfterRelease = ReadProcStatus("Threads");
    }
    REQUIRE(threadsAfterRelease == threadsWithPool - budget);

    // a serial-only map does not bring it back; the next fan-out tick does
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 20, "2x2", 1);
        fixture.AddObject(PartitionTestMap::GridCenter(20, Row), true);
        fixture.Tick();
        REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());
    }
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 21, "2x2", 0);
        TestWorldObject* a = fixture.AddObject(PartitionTestMap::GridCenter(20, Row), true);
        fixture.Tick();
        REQUIRE(sMapPartitionMgr->HasWorkerPool());
        REQUIRE(a->GetLastFanOutShard() >= 0);
    }

    // a fan-out tick in the idle window restarts the idle period
    sMapPartitionMgr->ReleaseIdleWorkerPool(1); // clears "used"
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 22, "2x2", 0);
        fixture.AddObject(PartitionTestMap::GridCenter(20, Row), true);
        sMapPartitionMgr->ReleaseIdleWorkerPool(MapPartitionMgr::WORKER_POOL_IDLE_RELEASE_MS - 10);
        fixture.Tick();
    }
    sMapPartitionMgr->ReleaseIdleWorkerPool(100);
    REQUIRE(sMapPartitionMgr->HasWorkerPool());
    PartitionTestMap::ReleaseSharedWorkerPool();
    REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());
}
