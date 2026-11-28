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

#include "GridDefines.h"
#include "PartitionTestFixture.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <map>
#include <random>
#include <set>

// Per-object shard bookkeeping of a real partitioned Map: Map::ShardOf, the per-shard objects
// store (_objectsStore / _objectShardIndex), Map::TransferObjectToPartition,
// Map::TransferWorldObjectToPartition, Map::ResolveCrossPartitionPair and the position based
// cross-partition transfer queued by Map::GameObjectRelocation (applied at the
// Map::DelayedUpdate barrier).
//
// Vocabulary used below:
//   bookkeeping shard = Map::ShardOf(obj) (which _objectsStore shard holds the object)
//   position shard    = Map::GetPartitionIndexForObject(obj) (where the object stands)

namespace
{
    uint32 const MapId = PartitionTestMap::FirstMapId + 20;

    struct LayoutCase
    {
        char const* Name;
        uint32 Columns;
        uint32 Rows;
    };

    LayoutCase const Layouts[] =
    {
        { "2x2", 2, 2 },
        { "3x3", 3, 3 },
        { "4x2", 4, 2 }
    };

    // Multiplier for the iteration counts of the [stress] cases.
    uint32 StressScale()
    {
        char const* value = std::getenv("ARGUS_TEST_STRESS");
        if (!value)
            return 1;

        int parsed = std::atoi(value);
        return parsed > 0 ? uint32(parsed) : 1;
    }

    float GridLowEdge(uint32 grid)
    {
        return (float(grid) - float(CENTER_GRID_ID)) * SIZE_OF_GRIDS;
    }

    // A point inside grid (gridX, gridY) at the given fraction (0..1, exclusive) of its extent.
    // Fractions well away from 0 and 1 keep the point clear of float rounding at grid edges.
    Position GridPoint(uint32 gridX, uint32 gridY, float fractionX = 0.5f, float fractionY = 0.5f)
    {
        return Position(GridLowEdge(gridX) + fractionX * SIZE_OF_GRIDS, GridLowEdge(gridY) + fractionY * SIZE_OF_GRIDS, 0.0f, 0.0f);
    }

    // Row-major shard index of a grid in an even "<columns>x<rows>" split, computed without
    // looking at the Map's layout (the remainder of 64 / n goes to the last column / row).
    uint32 ExpectedShardForGrid(LayoutCase const& layout, uint32 gridX, uint32 gridY)
    {
        uint32 column = std::min(gridX / (MAX_NUMBER_OF_GRIDS / layout.Columns), layout.Columns - 1);
        uint32 row = std::min(gridY / (MAX_NUMBER_OF_GRIDS / layout.Rows), layout.Rows - 1);
        return row * layout.Columns + column;
    }

    PartitionGridRange const& RangeOf(Map const& map, uint32 shard)
    {
        return MapPartitioningTestAccess::GetCachedLayout(map)->GetRange(shard);
    }

    // A grid in the middle of the shard (far from every shard edge for 2x2 .. 4x4 layouts).
    void MiddleGridOf(Map const& map, uint32 shard, uint32& gridX, uint32& gridY)
    {
        PartitionGridRange const& range = RangeOf(map, shard);
        gridX = (range.MinGridX + range.MaxGridX) / 2;
        gridY = (range.MinGridY + range.MaxGridY) / 2;
    }

    Position MiddlePointOf(Map const& map, uint32 shard, float fractionX = 0.5f, float fractionY = 0.5f)
    {
        uint32 gridX, gridY;
        MiddleGridOf(map, shard, gridX, gridY);
        return GridPoint(gridX, gridY, fractionX, fractionY);
    }

    // Every objects-store shard that holds an entry for guid (must be exactly one for a stored object).
    std::vector<uint32> StoreShardsHolding(Map const& map, ObjectGuid const& guid)
    {
        std::vector<uint32> shards;
        for (uint32 shard = 0; shard < map.GetObjectsStoreShardCount(); ++shard)
            if (map.GetObjectsStoreShard(shard).Find<GameObject>(guid))
                shards.push_back(shard);

        return shards;
    }

    std::vector<size_t> StoreSizes(Map const& map)
    {
        std::vector<size_t> sizes;
        for (uint32 shard = 0; shard < map.GetObjectsStoreShardCount(); ++shard)
            sizes.push_back(map.GetObjectsStoreShard(shard).Size<GameObject>());

        return sizes;
    }

    std::vector<size_t> Sizes(std::initializer_list<size_t> sizes)
    {
        return std::vector<size_t>(sizes);
    }

    // True if obj is stored exactly once, in `shard`, and every lookup path agrees.
    bool IsStoredExactlyIn(Map& map, TestWorldObject* obj, uint32 shard)
    {
        ObjectGuid guid = obj->GetGUID();
        return MapPartitioningTestAccess::HasObjectShardIndex(map, guid)
            && map.ShardOf(obj) == shard
            && StoreShardsHolding(map, guid) == std::vector<uint32>{ shard }
            && map.GetObjectsStoreShard(shard).Find<GameObject>(guid) == obj
            && map.GetGameObject(guid) == obj;
    }

    // MP-082: a single-shard map keeps no _objectShardIndex entries; the object is simply in store shard 0.
    bool IsStoredUnindexed(Map& map, TestWorldObject* obj)
    {
        ObjectGuid guid = obj->GetGUID();
        return !MapPartitioningTestAccess::HasObjectShardIndex(map, guid)
            && map.ShardOf(obj) == 0
            && StoreShardsHolding(map, guid) == std::vector<uint32>{ 0 }
            && map.GetObjectsStoreShard(0).Find<GameObject>(guid) == obj
            && map.GetGameObject(guid) == obj;
    }

    // True if no trace of obj is left in the objects store.
    bool IsAbsentFromStore(Map& map, ObjectGuid const& guid)
    {
        return !MapPartitioningTestAccess::HasObjectShardIndex(map, guid)
            && StoreShardsHolding(map, guid).empty()
            && map.GetGameObject(guid) == nullptr;
    }

    // Lets N update hooks wait for each other so that they provably overlap. Times out instead
    // of hanging if the map were to run them one after the other.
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

    // RAII: engages the Map Partitioning kill switch for a map id and always releases it.
    struct KillSwitchGuard
    {
        explicit KillSwitchGuard(uint32 mapId) : _mapId(mapId) { sMapPartitionMgr->SetForceDisabled(_mapId, true); }
        ~KillSwitchGuard() { sMapPartitionMgr->SetForceDisabled(_mapId, false); }

        void Release() { sMapPartitionMgr->SetForceDisabled(_mapId, false); }

    private:
        uint32 _mapId;
    };
}

// ---------------------------------------------------------------------------------------------
// ShardOf / objects-store membership by position

TEST_CASE("Shard bookkeeping: objects anywhere inside a shard are recorded in that shard for 2x2 3x3 and 4x2 layouts", "[partition][bookkeeping]")
{
    for (LayoutCase const& layout : Layouts)
    {
        PartitionTestMap fixture(MapId, layout.Name);
        Map& map = fixture.GetMap();
        uint32 const shardCount = layout.Columns * layout.Rows;
        CAPTURE(layout.Name);

        REQUIRE(fixture.GetShardCount() == shardCount);
        REQUIRE(map.GetObjectsStoreShardCount() == shardCount);

        size_t total = 0;
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            CAPTURE(shard);
            PartitionGridRange const& range = RangeOf(map, shard);

            // the four corner grids of the shard's range plus a grid in the middle
            uint32 middleX, middleY;
            MiddleGridOf(map, shard, middleX, middleY);
            std::pair<uint32, uint32> const grids[] =
            {
                { range.MinGridX, range.MinGridY }, { range.MaxGridX, range.MinGridY },
                { range.MinGridX, range.MaxGridY }, { range.MaxGridX, range.MaxGridY },
                { middleX, middleY }
            };

            size_t inShard = 0;
            for (auto const& [gridX, gridY] : grids)
            {
                CAPTURE(gridX, gridY);
                // the layout numbers its shards row-major: X is the column axis, Y the row axis
                REQUIRE(ExpectedShardForGrid(layout, gridX, gridY) == shard);

                TestWorldObject* obj = fixture.AddObject(GridPoint(gridX, gridY));
                ++inShard;
                REQUIRE(obj->IsInWorld());
                REQUIRE(map.GetPartitionIndexForObject(obj) == shard);
                REQUIRE(IsStoredExactlyIn(map, obj, shard));
                REQUIRE(map.GetObjectsStoreShard(shard).Size<GameObject>() == inShard);
            }

            // the fixture's own shard centre agrees as well
            TestWorldObject* center = fixture.AddObject(fixture.ShardCenter(shard));
            ++inShard;
            REQUIRE(IsStoredExactlyIn(map, center, shard));

            total += inShard;
            REQUIRE(map.GetObjectsStoreSize<GameObject>() == total);
        }

        // nothing leaked into a neighbouring shard's store
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            CAPTURE(shard);
            REQUIRE(map.GetObjectsStoreShard(shard).Size<GameObject>() == 6);
        }
    }
}

