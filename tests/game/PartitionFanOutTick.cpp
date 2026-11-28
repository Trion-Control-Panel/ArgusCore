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
#include "CellImpl.h"
#include "GridDefines.h"
#include "MapPartitioning.h"
#include "StringFormat.h"
#include "World.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <limits>
#include <map>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>

// End-to-end tests of the fan-out branch of Map::Update on a real partitioned Map (round 10
// ownership model): anchors -> components (BuildFanOutPlan) -> one PartitionWorkerPool task per
// used slot -> join -> DrainDeferredBuffers -> serial spill pass. The model in TickAndVerify()
// predicts, from positions alone, which objects must be updated and which of them must share a
// slot task, and compares it with what Map::Update really did.

namespace
{
    // ARGUS_TEST_STRESS=<n> multiplies the iteration counts of the [.stress] cases. Layouts used
    // with TickAndVerify() must not have more than 63 shards (marked-slot masks are 64 bits wide).
    uint32 StressFactor()
    {
        if (char const* value = std::getenv("ARGUS_TEST_STRESS"))
        {
            int parsed = std::atoi(value);
            if (parsed > 1)
                return uint32(std::min(parsed, 1000));
        }

        return 1;
    }

    // Upper bound for anything a hook waits for; a hook that hits it records a failure.
    constexpr std::chrono::seconds HookWaitLimit(10);

    // Mirrors of the private constants of Map.cpp the plan is built with (see Map::BuildFanOutPlan).
    constexpr uint32 FanOutReachCells = MAX_NUMBER_OF_CELLS + 1;
    // FANOUT_GAP_GRIDS = 3: owned rects are widened by gap / 2 = 1 grid on the low side and by
    // gap - gap / 2 = 2 on the high side; two rects share a component iff the widened rects overlap,
    // i.e. iff fewer than 3 unowned grids lie between them.
    constexpr uint32 FanOutGapLowGrids = 1;
    constexpr uint32 FanOutGapHighGrids = 2;

    uint32 SlotCount(PartitionTestMap const& fixture)
    {
        return std::min<uint32>(fixture.GetShardCount(), 254);
    }

    // Threads that can run slot tasks at the same time: the pool plus the waiting Map::Update thread.
    uint32 ConcurrentSlotCapacity()
    {
        return MapPartitionMgr::GetWorkerThreadBudget() + 1;
    }

    class Rng
    {
    public:
        explicit Rng(uint32 seed) : _generator(seed) { }

        uint32 Below(uint32 bound) { return uint32(_generator() % bound); }
        float Range(float low, float high) { return low + (high - low) * (float(_generator() % 100001) / 100000.0f); }

    private:
        std::mt19937 _generator;
    };

    float GridLowEdge(uint32 grid)
    {
        return (float(grid) - float(CENTER_GRID_ID)) * SIZE_OF_GRIDS;
    }

    uint32 CellIdOf(float x, float y)
    {
        CellCoord coord = Trinity::ComputeCellCoord(x, y);
        return coord.y_coord * TOTAL_NUMBER_OF_CELLS_PER_MAP + coord.x_coord;
    }

    uint32 CellIdOf(WorldObject const* obj)
    {
        return CellIdOf(obj->GetPositionX(), obj->GetPositionY());
    }

    Position Offset(Position const& pos, float dx, float dy)
    {
        return Position(pos.GetPositionX() + dx, pos.GetPositionY() + dy, 0.0f, 0.0f);
    }

    // Owner of the grid holding obj's position in the live ownership, as an int (-1 = unowned / not live).
    int32 OwnerOfGridAt(Map const& map, float x, float y)
    {
        GridCoord grid = PartitionTestMap::GridAt(x, y);
        Optional<uint32> owner = map.GetFanOutGridOwner(grid.x_coord, grid.y_coord);
        return owner ? int32(*owner) : -1;
    }

    int32 CurrentSlot(Map const& map)
    {
        Optional<uint32> slot = map.CurrentFanOutShardForThisMap();
        return slot ? int32(*slot) : TestWorldObject::NoFanOutShard;
    }

    // Independent prediction of Map::BuildFanOutPlan for active non-player anchors (one group each,
    // no pointer links): footprint = cell visit area widened by MAX_NUMBER_OF_CELLS + 1 cells, as
    // grids, plus the grid of the anchor's registered cell (Map::FanOutRegisteredCell; between ticks
    // that is the grid of its position); footprints with fewer than 3 grids between them share a component.
    struct FanOutPrediction
    {
        uint32 Components = 0;
        std::vector<uint32> AnchorComponent;            // per anchor
        std::unordered_map<uint32, uint32> CellComponent; // visited cell id -> component
        std::unordered_map<uint32, uint32> GridComponent; // owned grid (x * 64 + y) -> component
    };

    FanOutPrediction PredictFanOut(std::vector<Position> const& anchors, float range)
    {
        struct Rect
        {
            uint32 LowX, LowY, HighX, HighY;
        };

        std::vector<Rect> rects;
        std::vector<CellArea> areas;
        for (Position const& pos : anchors)
        {
            CellArea area = Cell::CalculateCellArea(pos.GetPositionX(), pos.GetPositionY(), range);
            areas.push_back(area);
            uint32 const lowX = area.low_bound.x_coord > FanOutReachCells ? area.low_bound.x_coord - FanOutReachCells : 0;
            uint32 const lowY = area.low_bound.y_coord > FanOutReachCells ? area.low_bound.y_coord - FanOutReachCells : 0;
            uint32 const highX = std::min<uint32>(area.high_bound.x_coord + FanOutReachCells, TOTAL_NUMBER_OF_CELLS_PER_MAP - 1);
            uint32 const highY = std::min<uint32>(area.high_bound.y_coord + FanOutReachCells, TOTAL_NUMBER_OF_CELLS_PER_MAP - 1);
            GridCoord const registered = PartitionTestMap::GridAt(pos.GetPositionX(), pos.GetPositionY());
            rects.push_back({ std::min<uint32>(lowX / MAX_NUMBER_OF_CELLS, registered.x_coord),
                std::min<uint32>(lowY / MAX_NUMBER_OF_CELLS, registered.y_coord),
                std::max<uint32>(highX / MAX_NUMBER_OF_CELLS, registered.x_coord), std::max<uint32>(highY / MAX_NUMBER_OF_CELLS, registered.y_coord) });
        }

        std::vector<uint32> parent(anchors.size());
        for (uint32 i = 0; i < parent.size(); ++i)
            parent[i] = i;
        std::function<uint32(uint32)> find = [&](uint32 i) { return parent[i] == i ? i : (parent[i] = find(parent[i])); };

        for (uint32 a = 0; a < rects.size(); ++a)
        {
            for (uint32 b = a + 1; b < rects.size(); ++b)
            {
                // [lo - 1, hi + 2] of a overlaps [lo - 1, hi + 2] of b
                uint32 const reach = FanOutGapLowGrids + FanOutGapHighGrids;
                bool const overlapX = rects[a].LowX <= rects[b].HighX + reach && rects[b].LowX <= rects[a].HighX + reach;
                bool const overlapY = rects[a].LowY <= rects[b].HighY + reach && rects[b].LowY <= rects[a].HighY + reach;
                if (overlapX && overlapY)
                {
                    uint32 const ra = find(a);
                    uint32 const rb = find(b);
                    if (ra != rb)
                        parent[std::max(ra, rb)] = std::min(ra, rb);
                }
            }
        }

        FanOutPrediction prediction;
        std::unordered_map<uint32, uint32> rootToComponent;
        for (uint32 i = 0; i < anchors.size(); ++i)
        {
            auto [itr, inserted] = rootToComponent.try_emplace(find(i), prediction.Components);
            if (inserted)
                ++prediction.Components;
            uint32 const component = itr->second;
            prediction.AnchorComponent.push_back(component);

            for (uint32 x = rects[i].LowX; x <= rects[i].HighX; ++x)
                for (uint32 y = rects[i].LowY; y <= rects[i].HighY; ++y)
                    prediction.GridComponent[x * MAX_NUMBER_OF_GRIDS + y] = component;

            for (uint32 x = areas[i].low_bound.x_coord; x <= areas[i].high_bound.x_coord; ++x)
                for (uint32 y = areas[i].low_bound.y_coord; y <= areas[i].high_bound.y_coord; ++y)
                    prediction.CellComponent[y * TOTAL_NUMBER_OF_CELLS_PER_MAP + x] = component;
        }

        return prediction;
    }

    // Coordinate system attached to the inner edge PartitionTestMap::PointNearBoundary measures
    // from: At(d, l) is d yards inside the shard (negative d: that far inside the neighbouring
    // shard) and l yards along the edge.
    struct EdgeFrame
    {
        EdgeFrame(PartitionTestMap const& fixture, uint32 shard)
        {
            Position nearPoint = fixture.PointNearBoundary(shard, 100.0f);
            Position farPoint = fixture.PointNearBoundary(shard, 200.0f);
            NormalX = std::round((farPoint.GetPositionX() - nearPoint.GetPositionX()) / 100.0f);
            NormalY = std::round((farPoint.GetPositionY() - nearPoint.GetPositionY()) / 100.0f);
            OriginX = nearPoint.GetPositionX() - NormalX * 100.0f;
            OriginY = nearPoint.GetPositionY() - NormalY * 100.0f;
        }

        Position At(float distance, float lateral) const
        {
            return Position(OriginX + NormalX * distance - NormalY * lateral, OriginY + NormalY * distance + NormalX * lateral, 0.0f, 0.0f);
        }

        float NormalX = 0.0f;
        float NormalY = 0.0f;
        float OriginX = 0.0f;
        float OriginY = 0.0f;
    };

    // Filled by the hook of an object that removes itself (Map::AddObjectToRemoveList) the next
    // time it is updated: the object is deleted by the same tick's DelayedUpdate, so what its
    // last Update() looked like has to be kept outside of it.
    struct RemovalRecord
    {
        std::atomic<uint32> Requests{ 0 };
        std::atomic<uint32> UpdateCount{ 0 };
        std::atomic<int32> FanOutShard{ TestWorldObject::NeverUpdated };
        std::atomic<std::thread::id> Thread{ std::thread::id() };
    };

    struct Tracked
    {
        TestWorldObject* Object = nullptr;
        ObjectGuid Guid;
        bool InWorld = false;
        uint32 Serial = 0;
        std::shared_ptr<RemovalRecord> Removal;     // set once the object is armed to remove itself
    };

    void ArmSelfRemoval(Tracked& tracked)
    {
        if (tracked.Removal)
            return;

        tracked.Removal = std::make_shared<RemovalRecord>();
        tracked.Object->SetUpdateHook([record = tracked.Removal](TestWorldObject& self, uint32 /*diff*/)
        {
            record->UpdateCount = self.GetUpdateCount();
            record->FanOutShard = CurrentSlot(*self.GetMap());
            record->Thread = std::this_thread::get_id();
            ++record->Requests;
            // buffered per slot on a slot task, inserted directly on a serial tick
            self.GetMap()->AddObjectToRemoveList(&self);
        });
    }

    enum class TickMode
    {
        FanOut,     // the tick must take the fan-out branch
        Serial      // the tick must take the classic single-threaded branch
    };

    struct TickTotals
    {
        uint64 SlotUpdates = 0;         // updates run inside a slot task
        uint64 SerialUpdates = 0;       // updates of a serial tick
        uint64 NotUpdated = 0;
        uint64 Components = 0;
        uint64 MultiSlotTicks = 0;      // fan-out ticks that used two slots or more
        uint64 MultiComponentTicks = 0; // fan-out ticks for which the model predicts two components or more
        uint64 CrossLineUpdates = 0;    // slot updates of objects standing in another layout partition than their component's first anchor
        uint64 RemovedInSlot = 0;
        uint64 RemovedSerially = 0;
    };

    class Problems
    {
    public:
        template <typename... Args>
        void Add(Trinity::FormatString<Args...> format, Args&&... args)
        {
            ++_count;
            if (_count <= 12)
                _text += Trinity::StringFormat(format, std::forward<Args>(args)...) + "\n";
        }

        std::string Describe() const
        {
            if (!_count)
                return std::string();

            return Trinity::StringFormat("{} problem(s):\n{}", _count, _text);
        }

