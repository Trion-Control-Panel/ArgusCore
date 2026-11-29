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
#include "UpdateFields.h"
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <stdexcept>

// Map-level operations issued from fan-out worker threads (Map Partitioning, round 10 ownership model):
// Map::AddToMap<GameObject>, Map::AddObjectToRemoveList, Map::AddToActive / RemoveFromActive
// (through WorldObject::setActive) and Map::AddUpdateObject / RemoveUpdateObject.
//
// Two styles are used:
//  - MapPartitioningTestAccess::ShardScope makes the Catch2 thread look like the slot task of a
//    fan-out tick, so every intermediate state (buffered, drained, replayed, deleted) can be
//    asserted one step at a time. Grid ownership comes from OwnershipScope below
//    (MapPartitioningTestAccess::BuildFanOutPlan); under a bare ShardScope nothing is owned, so
//    every object is unsafe and every AddToMap defers;
//  - real fan-out ticks, where the operations are issued from update hooks running on slot tasks
//    (pool threads, or the calling thread helping in PartitionWorkerPool::Wait) and only atomics
//    are touched there.
//
// Where the operations end up:
//  - AddUpdateObject, RemoveUpdateObject, and AddObjectToRemoveList of an object the executing
//    slot owns (or one not in world): PerShardDeferredBuffer, merged by Map::DrainDeferredBuffers
//    inside Map::Update, after the join and before the serial spill pass;
//  - AddObjectToRemoveList of an in-world object the slot does not own (MP-017), AddToMap when
//    Map::WouldDeferAddToMapAt (grid not loaded, or a grid within SIZE_OF_GRIDS of the target not
//    owned by the slot), AddToActive, RemoveFromActive: the far-spell callback queue, replayed
//    first thing in Map::DelayedUpdate.

namespace
{
    uint32 StressScale()
    {
        if (char const* env = std::getenv("ARGUS_TEST_STRESS"))
        {
            int value = std::atoi(env);
            if (value > 1)
                return uint32(value > 50 ? 50 : value);
        }

        return 1;
    }

    // Aborts the process (failing the run) if a test that drives real worker threads does not
    // finish in time, instead of hanging the suite forever.
    class Watchdog
    {
    public:
        explicit Watchdog(char const* what, std::chrono::seconds limit = std::chrono::seconds(300))
            : _thread([this, what, limit]()
            {
                std::unique_lock<std::mutex> lock(_lock);
                if (!_wake.wait_for(lock, limit, [this]() { return _done; }))
                {
                    std::fprintf(stderr, "PartitionDeferredOps watchdog: '%s' did not finish in time - aborting\n", what);
                    std::fflush(stderr);
                    std::abort();
                }
            })
        {
        }

        ~Watchdog()
        {
            {
                std::lock_guard<std::mutex> lock(_lock);
                _done = true;
            }
            _wake.notify_all();
            _thread.join();
        }

    private:
        std::mutex _lock;
        std::condition_variable _wake;
        bool _done = false;
        std::thread _thread;
    };

    // Lets N update hooks wait for each other so that they are provably inside Update() at the
    // same time. Times out (and reports it) instead of hanging.
    struct Rendezvous
    {
        explicit Rendezvous(uint32 expected) : Expected(expected) { }

        void ArriveAndWait()
        {
            ++Arrived;
            auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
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

    Position Offset(Position const& pos, float dx, float dy)
    {
        return Position(pos.GetPositionX() + dx, pos.GetPositionY() + dy, 0.0f, 0.0f);
    }

    // A point deep inside `shard` (interior) that is NOT on a grid or cell line, unlike
    // ShardCenter(): everything within +-30 yards of it shares one grid cell.
    Position Anchor(PartitionTestMap const& fixture, uint32 shard)
    {
        return Offset(fixture.ShardCenter(shard), 100.0f, 100.0f);
    }

    // A point in `shard`, far from Anchor(shard), whose grid nobody has created yet.
    Position UncreatedGridPoint(PartitionTestMap const& fixture, uint32 shard)
    {
        return Offset(Anchor(fixture, shard), 0.0f, 2000.0f);
    }

    // The point `distance` yards on the OTHER side of the shard edge PointNearBoundary() refers to.
    Position AcrossBoundary(PartitionTestMap const& fixture, uint32 shard, float distance)
    {
        Position inside = fixture.PointNearBoundary(shard, distance);
        Position const candidates[] =
        {
            Offset(inside, 2.0f * distance, 0.0f),
            Offset(inside, -2.0f * distance, 0.0f),
            Offset(inside, 0.0f, 2.0f * distance),
            Offset(inside, 0.0f, -2.0f * distance)
        };

        for (Position const& candidate : candidates)
            if (fixture.ShardAt(candidate) != shard)
                return candidate;

        throw std::logic_error("AcrossBoundary: no neighbouring shard found");
    }

    // The production way an object ends up in Map::_updateObjects: a changed update field.
    void TouchUpdateField(TestWorldObject& obj, uint32 value)
    {
        obj.SetUInt32Value(GAMEOBJECT_FLAGS, value);
    }

    size_t GameObjectsInStore(Map const& map)
    {
        return map.GetObjectsStoreSize<GameObject>();
    }

    // Single-threaded fan-out ownership: builds the plan of a fan-out tick whose anchors are
    // `anchors` (one group each, exactly as Map::UpdateFanOut does for active objects) and ends it
    // on destruction. SlotAt() names the slot that owns the grid of a position; impersonate it with
    // MapPartitioningTestAccess::ShardScope, declared AFTER the OwnershipScope so it ends first.
    // Must not be alive across a Map::Update.
    class OwnershipScope
    {
    public:
        OwnershipScope(Map& map, std::vector<WorldObject*> const& anchors) : _map(map)
        {
            MapPartitioningTestAccess::BuildFanOutPlan(map, anchors);
        }

        ~OwnershipScope() { MapPartitioningTestAccess::EndFanOutOwnership(_map); }

        OwnershipScope(OwnershipScope const&) = delete;
        OwnershipScope& operator=(OwnershipScope const&) = delete;

        uint32 SlotAt(Position const& pos) const
        {
            GridCoord grid = PartitionTestMap::GridAt(pos);
            Optional<uint32> owner = _map.GetFanOutGridOwner(grid.x_coord, grid.y_coord);
            if (!owner)
                throw std::logic_error("OwnershipScope::SlotAt: no slot owns this position");
            return *owner;
        }

    private:
        Map& _map;
    };
}

// ---------------------------------------------------------------------------------------------
// Map::AddToMap<GameObject> from a worker

TEST_CASE("Deferred ops: AddToMap from the slot owning the destination area into an existing grid is synchronous", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    // creates (and, being active, loads) the destination grid
    TestWorldObject* anchor = fixture.AddObject(Anchor(fixture, 0), true);
    size_t const storeBefore = GameObjectsInStore(map);
    size_t const activeBefore = MapPartitioningTestAccess::GetActiveNonPlayersSize(map);

    TestWorldObject* passive = fixture.CreateObject(Offset(Anchor(fixture, 0), 3.0f, 3.0f), false);
    TestWorldObject* active = fixture.CreateObject(Offset(Anchor(fixture, 0), 6.0f, 6.0f), true);

    {
        OwnershipScope ownership(map, { anchor });
        MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));

        REQUIRE_FALSE(map.WouldDeferAddToMapAt(passive->GetPositionX(), passive->GetPositionY()));
        REQUIRE(fixture.AddToMap(passive));
        REQUIRE(passive->IsInWorld());
        REQUIRE(passive->IsInGrid());
        REQUIRE(map.GetGameObject(passive->GetGUID()) == passive);
        REQUIRE(map.ShardOf(passive) == 0);

        REQUIRE(fixture.AddToMap(active));
        REQUIRE(active->IsInWorld());
        REQUIRE(active->IsInGrid());
        REQUIRE(map.GetGameObject(active->GetGUID()) == active);
        REQUIRE(MapPartitioningTestAccess::GetPendingDeferredAddCount(map) == 0);
    }

    REQUIRE(GameObjectsInStore(map) == storeBefore + 2);

    // The insert itself was synchronous, but m_activeNonPlayers is Map-wide: the active-set half
    // of AddToMap (Map::AddToActive) is still deferred to the barrier.
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, active));
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == activeBefore);
    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, active));

    // exactly one callback: the AddToActive of `active`; nothing was queued for `passive`
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, active));
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, passive));
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == activeBefore + 1);

    fixture.Tick();
    REQUIRE(passive->IsInWorld());
    REQUIRE(active->IsInWorld());
    REQUIRE(GameObjectsInStore(map) == storeBefore + 2);
}

TEST_CASE("Deferred ops: a fan-out scope without live ownership owns nothing so every AddToMap defers", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* obj = fixture.CreateObject(Offset(Anchor(fixture, 0), 3.0f, 3.0f), false);

    // serial code never defers
    REQUIRE_FALSE(map.WouldDeferAddToMapAt(obj->GetPositionX(), obj->GetPositionY()));

    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        REQUIRE_FALSE(MapPartitioningTestAccess::IsFanOutOwnershipLive(map));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(anchor));
        REQUIRE(map.WouldDeferAddToMapAt(obj->GetPositionX(), obj->GetPositionY()));
        REQUIRE(fixture.AddToMap(obj));
        REQUIRE_FALSE(obj->IsInWorld());
        REQUIRE(MapPartitioningTestAccess::IsPendingDeferredAdd(map, obj));
    }

    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
    REQUIRE(obj->IsInWorld());
    REQUIRE(MapPartitioningTestAccess::GetPendingDeferredAddCount(map) == 0);
}

TEST_CASE("Deferred ops: AddToMap from a slot into an area another slot owns waits for the far-callback drain", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(Anchor(fixture, 0), true);
    // the destination grid exists already: the deferral is purely about ownership
    TestWorldObject* anchor1 = fixture.AddObject(Anchor(fixture, 1), true);
    size_t const storeBefore = GameObjectsInStore(map);
    size_t const shard1Before = map.GetObjectsStoreShard(1).Size<GameObject>();

    TestWorldObject* obj = fixture.CreateObject(Offset(Anchor(fixture, 1), 3.0f, 3.0f), false);
    ObjectGuid const guid = obj->GetGUID();

    {
        OwnershipScope ownership(map, { anchor0, anchor1 });
        uint32 const slot = ownership.SlotAt(Anchor(fixture, 0));
        REQUIRE(ownership.SlotAt(Anchor(fixture, 1)) != slot);
        MapPartitioningTestAccess::ShardScope scope(map, slot);

        REQUIRE(map.WouldDeferAddToMapAt(obj->GetPositionX(), obj->GetPositionY()));
        // Must not report failure: every caller of this overload deletes the object on false,
        // which would leave the queued replay with a dangling pointer.
        REQUIRE(fixture.AddToMap(obj));
        REQUIRE_FALSE(obj->IsInWorld());
        REQUIRE_FALSE(obj->IsInGrid());
        REQUIRE(map.GetGameObject(guid) == nullptr);
        REQUIRE_FALSE(MapPartitioningTestAccess::HasObjectShardIndex(map, guid));
        REQUIRE(MapPartitioningTestAccess::IsPendingDeferredAdd(map, obj));
    }

    REQUIRE(GameObjectsInStore(map) == storeBefore);

    // the per-shard buffers are not involved: draining them changes nothing
    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE_FALSE(obj->IsInWorld());
    REQUIRE(map.GetGameObject(guid) == nullptr);

    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
    REQUIRE(obj->IsInWorld());
    REQUIRE(obj->IsInGrid());
    REQUIRE(map.GetGameObject(guid) == obj);
    REQUIRE(map.ShardOf(obj) == 1);
    REQUIRE(GameObjectsInStore(map) == storeBefore + 1);
    REQUIRE(map.GetObjectsStoreShard(1).Size<GameObject>() == shard1Before + 1);
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    REQUIRE(MapPartitioningTestAccess::GetPendingDeferredAddCount(map) == 0);
}

