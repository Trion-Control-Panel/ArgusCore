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
#include <array>
#include <chrono>
#include <cstdlib>
#include <set>
#include <string>

// Map Partitioning safety predicates on a real Map (round 10 ownership model):
//   Map::IsCrossPartition(a, b), Map::IsUnsafeForCurrentThreadToTouch(obj),
//   Map::CurrentFanOutShardForThisMap(), Map::IsAnyFanOutInProgressOnThisThread().
//
// On a fan-out worker an object is safe exactly when the grid holding it (registered cell, or position for an
// object not in a grid) is owned by the executing slot this tick; off a worker everything is safe, and
// IsCrossPartition(a, b) == IsUnsafe(a) || IsUnsafe(b). Layout shards and bookkeeping (ShardOf) play no part.
//
// The single-threaded cases build a live ownership with MapPartitioningTestAccess::BuildFanOutPlan (LivePlan
// below) and impersonate a slot task with ShardScope; the "real fan-out" cases evaluate the predicates from update
// hooks running in slot tasks and only assert on the main thread after the tick.
//
// The MP/F25 MP/F31 MP/F41 MP/F68 cases were [!shouldfail] against the old dispatch-table design (bookkeeping
// pinned away from the grid shard gave backwards answers); grid ownership fixes them, so they are plain cases now.

namespace
{
    constexpr int32 NoContext = -1;
    constexpr int32 NotRecorded = -2;

    uint32 StressScale()
    {
        char const* value = std::getenv("ARGUS_TEST_STRESS");
        if (!value)
            return 1;

        long parsed = std::strtol(value, nullptr, 10);
        if (parsed < 1)
            return 1;

        return parsed > 1000 ? 1000u : uint32(parsed);
    }

    // Lets N update hooks wait for each other so that they are provably inside Update() at the
    // same time. Times out (and reports it) instead of hanging if they are dispatched serially.
    struct Rendezvous
    {
        explicit Rendezvous(uint32 expected) : Expected(expected) { }

        void ArriveAndWait()
        {
            ++Arrived;
            WaitUntil([this] { return Arrived.load() >= Expected; });
        }

        template <typename Predicate>
        void WaitUntil(Predicate predicate)
        {
            auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
            while (!predicate())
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

    int32 ContextShard(Map const& map)
    {
        Optional<uint32> shard = map.CurrentFanOutShardForThisMap();
        return shard ? int32(*shard) : NoContext;
    }

    Position Offset(Position const& pos, float dx, float dy = 0.0f)
    {
        return Position(pos.GetPositionX() + dx, pos.GetPositionY() + dy, 0.0f, 0.0f);
    }

    // What a combat/threat/aura pin does to a GameObject: moves the bookkeeping (ShardOf) only.
    void PinBookkeeping(Map& map, TestWorldObject* obj, uint32 shard)
    {
        map.TransferObjectToPartition<GameObject>(obj, shard);
    }

    // A live fan-out ownership for single-threaded tests: BuildFanOutPlan over `anchors` (one group each), ended
    // again on destruction. Must not be alive across a Map::Update.
    class LivePlan
    {
    public:
        LivePlan(Map& map, std::vector<WorldObject*> const& anchors) : _map(map), Slots(MapPartitioningTestAccess::BuildFanOutPlan(map, anchors))
        {
        }

        ~LivePlan() { MapPartitioningTestAccess::EndFanOutOwnership(_map); }

        LivePlan(LivePlan const&) = delete;
        LivePlan& operator=(LivePlan const&) = delete;

        // slot whose anchor list holds obj (anchors only)
        Optional<uint32> SlotOf(WorldObject const* obj) const
        {
            for (uint32 slot = 0; slot < Slots.size(); ++slot)
                for (WorldObject const* anchor : Slots[slot])
                    if (anchor == obj)
                        return slot;
            return {};
        }

    private:
        Map& _map;

    public:
        std::vector<std::vector<WorldObject*>> const Slots;
    };

    // ---- decision table -------------------------------------------------------------------

    // One target object of the decision table.
    struct TableObject
    {
        std::string Name;
        TestWorldObject* Obj;
        // the anchor whose component owns the object's grid, nullptr for an unowned grid
        TestWorldObject* Owner;
    };

    // Documented contract of IsUnsafeForCurrentThreadToTouch (Map.h, round 10).
    bool ExpectedUnsafe(Optional<uint32> ownerSlot, Optional<uint32> contextSlot, uint32 shardCount, bool killSwitchLatched)
    {
        if (shardCount == 1 || killSwitchLatched || !contextSlot)
            return false;

        return !ownerSlot || *ownerSlot != *contextSlot;
    }

    // Pure evaluation (no Catch2 macros): safe to call from any thread.
    std::vector<uint8> EvaluateUnsafe(Map const& map, std::vector<TableObject> const& table)
    {
        std::vector<uint8> results;
        results.reserve(table.size());
        for (TableObject const& target : table)
            results.push_back(map.IsUnsafeForCurrentThreadToTouch(target.Obj) ? 1 : 0);

        return results;
    }

    std::vector<uint8> EvaluateCross(Map const& map, std::vector<TableObject> const& table)
    {
        std::vector<uint8> results;
        results.reserve(table.size() * table.size());
        for (TableObject const& a : table)
            for (TableObject const& b : table)
                results.push_back(map.IsCrossPartition(a.Obj, b.Obj) ? 1 : 0);

        return results;
    }

    Optional<uint32> OwnerSlot(LivePlan const& plan, TableObject const& row)
    {
        return row.Owner ? plan.SlotOf(row.Owner) : Optional<uint32>();
    }

    // Main thread only.
    void VerifyUnsafe(std::string const& context, std::vector<uint8> const& results, std::vector<TableObject> const& table, LivePlan const& plan,
        Optional<uint32> contextSlot, uint32 shardCount, bool killSwitchLatched)
    {
        REQUIRE(results.size() == table.size());
        for (size_t i = 0; i < table.size(); ++i)
        {
            INFO("caller: " << context << " | target: " << table[i].Name << " | kill-switch latched: " << killSwitchLatched);
            CHECK(bool(results[i]) == ExpectedUnsafe(OwnerSlot(plan, table[i]), contextSlot, shardCount, killSwitchLatched));
        }
    }

    void VerifyCross(std::string const& context, std::vector<uint8> const& results, std::vector<TableObject> const& table, LivePlan const& plan,
        Optional<uint32> contextSlot, uint32 shardCount, bool killSwitchLatched)
    {
        REQUIRE(results.size() == table.size() * table.size());
        for (size_t i = 0; i < table.size(); ++i)
        {
            for (size_t j = 0; j < table.size(); ++j)
            {
                INFO("caller: " << context << " | a: " << table[i].Name << " | b: " << table[j].Name << " | kill-switch latched: " << killSwitchLatched);
                bool const expected = ExpectedUnsafe(OwnerSlot(plan, table[i]), contextSlot, shardCount, killSwitchLatched)
                    || ExpectedUnsafe(OwnerSlot(plan, table[j]), contextSlot, shardCount, killSwitchLatched);
                CHECK(bool(results[i * table.size() + j]) == expected);
                // symmetric
                CHECK(results[i * table.size() + j] == results[j * table.size() + i]);
            }
        }
    }

    // Every kind of target on a 3x3 map (9 shards, 9 slots). Anchors: the centres of shards 0, 4, 8 and 2, plus a
    // second anchor 20 yards from the centre of shard 0 (same component as the first). The plan is built by the
    // caller from Anchors.
    struct DecisionTable
    {
        std::vector<TableObject> Rows;
        std::vector<WorldObject*> Anchors;
        TestWorldObject* A0 = nullptr;
        TestWorldObject* A0b = nullptr;
        TestWorldObject* A4 = nullptr;
        TestWorldObject* A8 = nullptr;
        TestWorldObject* A2 = nullptr;
    };

    DecisionTable BuildDecisionTable(PartitionTestMap& fixture)
    {
        Map& map = fixture.GetMap();
        REQUIRE(fixture.GetShardCount() == 9);

        DecisionTable t;
        t.A0 = fixture.AddObject(fixture.ShardCenter(0), true);
        t.A4 = fixture.AddObject(fixture.ShardCenter(4), true);
        t.A8 = fixture.AddObject(fixture.ShardCenter(8), true);
        t.A0b = fixture.AddObject(Offset(fixture.ShardCenter(0), 20.0f), true);
        t.A2 = fixture.AddObject(fixture.ShardCenter(2), true);
        // the bookkeeping of an anchor is irrelevant to ownership
        PinBookkeeping(map, t.A2, 6);
        t.Anchors = { t.A0, t.A4, t.A8, t.A0b, t.A2 };

        t.Rows.push_back({ "anchor in shard 0", t.A0, t.A0 });
        t.Rows.push_back({ "anchor in shard 4", t.A4, t.A4 });
        t.Rows.push_back({ "anchor in shard 8", t.A8, t.A8 });
        t.Rows.push_back({ "second anchor in shard 0", t.A0b, t.A0 });
        t.Rows.push_back({ "anchor in shard 2 pinned to 6", t.A2, t.A2 });

        // plain objects reached through a cell visit, or in a grid nobody owns
        t.Rows.push_back({ "plain near anchor of shard 0", fixture.AddObject(Offset(fixture.ShardCenter(0), 30.0f)), t.A0 });
        t.Rows.push_back({ "plain in anchorless shard 7", fixture.AddObject(Offset(fixture.ShardCenter(7), 30.0f)), nullptr });
        t.Rows.push_back({ "plain near anchor of shard 8", fixture.AddObject(Offset(fixture.ShardCenter(8), 30.0f)), t.A8 });

        // never added to the map: judged by the grid of its position
        t.Rows.push_back({ "not in world at anchorless shard 3", fixture.CreateObject(fixture.ShardCenter(3), true), nullptr });
        t.Rows.push_back({ "not in world near anchor of shard 4", fixture.CreateObject(Offset(fixture.ShardCenter(4), 40.0f)), t.A4 });

        // pinned plain objects: the pin changes nothing
        {
            TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(6), true);
            PinBookkeeping(map, obj, 2);
            t.Rows.push_back({ "active non-anchor in anchorless shard 6 pinned to 2", obj, nullptr });
        }

        for (float dx : { 30.0f, 40.0f })
        {
            TestWorldObject* obj = fixture.AddObject(Offset(fixture.ShardCenter(4), dx));
            PinBookkeeping(map, obj, 8);
            t.Rows.push_back({ "plain near anchor of shard 4 pinned to 8 (dx " + std::to_string(int(dx)) + ")", obj, t.A4 });
        }

        return t;
    }

