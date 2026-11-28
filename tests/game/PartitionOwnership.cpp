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

// Round 10 fan-out ownership (MP-030, MP-045, MP-066, MP-076): Map::BuildFanOutPlan components,
// slot packing, per-tick grid ownership, and the IsUnsafeForCurrentThreadToTouch /
// IsCurrentWorkerAllowedToRead / WouldDeferAddToMapAt verdicts derived from it.

#include "tc_catch2.h"

#include "PartitionTestFixture.h"
#include <algorithm>
#include <atomic>
#include <set>
#include <vector>

namespace
{
    using Access = MapPartitioningTestAccess;

    constexpr uint32 GridRow = 20; // a row of grids well inside the map, away from every world edge

    uint32 SlotOf(std::vector<std::vector<WorldObject*>> const& plan, WorldObject const* obj)
    {
        for (uint32 slot = 0; slot < plan.size(); ++slot)
            if (std::find(plan[slot].begin(), plan[slot].end(), obj) != plan[slot].end())
                return slot;
        return uint32(plan.size());
    }

    std::vector<GridCoord> OwnedGrids(Map const& map, uint32 slot)
    {
        std::vector<GridCoord> grids;
        for (uint32 x = 0; x < MAX_NUMBER_OF_GRIDS; ++x)
            for (uint32 y = 0; y < MAX_NUMBER_OF_GRIDS; ++y)
                if (Optional<uint32> owner = map.GetFanOutGridOwner(x, y); owner && *owner == slot)
                    grids.emplace_back(x, y);
        return grids;
    }

    // Chebyshev distance in grid indices between the closest grids of two sets (1 = adjacent).
    uint32 MinGridDistance(std::vector<GridCoord> const& a, std::vector<GridCoord> const& b)
    {
        uint32 best = MAX_NUMBER_OF_GRIDS;
        for (GridCoord const& l : a)
        {
            for (GridCoord const& r : b)
            {
                uint32 dx = l.x_coord > r.x_coord ? l.x_coord - r.x_coord : r.x_coord - l.x_coord;
                uint32 dy = l.y_coord > r.y_coord ? l.y_coord - r.y_coord : r.y_coord - l.y_coord;
                best = std::min(best, std::max(dx, dy));
            }
        }
        return best;
    }

    bool IsOwnedBy(Map const& map, WorldObject const* obj, uint32 slot)
    {
        GridCoord grid = PartitionTestMap::GridAt(obj->GetPositionX(), obj->GetPositionY());
        return map.GetFanOutGridOwner(grid.x_coord, grid.y_coord) == Optional<uint32>(slot);
    }

    // Hook for any object updated during a fan-out tick: the grid holding it must be owned by the
    // slot updating it, and the object itself must be safe for that slot.
    void RecordOwnershipOfSelf(TestWorldObject& self, std::atomic<uint32>& violations, std::atomic<uint32>& fanOutUpdates)
    {
        Map* map = self.GetMap();
        Optional<uint32> slot = map->CurrentFanOutShardForThisMap();
        if (!slot)
            return;

        ++fanOutUpdates;
        GridCoord grid = PartitionTestMap::GridAt(self.GetPositionX(), self.GetPositionY());
        if (map->GetFanOutGridOwner(grid.x_coord, grid.y_coord) != slot)
            ++violations;
        if (map->IsUnsafeForCurrentThreadToTouch(&self))
            ++violations;
    }
}