TEST_CASE("Deferred ops: AddToMap from a slot into a grid that does not exist yet is deferred even inside its own area", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor = fixture.AddObject(Anchor(fixture, 0), true);
    // one grid next to the anchor's: inside its owned footprint, SIZE_OF_GRIDS search area included
    Position const dest = Offset(Anchor(fixture, 0), -400.0f, 0.0f);
    REQUIRE(fixture.ShardAt(dest) == 0);
    REQUIRE(PartitionTestMap::GridAt(dest).x_coord + 1 == PartitionTestMap::GridAt(Anchor(fixture, 0)).x_coord);
    // IsRemovalGrid is true when the NGrid is missing
    REQUIRE(map.IsRemovalGrid(dest.GetPositionX(), dest.GetPositionY()));
    size_t const storeBefore = GameObjectsInStore(map);

    TestWorldObject* obj = fixture.CreateObject(dest, false);
    ObjectGuid const guid = obj->GetGUID();

    {
        OwnershipScope ownership(map, { anchor });
        uint32 const slot = ownership.SlotAt(Anchor(fixture, 0));
        REQUIRE(ownership.SlotAt(dest) == slot);
        MapPartitioningTestAccess::ShardScope scope(map, slot);
        REQUIRE(map.WouldDeferAddToMapAt(dest.GetPositionX(), dest.GetPositionY()));
        REQUIRE(fixture.AddToMap(obj));
        REQUIRE_FALSE(obj->IsInWorld());
        REQUIRE_FALSE(obj->IsInGrid());
        // the worker did not create the grid either: grid creation is a barrier-only operation
        REQUIRE(map.IsRemovalGrid(dest.GetPositionX(), dest.GetPositionY()));
    }

    REQUIRE(GameObjectsInStore(map) == storeBefore);
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
    REQUIRE(obj->IsInWorld());
    REQUIRE(obj->IsInGrid());
    REQUIRE(map.GetGameObject(guid) == obj);
    REQUIRE(map.ShardOf(obj) == 0);
    REQUIRE_FALSE(map.IsRemovalGrid(dest.GetPositionX(), dest.GetPositionY()));
    REQUIRE(GameObjectsInStore(map) == storeBefore + 1);

    // the grid exists now, so a second insert next to it from the same slot is synchronous - provided the slot
    // also owns the whole SIZE_OF_GRIDS search area around it, so plan the new object as an anchor too. The replayed
    // add of an inactive object only creates its grid: load it, as an active object or player there would.
    map.LoadGrid(dest.GetPositionX(), dest.GetPositionY());
    TestWorldObject* second = fixture.CreateObject(Offset(dest, 2.0f, 2.0f), false);
    {
        OwnershipScope ownership(map, { anchor, obj });
        REQUIRE(ownership.SlotAt(dest) == ownership.SlotAt(Anchor(fixture, 0)));
        MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(dest));
        REQUIRE_FALSE(map.WouldDeferAddToMapAt(second->GetPositionX(), second->GetPositionY()));
        REQUIRE(fixture.AddToMap(second));
        REQUIRE(second->IsInWorld());
    }
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
}

TEST_CASE("Deferred ops: a layout partition line does not decide whether AddToMap defers - grid ownership does", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    // 50 yards on either side of the edge between shard 0 and its neighbour, 100 yards apart
    Position const inside = Offset(fixture.PointNearBoundary(0, 50.0f), 0.0f, 100.0f);
    Position const across = Offset(AcrossBoundary(fixture, 0, 50.0f), 0.0f, 100.0f);
    uint32 const neighbour = fixture.ShardAt(across);
    REQUIRE(fixture.ShardAt(inside) == 0);
    REQUIRE(neighbour != 0);

    // one anchor right at the edge owns both sides; another one far away is its own component
    TestWorldObject* edgeAnchor = fixture.AddObject(inside, true);
    // loads the grid on the other side (an inactive object only creates it, and an add into an unloaded grid defers)
    TestWorldObject* acrossLoader = fixture.AddObject(across, true);
    TestWorldObject* farAnchor = fixture.AddObject(Anchor(fixture, 3), true);

    TestWorldObject* sameSide = fixture.CreateObject(Offset(inside, 0.0f, 3.0f), false);
    TestWorldObject* otherSide = fixture.CreateObject(Offset(across, 0.0f, 3.0f), false);
    REQUIRE(fixture.ShardAt(*sameSide) == 0);
    REQUIRE(fixture.ShardAt(*otherSide) == neighbour);

    {
        OwnershipScope ownership(map, { edgeAnchor, acrossLoader, farAnchor });
        uint32 const edgeSlot = ownership.SlotAt(inside);
        uint32 const farSlot = ownership.SlotAt(Anchor(fixture, 3));
        REQUIRE(ownership.SlotAt(across) == edgeSlot);
        REQUIRE(farSlot != edgeSlot);

        SECTION("the slot owning both sides of the line")
        {
            {
                MapPartitioningTestAccess::ShardScope scope(map, edgeSlot);
                REQUIRE(fixture.AddToMap(sameSide));
                REQUIRE(fixture.AddToMap(otherSide));
                // neither being close to the line nor being on its other side is a reason to defer
                REQUIRE(sameSide->IsInWorld());
                REQUIRE(otherSide->IsInWorld());
            }

            REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
        }

        SECTION("a slot owning neither side")
        {
            {
                MapPartitioningTestAccess::ShardScope scope(map, farSlot);
                REQUIRE(fixture.AddToMap(sameSide));
                REQUIRE(fixture.AddToMap(otherSide));
                REQUIRE_FALSE(sameSide->IsInWorld());
                REQUIRE_FALSE(otherSide->IsInWorld());
            }

            REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 2);
        }
    }

    REQUIRE(sameSide->IsInWorld());
    REQUIRE(otherSide->IsInWorld());
    REQUIRE(map.ShardOf(sameSide) == 0);
    REQUIRE(map.ShardOf(otherSide) == neighbour);
}

TEST_CASE("Deferred ops: a deferred AddToMap whose object is despawned before the replay never enters the world and is deleted once",
    "[partition][deferred]")
{
    // MP-083: the replay skips the destroyed object and Map::RemoveFromMap consumes its pending
    // entry instead of tripping RemoveFromGrid's ASSERT(IsInGrid()).
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* anchor1 = fixture.AddObject(Anchor(fixture, 1), true);
    fixture.Tick();

    size_t const storeBefore = GameObjectsInStore(map);
    size_t const activeBefore = MapPartitioningTestAccess::GetActiveNonPlayersSize(map);
    size_t const aliveBefore = fixture.GetAliveObjectCount();

    // active on purpose: RemoveFromMap will call RemoveFromActive for an object that never
    // reached m_activeNonPlayers
    TestWorldObject* obj = fixture.CreateObject(Offset(Anchor(fixture, 1), 3.0f, 3.0f), true);
    ObjectGuid const guid = obj->GetGUID();

    {
        OwnershipScope ownership(map, { anchor0, anchor1 });
        MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
        REQUIRE(fixture.AddToMap(obj));
        REQUIRE_FALSE(obj->IsInWorld());
        REQUIRE(MapPartitioningTestAccess::IsPendingDeferredAdd(map, obj));
        // e.g. TempSummon::UnSummon in the same tick; not in world, so not an MP-017 deferral
        map.AddObjectToRemoveList(obj);
        REQUIRE(obj->IsDestroyedObject());
    }

    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, obj));

    // the replay runs but must skip the destroyed object; the pending entry stays for RemoveFromMap
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
    REQUIRE_FALSE(obj->IsInWorld());
    REQUIRE_FALSE(obj->IsInGrid());
    REQUIRE(map.GetGameObject(guid) == nullptr);
    REQUIRE(GameObjectsInStore(map) == storeBefore);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, obj));
    REQUIRE(MapPartitioningTestAccess::IsPendingDeferredAdd(map, obj));

    // RemoveFromMap of an object that is in no grid must not trip ASSERT(IsInGrid())
    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(guid));
    REQUIRE(fixture.GetAliveObjectCount() == aliveBefore);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == activeBefore);
    REQUIRE(GameObjectsInStore(map) == storeBefore);
    REQUIRE(MapPartitioningTestAccess::GetPendingDeferredAddCount(map) == 0);

    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == activeBefore);
}

TEST_CASE("Deferred ops: AddToMap deferred twice for one object adds it exactly once", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* anchor1 = fixture.AddObject(Anchor(fixture, 1), true);
    size_t const storeBefore = GameObjectsInStore(map);
    size_t const activeBefore = MapPartitioningTestAccess::GetActiveNonPlayersSize(map);

    TestWorldObject* obj = fixture.CreateObject(Offset(Anchor(fixture, 1), 3.0f, 3.0f), true);

    SECTION("both requests from the worker")
    {
        {
            OwnershipScope ownership(map, { anchor0, anchor1 });
            MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
            REQUIRE(fixture.AddToMap(obj));
            REQUIRE(fixture.AddToMap(obj));
            REQUIRE_FALSE(obj->IsInWorld());
        }

        REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 2);
    }

    SECTION("the serial phase adds it before the replay")
    {
        {
            OwnershipScope ownership(map, { anchor0, anchor1 });
            MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
            REQUIRE(fixture.AddToMap(obj));
        }

        // no fan-out context: synchronous
        REQUIRE(fixture.AddToMap(obj));
        REQUIRE(obj->IsInWorld());
        REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
    }

    REQUIRE(obj->IsInWorld());
    REQUIRE(obj->IsInGrid());
    REQUIRE(map.GetGameObject(obj->GetGUID()) == obj);
    REQUIRE(GameObjectsInStore(map) == storeBefore + 1);
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, obj));
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == activeBefore + 1);
    REQUIRE(MapPartitioningTestAccess::GetPendingDeferredAddCount(map) == 0);

    fixture.Tick();
    REQUIRE(obj->GetUpdateCount() == 1);
    REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
}

