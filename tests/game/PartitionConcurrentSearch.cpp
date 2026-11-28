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

// MP-045 / MP-076: grid searches of one component that cross a layout partition line, while a
// second component close by (separated only by the 3-grid unowned gap) summons, removes and moves
// objects in its own region every tick on another slot. Run it under TSan to catch the races the
// counters cannot see.

#include "tc_catch2.h"

#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "PartitionTestFixture.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <list>
#include <unordered_map>
#include <vector>

namespace
{
    constexpr uint32 Row = 20;
    constexpr uint32 GridA = 31; // just west of the 2x2 layout's x = 0 partition line
    constexpr uint32 GridB = 37; // A's footprint is grids 30..32, B's 36..38: 33 to 35 are unowned (FANOUT_GAP_GRIDS = 3)

    // Accepts every game object within range, and reads a bit of its state on the way.
    struct InRangeCheck
    {
        WorldObject const* Source;
        float Range;
        uint64 StateSeen = 0;

        bool operator()(GameObject* go)
        {
            StateSeen += uint64(go->GetPositionX() != 0.0f) + go->GetEntry();
            return Source->IsWithinDist2d(go, Range);
        }
    };

    struct ScenarioResult
    {
        // [tick][searcher] -> sorted labels of the static objects found
        std::vector<std::vector<std::vector<uint32>>> Found;
        std::vector<uint32> UpdateCounts; // per label
        std::vector<float> StaticX;       // per label, at creation
        uint32 FanOutTicks = 0;
        uint32 MinSlotsUsed = 0xFFFFFFFF;
        uint32 MaxComponents = 0;
        uint32 ForeignCellAccesses = 0;
        uint32 SuppressedGridLoads = 0;
        uint32 Overlaps = 0;
        uint32 Summoned = 0;
        uint32 Removed = 0;
        uint32 Moved = 0;
        uint32 Unlabelled = 0; // objects found that were not static (B's summons must never be seen)
    };

    // Waits up to `budget` for the other side of the overlap probe, counting whether it was seen.
    void OverlapProbe(std::atomic<uint32>& mine, std::atomic<uint32>& theirs, std::atomic<uint32>& overlaps, std::chrono::microseconds budget)
    {
        mine.store(1);
        auto deadline = std::chrono::steady_clock::now() + budget;
        while (std::chrono::steady_clock::now() < deadline)
        {
            if (theirs.load())
            {
                ++overlaps;
                break;
            }
            std::this_thread::yield();
        }
        // give the other side the same chance to see us
        auto linger = std::chrono::steady_clock::now() + std::chrono::microseconds(200);
        while (std::chrono::steady_clock::now() < linger)
            std::this_thread::yield();
        mine.store(0);
    }

    ScenarioResult RunScenario(bool fanOut, uint32 ticks)
    {
        ScenarioResult result;
        // minPopulationForFanout 1 with no players: the identical map never fans out
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 7, "2x2", fanOut ? 0 : 1);
        Map& map = fixture.GetMap();

        // every grid of A's footprint is loaded, so searches see the same cells on both runs
        for (uint32 gx = GridA - 1; gx <= GridA + 1; ++gx)
            for (uint32 gy = Row - 1; gy <= Row + 1; ++gy)
                map.LoadGrid(PartitionTestMap::GridCenter(gx, gy).GetPositionX(), PartitionTestMap::GridCenter(gx, gy).GetPositionY());

        Position const aPos = PartitionTestMap::GridCenter(GridA, Row);
        Position const bPos = PartitionTestMap::GridCenter(GridB, Row);

        // static, labelled objects on both sides of the partition line
        std::unordered_map<ObjectGuid, uint32> labels;
        std::vector<TestWorldObject*> statics;
        for (float dx = -480.0f; dx <= 720.0f; dx += 60.0f)
        {
            for (float dy = -300.0f; dy <= 300.0f; dy += 100.0f)
            {
                TestWorldObject* obj = fixture.AddObject(aPos.GetPositionX() + dx, aPos.GetPositionY() + dy, false);
                labels.emplace(obj->GetGUID(), uint32(statics.size()));
                statics.push_back(obj);
                result.StaticX.push_back(obj->GetPositionX());
            }
        }
        // moved by A every tick back and forth across x = 0
        TestWorldObject* mover = fixture.AddObject(-20.0f, aPos.GetPositionY() + 50.0f, false);
        labels.emplace(mover->GetGUID(), uint32(statics.size()));
        statics.push_back(mover);
        result.StaticX.push_back(0.0f);
        REQUIRE(fixture.ShardAt(-20.0f, aPos.GetPositionY()) != fixture.ShardAt(20.0f, aPos.GetPositionY()));

        TestWorldObject* anchorA = fixture.AddObject(aPos, true);
        TestWorldObject* anchorB = fixture.AddObject(bPos, true);

        // searchers: inside A's 100 yard visit area, radii up to a full grid
        float const radii[] = { 40.0f, 150.0f, 300.0f, 450.0f, SIZE_OF_GRIDS, SIZE_OF_GRIDS };
        float const offsets[][2] = { { 0.0f, 0.0f }, { 60.0f, 20.0f }, { 80.0f, -40.0f }, { -60.0f, 30.0f }, { 90.0f, 10.0f }, { -90.0f, -10.0f } };
        std::vector<TestWorldObject*> searchers;
        for (uint32 i = 0; i < std::size(radii); ++i)
            searchers.push_back(fixture.AddObject(aPos.GetPositionX() + offsets[i][0], aPos.GetPositionY() + offsets[i][1], false));

