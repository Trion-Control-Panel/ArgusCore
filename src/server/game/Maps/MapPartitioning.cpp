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

#include "MapPartitioning.h"
#include "GridDefines.h"
#include "Log.h"
#include "PartitionWorkerPool.h"
#include "StringConvert.h"
#include "Util.h"

MapPartitionLayout::MapPartitionLayout(std::vector<PartitionGridRange> ranges) : _ranges(std::move(ranges))
{
}

Optional<uint32> MapPartitionLayout::GetPartitionIndex(uint32 gridX, uint32 gridY) const
{
    for (uint32 i = 0; i < _ranges.size(); ++i)
        if (_ranges[i].Contains(gridX, gridY))
            return i;

    return {};
}

namespace
{
    // MP-053: same formula as Trinity::ComputeGridCoord for one axis, clamped to the grid space,
    // so a probe past either map edge stays in the edge grid instead of reporting a boundary.
    uint32 ComputeClampedGridCoord(float world)
    {
        double grid = (double(world) - CENTER_GRID_OFFSET) / SIZE_OF_GRIDS + CENTER_GRID_ID + 0.5;
        if (!(grid >= 0.0))
            return 0;
        if (grid >= double(MAX_NUMBER_OF_GRIDS))
            return MAX_NUMBER_OF_GRIDS - 1;
        return uint32(grid);
    }
}

bool MapPartitionLayout::IsNearBoundary(float worldX, float worldY, float haloWidth) const
{
    GridCoord center = Trinity::ComputeGridCoord(worldX, worldY);
    Optional<uint32> own = GetPartitionIndex(center.x_coord, center.y_coord);
    if (!own)
        return false;

    static constexpr float axisOffsets[4][2] = { { 1.f, 0.f }, { -1.f, 0.f }, { 0.f, 1.f }, { 0.f, -1.f } };
    for (auto const& offset : axisOffsets)
    {
        uint32 probeX = ComputeClampedGridCoord(worldX + offset[0] * haloWidth);
        uint32 probeY = ComputeClampedGridCoord(worldY + offset[1] * haloWidth);
        if (GetPartitionIndex(probeX, probeY) != own)
            return true;
    }

    return false;
}

MapPartitionMgr* MapPartitionMgr::instance()
{
    static MapPartitionMgr instance;
    return &instance;
}

namespace
{
    // Splits the full [0, MAX_NUMBER_OF_GRIDS) grid space into columns*rows rectangles as
    // evenly as possible, every grid coordinate covered by exactly one range with no gaps.
    // MP-051: column c spans [c * 64 / columns, (c + 1) * 64 / columns), so widths differ by at
    // most one grid instead of the last column/row absorbing the whole remainder.
    std::vector<PartitionGridRange> BuildEvenSplit(uint32 columns, uint32 rows)
    {
        std::vector<PartitionGridRange> ranges;
        ranges.reserve(size_t(columns) * rows);

        for (uint32 row = 0; row < rows; ++row)
        {
            for (uint32 col = 0; col < columns; ++col)
            {
                PartitionGridRange range;
                range.MinGridX = col * MAX_NUMBER_OF_GRIDS / columns;
                range.MaxGridX = (col + 1) * MAX_NUMBER_OF_GRIDS / columns - 1;
                range.MinGridY = row * MAX_NUMBER_OF_GRIDS / rows;
                range.MaxGridY = (row + 1) * MAX_NUMBER_OF_GRIDS / rows - 1;
                ranges.push_back(range);
            }
        }

        return ranges;
    }
}