    private:
        uint32 _count = 0;
        std::string _text;
    };

    // Runs one Map::Update + Map::DelayedUpdate and compares it with a prediction made from the
    // objects' positions:
    //  - every in-world active object ("anchor") visits its cell area (radius = visibility range);
    //    an object is updated exactly once if its cell lies in one of those areas, never otherwise;
    //  - on a fan-out tick everything of one predicted component is updated by one slot task
    //    (one slot index, one thread), different components get different slots while there are
    //    enough slots, nothing is left to the spill pass and no slot visits another slot's grid;
    //  - on a serial tick every update runs on the calling thread without a fan-out context and
    //    the ownership epoch does not move.
    // An object armed with ArmSelfRemoval() must be gone after the tick if and only if it was updated.
    // Returns an empty string if everything matched. Apart from that self-removal the objects must
    // not be deleted by the tick.
    std::string TickAndVerify(PartitionTestMap& fixture, std::vector<Tracked> const& objects, TickMode mode, TickTotals& totals, uint32 diff = 1)
    {
        Map& map = fixture.GetMap();
        uint32 const shardCount = fixture.GetShardCount();
        uint32 const slotCount = SlotCount(fixture);
        std::thread::id const mainThread = fixture.GetMainThread();
        Problems problems;

        if (mode == TickMode::FanOut && shardCount < 2)
            return "test setup: fan-out expected on a single-shard map";

        std::vector<Position> anchorPositions;
        std::vector<size_t> anchorObjects;      // index into objects
        std::vector<uint32> countsBefore;
        std::vector<uint32> cellsBefore;
        countsBefore.reserve(objects.size());
        cellsBefore.reserve(objects.size());

        for (size_t i = 0; i < objects.size(); ++i)
        {
            Tracked const& tracked = objects[i];
            TestWorldObject const* obj = tracked.Object;
            countsBefore.push_back(obj->GetUpdateCount());
            cellsBefore.push_back(CellIdOf(obj));
            if (obj->IsInWorld() != tracked.InWorld)
                problems.Add("test setup: object #{} IsInWorld() is {}", tracked.Serial, obj->IsInWorld());

            if (!tracked.InWorld)
                continue;

            float const x = obj->GetPositionX();
            float const y = obj->GetPositionY();
            if (!map.IsGridLoaded(x, y))
                problems.Add("test setup: the grid of object #{} is not loaded", tracked.Serial);

            if (map.ShardOf(obj) != fixture.ShardAt(x, y))
                problems.Add("object #{}: bookkeeping shard {} but its position is in shard {}", tracked.Serial, map.ShardOf(obj), fixture.ShardAt(x, y));

            if (obj->isActiveObject())
            {
                anchorPositions.emplace_back(x, y, 0.0f, 0.0f);
                anchorObjects.push_back(i);
            }
        }

        FanOutPrediction const prediction = PredictFanOut(anchorPositions, map.GetVisibilityRange());
        std::vector<uint32> componentFirstShard(prediction.Components, std::numeric_limits<uint32>::max());
        for (size_t i = 0; i < anchorPositions.size(); ++i)
            if (componentFirstShard[prediction.AnchorComponent[i]] == std::numeric_limits<uint32>::max())
                componentFirstShard[prediction.AnchorComponent[i]] = fixture.ShardAt(anchorPositions[i]);

        uint32 const epochBefore = MapPartitioningTestAccess::GetFanOutEpoch(map);

        fixture.Tick(diff);

        if (Map::IsAnyFanOutInProgressOnThisThread())
            problems.Add("the calling thread still has a fan-out context after Map::Update");
        if (MapPartitioningTestAccess::IsFanOutOwnershipLive(map))
            problems.Add("grid ownership is still live after Map::Update");

        uint32 const epochAfter = MapPartitioningTestAccess::GetFanOutEpoch(map);
        Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
        if (mode == TickMode::FanOut)
        {
            if (epochAfter == epochBefore)
                problems.Add("fan-out expected but the ownership epoch did not move");
            if (stats.Anchors != anchorPositions.size())
                problems.Add("stats: {} anchors, expected {}", stats.Anchors, anchorPositions.size());
            if (stats.Components != prediction.Components)
                problems.Add("stats: {} components, the model predicts {}", stats.Components, prediction.Components);
            if (stats.SlotsUsed != std::min(prediction.Components, slotCount))
                problems.Add("stats: {} slots used, expected {}", stats.SlotsUsed, std::min(prediction.Components, slotCount));
            if (stats.ForeignCellAccesses != 0)
                problems.Add("stats: {} foreign cell accesses", stats.ForeignCellAccesses);
            if (stats.SpilledAnchors != 0)
                problems.Add("stats: {} spilled anchors although nothing moved", stats.SpilledAnchors);
            if (stats.SuppressedGridLoads != 0)
                problems.Add("stats: {} suppressed grid loads", stats.SuppressedGridLoads);

            totals.Components += prediction.Components;
            if (prediction.Components >= 2)
                ++totals.MultiComponentTicks;
            if (stats.SlotsUsed >= 2)
                ++totals.MultiSlotTicks;
        }
        else if (epochAfter != epochBefore)
            problems.Add("serial tick expected but the ownership epoch moved from {} to {}", epochBefore, epochAfter);

        // Both branches skip an anchor that left the world before its turn (it removed itself in an
        // update driven by an earlier anchor), so only the cells of anchors that did not remove
        // themselves are certainly visited; the others are visited 0 or 1 times.
        std::unordered_set<uint32> certainCells;
        for (size_t a = 0; a < anchorObjects.size(); ++a)
        {
            Tracked const& anchor = objects[anchorObjects[a]];
            if (anchor.Removal && anchor.Removal->Requests.load() != 0)
                continue;

            CellArea area = Cell::CalculateCellArea(anchorPositions[a].GetPositionX(), anchorPositions[a].GetPositionY(), map.GetVisibilityRange());
            for (uint32 x = area.low_bound.x_coord; x <= area.high_bound.x_coord; ++x)
                for (uint32 y = area.low_bound.y_coord; y <= area.high_bound.y_coord; ++y)
                    certainCells.insert(y * TOTAL_NUMBER_OF_CELLS_PER_MAP + x);
        }

        auto isCertain = [&](uint32 cellId) { return certainCells.count(cellId) != 0; };

        std::vector<int32> componentSlot(prediction.Components, -1);
        std::map<int32, std::thread::id> slotThreads;
        for (size_t i = 0; i < objects.size(); ++i)
        {
            Tracked const& tracked = objects[i];
            TestWorldObject const* obj = tracked.Object;    // dangling if the object removed itself: only dereferenced when alive

            bool const removedItself = tracked.Removal && tracked.Removal->Requests.load() != 0;
            if (fixture.IsAlive(tracked.Guid) == removedItself)
            {
                problems.Add("object #{}: asked for its own removal {} time(s) but IsAlive() is {}", tracked.Serial,
                    tracked.Removal ? tracked.Removal->Requests.load() : 0, fixture.IsAlive(tracked.Guid));
                continue;
            }

            uint32 delta;
            int32 lastSlot;
            std::thread::id lastThread;
            if (removedItself)
            {
                if (tracked.Removal->Requests.load() != 1)
                    problems.Add("object #{} ran its self-removal hook {} times", tracked.Serial, tracked.Removal->Requests.load());

                delta = tracked.Removal->UpdateCount.load() - countsBefore[i];
                lastSlot = tracked.Removal->FanOutShard.load();
                lastThread = tracked.Removal->Thread.load();
                ++(lastSlot >= 0 ? totals.RemovedInSlot : totals.RemovedSerially);
            }
            else
            {
                delta = obj->GetUpdateCount() - countsBefore[i];
                lastSlot = obj->GetLastFanOutShard();
                lastThread = obj->GetLastUpdateThread();
                if (obj->GetMaxConcurrentUpdates() > 1)
                    problems.Add("object #{} was inside Update() on {} threads at once", tracked.Serial, obj->GetMaxConcurrentUpdates());

                if (tracked.Removal && delta != 0)
                    problems.Add("object #{} was updated {} time(s) without running its self-removal hook", tracked.Serial, delta);
            }

            if (!tracked.InWorld)
            {
                if (delta != 0)
                    problems.Add("object #{} is not in the world but was updated {} time(s)", tracked.Serial, delta);

                continue;
            }

            auto visited = prediction.CellComponent.find(cellsBefore[i]);
            if (visited == prediction.CellComponent.end())
            {
                ++totals.NotUpdated;
                if (delta != 0)
                    problems.Add("object #{} is outside every anchor's cell area but was updated {} time(s)", tracked.Serial, delta);
                continue;
            }

            if (delta != 1 && (delta > 1 || isCertain(cellsBefore[i])))
            {
                problems.Add("object #{} in a visited cell was updated {} time(s)", tracked.Serial, delta);
                continue;
            }

            if (delta == 0)
            {
                ++totals.NotUpdated;
                continue;
            }

            if (mode == TickMode::Serial)
            {
                ++totals.SerialUpdates;
                if (lastSlot != TestWorldObject::NoFanOutShard)
                    problems.Add("object #{}: serial update saw fan-out slot {}", tracked.Serial, lastSlot);
                if (lastThread != mainThread)
                    problems.Add("object #{}: serial update ran off the main thread", tracked.Serial);
                continue;
            }

            ++totals.SlotUpdates;
            uint32 const component = visited->second;
            if (lastSlot < 0 || uint32(lastSlot) >= slotCount)
            {
                problems.Add("object #{}: updated with slot {} on a fan-out tick ({} slots)", tracked.Serial, lastSlot, slotCount);
                continue;
            }

            if (!removedItself && fixture.ShardAt(obj->GetPositionX(), obj->GetPositionY()) != componentFirstShard[component])
                ++totals.CrossLineUpdates;

            if (componentSlot[component] < 0)
                componentSlot[component] = lastSlot;
            else if (componentSlot[component] != lastSlot)
                problems.Add("object #{}: component {} was updated by slots {} and {}", tracked.Serial, component, componentSlot[component], lastSlot);

            auto [threadItr, newSlot] = slotThreads.try_emplace(lastSlot, lastThread);
            if (!newSlot && threadItr->second != lastThread)
                problems.Add("object #{}: slot {}'s task ran on two different threads in one tick", tracked.Serial, lastSlot);
        }

        // different components must not share a slot while there are enough slots for all of them
        if (mode == TickMode::FanOut && prediction.Components <= slotCount)
        {
            std::set<int32> seen;
            for (int32 slot : componentSlot)
                if (slot >= 0 && !seen.insert(slot).second)
                    problems.Add("slot {} ran two components although {} slots were available for {} components", slot, slotCount, prediction.Components);
        }

        // Marked-cell bookkeeping left behind by the tick: a cell visited by slot S is marked in
        // slot S only (slot 0 on a serial tick), and nothing outside the anchors' areas is marked.
        auto markedSlots = [&map, shardCount](uint32 cellId)
        {
            uint64 mask = 0;
            for (uint32 slot = 0; slot <= shardCount && slot < 64; ++slot)
                if (slot < shardCount + (shardCount > 1 ? 1 : 0) && map.isCellMarkedInShard(slot, cellId))
                    mask |= uint64(1) << slot;

            return mask;
        };

        for (auto const& [cellId, component] : prediction.CellComponent)
        {
            int32 const slot = mode == TickMode::Serial ? 0 : componentSlot[component];
            if (!isCertain(cellId) && markedSlots(cellId) == 0)
                continue;
            if (slot >= 0 && markedSlots(cellId) != (uint64(1) << slot))
                problems.Add("visited cell {} (component {}, slot {}) has marked-slots mask {:#x}", cellId, component, slot, markedSlots(cellId));

            for (uint32 neighbour : { cellId - 1, cellId + 1, cellId - TOTAL_NUMBER_OF_CELLS_PER_MAP, cellId + TOTAL_NUMBER_OF_CELLS_PER_MAP })
                if (!prediction.CellComponent.count(neighbour) && markedSlots(neighbour) != 0)
                    problems.Add("cell {} is outside every anchor's cell area but is marked (slots mask {:#x})", neighbour, markedSlots(neighbour));
        }

        return problems.Describe();
    }

