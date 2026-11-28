/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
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

#ifndef _MAPTREE_H
#define _MAPTREE_H

#include "Define.h"
#include "BoundingIntervalHierarchy.h"
#include "ModelInstance.h"
#include <memory>
#include <unordered_map>
#include <vector>

namespace VMAP
{
    class GroupModel;
    class VMapManager2;
    class WorldModel;
    enum class LoadResult : uint8;
    enum class ModelIgnoreFlags : uint32;

    struct GroupLocationInfo
    {
        const GroupModel* hitModel = nullptr;
        int32 rootId = -1;
    };

    struct TC_COMMON_API LocationInfo
    {
        LocationInfo(): rootId(-1), hitInstance(nullptr), hitModel(nullptr), ground_Z(-G3D::finf()) { }
        int32 rootId;
        ModelInstance const* hitInstance;
        GroupModel const* hitModel;
        float ground_Z;
    };

    // MP-075: a tile load or unload is split into a Prepare step (reads the tile files and acquires
    // models, touching nothing a collision reader can see) and an Apply step (mutates the tree, run
    // by VMapManager2 under the map's exclusive tree lock). Models an Apply drops are handed back
    // in the plan so the caller destroys them after releasing that lock.
    struct TileLoadPlan
    {
        struct Spawn
        {
            uint32 ReferencedVal;
            ModelSpawn Data;
            std::shared_ptr<WorldModel> Model;
        };

        bool Applies = false;       // false: tree not initialized, Apply changes nothing
        bool TileFileFound = false; // value stored in iLoadedTiles
        std::vector<Spawn> Spawns;  // in file order
    };

    struct TileUnloadPlan
    {
        struct Node
        {
            uint32 ReferencedNode;
            ModelSpawn Data;
        };

        bool Applies = false;       // false: tile not loaded, Apply changes nothing
        std::vector<Node> Nodes;    // in file order
        std::vector<std::shared_ptr<WorldModel>> ReleasedModels; // filled by Apply
    };

    class TC_COMMON_API StaticMapTree
    {
        using loadedTileMap = std::unordered_map<uint32, bool>;
        private:
            uint32 iMapID;
            BIH iTree;
            std::vector<ModelInstance> iTreeValues; // the tree entries

            // Store all the map tile idents that are loaded for that map
            // some maps are not splitted into tiles and we have to make sure, not removing the map before all tiles are removed
            // empty tiles have no tile file, hence map with bool instead of just a set (consistency check)
            loadedTileMap iLoadedTiles;
            std::string iBasePath;

        private:
            bool getIntersectionTime(const G3D::Ray& pRay, float &pMaxDist, bool pStopAtFirstHit, ModelIgnoreFlags ignoreFlags) const;
            //bool containsLoadedMapTile(unsigned int pTileIdent) const { return(iLoadedMapTiles.containsKey(pTileIdent)); }
        public:
            static uint32 packTileID(uint32 tileX, uint32 tileY) { return tileX<<16 | tileY; }
            static void unpackTileID(uint32 ID, uint32 &tileX, uint32 &tileY) { tileX = ID >> 16; tileY = ID & 0xFF; }
            static LoadResult CanLoadMap(const std::string &basePath, uint32 mapID, uint32 tileX, uint32 tileY, VMapManager2* vm);

            StaticMapTree(uint32 mapID, const std::string &basePath);
            ~StaticMapTree();

            bool isInLineOfSight(const G3D::Vector3& pos1, const G3D::Vector3& pos2, ModelIgnoreFlags ignoreFlags) const;
            bool getObjectHitPos(const G3D::Vector3& pos1, const G3D::Vector3& pos2, G3D::Vector3& pResultHitPos, float pModifyDist) const;
            float getHeight(const G3D::Vector3& pPos, float maxSearchDist) const;
            bool GetLocationInfo(const G3D::Vector3 &pos, LocationInfo &info) const;

            LoadResult InitMap(std::string const& fname);
            void UnloadMap();
            LoadResult LoadMapTile(uint32 tileX, uint32 tileY, VMapManager2* vm);
            void UnloadMapTile(uint32 tileX, uint32 tileY, VMapManager2* vm);
            // MP-075: LoadMapTile/UnloadMapTile are Prepare + Apply. Prepare is const and may run
            // concurrently with readers; Prepare/Apply of one tree must be serialized with every other
            // writer of that tree (VMapManager2: per-map load mutex) and Apply must exclude readers.
            LoadResult PrepareLoadMapTile(uint32 tileX, uint32 tileY, VMapManager2* vm, TileLoadPlan& plan) const;
            void ApplyLoadMapTile(uint32 tileX, uint32 tileY, TileLoadPlan& plan);
            void PrepareUnloadMapTile(uint32 tileX, uint32 tileY, VMapManager2* vm, TileUnloadPlan& plan) const;
            void ApplyUnloadMapTile(uint32 tileX, uint32 tileY, TileUnloadPlan& plan);
            uint32 numLoadedTiles() const { return uint32(iLoadedTiles.size()); }
            void getModelInstances(ModelInstance* &models, uint32 &count);

        private:
            StaticMapTree(StaticMapTree const& right) = delete;
            StaticMapTree& operator=(StaticMapTree const& right) = delete;
    };

    struct TC_COMMON_API AreaInfo
    {
        AreaInfo(): result(false), ground_Z(-G3D::finf()), flags(0), adtId(0),
            rootId(0), groupId(0) { }
        bool result;
        float ground_Z;
        uint32 flags;
        int32 adtId;
        int32 rootId;
        int32 groupId;
    };
}                                                           // VMAP

#endif // _MAPTREE_H