TEST_CASE("Deferred ops: a callback queued by the worker after a deferred AddToMap sees the object in world", "[partition][deferred]")
{
    // Map::SummonCreature relies on this: it queues its InitSummon follow-up behind the
    // AddToMap replay on the same (FIFO per producer) queue.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* anchor1 = fixture.AddObject(Anchor(fixture, 1), true);

    TestWorldObject* obj = fixture.CreateObject(Offset(Anchor(fixture, 1), 3.0f, 3.0f), false);
    ObjectGuid const guid = obj->GetGUID();

    int beforeSawInWorld = -1;
    int afterSawInWorld = -1;
    {
        OwnershipScope ownership(map, { anchor0, anchor1 });
        MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
        map.AddFarSpellCallback([guid, &beforeSawInWorld](Map* m) { beforeSawInWorld = m->GetGameObject(guid) != nullptr ? 1 : 0; });
        REQUIRE(fixture.AddToMap(obj));
        map.AddFarSpellCallback([guid, &afterSawInWorld](Map* m) { afterSawInWorld = m->GetGameObject(guid) != nullptr ? 1 : 0; });
    }

    fixture.DelayedUpdateOnly();
    REQUIRE(beforeSawInWorld == 0);
    REQUIRE(afterSawInWorld == 1);
    REQUIRE(obj->IsInWorld());
}

TEST_CASE("Deferred ops: a fan-out context of a different Map does not defer or buffer anything on this Map", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* victim = fixture.AddObject(Anchor(fixture, 0), false);
    TestWorldObject* sleeper = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), false);
    fixture.AddObject(Anchor(fixture, 1), false);
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);

    TestWorldObject* crossShard = fixture.CreateObject(Offset(Anchor(fixture, 1), 3.0f, 3.0f), false);

    {
        // an unrelated (unpartitioned) map: its worker identity must not leak into `map`
        Map other(PartitionTestMap::FirstMapId + 1, time_t(300000), 0, DIFFICULTY_NONE);
        MapPartitioningTestAccess::ShardScope scope(other, 0);

        REQUIRE(Map::IsAnyFanOutInProgressOnThisThread());
        REQUIRE_FALSE(map.CurrentFanOutShardForThisMap().has_value());

        REQUIRE(fixture.AddToMap(crossShard));
        REQUIRE(crossShard->IsInWorld());

        map.AddObjectToRemoveList(victim);
        REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, victim));

        sleeper->setActive(true);
        REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, sleeper));

        TouchUpdateField(*sleeper, 1);
        REQUIRE(MapPartitioningTestAccess::IsInUpdateObjects(map, sleeper));
    }

    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    fixture.Tick();
}

// F24 / MP-019: Map::AddToMap<T> returns true when it defers (callers delete the object on false),
// so a caller that needs the object in world right away must ask Map::WouldDeferAddToMapAt first
// (only the DynamicObject overload fails the create instead). This pins that contract: the
// predicate is exact for every case where true does not mean "in world now".
TEST_CASE("MP/F24 WouldDeferAddToMapAt predicts every AddToMap that returns true without the object in world", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* anchor1 = fixture.AddObject(Anchor(fixture, 1), true);

    TestWorldObject* owned = fixture.CreateObject(Offset(Anchor(fixture, 0), 3.0f, 3.0f), false);
    TestWorldObject* foreignSlot = fixture.CreateObject(Offset(Anchor(fixture, 1), 3.0f, 3.0f), false);
    TestWorldObject* missingGrid = fixture.CreateObject(UncreatedGridPoint(fixture, 0), false);

    {
        OwnershipScope ownership(map, { anchor0, anchor1 });
        MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));

        for (TestWorldObject* obj : { owned, foreignSlot, missingGrid })
        {
            bool const predicted = map.WouldDeferAddToMapAt(obj->GetPositionX(), obj->GetPositionY());
            REQUIRE(fixture.AddToMap(obj));
            CHECK(obj->IsInWorld() == !predicted);
        }

        CHECK(owned->IsInWorld());
        CHECK_FALSE(foreignSlot->IsInWorld());
        CHECK_FALSE(missingGrid->IsInWorld());
    }

    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 2);
    REQUIRE(foreignSlot->IsInWorld());
    REQUIRE(missingGrid->IsInWorld());
    REQUIRE(MapPartitioningTestAccess::GetPendingDeferredAddCount(map) == 0);
}

// ---------------------------------------------------------------------------------------------
// Map::AddObjectToRemoveList from a worker

TEST_CASE("Deferred ops: AddObjectToRemoveList from the slot owning the object is buffered until the drain and deletes in DelayedUpdate",
    "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* victim = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* bystander = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), false);
    ObjectGuid const victimGuid = victim->GetGUID();
    ObjectGuid const bystanderGuid = bystander->GetGUID();
    size_t const storeBefore = GameObjectsInStore(map);
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, victim));

    {
        OwnershipScope ownership(map, { victim });
        MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(victim));
        map.AddObjectToRemoveList(victim);

        // the teardown half is synchronous on the worker...
        REQUIRE(victim->IsDestroyedObject());
        REQUIRE_FALSE(victim->IsInWorld());
        REQUIRE(map.GetGameObject(victimGuid) == nullptr);
        // ...only the insert into the Map-wide std::set is buffered
        REQUIRE_FALSE(MapPartitioningTestAccess::IsInRemoveList(map, victim));
        REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    }

    REQUIRE(GameObjectsInStore(map) == storeBefore - 1);
    // still referenced by the grid and the active set until the barrier deletes it
    REQUIRE(victim->IsInGrid());
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, victim));

    // the far-callback queue is not involved
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);

    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, victim));
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 1);
    REQUIRE(fixture.IsAlive(victimGuid));

    // a drain consumes the buffer: draining again adds nothing
    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 1);

    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    REQUIRE(fixture.IsAlive(bystanderGuid));
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 0);
    REQUIRE(GameObjectsInStore(map) == storeBefore - 1);

    // nothing left behind that the next ticks could trip over
    fixture.Tick();
    fixture.Tick();
    REQUIRE(fixture.IsAlive(bystanderGuid));
    REQUIRE(bystander->IsInWorld());
}

TEST_CASE("MP-017 AddObjectToRemoveList from a slot that does not own the object is a far callback and leaves the object untouched",
    "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* anchor1 = fixture.AddObject(Anchor(fixture, 1), true);
    TestWorldObject* victim = fixture.AddObject(Offset(Anchor(fixture, 1), 5.0f, 5.0f), false);
    ObjectGuid const victimGuid = victim->GetGUID();
    size_t const storeBefore = GameObjectsInStore(map);

    SECTION("only the foreign slot asks")
    {
        {
            OwnershipScope ownership(map, { anchor0, anchor1 });
            MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
            REQUIRE(map.IsUnsafeForCurrentThreadToTouch(victim));
            map.AddObjectToRemoveList(victim);

            // nothing of the teardown ran on the foreign worker
            REQUIRE_FALSE(victim->IsDestroyedObject());
            REQUIRE(victim->IsInWorld());
            REQUIRE(map.GetGameObject(victimGuid) == victim);
        }

        MapPartitioningTestAccess::DrainDeferredBuffers(map);
        REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
        REQUIRE(GameObjectsInStore(map) == storeBefore);

        // the replay re-resolves by GUID and removes it serially
        REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
        REQUIRE(victim->IsDestroyedObject());
        REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, victim));
    }

    SECTION("the owning slot removes it as well before the replay")
    {
        {
            OwnershipScope ownership(map, { anchor0, anchor1 });
            {
                MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
                map.AddObjectToRemoveList(victim);
                REQUIRE(victim->IsInWorld());
            }
            {
                MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 1)));
                REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(victim));
                map.AddObjectToRemoveList(victim);
                REQUIRE(victim->IsDestroyedObject());
            }
        }

        MapPartitioningTestAccess::DrainDeferredBuffers(map);
        REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 1);
        // the foreign request finds nothing any more and is a no-op
        REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
        REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 1);
    }

    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    REQUIRE(GameObjectsInStore(map) == storeBefore - 1);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    fixture.Tick();
    REQUIRE(anchor1->GetUpdateCount() == 1);
}

TEST_CASE("Deferred ops: an object requested for removal more than once is deleted exactly once", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* victim = fixture.AddObject(Anchor(fixture, 0), false);
    TestWorldObject* survivorA = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), true);
    TestWorldObject* survivorB = fixture.AddObject(Anchor(fixture, 1), true);
    ObjectGuid const victimGuid = victim->GetGUID();
    size_t const aliveBefore = fixture.GetAliveObjectCount();
    size_t const storeBefore = GameObjectsInStore(map);

    {
        // survivorA's slot owns the victim, survivorB's does not
        OwnershipScope ownership(map, { survivorA, survivorB });
        uint32 const owner = ownership.SlotAt(Anchor(fixture, 0));
        uint32 const other = ownership.SlotAt(Anchor(fixture, 1));
        REQUIRE(owner != other);

        SECTION("twice from the owning slot")
        {
            MapPartitioningTestAccess::ShardScope scope(map, owner);
            map.AddObjectToRemoveList(victim);
            map.AddObjectToRemoveList(victim);
        }

        SECTION("from a foreign slot and then from the owning slot")
        {
            {
                MapPartitioningTestAccess::ShardScope scope(map, other);
                map.AddObjectToRemoveList(victim);
            }
            {
                MapPartitioningTestAccess::ShardScope scope(map, owner);
                map.AddObjectToRemoveList(victim);
            }
        }

        SECTION("from every slot")
        {
            for (uint32 slot = 0; slot < fixture.GetShardCount(); ++slot)
            {
                MapPartitioningTestAccess::ShardScope scope(map, slot);
                map.AddObjectToRemoveList(victim);
                map.AddObjectToRemoveList(victim);
            }
        }

        SECTION("from the owning slot and from the serial phase before the drain")
        {
            {
                MapPartitioningTestAccess::ShardScope scope(map, owner);
                map.AddObjectToRemoveList(victim);
            }

            map.AddObjectToRemoveList(victim);
            REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 1);
        }

        SECTION("from the serial phase and then from a foreign slot")
        {
            map.AddObjectToRemoveList(victim);
            MapPartitioningTestAccess::ShardScope scope(map, other);
            map.AddObjectToRemoveList(victim);
        }
    }

    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 1);
    REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, victim));
    REQUIRE(fixture.IsAlive(victimGuid));
    REQUIRE(GameObjectsInStore(map) == storeBefore - 1);

    // DelayedUpdate also replays the foreign requests (MP-017): they find nothing any more
    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    REQUIRE(fixture.GetAliveObjectCount() == aliveBefore - 1);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE(GameObjectsInStore(map) == storeBefore - 1);

    // a second barrier has nothing left to delete
    fixture.Tick();
    REQUIRE(fixture.GetAliveObjectCount() == aliveBefore - 1);
    REQUIRE(survivorA->GetUpdateCount() == 1);
    REQUIRE(survivorB->GetUpdateCount() == 1);
}