    // Interesting places of a layout: per shard its centre, points at different distances from an
    // inner edge, a point straddling that edge (its camp has objects on both sides of the
    // partition line) and a point near an inner corner.
    std::vector<Position> BuildHubs(PartitionTestMap const& fixture, Rng& rng)
    {
        MapPartitionLayout const* layout = MapPartitioningTestAccess::GetCachedLayout(const_cast<PartitionTestMap&>(fixture).GetMap());
        std::vector<Position> hubs;
        for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
        {
            Position center = fixture.ShardCenter(shard);
            hubs.emplace_back(center.GetPositionX() + rng.Range(-300.0f, 300.0f), center.GetPositionY() + rng.Range(-300.0f, 300.0f), 0.0f, 0.0f);

            EdgeFrame frame(fixture, shard);
            hubs.push_back(frame.At(rng.Range(-40.0f, 40.0f), rng.Range(-400.0f, 400.0f)));
            hubs.push_back(frame.At(rng.Range(5.0f, 120.0f), rng.Range(-400.0f, 400.0f)));
            hubs.push_back(frame.At(rng.Range(400.0f, 660.0f), rng.Range(-400.0f, 400.0f)));

            PartitionGridRange const& range = layout->GetRange(shard);
            float x = center.GetPositionX();
            float y = center.GetPositionY();
            if (range.MinGridX > 0)
                x = GridLowEdge(range.MinGridX) + rng.Range(5.0f, 650.0f);
            else if (range.MaxGridX + 1 < MAX_NUMBER_OF_GRIDS)
                x = GridLowEdge(range.MaxGridX + 1) - rng.Range(5.0f, 650.0f);

            if (range.MinGridY > 0)
                y = GridLowEdge(range.MinGridY) + rng.Range(5.0f, 650.0f);
            else if (range.MaxGridY + 1 < MAX_NUMBER_OF_GRIDS)
                y = GridLowEdge(range.MaxGridY + 1) - rng.Range(5.0f, 650.0f);

            hubs.emplace_back(x, y, 0.0f, 0.0f);
        }

        return hubs;
    }

    // A seeded population around a list of hubs plus seeded changes between ticks. The sequence
    // of operations depends only on the hubs and the seed, never on the map's configuration.
    //
    // selfRemovingAnchors = false keeps every object armed with ArmSelfRemoval() inactive (it is
    // not armed while active, and not activated once armed). An active object that removes itself
    // inside an update driven by another anchor makes the outcome of the tick depend on the order
    // of m_activeNonPlayers, i.e. on object addresses: Map::Update skips an active object that left
    // the world before its turn, so the cells only it covers are visited or not depending on
    // whether it came before or after that other anchor. Within one map both branches use the same
    // order, but two maps of a cross-configuration comparison allocate their objects differently.
    class SeededPopulation
    {
    public:
        SeededPopulation(PartitionTestMap& fixture, std::vector<Position> hubs, uint32 seed, bool selfRemovingAnchors = true)
            : _fixture(fixture), _hubs(std::move(hubs)), _rng(seed), _selfRemovingAnchors(selfRemovingAnchors) { }

        void Populate(uint32 repetitions)
        {
            for (uint32 repetition = 0; repetition < repetitions; ++repetition)
            {
                for (Position const& hub : _hubs)
                {
                    uint32 const actives = 1 + _rng.Below(2);
                    for (uint32 i = 0; i < actives; ++i)
                        Spawn(hub, 80.0f, true);

                    uint32 const passives = 4 + _rng.Below(3);
                    for (uint32 i = 0; i < passives; ++i)
                        Spawn(hub, 170.0f, false);
                }
            }

            // inactive and 1500 yards (towards the middle of the map) from their hub: hardly ever updated
            for (size_t i = 0; i < _hubs.size(); i += 5)
            {
                float const x = _hubs[i].GetPositionX();
                float const y = _hubs[i].GetPositionY();
                Spawn(Position(x + (x > 0.0f ? -1500.0f : 1500.0f), y + (y > 0.0f ? -1500.0f : 1500.0f), 0.0f, 0.0f), 50.0f, false);
            }
        }

        // Forgets the objects whose self-removal hook ran in the last tick (they are deleted).
        void PruneRemoved()
        {
            for (size_t i = 0; i < Objects.size();)
            {
                Tracked const& tracked = Objects[i];
                if (tracked.Removal && tracked.Removal->Requests.load() != 0)
                {
                    Record(tracked.Serial, tracked.Removal->UpdateCount.load());
                    ++Removed;
                    Objects[i] = Objects.back();
                    Objects.pop_back();
                }
                else
                    ++i;
            }
        }

        // A handful of changes of the kind that happen between two ticks.
        void Mutate()
        {
            PruneRemoved();

            uint32 const operations = 3 + _rng.Below(4);
            for (uint32 op = 0; op < operations; ++op)
            {
                uint32 const kind = _rng.Below(11);
                if (kind >= 9 || Objects.empty())
                {
                    Spawn(RandomHub(), 150.0f, _rng.Below(3) == 0);
                    continue;
                }

                size_t const index = _rng.Below(uint32(Objects.size()));
                Tracked& tracked = Objects[index];
                switch (kind)
                {
                    case 0:
                    case 1:
                    {
                        // relocate (or bring back) somewhere else: out of the grid, move, back in
                        if (tracked.InWorld)
                            _fixture.RemoveFromMap(tracked.Object);

                        Position target = Near(RandomHub(), 150.0f);
                        tracked.Object->TeleportRaw(target.GetPositionX(), target.GetPositionY());
                        _fixture.GetMap().LoadGrid(target.GetPositionX(), target.GetPositionY());
                        if (!_fixture.AddToMap(tracked.Object))
                            ++SetupFailures;

                        tracked.InWorld = true;
                        break;
                    }
                    case 2:
                        if (tracked.InWorld)
                        {
                            _fixture.RemoveFromMap(tracked.Object);
                            tracked.InWorld = false;
                        }
                        break;
                    case 3:
                    case 4:
                    case 5:
                        if (_selfRemovingAnchors || !tracked.Removal)
                            tracked.Object->setActive(!tracked.Object->isActiveObject());
                        break;
                    case 6:
                        Record(tracked.Serial, tracked.Object->GetUpdateCount());
                        _fixture.DestroyObject(tracked.Object);
                        Objects[index] = Objects.back();
                        Objects.pop_back();
                        break;
                    default:
                        // removes itself from inside its next Update(), on whichever thread runs it
                        if (_selfRemovingAnchors || !tracked.Object->isActiveObject())
                            ArmSelfRemoval(tracked);
                        break;
                }
            }
        }

        // Update count of every object ever created, by creation order.
        std::vector<uint32> FinalCounts()
        {
            PruneRemoved();
            for (Tracked const& tracked : Objects)
                Record(tracked.Serial, tracked.Object->GetUpdateCount());

            return _finalCounts;
        }

        std::vector<Tracked> Objects;
        uint32 SetupFailures = 0;
        uint32 Removed = 0;

    private:
        Position const& RandomHub() { return _hubs[_rng.Below(uint32(_hubs.size()))]; }

        Position Near(Position const& hub, float spread)
        {
            float const x = hub.GetPositionX() + _rng.Range(-spread, spread);
            float const y = hub.GetPositionY() + _rng.Range(-spread, spread);
            return Position(x, y, 0.0f, 0.0f);
        }

        void Spawn(Position const& hub, float spread, bool active)
        {
            Position pos = Near(hub, spread);
            // as in production, objects only ever exist in grids whose object data is loaded
            _fixture.GetMap().LoadGrid(pos.GetPositionX(), pos.GetPositionY());
            Tracked tracked;
            tracked.Object = _fixture.AddObject(pos, active);
            tracked.Guid = tracked.Object->GetGUID();
            tracked.InWorld = tracked.Object->IsInWorld();
            tracked.Serial = _nextSerial++;
            if (!tracked.InWorld)
                ++SetupFailures;

            Objects.push_back(tracked);
        }

        void Record(uint32 serial, uint32 updateCount)
        {
            if (_finalCounts.size() <= serial)
                _finalCounts.resize(serial + 1, 0);

            _finalCounts[serial] = updateCount;
        }

        PartitionTestMap& _fixture;
        std::vector<Position> _hubs;
        Rng _rng;
        bool _selfRemovingAnchors;
        uint32 _nextSerial = 0;
        std::vector<uint32> _finalCounts;
    };

    // Seeded population on `layout`, mutated between ticks, verified every tick. Every eighth
    // tick runs with the kill-switch engaged, so fan-out and serial ticks alternate on one map.
    void RunRandomPopulation(char const* layout, uint32 expectedShards, uint32 seed, uint32 ticks, uint32 repetitions)
    {
        CAPTURE(layout, seed);
        uint32 const mapId = PartitionTestMap::FirstMapId + 10;
        PartitionTestMap fixture(mapId, layout, 0);
        REQUIRE(fixture.GetShardCount() == expectedShards);

        Rng hubRng(seed * 7919 + 13);
        SeededPopulation scenario(fixture, BuildHubs(fixture, hubRng), seed);
        scenario.Populate(repetitions);
        REQUIRE(scenario.SetupFailures == 0);
        REQUIRE(scenario.Objects.size() >= 100);

        TickTotals totals;
        uint32 serialTicks = 0;
        for (uint32 tick = 0; tick < ticks; ++tick)
        {
            bool const killSwitch = tick % 8 == 6;
            sMapPartitionMgr->SetForceDisabled(mapId, killSwitch);
            serialTicks += killSwitch ? 1 : 0;

            std::string problems = TickAndVerify(fixture, scenario.Objects, killSwitch ? TickMode::Serial : TickMode::FanOut, totals);
            CAPTURE(tick, killSwitch);
            INFO(problems);
            REQUIRE(problems.empty());

            scenario.Mutate();
            REQUIRE(scenario.SetupFailures == 0);
        }

        // the run really exercised everything: several slots per tick, components spanning a
        // partition line, serial ticks, untouched objects and self-removals on both kinds of tick
        uint32 const fanOutTicks = ticks - serialTicks;
        CAPTURE(totals.SlotUpdates, totals.SerialUpdates, totals.NotUpdated, totals.Components, totals.MultiSlotTicks, totals.MultiComponentTicks,
            totals.CrossLineUpdates);
        REQUIRE(totals.SlotUpdates >= 10 * uint64(fanOutTicks));
        // two or more components always run on two or more slots
        REQUIRE(totals.MultiSlotTicks == totals.MultiComponentTicks);
        // On layouts of up to 3x3 the hubs of BuildHubs are far enough apart to form several
        // components. On 6x6 a shard is only ~10 grids wide, and with FANOUT_GAP_GRIDS = 3 the
        // hubs of neighbouring shards chain into one component that spans the whole populated map.
        if (expectedShards <= 9)
            REQUIRE(totals.MultiSlotTicks == fanOutTicks);
        REQUIRE(totals.CrossLineUpdates >= fanOutTicks);
        REQUIRE(totals.NotUpdated >= ticks);
        REQUIRE((ticks < 8 || totals.SerialUpdates > 0));
        REQUIRE(sMapPartitionMgr->HasWorkerPool());
        scenario.PruneRemoved();
        CAPTURE(scenario.Removed, totals.RemovedInSlot, totals.RemovedSerially);
        REQUIRE(totals.RemovedInSlot + totals.RemovedSerially == scenario.Removed);
        REQUIRE(scenario.Removed > 0);
        REQUIRE(fixture.GetAliveObjectCount() == scenario.Objects.size());
    }

    // Lets N update hooks wait for each other so that they are provably inside Update() at the
    // same time. Gives up after HookWaitLimit instead of hanging.
    struct Rendezvous
    {
        explicit Rendezvous(uint32 expected) : Expected(expected) { }

