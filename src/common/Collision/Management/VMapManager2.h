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

#ifndef _VMAPMANAGER2_H
#define _VMAPMANAGER2_H

#include "Define.h"
#include "IVMapManager.h"
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

//===========================================================

/**
This is the main Class to manage loading and unloading of maps, line of sight, height calculation and so on.
For each map or map tile to load it reads a directory file that contains the ModelContainer files used by this map or map tile.
Each global map or instance has its own dynamic BSP-Tree.
The loaded ModelContainers are included in one of these BSP-Trees.
Additionally a table to match map ids and map names is used.
*/

//===========================================================

namespace G3D
{
    class Vector3;
}

namespace VMAP
{
    class ManagedModel;
    class StaticMapTree;
    class WorldModel;

    using InstanceTreeMap = std::unordered_map<uint32, StaticMapTree*>;
    using ModelFileMap = std::unordered_map<std::string, std::weak_ptr<ManagedModel>>;

    enum DisableTypes
    {
        VMAP_DISABLE_AREAFLAG       = 0x1,
        VMAP_DISABLE_HEIGHT         = 0x2,
        VMAP_DISABLE_LOS            = 0x4,
        VMAP_DISABLE_LIQUIDSTATUS   = 0x8
    };

    class TC_COMMON_API VMapManager2 : public IVMapManager
    {
        protected:
            // Tree to check collision
            ModelFileMap iLoadedModelFiles;
            InstanceTreeMap iInstanceMapTrees;
            std::unordered_map<uint32, uint32> iParentMapData;
            bool thread_safe_environment;
            // Mutex for iLoadedModelFiles
            std::mutex LoadedModelFilesLock;

            // Phase 3 redesign (ARGUSCORE_FIXES.md) - locks of one mapId's slot in iInstanceMapTrees.
            // MP-075: per map, not process-wide, and the tile/model file I/O is done outside Tree:
            //  - Load serializes every writer of the slot and of the StaticMapTree it points to
            //    (loadMap, both unloadMap). It is held across the file I/O; readers never take it.
            //  - Tree is taken shared by the LoS/height/area readers for the whole query (they
            //    dereference ModelInstance/WorldModel objects owned by the tree), and unique by a
            //    writer only to publish what it prepared while holding Load: a new tree, a tile's
            //    ModelInstances, or the removal of either. Models and trees dropped by a writer are
            //    destroyed after Tree is released, so no reader can still be inside them and the
            //    model cache lock (LoadedModelFilesLock) is never taken under Tree.
            // Lock order: InstanceMapTreesLock, Load, Tree, LoadedModelFilesLock (never under Tree).
            struct MapTreeLocks
            {
                std::mutex Load;
                std::shared_mutex Tree;
            };

            // Same key set as iInstanceMapTrees; entries are never erased, so a reference stays valid.
            mutable std::unordered_map<uint32, MapTreeLocks> iInstanceMapTreeLocks;

            // Guards the KEY SETS of iInstanceMapTrees/iInstanceMapTreeLocks, and only while
            // thread_safe_environment is true (keys inserted on demand by loadMap). After
            // InitializeThreadUnsafe the key sets are frozen and this lock is not taken at all.
            mutable std::shared_mutex InstanceMapTreesLock;

            // mapId's locks (taking the key-set lock into keysLock when needed), or nullptr with
            // nothing locked if mapId has no slot.
            MapTreeLocks* FindMapTreeLocks(uint32 mapId, std::shared_lock<std::shared_mutex>& keysLock) const;

            // Reader side: locks mapId's Tree lock shared into treeLock; false and nothing locked if
            // mapId has no slot.
            bool LockMapTreeShared(uint32 mapId, std::shared_lock<std::shared_mutex>& keysLock,
                std::shared_lock<std::shared_mutex>& treeLock) const;

            static uint32 GetLiquidFlagsDummy(uint32) { return 0; }
            static bool IsVMAPDisabledForDummy(uint32 /*entry*/, uint8 /*flags*/) { return false; }

            InstanceTreeMap::const_iterator GetMapTree(uint32 mapId) const;

        public:
            // public for debug
            G3D::Vector3 convertPositionToInternalRep(float x, float y, float z) const;
            static std::string getMapFileName(unsigned int mapId);

            VMapManager2();
            ~VMapManager2();

            void InitializeThreadUnsafe(std::unordered_map<uint32, std::vector<uint32>> const& mapData);

            LoadResult loadMap(char const* pBasePath, unsigned int mapId, int x, int y) override;

            void unloadMap(unsigned int mapId, int x, int y) override;

            void unloadMap(unsigned int mapId) override;

            bool isInLineOfSight(unsigned int mapId, float x1, float y1, float z1, float x2, float y2, float z2, ModelIgnoreFlags ignoreFlags) override ;
            /**
            fill the hit pos and return true, if an object was hit
            */
            bool getObjectHitPos(unsigned int mapId, float x1, float y1, float z1, float x2, float y2, float z2, float& rx, float& ry, float& rz, float modifyDist) override;
            float getHeight(unsigned int mapId, float x, float y, float z, float maxSearchDist) override;

            bool processCommand(char* /*command*/) override { return false; } // for debug and extensions

            bool getAreaAndLiquidData(uint32 mapId, float x, float y, float z, Optional<uint8> reqLiquidType, AreaAndLiquidData& data) const override;

            std::shared_ptr<WorldModel> acquireModelInstance(std::string const& basepath, std::string const& filename);
            void releaseModelInstance(std::string const& filename);

            // what's the use of this? o.O
            virtual std::string getDirFileName(unsigned int mapId, int /*x*/, int /*y*/) const override
            {
                return getMapFileName(mapId);
            }
            virtual LoadResult existsMap(char const* basePath, unsigned int mapId, int x, int y) override;

            void getInstanceMapTree(InstanceTreeMap &instanceMapTree);

            int32 getParentMapId(uint32 mapId) const;

            using GetLiquidFlagsFn = uint32(*)(uint32 liquidType);
            GetLiquidFlagsFn GetLiquidFlagsPtr;

            using IsVMAPDisabledForFn = bool(*)(uint32 entry, uint8 flags);
            IsVMAPDisabledForFn IsVMAPDisabledForPtr;
    };
}

#endif
