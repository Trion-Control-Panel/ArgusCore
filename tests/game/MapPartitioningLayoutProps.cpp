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

// Property and edge tests for MapPartitionLayout / PartitionGridRange / MapPartitionMgr
// (src/server/game/Maps/MapPartitioning.{h,cpp}), complementing tests/game/MapPartitioning.cpp.
//
// Conventions used here:
//  - Every test that touches the MapPartitionMgr singleton declares a MgrRestore first, which
//    puts the manager back to Configure(false, "", 0, 0) when the test ends (also on a failed
//    REQUIRE).
//  - Shard edges are always derived from the ranges the production code built (GetRange), never
//    hard-coded, so a fix for MP/F61 (uneven remainder split) moves the edges without breaking
//    the geometry tests.
//  - Loops over thousands of grid coordinates count violations and assert once per layout:
//    Catch2 assertions are slow and the interesting information is the layout, not the 4096
//    individual passes.
//  - Tests named "MP/F<n> ..." and tagged [!shouldfail] assert the CORRECT behaviour for a
//    confirmed review finding and fail on today's code; they flip when the finding is fixed.

#include "tc_catch2.h"

#include "GridDefines.h"
#include "MapPartitioning.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace
{
    constexpr uint32 PropsMapId = 777;

    // A halo width of MAX_VISIBILITY_DISTANCE + 1 (the width of the removed pre-round-10
    // interior/boundary classification), kept as one of the halo values IsNearBoundary is probed
    // with. SIZE_OF_GRIDS is 533.3333 and MAX_VISIBILITY_DISTANCE is defined as SIZE_OF_GRIDS.
    constexpr float ClassificationProbeWidth = SIZE_OF_GRIDS + 1.0f;

    struct MgrRestore
    {
        MgrRestore() = default;
        MgrRestore(MgrRestore const&) = delete;
        MgrRestore& operator=(MgrRestore const&) = delete;
        ~MgrRestore() { MapPartitionMgr::instance()->Configure(false, ""sv, 0, 0.0f); }
    };

    uint32 StressScale()
    {
        if (char const* env = std::getenv("ARGUS_TEST_STRESS"))
        {
            long value = std::strtol(env, nullptr, 10);
            if (value >= 1 && value <= 1000)
                return uint32(value);
        }

        return 1;
    }

    std::string Spec(uint32 mapId, uint32 columns, uint32 rows)
    {
        return std::to_string(mapId) + ":" + std::to_string(columns) + "x" + std::to_string(rows);
    }

    // Configure()s the singleton with exactly one entry and returns the layout pointer (nullptr
    // if the entry was rejected). The pointer is valid until the next Configure().
    MapPartitionLayout const* ConfigureSingle(uint32 columns, uint32 rows)
    {
        MapPartitionMgr::instance()->Configure(true, Spec(PropsMapId, columns, rows), 0, 400.0f);
        return MapPartitionMgr::instance()->GetLayout(PropsMapId);
    }

    // MP-058/MP-097: Configure rejects a layout with more than MAX_MAP_PARTITIONS_PER_AXIS columns or
    // rows or more than MAX_MAP_PARTITIONS_PER_MAP partitions.
    bool IsAcceptedShape(uint32 columns, uint32 rows)
    {
        return columns <= MAX_MAP_PARTITIONS_PER_AXIS && rows <= MAX_MAP_PARTITIONS_PER_AXIS && columns * rows <= MAX_MAP_PARTITIONS_PER_MAP;
    }

    std::vector<std::pair<uint32, uint32>> AllSmallAndSomeLargeShapes()
    {
        std::vector<std::pair<uint32, uint32>> shapes;
        for (uint32 columns = 1; columns <= 8; ++columns)
            for (uint32 rows = 1; rows <= 8; ++rows)
                shapes.emplace_back(columns, rows);

        for (std::pair<uint32, uint32> large : { std::pair<uint32, uint32>{ 16, 16 }, { 13, 7 }, { 7, 13 }, { 33, 1 }, { 1, 33 }, { 63, 2 },
            { 64, 1 }, { 1, 64 }, { 32, 32 }, { 21, 21 }, { 64, 64 } })
            shapes.push_back(large);

        return shapes;
    }

    // World coordinate of the low edge of grid column/row g: grid g covers
    // [GridLowEdge(g), GridLowEdge(g + 1)), grid 32 starts at world 0.
    float GridLowEdge(uint32 grid)
    {
        return (float(grid) - float(CENTER_GRID_ID)) * SIZE_OF_GRIDS;
    }

    float RangeCenterX(PartitionGridRange const& range)
    {
        return (GridLowEdge(range.MinGridX) + GridLowEdge(range.MaxGridX + 1)) * 0.5f;
    }

    float RangeCenterY(PartitionGridRange const& range)
    {
        return (GridLowEdge(range.MinGridY) + GridLowEdge(range.MaxGridY + 1)) * 0.5f;
    }

    Optional<uint32> IndexAtWorld(MapPartitionLayout const& layout, float x, float y)
    {
        GridCoord coord = Trinity::ComputeGridCoord(x, y);
        return layout.GetPartitionIndex(coord.x_coord, coord.y_coord);
    }

    // Distances from (x, y) to the edges of its own range that are shared with ANOTHER
    // partition (edges on the outer rim of the 64x64 grid space are not partition boundaries).
    std::vector<float> DistancesToInternalEdges(PartitionGridRange const& range, float x, float y)
    {
        std::vector<float> distances;
        if (range.MinGridX > 0)
            distances.push_back(x - GridLowEdge(range.MinGridX));
        if (range.MaxGridX < MAX_NUMBER_OF_GRIDS - 1)
            distances.push_back(GridLowEdge(range.MaxGridX + 1) - x);
        if (range.MinGridY > 0)
            distances.push_back(y - GridLowEdge(range.MinGridY));
        if (range.MaxGridY < MAX_NUMBER_OF_GRIDS - 1)
            distances.push_back(GridLowEdge(range.MaxGridY + 1) - y);
        return distances;
    }

    // Deterministic pseudo random numbers (no std::random_device: the tests must be repeatable).
    struct Lcg
    {
        explicit Lcg(uint32 seed) : State(seed) { }

        uint32 Next()
        {
            State = State * 1664525u + 1013904223u;
            return State >> 8;
        }

        // uniform in [-limit, limit)
        float NextCoord(float limit)
        {
            return (float(Next() % 2000000u) / 1000000.0f - 1.0f) * limit;
        }

        uint32 State;
    };

    std::chrono::steady_clock::time_point DeadlineIn(uint32 seconds)
    {
        return std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    }
}

// ---------------------------------------------------------------------------------------------
// BuildEvenSplit (through Configure): ownership, shape and index properties
// ---------------------------------------------------------------------------------------------

TEST_CASE("MapPartitionLayout props: every grid coordinate has exactly one owner for every ColumnsxRows", "[partition][layout]")
{
    MgrRestore restore;

    for (auto [columns, rows] : AllSmallAndSomeLargeShapes())
    {
        INFO("layout " << columns << "x" << rows);
        MapPartitionLayout const* layout = ConfigureSingle(columns, rows);
        if (!IsAcceptedShape(columns, rows))
        {
            CHECK(layout == nullptr);
            continue;
        }
        REQUIRE(layout != nullptr);
        REQUIRE(layout->GetPartitionCount() == columns * rows);

        uint32 const count = layout->GetPartitionCount();
        uint32 notExactlyOneOwner = 0;
        uint32 lookupDisagrees = 0;
        uint32 rangeOfOwnerMissesGrid = 0;
        std::vector<uint32> gridsOwned(count, 0);

        for (uint32 gridX = 0; gridX < MAX_NUMBER_OF_GRIDS; ++gridX)
        {
            for (uint32 gridY = 0; gridY < MAX_NUMBER_OF_GRIDS; ++gridY)
            {
                // counted independently of GetPartitionIndex (which stops at the first hit and
                // so cannot see an overlap)
                uint32 owners = 0;
                uint32 firstOwner = count;
                for (uint32 i = 0; i < count; ++i)
                {
                    if (layout->GetRange(i).Contains(gridX, gridY))
                    {
                        ++owners;
                        if (firstOwner == count)
                            firstOwner = i;
                    }
                }

                if (owners != 1)
                {
                    ++notExactlyOneOwner;
                    continue;
                }

                // GetRange(GetPartitionIndex(g)) contains g, judged on its own (an index past
                // the range list counts as a miss instead of being dereferenced)
                Optional<uint32> index = layout->GetPartitionIndex(gridX, gridY);
                if (!index || *index >= count || !layout->GetRange(*index).Contains(gridX, gridY))
                {
                    ++rangeOfOwnerMissesGrid;
                    continue;
                }

                if (*index != firstOwner)
                {
                    ++lookupDisagrees;
                    continue;
                }

                ++gridsOwned[*index];
            }
        }

        CHECK(notExactlyOneOwner == 0);
        CHECK(lookupDisagrees == 0);
        CHECK(rangeOfOwnerMissesGrid == 0);

        // dense indices: every index 0..C*R-1 owns at least one grid, and what it owns is
        // exactly the area of its rectangle (so the ranges tile the space without overlap)
        uint32 emptyShards = 0;
        uint32 areaMismatch = 0;
        uint32 totalArea = 0;
        for (uint32 i = 0; i < count; ++i)
        {
            PartitionGridRange const& range = layout->GetRange(i);
            uint32 area = (range.MaxGridX - range.MinGridX + 1) * (range.MaxGridY - range.MinGridY + 1);
            totalArea += area;
            if (gridsOwned[i] == 0)
                ++emptyShards;
            if (gridsOwned[i] != area)
                ++areaMismatch;
        }

        CHECK(emptyShards == 0);
        CHECK(areaMismatch == 0);
        CHECK(totalArea == MAX_NUMBER_OF_GRIDS * MAX_NUMBER_OF_GRIDS);
    }
}

