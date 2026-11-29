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
#include "DetourAlloc.h"
#include "DetourCommon.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "DetourNavMeshQuery.h"
#include "DetourNode.h"
#include "DynamicTree.h"
#include "GameObjectModel.h"
#include "MMapDefines.h"
#include "MMapFactory.h"
#include "MMapManager.h"
#include "ModelIgnoreFlags.h"
#include "PathGenerator.h"
#include "PhaseShift.h"
#include "StringFormat.h"
#include "TerrainMgr.h"
#include "VMapDefinitions.h"
#include "VMapFactory.h"
#include "VMapManager2.h"
#include "World.h"
#include "WorldModel.h"
#include <G3D/AABox.h>
#include <G3D/BoundsTrait.h>
#include <G3D/Quat.h>
#include <G3D/Ray.h>
#include <G3D/Vector3.h>
#include "BoundingIntervalHierarchyWrapper.h"
#include <array>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <future>
#include <random>
#include <set>
#include <shared_mutex>

#ifndef _WIN32
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

// Collision / pathing side of Map Partitioning (commit b006fcbb): MMapManager's per-(instance,
// partition) dtNavMeshQuery bookkeeping and MMapData::NavMeshLock, PathGenerator's choice of
// query and its per-call locking, VMapManager2::InstanceMapTreesLock, DynamicMapTree / BIHWrap
// and the Map wrappers around _dynamicTreeLock, TerrainInfo::GetGrid.
//
// None of this needs client data: every file the code under test reads (a .mmap parameter
// block, .mmtile tiles built with dtCreateNavMeshData, a .vmo box model, GameObjectModels.dtree,
// a .vmtree) is generated at run time into a private scratch directory next to the test binary
// (override with the environment variable ARGUS_TEST_SCRATCH) and removed at process exit.
//
// Lives in tests/game (not tests/common) because the PathGenerator / Map / TerrainInfo cases
// need the shared partition fixture.
//
// Hidden cases:
//   [.crash]      aborts the process by design (ABORT_MSG in production code).
//   [.tsan-known] valid tests on which ThreadSanitizer reports a data race inside PRODUCTION
//                 code (review findings F12/F13/F14/F18/F19, F47, F83). Natively they may
//                 corrupt memory, so they never run by default. Each one names the racing
//                 functions.
// [stress] iteration counts scale with ARGUS_TEST_STRESS (integer multiplier, default 1).

namespace
{
#if defined(__SANITIZE_THREAD__)
#define ARGUS_COLLISION_TEST_TSAN 1
#elif defined(__has_feature)
#if __has_feature(thread_sanitizer)
#define ARGUS_COLLISION_TEST_TSAN 1
#endif
#endif

    // NEW finding made by this file (not in the review list): every ray query against a model box,
    // GameObjectModel::IntersectRay and VMAP::ModelInstance::intersectRay -> G3D::Ray::intersectionTime(AABox)
    // -> G3D::CollisionDetection::collisionTimeForMovingPointFixedAABox, lets its unused `normal` output
    // default to the process-wide scratch global G3D::CollisionDetection::ignore and then WRITES it
    // (collisionLocationForMovingPointFixedAABox, CollisionDetection.cpp:1298-1299). Two threads doing
    // line of sight / height queries at the same time therefore race on that global, under the shared
    // _dynamicTreeLock / InstanceMapTreesLock. The value is never read, so it is harmless natively, but
    // ThreadSanitizer reports it. Cases whose readers issue such ray queries from several threads are
    // valid and pass natively; in a ThreadSanitizer build they are hidden as [.tsan-known].
#ifdef ARGUS_COLLISION_TEST_TSAN
#define ARGUS_G3D_IGNORE_RACE_TAG "[.tsan-known]"
#else
#define ARGUS_G3D_IGNORE_RACE_TAG ""
#endif

    uint32 StressScale()
    {
        static uint32 const scale = []
        {
            if (char const* env = std::getenv("ARGUS_TEST_STRESS"))
            {
                long value = std::strtol(env, nullptr, 10);
                if (value > 0)
                    return uint32(std::min<long>(value, 1000));
            }
            return uint32(1);
        }();
        return scale;
    }

    // native iteration count, divided under ThreadSanitizer (roughly 10x slower), times ARGUS_TEST_STRESS
    uint32 Scaled(uint32 nativeCount, uint32 tsanDivisor = 4)
    {
#ifdef ARGUS_COLLISION_TEST_TSAN
        nativeCount = std::max<uint32>(1, nativeCount / tsanDivisor);
#else
        (void)tsanDivisor;
#endif
        return nativeCount * StressScale();
    }

    // Last line of defence for the multi-threaded cases: if the code under test deadlocks, the
    // run fails loudly instead of hanging forever.
    class Watchdog
    {
    public:
        explicit Watchdog(uint32 seconds = 120) : _thread([this, seconds]
        {
            std::unique_lock<std::mutex> lock(_lock);
            if (!_cv.wait_for(lock, std::chrono::seconds(seconds), [this] { return _disarmed; }))
            {
                std::fprintf(stderr, "PartitionCollisionThreading: watchdog expired after %u s, aborting (deadlock in the code under test)\n", seconds);
                std::fflush(stderr);
                std::abort();
            }
        })
        {
        }

        ~Watchdog()
        {
            {
                std::lock_guard<std::mutex> lock(_lock);
                _disarmed = true;
            }
            _cv.notify_all();
            _thread.join();
        }

    private:
        std::mutex _lock;
        std::condition_variable _cv;
        bool _disarmed = false;
        std::thread _thread;
    };

    // Lets N threads wait for each other so that they are provably running at the same time.
    struct Rendezvous
    {
        explicit Rendezvous(uint32 expected) : Expected(expected) { }

        void ArriveAndWait()
        {
            ++Arrived;
            auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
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

    template <typename T>
    bool IsReady(std::future<T> const& future, std::chrono::milliseconds wait)
    {
        return future.wait_for(wait) == std::future_status::ready;
    }

    // ---------------------------------------------------------------------------------------
    // scratch directory
    // ---------------------------------------------------------------------------------------

    class Scratch
    {
    public:
        static Scratch& Instance()
        {
            static Scratch instance;
            return instance;
        }

        // "data directory" in the shape the engine expects (trailing separator); mmaps/ and vmaps/ exist below it
        std::string const& DataPath() const { return _dataPath; }
        std::string VMapPath() const { return _dataPath + "vmaps/"; }

    private:
        Scratch()
        {
            namespace fs = std::filesystem;
            fs::path root;
            if (char const* env = std::getenv("ARGUS_TEST_SCRATCH"))
                root = env;
            else
            {
                std::error_code ec;
                fs::path exe = fs::read_symlink("/proc/self/exe", ec);
                root = ec ? fs::temp_directory_path() : exe.parent_path();
            }

            std::random_device rd;
            _root = root / Trinity::StringFormat("collision-scratch-{:08x}{:08x}", uint32(rd()), uint32(rd()));
            fs::create_directories(_root / "mmaps");
            fs::create_directories(_root / "vmaps");
            _dataPath = _root.generic_string() + "/";
        }

        ~Scratch()
        {
            std::error_code ec;
            std::filesystem::remove_all(_root, ec);
        }

        std::filesystem::path _root;
        std::string _dataPath;
    };

    bool WriteFile(std::string const& path, void const* data, size_t size)
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out)
            return false;
        out.write(static_cast<char const*>(data), std::streamsize(size));
        return bool(out);
    }

    template <typename T>
    void Append(std::vector<unsigned char>& buffer, T const& value)
    {
        unsigned char const* raw = reinterpret_cast<unsigned char const*>(&value);
        buffer.insert(buffer.end(), raw, raw + sizeof(T));
    }

    // ---------------------------------------------------------------------------------------
    // synthetic nav mesh
    // ---------------------------------------------------------------------------------------

    // A point of the world plane (z is always 0).
    struct Spot
    {
        float X;
        float Y;
    };

    // One nav mesh tile spans the whole world: Detour (x, y, z) = world (y, z, x).
    constexpr float NavOrigin = -20000.0f;
    constexpr float NavTileSize = 40000.0f;
    // Walkable "patches": two 40x20 quads sharing an edge, centred on a Spot. Start() and Dest()
    // lie in different quads, so a path between them needs dtNavMeshQuery::findPath, which leaves
    // its nodes in the query's node pool - the observable that tells WHICH query was used.
    constexpr float PatchHalf = 20.0f;
    constexpr float PatchStep = 10.0f;
    // .mmtile FILE coordinates. Deliberately outside 0..63 so that no grid load/unload of a
    // TerrainInfo (which addresses tiles by grid coordinates) can ever collide with them.
    constexpr int32 MainTileX = 90;
    constexpr int32 MainTileY = 90;
    constexpr int32 SpareTileX = 91;
    constexpr int32 SpareTileY = 91;
    constexpr int32 MissingTileX = 95;
    constexpr int32 MissingTileY = 95;

    Spot PatchStart(Spot const& center) { return { center.X - PatchStep, center.Y }; }
    Spot PatchDest(Spot const& center) { return { center.X + PatchStep, center.Y }; }

    std::vector<Spot> const& DefaultPatchCenters()
    {
        static std::vector<Spot> const centers = { { -8533.0f, -8533.0f }, { -8533.0f, 8533.0f }, { 8533.0f, -8533.0f }, { 8533.0f, 8533.0f } };
        return centers;
    }

    std::string NavParamsFileName(uint32 mapId)
    {
        return Trinity::StringFormat("{}mmaps/{:04}.mmap", Scratch::Instance().DataPath(), mapId);
    }

    std::string NavTileFileName(uint32 mapId, int32 x, int32 y)
    {
        return Trinity::StringFormat("{}mmaps/{:04}{:02}{:02}.mmtile", Scratch::Instance().DataPath(), mapId, x, y);
    }

    bool WriteNavParams(uint32 mapId)
    {
        dtNavMeshParams params;
        std::memset(&params, 0, sizeof(params));
        params.orig[0] = NavOrigin;
        params.orig[1] = 0.0f;
        params.orig[2] = NavOrigin;
        params.tileWidth = NavTileSize;
        params.tileHeight = NavTileSize;
        params.maxTiles = 4;
        params.maxPolys = 64;
        return WriteFile(NavParamsFileName(mapId), &params, sizeof(params));
    }

    // Builds the raw Detour tile (meshTileX, meshTileY) holding one patch per centre.
    std::vector<unsigned char> BuildNavTile(int meshTileX, int meshTileY, std::vector<Spot> const& centers)
    {
        float const bmin[3] = { NavOrigin + float(meshTileX) * NavTileSize, -10.0f, NavOrigin + float(meshTileY) * NavTileSize };
        float const bmax[3] = { bmin[0] + NavTileSize, 10.0f, bmin[2] + NavTileSize };

        static constexpr unsigned short NoNeighbour = 0xffff;
        std::vector<unsigned short> verts;
        std::vector<unsigned short> polys;
        std::vector<unsigned short> flags;
        std::vector<unsigned char> areas;

        for (Spot const& center : centers)
        {
            auto quantize = [](float value, float min) { return static_cast<unsigned short>(std::lround(value - min)); };
            unsigned short const x0 = quantize(center.Y - PatchHalf, bmin[0]);
            unsigned short const x1 = quantize(center.Y + PatchHalf, bmin[0]);
            unsigned short const z0 = quantize(center.X - PatchHalf, bmin[2]);
            unsigned short const z1 = quantize(center.X, bmin[2]);
            unsigned short const z2 = quantize(center.X + PatchHalf, bmin[2]);
            unsigned short const y = 10; // bmin[1] + 10 * ch = height 0

            unsigned short const v = static_cast<unsigned short>(verts.size() / 3);
            unsigned short const p = static_cast<unsigned short>(flags.size());
            // 0:(x0,z0) 1:(x1,z0) 2:(x1,z1) 3:(x0,z1) 4:(x1,z2) 5:(x0,z2)
            for (auto const& xz : std::array<std::array<unsigned short, 2>, 6>{ { { x0, z0 }, { x1, z0 }, { x1, z1 }, { x0, z1 }, { x1, z2 }, { x0, z2 } } })
            {
                verts.push_back(xz[0]);
                verts.push_back(y);
                verts.push_back(xz[1]);
            }

            // quad A (z0..z1): edge 2-3 borders quad B
            for (unsigned short index : { 0, 1, 2, 3 })
                polys.push_back(static_cast<unsigned short>(v + index));
            for (unsigned short neighbour : { NoNeighbour, NoNeighbour, static_cast<unsigned short>(p + 1), NoNeighbour })
                polys.push_back(neighbour);
            // quad B (z1..z2): edge 3-2 borders quad A
            for (unsigned short index : { 3, 2, 4, 5 })
                polys.push_back(static_cast<unsigned short>(v + index));
            for (unsigned short neighbour : { p, NoNeighbour, NoNeighbour, NoNeighbour })
                polys.push_back(neighbour);

            for (int i = 0; i < 2; ++i)
            {
                flags.push_back(NAV_GROUND);
                areas.push_back(NAV_AREA_GROUND);
            }
        }

        dtNavMeshCreateParams params;
        std::memset(&params, 0, sizeof(params));
        params.verts = verts.data();
        params.vertCount = int(verts.size() / 3);
        params.polys = polys.data();
        params.polyFlags = flags.data();
        params.polyAreas = areas.data();
        params.polyCount = int(flags.size());
        params.nvp = 4;
        params.tileX = meshTileX;
        params.tileY = meshTileY;
        params.tileLayer = 0;
        dtVcopy(params.bmin, bmin);
        dtVcopy(params.bmax, bmax);
        params.walkableHeight = 2.0f;
        params.walkableRadius = 0.5f;
        params.walkableClimb = 1.0f;
        params.cs = 1.0f;
        params.ch = 1.0f;
        params.buildBvTree = true;

        unsigned char* data = nullptr;
        int size = 0;
        std::vector<unsigned char> result;
        if (dtCreateNavMeshData(&params, &data, &size))
        {
            result.assign(data, data + size);
            dtFree(data);
        }
        return result;
    }

    bool WriteNavTileFile(uint32 mapId, int32 fileX, int32 fileY, MmapTileHeader const& header, std::vector<unsigned char> const& data)
    {
        std::vector<unsigned char> file;
        Append(file, header);
        file.insert(file.end(), data.begin(), data.end());
        return WriteFile(NavTileFileName(mapId, fileX, fileY), file.data(), file.size());
    }

    bool WriteNavTile(uint32 mapId, int32 fileX, int32 fileY, int meshTileX, int meshTileY, std::vector<Spot> const& centers)
    {
        std::vector<unsigned char> data = BuildNavTile(meshTileX, meshTileY, centers);
        if (data.empty())
            return false;
        MmapTileHeader header;
        header.size = uint32(data.size());
        return WriteNavTileFile(mapId, fileX, fileY, header, data);
    }

