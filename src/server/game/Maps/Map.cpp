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

#include "Map.h"
#include "LayerManager.h"
#include "Player.h"
#include "BattlegroundMgr.h"
#include "BattlegroundScript.h"
#include "CellImpl.h"
#include "ChallengeMode.h"
#include "Conversation.h"
#include "CreatureGroups.h"
#include "ZoneScript.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "DynamicTree.h"
#include "GameObjectModel.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridStates.h"
#include "Group.h"
#include "InstanceLockMgr.h"
#include "InstancePackets.h"
#include "InstanceScenario.h"
#include "InstanceScript.h"
#include "Log.h"
#include "MapManager.h"
#include "MapPartitioning.h"
#include "MapUtils.h"
#include "Metric.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectGridLoader.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "PhasingHandler.h"
#include "PoolMgr.h"
#include "ScriptMgr.h"
#include "SpellAuras.h"
#include "TerrainMgr.h"
#include "Transport.h"
#include "VMapFactory.h"
#include "VMapManager2.h"
#include "Vehicle.h"
#include "Vignette.h"
#include "VignettePackets.h"
#include "Weather.h"
#include "WeatherMgr.h"
#include "World.h"
#include "WorldSession.h"
#include "WorldStateMgr.h"
#include "WorldStatePackets.h"
#include <boost/heap/fibonacci_heap.hpp>
#include <algorithm>
#include <chrono>
#include <limits>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <sstream>
#include <type_traits>

#define DEFAULT_GRID_EXPIRY     300
#define MAX_GRID_LOAD_TIME      50
#define MAX_CREATURE_ATTACK_RADIUS  (45.0f * sWorld->getRate(RATE_CREATURE_AGGRO))

GridState* si_GridStates[MAX_GRID_STATE];

ZoneDynamicInfo::ZoneDynamicInfo() : MusicId(0), DefaultWeather(nullptr), WeatherId(WEATHER_STATE_FINE),
    Intensity(0.0f) { }

RespawnInfo::~RespawnInfo() = default;

struct RespawnInfoWithHandle;
struct RespawnListContainer : boost::heap::fibonacci_heap<RespawnInfoWithHandle*, boost::heap::compare<CompareRespawnInfo>>
{
};

struct RespawnInfoWithHandle : RespawnInfo
{
    explicit RespawnInfoWithHandle(RespawnInfo const& other) : RespawnInfo(other) { }

    RespawnListContainer::handle_type handle;
};

// Phase 3 redesign (ARGUSCORE_FIXES.md) - out-of-line definition for the static thread_local
// declared in Map.h; see that member's own comment.
thread_local Optional<Map::FanOutContext> Map::t_currentFanOutContext;

Map::~Map()
{
    // Delete all waiting spawns, else there will be a memory leak
    // This doesn't delete from database.
    UnloadAllRespawnInfos();

    while (!i_worldObjects.empty())
    {
        WorldObject* obj = *i_worldObjects.begin();
        ASSERT(obj->IsStoredInWorldObjectGridContainer());
        //ASSERT(obj->GetTypeId() == TYPEID_CORPSE);
        obj->RemoveFromWorld();
        obj->ResetMap();
    }

    if (!m_scriptSchedule.empty())
        sMapMgr->DecreaseScheduledScriptCount(m_scriptSchedule.size());

    m_terrain->UnloadMMapInstance(GetId(), GetInstanceId(), GetShardCount(), GetWorldLayer());
}

void Map::LoadAllCells()
{
    for (uint32 cellX = 0; cellX < TOTAL_NUMBER_OF_CELLS_PER_MAP; cellX++)
        for (uint32 cellY = 0; cellY < TOTAL_NUMBER_OF_CELLS_PER_MAP; cellY++)
            LoadGrid((cellX + 0.5f - CENTER_GRID_CELL_ID) * SIZE_OF_GRID_CELL, (cellY + 0.5f - CENTER_GRID_CELL_ID) * SIZE_OF_GRID_CELL);
}

namespace
{
    // MP-076: cells beyond an anchor's visited cells that its component owns (rounded out to whole grids). Cell::Visit
    // clamps every search to SIZE_OF_GRIDS = MAX_NUMBER_OF_CELLS cells, so a search from an object updated in a visited
    // cell stays inside; one more cell is slack for an object that moved during its own update.
    constexpr uint32 FANOUT_REACH_CELLS = MAX_NUMBER_OF_CELLS + 1;
    // Unowned grids kept between two components' owned grids. 3 grids = 24 cells >= 2 * (FANOUT_REACH_CELLS + 1): a
    // second search hop from either side (plus one cell of rounding) reaches only unowned grids, and the two sides'
    // second hops never reach the same cell, so an unguarded write to an object found that way has a single writer.
    constexpr uint32 FANOUT_GAP_GRIDS = 3;
}

// Cell a grid object is registered in (changed only by the serial move lists), or null for types without one
// (players, corpses) and objects not in a grid.
Cell const* Map::FanOutRegisteredCell(WorldObject const* object)
{
    switch (object->GetTypeId())
    {
        case TYPEID_UNIT:
            if (Creature const* creature = object->ToCreature(); creature->IsInGrid())
                return &creature->GetCurrentCell();
            break;
        case TYPEID_GAMEOBJECT:
            if (GameObject const* go = object->ToGameObject(); go->IsInGrid())
                return &go->GetCurrentCell();
            break;
        case TYPEID_DYNAMICOBJECT:
            if (DynamicObject const* dynObj = static_cast<DynamicObject const*>(object); dynObj->IsInGrid())
                return &dynObj->GetCurrentCell();
            break;
        case TYPEID_AREATRIGGER:
            if (AreaTrigger const* at = object->ToAreaTrigger(); at->IsInGrid())
                return &at->GetCurrentCell();
            break;
        default:
            break;
    }
    return nullptr;
}

void Map::InitStateMachine()
{
    si_GridStates[GRID_STATE_INVALID] = new InvalidState();
    si_GridStates[GRID_STATE_ACTIVE] = new ActiveState();
    si_GridStates[GRID_STATE_IDLE] = new IdleState();
    si_GridStates[GRID_STATE_REMOVAL] = new RemovalState();
}

void Map::DeleteStateMachine()
{
    delete si_GridStates[GRID_STATE_INVALID];
    delete si_GridStates[GRID_STATE_ACTIVE];
    delete si_GridStates[GRID_STATE_IDLE];
    delete si_GridStates[GRID_STATE_REMOVAL];
}

Map::Map(uint32 id, time_t expiry, uint32 InstanceId, Difficulty SpawnMode, uint32 layerId) :
_creatureToMoveLock(false), _gameObjectsToMoveLock(false), _dynamicObjectsToMoveLock(false), _areaTriggersToMoveLock(false),
i_mapEntry(sMapStore.LookupEntry(id)), i_spawnMode(SpawnMode), i_InstanceId(InstanceId), m_worldLayer(layerId),
m_unloadTimer(0), m_VisibleDistance(DEFAULT_VISIBILITY_DISTANCE), m_mapRefIter(m_mapRefManager.end()),
m_VisibilityNotifyPeriod(DEFAULT_VISIBILITY_NOTIFY_PERIOD),
m_activeNonPlayersIter(m_activeNonPlayers.end()), _transportsUpdateIter(_transports.end()),
i_gridExpiry(expiry), m_terrain(sTerrainMgr.LoadTerrain(id)), m_forceEnabledNavMeshFilterFlags(0), m_forceDisabledNavMeshFilterFlags(0),
i_scriptLock(false), _respawnCheckTimer(0), _vignetteUpdateTimer(5200, 5200)
{
    // Respawn/by-spawnId/objects-store shard count (Map Partitioning design - see
    // ARGUSCORE_FIXES.md): 1 shard for an unpartitioned map (the common case, byte-for-byte
    // equivalent to the single flat containers this replaces), or the opted-in mapId's
    // configured partition count otherwise. Computed once here at construction, per Decision 2
    // (static layout, never re-drawn at runtime) - _cachedPartitionLayout takes its own
    // independent copy right here, and every later partition-index lookup for this Map's
    // lifetime reads that copy, never sMapPartitionMgr again - see _cachedPartitionLayout's own
    // comment for why a live re-query would be unsafe (a later config reload can both dangle a
    // raw layout pointer and desync already-sized shard vectors from a changed partition count).
    uint32 shardCount = 1;
    if (MapPartitionLayout const* layout = sMapPartitionMgr->GetLayout(id))
    {
        // MP-049: only an open-world map may be sharded; an instance, battleground, arena, scenario or garrison
        // sharing an opted-in id stays unpartitioned.
        if (i_mapEntry && i_mapEntry->IsWorldMap() && !i_mapEntry->IsGarrison())
        {
            _cachedPartitionLayout.emplace(*layout);
            shardCount = std::max<uint32>(1, layout->GetPartitionCount());
        }
        else
            TC_LOG_ERROR("maps", "Map.Partitioning.MapIds lists map {} which is not an open-world map - partitioning ignored for it.", id);
    }

    // Phase 6 (ARGUSCORE_FIXES.md) - cached alongside _cachedPartitionLayout above, for the same
    // "frozen at construction" reasoning, not just when this Map is actually partitioned - see
    // _cachedHaloWidth's own comment (Map.h).
    _cachedHaloWidth = sMapPartitionMgr->GetHaloWidth();

    // Phase 3 redesign (ARGUSCORE_FIXES.md) - see _cachedMinPopulationForFanout's own comment (Map.h).
    _cachedMinPopulationForFanout = sMapPartitionMgr->GetMinPopulationForFanout();

    _respawnTimes.reserve(shardCount);
    for (uint32 i = 0; i < shardCount; ++i)
        _respawnTimes.push_back(std::make_unique<RespawnListContainer>());
    _creatureRespawnTimesBySpawnId.resize(shardCount);
    _gameObjectRespawnTimesBySpawnId.resize(shardCount);
    _creatureBySpawnIdStore.resize(shardCount);
    _gameobjectBySpawnIdStore.resize(shardCount);
    _areaTriggerBySpawnIdStore.resize(shardCount);
    _objectsStore.resize(shardCount); // Phase 2 - see ARGUSCORE_FIXES.md

    // Phase 3 (ARGUSCORE_FIXES.md) - shardCount interior slots plus one trailing sentinel slot
    // (index shardCount itself) for the serial boundary pass - see _markedCellsByShard's own
    // comment (Map.h).
    _markedCellsByShard.resize(shardCount > 1 ? shardCount + 1 : 1); // MP-082: no boundary slot on a single-shard map
    _markedCellsDirty.assign(_markedCellsByShard.size(), 0);
    _tickSpilledAnchors.resize(shardCount); // MP-057
    if (shardCount > 1)
        _fanOutSlotDone = std::make_unique<std::atomic<bool>[]>(shardCount);

    // Phase 3 redesign, Stage 2 (ARGUSCORE_FIXES.md) - sized to shardCount (not shardCount+1 -
    // these buffers are only ever pushed to from an interior fan-out task, which always passes
    // its own real shard index; the boundary pass and DelayedUpdate write their containers
    // directly, with no fan-out context set, so no sentinel slot is needed here).
    _updateObjectsBuffer.Init(shardCount);
    _creaturesToMoveBuffer.Init(shardCount);
    _gameObjectsToMoveBuffer.Init(shardCount);
    _dynamicObjectsToMoveBuffer.Init(shardCount);
    _areaTriggersToMoveBuffer.Init(shardCount);
    _objectsToSwitchBuffer.Init(shardCount);
    _worldObjectsBuffer.Init(shardCount);
    _objectsToRemoveBuffer.Init(shardCount);

    for (uint32 x = 0; x < MAX_NUMBER_OF_GRIDS; ++x)
    {
        for (uint32 y = 0; y < MAX_NUMBER_OF_GRIDS; ++y)
        {
            //z code
            setNGrid(nullptr, x, y);
        }
    }

    _zonePlayerCountMap.clear();

    //lets initialize visibility distance for map
    Map::InitVisibilityDistance();

    _weatherUpdateTimer.SetInterval(time_t(1 * IN_MILLISECONDS));

    GetGuidSequenceGenerator(HighGuid::Transport).Set(sObjectMgr->GetGenerator<HighGuid::Transport>().GetNextAfterMaxUsed());

    _poolData = sPoolMgr->InitPoolsForMap(this);

    sTransportMgr->CreateTransportsForMap(this);

    m_terrain->LoadMMapInstance(GetId(), GetInstanceId(), GetShardCount(), GetWorldLayer());

    _worldStateValues = sWorldStateMgr->GetInitialWorldStatesForMap(this);
}

void Map::InitVisibilityDistance()
{
    //init visibility for continents
    m_VisibleDistance = sWorld->getFloatConfig(CONFIG_MAX_VISIBILITY_DISTANCE_CONTINENT);
    m_VisibilityNotifyPeriod = sWorld->getIntConfig(CONFIG_VISIBILITY_NOTIFY_PERIOD_CONTINENT);
}

// Template specialization of utility methods
template<class T>
void Map::AddToGrid(T* obj, Cell const& cell)
{
    NGridType* grid = getNGrid(cell.GridX(), cell.GridY());
    if constexpr (WorldTypeMapContainer::TypeExists<T> && GridTypeMapContainer::TypeExists<T>)
    {
        NGridType::GridType& cellType = grid->GetGridType(cell.CellX(), cell.CellY());
        if (obj->IsStoredInWorldObjectGridContainer())
            cellType.AddWorldObject<T>(obj);
        else
            cellType.AddGridObject<T>(obj);
    }
    else if constexpr (WorldTypeMapContainer::TypeExists<T>)
        grid->GetGridType(cell.CellX(), cell.CellY()).AddWorldObject<T>(obj);
    else if constexpr (GridTypeMapContainer::TypeExists<T>)
        grid->GetGridType(cell.CellX(), cell.CellY()).AddGridObject<T>(obj);

    if constexpr (std::is_base_of_v<MapObject, T>)
        obj->SetCurrentCell(cell);
}

template<>
void Map::AddToGrid(Corpse* obj, Cell const& cell)
{
    NGridType* grid = getNGrid(cell.GridX(), cell.GridY());
    // Corpses are a special object type - they can be added to grid via a call to AddToMap
    // or loaded through ObjectGridLoader.
    // Both corpses loaded from database and these freshly generated by Player::CreateCoprse are added to _corpsesByCell
    // ObjectGridLoader loads all corpses from _corpsesByCell even if they were already added to grid before it was loaded
    // so we need to explicitly check it here (Map::AddToGrid is only called from Player::BuildPlayerRepop, not from ObjectGridLoader)
    // to avoid failing an assertion in GridObject::AddToGrid
    if (grid->isGridObjectDataLoaded())
    {
        NGridType::GridType& cellType = grid->GetGridType(cell.CellX(), cell.CellY());
        if (obj->IsStoredInWorldObjectGridContainer())
            cellType.AddWorldObject(obj);
        else
            cellType.AddGridObject(obj);
    }
}

template<class T>
void Map::SwitchGridContainers(T* /*obj*/, bool /*on*/) { }

template<>
void Map::SwitchGridContainers(Creature* obj, bool on)
{
    ASSERT(!obj->IsAlwaysStoredInWorldObjectGridContainer());
    CellCoord p = Trinity::ComputeCellCoord(obj->GetPositionX(), obj->GetPositionY());
    if (!p.IsCoordValid())
    {
        TC_LOG_ERROR("maps", "Map::SwitchGridContainers: Object {} has invalid coordinates X:{} Y:{} grid cell [{}:{}]", obj->GetGUID().ToString(), obj->GetPositionX(), obj->GetPositionY(), p.x_coord, p.y_coord);
        return;
    }

    Cell cell(p);
    if (!IsGridLoaded(GridCoord(cell.data.Part.grid_x, cell.data.Part.grid_y)))
        return;

    if (sLog->ShouldLog("maps", LOG_LEVEL_DEBUG))
    {
        // Extract bitfield values
        uint32 const grid_x = cell.data.Part.grid_x;
        uint32 const grid_y = cell.data.Part.grid_y;

        TC_LOG_DEBUG("maps", "Switch object {} from grid[{}, {}] {}", obj->GetGUID().ToString(), grid_x, grid_y, on);
    }

    NGridType *ngrid = getNGrid(cell.GridX(), cell.GridY());
    ASSERT(ngrid != nullptr);

    GridType &grid = ngrid->GetGridType(cell.CellX(), cell.CellY());

    obj->RemoveFromGrid(); //This step is not really necessary but we want to do ASSERT in remove/add

    if (on)
    {
        grid.AddWorldObject(obj);
        AddWorldObject(obj);
    }
    else
    {
        grid.AddGridObject(obj);
        RemoveWorldObject(obj);
    }

    obj->m_isTempWorldObject = on;
}

template<class T>
void Map::DeleteFromWorld(T* obj)
{
    // Note: In case resurrectable corpse and pet its removed from global lists in own destructor
    delete obj;
}

template<>
void Map::DeleteFromWorld(Player* player)
{
    ObjectAccessor::RemoveObject(player);
    RemoveUpdateObject(player); /// @todo I do not know why we need this, it should be removed in ~Object anyway
    delete player;
}

//Create NGrid so the object can be added to it
//But object data is not loaded here
void Map::EnsureGridCreated(GridCoord const& p)
{
    if (!getNGrid(p.x_coord, p.y_coord))
    {
        TC_LOG_DEBUG("maps", "Creating grid[{}, {}] for map {} instance {}", p.x_coord, p.y_coord, GetId(), i_InstanceId);

        NGridType* ngrid = new NGridType(p.x_coord * MAX_NUMBER_OF_GRIDS + p.y_coord, p.x_coord, p.y_coord, i_gridExpiry, sWorld->getBoolConfig(CONFIG_GRID_UNLOAD));
        setNGrid(ngrid, p.x_coord, p.y_coord);

        // build a linkage between this map and NGridType
        buildNGridLinkage(ngrid);

        ngrid->SetGridState(GRID_STATE_IDLE);

        //z coord
        int gx = (MAX_NUMBER_OF_GRIDS - 1) - p.x_coord;
        int gy = (MAX_NUMBER_OF_GRIDS - 1) - p.y_coord;

        m_terrain->LoadMapAndVMap(gx, gy);
    }
}

//Load NGrid and make it active
void Map::EnsureGridLoadedForActiveObject(Cell const& cell, WorldObject const* object)
{
    EnsureGridLoaded(cell);
    NGridType *grid = getNGrid(cell.GridX(), cell.GridY());
    ASSERT(grid != nullptr);

    if (object->IsPlayer())
        GetMultiPersonalPhaseTracker().LoadGrid(object->GetPhaseShift(), *grid, this, cell);

    // refresh grid state & timer
    if (grid->GetGridState() != GRID_STATE_ACTIVE)
    {
        TC_LOG_DEBUG("maps", "Active object {} triggers loading of grid [{}, {}] on map {}", object->GetGUID().ToString(), cell.GridX(), cell.GridY(), GetId());
        ResetGridExpiry(*grid, 0.1f);
        grid->SetGridState(GRID_STATE_ACTIVE);
    }
}

//Create NGrid and load the object data in it
bool Map::EnsureGridLoaded(Cell const& cell)
{
    EnsureGridCreated(GridCoord(cell.GridX(), cell.GridY()));
    NGridType *grid = getNGrid(cell.GridX(), cell.GridY());

    ASSERT(grid != nullptr);
    if (!isGridObjectDataLoaded(cell.GridX(), cell.GridY()))
    {
        TC_LOG_DEBUG("maps", "Loading grid[{}, {}] for map {} instance {}", cell.GridX(), cell.GridY(), GetId(), i_InstanceId);

        setGridObjectDataLoaded(true, cell.GridX(), cell.GridY());

        LoadGridObjects(grid, cell);

        Balance();
        return true;
    }

    return false;
}

void Map::LoadGridObjects(NGridType* grid, Cell const& cell)
{
    ObjectGridLoader loader(*grid, this, cell);
    loader.LoadN();
}

void Map::GridMarkNoUnload(uint32 x, uint32 y)
{
    // First make sure this grid is loaded
    float gX = ((float(x) - 0.5f - CENTER_GRID_ID) * SIZE_OF_GRIDS) + (CENTER_GRID_OFFSET * 2);
    float gY = ((float(y) - 0.5f - CENTER_GRID_ID) * SIZE_OF_GRIDS) + (CENTER_GRID_OFFSET * 2);
    Cell cell = Cell(gX, gY);
    EnsureGridLoaded(cell);

    // Mark as don't unload
    NGridType* grid = getNGrid(x, y);
    grid->setUnloadExplicitLock(true);
}

void Map::GridUnmarkNoUnload(uint32 x, uint32 y)
{
    // If grid is loaded, clear unload lock
    if (IsGridLoaded(GridCoord(x, y)))
    {
        NGridType* grid = getNGrid(x, y);
        grid->setUnloadExplicitLock(false);
    }
}

void Map::LoadGrid(float x, float y)
{
    EnsureGridLoaded(Cell(x, y));
}

void Map::LoadGridForActiveObject(float x, float y, WorldObject const* object)
{
    EnsureGridLoadedForActiveObject(Cell(x, y), object);
}

bool Map::AddPlayerToMap(Player* player, bool initPlayer /*= true*/)
{
    CellCoord cellCoord = Trinity::ComputeCellCoord(player->GetPositionX(), player->GetPositionY());
    if (!cellCoord.IsCoordValid())
    {
        TC_LOG_ERROR("maps", "Map::Add: Player {} has invalid coordinates X:{} Y:{} grid cell [{}:{}]", player->GetGUID().ToString(), player->GetPositionX(), player->GetPositionY(), cellCoord.x_coord, cellCoord.y_coord);
        return false;
    }

    Cell cell(cellCoord);
    EnsureGridLoadedForActiveObject(cell, player);
    AddToGrid(player, cell);

    // Check if we are adding to correct map
    ASSERT (player->GetMap() == this);
    player->SetMap(this);
    player->AddToWorld();

    if (initPlayer)
        SendInitSelf(player);

    SendInitTransports(player);

    // Layer migrations are seamless (initPlayer=false) but share spawn IDs across
    // layers, so the client would otherwise skip CREATE for "already known" GUIDs
    // that actually belong to a different layer instance.  Force a full reset here.
    if (initPlayer || player->GetTeleportOptions() & TELE_TO_LAYER_MIGRATION)
        player->m_clientGUIDs.clear();

    player->UpdateObjectVisibility(false);
    PhasingHandler::SendToPlayer(player);

    if (Instanceable())
        player->RemoveAurasWithInterruptFlags(SpellAuraInterruptFlags2::EnteringInstance);

    if (player->IsAlive())
        ConvertCorpseToBones(player->GetGUID());

    sLayerMgr->OnPlayerEnter(GetId(), m_worldLayer);
    sScriptMgr->OnPlayerEnterMap(this, player);
    return true;
}

void Map::UpdatePersonalPhasesForPlayer(Player const* player)
{
    Cell cell(player->GetPositionX(), player->GetPositionY());
    GetMultiPersonalPhaseTracker().OnOwnerPhaseChanged(player, getNGrid(cell.GridX(), cell.GridY()), this, cell);
}

int32 Map::GetWorldStateValue(int32 worldStateId) const
{
    // Phase 3 redesign, Stage 4 (ARGUSCORE_FIXES.md) - see _worldStateValuesLock's own comment.
    auto lock = LockIfPartitioned<std::shared_lock<std::shared_mutex>>(_worldStateValuesLock);
    if (int32 const* value = Trinity::Containers::MapGetValuePtr(_worldStateValues, worldStateId))
        return *value;

    return 0;
}

void Map::SetWorldStateValue(int32 worldStateId, int32 value, bool hidden)
{
    // Phase 3 redesign, Stage 4 fix (ARGUSCORE_FIXES.md, review finding) - _worldStateBroadcastLock
    // serializes this whole function (RMW + script callback + broadcast) map-wide, closing a real
    // ordering race the original split-scope version had: releasing _worldStateValuesLock before
    // the broadcast let two threads' writes and broadcasts interleave out of order (e.g. thread A
    // writes 1 then thread B writes 2, but B's broadcast reaches players before A's, leaving
    // clients showing 1 - the stale value - after the server's authoritative value is 2).
    // recursive_mutex, not plain mutex: sScriptMgr->OnWorldStateValueChange below is arbitrary
    // script code that can legitimately call SetWorldStateValue again (for the same or a
    // different world state) on this same thread. _worldStateValuesLock itself stays a separate
    // shared_mutex so GetWorldStateValue/GetWorldStateValues keep concurrent shared-read access;
    // only the write side is additionally serialized by this lock.
    auto broadcastLock = LockIfPartitioned<std::unique_lock<std::recursive_mutex>>(_worldStateBroadcastLock);

    int32 oldValue;
    bool changed;
    {
        auto lock = LockIfPartitioned<std::unique_lock<std::shared_mutex>>(_worldStateValuesLock);
        auto [itr, inserted] = _worldStateValues.try_emplace(worldStateId, 0);
        oldValue = itr->second;
        changed = !(oldValue == value && !inserted);
        if (changed)
            itr->second = value;
    }
    if (!changed)
        return;

    WorldStateTemplate const* worldStateTemplate = sWorldStateMgr->GetWorldStateTemplate(worldStateId);
    if (worldStateTemplate)
        sScriptMgr->OnWorldStateValueChange(worldStateTemplate, oldValue, value, this);

    // Broadcast update to all players on the map
    WorldPackets::WorldState::UpdateWorldState updateWorldState;
    updateWorldState.VariableID = worldStateId;
    updateWorldState.Value = value;
    updateWorldState.Hidden = hidden;
    updateWorldState.Write();

    for (MapReference const& mapReference : m_mapRefManager)
    {
        if (worldStateTemplate && !worldStateTemplate->AreaIds.empty())
        {
            bool isInAllowedArea = std::any_of(worldStateTemplate->AreaIds.begin(), worldStateTemplate->AreaIds.end(),
                [playerAreaId = mapReference.GetSource()->GetAreaId()](uint32 requiredAreaId) { return DB2Manager::IsInArea(playerAreaId, requiredAreaId); });
            if (!isInAllowedArea)
                continue;
        }

        mapReference.GetSource()->SendDirectMessage(updateWorldState.GetRawPacket());
    }
}

void Map::AddInfiniteAOIVignette(Vignettes::VignetteData* vignette)
{
    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - _infiniteAOIVignettes is Map-wide and
    // unguarded, and this also sends packets to every visible player - both need the
    // single-threaded barrier, not just the container push. Raw vignette capture is safe: the
    // owning Unit/GameObject's m_vignette is assigned synchronously by Vignettes::Create() before
    // control returns to anything that could destroy the owner this tick, and actual deletion of
    // a torn-down owner only happens in RemoveAllObjectsInRemoveList, which runs strictly AFTER
    // the far-spell-callback drain in DelayedUpdate (same ordering Stage 1's AddToMap replay and
    // AddToActive's replay above both rely on) - so vignette is never freed before this replays.
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([vignette](Map* map) { map->AddInfiniteAOIVignette(vignette); });
        return;
    }

    _infiniteAOIVignettes.push_back(vignette);

    WorldPackets::Vignette::VignetteUpdate vignetteUpdate;
    vignette->FillPacket(vignetteUpdate.Added);
    vignetteUpdate.Write();

    for (MapReference const& ref : m_mapRefManager)
        if (Vignettes::CanSee(ref.GetSource(), *vignette))
            ref.GetSource()->SendDirectMessage(vignetteUpdate.GetRawPacket());
}

void Map::RemoveInfiniteAOIVignette(Vignettes::VignetteData* vignette)
{
    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - see AddInfiniteAOIVignette's own comment;
    // same reasoning applies symmetrically. If the vignette was already removed by the time this
    // replays (e.g. queued add+remove in one tick), std::erase below is a correct no-op - nothing
    // downstream distinguishes "never added" from "added then removed".
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([vignette](Map* map) { map->RemoveInfiniteAOIVignette(vignette); });
        return;
    }

    if (!std::erase(_infiniteAOIVignettes, vignette))
        return;

    WorldPackets::Vignette::VignetteUpdate vignetteUpdate;
    vignetteUpdate.Removed.push_back(vignette->Guid);
    vignetteUpdate.Write();

    if (vignette->Data->GetFlags().HasFlag(VignetteFlags::ZoneInfiniteAOI))
    {
        for (MapReference const& ref : m_mapRefManager)
            if (ref.GetSource()->GetZoneId() == vignette->ZoneID)
                ref.GetSource()->SendDirectMessage(vignetteUpdate.GetRawPacket());
    }
    else
        SendToPlayers(vignetteUpdate.GetRawPacket());
}

template<class T>
void Map::InitializeObject(T* /*obj*/) { }

template<>
void Map::InitializeObject(Creature* obj)
{
    obj->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
}

template<>
void Map::InitializeObject(GameObject* obj)
{
    obj->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
}

bool Map::ConsumePendingDeferredAdd(WorldObject* obj)
{
    if (GetShardCount() <= 1)
        return false;

    std::lock_guard<std::mutex> lock(_pendingDeferredAddsLock);
    return _pendingDeferredAdds.erase(obj) != 0;
}

bool Map::WouldDeferAddToMapAt(float x, float y) const
{
    if (GetShardCount() <= 1)
        return false;

    if (!CurrentFanOutShardForThisMap())
        return false;

    CellCoord cellCoord = Trinity::ComputeCellCoord(x, y);
    if (!cellCoord.IsCoordValid())
        return false;

    // MP-076: the add itself writes the destination cell and its create notifier searches up to SIZE_OF_GRIDS around
    // it; both are only safe inside grids this slot owns. Grid creation/loading is map-wide and never done on a worker.
    Cell cell(cellCoord);
    if (!IsGridLoaded(GridCoord(cell.GridX(), cell.GridY())))
        return true;

    CellArea area = Cell::CalculateCellArea(x, y, SIZE_OF_GRIDS);
    for (uint32 gridX = area.low_bound.x_coord / MAX_NUMBER_OF_CELLS; gridX <= area.high_bound.x_coord / MAX_NUMBER_OF_CELLS; ++gridX)
    {
        for (uint32 gridY = area.low_bound.y_coord / MAX_NUMBER_OF_CELLS; gridY <= area.high_bound.y_coord / MAX_NUMBER_OF_CELLS; ++gridY)
        {
            Optional<uint32> owner = GetFanOutGridOwner(gridX, gridY);
            if (!owner || *owner != *CurrentFanOutShardForThisMap())
                return true;
        }
    }
    return false;
}