        void ArriveAndWait()
        {
            ++Arrived;
            auto const deadline = std::chrono::steady_clock::now() + HookWaitLimit;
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

    // PartitionTestMap::AddObject for hand-placed objects. An inactive object does not load the
    // grid it is added to, and Map::Update only visits loaded grids (stock behaviour: in
    // production an object can only exist in a grid whose object data was loaded), so the grid is
    // loaded first.
    TestWorldObject* AddLoaded(PartitionTestMap& fixture, float x, float y, bool active = false)
    {
        fixture.GetMap().LoadGrid(x, y);
        return fixture.AddObject(x, y, active);
    }

    TestWorldObject* AddLoaded(PartitionTestMap& fixture, Position const& pos, bool active = false)
    {
        return AddLoaded(fixture, pos.GetPositionX(), pos.GetPositionY(), active);
    }

    Tracked Track(TestWorldObject* obj, uint32 serial)
    {
        Tracked tracked;
        tracked.Object = obj;
        tracked.Guid = obj->GetGUID();
        tracked.InWorld = obj->IsInWorld();
        tracked.Serial = serial;
        return tracked;
    }

    void RequireTick(PartitionTestMap& fixture, std::vector<Tracked> const& objects, TickMode mode, uint32 diff = 1)
    {
        TickTotals totals;
        std::string problems = TickAndVerify(fixture, objects, mode, totals, diff);
        INFO(problems);
        REQUIRE(problems.empty());
    }

    // Two anchors of one component standing 14 yards apart. The one with the lower address is
    // visited first by their slot task (m_activeNonPlayers is ordered by address); the first time
    // it is updated while Armed it moves the other one raw (no cell change, as a script moving a
    // unit without relocation would) to Target. The other anchor's own cell visit then starts from
    // Target, reaches grids its slot does not own and is handed to the serial spill pass (MP-057).
    struct SpillRig
    {
        SpillRig(PartitionTestMap& fixture, Position const& home, Position const& target) : Home(home), Target(target)
        {
            TestWorldObject* a = AddLoaded(fixture, home, true);
            TestWorldObject* b = AddLoaded(fixture, Offset(home, 10.0f, 10.0f), true);
            Lead = std::less<WorldObject*>()(a, b) ? a : b;
            Follower = Lead == a ? b : a;
            FollowerHome = Position(Follower->GetPositionX(), Follower->GetPositionY(), 0.0f, 0.0f);
            fixture.GetMap().LoadGrid(target.GetPositionX(), target.GetPositionY());
            Lead->SetUpdateHook([this](TestWorldObject& /*self*/, uint32 /*diff*/)
            {
                if (Armed.exchange(false))
                {
                    Follower->TeleportRaw(Target.GetPositionX(), Target.GetPositionY());
                    ++Moves;
                }
            });
        }

        // main thread, after the tick: back to where its grid registration is
        void Restore() { Follower->TeleportRaw(FollowerHome.GetPositionX(), FollowerHome.GetPositionY()); }

        Position Home;
        Position Target;
        Position FollowerHome;
        TestWorldObject* Lead = nullptr;
        TestWorldObject* Follower = nullptr;
        std::atomic<bool> Armed{ false };
        std::atomic<uint32> Moves{ 0 };
    };
}

TEST_CASE("Fan-out tick: seeded random populations are updated exactly once per tick by one slot per component", "[partition][tick]")
{
    SECTION("2x2")
    {
        for (uint32 seed : { 101u, 102u })
            RunRandomPopulation("2x2", 4, seed, 32, 2);
    }

    SECTION("3x3")
    {
        for (uint32 seed : { 201u, 202u })
            RunRandomPopulation("3x3", 9, seed, 32, 1);
    }

    SECTION("4x2")
    {
        for (uint32 seed : { 301u, 302u })
            RunRandomPopulation("4x2", 8, seed, 32, 1);
    }

    SECTION("1x4")
    {
        for (uint32 seed : { 401u, 402u })
            RunRandomPopulation("1x4", 4, seed, 32, 2);
    }
}

TEST_CASE("Fan-out tick: long seeded runs keep the exactly-once invariant on every layout", "[partition-hidden][tick][.stress]")
{
    uint32 const factor = StressFactor();
    char const* const layouts[] = { "2x2", "3x3", "4x2", "1x4", "2x1", "6x6" };
    uint32 const shardCounts[] = { 4, 9, 8, 4, 2, 36 };
    for (uint32 round = 0; round < factor; ++round)
        for (size_t i = 0; i < std::size(layouts); ++i)
            RunRandomPopulation(layouts[i], shardCounts[i], 1000 + round * 16 + uint32(i), 40, shardCounts[i] > 9 ? 1 : 2);
}

TEST_CASE("Fan-out tick: the same population gets the same updates with and without fan-out", "[partition][tick]")
{
    // The fan-out branch may only change WHERE an object is updated, never WHETHER: per-object
    // update counts must be identical when the same seeded scenario runs fanned out, below the
    // population threshold, with the kill-switch engaged, and on unpartitioned maps.
    uint32 const seed = 5150;
    uint32 const ticks = 20;
    uint32 const mapId = PartitionTestMap::FirstMapId + 11;

    std::vector<Position> hubs;
    {
        PartitionTestMap fixture(mapId, "3x3", 0);
        Rng hubRng(seed);
        hubs = BuildHubs(fixture, hubRng);
    }

    struct Config
    {
        char const* Name;
        char const* Layout;
        uint32 MinPopulation;
        bool KillSwitch;
        TickMode Mode;
    };

    Config const configs[] =
    {
        { "fan-out",                    "3x3", 0, false, TickMode::FanOut },
        { "fan-out on another layout",  "2x4", 0, false, TickMode::FanOut },
        { "below population threshold", "3x3", 1, false, TickMode::Serial },
        { "kill-switch",                "3x3", 0, true,  TickMode::Serial },
        { "single shard layout",        "1x1", 0, false, TickMode::Serial },
        { "not opted in",               "",    0, false, TickMode::Serial }
    };

    std::vector<uint32> reference;
    for (Config const& config : configs)
    {
        CAPTURE(config.Name);
        PartitionTestMap fixture(mapId, config.Layout, config.MinPopulation);
        sMapPartitionMgr->SetForceDisabled(mapId, config.KillSwitch);

        // no self-removing anchors: their effect depends on object addresses, which differ between
        // the maps of two configurations (see SeededPopulation; covered on one map by the
        // "removed itself before its turn" case)
        SeededPopulation scenario(fixture, hubs, seed, false);
        scenario.Populate(1);
        REQUIRE(scenario.SetupFailures == 0);

        TickTotals totals;
        for (uint32 tick = 0; tick < ticks; ++tick)
        {
            std::string problems = TickAndVerify(fixture, scenario.Objects, config.Mode, totals);
            CAPTURE(tick);
            INFO(problems);
            REQUIRE(problems.empty());
            scenario.Mutate();
        }

        REQUIRE(scenario.SetupFailures == 0);
        if (config.Mode == TickMode::FanOut)
        {
            REQUIRE(totals.SlotUpdates > 0);
            REQUIRE(totals.SerialUpdates == 0);
            REQUIRE(totals.MultiSlotTicks == ticks);
        }
        else
        {
            REQUIRE(totals.SlotUpdates == 0);
            REQUIRE(totals.SerialUpdates > 0);
        }

        std::vector<uint32> counts = scenario.FinalCounts();
        REQUIRE(counts.size() > 200);
        REQUIRE(scenario.Removed > 0);
        if (reference.empty())
        {
            reference = std::move(counts);
            REQUIRE(*std::max_element(reference.begin(), reference.end()) > 0);
        }
        else
            REQUIRE(counts == reference);
    }
}

TEST_CASE("Fan-out tick: anchors on both sides of a partition line share one slot and update every object of both sides once", "[partition][tick]")
{
    // Layout partition lines play no part in the round 10 plan: what decides is the distance
    // between the anchors' footprints. Checked at the default and at the largest visibility.
    for (float visibility : { 100.0f, float(MAX_VISIBILITY_DISTANCE) })
    {
        CAPTURE(visibility);
        PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0, 400.0f, visibility);
        Map& map = fixture.GetMap();
        EdgeFrame frame(fixture, 0);
        uint32 const otherShard = fixture.ShardAt(frame.At(-20.0f, 10.0f));
        REQUIRE(otherShard != 0);
        REQUIRE(fixture.ShardAt(frame.At(20.0f, 10.0f)) == 0);

        // two anchors 40 yards apart with the partition line between them; each one's cell area
        // covers both inactive objects
        TestWorldObject* anchorA = AddLoaded(fixture, frame.At(20.0f, 10.0f), true);
        TestWorldObject* anchorB = AddLoaded(fixture, frame.At(-20.0f, 10.0f), true);
        TestWorldObject* passiveA = AddLoaded(fixture, frame.At(10.0f, 30.0f), false);
        TestWorldObject* passiveB = AddLoaded(fixture, frame.At(-10.0f, -15.0f), false);
        // traffic far away so that the tick has a second slot
        TestWorldObject* faraway = AddLoaded(fixture, fixture.ShardCenter(3), true);

        REQUIRE(map.ShardOf(anchorA) == 0);
        REQUIRE(map.ShardOf(anchorB) == otherShard);
        REQUIRE(map.ShardOf(passiveA) == 0);
        REQUIRE(map.ShardOf(passiveB) == otherShard);

        // from inside the tick: both sides' grids belong to the slot running anchor A, the far
        // anchor's grid to another slot
        std::atomic<int32> ownSlot{ -2 };
        std::atomic<int32> ownerA{ -2 };
        std::atomic<int32> ownerB{ -2 };
        std::atomic<int32> ownerFar{ -2 };
        std::atomic<int32> unsafeB{ -1 };
        Position const farPos = fixture.ShardCenter(3);
        anchorA->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            Map const& m = *self.GetMap();
            ownSlot = CurrentSlot(m);
            ownerA = OwnerOfGridAt(m, passiveA->GetPositionX(), passiveA->GetPositionY());
            ownerB = OwnerOfGridAt(m, passiveB->GetPositionX(), passiveB->GetPositionY());
            ownerFar = OwnerOfGridAt(m, farPos.GetPositionX(), farPos.GetPositionY());
            unsafeB = m.IsUnsafeForCurrentThreadToTouch(anchorB) ? 1 : 0;
        });

        std::vector<Tracked> objects = { Track(anchorA, 0), Track(anchorB, 1), Track(passiveA, 2), Track(passiveB, 3), Track(faraway, 4) };
        for (uint32 tick = 1; tick <= 5; ++tick)
        {
            CAPTURE(tick);
            RequireTick(fixture, objects, TickMode::FanOut);
            REQUIRE(map.GetLastFanOutTickStats().Components == 2);

            int32 const slot = anchorA->GetLastFanOutShard();
            REQUIRE(slot >= 0);
            for (TestWorldObject* obj : { anchorA, anchorB, passiveA, passiveB })
            {
                REQUIRE(obj->GetUpdateCount() == tick);
                REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
                REQUIRE(obj->GetLastFanOutShard() == slot);
                REQUIRE(obj->GetLastUpdateThread() == anchorA->GetLastUpdateThread());
            }

            REQUIRE(faraway->GetUpdateCount() == tick);
            REQUIRE(faraway->GetLastFanOutShard() >= 0);
            REQUIRE(faraway->GetLastFanOutShard() != slot);

            REQUIRE(ownSlot.load() == slot);
            REQUIRE(ownerA.load() == slot);
            REQUIRE(ownerB.load() == slot);
            REQUIRE(ownerFar.load() == faraway->GetLastFanOutShard());
            REQUIRE(unsafeB.load() == 0);
        }
    }
}

