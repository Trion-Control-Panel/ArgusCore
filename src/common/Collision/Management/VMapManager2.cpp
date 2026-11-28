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

#include "VMapManager2.h"
#include "Errors.h"
#include "Log.h"
#include "MapTree.h"
#include "ModelInstance.h"
#include "VMapDefinitions.h"
#include "WorldModel.h"
#include <G3D/Vector3.h>
#include <mutex>
#include <shared_mutex>
#include <string>

using G3D::Vector3;

namespace VMAP
{
    class ManagedModel
    {
    public:
        explicit ManagedModel(VMapManager2& mgr, std::string const& name) : _mgr(mgr), _name(name) { }

        ~ManagedModel()
        {
            _mgr.releaseModelInstance(_name);
        }

        WorldModel Model;

    private:
        VMapManager2& _mgr;
        std::string const& _name;   // valid only while model is held in VMapManager2::iLoadedModelFiles
    };

    bool readChunk(FILE* rf, char* dest, const char* compare, uint32 len)
    {
        if (fread(dest, sizeof(char), len, rf) != len) return false;
        return memcmp(dest, compare, len) == 0;
    }

    VMapManager2::VMapManager2()
    {
        GetLiquidFlagsPtr = &GetLiquidFlagsDummy;
        IsVMAPDisabledForPtr = &IsVMAPDisabledForDummy;
        thread_safe_environment = true;
    }

    VMapManager2::~VMapManager2()
    {
        for (std::pair<uint32 const, StaticMapTree*>& iInstanceMapTree : iInstanceMapTrees)
            delete iInstanceMapTree.second;
    }

    InstanceTreeMap::const_iterator VMapManager2::GetMapTree(uint32 mapId) const
    {
        // return the iterator if found or end() if not found/nullptr
        auto itr = iInstanceMapTrees.find(mapId);
        if (itr != iInstanceMapTrees.cend() && !itr->second)
            itr = iInstanceMapTrees.cend();

        return itr;
    }

    VMapManager2::MapTreeLocks* VMapManager2::FindMapTreeLocks(uint32 mapId, std::shared_lock<std::shared_mutex>& keysLock) const
    {
        // keys can only be inserted concurrently before/without InitializeThreadUnsafe
        if (thread_safe_environment)
            keysLock = std::shared_lock<std::shared_mutex>(InstanceMapTreesLock);

        auto lockItr = iInstanceMapTreeLocks.find(mapId);
        if (lockItr == iInstanceMapTreeLocks.end())
        {
            if (keysLock.owns_lock())
                keysLock.unlock();

            return nullptr;
        }

        return &lockItr->second;
    }

    bool VMapManager2::LockMapTreeShared(uint32 mapId, std::shared_lock<std::shared_mutex>& keysLock,
        std::shared_lock<std::shared_mutex>& treeLock) const
    {
        MapTreeLocks* locks = FindMapTreeLocks(mapId, keysLock);
        if (!locks)
            return false;

        treeLock = std::shared_lock<std::shared_mutex>(locks->Tree);
        return true;
    }

    void VMapManager2::InitializeThreadUnsafe(std::unordered_map<uint32, std::vector<uint32>> const& mapData)
    {
        // the caller must pass the list of all mapIds that will be used in the VMapManager2 lifetime
        for (std::pair<uint32 const, std::vector<uint32>> const& mapId : mapData)
        {
            iInstanceMapTrees.insert(InstanceTreeMap::value_type(mapId.first, nullptr));
            iInstanceMapTreeLocks.try_emplace(mapId.first);
            for (uint32 childMapId : mapId.second)
                iParentMapData[childMapId] = mapId.first;
        }

        thread_safe_environment = false;
    }

    Vector3 VMapManager2::convertPositionToInternalRep(float x, float y, float z) const
    {
        Vector3 pos;
        const float mid = 0.5f * 64.0f * 533.33333333f;
        pos.x = mid - x;
        pos.y = mid - y;
        pos.z = z;

        return pos;
    }

    // move to MapTree too?
    std::string VMapManager2::getMapFileName(unsigned int mapId)
    {
        return Trinity::StringFormat("{:04}/{:04}.vmtree", mapId, mapId);
    }