template<class T>
bool Map::AddToMap(T* obj)
{
    /// @todo Needs clean up. An object should not be added to map twice.
    if (obj->IsInWorld())
    {
        ASSERT(obj->IsInGrid());
        obj->UpdateObjectVisibility(true);
        return true;
    }

    CellCoord cellCoord = Trinity::ComputeCellCoord(obj->GetPositionX(), obj->GetPositionY());
    //It will create many problems (including crashes) if an object is not added to grid after creation
    //The correct way to fix it is to make AddToMap return false and delete the object if it is not added to grid
    //But now AddToMap is used in too many places, I will just see how many ASSERT failures it will cause
    ASSERT(cellCoord.IsCoordValid());
    if (!cellCoord.IsCoordValid())
    {
        TC_LOG_ERROR("maps", "Map::Add: Object {} has invalid coordinates X:{} Y:{} grid cell [{}:{}]", obj->GetGUID().ToString(), obj->GetPositionX(), obj->GetPositionY(), cellCoord.x_coord, cellCoord.y_coord);
        return false; //Should delete object
    }

    // Phase 3 redesign (ARGUSCORE_FIXES.md, "§0(b) - defer foreign-shard/not-yet-created-grid
    // creation") - if this is running on a PartitionWorkerPool worker thread currently fanning
    // out for THIS Map (t_currentFanOutContext set AND its OwningMap == this - see that member's
    // own comment for why the Map identity check matters, not just the shard index), defer the
    // whole call to the barrier instead of proceeding synchronously when EITHER:
    //  (a) the new object's position belongs to a DIFFERENT shard's grid territory than the one
    //      currently executing - creating it here would touch a grid index that shard doesn't
    //      own while that grid's true owning shard may be concurrently touching it; or
    //  (b) the destination grid does not exist yet AT ALL (Cell(cellCoord)'s grid has no NGrid),
    //      even if it belongs to THIS shard's own territory - EnsureGridCreated's create-and-load
    //      branch (Map.cpp) doesn't just touch terrain locking (that hazard is now closed
    //      separately - see PathGenerator::WithNavMeshLock's own comment for why per-call, not
    //      per-function, locking is what actually fixes the TerrainInfo::_loadMutex/
    //      MMapData::NavMeshLock ordering, a hazard that existed on any map with mmaps, not just
    //      partitioned ones). It ALSO links the new NGrid into Map::buildNGridLinkage's Map-WIDE
    //      intrusive grid list, and any GameObject creation on that grid calls
    //      InsertGameObjectModel into the Map-wide (unsharded) _dynamicTree - both unsynchronized,
    //      both genuinely raced if two shards' worker threads could create grids at the same time.
    //      Deferring grid creation itself to the barrier keeps this simple (one thread touches
    //      these Map-wide structures at a time) rather than adding yet more fine-grained locking
    //      on top of what Stage 4 already plans for _dynamicTree's OTHER access patterns.
    // Both cases are rare in practice (a summon almost always lands near its creator, in an
    // already-loaded grid within its own shard's territory) so this essentially never fires away
    // from a partition edge or a just-entered zone. A deferred object isn't IsInWorld() until the
    // barrier replays this same call - a documented, accepted one-tick-late behavior for this
    // rare case only.
    if (WouldDeferAddToMapAt(obj->GetPositionX(), obj->GetPositionY()))
    {
        // MP-019: a DynamicObject's creator builds a DynObjAura on it right away, which asserts the owner is in
        // world. Fail the create (the caller deletes the object) rather than hand back a not-in-world one.
        if constexpr (std::is_same_v<T, DynamicObject>)
        {
            TC_LOG_DEBUG("maps", "Map::AddToMap: DynamicObject {} cannot be added from this fan-out worker (foreign shard or grid not created).",
                obj->GetGUID().ToString());
            return false;
        }
        else
        {
            TC_LOG_DEBUG("maps", "Map::AddToMap: Object {} created on a fan-out worker for a foreign shard or a not yet created grid - deferring to barrier.",
                obj->GetGUID().ToString());
            // Phase 3 redesign (ARGUSCORE_FIXES.md) - guards against replaying AddToMap on an
            // object that was already torn down between being deferred and the barrier
            // replaying it (e.g. TempSummon::UnSummon(0) -> AddObjectToRemoveList runs
            // CleanupsBeforeDelete + SetDestroyedObject(true) synchronously, before the actual
            // delete, which only happens later in the same barrier phase) - an independent
            // review found this window is real, even though the ordering already prevents a
            // literal use-after-free (the _farSpellCallbacks drain runs strictly before
            // RemoveAllObjectsInRemoveList's actual deletes).
            // MP-083: recorded so RemoveFromMap can tell "despawned before its deferred add replayed" from a bug.
            {
                std::lock_guard<std::mutex> lock(_pendingDeferredAddsLock);
                _pendingDeferredAdds.insert(obj);
            }
            AddFarSpellCallback([obj](Map* map)
            {
                {
                    // An entry already consumed by RemoveFromMap means obj may be deleted: do not touch it.
                    std::lock_guard<std::mutex> lock(map->_pendingDeferredAddsLock);
                    auto itr = map->_pendingDeferredAdds.find(obj);
                    if (itr == map->_pendingDeferredAdds.end())
                        return;
                    if (obj->IsDestroyedObject())
                        return; // RemoveFromMap consumes the pending entry when the removal list deletes it
                    map->_pendingDeferredAdds.erase(itr);
                }
                map->AddToMap(obj);
            });
            // Deliberately NOT symmetric with the Transport* overload below, which returns
            // FALSE on defer - see that overload's own comment. Every other caller of THIS overload
            // treats a false return as "delete obj" (an independent review flagged this as a
            // trap for anyone copying between the two overloads without checking); returning
            // true here on defer is what keeps every existing caller correct.
            return true;
        }
    }

    if (IsAlwaysActive())
        obj->setActive(true);

    Cell cell(cellCoord);
    if (obj->isActiveObject())
        EnsureGridLoadedForActiveObject(cell, obj);
    else
        EnsureGridCreated(GridCoord(cell.GridX(), cell.GridY()));
    AddToGrid(obj, cell);
    TC_LOG_DEBUG("maps", "Object {} enters grid[{}, {}]", obj->GetGUID().ToString(), cell.GridX(), cell.GridY());

    //Must already be set before AddToMap. Usually during obj->Create.
    //obj->SetMap(this);
    obj->AddToWorld();

    InitializeObject(obj);

    if (obj->isActiveObject())
        AddToActive(obj);

    //something, such as vehicle, needs to be update immediately
    //also, trigger needs to cast spell, if not update, cannot see visual
    obj->SetIsNewObject(true);
    obj->UpdateObjectVisibilityOnCreate();
    obj->SetIsNewObject(false);
    return true;
}

template<>
bool Map::AddToMap(Transport* obj)
{
    //TODO: Needs clean up. An object should not be added to map twice.
    if (obj->IsInWorld())
        return true;

    // Phase 3 redesign, Stage 3 fix (ARGUSCORE_FIXES.md, review finding) - reachable from a
    // fan-out worker thread (TransportMgr::CreateTransport called from boss AI, e.g. ICC Gunship
    // Battle's Saurfang/Muradin UpdateAI on independently shard-classified ships) with an
    // entirely unguarded _transports.insert() into a plain std::set - concurrent insert from two
    // shards is real tree corruption, the same class of bug Stage 2 already fixed for
    // i_objectsToRemove. Defer the whole call (it also broadcasts real creation packets to every
    // player, not just a container push). TransportMgr::CreateTransport ignores this function's
    // return value (returns the already-constructed Transport* unconditionally), so returning
    // false here when deferred is safe - nothing deletes obj based on it.
    //
    // Deliberately NOT symmetric with the template AddToMap<T> overload above, which returns TRUE
    // on defer (its own callers DO delete obj on a false return - flagged by an independent
    // review as a latent trap for a future caller who assumes the two overloads share one
    // convention). Each overload's return value on defer matches what its OWN real caller actually
    // does with it - correct for both as they stand today, just not something to copy blindly from
    // one onto the other.
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([obj](Map* map)
        {
            if (!obj->IsDestroyedObject())
                map->AddToMap(obj);
        });
        return false;
    }

    CellCoord cellCoord = Trinity::ComputeCellCoord(obj->GetPositionX(), obj->GetPositionY());
    if (!cellCoord.IsCoordValid())
    {
        TC_LOG_ERROR("maps", "Map::Add: Object {} has invalid coordinates X:{} Y:{} grid cell [{}:{}]", obj->GetGUID().ToString(), obj->GetPositionX(), obj->GetPositionY(), cellCoord.x_coord, cellCoord.y_coord);
        return false; //Should delete object
    }

    _transports.insert(obj);

    if (obj->GetExpectedMapId() == GetId())
    {
        obj->AddToWorld();

        // Broadcast creation to players
        for (Map::PlayerList::const_iterator itr = GetPlayers().begin(); itr != GetPlayers().end(); ++itr)
        {
            if (itr->GetSource()->GetTransport() != obj && itr->GetSource()->InSamePhase(obj))
            {
                UpdateData data(GetId());
                obj->BuildCreateUpdateBlockForPlayer(&data, itr->GetSource());
                itr->GetSource()->m_visibleTransports.insert(obj->GetGUID());
                WorldPacket packet;
                data.BuildPacket(&packet);
                itr->GetSource()->SendDirectMessage(&packet);
            }
        }
    }

    return true;
}

bool Map::IsGridLoaded(GridCoord const& p) const
{
    return (getNGrid(p.x_coord, p.y_coord) && isGridObjectDataLoaded(p.x_coord, p.y_coord));
}

void Map::VisitNearbyCellsOf(WorldObject* obj, TypeContainerVisitor<Trinity::ObjectUpdater, GridTypeMapContainer> &gridVisitor, TypeContainerVisitor<Trinity::ObjectUpdater, WorldTypeMapContainer> &worldVisitor, uint32 shard)
{
    // Check for valid position
    if (!obj->IsPositionValid())
        return;

    // Update mobs/objects in ALL visible cells around object!
    // MP-045/MP-083: the anchor's real activation range on every map; ownership (BuildFanOutPlan) is sized from it.
    CellArea area = Cell::CalculateCellArea(obj->GetPositionX(), obj->GetPositionY(), obj->GetGridActivationRange());

    // shard == GetShardCount() is the serial spill pass: it runs after every slot task has joined, so it may read all
    // slots' marks and skips a cell any slot already visited. A slot task only reads and writes its own bits.
    bool boundaryPass = (shard == GetShardCount());

    // MP-057: a slot task never visits a cell in a grid it does not own (the anchor moved after ownership was computed);
    // the anchor is handed to the serial spill pass, which visits the remaining cells.
    bool const confineToShard = !boundaryPass && GetShardCount() > 1 && CurrentFanOutShardForThisMap().has_value();
    bool spilled = false;
    uint32 cachedGridX = MAX_NUMBER_OF_GRIDS;
    uint32 cachedGridY = MAX_NUMBER_OF_GRIDS;
    bool cachedGridOwned = true;

    for (uint32 x = area.low_bound.x_coord; x <= area.high_bound.x_coord; ++x)
    {
        for (uint32 y = area.low_bound.y_coord; y <= area.high_bound.y_coord; ++y)
        {
            // marked cells are those that have been visited
            // don't visit the same cell twice
            uint32 cell_id = (y * TOTAL_NUMBER_OF_CELLS_PER_MAP) + x;
            if (boundaryPass ? isCellMarkedAnyShard(cell_id) : isCellMarkedInShard(shard, cell_id))
                continue;

            if (confineToShard)
            {
                uint32 gridX = x / MAX_NUMBER_OF_CELLS;
                uint32 gridY = y / MAX_NUMBER_OF_CELLS;
                if (gridX != cachedGridX || gridY != cachedGridY)
                {
                    cachedGridX = gridX;
                    cachedGridY = gridY;
                    Optional<uint32> owner = GetFanOutGridOwner(gridX, gridY);
                    cachedGridOwned = owner && *owner == shard;
                }

                if (!cachedGridOwned)
                {
                    spilled = true;
                    continue;
                }
            }

            markCellInShard(shard, cell_id);
            CellCoord pair(x, y);
            Cell cell(pair);
            cell.SetNoCreate();
            Visit(cell, gridVisitor);
            Visit(cell, worldVisitor);
        }
    }

    if (spilled)
        _tickSpilledAnchors[shard].push_back(obj);
}

// ---- Fan-out (MP-030, MP-045, MP-076, MP-080; ARGUSCORE_FIXES.md "Map Partitioning round 10") ----

void Map::UpdateFanOut(uint32 t_diff, TypeContainerVisitor<Trinity::ObjectUpdater, GridTypeMapContainer>& gridVisitor,
    TypeContainerVisitor<Trinity::ObjectUpdater, WorldTypeMapContainer>& worldVisitor)
{
    using Clock = std::chrono::steady_clock;
    auto micros = [](Clock::time_point from, Clock::time_point to)
    {
        return uint64(std::chrono::duration_cast<std::chrono::microseconds>(to - from).count());
    };

    char const* const mapTypeName = GetMapTypeName();
    Clock::time_point const prepareStart = Clock::now();

    // Same anchors, in the same order, as the serial branch of Map::Update. Players are updated here, serially, as
    // before; only the cell visits (every creature/gameobject/... Update) run on the slot tasks.
    std::vector<FanOutAnchor> anchors;
    anchors.reserve(m_mapRefManager.size() * 2 + m_activeNonPlayers.size());
    uint32 group = 0;
    {
        TC_METRIC_TIMER("map_update_player_classify_ms",
            TC_METRIC_TAG("map_id", std::to_string(GetId())),
            TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())),
            TC_METRIC_TAG("map_type", mapTypeName));
        for (m_mapRefIter = m_mapRefManager.begin(); m_mapRefIter != m_mapRefManager.end(); ++m_mapRefIter)
        {
            Player* player = m_mapRefIter->GetSource();

            if (!player || !player->IsInWorld())
                continue;

            player->Update(t_diff);

            if (!player->IsInWorld())
                continue;

            anchors.push_back({ player, group });

            if (WorldObject* viewPoint = player->GetViewpoint())
                anchors.push_back({ viewPoint, group });

            if (player->IsInCombat())
            {
                for (auto const& pair : player->GetCombatManager().GetPvECombatRefs())
                    if (Creature* unit = pair.second->GetOther(player)->ToCreature())
                        if (unit->GetMapId() == player->GetMapId() && !unit->IsWithinDistInMap(player, GetVisibilityRange(), false))
                            anchors.push_back({ unit, group });
            }

            {
                std::unordered_set<Unit*> toVisit;
                for (std::pair<uint32, AuraApplication*> pair : player->GetAppliedAuras())
                {
                    if (Unit* caster = pair.second->GetBase()->GetCaster())
                        if (caster->GetTypeId() != TYPEID_PLAYER && !caster->IsWithinDistInMap(player, GetVisibilityRange(), false))
                            toVisit.insert(caster);
                }
                for (Unit* unit : toVisit)
                    anchors.push_back({ unit, group });
            }

            for (ObjectGuid const& summonGuid : player->m_SummonSlot)
                if (!summonGuid.IsEmpty())
                    if (Creature* unit = GetCreature(summonGuid))
                        if (unit->GetMapId() == player->GetMapId() && !unit->IsWithinDistInMap(player, GetVisibilityRange(), false))
                            anchors.push_back({ unit, group });

            ++group;
        }
    }

    for (m_activeNonPlayersIter = m_activeNonPlayers.begin(); m_activeNonPlayersIter != m_activeNonPlayers.end();)
    {
        WorldObject* obj = *m_activeNonPlayersIter;
        ++m_activeNonPlayersIter;
        if (obj && obj->IsInWorld())
            anchors.push_back({ obj, group++, true });
    }

    FanOutPlan plan;
    BuildFanOutPlan(anchors, plan);
    _lastFanOutStats.PrepareMicros = micros(prepareStart, Clock::now());

    Clock::time_point const parallelStart = Clock::now();
    _fanOutParallelStart = parallelStart;
    {
        TC_METRIC_TIMER("map_update_fanout_dispatch_ms",
            TC_METRIC_TAG("map_id", std::to_string(GetId())),
            TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())),
            TC_METRIC_TAG("map_type", mapTypeName));

        std::shared_ptr<PartitionWorkerPool> pool = sMapPartitionMgr->AcquireWorkerPool();
        PartitionWorkerPool::TaskGroup taskGroup;
        // Joins already submitted tasks before taskGroup and the visitors leave scope, also if a Submit throws.
        struct JoinGuard
        {
            PartitionWorkerPool& Pool;
            PartitionWorkerPool::TaskGroup& Group;
            ~JoinGuard() { Pool.Wait(Group); }
        } joinGuard{ *pool, taskGroup };
        for (uint32 slot = 0; slot < plan.SlotAnchors.size(); ++slot)
        {
            if (plan.SlotAnchors[slot].empty())
                continue;

            pool->Submit(taskGroup, [this, slot, objects = std::move(plan.SlotAnchors[slot]), &gridVisitor, &worldVisitor]()
            {
                Clock::time_point const start = Clock::now();
                try
                {
                    FanOutShardScope fanOutShardScope(this, slot);
                    // An active object can leave the world inside an update run by an earlier anchor of its component (it
                    // removed itself, AddObjectToRemoveList -> CleanupsBeforeDelete); the serial loop skips it at its
                    // turn, so the cells only it covers stay unvisited this tick. Every anchor whose cell visit can update
                    // it shares its component, and a slot keeps the serial order, so skipping it here gives the same
                    // updates. (A teardown requested by another slot is deferred to the barrier, MP-017.)
                    for (FanOutSlotAnchor const& anchor : objects)
                        if (!anchor.SkipIfLeftWorld || anchor.Object->IsInWorld())
                            VisitNearbyCellsOf(anchor.Object, gridVisitor, worldVisitor, slot);
                }
                catch (std::exception const& e)
                {
                    TC_LOG_ERROR("misc", "Map {} instance {} fan-out slot {} threw: {}", GetId(), GetInstanceId(), slot, e.what());
                }
                catch (...)
                {
                    TC_LOG_ERROR("misc", "Map {} instance {} fan-out slot {} threw a non-standard exception", GetId(), GetInstanceId(), slot);
                }
                _lastFanOutStats.SlotMicros[slot] = uint64(std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start).count());
                // release: a later reader of this slot's grids (IsCurrentWorkerAllowedToRead) sees every write above
                _fanOutSlotDone[slot].store(true, std::memory_order_release);
            });
        }
    }
    _lastFanOutStats.ParallelMicros = micros(parallelStart, Clock::now());

    Clock::time_point const tailStart = Clock::now();
    EndFanOutOwnership();

    // Merges every PerShardDeferredBuffer filled during the parallel phase into its real container before the spill
    // pass, which runs with no fan-out context and writes the containers directly.
    DrainDeferredBuffers();

    // MP-057: cells an anchor could not visit from its slot (it had moved into a grid the slot did not own).
    uint32 spilled = 0;
    for (std::vector<WorldObject*>& spilledAnchors : _tickSpilledAnchors)
    {
        for (WorldObject* obj : spilledAnchors)
            if (obj->IsInWorld())
                VisitNearbyCellsOf(obj, gridVisitor, worldVisitor, GetShardCount());
        spilled += uint32(spilledAnchors.size());
        spilledAnchors.clear();
    }

    _lastFanOutStats.SpilledAnchors = spilled;
    _lastFanOutStats.ForeignCellAccesses = _fanOutForeignCellAccesses.exchange(0);
    _lastFanOutStats.SuppressedGridLoads = _fanOutSuppressedGridLoads.exchange(0);
    _lastFanOutStats.SerialTailMicros = micros(tailStart, Clock::now());

    uint64 busy = 0;
    for (uint64 slotMicros : _lastFanOutStats.SlotMicros)
        busy += slotMicros;

    TC_METRIC_VALUE("map_fanout_components", uint64(_lastFanOutStats.Components),
        TC_METRIC_TAG("map_id", std::to_string(GetId())), TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));
    TC_METRIC_VALUE("map_fanout_slots_used", uint64(_lastFanOutStats.SlotsUsed),
        TC_METRIC_TAG("map_id", std::to_string(GetId())), TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));
    TC_METRIC_VALUE("map_fanout_largest_component", uint64(_lastFanOutStats.LargestComponentAnchors),
        TC_METRIC_TAG("map_id", std::to_string(GetId())), TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));
    TC_METRIC_VALUE("map_fanout_prepare_us", _lastFanOutStats.PrepareMicros,
        TC_METRIC_TAG("map_id", std::to_string(GetId())), TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));
    TC_METRIC_VALUE("map_fanout_parallel_us", _lastFanOutStats.ParallelMicros,
        TC_METRIC_TAG("map_id", std::to_string(GetId())), TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));
    TC_METRIC_VALUE("map_fanout_slot_busy_us", busy,
        TC_METRIC_TAG("map_id", std::to_string(GetId())), TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));
    TC_METRIC_VALUE("map_fanout_serial_tail_us", _lastFanOutStats.SerialTailMicros,
        TC_METRIC_TAG("map_id", std::to_string(GetId())), TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));
    TC_METRIC_VALUE("map_fanout_spilled_anchors", uint64(spilled),
        TC_METRIC_TAG("map_id", std::to_string(GetId())), TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));
    if (_lastFanOutStats.ForeignCellAccesses || _lastFanOutStats.SuppressedGridLoads)
    {
        TC_METRIC_VALUE("map_fanout_foreign_cell_accesses", uint64(_lastFanOutStats.ForeignCellAccesses),
            TC_METRIC_TAG("map_id", std::to_string(GetId())), TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));
        TC_LOG_ERROR("maps", "Map {} instance {}: fan-out tick had {} cell visit(s) into a grid owned by another running slot and {} suppressed "
            "grid load(s) on a worker (see ARGUSCORE_FIXES.md, MP-076 residuals).", GetId(), GetInstanceId(),
            _lastFanOutStats.ForeignCellAccesses, _lastFanOutStats.SuppressedGridLoads);
    }
}

void Map::BuildFanOutPlan(std::vector<FanOutAnchor> const& anchors, FanOutPlan& plan)
{
    uint32 const slotCount = std::min<uint32>(GetShardCount(), FANOUT_MAX_SLOTS);
    constexpr uint32 gridCount = MAX_NUMBER_OF_GRIDS * MAX_NUMBER_OF_GRIDS;
    constexpr uint32 none = std::numeric_limits<uint32>::max();

    if (_fanOutGridOwner.empty())
        _fanOutGridOwner.assign(gridCount, 0);

    // 24-bit epoch; 0 means "no epoch", so an all-zero array is unowned. Wrap: clear once every 16M fan-out ticks.
    if (++_fanOutEpoch > 0xFFFFFF)
    {
        std::fill(_fanOutGridOwner.begin(), _fanOutGridOwner.end(), 0u);
        _fanOutEpoch = 1;
    }

    struct GridRect
    {
        uint32 LowX, LowY, HighX, HighY;
    };
    struct Footprint
    {
        GridRect Owned;
        uint32 Anchor;
    };

    std::vector<uint32> parent(anchors.size());
    for (uint32 i = 0; i < parent.size(); ++i)
        parent[i] = i;
    auto find = [&parent](uint32 i)
    {
        while (parent[i] != i)
        {
            parent[i] = parent[parent[i]];
            i = parent[i];
        }
        return i;
    };
    auto unite = [&](uint32 a, uint32 b)
    {
        a = find(a);
        b = find(b);
        if (a != b)
            parent[std::max(a, b)] = std::min(a, b);
    };

    auto gridOf = [](float x, float y, GridRect& out)
    {
        CellCoord cell = Trinity::ComputeCellCoord(x, y);
        if (!cell.IsCoordValid())
            return false;
        out.LowX = out.HighX = cell.x_coord / MAX_NUMBER_OF_CELLS;
        out.LowY = out.HighY = cell.y_coord / MAX_NUMBER_OF_CELLS;
        return true;
    };

    std::vector<Footprint> footprints;
    footprints.reserve(anchors.size() * 2);
    std::vector<bool> valid(anchors.size(), false);
    std::unordered_map<uint32, uint32> firstOfGroup;
    std::unordered_map<WorldObject const*, uint32> firstOfObject;

    for (uint32 i = 0; i < anchors.size(); ++i)
    {
        WorldObject* obj = anchors[i].Object;
        if (!obj->IsInWorld() || !obj->IsPositionValid())
            continue;
        valid[i] = true;

        auto [groupIt, newGroup] = firstOfGroup.try_emplace(anchors[i].Group, i);
        if (!newGroup)
            unite(i, groupIt->second);
        auto [objIt, newObject] = firstOfObject.try_emplace(obj, i);
        if (!newObject)
            unite(i, objIt->second);

        // Exactly the cell area VisitNearbyCellsOf will use, widened by one search radius plus slack, as grids.
        CellArea area = Cell::CalculateCellArea(obj->GetPositionX(), obj->GetPositionY(), obj->GetGridActivationRange());
        uint32 const lowX = area.low_bound.x_coord > FANOUT_REACH_CELLS ? area.low_bound.x_coord - FANOUT_REACH_CELLS : 0;
        uint32 const lowY = area.low_bound.y_coord > FANOUT_REACH_CELLS ? area.low_bound.y_coord - FANOUT_REACH_CELLS : 0;
        uint32 const highX = std::min<uint32>(area.high_bound.x_coord + FANOUT_REACH_CELLS, TOTAL_NUMBER_OF_CELLS_PER_MAP - 1);
        uint32 const highY = std::min<uint32>(area.high_bound.y_coord + FANOUT_REACH_CELLS, TOTAL_NUMBER_OF_CELLS_PER_MAP - 1);
        footprints.push_back({ { lowX / MAX_NUMBER_OF_CELLS, lowY / MAX_NUMBER_OF_CELLS, highX / MAX_NUMBER_OF_CELLS, highY / MAX_NUMBER_OF_CELLS }, i });

        // Objects this anchor is linked to by pointer (charm, vehicle, owner, current victim) are owned by its component
        // too, wherever they stand, so the links an anchor's update follows stay inside one execution context.
        // MP-066: the same for every unit it is in combat with (threat implies combat), and for the units it controls
        // and theirs, so that an existing threat/combat pair is never split across two contexts: AddThreat -> GetThreat
        // -> target selection on such a pair always runs synchronously, in order, on one thread.
        // Both the position grid and the registered-cell grid: they differ for an object moved serially this tick before
        // the move lists ran, and the registered cell is what decides which slot updates it (and IsUnsafe).
        auto addRegisteredCell = [&](WorldObject const* linked)
        {
            if (Cell const* cell = FanOutRegisteredCell(linked))
                footprints.push_back({ { cell->GridX(), cell->GridY(), cell->GridX(), cell->GridY() }, i });
        };
        auto addLink = [&](WorldObject const* linked)
        {
            GridRect rect;
            if (linked && linked != obj && linked->IsInWorld() && linked->GetMap() == this && gridOf(linked->GetPositionX(), linked->GetPositionY(), rect))
            {
                footprints.push_back({ rect, i });
                addRegisteredCell(linked);
            }
        };
        addRegisteredCell(obj);
        auto addUnitLinks = [&](Unit const* unit)
        {
            addLink(unit->GetCharmerOrOwner());
            addLink(unit->GetCharmed());
            addLink(unit->GetVehicleBase());
            addLink(unit->GetVictim());
            CombatManager const& combat = unit->GetCombatManager();
            for (auto const& [guid, ref] : combat.GetPvECombatRefs())
                addLink(ref->GetOther(unit));
            for (auto const& [guid, ref] : combat.GetPvPCombatRefs())
                addLink(ref->GetOther(unit));
        };
        if (Unit const* unit = obj->ToUnit())
        {
            addLink(unit);
            addUnitLinks(unit);
            for (Unit const* controlled : unit->m_Controlled)
            {
                addLink(controlled);
                addUnitLinks(controlled);
            }
        }
    }

    // Spatial union: every footprint is rasterised widened by half the gap; two footprints that touch after widening
    // are less than FANOUT_GAP_GRIDS apart, so their anchors must share a component.
    std::vector<uint32> raster(gridCount, none);
    // Low side widened by gap/2, high side by gap - gap/2: two rectangles overlap after widening exactly when fewer than
    // FANOUT_GAP_GRIDS grids lie between them (also for an odd gap).
    uint32 const lowWiden = FANOUT_GAP_GRIDS / 2;
    uint32 const highWiden = FANOUT_GAP_GRIDS - lowWiden;
    for (Footprint const& footprint : footprints)
    {
        uint32 const lowX = footprint.Owned.LowX > lowWiden ? footprint.Owned.LowX - lowWiden : 0;
        uint32 const lowY = footprint.Owned.LowY > lowWiden ? footprint.Owned.LowY - lowWiden : 0;
        uint32 const highX = std::min<uint32>(footprint.Owned.HighX + highWiden, MAX_NUMBER_OF_GRIDS - 1);
        uint32 const highY = std::min<uint32>(footprint.Owned.HighY + highWiden, MAX_NUMBER_OF_GRIDS - 1);
        for (uint32 x = lowX; x <= highX; ++x)
        {
            for (uint32 y = lowY; y <= highY; ++y)
            {
                uint32& cell = raster[x * MAX_NUMBER_OF_GRIDS + y];
                if (cell == none)
                    cell = footprint.Anchor;
                else
                    unite(footprint.Anchor, cell);
            }
        }
    }

    // Components, heaviest first, onto the least loaded slot (longest-processing-time-first).
    std::unordered_map<uint32, uint32> componentWeight;
    for (uint32 i = 0; i < anchors.size(); ++i)
        if (valid[i])
            ++componentWeight[find(i)];

    std::vector<std::pair<uint32, uint32>> components(componentWeight.begin(), componentWeight.end());
    std::sort(components.begin(), components.end(), [](auto const& l, auto const& r)
    {
        return l.second != r.second ? l.second > r.second : l.first < r.first;
    });

    std::vector<uint32> slotLoad(slotCount, 0);
    std::unordered_map<uint32, uint32> componentSlot;
    for (auto const& [root, weight] : components)
    {
        uint32 const slot = uint32(std::min_element(slotLoad.begin(), slotLoad.end()) - slotLoad.begin());
        slotLoad[slot] += weight;
        componentSlot[root] = slot;
    }

    uint32 const epochTag = _fanOutEpoch << 8;
    uint32 ownedGrids = 0;
    for (Footprint const& footprint : footprints)
    {
        uint32 const tag = epochTag | componentSlot[find(footprint.Anchor)];
        for (uint32 x = footprint.Owned.LowX; x <= footprint.Owned.HighX; ++x)
        {
            for (uint32 y = footprint.Owned.LowY; y <= footprint.Owned.HighY; ++y)
            {
                uint32& owner = _fanOutGridOwner[x * MAX_NUMBER_OF_GRIDS + y];
                ASSERT((owner >> 8) != _fanOutEpoch || owner == tag, "Map::BuildFanOutPlan: grid [%u, %u] claimed by two slots", x, y);
                if (owner != tag)
                {
                    owner = tag;
                    ++ownedGrids;
                }
            }
        }
    }

    plan.SlotAnchors.assign(slotCount, {});
    for (uint32 i = 0; i < anchors.size(); ++i)
        if (valid[i])
            plan.SlotAnchors[componentSlot[find(i)]].push_back({ anchors[i].Object, anchors[i].SkipIfLeftWorld });

    uint32 slotsUsed = 0;
    for (uint32 slot = 0; slot < slotCount; ++slot)
    {
        _fanOutSlotDone[slot].store(plan.SlotAnchors[slot].empty(), std::memory_order_relaxed);
        if (!plan.SlotAnchors[slot].empty())
            ++slotsUsed;
    }

    _lastFanOutStats.Anchors = uint32(anchors.size());
    _lastFanOutStats.Components = uint32(components.size());
    _lastFanOutStats.LargestComponentAnchors = components.empty() ? 0 : components.front().second;
    _lastFanOutStats.SlotsUsed = slotsUsed;
    _lastFanOutStats.OwnedGrids = ownedGrids;
    _lastFanOutStats.SlotMicros.assign(slotCount, 0);

    // Published to the workers by PartitionWorkerPool::Submit's queue lock.
    _fanOutOwnershipLive = true;
}

void Map::EndFanOutOwnership()
{
    _fanOutOwnershipLive = false;
}

Optional<uint32> Map::GetFanOutGridOwner(uint32 gridX, uint32 gridY) const
{
    if (!_fanOutOwnershipLive || gridX >= MAX_NUMBER_OF_GRIDS || gridY >= MAX_NUMBER_OF_GRIDS)
        return {};

    uint32 const tag = _fanOutGridOwner[gridX * MAX_NUMBER_OF_GRIDS + gridY];
    if ((tag >> 8) != _fanOutEpoch)
        return {};
    return tag & FANOUT_OWNER_SLOT_MASK;
}

bool Map::IsCurrentWorkerAllowedToRead(uint32 gridX, uint32 gridY) const
{
    Optional<uint32> current = CurrentFanOutShardForThisMap();
    if (!current)
        return true;

    // Unowned grids are read-only for everyone during the parallel phase; a finished slot writes nothing any more.
    Optional<uint32> owner = GetFanOutGridOwner(gridX, gridY);
    return !owner || *owner == *current || _fanOutSlotDone[*owner].load(std::memory_order_acquire);
}