    // Proves the plan has the component structure the table oracle assumes.
    void RequireTablePlan(DecisionTable const& t, LivePlan const& plan)
    {
        for (WorldObject* anchor : t.Anchors)
            REQUIRE(plan.SlotOf(anchor).has_value());
        REQUIRE(plan.SlotOf(t.A0) == plan.SlotOf(t.A0b));
        std::set<uint32> distinct{ *plan.SlotOf(t.A0), *plan.SlotOf(t.A4), *plan.SlotOf(t.A8), *plan.SlotOf(t.A2) };
        REQUIRE(distinct.size() == 4);
    }

    // ---- pinned-object scenario shared by the F25/F31/F68 cases -----------------------------

    // 2x2 map. Pinned stands next to the anchor in shard 0 (so that anchor's slot updates it) while its bookkeeping
    // was moved to shard 1, exactly what Map::ResolveCrossPartitionPair leaves behind; another anchor stands in
    // shard 1. Plan slots are taken from the live plan, not assumed.
    struct PinnedScene
    {
        explicit PinnedScene(PartitionTestMap& fixture)
        {
            Map& map = fixture.GetMap();
            AnchorInGridShard = fixture.AddObject(fixture.ShardCenter(0), true);
            Pinned = fixture.AddObject(Offset(fixture.ShardCenter(0), 10.0f, 10.0f));
            PinBookkeeping(map, Pinned, 1);
            AnchorInPinnedToShard = fixture.AddObject(fixture.ShardCenter(1), true);
            NeighbourInGridShard = fixture.AddObject(Offset(fixture.ShardCenter(0), 20.0f, 20.0f));
        }

        std::vector<WorldObject*> Anchors() const { return { AnchorInGridShard, AnchorInPinnedToShard }; }

        TestWorldObject* AnchorInGridShard;
        TestWorldObject* Pinned;
        TestWorldObject* AnchorInPinnedToShard;
        TestWorldObject* NeighbourInGridShard;
    };

    // ---- real fan-out scenario shared by the F41 cases ------------------------------------

    struct PinnedTickResult
    {
        bool RendezvousTimedOut = false;
        uint32 PinnedUpdateCount = 0;
        int32 PinnedUpdateContext = NotRecorded;
        int32 GridAnchorContext = NotRecorded;
        int32 PinnedToAnchorContext = NotRecorded;
        bool PinnedUpdatedOnGridAnchorThread = false;
        bool WorkersDistinct = false;
        uint32 BookkeepingDuringTick = 0;
        // IsUnsafeForCurrentThreadToTouch(pinned) evaluated inside pinned's own Update()
        int32 UnsafeOnOwnThread = NotRecorded;
        // ... and evaluated by the slot of the anchor standing in the pinned-to shard, while both slots run
        int32 UnsafeFromPinnedToWorker = NotRecorded;
    };

    // One real fan-out tick on a 2x2 map: Y lies next to shard 0's anchor (so that anchor's slot runs
    // Y->Update()) with its bookkeeping pinned to shard 1.
    PinnedTickResult RunPinnedObjectTick()
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
        Map& map = fixture.GetMap();

        Rendezvous rendezvous(2);
        std::atomic<int32> unsafeOnOwnThread{ NotRecorded };
        std::atomic<int32> unsafeFromPinnedToWorker{ NotRecorded };
        std::atomic<uint32> bookkeepingDuringTick{ 0 };

        TestWorldObject* anchor0 = fixture.AddObject(fixture.ShardCenter(0), true);
        TestWorldObject* anchor1 = fixture.AddObject(fixture.ShardCenter(1), true);
        TestWorldObject* pinned = fixture.AddObject(Offset(fixture.ShardCenter(0), 10.0f, 10.0f));
        PinBookkeeping(map, pinned, 1);