TEST_CASE("Shard bookkeeping: an object exactly on the 2x2 split lines belongs to the shard on the high side", "[partition][bookkeeping]")
{
    // The 2x2 split lines are x = 0 and y = 0: grid 32 starts exactly there, and 0.0f is the one
    // edge coordinate that is exact in floating point.
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();
    float const mid = 8000.0f;
    float const below = -0.01f;

    struct EdgeCase
    {
        float X;
        float Y;
        uint32 Shard;
    };

    EdgeCase const cases[] =
    {
        { 0.0f, 0.0f, 3 },      // the four-corner point: high column and high row
        { below, below, 0 },
        { 0.0f, below, 1 },
        { below, 0.0f, 2 },
        { 0.0f, -mid, 1 },      // on the vertical line in the low row
        { below, -mid, 0 },
        { 0.0f, mid, 3 },       // on the vertical line in the high row
        { below, mid, 2 },
        { -mid, 0.0f, 2 },      // on the horizontal line in the low column
        { -mid, below, 0 },
        { mid, 0.0f, 3 },       // on the horizontal line in the high column
        { mid, below, 1 }
    };

    std::map<uint32, size_t> perShard;
    for (EdgeCase const& edge : cases)
    {
        CAPTURE(edge.X, edge.Y, edge.Shard);
        TestWorldObject* obj = fixture.AddObject(edge.X, edge.Y);
        ++perShard[edge.Shard];
        REQUIRE(fixture.ShardAt(edge.X, edge.Y) == edge.Shard);
        REQUIRE(map.GetPartitionIndexForObject(obj) == edge.Shard);
        REQUIRE(IsStoredExactlyIn(map, obj, edge.Shard));
    }

    for (uint32 shard = 0; shard < 4; ++shard)
    {
        CAPTURE(shard);
        REQUIRE(map.GetObjectsStoreShard(shard).Size<GameObject>() == perShard[shard]);
    }
}

TEST_CASE("Shard bookkeeping: objects one yard either side of an inner shard edge are recorded on their own side", "[partition][bookkeeping]")
{
    for (LayoutCase const& layout : Layouts)
    {
        PartitionTestMap fixture(MapId, layout.Name);
        Map& map = fixture.GetMap();
        CAPTURE(layout.Name);

        for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
        {
            CAPTURE(shard);
            PartitionGridRange const& range = RangeOf(map, shard);
            Position middle = MiddlePointOf(map, shard);

            if (range.MinGridX > 0)
            {
                // low X edge: the neighbour is the previous column of the same row
                float edge = GridLowEdge(range.MinGridX);
                TestWorldObject* inside = fixture.AddObject(edge + 1.0f, middle.GetPositionY());
                TestWorldObject* outside = fixture.AddObject(edge - 1.0f, middle.GetPositionY());
                REQUIRE(IsStoredExactlyIn(map, inside, shard));
                REQUIRE(IsStoredExactlyIn(map, outside, shard - 1));
                // IsCrossPartition is a thread-safety verdict now, not a layout comparison: serial code is never cross
                REQUIRE_FALSE(map.IsCrossPartition(inside, outside));

                // exactly on the edge (subject to float rounding): one of the two, and every
                // lookup agrees on which
                TestWorldObject* onEdge = fixture.AddObject(edge, middle.GetPositionY());
                uint32 edgeShard = map.ShardOf(onEdge);
                REQUIRE((edgeShard == shard || edgeShard == shard - 1));
                REQUIRE(edgeShard == map.GetPartitionIndexForObject(onEdge));
                REQUIRE(IsStoredExactlyIn(map, onEdge, edgeShard));
            }

            if (range.MinGridY > 0)
            {
                // low Y edge: the neighbour is the same column of the previous row
                float edge = GridLowEdge(range.MinGridY);
                TestWorldObject* inside = fixture.AddObject(middle.GetPositionX(), edge + 1.0f);
                TestWorldObject* outside = fixture.AddObject(middle.GetPositionX(), edge - 1.0f);
                REQUIRE(IsStoredExactlyIn(map, inside, shard));
                REQUIRE(IsStoredExactlyIn(map, outside, shard - layout.Columns));
                // IsCrossPartition is a thread-safety verdict now, not a layout comparison: serial code is never cross
                REQUIRE_FALSE(map.IsCrossPartition(inside, outside));

                TestWorldObject* onEdge = fixture.AddObject(middle.GetPositionX(), edge);
                uint32 edgeShard = map.ShardOf(onEdge);
                REQUIRE((edgeShard == shard || edgeShard == shard - layout.Columns));
                REQUIRE(edgeShard == map.GetPartitionIndexForObject(onEdge));
                REQUIRE(IsStoredExactlyIn(map, onEdge, edgeShard));
            }
        }

        // every object is stored exactly once in total
        size_t sum = 0;
        for (size_t size : StoreSizes(map))
            sum += size;
        REQUIRE(sum == fixture.GetAliveObjectCount());
        REQUIRE(map.GetObjectsStoreSize<GameObject>() == fixture.GetAliveObjectCount());
    }
}

TEST_CASE("Shard bookkeeping: an object outside the objects store has no index entry and ShardOf follows its live position", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* obj = fixture.CreateObject(MiddlePointOf(map, 0));
    ObjectGuid guid = obj->GetGUID();

    REQUIRE_FALSE(obj->IsInWorld());
    REQUIRE(IsAbsentFromStore(map, guid));
    REQUIRE(map.ShardOf(obj) == 0);

    // no cached entry: the answer is recomputed from the position on every call
    for (uint32 shard : { 3u, 1u, 2u, 0u })
    {
        CAPTURE(shard);
        Position pos = MiddlePointOf(map, shard);
        obj->TeleportRaw(pos.GetPositionX(), pos.GetPositionY());
        REQUIRE(map.ShardOf(obj) == shard);
        REQUIRE_FALSE(MapPartitioningTestAccess::HasObjectShardIndex(map, guid));
    }

    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 0);

    // once stored, the recorded shard wins over the live position
    REQUIRE(fixture.AddToMap(obj));
    REQUIRE(IsStoredExactlyIn(map, obj, 0));
    map.TransferObjectToPartition<GameObject>(obj, 2);
    REQUIRE(map.ShardOf(obj) == 2);
    REQUIRE(map.GetPartitionIndexForObject(obj) == 0);
}

// ---------------------------------------------------------------------------------------------
// TransferObjectToPartition / TransferWorldObjectToPartition

TEST_CASE("Shard bookkeeping: TransferObjectToPartition to the shard the object is already in changes nothing", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* obj = fixture.AddObject(MiddlePointOf(map, 1));
    TestWorldObject* neighbour = fixture.AddObject(MiddlePointOf(map, 1, 0.3f, 0.3f));
    Position before = obj->GetPosition();

    for (uint32 round = 0; round < 3; ++round)
    {
        map.TransferObjectToPartition<GameObject>(obj, 1);
        map.TransferWorldObjectToPartition(obj, 1);

        REQUIRE(IsStoredExactlyIn(map, obj, 1));
        REQUIRE(IsStoredExactlyIn(map, neighbour, 1));
        REQUIRE(StoreSizes(map) == Sizes({ 0, 2, 0, 0 }));
        REQUIRE(obj->GetPosition() == before);
        REQUIRE(obj->IsInWorld());
        REQUIRE(obj->IsInGrid());
    }
}

TEST_CASE("Shard bookkeeping: TransferObjectToPartition moves only the bookkeeping and can move it back", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* obj = fixture.AddObject(MiddlePointOf(map, 0));
    TestWorldObject* bystander = fixture.AddObject(MiddlePointOf(map, 0, 0.3f, 0.3f));
    TestWorldObject* resident = fixture.AddObject(MiddlePointOf(map, 3));
    Position const before = obj->GetPosition();

    REQUIRE(StoreSizes(map) == Sizes({ 2, 0, 0, 1 }));

    // there
    map.TransferObjectToPartition<GameObject>(obj, 3);
    REQUIRE(IsStoredExactlyIn(map, obj, 3));
    REQUIRE(StoreSizes(map) == Sizes({ 1, 0, 0, 2 }));
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 3);

    // a pure ownership transfer: position and world state are untouched
    REQUIRE(obj->GetPosition() == before);
    REQUIRE(map.GetPartitionIndexForObject(obj) == 0);
    REQUIRE(obj->IsInWorld());
    REQUIRE(obj->IsInGrid());

    // nobody else moved
    REQUIRE(IsStoredExactlyIn(map, bystander, 0));
    REQUIRE(IsStoredExactlyIn(map, resident, 3));

    // and back
    map.TransferObjectToPartition<GameObject>(obj, 0);
    REQUIRE(IsStoredExactlyIn(map, obj, 0));
    REQUIRE(StoreSizes(map) == Sizes({ 2, 0, 0, 1 }));
    REQUIRE(obj->GetPosition() == before);
}