    // <mapId>.mmap + the main tile (mesh tile 0,0 with every patch) + a spare tile (mesh tile 1,0,
    // far outside the world) that the load/unload churn tests add and remove.
    bool WriteNavData(uint32 mapId, std::vector<Spot> const& centers)
    {
        return WriteNavParams(mapId)
            && WriteNavTile(mapId, MainTileX, MainTileY, 0, 0, centers)
            && WriteNavTile(mapId, SpareTileX, SpareTileY, 1, 0, { { 0.0f, NavOrigin + 1.5f * NavTileSize } });
    }

    // findNearestPoly x2 + findPath from PatchStart to PatchDest. Returns the number of polygons
    // in the path (2 when everything works) or a negative error code. NOT locked: callers hold
    // MMapData::NavMeshLock (shared) when a writer may be around.
    int32 FindPathAcrossPatch(dtNavMeshQuery const* query, Spot const& center)
    {
        dtQueryFilter filter;
        filter.setIncludeFlags(NAV_GROUND);
        filter.setExcludeFlags(0);

        Spot const from = PatchStart(center);
        Spot const to = PatchDest(center);
        float const start[3] = { from.Y, 0.0f, from.X };
        float const end[3] = { to.Y, 0.0f, to.X };
        float const extents[3] = { 3.0f, 5.0f, 3.0f };
        float startOnPoly[3];
        float endOnPoly[3];
        dtPolyRef startRef = 0;
        dtPolyRef endRef = 0;
        if (dtStatusFailed(query->findNearestPoly(start, extents, &filter, &startRef, startOnPoly)) || !startRef)
            return -1;
        if (dtStatusFailed(query->findNearestPoly(end, extents, &filter, &endRef, endOnPoly)) || !endRef)
            return -2;
        if (startRef == endRef)
            return -3;

        dtPolyRef path[8];
        int pathLength = 0;
        if (dtStatusFailed(query->findPath(startRef, endRef, startOnPoly, endOnPoly, &filter, path, &pathLength, 8)))
            return -4;
        return pathLength;
    }

    // Nodes left in the query's A* node pool by its most recent findPath (0 for a query that never ran one).
    int32 NodeCount(dtNavMeshQuery const* query)
    {
        return query->getNodePool()->getNodeCount();
    }

    // Is the nav mesh lock free right now? Asked from a helper thread, because try_lock() on a
    // shared_mutex the calling thread itself may hold is undefined behaviour.
    bool IsLockFreeSeenFromAnotherThread(std::shared_mutex& lock)
    {
        return std::async(std::launch::async, [&lock]
        {
            if (!lock.try_lock())
                return false;
            lock.unlock();
            return true;
        }).get();
    }

    struct WorldBoolConfigGuard
    {
        WorldBoolConfigGuard(WorldBoolConfigs index, bool value) : _index(index), _saved(sWorld->getBoolConfig(index))
        {
            sWorld->setBoolConfig(_index, value);
        }

        ~WorldBoolConfigGuard() { sWorld->setBoolConfig(_index, _saved); }

    private:
        WorldBoolConfigs _index;
        bool _saved;
    };

    // Gives the fixture's map a real nav mesh in the GLOBAL MMapManager (the one PathGenerator
    // uses): one query per shard, exactly what TerrainInfo::LoadMMapInstance does when mmap data
    // exists, and one patch around every shard centre. Declare it AFTER the PartitionTestMap.
    class FixtureNavMesh
    {
    public:
        explicit FixtureNavMesh(PartitionTestMap& fixture, bool enablePathfinding = true) : _mapId(fixture.GetMapId()),
            _instanceId(fixture.GetMap().GetInstanceId()), _mmapConfig(CONFIG_ENABLE_MMAPS, enablePathfinding)
        {
            for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
            {
                Position center = fixture.ShardCenter(shard);
                _centers.push_back({ std::round(center.GetPositionX()), std::round(center.GetPositionY()) });
            }

            MMAP::MMapManager* mgr = MMAP::MMapFactory::createOrGetMMapManager();
            _ok = WriteNavData(_mapId, _centers);
            for (uint32 shard = 0; _ok && shard < fixture.GetShardCount(); ++shard)
                _ok = mgr->loadMapInstance(Scratch::Instance().DataPath(), _mapId, _mapId, _instanceId, shard);
            _ok = _ok && mgr->loadMap(Scratch::Instance().DataPath(), _mapId, MainTileX, MainTileY);
        }

        ~FixtureNavMesh()
        {
            // drops the mesh, its tiles and every query; the Map's own UnloadMMapInstance then finds nothing
            MMAP::MMapFactory::createOrGetMMapManager()->unloadMap(_mapId);
        }

        bool IsLoaded() const { return _ok; }
        Spot const& Center(uint32 shard) const { return _centers[shard]; }
        Spot Start(uint32 shard) const { return PatchStart(_centers[shard]); }
        Spot Dest(uint32 shard) const { return PatchDest(_centers[shard]); }
        dtNavMeshQuery const* Query(uint32 shard) const
        {
            return MMAP::MMapFactory::createOrGetMMapManager()->GetNavMeshQuery(_mapId, _mapId, _instanceId, shard);
        }
        std::shared_mutex* Lock() const { return MMAP::MMapFactory::createOrGetMMapManager()->GetNavMeshLock(_mapId); }
        bool UnloadQuery(uint32 shard) { return MMAP::MMapFactory::createOrGetMMapManager()->unloadMapInstance(_mapId, _mapId, _instanceId, shard); }

    private:
        uint32 _mapId;
        uint32 _instanceId;
        WorldBoolConfigGuard _mmapConfig;
        std::vector<Spot> _centers;
        bool _ok = false;
    };

    bool IsRealPath(PathGenerator const& generator)
    {
        return (generator.GetPathType() & PATHFIND_NORMAL) != 0
            && (generator.GetPathType() & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH | PATHFIND_INCOMPLETE)) == 0
            && generator.GetPath().size() >= 2;
    }

    // ---------------------------------------------------------------------------------------
    // synthetic game object model (a 4x4x4 box)
    // ---------------------------------------------------------------------------------------

    constexpr uint32 BoxDisplayId = 0x7E570B0C;
    constexpr char BoxModelName[] = "argus_test_box";
    constexpr float BoxHalf = 2.0f;
    constexpr float BoxHeight = 4.0f;

    bool EnsureBoxModelFiles()
    {
        static bool const ok = []
        {
            G3D::Vector3 const lo(-BoxHalf, -BoxHalf, 0.0f);
            G3D::Vector3 const hi(BoxHalf, BoxHalf, BoxHeight);

            std::vector<G3D::Vector3> vertices;
            for (int i = 0; i < 8; ++i)
                vertices.emplace_back((i & 1) ? hi.x : lo.x, (i & 2) ? hi.y : lo.y, (i & 4) ? hi.z : lo.z);
            std::vector<VMAP::MeshTriangle> triangles =
            {
                { 0, 1, 3 }, { 0, 3, 2 }, { 4, 5, 7 }, { 4, 7, 6 },     // bottom, top
                { 0, 1, 5 }, { 0, 5, 4 }, { 2, 3, 7 }, { 2, 7, 6 },     // y = lo, y = hi
                { 0, 2, 6 }, { 0, 6, 4 }, { 1, 3, 7 }, { 1, 7, 5 }      // x = lo, x = hi
            };

            std::vector<VMAP::GroupModel> groups;
            groups.emplace_back(0, 1, G3D::AABox(lo, hi));
            groups.back().setMeshData(std::move(vertices), std::move(triangles));
            VMAP::WorldModel model;
            model.setRootWmoID(1);
            model.setGroupModels(groups);
            if (!model.writeFile(Scratch::Instance().VMapPath() + BoxModelName + ".vmo"))
                return false;

            std::vector<unsigned char> list;
            list.insert(list.end(), VMAP::VMAP_MAGIC, VMAP::VMAP_MAGIC + 8);
            Append(list, BoxDisplayId);
            Append(list, uint32(sizeof(BoxModelName) - 1));
            list.insert(list.end(), BoxModelName, BoxModelName + sizeof(BoxModelName) - 1);
            for (G3D::Vector3 const& corner : { lo, hi })
            {
                Append(list, corner.x);
                Append(list, corner.y);
                Append(list, corner.z);
            }
            if (!WriteFile(Scratch::Instance().VMapPath() + VMAP::GAMEOBJECT_MODELS, list.data(), list.size()))
                return false;

            return LoadGameObjectModelList(Scratch::Instance().DataPath());
        }();
        return ok;
    }

    // What the fake model owner reports / records. OnTreeRead runs on the thread that is in the
    // middle of reading the dynamic tree (GameObjectModel::IntersectRay / GetLocationInfo call
    // owner->IsSpawned() first) - the hook the lock-probe tests hang their probes on.
    struct ModelOwnerState
    {
        std::atomic<bool> Spawned{ true };
        std::atomic<uint32> TreeReads{ 0 };
        std::function<void()> OnTreeRead;
    };

    class FakeModelOwner final : public GameObjectModelOwnerBase
    {
    public:
        FakeModelOwner(std::shared_ptr<ModelOwnerState> state, G3D::Vector3 const& position) : _state(std::move(state)), _position(position) { }

        bool IsSpawned() const override
        {
            ++_state->TreeReads;
            if (_state->OnTreeRead)
                _state->OnTreeRead();
            return _state->Spawned.load();
        }

        uint32 GetDisplayId() const override { return BoxDisplayId; }
        uint8 GetNameSetId() const override { return 0; }
        bool IsInPhase(PhaseShift const& /*phaseShift*/) const override { return true; }
        G3D::Vector3 GetPosition() const override { return _position; }
        G3D::Quat GetRotation() const override { return G3D::Quat(); }
        float GetScale() const override { return 1.0f; }
        void DebugVisualizeCorner(G3D::Vector3 const& /*corner*/) const override { }

    private:
        std::shared_ptr<ModelOwnerState> _state;
        G3D::Vector3 _position;
    };

    struct TestModel
    {
        std::shared_ptr<ModelOwnerState> State;
        std::unique_ptr<GameObjectModel> Model;
    };

    // A collision-enabled box occupying [x-2, x+2] x [y-2, y+2] x [z, z+4]; Model is null if the files could not be made.
    TestModel MakeBoxModel(float x, float y, float z)
    {
        TestModel result;
        if (!EnsureBoxModelFiles())
            return result;
        result.State = std::make_shared<ModelOwnerState>();
        result.Model.reset(GameObjectModel::Create(std::make_unique<FakeModelOwner>(result.State, G3D::Vector3(x, y, z)), Scratch::Instance().DataPath()));
        if (result.Model)
            result.Model->EnableCollision(true);
        return result;
    }

    // Keeps a model in a Map's dynamic tree for a scope. Declare after the PartitionTestMap and the TestModel.
    struct MapModelGuard
    {
        MapModelGuard(Map& map, GameObjectModel const& model, bool balance) : _map(map), _model(model)
        {
            _map.InsertGameObjectModel(_model);
            if (balance)
                _map.Balance();
        }

        ~MapModelGuard() { _map.RemoveGameObjectModel(_model); }

    private:
        Map& _map;
        GameObjectModel const& _model;
    };

    // Answers "does this Map read of the dynamic tree hold _dynamicTreeLock?" without touching
    // Map's privates: the first time the read reaches the model (ModelOwnerState::OnTreeRead, on
    // the reading thread, in the middle of the BIH traversal) a second thread calls Map::Balance(),
    // which needs the lock exclusively. A reader holding the shared lock keeps that writer out
    // until the read returns; an unlocked reader lets it straight in. Balance() itself is a no-op
    // here (the tree was balanced beforehand), so the probe does not disturb the read.
    class DynamicTreeLockProbe
    {
    public:
        struct Result
        {
            bool ReachedModel;      // the read actually consulted the dynamic tree
            bool WriterKeptOut;     // ... and a concurrent Map::Balance() could not get in while it did
        };

        DynamicTreeLockProbe(Map& map, ModelOwnerState& state) : _map(map), _state(state)
        {
            _state.OnTreeRead = [this] { OnTreeRead(); };
        }

        ~DynamicTreeLockProbe() { _state.OnTreeRead = nullptr; }

        template <typename Read>
        Result Run(Read&& read)
        {
            _armed = true;
            _fired = false;
            _writerGotIn = false;
            read();
            _armed = false;
            if (_writer.valid())
                _writer.get();
            return { _fired, !_writerGotIn };
        }

    private:
        void OnTreeRead()
        {
            if (!_armed)
                return;
            _armed = false;
            _fired = true;
            _writer = std::async(std::launch::async, [this] { _map.Balance(); });
            _writerGotIn = IsReady(_writer, std::chrono::milliseconds(250));
        }

        Map& _map;
        ModelOwnerState& _state;
        bool _armed = false;
        bool _fired = false;
        bool _writerGotIn = false;
        std::future<void> _writer;
    };

    // ---------------------------------------------------------------------------------------
    // BIHWrap stand-in element
    // ---------------------------------------------------------------------------------------

    struct FakePrimitive
    {
        G3D::AABox Box;
    };

    // BIH::build asks for the bounds of every primitive: counting those calls tells whether a
    // BIHWrap operation rebuilt (= wrote) the tree.
    struct CountingBounds
    {
        inline static std::atomic<uint32> Calls{ 0 };

        void operator()(FakePrimitive const* primitive, G3D::AABox& out) const
        {
            ++Calls;
            out = primitive->Box;
        }
    };

    struct VisitRecorder
    {
        bool operator()(G3D::Ray const& /*ray*/, FakePrimitive const& primitive, float& /*maxDist*/)
        {
            Visited.insert(&primitive);
            return false;
        }

        void operator()(G3D::Vector3 const& /*point*/, FakePrimitive const& primitive)
        {
            Visited.insert(&primitive);
        }

        std::set<FakePrimitive const*> Visited;
    };

    using FakeBIHWrap = BIHWrap<FakePrimitive, CountingBounds>;

    // ---------------------------------------------------------------------------------------
    // VMapManager2 with a window on its protected state
    // ---------------------------------------------------------------------------------------

    class TestVMapManager final : public VMAP::VMapManager2
    {
    public:
        std::shared_mutex& Lock() { return InstanceMapTreesLock; }

        bool HasTree(uint32 mapId)
        {
            std::shared_lock<std::shared_mutex> lock(InstanceMapTreesLock);
            return GetMapTree(mapId) != iInstanceMapTrees.end();
        }

        bool IsLockFree() { return IsLockFreeSeenFromAnotherThread(InstanceMapTreesLock); }
    };

    std::string VMapTreeFileName(uint32 mapId)
    {
        return Scratch::Instance().VMapPath() + VMAP::VMapManager2::getMapFileName(mapId);
    }

    void EnsureVMapMapDirectory(uint32 mapId)
    {
        std::filesystem::create_directories(std::filesystem::path(VMapTreeFileName(mapId)).parent_path());
    }

    // A loadable <mapId>.vmtree: one (never loaded) model slot, no tile files.
    bool WriteVMapTree(uint32 mapId)
    {
        EnsureVMapMapDirectory(mapId);
        std::string const fileName = VMapTreeFileName(mapId);
        FILE* file = std::fopen(fileName.c_str(), "wb");
        if (!file)
            return false;

        std::vector<G3D::AABox> primitives = { G3D::AABox(G3D::Vector3(-1.0f, -1.0f, -1.0f), G3D::Vector3(1.0f, 1.0f, 1.0f)) };
        BIH tree;
        tree.build(primitives, [](G3D::AABox const& box, G3D::AABox& out) { out = box; }, 1);
        bool ok = std::fwrite(VMAP::VMAP_MAGIC, 1, 8, file) == 8 && std::fwrite("NODE", 1, 4, file) == 4 && tree.writeToFile(file);
        std::fclose(file);
        return ok;
    }

    bool WriteVMapTreeBytes(uint32 mapId, std::string const& bytes)
    {
        EnsureVMapMapDirectory(mapId);
        return WriteFile(VMapTreeFileName(mapId), bytes.data(), bytes.size());
    }

    struct VMapAnswers
    {
        bool LineOfSight;
        float Height;
        bool Hit;
        float HitX;
        bool Area;
    };

    VMapAnswers QueryVMap(VMAP::VMapManager2& mgr, uint32 mapId)
    {
        VMapAnswers answers;
        answers.LineOfSight = mgr.isInLineOfSight(mapId, 0.0f, 0.0f, 5.0f, 30.0f, 0.0f, 5.0f, VMAP::ModelIgnoreFlags::Nothing);
        answers.Height = mgr.getHeight(mapId, 0.0f, 0.0f, 5.0f, 50.0f);
        float y, z;
        answers.Hit = mgr.getObjectHitPos(mapId, 0.0f, 0.0f, 5.0f, 30.0f, 0.0f, 5.0f, answers.HitX, y, z, 0.0f);
        VMAP::AreaAndLiquidData data;
        answers.Area = mgr.getAreaAndLiquidData(mapId, 0.0f, 0.0f, 5.0f, {}, data);
        return answers;
    }

    bool IsNoCollisionAnswer(VMapAnswers const& answers)
    {
        return answers.LineOfSight && answers.Height == VMAP_INVALID_HEIGHT_VALUE && !answers.Hit && answers.HitX == 30.0f && !answers.Area;
    }
}