        anchor0->SetUpdateHook([&](TestWorldObject& /*self*/, uint32 /*diff*/) { rendezvous.ArriveAndWait(); });
        anchor1->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            rendezvous.ArriveAndWait();
            unsafeFromPinnedToWorker = self.GetMap()->IsUnsafeForCurrentThreadToTouch(pinned) ? 1 : 0;
        });
        pinned->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            bookkeepingDuringTick = self.GetMap()->ShardOf(&self);
            unsafeOnOwnThread = self.GetMap()->IsUnsafeForCurrentThreadToTouch(&self) ? 1 : 0;
        });

        fixture.Tick();

        PinnedTickResult result;
        result.RendezvousTimedOut = rendezvous.TimedOut.load();
        result.PinnedUpdateCount = pinned->GetUpdateCount();
        result.PinnedUpdateContext = pinned->GetLastFanOutShard();
        result.GridAnchorContext = anchor0->GetLastFanOutShard();
        result.PinnedToAnchorContext = anchor1->GetLastFanOutShard();
        result.PinnedUpdatedOnGridAnchorThread = pinned->GetLastUpdateThread() == anchor0->GetLastUpdateThread();
        result.WorkersDistinct = anchor0->GetLastUpdateThread() != anchor1->GetLastUpdateThread();
        result.BookkeepingDuringTick = bookkeepingDuringTick.load();
        result.UnsafeOnOwnThread = unsafeOnOwnThread.load();
        result.UnsafeFromPinnedToWorker = unsafeFromPinnedToWorker.load();
        return result;
    }

    // ---- real fan-out decision table ------------------------------------------------------

    // 2x2 map: per shard one active anchor at the centre plus an inactive sibling in the same cell, two inactive
    // objects far from every anchor (unowned grids, never updated) and one object that was never added to the map.
    struct FanOutScene
    {
        std::array<TestWorldObject*, 4> Anchors{};
        std::array<TestWorldObject*, 4> Siblings{};
        std::array<TestWorldObject*, 2> Unowned{};
        TestWorldObject* NotInWorld = nullptr;
    };

    // Everything one caller sees. Filled by exactly one thread, read by the main thread after the tick.
    struct View
    {
        bool Filled = false;
        int32 Context = NotRecorded;
        bool AnyFanOut = false;
        std::thread::id Thread;
        bool UnsafeSelf = false;
        bool CrossSelf = false;
        std::array<bool, 4> UnsafeAnchor{};
        std::array<bool, 4> UnsafeSibling{};
        std::array<bool, 2> UnsafeUnowned{};
        bool UnsafeNotInWorld = false;
        std::array<bool, 4> CrossAnchor{};
        std::array<bool, 4> CrossSibling{};
        std::array<bool, 2> CrossUnowned{};
    };

    void Capture(View& view, Map const& map, TestWorldObject const* self, FanOutScene const& scene)
    {
        view.Context = ContextShard(map);
        view.AnyFanOut = Map::IsAnyFanOutInProgressOnThisThread();
        view.Thread = std::this_thread::get_id();
        view.UnsafeSelf = map.IsUnsafeForCurrentThreadToTouch(self);
        view.CrossSelf = map.IsCrossPartition(self, self);
        for (size_t i = 0; i < 4; ++i)
        {
            view.UnsafeAnchor[i] = map.IsUnsafeForCurrentThreadToTouch(scene.Anchors[i]);
            view.UnsafeSibling[i] = map.IsUnsafeForCurrentThreadToTouch(scene.Siblings[i]);
            view.CrossAnchor[i] = map.IsCrossPartition(self, scene.Anchors[i]);
            view.CrossSibling[i] = map.IsCrossPartition(self, scene.Siblings[i]);
        }

        for (size_t i = 0; i < 2; ++i)
        {
            view.UnsafeUnowned[i] = map.IsUnsafeForCurrentThreadToTouch(scene.Unowned[i]);
            view.CrossUnowned[i] = map.IsCrossPartition(self, scene.Unowned[i]);
        }

        view.UnsafeNotInWorld = map.IsUnsafeForCurrentThreadToTouch(scene.NotInWorld);
        view.Filled = true;
    }

    FanOutScene BuildFanOutScene(PartitionTestMap& fixture)
    {
        REQUIRE(fixture.GetShardCount() == 4);
        FanOutScene scene;
        for (uint32 shard = 0; shard < 4; ++shard)
        {
            scene.Anchors[shard] = fixture.AddObject(fixture.ShardCenter(shard), true);
            scene.Siblings[shard] = fixture.AddObject(Offset(fixture.ShardCenter(shard), 10.0f, 10.0f));
        }

        scene.Unowned[0] = fixture.AddObject(fixture.PointNearBoundary(1, 50.0f));
        scene.Unowned[1] = fixture.AddObject(fixture.PointNearBoundary(2, 100.0f));
        scene.NotInWorld = fixture.CreateObject(fixture.ShardCenter(3));
        return scene;
    }

    // A caller with no fan-out scope sees everything as safe and nothing as cross-partition.
    void RequireEverythingSafe(View const& view)
    {
        REQUIRE(view.Filled);
        CHECK(view.Context == NoContext);
        CHECK_FALSE(view.AnyFanOut);
        CHECK_FALSE(view.UnsafeSelf);
        CHECK_FALSE(view.CrossSelf);
        CHECK_FALSE(view.UnsafeNotInWorld);
        for (size_t i = 0; i < 4; ++i)
        {
            CAPTURE(i);
            CHECK_FALSE(view.UnsafeAnchor[i]);
            CHECK_FALSE(view.UnsafeSibling[i]);
            CHECK_FALSE(view.CrossAnchor[i]);
            CHECK_FALSE(view.CrossSibling[i]);
        }

        for (size_t i = 0; i < 2; ++i)
        {
            CAPTURE(i);
            CHECK_FALSE(view.UnsafeUnowned[i]);
            CHECK_FALSE(view.CrossUnowned[i]);
        }
    }

    // A second real Map, alive next to the fixture's one. Declare it AFTER the PartitionTestMap.
    struct SecondMap
    {
        SecondMap(uint32 mapId) : Instance(std::make_unique<Map>(mapId, time_t(300000), 0, DIFFICULTY_NONE)) { }

        ~SecondMap()
        {
            Instance->UnloadAll();
            Instance.reset();
        }

        std::unique_ptr<Map> Instance;
    };
}

// ---------------------------------------------------------------------------------------------
// fan-out context accessors

TEST_CASE("Partition safety: fan-out context is empty on the main thread and follows ShardScope exactly", "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3");
    Map& map = fixture.GetMap();

    REQUIRE_FALSE(map.CurrentFanOutShardForThisMap().has_value());
    REQUIRE_FALSE(Map::IsAnyFanOutInProgressOnThisThread());

    for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
    {
        CAPTURE(shard);
        {
            MapPartitioningTestAccess::ShardScope scope(map, shard);
            REQUIRE(map.CurrentFanOutShardForThisMap() == Optional<uint32>(shard));
            REQUIRE(Map::IsAnyFanOutInProgressOnThisThread());
        }

        // RAII: nothing leaks out of the scope
        REQUIRE_FALSE(map.CurrentFanOutShardForThisMap().has_value());
        REQUIRE_FALSE(Map::IsAnyFanOutInProgressOnThisThread());
    }

    // ticking (an empty map does fan out with minPopulation 0) leaves no context and no live ownership behind either
    fixture.Tick();
    REQUIRE_FALSE(map.CurrentFanOutShardForThisMap().has_value());
    REQUIRE_FALSE(Map::IsAnyFanOutInProgressOnThisThread());
    REQUIRE_FALSE(MapPartitioningTestAccess::IsFanOutOwnershipLive(map));
}

TEST_CASE("Partition safety: fan-out context is per thread", "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    // a scope on the main thread is invisible to another thread
    int32 otherContext = NotRecorded;
    bool otherAny = true;
    {
        MapPartitioningTestAccess::ShardScope scope(map, 3);
        std::thread other([&]
        {
            otherContext = ContextShard(map);
            otherAny = Map::IsAnyFanOutInProgressOnThisThread();
        });
        other.join();
        REQUIRE(map.CurrentFanOutShardForThisMap() == Optional<uint32>(3));
    }

    REQUIRE(otherContext == NoContext);
    REQUIRE_FALSE(otherAny);

    // a scope on another thread is invisible to the main thread and does not disturb its scope
    int32 insideOther = NotRecorded;
    int32 afterOther = NotRecorded;
    bool afterOtherAny = true;
    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        std::thread other([&]
        {
            {
                MapPartitioningTestAccess::ShardScope otherScope(map, 2);
                insideOther = ContextShard(map);
            }
            afterOther = ContextShard(map);
            afterOtherAny = Map::IsAnyFanOutInProgressOnThisThread();
        });
        other.join();
        REQUIRE(map.CurrentFanOutShardForThisMap() == Optional<uint32>(0));
        REQUIRE(Map::IsAnyFanOutInProgressOnThisThread());
    }

    REQUIRE(insideOther == 2);
    REQUIRE(afterOther == NoContext);
    REQUIRE_FALSE(afterOtherAny);
    REQUIRE_FALSE(Map::IsAnyFanOutInProgressOnThisThread());
}