TEST_CASE("Shard bookkeeping: an object can be transferred through every shard of a 3x3 layout", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "3x3");
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();

    // one resident per shard plus the traveller, which starts in shard 4 (the middle one)
    std::vector<TestWorldObject*> residents;
    for (uint32 shard = 0; shard < shardCount; ++shard)
        residents.push_back(fixture.AddObject(MiddlePointOf(map, shard)));

    TestWorldObject* traveller = fixture.AddObject(MiddlePointOf(map, 4, 0.3f, 0.3f));

    // every ordered pair (from, to) of shards, through both entry points
    bool useGenericEntryPoint = false;
    for (uint32 from = 0; from < shardCount; ++from)
    {
        for (uint32 to = 0; to < shardCount; ++to)
        {
            CAPTURE(from, to);
            map.TransferObjectToPartition<GameObject>(traveller, from);
            REQUIRE(IsStoredExactlyIn(map, traveller, from));

            if (useGenericEntryPoint)
                map.TransferWorldObjectToPartition(traveller, to);
            else
                map.TransferObjectToPartition<GameObject>(traveller, to);
            useGenericEntryPoint = !useGenericEntryPoint;

            REQUIRE(IsStoredExactlyIn(map, traveller, to));
            for (uint32 shard = 0; shard < shardCount; ++shard)
            {
                CAPTURE(shard);
                REQUIRE(map.GetObjectsStoreShard(shard).Size<GameObject>() == (shard == to ? 2u : 1u));
                REQUIRE(IsStoredExactlyIn(map, residents[shard], shard));
            }
            REQUIRE(map.GetObjectsStoreSize<GameObject>() == shardCount + 1);
        }
    }

    REQUIRE(map.GetPartitionIndexForObject(traveller) == 4);
}

TEST_CASE("Shard bookkeeping: TransferWorldObjectToPartition dispatches a GameObject to the GameObject store", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "4x2");
    Map& map = fixture.GetMap();

    TestWorldObject* obj = fixture.AddObject(MiddlePointOf(map, 5));
    REQUIRE(IsStoredExactlyIn(map, obj, 5));

    // takes a WorldObject*: the runtime type decides which typed store is used
    WorldObject* asWorldObject = obj;
    map.TransferWorldObjectToPartition(asWorldObject, 2);

    REQUIRE(IsStoredExactlyIn(map, obj, 2));
    REQUIRE(map.GetObjectsStoreShard(2).Size<GameObject>() == 1);
    REQUIRE(map.GetObjectsStoreShard(5).Size<GameObject>() == 0);
    // not filed under one of the other tracked types
    REQUIRE(map.GetObjectsStoreShard(2).Size<Creature>() == 0);
    REQUIRE(map.GetObjectsStoreShard(2).Size<AreaTrigger>() == 0);
    REQUIRE(map.GetObjectsStoreShard(2).Size<DynamicObject>() == 0);
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 1);
}

TEST_CASE("Shard bookkeeping: removing a transferred object clears the shard it was transferred to", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* obj = fixture.AddObject(MiddlePointOf(map, 0));
    TestWorldObject* other = fixture.AddObject(MiddlePointOf(map, 2));
    ObjectGuid guid = obj->GetGUID();

    map.TransferObjectToPartition<GameObject>(obj, 2);
    REQUIRE(StoreSizes(map) == Sizes({ 0, 0, 2, 0 }));

    // removal uses the recorded shard (2), not the position shard (0)
    fixture.RemoveFromMap(obj);
    REQUIRE(IsAbsentFromStore(map, guid));
    REQUIRE(StoreSizes(map) == Sizes({ 0, 0, 1, 0 }));
    REQUIRE(IsStoredExactlyIn(map, other, 2));
    // with the entry gone the answer falls back to the position
    REQUIRE(map.ShardOf(obj) == 0);

    // a re-add starts from the position again: the old pin is forgotten
    REQUIRE(fixture.AddToMap(obj));
    REQUIRE(IsStoredExactlyIn(map, obj, 0));
    REQUIRE(StoreSizes(map) == Sizes({ 1, 0, 1, 0 }));

    // destroying a transferred object leaves nothing behind either
    map.TransferObjectToPartition<GameObject>(obj, 3);
    fixture.DestroyObject(obj);
    REQUIRE_FALSE(fixture.IsAlive(guid));
    REQUIRE(IsAbsentFromStore(map, guid));
    REQUIRE(StoreSizes(map) == Sizes({ 0, 0, 1, 0 }));
}

// OPEN production bug (still present in round 10): TransferObjectToPartition has no "is it stored at all" check, so
// ShardOf falls back to the position (shard 1) and the Remove/Insert pair creates a store and index entry.
TEST_CASE("MP/NEW OPEN BUG Shard bookkeeping: transferring an object that is not in the objects store must not create an entry for it",
    "[partition][bookkeeping]")
{
    // Not a numbered review finding: build/_review/verified-correct.md lists it as a residual risk
    // ("TransferObjectToPartition on an object absent from _objectShardIndex would Insert it into
    // _objectsStore[target] and create an index entry for an object that was never stored").
    // TransferObjectToPartition is documented as MOVING existing bookkeeping. For an object with
    // none (ShardOf falls back to the position) it inserts a brand new entry instead, so a GUID
    // lookup starts returning an object that is not in the world.
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* ghost = fixture.CreateObject(MiddlePointOf(map, 1));
    ObjectGuid guid = ghost->GetGUID();
    REQUIRE_FALSE(ghost->IsInWorld());
    REQUIRE(IsAbsentFromStore(map, guid));

    map.TransferWorldObjectToPartition(ghost, 0);

    bool const hasIndex = MapPartitioningTestAccess::HasObjectShardIndex(map, guid);
    GameObject* const found = map.GetGameObject(guid);
    size_t const stored = map.GetObjectsStoreSize<GameObject>();

    // undo the phantom entry before asserting so that the fixture tears down cleanly
    if (hasIndex)
        map.RemoveFromObjectsStore<GameObject>(ghost);

    CHECK_FALSE(hasIndex);
    CHECK(found == nullptr);
    CHECK(stored == 0);
}

// HIDDEN [.crash]: aborts the process by design. TransferObjectToPartition ASSERTs that it is not
// running on a fan-out worker thread (every caller must defer to the barrier first); under a
// ShardScope the calling thread looks like such a worker, so the ASSERT fires. Run explicitly to
// confirm the tripwire is still there (expected result: abort with the ASSERT message). In a build
// where ASSERT is compiled out the transfer silently goes through and the REQUIRE below fails.
TEST_CASE("Shard bookkeeping: TransferObjectToPartition from a fan-out worker context trips its ASSERT", "[partition-hidden][bookkeeping][.crash]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();
    TestWorldObject* obj = fixture.AddObject(MiddlePointOf(map, 0));

    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        map.TransferObjectToPartition<GameObject>(obj, 1);
    }

    // only reached if the ASSERT did not fire
    REQUIRE(map.ShardOf(obj) == 0);
}

// ---------------------------------------------------------------------------------------------
// ResolveCrossPartitionPair

TEST_CASE("Shard bookkeeping: ResolveCrossPartitionPair moves the second object onto the first one's shard", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(MiddlePointOf(map, 0));
    TestWorldObject* b = fixture.AddObject(MiddlePointOf(map, 3));
    TestWorldObject* bystanderOfB = fixture.AddObject(MiddlePointOf(map, 3, 0.3f, 0.3f));
    Position const posA = a->GetPosition();
    Position const posB = b->GetPosition();

    // IsCrossPartition is a thread-safety verdict now (serial code: never), not a layout comparison
    REQUIRE_FALSE(map.IsCrossPartition(a, b));
    REQUIRE(StoreSizes(map) == Sizes({ 1, 0, 0, 2 }));

    map.ResolveCrossPartitionPair(a, b);

    // b moved, a stayed
    REQUIRE(IsStoredExactlyIn(map, a, 0));
    REQUIRE(IsStoredExactlyIn(map, b, 0));
    REQUIRE(IsStoredExactlyIn(map, bystanderOfB, 3));
    REQUIRE(StoreSizes(map) == Sizes({ 2, 0, 0, 1 }));

    // bookkeeping only: nobody was moved in the world
    REQUIRE(a->GetPosition() == posA);
    REQUIRE(b->GetPosition() == posB);
    REQUIRE(map.GetPartitionIndexForObject(b) == 3);
    // the bookkeeping move does not change the verdict either: still serial, still not cross
    REQUIRE_FALSE(map.IsCrossPartition(a, b));
}

