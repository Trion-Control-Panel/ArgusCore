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

// Serial versus fan-out equivalence: the same seeded scenario (clusters of anchors and passive
// objects, some straddling partition lines, objects moving and reading their neighbours) is run
// once with fan-out and once on an identical map that never fans out; per-object update counts,
// the state the hooks computed and the final positions must be identical.
//
// The hooks are written to be independent of the update ORDER inside a tick (which legitimately
// differs between two runs: m_activeNonPlayers is ordered by pointer): they read their neighbours'
// state and positions as of the end of the previous tick, snapshotted on the main thread.

#include "tc_catch2.h"

#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "PartitionTestFixture.h"
#include <list>
#include <random>
#include <unordered_map>
#include <vector>

namespace
{
    struct Snapshot
    {
        uint64 State = 0;
        float X = 0.0f;
        float Y = 0.0f;
    };

    struct Outcome
    {
        std::vector<uint32> UpdateCounts;
        std::vector<uint64> States;
        std::vector<float> X;
        std::vector<float> Y;
        uint32 FanOutTicks = 0;
        uint32 MinSlotsUsed = 0xFFFFFFFF;
        uint32 MaxComponents = 0;
        uint32 ForeignCellAccesses = 0;
        uint32 Spilled = 0;
    };

    // Selects neighbours by their previous-tick position.
    struct PreviousPositionCheck
    {
        std::unordered_map<ObjectGuid, uint32> const* Labels;
        std::vector<Snapshot> const* Previous;
        float X, Y, Range;

        bool operator()(GameObject* go)
        {
            auto itr = Labels->find(go->GetGUID());
            if (itr == Labels->end())
                return false;
            Snapshot const& s = (*Previous)[itr->second];
            float dx = s.X - X;
            float dy = s.Y - Y;
            return dx * dx + dy * dy <= Range * Range;
        }
    };