TEST_CASE("Fan-out ownership: two anchors on opposite sides of a partition line share one slot and own every grid they visit", "[partition][ownership]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    // x = 0 is the 2x2 layout's vertical partition line; the anchors are 80 yards apart across it
    float const y = PartitionTestMap::GridCenter(0, GridRow).GetPositionY();
    TestWorldObject* west = fixture.AddObject(-40.0f, y, true);
    TestWorldObject* east = fixture.AddObject(40.0f, y, true);
    REQUIRE(fixture.ShardAt(west->GetPosition()) != fixture.ShardAt(east->GetPosition()));
    REQUIRE(PartitionTestMap::GridAt(west->GetPosition()).x_coord + 1 == PartitionTestMap::GridAt(east->GetPosition()).x_coord);

    // plan level: one component, one slot, and every grid of both footprints owned by it
    {
        std::vector<std::vector<WorldObject*>> plan = Access::BuildFanOutPlan(map, std::vector<WorldObject*>{ west, east });
        uint32 slot = SlotOf(plan, west);
        REQUIRE(slot < plan.size());
        REQUIRE(SlotOf(plan, east) == slot);
        REQUIRE(map.GetLastFanOutTickStats().Components == 1);
        REQUIRE(map.GetLastFanOutTickStats().SlotsUsed == 1);

        GridCoord westGrid = PartitionTestMap::GridAt(west->GetPosition());
        GridCoord eastGrid = PartitionTestMap::GridAt(east->GetPosition());
        for (uint32 x = westGrid.x_coord - 1; x <= eastGrid.x_coord + 1; ++x)
        {
            for (uint32 gy = GridRow - 1; gy <= GridRow + 1; ++gy)
            {
                CAPTURE(x, gy);
                REQUIRE(map.GetFanOutGridOwner(x, gy) == Optional<uint32>(slot));
            }
        }
        REQUIRE(Access::CountOwnedGrids(map, slot) == map.GetLastFanOutTickStats().OwnedGrids);
        Access::EndFanOutOwnership(map);
    }

    // tick level: a passive object in every cell of a 7x7 cell block around each anchor
    std::atomic<uint32> violations{ 0 };
    std::atomic<uint32> fanOutUpdates{ 0 };
    std::vector<TestWorldObject*> objects{ west, east };
    for (TestWorldObject* anchor : { west, east })
        for (int32 dx = -3; dx <= 3; ++dx)
            for (int32 dy = -3; dy <= 3; ++dy)
                if (dx || dy)
                    objects.push_back(fixture.AddObject(anchor->GetPositionX() + dx * SIZE_OF_GRID_CELL, y + dy * SIZE_OF_GRID_CELL, false));
    for (TestWorldObject* obj : objects)
        obj->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/) { RecordOwnershipOfSelf(self, violations, fanOutUpdates); });

    for (uint32 tick = 0; tick < 3; ++tick)
    {
        fixture.Tick();
        Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
        CAPTURE(tick);
        REQUIRE(stats.Anchors == 2);
        REQUIRE(stats.Components == 1);
        REQUIRE(stats.SlotsUsed == 1);
        REQUIRE(stats.ForeignCellAccesses == 0);
        REQUIRE(stats.SpilledAnchors == 0);
    }

    REQUIRE(violations.load() == 0);
    REQUIRE(fanOutUpdates.load() > 6);
    std::set<int32> slots;
    for (TestWorldObject* obj : objects)
        if (obj->GetUpdateCount())
            slots.insert(obj->GetLastFanOutShard());
    REQUIRE(slots.size() == 1);
    REQUIRE(*slots.begin() >= 0);
    REQUIRE(west->GetUpdateCount() == 3);
    REQUIRE(east->GetUpdateCount() == 3);
}

TEST_CASE("Fan-out ownership: anchors far apart get different slots with disjoint owned grids at least three unowned grids apart", "[partition][ownership]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    uint32 const baseGrid = 20;
    TestWorldObject* a = fixture.AddObject(PartitionTestMap::GridCenter(baseGrid, GridRow), true);

    for (uint32 distance = 1; distance <= 12; ++distance)
    {
        for (bool diagonal : { false, true })
        {
            CAPTURE(distance, diagonal);
            TestWorldObject* b = fixture.AddObject(PartitionTestMap::GridCenter(baseGrid + distance, diagonal ? GridRow + distance : GridRow), true);

            std::vector<std::vector<WorldObject*>> plan = Access::BuildFanOutPlan(map, std::vector<WorldObject*>{ a, b });
            uint32 slotA = SlotOf(plan, a);
            uint32 slotB = SlotOf(plan, b);
            REQUIRE(slotA < plan.size());
            REQUIRE(slotB < plan.size());
            REQUIRE(IsOwnedBy(map, a, slotA));
            REQUIRE(IsOwnedBy(map, b, slotB));

            if (distance <= 2)
                REQUIRE(slotA == slotB);
            if (distance >= 6)
                REQUIRE(slotA != slotB);

            if (slotA != slotB)
            {
                REQUIRE(map.GetLastFanOutTickStats().Components == 2);
                std::vector<GridCoord> gridsA = OwnedGrids(map, slotA);
                std::vector<GridCoord> gridsB = OwnedGrids(map, slotB);
                REQUIRE_FALSE(gridsA.empty());
                REQUIRE_FALSE(gridsB.empty());
                // disjoint (a grid has one owner by construction) and FANOUT_GAP_GRIDS = 3 unowned grids between them
                REQUIRE(MinGridDistance(gridsA, gridsB) >= 4);
            }
            else
                REQUIRE(map.GetLastFanOutTickStats().Components == 1);

            Access::EndFanOutOwnership(map);
            fixture.DestroyObject(b);
        }
    }
}