TEST_CASE("MapPartitionLayout props: ranges are well-formed rectangles tiling a ColumnsxRows lattice in row-major order", "[partition][layout]")
{
    MgrRestore restore;

    for (auto [columns, rows] : AllSmallAndSomeLargeShapes())
    {
        INFO("layout " << columns << "x" << rows);
        MapPartitionLayout const* layout = ConfigureSingle(columns, rows);
        if (!IsAcceptedShape(columns, rows))
        {
            CHECK(layout == nullptr);
            continue;
        }
        REQUIRE(layout != nullptr);
        REQUIRE(layout->GetPartitionCount() == columns * rows);

        uint32 malformed = 0;          // Min > Max or outside the 64x64 grid space
        uint32 columnExtentDiffers = 0; // a column's X extent must be the same in every row
        uint32 rowExtentDiffers = 0;    // a row's Y extent must be the same in every column
        uint32 notContiguous = 0;       // neighbours must touch without gap or overlap

        for (uint32 row = 0; row < rows; ++row)
        {
            for (uint32 col = 0; col < columns; ++col)
            {
                // index = row * columns + col (shard indices used by Map and by the config
                // documentation follow this order)
                PartitionGridRange const& range = layout->GetRange(row * columns + col);
                if (range.MinGridX > range.MaxGridX || range.MinGridY > range.MaxGridY ||
                    range.MaxGridX >= MAX_NUMBER_OF_GRIDS || range.MaxGridY >= MAX_NUMBER_OF_GRIDS)
                    ++malformed;

                PartitionGridRange const& columnHead = layout->GetRange(col);
                if (range.MinGridX != columnHead.MinGridX || range.MaxGridX != columnHead.MaxGridX)
                    ++columnExtentDiffers;

                PartitionGridRange const& rowHead = layout->GetRange(row * columns);
                if (range.MinGridY != rowHead.MinGridY || range.MaxGridY != rowHead.MaxGridY)
                    ++rowExtentDiffers;

                uint32 expectedMinX = col == 0 ? 0 : layout->GetRange(row * columns + col - 1).MaxGridX + 1;
                uint32 expectedMinY = row == 0 ? 0 : layout->GetRange((row - 1) * columns + col).MaxGridY + 1;
                if (range.MinGridX != expectedMinX || range.MinGridY != expectedMinY)
                    ++notContiguous;
                if (col + 1 == columns && range.MaxGridX != MAX_NUMBER_OF_GRIDS - 1)
                    ++notContiguous;
                if (row + 1 == rows && range.MaxGridY != MAX_NUMBER_OF_GRIDS - 1)
                    ++notContiguous;
            }
        }

        CHECK(malformed == 0);
        CHECK(columnExtentDiffers == 0);
        CHECK(rowExtentDiffers == 0);
        CHECK(notContiguous == 0);
    }
}

TEST_CASE("MapPartitionLayout props: a split that divides 64 exactly gives every shard the same size", "[partition][layout]")
{
    MgrRestore restore;

    for (uint32 columns : { 1u, 2u, 4u, 8u, 16u, 32u, 64u })
    {
        for (uint32 rows : { 1u, 2u, 4u, 8u, 16u, 32u, 64u })
        {
            INFO("layout " << columns << "x" << rows);
            MapPartitionLayout const* layout = ConfigureSingle(columns, rows);
            if (!IsAcceptedShape(columns, rows))
            {
                CHECK(layout == nullptr);
                continue;
            }
            REQUIRE(layout != nullptr);

            uint32 wrongSize = 0;
            for (uint32 i = 0; i < layout->GetPartitionCount(); ++i)
            {
                PartitionGridRange const& range = layout->GetRange(i);
                if (range.MaxGridX - range.MinGridX + 1 != MAX_NUMBER_OF_GRIDS / columns ||
                    range.MaxGridY - range.MinGridY + 1 != MAX_NUMBER_OF_GRIDS / rows)
                    ++wrongSize;
            }

            CHECK(wrongSize == 0);
        }
    }
}

// Confirmed finding F61: BuildEvenSplit gives every column 64 / columns grids and dumps the whole
// remainder into the last one (6 columns: 10,10,10,10,10,14; 33 columns: thirty-two of 1 and one
// of 32). "As evenly as possible" means no two columns (rows) differ by more than one grid.
TEST_CASE("MP/F61 BuildEvenSplit spreads the remainder so shard widths differ by at most one grid", "[partition][layout]")
{
    MgrRestore restore;

    for (auto [columns, rows] : { std::pair<uint32, uint32>{ 6, 1 }, { 1, 6 }, { 3, 3 }, { 5, 7 }, { 12, 12 }, { 24, 1 }, { 33, 1 }, { 1, 33 } })
    {
        INFO("layout " << columns << "x" << rows);
        MapPartitionLayout const* layout = ConfigureSingle(columns, rows);
        if (!IsAcceptedShape(columns, rows))
        {
            CHECK(layout == nullptr);
            continue;
        }
        REQUIRE(layout != nullptr);
        REQUIRE(layout->GetPartitionCount() == columns * rows);

        uint32 minWidth = MAX_NUMBER_OF_GRIDS, maxWidth = 0, minHeight = MAX_NUMBER_OF_GRIDS, maxHeight = 0;
        for (uint32 i = 0; i < layout->GetPartitionCount(); ++i)
        {
            PartitionGridRange const& range = layout->GetRange(i);
            minWidth = std::min(minWidth, range.MaxGridX - range.MinGridX + 1);
            maxWidth = std::max(maxWidth, range.MaxGridX - range.MinGridX + 1);
            minHeight = std::min(minHeight, range.MaxGridY - range.MinGridY + 1);
            maxHeight = std::max(maxHeight, range.MaxGridY - range.MinGridY + 1);
        }

        CHECK(maxWidth - minWidth <= 1);
        CHECK(maxHeight - minHeight <= 1);
    }
}

// ---------------------------------------------------------------------------------------------
// World position lookups vs grid lookups
// ---------------------------------------------------------------------------------------------