TEST_CASE("Shard bookkeeping: ResolveCrossPartitionPair is idempotent and a no-op for a pair that is already together", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(MiddlePointOf(map, 1));
    TestWorldObject* b = fixture.AddObject(MiddlePointOf(map, 2));
    TestWorldObject* sameShardAsA = fixture.AddObject(MiddlePointOf(map, 1, 0.3f, 0.3f));

    // a pair that starts out together is left alone, in either order, and so is (x, x)
    map.ResolveCrossPartitionPair(a, sameShardAsA);
    map.ResolveCrossPartitionPair(sameShardAsA, a);
    map.ResolveCrossPartitionPair(a, a);
    REQUIRE(StoreSizes(map) == Sizes({ 0, 2, 1, 0 }));
    REQUIRE(IsStoredExactlyIn(map, a, 1));
    REQUIRE(IsStoredExactlyIn(map, sameShardAsA, 1));

    map.ResolveCrossPartitionPair(a, b);
    REQUIRE(StoreSizes(map) == Sizes({ 0, 3, 0, 0 }));

    // repeating it, or repeating it with the arguments swapped, must not move anything again
    // (in particular the swapped call must not drag a over to b's position shard)
    for (uint32 round = 0; round < 3; ++round)
    {
        map.ResolveCrossPartitionPair(a, b);
        map.ResolveCrossPartitionPair(b, a);
        REQUIRE(IsStoredExactlyIn(map, a, 1));
        REQUIRE(IsStoredExactlyIn(map, b, 1));
        REQUIRE(IsStoredExactlyIn(map, sameShardAsA, 1));
        REQUIRE(StoreSizes(map) == Sizes({ 0, 3, 0, 0 }));
    }
}

TEST_CASE("Shard bookkeeping: the argument order of ResolveCrossPartitionPair decides which side moves", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "3x3");
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(MiddlePointOf(map, 0));
    TestWorldObject* b = fixture.AddObject(MiddlePointOf(map, 4));
    TestWorldObject* c = fixture.AddObject(MiddlePointOf(map, 8));

    // (b, a): a is the second argument, so a moves to b's shard
    map.ResolveCrossPartitionPair(b, a);
    REQUIRE(IsStoredExactlyIn(map, a, 4));
    REQUIRE(IsStoredExactlyIn(map, b, 4));
    REQUIRE(IsStoredExactlyIn(map, c, 8));

    // (c, b): b follows c; a is not linked to b by this call and stays where it was pinned
    map.ResolveCrossPartitionPair(c, b);
    REQUIRE(IsStoredExactlyIn(map, b, 8));
    REQUIRE(IsStoredExactlyIn(map, c, 8));
    REQUIRE(IsStoredExactlyIn(map, a, 4));

    // the target is the first argument's BOOKKEEPING shard (4 for a), not its position shard (0)
    REQUIRE(map.GetPartitionIndexForObject(a) == 0);
    map.ResolveCrossPartitionPair(a, c);
    REQUIRE(IsStoredExactlyIn(map, c, 4));
    REQUIRE(IsStoredExactlyIn(map, a, 4));
    REQUIRE(IsStoredExactlyIn(map, b, 8));

    std::vector<size_t> expected(9, 0);
    expected[4] = 2;
    expected[8] = 1;
    REQUIRE(StoreSizes(map) == expected);
}

// ---------------------------------------------------------------------------------------------
// remove + re-add

TEST_CASE("Shard bookkeeping: an object removed and re-added at a position in another shard is recorded in the new shard", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "4x2");
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();

    TestWorldObject* obj = fixture.AddObject(MiddlePointOf(map, 0), true);
    ObjectGuid guid = obj->GetGUID();
    REQUIRE(IsStoredExactlyIn(map, obj, 0));

    // visit every shard, then come home
    for (uint32 step = 1; step <= shardCount; ++step)
    {
        uint32 shard = (step * 3) % shardCount;     // 3 is coprime to 8: a permutation of all shards
        CAPTURE(step, shard);

        fixture.RemoveFromMap(obj);
        REQUIRE(IsAbsentFromStore(map, guid));
        REQUIRE(map.GetObjectsStoreSize<GameObject>() == 0);
        REQUIRE(fixture.IsAlive(guid));

        Position pos = MiddlePointOf(map, shard);
        obj->TeleportRaw(pos.GetPositionX(), pos.GetPositionY());
        REQUIRE(fixture.AddToMap(obj));

        REQUIRE(obj->IsInWorld());
        REQUIRE(IsStoredExactlyIn(map, obj, shard));
        REQUIRE(map.GetPartitionIndexForObject(obj) == shard);
        REQUIRE(map.GetObjectsStoreSize<GameObject>() == 1);
    }

    // re-added in shard 5 it is still a fan-out anchor and stays filed in shard 5 after a tick
    Position center = fixture.ShardCenter(5);
    fixture.RemoveFromMap(obj);
    obj->TeleportRaw(center.GetPositionX(), center.GetPositionY());
    REQUIRE(fixture.AddToMap(obj));
    fixture.Tick();
    REQUIRE(obj->GetUpdateCount() == 1);
    REQUIRE(obj->GetLastFanOutShard() >= 0);
    REQUIRE(IsStoredExactlyIn(map, obj, 5));
}

// ---------------------------------------------------------------------------------------------
// Map::GameObjectRelocation: position based transfer through the far-callback queue

TEST_CASE("Shard bookkeeping: a relocation across a shard boundary is applied to the bookkeeping only at the DelayedUpdate barrier",
    "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    Position const from = fixture.ShardCenter(0);
    Position const to = fixture.ShardCenter(1);
    TestWorldObject* obj = fixture.AddObject(from, true);
    TestWorldObject* resident = fixture.AddObject(MiddlePointOf(map, 1));
    ObjectGuid guid = obj->GetGUID();

    map.GameObjectRelocation(obj, to.GetPositionX(), to.GetPositionY(), 0.0f, 0.0f);

    // a move to another cell is only queued: nothing changed yet
    REQUIRE(obj->GetPositionX() == from.GetPositionX());
    REQUIRE(obj->GetPositionY() == from.GetPositionY());
    REQUIRE(IsStoredExactlyIn(map, obj, 0));
    REQUIRE(StoreSizes(map) == Sizes({ 1, 1, 0, 0 }));

    fixture.UpdateOnly();

    // Map::Update moved the object in the world and in the grid ...
    REQUIRE(obj->GetPositionX() == to.GetPositionX());
    REQUIRE(obj->GetPositionY() == to.GetPositionY());
    REQUIRE(obj->IsInWorld());
    REQUIRE(obj->IsInGrid());
    REQUIRE(map.GetPartitionIndexForObject(obj) == 1);
    // ... but the objects store is not touched outside the barrier: the bookkeeping still says
    // shard 0 and every GUID lookup keeps working through it
    REQUIRE(IsStoredExactlyIn(map, obj, 0));
    REQUIRE(StoreSizes(map) == Sizes({ 1, 1, 0, 0 }));

    // the transfer is exactly one queued far callback
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);

    REQUIRE(IsStoredExactlyIn(map, obj, 1));
    REQUIRE(IsStoredExactlyIn(map, resident, 1));
    REQUIRE(StoreSizes(map) == Sizes({ 0, 2, 0, 0 }));
    REQUIRE(map.GetGameObject(guid) == obj);
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);

    // the next tick still fans it out (by a slot task) and leaves the healed bookkeeping alone
    obj->ResetUpdateStats();
    fixture.Tick();
    REQUIRE(obj->GetUpdateCount() == 1);
    REQUIRE(obj->GetLastFanOutShard() >= 0);
    REQUIRE(IsStoredExactlyIn(map, obj, 1));
}

TEST_CASE("Shard bookkeeping: one full tick completes a cross-boundary relocation in every direction of a 3x3 layout", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "3x3");
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();

    TestWorldObject* obj = fixture.AddObject(MiddlePointOf(map, 4), true);
    uint32 current = 4;

    // middle shard -> each of the eight others (edge and corner neighbours) and back
    for (uint32 target = 0; target < shardCount; ++target)
    {
        if (target == 4)
            continue;

        for (uint32 destination : { target, 4u })
        {
            CAPTURE(current, destination);
            Position pos = MiddlePointOf(map, destination);
            map.GameObjectRelocation(obj, pos.GetPositionX(), pos.GetPositionY(), 0.0f, 0.0f);
            REQUIRE(IsStoredExactlyIn(map, obj, current));

            fixture.Tick();

            REQUIRE(obj->GetPositionX() == pos.GetPositionX());
            REQUIRE(obj->GetPositionY() == pos.GetPositionY());
            REQUIRE(map.GetPartitionIndexForObject(obj) == destination);
            REQUIRE(IsStoredExactlyIn(map, obj, destination));
            for (uint32 shard = 0; shard < shardCount; ++shard)
            {
                CAPTURE(shard);
                REQUIRE(map.GetObjectsStoreShard(shard).Size<GameObject>() == (shard == destination ? 1u : 0u));
            }
            current = destination;
        }
    }
}