// =============================================================================================
// MMapManager: per-(instance, partition) query bookkeeping
// =============================================================================================

TEST_CASE("MMapManager: a map without data answers every lookup with null", "[partition][collision][mmap]")
{
    MMAP::MMapManager mgr;
    uint32 const mapId = 7000;  // no 7000.mmap exists

    REQUIRE(mgr.GetNavMesh(mapId) == nullptr);
    REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 0) == nullptr);
    REQUIRE(mgr.GetNavMeshLock(mapId) == nullptr);

    REQUIRE_FALSE(mgr.loadMapInstance(Scratch::Instance().DataPath(), mapId, mapId, 0, 0));
    REQUIRE_FALSE(mgr.loadMapInstance(Scratch::Instance().DataPath(), mapId, mapId, 0, 3));
    REQUIRE_FALSE(mgr.loadMap(Scratch::Instance().DataPath(), mapId, MainTileX, MainTileY));

    // a failed load must not leave a half-made entry behind that later lookups would dereference
    REQUIRE(mgr.GetNavMesh(mapId) == nullptr);
    REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 0) == nullptr);
    REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 3) == nullptr);
    REQUIRE(mgr.GetNavMeshLock(mapId) == nullptr);

    REQUIRE_FALSE(mgr.unloadMapInstance(mapId, mapId, 0, 0));
    REQUIRE_FALSE(mgr.unloadMap(mapId, MainTileX, MainTileY));
    REQUIRE_FALSE(mgr.unloadMap(mapId));
    REQUIRE(mgr.getLoadedTilesCount() == 0);
}

TEST_CASE("MMapManager: each partition of one instance gets its own query on the shared mesh", "[partition][collision][mmap]")
{
    uint32 const mapId = 7001;
    REQUIRE(WriteNavData(mapId, DefaultPatchCenters()));

    MMAP::MMapManager mgr;
    std::string const& path = Scratch::Instance().DataPath();

    std::set<dtNavMeshQuery const*> queries;
    for (uint32 partition = 0; partition < 4; ++partition)
    {
        REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, partition));
        dtNavMeshQuery const* query = mgr.GetNavMeshQuery(mapId, mapId, 0, partition);
        REQUIRE(query != nullptr);
        // one mesh for the whole map: partitions differ only in their (non thread-safe) query object
        REQUIRE(query->getAttachedNavMesh() == mgr.GetNavMesh(mapId));
        queries.insert(query);
    }
    REQUIRE(queries.size() == 4);

    SECTION("the defaulted partition id is partition 0")
    {
        REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0) == mgr.GetNavMeshQuery(mapId, mapId, 0, 0));

        // a pre-partitioning caller (no partition argument) on a fresh manager creates exactly that query
        MMAP::MMapManager legacy;
        REQUIRE(legacy.loadMapInstance(path, mapId, mapId, 0));
        REQUIRE(legacy.GetNavMeshQuery(mapId, mapId, 0, 0) != nullptr);
        REQUIRE(legacy.GetNavMeshQuery(mapId, mapId, 0, 0) == legacy.GetNavMeshQuery(mapId, mapId, 0));
        REQUIRE(legacy.GetNavMeshQuery(mapId, mapId, 0, 1) == nullptr);
    }

    SECTION("loading an existing key again keeps the query object")
    {
        std::array<dtNavMeshQuery const*, 4> before;
        for (uint32 partition = 0; partition < 4; ++partition)
            before[partition] = mgr.GetNavMeshQuery(mapId, mapId, 0, partition);
        for (uint32 partition = 0; partition < 4; ++partition)
            REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, partition));
        for (uint32 partition = 0; partition < 4; ++partition)
            REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, partition) == before[partition]);
    }

    SECTION("a partition that was never loaded has no query and borrows nobody else's")
    {
        // PathGenerator relies on this: a null query makes it build a shortcut instead of
        // pathing on a query that belongs to another shard's thread
        REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 4) == nullptr);
        REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 4096) == nullptr);
        REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, std::numeric_limits<uint32>::max()) == nullptr);
    }
}

TEST_CASE("MMapManager: the query key separates instance map id and instance id and partition id", "[partition][collision][mmap]")
{
    uint32 const mapId = 7002;
    REQUIRE(WriteNavData(mapId, DefaultPatchCenters()));

    MMAP::MMapManager mgr;
    std::string const& path = Scratch::Instance().DataPath();

    // (instanceMapId, instanceId, partitionId) - all on the mesh of mapId
    struct Key
    {
        uint32 InstanceMapId;
        uint32 InstanceId;
        uint32 PartitionId;
    };
    std::array<Key, 6> const keys = { { { mapId, 0, 0 }, { mapId, 0, 1 }, { mapId, 1, 0 }, { mapId, 1, 1 }, { mapId + 1, 0, 0 }, { mapId + 1, 0, 1 } } };

    std::array<dtNavMeshQuery const*, 6> queries;
    for (size_t i = 0; i < keys.size(); ++i)
    {
        REQUIRE(mgr.loadMapInstance(path, mapId, keys[i].InstanceMapId, keys[i].InstanceId, keys[i].PartitionId));
        queries[i] = mgr.GetNavMeshQuery(mapId, keys[i].InstanceMapId, keys[i].InstanceId, keys[i].PartitionId);
        REQUIRE(queries[i] != nullptr);
    }
    REQUIRE(std::set<dtNavMeshQuery const*>(queries.begin(), queries.end()).size() == keys.size());

    // swapping two key components must not alias: {instance 1, partition 0} is not {instance 0, partition 1}
    REQUIRE(queries[1] != queries[2]);

    // unloading one key frees exactly that query
    REQUIRE(mgr.unloadMapInstance(mapId, mapId, 0, 1));
    REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 1) == nullptr);
    for (size_t i = 0; i < keys.size(); ++i)
        if (i != 1)
            REQUIRE(mgr.GetNavMeshQuery(mapId, keys[i].InstanceMapId, keys[i].InstanceId, keys[i].PartitionId) == queries[i]);

    // a second unload of the same key is reported, not a double free
    REQUIRE_FALSE(mgr.unloadMapInstance(mapId, mapId, 0, 1));
    // unloading with the wrong mesh map id touches nothing
    REQUIRE_FALSE(mgr.unloadMapInstance(mapId + 1, mapId, 0, 0));
    REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 0) == queries[0]);

    // and the key can be loaded again
    REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, 1));
    REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 1) != nullptr);
}

TEST_CASE("MMapManager: unloading some partitions leaves the remaining queries usable", "[partition][collision][mmap]")
{
    uint32 const mapId = 7003;
    std::vector<Spot> const& centers = DefaultPatchCenters();
    REQUIRE(WriteNavData(mapId, centers));

    MMAP::MMapManager mgr;
    std::string const& path = Scratch::Instance().DataPath();
    for (uint32 partition = 0; partition < 4; ++partition)
        REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, partition));
    REQUIRE(mgr.loadMap(path, mapId, MainTileX, MainTileY));

    // every partition's query can path on every patch of the shared mesh
    for (uint32 partition = 0; partition < 4; ++partition)
    {
        REQUIRE(NodeCount(mgr.GetNavMeshQuery(mapId, mapId, 0, partition)) == 0);
        REQUIRE(FindPathAcrossPatch(mgr.GetNavMeshQuery(mapId, mapId, 0, partition), centers[partition]) == 2);
        REQUIRE(NodeCount(mgr.GetNavMeshQuery(mapId, mapId, 0, partition)) > 0);
    }

    // a config reload shrinking the layout unloads the higher partitions (TerrainInfo::UnloadMMapInstance)
    REQUIRE(mgr.unloadMapInstance(mapId, mapId, 0, 1));
    REQUIRE(mgr.unloadMapInstance(mapId, mapId, 0, 3));

    for (uint32 partition : { 0u, 2u })
    {
        dtNavMeshQuery const* query = mgr.GetNavMeshQuery(mapId, mapId, 0, partition);
        REQUIRE(query != nullptr);
        for (Spot const& center : centers)
            REQUIRE(FindPathAcrossPatch(query, center) == 2);
    }

    // unloading the last query of a map keeps the mesh, its tiles and its lock
    REQUIRE(mgr.unloadMapInstance(mapId, mapId, 0, 0));
    REQUIRE(mgr.unloadMapInstance(mapId, mapId, 0, 2));
    REQUIRE(mgr.GetNavMesh(mapId) != nullptr);
    REQUIRE(mgr.GetNavMeshLock(mapId) != nullptr);
    REQUIRE(mgr.getLoadedTilesCount() == 1);
}

TEST_CASE("MMapManager: unloading a whole map drops its queries and its lock and a reload starts clean", "[partition][collision][mmap]")
{
    uint32 const mapId = 7004;
    uint32 const otherMapId = 7005;
    std::vector<Spot> const& centers = DefaultPatchCenters();
    REQUIRE(WriteNavData(mapId, centers));
    REQUIRE(WriteNavData(otherMapId, centers));

    MMAP::MMapManager mgr;
    std::string const& path = Scratch::Instance().DataPath();
    for (uint32 id : { mapId, otherMapId })
    {
        for (uint32 partition = 0; partition < 3; ++partition)
            REQUIRE(mgr.loadMapInstance(path, id, id, 0, partition));
        REQUIRE(mgr.loadMap(path, id, MainTileX, MainTileY));
        REQUIRE(mgr.loadMap(path, id, SpareTileX, SpareTileY));
    }
    REQUIRE(mgr.getLoadedTilesCount() == 4);
    dtNavMeshQuery const* otherQuery = mgr.GetNavMeshQuery(otherMapId, otherMapId, 0, 2);
    std::shared_mutex* otherLock = mgr.GetNavMeshLock(otherMapId);

    REQUIRE(mgr.unloadMap(mapId));

    REQUIRE(mgr.GetNavMesh(mapId) == nullptr);
    REQUIRE(mgr.GetNavMeshLock(mapId) == nullptr);
    for (uint32 partition = 0; partition < 3; ++partition)
        REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, partition) == nullptr);
    REQUIRE(mgr.getLoadedTilesCount() == 2);
    REQUIRE_FALSE(mgr.unloadMap(mapId));
    REQUIRE_FALSE(mgr.unloadMapInstance(mapId, mapId, 0, 0));

    // the other map is untouched
    REQUIRE(mgr.GetNavMeshQuery(otherMapId, otherMapId, 0, 2) == otherQuery);
    REQUIRE(mgr.GetNavMeshLock(otherMapId) == otherLock);
    REQUIRE(FindPathAcrossPatch(otherQuery, centers[0]) == 2);

    // reload: no stale query survives, the mesh has no tiles until they are loaded again
    REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, 1));
    REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 0) == nullptr);
    REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 2) == nullptr);
    dtNavMeshQuery const* reloaded = mgr.GetNavMeshQuery(mapId, mapId, 0, 1);
    REQUIRE(reloaded != nullptr);
    REQUIRE(FindPathAcrossPatch(reloaded, centers[0]) == -1);
    REQUIRE(mgr.loadMap(path, mapId, MainTileX, MainTileY));
    REQUIRE(FindPathAcrossPatch(reloaded, centers[0]) == 2);
}

TEST_CASE("MMapManager: the nav mesh lock is one stable object per mesh and no operation leaves it locked", "[partition][collision][mmap]")
{
    uint32 const mapId = 7006;
    uint32 const otherMapId = 7007;
    REQUIRE(WriteNavData(mapId, DefaultPatchCenters()));
    REQUIRE(WriteNavData(otherMapId, DefaultPatchCenters()));

    MMAP::MMapManager mgr;
    std::string const& path = Scratch::Instance().DataPath();
    REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, 0));
    REQUIRE(mgr.loadMapInstance(path, otherMapId, otherMapId, 0, 0));

    std::shared_mutex* lock = mgr.GetNavMeshLock(mapId);
    REQUIRE(lock != nullptr);
    REQUIRE(mgr.GetNavMeshLock(otherMapId) != nullptr);
    REQUIRE(mgr.GetNavMeshLock(otherMapId) != lock);

    // PathGenerator caches the pointer for its whole life: tile and query churn must not move it,
    // and every writer must have released it by the time it returns (including the failure paths)
    auto requireStableAndFree = [&]
    {
        REQUIRE(mgr.GetNavMeshLock(mapId) == lock);
        REQUIRE(lock->try_lock());
        lock->unlock();
    };

    requireStableAndFree();
    REQUIRE(mgr.loadMap(path, mapId, MainTileX, MainTileY));
    requireStableAndFree();
    REQUIRE_FALSE(mgr.loadMap(path, mapId, MainTileX, MainTileY));        // already loaded
    requireStableAndFree();
    REQUIRE_FALSE(mgr.loadMap(path, mapId, MissingTileX, MissingTileY));  // no such file
    requireStableAndFree();
    REQUIRE(mgr.loadMap(path, mapId, SpareTileX, SpareTileY));
    requireStableAndFree();
    REQUIRE(mgr.unloadMap(mapId, SpareTileX, SpareTileY));
    requireStableAndFree();
    REQUIRE_FALSE(mgr.unloadMap(mapId, SpareTileX, SpareTileY));          // not loaded any more
    requireStableAndFree();
    for (uint32 partition = 1; partition < 8; ++partition)
        REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, partition));
    requireStableAndFree();
    for (uint32 partition = 1; partition < 8; ++partition)
        REQUIRE(mgr.unloadMapInstance(mapId, mapId, 0, partition));
    requireStableAndFree();
    REQUIRE(mgr.unloadMap(otherMapId));
    requireStableAndFree();
}