    LoadResult VMapManager2::loadMap(char const* basePath, unsigned int mapId, int x, int y)
    {
        if (!isMapLoadingEnabled())
            return LoadResult::DisabledInConfig;

        // Phase 3 redesign (ARGUSCORE_FIXES.md) - see MapTreeLocks' own comment (.h).
        std::shared_lock<std::shared_mutex> keysLock;
        MapTreeLocks* locks = FindMapTreeLocks(mapId, keysLock);
        if (!locks)
        {
            if (!thread_safe_environment)
                ABORT_MSG("Invalid mapId %u tile [%u, %u] passed to VMapManager2 after startup in thread unsafe environment",
                    mapId, x, y);

            {
                std::unique_lock<std::shared_mutex> keysWriteLock(InstanceMapTreesLock);
                iInstanceMapTrees.insert(InstanceTreeMap::value_type(mapId, nullptr));
                iInstanceMapTreeLocks.try_emplace(mapId);
            }

            locks = FindMapTreeLocks(mapId, keysLock);
            ASSERT(locks);
        }

        // MP-075: every writer of this slot is excluded from here on; readers are not
        std::lock_guard<std::mutex> loadLock(locks->Load);

        auto instanceTree = iInstanceMapTrees.find(mapId);
        ASSERT(instanceTree != iInstanceMapTrees.end());

        // the slot is only written by holders of Load, so it can be read here without Tree
        StaticMapTree* tree = instanceTree->second;
        std::unique_ptr<StaticMapTree> newTree;
        if (!tree)
        {
            // built privately: no reader can reach it before it is published below
            newTree = std::make_unique<StaticMapTree>(mapId, basePath);
            LoadResult treeInitResult = newTree->InitMap(getMapFileName(mapId));
            if (treeInitResult != LoadResult::Success)
                return treeInitResult;
            tree = newTree.get();
        }

        // file reads and model acquisition, concurrent with readers of the published tree (Prepare
        // only reads tree state that writers, all excluded by Load, could change)
        TileLoadPlan plan;
        LoadResult result = tree->PrepareLoadMapTile(x, y, this, plan);

        {
            std::unique_lock<std::shared_mutex> treeLock(locks->Tree);
            if (newTree)
                instanceTree->second = newTree.release();

            tree->ApplyLoadMapTile(x, y, plan);
        }

        // plan (models already held by the tree) is destroyed here, after Tree is released
        return result;
    }

    void VMapManager2::unloadMap(unsigned int mapId, int x, int y)
    {
        // Phase 3 redesign (ARGUSCORE_FIXES.md) - see MapTreeLocks' own comment (.h).
        std::shared_lock<std::shared_mutex> keysLock;
        MapTreeLocks* locks = FindMapTreeLocks(mapId, keysLock);
        if (!locks)
            return;

        std::lock_guard<std::mutex> loadLock(locks->Load);

        auto instanceTree = iInstanceMapTrees.find(mapId);
        if (instanceTree == iInstanceMapTrees.end() || !instanceTree->second)
            return;

        StaticMapTree* tree = instanceTree->second;

        // MP-075: re-reads the tile file without Tree held
        TileUnloadPlan plan;
        tree->PrepareUnloadMapTile(x, y, this, plan);

        std::unique_ptr<StaticMapTree> deadTree;
        {
            std::unique_lock<std::shared_mutex> treeLock(locks->Tree);
            tree->ApplyUnloadMapTile(x, y, plan);
            if (tree->numLoadedTiles() == 0)
            {
                deadTree.reset(tree);
                instanceTree->second = nullptr;
            }
        }

        // after Tree is released: no reader can be inside these any more, and destroying them
        // (model cache release) never runs under Tree. deadTree is destroyed before plan.
    }

    void VMapManager2::unloadMap(unsigned int mapId)
    {
        // Phase 3 redesign (ARGUSCORE_FIXES.md) - see MapTreeLocks' own comment (.h).
        std::shared_lock<std::shared_mutex> keysLock;
        MapTreeLocks* locks = FindMapTreeLocks(mapId, keysLock);
        if (!locks)
            return;

        std::lock_guard<std::mutex> loadLock(locks->Load);

        auto instanceTree = iInstanceMapTrees.find(mapId);
        if (instanceTree == iInstanceMapTrees.end() || !instanceTree->second)
            return;

        // MP-075: unpublish under Tree, then unload privately. UnloadMap leaves no loaded tile, so
        // this is the same as the former "UnloadMap, then delete if numLoadedTiles() == 0".
        std::unique_ptr<StaticMapTree> deadTree;
        {
            std::unique_lock<std::shared_mutex> treeLock(locks->Tree);
            deadTree.reset(instanceTree->second);
            instanceTree->second = nullptr;
        }

        deadTree->UnloadMap();
    }