TEST_CASE("Fan-out tick: an anchor that moved out of its owned grids after the plan spills its remaining cells to the serial pass", "[partition][tick]")
{
    // MP-057. The follower of a SpillRig is moved by its lead (same slot, earlier in the task)
    // 3 cells away from another component C. Its cell visit then reaches C's grids and unowned
    // grids, which its slot must skip; the serial spill pass visits what no slot visited.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3", 0);
    Map& map = fixture.GetMap();

    Position const cPos = fixture.GridCenter(fixture.GridAt(fixture.ShardCenter(4)).x_coord, fixture.GridAt(fixture.ShardCenter(4)).y_coord);
    TestWorldObject* anchorC = AddLoaded(fixture, cPos, true);
    TestWorldObject* sharedProbe = AddLoaded(fixture, Offset(cPos, 75.0f, 0.0f), false);   // in C's area and in the follower's new area
    TestWorldObject* spillProbe = AddLoaded(fixture, Offset(cPos, 220.0f, 0.0f), false);   // only in the follower's new area

    // the rig stands 8 grids away from C: its own component
    SpillRig rig(fixture, Offset(cPos, 0.0f, 8.0f * SIZE_OF_GRIDS), Offset(cPos, 150.0f, 0.0f));
    TestWorldObject* rigPassive = AddLoaded(fixture, Offset(rig.Home, -30.0f, 0.0f), false);

    // a tick without the move: three anchors, two components, nothing spills
    fixture.Tick();
    REQUIRE(map.GetLastFanOutTickStats().Components == 2);
    REQUIRE(map.GetLastFanOutTickStats().SpilledAnchors == 0);
    REQUIRE(sharedProbe->GetUpdateCount() == 1);
    REQUIRE(spillProbe->GetUpdateCount() == 0);

    rig.Armed = true;
    fixture.Tick();
    REQUIRE(rig.Moves.load() == 1);
    Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
    REQUIRE(stats.SpilledAnchors == 1);
    REQUIRE(stats.ForeignCellAccesses == 0);

    int32 const cSlot = anchorC->GetLastFanOutShard();
    int32 const rigSlot = rig.Lead->GetLastFanOutShard();
    REQUIRE(cSlot >= 0);
    REQUIRE(rigSlot >= 0);
    REQUIRE(cSlot != rigSlot);

    // visited by C's slot and skipped by the spill pass because a slot already marked the cell
    REQUIRE(sharedProbe->GetUpdateCount() == 2);
    REQUIRE(sharedProbe->GetMaxConcurrentUpdates() == 1);
    REQUIRE(sharedProbe->GetLastFanOutShard() == cSlot);
    // reached only by the moved follower: visited by the serial spill pass, once
    REQUIRE(spillProbe->GetUpdateCount() == 1);
    REQUIRE(spillProbe->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    REQUIRE(spillProbe->GetLastUpdateThread() == fixture.GetMainThread());
    // the rig itself was updated by its own slot, exactly once
    for (TestWorldObject* obj : { rig.Lead, rig.Follower, rigPassive })
    {
        REQUIRE(obj->GetUpdateCount() == 2);
        REQUIRE(obj->GetLastFanOutShard() == rigSlot);
    }

    rig.Restore();
    fixture.Tick();
    REQUIRE(map.GetLastFanOutTickStats().SpilledAnchors == 0);
    REQUIRE(spillProbe->GetUpdateCount() == 1);
    REQUIRE(sharedProbe->GetUpdateCount() == 3);
}

TEST_CASE("Fan-out tick: far apart anchors of a 4x2 and a 1x4 layout run their slot tasks concurrently", "[partition][tick]")
{
    struct LayoutCase
    {
        char const* Layout;
        uint32 Shards;
    };

    for (LayoutCase const& layoutCase : { LayoutCase{ "4x2", 8 }, LayoutCase{ "1x4", 4 } })
    {
        CAPTURE(layoutCase.Layout);
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 12, layoutCase.Layout, 0);
        Map& map = fixture.GetMap();
        uint32 const shardCount = fixture.GetShardCount();
        REQUIRE(shardCount == layoutCase.Shards);

        // one anchor per shard centre: as many components as slots, so one component per slot
        uint32 const expected = std::min(shardCount, ConcurrentSlotCapacity());
        if (expected < shardCount)
            WARN("only " << expected << " threads can run slot tasks at once; the rendezvous waits for that many");

        std::unique_ptr<Rendezvous> rendezvous;
        std::vector<TestWorldObject*> anchors;
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            TestWorldObject* anchor = AddLoaded(fixture, fixture.ShardCenter(shard), true);
            anchor->SetUpdateHook([&rendezvous](TestWorldObject& /*self*/, uint32 /*diff*/) { rendezvous->ArriveAndWait(); });
            anchors.push_back(anchor);
        }

        std::set<std::thread::id> allThreads;
        for (uint32 tick = 1; tick <= 5; ++tick)
        {
            CAPTURE(tick);
            rendezvous = std::make_unique<Rendezvous>(expected);
            fixture.Tick();
            REQUIRE_FALSE(rendezvous->TimedOut.load());
            REQUIRE(rendezvous->Arrived.load() == shardCount);
            REQUIRE(map.GetLastFanOutTickStats().Components == shardCount);
            REQUIRE(map.GetLastFanOutTickStats().SlotsUsed == shardCount);

            std::set<int32> slots;
            std::set<std::thread::id> tickThreads;
            for (uint32 shard = 0; shard < shardCount; ++shard)
            {
                REQUIRE(anchors[shard]->GetUpdateCount() == tick);
                REQUIRE(anchors[shard]->GetLastFanOutShard() >= 0);
                slots.insert(anchors[shard]->GetLastFanOutShard());
                tickThreads.insert(anchors[shard]->GetLastUpdateThread());
            }

            REQUIRE(slots.size() == shardCount);
            REQUIRE(tickThreads.size() >= expected);
            allThreads.insert(tickThreads.begin(), tickThreads.end());
        }

        // the shared pool's threads (plus the helping Map::Update thread) are reused
        REQUIRE(allThreads.size() <= ConcurrentSlotCapacity());
    }
}

TEST_CASE("Fan-out tick: the shared worker pool is created by the first fan-out tick and reused afterwards", "[partition][tick]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 13;

    SECTION("created lazily and its threads are reused across ticks and kill-switch pauses")
    {
        PartitionTestMap fixture(mapId, "2x2", 0);
        uint32 const shardCount = fixture.GetShardCount();

        std::vector<TestWorldObject*> anchors;
        for (uint32 shard = 0; shard < shardCount; ++shard)
            anchors.push_back(AddLoaded(fixture, fixture.ShardCenter(shard), true));

        // constructing the map and populating it does not start any thread
        PartitionTestMap::ReleaseSharedWorkerPool();
        REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());

        std::set<std::thread::id> threads;
        auto runFanOutTicks = [&](uint32 ticks)
        {
            for (uint32 tick = 0; tick < ticks; ++tick)
            {
                fixture.Tick();
                for (TestWorldObject* anchor : anchors)
                {
                    REQUIRE(anchor->GetLastFanOutShard() >= 0);
                    threads.insert(anchor->GetLastUpdateThread());
                }
            }
        };

        runFanOutTicks(1);
        REQUIRE(sMapPartitionMgr->HasWorkerPool());
        runFanOutTicks(60);
        REQUIRE(threads.size() <= ConcurrentSlotCapacity());

        // engaging the kill-switch keeps the pool but stops using it
        sMapPartitionMgr->SetForceDisabled(mapId, true);
        for (uint32 tick = 0; tick < 5; ++tick)
        {
            fixture.Tick();
            for (TestWorldObject* anchor : anchors)
            {
                REQUIRE(anchor->GetLastUpdateThread() == fixture.GetMainThread());
                REQUIRE(anchor->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
            }
        }

        REQUIRE(sMapPartitionMgr->HasWorkerPool());

        // and releasing it resumes on the same set of threads
        sMapPartitionMgr->SetForceDisabled(mapId, false);
        runFanOutTicks(60);
        REQUIRE(threads.size() <= ConcurrentSlotCapacity());
        for (TestWorldObject* anchor : anchors)
            REQUIRE(anchor->GetUpdateCount() == 126);
    }

    SECTION("never created while the kill-switch is engaged from the first tick")
    {
        PartitionTestMap fixture(mapId, "2x2", 0);
        TestWorldObject* anchor = AddLoaded(fixture, fixture.ShardCenter(1), true);
        sMapPartitionMgr->SetForceDisabled(mapId, true);
        PartitionTestMap::ReleaseSharedWorkerPool();
        for (uint32 tick = 0; tick < 3; ++tick)
            fixture.Tick();

        REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());
        REQUIRE(anchor->GetUpdateCount() == 3);
        REQUIRE(anchor->GetLastUpdateThread() == fixture.GetMainThread());

        // first tick after release creates it
        sMapPartitionMgr->SetForceDisabled(mapId, false);
        fixture.Tick();
        REQUIRE(sMapPartitionMgr->HasWorkerPool());
        REQUIRE(anchor->GetUpdateCount() == 4);
        REQUIRE(anchor->GetLastFanOutShard() >= 0);
    }

    SECTION("created by a fan-out tick even if it has no anchor at all")
    {
        PartitionTestMap fixture(mapId, "2x2", 0);
        PartitionTestMap::ReleaseSharedWorkerPool();
        REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());
        fixture.Tick();
        // creation follows the per-tick fan-out decision, not the plan contents
        REQUIRE(sMapPartitionMgr->HasWorkerPool());
        REQUIRE(fixture->GetLastFanOutTickStats().Anchors == 0);
        REQUIRE(fixture->GetLastFanOutTickStats().SlotsUsed == 0);
        REQUIRE_FALSE(Map::IsAnyFanOutInProgressOnThisThread());
    }

    SECTION("never created on a single shard map")
    {
        PartitionTestMap fixture(mapId, "1x1", 0);
        TestWorldObject* anchor = AddLoaded(fixture, 100.0f, 100.0f, true);
        PartitionTestMap::ReleaseSharedWorkerPool();
        for (uint32 tick = 0; tick < 3; ++tick)
            fixture.Tick();

        REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());
        REQUIRE(MapPartitioningTestAccess::GetFanOutEpoch(fixture.GetMap()) == 0);
        REQUIRE(anchor->GetUpdateCount() == 3);
        REQUIRE(anchor->GetLastUpdateThread() == fixture.GetMainThread());
        REQUIRE(anchor->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    }
}

TEST_CASE("Fan-out tick: a population threshold above the player count keeps every tick serial", "[partition][tick]")
{
    // No players can exist in the fixture, so any threshold above zero must suppress fan-out for
    // good, whatever the number of non-player objects.
    for (uint32 minPopulation : { 1u, 2u, 500u })
    {
        CAPTURE(minPopulation);
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 14, "3x3", minPopulation);
        Map& map = fixture.GetMap();
        REQUIRE(MapPartitioningTestAccess::GetCachedMinPopulationForFanout(map) == minPopulation);
        REQUIRE(fixture.GetShardCount() == 9);
        PartitionTestMap::ReleaseSharedWorkerPool();

        Rng hubRng(77);
        SeededPopulation scenario(fixture, BuildHubs(fixture, hubRng), 78);
        scenario.Populate(1);
        REQUIRE(scenario.SetupFailures == 0);
        REQUIRE(scenario.Objects.size() > 200);
        REQUIRE_FALSE(map.HavePlayers());

        TickTotals totals;
        for (uint32 tick = 0; tick < 10; ++tick)
        {
            CAPTURE(tick);
            std::string problems = TickAndVerify(fixture, scenario.Objects, TickMode::Serial, totals);
            INFO(problems);
            REQUIRE(problems.empty());
            REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());
            REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
            scenario.Mutate();
        }

        REQUIRE(MapPartitioningTestAccess::GetFanOutEpoch(map) == 0);
        REQUIRE(totals.SlotUpdates == 0);
        REQUIRE(totals.SerialUpdates > 1000);
        REQUIRE(totals.NotUpdated > 0);
    }
}

TEST_CASE("Fan-out tick: the diff reaches every slot task's objects unchanged", "[partition][tick]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    uint32 const shardCount = fixture.GetShardCount();
    EdgeFrame frame(fixture, 2);

    struct Probe
    {
        std::atomic<uint32> LastDiff{ 0xDEADBEEF };
        std::atomic<uint32> Calls{ 0 };
    };

    std::vector<std::unique_ptr<Probe>> probes;
    std::vector<TestWorldObject*> objects;
    auto addProbe = [&](Position const& pos, bool active)
    {
        TestWorldObject* obj = AddLoaded(fixture, pos, active);
        probes.push_back(std::make_unique<Probe>());
        Probe* probe = probes.back().get();
        obj->SetUpdateHook([probe](TestWorldObject& /*self*/, uint32 diff)
        {
            probe->LastDiff = diff;
            ++probe->Calls;
        });
        objects.push_back(obj);
    };

    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        Position center = fixture.ShardCenter(shard);
        addProbe(center, true);
        addProbe(Position(center.GetPositionX() + 15.0f, center.GetPositionY() - 15.0f, 0.0f, 0.0f), false);
    }

    // a component straddling a partition line
    addProbe(frame.At(40.0f, 10.0f), true);
    addProbe(frame.At(-40.0f, 10.0f), true);
    addProbe(frame.At(15.0f, 25.0f), false);

    uint32 calls = 0;
    for (uint32 diff : { 0u, 1u, 17u, 1000u, 65536u, 3600000u, 0x7FFFFFFFu, 1u, 0u })
    {
        CAPTURE(diff);
        fixture.Tick(diff);
        ++calls;
        for (size_t i = 0; i < objects.size(); ++i)
        {
            CAPTURE(i);
            REQUIRE(probes[i]->Calls.load() == calls);
            REQUIRE(probes[i]->LastDiff.load() == diff);
            REQUIRE(objects[i]->GetLastFanOutShard() >= 0);
        }

        // each centre object shares its anchor's slot
        for (uint32 shard = 0; shard < shardCount; ++shard)
            REQUIRE(objects[shard * 2 + 1]->GetLastFanOutShard() == objects[shard * 2]->GetLastFanOutShard());
    }
}