void Map::NoteForeignCellAccess(uint32 gridX, uint32 gridY) const
{
    if (!_fanOutForeignCellAccesses.fetch_add(1, std::memory_order_relaxed))
        TC_LOG_ERROR("maps", "Map {} instance {}: fan-out slot {} visited grid [{}, {}] owned by slot {} while it was still running.",
            GetId(), GetInstanceId(), CurrentFanOutShardForThisMap().value_or(0), gridX, gridY, GetFanOutGridOwner(gridX, gridY).value_or(0));
}

void Map::NoteSuppressedGridLoad() const
{
    _fanOutSuppressedGridLoads.fetch_add(1, std::memory_order_relaxed);
}

// Phase 3 redesign, Stage 2 (ARGUSCORE_FIXES.md) - merges every PerShardDeferredBuffer filled
// during the parallel phase into its real container. Each DrainInto call replays entries via the
// SAME logic the synchronous (non-fan-out) path already uses for that container, so correctness
// never depends on two independently-maintained code paths agreeing - see each buffer's own
// declaration comment (Map.h) for why buffering that specific container is safe.
void Map::DrainDeferredBuffers()
{
    _updateObjectsBuffer.DrainInto([this](std::pair<Object*, bool>& entry)
    {
        if (entry.second)
            _updateObjects.insert(entry.first);
        else
            _updateObjects.erase(entry.first);
    });

    _creaturesToMoveBuffer.DrainInto([this](Creature*& c) { _creaturesToMove.push_back(c); });
    _gameObjectsToMoveBuffer.DrainInto([this](GameObject*& go) { _gameObjectsToMove.push_back(go); });
    _dynamicObjectsToMoveBuffer.DrainInto([this](DynamicObject*& dynObj) { _dynamicObjectsToMove.push_back(dynObj); });
    _areaTriggersToMoveBuffer.DrainInto([this](AreaTrigger*& at) { _areaTriggersToMove.push_back(at); });

    _objectsToSwitchBuffer.DrainInto([this](std::pair<WorldObject*, bool>& entry)
    {
        ApplyObjectToSwitchList(entry.first, entry.second);
    });

    _worldObjectsBuffer.DrainInto([this](std::pair<WorldObject*, bool>& entry)
    {
        if (entry.second)
            i_worldObjects.insert(entry.first);
        else
            i_worldObjects.erase(entry.first);
    });

    _objectsToRemoveBuffer.DrainInto([this](WorldObject*& obj) { i_objectsToRemove.insert(obj); });
}

void Map::UpdatePlayerZoneStats(uint32 oldZone, uint32 newZone)
{
    // Nothing to do if no change
    if (oldZone == newZone)
        return;

    if (oldZone != MAP_INVALID_ZONE)
    {
        uint32& oldZoneCount = _zonePlayerCountMap[oldZone];
        ASSERT(oldZoneCount, "A player left zone %u (went to %u) - but there were no players in the zone!", oldZone, newZone);
        --oldZoneCount;
    }
    ++_zonePlayerCountMap[newZone];
}

void Map::Update(uint32 t_diff)
{
    char const* const mapTypeName = GetMapTypeName();

    // Phase 3 redesign (ARGUSCORE_FIXES.md) - latch the kill-switch's value for this whole tick
    // before anything below can reach a PartitionWorkerPool worker thread - see _tickForceDisabled's
    // own comment (Map.h) for why Map::IsCrossPartition reads this instead of a live check.
    bool const wasForceDisabled = _tickForceDisabled;
    // MP-082: a single-shard map never reads the latch, so it does not take the manager's process-wide lock.
    _tickForceDisabled = GetShardCount() > 1 && sMapPartitionMgr->IsForceDisabled(GetId());

    // MP-052: no transfer is queued while the kill switch is on, so catch up once when it is released.
    if (wasForceDisabled && !_tickForceDisabled && GetShardCount() > 1)
        ResyncPartitionBookkeeping();


    {
        TC_METRIC_TIMER("map_update_dynamic_tree_ms",
            TC_METRIC_TAG("map_id", std::to_string(GetId())),
            TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())),
            TC_METRIC_TAG("map_type", mapTypeName));
        // Phase 3 redesign, Stage 4 (ARGUSCORE_FIXES.md) - no _dynamicTreeLock needed here: this
        // runs before this tick's PartitionWorkerPool::Submit, so no worker thread can be
        // concurrently reading/writing _dynamicTree yet.
        _dynamicTree.update(t_diff);
    }

    /// update worldsessions for existing players
    {
        TC_METRIC_TIMER("map_update_sessions_ms",
            TC_METRIC_TAG("map_id", std::to_string(GetId())),
            TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())),
            TC_METRIC_TAG("map_type", mapTypeName));
        for (m_mapRefIter = m_mapRefManager.begin(); m_mapRefIter != m_mapRefManager.end(); ++m_mapRefIter)
        {
            Player* player = m_mapRefIter->GetSource();
            if (player && player->IsInWorld())
            {
                //player->Update(t_diff);
                WorldSession* session = player->GetSession();
                MapSessionFilter updater(session);
                session->Update(t_diff, updater);
            }
        }
    }

    /// process any due respawns
    {
        TC_METRIC_TIMER("map_update_respawns_ms",
            TC_METRIC_TAG("map_id", std::to_string(GetId())),
            TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())),
            TC_METRIC_TAG("map_type", mapTypeName));
        if (_respawnCheckTimer <= t_diff)
        {
            ProcessRespawns();
            UpdateSpawnGroupConditions();
            _respawnCheckTimer = sWorld->getIntConfig(CONFIG_RESPAWN_MINCHECKINTERVALMS);
        }
        else
            _respawnCheckTimer -= t_diff;
    }

    /// update active cells around players and active objects
    resetMarkedCells();

    Trinity::ObjectUpdater updater(t_diff);
    // for creature
    TypeContainerVisitor<Trinity::ObjectUpdater, GridTypeMapContainer  > grid_object_update(updater);
    // for pets
    TypeContainerVisitor<Trinity::ObjectUpdater, WorldTypeMapContainer > world_object_update(updater);

    // Phase 3 (ARGUSCORE_FIXES.md, "real concurrent fan-out") - single map-level gate, checked
    // once per tick rather than woven into the hot common-case loop below, so an unpartitioned or
    // below-threshold map takes the exact byte-identical path it always has (zero added cost, not
    // just a cheap one - matches every other guard this feature has added). _tickForceDisabled is
    // re-latched every tick (just above) - the Phase 7 kill-switch stays live even after fan-out has started for a map,
    // it just can no longer flip mid-tick underneath already-dispatched work (see that member's
    // own comment). _cachedMinPopulationForFanout is frozen at construction (Phase 3 redesign,
    // ARGUSCORE_FIXES.md) rather than read live here, matching _cachedHaloWidth's precedent - see
    // that member's own comment.
    bool shouldFanOut = GetShardCount() > 1
        && !_tickForceDisabled
        && m_mapRefManager.size() >= _cachedMinPopulationForFanout;

    if (!shouldFanOut)
    {
        // the player iterator is stored in the map object
        // to make sure calls to Map::Remove don't invalidate it
        {
            TC_METRIC_TIMER("map_update_player_grid_ms",
                TC_METRIC_TAG("map_id", std::to_string(GetId())),
                TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())),
                TC_METRIC_TAG("map_type", mapTypeName));
            for (m_mapRefIter = m_mapRefManager.begin(); m_mapRefIter != m_mapRefManager.end(); ++m_mapRefIter)
            {
                Player* player = m_mapRefIter->GetSource();

                if (!player || !player->IsInWorld())
                    continue;

                // update players at tick
                player->Update(t_diff);

                VisitNearbyCellsOf(player, grid_object_update, world_object_update, 0);

                // If player is using far sight or mind vision, visit that object too
                if (WorldObject* viewPoint = player->GetViewpoint())
                    VisitNearbyCellsOf(viewPoint, grid_object_update, world_object_update, 0);

                // Handle updates for creatures in combat with player and are more than 60 yards away
                if (player->IsInCombat())
                {
                    std::vector<Unit*> toVisit;
                    for (auto const& pair : player->GetCombatManager().GetPvECombatRefs())
                        if (Creature* unit = pair.second->GetOther(player)->ToCreature())
                            if (unit->GetMapId() == player->GetMapId() && !unit->IsWithinDistInMap(player, GetVisibilityRange(), false))
                                toVisit.push_back(unit);
                    for (Unit* unit : toVisit)
                        VisitNearbyCellsOf(unit, grid_object_update, world_object_update, 0);
                }

                { // Update any creatures that own auras the player has applications of
                    std::unordered_set<Unit*> toVisit;
                    for (std::pair<uint32, AuraApplication*> pair : player->GetAppliedAuras())
                    {
                        if (Unit* caster = pair.second->GetBase()->GetCaster())
                            if (caster->GetTypeId() != TYPEID_PLAYER && !caster->IsWithinDistInMap(player, GetVisibilityRange(), false))
                                toVisit.insert(caster);
                    }
                    for (Unit* unit : toVisit)
                        VisitNearbyCellsOf(unit, grid_object_update, world_object_update, 0);
                }

                { // Update player's summons
                    std::vector<Unit*> toVisit;

                    // Totems
                    for (ObjectGuid const& summonGuid : player->m_SummonSlot)
                        if (!summonGuid.IsEmpty())
                            if (Creature* unit = GetCreature(summonGuid))
                                if (unit->GetMapId() == player->GetMapId() && !unit->IsWithinDistInMap(player, GetVisibilityRange(), false))
                                    toVisit.push_back(unit);

                    for (Unit* unit : toVisit)
                        VisitNearbyCellsOf(unit, grid_object_update, world_object_update, 0);
                }
            }
        }

        // non-player active objects, increasing iterator in the loop in case of object removal
        {
            TC_METRIC_TIMER("map_update_active_objects_ms",
                TC_METRIC_TAG("map_id", std::to_string(GetId())),
                TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())),
                TC_METRIC_TAG("map_type", mapTypeName));
            for (m_activeNonPlayersIter = m_activeNonPlayers.begin(); m_activeNonPlayersIter != m_activeNonPlayers.end();)
            {
                WorldObject* obj = *m_activeNonPlayersIter;
                ++m_activeNonPlayersIter;

                if (!obj || !obj->IsInWorld())
                    continue;

                VisitNearbyCellsOf(obj, grid_object_update, world_object_update, 0);
            }
        }
    }
    else
        UpdateFanOut(t_diff, grid_object_update, world_object_update);

    {
        TC_METRIC_TIMER("map_update_transports_ms",
            TC_METRIC_TAG("map_id", std::to_string(GetId())),
            TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())),
            TC_METRIC_TAG("map_type", mapTypeName));
        for (_transportsUpdateIter = _transports.begin(); _transportsUpdateIter != _transports.end();)
        {
            WorldObject* obj = *_transportsUpdateIter;
            ++_transportsUpdateIter;
            obj->Update(t_diff);
        }
    }

    if (_vignetteUpdateTimer.Update(t_diff))
    {
        for (Vignettes::VignetteData* vignette : _infiniteAOIVignettes)
        {
            if (vignette->NeedUpdate)
            {
                WorldPackets::Vignette::VignetteUpdate vignetteUpdate;
                vignette->FillPacket(vignetteUpdate.Updated);
                vignetteUpdate.Write();
                for (MapReference const& ref : m_mapRefManager)
                    if (Vignettes::CanSee(ref.GetSource(), *vignette))
                        ref.GetSource()->SendDirectMessage(vignetteUpdate.GetRawPacket());

                vignette->NeedUpdate = false;
            }
        }
    }

    {
        TC_METRIC_TIMER("map_update_send_objects_ms",
            TC_METRIC_TAG("map_id", std::to_string(GetId())),
            TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())),
            TC_METRIC_TAG("map_type", mapTypeName));
        SendObjectUpdates();
    }

    ///- Process necessary scripts
    if (!m_scriptSchedule.empty())
    {
        i_scriptLock = true;
        ScriptsProcess();
        i_scriptLock = false;
    }

    _weatherUpdateTimer.Update(t_diff);
    if (_weatherUpdateTimer.Passed())
    {
        for (auto&& zoneInfo : _zoneDynamicInfo)
            if (zoneInfo.second.DefaultWeather && !zoneInfo.second.DefaultWeather->Update(_weatherUpdateTimer.GetInterval()))
                zoneInfo.second.DefaultWeather.reset();

        _weatherUpdateTimer.Reset();
    }

    // update phase shift objects
    GetMultiPersonalPhaseTracker().Update(this, t_diff);

    {
        TC_METRIC_TIMER("map_update_relocations_ms",
            TC_METRIC_TAG("map_id", std::to_string(GetId())),
            TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())),
            TC_METRIC_TAG("map_type", mapTypeName));
        MoveAllCreaturesInMoveList();
        MoveAllGameObjectsInMoveList();
        MoveAllAreaTriggersInMoveList();

        if (!m_mapRefManager.empty() || !m_activeNonPlayers.empty())
            ProcessRelocationNotifies(t_diff);
    }

    sScriptMgr->OnMapUpdate(this, t_diff);

    TC_METRIC_VALUE("map_creatures", uint64(GetObjectsStoreSize<Creature>()),
        TC_METRIC_TAG("map_id", std::to_string(GetId())),
        TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));

    TC_METRIC_VALUE("map_gameobjects", uint64(GetObjectsStoreSize<GameObject>()),
        TC_METRIC_TAG("map_id", std::to_string(GetId())),
        TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));

    // Phase 7 (ARGUSCORE_FIXES.md, "Observability + kill-switch") - per-shard population
    // breakdown, gated on GetShardCount()>1 so an unpartitioned map (the common case) pays zero
    // added cost, not just a cheap one. Genuinely useful today, unlike a per-partition TICK-TIME
    // metric would be (deferred until Phase 3's actual fan-out exists to measure) - lets an
    // operator verify a configured Map.Partitioning.MapIds split actually balances population
    // before ever risking Phase 3. Reuses the existing Phase 2 per-shard accessors
    // (GetObjectsStoreShardCount/GetObjectsStoreShard(i).Size<T>()) - no new iteration mechanism.
    if (GetShardCount() > 1)
    {
        for (uint32 shard = 0; shard < GetObjectsStoreShardCount(); ++shard)
        {
            TC_METRIC_VALUE("map_partition_creatures", uint64(GetObjectsStoreShard(shard).Size<Creature>()),
                TC_METRIC_TAG("map_id", std::to_string(GetId())),
                TC_METRIC_TAG("partition", std::to_string(shard)));

            TC_METRIC_VALUE("map_partition_gameobjects", uint64(GetObjectsStoreShard(shard).Size<GameObject>()),
                TC_METRIC_TAG("map_id", std::to_string(GetId())),
                TC_METRIC_TAG("partition", std::to_string(shard)));
        }
    }
}

struct ResetNotifier
{
    template<class T>inline void resetNotify(GridRefManager<T> &m)
    {
        for (typename GridRefManager<T>::iterator iter=m.begin(); iter != m.end(); ++iter)
            iter->GetSource()->ResetAllNotifies();
    }
    template<class T> void Visit(GridRefManager<T> &) { }
    void Visit(CreatureMapType &m) { resetNotify<Creature>(m);}
    void Visit(PlayerMapType &m) { resetNotify<Player>(m);}
};

void Map::ProcessRelocationNotifies(const uint32 diff)
{
    for (GridRefManager<NGridType>::iterator i = GridRefManager<NGridType>::begin(); i != GridRefManager<NGridType>::end(); ++i)
    {
        NGridType *grid = i->GetSource();

        if (grid->GetGridState() != GRID_STATE_ACTIVE)
            continue;

        grid->getGridInfoRef()->getRelocationTimer().TUpdate(diff);
        if (!grid->getGridInfoRef()->getRelocationTimer().TPassed())
            continue;

        uint32 gx = grid->getX(), gy = grid->getY();

        CellCoord cell_min(gx*MAX_NUMBER_OF_CELLS, gy*MAX_NUMBER_OF_CELLS);
        CellCoord cell_max(cell_min.x_coord + MAX_NUMBER_OF_CELLS, cell_min.y_coord+MAX_NUMBER_OF_CELLS);

        for (uint32 x = cell_min.x_coord; x < cell_max.x_coord; ++x)
        {
            for (uint32 y = cell_min.y_coord; y < cell_max.y_coord; ++y)
            {
                uint32 cell_id = (y * TOTAL_NUMBER_OF_CELLS_PER_MAP) + x;
                if (!isCellMarkedAnyShard(cell_id))
                    continue;

                CellCoord pair(x, y);
                Cell cell(pair);
                cell.SetNoCreate();

                Trinity::DelayedUnitRelocation cell_relocation(cell, pair, *this, MAX_VISIBILITY_DISTANCE);
                TypeContainerVisitor<Trinity::DelayedUnitRelocation, GridTypeMapContainer  > grid_object_relocation(cell_relocation);
                TypeContainerVisitor<Trinity::DelayedUnitRelocation, WorldTypeMapContainer > world_object_relocation(cell_relocation);
                Visit(cell, grid_object_relocation);
                Visit(cell, world_object_relocation);
            }
        }
    }

    ResetNotifier reset;
    TypeContainerVisitor<ResetNotifier, GridTypeMapContainer >  grid_notifier(reset);
    TypeContainerVisitor<ResetNotifier, WorldTypeMapContainer > world_notifier(reset);
    for (GridRefManager<NGridType>::iterator i = GridRefManager<NGridType>::begin(); i != GridRefManager<NGridType>::end(); ++i)
    {
        NGridType *grid = i->GetSource();

        if (grid->GetGridState() != GRID_STATE_ACTIVE)
            continue;

        if (!grid->getGridInfoRef()->getRelocationTimer().TPassed())
            continue;

        grid->getGridInfoRef()->getRelocationTimer().TReset(diff, m_VisibilityNotifyPeriod);

        uint32 gx = grid->getX(), gy = grid->getY();

        CellCoord cell_min(gx*MAX_NUMBER_OF_CELLS, gy*MAX_NUMBER_OF_CELLS);
        CellCoord cell_max(cell_min.x_coord + MAX_NUMBER_OF_CELLS, cell_min.y_coord+MAX_NUMBER_OF_CELLS);

        for (uint32 x = cell_min.x_coord; x < cell_max.x_coord; ++x)
        {
            for (uint32 y = cell_min.y_coord; y < cell_max.y_coord; ++y)
            {
                uint32 cell_id = (y * TOTAL_NUMBER_OF_CELLS_PER_MAP) + x;
                if (!isCellMarkedAnyShard(cell_id))
                    continue;

                CellCoord pair(x, y);
                Cell cell(pair);
                cell.SetNoCreate();
                Visit(cell, grid_notifier);
                Visit(cell, world_notifier);
            }
        }
    }
}

void Map::RemovePlayerFromMap(Player* player, bool remove)
{
    // Before leaving map, update zone/area for stats
    player->UpdateZone(MAP_INVALID_ZONE, 0);
    sLayerMgr->OnPlayerLeave(GetId(), m_worldLayer);
    sScriptMgr->OnPlayerLeaveMap(this, player);

    GetMultiPersonalPhaseTracker().MarkAllPhasesForDeletion(player->GetGUID());

    player->CombatStop();

    bool const inWorld = player->IsInWorld();
    player->RemoveFromWorld();
    SendRemoveTransports(player);
    SendRemoveMapWideObjects(player);

    if (!inWorld) // if was in world, RemoveFromWorld() called DestroyForNearbyPlayers()
        player->UpdateObjectVisibilityOnDestroy();

    if (player->IsInGrid())
        player->RemoveFromGrid();
    else
        ASSERT(remove); //maybe deleted in logoutplayer when player is not in a map

    if (remove)
        DeleteFromWorld(player);
}

template<class T>
void Map::RemoveFromMap(T *obj, bool remove)
{
    bool const inWorld = obj->IsInWorld() && obj->GetTypeId() >= TYPEID_UNIT && obj->GetTypeId() <= TYPEID_GAMEOBJECT;
    obj->RemoveFromWorld();
    if (obj->isActiveObject())
        RemoveFromActive(obj);

    GetMultiPersonalPhaseTracker().UnregisterTrackedObject(obj);

    if (!inWorld) // if was in world, RemoveFromWorld() called DestroyForNearbyPlayers()
        obj->UpdateObjectVisibilityOnDestroy();

    // MP-083: the only legitimate way to get here without a grid is an object whose AddToMap was deferred to the
    // barrier and which was removed before that replay; it is consumed from _pendingDeferredAdds. Anything else
    // (a double removal) still hits RemoveFromGrid's ASSERT(IsInGrid()), exactly as without partitioning.
    if (obj->IsInGrid() || !ConsumePendingDeferredAdd(obj))
        obj->RemoveFromGrid();

    obj->ResetMap();

    if (remove)
        DeleteFromWorld(obj);
}

template<>
void Map::RemoveFromMap(Transport* obj, bool remove)
{
    if (obj->IsInWorld())
    {
        obj->RemoveFromWorld();

        UpdateData data(GetId());
        if (obj->IsDestroyedObject())
            obj->BuildDestroyUpdateBlock(&data);
        else
            obj->BuildOutOfRangeUpdateBlock(&data);

        WorldPacket packet;
        data.BuildPacket(&packet);
        for (Map::PlayerList::const_iterator itr = GetPlayers().begin(); itr != GetPlayers().end(); ++itr)
        {
            if (itr->GetSource()->GetTransport() != obj && itr->GetSource()->m_visibleTransports.count(obj->GetGUID()))
            {
                itr->GetSource()->SendDirectMessage(&packet);
                itr->GetSource()->m_visibleTransports.erase(obj->GetGUID());
            }
        }
    }

    if (_transportsUpdateIter != _transports.end())
    {
        TransportsContainer::iterator itr = _transports.find(obj);
        if (itr == _transports.end())
            return;
        if (itr == _transportsUpdateIter)
            ++_transportsUpdateIter;
        _transports.erase(itr);
    }
    else
        _transports.erase(obj);

    obj->ResetMap();

    if (remove)
        DeleteFromWorld(obj);
}

template <typename T>
/*static*/ bool Map::CheckGridIntegrity(T* object, bool moved, char const* objType)
{
    Cell const& cur_cell = object->GetCurrentCell();
    Cell xy_cell(object->GetPositionX(), object->GetPositionY());
    if (xy_cell != cur_cell)
    {
        TC_LOG_DEBUG("maps", "{} {} X: {} Y: {} ({}) is in grid[{}, {}]cell[{}, {}] instead of grid[{}, {}]cell[{}, {}]",
            objType, object->GetGUID().ToString(),
            object->GetPositionX(), object->GetPositionY(), (moved ? "final" : "original"),
            cur_cell.GridX(), cur_cell.GridY(), cur_cell.CellX(), cur_cell.CellY(),
            xy_cell.GridX(), xy_cell.GridY(), xy_cell.CellX(), xy_cell.CellY());
        return true;                                        // not crash at error, just output error in debug mode
    }

    return true;
}