TEST_CASE("Shard bookkeeping: a relocation that stays inside one shard queues no transfer", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    uint32 gridX, gridY;
    MiddleGridOf(map, 2, gridX, gridY);
    Position const start = GridPoint(gridX, gridY, 0.3f, 0.3f);
    TestWorldObject* obj = fixture.AddObject(start, true);

    auto relocate = [&](Position const& pos)
    {
        map.GameObjectRelocation(obj, pos.GetPositionX(), pos.GetPositionY(), 0.0f, 0.0f);
    };

    // same cell: applied immediately, nothing queued
    relocate(Position(start.GetPositionX() + 1.0f, start.GetPositionY() + 1.0f));
    REQUIRE(obj->GetPositionX() == start.GetPositionX() + 1.0f);
    fixture.UpdateOnly();
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    REQUIRE(IsStoredExactlyIn(map, obj, 2));

    // another cell of the same grid
    Position const otherCell = GridPoint(gridX, gridY, 0.7f, 0.7f);
    relocate(otherCell);
    fixture.UpdateOnly();
    REQUIRE(obj->GetPositionX() == otherCell.GetPositionX());
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    REQUIRE(IsStoredExactlyIn(map, obj, 2));

    // another grid of the same shard
    Position const otherGrid = GridPoint(gridX + 1, gridY + 1);
    relocate(otherGrid);
    fixture.UpdateOnly();
    REQUIRE(obj->GetPositionX() == otherGrid.GetPositionX());
    REQUIRE(obj->GetPositionY() == otherGrid.GetPositionY());
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    REQUIRE(IsStoredExactlyIn(map, obj, 2));
    REQUIRE(StoreSizes(map) == Sizes({ 0, 0, 1, 0 }));

    fixture.DelayedUpdateOnly();
    REQUIRE(IsStoredExactlyIn(map, obj, 2));
}

TEST_CASE("Shard bookkeeping: an inactive object follows a relocation into a loaded grid of another shard and stays put for an unloaded one",
    "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    uint32 gridX, gridY;
    MiddleGridOf(map, 1, gridX, gridY);
    // an active object keeps its own grid loaded; the grid next to it is never loaded
    Position const loadedPos = GridPoint(gridX, gridY, 0.3f, 0.3f);
    Position const unloadedPos = GridPoint(gridX + 3, gridY + 3);
    fixture.AddObject(GridPoint(gridX, gridY), true);

    Position const home = MiddlePointOf(map, 0);
    TestWorldObject* obj = fixture.AddObject(home, false);
    fixture.Tick();
    REQUIRE(map.IsGridLoaded(loadedPos.GetPositionX(), loadedPos.GetPositionY()));
    REQUIRE_FALSE(map.IsGridLoaded(unloadedPos.GetPositionX(), unloadedPos.GetPositionY()));

    // unloaded destination: the move is refused, so position and bookkeeping both stay in shard 0
    map.GameObjectRelocation(obj, unloadedPos.GetPositionX(), unloadedPos.GetPositionY(), 0.0f, 0.0f);
    fixture.UpdateOnly();
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    fixture.DelayedUpdateOnly();
    REQUIRE(obj->IsInWorld());
    REQUIRE(obj->GetPositionX() == home.GetPositionX());
    REQUIRE(obj->GetPositionY() == home.GetPositionY());
    REQUIRE(IsStoredExactlyIn(map, obj, 0));
    REQUIRE(StoreSizes(map) == Sizes({ 1, 1, 0, 0 }));

    // loaded destination: moved, and the bookkeeping follows at the barrier
    map.GameObjectRelocation(obj, loadedPos.GetPositionX(), loadedPos.GetPositionY(), 0.0f, 0.0f);
    fixture.UpdateOnly();
    REQUIRE(obj->GetPositionX() == loadedPos.GetPositionX());
    REQUIRE(IsStoredExactlyIn(map, obj, 0));
    fixture.DelayedUpdateOnly();
    REQUIRE(IsStoredExactlyIn(map, obj, 1));
    REQUIRE(StoreSizes(map) == Sizes({ 0, 2, 0, 0 }));
}

TEST_CASE("Shard bookkeeping: a queued transfer for an object that left the world before the barrier is dropped", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    Position const to = MiddlePointOf(map, 1);
    TestWorldObject* removed = fixture.AddObject(MiddlePointOf(map, 0), true);
    TestWorldObject* doomed = fixture.AddObject(MiddlePointOf(map, 2), true);
    ObjectGuid removedGuid = removed->GetGUID();
    ObjectGuid doomedGuid = doomed->GetGUID();

    map.GameObjectRelocation(removed, to.GetPositionX(), to.GetPositionY(), 0.0f, 0.0f);
    map.GameObjectRelocation(doomed, to.GetPositionX() + 5.0f, to.GetPositionY() + 5.0f, 0.0f, 0.0f);
    fixture.UpdateOnly();
    REQUIRE(StoreSizes(map) == Sizes({ 1, 0, 1, 0 }));

    // one leaves the world right away, the other is only queued for removal (still in world when
    // the callbacks run, deleted right after them)
    fixture.RemoveFromMap(removed);
    map.AddObjectToRemoveList(doomed);
    REQUIRE(IsAbsentFromStore(map, removedGuid));

    fixture.DelayedUpdateOnly();

    // the callback re-resolves by GUID: no entry is resurrected for the object that is gone
    REQUIRE(fixture.IsAlive(removedGuid));
    REQUIRE(IsAbsentFromStore(map, removedGuid));
    REQUIRE_FALSE(fixture.IsAlive(doomedGuid));
    REQUIRE(IsAbsentFromStore(map, doomedGuid));
    REQUIRE(StoreSizes(map) == Sizes({ 0, 0, 0, 0 }));

    // the survivor re-enters at its new position
    REQUIRE(fixture.AddToMap(removed));
    REQUIRE(IsStoredExactlyIn(map, removed, 1));
}

TEST_CASE("Shard bookkeeping: a relocation requested from a shard worker thread is transferred within the same tick", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    Position const to = fixture.ShardCenter(3);
    TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* resident = fixture.AddObject(fixture.ShardCenter(3), true);

    std::atomic<uint32> requests{ 0 };
    std::atomic<int32> requestShard{ TestWorldObject::NeverUpdated };
    float const toX = to.GetPositionX() + 3.0f;
    float const toY = to.GetPositionY() + 3.0f;
    obj->SetUpdateHook([&requests, &requestShard, toX, toY](TestWorldObject& self, uint32 /*diff*/)
    {
        if (requests.fetch_add(1) != 0)
            return;

        Optional<uint32> shard = self.GetMap()->CurrentFanOutShardForThisMap();
        requestShard = shard ? int32(*shard) : TestWorldObject::NoFanOutShard;
        // this runs on the object's slot task, so the move request goes through the per-shard
        // deferred buffer
        self.GetMap()->GameObjectRelocation(&self, toX, toY, 0.0f, 0.0f);
    });

    fixture.Tick();

    REQUIRE(requests.load() == 1);
    REQUIRE(requestShard.load() >= 0);
    REQUIRE(obj->GetPositionX() == toX);
    REQUIRE(obj->GetPositionY() == toY);
    REQUIRE(IsStoredExactlyIn(map, obj, 3));
    REQUIRE(IsStoredExactlyIn(map, resident, 3));
    REQUIRE(StoreSizes(map) == Sizes({ 0, 0, 0, 2 }));

    // next tick: the two anchors 3 yards apart form one component, so one slot task drives both,
    // each exactly once
    fixture.Tick();
    REQUIRE(requests.load() == 2);
    REQUIRE(obj->GetUpdateCount() == 2);
    REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
    REQUIRE(obj->GetLastFanOutShard() >= 0);
    REQUIRE(obj->GetLastFanOutShard() == resident->GetLastFanOutShard());
    REQUIRE(obj->GetLastUpdateThread() == resident->GetLastUpdateThread());
    REQUIRE(resident->GetUpdateCount() == 2);
    REQUIRE(resident->GetMaxConcurrentUpdates() == 1);
}

TEST_CASE("Shard bookkeeping: bookkeeping is maintained on a partitioned map that stays below the fan-out threshold", "[partition][bookkeeping]")
{
    // one player required and none present: Map::Update never fans out
    PartitionTestMap fixture(MapId, "2x2", 1);
    Map& map = fixture.GetMap();

    Position const to = MiddlePointOf(map, 2);
    TestWorldObject* obj = fixture.AddObject(MiddlePointOf(map, 1), true);
    REQUIRE(IsStoredExactlyIn(map, obj, 1));

    map.GameObjectRelocation(obj, to.GetPositionX(), to.GetPositionY(), 0.0f, 0.0f);
    fixture.UpdateOnly();
    REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    REQUIRE(IsStoredExactlyIn(map, obj, 1));
    fixture.DelayedUpdateOnly();

    REQUIRE(IsStoredExactlyIn(map, obj, 2));
    REQUIRE(StoreSizes(map) == Sizes({ 0, 0, 1, 0 }));
    REQUIRE(obj->GetLastUpdateThread() == fixture.GetMainThread());
}

// ---------------------------------------------------------------------------------------------
// bookkeeping shard != position shard (a "pin")