TEST_CASE("Fan-out tick: an update hook throwing std::exception in a slot task does not break the tick", "[partition][tick]")
{
    // 3x3: the thrower, three other centre anchors and a straddling pair are five components on
    // nine slots, so nothing shares the thrower's task
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3", 0);
    Map& map = fixture.GetMap();
    EdgeFrame frame(fixture, 1);

    std::atomic<bool> armed{ true };
    std::atomic<uint32> throws{ 0 };

    Position throwerPos = fixture.ShardCenter(0);
    TestWorldObject* thrower = AddLoaded(fixture, throwerPos, true);
    thrower->SetUpdateHook([&armed, &throws](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        if (!armed.load())
            return;

        ++throws;
        throw std::runtime_error("PartitionFanOutTick: deliberate failure inside a slot task");
    });

    // shares the thrower's slot task; whether it is reached before the throw depends on container order
    TestWorldObject* sameSlotPassive = AddLoaded(fixture, throwerPos.GetPositionX() + 20.0f, throwerPos.GetPositionY() + 20.0f, false);

    std::vector<TestWorldObject*> otherAnchors;
    std::vector<TestWorldObject*> otherPassives;
    for (uint32 shard : { 2u, 6u, 8u })
    {
        Position center = fixture.ShardCenter(shard);
        otherAnchors.push_back(AddLoaded(fixture, center, true));
        otherPassives.push_back(AddLoaded(fixture, center.GetPositionX() - 20.0f, center.GetPositionY() + 20.0f, false));
    }

    TestWorldObject* lineAnchor = AddLoaded(fixture, frame.At(30.0f, 10.0f), true);
    TestWorldObject* linePassive = AddLoaded(fixture, frame.At(-30.0f, 10.0f), false);

    uint32 const throwingTicks = 3;
    for (uint32 tick = 1; tick <= throwingTicks; ++tick)
    {
        CAPTURE(tick);
        fixture.Tick();

        REQUIRE(throws.load() == tick);
        REQUIRE_FALSE(Map::IsAnyFanOutInProgressOnThisThread());
        REQUIRE_FALSE(map.CurrentFanOutShardForThisMap().has_value());
        REQUIRE(map.GetLastFanOutTickStats().Components == 5);

        REQUIRE(thrower->GetUpdateCount() == tick);
        REQUIRE(thrower->GetLastFanOutShard() >= 0);
        // the task was abandoned at the throw: nothing in that slot is updated twice
        REQUIRE(sameSlotPassive->GetUpdateCount() <= tick);

        // every other slot task completed normally
        for (size_t i = 0; i < otherAnchors.size(); ++i)
        {
            CAPTURE(i);
            REQUIRE(otherAnchors[i]->GetUpdateCount() == tick);
            REQUIRE(otherAnchors[i]->GetLastFanOutShard() >= 0);
            REQUIRE(otherAnchors[i]->GetLastFanOutShard() != thrower->GetLastFanOutShard());
            REQUIRE(otherPassives[i]->GetUpdateCount() == tick);
            REQUIRE(otherPassives[i]->GetLastFanOutShard() == otherAnchors[i]->GetLastFanOutShard());
        }

        REQUIRE(lineAnchor->GetUpdateCount() == tick);
        REQUIRE(linePassive->GetUpdateCount() == tick);
        REQUIRE(linePassive->GetLastFanOutShard() == lineAnchor->GetLastFanOutShard());
    }

    // once the hook behaves, the slot that kept failing is fully updated again
    armed = false;
    uint32 const passiveBefore = sameSlotPassive->GetUpdateCount();
    for (uint32 tick = 1; tick <= 3; ++tick)
    {
        CAPTURE(tick);
        fixture.Tick();
        REQUIRE(thrower->GetUpdateCount() == throwingTicks + tick);
        REQUIRE(thrower->GetLastFanOutShard() >= 0);
        REQUIRE(sameSlotPassive->GetUpdateCount() == passiveBefore + tick);
        REQUIRE(sameSlotPassive->GetLastFanOutShard() == thrower->GetLastFanOutShard());
        for (TestWorldObject* anchor : otherAnchors)
            REQUIRE(anchor->GetUpdateCount() == throwingTicks + tick);

        REQUIRE(lineAnchor->GetUpdateCount() == throwingTicks + tick);
    }

    REQUIRE(throws.load() == throwingTicks);
}

TEST_CASE("Fan-out tick: work deferred by a slot task before it throws is still drained", "[partition][tick]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    // one variant throws a std::exception, the other something that is not one
    for (bool standardException : { true, false })
    {
        CAPTURE(standardException);
        TestWorldObject* thrower = AddLoaded(fixture, fixture.ShardCenter(0), true);
        TestWorldObject* witness = AddLoaded(fixture, fixture.ShardCenter(2), true);
        ObjectGuid const throwerGuid = thrower->GetGUID();
        uint32 const witnessBefore = witness->GetUpdateCount();

        thrower->SetUpdateHook([standardException](TestWorldObject& self, uint32 /*diff*/)
        {
            // own grid: buffered in this slot's PerShardDeferredBuffer, merged by DrainDeferredBuffers after the join
            self.GetMap()->AddObjectToRemoveList(&self);
            if (standardException)
                throw std::logic_error("PartitionFanOutTick: deliberate failure after deferring work");

            throw 42;
        });

        fixture.UpdateOnly();
        REQUIRE(fixture.IsAlive(throwerGuid));
        REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, thrower));
        REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 1);
        REQUIRE(witness->GetUpdateCount() == witnessBefore + 1);
        REQUIRE_FALSE(Map::IsAnyFanOutInProgressOnThisThread());

        fixture.DelayedUpdateOnly();
        REQUIRE_FALSE(fixture.IsAlive(throwerGuid));
        REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);

        // the map keeps ticking without the deleted object
        fixture.Tick();
        REQUIRE(witness->GetUpdateCount() == witnessBefore + 2);
        REQUIRE(witness->GetLastFanOutShard() >= 0);
        REQUIRE(map.GetLastFanOutTickStats().Anchors == 1);

        fixture.DestroyObject(witness);
    }
}

TEST_CASE("Fan-out tick: the serial spill pass starts only after the slowest slot task finished and its deferred work was drained", "[partition][tick]")
{
    // 3x3 so that the slow anchor, three fast ones and the spill rig are five components on nine
    // slots: nobody shares the slow task, and the fast hooks never wait behind it.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3", 0);
    Map& map = fixture.GetMap();
    uint32 const fastCount = 3;

    std::atomic<uint32> sequence{ 0 };
    std::atomic<uint32> lastSlotExit{ 0 };
    std::atomic<uint32> spillEntry{ 0 };
    std::atomic<uint32> spillUpdates{ 0 };
    std::atomic<uint32> fastDone{ 0 };
    std::atomic<bool> spillStarted{ false };
    std::atomic<bool> spillStartedWhileSlowRan{ false };
    std::atomic<bool> timedOut{ false };
    std::atomic<bool> removalVisibleToSpillPass{ false };
    std::atomic<bool> removalVisibleBeforeJoin{ false };

    auto recordSlotExit = [&sequence, &lastSlotExit]()
    {
        uint32 const mine = ++sequence;
        uint32 seen = lastSlotExit.load();
        while (mine > seen && !lastSlotExit.compare_exchange_weak(seen, mine))
        {
        }
    };

    TestWorldObject* slow = AddLoaded(fixture, fixture.ShardCenter(0), true);
    ObjectGuid const slowGuid = slow->GetGUID();
    slow->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        // wait until every fast slot task has run its hook...
        auto deadline = std::chrono::steady_clock::now() + HookWaitLimit;
        while (fastDone.load() < fastCount)
        {
            if (std::chrono::steady_clock::now() > deadline)
            {
                timedOut = true;
                return;
            }

            std::this_thread::yield();
        }

        // ...then keep this slot busy for a while longer. A spill pass that waited for anything
        // less than ALL tasks would start during this window.
        deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(150);
        while (std::chrono::steady_clock::now() < deadline)
        {
            if (spillStarted.load())
            {
                spillStartedWhileSlowRan = true;
                break;
            }

            std::this_thread::yield();
        }

        self.GetMap()->AddObjectToRemoveList(&self);
        // still only in this slot's buffer; the other tasks never touch the remove list
        if (MapPartitioningTestAccess::IsInRemoveList(*self.GetMap(), &self))
            removalVisibleBeforeJoin = true;

        recordSlotExit();
    });

    std::vector<TestWorldObject*> fast;
    for (uint32 shard : { 2u, 6u, 8u })
    {
        TestWorldObject* obj = AddLoaded(fixture, fixture.ShardCenter(shard), true);
        obj->SetUpdateHook([&](TestWorldObject& /*self*/, uint32 /*diff*/)
        {
            recordSlotExit();
            ++fastDone;
        });
        fast.push_back(obj);
    }

    // the spill pass is entered through the rig's moved follower
    Position const rigHome = fixture.ShardCenter(4);
    Position const spillPoint = Offset(rigHome, 0.0f, 5.0f * SIZE_OF_GRIDS);
    SpillRig rig(fixture, rigHome, spillPoint);
    TestWorldObject* spillProbe = AddLoaded(fixture, Offset(spillPoint, 20.0f, 0.0f), false);
    spillProbe->SetUpdateHook([&, slow](TestWorldObject& self, uint32 /*diff*/)
    {
        spillStarted = true;
        spillEntry = ++sequence;
        // the serial spill pass runs after DrainDeferredBuffers: the remove request the slow slot
        // buffered must already be in the real container
        if (MapPartitioningTestAccess::IsInRemoveList(*self.GetMap(), slow))
            removalVisibleToSpillPass = true;

        ++spillUpdates;
    });

    rig.Armed = true;
    fixture.Tick();
    rig.Restore();

    REQUIRE_FALSE(timedOut.load());
    REQUIRE(rig.Moves.load() == 1);
    REQUIRE(map.GetLastFanOutTickStats().SpilledAnchors == 1);
    REQUIRE(fastDone.load() == fastCount);
    REQUIRE(spillUpdates.load() == 1);
    REQUIRE_FALSE(spillStartedWhileSlowRan.load());
    REQUIRE(lastSlotExit.load() == fastCount + 1);
    REQUIRE(spillEntry.load() == fastCount + 2);
    REQUIRE(sequence.load() == fastCount + 2);
    REQUIRE_FALSE(removalVisibleBeforeJoin.load());
    REQUIRE(removalVisibleToSpillPass.load());
    REQUIRE(spillProbe->GetLastUpdateThread() == fixture.GetMainThread());
    REQUIRE(spillProbe->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);

    for (TestWorldObject* obj : fast)
        REQUIRE(obj->GetLastFanOutShard() >= 0);

    // the slow object removed itself; the barrier deleted it
    REQUIRE_FALSE(fixture.IsAlive(slowGuid));
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
}