void Map::PlayerRelocation(Player* player, float x, float y, float z, float orientation)
{
    ASSERT(player);

    // MP-016: players are serial-only, but a creature vehicle updated by a fan-out worker relocates its player
    // passengers through here. Defer the whole move; drop it if the player changed vehicle before the barrier.
    if (CurrentFanOutShardForThisMap())
    {
        Unit const* vehicleBase = player->GetVehicleBase();
        AddFarSpellCallback([guid = player->GetGUID(), vehicleGuid = vehicleBase ? vehicleBase->GetGUID() : ObjectGuid::Empty,
            x, y, z, orientation](Map* map)
        {
            Player* p = map->GetPlayer(guid);
            if (!p || !p->IsInWorld() || p->IsBeingTeleported())
                return;

            Unit const* base = p->GetVehicleBase();
            if ((base ? base->GetGUID() : ObjectGuid::Empty) != vehicleGuid)
                return;

            map->PlayerRelocation(p, x, y, z, orientation);
            // MP-016: the passenger path resets fall data right after the move; redo it with the position now applied.
            if (!vehicleGuid.IsEmpty())
                p->SetFallInformation(0, p->GetPositionZ());
        });
        return;
    }

    Cell old_cell(player->GetPositionX(), player->GetPositionY());
    Cell new_cell(x, y);

    player->Relocate(x, y, z, orientation);
    if (player->IsVehicle())
        player->GetVehicleKit()->RelocatePassengers();

    // Player-vehicle cross-partition hook (Phase 4, ARGUSCORE_FIXES.md) - PlayerRelocation never
    // reaches MapObjectCellRelocation's boundary-crossing hook at all (Player isn't tracked in
    // _objectsStore, and this function does its own grid move directly, below). A player-driven
    // vehicle's PASSENGERS may still have real bookkeeping to transfer even though the player
    // itself doesn't - gated on an actual grid change (a same-grid cell move can never cross a
    // partition) and on the two grids actually belonging to different partitions (not every grid
    // change crosses one - partitions are unions of whole grids), and on the player being a
    // vehicle base at all. RelocatePassengers() above already recursed into any passengers, so by
    // this point every current passenger has whatever position it's going to have this tick.
    // Phase 7 kill-switch (ARGUSCORE_FIXES.md) - see Map::IsCrossPartition's own comment for why
    // GetShardCount() itself stays untouched.
    if (old_cell.DiffGrid(new_cell) && GetShardCount() > 1 && !sMapPartitionMgr->IsForceDisabled(GetId()) && player->IsVehicle())
    {
        uint32 targetShard = GetPartitionIndexForGrid(new_cell.GridX(), new_cell.GridY());
        if (targetShard != GetPartitionIndexForGrid(old_cell.GridX(), old_cell.GridY()))
        {
            ObjectGuid guid = player->GetGUID();
            AddFarSpellCallback([guid, targetShard](Map* map)
            {
                if (Player* p = map->GetPlayer(guid))
                    map->HandleCrossPartitionTransfer(p, targetShard);
            });
        }
    }

    if (old_cell.DiffGrid(new_cell) || old_cell.DiffCell(new_cell))
    {
        TC_LOG_DEBUG("maps", "Player {} relocation grid[{}, {}]cell[{}, {}]->grid[{}, {}]cell[{}, {}]", player->GetName(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());

        player->RemoveFromGrid();

        if (old_cell.DiffGrid(new_cell))
            EnsureGridLoadedForActiveObject(new_cell, player);

        AddToGrid(player, new_cell);
    }

    player->UpdatePositionData();
    player->UpdateObjectVisibility(false);
}

void Map::CreatureRelocation(Creature* creature, float x, float y, float z, float ang, bool respawnRelocationOnFail)
{
    ASSERT(CheckGridIntegrity(creature, false, "Creature"));

    Cell new_cell(x, y);

    if (!respawnRelocationOnFail && !getNGrid(new_cell.GridX(), new_cell.GridY()))
        return;

    Cell old_cell = creature->GetCurrentCell();
    // delay creature move for grid/cell to grid/cell moves
    if (old_cell.DiffCell(new_cell) || old_cell.DiffGrid(new_cell))
    {
#ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "Creature {} added to moving list from grid[{}, {}]cell[{}, {}] to grid[{}, {}]cell[{}, {}].", creature->GetGUID().ToString(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
#endif
        AddCreatureToMoveList(creature, x, y, z, ang);
        // in diffcell/diffgrid case notifiers called at finishing move creature in Map::MoveAllCreaturesInMoveList
    }
    else
    {
        creature->Relocate(x, y, z, ang);
        if (creature->IsVehicle())
            creature->GetVehicleKit()->RelocatePassengers();
        creature->UpdateObjectVisibility(false);
        creature->UpdatePositionData();
        RemoveCreatureFromMoveList(creature);
    }

    ASSERT(CheckGridIntegrity(creature, true, "Creature"));
}

void Map::GameObjectRelocation(GameObject* go, float x, float y, float z, float orientation, bool respawnRelocationOnFail)
{
    ASSERT(CheckGridIntegrity(go, false, "GameObject"));
    Cell new_cell(x, y);

    if (!respawnRelocationOnFail && !getNGrid(new_cell.GridX(), new_cell.GridY()))
        return;

    Cell old_cell = go->GetCurrentCell();

    // delay creature move for grid/cell to grid/cell moves
    if (old_cell.DiffCell(new_cell) || old_cell.DiffGrid(new_cell))
    {
#ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "GameObject {} added to moving list from grid[{}, {}]cell[{}, {}] to grid[{}, {}]cell[{}, {}].", go->GetGUID().ToString(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
#endif
        AddGameObjectToMoveList(go, x, y, z, orientation);
        // in diffcell/diffgrid case notifiers called at finishing move go in Map::MoveAllGameObjectsInMoveList
    }
    else
    {
        go->Relocate(x, y, z, orientation);
        go->AfterRelocation();
        RemoveGameObjectFromMoveList(go);
    }

    ASSERT(CheckGridIntegrity(go, true, "GameObject"));
}

void Map::DynamicObjectRelocation(DynamicObject* dynObj, float x, float y, float z, float orientation)
{
    ASSERT(CheckGridIntegrity(dynObj, false, "DynamicObject"));
    Cell new_cell(x, y);

    if (!getNGrid(new_cell.GridX(), new_cell.GridY()))
        return;

    Cell old_cell = dynObj->GetCurrentCell();

    // delay creature move for grid/cell to grid/cell moves
    if (old_cell.DiffCell(new_cell) || old_cell.DiffGrid(new_cell))
    {
#ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "GameObject {} added to moving list from grid[{}, {}]cell[{}, {}] to grid[{}, {}]cell[{}, {}].", dynObj->GetGUID().ToString(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
#endif
        AddDynamicObjectToMoveList(dynObj, x, y, z, orientation);
        // in diffcell/diffgrid case notifiers called at finishing move dynObj in Map::MoveAllGameObjectsInMoveList
    }
    else
    {
        dynObj->Relocate(x, y, z, orientation);
        dynObj->UpdatePositionData();
        dynObj->UpdateObjectVisibility(false);
        RemoveDynamicObjectFromMoveList(dynObj);
    }

    ASSERT(CheckGridIntegrity(dynObj, true, "DynamicObject"));
}

void Map::AreaTriggerRelocation(AreaTrigger* at, float x, float y, float z, float orientation)
{
    ASSERT(CheckGridIntegrity(at, false, "AreaTrigger"));
    Cell new_cell(x, y);

    if (!getNGrid(new_cell.GridX(), new_cell.GridY()))
        return;

    Cell old_cell = at->GetCurrentCell();

    // delay areatrigger move for grid/cell to grid/cell moves
    if (old_cell.DiffCell(new_cell) || old_cell.DiffGrid(new_cell))
    {
#ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "AreaTrigger ({}) added to moving list from grid[{}, {}]cell[{}, {}] to grid[{}, {}]cell[{}, {}].", at->GetGUID().ToString(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
#endif
        AddAreaTriggerToMoveList(at, x, y, z, orientation);
        // in diffcell/diffgrid case notifiers called at finishing move at in Map::MoveAllAreaTriggersInMoveList
    }
    else
    {
        at->Relocate(x, y, z, orientation);
        at->UpdateShape();
        at->UpdateObjectVisibility(false);
        RemoveAreaTriggerFromMoveList(at);
    }

    ASSERT(CheckGridIntegrity(at, true, "AreaTrigger"));
}

void Map::AddCreatureToMoveList(Creature* c, float x, float y, float z, float ang)
{
    if (_creatureToMoveLock) //can this happen?
        return;

    // Phase 3 redesign, Stage 2 (ARGUSCORE_FIXES.md) - c->_moveState is per-object, already safe
    // (only the owning shard's thread ever touches this object); only the shared vector's
    // push_back is buffered when called from a fan-out worker thread.
    if (c->_moveState == MAP_OBJECT_CELL_MOVE_NONE)
    {
        if (Optional<uint32> shard = CurrentFanOutShardForThisMap())
            _creaturesToMoveBuffer.Push(*shard, c);
        else
            _creaturesToMove.push_back(c);
    }
    c->SetNewCellPosition(x, y, z, ang);
}

void Map::RemoveCreatureFromMoveList(Creature* c)
{
    if (_creatureToMoveLock) //can this happen?
        return;

    if (c->_moveState == MAP_OBJECT_CELL_MOVE_ACTIVE)
        c->_moveState = MAP_OBJECT_CELL_MOVE_INACTIVE;
}

void Map::AddGameObjectToMoveList(GameObject* go, float x, float y, float z, float ang)
{
    if (_gameObjectsToMoveLock) //can this happen?
        return;

    // Phase 3 redesign, Stage 2 (ARGUSCORE_FIXES.md) - see AddCreatureToMoveList's own comment.
    if (go->_moveState == MAP_OBJECT_CELL_MOVE_NONE)
    {
        if (Optional<uint32> shard = CurrentFanOutShardForThisMap())
            _gameObjectsToMoveBuffer.Push(*shard, go);
        else
            _gameObjectsToMove.push_back(go);
    }
    go->SetNewCellPosition(x, y, z, ang);
}

void Map::RemoveGameObjectFromMoveList(GameObject* go)
{
    if (_gameObjectsToMoveLock) //can this happen?
        return;

    if (go->_moveState == MAP_OBJECT_CELL_MOVE_ACTIVE)
        go->_moveState = MAP_OBJECT_CELL_MOVE_INACTIVE;
}

void Map::AddDynamicObjectToMoveList(DynamicObject* dynObj, float x, float y, float z, float ang)
{
    if (_dynamicObjectsToMoveLock) //can this happen?
        return;

    // Phase 3 redesign, Stage 2 (ARGUSCORE_FIXES.md) - see AddCreatureToMoveList's own comment.
    if (dynObj->_moveState == MAP_OBJECT_CELL_MOVE_NONE)
    {
        if (Optional<uint32> shard = CurrentFanOutShardForThisMap())
            _dynamicObjectsToMoveBuffer.Push(*shard, dynObj);
        else
            _dynamicObjectsToMove.push_back(dynObj);
    }
    dynObj->SetNewCellPosition(x, y, z, ang);
}

void Map::RemoveDynamicObjectFromMoveList(DynamicObject* dynObj)
{
    if (_dynamicObjectsToMoveLock) //can this happen?
        return;

    if (dynObj->_moveState == MAP_OBJECT_CELL_MOVE_ACTIVE)
        dynObj->_moveState = MAP_OBJECT_CELL_MOVE_INACTIVE;
}

void Map::AddAreaTriggerToMoveList(AreaTrigger* at, float x, float y, float z, float ang)
{
    if (_areaTriggersToMoveLock) //can this happen?
        return;

    // Phase 3 redesign, Stage 2 (ARGUSCORE_FIXES.md) - see AddCreatureToMoveList's own comment.
    if (at->_moveState == MAP_OBJECT_CELL_MOVE_NONE)
    {
        if (Optional<uint32> shard = CurrentFanOutShardForThisMap())
            _areaTriggersToMoveBuffer.Push(*shard, at);
        else
            _areaTriggersToMove.push_back(at);
    }
    at->SetNewCellPosition(x, y, z, ang);
}

void Map::RemoveAreaTriggerFromMoveList(AreaTrigger* at)
{
    if (_areaTriggersToMoveLock) //can this happen?
        return;

    if (at->_moveState == MAP_OBJECT_CELL_MOVE_ACTIVE)
        at->_moveState = MAP_OBJECT_CELL_MOVE_INACTIVE;
}

void Map::MoveAllCreaturesInMoveList()
{
    _creatureToMoveLock = true;
    for (std::vector<Creature*>::iterator itr = _creaturesToMove.begin(); itr != _creaturesToMove.end(); ++itr)
    {
        Creature* c = *itr;
        if (c->FindMap() != this) //pet is teleported to another map
            continue;

        if (c->_moveState != MAP_OBJECT_CELL_MOVE_ACTIVE)
        {
            c->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
            continue;
        }

        c->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
        if (!c->IsInWorld())
            continue;

        // do move or do move to respawn or remove creature if previous all fail
        if (CreatureCellRelocation(c, Cell(c->_newPosition.m_positionX, c->_newPosition.m_positionY)))
        {
            // update pos
            c->Relocate(c->_newPosition);
            if (c->IsVehicle())
                c->GetVehicleKit()->RelocatePassengers();
            //CreatureRelocationNotify(c, new_cell, new_cell.cellCoord());
            c->UpdatePositionData();
            c->UpdateObjectVisibility(false);
        }
        else
        {
            // if creature can't be move in new cell/grid (not loaded) move it to repawn cell/grid
            // creature coordinates will be updated and notifiers send
            if (!CreatureRespawnRelocation(c, false))
            {
                // ... or unload (if respawn grid also not loaded)
#ifdef TRINITY_DEBUG
                TC_LOG_DEBUG("maps", "Creature {} cannot be move to unloaded respawn grid.", c->GetGUID().ToString());
#endif
                //AddObjectToRemoveList(Pet*) should only be called in Pet::Remove
                //This may happen when a player just logs in and a pet moves to a nearby unloaded cell
                //To avoid this, we can load nearby cells when player log in
                //But this check is always needed to ensure safety
                /// @todo pets will disappear if this is outside CreatureRespawnRelocation
                //need to check why pet is frequently relocated to an unloaded cell
                if (c->IsPet())
                    ((Pet*)c)->Remove(PET_SAVE_NOT_IN_SLOT, true);
                else
                    AddObjectToRemoveList(c);
            }
        }
    }
    _creaturesToMove.clear();
    _creatureToMoveLock = false;
}

void Map::MoveAllGameObjectsInMoveList()
{
    _gameObjectsToMoveLock = true;
    for (std::vector<GameObject*>::iterator itr = _gameObjectsToMove.begin(); itr != _gameObjectsToMove.end(); ++itr)
    {
        GameObject* go = *itr;
        if (go->FindMap() != this) //transport is teleported to another map
            continue;

        if (go->_moveState != MAP_OBJECT_CELL_MOVE_ACTIVE)
        {
            go->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
            continue;
        }

        go->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
        if (!go->IsInWorld())
            continue;

        // do move or do move to respawn or remove creature if previous all fail
        if (GameObjectCellRelocation(go, Cell(go->_newPosition.m_positionX, go->_newPosition.m_positionY)))
        {
            // update pos
            go->Relocate(go->_newPosition);
            go->AfterRelocation();
        }
        else
        {
            // if GameObject can't be move in new cell/grid (not loaded) move it to repawn cell/grid
            // GameObject coordinates will be updated and notifiers send
            if (!GameObjectRespawnRelocation(go, false))
            {
                // ... or unload (if respawn grid also not loaded)
#ifdef TRINITY_DEBUG
                TC_LOG_DEBUG("maps", "GameObject {} cannot be move to unloaded respawn grid.", go->GetGUID().ToString());
#endif
                AddObjectToRemoveList(go);
            }
        }
    }
    _gameObjectsToMove.clear();
    _gameObjectsToMoveLock = false;
}

void Map::MoveAllDynamicObjectsInMoveList()
{
    _dynamicObjectsToMoveLock = true;
    for (std::vector<DynamicObject*>::iterator itr = _dynamicObjectsToMove.begin(); itr != _dynamicObjectsToMove.end(); ++itr)
    {
        DynamicObject* dynObj = *itr;
        if (dynObj->FindMap() != this) //transport is teleported to another map
            continue;

        if (dynObj->_moveState != MAP_OBJECT_CELL_MOVE_ACTIVE)
        {
            dynObj->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
            continue;
        }

        dynObj->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
        if (!dynObj->IsInWorld())
            continue;

        // do move or do move to respawn or remove creature if previous all fail
        if (DynamicObjectCellRelocation(dynObj, Cell(dynObj->_newPosition.m_positionX, dynObj->_newPosition.m_positionY)))
        {
            // update pos
            dynObj->Relocate(dynObj->_newPosition);
            dynObj->UpdatePositionData();
            dynObj->UpdateObjectVisibility(false);
        }
        else
        {
#ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "DynamicObject {} cannot be moved to unloaded grid.", dynObj->GetGUID().ToString());
#endif
        }
    }

    _dynamicObjectsToMove.clear();
    _dynamicObjectsToMoveLock = false;
}

void Map::MoveAllAreaTriggersInMoveList()
{
    _areaTriggersToMoveLock = true;
    for (std::vector<AreaTrigger*>::iterator itr = _areaTriggersToMove.begin(); itr != _areaTriggersToMove.end(); ++itr)
    {
        AreaTrigger* at = *itr;
        if (at->FindMap() != this) //transport is teleported to another map
            continue;

        if (at->_moveState != MAP_OBJECT_CELL_MOVE_ACTIVE)
        {
            at->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
            continue;
        }

        at->_moveState = MAP_OBJECT_CELL_MOVE_NONE;
        if (!at->IsInWorld())
            continue;

        // do move or do move to respawn or remove creature if previous all fail
        if (AreaTriggerCellRelocation(at, Cell(at->_newPosition.m_positionX, at->_newPosition.m_positionY)))
        {
            // update pos
            at->Relocate(at->_newPosition);
            at->UpdateShape();
            at->UpdateObjectVisibility(false);
        }
        else
        {
#ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "AreaTrigger {} cannot be moved to unloaded grid.", at->GetGUID().ToString());
#endif
        }
    }

    _areaTriggersToMove.clear();
    _areaTriggersToMoveLock = false;
}

template <typename T>
void Map::EnqueueCrossPartitionTransferIfNeeded(T* object, Cell const& new_cell)
{
    // Phase 7 kill-switch (ARGUSCORE_FIXES.md) - see Map::IsCrossPartition's own comment for why
    // GetShardCount() itself stays untouched.
    if (GetShardCount() <= 1 || sMapPartitionMgr->IsForceDisabled(GetId()))
        return;

    uint32 targetShard = GetPartitionIndexForGrid(new_cell.GridX(), new_cell.GridY());
    if (targetShard == ShardOf(object))
        return;

    ObjectGuid guid = object->GetGUID();
    AddFarSpellCallback([guid, targetShard](Map* map)
    {
        WorldObject* obj = ObjectAccessor::GetWorldObject(map, guid);
        if (!obj || !obj->IsInWorld())
            return;

        map->HandleCrossPartitionTransfer(obj, targetShard);
    });
}

template <typename T>
bool Map::MapObjectCellRelocation(T* object, Cell new_cell, [[maybe_unused]] char const* objType)
{
    Cell const& old_cell = object->GetCurrentCell();
    if (!old_cell.DiffGrid(new_cell))                       // in same grid
    {
        // if in same cell then none do
        if (old_cell.DiffCell(new_cell))
        {
#ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "{} {} moved in grid[{}, {}] from cell[{}, {}] to cell[{}, {}].", objType, object->GetGUID().ToString(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.CellX(), new_cell.CellY());
#endif

            object->RemoveFromGrid();
            AddToGrid(object, new_cell);
        }
        else
        {
#ifdef TRINITY_DEBUG
            TC_LOG_DEBUG("maps", "{} {} moved in same grid[{}, {}]cell[{}, {}].", objType, object->GetGUID().ToString(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY());
#endif
        }

        return true;
    }

    // in diff. grids but active creature
    if (object->isActiveObject())
    {
        EnsureGridLoadedForActiveObject(new_cell, object);

#ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "Active {} {} moved from grid[{}, {}]cell[{}, {}] to grid[{}, {}]cell[{}, {}].", objType, object->GetGUID().ToString(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
#endif

        object->RemoveFromGrid();
        AddToGrid(object, new_cell);

        EnqueueCrossPartitionTransferIfNeeded(object, new_cell);
        return true;
    }

    if (Creature* c = object->ToCreature())
        if (c->GetCharmerOrOwnerGUID().IsPlayer())
            EnsureGridLoaded(new_cell);

    // in diff. loaded grid normal object
    if (IsGridLoaded(GridCoord(new_cell.GridX(), new_cell.GridY())))
    {
#ifdef TRINITY_DEBUG
        TC_LOG_DEBUG("maps", "{} {} moved from grid[{}, {}]cell[{}, {}] to grid[{}, {}]cell[{}, {}].", objType, object->GetGUID().ToString(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
#endif

        object->RemoveFromGrid();
        EnsureGridCreated(GridCoord(new_cell.GridX(), new_cell.GridY()));
        AddToGrid(object, new_cell);

        EnqueueCrossPartitionTransferIfNeeded(object, new_cell);
        return true;
    }

    // fail to move: normal object attempt move to unloaded grid
#ifdef TRINITY_DEBUG
    TC_LOG_DEBUG("maps", "{} {} attempted to move from grid[{}, {}]cell[{}, {}] to unloaded grid[{}, {}]cell[{}, {}].", objType, object->GetGUID().ToString(), old_cell.GridX(), old_cell.GridY(), old_cell.CellX(), old_cell.CellY(), new_cell.GridX(), new_cell.GridY(), new_cell.CellX(), new_cell.CellY());
#endif
    return false;
}

bool Map::CreatureCellRelocation(Creature* c, Cell new_cell)
{
    return MapObjectCellRelocation(c, new_cell, "Creature");
}

bool Map::GameObjectCellRelocation(GameObject* go, Cell new_cell)
{
    return MapObjectCellRelocation(go, new_cell, "GameObject");
}

bool Map::DynamicObjectCellRelocation(DynamicObject* go, Cell new_cell)
{
    return MapObjectCellRelocation(go, new_cell, "DynamicObject");
}

bool Map::AreaTriggerCellRelocation(AreaTrigger* at, Cell new_cell)
{
    return MapObjectCellRelocation(at, new_cell, "AreaTrigger");
}

bool Map::CreatureRespawnRelocation(Creature* c, bool diffGridOnly)
{
    float resp_x, resp_y, resp_z, resp_o;
    c->GetRespawnPosition(resp_x, resp_y, resp_z, &resp_o);
    Cell resp_cell(resp_x, resp_y);

    //creature will be unloaded with grid
    if (diffGridOnly && !c->GetCurrentCell().DiffGrid(resp_cell))
        return true;

    c->CombatStop();
    c->GetMotionMaster()->Clear();

#ifdef TRINITY_DEBUG
    TC_LOG_DEBUG("maps", "Creature {} moved from grid[{}, {}]cell[{}, {}] to respawn grid[{}, {}]cell[{}, {}].", c->GetGUID().ToString(), c->GetCurrentCell().GridX(), c->GetCurrentCell().GridY(), c->GetCurrentCell().CellX(), c->GetCurrentCell().CellY(), resp_cell.GridX(), resp_cell.GridY(), resp_cell.CellX(), resp_cell.CellY());
#endif

    // teleport it to respawn point (like normal respawn if player see)
    if (CreatureCellRelocation(c, resp_cell))
    {
        c->Relocate(resp_x, resp_y, resp_z, resp_o);
        c->GetMotionMaster()->Initialize(); // prevent possible problems with default move generators
        //CreatureRelocationNotify(c, resp_cell, resp_cell.GetCellCoord());
        c->UpdatePositionData();
        c->UpdateObjectVisibility(false);
        return true;
    }

    return false;
}

bool Map::GameObjectRespawnRelocation(GameObject* go, bool diffGridOnly)
{
    float resp_x, resp_y, resp_z, resp_o;
    go->GetRespawnPosition(resp_x, resp_y, resp_z, &resp_o);
    Cell resp_cell(resp_x, resp_y);

    //GameObject will be unloaded with grid
    if (diffGridOnly && !go->GetCurrentCell().DiffGrid(resp_cell))
        return true;

#ifdef TRINITY_DEBUG
    TC_LOG_DEBUG("maps", "GameObject {} moved from grid[{}, {}]cell[{}, {}] to respawn grid[{}, {}]cell[{}, {}].", go->GetGUID().ToString(), go->GetCurrentCell().GridX(), go->GetCurrentCell().GridY(), go->GetCurrentCell().CellX(), go->GetCurrentCell().CellY(), resp_cell.GridX(), resp_cell.GridY(), resp_cell.CellX(), resp_cell.CellY());
#endif

    // teleport it to respawn point (like normal respawn if player see)
    if (GameObjectCellRelocation(go, resp_cell))
    {
        go->Relocate(resp_x, resp_y, resp_z, resp_o);
        go->UpdatePositionData();
        go->UpdateObjectVisibility(false);
        return true;
    }

    return false;
}

bool Map::UnloadGrid(NGridType& ngrid, bool unloadAll)
{
    const uint32 x = ngrid.getX();
    const uint32 y = ngrid.getY();

    {
        if (!unloadAll)
        {
            //pets, possessed creatures (must be active), transport passengers
            if (ngrid.HasWorldObjectsInNGrid<Creature>())
                return false;

            if (ActiveObjectsNearGrid(ngrid))
                return false;
        }

        TC_LOG_DEBUG("maps", "Unloading grid[{}, {}] for map {}", x, y, GetId());

        if (!unloadAll)
        {
            // Finish creature moves, remove and delete all creatures with delayed remove before moving to respawn grids
            // Must know real mob position before move
            MoveAllCreaturesInMoveList();
            MoveAllGameObjectsInMoveList();
            MoveAllAreaTriggersInMoveList();

            // move creatures to respawn grids if this is diff.grid or to remove list
            ObjectGridEvacuator worker;
            TypeContainerVisitor<ObjectGridEvacuator, GridTypeMapContainer> visitor(worker);
            ngrid.VisitAllGrids(visitor);

            // Finish creature moves, remove and delete all creatures with delayed remove before unload
            MoveAllCreaturesInMoveList();
            MoveAllGameObjectsInMoveList();
            MoveAllAreaTriggersInMoveList();
        }

        {
            ObjectGridCleaner worker;
            TypeContainerVisitor<ObjectGridCleaner, GridTypeMapContainer> visitor(worker);
            ngrid.VisitAllGrids(visitor);
        }

        RemoveAllObjectsInRemoveList();

        // After removing all objects from the map, purge empty tracked phases
        GetMultiPersonalPhaseTracker().UnloadGrid(ngrid);

        {
            ObjectGridUnloader worker;
            TypeContainerVisitor<ObjectGridUnloader, GridTypeMapContainer> visitor(worker);
            ngrid.VisitAllGrids(visitor);
        }

        ASSERT(i_objectsToRemove.empty());

        delete &ngrid;
        setNGrid(nullptr, x, y);
    }
    int gx = (MAX_NUMBER_OF_GRIDS - 1) - x;
    int gy = (MAX_NUMBER_OF_GRIDS - 1) - y;

    m_terrain->UnloadMap(gx, gy);

    TC_LOG_DEBUG("maps", "Unloading grid[{}, {}] for map {} finished", x, y, GetId());
    return true;
}

void Map::RemoveAllPlayers()
{
    if (HavePlayers())
    {
        for (MapRefManager::iterator itr = m_mapRefManager.begin(); itr != m_mapRefManager.end(); ++itr)
        {
            Player* player = itr->GetSource();
            if (!player->IsBeingTeleportedFar())
            {
                // this is happening for bg
                TC_LOG_ERROR("maps", "Map::UnloadAll: player {} is still in map {} during unload, this should not happen!", player->GetName(), GetId());
                player->TeleportTo(player->m_homebind);
            }
        }
    }
}

void Map::UnloadAll()
{
    // clear all delayed moves, useless anyway do this moves before map unload.
    _creaturesToMove.clear();
    _gameObjectsToMove.clear();

    for (GridRefManager<NGridType>::iterator i = GridRefManager<NGridType>::begin(); i != GridRefManager<NGridType>::end();)
    {
        NGridType &grid(*i->GetSource());
        ++i;
        UnloadGrid(grid, true);       // deletes the grid and removes it from the GridRefManager
    }

    for (TransportsContainer::iterator itr = _transports.begin(); itr != _transports.end();)
    {
        Transport* transport = *itr;
        ++itr;

        RemoveFromMap<Transport>(transport, true);
    }

    for (auto& cellCorpsePair : _corpsesByCell)
    {
        for (Corpse* corpse : cellCorpsePair.second)
        {
            corpse->RemoveFromWorld();
            corpse->ResetMap();
            delete corpse;
        }
    }

    _corpsesByCell.clear();
    _corpsesByPlayer.clear();
    _corpseBones.clear();
}

std::shared_lock<std::shared_mutex> Map::LockDynamicTreeForRead() const
{
    // MP-012: tree queries rebalance dirty nodes lazily, i.e. they write. Single-shard maps are single-threaded and
    // keep that behaviour unlocked; partitioned maps rebalance under the write lock first so queries only read.
    if (GetShardCount() <= 1)
        return {};

    for (;;)
    {
        std::shared_lock<std::shared_mutex> readLock(_dynamicTreeLock);
        if (_dynamicTree.isBalanced())
            return readLock;

        readLock.unlock();
        std::unique_lock<std::shared_mutex> writeLock(_dynamicTreeLock);
        _dynamicTree.balance();
    }
}

void Map::GetFullTerrainStatusForPosition(PhaseShift const& phaseShift, float x, float y, float z, PositionFullTerrainStatus& data,
    Optional<map_liquidHeaderTypeFlags> reqLiquidType, float collisionHeight)
{
    std::shared_lock<std::shared_mutex> lock = LockDynamicTreeForRead();
    m_terrain->GetFullTerrainStatusForPosition(phaseShift, GetId(), x, y, z, data, reqLiquidType, collisionHeight, &_dynamicTree);
}

ZLiquidStatus Map::GetLiquidStatus(PhaseShift const& phaseShift, float x, float y, float z, Optional<map_liquidHeaderTypeFlags> ReqLiquidType, LiquidData* data,
    float collisionHeight)
{
    return m_terrain->GetLiquidStatus(phaseShift, GetId(), x, y, z, ReqLiquidType, data, collisionHeight);
}

uint32 Map::GetAreaId(PhaseShift const& phaseShift, float x, float y, float z)
{
    std::shared_lock<std::shared_mutex> lock = LockDynamicTreeForRead();
    return m_terrain->GetAreaId(phaseShift, GetId(), x, y, z, &_dynamicTree);
}

uint32 Map::GetZoneId(PhaseShift const& phaseShift, float x, float y, float z)
{
    std::shared_lock<std::shared_mutex> lock = LockDynamicTreeForRead();
    return m_terrain->GetZoneId(phaseShift, GetId(), x, y, z, &_dynamicTree);
}

void Map::GetZoneAndAreaId(PhaseShift const& phaseShift, uint32& zoneid, uint32& areaid, float x, float y, float z)
{
    std::shared_lock<std::shared_mutex> lock = LockDynamicTreeForRead();
    return m_terrain->GetZoneAndAreaId(phaseShift, GetId(), zoneid, areaid, x, y, z, &_dynamicTree);
}

float Map::GetMinHeight(PhaseShift const& phaseShift, float x, float y)
{
    return m_terrain->GetMinHeight(phaseShift, GetId(), x, y);
}

float Map::GetGridHeight(PhaseShift const& phaseShift, float x, float y)
{
    return m_terrain->GetGridHeight(phaseShift, GetId(), x, y);
}

float Map::GetStaticHeight(PhaseShift const& phaseShift, float x, float y, float z, bool checkVMap, float maxSearchDist)
{
    return m_terrain->GetStaticHeight(phaseShift, GetId(), x, y, z, checkVMap, maxSearchDist);
}

float Map::GetWaterLevel(PhaseShift const& phaseShift, float x, float y)
{
    return m_terrain->GetWaterLevel(phaseShift, GetId(), x, y);
}

bool Map::IsInWater(PhaseShift const& phaseShift, float x, float y, float z, LiquidData* data)
{
    return m_terrain->IsInWater(phaseShift, GetId(), x, y, z, data);
}

bool Map::IsUnderWater(PhaseShift const& phaseShift, float x, float y, float z)
{
    return m_terrain->IsUnderWater(phaseShift, GetId(), x, y, z);
}

float Map::GetWaterOrGroundLevel(PhaseShift const& phaseShift, float x, float y, float z, float* ground, bool swim, float collisionHeight)
{
    std::shared_lock<std::shared_mutex> lock = LockDynamicTreeForRead();
    return m_terrain->GetWaterOrGroundLevel(phaseShift, GetId(), x, y, z, ground, swim, collisionHeight, &_dynamicTree);
}

bool Map::isInLineOfSight(PhaseShift const& phaseShift, float x1, float y1, float z1, float x2, float y2, float z2, LineOfSightChecks checks, VMAP::ModelIgnoreFlags ignoreFlags) const
{
    if ((checks & LINEOFSIGHT_CHECK_VMAP)
      && !VMAP::VMapFactory::createOrGetVMapManager()->isInLineOfSight(PhasingHandler::GetTerrainMapId(phaseShift, GetId(), m_terrain.get(), x1, y1), x1, y1, z1, x2, y2, z2, ignoreFlags))
        return false;
    if (sWorld->getBoolConfig(CONFIG_CHECK_GOBJECT_LOS) && (checks & LINEOFSIGHT_CHECK_GOBJECT))
    {
        // Phase 3 redesign, Stage 4 (ARGUSCORE_FIXES.md) - see _dynamicTreeLock's own comment.
        std::shared_lock<std::shared_mutex> lock = LockDynamicTreeForRead();
        if (!_dynamicTree.isInLineOfSight({ x1, y1, z1 }, { x2, y2, z2 }, phaseShift))
            return false;
    }
    return true;
}

bool Map::getObjectHitPos(PhaseShift const& phaseShift, float x1, float y1, float z1, float x2, float y2, float z2, float& rx, float& ry, float& rz, float modifyDist)
{
    G3D::Vector3 startPos(x1, y1, z1);
    G3D::Vector3 dstPos(x2, y2, z2);

    G3D::Vector3 resultPos;
    // Phase 3 redesign, Stage 4 (ARGUSCORE_FIXES.md) - see _dynamicTreeLock's own comment.
    bool result;
    {
        std::shared_lock<std::shared_mutex> lock = LockDynamicTreeForRead();
        result = _dynamicTree.getObjectHitPos(startPos, dstPos, resultPos, modifyDist, phaseShift);
    }

    rx = resultPos.x;
    ry = resultPos.y;
    rz = resultPos.z;
    return result;
}

TransferAbortParams Map::PlayerCannotEnter(uint32 mapid, Player* player)
{
    MapEntry const* entry = sMapStore.LookupEntry(mapid);
    if (!entry)
        return TRANSFER_ABORT_MAP_NOT_ALLOWED;

    if (!entry->IsDungeon())
        return TRANSFER_ABORT_NONE;

    Difficulty targetDifficulty = player->GetDifficultyID(entry);
    // Get the highest available difficulty if current setting is higher than the instance allows
    MapDifficultyEntry const* mapDiff = sDB2Manager.GetDownscaledMapDifficultyData(mapid, targetDifficulty);
    if (!mapDiff)
        return TRANSFER_ABORT_DIFFICULTY;

    //Bypass checks for GMs
    if (player->IsGameMaster())
        return TRANSFER_ABORT_NONE;

    //Other requirements
    {
        TransferAbortParams params(TRANSFER_ABORT_NONE);
        if (!player->Satisfy(sObjectMgr->GetAccessRequirement(mapid, targetDifficulty), mapid, &params, true))
            return params;
    }

    Group* group = player->GetGroup();
    if (entry->IsRaid() && entry->Expansion() >= sWorld->getIntConfig(CONFIG_EXPANSION)) // can only enter in a raid group but raids from old expansion don't need a group
        if ((!group || !group->isRaidGroup()) && !sWorld->getBoolConfig(CONFIG_INSTANCE_IGNORE_RAID))
            return TRANSFER_ABORT_NEED_GROUP;

    if (entry->Instanceable())
    {
        //Get instance where player's group is bound & its map
        uint32 instanceIdToCheck = sMapMgr->FindInstanceIdForPlayer(mapid, player);
        if (Map* boundMap = sMapMgr->FindMap(mapid, instanceIdToCheck))
            if (TransferAbortParams denyReason = boundMap->CannotEnter(player))
                return denyReason;

        // players are only allowed to enter 10 instances per hour
        if (!entry->GetFlags2().HasFlag(MapFlags2::IgnoreInstanceFarmLimit) && entry->IsDungeon() && !player->CheckInstanceCount(instanceIdToCheck) && !player->isDead())
            return TRANSFER_ABORT_TOO_MANY_INSTANCES;
    }

    return TRANSFER_ABORT_NONE;
}

char const* Map::GetMapName() const
{
    return i_mapEntry->MapName[sWorld->GetDefaultDbcLocale()];
}

void Map::SendInitSelf(Player* player)
{
    TC_LOG_DEBUG("maps", "Creating player data for himself {}", player->GetGUID().ToString());

    UpdateData data(player->GetMapId());

    // attach to player data current transport data
    if (Transport* transport = dynamic_cast<Transport*>(player->GetTransport()))
    {
        transport->BuildCreateUpdateBlockForPlayer(&data, player);
        player->m_visibleTransports.insert(transport->GetGUID());
    }

    // build data for self presence in world at own client (one time for map)
    player->BuildCreateUpdateBlockForPlayer(&data, player);

    // build other passengers at transport also (they always visible and marked as visible and will not send at visibility update at add to map
    if (Transport* transport = dynamic_cast<Transport*>(player->GetTransport()))
        for (WorldObject* passenger : transport->GetPassengers())
            if (player != passenger && player->HaveAtClient(passenger))
                passenger->BuildCreateUpdateBlockForPlayer(&data, player);

    WorldPacket packet;
    data.BuildPacket(&packet);
    player->SendDirectMessage(&packet);

    // client will respond to SMSG_UPDATE_OBJECT that contains ThisIsYou = true with CMSG_MOVE_INIT_ACTIVE_MOVER_COMPLETE
    player->GetSession()->RegisterTimeSync(WorldSession::SPECIAL_INIT_ACTIVE_MOVER_TIME_SYNC_COUNTER);
}

void Map::SendInitTransports(Player* player)
{
    // Hack to send out transports
    UpdateData transData(GetId());
    for (Transport* transport : _transports)
    {
        if (transport->IsInWorld() && transport != player->GetTransport() && player->InSamePhase(transport))
        {
            transport->BuildCreateUpdateBlockForPlayer(&transData, player);
            player->m_visibleTransports.insert(transport->GetGUID());
        }
    }

    if (!transData.HasData())
        return;

    WorldPacket packet;
    transData.BuildPacket(&packet);
    player->SendDirectMessage(&packet);
}

void Map::SendRemoveTransports(Player* player)
{
    // Hack to send out transports
    UpdateData transData(player->GetMapId());
    for (Transport* transport : _transports)
    {
        if (player->m_visibleTransports.count(transport->GetGUID()) && transport != player->GetTransport())
        {
            transport->BuildOutOfRangeUpdateBlock(&transData);
            player->m_visibleTransports.erase(transport->GetGUID());
        }
    }

    if (!transData.HasData())
        return;

    WorldPacket packet;
    transData.BuildPacket(&packet);
    player->SendDirectMessage(&packet);
}

void Map::LoadMapWideGameObjects()
{
    std::vector<ObjectGuid::LowType> const* spawnIds = sObjectMgr->GetMapWideGameObjectSpawns(GetId());
    if (!spawnIds)
        return;

    // the grid load spawns them; being active they keep that grid loaded
    for (ObjectGuid::LowType spawnId : *spawnIds)
        if (GameObjectData const* data = sObjectMgr->GetGameObjectData(spawnId))
            LoadGrid(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY());
}

void Map::AddMapWideGameObject(GameObject* gameObject)
{
    {
        std::unique_lock<std::shared_mutex> lock(_mapWideGameObjectsLock);
        if (!_mapWideGameObjects.insert(gameObject).second)
            return;
    }

    // Sending it writes every player's set: on a fan-out worker that waits for the serial barrier, where the object is
    // found again by GUID (it may have left the world by then)
    auto sendToPlayers = [guid = gameObject->GetGUID()](Map* map)
    {
        GameObject* mapWide = map->GetGameObject(guid);
        if (!mapWide || !mapWide->IsInWorld())
            return;

        for (MapReference const& playerReference : map->GetPlayers())
        {
            Player* player = playerReference.GetSource();
            if (!player->IsInWorld() || !player->CanSeeOrDetect(mapWide, { .DistanceCheck = false }))
                continue;

            if (!player->InsertVisibleMapWideObject(guid))
                continue;

            UpdateData data(map->GetId());
            mapWide->BuildCreateUpdateBlockForPlayer(&data, player);
            WorldPacket packet;
            data.BuildPacket(&packet);
            player->SendDirectMessage(&packet);
        }
    };

    if (IsAnyFanOutInProgressOnThisThread())
        AddFarSpellCallback(std::move(sendToPlayers));
    else
        sendToPlayers(this);
}

void Map::RemoveMapWideGameObject(GameObject* gameObject)
{
    {
        std::unique_lock<std::shared_mutex> lock(_mapWideGameObjectsLock);
        if (!_mapWideGameObjects.erase(gameObject))
            return;
    }

    UpdateData data(GetId());
    if (gameObject->IsDestroyedObject())
        gameObject->BuildDestroyUpdateBlock(&data);
    else
        gameObject->BuildOutOfRangeUpdateBlock(&data);

    WorldPacket packet;
    data.BuildPacket(&packet);

    // As for the add: other players' sets are written at the serial barrier; the object may be gone by then, so the
    // packet is built now and only its GUID is kept
    auto removeFromPlayers = [guid = gameObject->GetGUID(), packet = std::move(packet)](Map* map)
    {
        for (MapReference const& playerReference : map->GetPlayers())
            if (playerReference.GetSource()->EraseVisibleMapWideObject(guid))
                playerReference.GetSource()->SendDirectMessage(&packet);
    };

    if (IsAnyFanOutInProgressOnThisThread())
        AddFarSpellCallback(std::move(removeFromPlayers));
    else
        removeFromPlayers(this);
}

bool Map::HasMapWideGameObjects() const
{
    std::shared_lock<std::shared_mutex> lock(_mapWideGameObjectsLock);
    return !_mapWideGameObjects.empty();
}

// Runs in the player's own visibility pass and only writes the player's own set
void Map::SendUpdateMapWideVisibility(Player* player)
{
    UpdateData data(GetId());
    {
        std::shared_lock<std::shared_mutex> lock(_mapWideGameObjectsLock);
        for (GameObject* gameObject : _mapWideGameObjects)
        {
            if (!gameObject->IsInWorld())
                continue;

            // no distance check, but phasing and visibility conditions (conditions source 32) still apply
            if (player->CanSeeOrDetect(gameObject, { .DistanceCheck = false }))
            {
                if (player->InsertVisibleMapWideObject(gameObject->GetGUID()))
                    gameObject->BuildCreateUpdateBlockForPlayer(&data, player);
            }
            else if (player->EraseVisibleMapWideObject(gameObject->GetGUID()))
                gameObject->BuildOutOfRangeUpdateBlock(&data);
        }
    }

    if (!data.HasData())
        return;

    WorldPacket packet;
    data.BuildPacket(&packet);
    player->SendDirectMessage(&packet);
}

void Map::SendRemoveMapWideObjects(Player* player)
{
    // A layer migration keeps the client's objects (see AddPlayerToMap): forget them here without telling the client,
    // so the object is not taken from under the player, and the new layer's forced visibility pass sends them again
    if (player->GetTeleportOptions() & TELE_TO_LAYER_MIGRATION)
    {
        player->ClearVisibleMapWideObjects();
        return;
    }

    UpdateData data(player->GetMapId());
    {
        std::shared_lock<std::shared_mutex> lock(_mapWideGameObjectsLock);
        for (GameObject* gameObject : _mapWideGameObjects)
            if (player->EraseVisibleMapWideObject(gameObject->GetGUID()))
                gameObject->BuildOutOfRangeUpdateBlock(&data);
    }

    player->ClearVisibleMapWideObjects();

    if (!data.HasData())
        return;

    WorldPacket packet;
    data.BuildPacket(&packet);
    player->SendDirectMessage(&packet);
}

void Map::SendUpdateTransportVisibility(Player* player)
{
    // Hack to send out transports
    UpdateData transData(player->GetMapId());
    for (Transport* transport : _transports)
    {
        if (!transport->IsInWorld())
            continue;

        auto transportItr = player->m_visibleTransports.find(transport->GetGUID());
        if (player->InSamePhase(transport))
        {
            if (transportItr == player->m_visibleTransports.end())
            {
                transport->BuildCreateUpdateBlockForPlayer(&transData, player);
                player->m_visibleTransports.insert(transport->GetGUID());
            }
        }
        else if (transportItr != player->m_visibleTransports.end())
        {
            transport->BuildOutOfRangeUpdateBlock(&transData);
            player->m_visibleTransports.erase(transportItr);
        }
    }

    if (!transData.HasData())
        return;

    WorldPacket packet;
    transData.BuildPacket(&packet);
    player->GetSession()->SendPacket(&packet);
}

inline void Map::setNGrid(NGridType *grid, uint32 x, uint32 y)
{
    if (x >= MAX_NUMBER_OF_GRIDS || y >= MAX_NUMBER_OF_GRIDS)
    {
        TC_LOG_ERROR("maps", "map::setNGrid() Invalid grid coordinates found: {}, {}!", x, y);
        ABORT();
    }
    i_grids[x][y] = grid;
}

void Map::SendObjectUpdates()
{
    UpdateDataMapType update_players;

    while (!_updateObjects.empty())
    {
        Object* obj = *_updateObjects.begin();
        ASSERT(obj->IsInWorld());
        _updateObjects.erase(_updateObjects.begin());
        obj->BuildUpdate(update_players);
    }

    WorldPacket packet;                                     // here we allocate a std::vector with a size of 0x10000
    for (UpdateDataMapType::iterator iter = update_players.begin(); iter != update_players.end(); ++iter)
    {
        iter->second.BuildPacket(&packet);
        iter->first->SendDirectMessage(&packet);
        packet.clear();                                     // clean the string
    }
}

// CheckRespawn MUST do one of the following:
//  -) return true
//  -) set info->respawnTime to zero, which indicates the respawn time should be deleted (and will never be processed again without outside intervention)
//  -) set info->respawnTime to a new respawn time, which must be strictly GREATER than the current time (GameTime::GetGameTime())
bool Map::CheckRespawn(RespawnInfo* info)
{
    SpawnData const* data = sObjectMgr->GetSpawnData(info->type, info->spawnId);
    ASSERT(data, "Invalid respawn info with type %u, spawnID " UI64FMTD " in respawn queue.", info->type, info->spawnId);

    // First, check if this creature's spawn group is inactive
    if (!IsSpawnGroupActive(data->spawnGroupData->groupId))
    {
        info->respawnTime = 0;
        return false;
    }

    // Next, check if there's already an instance of this object that would block the respawn
    bool alreadyExists = false;
    switch (info->type)
    {
        case SPAWN_TYPE_CREATURE:
        {
            // escort check for creatures only (if the world config boolean is set)
            bool const isEscort = (sWorld->getBoolConfig(CONFIG_RESPAWN_DYNAMIC_ESCORTNPC) && data->spawnGroupData->flags & SPAWNGROUP_FLAG_ESCORTQUESTNPC);

            for (Creature* creature : GetCreaturesBySpawnId(info->spawnId))
            {
                if (!creature->IsAlive())
                    continue;
                // escort NPCs are allowed to respawn as long as all other instances are already escorting
                if (isEscort && creature->IsEscorted())
                    continue;
                alreadyExists = true;
                break;
            }
            break;
        }
        case SPAWN_TYPE_GAMEOBJECT:
            // gameobject check is simpler - they cannot be dead or escorting
            if (!GetGameObjectsBySpawnId(info->spawnId).empty())
                alreadyExists = true;
            break;
        default:
            ABORT_MSG("Invalid spawn type %u with spawnId " UI64FMTD " on map %u", uint32(info->type), info->spawnId, GetId());
            return true;
    }
    if (alreadyExists)
    {
        info->respawnTime = 0;
        return false;
    }

    // next, check linked respawn time
    ObjectGuid thisGUID = info->type == SPAWN_TYPE_GAMEOBJECT
        ? ObjectGuid::Create<HighGuid::GameObject>(GetId(), info->entry, info->spawnId)
        : ObjectGuid::Create<HighGuid::Creature>(GetId(), info->entry, info->spawnId);
    if (time_t linkedTime = GetLinkedRespawnTime(thisGUID))
    {
        time_t now = GameTime::GetGameTime();
        time_t respawnTime;
        if (linkedTime == std::numeric_limits<time_t>::max())
            respawnTime = linkedTime;
        else if (sObjectMgr->GetLinkedRespawnGuid(thisGUID) == thisGUID) // never respawn, save "something" in DB
            respawnTime = now + WEEK;
        else // set us to check again shortly after linked unit
            respawnTime = std::max<time_t>(now, linkedTime) + urand(5, 15);
        info->respawnTime = respawnTime;
        return false;
    }
    // everything ok, let's spawn
    return true;
}

void Map::Respawn(RespawnInfo* info, CharacterDatabaseTransaction dbTrans)
{
    // Stage 9 follow-up fix (ARGUSCORE_FIXES.md, independent review finding) - mutates the
    // per-shard _respawnTimes[shard] boost heap directly (::increase) with no defer guard at all,
    // unlike its siblings AddRespawnInfo/DeleteRespawnInfo/UnloadAllRespawnInfos, which all have
    // one - reachable from ordinary Creature::Respawn()/GameObject::Respawn() AI/script code.
    // Raw RespawnInfo* is NOT safe to capture across a defer (same dangling-pointer class
    // DeleteRespawnInfo's own Stage 8 fix closed - UnloadAllRespawnInfos could free it in the
    // meantime), so this reuses the existing Respawn(SpawnObjectType, ObjectGuid::LowType, ...)
    // overload (Map.h) as the replay target instead of hand-rolling another re-lookup: it already
    // does a fresh GetRespawnInfo(type, spawnId) call and no-ops if nothing comes back, exactly
    // the "look up current state, don't trust a stale decision" idiom this whole pattern uses.
    if (CurrentFanOutShardForThisMap())
    {
        SpawnObjectType type = info->type;
        ObjectGuid::LowType spawnId = info->spawnId;
        AddFarSpellCallback([type, spawnId, dbTrans](Map* map) { map->Respawn(type, spawnId, dbTrans); });
        return;
    }

    if (info->respawnTime <= GameTime::GetGameTime())
        return;
    info->respawnTime = GameTime::GetGameTime();
    _respawnTimes[GetPartitionIndexForSpawnId(info->type, info->spawnId)]->increase(static_cast<RespawnInfoWithHandle*>(info)->handle);
    SaveRespawnInfoDB(*info, dbTrans);
}

size_t Map::DespawnAll(SpawnObjectType type, ObjectGuid::LowType spawnId)
{
    std::vector<WorldObject*> toUnload;
    switch (type)
    {
        case SPAWN_TYPE_CREATURE:
            for (Creature* creature : GetCreaturesBySpawnId(spawnId))
                toUnload.push_back(creature);
            break;
        case SPAWN_TYPE_GAMEOBJECT:
            for (GameObject* go : GetGameObjectsBySpawnId(spawnId))
                toUnload.push_back(go);
            break;
        default:
            break;
    }

    for (WorldObject* o : toUnload)
        AddObjectToRemoveList(o);

    return toUnload.size();
}

bool Map::AddRespawnInfo(RespawnInfo const& info)
{
    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - real heap-handle allocation (boost heap
    // push via _respawnTimes[shard]) plus a conditional recursive DeleteRespawnInfo call, not a
    // plain container push - defer the whole call. RespawnInfo is a small plain-data struct,
    // cheap to capture by value; the bool return (and the "existing" conflict-resolution this
    // performs) become meaningless synchronously once deferred - same documented, accepted shape
    // as Stage 1's AddToMap defer. MP-018: Map::SaveRespawnTime does use the return value, so it
    // defers itself as a whole and never reaches this branch; nothing else calls this on a worker.
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([info](Map* map) { map->AddRespawnInfo(info); });
        return false;
    }

    if (!info.spawnId)
    {
        TC_LOG_ERROR("maps", "Attempt to insert respawn info for zero spawn id (type {})", uint32(info.type));
        return false;
    }

    uint32 shard = GetPartitionIndexForSpawnId(info.type, info.spawnId);
    RespawnInfoMap* bySpawnIdMap = GetRespawnMapForType(info.type, shard);
    if (!bySpawnIdMap)
        return false;

    // check if we already have the maximum possible number of respawns scheduled
    if (SpawnData::TypeHasData(info.type))
    {
        auto it = bySpawnIdMap->find(info.spawnId);
        if (it != bySpawnIdMap->end()) // spawnid already has a respawn scheduled
        {
            RespawnInfo* const existing = it->second;
            if (info.respawnTime <= existing->respawnTime) // delete existing in this case
                DeleteRespawnInfo(existing);
            else
                return false;
        }
        ASSERT(bySpawnIdMap->find(info.spawnId) == bySpawnIdMap->end(), "Insertion of respawn info with id (%u," UI64FMTD ") into spawn id map failed - state desync.", uint32(info.type), info.spawnId);
    }
    else
        ABORT_MSG("Invalid respawn info for spawn id (%u," UI64FMTD ") being inserted", uint32(info.type), info.spawnId);

    RespawnInfoWithHandle* ri = new RespawnInfoWithHandle(info);
    ri->handle = _respawnTimes[shard]->push(ri);
    bySpawnIdMap->emplace(ri->spawnId, ri);
    return true;
}

static void PushRespawnInfoFrom(std::vector<RespawnInfo const*>& data, RespawnInfoMap const& map)
{
    data.reserve(data.size() + map.size());
    for (auto const& pair : map)
        data.push_back(pair.second);
}

void Map::GetRespawnInfo(std::vector<RespawnInfo const*>& respawnData, SpawnObjectTypeMask types) const
{
    // Sharded (Phase 1 - see ARGUSCORE_FIXES.md) - a bulk "give me everything" dump has no
    // single spawnId to key off, so it iterates every shard; GetShardCount()==1 for an
    // unpartitioned map makes this identical to iterating the single flat map it replaces.
    if (types & SPAWN_TYPEMASK_CREATURE)
        for (RespawnInfoMap const& shard : _creatureRespawnTimesBySpawnId)
            PushRespawnInfoFrom(respawnData, shard);
    if (types & SPAWN_TYPEMASK_GAMEOBJECT)
        for (RespawnInfoMap const& shard : _gameObjectRespawnTimesBySpawnId)
            PushRespawnInfoFrom(respawnData, shard);
}

RespawnInfo* Map::GetRespawnInfo(SpawnObjectType type, ObjectGuid::LowType spawnId) const
{
    RespawnInfoMap const* map = GetRespawnMapForType(type, GetPartitionIndexForSpawnId(type, spawnId));
    if (!map)
        return nullptr;
    auto it = map->find(spawnId);
    if (it == map->end())
        return nullptr;
    return it->second;
}

void Map::UnloadAllRespawnInfos() // delete everything from memory
{
    // Phase 3 redesign, Stage 3 fix (ARGUSCORE_FIXES.md, review finding) - unconditionally
    // iterates/deletes/clears every shard's _respawnTimes/_creatureRespawnTimesBySpawnId/
    // _gameObjectRespawnTimesBySpawnId with no fan-out guard at all. Reachable via
    // Map::DeleteRespawnTimes() <- InstanceScript::SetData-driven boss/event AI (fan-out
    // reachable, e.g. a forced encounter reset) - races against every other shard's concurrent
    // GetRespawnInfo/GetRespawnTime reads and any in-flight AddRespawnInfo/DeleteRespawnInfo
    // deferred replay for this same Map. Defer the whole call. DeleteRespawnTimesInDB()
    // (DeleteRespawnTimes()'s other half) is left running synchronously - it only issues a DB
    // statement, no Map-wide in-memory state. The destructor's own call to this (~Map, before any
    // fan-out could possibly be active) takes the synchronous path unchanged.
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([](Map* map) { map->UnloadAllRespawnInfos(); });
        return;
    }

    for (std::unique_ptr<RespawnListContainer> const& shard : _respawnTimes)
    {
        for (RespawnInfo* info : *shard)
            delete info;
        shard->clear();
    }
    for (RespawnInfoMap& shard : _creatureRespawnTimesBySpawnId)
        shard.clear();
    for (RespawnInfoMap& shard : _gameObjectRespawnTimesBySpawnId)
        shard.clear();
}

void Map::DeleteRespawnInfo(RespawnInfo* info, CharacterDatabaseTransaction dbTrans)
{
    // Delete from all relevant containers to ensure consistency
    ASSERT(info);

    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - erases from two more Map-wide respawn
    // containers plus a DB write, not a plain container push - defer the whole call. Raw info
    // capture claim CORRECTED in a Stage 7 recheck, and the resulting gap FIXED in a Stage 8
    // follow-up: this function is NOT the only place a RespawnInfo gets deleted -
    // Map::UnloadAllRespawnInfos() also deletes every RespawnInfo for this Map, and is itself
    // deferred onto this SAME _farSpellCallbacks queue when reachable from a fan-out thread (see
    // its own comment above), so a queued DeleteRespawnInfo replay could in principle run after an
    // earlier-queued UnloadAllRespawnInfos replay already freed the raw `info` pointer -
    // dereferencing freed memory. Fixed by capturing {type, spawnId} instead of the raw pointer and
    // re-looking it up (via GetRespawnMapForType/find) at replay time, exactly as this comment used
    // to suggest as the fix: if UnloadAllRespawnInfos already ran first, the lookup simply finds
    // nothing and no-ops - the same "look up current state, don't trust a stale decision" idiom
    // used throughout this pattern - rather than dereferencing freed memory. GetRespawnMapForType's
    // backing containers (`_creatureRespawnTimesBySpawnId`/`_gameObjectRespawnTimesBySpawnId`) are
    // plain `std::unordered_map<ObjectGuid::LowType, RespawnInfo*>` (unique keys per spawnId), so
    // there's no ambiguity a raw-pointer match was ever needed to resolve. dbTrans is captured too;
    // confirmed every reachable fan-out caller (Creature::SaveRespawnTime/GameObject::SaveRespawnTime
    // -> Map::SaveRespawnTime's RemoveRespawnTime call) always passes nullptr here, so there is no
    // caller synchronously committing a transaction this deferred replay would still be appending
    // to - the one code path that DOES pass a real transaction (Creature::DeleteFromDB/
    // GameObject::DeleteFromDB) is a static GM/admin operation via sMapMgr->DoForAllMapsWithMapId,
    // never reachable from Map::Update().
    if (CurrentFanOutShardForThisMap())
    {
        SpawnObjectType type = info->type;
        ObjectGuid::LowType spawnId = info->spawnId;
        AddFarSpellCallback([type, spawnId, dbTrans](Map* map)
        {
            RespawnInfoMap* spawnMap = map->GetRespawnMapForType(type, map->GetPartitionIndexForSpawnId(type, spawnId));
            if (!spawnMap)
                return;

            auto it = spawnMap->find(spawnId);
            if (it == spawnMap->end())
                return; // already deleted (e.g. by an intervening UnloadAllRespawnInfos) - safe no-op

            map->DeleteRespawnInfo(it->second, dbTrans);
        });
        return;
    }

    uint32 shard = GetPartitionIndexForSpawnId(info->type, info->spawnId);

    // spawnid store
    auto spawnMap = GetRespawnMapForType(info->type, shard);
    if (!spawnMap)
        return;

    auto range = spawnMap->equal_range(info->spawnId);
    auto it = std::find_if(range.first, range.second, [info](RespawnInfoMap::value_type const& pair) { return (pair.second == info); });
    ASSERT(it != range.second, "Respawn stores inconsistent for map %u, spawnid " UI64FMTD " (type %u)", GetId(), info->spawnId, uint32(info->type));
    spawnMap->erase(it);

    // respawn heap
    _respawnTimes[shard]->erase(static_cast<RespawnInfoWithHandle*>(info)->handle);

    // database
    DeleteRespawnInfoFromDB(info->type, info->spawnId, dbTrans);

    // then cleanup the object
    delete info;
}

void Map::DeleteRespawnInfoFromDB(SpawnObjectType type, ObjectGuid::LowType spawnId, CharacterDatabaseTransaction dbTrans)
{
    if (Instanceable())
        return;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_RESPAWN);
    stmt->setUInt16(0, type);
    stmt->setUInt64(1, spawnId);
    stmt->setUInt16(2, GetId());
    stmt->setUInt32(3, GetInstanceId());
    CharacterDatabase.ExecuteOrAppend(dbTrans, stmt);
}

void Map::DoRespawn(SpawnObjectType type, ObjectGuid::LowType spawnId, uint32 gridId)
{
    if (!IsGridLoaded(gridId)) // if grid isn't loaded, this will be processed in grid load handler
        return;

    switch (type)
    {
        case SPAWN_TYPE_CREATURE:
        {
            Creature* obj = new Creature();
            if (!obj->LoadFromDB(spawnId, this, true, true))
                delete obj;
            break;
        }
        case SPAWN_TYPE_GAMEOBJECT:
        {
            GameObject* obj = new GameObject();
            if (!obj->LoadFromDB(spawnId, this, true))
                delete obj;
            break;
        }
        default:
            ABORT_MSG("Invalid spawn type %u (spawnid " UI64FMTD ") on map %u", uint32(type), spawnId, GetId());
    }
}

void Map::ProcessRespawns()
{
    // Sharded (Phase 1 - see ARGUSCORE_FIXES.md): each shard's heap is processed independently
    // with the exact same due-time early-break logic as before - GetShardCount()==1 for an
    // unpartitioned map makes this identical to the single loop it replaces. Still entirely
    // single-threaded here (Decision 4 - respawn processing itself is never fanned out to
    // partition threads, only the underlying storage is shard-owned), so processing shards one
    // after another in a plain outer loop is correct and sufficient for this phase.
    time_t now = GameTime::GetGameTime();
    for (uint32 shard = 0; shard < GetShardCount(); ++shard)
    {
        RespawnListContainer& respawnTimes = *_respawnTimes[shard];
        while (!respawnTimes.empty())
        {
            RespawnInfoWithHandle* next = respawnTimes.top();
            if (now < next->respawnTime) // done for this tick
                break;

            if (uint32 poolId = sPoolMgr->IsPartOfAPool(next->type, next->spawnId)) // is this part of a pool?
            { // if yes, respawn will be handled by (external) pooling logic, just delete the respawn time
                // step 1: remove entry from maps to avoid it being reachable by outside logic
                respawnTimes.pop();
                ASSERT_NOTNULL(GetRespawnMapForType(next->type, shard))->erase(next->spawnId);

                // step 2: tell pooling logic to do its thing
                sPoolMgr->UpdatePool(GetPoolData(), poolId, next->type, next->spawnId);

                // step 3: get rid of the actual entry
                RemoveRespawnTime(next->type, next->spawnId, nullptr, true);
                delete next;
            }
            else if (CheckRespawn(next)) // see if we're allowed to respawn
            { // ok, respawn
                // step 1: remove entry from maps to avoid it being reachable by outside logic
                respawnTimes.pop();
                ASSERT_NOTNULL(GetRespawnMapForType(next->type, shard))->erase(next->spawnId);

                // step 2: do the respawn, which involves external logic
                DoRespawn(next->type, next->spawnId, next->gridId);

                // step 3: get rid of the actual entry
                RemoveRespawnTime(next->type, next->spawnId, nullptr, true);
                delete next;
            }
            else if (!next->respawnTime)
            { // just remove this respawn entry without rescheduling
                respawnTimes.pop();
                ASSERT_NOTNULL(GetRespawnMapForType(next->type, shard))->erase(next->spawnId);
                RemoveRespawnTime(next->type, next->spawnId, nullptr, true);
                delete next;
            }
            else
            { // new respawn time, update heap position
                ASSERT(now < next->respawnTime); // infinite loop guard
                respawnTimes.decrease(next->handle);
                SaveRespawnInfoDB(*next);
            }
        }
    }
}

void Map::ApplyDynamicModeRespawnScaling(WorldObject const* obj, ObjectGuid::LowType spawnId, uint32& respawnDelay, uint32 mode) const
{
    ASSERT(mode == 1);
    ASSERT(obj->GetMap() == this);

    if (IsBattlegroundOrArena())
        return;

    SpawnObjectType type;
    switch (obj->GetTypeId())
    {
        case TYPEID_UNIT:
            type = SPAWN_TYPE_CREATURE;
            break;
        case TYPEID_GAMEOBJECT:
            type = SPAWN_TYPE_GAMEOBJECT;
            break;
        default:
            return;
    }

    SpawnMetadata const* data = sObjectMgr->GetSpawnMetadata(type, spawnId);
    if (!data)
        return;

    if (!(data->spawnGroupData->flags & SPAWNGROUP_FLAG_DYNAMIC_SPAWN_RATE))
        return;

    auto it = _zonePlayerCountMap.find(obj->GetZoneId());
    if (it == _zonePlayerCountMap.end())
        return;
    uint32 const playerCount = it->second;
    if (!playerCount)
        return;
    double const adjustFactor = sWorld->getFloatConfig(type == SPAWN_TYPE_GAMEOBJECT ? CONFIG_RESPAWN_DYNAMICRATE_GAMEOBJECT : CONFIG_RESPAWN_DYNAMICRATE_CREATURE) / playerCount;
    if (adjustFactor >= 1.0) // nothing to do here
        return;
    uint32 const timeMinimum = sWorld->getIntConfig(type == SPAWN_TYPE_GAMEOBJECT ? CONFIG_RESPAWN_DYNAMICMINIMUM_GAMEOBJECT : CONFIG_RESPAWN_DYNAMICMINIMUM_CREATURE);
    if (respawnDelay <= timeMinimum)
        return;

    respawnDelay = std::max<uint32>(ceil(respawnDelay * adjustFactor), timeMinimum);
}

bool Map::ShouldBeSpawnedOnGridLoad(SpawnObjectType type, ObjectGuid::LowType spawnId) const
{
    ASSERT(SpawnData::TypeHasData(type));
    // check if the object is on its respawn timer
    if (GetRespawnTime(type, spawnId))
        return false;

    SpawnMetadata const* spawnData = ASSERT_NOTNULL(sObjectMgr->GetSpawnMetadata(type, spawnId));
    // check if the object is part of a spawn group
    SpawnGroupTemplateData const* spawnGroup = ASSERT_NOTNULL(spawnData->spawnGroupData);
    if (!(spawnGroup->flags & SPAWNGROUP_FLAG_SYSTEM))
        if (!IsSpawnGroupActive(spawnGroup->groupId))
            return false;

    if (spawnData->ToSpawnData()->poolId)
        if (!GetPoolData().IsSpawnedObject(type, spawnId))
            return false;

    return true;
}

SpawnGroupTemplateData const* Map::GetSpawnGroupData(uint32 groupId) const
{
    SpawnGroupTemplateData const* data = sObjectMgr->GetSpawnGroupData(groupId);
    if (data && (data->flags & SPAWNGROUP_FLAG_SYSTEM || data->mapId == GetId()))
        return data;
    return nullptr;
}

bool Map::SpawnGroupSpawn(uint32 groupId, bool ignoreRespawn, bool force, std::vector<WorldObject*>* spawnedObjects)
{
    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - touches multiple Map-wide unguarded
    // containers (_toggledSpawnGroupIds via SetSpawnGroupActive, respawn stores via
    // RemoveRespawnTime, spawn-id stores via GetWorldObjectBySpawnId) and creates real objects via
    // LoadFromDB - defer the whole call, not just a container push. No object identity to
    // re-resolve (groupId/ignoreRespawn/force are plain values). spawnedObjects is a caller-owned
    // out-param that can't be filled synchronously once deferred, so it's deliberately left
    // untouched and this returns false - same documented, accepted one-tick-late shape as Stage
    // 1's AddToMap defer. Confirmed: callers that read the return value/spawnedObjects
    // synchronously (GM commands via cs_npc.cpp) are never fan-out-reachable (packet-handler
    // thread, not Map::Update()); the one AI/script caller that IS fan-out-reachable and reads
    // spawnedObjects synchronously (zone_sholazar_basin.cpp's quest spell scripts) degrades
    // gracefully if this fires mid fan-out - the spawned flames simply miss their 20s forced
    // despawn that tick, not a crash or a leak.
    if (CurrentFanOutShardForThisMap())
    {
        TC_LOG_DEBUG("maps", "Map::SpawnGroupSpawn: group {} spawn requested from a fan-out worker thread on map {} - deferring to barrier.", groupId, GetId());
        AddFarSpellCallback([groupId, ignoreRespawn, force](Map* map) { map->SpawnGroupSpawn(groupId, ignoreRespawn, force); });
        return false;
    }

    SpawnGroupTemplateData const* groupData = GetSpawnGroupData(groupId);
    if (!groupData || groupData->flags & SPAWNGROUP_FLAG_SYSTEM)
    {
        TC_LOG_ERROR("maps", "Tried to spawn non-existing (or system) spawn group {} on map {}. Blocked.", groupId, GetId());
        return false;
    }

    SetSpawnGroupActive(groupId, true); // start processing respawns for the group

    std::vector<SpawnData const*> toSpawn;
    for (auto& pair : sObjectMgr->GetSpawnMetadataForGroup(groupId))
    {
        SpawnMetadata const* data = pair.second;
        ASSERT(groupData->mapId == data->mapId);

        auto respawnMap = GetRespawnMapForType(data->type, GetPartitionIndexForSpawnId(data->type, data->spawnId));
        if (!respawnMap)
            continue;

        if (force || ignoreRespawn)
            RemoveRespawnTime(data->type, data->spawnId);

        uint32 nRespawnTimers = respawnMap->count(data->spawnId);
        if (SpawnData::TypeHasData(data->type))
        {
            // has a respawn timer
            if (nRespawnTimers)
                continue;

            // has a spawn already active
            if (!force)
                if (WorldObject* obj = GetWorldObjectBySpawnId(data->type, data->spawnId))
                    if ((data->type != SPAWN_TYPE_CREATURE) || obj->ToCreature()->IsAlive())
                        continue;

            toSpawn.push_back(ASSERT_NOTNULL(data->ToSpawnData()));
        }
    }

    for (SpawnData const* data : toSpawn)
    {
        // don't spawn if the current map difficulty is not used by the spawn
        if (std::find(data->spawnDifficulties.begin(), data->spawnDifficulties.end(), GetDifficultyID()) == data->spawnDifficulties.end())
            continue;

        // don't spawn if the grid isn't loaded (will be handled in grid loader)
        if (!IsGridLoaded(data->spawnPoint))
            continue;

        // now do the actual (re)spawn
        switch (data->type)
        {
            case SPAWN_TYPE_CREATURE:
            {
                Creature* creature = new Creature();
                if (!creature->LoadFromDB(data->spawnId, this, true, force))
                    delete creature;
                else if (spawnedObjects)
                    spawnedObjects->push_back(creature);
                break;
            }
            case SPAWN_TYPE_GAMEOBJECT:
            {
                GameObject* gameobject = new GameObject();
                if (!gameobject->LoadFromDB(data->spawnId, this, true))
                    delete gameobject;
                else if (spawnedObjects)
                    spawnedObjects->push_back(gameobject);
                break;
            }
            case SPAWN_TYPE_AREATRIGGER:
            {
                AreaTrigger* areaTrigger = new AreaTrigger();
                if (!areaTrigger->LoadFromDB(data->spawnId, this, true, false))
                    delete areaTrigger;
                else if (spawnedObjects)
                    spawnedObjects->push_back(areaTrigger);
                break;
            }
            default:
                ABORT_MSG("Invalid spawn type %u with spawnId " UI64FMTD, uint32(data->type), data->spawnId);
                return false;
        }
    }
    return true;
}

bool Map::SpawnGroupDespawn(uint32 groupId, bool deleteRespawnTimes, size_t* count)
{
    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - see SpawnGroupSpawn's own comment; same
    // reasoning applies symmetrically. `count` is left untouched, same documented shape.
    if (CurrentFanOutShardForThisMap())
    {
        TC_LOG_DEBUG("maps", "Map::SpawnGroupDespawn: group {} despawn requested from a fan-out worker thread on map {} - deferring to barrier.", groupId, GetId());
        AddFarSpellCallback([groupId, deleteRespawnTimes](Map* map) { map->SpawnGroupDespawn(groupId, deleteRespawnTimes); });
        return false;
    }

    SpawnGroupTemplateData const* groupData = GetSpawnGroupData(groupId);
    if (!groupData || groupData->flags & SPAWNGROUP_FLAG_SYSTEM)
    {
        TC_LOG_ERROR("maps", "Tried to despawn non-existing (or system) spawn group {} on map {}. Blocked.", groupId, GetId());
        return false;
    }

    for (auto const& pair : sObjectMgr->GetSpawnMetadataForGroup(groupId))
    {
        SpawnMetadata const* data = pair.second;
        ASSERT(groupData->mapId == data->mapId);
        if (deleteRespawnTimes)
            RemoveRespawnTime(data->type, data->spawnId);
        size_t c = DespawnAll(data->type, data->spawnId);
        if (count)
            *count += c;
    }
    SetSpawnGroupActive(groupId, false); // stop processing respawns for the group, too
    return true;
}

void Map::SetSpawnGroupActive(uint32 groupId, bool state)
{
    // MP-042: _toggledSpawnGroupIds is map-wide and read without a lock by every shard, so it is only written serially.
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([groupId, state](Map* map) { map->SetSpawnGroupActive(groupId, state); });
        return;
    }

    SpawnGroupTemplateData const* const data = GetSpawnGroupData(groupId);
    if (!data || data->flags & SPAWNGROUP_FLAG_SYSTEM)
    {
        TC_LOG_ERROR("maps", "Tried to set non-existing (or system) spawn group {} to {} on map {}. Blocked.", groupId, state ? "active" : "inactive", GetId());
        return;
    }
    if (state != !(data->flags & SPAWNGROUP_FLAG_MANUAL_SPAWN)) // toggled
        _toggledSpawnGroupIds.insert(groupId);
    else
        _toggledSpawnGroupIds.erase(groupId);
}

bool Map::IsSpawnGroupActive(uint32 groupId) const
{
    SpawnGroupTemplateData const* const data = GetSpawnGroupData(groupId);
    if (!data)
    {
        TC_LOG_ERROR("maps", "Tried to query state of non-existing spawn group {} on map {}.", groupId, GetId());
        return false;
    }
    if (data->flags & SPAWNGROUP_FLAG_SYSTEM)
        return true;
    // either manual spawn group and toggled, or not manual spawn group and not toggled...
    return (_toggledSpawnGroupIds.find(groupId) != _toggledSpawnGroupIds.end()) != !(data->flags & SPAWNGROUP_FLAG_MANUAL_SPAWN);
}

void Map::InitSpawnGroupState()
{
    std::vector<uint32> const* spawnGroups = sObjectMgr->GetSpawnGroupsForMap(GetId());
    if (!spawnGroups)
        return;

    for (uint32 spawnGroupId : *spawnGroups)
    {
        SpawnGroupTemplateData const* spawnGroupTemplate = ASSERT_NOTNULL(GetSpawnGroupData(spawnGroupId));
        if (spawnGroupTemplate->flags & (SPAWNGROUP_FLAG_SYSTEM | SPAWNGROUP_FLAG_MANUAL_SPAWN))
            continue;

        SetSpawnGroupActive(spawnGroupId, sConditionMgr->IsMapMeetingNotGroupedConditions(CONDITION_SOURCE_TYPE_SPAWN_GROUP, spawnGroupId, this));
    }
}

void Map::UpdateSpawnGroupConditions()
{
    // MP-042: walks and toggles every spawn group of the map; from a fan-out worker (a control zone gameobject
    // event) the whole evaluation is replayed at the barrier so it sees and writes a consistent state.
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([](Map* map) { map->UpdateSpawnGroupConditions(); });
        return;
    }

    std::vector<uint32> const* spawnGroups = sObjectMgr->GetSpawnGroupsForMap(GetId());
    if (!spawnGroups)
        return;

    for (uint32 spawnGroupId : *spawnGroups)
    {
        SpawnGroupTemplateData const* spawnGroupTemplate = ASSERT_NOTNULL(GetSpawnGroupData(spawnGroupId));

        bool isActive = IsSpawnGroupActive(spawnGroupId);
        bool shouldBeActive = sConditionMgr->IsMapMeetingNotGroupedConditions(CONDITION_SOURCE_TYPE_SPAWN_GROUP, spawnGroupId, this);

        if (spawnGroupTemplate->flags & SPAWNGROUP_FLAG_MANUAL_SPAWN)
        {
            // Only despawn the group if it isn't meeting conditions
            if (isActive && !shouldBeActive && spawnGroupTemplate->flags & SPAWNGROUP_FLAG_DESPAWN_ON_CONDITION_FAILURE)
                SpawnGroupDespawn(spawnGroupId, true);

            continue;
        }

        if (isActive == shouldBeActive)
            continue;

        if (shouldBeActive)
            SpawnGroupSpawn(spawnGroupId);
        else if (spawnGroupTemplate->flags & SPAWNGROUP_FLAG_DESPAWN_ON_CONDITION_FAILURE)
            SpawnGroupDespawn(spawnGroupId, true);
        else
            SetSpawnGroupInactive(spawnGroupId);
    }
}