TEST_CASE("MapPartitionLayout props: world positions resolve to the same shard as the grid lookup at every shard edge", "[partition][layout]")
{
    MgrRestore restore;

    // half a yard is far above float resolution at +-17066 (about 0.002) and far below a grid
    constexpr float Epsilon = 0.5f;

    for (auto [columns, rows] : { std::pair<uint32, uint32>{ 1, 1 }, { 2, 2 }, { 3, 3 }, { 4, 1 }, { 1, 4 }, { 5, 7 }, { 8, 8 }, { 16, 16 }, { 64, 64 } })
    {
        INFO("layout " << columns << "x" << rows);
        MapPartitionLayout const* layout = ConfigureSingle(columns, rows);
        if (!IsAcceptedShape(columns, rows))
        {
            CHECK(layout == nullptr);
            continue;
        }
        REQUIRE(layout != nullptr);

        uint32 insideWrong = 0;
        uint32 outsideWrong = 0;
        uint32 gridCenterWrong = 0;

        for (uint32 i = 0; i < layout->GetPartitionCount(); ++i)
        {
            PartitionGridRange const& range = layout->GetRange(i);
            float const lowX = GridLowEdge(range.MinGridX), highX = GridLowEdge(range.MaxGridX + 1);
            float const lowY = GridLowEdge(range.MinGridY), highY = GridLowEdge(range.MaxGridY + 1);
            float const midX = RangeCenterX(range), midY = RangeCenterY(range);
            uint32 const midGridX = (range.MinGridX + range.MaxGridX) / 2, midGridY = (range.MinGridY + range.MaxGridY) / 2;

            // just inside each of the four edges, the four corners and the centre: own shard
            for (float x : { lowX + Epsilon, midX, highX - Epsilon })
                for (float y : { lowY + Epsilon, midY, highY - Epsilon })
                    if (IndexAtWorld(*layout, x, y) != Optional<uint32>(i))
                        ++insideWrong;

            // just across each edge that is shared with another shard: exactly the shard that
            // owns the adjacent grid, and never this one
            if (range.MinGridX > 0)
            {
                Optional<uint32> neighbour = layout->GetPartitionIndex(range.MinGridX - 1, midGridY);
                if (!neighbour || *neighbour == i || IndexAtWorld(*layout, lowX - Epsilon, midY) != neighbour)
                    ++outsideWrong;
            }
            if (range.MaxGridX < MAX_NUMBER_OF_GRIDS - 1)
            {
                Optional<uint32> neighbour = layout->GetPartitionIndex(range.MaxGridX + 1, midGridY);
                if (!neighbour || *neighbour == i || IndexAtWorld(*layout, highX + Epsilon, midY) != neighbour)
                    ++outsideWrong;
            }
            if (range.MinGridY > 0)
            {
                Optional<uint32> neighbour = layout->GetPartitionIndex(midGridX, range.MinGridY - 1);
                if (!neighbour || *neighbour == i || IndexAtWorld(*layout, midX, lowY - Epsilon) != neighbour)
                    ++outsideWrong;
            }
            if (range.MaxGridY < MAX_NUMBER_OF_GRIDS - 1)
            {
                Optional<uint32> neighbour = layout->GetPartitionIndex(midGridX, range.MaxGridY + 1);
                if (!neighbour || *neighbour == i || IndexAtWorld(*layout, midX, highY + Epsilon) != neighbour)
                    ++outsideWrong;
            }
        }

        // the centre of every single grid resolves to the owner of that grid
        for (uint32 gridX = 0; gridX < MAX_NUMBER_OF_GRIDS; ++gridX)
            for (uint32 gridY = 0; gridY < MAX_NUMBER_OF_GRIDS; ++gridY)
                if (IndexAtWorld(*layout, GridLowEdge(gridX) + SIZE_OF_GRIDS * 0.5f, GridLowEdge(gridY) + SIZE_OF_GRIDS * 0.5f) !=
                    layout->GetPartitionIndex(gridX, gridY))
                    ++gridCenterWrong;

        CHECK(insideWrong == 0);
        CHECK(outsideWrong == 0);
        CHECK(gridCenterWrong == 0);
    }
}

TEST_CASE("MapPartitionLayout props: the four corners of the valid world resolve to the four corner shards", "[partition][layout]")
{
    MgrRestore restore;

    // Trinity::NormalizeMapCoord clamps valid positions to +-(MAP_HALFSIZE - 0.5)
    float const edge = MAP_HALFSIZE - 0.5f;

    for (auto [columns, rows] : { std::pair<uint32, uint32>{ 2, 2 }, { 3, 5 }, { 8, 8 }, { 64, 64 } })
    {
        INFO("layout " << columns << "x" << rows);
        MapPartitionLayout const* layout = ConfigureSingle(columns, rows);
        if (!IsAcceptedShape(columns, rows))
        {
            CHECK(layout == nullptr);
            continue;
        }
        REQUIRE(layout != nullptr);

        CHECK(IndexAtWorld(*layout, -edge, -edge) == Optional<uint32>(0));
        CHECK(IndexAtWorld(*layout, edge, -edge) == Optional<uint32>(columns - 1));
        CHECK(IndexAtWorld(*layout, -edge, edge) == Optional<uint32>((rows - 1) * columns));
        CHECK(IndexAtWorld(*layout, edge, edge) == Optional<uint32>(rows * columns - 1));
    }
}

// ---------------------------------------------------------------------------------------------
// IsNearBoundary
// ---------------------------------------------------------------------------------------------

TEST_CASE("MapPartitionLayout props: IsNearBoundary flips exactly at the halo on all four sides of an inner shard", "[partition][layout]")
{
    MgrRestore restore;

    // 3x3: shard 4 is the only shard with a neighbour on all four sides
    MapPartitionLayout const* layout = ConfigureSingle(3, 3);
    REQUIRE(layout != nullptr);

    PartitionGridRange const& inner = layout->GetRange(4);
    float const lowX = GridLowEdge(inner.MinGridX), highX = GridLowEdge(inner.MaxGridX + 1);
    float const lowY = GridLowEdge(inner.MinGridY), highY = GridLowEdge(inner.MaxGridY + 1);
    float const midX = RangeCenterX(inner), midY = RangeCenterY(inner);

    for (float halo : { 1.5f, 100.0f, 400.0f, ClassificationProbeWidth })
    {
        INFO("halo " << halo);

        // centre: more than 534.33 from every edge of a shard that is at least 21 grids wide
        CHECK_FALSE(layout->IsNearBoundary(midX, midY, halo));

        // one yard inside the halo, on each side
        CHECK(layout->IsNearBoundary(lowX + halo - 1.0f, midY, halo));
        CHECK(layout->IsNearBoundary(highX - halo + 1.0f, midY, halo));
        CHECK(layout->IsNearBoundary(midX, lowY + halo - 1.0f, halo));
        CHECK(layout->IsNearBoundary(midX, highY - halo + 1.0f, halo));

        // one yard outside the halo, on each side
        CHECK_FALSE(layout->IsNearBoundary(lowX + halo + 1.0f, midY, halo));
        CHECK_FALSE(layout->IsNearBoundary(highX - halo - 1.0f, midY, halo));
        CHECK_FALSE(layout->IsNearBoundary(midX, lowY + halo + 1.0f, halo));
        CHECK_FALSE(layout->IsNearBoundary(midX, highY - halo - 1.0f, halo));

        // the same eight points seen from the neighbouring shards (mirrored across each edge)
        CHECK(layout->IsNearBoundary(lowX - halo + 1.0f, midY, halo));
        CHECK(layout->IsNearBoundary(highX + halo - 1.0f, midY, halo));
        CHECK(layout->IsNearBoundary(midX, lowY - halo + 1.0f, halo));
        CHECK(layout->IsNearBoundary(midX, highY + halo - 1.0f, halo));
        CHECK_FALSE(layout->IsNearBoundary(lowX - halo - 1.0f, midY, halo));
        CHECK_FALSE(layout->IsNearBoundary(highX + halo + 1.0f, midY, halo));
        CHECK_FALSE(layout->IsNearBoundary(midX, lowY - halo - 1.0f, halo));
        CHECK_FALSE(layout->IsNearBoundary(midX, highY + halo + 1.0f, halo));

        // all four corners of the inner shard: inside the halo on both axes, on one axis only
        // (the other axis clear of it), and clear on both
        for (float cornerX : { lowX, highX })
        {
            for (float cornerY : { lowY, highY })
            {
                float const inwardX = cornerX == lowX ? 1.0f : -1.0f;
                float const inwardY = cornerY == lowY ? 1.0f : -1.0f;
                CHECK(layout->IsNearBoundary(cornerX + inwardX * (halo - 1.0f), cornerY + inwardY * (halo - 1.0f), halo));
                CHECK(layout->IsNearBoundary(cornerX + inwardX * (halo - 1.0f), cornerY + inwardY * (halo + 1.0f), halo));
                CHECK(layout->IsNearBoundary(cornerX + inwardX * (halo + 1.0f), cornerY + inwardY * (halo - 1.0f), halo));
                CHECK_FALSE(layout->IsNearBoundary(cornerX + inwardX * (halo + 1.0f), cornerY + inwardY * (halo + 1.0f), halo));
            }
        }
    }
}