TEST_CASE("Partition safety: a fan-out scope of another Map is not this map's fan-out", "[partition][safety]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId;
    uint32 const otherMapId = PartitionTestMap::FirstMapId + 1;

    PartitionTestMap fixture(mapId, "2x2");
    Map& map = fixture.GetMap();

    // The fixture's map froze its layout at construction, so the manager can be reconfigured to
    // give a second raw Map a layout of its own (the fixture destructor resets the manager).
    sMapPartitionMgr->Configure(true, std::to_string(mapId) + ":2x2," + std::to_string(otherMapId) + ":3x3", 0, 400.0f);
    SecondMap second(otherMapId);
    Map& other = *second.Instance;
    REQUIRE(MapPartitioningTestAccess::GetShardCount(other) == 9);
    REQUIRE(MapPartitioningTestAccess::GetShardCount(map) == 4);

    TestWorldObject* inShard0 = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* inShard1 = fixture.AddObject(fixture.ShardCenter(1));
    TestWorldObject* unowned = fixture.AddObject(fixture.PointNearBoundary(2, 50.0f));

    LivePlan plan(map, { inShard0, inShard1 });
    REQUIRE(plan.SlotOf(inShard0).has_value());
    REQUIRE(plan.SlotOf(inShard1).has_value());
    REQUIRE(plan.SlotOf(inShard0) != plan.SlotOf(inShard1));
    uint32 const slot1 = *plan.SlotOf(inShard1);

    {
        // this thread is "a slot task of the OTHER map"
        MapPartitioningTestAccess::ShardScope scope(other, slot1);
        REQUIRE(Map::IsAnyFanOutInProgressOnThisThread());
        REQUIRE(other.CurrentFanOutShardForThisMap() == Optional<uint32>(slot1));
        REQUIRE_FALSE(map.CurrentFanOutShardForThisMap().has_value());

        // ... so nothing on this map is unsafe or cross-partition for it, whatever this map's ownership says
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(inShard0));
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(inShard1));
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(unowned));
        REQUIRE_FALSE(map.IsCrossPartition(inShard0, inShard1));
    }

    {
        // the mirror image: a slot task of this map looking at the other map
        MapPartitioningTestAccess::ShardScope scope(map, slot1);
        REQUIRE(map.CurrentFanOutShardForThisMap() == Optional<uint32>(slot1));
        REQUIRE_FALSE(other.CurrentFanOutShardForThisMap().has_value());
        REQUIRE_FALSE(other.IsUnsafeForCurrentThreadToTouch(inShard0));
        // while for its own map the ownership answers hold
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(inShard0));
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(inShard1));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(unowned));
        REQUIRE(map.IsCrossPartition(inShard0, inShard1));
    }

    REQUIRE_FALSE(Map::IsAnyFanOutInProgressOnThisThread());
}

// ---------------------------------------------------------------------------------------------
// IsUnsafeForCurrentThreadToTouch: full decision table

TEST_CASE("Partition safety: IsUnsafeForCurrentThreadToTouch decision table over every caller context", "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3");
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    DecisionTable const t = BuildDecisionTable(fixture);
    std::vector<TableObject> const& table = t.Rows;

    LivePlan plan(map, t.Anchors);
    RequireTablePlan(t, plan);
    REQUIRE(plan.Slots.size() == shardCount);
    REQUIRE(map.GetLastFanOutTickStats().Components == 4);
    REQUIRE(map.GetLastFanOutTickStats().SlotsUsed == 4);

    for (bool killSwitchLatched : { false, true, false })
    {
        MapPartitioningTestAccess::SetTickForceDisabled(map, killSwitchLatched);

        // caller: main thread, no fan-out scope
        VerifyUnsafe("main thread without scope", EvaluateUnsafe(map, table), table, plan, {}, shardCount, killSwitchLatched);

        // caller: this thread impersonating each slot task, used slots and empty ones
        for (uint32 slot = 0; slot < shardCount; ++slot)
        {
            std::vector<uint8> results;
            {
                MapPartitioningTestAccess::ShardScope scope(map, slot);
                results = EvaluateUnsafe(map, table);
            }
            VerifyUnsafe("ShardScope " + std::to_string(slot), results, table, plan, slot, shardCount, killSwitchLatched);
        }

        // caller: a different thread without scope, while the main thread is inside a scope
        {
            std::vector<uint8> results;
            MapPartitioningTestAccess::ShardScope scope(map, *plan.SlotOf(t.A4));
            std::thread other([&] { results = EvaluateUnsafe(map, table); });
            other.join();
            VerifyUnsafe("other thread without scope", results, table, plan, {}, shardCount, killSwitchLatched);
        }

        // caller: a different thread impersonating each slot, while the main thread has no scope
        {
            std::vector<std::vector<uint8>> results(shardCount);
            std::thread other([&]
            {
                for (uint32 slot = 0; slot < shardCount; ++slot)
                {
                    MapPartitioningTestAccess::ShardScope scope(map, slot);
                    results[slot] = EvaluateUnsafe(map, table);
                }
            });
            other.join();
            for (uint32 slot = 0; slot < shardCount; ++slot)
                VerifyUnsafe("other thread in ShardScope " + std::to_string(slot), results[slot], table, plan, slot, shardCount, killSwitchLatched);
        }
    }
    MapPartitioningTestAccess::SetTickForceDisabled(map, false);
}

TEST_CASE("Partition safety: IsUnsafeForCurrentThreadToTouch literal rows", "[partition][safety]")
{
    // The same contract as the table above, spelled out by hand for the rows that matter most, so
    // that a mistake shared by the table oracle and the code cannot go unnoticed.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* anchor1 = fixture.AddObject(fixture.ShardCenter(1), true);
    TestWorldObject* plain0 = fixture.AddObject(Offset(fixture.ShardCenter(0), 15.0f));
    TestWorldObject* plain3 = fixture.AddObject(fixture.ShardCenter(3));
    // next to a partition line of shard 0, far from both anchors: nobody's grid
    TestWorldObject* nearLine = fixture.AddObject(fixture.PointNearBoundary(0, 50.0f));
    REQUIRE(fixture.ShardAt(*nearLine) == 0);

    LivePlan plan(map, { anchor0, anchor1 });
    uint32 const slot0 = *plan.SlotOf(anchor0);
    uint32 const slot1 = *plan.SlotOf(anchor1);
    REQUIRE(slot0 != slot1);

    SECTION("no scope: everything is safe")
    {
        for (TestWorldObject* obj : { anchor0, anchor1, plain0, plain3, nearLine })
            REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(obj));
    }

    SECTION("slot of anchor 0")
    {
        MapPartitioningTestAccess::ShardScope scope(map, slot0);
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(anchor0));
        // MP-030: a non-anchor object in the slot's grids is the slot's to touch
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(plain0));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(anchor1));
        // unowned grids are read-only for everyone
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(plain3));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(nearLine));
    }

    SECTION("slot of anchor 1")
    {
        MapPartitioningTestAccess::ShardScope scope(map, slot1);
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(anchor0));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(plain0));
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(anchor1));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(plain3));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(nearLine));
    }

    SECTION("an unowned grid is unsafe for every slot")
    {
        for (uint32 slot = 0; slot < fixture.GetShardCount(); ++slot)
        {
            CAPTURE(slot);
            MapPartitioningTestAccess::ShardScope scope(map, slot);
            REQUIRE(map.IsUnsafeForCurrentThreadToTouch(plain3));
            REQUIRE(map.IsUnsafeForCurrentThreadToTouch(nearLine));
        }
    }

    SECTION("bookkeeping changed later in the tick changes nothing")
    {
        PinBookkeeping(map, anchor0, 1);
        PinBookkeeping(map, plain3, 0);
        REQUIRE(map.ShardOf(anchor0) == 1);
        {
            MapPartitioningTestAccess::ShardScope scope(map, slot0);
            REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(anchor0));
            REQUIRE(map.IsUnsafeForCurrentThreadToTouch(plain3));
        }
        {
            MapPartitioningTestAccess::ShardScope scope(map, slot1);
            REQUIRE(map.IsUnsafeForCurrentThreadToTouch(anchor0));
        }
    }

    SECTION("the registered cell decides and not a position that ran ahead of it")
    {
        // the owning slot moves plain0 within the tick (cell moves are queued to the serial move lists): the other
        // slot must keep treating it as foreign, the owning slot as its own
        Position const original = plain0->GetPosition();
        Position const target = Offset(fixture.ShardCenter(1), 25.0f);
        plain0->TeleportRaw(target.GetPositionX(), target.GetPositionY());
        bool unsafeForOwner, unsafeForOther;
        {
            MapPartitioningTestAccess::ShardScope scope(map, slot0);
            unsafeForOwner = map.IsUnsafeForCurrentThreadToTouch(plain0);
        }
        {
            MapPartitioningTestAccess::ShardScope scope(map, slot1);
            unsafeForOther = map.IsUnsafeForCurrentThreadToTouch(plain0);
        }
        plain0->TeleportRaw(original.GetPositionX(), original.GetPositionY());
        REQUIRE_FALSE(unsafeForOwner);
        REQUIRE(unsafeForOther);
    }

    SECTION("ownership that is not live makes everything unsafe for a worker")
    {
        MapPartitioningTestAccess::EndFanOutOwnership(map);
        MapPartitioningTestAccess::ShardScope scope(map, slot0);
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(anchor0));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(plain0));
        REQUIRE_FALSE(map.GetFanOutGridOwner(PartitionTestMap::GridAt(*anchor0).x_coord, PartitionTestMap::GridAt(*anchor0).y_coord).has_value());
    }
}