ObjectGuidGenerator& Map::GetGuidSequenceGenerator(HighGuid high)
{
    // Phase 3 redesign, Stage 4 (ARGUSCORE_FIXES.md) - see _guidGeneratorsLock's own comment
    // (Map.h) for why this needs a lock and why returning a reference out of it is still safe.
    {
        auto lock = LockIfPartitioned<std::shared_lock<std::shared_mutex>>(_guidGeneratorsLock);
        auto it = _guidGenerators.find(high);
        if (it != _guidGenerators.end())
            return it->second;
    }

    auto lock = LockIfPartitioned<std::unique_lock<std::shared_mutex>>(_guidGeneratorsLock);
    return _guidGenerators.try_emplace(high, high).first->second;
}

void Map::AddFarSpellCallback(FarSpellCallback&& callback)
{
    if (CurrentFanOutShardForThisMap())
        _fanOutDeferredOps.fetch_add(1, std::memory_order_relaxed);
    _farSpellCallbacks.Enqueue(new FarSpellCallback(std::move(callback)));
}

void Map::DelayedUpdate(uint32 t_diff)
{
    {
        // Round 10 measurements: how many operations the parallel phase handed to this serial drain, how old the
        // oldest of them can be (they were queued at the earliest when the parallel phase started) and the drain time.
        std::chrono::steady_clock::time_point const drainStart = std::chrono::steady_clock::now();
        uint32 drained = 0;
        FarSpellCallback* callback;
        while (_farSpellCallbacks.Dequeue(callback))
        {
            (*callback)(this);
            delete callback;
            ++drained;
        }

        if (GetShardCount() > 1)
        {
            _lastFanOutStats.DeferredFromWorkers = _fanOutDeferredOps.exchange(0, std::memory_order_relaxed);
            _lastFanOutStats.DrainedCallbacks = drained;
            _lastFanOutStats.DrainMicros = uint64(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - drainStart).count());
            _lastFanOutStats.DeferredMaxAgeMicros = _lastFanOutStats.DeferredFromWorkers && _fanOutParallelStart != std::chrono::steady_clock::time_point()
                ? uint64(std::chrono::duration_cast<std::chrono::microseconds>(drainStart - _fanOutParallelStart).count()) : 0;
            _fanOutParallelStart = {};
            if (_lastFanOutStats.DeferredFromWorkers)
                TC_METRIC_VALUE("map_fanout_deferred_ops", uint64(_lastFanOutStats.DeferredFromWorkers),
                    TC_METRIC_TAG("map_id", std::to_string(GetId())), TC_METRIC_TAG("map_instanceid", std::to_string(GetInstanceId())));
        }
    }

    // MP-060: halo snapshots are no longer published; no code ever read them, and the round-10 ownership model makes
    // a worker's reads of foreign objects safe without a position copy (ARGUSCORE_FIXES.md).

    RemoveAllObjectsInRemoveList();

    // MP-083: every deferred add queued this tick was either replayed or consumed by its removal by now.
    if (GetShardCount() > 1)
    {
        std::lock_guard<std::mutex> lock(_pendingDeferredAddsLock);
        if (!_pendingDeferredAdds.empty())
        {
            TC_LOG_ERROR("maps", "Map {} instance {}: {} deferred AddToMap entries were neither replayed nor removed this tick.",
                GetId(), GetInstanceId(), _pendingDeferredAdds.size());
            _pendingDeferredAdds.clear();
        }
    }

    // Don't unload grids if it's battleground, since we may have manually added GOs, creatures, those doesn't load from DB at grid re-load !
    // This isn't really bother us, since as soon as we have instanced BG-s, the whole map unloads as the BG gets ended
    if (!IsBattlegroundOrArena())
    {
        for (GridRefManager<NGridType>::iterator i = GridRefManager<NGridType>::begin(); i != GridRefManager<NGridType>::end();)
        {
            NGridType *grid = i->GetSource();
            GridInfo* info = i->GetSource()->getGridInfoRef();
            ++i;                                                // The update might delete the map and we need the next map before the iterator gets invalid
            ASSERT(grid->GetGridState() >= 0 && grid->GetGridState() < MAX_GRID_STATE);
            si_GridStates[grid->GetGridState()]->Update(*this, *grid, *info, t_diff);
        }
    }
}