TEST_CASE("MapPartitionLayout props: IsNearBoundary equals distance-to-nearest-shared-edge below halo for sampled positions", "[partition][layout]")
{
    MgrRestore restore;

    // Samples stay at least one probe width away from the outer rim of the grid space, where
    // the answer is currently wrong on the high side (finding F63, covered separately below).
    float const sampleLimit = MAP_HALFSIZE - ClassificationProbeWidth - 10.0f;
    uint32 const samplesPerCombination = 400 * StressScale();

    Lcg random(0xA26F5u);
    for (auto [columns, rows] : { std::pair<uint32, uint32>{ 1, 1 }, { 2, 2 }, { 2, 1 }, { 1, 2 }, { 3, 3 }, { 4, 1 }, { 5, 7 }, { 8, 8 }, { 16, 16 },
        { 21, 21 }, { 32, 32 }, { 64, 64 } })
    {
        MapPartitionLayout const* layout = ConfigureSingle(columns, rows);
        if (!IsAcceptedShape(columns, rows))
        {
            CHECK(layout == nullptr);
            continue;
        }
        REQUIRE(layout != nullptr);

        for (float halo : { 1.5f, 100.0f, 400.0f, ClassificationProbeWidth })
        {
            INFO("layout " << columns << "x" << rows << " halo " << halo);

            uint32 uncovered = 0;
            uint32 wrong = 0;
            uint32 checkedNear = 0;
            uint32 checkedFar = 0;
            for (uint32 sample = 0; sample < samplesPerCombination; ++sample)
            {
                float const x = random.NextCoord(sampleLimit);
                float const y = random.NextCoord(sampleLimit);

                Optional<uint32> own = IndexAtWorld(*layout, x, y);
                if (!own)
                {
                    ++uncovered;
                    continue;
                }

                bool expectedNear = false;
                bool tooCloseToCall = false;
                for (float distance : DistancesToInternalEdges(layout->GetRange(*own), x, y))
                {
                    if (std::fabs(distance - halo) < 0.5f)
                        tooCloseToCall = true;
                    if (distance < halo)
                        expectedNear = true;
                }

                if (tooCloseToCall)
                    continue;

                (expectedNear ? checkedNear : checkedFar) += 1;
                if (layout->IsNearBoundary(x, y, halo) != expectedNear)
                    ++wrong;
            }

            CHECK(uncovered == 0);
            CHECK(wrong == 0);
            // guards against the test silently checking nothing
            CHECK(checkedNear + checkedFar > samplesPerCombination / 2);
            if (columns * rows == 1)
                CHECK(checkedNear == 0);
        }
    }
}

TEST_CASE("MapPartitionLayout props: a zero halo is never near a boundary and a negative halo behaves like its magnitude", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionLayout const* layout = ConfigureSingle(4, 4);
    REQUIRE(layout != nullptr);

    // halo 0: all four probes are the position itself, including positions hugging an edge
    PartitionGridRange const& shard = layout->GetRange(5);
    float const lowX = GridLowEdge(shard.MinGridX), highX = GridLowEdge(shard.MaxGridX + 1);
    float const lowY = GridLowEdge(shard.MinGridY), midY = RangeCenterY(shard);
    CHECK_FALSE(layout->IsNearBoundary(lowX + 0.5f, midY, 0.0f));
    CHECK_FALSE(layout->IsNearBoundary(highX - 0.5f, midY, 0.0f));
    CHECK_FALSE(layout->IsNearBoundary(lowX + 0.5f, lowY + 0.5f, 0.0f));
    CHECK_FALSE(layout->IsNearBoundary(MAP_HALFSIZE - 0.5f, MAP_HALFSIZE - 0.5f, 0.0f));
    CHECK_FALSE(layout->IsNearBoundary(-(MAP_HALFSIZE - 0.5f), -(MAP_HALFSIZE - 0.5f), 0.0f));

    // the probes are +-halo on each axis, so the sign of the halo cannot matter
    float const sampleLimit = MAP_HALFSIZE - ClassificationProbeWidth - 10.0f;
    Lcg random(0x51DEu);
    uint32 signMatters = 0;
    uint32 zeroHaloNear = 0;
    uint32 nearSeen = 0;
    for (uint32 sample = 0; sample < 2000; ++sample)
    {
        float const x = random.NextCoord(sampleLimit);
        float const y = random.NextCoord(sampleLimit);
        bool const positive = layout->IsNearBoundary(x, y, 400.0f);
        if (positive != layout->IsNearBoundary(x, y, -400.0f))
            ++signMatters;
        if (layout->IsNearBoundary(x, y, 0.0f))
            ++zeroHaloNear;
        if (positive)
            ++nearSeen;
    }

    CHECK(signMatters == 0);
    CHECK(zeroHaloNear == 0);
    CHECK(nearSeen > 0);      // the sample really contained both kinds of position
    CHECK(nearSeen < 2000);
}

TEST_CASE("MapPartitionLayout props: a halo wider than a shard makes every position in it near a boundary", "[partition][layout]")
{
    MgrRestore restore;

    // 8x8: every shard is 8 grids = 4266.67 yards wide; a 4300 yard probe leaves the shard on
    // at least one side from anywhere inside it. Samples are kept 4300 yards away from the rim
    // so every probe still lands on a covered grid.
    MapPartitionLayout const* layout = ConfigureSingle(8, 8);
    REQUIRE(layout != nullptr);

    constexpr float Halo = 4300.0f;
    float const sampleLimit = MAP_HALFSIZE - Halo - 10.0f;
    Lcg random(0xB16u);
    uint32 notNear = 0;
    for (uint32 sample = 0; sample < 2000; ++sample)
        if (!layout->IsNearBoundary(random.NextCoord(sampleLimit), random.NextCoord(sampleLimit), Halo))
            ++notNear;

    CHECK(notNear == 0);
}

TEST_CASE("MapPartitionLayout props: the low map edges are not partition boundaries", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionLayout const* layout = ConfigureSingle(2, 2);
    REQUIRE(layout != nullptr);

    // 66 yards from the low rim of the world and 8000+ yards from the only shared edges (x = 0
    // and y = 0): there is no other partition within 400 yards. The probe that leaves the grid
    // space on the low side must not be mistaken for a different partition.
    constexpr float Halo = 400.0f;
    CHECK_FALSE(layout->IsNearBoundary(-17000.0f, -8000.0f, Halo));   // low X rim, shard 0
    CHECK_FALSE(layout->IsNearBoundary(-8000.0f, -17000.0f, Halo));   // low Y rim, shard 0
    CHECK_FALSE(layout->IsNearBoundary(-17000.0f, -17000.0f, Halo));  // low corner, shard 0
    CHECK_FALSE(layout->IsNearBoundary(-17000.0f, 8000.0f, Halo));    // low X rim, shard 2
    CHECK_FALSE(layout->IsNearBoundary(8000.0f, -17000.0f, Halo));    // low Y rim, shard 1

    // ... while the shared edge is still detected right next to the rim
    CHECK(layout->IsNearBoundary(-17000.0f, -399.0f, Halo));
    CHECK(layout->IsNearBoundary(-399.0f, -17000.0f, Halo));
}

// Confirmed finding F63: a probe past the HIGH rim computes grid 64, which no range covers, and
// "no partition" != own is reported as "near a different partition". The mirrored position at
// the low rim truncates to grid 0 and reports false. Neither position has another partition
// within the halo, so both must be false.
TEST_CASE("MP/F63 IsNearBoundary does not treat the high map edge as a partition boundary", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionLayout const* layout = ConfigureSingle(2, 2);
    REQUIRE(layout != nullptr);

    constexpr float Halo = 400.0f;

    // symmetry between the two rims, per axis and at the corner
    CHECK(layout->IsNearBoundary(17000.0f, 8000.0f, Halo) == layout->IsNearBoundary(-17000.0f, -8000.0f, Halo));
    CHECK(layout->IsNearBoundary(8000.0f, 17000.0f, Halo) == layout->IsNearBoundary(-8000.0f, -17000.0f, Halo));
    CHECK(layout->IsNearBoundary(17000.0f, 17000.0f, Halo) == layout->IsNearBoundary(-17000.0f, -17000.0f, Halo));

    // and the absolute answer: nothing but the rim of the world is within 400 yards
    CHECK_FALSE(layout->IsNearBoundary(17000.0f, 8000.0f, Halo));     // high X rim, shard 3
    CHECK_FALSE(layout->IsNearBoundary(8000.0f, 17000.0f, Halo));     // high Y rim, shard 3
    CHECK_FALSE(layout->IsNearBoundary(17000.0f, 17000.0f, Halo));    // high corner, shard 3
    CHECK_FALSE(layout->IsNearBoundary(17000.0f, -8000.0f, Halo));    // high X rim, shard 1
    CHECK_FALSE(layout->IsNearBoundary(-8000.0f, 17000.0f, Halo));    // high Y rim, shard 2
}

// Same finding seen from the layout that has no boundary at all: with a single partition there
// is no "different partition", so IsNearBoundary must be false for every valid world position,
// whatever the halo. Today the whole outermost ring of grids on the high side (and the last
// yard on the low side, where the probe wraps to a huge unsigned grid coordinate) reports true.
TEST_CASE("MP/F63 IsNearBoundary is false everywhere on a single-partition layout", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionLayout const* layout = ConfigureSingle(1, 1);
    REQUIRE(layout != nullptr);
    REQUIRE(layout->GetPartitionCount() == 1);

    float const edge = MAP_HALFSIZE - 0.5f;
    uint32 nearHighRim = 0;
    uint32 nearLowRim = 0;
    uint32 nearElsewhere = 0;
    for (float halo : { 100.0f, 400.0f, ClassificationProbeWidth })
    {
        for (float along = -16000.0f; along <= 16000.0f; along += 2000.0f)
        {
            nearHighRim += layout->IsNearBoundary(edge, along, halo) ? 1 : 0;
            nearHighRim += layout->IsNearBoundary(along, edge, halo) ? 1 : 0;
            nearLowRim += layout->IsNearBoundary(-edge, along, halo) ? 1 : 0;
            nearLowRim += layout->IsNearBoundary(along, -edge, halo) ? 1 : 0;
            nearElsewhere += layout->IsNearBoundary(along, -along, halo) ? 1 : 0;
        }
    }

    CHECK(nearElsewhere == 0);
    CHECK(nearHighRim == 0);
    CHECK(nearLowRim == 0);
}