TEST_CASE("Shard bookkeeping: a bookkeeping pin to a foreign shard changes neither fan-out dispatch nor the thread-safety verdict",
    "[partition][bookkeeping]")
{
    // Round 10: dispatch and IsUnsafeForCurrentThreadToTouch follow grid ownership, never ShardOf.
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* other = fixture.AddObject(fixture.ShardCenter(3), true);

    std::atomic<uint32> unsafeSelf{ 0 };
    std::atomic<uint32> safeOther{ 0 };
    obj->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (self.GetMap()->IsUnsafeForCurrentThreadToTouch(&self))
            ++unsafeSelf;
        if (!self.GetMap()->IsUnsafeForCurrentThreadToTouch(other))
            ++safeOther;
    });

    fixture.Tick();
    REQUIRE(obj->GetLastFanOutShard() >= 0);

    // bookkeeping and position now disagree
    map.TransferWorldObjectToPartition(obj, 3);
    fixture.Tick();
    REQUIRE(obj->GetUpdateCount() == 2);
    REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
    REQUIRE(obj->GetLastFanOutShard() >= 0);
    REQUIRE(obj->GetLastFanOutShard() != other->GetLastFanOutShard());
    // ticking does not undo a pin by itself
    REQUIRE(IsStoredExactlyIn(map, obj, 3));

    map.TransferWorldObjectToPartition(obj, 0);
    fixture.Tick();
    REQUIRE(obj->GetUpdateCount() == 3);
    REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
    REQUIRE(obj->GetLastFanOutShard() >= 0);
    REQUIRE(IsStoredExactlyIn(map, obj, 0));

    // in every tick the object was safe for its own slot and the far object never was
    REQUIRE(unsafeSelf.load() == 0);
    REQUIRE(safeOther.load() == 0);
}

TEST_CASE("Shard bookkeeping: a pin survives a move inside the grid and is re-synced to the position by the next grid change", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    uint32 gridX, gridY;
    MiddleGridOf(map, 0, gridX, gridY);
    TestWorldObject* obj = fixture.AddObject(GridPoint(gridX, gridY, 0.3f, 0.3f), true);

    map.TransferWorldObjectToPartition(obj, 2);
    REQUIRE(IsStoredExactlyIn(map, obj, 2));

    // the transfer check only runs on a grid change: a cell change keeps the pin
    Position const otherCell = GridPoint(gridX, gridY, 0.7f, 0.7f);
    map.GameObjectRelocation(obj, otherCell.GetPositionX(), otherCell.GetPositionY(), 0.0f, 0.0f);
    fixture.UpdateOnly();
    REQUIRE(obj->GetPositionX() == otherCell.GetPositionX());
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
    fixture.DelayedUpdateOnly();
    REQUIRE(IsStoredExactlyIn(map, obj, 2));
    REQUIRE(map.GetPartitionIndexForObject(obj) == 0);

    // a grid change inside the position shard: the destination grid's shard (0) differs from the
    // bookkeeping shard (2), so a transfer is queued and the pin is healed at the barrier
    Position const otherGrid = GridPoint(gridX + 1, gridY);
    map.GameObjectRelocation(obj, otherGrid.GetPositionX(), otherGrid.GetPositionY(), 0.0f, 0.0f);
    fixture.UpdateOnly();
    REQUIRE(IsStoredExactlyIn(map, obj, 2));
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
    REQUIRE(IsStoredExactlyIn(map, obj, 0));
    REQUIRE(map.GetPartitionIndexForObject(obj) == 0);
    REQUIRE(StoreSizes(map) == Sizes({ 1, 0, 0, 0 }));
}

// ---------------------------------------------------------------------------------------------
// kill switch (MapPartitionMgr::SetForceDisabled)

TEST_CASE("Shard bookkeeping: the kill switch does not change where objects are stored or how they are looked up", "[partition][bookkeeping]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* before = fixture.AddObject(MiddlePointOf(map, 1), true);

    KillSwitchGuard killSwitch(MapId);
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));

    // the shard structure itself is untouched: GetShardCount keeps sizing the containers
    REQUIRE(fixture.GetShardCount() == 4);
    REQUIRE(map.GetObjectsStoreShardCount() == 4);
    REQUIRE(IsStoredExactlyIn(map, before, 1));

    // objects added while it is engaged are still filed by position
    std::vector<TestWorldObject*> added;
    for (uint32 shard = 0; shard < 4; ++shard)
    {
        CAPTURE(shard);
        added.push_back(fixture.AddObject(MiddlePointOf(map, shard, 0.3f, 0.3f), true));
        REQUIRE(IsStoredExactlyIn(map, added.back(), shard));
    }
    REQUIRE(StoreSizes(map) == Sizes({ 1, 2, 1, 1 }));

    // a relocation across a boundary while engaged: whatever the bookkeeping says afterwards,
    // the object must stay stored exactly once and reachable by GUID
    TestWorldObject* mover = added[0];
    ObjectGuid moverGuid = mover->GetGUID();
    Position const to = MiddlePointOf(map, 3);
    map.GameObjectRelocation(mover, to.GetPositionX(), to.GetPositionY(), 0.0f, 0.0f);
    fixture.Tick();
    REQUIRE(mover->GetPositionX() == to.GetPositionX());
    REQUIRE(map.GetPartitionIndexForObject(mover) == 3);
    REQUIRE(map.GetGameObject(moverGuid) == mover);
    REQUIRE(StoreShardsHolding(map, moverGuid).size() == 1);
    REQUIRE(IsStoredExactlyIn(map, mover, map.ShardOf(mover)));
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 5);

    // nothing fans out while engaged
    REQUIRE(mover->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);

    // removal while engaged finds the entry wherever it is, and a re-add files it by position
    fixture.RemoveFromMap(mover);
    REQUIRE(IsAbsentFromStore(map, moverGuid));
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 4);
    REQUIRE(fixture.AddToMap(mover));
    REQUIRE(IsStoredExactlyIn(map, mover, 3));
    REQUIRE(StoreSizes(map) == Sizes({ 0, 2, 1, 2 }));
}

TEST_CASE("MP/F62 Shard bookkeeping: an object that crossed a shard boundary while the kill switch was engaged is re-synced after it is released",
    "[partition][bookkeeping]")
{
    // F62 / MP-052: Map::EnqueueCrossPartitionTransferIfNeeded returns early while the kill switch
    // is engaged, so the transfer is dropped; Map::ResyncPartitionBookkeeping realigns every stored
    // object with its position at the first Map::Update after the switch is released.
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    Position const to = fixture.ShardCenter(1);
    TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(0), true);
    fixture.Tick();
    REQUIRE(IsStoredExactlyIn(map, obj, 0));

    {
        KillSwitchGuard killSwitch(MapId);
        map.GameObjectRelocation(obj, to.GetPositionX(), to.GetPositionY(), 0.0f, 0.0f);
        fixture.Tick();
        REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
        REQUIRE(obj->GetPositionX() == to.GetPositionX());
        REQUIRE(map.GetPartitionIndexForObject(obj) == 1);
    }

    // a few ticks with partitioning back on (the object does not move again)
    for (uint32 i = 0; i < 3; ++i)
        fixture.Tick();
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));

    CHECK(map.ShardOf(obj) == map.GetPartitionIndexForObject(obj));
    CHECK(IsStoredExactlyIn(map, obj, 1));
    CHECK(StoreSizes(map) == Sizes({ 0, 1, 0, 0 }));
}

TEST_CASE("MP/F62 Shard bookkeeping: an object that crossed a shard boundary while the kill switch was engaged fans out again after it is released",
    "[partition][bookkeeping]")
{
    // F62, visible consequence (MP-052 fix): once the switch is released the moved object is a
    // normal fan-out anchor again with healed bookkeeping, driven by the same slot task as an
    // object that was in shard 1 all along and stands close enough to share its component.
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    Position const to = fixture.ShardCenter(1);
    TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(0), true);
    // 1000 yards away: the footprints (cell area + MAX_NUMBER_OF_CELLS + 1 cells) overlap
    TestWorldObject* control = fixture.AddObject(to.GetPositionX() + 1000.0f, to.GetPositionY() + 1000.0f, true);

    {
        KillSwitchGuard killSwitch(MapId);
        map.GameObjectRelocation(obj, to.GetPositionX(), to.GetPositionY(), 0.0f, 0.0f);
        fixture.Tick();
        REQUIRE(map.GetPartitionIndexForObject(obj) == 1);
        REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    }

    for (uint32 i = 0; i < 3; ++i)
        fixture.Tick();

    REQUIRE(control->GetLastFanOutShard() >= 0);
    CHECK(IsStoredExactlyIn(map, obj, 1));
    CHECK(obj->GetLastFanOutShard() == control->GetLastFanOutShard());
    CHECK(obj->GetLastUpdateThread() == control->GetLastUpdateThread());
}