TEST_CASE("MMapManager: tile bookkeeping and rejected tile files", "[partition][collision][mmap]")
{
    uint32 const mapId = 7008;
    std::vector<Spot> const& centers = DefaultPatchCenters();
    REQUIRE(WriteNavData(mapId, centers));

    MMAP::MMapManager mgr;
    std::string const& path = Scratch::Instance().DataPath();
    REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, 0));
    dtNavMesh const* mesh = mgr.GetNavMesh(mapId);
    dtNavMeshQuery const* query = mgr.GetNavMeshQuery(mapId, mapId, 0, 0);
    REQUIRE(mesh != nullptr);

    SECTION("load / duplicate load / unload / duplicate unload")
    {
        REQUIRE(mesh->getTileAt(0, 0, 0) == nullptr);
        REQUIRE(FindPathAcrossPatch(query, centers[0]) == -1);

        REQUIRE(mgr.loadMap(path, mapId, MainTileX, MainTileY));
        REQUIRE(mgr.getLoadedTilesCount() == 1);
        REQUIRE(mesh->getTileAt(0, 0, 0) != nullptr);
        REQUIRE(FindPathAcrossPatch(query, centers[0]) == 2);

        REQUIRE_FALSE(mgr.loadMap(path, mapId, MainTileX, MainTileY));
        REQUIRE(mgr.getLoadedTilesCount() == 1);

        REQUIRE(mgr.loadMap(path, mapId, SpareTileX, SpareTileY));
        REQUIRE(mgr.getLoadedTilesCount() == 2);
        REQUIRE(mesh->getTileAt(1, 0, 0) != nullptr);

        REQUIRE(mgr.unloadMap(mapId, MainTileX, MainTileY));
        REQUIRE(mgr.getLoadedTilesCount() == 1);
        REQUIRE(mesh->getTileAt(0, 0, 0) == nullptr);
        REQUIRE(mesh->getTileAt(1, 0, 0) != nullptr);
        REQUIRE(FindPathAcrossPatch(query, centers[0]) == -1);

        REQUIRE_FALSE(mgr.unloadMap(mapId, MainTileX, MainTileY));
        REQUIRE(mgr.getLoadedTilesCount() == 1);

        // the query object survives its tiles coming and going
        REQUIRE(mgr.loadMap(path, mapId, MainTileX, MainTileY));
        REQUIRE(mgr.GetNavMeshQuery(mapId, mapId, 0, 0) == query);
        REQUIRE(FindPathAcrossPatch(query, centers[0]) == 2);
    }

    SECTION("bad magic / wrong version / truncated data are refused and leave the mesh untouched")
    {
        std::vector<unsigned char> const data = BuildNavTile(0, 0, centers);
        REQUIRE_FALSE(data.empty());

        MmapTileHeader badMagic;
        badMagic.size = uint32(data.size());
        badMagic.mmapMagic = 0x12345678;
        REQUIRE(WriteNavTileFile(mapId, 80, 80, badMagic, data));

        MmapTileHeader badVersion;
        badVersion.size = uint32(data.size());
        badVersion.mmapVersion = MMAP_VERSION + 1;
        REQUIRE(WriteNavTileFile(mapId, 81, 81, badVersion, data));

        MmapTileHeader truncated;
        truncated.size = uint32(data.size()) + 4096;    // header promises more than the file holds
        REQUIRE(WriteNavTileFile(mapId, 82, 82, truncated, data));

        REQUIRE(WriteFile(NavTileFileName(mapId, 83, 83), "MM", 2));     // shorter than a header

        std::shared_mutex* lock = mgr.GetNavMeshLock(mapId);
        for (int32 tile : { 80, 81, 82, 83 })
        {
            REQUIRE_FALSE(mgr.loadMap(path, mapId, tile, tile));
            REQUIRE(mgr.getLoadedTilesCount() == 0);
            REQUIRE(mesh->getTileAt(0, 0, 0) == nullptr);
            REQUIRE(lock->try_lock());
            lock->unlock();
            // nothing was recorded for the rejected tile
            REQUIRE_FALSE(mgr.unloadMap(mapId, tile, tile));
        }

        // the mesh still accepts the good tile afterwards
        REQUIRE(mgr.loadMap(path, mapId, MainTileX, MainTileY));
        REQUIRE(FindPathAcrossPatch(query, centers[0]) == 2);
    }
}

TEST_CASE("MMapManager: InitializeThreadUnsafe freezes the map key set and wires parent tile fallback", "[partition][collision][mmap]")
{
    uint32 const parentMapId = 7010;
    uint32 const childMapId = 7011;
    uint32 const unknownMapId = 7012;
    std::vector<Spot> const& centers = DefaultPatchCenters();
    REQUIRE(WriteNavData(parentMapId, centers));
    REQUIRE(WriteNavParams(childMapId));    // the child has its own mesh parameters but no tile files
    std::string const& path = Scratch::Instance().DataPath();

    SECTION("startup mode: the key set never changes after InitializeThreadUnsafe")
    {
        // The lock-free reads of MMapManager::loadedMMaps from partition workers (GetNavMeshQuery,
        // GetNavMeshLock, GetNavMesh) are only sound because no insert can rehash the table at run time.
        MMAP::MMapManager mgr;
        mgr.InitializeThreadUnsafe({ { parentMapId, { childMapId } }, { childMapId, { } } });
        REQUIRE(mgr.getLoadedMapsCount() == 2);

        // pre-seeded but not loaded: every lookup still says "no data"
        REQUIRE(mgr.GetNavMesh(parentMapId) == nullptr);
        REQUIRE(mgr.GetNavMeshLock(parentMapId) == nullptr);
        REQUIRE(mgr.GetNavMeshQuery(parentMapId, parentMapId, 0, 0) == nullptr);
        REQUIRE_FALSE(mgr.unloadMap(parentMapId));
        REQUIRE_FALSE(mgr.unloadMapInstance(parentMapId, parentMapId, 0, 0));

        for (uint32 partition = 0; partition < 4; ++partition)
        {
            REQUIRE(mgr.loadMapInstance(path, parentMapId, parentMapId, 0, partition));
            REQUIRE(mgr.loadMapInstance(path, childMapId, parentMapId, 0, partition));
        }
        REQUIRE(mgr.loadMap(path, parentMapId, MainTileX, MainTileY));
        REQUIRE(mgr.getLoadedMapsCount() == 2);

        // a child terrain map without its own tile file loads the parent's tile into its own mesh
        REQUIRE(mgr.GetNavMesh(childMapId) != nullptr);
        REQUIRE(mgr.GetNavMesh(childMapId) != mgr.GetNavMesh(parentMapId));
        REQUIRE(mgr.loadMap(path, childMapId, MainTileX, MainTileY));
        REQUIRE(mgr.getLoadedTilesCount() == 2);
        REQUIRE(FindPathAcrossPatch(mgr.GetNavMeshQuery(childMapId, parentMapId, 0, 3), centers[3]) == 2);

        // unloading keeps the (now empty) slots: still two keys
        REQUIRE(mgr.unloadMap(parentMapId));
        REQUIRE(mgr.unloadMap(childMapId));
        REQUIRE(mgr.getLoadedMapsCount() == 2);
        REQUIRE(mgr.getLoadedTilesCount() == 0);
    }

    SECTION("default mode: an unknown map id is inserted lazily")
    {
        // This is the mode the unit-test binary (and any tool that skips InitializeThreadUnsafe)
        // runs in: the first load of a map id inserts into the table, even when the load fails.
        MMAP::MMapManager mgr;
        REQUIRE(mgr.getLoadedMapsCount() == 0);
        REQUIRE_FALSE(mgr.loadMapInstance(path, unknownMapId, unknownMapId, 0, 0));
        REQUIRE(mgr.getLoadedMapsCount() == 1);
        REQUIRE(mgr.loadMapInstance(path, parentMapId, parentMapId, 0, 0));
        REQUIRE(mgr.getLoadedMapsCount() == 2);
        // without the parent table there is no tile fallback for the child
        REQUIRE_FALSE(mgr.loadMap(path, childMapId, MainTileX, MainTileY));
    }
}

// Hidden: aborts the process by design (ABORT_MSG in MMapManager::loadMapData). Documents that
// after InitializeThreadUnsafe an unknown map id is a hard error rather than a silent table insert.
TEST_CASE("MMapManager: loading an unknown map id after InitializeThreadUnsafe aborts", "[partition-hidden][collision][mmap][.crash]")
{
    MMAP::MMapManager mgr;
    mgr.InitializeThreadUnsafe({ { 7013, { } } });
    mgr.loadMapInstance(Scratch::Instance().DataPath(), 7014, 7014, 0, 0);
    FAIL("MMapManager accepted a map id that was not announced to InitializeThreadUnsafe");
}

// F20 / F48: the query key is {instanceMapId, instanceId, partitionId}. Two world-layer copies of
// one continent are two Map objects with the same map id and instance id 0, so both "own" the
// same key: the second loadMapInstance is a no-op, both Maps path on the same non-thread-safe
// query from different MapUpdater threads, and whichever Map is destroyed first frees the query
// under the other. The second half is what this case pins (the first half needs a layer id in
// the API to be expressed at all). Fixed by MP-015 (queries keyed by layer); now a regression test.
TEST_CASE("MP/F20 MP/F48 MMapManager keeps a shared query key alive until its last owner unloads", "[partition][collision][mmap]")
{
    uint32 const mapId = 7015;
    REQUIRE(WriteNavData(mapId, DefaultPatchCenters()));

    MMAP::MMapManager mgr;
    std::string const& path = Scratch::Instance().DataPath();

    // layer 1 and layer 2 of the same continent: Map::Map -> TerrainInfo::LoadMMapInstance(mapId, 0, shardCount)
    for (int layer = 0; layer < 2; ++layer)
        for (uint32 partition = 0; partition < 4; ++partition)
            REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, partition));

    // layer 2 is collapsed: Map::~Map -> TerrainInfo::UnloadMMapInstance(mapId, 0, shardCount)
    for (uint32 partition = 0; partition < 4; ++partition)
        mgr.unloadMapInstance(mapId, mapId, 0, partition);

    // layer 1 is still alive and its creatures still path
    for (uint32 partition = 0; partition < 4; ++partition)
        CHECK(mgr.GetNavMeshQuery(mapId, mapId, 0, partition) != nullptr);
}

TEST_CASE("MMapManager: per-partition queries path concurrently while tiles of the same mesh load and unload", "[partition][collision][mmap][stress]")
{
    Watchdog watchdog;
    uint32 const mapId = 7016;
    std::vector<Spot> const& centers = DefaultPatchCenters();
    REQUIRE(WriteNavData(mapId, centers));

    MMAP::MMapManager mgr;
    std::string const path = Scratch::Instance().DataPath();
    constexpr uint32 Partitions = 4;
    for (uint32 partition = 0; partition < Partitions; ++partition)
        REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, partition));
    REQUIRE(mgr.loadMap(path, mapId, MainTileX, MainTileY));

    uint32 const iterations = Scaled(20000);
    Rendezvous start(Partitions + 1);
    std::atomic<uint32> readersDone{ 0 };
    std::array<std::atomic<uint32>, Partitions> badPaths;
    std::array<std::atomic<uint32>, Partitions> lookupsMoved;
    for (uint32 partition = 0; partition < Partitions; ++partition)
    {
        badPaths[partition] = 0;
        lookupsMoved[partition] = 0;
    }
    std::atomic<uint32> tileCycles{ 0 };
    std::atomic<uint32> tileFailures{ 0 };

    std::vector<std::thread> threads;
    for (uint32 partition = 0; partition < Partitions; ++partition)
    {
        // one "shard worker" per partition, each with its own query, shaped like PathGenerator:
        // look the query and the lock up, then take the lock shared around the Detour calls
        threads.emplace_back([&, partition]
        {
            dtNavMeshQuery const* const expected = mgr.GetNavMeshQuery(mapId, mapId, 0, partition);
            start.ArriveAndWait();
            for (uint32 i = 0; i < iterations; ++i)
            {
                dtNavMeshQuery const* query = mgr.GetNavMeshQuery(mapId, mapId, 0, partition);
                std::shared_mutex* lock = mgr.GetNavMeshLock(mapId);
                if (query != expected || !lock)
                {
                    ++lookupsMoved[partition];
                    continue;
                }
                std::shared_lock<std::shared_mutex> guard(*lock);
                if (FindPathAcrossPatch(query, centers[(partition + i) % centers.size()]) != 2)
                    ++badPaths[partition];
            }
            ++readersDone;
        });
    }

    // the grid loader: adds and removes ANOTHER tile of the same mesh (dtNavMesh::addTile / removeTile
    // under the unique lock inside MMapManager), as a worker entering a new grid does
    threads.emplace_back([&]
    {
        start.ArriveAndWait();
        while (readersDone.load() < Partitions || tileCycles.load() < 20)
        {
            if (!mgr.loadMap(path, mapId, SpareTileX, SpareTileY))
                ++tileFailures;
            if (!mgr.unloadMap(mapId, SpareTileX, SpareTileY))
                ++tileFailures;
            ++tileCycles;
        }
    });

    for (std::thread& thread : threads)
        thread.join();

    REQUIRE_FALSE(start.TimedOut.load());
    REQUIRE(tileCycles.load() >= 20);
    REQUIRE(tileFailures.load() == 0);
    for (uint32 partition = 0; partition < Partitions; ++partition)
    {
        REQUIRE(lookupsMoved[partition].load() == 0);
        REQUIRE(badPaths[partition].load() == 0);
    }
    REQUIRE(mgr.getLoadedTilesCount() == 1);
}

TEST_CASE("MMapManager: a tile load waits for a path query holding the nav mesh lock", "[partition][collision][mmap]")
{
    Watchdog watchdog;
    uint32 const mapId = 7017;
    REQUIRE(WriteNavData(mapId, DefaultPatchCenters()));

    MMAP::MMapManager mgr;
    std::string const path = Scratch::Instance().DataPath();
    REQUIRE(mgr.loadMapInstance(path, mapId, mapId, 0, 0));
    REQUIRE(mgr.loadMap(path, mapId, MainTileX, MainTileY));
    dtNavMesh const* mesh = mgr.GetNavMesh(mapId);
    std::shared_mutex* lock = mgr.GetNavMeshLock(mapId);
    REQUIRE(lock != nullptr);

    std::future<bool> load;
    bool finishedWhileQueryHeldTheLock;
    bool tileVisibleWhileQueryHeldTheLock;
    {
        // "a PathGenerator Detour call is in flight"
        std::shared_lock<std::shared_mutex> query(*lock);
        load = std::async(std::launch::async, [&] { return mgr.loadMap(path, mapId, SpareTileX, SpareTileY); });
        // The only timed negative in this file: with the lock in place the load CANNOT finish here,
        // so this never fails spuriously; without it the load finishes within microseconds.
        finishedWhileQueryHeldTheLock = IsReady(load, std::chrono::milliseconds(200));
        tileVisibleWhileQueryHeldTheLock = mesh->getTileAt(1, 0, 0) != nullptr;
    }

    REQUIRE(load.get());
    REQUIRE_FALSE(finishedWhileQueryHeldTheLock);
    REQUIRE_FALSE(tileVisibleWhileQueryHeldTheLock);
    REQUIRE(mesh->getTileAt(1, 0, 0) != nullptr);

    // readers never exclude each other: a second shared holder gets in while the first is inside
    std::shared_lock<std::shared_mutex> first(*lock);
    REQUIRE(std::async(std::launch::async, [lock]
    {
        if (!lock->try_lock_shared())
            return false;
        lock->unlock_shared();
        return true;
    }).get());
}