TEST_CASE("MapPartitionLayout props: hand-built layouts - empty and overlapping ranges", "[partition][layout]")
{
    SECTION("an empty layout owns nothing and is never near a boundary")
    {
        MapPartitionLayout layout{ std::vector<PartitionGridRange>() };
        CHECK(layout.GetPartitionCount() == 0);
        CHECK_FALSE(layout.GetPartitionIndex(0, 0).has_value());
        CHECK_FALSE(layout.GetPartitionIndex(63, 63).has_value());
        CHECK_FALSE(layout.IsNearBoundary(0.0f, 0.0f, 400.0f));
        CHECK_FALSE(layout.IsNearBoundary(-17000.0f, 17000.0f, 400.0f));
    }

    SECTION("overlapping ranges resolve deterministically to the lowest index")
    {
        std::vector<PartitionGridRange> ranges
        {
            PartitionGridRange{ .MinGridX = 0,  .MaxGridX = 40, .MinGridY = 0, .MaxGridY = 63 },
            PartitionGridRange{ .MinGridX = 30, .MaxGridX = 63, .MinGridY = 0, .MaxGridY = 63 },
        };
        MapPartitionLayout layout(ranges);

        CHECK(layout.GetPartitionIndex(29, 10) == Optional<uint32>(0));
        CHECK(layout.GetPartitionIndex(30, 10) == Optional<uint32>(0));   // overlap: first wins
        CHECK(layout.GetPartitionIndex(40, 10) == Optional<uint32>(0));   // overlap: first wins
        CHECK(layout.GetPartitionIndex(41, 10) == Optional<uint32>(1));
        CHECK(layout.GetRange(1).Contains(35, 10));                       // although range 1 covers it too
    }

    SECTION("a degenerate single-grid range contains exactly that grid")
    {
        PartitionGridRange range{ .MinGridX = 63, .MaxGridX = 63, .MinGridY = 0, .MaxGridY = 0 };
        CHECK(range.Contains(63, 0));
        CHECK_FALSE(range.Contains(62, 0));
        CHECK_FALSE(range.Contains(63, 1));
        CHECK_FALSE(range.Contains(64, 0));
        CHECK_FALSE(range.Contains(0, 63));
    }

    SECTION("a layout that covers only part of the grid space: uncovered positions are never near a boundary")
    {
        // Whether a probe that lands on an UNCOVERED grid counts as "a different partition" is
        // the mechanism behind F63 and deliberately not pinned here (today it does: the point
        // (-99, 0) reports true although no other partition exists). Pinned are only the two
        // answers that hold before and after a fix of F63.
        std::vector<PartitionGridRange> ranges{ PartitionGridRange{ .MinGridX = 0, .MaxGridX = 31, .MinGridY = 0, .MaxGridY = 63 } };
        MapPartitionLayout layout(ranges);
        CHECK(layout.GetPartitionIndex(31, 32) == Optional<uint32>(0));
        CHECK_FALSE(layout.GetPartitionIndex(32, 32).has_value());
        CHECK_FALSE(layout.IsNearBoundary(-101.0f, 0.0f, 100.0f));        // every probe stays on covered grids
        CHECK_FALSE(layout.IsNearBoundary(99.0f, 0.0f, 100.0f));          // own position uncovered: false
        CHECK_FALSE(layout.IsNearBoundary(5000.0f, 5000.0f, 100.0f));     // own position uncovered: false
    }

    SECTION("two hand-built partitions that do not touch: the gap between them is owned by nobody")
    {
        std::vector<PartitionGridRange> ranges
        {
            PartitionGridRange{ .MinGridX = 0,  .MaxGridX = 20, .MinGridY = 0, .MaxGridY = 63 },
            PartitionGridRange{ .MinGridX = 40, .MaxGridX = 63, .MinGridY = 0, .MaxGridY = 63 },
        };
        MapPartitionLayout layout(ranges);
        CHECK(layout.GetPartitionIndex(20, 5) == Optional<uint32>(0));
        CHECK_FALSE(layout.GetPartitionIndex(21, 5).has_value());
        CHECK_FALSE(layout.GetPartitionIndex(39, 5).has_value());
        CHECK(layout.GetPartitionIndex(40, 5) == Optional<uint32>(1));

        // a probe that jumps the whole gap and lands in the other partition is a boundary hit
        // under any reading of "a DIFFERENT partition": grid 20 ends at world x = -5866.67 and
        // grid 40 starts at world x = 4266.67
        CHECK(layout.IsNearBoundary(-5900.0f, 0.0f, 10200.0f));
        CHECK(layout.IsNearBoundary(4300.0f, 0.0f, 10200.0f));
        // deep inside partition 0, all four probes on its own grids
        CHECK_FALSE(layout.IsNearBoundary(-12000.0f, 0.0f, 400.0f));
    }
}

// ---------------------------------------------------------------------------------------------
// MapPartitionMgr::Configure parser
// ---------------------------------------------------------------------------------------------

TEST_CASE("MapPartitionMgr props: Configure accepts exactly the documented mapId:ColumnsxRows shape", "[partition][layout]")
{
    MgrRestore restore;

    struct Accepted
    {
        char const* Input;
        uint32 MapId;
        uint32 PartitionCount;
    };

    Accepted const accepted[] =
    {
        { "0:2x2",            0,           4    },
        { "0:1x1",            0,           1    },   // a single partition is a valid (if pointless) layout
        { "0:1x2",            0,           2    },
        { "0:21x1",           0,           21   },   // MAX_MAP_PARTITIONS_PER_AXIS (21) is the largest value per axis ...
        { "0:1x21",           0,           21   },
        { "0:8x8",            0,           64   },   // ... and MAX_MAP_PARTITIONS_PER_MAP (64) the largest product
        { "1:3x5",            1,           15   },
        { "4294967295:2x2",   4294967295u, 4    },   // full uint32 range for the map id
        { "007:02x03",        7,           6    },   // leading zeros are plain decimal
        { "0:2x2,",           0,           4    },   // trailing separator
        { ",0:2x2",           0,           4    },   // leading separator
        { ",,,0:2x2,,,",      0,           4    },   // empty tokens are dropped silently
    };

    for (Accepted const& test : accepted)
    {
        INFO("input '" << test.Input << "'");
        MapPartitionMgr::instance()->Configure(true, test.Input, 0, 400.0f);
        MapPartitionLayout const* layout = MapPartitionMgr::instance()->GetLayout(test.MapId);
        REQUIRE(layout != nullptr);
        CHECK(layout->GetPartitionCount() == test.PartitionCount);
        CHECK(layout->GetPartitionIndex(0, 0) == Optional<uint32>(0));
        CHECK(layout->GetPartitionIndex(MAX_NUMBER_OF_GRIDS - 1, MAX_NUMBER_OF_GRIDS - 1) == Optional<uint32>(test.PartitionCount - 1));
    }
}