TEST_CASE("MP/F56 Shard bookkeeping: after a kill switch cycle the thread-safety guard must not trust the shard an object left",
    "[partition][bookkeeping]")
{
    // F56: an INACTIVE object moved from shard 0 into the cell of an active anchor in shard 1
    // while the kill switch was engaged. Round 10 decides IsUnsafeForCurrentThreadToTouch by the
    // grid of the object's registered cell and this tick's grid ownership, never by ShardOf, so
    // the slot that owns the anchor's grid sees the object as safe and every other slot does not.
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();

    Position const anchorPos = fixture.ShardCenter(1);
    TestWorldObject* anchor = fixture.AddObject(anchorPos, true);
    TestWorldObject* farAnchor = fixture.AddObject(fixture.ShardCenter(2), true);
    TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(0), false);
    fixture.Tick();

    {
        KillSwitchGuard killSwitch(MapId);
        // into the anchor's (loaded) grid cell
        map.GameObjectRelocation(obj, anchorPos.GetPositionX() + 5.0f, anchorPos.GetPositionY() + 5.0f, 0.0f, 0.0f);
        fixture.Tick();
        REQUIRE(obj->GetPositionX() == anchorPos.GetPositionX() + 5.0f);
        REQUIRE(map.GetPartitionIndexForObject(obj) == 1);
    }

    std::atomic<uint32> unsafeInOwnUpdate{ 0 };
    obj->SetUpdateHook([&unsafeInOwnUpdate](TestWorldObject& self, uint32 /*diff*/)
    {
        if (self.GetMap()->IsUnsafeForCurrentThreadToTouch(&self))
            ++unsafeInOwnUpdate;
    });
    obj->ResetUpdateStats();
    fixture.Tick();

    // ground truth: the object is updated by the anchor's slot task
    REQUIRE(obj->GetUpdateCount() == 1);
    REQUIRE(obj->GetLastFanOutShard() >= 0);
    REQUIRE(obj->GetLastFanOutShard() == anchor->GetLastFanOutShard());
    REQUIRE(obj->GetLastUpdateThread() == anchor->GetLastUpdateThread());
    REQUIRE(unsafeInOwnUpdate.load() == 0);

    // the same verdicts single-threaded on the same plan
    std::vector<std::vector<WorldObject*>> slots = MapPartitioningTestAccess::BuildFanOutPlan(map, std::vector<WorldObject*>{ anchor, farAnchor });
    GridCoord const grid = PartitionTestMap::GridAt(anchorPos);
    Optional<uint32> owner = map.GetFanOutGridOwner(grid.x_coord, grid.y_coord);
    GridCoord const farGrid = PartitionTestMap::GridAt(fixture.ShardCenter(2));
    Optional<uint32> farOwner = map.GetFanOutGridOwner(farGrid.x_coord, farGrid.y_coord);
    bool unsafeFromOwner = true;
    bool unsafeFromOther = false;
    if (owner && farOwner)
    {
        {
            MapPartitioningTestAccess::ShardScope scope(map, *owner);
            unsafeFromOwner = map.IsUnsafeForCurrentThreadToTouch(obj);
        }
        {
            MapPartitioningTestAccess::ShardScope scope(map, *farOwner);
            unsafeFromOther = map.IsUnsafeForCurrentThreadToTouch(obj);
        }
    }
    MapPartitioningTestAccess::EndFanOutOwnership(map);

    REQUIRE(owner.has_value());
    REQUIRE(farOwner.has_value());
    REQUIRE(*owner != *farOwner);
    CHECK(map.ShardOf(obj) == 1);   // MP-052 re-synced it as well
    CHECK_FALSE(unsafeFromOwner);
    CHECK(unsafeFromOther);
}

// ---------------------------------------------------------------------------------------------
// unpartitioned maps

TEST_CASE("Shard bookkeeping: a map that is not partitioned reports shard 0 for everything and does no transfer work", "[partition][bookkeeping]")
{
    // "" = map id not opted in at all, "1x1" = opted in with a single (degenerate) partition
    for (char const* layout : { "", "1x1" })
    {
        PartitionTestMap fixture(MapId, layout);
        Map& map = fixture.GetMap();
        CAPTURE(layout);

        REQUIRE(fixture.GetShardCount() == 1);
        REQUIRE(map.GetObjectsStoreShardCount() == 1);

        // one object per quadrant, plus the corners of the world
        std::pair<float, float> const positions[] =
        {
            { -8000.0f, -8000.0f }, { 8000.0f, -8000.0f }, { -8000.0f, 8000.0f }, { 8000.0f, 8000.0f },
            { -17000.0f, -17000.0f }, { 17000.0f, 17000.0f }, { 0.0f, 0.0f }
        };

        std::vector<TestWorldObject*> objects;
        for (auto const& [x, y] : positions)
        {
            CAPTURE(x, y);
            TestWorldObject* obj = fixture.AddObject(x, y, true);
            objects.push_back(obj);
            REQUIRE(fixture.ShardAt(x, y) == 0);
            REQUIRE(map.GetPartitionIndexForObject(obj) == 0);
            REQUIRE(IsStoredUnindexed(map, obj));
        }
        REQUIRE(StoreSizes(map) == Sizes({ objects.size() }));

        // an object that is not stored falls back to the position: still 0
        TestWorldObject* unstored = fixture.CreateObject(-12345.0f, 6789.0f);
        REQUIRE(map.ShardOf(unstored) == 0);

        // the pair helpers have nothing to do
        for (TestWorldObject* a : objects)
        {
            for (TestWorldObject* b : objects)
            {
                REQUIRE_FALSE(map.IsCrossPartition(a, b));
                map.ResolveCrossPartitionPair(a, b);
            }
            map.TransferWorldObjectToPartition(a, 0);
            map.TransferObjectToPartition<GameObject>(a, 0);
            REQUIRE(IsStoredUnindexed(map, a));
        }
        REQUIRE(StoreSizes(map) == Sizes({ objects.size() }));

        // a relocation across what would be the 2x2 split lines queues no transfer
        TestWorldObject* mover = objects[0];
        map.GameObjectRelocation(mover, 8000.0f, 8100.0f, 0.0f, 0.0f);
        fixture.UpdateOnly();
        REQUIRE(mover->GetPositionX() == 8000.0f);
        REQUIRE(mover->GetPositionY() == 8100.0f);
        REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 0);
        fixture.DelayedUpdateOnly();
        REQUIRE(IsStoredUnindexed(map, mover));

        // and the map never fans out: everything on the calling thread
        fixture.Tick();
        for (TestWorldObject* obj : objects)
        {
            REQUIRE(obj->GetUpdateCount() == 2);
            REQUIRE(obj->GetLastUpdateThread() == fixture.GetMainThread());
            REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
        }
        REQUIRE(StoreSizes(map) == Sizes({ objects.size() }));
    }
}

// ---------------------------------------------------------------------------------------------
// model based and concurrent checks