TEST_CASE("Partition safety: objects without a grid are judged by the grid of their live position", "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    Position const center0 = fixture.ShardCenter(0);
    Position const center3 = fixture.ShardCenter(3);
    TestWorldObject* anchor0 = fixture.AddObject(center0, true);
    TestWorldObject* anchor3 = fixture.AddObject(center3, true);

    // never added: not in a grid, not in _objectShardIndex
    TestWorldObject* loose = fixture.CreateObject(Offset(center0, 5.0f));
    REQUIRE_FALSE(loose->IsInWorld());
    REQUIRE_FALSE(loose->IsInGrid());
    REQUIRE_FALSE(MapPartitioningTestAccess::HasObjectShardIndex(map, loose->GetGUID()));

    LivePlan plan(map, { anchor0, anchor3 });
    uint32 const slot0 = *plan.SlotOf(anchor0);
    uint32 const slot3 = *plan.SlotOf(anchor3);
    REQUIRE(slot0 != slot3);

    auto unsafeFor = [&](uint32 slot)
    {
        MapPartitioningTestAccess::ShardScope scope(map, slot);
        return map.IsUnsafeForCurrentThreadToTouch(loose);
    };

    REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(loose));
    REQUIRE_FALSE(unsafeFor(slot0));
    REQUIRE(unsafeFor(slot3));

    loose->TeleportRaw(center3.GetPositionX() + 5.0f, center3.GetPositionY());
    REQUIRE(unsafeFor(slot0));
    REQUIRE_FALSE(unsafeFor(slot3));

    // into a grid nobody owns
    Position const far = fixture.PointNearBoundary(1, 50.0f);
    loose->TeleportRaw(far.GetPositionX(), far.GetPositionY());
    REQUIRE(unsafeFor(slot0));
    REQUIRE(unsafeFor(slot3));

    // an invalid position is never safe on a worker
    loose->TeleportRaw(100000.0f, 100000.0f);
    REQUIRE(unsafeFor(slot0));
    REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(loose));
    loose->TeleportRaw(center0.GetPositionX(), center0.GetPositionY());
}

// ---------------------------------------------------------------------------------------------
// IsCrossPartition

TEST_CASE("Partition safety: IsCrossPartition pair table is symmetric and is IsUnsafe of either side", "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3");
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    DecisionTable const t = BuildDecisionTable(fixture);
    std::vector<TableObject> const& table = t.Rows;

    LivePlan plan(map, t.Anchors);
    RequireTablePlan(t, plan);

    for (bool killSwitchLatched : { false, true, false })
    {
        MapPartitioningTestAccess::SetTickForceDisabled(map, killSwitchLatched);

        VerifyCross("main thread without scope", EvaluateCross(map, table), table, plan, {}, shardCount, killSwitchLatched);

        for (uint32 slot : { *plan.SlotOf(t.A0), *plan.SlotOf(t.A4), *plan.SlotOf(t.A8), shardCount - 1 })
        {
            std::vector<uint8> results;
            {
                MapPartitioningTestAccess::ShardScope scope(map, slot);
                results = EvaluateCross(map, table);
            }
            VerifyCross("ShardScope " + std::to_string(slot), results, table, plan, slot, shardCount, killSwitchLatched);
        }

        {
            std::vector<uint8> results;
            std::thread other([&] { results = EvaluateCross(map, table); });
            other.join();
            VerifyCross("other thread without scope", results, table, plan, {}, shardCount, killSwitchLatched);
        }
    }
    MapPartitioningTestAccess::SetTickForceDisabled(map, false);
}

TEST_CASE("Partition safety: IsCrossPartition literal rows", "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* anchor0b = fixture.AddObject(Offset(fixture.ShardCenter(0), 20.0f), true);
    TestWorldObject* anchor1 = fixture.AddObject(fixture.ShardCenter(1), true);
    TestWorldObject* plain0 = fixture.AddObject(Offset(fixture.ShardCenter(0), 15.0f));
    TestWorldObject* plain0b = fixture.AddObject(Offset(fixture.ShardCenter(0), 25.0f));
    TestWorldObject* plain1 = fixture.AddObject(Offset(fixture.ShardCenter(1), 15.0f));
    TestWorldObject* unownedA = fixture.AddObject(fixture.PointNearBoundary(0, 50.0f));
    TestWorldObject* unownedB = fixture.AddObject(Offset(fixture.PointNearBoundary(0, 50.0f), 0.0f, 5.0f));

    LivePlan plan(map, { anchor0, anchor0b, anchor1 });
    uint32 const slot0 = *plan.SlotOf(anchor0);
    uint32 const slot1 = *plan.SlotOf(anchor1);
    REQUIRE(plan.SlotOf(anchor0b) == Optional<uint32>(slot0));
    REQUIRE(slot0 != slot1);

    SECTION("off a worker nothing is cross-partition")
    {
        for (TestWorldObject* a : { anchor0, anchor1, plain0, plain1, unownedA })
            for (TestWorldObject* b : { anchor0, anchor1, plain0, plain1, unownedB })
                REQUIRE_FALSE(map.IsCrossPartition(a, b));
    }

    SECTION("an object is cross-partition with itself only when it is unsafe")
    {
        MapPartitioningTestAccess::ShardScope scope(map, slot0);
        REQUIRE_FALSE(map.IsCrossPartition(anchor0, anchor0));
        REQUIRE_FALSE(map.IsCrossPartition(plain0, plain0));
        REQUIRE(map.IsCrossPartition(anchor1, anchor1));
        REQUIRE(map.IsCrossPartition(unownedA, unownedA));
    }

    SECTION("pairs inside the slot's component are not cross-partition")
    {
        MapPartitioningTestAccess::ShardScope scope(map, slot0);
        REQUIRE_FALSE(map.IsCrossPartition(anchor0, anchor0b));
        REQUIRE_FALSE(map.IsCrossPartition(anchor0, plain0));
        REQUIRE_FALSE(map.IsCrossPartition(plain0, plain0b));
    }

    SECTION("a partner in another slot or in an unowned grid is cross-partition on either side")
    {
        MapPartitioningTestAccess::ShardScope scope(map, slot0);
        REQUIRE(map.IsCrossPartition(anchor0, anchor1));
        REQUIRE(map.IsCrossPartition(anchor1, anchor0));
        REQUIRE(map.IsCrossPartition(plain0, plain1));
        REQUIRE(map.IsCrossPartition(anchor0, unownedA));
        // two unowned objects 5 yards apart are cross-partition for every worker
        REQUIRE(map.IsCrossPartition(unownedA, unownedB));
    }

    SECTION("the answer depends on the calling slot")
    {
        MapPartitioningTestAccess::ShardScope scope(map, slot1);
        REQUIRE(map.IsCrossPartition(anchor0, anchor0b));
        REQUIRE(map.IsCrossPartition(plain0, plain0b));
        REQUIRE_FALSE(map.IsCrossPartition(anchor1, plain1));
        REQUIRE(map.IsCrossPartition(anchor1, anchor0));
    }

    SECTION("bookkeeping pinned together or apart changes nothing")
    {
        PinBookkeeping(map, anchor1, 0);
        PinBookkeeping(map, anchor0b, 3);
        MapPartitioningTestAccess::ShardScope scope(map, slot0);
        REQUIRE(map.IsCrossPartition(anchor0, anchor1));
        REQUIRE_FALSE(map.IsCrossPartition(anchor0, anchor0b));
    }
}

// ---------------------------------------------------------------------------------------------
// fast paths: single-shard maps, kill-switch