TEST_CASE("MapPartitionMgr props: Configure rejects hostile and malformed entries without opting in any map", "[partition][layout]")
{
    MgrRestore restore;

    char const* const rejected[] =
    {
        // empty / separators only
        "", " ", ",", ",,,,", "\t", "\n",
        // missing parts
        "0", "0:", ":", "x", "0x", "0:2", "0:x", "0:2x", "0:x2", ":2x2", ":x", "2x2", "0:2x2x", "0::2x2",
        // parts in the wrong order or with the wrong separators
        "2x2:0", "0;2x2", "0=2x2", "0:2*2", "0:2:2", "0x2x2", "0:2x2:1", "0:2x2x2",
        // uppercase X is not a separator
        "0:2X2", "0:2X2x2",
        // zero and out of range (0x2 also reads as a hex literal: still rejected)
        "0:0x2", "0:2x0", "0:0x0", "0:22x1", "0:1x22", "0:9x8", "0:64x1", "0:1x64", "0:16x16",
        "0:65x1", "0:1x65", "0:65x65", "0:4294967295x2", "0:4294967296x1", "4294967296:2x2",
        "0:18446744073709551617x2", "0:99999999999999999999999999x99999999999999999999999999",
        // signs
        "-1:2x2", "0:-1x2", "0:2x-2", "0:-2x-2", "+0:2x2", "0:+2x2", "0:2x+2", "-0:2x2",
        // whitespace anywhere inside an entry
        " 0:2x2", "0:2x2 ", "0 :2x2", "0: 2x2", "0:2 x2", "0:2x 2", "\t0:2x2", "0:2x2\n", "0:2x2\r",
        // not decimal integers
        "0:2.0x2", "0:2x2.5", "0x0:2x2", "1e0:2x2", "0:0b10x2", "a:2x2", "0:axb", "0:2xb", "0:IIxII",
    };

    // ids a sloppy parser could plausibly produce from the inputs above
    uint32 const probeIds[] = { 0, 1, 2, 7, 10, 65, 4294967295u };

    for (char const* input : rejected)
    {
        INFO("input '" << input << "'");
        MapPartitionMgr::instance()->Configure(true, input, 0, 400.0f);
        CHECK(MapPartitionMgr::instance()->IsEnabled());
        for (uint32 mapId : probeIds)
        {
            INFO("map id " << mapId);
            CHECK(MapPartitionMgr::instance()->GetLayout(mapId) == nullptr);
        }
    }
}

TEST_CASE("MapPartitionMgr props: a rejected entry never poisons its neighbours", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionMgr* mgr = MapPartitionMgr::instance();

    SECTION("good entries before, between and after bad ones are all kept")
    {
        mgr->Configure(true, "0:2x2,1:0x2,,2:3x3,junk,3:65x1,:,4:1x4,5:2X2,-6:2x2,7:4x4,"sv, 0, 400.0f);

        REQUIRE(mgr->GetLayout(0) != nullptr);
        REQUIRE(mgr->GetLayout(2) != nullptr);
        REQUIRE(mgr->GetLayout(4) != nullptr);
        REQUIRE(mgr->GetLayout(7) != nullptr);
        CHECK(mgr->GetLayout(0)->GetPartitionCount() == 4);
        CHECK(mgr->GetLayout(2)->GetPartitionCount() == 9);
        CHECK(mgr->GetLayout(4)->GetPartitionCount() == 4);
        CHECK(mgr->GetLayout(7)->GetPartitionCount() == 16);

        CHECK(mgr->GetLayout(1) == nullptr);
        CHECK(mgr->GetLayout(3) == nullptr);
        CHECK(mgr->GetLayout(5) == nullptr);
        CHECK(mgr->GetLayout(6) == nullptr);
    }

    SECTION("a space after the comma drops that entry only")
    {
        // "0:2x2, 1:2x2" is the natural way to write the list by hand. The second token is
        // " 1:2x2" and is rejected (and logged) because nothing trims it; map 0 is unaffected.
        mgr->Configure(true, "0:2x2, 1:2x2"sv, 0, 400.0f);
        CHECK(mgr->GetLayout(0) != nullptr);
        CHECK(mgr->GetLayout(1) == nullptr);
    }

    SECTION("only the comma separates entries")
    {
        mgr->Configure(true, "0:2x2;1:2x2"sv, 0, 400.0f);
        CHECK(mgr->GetLayout(0) == nullptr);
        CHECK(mgr->GetLayout(1) == nullptr);

        mgr->Configure(true, "0:2x2 1:2x2"sv, 0, 400.0f);
        CHECK(mgr->GetLayout(0) == nullptr);
        CHECK(mgr->GetLayout(1) == nullptr);
    }

    SECTION("an embedded NUL character is data and makes its entry malformed")
    {
        // the config value arrives as a string_view; nothing may stop at the first NUL
        mgr->Configure(true, std::string_view("0:2x2\0,1:3x3", 12), 0, 400.0f);
        CHECK(mgr->GetLayout(0) == nullptr);               // token is "0:2x2\0": rows "2\0" is not a number
        REQUIRE(mgr->GetLayout(1) != nullptr);             // the entry after the NUL is still parsed
        CHECK(mgr->GetLayout(1)->GetPartitionCount() == 9);

        mgr->Configure(true, std::string_view("\0" "0:2x2,1:3x3", 12), 0, 400.0f);
        CHECK(mgr->GetLayout(0) == nullptr);
        CHECK(mgr->GetLayout(1) != nullptr);
    }

    SECTION("a string_view that is not null terminated is read only up to its length")
    {
        std::string_view const backing = "0:2x2,1:4x4"sv;
        mgr->Configure(true, backing.substr(0, 9), 0, 400.0f);   // "0:2x2,1:4": second entry is cut short
        CHECK(mgr->GetLayout(0) != nullptr);
        CHECK(mgr->GetLayout(1) == nullptr);

        mgr->Configure(true, backing.substr(6, 4), 0, 400.0f);   // "1:4x": rows missing
        CHECK(mgr->GetLayout(1) == nullptr);

        mgr->Configure(true, backing.substr(6), 0, 400.0f);      // "1:4x4"
        REQUIRE(mgr->GetLayout(1) != nullptr);
        CHECK(mgr->GetLayout(1)->GetPartitionCount() == 16);
        CHECK(mgr->GetLayout(0) == nullptr);
    }
}

TEST_CASE("MapPartitionMgr props: duplicate map ids - the first VALID entry wins", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionMgr* mgr = MapPartitionMgr::instance();

    SECTION("later duplicates are ignored however many there are")
    {
        mgr->Configure(true, "5:2x3,5:3x3,5:4x4,5:1x1,5:2x3"sv, 0, 400.0f);
        REQUIRE(mgr->GetLayout(5) != nullptr);
        CHECK(mgr->GetLayout(5)->GetPartitionCount() == 6);
    }

    SECTION("a malformed entry does not claim the map id")
    {
        mgr->Configure(true, "5:0x2,5:65x1,5:3x3,5:2x2"sv, 0, 400.0f);
        REQUIRE(mgr->GetLayout(5) != nullptr);
        CHECK(mgr->GetLayout(5)->GetPartitionCount() == 9);
    }

    SECTION("the same id spelled with leading zeros is the same map")
    {
        mgr->Configure(true, "5:2x2,05:3x3,005:4x4"sv, 0, 400.0f);
        REQUIRE(mgr->GetLayout(5) != nullptr);
        CHECK(mgr->GetLayout(5)->GetPartitionCount() == 4);
    }

    SECTION("duplicates of one id do not disturb other ids")
    {
        mgr->Configure(true, "5:2x2,6:1x3,5:3x3,6:8x8,9:2x1"sv, 0, 400.0f);
        REQUIRE(mgr->GetLayout(5) != nullptr);
        REQUIRE(mgr->GetLayout(6) != nullptr);
        REQUIRE(mgr->GetLayout(9) != nullptr);
        CHECK(mgr->GetLayout(5)->GetPartitionCount() == 4);
        CHECK(mgr->GetLayout(6)->GetPartitionCount() == 3);
        CHECK(mgr->GetLayout(9)->GetPartitionCount() == 2);
    }
}

TEST_CASE("MapPartitionMgr props: very long configuration strings are parsed completely or rejected cleanly", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionMgr* mgr = MapPartitionMgr::instance();

    SECTION("thousands of valid entries are all opted in")
    {
        constexpr uint32 Entries = 3000;
        std::string config;
        for (uint32 mapId = 0; mapId < Entries; ++mapId)
        {
            config += Spec(1000000 + mapId, 1 + mapId % 4, 1 + mapId % 3);
            config += ',';
        }

        mgr->Configure(true, config, 0, 400.0f);

        uint32 missing = 0;
        uint32 wrongCount = 0;
        for (uint32 mapId = 0; mapId < Entries; ++mapId)
        {
            MapPartitionLayout const* layout = mgr->GetLayout(1000000 + mapId);
            if (!layout)
                ++missing;
            else if (layout->GetPartitionCount() != (1 + mapId % 4) * (1 + mapId % 3))
                ++wrongCount;
        }

        CHECK(missing == 0);
        CHECK(wrongCount == 0);
        CHECK(mgr->GetLayout(1000000 + Entries) == nullptr);
        CHECK(mgr->GetLayout(0) == nullptr);
    }

    SECTION("a megabyte of digits in any position is an overflow not a wrap-around")
    {
        std::string const digits(1000000, '9');

        mgr->Configure(true, digits + ":2x2,1:2x2", 0, 400.0f);
        CHECK(mgr->GetLayout(4294967295u) == nullptr);
        CHECK(mgr->GetLayout(1) != nullptr);

        mgr->Configure(true, "0:" + digits + "x2,1:2x2", 0, 400.0f);
        CHECK(mgr->GetLayout(0) == nullptr);
        CHECK(mgr->GetLayout(1) != nullptr);

        mgr->Configure(true, "0:2x" + digits + ",1:2x2", 0, 400.0f);
        CHECK(mgr->GetLayout(0) == nullptr);
        CHECK(mgr->GetLayout(1) != nullptr);
    }

    SECTION("long runs of separators and junk around one valid entry")
    {
        std::string config(50000, ',');
        config += std::string(50000, 'x');
        config += ',';
        config += std::string(50000, ':');
        config += ",3:2x4,";
        config += std::string(50000, ' ');
        config += std::string(50000, ',');

        mgr->Configure(true, config, 0, 400.0f);
        REQUIRE(mgr->GetLayout(3) != nullptr);
        CHECK(mgr->GetLayout(3)->GetPartitionCount() == 8);
        CHECK(mgr->GetLayout(0) == nullptr);
    }
}

