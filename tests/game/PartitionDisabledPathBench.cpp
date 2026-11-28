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

// MP-082 benchmark, hidden ([.bench]): cost of the partitioning hooks on maps that do not fan out.
// Compares an unpartitioned map ("1x1") with an opted-in map below its fan-out threshold, both running
// the serial update, and prints the cost of a search and of the thread_local test Map::Visit adds.

#include "tc_catch2.h"

#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "PartitionTestFixture.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <list>
#include <vector>

namespace
{
    using Clock = std::chrono::steady_clock;

    struct AnyInRange
    {
        WorldObject const* Source;
        float Range;
        bool operator()(GameObject* go) const { return Source->IsWithinDist2d(go, Range); }
    };

    struct DisabledPathResult
    {
        double SearchNanos = 0.0;
        double TickMicrosP50 = 0.0;
        double UpdateMicrosP50 = 0.0;
        size_t Found = 0;
    };

    DisabledPathResult RunDisabledPath(std::string_view layout, uint32 minPopulation, uint32 objectCount = 400, uint32 activeEvery = 50)
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId, layout, minPopulation);
        Position const center = PartitionTestMap::GridCenter(32, 32);

        std::vector<TestWorldObject*> objects;
        for (uint32 i = 0; i < objectCount; ++i)
        {
            float const x = center.GetPositionX() + float(i % 20) * 4.0f - 40.0f;
            float const y = center.GetPositionY() + float(i / 20) * 4.0f - 40.0f;
            objects.push_back(fixture.AddObject(x, y, i % activeEvery == 0));
        }

        // searches from the main thread, as serial code does
        TestWorldObject* source = objects[210];
        constexpr uint32 searches = 20000;
        size_t found = 0;
        Clock::time_point const searchStart = Clock::now();
        for (uint32 i = 0; i < searches; ++i)
        {
            std::list<GameObject*> list;
            AnyInRange check{ source, 30.0f };
            Trinity::GameObjectListSearcher searcher(source, list, check);
            Cell::VisitAllObjects(source, searcher, 30.0f);
            found += list.size();
        }
        double const searchNanos = double(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - searchStart).count()) / searches;

        std::vector<double> ticks;
        std::vector<double> updates;
        for (uint32 i = 0; i < 300; ++i)
        {
            Clock::time_point const start = Clock::now();
            fixture.UpdateOnly(1);
            Clock::time_point const mid = Clock::now();
            fixture.DelayedUpdateOnly(1);
            ticks.push_back(double(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count()) / 1000.0);
            updates.push_back(double(std::chrono::duration_cast<std::chrono::nanoseconds>(mid - start).count()) / 1000.0);
        }
        std::sort(ticks.begin(), ticks.end());
        std::sort(updates.begin(), updates.end());
        return { searchNanos, ticks[ticks.size() / 2], updates[updates.size() / 2], found / searches };
    }

    struct Context
    {
        void const* Map;
        uint32 Slot;
    };
    thread_local Optional<Context> t_benchContext;
}

TEST_CASE("MP-082 cost of the partitioning hooks on maps that do not fan out", "[partition-hidden][.bench][mp082]")
{
    DisabledPathResult const plain = RunDisabledPath("1x1", 0);
    DisabledPathResult const idle = RunDisabledPath("4x4", 1000000);
    CHECK(plain.Found == idle.Found);
    for (auto [count, every] : { std::pair<uint32, uint32>{ 211, 1000 }, { 400, 1000 }, { 400, 10 } })
    {
        DisabledPathResult const a = RunDisabledPath("1x1", 0, count, every);
        DisabledPathResult const b = RunDisabledPath("4x4", 1000000, count, every);
        std::printf("MP-082 %u objects, %u active: Update p50 1x1 %.1f us, 4x4 idle %.1f us\n", count, (count + every - 1) / every,
            a.UpdateMicrosP50, b.UpdateMicrosP50);
    }

    // The test Map::Visit adds on every cell visit off a worker: a thread_local optional read and a branch.
    constexpr uint64 iterations = 200000000;
    void const* volatile self = &iterations;
    uint64 hits = 0;
    Clock::time_point const start = Clock::now();
    for (uint64 i = 0; i < iterations; ++i)
    {
        std::atomic_signal_fence(std::memory_order_seq_cst); // fresh thread_local read per iteration, as in Map::Visit
        if (t_benchContext && t_benchContext->Map == self) [[unlikely]]
            ++hits;
    }
    double const checkNanos = double(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count()) / double(iterations);
    CHECK(hits == 0);

    std::printf("MP-082 unpartitioned map      : search(30yd, %zu found) %.1f ns, tick p50 %.1f us (Update %.1f)\n", plain.Found,
        plain.SearchNanos, plain.TickMicrosP50, plain.UpdateMicrosP50);
    std::printf("MP-082 4x4 map below threshold: search(30yd, %zu found) %.1f ns, tick p50 %.1f us (Update %.1f)\n", idle.Found,
        idle.SearchNanos, idle.TickMicrosP50, idle.UpdateMicrosP50);
    std::printf("MP-082 thread_local context test: %.2f ns per check\n", checkNanos);
}