TEST_CASE("Fan-out ownership: many scattered anchors keep every pair of slots at least three unowned grids apart", "[partition][ownership]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId + 1, "4x4", 0);
    Map& map = fixture.GetMap();

    // a deterministic scatter: dense clumps plus singles at various spacings
    std::vector<WorldObject*> anchors;
    uint32 const gridsX[] = { 10, 11, 14, 18, 19, 25, 31, 32, 33, 40, 47, 52, 53, 54, 60 };
    for (uint32 i = 0; i < std::size(gridsX); ++i)
    {
        uint32 gy = 10 + (i * 7) % 40;
        anchors.push_back(fixture.AddObject(PartitionTestMap::GridCenter(gridsX[i], gy), true));
        anchors.push_back(fixture.AddObject(PartitionTestMap::GridCenter(gridsX[i], gy).GetPositionX() + 30.0f,
            PartitionTestMap::GridCenter(gridsX[i], gy).GetPositionY(), true));
    }

    std::vector<std::vector<WorldObject*>> plan = Access::BuildFanOutPlan(map, anchors);
    Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
    REQUIRE(stats.Anchors == anchors.size());
    REQUIRE(stats.SlotsUsed >= 2);
    REQUIRE(stats.SlotsUsed <= fixture.GetShardCount());

    size_t planned = 0;
    for (auto const& slot : plan)
        planned += slot.size();
    REQUIRE(planned == anchors.size());

    for (WorldObject* anchor : anchors)
        REQUIRE(IsOwnedBy(map, anchor, SlotOf(plan, anchor)));

    std::vector<std::vector<GridCoord>> owned;
    for (uint32 slot = 0; slot < plan.size(); ++slot)
        owned.push_back(OwnedGrids(map, slot));
    for (uint32 l = 0; l < plan.size(); ++l)
    {
        for (uint32 r = l + 1; r < plan.size(); ++r)
        {
            if (owned[l].empty() || owned[r].empty())
                continue;
            CAPTURE(l, r);
            REQUIRE(MinGridDistance(owned[l], owned[r]) >= 4);
        }
    }
    Access::EndFanOutOwnership(map);
}