// =============================================================================================
// PathGenerator on a partitioned map
// =============================================================================================

TEST_CASE("PathGenerator: with pathfinding disabled it builds a shortcut and touches no query", "[partition][collision][pathgen]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    FixtureNavMesh nav(fixture, false);
    REQUIRE(nav.IsLoaded());

    for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
    {
        TestWorldObject* object = fixture.CreateObject(nav.Start(shard).X, nav.Start(shard).Y);
        PathGenerator generator(object);
        REQUIRE(generator.CalculatePath(nav.Dest(shard).X, nav.Dest(shard).Y, 0.0f));
        REQUIRE(generator.GetPathType() == PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH));
        REQUIRE(generator.GetPath().size() == 2);
    }

    for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
        REQUIRE(NodeCount(nav.Query(shard)) == 0);
}

// PathGenerator::GetExecutingPartitionId: a fan-out task paths on the query of its own SLOT (unique
// among the map's concurrently running tasks), whatever the owner's position; off a worker everything
// on the map is serial and query 0 is used. ShardScope stands in for "the worker running slot N".
TEST_CASE("PathGenerator: the task of fan-out slot N paths on the query of slot N and on no other", "[partition][collision][pathgen]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    FixtureNavMesh nav(fixture);
    REQUIRE(nav.IsLoaded());
    REQUIRE(fixture.GetShardCount() == 4);

    for (uint32 slot = 0; slot < 4; ++slot)
    {
        REQUIRE(nav.Query(slot) != nullptr);
        REQUIRE(NodeCount(nav.Query(slot)) == 0);
    }

    // slot 3 paths an object standing in layout partition 0, slot 0 one in partition 3, ...: the
    // owner's position plays no part, only the executing slot does
    for (uint32 slot = 0; slot < 4; ++slot)
    {
        uint32 const patch = 3 - slot;
        TestWorldObject* object = fixture.CreateObject(nav.Start(patch).X, nav.Start(patch).Y);
        PathGenerator generator(object);
        {
            MapPartitioningTestAccess::ShardScope scope(fixture.GetMap(), slot);
            REQUIRE(generator.CalculatePath(nav.Dest(patch).X, nav.Dest(patch).Y, 0.0f));
        }

        INFO("slot " << slot << " patch " << patch << " path type " << uint32(generator.GetPathType()) << " points " << generator.GetPath().size());
        REQUIRE(IsRealPath(generator));
        REQUIRE(generator.GetPath().front().x == Approx(nav.Start(patch).X));
        REQUIRE(generator.GetPath().front().y == Approx(nav.Start(patch).Y));
        REQUIRE(generator.GetPath().back().x == Approx(nav.Dest(patch).X).margin(0.5));
        REQUIRE(generator.GetPath().back().y == Approx(nav.Dest(patch).Y).margin(0.5));

        // exactly the queries of slots 0..slot have run a findPath so far
        for (uint32 other = 0; other < 4; ++other)
        {
            INFO("query of slot " << other);
            if (other <= slot)
                REQUIRE(NodeCount(nav.Query(other)) > 0);
            else
                REQUIRE(NodeCount(nav.Query(other)) == 0);
        }
    }
}

TEST_CASE("PathGenerator: off a worker every object paths on query 0 whatever its layout partition", "[partition][collision][pathgen]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    FixtureNavMesh nav(fixture);
    REQUIRE(nav.IsLoaded());
    REQUIRE(fixture.GetShardCount() == 4);

    for (uint32 patch = 0; patch < 4; ++patch)
    {
        INFO("patch " << patch);
        // the patch really is inside the layout partition it is named after
        REQUIRE(fixture.ShardAt(nav.Start(patch).X, nav.Start(patch).Y) == patch);
        TestWorldObject* object = fixture.CreateObject(nav.Start(patch).X, nav.Start(patch).Y);
        PathGenerator generator(object);
        REQUIRE(generator.CalculatePath(nav.Dest(patch).X, nav.Dest(patch).Y, 0.0f));
        REQUIRE(IsRealPath(generator));
    }

    REQUIRE(NodeCount(nav.Query(0)) > 0);
    for (uint32 slot = 1; slot < 4; ++slot)
        REQUIRE(NodeCount(nav.Query(slot)) == 0);
}

TEST_CASE("PathGenerator: a slot without a registered query gets a shortcut and never borrows another slot's query", "[partition][collision][pathgen]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    FixtureNavMesh nav(fixture);
    REQUIRE(nav.IsLoaded());

    REQUIRE(nav.UnloadQuery(2));
    REQUIRE(nav.Query(2) == nullptr);

    TestWorldObject* object = fixture.CreateObject(nav.Start(2).X, nav.Start(2).Y);
    PathGenerator generator(object);
    {
        MapPartitioningTestAccess::ShardScope scope(fixture.GetMap(), 2);
        REQUIRE(generator.CalculatePath(nav.Dest(2).X, nav.Dest(2).Y, 0.0f));
    }
    REQUIRE(generator.GetPathType() == PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH));
    REQUIRE(generator.GetPath().size() == 2);

    for (uint32 slot : { 0u, 1u, 3u })
        REQUIRE(NodeCount(nav.Query(slot)) == 0);

    // the same generator off a worker is back on query 0 and paths for real
    REQUIRE(generator.CalculatePath(nav.Dest(2).X, nav.Dest(2).Y, 0.0f));
    REQUIRE(IsRealPath(generator));
    REQUIRE(NodeCount(nav.Query(0)) > 0);
}

TEST_CASE("PathGenerator: on an unpartitioned map every object uses partition 0", "[partition][collision][pathgen]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "1x1");
    FixtureNavMesh nav(fixture);
    REQUIRE(nav.IsLoaded());
    REQUIRE(fixture.GetShardCount() == 1);

    // the 1x1 fixture has a single patch at the world centre; path across it from two different objects
    for (int i = 0; i < 2; ++i)
    {
        TestWorldObject* object = fixture.CreateObject(nav.Start(0).X, nav.Start(0).Y + float(i));
        PathGenerator generator(object);
        REQUIRE(generator.CalculatePath(nav.Dest(0).X, nav.Dest(0).Y + float(i), 0.0f));
        REQUIRE(IsRealPath(generator));
    }
    REQUIRE(NodeCount(nav.Query(0)) > 0);
}

// F47 (fixed): PathGenerator used to resolve its dtNavMeshQuery once, in the constructor. Movement
// generators keep one across ticks, so it kept pathing on a query that by then belonged to another
// task. CalculatePath now re-resolves for the thread running it: the executing slot's query on a
// worker, query 0 off a worker.
TEST_CASE("MP/F47 a cached PathGenerator rebinds to the query of whoever runs each CalculatePath", "[partition][collision][pathgen]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    FixtureNavMesh nav(fixture);
    REQUIRE(nav.IsLoaded());

    TestWorldObject* object = fixture.CreateObject(nav.Start(0).X, nav.Start(0).Y);
    PathGenerator generator(object);

    // built off a worker, run by slot 1
    {
        MapPartitioningTestAccess::ShardScope scope(fixture.GetMap(), 1);
        REQUIRE(generator.CalculatePath(nav.Dest(0).X, nav.Dest(0).Y, 0.0f));
    }
    REQUIRE(IsRealPath(generator));
    CHECK(NodeCount(nav.Query(0)) == 0);
    CHECK(NodeCount(nav.Query(1)) > 0);

    // the owner moves on (not in the world, so plain relocation is all there is to it) and slot 3 runs it next
    object->TeleportRaw(nav.Start(1).X, nav.Start(1).Y);
    {
        MapPartitioningTestAccess::ShardScope scope(fixture.GetMap(), 3);
        REQUIRE(generator.CalculatePath(nav.Dest(1).X, nav.Dest(1).Y, 0.0f));
    }
    REQUIRE(IsRealPath(generator));
    CHECK(NodeCount(nav.Query(3)) > 0);
    CHECK(NodeCount(nav.Query(0)) == 0);
    CHECK(NodeCount(nav.Query(2)) == 0);

    // and the serial phase uses query 0 (from another start: BuildPolyPath reuses the polygons of the previous
    // path without a node search when both ends already lie on it)
    object->TeleportRaw(nav.Start(0).X, nav.Start(0).Y);
    REQUIRE(generator.CalculatePath(nav.Dest(0).X, nav.Dest(0).Y, 0.0f));
    REQUIRE(IsRealPath(generator));
    CHECK(NodeCount(nav.Query(0)) > 0);
}

TEST_CASE("PathGenerator: no nav mesh lock is held while a path computation queries game object collision", "[partition][collision][pathgen]")
{
    // The deadlock the per-call WithNavMeshLock design exists to prevent: NavMeshLock (shared) held
    // across a terrain / line of sight query that needs TerrainInfo::_loadMutex, against a grid load
    // holding _loadMutex and waiting for NavMeshLock (unique). The model owner callback fires from
    // inside Map::GetHeight (NormalizePath) and Map::isInLineOfSight (ValidatePathAgainstCollision),
    // i.e. in the middle of CalculatePath: at that moment a writer must be able to take the lock.
    Watchdog watchdog;
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    FixtureNavMesh nav(fixture);
    REQUIRE(nav.IsLoaded());
    WorldBoolConfigGuard gameObjectLos(CONFIG_CHECK_GOBJECT_LOS, true);

    // a box on the straight line between start and destination; "not spawned", so it never alters the path
    TestModel box = MakeBoxModel(nav.Center(0).X, nav.Center(0).Y, -1.0f);
    REQUIRE(box.Model != nullptr);
    box.State->Spawned = false;
    MapModelGuard inTree(fixture.GetMap(), *box.Model, true);

    std::shared_mutex* lock = nav.Lock();
    REQUIRE(lock != nullptr);
    uint32 probes = 0;
    uint32 lockWasHeld = 0;
    box.State->OnTreeRead = [&]
    {
        ++probes;
        if (!IsLockFreeSeenFromAnotherThread(*lock))
            ++lockWasHeld;
    };

    TestWorldObject* object = fixture.CreateObject(nav.Start(0).X, nav.Start(0).Y);
    PathGenerator generator(object);
    REQUIRE(generator.CalculatePath(nav.Dest(0).X, nav.Dest(0).Y, 0.0f));
    box.State->OnTreeRead = nullptr;

    REQUIRE(IsRealPath(generator));
    REQUIRE(NodeCount(nav.Query(0)) > 0);
    REQUIRE(probes > 0);
    REQUIRE(lockWasHeld == 0);
    // and it is free again afterwards
    REQUIRE(lock->try_lock());
    lock->unlock();
}

TEST_CASE("PathGenerator: the tasks of every fan-out slot path concurrently on their own queries", "[partition][collision][pathgen][stress]")
{
    Watchdog watchdog;
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    FixtureNavMesh nav(fixture);
    REQUIRE(nav.IsLoaded());
    constexpr uint32 Shards = 4;
    REQUIRE(fixture.GetShardCount() == Shards);

    uint32 const pathsPerTick = Scaled(300);
    uint32 const ticks = 3;
    Rendezvous rendezvous(Shards);
    std::array<std::atomic<uint32>, Shards> goodPaths;
    std::array<std::atomic<uint32>, Shards> badPaths;
    std::array<TestWorldObject*, Shards> objects;
    // the thread each slot task ran on in the rendezvous tick (later ticks do not rendezvous, so their threads prove nothing)
    std::array<std::thread::id, Shards> rendezvousThreads;
    for (uint32 shard = 0; shard < Shards; ++shard)
    {
        goodPaths[shard] = 0;
        badPaths[shard] = 0;
        objects[shard] = fixture.AddObject(nav.Start(shard).X, nav.Start(shard).Y, true);
        Spot const dest = nav.Dest(shard);
        objects[shard]->SetUpdateHook([&, shard, dest](TestWorldObject& self, uint32 /*diff*/)
        {
            // all four slot tasks are inside Update() before any of them starts pathing (the main
            // thread helps while it waits, so one of them may be the main thread)
            if (rendezvous.Arrived.load() < Shards)
            {
                rendezvousThreads[shard] = std::this_thread::get_id();
                rendezvous.ArriveAndWait();
            }
            for (uint32 i = 0; i < pathsPerTick; ++i)
            {
                // a fresh generator per path, as most movement generators do
                PathGenerator generator(&self);
                if (generator.CalculatePath(dest.X, dest.Y, 0.0f) && IsRealPath(generator))
                    ++goodPaths[shard];
                else
                    ++badPaths[shard];
            }
        });
    }

    for (uint32 tick = 0; tick < ticks; ++tick)
        fixture.Tick();

    REQUIRE_FALSE(rendezvous.TimedOut.load());
    // four lone anchors far apart: four components, one slot each
    std::set<int32> slots;
    std::set<std::thread::id> threads;
    for (uint32 shard = 0; shard < Shards; ++shard)
    {
        INFO("object " << shard);
        REQUIRE(objects[shard]->GetUpdateCount() == ticks);
        int32 const slot = objects[shard]->GetLastFanOutShard();
        REQUIRE(slot >= 0);
        REQUIRE(slot < int32(Shards));
        slots.insert(slot);
        threads.insert(rendezvousThreads[shard]);
        REQUIRE(badPaths[shard].load() == 0);
        REQUIRE(goodPaths[shard].load() == pathsPerTick * ticks);
        REQUIRE(NodeCount(nav.Query(uint32(slot))) > 0);
    }
    REQUIRE(slots.size() == Shards);
    // the rendezvous proves the four ran at the same time in that tick, hence on four distinct threads
    REQUIRE(threads.size() == Shards);
}