TEST_CASE("Shard bookkeeping: a random sequence of add remove transfer pin and relocate operations matches a simple model",
    "[partition][bookkeeping][stress]")
{
    for (LayoutCase const& layout : Layouts)
    {
        PartitionTestMap fixture(MapId, layout.Name);
        Map& map = fixture.GetMap();
        uint32 const shardCount = fixture.GetShardCount();
        CAPTURE(layout.Name);

        // candidate positions: per shard two cells of one grid and one cell of the grid next to it
        struct Spot
        {
            Position Pos;
            uint32 GridX;
            uint32 GridY;
            uint32 Shard;
        };

        std::vector<Spot> spots;
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            uint32 gridX, gridY;
            MiddleGridOf(map, shard, gridX, gridY);
            spots.push_back({ GridPoint(gridX, gridY, 0.3f, 0.3f), gridX, gridY, shard });
            spots.push_back({ GridPoint(gridX, gridY, 0.7f, 0.7f), gridX, gridY, shard });
            spots.push_back({ GridPoint(gridX + 1, gridY), gridX + 1, gridY, shard });
        }

        struct Tracked
        {
            TestWorldObject* Object;
            uint32 Spot;        // where it stands
            uint32 Shard;       // expected bookkeeping shard
            bool InWorld;
        };

        std::vector<Tracked> tracked;
        std::mt19937 rng(20260811u + shardCount);
        auto pick = [&rng](size_t bound) { return size_t(rng() % bound); };

        auto pickTracked = [&](bool inWorld) -> Tracked*
        {
            std::vector<Tracked*> candidates;
            for (Tracked& entry : tracked)
                if (entry.InWorld == inWorld)
                    candidates.push_back(&entry);

            return candidates.empty() ? nullptr : candidates[pick(candidates.size())];
        };

        auto verify = [&](uint32 step, uint32 op)
        {
            std::vector<size_t> expectedSizes(shardCount, 0);
            bool allConsistent = true;
            for (Tracked const& entry : tracked)
            {
                ObjectGuid guid = entry.Object->GetGUID();
                bool ok;
                if (entry.InWorld)
                {
                    ++expectedSizes[entry.Shard];
                    ok = IsStoredExactlyIn(map, entry.Object, entry.Shard)
                        && map.GetPartitionIndexForObject(entry.Object) == spots[entry.Spot].Shard
                        && entry.Object->GetPositionX() == spots[entry.Spot].Pos.GetPositionX()
                        && entry.Object->GetPositionY() == spots[entry.Spot].Pos.GetPositionY();
                }
                else
                    ok = IsAbsentFromStore(map, guid) && map.ShardOf(entry.Object) == spots[entry.Spot].Shard;

                if (!ok)
                {
                    allConsistent = false;
                    UNSCOPED_INFO("step " << step << " op " << op << ": object at spot " << entry.Spot << " expected shard " << entry.Shard
                        << " inWorld " << entry.InWorld << " ShardOf " << map.ShardOf(entry.Object));
                }
            }

            if (StoreSizes(map) != expectedSizes)
            {
                allConsistent = false;
                UNSCOPED_INFO("step " << step << " op " << op << ": per-shard store sizes differ from the model");
            }

            return allConsistent;
        };

        uint32 const steps = 1000 * StressScale();
        for (uint32 step = 0; step < steps; ++step)
        {
            uint32 op = uint32(pick(8));
            switch (op)
            {
                case 0: // add a new object
                {
                    if (tracked.size() >= 16)
                        break;
                    uint32 spot = uint32(pick(spots.size()));
                    tracked.push_back({ fixture.AddObject(spots[spot].Pos, true), spot, spots[spot].Shard, true });
                    break;
                }
                case 1: // take one out of the world (it stays alive)
                {
                    if (Tracked* entry = pickTracked(true))
                    {
                        fixture.RemoveFromMap(entry->Object);
                        entry->InWorld = false;
                    }
                    break;
                }
                case 2: // put one back at a new position
                {
                    if (Tracked* entry = pickTracked(false))
                    {
                        uint32 spot = uint32(pick(spots.size()));
                        entry->Object->TeleportRaw(spots[spot].Pos.GetPositionX(), spots[spot].Pos.GetPositionY());
                        fixture.AddToMap(entry->Object);
                        entry->Spot = spot;
                        entry->Shard = spots[spot].Shard;
                        entry->InWorld = true;
                    }
                    break;
                }
                case 3: // pin to an arbitrary shard
                {
                    if (Tracked* entry = pickTracked(true))
                    {
                        uint32 shard = uint32(pick(shardCount));
                        if (step % 2)
                            map.TransferWorldObjectToPartition(entry->Object, shard);
                        else
                            map.TransferObjectToPartition<GameObject>(entry->Object, shard);
                        entry->Shard = shard;
                    }
                    break;
                }
                case 4: // pin a pair together: the second follows the first
                {
                    Tracked* first = pickTracked(true);
                    Tracked* second = pickTracked(true);
                    if (first && second)
                    {
                        map.ResolveCrossPartitionPair(first->Object, second->Object);
                        second->Shard = first->Shard;
                    }
                    break;
                }
                case 5: // relocate and tick: a grid change re-syncs the bookkeeping to the new position
                case 6:
                {
                    if (Tracked* entry = pickTracked(true))
                    {
                        uint32 spot = uint32(pick(spots.size()));
                        bool gridChange = spots[spot].GridX != spots[entry->Spot].GridX || spots[spot].GridY != spots[entry->Spot].GridY;
                        map.GameObjectRelocation(entry->Object, spots[spot].Pos.GetPositionX(), spots[spot].Pos.GetPositionY(), 0.0f, 0.0f);
                        fixture.Tick();
                        entry->Spot = spot;
                        if (gridChange)
                            entry->Shard = spots[spot].Shard;
                    }
                    break;
                }
                case 7: // destroy
                {
                    if (tracked.size() < 8)
                        break;
                    size_t index = pick(tracked.size());
                    ObjectGuid guid = tracked[index].Object->GetGUID();
                    fixture.DestroyObject(tracked[index].Object);
                    tracked.erase(tracked.begin() + index);
                    REQUIRE(IsAbsentFromStore(map, guid));
                    break;
                }
                default:
                    break;
            }

            REQUIRE(verify(step, op));
        }

        // no transfer ever made two threads update the same object at once
        for (Tracked const& entry : tracked)
            REQUIRE(entry.Object->GetMaxConcurrentUpdates() <= 1);
    }
}

TEST_CASE("Shard bookkeeping: shard workers adding and looking up objects concurrently keep the store consistent", "[partition][bookkeeping][stress]")
{
    PartitionTestMap fixture(MapId, "2x2");
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    uint32 const ticks = 80 * StressScale();
    uint32 const addsPerTick = 3;

    // (guid, pointer, shard) of every object that is in the store; appended by the workers
    struct Published
    {
        ObjectGuid Guid;
        GameObject* Object;
        uint32 Shard;
    };

    std::mutex publishedLock;
    std::vector<Published> published;

    std::atomic<uint32> lookups{ 0 };
    std::atomic<uint32> lookupFailures{ 0 };
    std::atomic<uint32> shardMismatches{ 0 };
    std::atomic<uint32> addFailures{ 0 };
    std::atomic<uint32> wrongThreadContext{ 0 };
    std::atomic<bool> rendezvousTimedOut{ false };
    std::shared_ptr<Rendezvous> rendezvous;

    // the slot each anchor ran on in the current tick (the four anchors are four components, so
    // four distinct slots; slot numbers are not shard numbers)
    std::vector<std::atomic<int32>> slotOfAnchor(shardCount);

    std::vector<TestWorldObject*> anchors;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        TestWorldObject* anchor = fixture.AddObject(fixture.ShardCenter(shard), true);
        anchors.push_back(anchor);
        published.push_back({ anchor->GetGUID(), anchor, shard });

        anchor->SetUpdateHook([&, shard](TestWorldObject& self, uint32 /*diff*/)
        {
            Map* ownMap = self.GetMap();
            Optional<uint32> slot = ownMap->CurrentFanOutShardForThisMap();
            if (!slot)
                ++wrongThreadContext;
            slotOfAnchor[shard] = slot ? int32(*slot) : -1;

            // all shard workers are inside their hooks at the same time from here on
            rendezvous->ArriveAndWait();
            if (rendezvous->TimedOut)
                rendezvousTimedOut = true;

            for (uint32 i = 0; i < addsPerTick; ++i)
            {
                // writers: insert into this shard's store (same cell as the anchor, so the insert
                // is not deferred)
                TestWorldObject* created = fixture.CreateObject(self.GetPositionX() + 1.0f + float(i), self.GetPositionY() + 1.0f);
                if (!fixture.AddToMap(created) || !created->IsInWorld())
                    ++addFailures;
                else
                {
                    std::lock_guard<std::mutex> lock(publishedLock);
                    published.push_back({ created->GetGUID(), created, shard });
                }

                // readers: look up everything published so far, in every shard, while the other
                // workers keep inserting
                std::vector<Published> snapshot;
                {
                    std::lock_guard<std::mutex> lock(publishedLock);
                    snapshot = published;
                }

                for (Published const& entry : snapshot)
                {
                    ++lookups;
                    if (ownMap->GetGameObject(entry.Guid) != entry.Object)
                        ++lookupFailures;
                    if (ownMap->ShardOf(entry.Object) != entry.Shard)
                        ++shardMismatches;
                }
            }
        });
    }

    for (uint32 tick = 0; tick < ticks; ++tick)
    {
        CAPTURE(tick);
        rendezvous = std::make_shared<Rendezvous>(shardCount);
        fixture.Tick();

        REQUIRE_FALSE(rendezvousTimedOut.load());
        REQUIRE(wrongThreadContext.load() == 0);
        std::set<int32> slots;
        for (std::atomic<int32> const& slot : slotOfAnchor)
            slots.insert(slot.load());
        REQUIRE(slots.size() == shardCount);
        REQUIRE(addFailures.load() == 0);
        REQUIRE(lookupFailures.load() == 0);
        REQUIRE(shardMismatches.load() == 0);

        size_t const perShard = 1 + size_t(tick + 1) * addsPerTick;
        REQUIRE(published.size() == perShard * shardCount);
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            CAPTURE(shard);
            REQUIRE(map.GetObjectsStoreShard(shard).Size<GameObject>() == perShard);
        }
        REQUIRE(map.GetObjectsStoreSize<GameObject>() == perShard * shardCount);
    }

    REQUIRE(lookups.load() > 0);

    // every published object is stored exactly once, in the shard of the worker that added it
    for (Published const& entry : published)
    {
        REQUIRE(StoreShardsHolding(map, entry.Guid) == std::vector<uint32>{ entry.Shard });
        REQUIRE(map.GetGameObject(entry.Guid) == entry.Object);
    }

    for (TestWorldObject* anchor : anchors)
    {
        REQUIRE(anchor->GetUpdateCount() == ticks);
        REQUIRE(anchor->GetMaxConcurrentUpdates() == 1);
    }
}
