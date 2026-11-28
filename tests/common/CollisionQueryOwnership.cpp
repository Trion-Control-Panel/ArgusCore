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

// MP-015 / MP-075 / MP-080: ownership of collision and pathfinding query state. Builds its own tiny
// .mmap / .vmtree / .vmtile / .vmo files in a temporary directory, so no client data is needed.

#include "tc_catch2.h"

#include "BoundingIntervalHierarchy.h"
#include "MMapManager.h"
#include "MapTree.h"
#include "ModelInstance.h"
#include "StringFormat.h"
#include "VMapDefinitions.h"
#include "VMapManager2.h"
#include "WorldModel.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

namespace
{
    struct TempDir
    {
        std::filesystem::path Path;

        explicit TempDir(char const* tag)
        {
            Path = std::filesystem::temp_directory_path() / (std::string("arguscore_") + tag + "_"
                + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
            std::filesystem::create_directories(Path);
        }

        ~TempDir()
        {
            std::error_code ec;
            std::filesystem::remove_all(Path, ec);
        }

        std::string Base() const { return Path.string() + "/"; }
    };

    constexpr uint32 MMAP_TEST_MAP = 9998;
    constexpr uint32 VMAP_TEST_MAP = 9999;
    constexpr int32 VMAP_TEST_TILE_X = 31;
    constexpr int32 VMAP_TEST_TILE_Y = 32;

    void WriteMMapParams(std::string const& base)
    {
        std::filesystem::create_directories(base + "mmaps");
        dtNavMeshParams params = { };
        params.tileWidth = 533.33333f;
        params.tileHeight = 533.33333f;
        params.maxTiles = 64;
        params.maxPolys = 1024;
        FILE* file = fopen((base + "mmaps/" + std::to_string(MMAP_TEST_MAP) + ".mmap").c_str(), "wb");
        REQUIRE(file);
        REQUIRE(fwrite(&params, sizeof(params), 1, file) == 1);
        fclose(file);
    }

    // one map tree with a single node, one tile spawning one (empty) model into it
    void WriteVMapFiles(std::string const& base)
    {
        std::string const mapDir = base + std::to_string(VMAP_TEST_MAP);
        std::filesystem::create_directories(mapDir);

        float const mid = 0.5f * 64.0f * 533.33333333f;
        VMAP::ModelSpawn spawn;
        spawn.flags = VMAP::MOD_HAS_BOUND;
        spawn.adtId = 0;
        spawn.ID = 1;
        spawn.iPos = G3D::Vector3(mid, mid, 0.0f);
        spawn.iRot = G3D::Vector3(0.0f, 0.0f, 0.0f);
        spawn.iScale = 1.0f;
        spawn.iBound = G3D::AABox(G3D::Vector3(mid - 10.0f, mid - 10.0f, -10.0f), G3D::Vector3(mid + 10.0f, mid + 10.0f, 10.0f));
        spawn.name = "testmodel";

        std::vector<G3D::AABox> bounds = { spawn.iBound };
        BIH tree;
        tree.build(bounds, [](G3D::AABox const& in, G3D::AABox& out) { out = in; });

        FILE* treeFile = fopen((mapDir + "/" + std::to_string(VMAP_TEST_MAP) + ".vmtree").c_str(), "wb");
        REQUIRE(treeFile);
        REQUIRE(fwrite(VMAP::VMAP_MAGIC, 1, 8, treeFile) == 8);
        REQUIRE(fwrite("NODE", 4, 1, treeFile) == 1);
        REQUIRE(tree.writeToFile(treeFile));
        fclose(treeFile);

        std::string const tileBase = Trinity::StringFormat("{}/{:04}_{:02}_{:02}", mapDir, VMAP_TEST_MAP, VMAP_TEST_TILE_Y, VMAP_TEST_TILE_X);
        uint32 const numSpawns = 1;
        uint32 const nodeIndex = 0;

        FILE* tileFile = fopen((tileBase + ".vmtile").c_str(), "wb");
        REQUIRE(tileFile);
        REQUIRE(fwrite(VMAP::VMAP_MAGIC, 1, 8, tileFile) == 8);
        REQUIRE(fwrite(&numSpawns, sizeof(uint32), 1, tileFile) == 1);
        REQUIRE(VMAP::ModelSpawn::writeToFile(tileFile, spawn));
        fclose(tileFile);

        FILE* indexFile = fopen((tileBase + ".vmtileidx").c_str(), "wb");
        REQUIRE(indexFile);
        REQUIRE(fwrite(VMAP::VMAP_MAGIC, 1, 8, indexFile) == 8);
        REQUIRE(fwrite(&numSpawns, sizeof(uint32), 1, indexFile) == 1);
        REQUIRE(fwrite(&nodeIndex, sizeof(uint32), 1, indexFile) == 1);
        fclose(indexFile);

        VMAP::WorldModel model;
        REQUIRE(model.writeFile(base + "testmodel.vmo"));
    }