// Confirmed findings F58 / F97, fixed by MP-058/MP-097: Configure used to bound each axis only by
// MAX_NUMBER_OF_GRIDS, so "0:64x64" was accepted. It now rejects more than MAX_MAP_PARTITIONS_PER_AXIS
// per axis or MAX_MAP_PARTITIONS_PER_MAP partitions in all.
TEST_CASE("MP/F58 MP/F97 Configure rejects an absurd shard count such as 0:64x64", "[partition][layout]")
{
    MgrRestore restore;

    // fixed by MP-058/MP-097: at most MAX_MAP_PARTITIONS_PER_AXIS per axis and MAX_MAP_PARTITIONS_PER_MAP in all
    for (auto [columns, rows] : { std::pair<uint32, uint32>{ 64, 64 }, { 32, 32 }, { 64, 32 }, { 17, 17 }, { 22, 1 }, { 9, 8 } })
    {
        INFO("layout " << columns << "x" << rows);
        CHECK(ConfigureSingle(columns, rows) == nullptr);
    }
    for (auto [columns, rows] : { std::pair<uint32, uint32>{ 21, 3 }, { 3, 21 }, { 8, 8 }, { 21, 1 } })
    {
        INFO("layout " << columns << "x" << rows);
        MapPartitionLayout const* layout = ConfigureSingle(columns, rows);
        REQUIRE(layout != nullptr);
        CHECK(layout->GetPartitionCount() == columns * rows);
    }
}

TEST_CASE("MapPartitionMgr props: Configure stores the scalar settings in every state and gates layouts on enabled", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionMgr* mgr = MapPartitionMgr::instance();

    SECTION("disabled: scalars are stored and nothing is opted in")
    {
        mgr->Configure(false, "0:2x2,1:3x3"sv, 123, 77.5f);
        CHECK_FALSE(mgr->IsEnabled());
        CHECK(mgr->GetMinPopulationForFanout() == 123);
        CHECK(mgr->GetHaloWidth() == 77.5f);
        CHECK(mgr->GetLayout(0) == nullptr);
        CHECK(mgr->GetLayout(1) == nullptr);
    }

    SECTION("enabled with an empty list: enabled but no map is opted in")
    {
        mgr->Configure(true, ""sv, 9, 400.0f);
        CHECK(mgr->IsEnabled());
        CHECK(mgr->GetMinPopulationForFanout() == 9);
        CHECK(mgr->GetLayout(0) == nullptr);
        CHECK(mgr->GetLayout(1) == nullptr);
    }

    SECTION("disabling after enabling drops every layout and enabling again needs the list again")
    {
        mgr->Configure(true, "0:2x2"sv, 0, 400.0f);
        REQUIRE(mgr->GetLayout(0) != nullptr);

        mgr->Configure(false, "0:2x2"sv, 0, 400.0f);
        CHECK(mgr->GetLayout(0) == nullptr);

        mgr->Configure(true, ""sv, 0, 400.0f);
        CHECK(mgr->GetLayout(0) == nullptr);
    }

    SECTION("the restore used by these tests leaves the documented neutral state")
    {
        mgr->Configure(true, "0:2x2"sv, 50, 400.0f);
        mgr->Configure(false, ""sv, 0, 0.0f);
        CHECK_FALSE(mgr->IsEnabled());
        CHECK(mgr->GetMinPopulationForFanout() == 0);
        CHECK(mgr->GetHaloWidth() == 0.0f);
        CHECK(mgr->GetLayout(0) == nullptr);
    }
}

TEST_CASE("MapPartitionMgr props: a layout copied before a re-Configure keeps its own partitions", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionMgr* mgr = MapPartitionMgr::instance();

    // This is the contract Map relies on (Map::_cachedPartitionLayout): a Map copies the layout
    // at construction and is not affected by a later Configure(), including a disable.
    mgr->Configure(true, "0:2x2"sv, 0, 400.0f);
    REQUIRE(mgr->GetLayout(0) != nullptr);
    MapPartitionLayout const frozen = *mgr->GetLayout(0);

    mgr->Configure(true, "0:3x3"sv, 0, 400.0f);
    REQUIRE(mgr->GetLayout(0) != nullptr);
    CHECK(mgr->GetLayout(0)->GetPartitionCount() == 9);
    CHECK(frozen.GetPartitionCount() == 4);

    mgr->Configure(false, ""sv, 0, 0.0f);
    CHECK(mgr->GetLayout(0) == nullptr);
    CHECK(frozen.GetPartitionCount() == 4);
    CHECK(frozen.GetPartitionIndex(0, 0) == Optional<uint32>(0));
    CHECK(frozen.GetPartitionIndex(63, 63) == Optional<uint32>(3));
    CHECK(frozen.GetRange(3).MinGridX == 32);
    CHECK(frozen.IsNearBoundary(-50.0f, -5000.0f, 100.0f));
    CHECK_FALSE(frozen.IsNearBoundary(-5000.0f, -5000.0f, 100.0f));
}

// ---------------------------------------------------------------------------------------------
// Kill switch: SetForceDisabled / IsForceDisabled
// ---------------------------------------------------------------------------------------------

TEST_CASE("MapPartitionMgr props: the kill switch is a set - idempotent and independent per map id", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionMgr* mgr = MapPartitionMgr::instance();
    constexpr uint32 Base = 880000;

    // setting twice then clearing once clears it (not a counter)
    mgr->SetForceDisabled(Base, true);
    mgr->SetForceDisabled(Base, true);
    CHECK(mgr->IsForceDisabled(Base));
    mgr->SetForceDisabled(Base, false);
    CHECK_FALSE(mgr->IsForceDisabled(Base));

    // clearing something that was never set is harmless
    mgr->SetForceDisabled(Base + 1, false);
    CHECK_FALSE(mgr->IsForceDisabled(Base + 1));

    // many ids, every second one set: each reads back its own state
    constexpr uint32 Count = 500;
    for (uint32 i = 0; i < Count; ++i)
        mgr->SetForceDisabled(Base + 10 + i, i % 2 == 0);

    uint32 wrong = 0;
    for (uint32 i = 0; i < Count; ++i)
        if (mgr->IsForceDisabled(Base + 10 + i) != (i % 2 == 0))
            ++wrong;
    CHECK(wrong == 0);

    // boundary map ids are ordinary keys
    mgr->SetForceDisabled(0xFFFFFFFFu, true);
    CHECK(mgr->IsForceDisabled(0xFFFFFFFFu));
    CHECK_FALSE(mgr->IsForceDisabled(0xFFFFFFFEu));
    mgr->SetForceDisabled(0xFFFFFFFFu, false);

    // Configure(false) does not clear the switch either (existing tests cover Configure(true))
    mgr->SetForceDisabled(Base + 3, true);
    mgr->Configure(false, ""sv, 0, 0.0f);
    CHECK(mgr->IsForceDisabled(Base + 3));
    mgr->SetForceDisabled(Base + 3, false);

    // clean up and prove it
    for (uint32 i = 0; i < Count; ++i)
        mgr->SetForceDisabled(Base + 10 + i, false);

    uint32 leftOver = 0;
    for (uint32 i = 0; i < Count + 10; ++i)
        if (mgr->IsForceDisabled(Base + i))
            ++leftOver;
    CHECK(leftOver == 0);
}