    Outcome Run(uint32 seed, bool fanOut, uint32 ticks)
    {
        Outcome outcome;
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 30, "4x4", fanOut ? 0 : 1);
        Map& map = fixture.GetMap();
        std::mt19937 rng(seed);
        auto uniform = [&rng](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); };

        std::vector<TestWorldObject*> objects;
        std::vector<bool> moves;
        for (uint32 cluster = 0; cluster < 12; ++cluster)
        {
            // every third cluster sits on a 4x4 partition line (grids 16, 32, 48)
            uint32 gx = cluster % 3 == 0 ? 16 * (1 + cluster % 9 / 3) : std::uniform_int_distribution<uint32>(6, 57)(rng);
            uint32 gy = std::uniform_int_distribution<uint32>(6, 57)(rng);
            Position center = PartitionTestMap::GridCenter(gx, gy);
            float cx = cluster % 3 == 0 ? center.GetPositionX() - SIZE_OF_GRIDS / 2.0f : center.GetPositionX();
            float cy = center.GetPositionY();

            uint32 anchors = std::uniform_int_distribution<uint32>(1, 3)(rng);
            for (uint32 i = 0; i < anchors; ++i)
            {
                objects.push_back(fixture.AddObject(cx + uniform(-80.0f, 80.0f), cy + uniform(-80.0f, 80.0f), true));
                moves.push_back(false);
            }
            uint32 passives = std::uniform_int_distribution<uint32>(6, 14)(rng);
            for (uint32 i = 0; i < passives; ++i)
            {
                objects.push_back(fixture.AddObject(cx + uniform(-130.0f, 130.0f), cy + uniform(-130.0f, 130.0f), false));
                moves.push_back(i % 3 == 0);
            }
        }

        std::unordered_map<ObjectGuid, uint32> labels;
        for (uint32 i = 0; i < objects.size(); ++i)
            labels.emplace(objects[i]->GetGUID(), i);

        std::vector<uint64> state(objects.size(), 0);
        std::vector<Snapshot> previous(objects.size());
        auto snapshot = [&]()
        {
            for (uint32 i = 0; i < objects.size(); ++i)
                previous[i] = { state[i], objects[i]->GetPositionX(), objects[i]->GetPositionY() };
        };
        snapshot();

        for (uint32 i = 0; i < objects.size(); ++i)
        {
            bool const mover = moves[i];
            objects[i]->SetUpdateHook([&, i, mover](TestWorldObject& self, uint32 diff)
            {
                std::list<GameObject*> found;
                PreviousPositionCheck check{ &labels, &previous, previous[i].X, previous[i].Y, 60.0f };
                Trinity::GameObjectListSearcher searcher(&self, found, check);
                Cell::VisitAllObjects(&self, searcher, 60.0f);

                uint64 neighbours = 0;
                for (GameObject* go : found)
                    neighbours += previous[labels.at(go->GetGUID())].State * 31 + labels.at(go->GetGUID());

                uint64 s = state[i];
                s = s * 6364136223846793005ull + 1442695040888963407ull;
                s ^= neighbours + diff + self.GetUpdateCount();
                state[i] = s;

                if (mover)
                {
                    // a deterministic wobble; crosses cells (queued move) every few ticks
                    float step = (s % 2) ? 9.0f : -9.0f;
                    self.GetMap()->GameObjectRelocation(&self, self.GetPositionX() + step, self.GetPositionY() - step * 0.5f, 0.0f, 0.0f);
                }
            });
        }

        for (uint32 tick = 0; tick < ticks; ++tick)
        {
            fixture.Tick(tick % 4 + 1);
            snapshot();
            if (fanOut)
            {
                Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
                ++outcome.FanOutTicks;
                outcome.MinSlotsUsed = std::min(outcome.MinSlotsUsed, stats.SlotsUsed);
                outcome.MaxComponents = std::max(outcome.MaxComponents, stats.Components);
                outcome.ForeignCellAccesses += stats.ForeignCellAccesses;
                outcome.Spilled += stats.SpilledAnchors;
            }
        }

        for (uint32 i = 0; i < objects.size(); ++i)
        {
            outcome.UpdateCounts.push_back(objects[i]->GetUpdateCount());
            outcome.States.push_back(state[i]);
            outcome.X.push_back(objects[i]->GetPositionX());
            outcome.Y.push_back(objects[i]->GetPositionY());
        }
        return outcome;
    }

    void Compare(uint32 seed, uint32 ticks)
    {
        CAPTURE(seed);
        Outcome parallel = Run(seed, true, ticks);
        Outcome serial = Run(seed, false, ticks);

        REQUIRE(parallel.FanOutTicks == ticks);
        REQUIRE(parallel.MinSlotsUsed >= 2);
        REQUIRE(parallel.MaxComponents >= 4);
        REQUIRE(parallel.ForeignCellAccesses == 0);
        REQUIRE(parallel.Spilled == 0);

        REQUIRE(parallel.UpdateCounts.size() == serial.UpdateCounts.size());
        uint32 updated = 0;
        for (uint32 i = 0; i < parallel.UpdateCounts.size(); ++i)
        {
            CAPTURE(i);
            REQUIRE(parallel.UpdateCounts[i] == serial.UpdateCounts[i]);
            REQUIRE(parallel.States[i] == serial.States[i]);
            REQUIRE(parallel.X[i] == serial.X[i]);
            REQUIRE(parallel.Y[i] == serial.Y[i]);
            if (parallel.UpdateCounts[i])
                ++updated;
        }
        // the scenario is not vacuous: most objects were updated
        REQUIRE(updated * 2 > parallel.UpdateCounts.size());
    }
}

TEST_CASE("Equivalence: seeded clusters give identical per-object results with and without fan-out", "[partition][equivalence]")
{
    for (uint32 seed : { 1u, 7u, 2024u })
        Compare(seed, 30);
}

TEST_CASE("Equivalence: many seeds and long runs give identical per-object results with and without fan-out", "[partition-hidden][equivalence][.stress]")
{
    for (uint32 seed = 100; seed < 120; ++seed)
        Compare(seed, 300);
}