TEST_CASE("Fan-out tick: an anchor moved between ticks takes the updates of its neighbourhood with it", "[partition][tick]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    EdgeFrame frame(fixture, 2);

    TestWorldObject* anchor = AddLoaded(fixture, frame.At(535.0f, 10.0f), true);
    TestWorldObject* companion = AddLoaded(fixture, frame.At(560.0f, 30.0f), false);
    std::vector<Tracked> objects = { Track(anchor, 0), Track(companion, 1) };

    auto moveAnchor = [&](Position const& pos)
    {
        fixture.RemoveFromMap(anchor);
        anchor->TeleportRaw(pos.GetPositionX(), pos.GetPositionY());
        REQUIRE(fixture.AddToMap(anchor));
    };

    RequireTick(fixture, objects, TickMode::FanOut);
    REQUIRE(anchor->GetLastFanOutShard() >= 0);
    REQUIRE(companion->GetUpdateCount() == 1);
    REQUIRE(companion->GetLastFanOutShard() == anchor->GetLastFanOutShard());

    // right next to the partition line, and onto its other side: still one slot for both
    for (float distance : { 20.0f, -20.0f })
    {
        CAPTURE(distance);
        moveAnchor(frame.At(distance, 30.0f));
        fixture.GetMap().LoadGrid(companion->GetPositionX(), companion->GetPositionY());
        RequireTick(fixture, objects, TickMode::FanOut);
    }

    REQUIRE(anchor->GetUpdateCount() == 3);
    // 560 yards from the anchor now: out of its cell area
    REQUIRE(companion->GetUpdateCount() == 1);

    // back next to the companion
    moveAnchor(frame.At(535.0f, 10.0f));
    RequireTick(fixture, objects, TickMode::FanOut);
    REQUIRE(anchor->GetUpdateCount() == 4);
    REQUIRE(companion->GetUpdateCount() == 2);
    REQUIRE(companion->GetLastFanOutShard() == anchor->GetLastFanOutShard());

    // into another shard: the old neighbourhood goes quiet
    moveAnchor(fixture.ShardCenter(1));
    REQUIRE(map.ShardOf(anchor) == 1);
    RequireTick(fixture, objects, TickMode::FanOut);
    REQUIRE(anchor->GetUpdateCount() == 5);
    REQUIRE(anchor->GetLastFanOutShard() >= 0);
    REQUIRE(companion->GetUpdateCount() == 2);

    // deactivated: no anchor left, nothing is planned or updated
    anchor->setActive(false);
    RequireTick(fixture, objects, TickMode::FanOut);
    REQUIRE(map.GetLastFanOutTickStats().Anchors == 0);
    REQUIRE(anchor->GetUpdateCount() == 5);

    // the formerly passive companion becomes the anchor
    companion->setActive(true);
    RequireTick(fixture, objects, TickMode::FanOut);
    REQUIRE(map.GetLastFanOutTickStats().Anchors == 1);
    REQUIRE(companion->GetUpdateCount() == 3);
    REQUIRE(companion->GetLastFanOutShard() >= 0);
    REQUIRE(anchor->GetUpdateCount() == 5);

    // taken out of the world entirely: stays alive, is never updated
    fixture.RemoveFromMap(companion);
    objects[1].InWorld = false;
    RequireTick(fixture, objects, TickMode::FanOut);
    REQUIRE(map.GetLastFanOutTickStats().Anchors == 0);
    REQUIRE(companion->GetUpdateCount() == 3);
}

TEST_CASE("Fan-out tick: an anchor queued for removal between ticks is neither planned nor updated", "[partition][tick]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* doomed = AddLoaded(fixture, fixture.ShardCenter(0), true);
    Position center = fixture.ShardCenter(0);
    TestWorldObject* neighbour = AddLoaded(fixture, center.GetPositionX() + 10.0f, center.GetPositionY() + 10.0f, false);
    TestWorldObject* survivor = AddLoaded(fixture, fixture.ShardCenter(3), true);
    ObjectGuid const doomedGuid = doomed->GetGUID();

    fixture.Tick();
    REQUIRE(doomed->GetUpdateCount() == 1);
    REQUIRE(neighbour->GetUpdateCount() == 1);
    REQUIRE(map.GetLastFanOutTickStats().Anchors == 2);

    // what a packet handler or another map-level system does between two ticks
    map.AddObjectToRemoveList(doomed);
    REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, doomed));
    REQUIRE_FALSE(doomed->IsInWorld());

    fixture.UpdateOnly();
    // still allocated during this Update (deleted at the barrier), but out of the world
    REQUIRE(fixture.IsAlive(doomedGuid));
    REQUIRE(doomed->GetUpdateCount() == 1);
    REQUIRE(map.GetLastFanOutTickStats().Anchors == 1);
    // nothing drives the neighbour's cell any more
    REQUIRE(neighbour->GetUpdateCount() == 1);
    REQUIRE(survivor->GetUpdateCount() == 2);
    REQUIRE(survivor->GetLastFanOutShard() >= 0);

    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(doomedGuid));

    fixture.Tick();
    REQUIRE(survivor->GetUpdateCount() == 3);
    REQUIRE(neighbour->GetUpdateCount() == 1);
    REQUIRE(map.GetLastFanOutTickStats().Anchors == 1);
}

TEST_CASE("Fan-out tick: an active object that removed itself before its turn has its cells skipped as on a serial tick", "[partition][tick]")
{
    // Two active objects 90 yards apart (visibility range 100): each one's cell lies in the other's
    // cell area. The armed one removes itself in its first Update(); a passive object 90 yards
    // further only lies in the armed one's area. The serial loop over m_activeNonPlayers (ordered by
    // address) skips an object that left the world before its turn: if the other anchor comes first,
    // its cell visit removes the armed one and the passive object is not updated this tick; if the
    // armed one comes first, its own visit still covers the passive object. The fan-out branch must
    // give the same result.
    for (bool fanOut : { true, false })
    {
        for (bool armedFirst : { false, true })
        {
            CAPTURE(fanOut, armedFirst);
            PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
            Map& map = fixture.GetMap();
            sMapPartitionMgr->SetForceDisabled(fixture.GetMapId(), !fanOut);

            Position const center = fixture.ShardCenter(0);
            Position const otherPos = center;
            Position const armedPos = Offset(center, 90.0f, 0.0f);
            Position const passivePos = Offset(center, 180.0f, 0.0f);
            CellArea const otherArea = Cell::CalculateCellArea(otherPos.GetPositionX(), otherPos.GetPositionY(), map.GetVisibilityRange());
            CellArea const armedArea = Cell::CalculateCellArea(armedPos.GetPositionX(), armedPos.GetPositionY(), map.GetVisibilityRange());
            CellCoord const armedCell = Trinity::ComputeCellCoord(armedPos.GetPositionX(), armedPos.GetPositionY());
            CellCoord const passiveCell = Trinity::ComputeCellCoord(passivePos.GetPositionX(), passivePos.GetPositionY());
            REQUIRE(otherArea.high_bound.x_coord >= armedCell.x_coord);
            REQUIRE(armedArea.high_bound.x_coord >= passiveCell.x_coord);
            REQUIRE(otherArea.high_bound.x_coord < passiveCell.x_coord);

            TestWorldObject* first = AddLoaded(fixture, otherPos, true);
            TestWorldObject* second = AddLoaded(fixture, armedPos, true);
            if (std::less<WorldObject*>()(second, first))
                std::swap(first, second);
            TestWorldObject* const armed = armedFirst ? first : second;
            TestWorldObject* const other = armedFirst ? second : first;
            if (armed->GetPositionX() != armedPos.GetPositionX())
            {
                // the addresses came out the other way round: swap the two positions
                fixture.RemoveFromMap(armed);
                fixture.RemoveFromMap(other);
                armed->TeleportRaw(armedPos.GetPositionX(), armedPos.GetPositionY());
                other->TeleportRaw(otherPos.GetPositionX(), otherPos.GetPositionY());
                REQUIRE(fixture.AddToMap(armed));
                REQUIRE(fixture.AddToMap(other));
            }
            TestWorldObject* passive = AddLoaded(fixture, passivePos, false);

            ObjectGuid const armedGuid = armed->GetGUID();
            std::atomic<uint32> removals{ 0 };
            armed->SetUpdateHook([&removals](TestWorldObject& self, uint32 /*diff*/)
            {
                if (!removals++)
                    self.GetMap()->AddObjectToRemoveList(&self);
            });

            uint32 const epochBefore = MapPartitioningTestAccess::GetFanOutEpoch(map);
            fixture.Tick();
            REQUIRE((MapPartitioningTestAccess::GetFanOutEpoch(map) != epochBefore) == fanOut);
            if (fanOut)
            {
                REQUIRE(map.GetLastFanOutTickStats().Anchors == 2);
                REQUIRE(map.GetLastFanOutTickStats().SlotsUsed == 1);
                REQUIRE(map.GetLastFanOutTickStats().SpilledAnchors == 0);
            }

            REQUIRE(removals == 1);
            REQUIRE_FALSE(fixture.IsAlive(armedGuid));
            REQUIRE(other->GetUpdateCount() == 1);
            REQUIRE(passive->GetUpdateCount() == (armedFirst ? 1u : 0u));

            // nothing covers the passive object any more
            fixture.Tick();
            REQUIRE(other->GetUpdateCount() == 2);
            REQUIRE(passive->GetUpdateCount() == (armedFirst ? 1u : 0u));
        }
    }
}

TEST_CASE("Fan-out tick: an object relocated across shards through Map::GameObjectRelocation stays owned by the slot that updates it", "[partition][tick]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    Position const from = fixture.ShardCenter(0);
    Position const to = fixture.ShardCenter(3);
    TestWorldObject* mover = AddLoaded(fixture, from, true);

    // recorded inside every update: is the mover safe for its own slot, and does that slot own its grid?
    std::atomic<int32> selfUnsafe{ -1 };
    std::atomic<int32> ownGridOwner{ -2 };
    mover->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        selfUnsafe = self.GetMap()->IsUnsafeForCurrentThreadToTouch(&self) ? 1 : 0;
        ownGridOwner = OwnerOfGridAt(*self.GetMap(), self.GetPositionX(), self.GetPositionY());
    });

    fixture.Tick();
    REQUIRE(mover->GetLastFanOutShard() >= 0);
    REQUIRE(selfUnsafe.load() == 0);
    REQUIRE(ownGridOwner.load() == mover->GetLastFanOutShard());

    // a cell-changing relocation is only queued: position and bookkeeping are untouched for now
    map.GameObjectRelocation(mover, to.GetPositionX(), to.GetPositionY(), 0.0f, 0.0f);
    REQUIRE(mover->GetPositionX() == from.GetPositionX());
    REQUIRE(mover->GetPositionY() == from.GetPositionY());

    // tick 2: planned and visited at the old position; the move is applied at the end of
    // Map::Update, the bookkeeping transfer is queued for the barrier
    fixture.UpdateOnly();
    REQUIRE(mover->GetUpdateCount() == 2);
    REQUIRE(mover->GetLastFanOutShard() >= 0);
    REQUIRE(selfUnsafe.load() == 0);
    REQUIRE(mover->GetPositionX() == to.GetPositionX());
    REQUIRE(mover->GetPositionY() == to.GetPositionY());
    REQUIRE(mover->IsInWorld());
    REQUIRE(map.GetPartitionIndexForObject(mover) == 3);
    REQUIRE(map.ShardOf(mover) == 0);

    // tick 3 without the barrier in between: bookkeeping and position disagree, which no longer
    // matters - ownership follows the registered cell, so the new place's slot owns it
    fixture.UpdateOnly();
    REQUIRE(mover->GetUpdateCount() == 3);
    REQUIRE(mover->GetLastFanOutShard() >= 0);
    REQUIRE(selfUnsafe.load() == 0);
    REQUIRE(ownGridOwner.load() == mover->GetLastFanOutShard());
    REQUIRE(mover->GetMaxConcurrentUpdates() == 1);

    // the barrier applies the transfer
    fixture.DelayedUpdateOnly();
    REQUIRE(map.ShardOf(mover) == 3);
    for (uint32 tick = 4; tick <= 6; ++tick)
    {
        CAPTURE(tick);
        fixture.Tick();
        REQUIRE(mover->GetUpdateCount() == tick);
        REQUIRE(mover->GetLastFanOutShard() >= 0);
        REQUIRE(selfUnsafe.load() == 0);
        REQUIRE(mover->GetMaxConcurrentUpdates() == 1);
    }
}