void Map::AddObjectToRemoveList(WorldObject* obj)
{
    ASSERT(obj->GetMapId() == GetId() && obj->GetInstanceId() == GetInstanceId());

    // MP-017: a creature/gameobject teardown must not run on a worker that does not own it (another shard may be
    // inside its Update()). Pets stay synchronous: TempSummon::UnSummon asserts the pet left the world.
    bool const isCreature = obj->GetTypeId() == TYPEID_UNIT && !obj->ToUnit()->IsPet();
    // In its grid (also after its owner removed it from the world this tick: grid removal waits for the barrier), or in
    // world. The grid cell is only changed by the serial move lists and is read first: IsInWorld() of an object owned by
    // another slot can be written by that slot right now, so it is read only for objects outside any grid.
    if ((isCreature || obj->GetTypeId() == TYPEID_GAMEOBJECT) && IsUnsafeForCurrentThreadToTouch(obj)
        && (FanOutRegisteredCell(obj) || obj->IsInWorld()))
    {
        AddFarSpellCallback([guid = obj->GetGUID(), isCreature](Map* map)
        {
            WorldObject* target = isCreature ? static_cast<WorldObject*>(map->GetCreature(guid)) : map->GetGameObject(guid);
            // not found: its own shard already removed it this tick
            if (target && !target->IsDestroyedObject())
                map->AddObjectToRemoveList(target);
        });
        return;
    }

    obj->SetDestroyedObject(true);
    obj->CleanupsBeforeDelete(false);                            // remove or simplify at least cross referenced links

    // Phase 3 redesign, Stage 2 fix (ARGUSCORE_FIXES.md, review finding) - this is reachable from
    // fan-out worker threads (e.g. every TempSummon::UnSummon), and i_objectsToRemove is a plain
    // std::set: concurrent insert() from two shards is real red-black-tree corruption, not a
    // theoretical risk. Buffer only the final push - CleanupsBeforeDelete above stays exactly
    // where it already ran (synchronously, on the calling shard's thread), unchanged by this fix.
    // CleanupsBeforeDelete's own cross-object reach (aura/combat/threat teardown) is the same
    // already-inventoried §B surface Stage 5 closes for every other aura-removal entry point;
    // this fix does not claim to close that, only the concrete container-corruption bug.
    if (Optional<uint32> shard = CurrentFanOutShardForThisMap())
        _objectsToRemoveBuffer.Push(*shard, obj);
    else
        i_objectsToRemove.insert(obj);
}

void Map::AddObjectToSwitchList(WorldObject* obj, bool on)
{
    ASSERT(obj->GetMapId() == GetId() && obj->GetInstanceId() == GetInstanceId());
    // i_objectsToSwitch is iterated only in Map::RemoveAllObjectsInRemoveList() and it uses
    // the contained objects only if GetTypeId() == TYPEID_UNIT , so we can return in all other cases
    if (obj->GetTypeId() != TYPEID_UNIT)
        return;

    // Phase 3 redesign, Stage 2 (ARGUSCORE_FIXES.md) - buffered per-shard, merged serially at the
    // barrier via the same ApplyObjectToSwitchList logic below.
    //
    // PerShardDeferredBuffer::DrainInto replays shard-major, not in global chronological order.
    // That's sound here specifically because a given UNIT's AddObjectToSwitchList calls all
    // originate from that unit's own Update()-reachable call chain (AddPlayerToVision /
    // RemovePlayerFromVision <- Player::SetSeer, always called with `this` as the target), which
    // interior classification dispatches to exactly one shard for the whole tick - so they always
    // land in the SAME shard's slot, where push order is chronological order. This does NOT hold
    // in general for a caller that toggled one object's switch membership from two different
    // shards in the same tick; no such caller exists today (verified by review of every call
    // site), and if one is ever added it needs its own fix here, not a silent reorder.
    if (Optional<uint32> shard = CurrentFanOutShardForThisMap())
    {
        _objectsToSwitchBuffer.Push(*shard, { obj, on });
        return;
    }

    ApplyObjectToSwitchList(obj, on);
}

void Map::ApplyObjectToSwitchList(WorldObject* obj, bool on)
{
    std::map<WorldObject*, bool>::iterator itr = i_objectsToSwitch.find(obj);
    if (itr == i_objectsToSwitch.end())
        i_objectsToSwitch.insert(itr, std::make_pair(obj, on));
    else if (itr->second != on)
        i_objectsToSwitch.erase(itr);
    else
        ABORT();
}

void Map::RemoveAllObjectsInRemoveList()
{
    while (!i_objectsToSwitch.empty())
    {
        std::map<WorldObject*, bool>::iterator itr = i_objectsToSwitch.begin();
        WorldObject* obj = itr->first;
        bool on = itr->second;
        i_objectsToSwitch.erase(itr);

        if (!obj->IsAlwaysStoredInWorldObjectGridContainer())
        {
            switch (obj->GetTypeId())
            {
                case TYPEID_UNIT:
                    SwitchGridContainers<Creature>(obj->ToCreature(), on);
                    break;
                default:
                    break;
            }
        }
    }

    //TC_LOG_DEBUG("maps", "Object remover 1 check.");
    while (!i_objectsToRemove.empty())
    {
        std::set<WorldObject*>::iterator itr = i_objectsToRemove.begin();
        WorldObject* obj = *itr;

        switch (obj->GetTypeId())
        {
            case TYPEID_CORPSE:
            {
                Corpse* corpse = ObjectAccessor::GetCorpse(*obj, obj->GetGUID());
                if (!corpse)
                    TC_LOG_ERROR("maps", "Tried to delete corpse/bones {} that is not in map.", obj->GetGUID().ToString());
                else
                    RemoveFromMap(corpse, true);
                break;
            }
            case TYPEID_DYNAMICOBJECT:
                RemoveFromMap(obj->ToDynObject(), true);
                break;
            case TYPEID_AREATRIGGER:
                RemoveFromMap((AreaTrigger*)obj, true);
                break;
            case TYPEID_CONVERSATION:
                RemoveFromMap((Conversation*)obj, true);
                break;
            case TYPEID_GAMEOBJECT:
            {
                GameObject* go = obj->ToGameObject();
                if (Transport* transport = go->ToTransport())
                    RemoveFromMap(transport, true);
                else
                    RemoveFromMap(go, true);
                break;
            }
            case TYPEID_UNIT:
                // in case triggered sequence some spell can continue casting after prev CleanupsBeforeDelete call
                // make sure that like sources auras/etc removed before destructor start
                obj->ToCreature()->CleanupsBeforeDelete();
                RemoveFromMap(obj->ToCreature(), true);
                break;
            default:
                TC_LOG_ERROR("maps", "Non-grid object (TypeId: {}) is in grid object remove list, ignored.", obj->GetTypeId());
                break;
        }

        i_objectsToRemove.erase(itr);
    }

    //TC_LOG_DEBUG("maps", "Object remover 2 check.");
}

uint32 Map::GetPlayersCountExceptGMs() const
{
    uint32 count = 0;
    for (MapRefManager::const_iterator itr = m_mapRefManager.begin(); itr != m_mapRefManager.end(); ++itr)
        if (!itr->GetSource()->IsGameMaster())
            ++count;
    return count;
}

void Map::SendToPlayers(WorldPacket const* data) const
{
    for (MapRefManager::const_iterator itr = m_mapRefManager.begin(); itr != m_mapRefManager.end(); ++itr)
        itr->GetSource()->SendDirectMessage(data);
}

bool Map::ActiveObjectsNearGrid(NGridType const& ngrid) const
{
    CellCoord cell_min(ngrid.getX() * MAX_NUMBER_OF_CELLS, ngrid.getY() * MAX_NUMBER_OF_CELLS);
    CellCoord cell_max(cell_min.x_coord + MAX_NUMBER_OF_CELLS, cell_min.y_coord+MAX_NUMBER_OF_CELLS);

    //we must find visible range in cells so we unload only non-visible cells...
    float viewDist = GetVisibilityRange();
    int cell_range = (int)ceilf(viewDist / SIZE_OF_GRID_CELL) + 1;

    cell_min.dec_x(cell_range);
    cell_min.dec_y(cell_range);
    cell_max.inc_x(cell_range);
    cell_max.inc_y(cell_range);

    for (MapRefManager::const_iterator iter = m_mapRefManager.begin(); iter != m_mapRefManager.end(); ++iter)
    {
        Player* player = iter->GetSource();

        CellCoord p = Trinity::ComputeCellCoord(player->GetPositionX(), player->GetPositionY());
        if ((cell_min.x_coord <= p.x_coord && p.x_coord <= cell_max.x_coord) &&
            (cell_min.y_coord <= p.y_coord && p.y_coord <= cell_max.y_coord))
            return true;
    }

    for (ActiveNonPlayers::const_iterator iter = m_activeNonPlayers.begin(); iter != m_activeNonPlayers.end(); ++iter)
    {
        WorldObject* obj = *iter;

        CellCoord p = Trinity::ComputeCellCoord(obj->GetPositionX(), obj->GetPositionY());
        if ((cell_min.x_coord <= p.x_coord && p.x_coord <= cell_max.x_coord) &&
            (cell_min.y_coord <= p.y_coord && p.y_coord <= cell_max.y_coord))
            return true;
    }

    return false;
}

void Map::AddWorldObject(WorldObject* obj)
{
    // Phase 3 redesign, Stage 2 (ARGUSCORE_FIXES.md) - buffered per-shard, one shared buffer for
    // add and remove (see AddUpdateObject's own comment for why one buffer, not two).
    if (Optional<uint32> shard = CurrentFanOutShardForThisMap())
        _worldObjectsBuffer.Push(*shard, { obj, true });
    else
        i_worldObjects.insert(obj);
}

void Map::RemoveWorldObject(WorldObject* obj)
{
    if (Optional<uint32> shard = CurrentFanOutShardForThisMap())
        _worldObjectsBuffer.Push(*shard, { obj, false });
    else
        i_worldObjects.erase(obj);
}

CreatureGroup* Map::AddCreatureToFormation(ObjectGuid::LowType leaderSpawnId, Creature* creature)
{
    // Phase 3 redesign, Stage 4 fix (ARGUSCORE_FIXES.md, review finding) - see this method's own
    // declaration comment (Map.h) for why the whole find-or-create+add sequence, not just the
    // holder lookup, needs to be under one lock.
    auto lock = LockIfPartitioned<std::unique_lock<std::recursive_mutex>>(_creatureGroupHolderLock);

    auto [itr, isNew] = _creatureGroupHolder.try_emplace(leaderSpawnId, nullptr);
    CreatureGroup* group;
    if (!isNew)
    {
        group = itr->second;

        //Add member to an existing group
        TC_LOG_DEBUG("entities.unit", "Group found: {}, inserting creature {}, Group InstanceID {}", leaderSpawnId, creature->GetGUID(), creature->GetInstanceId());

        // With dynamic spawn the creature may have just respawned
        // we need to find previous instance of creature and delete it from the formation, as it'll be invalidated
        for (Creature* other : GetCreaturesBySpawnId(creature->GetSpawnId()))
        {
            if (other == creature)
                continue;

            if (group->HasMember(other))
                group->RemoveMember(other);
        }
    }
    else
    {
        //Create new group
        TC_LOG_DEBUG("entities.unit", "Group not found: {}. Creating new group.", leaderSpawnId);
        group = new CreatureGroup(leaderSpawnId);
        itr->second = group;
    }

    group->AddMember(creature);
    return group;
}

void Map::RemoveCreatureFromFormation(CreatureGroup* group, Creature* member)
{
    // Phase 3 redesign, Stage 4 fix (ARGUSCORE_FIXES.md, review finding) - see
    // AddCreatureToFormation's own comment; same atomicity requirement symmetrically. Held across
    // the ZoneScript::OnCreatureGroupDepleted callback too - see _creatureGroupHolderLock's own
    // comment (Map.h) for why the lock must be recursive because of that.
    auto lock = LockIfPartitioned<std::unique_lock<std::recursive_mutex>>(_creatureGroupHolderLock);

    ObjectGuid::LowType leaderSpawnId = group->GetLeaderSpawnId();

    TC_LOG_DEBUG("entities.unit", "Deleting member pointer to GUID: {} from group {}", leaderSpawnId, member->GetSpawnId());
    group->RemoveMember(member);

    // If removed member was alive we need to check if we have any other alive members
    // if not - fire OnCreatureGroupDepleted
    if (ZoneScript* script = member->GetZoneScript())
        if (member->IsAlive() && !group->HasAliveMembers())
            script->OnCreatureGroupDepleted(group);

    if (group->IsEmpty())
    {
        if (leaderSpawnId)
        {
            TC_LOG_DEBUG("entities.unit", "Deleting group with InstanceID {}", GetInstanceId());
            std::size_t erased = _creatureGroupHolder.erase(leaderSpawnId);
            ASSERT(erased, "Not registered group " UI64FMTD " in map %u", leaderSpawnId, GetId());
        }

        delete group;
    }
}

void Map::AddToActive(WorldObject* obj)
{
    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - m_activeNonPlayers is Map-wide and
    // unguarded, and the respawn-grid active-lock counter below can target a grid outside the
    // calling shard's own territory. Defer the whole call rather than special-casing which part
    // is unsafe. Raw obj capture matches Stage 1's AddToMap precedent: the far-spell-callback
    // drain (DelayedUpdate) runs strictly before RemoveAllObjectsInRemoveList's actual deletes,
    // so obj is never freed before replay; the IsDestroyedObject() guard makes replay a correct
    // no-op for an object torn down in the meantime (setActive/grid-load toggling this on an
    // about-to-be-deleted object has nothing useful left to do).
    if (CurrentFanOutShardForThisMap())
    {
        // MP-059: replayed even for a destroyed object. RemoveFromMap calls RemoveFromActive for anything flagged
        // active, so skipping the add would release a spawn-grid unload lock that another active object holds.
        // A serial or later-queued setActive(false) wins: replay only while the object still is active (the matching
        // removal then finds it in the set).
        AddFarSpellCallback([obj](Map* map)
        {
            if (obj->isActiveObject())
                map->AddToActive(obj);
        });
        return;
    }

    // The spawn-grid unload lock follows set membership, so a deferred add/remove pair that crossed a serial toggle
    // cannot unbalance it. Serial callers always alternate (setActive ignores no-op toggles), so this changes nothing there.
    if (!m_activeNonPlayers.insert(obj).second)
        return;

    Optional<Position> respawnLocation;
    switch (obj->GetTypeId())
    {
        case TYPEID_UNIT:
            if (Creature* creature = obj->ToCreature(); !creature->IsPet() && creature->GetSpawnId())
            {
                respawnLocation.emplace();
                creature->GetRespawnPosition(respawnLocation->m_positionX, respawnLocation->m_positionY, respawnLocation->m_positionZ);
            }
            break;
        case TYPEID_GAMEOBJECT:
            if (GameObject* gameObject = obj->ToGameObject(); gameObject->GetSpawnId())
            {
                respawnLocation.emplace();
                gameObject->GetRespawnPosition(respawnLocation->m_positionX, respawnLocation->m_positionY, respawnLocation->m_positionZ);
            }
            break;
        default:
            break;
    }

    if (respawnLocation)
    {
        GridCoord p = Trinity::ComputeGridCoord(respawnLocation->GetPositionX(), respawnLocation->GetPositionY());
        if (getNGrid(p.x_coord, p.y_coord))
            getNGrid(p.x_coord, p.y_coord)->incUnloadActiveLock();
        else
        {
            GridCoord p2 = Trinity::ComputeGridCoord(obj->GetPositionX(), obj->GetPositionY());
            TC_LOG_ERROR("maps", "Active object {} added to grid[{}, {}] but spawn grid[{}, {}] was not loaded.",
                obj->GetGUID().ToString(), p.x_coord, p.y_coord, p2.x_coord, p2.y_coord);
        }
    }
}

void Map::RemoveFromActive(WorldObject* obj)
{
    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - see AddToActive's own comment for the
    // general shape; the IsDestroyedObject() skip does NOT apply symmetrically here, unlike that
    // comment used to claim.
    //
    // Stage 7 recheck fix (ARGUSCORE_FIXES.md) - a real, demonstrated use-after-free: this is the
    // ONLY place m_activeNonPlayers ever loses an entry (WorldObject::setActive(false) calls this
    // synchronously pre-partitioning; RemoveFromMap's own cleanup trusts that already happened and
    // does not re-check/re-remove). If a creature's setActive(false) defers here from a fan-out
    // thread, and the SAME tick also marks it destroyed (AddObjectToRemoveList -> SetDestroyedObject
    // -> real deletion follows later THIS SAME serial phase, in RemoveAllObjectsInRemoveList, well
    // after this replay runs - the object is still valid memory at replay time regardless of the
    // destroyed flag, so it's always safe to read from here), the old skip-on-destroyed guard left
    // the entry in m_activeNonPlayers forever - deleted out from under it moments later, then
    // dereferenced by the next tick's classification loop. AddToActive's own destroyed-skip stays
    // correct (a pure optimization there: no point setting up bookkeeping for an object about to be
    // deleted anyway) - only the remove side must always run.
    if (CurrentFanOutShardForThisMap())
    {
        // A serial setActive(true) in between wins (mirror of AddToActive). RemoveFromMap's own call is serial.
        AddFarSpellCallback([obj](Map* map)
        {
            if (!obj->isActiveObject())
                map->RemoveFromActive(obj);
        });
        return;
    }

    // Map::Update for active object in proccess
    ActiveNonPlayers::iterator itr = m_activeNonPlayers.find(obj);
    if (itr == m_activeNonPlayers.end())
        return; // not in the set: its unload lock was never taken (see AddToActive)
    if (itr == m_activeNonPlayersIter)
        ++m_activeNonPlayersIter;
    m_activeNonPlayers.erase(itr);

    Optional<Position> respawnLocation;
    switch (obj->GetTypeId())
    {
        case TYPEID_UNIT:
            if (Creature* creature = obj->ToCreature(); !creature->IsPet() && creature->GetSpawnId())
            {
                respawnLocation.emplace();
                creature->GetRespawnPosition(respawnLocation->m_positionX, respawnLocation->m_positionY, respawnLocation->m_positionZ);
            }
            break;
        case TYPEID_GAMEOBJECT:
            if (GameObject* gameObject = obj->ToGameObject(); gameObject->GetSpawnId())
            {
                respawnLocation.emplace();
                gameObject->GetRespawnPosition(respawnLocation->m_positionX, respawnLocation->m_positionY, respawnLocation->m_positionZ);
            }
            break;
        default:
            break;
    }

    if (respawnLocation)
    {
        GridCoord p = Trinity::ComputeGridCoord(respawnLocation->GetPositionX(), respawnLocation->GetPositionY());
        if (getNGrid(p.x_coord, p.y_coord))
            getNGrid(p.x_coord, p.y_coord)->decUnloadActiveLock();
        else
        {
            GridCoord p2 = Trinity::ComputeGridCoord(obj->GetPositionX(), obj->GetPositionY());
            TC_LOG_ERROR("maps", "Active object {} removed from to grid[{}, {}] but spawn grid[{}, {}] was not loaded.",
                obj->GetGUID().ToString(), p.x_coord, p.y_coord, p2.x_coord, p2.y_coord);
        }
    }
}

template TC_GAME_API bool Map::AddToMap(Corpse*);
template TC_GAME_API bool Map::AddToMap(Creature*);
template TC_GAME_API bool Map::AddToMap(GameObject*);
template TC_GAME_API bool Map::AddToMap(DynamicObject*);
template TC_GAME_API bool Map::AddToMap(AreaTrigger*);
template TC_GAME_API bool Map::AddToMap(SceneObject*);
template TC_GAME_API bool Map::AddToMap(Conversation*);

template TC_GAME_API void Map::RemoveFromMap(Corpse*, bool);
template TC_GAME_API void Map::RemoveFromMap(Creature*, bool);
template TC_GAME_API void Map::RemoveFromMap(GameObject*, bool);
template TC_GAME_API void Map::RemoveFromMap(DynamicObject*, bool);
template TC_GAME_API void Map::RemoveFromMap(AreaTrigger*, bool);
template TC_GAME_API void Map::RemoveFromMap(SceneObject*, bool);
template TC_GAME_API void Map::RemoveFromMap(Conversation*, bool);

/* ******* Dungeon Instance Maps ******* */

InstanceMap::InstanceMap(uint32 id, time_t expiry, uint32 InstanceId, Difficulty SpawnMode, TeamId InstanceTeam, InstanceLock* instanceLock,
    Optional<uint32> lfgDungeonsId)
  : Map(id, expiry, InstanceId, SpawnMode),
    i_data(nullptr), i_script_id(0), i_instanceLock(instanceLock), i_lfgDungeonsId(lfgDungeonsId)
{
    //lets initialize visibility distance for dungeons
    InstanceMap::InitVisibilityDistance();

    // the timer is started by default, and stopped when the first player joins
    // this make sure it gets unloaded if for some reason no player joins
    m_unloadTimer = std::max(sWorld->getIntConfig(CONFIG_INSTANCE_UNLOAD_DELAY), (uint32)MIN_UNLOAD_DELAY);

    sWorldStateMgr->SetValue(WS_TEAM_IN_INSTANCE_ALLIANCE, InstanceTeam == TEAM_ALLIANCE, false, this);
    sWorldStateMgr->SetValue(WS_TEAM_IN_INSTANCE_HORDE, InstanceTeam == TEAM_HORDE, false, this);

    if (i_instanceLock)
    {
        i_instanceLock->SetInUse(true);
        i_instanceExpireEvent = i_instanceLock->GetExpiryTime(); // ignore extension state for reset event (will ask players to accept extended save on expiration)
    }
}

InstanceMap::~InstanceMap()
{
    if (i_instanceLock)
        i_instanceLock->SetInUse(false);

    delete i_data;
}

void InstanceMap::InitVisibilityDistance()
{
    //init visibility distance for instances
    m_VisibleDistance = sWorld->getFloatConfig(CONFIG_MAX_VISIBILITY_DISTANCE_INSTANCE);
    m_VisibilityNotifyPeriod = sWorld->getIntConfig(CONFIG_VISIBILITY_NOTIFY_PERIOD_INSTANCE);
}