TEST_CASE("Deferred ops: removal requests buffered by several slots are all merged by one drain", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3", 0);
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    uint32 const perShard = 5;

    std::vector<WorldObject*> anchors;
    std::vector<std::vector<TestWorldObject*>> victims(shardCount);
    std::vector<ObjectGuid> guids;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        anchors.push_back(fixture.AddObject(Offset(Anchor(fixture, shard), 0.0f, 20.0f), true));
        for (uint32 i = 0; i < perShard; ++i)
        {
            victims[shard].push_back(fixture.AddObject(Offset(Anchor(fixture, shard), float(i), 0.0f), false));
            guids.push_back(victims[shard].back()->GetGUID());
        }
    }

    TestWorldObject* survivor = fixture.AddObject(Offset(Anchor(fixture, 0), 0.0f, 10.0f), false);

    {
        OwnershipScope ownership(map, anchors);
        // descending shard order, to show the result does not depend on who buffered first
        for (uint32 shard = shardCount; shard-- > 0;)
        {
            MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, shard)));
            for (TestWorldObject* victim : victims[shard])
                map.AddObjectToRemoveList(victim);
        }
    }

    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == shardCount * perShard);
    for (uint32 shard = 0; shard < shardCount; ++shard)
        for (TestWorldObject* victim : victims[shard])
            REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, victim));
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInRemoveList(map, survivor));

    fixture.DelayedUpdateOnly();
    for (ObjectGuid const& guid : guids)
        REQUIRE_FALSE(fixture.IsAlive(guid));
    REQUIRE(fixture.GetAliveObjectCount() == 1 + shardCount);
    REQUIRE(GameObjectsInStore(map) == 1 + shardCount);
    REQUIRE(survivor->IsInWorld());
}

// ---------------------------------------------------------------------------------------------
// Map::AddToActive / RemoveFromActive from a worker (through WorldObject::setActive)

TEST_CASE("Deferred ops: setActive from a worker changes the active set only at the far-callback drain", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* waking = fixture.AddObject(Anchor(fixture, 0), false);
    TestWorldObject* dozing = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), true);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, waking));
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, dozing));
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 1);

    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        waking->setActive(true);
        dozing->setActive(false);

        // the per-object flag flips at once, the Map-wide set does not
        REQUIRE(waking->isActiveObject());
        REQUIRE_FALSE(dozing->isActiveObject());
        REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, waking));
        REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, dozing));
    }

    // not a PerShardDeferredBuffer client
    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, waking));
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, dozing));

    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 2);
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, waking));
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, dozing));
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 1);

    // a redundant request does not even reach the map
    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        waking->setActive(true);
        dozing->setActive(false);
    }
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
}

TEST_CASE("Deferred ops: setActive toggled twice by one worker replays in call order", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* inactive = fixture.AddObject(Anchor(fixture, 0), false);
    TestWorldObject* active = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), true);

    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        inactive->setActive(true);
        inactive->setActive(false);
        active->setActive(false);
        active->setActive(true);
    }

    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 4);
    REQUIRE_FALSE(inactive->isActiveObject());
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, inactive));
    REQUIRE(active->isActiveObject());
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, active));
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 1);
}

// F69 / F70. The AddToActive replay is skipped for a destroyed object while Map::RemoveFromMap
// still calls RemoveFromActive for it. The findings are about the spawn grid's unload-active lock
// count going out of balance, which needs an object with a spawn id (not settable on the
// fixture's objects) - see the report. What CAN be pinned here is the other half of the same
// bookkeeping: m_activeNonPlayers itself stays balanced and never keeps a deleted pointer.
TEST_CASE("MP/F69 MP/F70 setActive and despawn by a worker in one tick leave the active set balanced", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* keeper = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* woken = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), false);
    TestWorldObject* dozed = fixture.AddObject(Offset(Anchor(fixture, 0), 10.0f, 10.0f), true);
    ObjectGuid const wokenGuid = woken->GetGUID();
    ObjectGuid const dozedGuid = dozed->GetGUID();
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 2);

    // all three stand in keeper's (and dozed's) component: the slot owns them
    std::vector<WorldObject*> const planAnchors = { keeper, dozed };

    SECTION("setActive(true) then despawn: the AddToActive replay runs (MP-059) and RemoveFromMap takes it out again")
    {
        {
            OwnershipScope ownership(map, planAnchors);
            MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
            woken->setActive(true);
            map.AddObjectToRemoveList(woken);
            REQUIRE(woken->IsDestroyedObject());
        }

        MapPartitioningTestAccess::DrainDeferredBuffers(map);
        REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
        // MP-059: replayed even for a destroyed object, so the grid lock bookkeeping stays balanced
        REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, woken));
        REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 3);

        fixture.DelayedUpdateOnly();
        REQUIRE_FALSE(fixture.IsAlive(wokenGuid));
        REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 2);
        REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, keeper));
        REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, dozed));
    }

    SECTION("setActive(false) then despawn: the RemoveFromActive replay still runs and no deleted pointer stays behind")
    {
        {
            OwnershipScope ownership(map, planAnchors);
            MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
            dozed->setActive(false);
            map.AddObjectToRemoveList(dozed);
        }

        MapPartitioningTestAccess::DrainDeferredBuffers(map);
        REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, dozed));
        REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
        REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, dozed));

        fixture.DelayedUpdateOnly();
        REQUIRE_FALSE(fixture.IsAlive(dozedGuid));
        REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 1);
        REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, keeper));
    }

    SECTION("despawn then setActive(false): same outcome in the opposite call order")
    {
        {
            OwnershipScope ownership(map, planAnchors);
            MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
            map.AddObjectToRemoveList(dozed);
            dozed->setActive(false);
        }

        fixture.Tick();
        REQUIRE_FALSE(fixture.IsAlive(dozedGuid));
        REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 1);
        REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, keeper));
    }

    SECTION("despawn of an active object alone: RemoveFromMap erases it on the serial thread")
    {
        {
            OwnershipScope ownership(map, planAnchors);
            MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
            map.AddObjectToRemoveList(dozed);
        }

        REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
        fixture.Tick();
        REQUIRE_FALSE(fixture.IsAlive(dozedGuid));
        REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 1);
    }

    // the anchor collection of the next ticks walks m_activeNonPlayers: it must only contain
    // live objects (a stale pointer is a use-after-free here)
    uint32 const keeperUpdates = keeper->GetUpdateCount();
    fixture.Tick();
    fixture.Tick();
    REQUIRE(keeper->GetUpdateCount() == keeperUpdates + 2);
}

// NEW (not in the review's numbered findings; mentioned as a dropped note in verified-correct.md).
// Still fails in round 10: the AddToActive replay (MP-059) runs unconditionally and does not check
// whether the object is still meant to be active. A setActive(true) deferred by a worker
// followed by a setActive(false) in the serial part of the same tick (spill pass, a packet
// handler replay, ...) runs RemoveFromActive first (a no-op) and then the stale AddToActive: the
// object ends up in m_activeNonPlayers with isActiveObject() == false. Map::RemoveFromMap only
// erases active objects, so the entry outlives the object.
TEST_CASE("MP/NEW FIXED deferred AddToActive replay honours a later serial setActive(false)", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* obj = fixture.AddObject(Anchor(fixture, 0), false);

    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        obj->setActive(true);
    }

    // serial phase of the same tick, before DelayedUpdate
    obj->setActive(false);
    fixture.DelayedUpdateOnly();

    REQUIRE_FALSE(obj->isActiveObject());
    bool const inActiveSet = MapPartitioningTestAccess::IsInActiveNonPlayers(map, obj);
    CHECK(inActiveSet == obj->isActiveObject());

    // do not leave a pointer behind that teardown would not erase
    if (inActiveSet)
    {
        obj->setActive(true);
        obj->setActive(false);
    }
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, obj));
}

// NEW, mirror image of the case above. Fails on today's code: a setActive(false) deferred by a
// worker followed by a serial setActive(true) in the same tick (direct insert, a no-op because
// the entry is still there) is undone by the stale RemoveFromActive replay: the object is
// isActiveObject() but no longer in m_activeNonPlayers, so it silently stops driving updates.
TEST_CASE("MP/NEW FIXED deferred RemoveFromActive replay honours a later serial setActive(true)", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* obj = fixture.AddObject(Anchor(fixture, 0), true);

    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        obj->setActive(false);
    }

    obj->setActive(true);
    fixture.DelayedUpdateOnly();

    REQUIRE(obj->isActiveObject());
    CHECK(MapPartitioningTestAccess::IsInActiveNonPlayers(map, obj) == obj->isActiveObject());

    fixture.Tick();
    CHECK(obj->GetUpdateCount() == 1);
}

// ---------------------------------------------------------------------------------------------
// Map::AddUpdateObject / RemoveUpdateObject from a worker

TEST_CASE("Deferred ops: AddUpdateObject and RemoveUpdateObject from a worker reach the real set only at the drain", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* added = fixture.AddObject(Anchor(fixture, 0), false);
    TestWorldObject* removed = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), false);
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);

    // serial phase: direct
    map.AddUpdateObject(removed);
    REQUIRE(MapPartitioningTestAccess::IsInUpdateObjects(map, removed));

    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        map.AddUpdateObject(added);
        map.RemoveUpdateObject(removed);
        REQUIRE_FALSE(MapPartitioningTestAccess::IsInUpdateObjects(map, added));
        REQUIRE(MapPartitioningTestAccess::IsInUpdateObjects(map, removed));
    }

    // the far-callback queue is not involved
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInUpdateObjects(map, added));

    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE(MapPartitioningTestAccess::IsInUpdateObjects(map, added));
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInUpdateObjects(map, removed));
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 1);

    // the buffer was consumed: a second drain does not resurrect the removed entry or change anything
    map.RemoveUpdateObject(added);
    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);
}

TEST_CASE("Deferred ops: add and remove of one update object by one shard replay in call order", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* addThenRemove = fixture.AddObject(Anchor(fixture, 0), false);
    TestWorldObject* removeThenAdd = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), false);
    TestWorldObject* flapping = fixture.AddObject(Offset(Anchor(fixture, 0), 10.0f, 10.0f), false);
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);

    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        map.AddUpdateObject(addThenRemove);
        map.RemoveUpdateObject(removeThenAdd);
        for (uint32 i = 0; i < 5; ++i)
        {
            map.AddUpdateObject(flapping);
            map.RemoveUpdateObject(flapping);
        }
        map.AddUpdateObject(flapping);
        map.RemoveUpdateObject(addThenRemove);
        map.AddUpdateObject(removeThenAdd);
    }

    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    // "all adds then all removes" (two buffers instead of one) would get every one of these wrong
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInUpdateObjects(map, addThenRemove));
    REQUIRE(MapPartitioningTestAccess::IsInUpdateObjects(map, removeThenAdd));
    REQUIRE(MapPartitioningTestAccess::IsInUpdateObjects(map, flapping));
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 2);

    // SendObjectUpdates consumes the set (and asserts every entry is in world)
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);
}