TEST_CASE("Fan-out tick: grid ownership is rebuilt for every fan-out tick and is not live outside the parallel phase", "[partition][tick]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 15;
    PartitionTestMap fixture(mapId, "2x2", 0);
    Map& map = fixture.GetMap();

    Position const firstHome = fixture.ShardCenter(1);
    Position const secondHome = fixture.ShardCenter(2);
    TestWorldObject* anchor = AddLoaded(fixture, firstHome, true);
    AddLoaded(fixture, secondHome, false);

    std::atomic<int32> slot{ -2 };
    std::atomic<int32> ownerFirst{ -2 };
    std::atomic<int32> ownerSecond{ -2 };
    std::atomic<uint32> epochSeen{ 0 };
    anchor->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        Map const& m = *self.GetMap();
        slot = CurrentSlot(m);
        ownerFirst = OwnerOfGridAt(m, firstHome.GetPositionX(), firstHome.GetPositionY());
        ownerSecond = OwnerOfGridAt(m, secondHome.GetPositionX(), secondHome.GetPositionY());
        epochSeen = MapPartitioningTestAccess::GetFanOutEpoch(m);
    });

    REQUIRE_FALSE(MapPartitioningTestAccess::IsFanOutOwnershipLive(map));
    uint32 const epoch0 = MapPartitioningTestAccess::GetFanOutEpoch(map);

    fixture.Tick();
    REQUIRE(slot.load() >= 0);
    REQUIRE(ownerFirst.load() == slot.load());
    REQUIRE(ownerSecond.load() == -1);
    REQUIRE(epochSeen.load() == epoch0 + 1);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsFanOutOwnershipLive(map));
    GridCoord const firstGrid = PartitionTestMap::GridAt(firstHome);
    REQUIRE_FALSE(map.GetFanOutGridOwner(firstGrid.x_coord, firstGrid.y_coord).has_value());

    // moved between ticks: the next plan owns the new place and forgets the old one
    fixture.RemoveFromMap(anchor);
    anchor->TeleportRaw(secondHome.GetPositionX() + 20.0f, secondHome.GetPositionY());
    REQUIRE(fixture.AddToMap(anchor));
    fixture.Tick();
    REQUIRE(epochSeen.load() == epoch0 + 2);
    REQUIRE(ownerFirst.load() == -1);
    REQUIRE(ownerSecond.load() == slot.load());

    // a serial tick (kill-switch) builds no ownership and leaves the epoch alone
    sMapPartitionMgr->SetForceDisabled(mapId, true);
    fixture.Tick();
    REQUIRE(slot.load() == TestWorldObject::NoFanOutShard);
    REQUIRE(ownerSecond.load() == -1);
    REQUIRE(MapPartitioningTestAccess::GetFanOutEpoch(map) == epoch0 + 2);
    REQUIRE(anchor->GetUpdateCount() == 3);

    sMapPartitionMgr->SetForceDisabled(mapId, false);
    fixture.Tick();
    REQUIRE(epochSeen.load() == epoch0 + 3);
    REQUIRE(ownerSecond.load() == slot.load());
    REQUIRE(anchor->GetLastFanOutShard() == slot.load());
}

TEST_CASE("Fan-out tick: overlapping cell areas of several anchors form one component visited once by one task", "[partition][tick]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    Position const center = fixture.ShardCenter(1);

    // five anchors within 60 yards of each other: every one's cell area contains all the others
    std::vector<Tracked> objects;
    for (uint32 i = 0; i < 5; ++i)
        objects.push_back(Track(AddLoaded(fixture, center.GetPositionX() + 12.0f * float(i), center.GetPositionY() + 9.0f * float(i), true), i));

    for (uint32 i = 0; i < 6; ++i)
        objects.push_back(Track(AddLoaded(fixture, center.GetPositionX() - 20.0f * float(i), center.GetPositionY() + 15.0f * float(i), false), 5 + i));

    for (uint32 tick = 1; tick <= 5; ++tick)
    {
        CAPTURE(tick);
        RequireTick(fixture, objects, TickMode::FanOut);
        Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
        REQUIRE(stats.Anchors == 5);
        REQUIRE(stats.Components == 1);
        REQUIRE(stats.LargestComponentAnchors == 5);
        REQUIRE(stats.SlotsUsed == 1);
        std::thread::id const worker = objects[0].Object->GetLastUpdateThread();
        int32 const slot = objects[0].Object->GetLastFanOutShard();
        REQUIRE(slot >= 0);
        for (Tracked const& tracked : objects)
        {
            REQUIRE(tracked.Object->GetUpdateCount() == tick);
            REQUIRE(tracked.Object->GetMaxConcurrentUpdates() == 1);
            REQUIRE(tracked.Object->GetLastFanOutShard() == slot);
            // one task per slot: the whole component runs on a single thread
            REQUIRE(tracked.Object->GetLastUpdateThread() == worker);
        }
    }
}

TEST_CASE("Fan-out tick: a kill-switch flipped by a slot task during the tick takes effect at the next Map::Update", "[partition][tick]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 16;
    PartitionTestMap fixture(mapId, "2x2", 0);
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    EdgeFrame frame(fixture, 0);
    std::thread::id const mainThread = fixture.GetMainThread();

    std::atomic<bool> flipTo{ true };
    std::atomic<uint32> flips{ 0 };
    TestWorldObject* flipper = AddLoaded(fixture, fixture.ShardCenter(0), true);
    flipper->SetUpdateHook([&flipTo, &flips, mapId](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        // what a GM command landing mid-tick amounts to; MapPartitionMgr is internally locked
        if (sMapPartitionMgr->IsForceDisabled(mapId) != flipTo.load())
        {
            sMapPartitionMgr->SetForceDisabled(mapId, flipTo.load());
            ++flips;
        }
    });

    std::vector<TestWorldObject*> anchors = { flipper };
    for (uint32 shard = 1; shard < shardCount; ++shard)
        anchors.push_back(AddLoaded(fixture, fixture.ShardCenter(shard), true));

    anchors.push_back(AddLoaded(fixture, frame.At(40.0f, 10.0f), true));
    TestWorldObject* linePassive = AddLoaded(fixture, frame.At(-40.0f, 10.0f), false);

    // tick 1: the switch is engaged from inside a slot task; the tick already latched "fan out"
    fixture.Tick();
    REQUIRE(flips.load() == 1);
    REQUIRE(sMapPartitionMgr->IsForceDisabled(mapId));
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(map.GetLastFanOutTickStats().Anchors == anchors.size());
    for (TestWorldObject* obj : anchors)
    {
        REQUIRE(obj->GetUpdateCount() == 1);
        REQUIRE(obj->GetLastFanOutShard() >= 0);
    }

    REQUIRE(linePassive->GetUpdateCount() == 1);
    REQUIRE(linePassive->GetLastFanOutShard() == anchors.back()->GetLastFanOutShard());
    uint32 const epochAfterFirst = MapPartitioningTestAccess::GetFanOutEpoch(map);

    // tick 2: serial. The hook (now on the calling thread) releases the switch again, which
    // must not turn the rest of this tick into a fan-out either.
    flipTo = false;
    fixture.Tick();
    REQUIRE(flips.load() == 2);
    REQUIRE_FALSE(sMapPartitionMgr->IsForceDisabled(mapId));
    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(MapPartitioningTestAccess::GetFanOutEpoch(map) == epochAfterFirst);
    for (TestWorldObject* obj : anchors)
    {
        REQUIRE(obj->GetUpdateCount() == 2);
        REQUIRE(obj->GetLastUpdateThread() == mainThread);
        REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    }

    REQUIRE(linePassive->GetUpdateCount() == 2);

    // tick 3: fanned out again
    fixture.Tick();
    REQUIRE(flips.load() == 2);
    REQUIRE_FALSE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(MapPartitioningTestAccess::GetFanOutEpoch(map) == epochAfterFirst + 1);
    for (TestWorldObject* obj : anchors)
    {
        REQUIRE(obj->GetUpdateCount() == 3);
        REQUIRE(obj->GetLastFanOutShard() >= 0);
    }

    REQUIRE(linePassive->GetUpdateCount() == 3);
}

TEST_CASE("Fan-out tick: objects spawned by a slot task join the tick cycle without being updated twice", "[partition][tick]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    // grid centres: a search radius around them never leaves the spawner's owned grids
    GridCoord const homeGrid = PartitionTestMap::GridAt(fixture.ShardCenter(0));
    GridCoord const abroadGrid = PartitionTestMap::GridAt(fixture.ShardCenter(3));
    Position const home = PartitionTestMap::GridCenter(homeGrid.x_coord, homeGrid.y_coord);
    Position const abroad = PartitionTestMap::GridCenter(abroadGrid.x_coord, abroadGrid.y_coord);

    std::atomic<TestWorldObject*> spawnedHome{ nullptr };
    std::atomic<TestWorldObject*> spawnedAbroad{ nullptr };
    std::atomic<int32> homeInWorldAtOnce{ -1 };
    std::atomic<int32> abroadInWorldAtOnce{ -1 };
    std::atomic<int32> homeWouldDefer{ -1 };
    std::atomic<int32> abroadWouldDefer{ -1 };
    std::atomic<bool> spawn{ true };

    TestWorldObject* spawner = AddLoaded(fixture, home, true);
    TestWorldObject* abroadAnchor = AddLoaded(fixture, abroad, true);
    spawner->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (!spawn.exchange(false))
            return;

        // in a grid this slot owns, with every grid of a search around it owned too: inserted right away
        float const homeX = home.GetPositionX() + 5.0f;
        float const homeY = home.GetPositionY() + 5.0f;
        homeWouldDefer = self.GetMap()->WouldDeferAddToMapAt(homeX, homeY) ? 1 : 0;
        TestWorldObject* nearby = fixture.CreateObject(homeX, homeY, false);
        fixture.AddToMap(nearby);
        homeInWorldAtOnce = nearby->IsInWorld() ? 1 : 0;
        spawnedHome = nearby;

        // another slot's grid: must wait for the serial barrier
        float const abroadX = abroad.GetPositionX() + 5.0f;
        float const abroadY = abroad.GetPositionY() + 5.0f;
        abroadWouldDefer = self.GetMap()->WouldDeferAddToMapAt(abroadX, abroadY) ? 1 : 0;
        TestWorldObject* remote = fixture.CreateObject(abroadX, abroadY, false);
        fixture.AddToMap(remote);
        abroadInWorldAtOnce = remote->IsInWorld() ? 1 : 0;
        spawnedAbroad = remote;
    });

    fixture.UpdateOnly();
    TestWorldObject* nearby = spawnedHome.load();
    TestWorldObject* remote = spawnedAbroad.load();
    REQUIRE(nearby != nullptr);
    REQUIRE(remote != nullptr);
    REQUIRE(homeWouldDefer.load() == 0);
    REQUIRE(abroadWouldDefer.load() == 1);
    REQUIRE(homeInWorldAtOnce.load() == 1);
    REQUIRE(abroadInWorldAtOnce.load() == 0);
    REQUIRE(nearby->IsInWorld());
    REQUIRE(map.ShardOf(nearby) == 0);
    // it appeared in a cell that was being visited: at most one update in its first tick
    uint32 const nearbyFirstTick = nearby->GetUpdateCount();
    REQUIRE(nearbyFirstTick <= 1);
    REQUIRE_FALSE(remote->IsInWorld());
    REQUIRE(remote->GetUpdateCount() == 0);
    REQUIRE(MapPartitioningTestAccess::IsPendingDeferredAdd(map, remote));

    fixture.DelayedUpdateOnly();
    REQUIRE(remote->IsInWorld());
    REQUIRE(map.ShardOf(remote) == 3);
    REQUIRE(remote->GetUpdateCount() == 0);
    REQUIRE(MapPartitioningTestAccess::GetPendingDeferredAddCount(map) == 0);

    for (uint32 tick = 1; tick <= 4; ++tick)
    {
        CAPTURE(tick);
        fixture.Tick();
        REQUIRE(nearby->GetUpdateCount() == nearbyFirstTick + tick);
        REQUIRE(nearby->GetLastFanOutShard() == spawner->GetLastFanOutShard());
        REQUIRE(nearby->GetLastUpdateThread() == spawner->GetLastUpdateThread());
        REQUIRE(remote->GetUpdateCount() == tick);
        REQUIRE(remote->GetLastFanOutShard() == abroadAnchor->GetLastFanOutShard());
        REQUIRE(remote->GetLastUpdateThread() == abroadAnchor->GetLastUpdateThread());
        REQUIRE(nearby->GetMaxConcurrentUpdates() == 1);
        REQUIRE(remote->GetMaxConcurrentUpdates() == 1);
    }
}