TEST_CASE("Partition safety: on a single-shard map nothing is ever cross-partition or unsafe", "[partition][safety]")
{
    // "1x1" is opted in with a one-partition layout; "" is not opted in at all
    for (char const* layout : { "1x1", "" })
    {
        CAPTURE(layout);
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 2, layout);
        Map& map = fixture.GetMap();
        REQUIRE(fixture.GetShardCount() == 1);

        // as far apart as the world allows
        TestWorldObject* a = fixture.AddObject(-8000.0f, -8000.0f, true);
        TestWorldObject* b = fixture.AddObject(8000.0f, 8000.0f, true);
        TestWorldObject* loose = fixture.CreateObject(0.0f, 0.0f);

        auto requireAllSafe = [&]
        {
            REQUIRE_FALSE(map.IsCrossPartition(a, b));
            REQUIRE_FALSE(map.IsCrossPartition(b, a));
            REQUIRE_FALSE(map.IsCrossPartition(a, loose));
            REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(a));
            REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(b));
            REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(loose));
            // the fast path returns before any lookup: not even the pointers are looked at
            REQUIRE_FALSE(map.IsCrossPartition(a, nullptr));
            REQUIRE_FALSE(map.IsCrossPartition(nullptr, b));
            REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(nullptr));
        };

        requireAllSafe();

        {
            // the context itself is still reported, the predicates just do not care
            MapPartitioningTestAccess::ShardScope scope(map, 0);
            REQUIRE(map.CurrentFanOutShardForThisMap() == Optional<uint32>(0));
            requireAllSafe();
        }

        // a real tick never fans out and changes nothing
        fixture.Tick();
        REQUIRE(a->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
        REQUIRE(b->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
        REQUIRE(map.GetLastFanOutTickStats().Anchors == 0);
        requireAllSafe();
    }
}

TEST_CASE("Partition safety: without a fan-out scope the unsafe check never looks at its argument", "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    // "nothing fanning out on this thread - safe regardless of obj"
    REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(nullptr));
    // same object on both sides is answered before any lookup as well
    REQUIRE_FALSE(map.IsCrossPartition(nullptr, nullptr));

    // and so does the latched kill-switch, even for a worker
    MapPartitioningTestAccess::SetTickForceDisabled(map, true);
    {
        MapPartitioningTestAccess::ShardScope scope(map, 2);
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(nullptr));
        TestWorldObject* loose = fixture.CreateObject(fixture.ShardCenter(0));
        REQUIRE_FALSE(map.IsCrossPartition(loose, nullptr));
    }
    MapPartitioningTestAccess::SetTickForceDisabled(map, false);
}

TEST_CASE("Partition safety: predicates read the kill-switch latched by Map::Update and not the live switch", "[partition][safety]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 3;
    PartitionTestMap fixture(mapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* inShard0 = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* inShard1 = fixture.AddObject(fixture.ShardCenter(1));

    // evaluated against a fresh live ownership over the two objects; ended before every tick
    struct Seen
    {
        bool Unsafe01 = false;  // slot of inShard0 looking at inShard1
        bool Unsafe00 = false;  // slot of inShard0 looking at inShard0
        bool Unsafe10 = false;  // slot of inShard1 looking at inShard0
        bool Unsafe11 = false;
        bool Cross = false;     // IsCrossPartition(inShard0, inShard1) from the slot of inShard0
    };
    auto evaluate = [&]
    {
        LivePlan plan(map, { inShard0, inShard1 });
        uint32 const slot0 = *plan.SlotOf(inShard0);
        uint32 const slot1 = *plan.SlotOf(inShard1);
        Seen seen;
        {
            MapPartitioningTestAccess::ShardScope scope(map, slot0);
            seen.Unsafe01 = map.IsUnsafeForCurrentThreadToTouch(inShard1);
            seen.Unsafe00 = map.IsUnsafeForCurrentThreadToTouch(inShard0);
            seen.Cross = map.IsCrossPartition(inShard0, inShard1);
        }
        {
            MapPartitioningTestAccess::ShardScope scope(map, slot1);
            seen.Unsafe10 = map.IsUnsafeForCurrentThreadToTouch(inShard0);
            seen.Unsafe11 = map.IsUnsafeForCurrentThreadToTouch(inShard1);
        }
        return seen;
    };

    fixture.Tick();
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    {
        Seen seen = evaluate();
        REQUIRE(seen.Unsafe01);
        REQUIRE_FALSE(seen.Unsafe00);
        REQUIRE(seen.Cross);
    }

    // pressing the switch between two ticks changes nothing until the next Map::Update
    sMapPartitionMgr->SetForceDisabled(mapId, true);
    REQUIRE(sMapPartitionMgr->IsForceDisabled(mapId));
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    {
        Seen seen = evaluate();
        REQUIRE(seen.Unsafe01);
        REQUIRE(seen.Unsafe10);
        REQUIRE(seen.Cross);
    }

    // latched: every guard is inert
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    {
        Seen seen = evaluate();
        REQUIRE_FALSE(seen.Unsafe01);
        REQUIRE_FALSE(seen.Unsafe10);
        REQUIRE_FALSE(seen.Cross);
    }

    // releasing the switch is latched the same way
    sMapPartitionMgr->SetForceDisabled(mapId, false);
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE_FALSE(evaluate().Unsafe01);

    fixture.Tick();
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    {
        Seen seen = evaluate();
        REQUIRE(seen.Unsafe01);
        REQUIRE(seen.Unsafe10);
        REQUIRE(seen.Cross);
        REQUIRE_FALSE(seen.Unsafe11);
    }
}

// ---------------------------------------------------------------------------------------------
// real fan-out ticks

TEST_CASE("Partition safety: real slot tasks see their own component as safe and other slots and unowned grids as unsafe", "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    FanOutScene const scene = BuildFanOutScene(fixture);

    Rendezvous rendezvous(4);
    std::array<View, 4> anchorViews;
    std::array<View, 4> siblingViews;
    for (uint32 shard = 0; shard < 4; ++shard)
    {
        scene.Anchors[shard]->SetUpdateHook([&, shard](TestWorldObject& self, uint32 /*diff*/)
        {
            // all four slot tasks are inside Update() at the same time while the predicates are evaluated
            rendezvous.ArriveAndWait();
            Capture(anchorViews[shard], *self.GetMap(), &self, scene);
        });
        scene.Siblings[shard]->SetUpdateHook([&, shard](TestWorldObject& self, uint32 /*diff*/)
        {
            Capture(siblingViews[shard], *self.GetMap(), &self, scene);
        });
    }

    fixture.Tick();

    REQUIRE_FALSE(rendezvous.TimedOut.load());
    REQUIRE(rendezvous.Arrived.load() == 4);
    REQUIRE(map.GetLastFanOutTickStats().Components == 4);
    REQUIRE(map.GetLastFanOutTickStats().SlotsUsed == 4);
    REQUIRE(map.GetLastFanOutTickStats().ForeignCellAccesses == 0);

    std::set<std::thread::id> workerThreads;
    std::set<int32> slots;
    for (uint32 shard = 0; shard < 4; ++shard)
    {
        CAPTURE(shard);
        REQUIRE(scene.Anchors[shard]->GetUpdateCount() == 1);
        REQUIRE(scene.Siblings[shard]->GetUpdateCount() == 1);
        REQUIRE(scene.Anchors[shard]->GetLastFanOutShard() >= 0);
        REQUIRE(scene.Siblings[shard]->GetLastFanOutShard() == scene.Anchors[shard]->GetLastFanOutShard());
        workerThreads.insert(scene.Anchors[shard]->GetLastUpdateThread());
        slots.insert(scene.Anchors[shard]->GetLastFanOutShard());
    }
    // the rendezvous proves four concurrent tasks; one of them may be the main thread helping in Wait
    REQUIRE(workerThreads.size() == 4);
    REQUIRE(slots.size() == 4);
    for (TestWorldObject* unowned : scene.Unowned)
        REQUIRE(unowned->GetUpdateCount() == 0);

    for (uint32 shard = 0; shard < 4; ++shard)
    {
        for (View const* view : { &anchorViews[shard], &siblingViews[shard] })
        {
            INFO("caller: slot of the shard " << shard << " anchor" << (view == &anchorViews[shard] ? " (anchor hook)" : " (sibling hook)"));
            REQUIRE(view->Filled);
            CHECK(view->Context == scene.Anchors[shard]->GetLastFanOutShard());
            CHECK(view->AnyFanOut);
            CHECK(view->Thread == scene.Anchors[shard]->GetLastUpdateThread());

            // itself: safe, whether it is an anchor or a plain object visited by the slot (MP-030)
            CHECK_FALSE(view->UnsafeSelf);
            CHECK_FALSE(view->CrossSelf);

            for (uint32 target = 0; target < 4; ++target)
            {
                CAPTURE(target);
                CHECK(view->UnsafeAnchor[target] == (target != shard));
                CHECK(view->UnsafeSibling[target] == (target != shard));
                CHECK(view->CrossAnchor[target] == (target != shard));
                CHECK(view->CrossSibling[target] == (target != shard));
            }

            // unowned grids: unsafe for every slot, also for the slots of the layout shards they stand in
            CHECK(view->UnsafeUnowned[0]);
            CHECK(view->UnsafeUnowned[1]);
            CHECK(view->CrossUnowned[0]);
            CHECK(view->CrossUnowned[1]);

            // an object that is not in the world is judged by the grid of its position (owned by the shard 3 anchor)
            CHECK(view->UnsafeNotInWorld == (shard != 3));
        }
    }
}

TEST_CASE("Partition safety: the serial phases of a fan-out tick never see anything as unsafe", "[partition][safety]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 6;
    PartitionTestMap fixture(mapId, "2x2", 0);
    Map& map = fixture.GetMap();
    FanOutScene const scene = BuildFanOutScene(fixture);

    View serialTickView;
    View farCallbackView;
    std::atomic<int32> enqueuedFromSlot{ NotRecorded };

    // barrier: a worker defers work exactly like the production guards do
    scene.Anchors[0]->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        enqueuedFromSlot = ContextShard(*self.GetMap());
        self.GetMap()->AddFarSpellCallback([&](Map* callbackMap)
        {
            Capture(farCallbackView, *callbackMap, scene.Anchors[0], scene);
        });
    });

    fixture.Tick();

    REQUIRE(enqueuedFromSlot.load() >= 0);
    REQUIRE(map.GetLastFanOutTickStats().DeferredFromWorkers >= 1);

    {
        // a deferred replay must find its targets safe, or it would defer itself forever
        INFO("caller: far-spell callback replay in DelayedUpdate");
        RequireEverythingSafe(farCallbackView);
        CHECK(farCallbackView.Thread == fixture.GetMainThread());
    }

    {
        // between two ticks (packet handlers, managers): same thing
        INFO("caller: main thread after the tick");
        REQUIRE_FALSE(MapPartitioningTestAccess::IsFanOutOwnershipLive(map));
        View afterTick;
        Capture(afterTick, map, scene.Anchors[0], scene);
        RequireEverythingSafe(afterTick);
    }

    {
        // a serial (kill-switch) tick: hooks run on the calling thread without a context
        INFO("caller: update hook of a serial tick");
        scene.Anchors[0]->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/) { Capture(serialTickView, *self.GetMap(), &self, scene); });
        sMapPartitionMgr->SetForceDisabled(mapId, true);
        fixture.Tick();
        sMapPartitionMgr->SetForceDisabled(mapId, false);
        RequireEverythingSafe(serialTickView);
        CHECK(serialTickView.Thread == fixture.GetMainThread());
    }
}