TEST_CASE("Deferred ops: entries for one update object buffered by different shards replay shard-major not chronologically",
    "[partition][deferred]")
{
    // Documented limitation (Map::AddUpdateObject's comment, Map.h): DrainInto replays all of
    // shard 0's entries, then shard 1's, ... . That is only sound because all calls for one
    // object come from one shard per tick. This pins the documented order so that a change of
    // the drain order (or of that assumption) is a conscious one.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* obj = fixture.AddObject(Anchor(fixture, 0), false);
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);

    // chronologically: add (shard 1), then remove (shard 0) -> would be absent
    {
        MapPartitioningTestAccess::ShardScope scope(map, 1);
        map.AddUpdateObject(obj);
    }
    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        map.RemoveUpdateObject(obj);
    }

    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    // shard-major: remove (shard 0, a no-op), then add (shard 1) -> present
    REQUIRE(MapPartitioningTestAccess::IsInUpdateObjects(map, obj));

    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);
}

TEST_CASE("Deferred ops: a field change and a despawn by a worker in one tick leave no out-of-world object in the update set",
    "[partition][deferred]")
{
    // Map::SendObjectUpdates does ASSERT(obj->IsInWorld()) on every entry of _updateObjects, so a
    // lost or reordered RemoveUpdateObject would abort the server at the end of Map::Update.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* victim = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* changed = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), false);
    ObjectGuid const victimGuid = victim->GetGUID();
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);

    {
        OwnershipScope ownership(map, { victim });
        MapPartitioningTestAccess::ShardScope scope(map, ownership.SlotAt(Anchor(fixture, 0)));
        TouchUpdateField(*victim, 1);
        TouchUpdateField(*changed, 1);
        // m_objectUpdated gates the pair: a second change does not push a second entry
        TouchUpdateField(*changed, 2);
        map.AddObjectToRemoveList(victim);
        REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);
    }

    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInUpdateObjects(map, victim));
    REQUIRE(MapPartitioningTestAccess::IsInUpdateObjects(map, changed));
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 1);
    REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, victim));

    fixture.Tick();
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);
    REQUIRE(changed->IsInWorld());
}

// ---------------------------------------------------------------------------------------------
// real fan-out ticks: operations issued from PartitionWorkerPool threads

namespace
{
    struct WorkerProbe
    {
        std::atomic<TestWorldObject*> SyncObject{ nullptr };
        std::atomic<TestWorldObject*> DeferredObject{ nullptr };
        std::atomic<int32> SyncAddResult{ -1 };
        std::atomic<int32> SyncInWorldOnReturn{ -1 };
        std::atomic<int32> SyncFoundInStore{ -1 };
        std::atomic<int32> DeferredAddResult{ -1 };
        std::atomic<int32> DeferredInWorldOnReturn{ -1 };
        std::atomic<int32> ShardSeenByHook{ -100 };
        std::atomic<std::thread::id> Thread{ std::thread::id() };
    };
}

TEST_CASE("Deferred ops: the serial spill pass sees every worker buffer merged and every slot task finished", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("spill pass ordering");
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();

    // A loaded grid that no anchor owns: only the serial spill pass (MP-057) ever visits it. Only an
    // active object loads a grid, so load it with one and take that away again.
    Position const spillPos = UncreatedGridPoint(fixture, 2);
    {
        TestWorldObject* loader = fixture.AddObject(Offset(spillPos, 20.0f, 20.0f), true);
        fixture.DestroyObject(loader);
    }

    std::vector<TestWorldObject*> anchors(shardCount);
    std::vector<TestWorldObject*> victims(shardCount);
    std::vector<TestWorldObject*> sleepers(shardCount);
    std::vector<ObjectGuid> victimGuids(shardCount);
    std::deque<WorkerProbe> probes(shardCount);
    Rendezvous rendezvous(shardCount);
    std::atomic<uint32> finishedHooks{ 0 };

    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        Position const anchorPos = Anchor(fixture, shard);
        anchors[shard] = fixture.AddObject(anchorPos, true);
        victims[shard] = fixture.AddObject(Offset(anchorPos, 10.0f, 0.0f), false);
        sleepers[shard] = fixture.AddObject(Offset(anchorPos, 0.0f, 10.0f), false);
        victimGuids[shard] = victims[shard]->GetGUID();
    }

    // Two more anchors in anchors[0]'s component. The first update of either of them teleports both
    // (raw, no grid bookkeeping) into the unowned grid; whichever of them is visited after that
    // cannot visit its cells from its slot and is handed to the spill pass.
    Position const homeA = Offset(Anchor(fixture, 0), 20.0f, 0.0f);
    Position const homeB = Offset(Anchor(fixture, 0), 25.0f, 0.0f);
    TestWorldObject* jumperA = fixture.AddObject(homeA, true);
    TestWorldObject* jumperB = fixture.AddObject(homeB, true);

    TestWorldObject* spillObserver = fixture.AddObject(spillPos, false);
    TestWorldObject* spillVictim = fixture.AddObject(Offset(spillPos, 0.0f, 5.0f), false);
    ObjectGuid const spillVictimGuid = spillVictim->GetGUID();
    TestWorldObject* spillSleeper = fixture.AddObject(Offset(Anchor(fixture, 2), 20.0f, 20.0f), false);

    // settle: nothing pending from the setup
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);
    REQUIRE(spillObserver->GetUpdateCount() == 0);
    size_t const activeBefore = MapPartitioningTestAccess::GetActiveNonPlayersSize(map);
    REQUIRE(activeBefore == shardCount + 2);
    size_t const storeBefore = GameObjectsInStore(map);

    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        anchors[shard]->SetUpdateHook([&, shard](TestWorldObject& self, uint32 /*diff*/)
        {
            WorkerProbe& probe = probes[shard];
            // all slot tasks are provably running at the same time
            rendezvous.ArriveAndWait();

            Optional<uint32> current = map.CurrentFanOutShardForThisMap();
            probe.ShardSeenByHook = current ? int32(*current) : -1;
            probe.Thread = std::this_thread::get_id();

            // PerShardDeferredBuffer clients
            map.AddObjectToRemoveList(victims[shard]);
            TouchUpdateField(self, 1);

            // far-callback clients
            sleepers[shard]->setActive(true);

            TestWorldObject* syncObject = fixture.CreateObject(Offset(Anchor(fixture, shard), 3.0f, 3.0f), false);
            probe.SyncAddResult = fixture.AddToMap(syncObject) ? 1 : 0;
            probe.SyncInWorldOnReturn = syncObject->IsInWorld() ? 1 : 0;
            probe.SyncFoundInStore = map.GetGameObject(syncObject->GetGUID()) == syncObject ? 1 : 0;
            probe.SyncObject = syncObject;

            TestWorldObject* deferredObject = fixture.CreateObject(Offset(Anchor(fixture, (shard + 1) % shardCount), 6.0f, 6.0f), true);
            probe.DeferredAddResult = fixture.AddToMap(deferredObject) ? 1 : 0;
            probe.DeferredInWorldOnReturn = deferredObject->IsInWorld() ? 1 : 0;
            probe.DeferredObject = deferredObject;

            ++finishedHooks;
        });
    }

    std::atomic<bool> jumped{ false };
    auto jump = [&](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        if (jumped.exchange(true))
            return;
        jumperA->TeleportRaw(spillPos.GetPositionX() + 2.0f, spillPos.GetPositionY());
        jumperB->TeleportRaw(spillPos.GetPositionX() - 2.0f, spillPos.GetPositionY());
    };
    jumperA->SetUpdateHook(jump);
    jumperB->SetUpdateHook(jump);

    // what the observer (spill pass, calling thread) saw
    struct SpillView
    {
        uint32 Runs = 0;
        uint32 FinishedHooks = 0;
        bool OnMainThread = false;
        bool FanOutContextSet = true;
        bool OwnershipLive = true;
        uint32 VictimsInRemoveList = 0;
        size_t RemoveListSize = 0;
        uint32 AnchorsInUpdateObjects = 0;
        uint32 SyncObjectsInWorld = 0;
        uint32 DeferredObjectsInWorld = 0;
        uint32 SleepersInActiveSet = 0;
        bool OwnRemoveVisibleAtOnce = false;
        bool OwnActivateVisibleAtOnce = false;
        bool OwnCrossShardAddInWorldAtOnce = false;
        bool OwnFieldChangeVisibleAtOnce = false;
    } view;

    TestWorldObject* spillCreated = nullptr;
    spillObserver->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        ++view.Runs;
        view.FinishedHooks = finishedHooks.load();
        view.OnMainThread = std::this_thread::get_id() == fixture.GetMainThread();
        view.FanOutContextSet = Map::IsAnyFanOutInProgressOnThisThread();
        view.OwnershipLive = MapPartitioningTestAccess::IsFanOutOwnershipLive(map);
        view.RemoveListSize = MapPartitioningTestAccess::GetRemoveListSize(map);
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            if (MapPartitioningTestAccess::IsInRemoveList(map, victims[shard]))
                ++view.VictimsInRemoveList;
            if (MapPartitioningTestAccess::IsInUpdateObjects(map, anchors[shard]))
                ++view.AnchorsInUpdateObjects;
            if (TestWorldObject* syncObject = probes[shard].SyncObject.load(); syncObject && syncObject->IsInWorld())
                ++view.SyncObjectsInWorld;
            if (TestWorldObject* deferredObject = probes[shard].DeferredObject.load(); deferredObject && deferredObject->IsInWorld())
                ++view.DeferredObjectsInWorld;
            if (MapPartitioningTestAccess::IsInActiveNonPlayers(map, sleepers[shard]))
                ++view.SleepersInActiveSet;
        }

        // the spill pass has no fan-out context: its own operations are applied directly
        map.AddObjectToRemoveList(spillVictim);
        view.OwnRemoveVisibleAtOnce = MapPartitioningTestAccess::IsInRemoveList(map, spillVictim);
        spillSleeper->setActive(true);
        view.OwnActivateVisibleAtOnce = MapPartitioningTestAccess::IsInActiveNonPlayers(map, spillSleeper);
        spillCreated = fixture.CreateObject(Offset(Anchor(fixture, 3), 20.0f, 20.0f), false);
        view.OwnCrossShardAddInWorldAtOnce = fixture.AddToMap(spillCreated) && spillCreated->IsInWorld();
        TouchUpdateField(self, 1);
        view.OwnFieldChangeVisibleAtOnce = MapPartitioningTestAccess::IsInUpdateObjects(map, &self);
    });

    fixture.UpdateOnly();

    // put the jumpers back where their registered cells are
    jumperA->TeleportRaw(homeA.GetPositionX(), homeA.GetPositionY());
    jumperB->TeleportRaw(homeB.GetPositionX(), homeB.GetPositionY());
    jumperA->SetUpdateHook({});
    jumperB->SetUpdateHook({});

    REQUIRE_FALSE(rendezvous.TimedOut.load());
    REQUIRE(finishedHooks.load() == shardCount);
    REQUIRE(jumped.load());

    Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
    REQUIRE(stats.SlotsUsed == shardCount);
    REQUIRE(stats.SpilledAnchors >= 1);
    REQUIRE(stats.ForeignCellAccesses == 0);

    std::unordered_set<std::thread::id> workerThreads;
    std::unordered_set<int32> slots;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        CAPTURE(shard);
        WorkerProbe& probe = probes[shard];
        REQUIRE(probe.ShardSeenByHook.load() >= 0);
        slots.insert(probe.ShardSeenByHook.load());
        workerThreads.insert(probe.Thread.load());

        // own area, existing grid: synchronous on the worker
        REQUIRE(probe.SyncAddResult.load() == 1);
        REQUIRE(probe.SyncInWorldOnReturn.load() == 1);
        REQUIRE(probe.SyncFoundInStore.load() == 1);
        // another slot's area: reported as accepted, not in world when AddToMap returned
        REQUIRE(probe.DeferredAddResult.load() == 1);
        REQUIRE(probe.DeferredInWorldOnReturn.load() == 0);
    }
    // the rendezvous needed them to overlap: distinct slots on distinct threads
    REQUIRE(slots.size() == shardCount);
    REQUIRE(workerThreads.size() == shardCount);

    // ---- the ordering guarantee: join -> EndFanOutOwnership -> DrainDeferredBuffers -> spill pass ----
    REQUIRE(view.Runs == 1);
    REQUIRE(view.OnMainThread);
    REQUIRE_FALSE(view.FanOutContextSet);
    REQUIRE_FALSE(view.OwnershipLive);
    REQUIRE(view.FinishedHooks == shardCount);
    REQUIRE(view.VictimsInRemoveList == shardCount);
    REQUIRE(view.RemoveListSize == shardCount);
    REQUIRE(view.AnchorsInUpdateObjects == shardCount);
    REQUIRE(view.SyncObjectsInWorld == shardCount);
    // far-callback work is NOT part of that drain: it is replayed by DelayedUpdate
    REQUIRE(view.DeferredObjectsInWorld == 0);
    REQUIRE(view.SleepersInActiveSet == 0);
    // and the spill pass itself writes the real containers
    REQUIRE(view.OwnRemoveVisibleAtOnce);
    REQUIRE(view.OwnActivateVisibleAtOnce);
    REQUIRE(view.OwnCrossShardAddInWorldAtOnce);
    REQUIRE(view.OwnFieldChangeVisibleAtOnce);

    // ---- after Map::Update, before the barrier ----
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);   // consumed by SendObjectUpdates
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == shardCount + 1);
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == activeBefore + 1);   // spillSleeper only
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        CAPTURE(shard);
        REQUIRE(fixture.IsAlive(victimGuids[shard]));
        REQUIRE_FALSE(victims[shard]->IsInWorld());
        REQUIRE_FALSE(probes[shard].DeferredObject.load()->IsInWorld());
        REQUIRE(sleepers[shard]->isActiveObject());
        REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, sleepers[shard]));
    }
    // + sync objects + the spill pass's object - victims - spillVictim
    REQUIRE(GameObjectsInStore(map) == storeBefore + shardCount + 1 - shardCount - 1);

    // ---- the barrier ----
    for (uint32 shard = 0; shard < shardCount; ++shard)
        anchors[shard]->SetUpdateHook({});
    spillObserver->SetUpdateHook({});
    fixture.DelayedUpdateOnly();

    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE_FALSE(fixture.IsAlive(spillVictimGuid));
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        CAPTURE(shard);
        uint32 const destShard = (shard + 1) % shardCount;
        TestWorldObject* deferredObject = probes[shard].DeferredObject.load();
        REQUIRE_FALSE(fixture.IsAlive(victimGuids[shard]));
        REQUIRE(deferredObject->IsInWorld());
        REQUIRE(deferredObject->IsInGrid());
        REQUIRE(map.ShardOf(deferredObject) == destShard);
        REQUIRE(map.GetGameObject(deferredObject->GetGUID()) == deferredObject);
        REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, deferredObject));
        REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, sleepers[shard]));
        REQUIRE(map.ShardOf(probes[shard].SyncObject.load()) == shard);
        REQUIRE(deferredObject->GetUpdateCount() == 0);
    }
    // + sleepers + deferred (active) objects + spillSleeper
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == activeBefore + 2 * shardCount + 1);
    REQUIRE(GameObjectsInStore(map) == storeBefore + shardCount + 1 - shardCount - 1 + shardCount);
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    REQUIRE(MapPartitioningTestAccess::GetPendingDeferredAddCount(map) == 0);

    // ---- next tick: a deferred object is an ordinary member of its destination's component ----
    fixture.Tick();
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        CAPTURE(shard);
        uint32 const destShard = (shard + 1) % shardCount;
        TestWorldObject* deferredObject = probes[shard].DeferredObject.load();
        REQUIRE(deferredObject->GetUpdateCount() == 1);
        REQUIRE(deferredObject->GetMaxConcurrentUpdates() == 1);
        REQUIRE(deferredObject->GetLastFanOutShard() >= 0);
        REQUIRE(deferredObject->GetLastFanOutShard() == anchors[destShard]->GetLastFanOutShard());
        REQUIRE(deferredObject->GetLastUpdateThread() == anchors[destShard]->GetLastUpdateThread());
        REQUIRE(probes[shard].SyncObject.load()->GetMaxConcurrentUpdates() <= 1);
    }
}