TEST_CASE("Fan-out ownership: verdicts of IsUnsafeForCurrentThreadToTouch IsCurrentWorkerAllowedToRead and WouldDeferAddToMapAt", "[partition][ownership]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(PartitionTestMap::GridCenter(20, GridRow), true);
    TestWorldObject* b = fixture.AddObject(PartitionTestMap::GridCenter(26, GridRow), true);
    // inactive, not an anchor, inside a's footprint (grids 19..21) but outside its visit area
    TestWorldObject* ownedByA = fixture.AddObject(PartitionTestMap::GridCenter(21, GridRow), false);
    TestWorldObject* nearB = fixture.AddObject(b->GetPositionX() + 20.0f, b->GetPositionY(), false);
    // grid 23 is in the gap (grids 22 to 24) between the footprints: owned by nobody
    TestWorldObject* unowned = fixture.AddObject(PartitionTestMap::GridCenter(23, GridRow), false);
    std::vector<TestWorldObject*> all{ a, b, ownedByA, nearB, unowned };

    std::vector<std::vector<WorldObject*>> plan = Access::BuildFanOutPlan(map, std::vector<WorldObject*>{ a, b });
    uint32 slotA = SlotOf(plan, a);
    uint32 slotB = SlotOf(plan, b);
    REQUIRE(slotA != slotB);
    REQUIRE(IsOwnedBy(map, ownedByA, slotA));
    REQUIRE(IsOwnedBy(map, nearB, slotB));
    REQUIRE_FALSE(map.GetFanOutGridOwner(23, GridRow).has_value());

    // off a worker: everything is safe whatever the ownership
    for (TestWorldObject* obj : all)
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(obj));
    REQUIRE_FALSE(map.IsCrossPartition(a, b));
    REQUIRE_FALSE(map.WouldDeferAddToMapAt(unowned->GetPositionX(), unowned->GetPositionY()));
    REQUIRE(Access::IsCurrentWorkerAllowedToRead(map, 26, GridRow));

    {
        Access::ShardScope scope(map, slotA);
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(a));
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(ownedByA));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(b));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(nearB));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(unowned));
        REQUIRE_FALSE(map.IsCrossPartition(a, ownedByA));
        REQUIRE(map.IsCrossPartition(a, b));
        REQUIRE(map.IsCrossPartition(unowned, ownedByA));

        // reads: own and unowned grids yes, a running slot's grids no, a finished slot's grids yes
        REQUIRE(Access::IsCurrentWorkerAllowedToRead(map, 20, GridRow));
        REQUIRE(Access::IsCurrentWorkerAllowedToRead(map, 23, GridRow));
        REQUIRE_FALSE(Access::IsCurrentWorkerAllowedToRead(map, 26, GridRow));
        Access::SetFanOutSlotDone(map, slotB, true);
        REQUIRE(Access::IsCurrentWorkerAllowedToRead(map, 26, GridRow));
        // still not writable: a finished slot's objects stay unsafe for writes
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(b));
        Access::SetFanOutSlotDone(map, slotB, false);

        // AddToMap: synchronous next to a, deferred into the gap, b's grids or an unloaded grid
        REQUIRE_FALSE(map.WouldDeferAddToMapAt(a->GetPositionX() + 30.0f, a->GetPositionY()));
        REQUIRE(map.WouldDeferAddToMapAt(unowned->GetPositionX(), unowned->GetPositionY()));
        REQUIRE(map.WouldDeferAddToMapAt(b->GetPositionX(), b->GetPositionY()));
        Position farAway = PartitionTestMap::GridCenter(50, 50);
        REQUIRE_FALSE(map.IsGridLoaded(farAway));
        REQUIRE(map.WouldDeferAddToMapAt(farAway.GetPositionX(), farAway.GetPositionY()));
        // ownedByA's grid is owned, but a create there notifies up to SIZE_OF_GRIDS around it, into unowned grid 22
        REQUIRE(map.WouldDeferAddToMapAt(ownedByA->GetPositionX(), ownedByA->GetPositionY()));

        // the latched kill switch turns every verdict off
        Access::SetTickForceDisabled(map, true);
        for (TestWorldObject* obj : all)
            REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(obj));
        Access::SetTickForceDisabled(map, false);
    }

    {
        Access::ShardScope scope(map, slotB);
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(a));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(ownedByA));
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(b));
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(nearB));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(unowned));
    }

    // after the parallel phase nothing is owned: a stray worker context sees everything unsafe
    Access::EndFanOutOwnership(map);
    {
        Access::ShardScope scope(map, slotA);
        for (TestWorldObject* obj : all)
            REQUIRE(map.IsUnsafeForCurrentThreadToTouch(obj));
    }
    for (TestWorldObject* obj : all)
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(obj));
}

TEST_CASE("Fan-out ownership: the registered cell decides and not the live position of a grid object", "[partition][ownership]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(PartitionTestMap::GridCenter(20, GridRow), true);
    TestWorldObject* b = fixture.AddObject(PartitionTestMap::GridCenter(26, GridRow), true);
    TestWorldObject* walker = fixture.AddObject(a->GetPositionX() + 20.0f, a->GetPositionY(), false);

    std::vector<std::vector<WorldObject*>> plan = Access::BuildFanOutPlan(map, std::vector<WorldObject*>{ a, b });
    uint32 slotA = SlotOf(plan, a);
    {
        Access::ShardScope scope(map, slotA);
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(walker));
        // the owning worker moved it (position only; the cell move is queued for the serial phase)
        Position target = b->GetPosition();
        walker->TeleportRaw(target.GetPositionX(), target.GetPositionY());
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(walker));
    }
    Access::EndFanOutOwnership(map);
    walker->TeleportRaw(a->GetPositionX() + 20.0f, a->GetPositionY());
}