// Hidden, TSan only: the F47 scenario (a PathGenerator cached before its owner crossed the boundary,
// run by slot 1, against slot 0 pathing an object of its own). Before the fix both threads ran
// dtNavMeshQuery::findPath on the slot-0 query and corrupted its node pool; now each CalculatePath
// re-resolves to the executing slot's query, so this must come out race free.
// Run with: --tsan ... "[.tsan-known]".
TEST_CASE("MP/F47 a cached PathGenerator does not race the old slot's own pathing after its owner crossed the boundary",
    "[partition-hidden][collision][pathgen][.tsan-known]")
{
    Watchdog watchdog;
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    FixtureNavMesh nav(fixture);
    REQUIRE(nav.IsLoaded());

    TestWorldObject* crosser = fixture.CreateObject(nav.Start(0).X, nav.Start(0).Y);
    TestWorldObject* resident = fixture.CreateObject(nav.Start(0).X, nav.Start(0).Y + 5.0f);
    PathGenerator cached(crosser);
    crosser->TeleportRaw(nav.Start(1).X, nav.Start(1).Y);

    uint32 const iterations = Scaled(400, 2);
    Rendezvous start(2);
    std::thread shardOneWorker([&]
    {
        MapPartitioningTestAccess::ShardScope scope(fixture.GetMap(), 1);
        start.ArriveAndWait();
        for (uint32 i = 0; i < iterations; ++i)
            cached.CalculatePath(nav.Dest(1).X, nav.Dest(1).Y + float(i % 3), 0.0f);
    });
    std::thread shardZeroWorker([&]
    {
        MapPartitioningTestAccess::ShardScope scope(fixture.GetMap(), 0);
        start.ArriveAndWait();
        for (uint32 i = 0; i < iterations; ++i)
        {
            PathGenerator generator(resident);
            generator.CalculatePath(nav.Dest(0).X, nav.Dest(0).Y + float(i % 3), 0.0f);
        }
    });
    shardOneWorker.join();
    shardZeroWorker.join();

    REQUIRE_FALSE(start.TimedOut.load());
}

// =============================================================================================
// BIHWrap / DynamicMapTree
// =============================================================================================

TEST_CASE("BIHWrap: inserts become visible lazily and removed objects are never visited again", "[partition][collision][dyntree]")
{
    FakePrimitive const a{ G3D::AABox(G3D::Vector3(0.0f, 0.0f, 0.0f), G3D::Vector3(2.0f, 2.0f, 2.0f)) };
    FakePrimitive const b{ G3D::AABox(G3D::Vector3(10.0f, 0.0f, 0.0f), G3D::Vector3(12.0f, 2.0f, 2.0f)) };
    G3D::Ray const alongX = G3D::Ray::fromOriginAndDirection(G3D::Vector3(-5.0f, 1.0f, 1.0f), G3D::Vector3(1.0f, 0.0f, 0.0f));

    auto visitedByRay = [&](FakeBIHWrap& wrap)
    {
        VisitRecorder recorder;
        float maxDist = 100.0f;
        wrap.intersectRay(alongX, recorder, maxDist);
        return recorder.Visited;
    };

    FakeBIHWrap wrap;
    REQUIRE(visitedByRay(wrap).empty());

    wrap.insert(a);
    wrap.insert(b);
    REQUIRE(visitedByRay(wrap) == std::set<FakePrimitive const*>{ &a, &b });

    // a point query hands over every object of the leaf the point falls in (the callee does the exact
    // bounds test itself, see GameObjectModel::GetLocationInfo), so b must be among them
    VisitRecorder point;
    wrap.intersectPoint(G3D::Vector3(11.0f, 1.0f, 1.0f), point);
    REQUIRE(point.Visited.count(&b) == 1);

    // removal takes effect for the very next read, whether or not anything rebalanced in between
    wrap.remove(a);
    REQUIRE(visitedByRay(wrap) == std::set<FakePrimitive const*>{ &b });

    // insert + remove before any read: the object never reaches the tree
    FakePrimitive const c{ G3D::AABox(G3D::Vector3(20.0f, 0.0f, 0.0f), G3D::Vector3(22.0f, 2.0f, 2.0f)) };
    wrap.insert(c);
    wrap.remove(c);
    REQUIRE(visitedByRay(wrap) == std::set<FakePrimitive const*>{ &b });

    wrap.remove(b);
    wrap.balance();
    REQUIRE(visitedByRay(wrap).empty());
}

TEST_CASE("BIHWrap: reads of a balanced node never rebuild the tree", "[partition][collision][dyntree]")
{
    // The invariant every "reader under a shared lock" argument about the dynamic tree needs:
    // once balance() ran, intersectRay / intersectPoint / balance() are pure reads.
    FakePrimitive const a{ G3D::AABox(G3D::Vector3(0.0f, 0.0f, 0.0f), G3D::Vector3(2.0f, 2.0f, 2.0f)) };
    FakePrimitive const b{ G3D::AABox(G3D::Vector3(10.0f, 0.0f, 0.0f), G3D::Vector3(12.0f, 2.0f, 2.0f)) };
    G3D::Ray const alongX = G3D::Ray::fromOriginAndDirection(G3D::Vector3(-5.0f, 1.0f, 1.0f), G3D::Vector3(1.0f, 0.0f, 0.0f));

    FakeBIHWrap wrap;
    wrap.insert(a);
    wrap.insert(b);

    CountingBounds::Calls = 0;
    wrap.balance();
    REQUIRE(CountingBounds::Calls.load() > 0);     // the explicit balance did build

    CountingBounds::Calls = 0;
    for (int i = 0; i < 10; ++i)
    {
        VisitRecorder ray;
        float maxDist = 100.0f;
        wrap.intersectRay(alongX, ray, maxDist);
        REQUIRE(ray.Visited.size() == 2);
        VisitRecorder point;
        wrap.intersectPoint(G3D::Vector3(1.0f, 1.0f, 1.0f), point);
        REQUIRE(point.Visited.count(&a) == 1);
        wrap.balance();
    }
    REQUIRE(CountingBounds::Calls.load() == 0);
}

// F12 (also F14 / F18): BIHWrap::intersectRay and intersectPoint start with balance(), which, when
// an insert or remove is pending, clears and refills m_objects and rebuilds m_tree. Every Map
// "reader" of _dynamicTree (isInLineOfSight, getObjectHitPos, GetGameObjectFloor) therefore
// WRITES the node under a std::shared_lock, and two shards doing a LoS check through the same
// cell after any GameObject insert rebuild it concurrently. Correct behaviour asserted here: a
// read does not rebuild. It flips when the rebuild moves to the writer (balance on insert/remove
// under the unique lock); if the fix instead makes Map's readers exclusive, delete this case.
TEST_CASE("MP/F12 BIHWrap read of a node with a pending insert does not rebuild the tree", "[partition][collision][dyntree][!shouldfail]")
{
    FakePrimitive const a{ G3D::AABox(G3D::Vector3(0.0f, 0.0f, 0.0f), G3D::Vector3(2.0f, 2.0f, 2.0f)) };
    G3D::Ray const alongX = G3D::Ray::fromOriginAndDirection(G3D::Vector3(-5.0f, 1.0f, 1.0f), G3D::Vector3(1.0f, 0.0f, 0.0f));

    FakeBIHWrap wrap;
    wrap.insert(a);

    CountingBounds::Calls = 0;
    VisitRecorder recorder;
    float maxDist = 100.0f;
    wrap.intersectRay(alongX, recorder, maxDist);

    // the object must be visible to the read ...
    REQUIRE(recorder.Visited == std::set<FakePrimitive const*>{ &a });
    // ... without the read itself having built the tree
    CHECK(CountingBounds::Calls.load() == 0);
}

TEST_CASE("DynamicMapTree: an inserted model takes part in the next query without an explicit balance", "[partition][collision][dyntree]")
{
    TestModel box = MakeBoxModel(100.0f, 200.0f, 10.0f);
    REQUIRE(box.Model != nullptr);
    PhaseShift const phaseShift;

    G3D::Vector3 const west(90.0f, 200.0f, 12.0f);
    G3D::Vector3 const east(110.0f, 200.0f, 12.0f);
    G3D::Vector3 const westBeside(90.0f, 210.0f, 12.0f);
    G3D::Vector3 const eastBeside(110.0f, 210.0f, 12.0f);

    DynamicMapTree tree;
    REQUIRE_FALSE(tree.contains(*box.Model));
    REQUIRE(tree.isInLineOfSight(west, east, phaseShift));
    REQUIRE(tree.getHeight(100.0f, 200.0f, 30.0f, 50.0f, phaseShift) == -G3D::finf());

    tree.insert(*box.Model);
    REQUIRE(tree.contains(*box.Model));

    SECTION("line of sight / height / hit position see the box")
    {
        REQUIRE_FALSE(tree.isInLineOfSight(west, east, phaseShift));
        REQUIRE(tree.isInLineOfSight(westBeside, eastBeside, phaseShift));
        REQUIRE(tree.getHeight(100.0f, 200.0f, 30.0f, 50.0f, phaseShift) == Approx(10.0f + BoxHeight));
        // the search distance is honoured
        REQUIRE(tree.getHeight(100.0f, 200.0f, 30.0f, 5.0f, phaseShift) == -G3D::finf());

        G3D::Vector3 hit;
        REQUIRE(tree.getObjectHitPos(west, east, hit, 0.0f, phaseShift));
        REQUIRE(hit.x == Approx(100.0f - BoxHalf));
        REQUIRE(hit.y == Approx(200.0f));
        REQUIRE_FALSE(tree.getObjectHitPos(westBeside, eastBeside, hit, 0.0f, phaseShift));
        REQUIRE(hit.x == Approx(eastBeside.x));
        REQUIRE(box.State->TreeReads.load() > 0);
    }

    SECTION("a model that stops blocking line of sight still carries height")
    {
        box.Model->DisableLosBlocking(true);
        REQUIRE(tree.isInLineOfSight(west, east, phaseShift));
        REQUIRE(tree.getHeight(100.0f, 200.0f, 30.0f, 50.0f, phaseShift) == Approx(10.0f + BoxHeight));
    }

    SECTION("a despawned owner or disabled collision hides the model from every query")
    {
        box.State->Spawned = false;
        REQUIRE(tree.isInLineOfSight(west, east, phaseShift));
        REQUIRE(tree.getHeight(100.0f, 200.0f, 30.0f, 50.0f, phaseShift) == -G3D::finf());
        box.State->Spawned = true;
        REQUIRE_FALSE(tree.isInLineOfSight(west, east, phaseShift));

        box.Model->EnableCollision(false);
        REQUIRE(tree.isInLineOfSight(west, east, phaseShift));
        REQUIRE(tree.getHeight(100.0f, 200.0f, 30.0f, 50.0f, phaseShift) == -G3D::finf());
    }

    SECTION("removal takes effect for the next query and update() tolerates an empty tree")
    {
        REQUIRE_FALSE(tree.isInLineOfSight(west, east, phaseShift));
        tree.remove(*box.Model);
        REQUIRE_FALSE(tree.contains(*box.Model));
        REQUIRE(tree.isInLineOfSight(west, east, phaseShift));
        REQUIRE(tree.getHeight(100.0f, 200.0f, 30.0f, 50.0f, phaseShift) == -G3D::finf());
        tree.update(1000);
        tree.balance();
        REQUIRE(tree.isInLineOfSight(west, east, phaseShift));
        return;
    }

    tree.remove(*box.Model);
}

// BUG (production, src/common/Collision/Models/GameObjectModel.cpp): GameObjectModel::GetLocationInfo
// runs WorldModel::GetLocationInfo into a local VMAP::GroupLocationInfo and only copies ground_Z
// out, never groupInfo.hitModel / rootId. DynamicMapTree::getAreaAndLiquidData decides "hit" on
// LocationInfo::hitModel, so it returns false for every game object model, i.e. no game object ever
// contributes area / liquid / floor data. Expected to pass once hitModel and rootId are copied.
TEST_CASE("BUG DynamicMapTree: area and liquid lookup finds the inserted model a point is inside of", "[partition][collision][dyntree][!shouldfail]")
{
    TestModel box = MakeBoxModel(100.0f, 200.0f, 10.0f);
    REQUIRE(box.Model != nullptr);
    PhaseShift const phaseShift;

    DynamicMapTree tree;
    tree.insert(*box.Model);
    REQUIRE(tree.contains(*box.Model));

    VMAP::AreaAndLiquidData inside;
    REQUIRE(tree.getAreaAndLiquidData(100.0f, 200.0f, 12.0f, phaseShift, {}, inside));
    REQUIRE(inside.floorZ == Approx(10.0f).margin(0.01));
    REQUIRE(inside.areaInfo.has_value());
    REQUIRE(inside.areaInfo->rootId == 1);
    REQUIRE_FALSE(inside.liquidInfo.has_value());

    VMAP::AreaAndLiquidData beside;
    REQUIRE_FALSE(tree.getAreaAndLiquidData(100.0f, 210.0f, 12.0f, phaseShift, {}, beside));
    VMAP::AreaAndLiquidData above;
    REQUIRE_FALSE(tree.getAreaAndLiquidData(100.0f, 200.0f, 40.0f, phaseShift, {}, above));

    tree.remove(*box.Model);
}

namespace
{
    // The locking protocol under which the comments on Map::_dynamicTreeLock are true: every mutation
    // is followed by balance() inside the same unique lock, so readers under the shared lock never
    // find a pending rebuild. Readers always see the resident box; a writer keeps adding and removing
    // a second box in the same grid cell (the same BIHWrap node).
    //   rayQueries == false: point queries only (getAreaAndLiquidData) + contains
    //   rayQueries == true:  line of sight + height (the calls Map's shared-lock readers make)
    void RunDynamicTreeProtocol(bool rayQueries, uint32 iterations)
    {
        Watchdog watchdog;
        TestModel resident = MakeBoxModel(100.0f, 200.0f, 10.0f);
        TestModel visitor = MakeBoxModel(130.0f, 200.0f, 10.0f);
        REQUIRE(resident.Model != nullptr);
        REQUIRE(visitor.Model != nullptr);
        PhaseShift const phaseShift;

        DynamicMapTree tree;
        std::shared_mutex lock;
        tree.insert(*resident.Model);
        tree.balance();

        constexpr uint32 Readers = 4;
        Rendezvous start(Readers + 1);
        std::atomic<uint32> readersDone{ 0 };
        std::atomic<uint32> wrongAnswers{ 0 };
        std::atomic<uint32> writerCycles{ 0 };

        std::vector<std::thread> threads;
        for (uint32 reader = 0; reader < Readers; ++reader)
        {
            threads.emplace_back([&]
            {
                start.ArriveAndWait();
                for (uint32 i = 0; i < iterations; ++i)
                {
                    std::shared_lock<std::shared_mutex> guard(lock);
                    bool ok = tree.contains(*resident.Model);
                    if (rayQueries)
                    {
                        ok = ok && !tree.isInLineOfSight({ 90.0f, 200.0f, 12.0f }, { 110.0f, 200.0f, 12.0f }, phaseShift);
                        ok = ok && std::fabs(tree.getHeight(100.0f, 200.0f, 30.0f, 50.0f, phaseShift) - (10.0f + BoxHeight)) < 0.01f;
                    }
                    else
                    {
                        VMAP::AreaAndLiquidData data;
                        ok = ok && tree.getAreaAndLiquidData(100.0f, 200.0f, 12.0f, phaseShift, {}, data);
                        ok = ok && std::fabs(data.floorZ - 10.0f) < 0.01f;
                    }
                    if (!ok)
                        ++wrongAnswers;
                }
                ++readersDone;
            });
        }
        threads.emplace_back([&]
        {
            start.ArriveAndWait();
            while (readersDone.load() < Readers || writerCycles.load() < 20)
            {
                {
                    std::unique_lock<std::shared_mutex> guard(lock);
                    tree.insert(*visitor.Model);
                    tree.balance();
                }
                {
                    std::unique_lock<std::shared_mutex> guard(lock);
                    tree.remove(*visitor.Model);
                    tree.balance();
                }
                ++writerCycles;
            }
        });

        for (std::thread& thread : threads)
            thread.join();

        REQUIRE_FALSE(start.TimedOut.load());
        REQUIRE(wrongAnswers.load() == 0);
        REQUIRE(writerCycles.load() >= 20);
        tree.remove(*resident.Model);
    }
}