TEST_CASE("Deferred ops: an object that despawns itself from its worker hook lives until DelayedUpdate and dies once", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("self despawn");
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* anchor1 = fixture.AddObject(Anchor(fixture, 1), true);
    TestWorldObject* suicidal = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), true);
    TestWorldObject* killerA = fixture.AddObject(Offset(Anchor(fixture, 0), 10.0f, 10.0f), true);
    TestWorldObject* killerB = fixture.AddObject(Offset(Anchor(fixture, 0), 15.0f, 15.0f), true);
    TestWorldObject* shared = fixture.AddObject(Offset(Anchor(fixture, 0), 20.0f, 20.0f), false);
    ObjectGuid const suicidalGuid = suicidal->GetGUID();
    ObjectGuid const sharedGuid = shared->GetGUID();
    size_t const aliveBefore = fixture.GetAliveObjectCount();

    std::atomic<uint32> workerHookRuns{ 0 };
    std::atomic<uint32> hooksOutsideFanOut{ 0 };
    auto countRun = [&]()
    {
        ++workerHookRuns;
        if (!map.CurrentFanOutShardForThisMap())
            ++hooksOutsideFanOut;
    };

    suicidal->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        countRun();
        TouchUpdateField(self, 1);
        self.GetMap()->AddObjectToRemoveList(&self);
    });
    // two objects of the same component ask for the same victim in the same tick
    auto killShared = [&](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        countRun();
        map.AddObjectToRemoveList(shared);
    };
    killerA->SetUpdateHook(killShared);
    killerB->SetUpdateHook(killShared);

    fixture.UpdateOnly();

    REQUIRE(workerHookRuns.load() == 3);
    REQUIRE(hooksOutsideFanOut.load() == 0);
    REQUIRE(suicidal->GetUpdateCount() == 1);

    // merged into the real list by Map::Update, nothing deleted yet
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 2);
    REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, suicidal));
    REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, shared));
    REQUIRE(fixture.IsAlive(suicidalGuid));
    REQUIRE(fixture.IsAlive(sharedGuid));
    REQUIRE(suicidal->IsDestroyedObject());
    REQUIRE_FALSE(suicidal->IsInWorld());
    REQUIRE_FALSE(shared->IsInWorld());
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, suicidal));
    // its own field change did not leave it in the update set (SendObjectUpdates would have asserted)
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);

    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(suicidalGuid));
    REQUIRE_FALSE(fixture.IsAlive(sharedGuid));
    REQUIRE(fixture.GetAliveObjectCount() == aliveBefore - 2);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 4);

    // the survivors keep ticking; the hooks now ask for an object that is already gone, so drop them
    killerA->SetUpdateHook({});
    killerB->SetUpdateHook({});
    fixture.Tick();
    REQUIRE(anchor0->GetUpdateCount() == 2);
    REQUIRE(anchor1->GetUpdateCount() == 2);
    REQUIRE(killerA->GetUpdateCount() == 2);
    REQUIRE(fixture.GetAliveObjectCount() == aliveBefore - 2);
}

TEST_CASE("Deferred ops: setActive from worker hooks takes effect for the next tick", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("setActive from hooks");
    Map& map = fixture.GetMap();

    Position const lonelyPos = UncreatedGridPoint(fixture, 0);
    {
        // load the grid the lonely object lives in (only an active object does that), then leave
        TestWorldObject* loader = fixture.AddObject(Offset(lonelyPos, 20.0f, 20.0f), true);
        fixture.DestroyObject(loader);
    }

    TestWorldObject* waker = fixture.AddObject(Anchor(fixture, 0), true);
    // far from every active object: never updated until it is made active
    TestWorldObject* lonely = fixture.AddObject(lonelyPos, false);
    // the only active object anywhere near itself
    TestWorldObject* quitter = fixture.AddObject(Anchor(fixture, 1), true);
    TestWorldObject* quitterNeighbour = fixture.AddObject(Offset(Anchor(fixture, 1), 5.0f, 5.0f), false);

    std::atomic<uint32> hooksOutsideFanOut{ 0 };
    waker->SetUpdateHook([&](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        if (!map.CurrentFanOutShardForThisMap())
            ++hooksOutsideFanOut;
        lonely->setActive(true);
    });
    quitter->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (!map.CurrentFanOutShardForThisMap())
            ++hooksOutsideFanOut;
        self.setActive(false);
    });

    fixture.UpdateOnly();

    REQUIRE(hooksOutsideFanOut.load() == 0);
    REQUIRE(waker->GetUpdateCount() == 1);
    REQUIRE(quitter->GetUpdateCount() == 1);
    REQUIRE(quitterNeighbour->GetUpdateCount() == 1);
    REQUIRE(lonely->GetUpdateCount() == 0);

    // flags flipped on the workers, the Map-wide set untouched until the barrier
    REQUIRE(lonely->isActiveObject());
    REQUIRE_FALSE(quitter->isActiveObject());
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, lonely));
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, quitter));
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 2);

    fixture.DelayedUpdateOnly();
    REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, lonely));
    REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, quitter));
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == 2);

    waker->SetUpdateHook({});
    quitter->SetUpdateHook({});
    fixture.Tick();

    // the woken object now is an anchor of its own and is updated by a slot task
    REQUIRE(lonely->GetUpdateCount() == 1);
    REQUIRE(lonely->GetLastFanOutShard() >= 0);
    // nothing activates the quitter's cell any more
    REQUIRE(quitter->GetUpdateCount() == 1);
    REQUIRE(quitterNeighbour->GetUpdateCount() == 1);
    REQUIRE(waker->GetUpdateCount() == 2);
    REQUIRE(map.GetLastFanOutTickStats().Anchors == 2);
}