TEST_CASE("Partition safety: a kill-switch pressed in the middle of a fan-out does not disarm that tick", "[partition][safety]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 4;
    PartitionTestMap fixture(mapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* anchor1 = fixture.AddObject(fixture.ShardCenter(1), true);

    struct Seen
    {
        std::atomic<int32> Context{ NotRecorded };
        std::atomic<int32> Unsafe{ NotRecorded };
        std::atomic<int32> Cross{ NotRecorded };
        std::atomic<int32> LiveSwitch{ NotRecorded };
    };

    // [tick][anchor]
    std::array<std::array<Seen, 2>, 2> seen;
    std::atomic<uint32> tick{ 0 };
    std::atomic<bool> pressed{ false };
    Rendezvous rendezvous(2);

    auto record = [&](Seen& slot, TestWorldObject& self, TestWorldObject* other)
    {
        Map* selfMap = self.GetMap();
        slot.LiveSwitch = sMapPartitionMgr->IsForceDisabled(mapId) ? 1 : 0;
        slot.Context = ContextShard(*selfMap);
        slot.Unsafe = selfMap->IsUnsafeForCurrentThreadToTouch(other) ? 1 : 0;
        slot.Cross = selfMap->IsCrossPartition(&self, other) ? 1 : 0;
    };

    anchor0->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        uint32 const currentTick = tick.load();
        if (currentTick == 0)
        {
            // both slot tasks are running; now somebody presses the emergency switch
            rendezvous.ArriveAndWait();
            sMapPartitionMgr->SetForceDisabled(mapId, true);
            pressed = true;
        }
        record(seen[currentTick][0], self, anchor1);
    });
    anchor1->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        uint32 const currentTick = tick.load();
        if (currentTick == 0)
        {
            rendezvous.ArriveAndWait();
            // evaluate only after the switch was pressed by the other slot
            rendezvous.WaitUntil([&] { return pressed.load(); });
        }
        record(seen[currentTick][1], self, anchor0);
    });

    fixture.Tick();

    REQUIRE_FALSE(rendezvous.TimedOut.load());
    REQUIRE(pressed.load());
    for (uint32 i = 0; i < 2; ++i)
    {
        CAPTURE(i);
        // the switch was already on when the guards were evaluated ...
        REQUIRE(seen[0][i].LiveSwitch.load() == 1);
        REQUIRE(seen[0][i].Context.load() >= 0);
        // ... and both slots still saw each other's objects as off limits
        CHECK(seen[0][i].Unsafe.load() == 1);
        CHECK(seen[0][i].Cross.load() == 1);
    }
    REQUIRE(seen[0][0].Context.load() != seen[0][1].Context.load());

    REQUIRE(sMapPartitionMgr->IsForceDisabled(mapId));
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));

    // it takes effect with the next tick: no fan-out, guards inert
    tick = 1;
    fixture.Tick();
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    for (uint32 i = 0; i < 2; ++i)
    {
        CAPTURE(i);
        CHECK(seen[1][i].Context.load() == NoContext);
        CHECK(seen[1][i].Unsafe.load() == 0);
        CHECK(seen[1][i].Cross.load() == 0);
    }
    REQUIRE(anchor0->GetLastUpdateThread() == fixture.GetMainThread());
    REQUIRE(anchor1->GetLastUpdateThread() == fixture.GetMainThread());
    REQUIRE_FALSE(map.IsCrossPartition(anchor0, anchor1));
}