// BUG: every reader answer is wrong because of the GameObjectModel::GetLocationInfo bug above (the
// point query never reports a hit), not because of a race; the ray variant below covers the protocol.
TEST_CASE("BUG DynamicMapTree: shared-lock point queries and writers that balance before unlocking do not race",
    "[partition][collision][dyntree][stress][!shouldfail]")
{
    RunDynamicTreeProtocol(false, Scaled(20000));
}

// In a ThreadSanitizer build this case is hidden ([.tsan-known]): its readers race on the scratch
// global G3D::CollisionDetection::ignore, see ARGUS_G3D_IGNORE_RACE_TAG. The tree itself is not involved.
TEST_CASE("DynamicMapTree: shared-lock ray queries and writers that balance before unlocking do not race",
    "[partition][collision][dyntree][stress]" ARGUS_G3D_IGNORE_RACE_TAG)
{
    RunDynamicTreeProtocol(true, Scaled(20000));
}

// =============================================================================================
// Map wrappers around the dynamic tree
// =============================================================================================

TEST_CASE("Map: line of sight and hit position and game object floor read the dynamic tree under its lock", "[partition][collision][dyntree]")
{
    Watchdog watchdog;
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();
    WorldBoolConfigGuard gameObjectLos(CONFIG_CHECK_GOBJECT_LOS, true);
    PhaseShift const phaseShift;

    Position const center = fixture.ShardCenter(0);
    float const x = center.GetPositionX();
    float const y = center.GetPositionY();
    TestModel box = MakeBoxModel(x, y, 0.0f);
    REQUIRE(box.Model != nullptr);
    REQUIRE_FALSE(map.ContainsGameObjectModel(*box.Model));
    MapModelGuard inTree(map, *box.Model, true);
    REQUIRE(map.ContainsGameObjectModel(*box.Model));

    // the wrappers do reach the model
    REQUIRE(map.GetGameObjectFloor(phaseShift, x, y, 20.0f) == Approx(BoxHeight));
    REQUIRE_FALSE(map.isInLineOfSight(phaseShift, x - 10.0f, y, 2.0f, x + 10.0f, y, 2.0f, LINEOFSIGHT_CHECK_GOBJECT, VMAP::ModelIgnoreFlags::Nothing));
    float hitX, hitY, hitZ;
    REQUIRE(map.getObjectHitPos(phaseShift, x - 10.0f, y, 2.0f, x + 10.0f, y, 2.0f, hitX, hitY, hitZ, 0.0f));
    REQUIRE(hitX == Approx(x - BoxHalf));

    // ... and while they are in the middle of the tree a writer (Map::Balance) is kept out
    DynamicTreeLockProbe probe(map, *box.State);

    DynamicTreeLockProbe::Result floor = probe.Run([&] { map.GetGameObjectFloor(phaseShift, x, y, 20.0f); });
    REQUIRE(floor.ReachedModel);
    REQUIRE(floor.WriterKeptOut);

    DynamicTreeLockProbe::Result los = probe.Run([&]
    {
        map.isInLineOfSight(phaseShift, x - 10.0f, y, 2.0f, x + 10.0f, y, 2.0f, LINEOFSIGHT_CHECK_GOBJECT, VMAP::ModelIgnoreFlags::Nothing);
    });
    REQUIRE(los.ReachedModel);
    REQUIRE(los.WriterKeptOut);

    DynamicTreeLockProbe::Result hit = probe.Run([&] { map.getObjectHitPos(phaseShift, x - 10.0f, y, 2.0f, x + 10.0f, y, 2.0f, hitX, hitY, hitZ, 0.0f); });
    REQUIRE(hit.ReachedModel);
    REQUIRE(hit.WriterKeptOut);
}

TEST_CASE("Map: game object line of sight is skipped when CheckGameObjectLoS is off", "[partition][collision][dyntree]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();
    PhaseShift const phaseShift;
    Position const center = fixture.ShardCenter(0);
    float const x = center.GetPositionX();
    float const y = center.GetPositionY();
    TestModel box = MakeBoxModel(x, y, 0.0f);
    REQUIRE(box.Model != nullptr);
    MapModelGuard inTree(map, *box.Model, true);

    {
        WorldBoolConfigGuard gameObjectLos(CONFIG_CHECK_GOBJECT_LOS, false);
        uint32 const readsBefore = box.State->TreeReads.load();
        REQUIRE(map.isInLineOfSight(phaseShift, x - 10.0f, y, 2.0f, x + 10.0f, y, 2.0f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing));
        REQUIRE(box.State->TreeReads.load() == readsBefore);
    }
    {
        WorldBoolConfigGuard gameObjectLos(CONFIG_CHECK_GOBJECT_LOS, true);
        REQUIRE_FALSE(map.isInLineOfSight(phaseShift, x - 10.0f, y, 2.0f, x + 10.0f, y, 2.0f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing));
        // the caller can still opt out of the dynamic tree per call
        REQUIRE(map.isInLineOfSight(phaseShift, x - 10.0f, y, 2.0f, x + 10.0f, y, 2.0f, LINEOFSIGHT_CHECK_VMAP, VMAP::ModelIgnoreFlags::Nothing));
    }
}

// F13 / F19: Map::GetAreaId, GetZoneId, GetZoneAndAreaId and GetFullTerrainStatusForPosition hand
// &_dynamicTree to TerrainInfo, which calls DynamicMapTree::getAreaAndLiquidData on it, with no
// _dynamicTreeLock at all (the fifth such wrapper, GetWaterOrGroundLevel, only reaches the tree
// when a .map grid file is loaded, so it cannot be driven without client data). All four are
// called from Creature / GameObject / AreaTrigger updates on shard workers, while another shard's
// GameObject::AddToWorld runs Map::InsertGameObjectModel. Correct behaviour asserted here: while
// such a read is inside the tree, a writer is kept out, exactly as for the three locked readers
// in the case above.
TEST_CASE("MP/F13 MP/F19 Map area and terrain status wrappers read the dynamic tree under its lock", "[partition][collision][dyntree]")
{
    Watchdog watchdog;
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();
    PhaseShift const phaseShift;

    Position const center = fixture.ShardCenter(0);
    float const x = center.GetPositionX();
    float const y = center.GetPositionY();
    TestModel box = MakeBoxModel(x, y, 0.0f);
    REQUIRE(box.Model != nullptr);
    // "not spawned": the probe still fires (the tree has to ask the model), but the lookup then
    // carries on as if the cell were empty, so nothing depends on WMO area data
    box.State->Spawned = false;
    MapModelGuard inTree(map, *box.Model, true);
    DynamicTreeLockProbe probe(map, *box.State);

    DynamicTreeLockProbe::Result areaId = probe.Run([&] { map.GetAreaId(phaseShift, x, y, 1.0f); });
    DynamicTreeLockProbe::Result zoneId = probe.Run([&] { map.GetZoneId(phaseShift, x, y, 1.0f); });
    DynamicTreeLockProbe::Result zoneAndArea = probe.Run([&]
    {
        uint32 zone = 0;
        uint32 area = 0;
        map.GetZoneAndAreaId(phaseShift, zone, area, x, y, 1.0f);
    });
    DynamicTreeLockProbe::Result fullStatus = probe.Run([&]
    {
        PositionFullTerrainStatus status;
        map.GetFullTerrainStatusForPosition(phaseShift, x, y, 1.0f, status);
    });

    // all four really consult the dynamic tree (this part holds today)
    REQUIRE(areaId.ReachedModel);
    REQUIRE(zoneId.ReachedModel);
    REQUIRE(zoneAndArea.ReachedModel);
    REQUIRE(fullStatus.ReachedModel);

    CHECK(areaId.WriterKeptOut);
    CHECK(zoneId.WriterKeptOut);
    CHECK(zoneAndArea.WriterKeptOut);
    CHECK(fullStatus.WriterKeptOut);
}

// In a ThreadSanitizer build this case is hidden ([.tsan-known]): its readers race on the scratch
// global G3D::CollisionDetection::ignore, see ARGUS_G3D_IGNORE_RACE_TAG. Racing functions:
// G3D::CollisionDetection::collisionLocationForMovingPointFixedAABox on two threads, reached from
// Map::GetGameObjectFloor / isInLineOfSight / getObjectHitPos -> GameObjectModel::IntersectRay ->
// G3D::Ray::intersectionTime(AABox). Nothing else is reported: the tree itself is read-only here.
TEST_CASE("Map: dynamic tree readers on several threads are race free once Map::Balance ran",
    "[partition][collision][dyntree][stress]" ARGUS_G3D_IGNORE_RACE_TAG)
{
    Watchdog watchdog;
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();
    WorldBoolConfigGuard gameObjectLos(CONFIG_CHECK_GOBJECT_LOS, true);

    Position const center = fixture.ShardCenter(0);
    float const x = center.GetPositionX();
    float const y = center.GetPositionY();
    TestModel box = MakeBoxModel(x, y, 0.0f);
    REQUIRE(box.Model != nullptr);
    MapModelGuard inTree(map, *box.Model, true);

    constexpr uint32 Readers = 4;
    uint32 const iterations = Scaled(10000);
    Rendezvous start(Readers + 1);
    std::atomic<uint32> readersDone{ 0 };
    std::atomic<uint32> wrongAnswers{ 0 };
    std::atomic<uint32> balances{ 0 };

    std::vector<std::thread> threads;
    for (uint32 reader = 0; reader < Readers; ++reader)
    {
        threads.emplace_back([&, reader]
        {
            MapPartitioningTestAccess::ShardScope scope(map, reader);
            PhaseShift const phaseShift;
            start.ArriveAndWait();
            for (uint32 i = 0; i < iterations; ++i)
            {
                float hitX, hitY, hitZ;
                bool const floorOk = std::fabs(map.GetGameObjectFloor(phaseShift, x, y, 20.0f) - BoxHeight) < 0.01f;
                bool const blocked = !map.isInLineOfSight(phaseShift, x - 10.0f, y, 2.0f, x + 10.0f, y, 2.0f, LINEOFSIGHT_CHECK_GOBJECT,
                    VMAP::ModelIgnoreFlags::Nothing);
                bool const hit = map.getObjectHitPos(phaseShift, x - 10.0f, y, 2.0f, x + 10.0f, y, 2.0f, hitX, hitY, hitZ, 0.0f);
                if (!floorOk || !blocked || !hit || !map.ContainsGameObjectModel(*box.Model))
                    ++wrongAnswers;
            }
            ++readersDone;
        });
    }
    // Map::EnsureGridLoaded calls Balance() on whichever thread loads a grid
    threads.emplace_back([&]
    {
        start.ArriveAndWait();
        while (readersDone.load() < Readers || balances.load() < 50)
        {
            map.Balance();
            ++balances;
        }
    });

    for (std::thread& thread : threads)
        thread.join();

    REQUIRE_FALSE(start.TimedOut.load());
    REQUIRE(wrongAnswers.load() == 0);
}

// Hidden: ThreadSanitizer reports a data race in PRODUCTION code (findings F12 / F14 / F18).
// Racing functions: BIHWrap<GameObjectModel>::balance (unbalanced_times, m_objects.fastClear /
// getKeys / getMembers) and BIH::build writing m_tree, against the same functions and
// BIH::intersectRay on another thread, all reached from Map::GetGameObjectFloor /
// Map::isInLineOfSight under std::shared_lock(_dynamicTreeLock). One Map::InsertGameObjectModel
// (GameObject::AddToWorld on any shard) without a following Map::Balance is enough. Natively the
// concurrent rebuilds free each other's arrays. Run with: --tsan ... "[.tsan-known]".
TEST_CASE("MP/F12 MP/F14 MP/F18 Map dynamic tree readers rebalance a freshly inserted model under the shared lock",
    "[partition-hidden][collision][dyntree][.tsan-known]")
{
    Watchdog watchdog;
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    Position const center = fixture.ShardCenter(0);
    float const x = center.GetPositionX();
    float const y = center.GetPositionY();
    TestModel box = MakeBoxModel(x, y, 0.0f);
    REQUIRE(box.Model != nullptr);
    // inserted, NOT balanced: the first reader has to rebuild the cell's BIH
    MapModelGuard inTree(map, *box.Model, false);

    constexpr uint32 Readers = 4;
    Rendezvous start(Readers);
    std::vector<std::thread> threads;
    for (uint32 reader = 0; reader < Readers; ++reader)
    {
        threads.emplace_back([&, reader]
        {
            MapPartitioningTestAccess::ShardScope scope(map, reader);
            PhaseShift const phaseShift;
            start.ArriveAndWait();
            for (uint32 i = 0; i < 50; ++i)
                map.GetGameObjectFloor(phaseShift, x, y, 20.0f);
        });
    }
    for (std::thread& thread : threads)
        thread.join();

    REQUIRE_FALSE(start.TimedOut.load());
}

// Hidden: ThreadSanitizer reports a data race in PRODUCTION code (findings F13 / F19). Racing
// functions: RegularGrid2D::insert / remove (memberTable, nodes[][]) and BIHWrap::insert / remove
// / balance under Map::InsertGameObjectModel / RemoveGameObjectModel's unique lock, against
// RegularGrid2D::intersectPoint -> BIHWrap::intersectPoint -> BIHWrap::balance / BIH::intersectPoint
// reached from Map::GetAreaId -> TerrainInfo::GetAreaInfo -> DynamicMapTree::getAreaAndLiquidData
// with NO lock. Natively the reader walks a tree that is being rebuilt. Run with: --tsan ... "[.tsan-known]".
TEST_CASE("MP/F13 MP/F19 Map::GetAreaId walks the dynamic tree while another shard inserts a game object model",
    "[partition-hidden][collision][dyntree][.tsan-known]")
{
    Watchdog watchdog;
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    Position const center = fixture.ShardCenter(0);
    float const x = center.GetPositionX();
    float const y = center.GetPositionY();
    TestModel box = MakeBoxModel(x, y, 0.0f);
    REQUIRE(box.Model != nullptr);
    box.State->Spawned = false;

    uint32 const iterations = Scaled(400, 2);
    Rendezvous start(2);
    std::thread writer([&]
    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        start.ArriveAndWait();
        for (uint32 i = 0; i < iterations; ++i)
        {
            map.InsertGameObjectModel(*box.Model);
            map.RemoveGameObjectModel(*box.Model);
        }
    });
    std::thread reader([&]
    {
        MapPartitioningTestAccess::ShardScope scope(map, 1);
        PhaseShift const phaseShift;
        start.ArriveAndWait();
        for (uint32 i = 0; i < iterations; ++i)
            map.GetAreaId(phaseShift, x, y, 1.0f);
    });
    writer.join();
    reader.join();

    REQUIRE_FALSE(start.TimedOut.load());
}