TEST_CASE("Deferred ops: with the kill-switch latched hooks run serially and nothing is deferred", "[partition][deferred]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 6;
    PartitionTestMap fixture(mapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* actor = fixture.AddObject(Anchor(fixture, 0), true);
    TestWorldObject* victim = fixture.AddObject(Offset(Anchor(fixture, 0), 5.0f, 5.0f), false);
    TestWorldObject* sleeper = fixture.AddObject(Offset(Anchor(fixture, 0), 10.0f, 10.0f), false);
    fixture.AddObject(Anchor(fixture, 1), true);
    ObjectGuid const victimGuid = victim->GetGUID();

    sMapPartitionMgr->SetForceDisabled(mapId, true);

    struct
    {
        uint32 Runs = 0;
        bool OnMainThread = false;
        bool FanOutContextSet = true;
        bool CrossShardAddInWorld = false;
        bool MissingGridAddInWorld = false;
        bool RemoveVisible = false;
        bool ActivateVisible = false;
        bool FieldChangeVisible = false;
    } seen;

    actor->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        ++seen.Runs;
        seen.OnMainThread = std::this_thread::get_id() == fixture.GetMainThread();
        seen.FanOutContextSet = Map::IsAnyFanOutInProgressOnThisThread();

        TestWorldObject* crossShard = fixture.CreateObject(Offset(Anchor(fixture, 1), 3.0f, 3.0f), false);
        seen.CrossShardAddInWorld = fixture.AddToMap(crossShard) && crossShard->IsInWorld();
        TestWorldObject* missingGrid = fixture.CreateObject(UncreatedGridPoint(fixture, 0), false);
        seen.MissingGridAddInWorld = fixture.AddToMap(missingGrid) && missingGrid->IsInWorld();

        map.AddObjectToRemoveList(victim);
        seen.RemoveVisible = MapPartitioningTestAccess::IsInRemoveList(map, victim);
        sleeper->setActive(true);
        seen.ActivateVisible = MapPartitioningTestAccess::IsInActiveNonPlayers(map, sleeper);
        TouchUpdateField(self, 1);
        seen.FieldChangeVisible = MapPartitioningTestAccess::IsInUpdateObjects(map, &self);
    });

    fixture.UpdateOnly();

    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(seen.Runs == 1);
    REQUIRE(seen.OnMainThread);
    REQUIRE_FALSE(seen.FanOutContextSet);
    REQUIRE(seen.CrossShardAddInWorld);
    REQUIRE(seen.MissingGridAddInWorld);
    REQUIRE(seen.RemoveVisible);
    REQUIRE(seen.ActivateVisible);
    REQUIRE(seen.FieldChangeVisible);
    // nothing was queued for the barrier
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);

    actor->SetUpdateHook({});
    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
}

// F22 (fixed by MP-017): two slots despawning the same GUID-referenced object that neither of them
// owns used to tear it down concurrently (SetDestroyedObject / CleanupsBeforeDelete run on the
// calling worker). Now neither worker touches it: each request is a far callback, the first replay
// removes it serially and the second one finds nothing.
TEST_CASE("MP/F22 one object despawned by two slots that do not own it is torn down once at the barrier", "[partition][deferred]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("F22 concurrent despawn");
    Map& map = fixture.GetMap();

    // in shard 2, inactive and far from every active object: nobody owns or updates it, both
    // requesters reach it "by GUID" from another slot
    TestWorldObject* victim = fixture.AddObject(Anchor(fixture, 2), false);
    ObjectGuid const victimGuid = victim->GetGUID();
    TestWorldObject* requesters[2] = { fixture.AddObject(Anchor(fixture, 0), true), fixture.AddObject(Anchor(fixture, 1), true) };
    size_t const aliveBefore = fixture.GetAliveObjectCount();

    Rendezvous rendezvous(2);
    std::atomic<uint32> unsafeVerdicts{ 0 };
    for (TestWorldObject* requester : requesters)
    {
        requester->SetUpdateHook([&](TestWorldObject& /*self*/, uint32 /*diff*/)
        {
            rendezvous.ArriveAndWait();
            if (map.IsUnsafeForCurrentThreadToTouch(victim))
                ++unsafeVerdicts;
            map.AddObjectToRemoveList(victim);
        });
    }

    fixture.UpdateOnly();
    REQUIRE_FALSE(rendezvous.TimedOut.load());
    REQUIRE(unsafeVerdicts.load() == 2);
    // untouched until the barrier
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE(victim->IsInWorld());
    REQUIRE_FALSE(victim->IsDestroyedObject());
    REQUIRE(GameObjectsInStore(map) == 3);

    for (TestWorldObject* requester : requesters)
        requester->SetUpdateHook({});
    fixture.DelayedUpdateOnly();
    REQUIRE(map.GetLastFanOutTickStats().DeferredFromWorkers == 2);
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    REQUIRE(fixture.GetAliveObjectCount() == aliveBefore - 1);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);

    fixture.Tick();
    REQUIRE(fixture.GetAliveObjectCount() == aliveBefore - 1);
}

// ---------------------------------------------------------------------------------------------
// volume

// Hidden: needs nine slot tasks inside their hooks at the same time (nine hardware threads).
TEST_CASE("Deferred ops: thousands of operations issued by all shard workers in the same ticks lose none", "[partition-hidden][deferred][.stress]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3", 0);
    Watchdog watchdog("deferred ops volume", std::chrono::seconds(600));
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    REQUIRE(shardCount == 9);

    // Every shard's hook waits until all nine are inside at once; with fewer threads able to run slot tasks the rendezvous can
    // never complete, so the case is skipped there (CI runners have four).
    uint32 const slotCapacity = MapPartitionMgr::GetWorkerThreadBudget() + 1;
    if (slotCapacity < shardCount)
    {
        WARN("skipped: only " << slotCapacity << " threads can run slot tasks at once, this case needs " << shardCount);
        return;
    }

    uint32 const rounds = 3 + StressScale();
    uint32 const createdPerRound = 250;     // synchronous inserts per shard and round
    uint32 const deferredPerRound = 250;    // foreign-shard inserts per shard and round
    uint32 const removedPerRound = 125;     // removal requests per shard and round (from round 2 on)

    struct ShardState
    {
        // touched by this shard's worker during a tick and by the main thread between ticks
        std::vector<TestWorldObject*> Own;
        std::vector<ObjectGuid> RemovedGuids;
        std::vector<TestWorldObject*> Deferred;
        uint32 ActiveOwn = 0;
        uint32 ActiveDeferred = 0;
        std::atomic<uint32> SyncNotInWorld{ 0 };
        std::atomic<uint32> SyncNotInStore{ 0 };
        std::atomic<uint32> DeferredInWorldEarly{ 0 };
        std::atomic<uint32> AddToMapFailed{ 0 };
        std::atomic<uint32> WrongShard{ 0 };
        std::atomic<uint32> Operations{ 0 };
    };

    std::deque<ShardState> states(shardCount);
    std::vector<TestWorldObject*> anchors(shardCount);
    Rendezvous rendezvous(shardCount);

    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        anchors[shard] = fixture.AddObject(Anchor(fixture, shard), true);
        anchors[shard]->SetUpdateHook([&, shard](TestWorldObject& self, uint32 diff)
        {
            ShardState& state = states[shard];
            // slot numbers are not shard numbers; every hook must run inside a slot task
            if (!map.CurrentFanOutShardForThisMap())
                ++state.WrongShard;

            // every shard is inside its hook before any of them starts issuing operations
            rendezvous.ArriveAndWait();

            Position const anchorPos = Anchor(fixture, shard);
            Position const foreignPos = Anchor(fixture, (shard + 1) % shardCount);

            // 1. despawn the oldest objects this shard created (every other one is asked for twice)
            if (state.Own.size() >= removedPerRound + createdPerRound)
            {
                for (uint32 i = 0; i < removedPerRound; ++i)
                {
                    TestWorldObject* victim = state.Own[i];
                    state.RemovedGuids.push_back(victim->GetGUID());
                    if (victim->isActiveObject())
                        --state.ActiveOwn;
                    TouchUpdateField(*victim, diff + 1000);
                    map.AddObjectToRemoveList(victim);
                    if (i % 2)
                        map.AddObjectToRemoveList(victim);
                    state.Operations += 2 + (i % 2);
                }
                state.Own.erase(state.Own.begin(), state.Own.begin() + removedPerRound);
            }

            // 2. toggle the active flag of the survivors and dirty them
            for (std::size_t i = 0; i < state.Own.size(); ++i)
            {
                TestWorldObject* obj = state.Own[i];
                if (i % 3 == 0)
                {
                    bool const on = !obj->isActiveObject();
                    obj->setActive(on);
                    if (on)
                        ++state.ActiveOwn;
                    else
                        --state.ActiveOwn;
                    ++state.Operations;
                }

                TouchUpdateField(*obj, diff);
                map.AddUpdateObject(obj);
                state.Operations += 2;
            }

            // 3. synchronous inserts next to the anchor (owned area, existing grid)
            for (uint32 i = 0; i < createdPerRound; ++i)
            {
                TestWorldObject* obj = fixture.CreateObject(Offset(anchorPos, 1.0f + float(i % 8), 1.0f + float((i / 8) % 8)), false);
                if (!fixture.AddToMap(obj))
                    ++state.AddToMapFailed;
                if (!obj->IsInWorld())
                    ++state.SyncNotInWorld;
                if (map.GetGameObject(obj->GetGUID()) != obj)
                    ++state.SyncNotInStore;
                state.Own.push_back(obj);
                ++state.Operations;
            }

            // 4. deferred inserts into the next anchor's area (every fourth one active)
            for (uint32 i = 0; i < deferredPerRound; ++i)
            {
                bool const active = i % 4 == 0;
                TestWorldObject* obj = fixture.CreateObject(Offset(foreignPos, -1.0f - float(i % 8), -1.0f - float((i / 8) % 8)), active);
                if (active)
                    ++state.ActiveDeferred;
                if (!fixture.AddToMap(obj))
                    ++state.AddToMapFailed;
                if (obj->IsInWorld())
                    ++state.DeferredInWorldEarly;
                state.Deferred.push_back(obj);
                ++state.Operations;
            }

            TouchUpdateField(self, diff);
        });
    }

    uint32 totalOperations = 0;
    for (uint32 round = 1; round <= rounds; ++round)
    {
        CAPTURE(round);
        rendezvous.Arrived = 0;
        fixture.Tick(round);

        REQUIRE_FALSE(rendezvous.TimedOut.load());
        REQUIRE(rendezvous.Arrived.load() == shardCount);
        REQUIRE(map.GetLastFanOutTickStats().ForeignCellAccesses == 0);

        size_t expectedAlive = shardCount;
        size_t expectedActive = shardCount;
        totalOperations = 0;
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            CAPTURE(shard);
            ShardState& state = states[shard];
            ShardState& previous = states[(shard + shardCount - 1) % shardCount];
            REQUIRE(state.WrongShard.load() == 0);
            REQUIRE(state.AddToMapFailed.load() == 0);
            REQUIRE(state.SyncNotInWorld.load() == 0);
            REQUIRE(state.SyncNotInStore.load() == 0);
            REQUIRE(state.DeferredInWorldEarly.load() == 0);
            REQUIRE(anchors[shard]->GetUpdateCount() == round);
            REQUIRE(anchors[shard]->GetMaxConcurrentUpdates() == 1);
            totalOperations += state.Operations.load();

            REQUIRE(state.Deferred.size() == std::size_t(round) * deferredPerRound);
            expectedAlive += state.Own.size() + state.Deferred.size();
            expectedActive += state.ActiveOwn + state.ActiveDeferred;

            // this shard's store: its anchor, its own live objects, everything the previous shard sent over
            REQUIRE(map.GetObjectsStoreShard(shard).Size<GameObject>() == 1 + state.Own.size() + previous.Deferred.size());

            uint32 notInWorld = 0;
            uint32 wrongShard = 0;
            uint32 activeMismatch = 0;
            for (TestWorldObject* obj : state.Own)
            {
                notInWorld += obj->IsInWorld() ? 0 : 1;
                wrongShard += map.ShardOf(obj) == shard ? 0 : 1;
                activeMismatch += MapPartitioningTestAccess::IsInActiveNonPlayers(map, obj) == obj->isActiveObject() ? 0 : 1;
            }
            for (TestWorldObject* obj : state.Deferred)
            {
                notInWorld += obj->IsInWorld() ? 0 : 1;
                wrongShard += map.ShardOf(obj) == (shard + 1) % shardCount ? 0 : 1;
                activeMismatch += MapPartitioningTestAccess::IsInActiveNonPlayers(map, obj) == obj->isActiveObject() ? 0 : 1;
            }
            REQUIRE(notInWorld == 0);
            REQUIRE(wrongShard == 0);
            REQUIRE(activeMismatch == 0);

            uint32 stillAlive = 0;
            for (ObjectGuid const& guid : state.RemovedGuids)
                stillAlive += fixture.IsAlive(guid) ? 1 : 0;
            REQUIRE(stillAlive == 0);
            if (round >= 3)
                REQUIRE(state.RemovedGuids.size() == std::size_t(round - 2) * removedPerRound);
        }

        REQUIRE(fixture.GetAliveObjectCount() == expectedAlive);
        REQUIRE(GameObjectsInStore(map) == expectedAlive);
        REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == expectedActive);
        REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
        REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);
        REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    }

    // the test did what its name says
    REQUIRE(totalOperations >= 20000);
}