    VMAP::StaticMapTree* GetTree(VMAP::VMapManager2& mgr, uint32 mapId)
    {
        VMAP::InstanceTreeMap trees;
        mgr.getInstanceMapTree(trees);
        auto itr = trees.find(mapId);
        return itr != trees.end() ? itr->second : nullptr;
    }
}

TEST_CASE("MMapManager: every layer and partition owns its own dtNavMeshQuery", "[collision][MP-015]")
{
    TempDir dir("mmap");
    WriteMMapParams(dir.Base());

    MMAP::MMapManager mgr;
    for (uint32 layer = 0; layer < 2; ++layer)
        for (uint32 partition = 0; partition < 2; ++partition)
            REQUIRE(mgr.loadMapInstance(dir.Base(), MMAP_TEST_MAP, MMAP_TEST_MAP, 0, partition, layer));

    std::vector<dtNavMeshQuery const*> queries;
    for (uint32 layer = 0; layer < 2; ++layer)
        for (uint32 partition = 0; partition < 2; ++partition)
            queries.push_back(mgr.GetNavMeshQuery(MMAP_TEST_MAP, MMAP_TEST_MAP, 0, partition, layer));

    for (std::size_t i = 0; i < queries.size(); ++i)
    {
        REQUIRE(queries[i]);
        for (std::size_t j = i + 1; j < queries.size(); ++j)
            REQUIRE(queries[i] != queries[j]);
    }

    // no fallback to another layer's query
    REQUIRE(mgr.GetNavMeshQuery(MMAP_TEST_MAP, MMAP_TEST_MAP, 0, 0, 2) == nullptr);
    // nor to another partition's
    REQUIRE(mgr.GetNavMeshQuery(MMAP_TEST_MAP, MMAP_TEST_MAP, 0, 5, 0) == nullptr);

    for (uint32 layer = 0; layer < 2; ++layer)
        for (uint32 partition = 0; partition < 2; ++partition)
            REQUIRE(mgr.unloadMapInstance(MMAP_TEST_MAP, MMAP_TEST_MAP, 0, partition, layer));

    REQUIRE(mgr.GetNavMeshQuery(MMAP_TEST_MAP, MMAP_TEST_MAP, 0, 0, 0) == nullptr);
    REQUIRE_FALSE(mgr.unloadMapInstance(MMAP_TEST_MAP, MMAP_TEST_MAP, 0, 0, 0));
}

TEST_CASE("MMapManager: load and unload of one key pair up by reference count", "[collision][MP-015][MP-080]")
{
    TempDir dir("mmap");
    WriteMMapParams(dir.Base());

    MMAP::MMapManager mgr;
    REQUIRE(mgr.loadMapInstance(dir.Base(), MMAP_TEST_MAP, MMAP_TEST_MAP, 7, 0, 0));
    dtNavMeshQuery const* first = mgr.GetNavMeshQuery(MMAP_TEST_MAP, MMAP_TEST_MAP, 7, 0, 0);
    REQUIRE(first);

    REQUIRE(mgr.loadMapInstance(dir.Base(), MMAP_TEST_MAP, MMAP_TEST_MAP, 7, 0, 0));
    REQUIRE(mgr.GetNavMeshQuery(MMAP_TEST_MAP, MMAP_TEST_MAP, 7, 0, 0) == first);

    REQUIRE(mgr.unloadMapInstance(MMAP_TEST_MAP, MMAP_TEST_MAP, 7, 0, 0));
    REQUIRE(mgr.GetNavMeshQuery(MMAP_TEST_MAP, MMAP_TEST_MAP, 7, 0, 0) == first);

    // idle state after the last owner is gone: no query left for the key
    REQUIRE(mgr.unloadMapInstance(MMAP_TEST_MAP, MMAP_TEST_MAP, 7, 0, 0));
    REQUIRE(mgr.GetNavMeshQuery(MMAP_TEST_MAP, MMAP_TEST_MAP, 7, 0, 0) == nullptr);
}

TEST_CASE("MMapManager: query lookups run concurrently with other owners' load and unload", "[collision][MP-015]")
{
    TempDir dir("mmap");
    WriteMMapParams(dir.Base());

    MMAP::MMapManager mgr;
    REQUIRE(mgr.loadMapInstance(dir.Base(), MMAP_TEST_MAP, MMAP_TEST_MAP, 0, 0, 0));
    dtNavMeshQuery const* stable = mgr.GetNavMeshQuery(MMAP_TEST_MAP, MMAP_TEST_MAP, 0, 0, 0);
    REQUIRE(stable);

    std::atomic<bool> stop{ false };
    std::atomic<uint32> mismatches{ 0 };
    std::vector<std::thread> readers;
    for (uint32 i = 0; i < 4; ++i)
    {
        readers.emplace_back([&]
        {
            while (!stop.load())
                if (mgr.GetNavMeshQuery(MMAP_TEST_MAP, MMAP_TEST_MAP, 0, 0, 0) != stable)
                    ++mismatches;
        });
    }

    // a Map being created and destroyed (layers 1..8, as MapManager::Update can do while other Maps update)
    for (uint32 round = 0; round < 200; ++round)
    {
        for (uint32 layer = 1; layer <= 8; ++layer)
            REQUIRE(mgr.loadMapInstance(dir.Base(), MMAP_TEST_MAP, MMAP_TEST_MAP, 0, 0, layer));
        for (uint32 layer = 1; layer <= 8; ++layer)
            REQUIRE(mgr.unloadMapInstance(MMAP_TEST_MAP, MMAP_TEST_MAP, 0, 0, layer));
    }

    stop = true;
    for (std::thread& reader : readers)
        reader.join();

    REQUIRE(mismatches == 0);
    REQUIRE(mgr.unloadMapInstance(MMAP_TEST_MAP, MMAP_TEST_MAP, 0, 0, 0));
}

TEST_CASE("VMapManager2: staged tile load publishes the tile and unload removes the tree", "[collision][MP-075]")
{
    TempDir dir("vmap");
    WriteVMapFiles(dir.Base());

    VMAP::VMapManager2 mgr;
    mgr.InitializeThreadUnsafe({ { VMAP_TEST_MAP, { } } });

    REQUIRE(GetTree(mgr, VMAP_TEST_MAP) == nullptr);
    REQUIRE(mgr.loadMap(dir.Path.string().c_str(), VMAP_TEST_MAP, VMAP_TEST_TILE_X, VMAP_TEST_TILE_Y) == VMAP::LoadResult::Success);

    VMAP::StaticMapTree* tree = GetTree(mgr, VMAP_TEST_MAP);
    REQUIRE(tree);
    REQUIRE(tree->numLoadedTiles() == 1);

    VMAP::ModelInstance* models = nullptr;
    uint32 count = 0;
    tree->getModelInstances(models, count);
    REQUIRE(count == 1);
    REQUIRE(models[0].getWorldModel());

    // the tree's model is the cached one
    {
        std::shared_ptr<VMAP::WorldModel> cached = mgr.acquireModelInstance(dir.Base(), "testmodel");
        REQUIRE(cached.get() == models[0].getWorldModel());
    }

    mgr.unloadMap(VMAP_TEST_MAP, VMAP_TEST_TILE_X, VMAP_TEST_TILE_Y);
    REQUIRE(GetTree(mgr, VMAP_TEST_MAP) == nullptr);

    // the model cache entry was released with the tree: a new acquire loads the file again
    std::shared_ptr<VMAP::WorldModel> reloaded = mgr.acquireModelInstance(dir.Base(), "testmodel");
    REQUIRE(reloaded);
}

TEST_CASE("VMapManager2: collision readers run while the same map loads and unloads a tile", "[collision][MP-075]")
{
    TempDir dir("vmap");
    WriteVMapFiles(dir.Base());

    VMAP::VMapManager2 mgr;
    mgr.InitializeThreadUnsafe({ { VMAP_TEST_MAP, { } } });

    std::atomic<bool> stop{ false };
    std::atomic<uint64> queries{ 0 };
    std::atomic<uint32> blocked{ 0 };
    std::vector<std::thread> readers;
    for (uint32 i = 0; i < 4; ++i)
    {
        readers.emplace_back([&]
        {
            while (!stop.load())
            {
                // empty model: nothing is ever hit, but every call walks the tree and its ModelInstances
                if (!mgr.isInLineOfSight(VMAP_TEST_MAP, -5.0f, -5.0f, 0.0f, 5.0f, 5.0f, 0.0f, VMAP::ModelIgnoreFlags::Nothing))
                    ++blocked;
                mgr.getHeight(VMAP_TEST_MAP, 0.0f, 0.0f, 5.0f, 50.0f);
                VMAP::AreaAndLiquidData data;
                mgr.getAreaAndLiquidData(VMAP_TEST_MAP, 0.0f, 0.0f, 0.0f, { }, data);
                ++queries;
            }
        });
    }

    for (uint32 round = 0; round < 200; ++round)
    {
        REQUIRE(mgr.loadMap(dir.Path.string().c_str(), VMAP_TEST_MAP, VMAP_TEST_TILE_X, VMAP_TEST_TILE_Y) == VMAP::LoadResult::Success);
        mgr.unloadMap(VMAP_TEST_MAP, VMAP_TEST_TILE_X, VMAP_TEST_TILE_Y);
    }

    // whole-map unload path as well
    REQUIRE(mgr.loadMap(dir.Path.string().c_str(), VMAP_TEST_MAP, VMAP_TEST_TILE_X, VMAP_TEST_TILE_Y) == VMAP::LoadResult::Success);
    mgr.unloadMap(VMAP_TEST_MAP);

    // let the readers get going even if the writer finished first
    for (uint32 wait = 0; wait < 1000 && queries.load() < 1000; ++wait)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));

    stop = true;
    for (std::thread& reader : readers)
        reader.join();

    REQUIRE(queries > 0);
    REQUIRE(blocked == 0);
    REQUIRE(GetTree(mgr, VMAP_TEST_MAP) == nullptr);
}