// =============================================================================================
// TerrainInfo
// =============================================================================================

TEST_CASE("TerrainInfo: height and area queries on never-loaded grids agree across threads", "[partition][collision][terrain]")
{
    // Single-threaded baseline for the hidden F83 case below: with no data files a height / area
    // query loads the (empty) grid on demand and answers "no height" / the map's default area,
    // and asking again from a ShardScope gives the same answer.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();
    TerrainInfo* terrain = map.GetTerrain();
    REQUIRE(terrain != nullptr);
    PhaseShift const phaseShift;

    for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
    {
        Position const center = fixture.ShardCenter(shard);
        float const first = terrain->GetStaticHeight(phaseShift, map.GetId(), center.GetPositionX(), center.GetPositionY(), 10.0f);
        REQUIRE(first <= INVALID_HEIGHT);
        uint32 const area = map.GetAreaId(phaseShift, center.GetPositionX(), center.GetPositionY(), 10.0f);

        MapPartitioningTestAccess::ShardScope scope(map, shard);
        REQUIRE(terrain->GetStaticHeight(phaseShift, map.GetId(), center.GetPositionX(), center.GetPositionY(), 10.0f) == first);
        REQUIRE(map.GetAreaId(phaseShift, center.GetPositionX(), center.GetPositionY(), 10.0f) == area);
        REQUIRE(map.GetHeight(phaseShift, center.GetPositionX(), center.GetPositionY(), 10.0f) <= INVALID_HEIGHT);
    }
}

// Hidden: ThreadSanitizer reports a data race in PRODUCTION code (finding F83). Racing functions:
// TerrainInfo::GetGrid's first `_loadedGrids[...]` test (TerrainMgr.cpp, outside _loadMutex)
// against TerrainInfo::LoadMapAndVMapImpl's `_loadedGrids[...] = true` (under the unique lock) for
// a neighbouring grid whose bit lives in the same 64-bit word of the std::bitset. Benign on
// x86-64 in practice (the value is re-checked under the lock), undefined behaviour formally.
// Run with: --tsan ... "[.tsan-known]".
TEST_CASE("MP/F83 TerrainInfo::GetGrid peeks at the loaded-grid bitset outside the load mutex", "[partition-hidden][collision][terrain][.tsan-known]")
{
    Watchdog watchdog;
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();
    TerrainInfo* terrain = map.GetTerrain();
    REQUIRE(terrain != nullptr);

    // one row of grids (same gx) = one word of the bitset; the two threads take alternate columns
    constexpr uint32 Threads = 2;
    Rendezvous start(Threads);
    std::vector<std::thread> threads;
    for (uint32 thread = 0; thread < Threads; ++thread)
    {
        threads.emplace_back([&, thread]
        {
            PhaseShift const phaseShift;
            start.ArriveAndWait();
            for (uint32 column = thread; column < 60; column += Threads)
            {
                float const x = 100.0f;
                float const y = -15000.0f + 533.33333f * float(column);
                terrain->GetStaticHeight(phaseShift, map.GetId(), x, y, 10.0f);
                terrain->GetStaticHeight(phaseShift, map.GetId(), x, y, 10.0f);
            }
        });
    }
    for (std::thread& thread : threads)
        thread.join();

    REQUIRE_FALSE(start.TimedOut.load());
}

// =============================================================================================
// VMapManager2
// =============================================================================================

TEST_CASE("VMapManager2: a map without a loaded tree answers with the no-collision defaults", "[partition][collision][vmap]")
{
    TestVMapManager mgr;
    uint32 const mapId = 7100;

    REQUIRE(IsNoCollisionAnswer(QueryVMap(mgr, mapId)));
    REQUIRE_FALSE(mgr.HasTree(mapId));

    // unloading what was never loaded is harmless and leaves the lock free
    mgr.unloadMap(mapId, 3, 4);
    mgr.unloadMap(mapId);
    REQUIRE(mgr.IsLockFree());
    REQUIRE(IsNoCollisionAnswer(QueryVMap(mgr, mapId)));

    // after startup initialisation a pre-seeded (empty) slot behaves the same
    TestVMapManager seeded;
    seeded.InitializeThreadUnsafe({ { mapId, { } } });
    REQUIRE_FALSE(seeded.HasTree(mapId));
    REQUIRE(IsNoCollisionAnswer(QueryVMap(seeded, mapId)));
}

TEST_CASE("VMapManager2: every way a load can fail leaves no tree behind and releases the lock", "[partition][collision][vmap]")
{
    TestVMapManager mgr;
    std::string const path = Scratch::Instance().VMapPath();

    SECTION("no tree file")
    {
        REQUIRE(mgr.loadMap(path.c_str(), 7101, 1, 1) == VMAP::LoadResult::FileNotFound);
        REQUIRE_FALSE(mgr.HasTree(7101));
        REQUIRE(mgr.IsLockFree());
        REQUIRE(IsNoCollisionAnswer(QueryVMap(mgr, 7101)));
    }

    SECTION("wrong magic")
    {
        REQUIRE(WriteVMapTreeBytes(7102, "NOTAVMAPFILE"));
        REQUIRE(mgr.loadMap(path.c_str(), 7102, 1, 1) == VMAP::LoadResult::VersionMismatch);
        REQUIRE_FALSE(mgr.HasTree(7102));
        REQUIRE(mgr.IsLockFree());
        REQUIRE(IsNoCollisionAnswer(QueryVMap(mgr, 7102)));
    }

    SECTION("right magic but no node chunk")
    {
        REQUIRE(WriteVMapTreeBytes(7103, std::string(VMAP::VMAP_MAGIC, 8) + "XXXX"));
        REQUIRE(mgr.loadMap(path.c_str(), 7103, 1, 1) == VMAP::LoadResult::ReadFromFileFailed);
        REQUIRE_FALSE(mgr.HasTree(7103));
        REQUIRE(mgr.IsLockFree());
        REQUIRE(IsNoCollisionAnswer(QueryVMap(mgr, 7103)));
    }

    SECTION("collision disabled in config")
    {
        REQUIRE(WriteVMapTree(7104));
        mgr.setEnableLineOfSightCalc(false);
        mgr.setEnableHeightCalc(false);
        REQUIRE(mgr.loadMap(path.c_str(), 7104, 1, 1) == VMAP::LoadResult::DisabledInConfig);
        REQUIRE_FALSE(mgr.HasTree(7104));
        REQUIRE(mgr.IsLockFree());
    }

    SECTION("a good tree file is installed even when the tile has no file and goes away with its last tile")
    {
        REQUIRE(WriteVMapTree(7105));
        REQUIRE(mgr.loadMap(path.c_str(), 7105, 1, 1) == VMAP::LoadResult::FileNotFound);
        REQUIRE(mgr.HasTree(7105));
        REQUIRE(mgr.IsLockFree());
        // an installed tree whose only model slot was never filled still answers "nothing there"
        REQUIRE(IsNoCollisionAnswer(QueryVMap(mgr, 7105)));

        REQUIRE(mgr.loadMap(path.c_str(), 7105, 2, 2) == VMAP::LoadResult::FileNotFound);
        mgr.unloadMap(7105, 1, 1);
        REQUIRE(mgr.HasTree(7105));
        mgr.unloadMap(7105, 2, 2);
        REQUIRE_FALSE(mgr.HasTree(7105));
        REQUIRE(mgr.IsLockFree());
        REQUIRE(IsNoCollisionAnswer(QueryVMap(mgr, 7105)));

        // and the whole-map unload does the same in one call
        REQUIRE(mgr.loadMap(path.c_str(), 7105, 1, 1) == VMAP::LoadResult::FileNotFound);
        REQUIRE(mgr.HasTree(7105));
        mgr.unloadMap(7105);
        REQUIRE_FALSE(mgr.HasTree(7105));
        REQUIRE(mgr.IsLockFree());
    }
}

TEST_CASE("VMapManager2: collision queries only share the instance tree lock", "[partition][collision][vmap]")
{
    // Line of sight / height / hit position / area queries from different shard workers must
    // never serialise each other: each takes InstanceMapTreesLock shared. Proven without timing:
    // the main thread holds the lock shared and a second thread still completes all four queries.
    Watchdog watchdog;
    TestVMapManager mgr;
    REQUIRE(WriteVMapTree(7106));
    std::string const path = Scratch::Instance().VMapPath();
    REQUIRE(mgr.loadMap(path.c_str(), 7106, 1, 1) == VMAP::LoadResult::FileNotFound);
    REQUIRE(mgr.HasTree(7106));

    std::future<VMapAnswers> loaded;
    std::future<VMapAnswers> unloaded;
    {
        std::shared_lock<std::shared_mutex> heldByAnotherReader(mgr.Lock());
        loaded = std::async(std::launch::async, [&] { return QueryVMap(mgr, 7106); });
        unloaded = std::async(std::launch::async, [&] { return QueryVMap(mgr, 7107); });
        // the watchdog turns a reader that wrongly needs the lock exclusively into a failure
        REQUIRE(IsNoCollisionAnswer(loaded.get()));
        REQUIRE(IsNoCollisionAnswer(unloaded.get()));

        VMAP::InstanceTreeMap snapshot;
        std::async(std::launch::async, [&] { mgr.getInstanceMapTree(snapshot); }).get();
        REQUIRE(snapshot.count(7106) == 1);
    }
    mgr.unloadMap(7106);
}

TEST_CASE("VMapManager2: collision queries on every map run while maps load and unload", "[partition][collision][vmap][stress]")
{
    // Two grid loaders (two TerrainInfo instances, each serialised by its own _loadMutex) install
    // and delete the StaticMapTree of their map while shard workers query both maps and a third
    // that is never loaded. A reader that dereferenced a tree outside the lock would be a
    // use-after-free here (ASAN / TSAN) or a data race on the slot (TSAN).
    Watchdog watchdog;
    TestVMapManager mgr;
    std::array<uint32, 2> const loadedMaps = { 7110, 7111 };
    uint32 const neverLoadedMap = 7112;
    for (uint32 mapId : loadedMaps)
        REQUIRE(WriteVMapTree(mapId));
    std::string const path = Scratch::Instance().VMapPath();
    // production pre-seeds every map id (InitializeThreadUnsafe), so no query or load changes the key set
    mgr.InitializeThreadUnsafe({ { loadedMaps[0], { } }, { loadedMaps[1], { } }, { neverLoadedMap, { } } });

    constexpr uint32 Readers = 3;
    uint32 const iterations = Scaled(10000);
    Rendezvous start(Readers + uint32(loadedMaps.size()));
    std::atomic<uint32> readersDone{ 0 };
    std::atomic<uint32> wrongAnswers{ 0 };
    std::atomic<uint32> wrongLoadResults{ 0 };
    std::array<std::atomic<uint32>, 2> loadCycles;
    loadCycles[0] = 0;
    loadCycles[1] = 0;

    std::vector<std::thread> threads;
    for (uint32 reader = 0; reader < Readers; ++reader)
    {
        threads.emplace_back([&, reader]
        {
            std::array<uint32, 3> const maps = { loadedMaps[0], loadedMaps[1], neverLoadedMap };
            start.ArriveAndWait();
            for (uint32 i = 0; i < iterations; ++i)
                if (!IsNoCollisionAnswer(QueryVMap(mgr, maps[(reader + i) % maps.size()])))
                    ++wrongAnswers;
            ++readersDone;
        });
    }
    for (size_t loader = 0; loader < loadedMaps.size(); ++loader)
    {
        threads.emplace_back([&, loader]
        {
            uint32 const mapId = loadedMaps[loader];
            start.ArriveAndWait();
            while (readersDone.load() < Readers || loadCycles[loader].load() < 20)
            {
                // installs the tree (the tile itself has no file)
                if (mgr.loadMap(path.c_str(), mapId, 1, 1) != VMAP::LoadResult::FileNotFound)
                    ++wrongLoadResults;
                // last tile gone: deletes the tree
                mgr.unloadMap(mapId, 1, 1);
                ++loadCycles[loader];
            }
        });
    }

    for (std::thread& thread : threads)
        thread.join();

    REQUIRE_FALSE(start.TimedOut.load());
    REQUIRE(wrongAnswers.load() == 0);
    REQUIRE(wrongLoadResults.load() == 0);
    for (uint32 mapId : loadedMaps)
        REQUIRE_FALSE(mgr.HasTree(mapId));
    REQUIRE(mgr.IsLockFree());
}

#ifndef _WIN32
// F86 / F91: VMapManager2::loadMap takes the process-wide InstanceMapTreesLock exclusively and
// keeps it across StaticMapTree::InitMap (fopen + fread of the .vmtree) and LoadMapTile (tile and
// model files). While one map's grid is being read from disk, every line of sight / height /
// area query on EVERY map, on every thread, waits for the disk. Correct behaviour asserted here:
// a query on another map is answered while the load is still blocked in file I/O.
//
// The "disk" is a FIFO, which makes the stall deterministic: the loader's fopen() only returns
// once the test opens the write end, and its fread() only returns when the test closes it.
TEST_CASE("MP/F86 MP/F91 VMapManager2 answers queries on other maps while a map tree is read from disk", "[partition][collision][vmap]")
{
    Watchdog watchdog;
    TestVMapManager mgr;
    uint32 const slowMap = 7120;
    uint32 const otherMap = 7121;
    std::string const path = Scratch::Instance().VMapPath();
    EnsureVMapMapDirectory(slowMap);
    std::string const fifo = VMapTreeFileName(slowMap);
    std::remove(fifo.c_str());
    REQUIRE(::mkfifo(fifo.c_str(), 0600) == 0);

    std::future<VMAP::LoadResult> load = std::async(std::launch::async, [&] { return mgr.loadMap(path.c_str(), slowMap, 1, 1); });

    // a non-blocking open of the write end succeeds only once a reader has the FIFO open
    int writeEnd = -1;
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    while ((writeEnd = ::open(fifo.c_str(), O_WRONLY | O_NONBLOCK)) < 0 && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    bool const loaderReachedTheFile = writeEnd >= 0;
    if (!loaderReachedTheFile)
        writeEnd = ::open(fifo.c_str(), O_RDWR | O_NONBLOCK);   // never leave the loader stuck in fopen()

    // the loader now sits in fread() inside StaticMapTree::InitMap and stays there until writeEnd is closed
    std::future<bool> query = std::async(std::launch::async, [&]
    {
        return mgr.isInLineOfSight(otherMap, 0.0f, 0.0f, 5.0f, 30.0f, 0.0f, 5.0f, VMAP::ModelIgnoreFlags::Nothing);
    });
    bool const answeredDuringTheLoad = IsReady(query, std::chrono::milliseconds(1000));

    ::close(writeEnd);  // end of file: the load fails its magic check and returns
    VMAP::LoadResult const loadResult = load.get();
    bool const lineOfSight = query.get();
    std::remove(fifo.c_str());

    REQUIRE(loaderReachedTheFile);
    REQUIRE(loadResult == VMAP::LoadResult::VersionMismatch);
    REQUIRE(lineOfSight);
    CHECK(answeredDuringTheLoad);
}
#endif