    bool VMapManager2::isInLineOfSight(unsigned int mapId, float x1, float y1, float z1, float x2, float y2, float z2, ModelIgnoreFlags ignoreFlags)
    {
        if (!isLineOfSightCalcEnabled() || IsVMAPDisabledForPtr(mapId, VMAP_DISABLE_LOS))
            return true;

        // Phase 3 redesign (ARGUSCORE_FIXES.md) - held across GetMapTree AND the subsequent
        // isInLineOfSight call on its result, not just the lookup - see MapTreeLocks' own
        // comment (.h).
        std::shared_lock<std::shared_mutex> keysLock, treeLock;
        auto instanceTree = LockMapTreeShared(mapId, keysLock, treeLock) ? GetMapTree(mapId) : iInstanceMapTrees.cend();
        if (instanceTree != iInstanceMapTrees.end())
        {
            Vector3 pos1 = convertPositionToInternalRep(x1, y1, z1);
            Vector3 pos2 = convertPositionToInternalRep(x2, y2, z2);
            if (pos1 != pos2)
                return instanceTree->second->isInLineOfSight(pos1, pos2, ignoreFlags);
        }

        return true;
    }

    /**
    get the hit position and return true if we hit something
    otherwise the result pos will be the dest pos
    */
    bool VMapManager2::getObjectHitPos(unsigned int mapId, float x1, float y1, float z1, float x2, float y2, float z2, float& rx, float &ry, float& rz, float modifyDist)
    {
        if (isLineOfSightCalcEnabled() && !IsVMAPDisabledForPtr(mapId, VMAP_DISABLE_LOS))
        {
            // Phase 3 redesign (ARGUSCORE_FIXES.md) - see MapTreeLocks' own comment (.h).
            std::shared_lock<std::shared_mutex> keysLock, treeLock;
            auto instanceTree = LockMapTreeShared(mapId, keysLock, treeLock) ? GetMapTree(mapId) : iInstanceMapTrees.cend();
            if (instanceTree != iInstanceMapTrees.end())
            {
                Vector3 pos1 = convertPositionToInternalRep(x1, y1, z1);
                Vector3 pos2 = convertPositionToInternalRep(x2, y2, z2);
                Vector3 resultPos;
                bool result = instanceTree->second->getObjectHitPos(pos1, pos2, resultPos, modifyDist);
                resultPos = convertPositionToInternalRep(resultPos.x, resultPos.y, resultPos.z);
                rx = resultPos.x;
                ry = resultPos.y;
                rz = resultPos.z;
                return result;
            }
        }

        rx = x2;
        ry = y2;
        rz = z2;

        return false;
    }

    /**
    get height or INVALID_HEIGHT if no height available
    */

    float VMapManager2::getHeight(unsigned int mapId, float x, float y, float z, float maxSearchDist)
    {
        if (isHeightCalcEnabled() && !IsVMAPDisabledForPtr(mapId, VMAP_DISABLE_HEIGHT))
        {
            // Phase 3 redesign (ARGUSCORE_FIXES.md) - see MapTreeLocks' own comment (.h).
            std::shared_lock<std::shared_mutex> keysLock, treeLock;
            auto instanceTree = LockMapTreeShared(mapId, keysLock, treeLock) ? GetMapTree(mapId) : iInstanceMapTrees.cend();
            if (instanceTree != iInstanceMapTrees.end())
            {
                Vector3 pos = convertPositionToInternalRep(x, y, z);
                float height = instanceTree->second->getHeight(pos, maxSearchDist);
                if (!(height < G3D::finf()))
                    return height = VMAP_INVALID_HEIGHT_VALUE; // No height

                return height;
            }
        }

        return VMAP_INVALID_HEIGHT_VALUE;
    }