// A completed SetForceDisabled() must be visible to every IsForceDisabled() that starts after it,
// on any thread. The writer flips the switch, publishes a phase number, and does not flip again
// until every reader has acknowledged that phase, so each reader's first read in a phase has
// exactly one legal answer. Between acknowledgements the readers keep polling, which overlaps the
// writer's next SetForceDisabled (the part ThreadSanitizer checks).
TEST_CASE("MapPartitionMgr props: a kill switch write is visible to concurrently polling reader threads", "[partition][layout]")
{
    MgrRestore restore;
    MapPartitionMgr* mgr = MapPartitionMgr::instance();

    constexpr uint32 ToggledId = 881000;
    constexpr uint32 NeverId = 881001;
    constexpr uint32 AlwaysId = 881002;
    constexpr uint32 Readers = 4;
    uint32 const phases = 2000 * StressScale();

    mgr->SetForceDisabled(ToggledId, false);
    mgr->SetForceDisabled(NeverId, false);
    mgr->SetForceDisabled(AlwaysId, true);

    std::atomic<uint32> phase{ 0 };            // phase p: ToggledId is force-disabled iff p is odd
    std::atomic<bool> done{ false };
    std::atomic<bool> timedOut{ false };
    std::atomic<uint32> staleReads{ 0 };       // first read of a phase did not see the write
    std::atomic<uint32> neverIdWasSet{ 0 };
    std::atomic<uint32> alwaysIdWasClear{ 0 };
    std::atomic<uint64> polls{ 0 };
    std::vector<std::atomic<uint32>> acked(Readers);
    for (std::atomic<uint32>& ack : acked)
        ack.store(0);

    std::vector<std::thread> threads;
    for (uint32 reader = 0; reader < Readers; ++reader)
    {
        threads.emplace_back([&, reader]
        {
            uint32 lastAcked = 0;
            uint64 localPolls = 0;
            while (!done.load())
            {
                uint32 const current = phase.load();
                bool const toggled = mgr->IsForceDisabled(ToggledId);
                if (mgr->IsForceDisabled(NeverId))
                    ++neverIdWasSet;
                if (!mgr->IsForceDisabled(AlwaysId))
                    ++alwaysIdWasClear;
                ++localPolls;

                if (current != lastAcked)
                {
                    // the writer is blocked until this reader acknowledges `current`, so the
                    // value read above was read while phase `current` was in force
                    if (toggled != (current % 2 == 1))
                        ++staleReads;
                    lastAcked = current;
                    acked[reader].store(current);
                }
            }

            polls += localPolls;
        });
    }

    auto const deadline = DeadlineIn(60);
    for (uint32 p = 1; p <= phases && !timedOut.load(); ++p)
    {
        mgr->SetForceDisabled(ToggledId, p % 2 == 1);
        phase.store(p);

        for (uint32 reader = 0; reader < Readers; ++reader)
        {
            while (acked[reader].load() != p)
            {
                if (std::chrono::steady_clock::now() > deadline)
                {
                    timedOut = true;
                    break;
                }
                std::this_thread::yield();
            }
        }
    }

    done = true;
    for (std::thread& thread : threads)
        thread.join();

    mgr->SetForceDisabled(ToggledId, false);
    mgr->SetForceDisabled(AlwaysId, false);

    REQUIRE_FALSE(timedOut.load());
    CHECK(staleReads.load() == 0);
    CHECK(neverIdWasSet.load() == 0);
    CHECK(alwaysIdWasClear.load() == 0);
    CHECK(polls.load() >= uint64(phases) * Readers);
    CHECK_FALSE(mgr->IsForceDisabled(ToggledId));
    CHECK_FALSE(mgr->IsForceDisabled(AlwaysId));
}

// Free-running version for ThreadSanitizer: two writers insert and erase a spread of map ids
// (forcing the underlying hash set to grow, rehash and shrink) while readers poll the switch and
// use a private copy of a MapPartitionLayout through its const interface, the way concurrently
// updating Maps do. Pass/fail does not depend on how the threads interleave: the invariants are
// the two ids no writer touches, the layout answers computed up front, and the final state.
TEST_CASE("MapPartitionMgr props: kill switch toggled by two writers under polling readers stays consistent", "[partition][layout][stress]")
{
    MgrRestore restore;
    MapPartitionMgr* mgr = MapPartitionMgr::instance();

    constexpr uint32 Base = 882000;
    constexpr uint32 Spread = 64;              // writers toggle Base .. Base + Spread - 1
    constexpr uint32 NeverId = Base + 1000;
    constexpr uint32 AlwaysId = Base + 1001;
    constexpr uint32 Readers = 4;
    constexpr uint32 Writers = 2;
    uint32 const writerRounds = 300 * StressScale();

    mgr->Configure(true, Spec(PropsMapId, 3, 3), 0, 400.0f);
    REQUIRE(mgr->GetLayout(PropsMapId) != nullptr);
    MapPartitionLayout const layout = *mgr->GetLayout(PropsMapId);   // private copy, like a Map takes

    // reference answers, computed single-threaded
    struct Probe
    {
        float X;
        float Y;
        Optional<uint32> Index;
        bool Near;
    };

    std::vector<Probe> probes;
    Lcg random(0x7E57u);
    for (uint32 i = 0; i < 64; ++i)
    {
        float const x = random.NextCoord(16000.0f);
        float const y = random.NextCoord(16000.0f);
        probes.push_back({ x, y, IndexAtWorld(layout, x, y), layout.IsNearBoundary(x, y, 400.0f) });
    }

    mgr->SetForceDisabled(NeverId, false);
    mgr->SetForceDisabled(AlwaysId, true);

    std::atomic<uint32> ready{ 0 };
    std::atomic<bool> go{ false };
    std::atomic<bool> startTimedOut{ false };
    std::atomic<uint32> writersDone{ 0 };
    std::atomic<uint32> neverIdWasSet{ 0 };
    std::atomic<uint32> alwaysIdWasClear{ 0 };
    std::atomic<uint32> layoutMismatch{ 0 };
    std::atomic<uint64> readerLoops{ 0 };

    auto waitForGo = [&]
    {
        ++ready;
        auto const deadline = DeadlineIn(30);
        while (!go.load())
        {
            if (std::chrono::steady_clock::now() > deadline)
            {
                startTimedOut = true;
                return;
            }
            std::this_thread::yield();
        }
    };

    std::vector<std::thread> threads;
    for (uint32 writer = 0; writer < Writers; ++writer)
    {
        threads.emplace_back([&, writer]
        {
            waitForGo();
            for (uint32 round = 0; round < writerRounds; ++round)
            {
                // both writers walk the same ids, in opposite directions and opposite phase
                for (uint32 i = 0; i < Spread; ++i)
                    mgr->SetForceDisabled(Base + (writer == 0 ? i : Spread - 1 - i), (round + writer) % 2 == 0);
            }

            ++writersDone;
        });
    }

    for (uint32 reader = 0; reader < Readers; ++reader)
    {
        threads.emplace_back([&, reader]
        {
            waitForGo();
            uint64 loops = 0;
            uint32 minimumLoops = 200;   // runs even if the writers finish before this thread starts
            while (writersDone.load() < Writers || minimumLoops > 0)
            {
                if (minimumLoops > 0)
                    --minimumLoops;

                if (mgr->IsForceDisabled(NeverId))
                    ++neverIdWasSet;
                if (!mgr->IsForceDisabled(AlwaysId))
                    ++alwaysIdWasClear;
                // result intentionally unused: any value is legal while the writers run
                (void)mgr->IsForceDisabled(Base + uint32((loops + reader) % Spread));

                Probe const& probe = probes[(loops + reader) % probes.size()];
                if (IndexAtWorld(layout, probe.X, probe.Y) != probe.Index || layout.IsNearBoundary(probe.X, probe.Y, 400.0f) != probe.Near)
                    ++layoutMismatch;

                ++loops;
            }

            readerLoops += loops;
        });
    }

    // start everybody together once all threads exist (watchdog: nobody waits forever)
    auto const startDeadline = DeadlineIn(30);
    while (ready.load() < Readers + Writers && std::chrono::steady_clock::now() < startDeadline)
        std::this_thread::yield();
    bool const allReady = ready.load() == Readers + Writers;
    go = true;

    for (std::thread& thread : threads)
        thread.join();

    // Each id in the spread ends in the state one of the two writers wrote last; the two wrote
    // opposite values, so nothing is asserted per id. Clearing must work from any end state.
    for (uint32 i = 0; i < Spread; ++i)
        mgr->SetForceDisabled(Base + i, false);
    mgr->SetForceDisabled(AlwaysId, false);

    uint32 leftOver = 0;
    for (uint32 i = 0; i < Spread; ++i)
        if (mgr->IsForceDisabled(Base + i))
            ++leftOver;

    REQUIRE(allReady);
    REQUIRE_FALSE(startTimedOut.load());
    CHECK(writersDone.load() == Writers);
    CHECK(neverIdWasSet.load() == 0);
    CHECK(alwaysIdWasClear.load() == 0);
    CHECK(layoutMismatch.load() == 0);
    CHECK(readerLoops.load() >= uint64(Readers) * 200);
    CHECK(leftOver == 0);
    CHECK_FALSE(mgr->IsForceDisabled(AlwaysId));
    CHECK_FALSE(mgr->IsForceDisabled(NeverId));
}