void MapPartitionMgr::Configure(bool enabled, std::string_view mapIdsConfig, uint32 minPopulationForFanout, float haloWidth)
{
    // Every already-constructed Map took its own independent copy of whatever layout existed at
    // ITS construction time (Map::_cachedPartitionLayout - see that member's comment in Map.h)
    // and never queries this manager again afterward, so changes made here only take effect
    // for Maps constructed AFTER this point. Continent maps are never re-created, so
    // World::LoadConfigSettings only calls this at startup and never on a .reload config
    // (MP-047). This is deliberate, not a limitation to fix later - a live
    // resize of an already-populated set of per-shard containers is exactly the unsafe
    // operation this design avoids (see ARGUSCORE_FIXES.md for the reload-desync issue this
    // caching was added to prevent).
    _enabled = enabled;
    _minPopulationForFanout = minPopulationForFanout;
    _haloWidth = haloWidth;
    _mapIdsConfig = mapIdsConfig;
    _layouts.clear();

    if (!_enabled)
        return;

    for (std::string_view entry : Trinity::Tokenize(mapIdsConfig, ',', false))
    {
        // entry shape: "<mapId>:<columns>x<rows>"
        size_t colonPos = entry.find(':');
        size_t xPos = colonPos != std::string_view::npos ? entry.find('x', colonPos + 1) : std::string_view::npos;

        Optional<uint32> mapId = colonPos != std::string_view::npos ? Trinity::StringTo<uint32>(entry.substr(0, colonPos)) : std::nullopt;
        Optional<uint32> columns = xPos != std::string_view::npos ? Trinity::StringTo<uint32>(entry.substr(colonPos + 1, xPos - colonPos - 1)) : std::nullopt;
        Optional<uint32> rows = xPos != std::string_view::npos ? Trinity::StringTo<uint32>(entry.substr(xPos + 1)) : std::nullopt;

        if (!mapId || !columns || !rows || *columns == 0 || *rows == 0)
        {
            TC_LOG_ERROR("server.loading", "Map.Partitioning.MapIds: malformed or out-of-range entry '{}' (expected mapId:ColumnsxRows), skipped", entry);
            continue;
        }

        // MP-048: bound each axis first, so the product below cannot overflow.
        if (*columns > MAX_MAP_PARTITIONS_PER_AXIS || *rows > MAX_MAP_PARTITIONS_PER_AXIS || (*columns) * (*rows) > MAX_MAP_PARTITIONS_PER_MAP)
        {
            TC_LOG_ERROR("server.loading", "Map.Partitioning.MapIds: entry '{}' exceeds the limit of {} partitions per axis or {} per map, skipped",
                entry, MAX_MAP_PARTITIONS_PER_AXIS, MAX_MAP_PARTITIONS_PER_MAP);
            continue;
        }

        if (_layouts.find(*mapId) != _layouts.end())
        {
            TC_LOG_ERROR("server.loading", "Map.Partitioning.MapIds: duplicate entry for map {}, keeping the first one, skipped '{}'", *mapId, entry);
            continue;
        }

        _layouts.emplace(*mapId, MapPartitionLayout(BuildEvenSplit(*columns, *rows)));
        TC_LOG_INFO("server.loading", "Map.Partitioning: map {} split into {}x{} ({}) partitions", *mapId, *columns, *rows, (*columns) * (*rows));
    }
}

MapPartitionLayout const* MapPartitionMgr::GetLayout(uint32 mapId) const
{
    if (!_enabled)
        return nullptr;

    auto itr = _layouts.find(mapId);
    return itr != _layouts.end() ? &itr->second : nullptr;
}

void MapPartitionMgr::SetForceDisabled(uint32 mapId, bool disabled)
{
    std::unique_lock lock(_forceDisabledLock);
    if (disabled)
        _forceDisabledMapIds.insert(mapId);
    else
        _forceDisabledMapIds.erase(mapId);
}

bool MapPartitionMgr::IsForceDisabled(uint32 mapId) const
{
    std::shared_lock lock(_forceDisabledLock);
    return _forceDisabledMapIds.find(mapId) != _forceDisabledMapIds.end();
}

std::shared_ptr<PartitionWorkerPool> MapPartitionMgr::AcquireWorkerPool()
{
    std::lock_guard<std::mutex> lock(_workerPoolLock);
    if (!_workerPool)
    {
        _workerPool = std::make_shared<PartitionWorkerPool>(GetWorkerThreadBudget());
        TC_LOG_INFO("maps", "Map Partitioning: started the shared fan-out pool with {} threads.", _workerPool->GetThreadCount());
    }
    _workerPoolUsed = true;
    return _workerPool;
}

void MapPartitionMgr::ReleaseIdleWorkerPool(uint32 diff)
{
    std::shared_ptr<PartitionWorkerPool> released;
    {
        std::lock_guard<std::mutex> lock(_workerPoolLock);
        if (!_workerPool)
            return;

        if (_workerPoolUsed)
        {
            _workerPoolUsed = false;
            _workerPoolIdleMs = 0;
            return;
        }

        _workerPoolIdleMs += diff;
        if (_workerPoolIdleMs < WORKER_POOL_IDLE_RELEASE_MS)
            return;

        released = std::move(_workerPool);
        _workerPoolIdleMs = 0;
    }

    // joined outside the lock; no map holds a reference between ticks, so this is the last one
    TC_LOG_INFO("maps", "Map Partitioning: shared fan-out pool idle for {} s, released.", WORKER_POOL_IDLE_RELEASE_MS / 1000);
    released.reset();
}

bool MapPartitionMgr::HasWorkerPool() const
{
    std::lock_guard<std::mutex> lock(_workerPoolLock);
    return _workerPool != nullptr;
}

uint32 MapPartitionMgr::GetWorkerThreadBudget()
{
    uint32 const hardwareThreads = std::thread::hardware_concurrency();
    return hardwareThreads > 1 ? hardwareThreads - 1 : 1;
}