/*
    Do map specific checks to see if the player can enter
*/
TransferAbortParams InstanceMap::CannotEnter(Player* player)
{
    if (player->GetMapRef().getTarget() == this)
    {
        TC_LOG_ERROR("maps", "InstanceMap::CannotEnter - player {} {} already in map {}, {}, {}!", player->GetName(), player->GetGUID().ToString(), GetId(), GetInstanceId(), GetDifficultyID());
        ABORT();
        return TRANSFER_ABORT_ERROR;
    }

    // allow GM's to enter
    if (player->IsGameMaster())
        return Map::CannotEnter(player);

    // cannot enter if the instance is full (player cap), GMs don't count
    uint32 maxPlayers = GetMaxPlayers();
    if (GetPlayersCountExceptGMs() >= maxPlayers)
    {
        TC_LOG_WARN("maps", "MAP: Instance '{}' of map '{}' cannot have more than '{}' players. Player '{}' rejected", GetInstanceId(), GetMapName(), maxPlayers, player->GetName());
        return TRANSFER_ABORT_MAX_PLAYERS;
    }

    // cannot enter while an encounter is in progress (unless this is a relog, in which case it is permitted)
    if (!player->IsLoading() && IsRaid() && GetInstanceScript() && GetInstanceScript()->IsEncounterInProgress())
        return TRANSFER_ABORT_ZONE_IN_COMBAT;

    if (i_instanceLock)
    {
        // cannot enter if player is permanent saved to a different instance id
        TransferAbortReason lockError = sInstanceLockMgr.CanJoinInstanceLock(player->GetGUID(), { GetEntry(), GetMapDifficulty() }, i_instanceLock);
        if (lockError != TRANSFER_ABORT_NONE)
            return lockError;
    }

    return Map::CannotEnter(player);
}

/*
    Do map specific checks and add the player to the map if successful.
*/
bool InstanceMap::AddPlayerToMap(Player* player, bool initPlayer /*= true*/)
{
    // increase current instances (hourly limit)
    player->AddInstanceEnterTime(GetInstanceId(), GameTime::GetGameTime());

    MapDb2Entries entries{ GetEntry(), GetMapDifficulty() };
    if (entries.MapDifficulty->HasResetSchedule() && i_instanceLock && !i_instanceLock->IsNew() && i_data)
    {
        if (!entries.MapDifficulty->IsUsingEncounterLocks())
        {
            InstanceLock const* playerLock = sInstanceLockMgr.FindActiveInstanceLock(player->GetGUID(), entries);
            if (!playerLock || (playerLock->IsExpired() && playerLock->IsExtended()) ||
                playerLock->GetData()->CompletedEncountersMask != i_instanceLock->GetData()->CompletedEncountersMask)
            {
                WorldPackets::Instance::PendingRaidLock pendingRaidLock;
                pendingRaidLock.TimeUntilLock = 60000;
                pendingRaidLock.CompletedMask = i_instanceLock->GetData()->CompletedEncountersMask;
                pendingRaidLock.Extending = playerLock && playerLock->IsExtended();
                pendingRaidLock.WarningOnly = entries.Map->IsFlexLocking(); // events it triggers:  1 : INSTANCE_LOCK_WARNING   0 : INSTANCE_LOCK_STOP / INSTANCE_LOCK_START
                player->GetSession()->SendPacket(pendingRaidLock.Write());
                if (!entries.Map->IsFlexLocking())
                    player->SetPendingBind(GetInstanceId(), 60000);
            }
        }
    }

    TC_LOG_DEBUG("maps", "MAP: Player '{}' entered instance '{}' of map '{}'", player->GetName(), GetInstanceId(), GetMapName());
    // initialize unload state
    m_unloadTimer = 0;

    // this will acquire the same mutex so it cannot be in the previous block
    Map::AddPlayerToMap(player, initPlayer);

    if (i_data)
        i_data->OnPlayerEnter(player);

    if (i_scenario)
        i_scenario->OnPlayerEnter(player);

    if (i_challengeMode)
        i_challengeMode->OnPlayerEnter(player);

    return true;
}

void InstanceMap::Update(uint32 t_diff)
{
    Map::Update(t_diff);

    if (i_data)
    {
        i_data->Update(t_diff);
        i_data->UpdateCombatResurrection(t_diff);
    }

    if (i_scenario)
        i_scenario->Update(t_diff);

    if (i_challengeMode)
        i_challengeMode->Update(t_diff);

    if (i_instanceExpireEvent && i_instanceExpireEvent < GameTime::GetSystemTime())
    {
        Reset(InstanceResetMethod::Expire);
        i_instanceExpireEvent = sInstanceLockMgr.GetNextResetTime({ GetEntry(), GetMapDifficulty() });
    }
}

void InstanceMap::RemovePlayerFromMap(Player* player, bool remove)
{
    TC_LOG_DEBUG("maps", "MAP: Removing player '{}' from instance '{}' of map '{}' before relocating to another map", player->GetName(), GetInstanceId(), GetMapName());

    if (i_data)
        i_data->OnPlayerLeave(player);

    // if last player set unload timer
    if (!m_unloadTimer && m_mapRefManager.size() == 1)
        m_unloadTimer = (i_instanceLock && i_instanceLock->IsExpired()) ? MIN_UNLOAD_DELAY : std::max(sWorld->getIntConfig(CONFIG_INSTANCE_UNLOAD_DELAY), (uint32)MIN_UNLOAD_DELAY);

    if (i_scenario)
        i_scenario->OnPlayerExit(player);

    if (i_challengeMode)
        i_challengeMode->OnPlayerLeave(player);

    Map::RemovePlayerFromMap(player, remove);
}

void InstanceMap::CreateInstanceData()
{
    if (i_data != nullptr)
        return;

    InstanceTemplate const* mInstance = sObjectMgr->GetInstanceTemplate(GetId());
    if (mInstance)
    {
        i_script_id = mInstance->ScriptId;
        i_data = sScriptMgr->CreateInstanceData(this);
    }

    if (!i_data)
        return;

    if (!i_instanceLock || i_instanceLock->IsNew())
    {
        i_data->Create();
        return;
    }

    MapDb2Entries entries{ GetEntry(), GetMapDifficulty() };
    if (!entries.IsInstanceIdBound() && !IsRaid() && !entries.MapDifficulty->IsRestoringDungeonState() && i_owningGroupRef.isValid())
    {
        i_data->Create();
        return;
    }

    InstanceLockData const* lockData = i_instanceLock->GetInstanceInitializationData();
    i_data->SetEntranceLocation(lockData->EntranceWorldSafeLocId);
    if (!lockData->Data.empty())
    {
        TC_LOG_DEBUG("maps", "Loading instance data for `{}` with id {}", sObjectMgr->GetScriptName(i_script_id), i_InstanceId);
        i_data->Load(lockData->Data.c_str());
    }
    else
        i_data->Create();
}

void InstanceMap::TrySetOwningGroup(Group* group)
{
    if (!i_owningGroupRef.isValid())
        i_owningGroupRef.link(group, this);
}

/*
    Returns true if there are no players in the instance
*/
InstanceResetResult InstanceMap::Reset(InstanceResetMethod method)
{
    // raids can be reset if no boss was killed
    if (method != InstanceResetMethod::Expire && i_instanceLock && !i_instanceLock->IsNew())
        return InstanceResetResult::CannotReset;

    if (HavePlayers())
    {
        switch (method)
        {
            case InstanceResetMethod::Manual:
                // notify the players to leave the instance so it can be reset
                for (MapReference const& ref : m_mapRefManager)
                    ref.GetSource()->SendResetFailedNotify(GetId());
                break;
            case InstanceResetMethod::OnChangeDifficulty:
                // no client notification
                break;
            case InstanceResetMethod::Expire:
            {
                WorldPackets::Instance::RaidInstanceMessage raidInstanceMessage;
                raidInstanceMessage.Type = RAID_INSTANCE_EXPIRED;
                raidInstanceMessage.MapID = GetId();
                raidInstanceMessage.DifficultyID = GetDifficultyID();
                raidInstanceMessage.Write();

                for (MapReference const& ref : m_mapRefManager)
                    ref.GetSource()->SendDirectMessage(raidInstanceMessage.GetRawPacket());

                if (i_data)
                {
                    WorldPackets::Instance::PendingRaidLock pendingRaidLock;
                    pendingRaidLock.TimeUntilLock = 60000;
                    pendingRaidLock.CompletedMask = i_instanceLock->GetData()->CompletedEncountersMask;
                    pendingRaidLock.Extending = true;
                    pendingRaidLock.WarningOnly = GetEntry()->IsFlexLocking();
                    pendingRaidLock.Write();

                    for (MapReference const& ref : m_mapRefManager)
                    {
                        ref.GetSource()->SendDirectMessage(pendingRaidLock.GetRawPacket());

                        if (!pendingRaidLock.WarningOnly)
                            ref.GetSource()->SetPendingBind(GetInstanceId(), 60000);
                    }
                }
                break;
            }
            default:
                break;
        }

        return InstanceResetResult::NotEmpty;
    }
    else
    {
        // unloaded at next update
        m_unloadTimer = MIN_UNLOAD_DELAY;
    }

    return InstanceResetResult::Success;
}

std::string const& InstanceMap::GetScriptName() const
{
    return sObjectMgr->GetScriptName(i_script_id);
}

void InstanceMap::SetInstanceScenario(InstanceScenario* scenario)
{
    i_scenario.reset(); // sends exit packets to all players

    if (scenario)
    {
        i_scenario.reset(scenario);

        scenario->LoadInstanceData();

        DoOnPlayers([scenario](Player* player)
        {
            scenario->OnPlayerEnter(player);
        });
    }
}

void InstanceMap::SetChallengeMode(std::unique_ptr<ChallengeMode> challengeMode)
{
    i_challengeMode = std::move(challengeMode);
}

void InstanceMap::UpdateInstanceLock(UpdateBossStateSaveDataEvent const& updateSaveDataEvent)
{
    // a Mythic Keystone run never locks players to the instance
    if (i_challengeMode)
        return;

    if (i_instanceLock)
    {
        uint32 instanceCompletedEncounters = i_instanceLock->GetData()->CompletedEncountersMask | (1u << updateSaveDataEvent.DungeonEncounter->Bit);

        MapDb2Entries entries{ GetEntry(), GetMapDifficulty() };

        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

        if (entries.IsInstanceIdBound())
            sInstanceLockMgr.UpdateSharedInstanceLock(trans, InstanceLockUpdateEvent(GetInstanceId(), i_data->GetSaveData(),
                instanceCompletedEncounters, updateSaveDataEvent.DungeonEncounter, i_data->GetEntranceLocationForCompletedEncounters(instanceCompletedEncounters)));

        for (MapReference& mapReference : m_mapRefManager)
        {
            Player* player = mapReference.GetSource();
            // never instance bind GMs with GM mode enabled
            if (player->IsGameMaster())
                continue;

            InstanceLock const* playerLock = sInstanceLockMgr.FindActiveInstanceLock(player->GetGUID(), entries);
            std::string const* oldData = nullptr;
            uint32 playerCompletedEncounters = 0;
            if (playerLock)
            {
                oldData = &playerLock->GetData()->Data;
                playerCompletedEncounters = playerLock->GetData()->CompletedEncountersMask | (1u << updateSaveDataEvent.DungeonEncounter->Bit);
            }

            bool isNewLock = !playerLock || playerLock->IsNew() || playerLock->IsExpired();

            InstanceLock const* newLock = sInstanceLockMgr.UpdateInstanceLockForPlayer(trans, player->GetGUID(), entries,
                InstanceLockUpdateEvent(GetInstanceId(), i_data->UpdateBossStateSaveData(oldData ? *oldData : "", updateSaveDataEvent),
                    instanceCompletedEncounters, updateSaveDataEvent.DungeonEncounter, i_data->GetEntranceLocationForCompletedEncounters(playerCompletedEncounters)));

            if (isNewLock)
            {
                WorldPackets::Instance::InstanceSaveCreated data;
                data.Gm = player->IsGameMaster();
                player->SendDirectMessage(data.Write());

                player->GetSession()->SendCalendarRaidLockoutAdded(newLock);
            }
        }

        CharacterDatabase.CommitTransaction(trans);
    }
}

void InstanceMap::UpdateInstanceLock(UpdateAdditionalSaveDataEvent const& updateSaveDataEvent)
{
    if (i_challengeMode)
        return;

    if (i_instanceLock)
    {
        uint32 instanceCompletedEncounters = i_instanceLock->GetData()->CompletedEncountersMask;

        MapDb2Entries entries{ GetEntry(), GetMapDifficulty() };

        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

        if (entries.IsInstanceIdBound())
            sInstanceLockMgr.UpdateSharedInstanceLock(trans, InstanceLockUpdateEvent(GetInstanceId(), i_data->GetSaveData(),
                instanceCompletedEncounters, nullptr, {}));

        for (MapReference& mapReference : m_mapRefManager)
        {
            Player* player = mapReference.GetSource();
            // never instance bind GMs with GM mode enabled
            if (player->IsGameMaster())
                continue;

            InstanceLock const* playerLock = sInstanceLockMgr.FindActiveInstanceLock(player->GetGUID(), entries);
            std::string const* oldData = nullptr;
            if (playerLock)
                oldData = &playerLock->GetData()->Data;

            bool isNewLock = !playerLock || playerLock->IsNew() || playerLock->IsExpired();

            InstanceLock const* newLock = sInstanceLockMgr.UpdateInstanceLockForPlayer(trans, player->GetGUID(), entries,
                InstanceLockUpdateEvent(GetInstanceId(), i_data->UpdateAdditionalSaveData(oldData ? *oldData : "", updateSaveDataEvent),
                    instanceCompletedEncounters, nullptr, {}));

            if (isNewLock)
            {
                WorldPackets::Instance::InstanceSaveCreated data;
                data.Gm = player->IsGameMaster();
                player->SendDirectMessage(data.Write());

                player->GetSession()->SendCalendarRaidLockoutAdded(newLock);
            }
        }

        CharacterDatabase.CommitTransaction(trans);
    }
}

void InstanceMap::CreateInstanceLockForPlayer(Player* player)
{
    if (i_challengeMode)
        return;

    MapDb2Entries entries{ GetEntry(), GetMapDifficulty() };
    InstanceLock const* playerLock = sInstanceLockMgr.FindActiveInstanceLock(player->GetGUID(), entries);

    bool isNewLock = !playerLock || playerLock->IsNew() || playerLock->IsExpired();

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

    InstanceLock const* newLock = sInstanceLockMgr.UpdateInstanceLockForPlayer(trans, player->GetGUID(), entries,
        InstanceLockUpdateEvent(GetInstanceId(), i_data->GetSaveData(), i_instanceLock->GetData()->CompletedEncountersMask, nullptr, {}));

    CharacterDatabase.CommitTransaction(trans);

    if (isNewLock)
    {
        WorldPackets::Instance::InstanceSaveCreated data;
        data.Gm = player->IsGameMaster();
        player->SendDirectMessage(data.Write());

        player->GetSession()->SendCalendarRaidLockoutAdded(newLock);
    }
}

MapDifficultyEntry const* Map::GetMapDifficulty() const
{
    return sDB2Manager.GetMapDifficultyData(GetId(), GetDifficultyID());
}

uint32 Map::GetId() const
{
    return i_mapEntry->ID;
}

bool Map::Instanceable() const
{
    return i_mapEntry && i_mapEntry->Instanceable();
}

bool Map::IsDungeon() const
{
    return i_mapEntry && i_mapEntry->IsDungeon();
}

bool Map::IsNonRaidDungeon() const
{
    return i_mapEntry && i_mapEntry->IsNonRaidDungeon();
}

bool Map::IsRaid() const
{
    return i_mapEntry && i_mapEntry->IsRaid();
}

bool Map::IsLFR() const
{
    switch (i_spawnMode)
    {
        case DIFFICULTY_LFR:
        case DIFFICULTY_LFR_NEW:
            return true;
        default:
            return false;
    }
}

bool Map::IsNormal() const
{
    switch (i_spawnMode)
    {
        case DIFFICULTY_NORMAL:
        case DIFFICULTY_10_N:
        case DIFFICULTY_25_N:
        case DIFFICULTY_NORMAL_RAID:
            return true;
        default:
            return false;
    }
}

bool Map::IsHeroic() const
{
    if (DifficultyEntry const* difficulty = sDifficultyStore.LookupEntry(i_spawnMode))
    {
        if (difficulty->Flags & DIFFICULTY_FLAG_DISPLAY_HEROIC)
            return true;
    }

    // compatibility purposes of old difficulties
    switch (i_spawnMode)
    {
        case DIFFICULTY_10_HC:
        case DIFFICULTY_25_HC:
        case DIFFICULTY_HEROIC:
        case DIFFICULTY_3_MAN_SCENARIO_HC:
            return true;
        default:
            return false;
    }
}

bool Map::IsMythic() const
{
    if (DifficultyEntry const* difficulty = sDifficultyStore.LookupEntry(i_spawnMode))
        return difficulty->Flags & DIFFICULTY_FLAG_DISPLAY_MYTHIC;
    return false;
}

bool Map::IsMythicPlus() const
{
    return IsDungeon() && i_spawnMode == DIFFICULTY_MYTHIC_KEYSTONE;
}

bool Map::IsHeroicOrHigher() const
{
    return IsHeroic() || IsMythic() || IsMythicPlus();
}

bool Map::Is25ManRaid() const
{
    return IsRaid() && (i_spawnMode == DIFFICULTY_25_N || i_spawnMode == DIFFICULTY_25_HC);
}

bool Map::IsTimewalking() const
{
    return (IsDungeon() && i_spawnMode == DIFFICULTY_TIMEWALKING) || (IsRaid() && i_spawnMode == DIFFICULTY_TIMEWALKING_RAID);
}

bool Map::IsBattleground() const
{
    return i_mapEntry && i_mapEntry->IsBattleground();
}

bool Map::IsBattleArena() const
{
    return i_mapEntry && i_mapEntry->IsBattleArena();
}

bool Map::IsBattlegroundOrArena() const
{
    return i_mapEntry && i_mapEntry->IsBattlegroundOrArena();
}

bool Map::IsScenario() const
{
    return i_mapEntry && i_mapEntry->IsScenario();
}

bool Map::IsGarrison() const
{
    return i_mapEntry && i_mapEntry->IsGarrison();
}

bool Map::IsAlwaysActive() const
{
    return IsBattlegroundOrArena();
}

bool Map::GetEntrancePos(int32 &mapid, float &x, float &y)
{
    if (!i_mapEntry)
        return false;
    return i_mapEntry->GetEntrancePos(mapid, x, y);
}

uint32 InstanceMap::GetMaxPlayers() const
{
    MapDifficultyEntry const* mapDiff = GetMapDifficulty();
    if (mapDiff && mapDiff->MaxPlayers)
        return mapDiff->MaxPlayers;

    return GetEntry()->MaxPlayers;
}

TeamId InstanceMap::GetTeamIdInInstance() const
{
    if (sWorldStateMgr->GetValue(WS_TEAM_IN_INSTANCE_ALLIANCE, this))
        return TEAM_ALLIANCE;
    if (sWorldStateMgr->GetValue(WS_TEAM_IN_INSTANCE_HORDE, this))
        return TEAM_HORDE;
    return TEAM_NEUTRAL;
}

/* ******* Battleground Instance Maps ******* */

BattlegroundMap::BattlegroundMap(uint32 id, time_t expiry, uint32 InstanceId, Difficulty spawnMode)
  : Map(id, expiry, InstanceId, spawnMode), m_bg(nullptr), _battlegroundScript(nullptr), _scriptId(0)
{
    //lets initialize visibility distance for BG/Arenas
    BattlegroundMap::InitVisibilityDistance();
}

BattlegroundMap::~BattlegroundMap()
{
    if (m_bg)
    {
        //unlink to prevent crash, always unlink all pointer reference before destruction
        m_bg->SetBgMap(nullptr);
        m_bg = nullptr;
    }
}

void BattlegroundMap::InitVisibilityDistance()
{
    //init visibility distance for BG/Arenas
    m_VisibleDistance        = sWorld->getFloatConfig(IsBattleArena() ? CONFIG_MAX_VISIBILITY_DISTANCE_ARENA : CONFIG_MAX_VISIBILITY_DISTANCE_BATTLEGROUND);
    m_VisibilityNotifyPeriod = sWorld->getIntConfig(IsBattleArena() ? CONFIG_VISIBILITY_NOTIFY_PERIOD_ARENA : CONFIG_VISIBILITY_NOTIFY_PERIOD_BATTLEGROUND);
}

std::string const& BattlegroundMap::GetScriptName() const
{
    return sObjectMgr->GetScriptName(_scriptId);
}

void BattlegroundMap::InitScriptData()
{
    if (_battlegroundScript)
        return;

    ASSERT(GetBG(), "Battleground not set yet!");

    if (BattlegroundScriptTemplate const* scriptTemplate = sBattlegroundMgr->FindBattlegroundScriptTemplate(GetId(), GetBG()->GetTypeID()))
    {
        _scriptId = scriptTemplate->ScriptId;
        _battlegroundScript.reset(sScriptMgr->CreateBattlegroundData(this));
    }

    // Make sure every battleground has a default script
    if (!_battlegroundScript)
    {
        if (IsBattleArena())
            _battlegroundScript = std::make_unique<ArenaScript>(this);
        else
            _battlegroundScript = std::make_unique<BattlegroundScript>(this);
    }
}

TransferAbortParams BattlegroundMap::CannotEnter(Player* player)
{
    if (player->GetMapRef().getTarget() == this)
    {
        TC_LOG_ERROR("maps", "BGMap::CannotEnter - player {} is already in map!", player->GetGUID().ToString());
        ABORT();
        return TRANSFER_ABORT_ERROR;
    }

    if (player->GetBattlegroundId() != GetInstanceId())
        return TRANSFER_ABORT_LOCKED_TO_DIFFERENT_INSTANCE;

    // player number limit is checked in bgmgr, no need to do it here

    return Map::CannotEnter(player);
}

bool BattlegroundMap::AddPlayerToMap(Player* player, bool initPlayer /*= true*/)
{
    player->m_InstanceValid = true;
    return Map::AddPlayerToMap(player, initPlayer);
}

void BattlegroundMap::RemovePlayerFromMap(Player* player, bool remove)
{
    TC_LOG_DEBUG("maps", "MAP: Removing player '{}' from bg '{}' of map '{}' before relocating to another map", player->GetName(), GetInstanceId(), GetMapName());
    Map::RemovePlayerFromMap(player, remove);
}

void BattlegroundMap::SetUnload()
{
    m_unloadTimer = MIN_UNLOAD_DELAY;
}

void BattlegroundMap::RemoveAllPlayers()
{
    if (HavePlayers())
        for (MapRefManager::iterator itr = m_mapRefManager.begin(); itr != m_mapRefManager.end(); ++itr)
            if (Player* player = itr->GetSource())
                if (!player->IsBeingTeleportedFar())
                    player->TeleportTo(player->GetBattlegroundEntryPoint());
}

void BattlegroundMap::Update(uint32 diff)
{
    Map::Update(diff);
    _battlegroundScript->OnUpdate(diff);
}

AreaTrigger* Map::GetAreaTrigger(ObjectGuid const& guid)
{
    return GetWorldObjectInObjectsStore<AreaTrigger>(guid);
}

SceneObject* Map::GetSceneObject(ObjectGuid const& guid)
{
    return GetWorldObjectInObjectsStore<SceneObject>(guid);
}

Conversation* Map::GetConversation(ObjectGuid const& guid)
{
    return GetWorldObjectInObjectsStore<Conversation>(guid);
}

Player* Map::GetPlayer(ObjectGuid const& guid)
{
    return ObjectAccessor::GetPlayer(this, guid);
}

Corpse* Map::GetCorpse(ObjectGuid const& guid)
{
    return GetWorldObjectInObjectsStore<Corpse>(guid);
}

Creature* Map::GetCreature(ObjectGuid const& guid)
{
    return GetWorldObjectInObjectsStore<Creature>(guid);
}

DynamicObject* Map::GetDynamicObject(ObjectGuid const& guid)
{
    return GetWorldObjectInObjectsStore<DynamicObject>(guid);
}

GameObject* Map::GetGameObject(ObjectGuid const& guid)
{
    return GetWorldObjectInObjectsStore<GameObject>(guid);
}

Pet* Map::GetPet(ObjectGuid const& guid)
{
    return GetWorldObjectInObjectsStore<Pet>(guid);
}

Transport* Map::GetTransport(ObjectGuid const& guid)
{
    if (!guid.IsMOTransport())
        return nullptr;

    GameObject* go = GetGameObject(guid);
    return go ? go->ToTransport() : nullptr;
}

// Which shard a given spawnId's respawn/by-spawnId-store data lives in - derived purely from
// that spawn's static home position (sObjectMgr spawn data), never from a live instance's
// current position, so insert/remove/lookup for the same spawnId always agree on the same
// shard regardless of how far a live instance may have since moved. See ARGUSCORE_FIXES.md,
// "MAJOR FEATURE PROPOSAL - Continent Map Spatial Partitioning", Phase 1.
uint32 Map::GetPartitionIndexForPosition(float x, float y) const
{
    // Fast-path null check kept here too (duplicated in GetPartitionIndexForGrid below) rather
    // than only in the callee, so an unpartitioned map skips the grid-coord computation itself,
    // not just the layout lookup - matches this method's own "0 immediately... without even a
    // grid-coord computation" documented fast path (Map.h).
    if (!_cachedPartitionLayout)
        return 0;

    GridCoord gridCoord = Trinity::ComputeGridCoord(x, y);
    return GetPartitionIndexForGrid(gridCoord.x_coord, gridCoord.y_coord);
}

// Grid-coordinate-based partition lookup, factored out of GetPartitionIndexForPosition (Phase 4,
// ARGUSCORE_FIXES.md) - the cross-partition transfer hook already has a destination Cell's grid
// coordinates on hand (from MapObjectCellRelocation's new_cell) before the object's own Relocate()
// has even run, so it can call this directly rather than round-tripping through a float position
// that isn't authoritative yet.
uint32 Map::GetPartitionIndexForGrid(uint32 gridX, uint32 gridY) const
{
    // _cachedPartitionLayout, not a live sMapPartitionMgr->GetLayout(GetId()) query - see that
    // member's own comment for why (a live query can both dangle across a config reload and
    // desync from this Map's already-fixed-size shard vectors).
    if (!_cachedPartitionLayout)
        return 0;

    return _cachedPartitionLayout->GetPartitionIndex(gridX, gridY).value_or(0);
}

uint32 Map::GetPartitionIndexForObject(WorldObject const* obj) const
{
    return GetPartitionIndexForPosition(obj->GetPositionX(), obj->GetPositionY());
}

uint32 Map::ShardOf(WorldObject const* obj) const
{
    if (GetShardCount() <= 1) // MP-082: no shard index is kept for a single-shard map
        return 0;

    // Phase 3 redesign (ARGUSCORE_FIXES.md) - see _objectShardIndexLock's own comment (Map.h).
    std::shared_lock<std::shared_mutex> lock(_objectShardIndexLock);
    auto it = _objectShardIndex.find(obj->GetGUID());
    if (it != _objectShardIndex.end())
        return it->second;
    lock.unlock();
    return GetPartitionIndexForObject(obj);
}

bool Map::IsCrossPartition(WorldObject const* a, WorldObject const* b) const
{
    if (a == b)
        return IsUnsafeForCurrentThreadToTouch(a);
    return IsUnsafeForCurrentThreadToTouch(a) || IsUnsafeForCurrentThreadToTouch(b);
}

bool Map::IsUnsafeForCurrentThreadToTouch(WorldObject const* obj) const
{
    if (GetShardCount() == 1 || _tickForceDisabled)
        return false;

    Optional<uint32> currentSlot = CurrentFanOutShardForThisMap();
    if (!currentSlot)
        return false; // serial code: nothing else runs on this map right now

    // The registered cell of a grid object is only changed by the serial move lists, so it is stable for the whole
    // parallel phase even while the owning worker moves the object. Positions are used only for types without one.
    auto registeredCell = &Map::FanOutRegisteredCell;

    uint32 gridX, gridY;
    if (Cell const* cell = registeredCell(obj))
    {
        gridX = cell->GridX();
        gridY = cell->GridY();
    }
    else
    {
        CellCoord coord = Trinity::ComputeCellCoord(obj->GetPositionX(), obj->GetPositionY());
        if (!coord.IsCoordValid())
            return true;
        gridX = coord.x_coord / MAX_NUMBER_OF_CELLS;
        gridY = coord.y_coord / MAX_NUMBER_OF_CELLS;
    }

    Optional<uint32> owner = GetFanOutGridOwner(gridX, gridY);
    return !owner || *owner != *currentSlot;
}

namespace
{
    // MP-052: moves every stored object whose bookkeeping shard disagrees with its position back to the latter.
    struct PartitionBookkeepingResyncWorker
    {
        Map* MapPtr;

        template <typename ObjectType>
        void Visit(std::unordered_map<ObjectGuid, ObjectType*> const& objects)
        {
            // collected first: the transfer erases from the container being walked
            std::vector<ObjectType*> stale;
            for (auto const& [guid, obj] : objects)
                if (MapPtr->ShardOf(obj) != MapPtr->GetPartitionIndexForObject(obj))
                    stale.push_back(obj);

            for (ObjectType* obj : stale)
                MapPtr->TransferObjectToPartition<ObjectType>(obj, MapPtr->GetPartitionIndexForObject(obj));
        }
    };
}

void Map::ResyncPartitionBookkeeping()
{
    PartitionBookkeepingResyncWorker worker{ this };
    TypeContainerVisitor<PartitionBookkeepingResyncWorker, MapStoredObjectTypesContainer> visitor(worker);
    for (uint32 shard = 0; shard < GetObjectsStoreShardCount(); ++shard)
        visitor.Visit(GetObjectsStoreShard(shard));
}

uint32 Map::GetPartitionIndexForSpawnId(SpawnObjectType type, ObjectGuid::LowType spawnId) const
{
    // MP-082: a 1x1 layout has one shard too - no cache, no lock.
    if (!_cachedPartitionLayout || GetShardCount() <= 1)
        return 0;

    std::unordered_map<ObjectGuid::LowType, uint32>* cache = nullptr;
    std::shared_mutex* cacheLock = nullptr;
    switch (type)
    {
        case SPAWN_TYPE_CREATURE:    cache = &_creatureSpawnIdShardCache;    cacheLock = &_creatureSpawnIdShardCacheLock;    break;
        case SPAWN_TYPE_GAMEOBJECT:  cache = &_gameObjectSpawnIdShardCache;  cacheLock = &_gameObjectSpawnIdShardCacheLock;  break;
        case SPAWN_TYPE_AREATRIGGER: cache = &_areaTriggerSpawnIdShardCache; cacheLock = &_areaTriggerSpawnIdShardCacheLock; break;
        default:                     return 0;
    }

    // Cached rather than recomputed on every call - see this method's own declaration comment
    // (Map.h) for why: Creature::DeleteFromDB/GameObject::DeleteFromDB delete the spawn's
    // sObjectMgr entry before the actual instance removal runs, so a recompute at remove time
    // could silently fall back to shard 0 and erase from the wrong shard.
    //
    // Phase 3 redesign, Stage 4 (ARGUSCORE_FIXES.md) - see the cache members' own comment (Map.h)
    // for why this is locked rather than pre-populated. Returns the shard by value while still
    // under the lock in both branches - unordered_map gives no reference stability across a
    // rehash, so nothing from `cache` may escape the lock.
    {
        std::shared_lock<std::shared_mutex> lock(*cacheLock);
        auto it = cache->find(spawnId);
        if (it != cache->end())
            return it->second;
    }

    SpawnData const* data = sObjectMgr->GetSpawnData(type, spawnId);
    if (!data)
        return 0; // nothing to cache - matches the pre-existing defensive fallback

    uint32 shard = GetPartitionIndexForPosition(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY());

    std::unique_lock<std::shared_mutex> lock(*cacheLock);
    cache->emplace(spawnId, shard);
    return shard;
}