TEST_CASE("Partition safety: worker verdicts stay consistent over many fan-out ticks", "[partition][safety]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 5;
    // 3x3: 9 slots, so each of the 6 components gets a slot of its own (with fewer slots than components two
    // components share a slot and are then legitimately safe for each other)
    PartitionTestMap fixture(mapId, "3x3", 0);
    Map& map = fixture.GetMap();
    REQUIRE(fixture.GetShardCount() >= 6);
    uint32 const ticks = 200 * StressScale();
    constexpr uint32 AnchorsPerGroup = 3;

    struct Target
    {
        TestWorldObject* Obj;
        // component: 0..3 for three anchors around one grid each, 4 and 5 for two lone anchors
        uint32 Group;
    };

    // group centres 20 grids apart: far beyond the 3-grid component gap whatever the footprint rounding
    std::array<std::pair<uint32, uint32>, 6> const groupGrids = { { { 10, 10 }, { 30, 10 }, { 50, 10 }, { 10, 30 }, { 30, 30 }, { 50, 30 } } };
    std::vector<Target> targets;
    for (uint32 group = 0; group < 4; ++group)
    {
        Position const center = PartitionTestMap::GridCenter(groupGrids[group].first, groupGrids[group].second);
        for (uint32 i = 0; i < AnchorsPerGroup; ++i)
            targets.push_back({ fixture.AddObject(Offset(center, 150.0f * float(i), -150.0f * float(i)), true), group });
    }

    for (uint32 group = 4; group < 6; ++group)
        targets.push_back({ fixture.AddObject(PartitionTestMap::GridCenter(groupGrids[group].first, groupGrids[group].second), true), group });

    // written by the main thread between ticks only
    std::atomic<bool> fanOutExpected{ true };
    std::atomic<uint64> evaluations{ 0 };
    std::atomic<uint64> wrongUnsafe{ 0 };
    std::atomic<uint64> wrongCross{ 0 };
    std::atomic<uint64> wrongContext{ 0 };
    // per group, the slot seen this tick (-1 unseen); a group must never be split over two slots
    std::array<std::atomic<int32>, 6> groupSlot;
    std::atomic<uint64> splitGroups{ 0 };

    for (Target const& own : targets)
    {
        own.Obj->SetUpdateHook([&, own](TestWorldObject& self, uint32 /*diff*/)
        {
            Map const* selfMap = self.GetMap();
            bool const fanOut = fanOutExpected.load();
            int32 const context = ContextShard(*selfMap);
            if ((fanOut ? context < 0 : context != NoContext) || Map::IsAnyFanOutInProgressOnThisThread() != fanOut)
                ++wrongContext;

            if (fanOut)
            {
                int32 expected = -1;
                if (!groupSlot[own.Group].compare_exchange_strong(expected, context) && expected != context)
                    ++splitGroups;
            }

            for (Target const& target : targets)
            {
                bool const expectedUnsafe = fanOut && target.Group != own.Group;
                bool const expectedCross = expectedUnsafe;
                if (selfMap->IsUnsafeForCurrentThreadToTouch(target.Obj) != expectedUnsafe)
                    ++wrongUnsafe;
                if (selfMap->IsCrossPartition(&self, target.Obj) != expectedCross)
                    ++wrongCross;
                ++evaluations;
            }
        });
    }

    uint32 fanOutTicks = 0;
    for (uint32 i = 0; i < ticks; ++i)
    {
        // every fifth tick runs with the kill-switch on
        bool const killSwitch = i % 5 == 4;
        sMapPartitionMgr->SetForceDisabled(mapId, killSwitch);
        fanOutExpected = !killSwitch;
        for (std::atomic<int32>& slot : groupSlot)
            slot = -1;
        fixture.Tick();
        if (!killSwitch)
        {
            ++fanOutTicks;
            if (map.GetLastFanOutTickStats().Components != 6 || map.GetLastFanOutTickStats().ForeignCellAccesses != 0)
                ++wrongContext;
        }

        // nothing leaks onto the calling thread
        if (Map::IsAnyFanOutInProgressOnThisThread() || map.IsUnsafeForCurrentThreadToTouch(targets[0].Obj))
            ++wrongContext;
    }

    REQUIRE(fanOutTicks == ticks - ticks / 5);
    REQUIRE(evaluations.load() == uint64(ticks) * targets.size() * targets.size());
    REQUIRE(wrongContext.load() == 0);
    REQUIRE(splitGroups.load() == 0);
    REQUIRE(wrongUnsafe.load() == 0);
    REQUIRE(wrongCross.load() == 0);
    for (Target const& target : targets)
        REQUIRE(target.Obj->GetMaxConcurrentUpdates() == 1);
}

// ---------------------------------------------------------------------------------------------
// F25 / F31 / F41 / F68 (old design: bookkeeping shard and grid shard disagree). Fixed by grid ownership (MP-030).

TEST_CASE("Partition safety: pinned object scenario has the inputs the MP/F cases rely on", "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    PinnedScene scene(fixture);

    // stands in shard 0's grid, bookkeeping says shard 1
    REQUIRE(fixture.ShardAt(*scene.Pinned) == 0);
    REQUIRE(map.GetPartitionIndexForObject(scene.Pinned) == 0);
    REQUIRE(map.ShardOf(scene.Pinned) == 1);
    REQUIRE(map.GetGameObject(scene.Pinned->GetGUID()) == scene.Pinned);
    REQUIRE(PartitionTestMap::GridAt(*scene.Pinned) == PartitionTestMap::GridAt(*scene.AnchorInGridShard));

    LivePlan plan(map, scene.Anchors());
    REQUIRE(plan.SlotOf(scene.AnchorInGridShard).has_value());
    REQUIRE(plan.SlotOf(scene.AnchorInPinnedToShard).has_value());
    REQUIRE(plan.SlotOf(scene.AnchorInGridShard) != plan.SlotOf(scene.AnchorInPinnedToShard));

    // a slot that owns neither is told "unsafe"
    uint32 uninvolved = 0;
    while (uninvolved == *plan.SlotOf(scene.AnchorInGridShard) || uninvolved == *plan.SlotOf(scene.AnchorInPinnedToShard))
        ++uninvolved;
    MapPartitioningTestAccess::ShardScope scope(map, uninvolved);
    REQUIRE(map.IsUnsafeForCurrentThreadToTouch(scene.Pinned));
}

TEST_CASE("MP/F25 IsUnsafeForCurrentThreadToTouch must report a pinned object as unsafe to the worker of the pinned-to shard",
    "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    PinnedScene scene(fixture);
    LivePlan plan(map, scene.Anchors());

    MapPartitioningTestAccess::ShardScope scope(map, *plan.SlotOf(scene.AnchorInPinnedToShard));
    CHECK(map.IsUnsafeForCurrentThreadToTouch(scene.Pinned));
}

TEST_CASE("MP/F31 IsUnsafeForCurrentThreadToTouch must report a pinned object as safe to the worker of its grid shard",
    "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    PinnedScene scene(fixture);
    LivePlan plan(map, scene.Anchors());

    MapPartitioningTestAccess::ShardScope scope(map, *plan.SlotOf(scene.AnchorInGridShard));
    CHECK_FALSE(map.IsUnsafeForCurrentThreadToTouch(scene.Pinned));
    CHECK_FALSE(map.IsCrossPartition(scene.NeighbourInGridShard, scene.Pinned));
}

TEST_CASE("MP/F68 IsUnsafeForCurrentThreadToTouch must not be weaker than IsCrossPartition for an unclassified object",
    "[partition][safety]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    PinnedScene scene(fixture);
    LivePlan plan(map, scene.Anchors());

    MapPartitioningTestAccess::ShardScope scope(map, *plan.SlotOf(scene.AnchorInPinnedToShard));
    // the anchor is this slot's own object (asserted so that a failure can only come from the last line)
    REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(scene.AnchorInPinnedToShard));
    bool const crossWithOwnAnchor = map.IsCrossPartition(scene.AnchorInPinnedToShard, scene.Pinned);
    REQUIRE(crossWithOwnAnchor);
    CHECK(map.IsUnsafeForCurrentThreadToTouch(scene.Pinned) == crossWithOwnAnchor);
}

TEST_CASE("Partition safety: a pinned plain object is still updated by the slot of the anchor next to it", "[partition][safety]")
{
    // preconditions of the two MP/F41 cases below, asserted on their own
    PinnedTickResult const result = RunPinnedObjectTick();

    REQUIRE_FALSE(result.RendezvousTimedOut);
    REQUIRE(result.WorkersDistinct);
    REQUIRE(result.PinnedUpdateCount == 1);
    REQUIRE(result.GridAnchorContext >= 0);
    REQUIRE(result.PinnedToAnchorContext >= 0);
    REQUIRE(result.GridAnchorContext != result.PinnedToAnchorContext);
    REQUIRE(result.PinnedUpdateContext == result.GridAnchorContext);
    REQUIRE(result.PinnedUpdatedOnGridAnchorThread);
    // the pin survives the tick untouched
    REQUIRE(result.BookkeepingDuringTick == 1);
    REQUIRE(result.UnsafeOnOwnThread != NotRecorded);
    REQUIRE(result.UnsafeFromPinnedToWorker != NotRecorded);
}

TEST_CASE("MP/F41 a pinned object must be safe to touch from inside its own Update during a real fan-out", "[partition][safety]")
{
    PinnedTickResult const result = RunPinnedObjectTick();
    CHECK(result.UnsafeOnOwnThread == 0);
}

TEST_CASE("MP/F41 a pinned object must be unsafe for the concurrently running worker of the pinned-to shard", "[partition][safety]")
{
    PinnedTickResult const result = RunPinnedObjectTick();
    CHECK(result.UnsafeFromPinnedToWorker == 1);
}