        result.Found.assign(ticks, std::vector<std::vector<uint32>>(searchers.size()));
        uint32 currentTick = 0;
        std::atomic<uint32> unlabelled{ 0 };
        for (uint32 i = 0; i < searchers.size(); ++i)
        {
            float const radius = radii[i];
            searchers[i]->SetUpdateHook([&, i, radius](TestWorldObject& self, uint32 /*diff*/)
            {
                std::list<GameObject*> found;
                InRangeCheck check{ &self, radius };
                Trinity::GameObjectListSearcher searcher(&self, found, check);
                Cell::VisitAllObjects(&self, searcher, radius);

                std::vector<uint32>& out = result.Found[currentTick][i];
                out.clear();
                for (GameObject* go : found)
                {
                    auto itr = labels.find(go->GetGUID());
                    if (itr == labels.end())
                    {
                        // a searcher itself or an anchor is fine; anything else came from B
                        if (go != anchorA && std::find(searchers.begin(), searchers.end(), go) == searchers.end())
                            ++unlabelled;
                        continue;
                    }
                    out.push_back(itr->second);
                }
                std::sort(out.begin(), out.end());
            });
        }

        std::atomic<uint32> inA{ 0 };
        std::atomic<uint32> inB{ 0 };
        std::atomic<uint32> overlaps{ 0 };
        anchorA->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            float const x = (currentTick % 2) ? 20.0f : -20.0f;
            self.GetMap()->GameObjectRelocation(mover, x, mover->GetPositionY(), 0.0f, 0.0f);
            if (fanOut)
                OverlapProbe(inA, inB, overlaps, std::chrono::microseconds(3000));
        });

        // B's churn, deterministic: summons, removals and moves inside its own grid
        std::vector<TestWorldObject*> summons;
        uint32 churn = 0;
        anchorB->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            Map* bMap = self.GetMap();
            for (uint32 n = 0; n < 2; ++n)
            {
                ++churn;
                float ox = float(int32(churn * 37 % 160) - 80);
                float oy = float(int32(churn * 53 % 160) - 80);
                TestWorldObject* summon = fixture.CreateObject(bPos.GetPositionX() + ox, bPos.GetPositionY() + oy, false);
                fixture.AddToMap(summon);
                summons.push_back(summon);
                ++result.Summoned;
            }

            if (summons.size() > 5)
            {
                bMap->AddObjectToRemoveList(summons.front());
                summons.erase(summons.begin());
                ++result.Removed;
            }

            TestWorldObject* moved = summons[churn % summons.size()];
            bMap->GameObjectRelocation(moved, bPos.GetPositionX() + float(int32(churn * 29 % 150) - 75),
                bPos.GetPositionY() + float(int32(churn * 31 % 150) - 75), 0.0f, 0.0f);
            ++result.Moved;

            if (fanOut)
                OverlapProbe(inB, inA, overlaps, std::chrono::microseconds(3000));
        });

        for (currentTick = 0; currentTick < ticks; ++currentTick)
        {
            fixture.Tick();
            if (fanOut)
            {
                Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
                ++result.FanOutTicks;
                result.MinSlotsUsed = std::min(result.MinSlotsUsed, stats.SlotsUsed);
                result.MaxComponents = std::max(result.MaxComponents, stats.Components);
                result.ForeignCellAccesses += stats.ForeignCellAccesses;
                result.SuppressedGridLoads += stats.SuppressedGridLoads;
            }
        }

        result.Overlaps = overlaps.load();
        result.Unlabelled = unlabelled.load();
        for (TestWorldObject* obj : statics)
            result.UpdateCounts.push_back(obj->GetUpdateCount());

        // the summons were really added synchronously on B's slot (no deferral) and are in world
        for (TestWorldObject* summon : summons)
            REQUIRE(summon->IsInWorld());
        for (TestWorldObject* searcher : searchers)
            REQUIRE(searcher->GetUpdateCount() == ticks);
        return result;
    }

    void CompareRuns(uint32 ticks)
    {
        ScenarioResult parallel = RunScenario(true, ticks);
        ScenarioResult serial = RunScenario(false, ticks);

        REQUIRE(parallel.FanOutTicks == ticks);
        REQUIRE(parallel.MinSlotsUsed >= 2);
        REQUIRE(parallel.MaxComponents == 2);
        REQUIRE(parallel.ForeignCellAccesses == 0);
        REQUIRE(parallel.SuppressedGridLoads == 0);
        // the two components really ran at the same time at least sometimes
        REQUIRE(parallel.Overlaps > 0);
        REQUIRE(parallel.Unlabelled == 0);
        REQUIRE(serial.Unlabelled == 0);

        REQUIRE(parallel.Summoned == serial.Summoned);
        REQUIRE(parallel.Removed == serial.Removed);
        REQUIRE(parallel.Moved == serial.Moved);
        REQUIRE(parallel.UpdateCounts == serial.UpdateCounts);

        bool sawWest = false;
        bool sawEast = false;
        for (uint32 tick = 0; tick < ticks; ++tick)
        {
            for (uint32 i = 0; i < parallel.Found[tick].size(); ++i)
            {
                CAPTURE(tick, i);
                REQUIRE(parallel.Found[tick][i] == serial.Found[tick][i]);
                for (uint32 label : parallel.Found[tick][i])
                {
                    if (parallel.StaticX[label] < 0.0f)
                        sawWest = true;
                    else if (parallel.StaticX[label] > 0.0f)
                        sawEast = true;
                }
            }
        }
        // the full-grid searches reached across the partition line
        REQUIRE(sawWest);
        REQUIRE(sawEast);
    }
}

TEST_CASE("Concurrent search: cross-partition-line searches next to a churning component match the serial run", "[partition][search]")
{
    CompareRuns(40);
}

TEST_CASE("Concurrent search: long run of cross-partition-line searches next to a churning component", "[partition-hidden][search][.stress]")
{
    CompareRuns(1500);
}