void Map::AddCreatureToSpawnIdStore(ObjectGuid::LowType spawnId, Creature* creature)
{
    // Stage 9 follow-up fix (ARGUSCORE_FIXES.md) - see _creatureBySpawnIdStoreLock's own comment,
    // Map.h.
    auto lock = LockIfPartitioned<std::unique_lock<std::shared_mutex>>(_creatureBySpawnIdStoreLock);
    _creatureBySpawnIdStore[GetPartitionIndexForSpawnId(SPAWN_TYPE_CREATURE, spawnId)].insert(std::make_pair(spawnId, creature));
}

void Map::RemoveCreatureFromSpawnIdStore(ObjectGuid::LowType spawnId, Creature* creature)
{
    auto lock = LockIfPartitioned<std::unique_lock<std::shared_mutex>>(_creatureBySpawnIdStoreLock);
    Trinity::Containers::MultimapErasePair(_creatureBySpawnIdStore[GetPartitionIndexForSpawnId(SPAWN_TYPE_CREATURE, spawnId)], spawnId, creature);
}

Map::CreatureBySpawnIdResult Map::GetCreaturesBySpawnId(ObjectGuid::LowType spawnId) const
{
    CreatureBySpawnIdResult result;
    auto lock = LockIfPartitioned<std::shared_lock<std::shared_mutex>>(_creatureBySpawnIdStoreLock);
    auto bounds = _creatureBySpawnIdStore[GetPartitionIndexForSpawnId(SPAWN_TYPE_CREATURE, spawnId)].equal_range(spawnId);
    for (auto itr = bounds.first; itr != bounds.second; ++itr)
        result.push_back(itr->second);
    return result;
}

void Map::AddAreaTriggerToSpawnIdStore(ObjectGuid::LowType spawnId, AreaTrigger* areaTrigger)
{
    auto lock = LockIfPartitioned<std::unique_lock<std::shared_mutex>>(_areaTriggerBySpawnIdStoreLock);
    _areaTriggerBySpawnIdStore[GetPartitionIndexForSpawnId(SPAWN_TYPE_AREATRIGGER, spawnId)].insert(std::make_pair(spawnId, areaTrigger));
}

void Map::RemoveAreaTriggerFromSpawnIdStore(ObjectGuid::LowType spawnId, AreaTrigger* areaTrigger)
{
    auto lock = LockIfPartitioned<std::unique_lock<std::shared_mutex>>(_areaTriggerBySpawnIdStoreLock);
    Trinity::Containers::MultimapErasePair(_areaTriggerBySpawnIdStore[GetPartitionIndexForSpawnId(SPAWN_TYPE_AREATRIGGER, spawnId)], spawnId, areaTrigger);
}

void Map::AddGameObjectToSpawnIdStore(ObjectGuid::LowType spawnId, GameObject* go)
{
    auto lock = LockIfPartitioned<std::unique_lock<std::shared_mutex>>(_gameobjectBySpawnIdStoreLock);
    _gameobjectBySpawnIdStore[GetPartitionIndexForSpawnId(SPAWN_TYPE_GAMEOBJECT, spawnId)].insert(std::make_pair(spawnId, go));
}

void Map::RemoveGameObjectFromSpawnIdStore(ObjectGuid::LowType spawnId, GameObject* go)
{
    auto lock = LockIfPartitioned<std::unique_lock<std::shared_mutex>>(_gameobjectBySpawnIdStoreLock);
    Trinity::Containers::MultimapErasePair(_gameobjectBySpawnIdStore[GetPartitionIndexForSpawnId(SPAWN_TYPE_GAMEOBJECT, spawnId)], spawnId, go);
}

Map::GameObjectBySpawnIdResult Map::GetGameObjectsBySpawnId(ObjectGuid::LowType spawnId) const
{
    GameObjectBySpawnIdResult result;
    auto lock = LockIfPartitioned<std::shared_lock<std::shared_mutex>>(_gameobjectBySpawnIdStoreLock);
    auto bounds = _gameobjectBySpawnIdStore[GetPartitionIndexForSpawnId(SPAWN_TYPE_GAMEOBJECT, spawnId)].equal_range(spawnId);
    for (auto itr = bounds.first; itr != bounds.second; ++itr)
        result.push_back(itr->second);
    return result;
}

Creature* Map::GetCreatureBySpawnId(ObjectGuid::LowType spawnId) const
{
    CreatureBySpawnIdResult creatures = GetCreaturesBySpawnId(spawnId);
    if (creatures.empty())
        return nullptr;

    auto creatureItr = std::find_if(creatures.begin(), creatures.end(), [](Creature* creature) { return creature->IsAlive(); });
    return creatureItr != creatures.end() ? *creatureItr : creatures.front();
}

GameObject* Map::GetGameObjectBySpawnId(ObjectGuid::LowType spawnId) const
{
    GameObjectBySpawnIdResult gameObjects = GetGameObjectsBySpawnId(spawnId);
    if (gameObjects.empty())
        return nullptr;

    auto gameObjectItr = std::find_if(gameObjects.begin(), gameObjects.end(), [](GameObject* go) { return go->isSpawned(); });
    return gameObjectItr != gameObjects.end() ? *gameObjectItr : gameObjects.front();
}

void Map::TransferWorldObjectToPartition(WorldObject* root, uint32 targetShard)
{
    // MP-001: the group is a graph with cycles (a vehicle's driver holds the vehicle in m_Controlled while the
    // vehicle's seat holds the driver), so walk it with a visited worklist instead of unbounded recursion.
    boost::container::small_vector<WorldObject*, 8> group;
    group.push_back(root);
    auto enqueue = [&group](WorldObject* member)
    {
        if (std::find(group.begin(), group.end(), member) == group.end())
            group.push_back(member);
    };

    for (std::size_t i = 0; i < group.size(); ++i)
    {
        WorldObject* obj = group[i];
        if (Unit* unit = obj->ToUnit())
        {
            if (Pet* pet = unit->ToPet())
                TransferObjectToPartition<Pet>(pet, targetShard);
            else if (Creature* creature = unit->ToCreature())
                TransferObjectToPartition<Creature>(creature, targetShard);

            // Atomic group pinning (Piece 4, ARGUSCORE_FIXES.md) - a pet/guardian's own follow-AI
            // has no way to notice its owner's bookkeeping shard changed without the owner's
            // position also changing, so every controlled unit has to be moved explicitly here
            // rather than relying on it to catch up on its own. m_Controlled is the same container
            // Unit::DealDamage already walks for its OwnerAttackedBy notify. Recurses through this
            // same function (not a direct TransferObjectToPartition<Pet> call) specifically because
            // m_Controlled holds every Minion the owner controls, not just true Pet-class instances -
            // an independent review caught that the original Pet-only version silently dropped
            // Guardian-type minions (Water Elemental/DK ghoul-style summons: Guardian derives from
            // Minion but not from Pet, so ToPet() returns nullptr for them even though they're still
            // real, transferable, _objectsStore-tracked Creatures), leaving their bookkeeping shard
            // permanently mismatched from their controlling owner's - exactly the split this
            // mechanism exists to prevent. Recursing also correctly picks up a controlled unit's own
            // vehicle-passenger chain, if it ever has one, for free.
            for (Unit* controlled : unit->m_Controlled)
                enqueue(controlled);

            // Vehicle+passenger atomicity (Phase 4, ARGUSCORE_FIXES.md) - Vehicle::RelocatePassengers
            // relocates each seat independently with zero group atomicity today (confirmed by reading
            // it in full - a real, pre-existing gap, not something this introduces). Rather than
            // touching that core relocation logic, every current passenger is walked here and pinned
            // to the same shard as its vehicle - symmetric to the m_Controlled pet-walk above, and
            // naturally recursive for a vehicle-riding-a-vehicle passenger chain (TransferWorldObjectToPartition
            // calling itself on that passenger's own Unit branch).
            if (Vehicle* vehicle = unit->GetVehicleKit())
                for (auto const& [seatId, seat] : vehicle->Seats)
                    if (Unit* passenger = ObjectAccessor::GetUnit(*unit, seat.Passenger.Guid))
                        enqueue(passenger);

            continue;
        }

        if (GameObject* go = obj->ToGameObject())
            TransferObjectToPartition<GameObject>(go, targetShard);
        else if (AreaTrigger* areaTrigger = obj->ToAreaTrigger())
            TransferObjectToPartition<AreaTrigger>(areaTrigger, targetShard);
        else if (DynamicObject* dynObj = obj->ToDynObject())
        {
            // Review finding (code-review deep-dive fix, ARGUSCORE_FIXES.md) - this comment
            // previously claimed "DynamicObject has no ToDynamicObject() convenience accessor on
            // WorldObject/Object", which was simply wrong (Object::ToDynObject() has existed all
            // along, Object.h) - the raw reinterpret_cast this branch used instead was an
            // unnecessary, type-unsafe workaround for a mistaken premise, not a genuine gap. Using
            // the real accessor here instead. This branch is presently unreachable in practice
            // (Map::MoveAllDynamicObjectsInMoveList, the only caller of DynamicObjectCellRelocation,
            // has zero call sites anywhere in src/ - a pre-existing, unrelated bug, see
            // ARGUSCORE_FIXES.md), but is kept correct anyway so it isn't a silent landmine for
            // whoever eventually fixes that: without it, a DynamicObject crossing a partition
            // boundary would silently keep a permanently stale _objectShardIndex entry, the exact bug
            // this branch prevents for AreaTrigger above.
            TransferObjectToPartition<DynamicObject>(dynObj, targetShard);
        }
    }
}

void Map::HandleCrossPartitionTransfer(WorldObject* obj, uint32 targetShard)
{
    if (Unit* unit = obj->ToUnit())
    {
        // Piece 3 (ARGUSCORE_FIXES.md) - never let ordinary position-based transfer split a live
        // combat/threat group. Refusing the move instead would leave the bookkeeping mismatch
        // permanent (nothing re-evaluates it once combat ends unless the object crosses another
        // grid), so drag every current reference partner onto the new shard instead, reusing the
        // exact primitive Phase 5 already built. A Player reference partner is a no-op through
        // TransferWorldObjectToPartition - the same already-accepted gap ResolveCrossPartitionPair
        // documents, not a new one.
        if (unit->GetCombatManager().HasCombat())
        {
            for (auto const& [guid, ref] : unit->GetCombatManager().GetPvECombatRefs())
                if (Unit* other = ref->GetOther(unit))
                    TransferWorldObjectToPartition(other, targetShard);
            for (auto const& [guid, ref] : unit->GetCombatManager().GetPvPCombatRefs())
                if (Unit* other = ref->GetOther(unit))
                    TransferWorldObjectToPartition(other, targetShard);
        }
    }

    TransferWorldObjectToPartition(obj, targetShard);
}

void Map::ResolveCrossPartitionPair(WorldObject* a, WorldObject* b)
{
    uint32 shardA = ShardOf(a);
    uint32 shardB = ShardOf(b);
    if (shardA == shardB)
    {
        // Phase 3 redesign (ARGUSCORE_FIXES.md) - IsCrossPartition can flag a pair whose
        // bookkeeping shard (ShardOf) already agrees but whose LIVE position doesn't (see
        // IsCrossPartition's own comment on why both are checked). This function can only move
        // BOOKKEEPING - it cannot move either side's actual position - so when bookkeeping
        // already agrees, there is nothing here that can make GetPartitionIndexForObject(a) equal
        // GetPartitionIndexForObject(b) too; that only changes when one side's own ordinary
        // cell-relocation processing (EnqueueCrossPartitionTransferIfNeeded) next updates its
        // bookkeeping to match its own current position. An earlier version of this fix tried to
        // "recompute from live position and transfer anyway" here - an independent review found
        // that could silently no-op in one sub-case (transferring b to a shard ShardOf(b) already
        // equals, since TransferObjectToPartition's own no-op check compares against ShardOf, the
        // very thing this branch means already agrees) and oscillate bookkeeping back and forth
        // forever in another. A genuine no-op is correct here: the pair keeps deferring through
        // the barrier on every interaction until positions naturally reconverge, which is safe
        // (every deferred replay still runs, just serially) if not maximally efficient - exactly
        // the "boundary churn" scenario the original design record already gates behind a
        // mandatory adversarial stress test, not a correctness gap to paper over with a transfer
        // that cannot actually help.
        return;
    }

    // Must stay in sync with TransferWorldObjectToPartition's actual dispatch (Unit->{Pet,
    // Creature}, GameObject, AreaTrigger, DynamicObject) - this only matters in practice for
    // Aura::UpdateTargetMap's guard (SpellAuras.cpp), whose owner side can be a DynamicObject
    // for a DYNOBJ_AURA_TYPE aura; every other caller of this function only ever passes Units.
    auto isTransferable = [](WorldObject const* obj)
    {
        if (Unit const* unit = obj->ToUnit())
            return unit->ToPet() != nullptr || unit->ToCreature() != nullptr;
        if (obj->ToGameObject() || obj->ToAreaTrigger())
            return true;
        return obj->GetTypeId() == TYPEID_DYNAMICOBJECT;
    };

    if (isTransferable(b))
        TransferWorldObjectToPartition(b, shardA);
    else if (isTransferable(a))
        TransferWorldObjectToPartition(a, shardB);
}

AreaTrigger* Map::GetAreaTriggerBySpawnId(ObjectGuid::LowType spawnId) const
{
    // Stage 9 follow-up fix (ARGUSCORE_FIXES.md) - see _areaTriggerBySpawnIdStoreLock's own
    // comment, Map.h.
    auto lock = LockIfPartitioned<std::shared_lock<std::shared_mutex>>(_areaTriggerBySpawnIdStoreLock);
    auto const bounds = _areaTriggerBySpawnIdStore[GetPartitionIndexForSpawnId(SPAWN_TYPE_AREATRIGGER, spawnId)].equal_range(spawnId);
    if (bounds.first == bounds.second)
        return nullptr;

    return bounds.first->second;
}

void Map::UpdateIteratorBack(Player* player)
{
    if (&*m_mapRefIter == &player->GetMapRef())
        --m_mapRefIter;
}

void Map::SaveRespawnTime(SpawnObjectType type, ObjectGuid::LowType spawnId, uint32 entry, time_t respawnTime, uint32 gridId, CharacterDatabaseTransaction dbTrans, bool startup)
{
    SpawnMetadata const* data = sObjectMgr->GetSpawnMetadata(type, spawnId);
    if (!data)
    {
        TC_LOG_ERROR("maps", "Map {} attempt to save respawn time for nonexistant spawnid ({},{}).", GetId(), type, spawnId);
        return;
    }

    // MP-018: AddRespawnInfo cannot report success from a fan-out worker, and the DB write depends on it, so the
    // whole save is replayed at the barrier. No transaction on replay: the caller's may already be committed by then.
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([type, spawnId, entry, respawnTime, gridId, startup](Map* map)
        {
            map->SaveRespawnTime(type, spawnId, entry, respawnTime, gridId, nullptr, startup);
        });
        return;
    }

    if (!respawnTime)
    {
        // Delete only
        RemoveRespawnTime(data->type, data->spawnId, dbTrans);
        return;
    }

    RespawnInfo ri;
    ri.type = data->type;
    ri.spawnId = data->spawnId;
    ri.entry = entry;
    ri.respawnTime = respawnTime;
    ri.gridId = gridId;
    bool success = AddRespawnInfo(ri);

    if (startup)
    {
        if (!success)
            TC_LOG_ERROR("maps", "Attempt to load saved respawn {} for ({},{}) failed - duplicate respawn? Skipped.", respawnTime, uint32(type), spawnId);
    }
    else if (success)
        SaveRespawnInfoDB(ri, dbTrans);
}

void Map::SaveRespawnInfoDB(RespawnInfo const& info, CharacterDatabaseTransaction dbTrans)
{
    if (Instanceable())
        return;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_RESPAWN);
    stmt->setUInt16(0, info.type);
    stmt->setUInt64(1, info.spawnId);
    stmt->setInt64(2, info.respawnTime);
    stmt->setUInt16(3, GetId());
    stmt->setUInt32(4, GetInstanceId());
    CharacterDatabase.ExecuteOrAppend(dbTrans, stmt);
}

void Map::LoadRespawnTimes()
{
    if (Instanceable())
        return;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_RESPAWNS);
    stmt->setUInt16(0, GetId());
    stmt->setUInt32(1, GetInstanceId());
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            SpawnObjectType type = SpawnObjectType(fields[0].GetUInt16());
            ObjectGuid::LowType spawnId = fields[1].GetUInt64();
            time_t respawnTime = fields[2].GetInt64();

            if (SpawnData::TypeHasData(type))
            {
                if (SpawnData const* data = sObjectMgr->GetSpawnData(type, spawnId))
                    SaveRespawnTime(type, spawnId, data->id, time_t(respawnTime), Trinity::ComputeGridCoord(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY()).GetId(), nullptr, true);
                else
                    TC_LOG_ERROR("maps", "Loading saved respawn time of {} for spawnid ({},{}) - spawn does not exist, ignoring", respawnTime, uint32(type), spawnId);
            }
            else
            {
                TC_LOG_ERROR("maps", "Loading saved respawn time of {} for spawnid ({},{}) - invalid spawn type, ignoring", respawnTime, uint32(type), spawnId);
            }

        } while (result->NextRow());
    }
}

void Map::DeleteRespawnTimesInDB()
{
    if (Instanceable())
        return;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_ALL_RESPAWNS);
    stmt->setUInt16(0, GetId());
    stmt->setUInt32(1, GetInstanceId());
    CharacterDatabase.Execute(stmt);
}

time_t Map::GetLinkedRespawnTime(ObjectGuid guid) const
{
    ObjectGuid linkedGuid = sObjectMgr->GetLinkedRespawnGuid(guid);
    switch (linkedGuid.GetHigh())
    {
        case HighGuid::Creature:
            return GetCreatureRespawnTime(linkedGuid.GetCounter());
        case HighGuid::GameObject:
            return GetGORespawnTime(linkedGuid.GetCounter());
        default:
            break;
    }

    return time_t(0);
}

void Map::LoadCorpseData()
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CORPSES);
    stmt->setUInt32(0, GetId());
    stmt->setUInt32(1, GetInstanceId());

    //        0     1     2     3            4      5          6          7       8       9      10        11    12          13          14
    // SELECT posX, posY, posZ, orientation, mapId, displayId, itemCache, bytes1, bytes2, flags, dynFlags, time, corpseType, instanceId, guid FROM corpse WHERE mapId = ? AND instanceId = ?
    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
        return;

    std::unordered_map<ObjectGuid::LowType, std::unordered_set<uint32>> phases;

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CORPSE_PHASES);
    stmt->setUInt32(0, GetId());
    stmt->setUInt32(1, GetInstanceId());

    //        0          1
    // SELECT OwnerGuid, PhaseId FROM corpse_phases cp LEFT JOIN corpse c ON cp.OwnerGuid = c.guid WHERE c.mapId = ? AND c.instanceId = ?
    if (PreparedQueryResult phaseResult = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = phaseResult->Fetch();
            ObjectGuid::LowType guid = fields[0].GetUInt64();
            uint32 phaseId = fields[1].GetUInt32();

            phases[guid].insert(phaseId);

        } while (phaseResult->NextRow());
    }

    do
    {
        Field* fields = result->Fetch();
        CorpseType type = CorpseType(fields[12].GetUInt8());
        ObjectGuid::LowType guid = fields[14].GetUInt64();
        if (type >= MAX_CORPSE_TYPE || type == CORPSE_BONES)
        {
            TC_LOG_ERROR("misc", "Corpse (guid: {}) have wrong corpse type ({}), not loading.", guid, type);
            continue;
        }

        Corpse* corpse = new Corpse(type);
        if (!corpse->LoadCorpseFromDB(GenerateLowGuid<HighGuid::Corpse>(), fields))
        {
            delete corpse;
            continue;
        }

        for (uint32 phaseId : phases[guid])
            PhasingHandler::AddPhase(corpse, phaseId, false);

        AddCorpse(corpse);

    } while (result->NextRow());
}

void Map::DeleteCorpseData()
{
    // DELETE cp, c FROM corpse_phases cp INNER JOIN corpse c ON cp.OwnerGuid = c.guid WHERE c.mapId = ? AND c.instanceId = ?
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CORPSES_FROM_MAP);
    stmt->setUInt32(0, GetId());
    stmt->setUInt32(1, GetInstanceId());
    CharacterDatabase.Execute(stmt);
}

void Map::AddCorpse(Corpse* corpse)
{
    corpse->SetMap(this);

    _corpsesByCell[corpse->GetCellCoord().GetId()].insert(corpse);
    if (corpse->GetType() != CORPSE_BONES)
        _corpsesByPlayer[corpse->GetOwnerGUID()] = corpse;
    else
        _corpseBones.insert(corpse);
}

void Map::RemoveCorpse(Corpse* corpse)
{
    ASSERT(corpse);

    corpse->UpdateObjectVisibilityOnDestroy();
    if (corpse->IsInGrid())
        RemoveFromMap(corpse, false);
    else
    {
        corpse->RemoveFromWorld();
        corpse->ResetMap();
    }

    _corpsesByCell[corpse->GetCellCoord().GetId()].erase(corpse);
    if (corpse->GetType() != CORPSE_BONES)
        _corpsesByPlayer.erase(corpse->GetOwnerGUID());
    else
        _corpseBones.erase(corpse);
}

Corpse* Map::ConvertCorpseToBones(ObjectGuid const& ownerGuid, bool insignia /*= false*/)
{
    Corpse* corpse = GetCorpseByPlayer(ownerGuid);
    if (!corpse)
        return nullptr;

    RemoveCorpse(corpse);

    // remove corpse from DB
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    corpse->DeleteFromDB(trans);
    CharacterDatabase.CommitTransaction(trans);

    Corpse* bones = nullptr;

    // create the bones only if the map and the grid is loaded at the corpse's location
    // ignore bones creating option in case insignia
    if ((insignia ||
        (IsBattlegroundOrArena() ? sWorld->getBoolConfig(CONFIG_DEATH_BONES_BG_OR_ARENA) : sWorld->getBoolConfig(CONFIG_DEATH_BONES_WORLD))) &&
        !IsRemovalGrid(corpse->GetPositionX(), corpse->GetPositionY()))
    {
        // Create bones, don't change Corpse
        bones = new Corpse();
        bones->Create(corpse->GetGUID().GetCounter(), this);

        for (uint8 i = OBJECT_FIELD_GUID + 4; i < CORPSE_END; ++i)                    // don't overwrite guid
            bones->SetUInt32Value(i, corpse->GetUInt32Value(i));

        bones->SetCellCoord(corpse->GetCellCoord());
        bones->Relocate(corpse->GetPositionX(), corpse->GetPositionY(), corpse->GetPositionZ(), corpse->GetOrientation());

        bones->SetUInt32Value(CORPSE_FIELD_FLAGS, corpse->GetUInt32Value(CORPSE_FIELD_FLAGS) | CORPSE_FLAG_BONES);

        PhasingHandler::InheritPhaseShift(bones, corpse);

        AddCorpse(bones);

        bones->UpdatePositionData();
        bones->SetZoneScript();

        // add bones in grid store if grid loaded where corpse placed
        AddToMap(bones);
    }

    // all references to the corpse should be removed at this point
    delete corpse;

    return bones;
}

void Map::RemoveOldCorpses()
{
    time_t now = GameTime::GetGameTime();

    std::vector<ObjectGuid> corpses;
    corpses.reserve(_corpsesByPlayer.size());

    for (auto const& p : _corpsesByPlayer)
        if (p.second->IsExpired(now))
            corpses.push_back(p.first);

    for (ObjectGuid const& ownerGuid : corpses)
        ConvertCorpseToBones(ownerGuid);

    std::vector<Corpse*> expiredBones;
    for (Corpse* bones : _corpseBones)
        if (bones->IsExpired(now))
            expiredBones.push_back(bones);

    for (Corpse* bones : expiredBones)
    {
        RemoveCorpse(bones);
        delete bones;
    }
}

void Map::SendZoneDynamicInfo(uint32 zoneId, Player* player) const
{
    auto itr = _zoneDynamicInfo.find(zoneId);
    if (itr == _zoneDynamicInfo.end())
        return;

    if (uint32 music = itr->second.MusicId)
        player->SendDirectMessage(WorldPackets::Misc::PlayMusic(music).Write());

    SendZoneWeather(itr->second, player);

    for (ZoneDynamicInfo::LightOverride const& lightOverride : itr->second.LightOverrides)
    {
        WorldPackets::Misc::OverrideLight overrideLight;
        overrideLight.AreaLightID = lightOverride.AreaLightId;
        overrideLight.OverrideLightID = lightOverride.OverrideLightId;
        overrideLight.TransitionMilliseconds = lightOverride.TransitionMilliseconds;
        player->SendDirectMessage(overrideLight.Write());
    }
}

void Map::SendZoneWeather(uint32 zoneId, Player* player) const
{
    if (!player->HasAuraType(SPELL_AURA_FORCE_WEATHER))
    {
        auto itr = _zoneDynamicInfo.find(zoneId);
        if (itr == _zoneDynamicInfo.end())
            return;

        SendZoneWeather(itr->second, player);
    }
}

void Map::SendZoneWeather(ZoneDynamicInfo const& zoneDynamicInfo, Player* player) const
{
    if (WeatherState weatherId = zoneDynamicInfo.WeatherId)
    {
        WorldPackets::Misc::Weather weather(weatherId, zoneDynamicInfo.Intensity);
        player->SendDirectMessage(weather.Write());
    }
    else if (zoneDynamicInfo.DefaultWeather)
    {
        zoneDynamicInfo.DefaultWeather->SendWeatherUpdateToPlayer(player);
    }
    else
        Weather::SendFineWeatherUpdateToPlayer(player);
}

void Map::SetZoneMusic(uint32 zoneId, uint32 musicId)
{
    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - _zoneDynamicInfo is a Map-wide
    // unordered_map with no lock; operator[] can rehash/insert concurrently from two shards.
    // Reachable from a fan-out worker thread via SmartScript/boss AI (me->GetMap()->SetZoneMusic
    // during CreatureAI::UpdateAI). No object identity involved (zoneId/musicId are plain
    // values), so the deferred replay just re-invokes the same call - no GUID re-resolution
    // needed.
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([zoneId, musicId](Map* map) { map->SetZoneMusic(zoneId, musicId); });
        return;
    }

    _zoneDynamicInfo[zoneId].MusicId = musicId;

    Map::PlayerList const& players = GetPlayers();
    if (!players.empty())
    {
        WorldPackets::Misc::PlayMusic playMusic(musicId);
        playMusic.Write();

        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            if (Player* player = itr->GetSource())
                if (player->GetZoneId() == zoneId && !player->HasAuraType(SPELL_AURA_FORCE_WEATHER))
                    player->SendDirectMessage(playMusic.GetRawPacket());
    }
}

Weather* Map::GetOrGenerateZoneDefaultWeather(uint32 zoneId)
{
    WeatherData const* weatherData = WeatherMgr::GetWeatherData(zoneId);
    if (!weatherData)
        return nullptr;

    ZoneDynamicInfo& info = _zoneDynamicInfo[zoneId];
    if (!info.DefaultWeather)
    {
        info.DefaultWeather = std::make_unique<Weather>(zoneId, weatherData);
        info.DefaultWeather->ReGenerate();
        info.DefaultWeather->UpdateWeather();
    }

    return info.DefaultWeather.get();
}

WeatherState Map::GetZoneWeather(uint32 zoneId) const
{
    ZoneDynamicInfo const* zoneDynamicInfo = Trinity::Containers::MapGetValuePtr(_zoneDynamicInfo, zoneId);
    if (zoneDynamicInfo)
    {
        if (WeatherState weatherId = zoneDynamicInfo->WeatherId)
            return weatherId;

        if (zoneDynamicInfo->DefaultWeather)
            return zoneDynamicInfo->DefaultWeather->GetWeatherState();
    }

    return WEATHER_STATE_FINE;
}

void Map::SetZoneWeather(uint32 zoneId, WeatherState weatherId, float intensity)
{
    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - see SetZoneMusic's own comment; same
    // _zoneDynamicInfo race, same no-object-identity defer shape.
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([zoneId, weatherId, intensity](Map* map) { map->SetZoneWeather(zoneId, weatherId, intensity); });
        return;
    }

    ZoneDynamicInfo& info = _zoneDynamicInfo[zoneId];
    info.WeatherId = weatherId;
    info.Intensity = intensity;

    Map::PlayerList const& players = GetPlayers();
    if (!players.empty())
    {
        WorldPackets::Misc::Weather weather(weatherId, intensity);
        weather.Write();

        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            if (Player* player = itr->GetSource())
                if (player->GetZoneId() == zoneId)
                    player->SendDirectMessage(weather.GetRawPacket());
    }
}

void Map::SetZoneOverrideLight(uint32 zoneId, uint32 areaLightId, uint32 overrideLightId, Milliseconds transitionTime)
{
    // Phase 3 redesign, Stage 3 (ARGUSCORE_FIXES.md) - see SetZoneMusic's own comment; same
    // _zoneDynamicInfo race, same no-object-identity defer shape.
    if (CurrentFanOutShardForThisMap())
    {
        AddFarSpellCallback([zoneId, areaLightId, overrideLightId, transitionTime](Map* map) { map->SetZoneOverrideLight(zoneId, areaLightId, overrideLightId, transitionTime); });
        return;
    }

    ZoneDynamicInfo& info = _zoneDynamicInfo[zoneId];
    // client can support only one override for each light (zone independent)
    info.LightOverrides.erase(std::remove_if(info.LightOverrides.begin(), info.LightOverrides.end(), [areaLightId](ZoneDynamicInfo::LightOverride const& lightOverride)
    {
        return lightOverride.AreaLightId == areaLightId;
    }), info.LightOverrides.end());

    // set new override (if any)
    if (overrideLightId)
    {
        ZoneDynamicInfo::LightOverride& lightOverride = info.LightOverrides.emplace_back();
        lightOverride.AreaLightId = areaLightId;
        lightOverride.OverrideLightId = overrideLightId;
        lightOverride.TransitionMilliseconds = static_cast<uint32>(transitionTime.count());
    }

    Map::PlayerList const& players = GetPlayers();
    if (!players.empty())
    {
        WorldPackets::Misc::OverrideLight overrideLight;
        overrideLight.AreaLightID = areaLightId;
        overrideLight.OverrideLightID = overrideLightId;
        overrideLight.TransitionMilliseconds = static_cast<uint32>(transitionTime.count());
        overrideLight.Write();

        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            if (Player* player = itr->GetSource())
                if (player->GetZoneId() == zoneId)
                    player->SendDirectMessage(overrideLight.GetRawPacket());
    }
}

void Map::UpdateAreaDependentAuras()
{
    Map::PlayerList const& players = GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        if (Player* player = itr->GetSource())
        {
            if (player->IsInWorld())
            {
                player->UpdateAreaDependentAuras(player->GetAreaId());
                player->UpdateZoneDependentAuras(player->GetZoneId());
            }
        }
    }
}

std::string Map::GetDebugInfo() const
{
    std::stringstream sstr;
    sstr << std::boolalpha
        << "Id: " << GetId() << " InstanceId: " << GetInstanceId() << " Difficulty: " << std::to_string(GetDifficultyID())
        << " HasPlayers: " << HavePlayers();
    return sstr.str();
}

std::string InstanceMap::GetDebugInfo() const
{
    std::stringstream sstr;
    sstr << Map::GetDebugInfo() << "\n"
        << std::boolalpha
        << "ScriptId: " << GetScriptId() << " ScriptName: " << GetScriptName();
    return sstr.str();
}

template struct TC_GAME_API TypeListContainer<MapStoredObjectsUnorderedMap, Creature, GameObject, DynamicObject, Pet, Corpse, AreaTrigger, SceneObject, Conversation>;