    bool VMapManager2::getAreaAndLiquidData(unsigned int mapId, float x, float y, float z, Optional<uint8> reqLiquidType, AreaAndLiquidData& data) const
    {
        // Phase 3 redesign (ARGUSCORE_FIXES.md) - see MapTreeLocks' own comment (.h).
        std::shared_lock<std::shared_mutex> keysLock, treeLock;
        InstanceTreeMap::const_iterator instanceTree = LockMapTreeShared(mapId, keysLock, treeLock)
            ? GetMapTree(mapId) : iInstanceMapTrees.cend();
        if (instanceTree != iInstanceMapTrees.end())
        {
            LocationInfo info;
            Vector3 pos = convertPositionToInternalRep(x, y, z);
            if (instanceTree->second->GetLocationInfo(pos, info))
            {
                data.floorZ = info.ground_Z;
                if (!IsVMAPDisabledForPtr(mapId, VMAP_DISABLE_LIQUIDSTATUS))
                {
                    uint32 liquidType = info.hitModel->GetLiquidType(); // entry from LiquidType.dbc
                    float liquidLevel;
                    if (!reqLiquidType || (GetLiquidFlagsPtr(liquidType) & *reqLiquidType))
                        if (info.hitInstance->GetLiquidLevel(pos, info, liquidLevel))
                            data.liquidInfo.emplace(liquidType, liquidLevel);
                }

                if (!IsVMAPDisabledForPtr(mapId, VMAP_DISABLE_AREAFLAG))
                    data.areaInfo.emplace(info.hitModel->GetWmoID(), info.hitInstance->adtId, info.rootId, info.hitModel->GetMogpFlags(), info.hitInstance->ID);

                return true;
            }
        }

        return false;
    }

    std::shared_ptr<WorldModel> VMapManager2::acquireModelInstance(std::string const& basepath, std::string const& filename)
    {
        std::shared_ptr<ManagedModel> worldmodel; // this is intentionally declared before lock so that it is destroyed after it to prevent deadlocks in releaseModelInstance

        //! Critical section, thread safe access to iLoadedModelFiles
        std::lock_guard<std::mutex> lock(LoadedModelFilesLock);

        auto& [key, model] = *iLoadedModelFiles.try_emplace(filename).first;
        worldmodel = model.lock();
        if (worldmodel)
            return std::shared_ptr<WorldModel>(worldmodel, &worldmodel->Model);

        worldmodel = std::make_shared<ManagedModel>(*this, key);
        if (!worldmodel->Model.readFile(basepath + filename + ".vmo"))
        {
            TC_LOG_ERROR("misc", "VMapManager2: could not load '{}{}.vmo'", basepath, filename);
            return nullptr;
        }
        TC_LOG_DEBUG("maps", "VMapManager2: loading file '{}{}'", basepath, filename);

        model = worldmodel;

        return std::shared_ptr<WorldModel>(worldmodel, &worldmodel->Model);
    }

    void VMapManager2::releaseModelInstance(std::string const& filename)
    {
        //! Critical section, thread safe access to iLoadedModelFiles
        std::lock_guard<std::mutex> lock(LoadedModelFilesLock);

        TC_LOG_DEBUG("maps", "VMapManager2: unloading file '{}'", filename);

        auto itr = iLoadedModelFiles.find(filename);
        if (itr == iLoadedModelFiles.end())
        {
            TC_LOG_ERROR("misc", "VMapManager2: trying to unload non-loaded file '{}'", filename);
            return;
        }

        // MP-075: called from ~ManagedModel after its last reference is gone but before this lock
        // is taken, so acquireModelInstance may already have replaced the expired entry with a new
        // live model of the same file (more likely now that several maps load concurrently). That
        // entry is not ours to erase: erasing it would also free the key its ManagedModel::_name
        // still refers to. Its own destructor erases it later.
        if (itr->second.expired())
            iLoadedModelFiles.erase(itr);
    }

    LoadResult VMapManager2::existsMap(char const* basePath, unsigned int mapId, int x, int y)
    {
        return StaticMapTree::CanLoadMap(std::string(basePath), mapId, x, y, this);
    }

    void VMapManager2::getInstanceMapTree(InstanceTreeMap &instanceMapTree)
    {
        // debug/tools only: each slot is read under its own tree lock (see iInstanceMapTreeLocks, .h)
        instanceMapTree.clear();
        std::shared_lock<std::shared_mutex> keysLock(InstanceMapTreesLock);
        for (std::pair<uint32 const, MapTreeLocks>& treeLockEntry : iInstanceMapTreeLocks)
        {
            std::shared_lock<std::shared_mutex> treeLock(treeLockEntry.second.Tree);
            auto instanceTree = iInstanceMapTrees.find(treeLockEntry.first);
            if (instanceTree != iInstanceMapTrees.end())
                instanceMapTree.insert(*instanceTree);
        }
    }

    int32 VMapManager2::getParentMapId(uint32 mapId) const
    {
        auto itr = iParentMapData.find(mapId);
        if (itr != iParentMapData.end())
            return int32(itr->second);

        return -1;
    }

} // namespace VMAP
