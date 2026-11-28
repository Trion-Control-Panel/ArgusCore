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

// Fan-out benchmark, hidden ([.bench]): run with `tests "[.bench]"`. Two layouts (anchors dispersed
// over the map / all in one place), CPU-burning update hooks, each with fan-out and with the kill
// switch engaged as the serial baseline. Prints tick-time percentiles and the round 10 tick stats.

#include "tc_catch2.h"

#include "PartitionTestFixture.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace
{
    using Clock = std::chrono::steady_clock;

    uint64 ReadProcStatus(char const* key)
    {
        std::ifstream status("/proc/self/status");
        std::string line;
        std::string prefix = std::string(key) + ":";
        while (std::getline(status, line))
            if (line.compare(0, prefix.size(), prefix) == 0)
                return std::stoull(line.substr(prefix.size()));
        return 0;
    }

    void Burn(std::chrono::microseconds duration)
    {
        Clock::time_point end = Clock::now() + duration;
        volatile uint64 sink = 0;
        while (Clock::now() < end)
            for (uint32 i = 0; i < 64; ++i)
                sink = sink * 31 + i;
    }

    double Percentile(std::vector<double> values, double p)
    {
        if (values.empty())
            return 0.0;
        std::sort(values.begin(), values.end());
        size_t index = std::min(values.size() - 1, size_t(p * double(values.size() - 1) + 0.5));
        return values[index];
    }

    struct BenchConfig
    {
        char const* Name;
        bool Dispersed;
        bool FanOut;
        uint32 Anchors = 48;
        uint32 PassivePerAnchor = 15;
        std::chrono::microseconds BurnPerUpdate{ 10 };
        uint32 WarmupTicks = 5;
        uint32 Ticks = 100;
    };

    void RunBench(BenchConfig const& config)
    {
        uint32 const mapId = PartitionTestMap::FirstMapId + 40;
        uint64 const threadsBefore = ReadProcStatus("Threads");
        uint64 const rssBefore = ReadProcStatus("VmRSS");

        std::vector<double> tickMs;
        double parallelSum = 0.0, busySum = 0.0, serialSum = 0.0, componentsSum = 0.0, slotsSum = 0.0, deferredSum = 0.0;
        uint64 deferredAgeMax = 0, deferredAgeSum = 0;
        uint32 measured = 0;
        uint64 threadsDuring = 0, rssDuring = 0;
        {
            PartitionTestMap fixture(mapId, "4x4", 0);
            Map& map = fixture.GetMap();
            sMapPartitionMgr->SetForceDisabled(mapId, !config.FanOut);

            std::vector<TestWorldObject*> objects;
            for (uint32 i = 0; i < config.Anchors; ++i)
            {
                Position center;
                if (config.Dispersed)
                    center = PartitionTestMap::GridCenter(6 + 7 * (i % 8), 6 + 7 * (i / 8 % 8));
                else
                    center = Position(PartitionTestMap::GridCenter(20, 20).GetPositionX() + float(i % 7) * 25.0f,
                        PartitionTestMap::GridCenter(20, 20).GetPositionY() + float(i / 7) * 25.0f, 0.0f, 0.0f);

                TestWorldObject* anchor = fixture.AddObject(center, true);
                anchor->SetUpdateHook([&config](TestWorldObject& self, uint32 /*diff*/)
                {
                    Burn(config.BurnPerUpdate);
                    // one cross-context-style deferral per anchor and tick, as guards produce in production
                    if (self.GetMap()->CurrentFanOutShardForThisMap())
                        self.GetMap()->AddFarSpellCallback([](Map*) { });
                });
                objects.push_back(anchor);
                for (uint32 p = 0; p < config.PassivePerAnchor; ++p)
                {
                    float dx = float(int32(p * 37 % 160) - 80);
                    float dy = float(int32(p * 53 % 160) - 80);
                    TestWorldObject* passive = fixture.AddObject(center.GetPositionX() + dx, center.GetPositionY() + dy, false);
                    passive->SetUpdateHook([&config](TestWorldObject& /*self*/, uint32 /*diff*/) { Burn(config.BurnPerUpdate); });
                    objects.push_back(passive);
                }
            }

            for (uint32 tick = 0; tick < config.WarmupTicks + config.Ticks; ++tick)
            {
                Clock::time_point start = Clock::now();
                fixture.Tick();
                double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
                if (tick < config.WarmupTicks)
                    continue;

                tickMs.push_back(ms);
                if (config.FanOut)
                {
                    Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
                    uint64 busy = 0;
                    for (uint64 slot : stats.SlotMicros)
                        busy += slot;
                    parallelSum += double(stats.ParallelMicros);
                    busySum += double(busy);
                    serialSum += double(stats.PrepareMicros + stats.SerialTailMicros);
                    componentsSum += stats.Components;
                    slotsSum += stats.SlotsUsed;
                    deferredSum += stats.DeferredFromWorkers;
                    deferredAgeSum += stats.DeferredMaxAgeMicros;
                    deferredAgeMax = std::max(deferredAgeMax, stats.DeferredMaxAgeMicros);
                    REQUIRE(stats.ForeignCellAccesses == 0);
                }
                ++measured;
            }

            threadsDuring = ReadProcStatus("Threads");
            rssDuring = ReadProcStatus("VmRSS");
            for (TestWorldObject* obj : objects)
                REQUIRE(obj->GetUpdateCount() == config.WarmupTicks + config.Ticks);
        }

        uint64 const threadsAfterMap = ReadProcStatus("Threads");
        PartitionTestMap::ReleaseSharedWorkerPool();
        uint64 const threadsAfterRelease = ReadProcStatus("Threads");
        uint64 const rssAfterRelease = ReadProcStatus("VmRSS");

        double const n = measured ? double(measured) : 1.0;
        std::printf("\n[bench] %-28s objects=%u burn=%lldus ticks=%u pool_threads=%u\n", config.Name,
            config.Anchors * (1 + config.PassivePerAnchor), (long long)config.BurnPerUpdate.count(), measured,
            MapPartitionMgr::GetWorkerThreadBudget());
        std::printf("[bench]   tick ms   p50=%.3f p95=%.3f p99=%.3f max=%.3f\n", Percentile(tickMs, 0.50), Percentile(tickMs, 0.95),
            Percentile(tickMs, 0.99), Percentile(tickMs, 1.0));
        if (config.FanOut)
        {
            std::printf("[bench]   parallel_us(avg)=%.1f slot_busy_us(avg)=%.1f utilization(busy/parallel)=%.2f serial_phase_us(prepare+tail, avg)=%.1f\n",
                parallelSum / n, busySum / n, parallelSum > 0.0 ? busySum / parallelSum : 0.0, serialSum / n);
            std::printf("[bench]   components(avg)=%.1f slots_used(avg)=%.1f deferred_from_workers(avg)=%.1f deferred_max_age_us(avg)=%.1f max=%llu\n",
                componentsSum / n, slotsSum / n, deferredSum / n, double(deferredAgeSum) / n, (unsigned long long)deferredAgeMax);
        }
        std::printf("[bench]   threads before=%llu during=%llu after_map=%llu after_pool_release=%llu\n", (unsigned long long)threadsBefore,
            (unsigned long long)threadsDuring, (unsigned long long)threadsAfterMap, (unsigned long long)threadsAfterRelease);
        std::printf("[bench]   VmRSS kB before=%llu during=%llu after_pool_release=%llu\n", (unsigned long long)rssBefore,
            (unsigned long long)rssDuring, (unsigned long long)rssAfterRelease);
        std::fflush(stdout);
    }
}

TEST_CASE("Bench: dispersed and concentrated layouts with fan-out and with the serial baseline", "[partition-hidden][.bench]")
{
    PartitionTestMap::ReleaseSharedWorkerPool();
    RunBench({ "dispersed fan-out", true, true });
    RunBench({ "dispersed serial baseline", true, false });
    RunBench({ "concentrated fan-out", false, true });
    RunBench({ "concentrated serial baseline", false, false });
}