// Hidden: 6000 objects and a 600 s watchdog; run with "[.stress]" or "[stress]".
TEST_CASE("Deferred ops: removal requests for thousands of objects from all shard workers in one tick are all honoured",
    "[partition-hidden][deferred][stress][.stress]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("mass removal", std::chrono::seconds(600));
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    uint32 const perShard = 1500 * StressScale();

    std::vector<std::vector<TestWorldObject*>> victims(shardCount);
    std::vector<ObjectGuid> guids;
    std::vector<TestWorldObject*> anchors(shardCount);
    Rendezvous rendezvous(shardCount);

    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        Position const anchorPos = Anchor(fixture, shard);
        anchors[shard] = fixture.AddObject(anchorPos, true);
        for (uint32 i = 0; i < perShard; ++i)
        {
            // every tenth victim is active, so RemoveFromMap also has to take it out of the active set
            victims[shard].push_back(fixture.AddObject(Offset(anchorPos, 1.0f + float(i % 16), 1.0f + float((i / 16) % 16)), i % 10 == 0));
            guids.push_back(victims[shard].back()->GetGUID());
        }

        anchors[shard]->SetUpdateHook([&, shard](TestWorldObject& /*self*/, uint32 /*diff*/)
        {
            rendezvous.ArriveAndWait();
            for (TestWorldObject* victim : victims[shard])
            {
                TouchUpdateField(*victim, 7);
                map.AddObjectToRemoveList(victim);
            }
        });
    }

    REQUIRE(fixture.GetAliveObjectCount() == std::size_t(shardCount) * (perShard + 1));

    fixture.UpdateOnly();
    REQUIRE_FALSE(rendezvous.TimedOut.load());
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == std::size_t(shardCount) * perShard);
    REQUIRE(fixture.GetAliveObjectCount() == std::size_t(shardCount) * (perShard + 1));
    REQUIRE(GameObjectsInStore(map) == shardCount);
    REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);

    for (uint32 shard = 0; shard < shardCount; ++shard)
        anchors[shard]->SetUpdateHook({});
    fixture.DelayedUpdateOnly();

    uint32 stillAlive = 0;
    for (ObjectGuid const& guid : guids)
        stillAlive += fixture.IsAlive(guid) ? 1 : 0;
    REQUIRE(stillAlive == 0);
    REQUIRE(fixture.GetAliveObjectCount() == shardCount);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(map) == shardCount);

    fixture.Tick();
    for (uint32 shard = 0; shard < shardCount; ++shard)
        REQUIRE(anchors[shard]->GetUpdateCount() == 2);
}

// ---------------------------------------------------------------------------------------------
// teardown

TEST_CASE("Deferred ops: a map torn down with worker operations still pending frees everything and replays nothing", "[partition][deferred]")
{
    std::atomic<uint32> callbacksRun{ 0 };
    std::atomic<uint32> hookRuns{ 0 };

    SECTION("after a real fan-out Update without the DelayedUpdate barrier")
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 7, "2x2", 0);
        Watchdog watchdog("teardown with pending work");
        Map& map = fixture.GetMap();
        uint32 const shardCount = fixture.GetShardCount();

        std::vector<TestWorldObject*> victims(shardCount);
        std::vector<TestWorldObject*> sleepers(shardCount);
        std::vector<TestWorldObject*> quitters(shardCount);
        std::deque<std::atomic<TestWorldObject*>> deferred(shardCount);
        std::deque<std::atomic<TestWorldObject*>> deferredAndDespawned(shardCount);
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            Position const anchorPos = Anchor(fixture, shard);
            victims[shard] = fixture.AddObject(Offset(anchorPos, 5.0f, 0.0f), true);
            sleepers[shard] = fixture.AddObject(Offset(anchorPos, 10.0f, 0.0f), false);
            quitters[shard] = fixture.AddObject(Offset(anchorPos, 15.0f, 0.0f), true);

            TestWorldObject* anchor = fixture.AddObject(anchorPos, true);
            anchor->SetUpdateHook([&, shard](TestWorldObject& self, uint32 /*diff*/)
            {
                ++hookRuns;
                Position const foreignPos = Anchor(fixture, (shard + 1) % shardCount);

                TestWorldObject* pending = fixture.CreateObject(Offset(foreignPos, -3.0f, -3.0f), true);
                fixture.AddToMap(pending);
                deferred[shard] = pending;

                TestWorldObject* doomed = fixture.CreateObject(Offset(foreignPos, -6.0f, -6.0f), true);
                fixture.AddToMap(doomed);
                map.AddObjectToRemoveList(doomed);
                deferredAndDespawned[shard] = doomed;

                map.AddObjectToRemoveList(victims[shard]);
                sleepers[shard]->setActive(true);
                quitters[shard]->setActive(false);
                TouchUpdateField(self, 1);
                map.AddFarSpellCallback([&callbacksRun](Map* /*map*/) { ++callbacksRun; });
            });
        }

        fixture.UpdateOnly();

        REQUIRE(hookRuns.load() == shardCount);
        // everything below is still pending when the fixture goes out of scope
        REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 2 * shardCount);
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            CAPTURE(shard);
            REQUIRE_FALSE(deferred[shard].load()->IsInWorld());
            REQUIRE_FALSE(deferredAndDespawned[shard].load()->IsInWorld());
            REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, victims[shard]));
            REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, deferredAndDespawned[shard].load()));
            REQUIRE_FALSE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, sleepers[shard]));
            REQUIRE(MapPartitioningTestAccess::IsInActiveNonPlayers(map, quitters[shard]));
        }
        REQUIRE(callbacksRun.load() == 0);
    }

    SECTION("with entries still sitting in the per-shard buffers")
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 7, "2x2", 0);
        Map& map = fixture.GetMap();

        TestWorldObject* victim = fixture.AddObject(Anchor(fixture, 0), true);
        TestWorldObject* twice = fixture.AddObject(Anchor(fixture, 1), true);
        TestWorldObject* changed = fixture.AddObject(Offset(Anchor(fixture, 1), 5.0f, 5.0f), false);
        TestWorldObject* sleeper = fixture.AddObject(Offset(Anchor(fixture, 1), 10.0f, 10.0f), false);
        TestWorldObject* pending = fixture.CreateObject(Offset(Anchor(fixture, 2), 3.0f, 3.0f), true);
        fixture.Tick();

        {
            // no live ownership: the removals of in-world objects become far callbacks (MP-017)
            // and the add defers; none of it is ever drained
            MapPartitioningTestAccess::ShardScope scope(map, 0);
            map.AddObjectToRemoveList(victim);
            map.AddObjectToRemoveList(twice);
            REQUIRE(fixture.AddToMap(pending));
            map.AddFarSpellCallback([&callbacksRun](Map* /*map*/) { ++callbacksRun; });
        }
        {
            MapPartitioningTestAccess::ShardScope scope(map, 1);
            map.AddObjectToRemoveList(twice);
            TouchUpdateField(*changed, 1);
            sleeper->setActive(true);
        }

        // never drained by the test
        REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
        REQUIRE(MapPartitioningTestAccess::GetUpdateObjectsSize(map) == 0);
        REQUIRE_FALSE(pending->IsInWorld());
    }

    // deferred callbacks are dropped at teardown, never replayed against a dying map
    REQUIRE(callbacksRun.load() == 0);
    REQUIRE_FALSE(sMapPartitionMgr->IsEnabled());

    // and the next map starts clean
    PartitionTestMap next(PartitionTestMap::FirstMapId + 7, "2x2", 0);
    REQUIRE(next.GetAliveObjectCount() == 0);
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(next.GetMap()) == 0);
    REQUIRE(MapPartitioningTestAccess::GetActiveNonPlayersSize(next.GetMap()) == 0);
    TestWorldObject* obj = next.AddObject(Anchor(next, 0), true);
    next.Tick();
    REQUIRE(obj->GetUpdateCount() == 1);
    REQUIRE(callbacksRun.load() == 0);
}