TEST_CASE("Fan-out ownership: MP-030 non-anchor objects updated through cell visits are safe for their slot and see other slots as unsafe",
    "[partition][ownership]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(PartitionTestMap::GridCenter(20, GridRow), true);
    TestWorldObject* b = fixture.AddObject(PartitionTestMap::GridCenter(27, GridRow), true);
    TestWorldObject* passiveA = fixture.AddObject(a->GetPositionX() + 30.0f, a->GetPositionY() + 30.0f, false);
    TestWorldObject* passiveB = fixture.AddObject(b->GetPositionX() - 30.0f, b->GetPositionY() - 30.0f, false);
    TestWorldObject* unowned = fixture.AddObject(PartitionTestMap::GridCenter(40, 40), false);

    struct Verdicts
    {
        std::atomic<uint32> Runs{ 0 };
        std::atomic<uint32> Wrong{ 0 };
    };
    Verdicts va, vb;
    auto check = [&map](Verdicts& v, WorldObject* self, WorldObject* ownAnchor, WorldObject* otherAnchor, WorldObject* otherPassive, WorldObject* stray)
    {
        if (!map.CurrentFanOutShardForThisMap())
            return;
        ++v.Runs;
        if (map.IsUnsafeForCurrentThreadToTouch(self) || map.IsUnsafeForCurrentThreadToTouch(ownAnchor))
            ++v.Wrong;
        if (!map.IsUnsafeForCurrentThreadToTouch(otherAnchor) || !map.IsUnsafeForCurrentThreadToTouch(otherPassive))
            ++v.Wrong;
        if (!map.IsUnsafeForCurrentThreadToTouch(stray))
            ++v.Wrong;
        if (!map.IsCrossPartition(self, otherPassive) || map.IsCrossPartition(self, ownAnchor))
            ++v.Wrong;
    };
    passiveA->SetUpdateHook([&](TestWorldObject& self, uint32) { check(va, &self, a, b, passiveB, unowned); });
    passiveB->SetUpdateHook([&](TestWorldObject& self, uint32) { check(vb, &self, b, a, passiveA, unowned); });

    for (uint32 tick = 0; tick < 5; ++tick)
    {
        fixture.Tick();
        REQUIRE(map.GetLastFanOutTickStats().SlotsUsed == 2);
        REQUIRE(map.GetLastFanOutTickStats().ForeignCellAccesses == 0);
    }

    REQUIRE(va.Runs.load() == 5);
    REQUIRE(vb.Runs.load() == 5);
    REQUIRE(va.Wrong.load() == 0);
    REQUIRE(vb.Wrong.load() == 0);
    REQUIRE(passiveA->GetLastFanOutShard() == a->GetLastFanOutShard());
    REQUIRE(passiveB->GetLastFanOutShard() == b->GetLastFanOutShard());
    REQUIRE(a->GetLastFanOutShard() != b->GetLastFanOutShard());
    REQUIRE(unowned->GetUpdateCount() == 0);

    // and after the tick, on the main thread, nothing is unsafe
    for (WorldObject* obj : std::initializer_list<WorldObject*>{ a, b, passiveA, passiveB, unowned })
        REQUIRE_FALSE(map.IsUnsafeForCurrentThreadToTouch(obj));
}

TEST_CASE("Fan-out ownership: the epoch advances every fan-out tick and stale tags read as unowned", "[partition][ownership]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(PartitionTestMap::GridCenter(20, GridRow), true);
    REQUIRE(Access::GetFanOutEpoch(map) == 0);

    fixture.Tick();
    uint32 const first = Access::GetFanOutEpoch(map);
    REQUIRE(first == 1);
    fixture.Tick();
    REQUIRE(Access::GetFanOutEpoch(map) == first + 1);

    // a plan for an anchor elsewhere: a's old grid carries the previous epoch's tag and reads as unowned
    TestWorldObject* c = fixture.AddObject(PartitionTestMap::GridCenter(40, 40), true);
    std::vector<std::vector<WorldObject*>> plan = Access::BuildFanOutPlan(map, std::vector<WorldObject*>{ c });
    REQUIRE(Access::GetFanOutEpoch(map) == first + 2);
    REQUIRE_FALSE(map.GetFanOutGridOwner(20, GridRow).has_value());
    REQUIRE(IsOwnedBy(map, c, SlotOf(plan, c)));
    Access::EndFanOutOwnership(map);
    REQUIRE_FALSE(map.GetFanOutGridOwner(40, 40).has_value());
    REQUIRE(a->GetUpdateCount() == 2);
}
