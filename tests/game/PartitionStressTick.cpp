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
#include "CellImpl.h"
#include "GridDefines.h"
#include "MapPartitioning.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "MapManager.h"
#include "StringFormat.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

// Randomized, seeded, multi-tick stress test of the REAL Map::Update fan-out (Map Partitioning).
//
// A few hundred TestWorldObjects are spread over every shard of a partitioned map: "camps" of one
// or two active anchors plus inactive members, placed deep inside a shard, near a shard edge (also
// on 4-way corners), straddling a shard edge and a few hundred yards from one. Every tick
// each update hook runs a plan made of the Map operations production code performs from
// Creature/GameObject::Update, and between ticks the main thread adds, destroys, relocates and
// teleports objects. After every tick the whole map is compared against an independent model,
// including an independent prediction of the round 10 fan-out plan (components of anchors whose
// footprints come within 2 grids of each other; every component is run by exactly one slot task).
//
// HOW DETERMINISM IS KEPT
//  - The plan of every object for the coming tick is drawn on the main thread, before the tick,
//    from one seeded std::mt19937. Hooks never draw random numbers; they execute their plan and
//    write results into their own ObjState (read by the main thread after the tick).
//  - Catch2 macros are only used on the main thread. Hooks report into Violations.
//  - Pass/fail never depends on scheduling: where production behaviour legitimately depends on the
//    order objects are visited in (an anchor that deactivates itself may or may not have had its
//    own cell area visited already) the model accepts "0 or 1 updates" instead of guessing, and
//    asserts exactly-once everywhere else.
//  - A seed fixes the plan stream, not the heap: m_activeNonPlayers is ordered by address, so the
//    visit order (and with it the outcome of the "0 or 1" cases) may differ between two runs.
//
// ARGUS_TEST_STRESS (float, default 1) scales the tick counts; ARGUS_TEST_SEED (uint32) replaces
// the built-in seed list of the [.stress] cases with one seed.

namespace
{
    // ---------------------------------------------------------------------------------------------
    // scaling, watchdog, rendezvous

    double StressScale()
    {
        if (char const* env = std::getenv("ARGUS_TEST_STRESS"))
        {
            double scale = std::atof(env);
            if (scale > 0.0)
                return scale;
        }

        return 1.0;
    }

    uint32 ScaledTicks(uint32 base)
    {
        return std::max<uint32>(3, uint32(double(base) * StressScale()));
    }

    std::vector<uint32> StressSeeds()
    {
        if (char const* env = std::getenv("ARGUS_TEST_SEED"))
            return { uint32(std::strtoul(env, nullptr, 10)) };

        return { 1u, 42u, 1337u, 20260101u };
    }

    // Fails the whole process (message + abort) if the guarded scope does not finish in time: a
    // deadlock inside Map::Update cannot be unwound, so this is the only way not to hang forever.
    class Watchdog
    {
    public:
        Watchdog(char const* what, uint32 seconds) : _what(what), _thread([this, seconds]
        {
            std::unique_lock<std::mutex> lock(_lock);
            if (!_condition.wait_for(lock, std::chrono::seconds(seconds), [this] { return _done; }))
            {
                std::fprintf(stderr, "PartitionStressTick watchdog: '%s' did not finish within %u seconds - aborting\n", _what, seconds);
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
                _done = true;
            }
            _condition.notify_all();
            _thread.join();
        }

    private:
        char const* _what;
        std::mutex _lock;
        std::condition_variable _condition;
        bool _done = false;
        std::thread _thread;
    };

    uint32 WatchdogSeconds()
    {
        return uint32(300.0 * std::max(1.0, StressScale()));
    }

    // Proves that slot tasks of one tick really overlap, without ever blocking a tick: the first
    // pinned anchor of a tick to arrive waits (bounded) for a second one to arrive; if it does,
    // two slot tasks were inside Map::Update at the same time. Two pinned anchors that the plan
    // packed onto one slot just make the wait expire, which is not a failure by itself.
    struct OverlapProbe
    {
        void Reset()
        {
            Arrived = 0;
            Overlapped = false;
        }

        void ArriveAndWait()
        {
            if (++Arrived >= 2)
            {
                Overlapped = true;
                return;
            }

            auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(200);
            while (Arrived.load() < 2 && std::chrono::steady_clock::now() < deadline)
                std::this_thread::yield();
        }

        std::atomic<uint32> Arrived{ 0 };
        std::atomic<bool> Overlapped{ false };
    };

    // Thread-safe error sink for hooks (Catch2 assertions must stay on the main thread).
    class Violations
    {
    public:
        void Report(std::string message)
        {
            ++_count;
            std::lock_guard<std::mutex> lock(_lock);
            if (_messages.size() < 8)
                _messages.push_back(std::move(message));
        }

        uint32 Count() const { return _count.load(); }

        std::vector<std::string> TakeMessages()
        {
            std::lock_guard<std::mutex> lock(_lock);
            std::vector<std::string> messages = std::move(_messages);
            _messages.clear();
            return messages;
        }

    private:
        std::atomic<uint32> _count{ 0 };
        std::mutex _lock;
        std::vector<std::string> _messages;
    };

    // ---------------------------------------------------------------------------------------------
    // operations

    enum StressOp : uint32
    {
        // from update hooks (slot tasks on a fan-out tick, the Map::Update thread otherwise)
        OP_FAR_CALLBACK         = 0x0001,   // Map::AddFarSpellCallback, 1-3 per object, one of them chains a follow-up
        OP_REMOVE_SELF          = 0x0002,   // Map::AddObjectToRemoveList(self)
        OP_SPAWN                = 0x0004,   // fixture.CreateObject + Map::AddToMap: own cell, nearby, other shard
        OP_SPAWN_ACTIVE         = 0x0008,   // spawned objects may be active (AddToActive / grid load paths)
        OP_TOGGLE_ACTIVE        = 0x0010,   // WorldObject::setActive(!active): Map::AddToActive / RemoveFromActive
        OP_LOOKUP               = 0x0020,   // Map::GetGameObject by guid: same shard, other shards, dead guids
        OP_QUERY                = 0x0040,   // IsUnsafeForCurrentThreadToTouch / ShardOf on self and on others
        OP_RELOCATE_SAME_CELL   = 0x0080,   // Map::GameObjectRelocation(self) staying in the cell (synchronous)
        OP_RELOCATE_CROSS_CELL  = 0x0100,   // Map::GameObjectRelocation(self) to another cell (move list)
        OP_UPDATE_OBJECT        = 0x0200,   // an update field write (GameObject::SetLevel): Map::AddUpdateObject
        OP_GRID_SEARCH          = 0x0800,   // Cell::VisitGridObjects around self, radius <= 120 yards
        OP_GUID_GENERATE        = 0x1000,   // Map::GenerateLowGuid<HighGuid::GameObject>
        OP_WORLD_STATE          = 0x2000,   // Map::SetWorldStateValue on two ids shared by every shard
        OP_TERRAIN_QUERY        = 0x4000,   // Map::GetAreaId at the object's own position
        // between ticks, main thread
        OP_MAIN_CHURN           = 0x0400,   // add / destroy / remove-list / relocate / teleport / toggle / callback

        OP_ALL_HOOK = OP_FAR_CALLBACK | OP_REMOVE_SELF | OP_SPAWN | OP_SPAWN_ACTIVE | OP_TOGGLE_ACTIVE | OP_LOOKUP | OP_QUERY
            | OP_RELOCATE_SAME_CELL | OP_RELOCATE_CROSS_CELL | OP_UPDATE_OBJECT | OP_GRID_SEARCH | OP_GUID_GENERATE | OP_WORLD_STATE
            | OP_TERRAIN_QUERY,
        OP_ALL = OP_ALL_HOOK | OP_MAIN_CHURN
    };

    struct ObjState;

    struct LookupPlan
    {
        ObjectGuid Guid;
        ObjState* Target = nullptr;             // null for a guid that is not in the map any more
        TestWorldObject* Expected = nullptr;    // what Map::GetGameObject must return
        bool Strict = true;                     // false: target removes itself this tick, nullptr is fine too
    };

    struct SpawnPlan
    {
        float X = 0.0f;
        float Y = 0.0f;
        bool Active = false;
        bool SameCellAsParent = false;
        bool GridLoaded = false;                // the destination grid was loaded when the plan was made
        uint32 Shard = 0;                       // shard owning (X, Y)
    };

    struct SpawnResult
    {
        ObjState* State = nullptr;
        SpawnPlan Plan;
        bool AddResult = false;
        bool InWorldAfterAdd = false;
    };

    // Everything the test knows about one object. Plan and snapshot fields are written by the main
    // thread between ticks and only read by the hook; result fields are written by the thread that
    // updates the object and read by the main thread after Map::Update returned.
    struct ObjState
    {
        ObjectGuid Guid;
        TestWorldObject* Object = nullptr;
        uint32 Id = 0;
        float HomeX = 0.0f;
        float HomeY = 0.0f;
        bool Pinned = false;                    // overlap probe anchor at a shard centre: never planned, never churned
        bool PendingMainRemoval = false;        // main thread called AddObjectToRemoveList before this tick

        // snapshot taken right before the tick
        bool SnapInWorld = false;
        bool SnapActive = false;
        bool SnapGridLoaded = false;
        float SnapX = 0.0f;
        float SnapY = 0.0f;
        uint32 SnapCell = 0;
        uint32 SnapShard = 0;                   // layout partition of the position
        uint32 SnapBookShard = 0;               // Map::ShardOf (bookkeeping; only the barrier changes it)
        uint32 SnapGrid = 0;                    // grid of the position = of the registered cell (x * 64 + y)
        bool BornThisTick = false;
        Optional<uint32> Component;             // predicted fan-out component visiting this object's cell

        // plan
        uint32 Ops = 0;
        uint32 FarCallbacks = 0;
        float MoveX = 0.0f;
        float MoveY = 0.0f;
        float SearchRadius = 0.0f;
        int32 WorldStateId = 0;
        int32 WorldStateValue = 0;
        std::vector<LookupPlan> Lookups;
        std::vector<SpawnPlan> Spawns;

        // results
        std::atomic<uint32> Updates{ 0 };
        std::atomic<uint32> InHook{ 0 };
        std::thread::id Thread;
        Optional<uint32> RanShard;
        bool SelfUnsafe = false;
        bool RemovedSelf = false;
        bool SearchFoundSelf = false;
        uint32 SearchCount = 0;
        uint32 AreaId = 0;
        std::vector<ObjectGuid::LowType> GeneratedGuids;
        std::vector<bool> UnsafeAnswers;        // one per Lookups entry with a Target
        std::vector<SpawnResult> Spawned;

        // far-spell callback bookkeeping (FarEnqueued: updating thread; FarRan: drain thread)
        uint32 FarEnqueued = 0;
        uint32 FarRan = 0;
    };

    struct StressConfig
    {
        std::string_view Layout = "3x3";
        uint32 Seed = 1;
        uint32 Ticks = 20;
        uint32 Ops = OP_ALL;
        uint32 InteriorCampsPerShard = 2;       // camps at least 750 yards inside the shard
        uint32 MembersPerCamp = 6;
        uint32 MaxPopulation = 420;
        bool ToggleKillSwitch = false;          // flip Map.Partitioning's per-map kill-switch every third tick
        bool UseRendezvous = true;              // one pinned anchor per shard centre probes for overlapping slot tasks
        bool AllowCrossShardMoves = true;
        uint32 MinPopulationForFanout = 0;      // anything above 0 keeps the (player-less) map from ever fanning out
        float VisibilityRange = 100.0f;         // Visibility.Distance.Continents: activation radius of every anchor
    };

    struct StressStats
    {
        uint32 Ticks = 0;
        uint32 FanOutTicks = 0;
        uint64 Updates = 0;
        uint64 WorkerUpdates = 0;
        uint64 MainUpdates = 0;
        uint64 FarCallbacksRun = 0;
        uint64 RemovedByHook = 0;
        uint64 SpawnedImmediate = 0;
        uint64 SpawnedDeferred = 0;
        uint64 Toggles = 0;
        uint64 Lookups = 0;
        uint64 Queries = 0;
        uint64 UnsafeTrue = 0;
        uint64 SameCellMoves = 0;
        uint64 CrossCellMoves = 0;
        uint64 UpdateObjectCalls = 0;
        uint64 GridSearches = 0;
        uint64 GuidsGenerated = 0;
        uint64 WorldStateWrites = 0;
        uint64 TerrainQueries = 0;
        uint64 MainChurnOps = 0;
        uint64 Components = 0;                  // predicted components, summed over the fan-out ticks
        uint64 MultiSlotTicks = 0;              // fan-out ticks that used two slots or more
        uint64 OverlapTicks = 0;                // fan-out ticks in which two slot tasks provably overlapped
        uint64 CrossLineUpdates = 0;            // slot updates of objects in another layout partition than an anchor of their component
        uint64 AmbiguousUpdates = 0;            // objects for which the model had to accept "0 or 1"
        uint32 PeakPopulation = 0;
    };

    struct Rect
    {
        float LowX, HighX, LowY, HighY;
    };

    // Grid as Map::Visit / Map::BuildFanOutPlan count them (from the cell coordinate), x * 64 + y.
    uint32 GridIdOf(float x, float y)
    {
        GridCoord coord = PartitionTestMap::GridAt(x, y);
        return coord.x_coord * MAX_NUMBER_OF_GRIDS + coord.y_coord;
    }

    // Mirrors of the private constants of Map.cpp the plan is built with (see Map::BuildFanOutPlan).
    constexpr uint32 FanOutReachCells = MAX_NUMBER_OF_CELLS + 1;
    // FANOUT_GAP_GRIDS = 3, widened asymmetrically ([lo - 1, hi + 2]): two owned rects share a
    // component iff the widened rects overlap, i.e. iff fewer than 3 unowned grids lie between them.
    constexpr uint32 FanOutGapGrids = 3;

    uint32 CellIdOf(float x, float y)
    {
        CellCoord coord = Trinity::ComputeCellCoord(x, y);
        return coord.y_coord * TOTAL_NUMBER_OF_CELLS_PER_MAP + coord.x_coord;
    }

    // Grid visitor that only walks the GameObject cell lists: counts the entries and looks for one
    // pointer. It never dereferences a visited object, so it exercises the grid containers alone.
    struct GameObjectListWalker
    {
        explicit GameObjectListWalker(GameObject const* lookFor) : LookFor(lookFor) { }

        void Visit(GameObjectMapType& objects)
        {
            for (auto itr = objects.begin(); itr != objects.end(); ++itr)
            {
                ++Count;
                if (itr->GetSource() == LookFor)
                    Found = true;
            }
        }

        template <class T>
        void Visit(GridRefManager<T>& /*objects*/) { }

        GameObject const* LookFor;
        uint32 Count = 0;
        bool Found = false;
    };

    constexpr int32 StressWorldStateBase = 990000;
    constexpr uint32 StressWorldStateCount = 2;

    // ---------------------------------------------------------------------------------------------
    // the driver + model

    class StressRun
    {
    public:
        StressRun(PartitionTestMap& fixture, StressConfig const& config)
            : _fixture(fixture), _map(fixture.GetMap()), _config(config), _rng(config.Seed), _mainThread(std::this_thread::get_id()),
            _shardCount(fixture.GetShardCount())
        {
        }

        ~StressRun()
        {
            sMapPartitionMgr->SetForceDisabled(_fixture.GetMapId(), false);
        }

        void Populate();
        // Churn + plan + Map::Update + Map::DelayedUpdate + full verification. Returns every
        // broken invariant of this tick (empty = green).
        std::vector<std::string> Tick();

        StressStats const& GetStats() const { return _stats; }
        size_t GetPopulation() const { return _objects.size(); }

    private:
        bool Has(uint32 op) const { return (_config.Ops & op) != 0; }
        uint32 Next(uint32 n) { return n ? uint32(_rng() % n) : 0; }
        bool Chance(uint32 percent) { return Next(100) < percent; }
        float Range(float low, float high) { return low + float(_rng() >> 8) * (1.0f / 16777216.0f) * (high - low); }

        void Fail(std::string message)
        {
            if (_failures.size() < 25)
                _failures.push_back(std::move(message));
            ++_failureCount;
        }

        Rect ShardRect(uint32 shard) const;
        bool HasInnerEdge(Rect const& rect, uint32 side) const;
        void ClampToWorld(float& x, float& y) const;
        ObjState* AddModelObject(float x, float y, bool active, bool pinned = false);
        void AddCamp(float x, float y, uint32 anchors, uint32 members);
        TestWorldObject::UpdateHook MakeHook(ObjState* state);
        void OnUpdate(ObjState& st, TestWorldObject& self);
        void MainThreadChurn();
        void PlanTick();
        void Verify();

        PartitionTestMap& _fixture;
        Map& _map;
        StressConfig _config;
        std::mt19937 _rng;
        std::thread::id _mainThread;
        uint32 _shardCount;

        std::vector<std::unique_ptr<ObjState>> _objects;
        std::vector<ObjectGuid> _deadGuids;
        std::vector<std::pair<float, float>> _campCenters;
        uint32 _nextId = 0;
        uint32 _tick = 0;
        bool _fanOutTick = true;
        bool _killSwitch = false;
        bool _resyncThisTick = false;           // the switch is released for this tick: MP-052 resync at the top of Map::Update
        bool _previousKillSwitch = false;       // switch state of the previous tick

        // Every grid an in-world object was ever seen in. Grids are created only by AddToMap, by an
        // active object's relocation or by a deferred insert replayed at the barrier, and (with
        // grid unloading off, as in this harness) never go away, so this is exactly the set of
        // existing NGrids. Map::getNGrid itself is private.
        std::unordered_set<uint32> _knownGrids;
        std::unordered_set<uint32> _stableCover;
        std::unordered_set<uint32> _maxCover;
        uint32 _expectedAnchors = 0;
        // predicted plan of this tick
        uint32 _components = 0;
        std::unordered_map<uint32, uint32> _cellComponent;  // visited cell -> component
        std::unordered_map<uint32, uint32> _gridComponent;  // owned grid (x * 64 + y) -> component
        std::vector<uint32> _componentShard;                // layout partition of the component's first anchor
        uint32 _epochBefore = 0;

        Violations _violations;
        OverlapProbe _rendezvous;
        std::atomic<uint64> _farEnqueued{ 0 };
        uint64 _farRan = 0;
        uint64 _farOrderErrors = 0;
        uint64 _farContextErrors = 0;
        uint32 _referenceAreaId = 0;
        std::set<ObjectGuid::LowType> _generatedGuids;
        int32 _worldStateValues[StressWorldStateCount] = { };

        std::vector<std::string> _failures;
        uint32 _failureCount = 0;
        StressStats _stats;
    };

    Rect StressRun::ShardRect(uint32 shard) const
    {
        MapPartitionLayout const* layout = MapPartitioningTestAccess::GetCachedLayout(_map);
        PartitionGridRange const& range = layout->GetRange(shard);
        Rect rect;
        rect.LowX = (float(range.MinGridX) - float(CENTER_GRID_ID)) * SIZE_OF_GRIDS;
        rect.HighX = (float(range.MaxGridX + 1) - float(CENTER_GRID_ID)) * SIZE_OF_GRIDS;
        rect.LowY = (float(range.MinGridY) - float(CENTER_GRID_ID)) * SIZE_OF_GRIDS;
        rect.HighY = (float(range.MaxGridY + 1) - float(CENTER_GRID_ID)) * SIZE_OF_GRIDS;
        return rect;
    }

    // side: 0 = low x, 1 = high x, 2 = low y, 3 = high y. True if another shard lies beyond it.
    bool StressRun::HasInnerEdge(Rect const& rect, uint32 side) const
    {
        float const worldEdge = float(MAP_HALFSIZE) - 1.0f;
        switch (side)
        {
            case 0: return rect.LowX > -worldEdge;
            case 1: return rect.HighX < worldEdge;
            case 2: return rect.LowY > -worldEdge;
            default: return rect.HighY < worldEdge;
        }
    }

    void StressRun::ClampToWorld(float& x, float& y) const
    {
        float const limit = float(MAP_HALFSIZE) - 300.0f;
        x = std::clamp(x, -limit, limit);
        y = std::clamp(y, -limit, limit);
    }

    TestWorldObject::UpdateHook StressRun::MakeHook(ObjState* state)
    {
        return [this, state](TestWorldObject& self, uint32 /*diff*/) { OnUpdate(*state, self); };
    }

    ObjState* StressRun::AddModelObject(float x, float y, bool active, bool pinned /*= false*/)
    {
        ClampToWorld(x, y);
        std::unique_ptr<ObjState> state = std::make_unique<ObjState>();
        TestWorldObject* object = _fixture.CreateObject(x, y, active);
        state->Guid = object->GetGUID();
        state->Object = object;
        state->Id = _nextId++;
        state->HomeX = x;
        state->HomeY = y;
        state->Pinned = pinned;
        object->SetUpdateHook(MakeHook(state.get()));
        // AddToMap only creates the NGrid of an inactive object; Map::Update visits cells with
        // NoCreate, so the grid must be loaded for the object to be updated at all (the model's
        // exactly-once rule assumes loaded grids for the initial population)
        _map.LoadGrid(x, y);
        if (!_fixture.AddToMap(object) || !object->IsInWorld())
            Fail(Trinity::StringFormat("main-thread AddToMap of {} did not put it in the world", state->Guid.ToString()));

        _objects.push_back(std::move(state));
        return _objects.back().get();
    }

    void StressRun::AddCamp(float x, float y, uint32 anchors, uint32 members)
    {
        ClampToWorld(x, y);
        _campCenters.emplace_back(x, y);
        for (uint32 i = 0; i < anchors; ++i)
            AddModelObject(x + Range(-60.0f, 60.0f), y + Range(-60.0f, 60.0f), true);
        for (uint32 i = 0; i < members; ++i)
            AddModelObject(x + Range(-150.0f, 150.0f), y + Range(-150.0f, 150.0f), false);
    }

    void StressRun::Populate()
    {
        // no terrain data in the harness: every position resolves to the same area
        Position reference = _fixture.ShardCenter(0);
        _referenceAreaId = _map.GetAreaId(PhaseShift(), reference.GetPositionX(), reference.GetPositionY(), 0.0f);

        for (uint32 shard = 0; shard < _shardCount; ++shard)
        {
            Rect rect = ShardRect(shard);

            if (_config.UseRendezvous)
            {
                Position center = _fixture.ShardCenter(shard);
                AddModelObject(center.GetPositionX(), center.GetPositionY(), true, true);
            }

            // deep inside the shard
            for (uint32 i = 0; i < _config.InteriorCampsPerShard; ++i)
                AddCamp(Range(rect.LowX + 750.0f, rect.HighX - 750.0f), Range(rect.LowY + 750.0f, rect.HighY - 750.0f), 1 + Next(2), _config.MembersPerCamp);

            // near an edge shared with another shard (25%: near a corner shared with three
            // others), a few hundred yards from such an edge, and right on it (members on both sides)
            std::vector<uint32> innerSides;
            for (uint32 side = 0; side < 4; ++side)
                if (HasInnerEdge(rect, side))
                    innerSides.push_back(side);

            for (uint32 kind = 0; kind < 3 && !innerSides.empty(); ++kind)
            {
                float x = Range(rect.LowX + 750.0f, rect.HighX - 750.0f);
                float y = Range(rect.LowY + 750.0f, rect.HighY - 750.0f);
                auto snapToSide = [&](uint32 side, float distance)
                {
                    switch (side)
                    {
                        case 0: x = rect.LowX + distance; break;
                        case 1: x = rect.HighX - distance; break;
                        case 2: y = rect.LowY + distance; break;
                        default: y = rect.HighY - distance; break;
                    }
                };

                uint32 side = innerSides[Next(uint32(innerSides.size()))];
                if (kind == 0)
                {
                    snapToSide(side, Range(15.0f, 500.0f));
                    if (Chance(25))
                        for (uint32 other : innerSides)
                            if ((other / 2) != (side / 2))
                            {
                                snapToSide(other, Range(15.0f, 500.0f));
                                break;
                            }
                }
                else if (kind == 1)
                    snapToSide(side, Range(536.0f, 640.0f));
                else
                    snapToSide(side, Range(-30.0f, 30.0f));

                AddCamp(x, y, 1 + Next(2), _config.MembersPerCamp);
            }

            // inactive and far from everything: must never be updated
            AddModelObject(Range(rect.LowX + 750.0f, rect.HighX - 750.0f), Range(rect.LowY + 750.0f, rect.HighY - 750.0f), false);
        }
    }

    // Runs on whichever thread updates the object. No Catch2 macros, no random numbers.
    void StressRun::OnUpdate(ObjState& st, TestWorldObject& self)
    {
        if (++st.InHook > 1)
            _violations.Report(Trinity::StringFormat("{} is inside Update() on two threads at once", st.Guid.ToString()));
        ++st.Updates;

        Optional<uint32> currentShard = _map.CurrentFanOutShardForThisMap();
        st.Thread = std::this_thread::get_id();
        st.RanShard = currentShard;

        // a slot task may run on the Map::Update thread (it helps in PartitionWorkerPool::Wait),
        // but an update without a fan-out context always runs there
        if (!currentShard && st.Thread != _mainThread)
            _violations.Report(Trinity::StringFormat("{}: updated without a fan-out context off the Map::Update thread", st.Guid.ToString()));
        if (Map::IsAnyFanOutInProgressOnThisThread() != currentShard.has_value())
            _violations.Report(Trinity::StringFormat("{}: IsAnyFanOutInProgressOnThisThread disagrees with CurrentFanOutShardForThisMap", st.Guid.ToString()));
        if (currentShard && *currentShard >= _shardCount)
            _violations.Report(Trinity::StringFormat("{}: fan-out slot {} out of range", st.Guid.ToString(), *currentShard));

        if (st.Pinned && currentShard)
            _rendezvous.ArriveAndWait();

        if (st.Ops & OP_QUERY)
        {
            st.SelfUnsafe = _map.IsUnsafeForCurrentThreadToTouch(&self);
            if (uint32 shard = _map.ShardOf(&self); shard != st.SnapBookShard)
                _violations.Report(Trinity::StringFormat("{}: ShardOf(self) is {} inside its own Update, expected {}", st.Guid.ToString(), shard,
                    st.SnapBookShard));

            for (LookupPlan const& lookup : st.Lookups)
            {
                if (!lookup.Target)
                    continue;

                st.UnsafeAnswers.push_back(_map.IsUnsafeForCurrentThreadToTouch(lookup.Expected));
                // A target that already removed itself this tick has no shard index entry any more,
                // and ShardOf falls back to its position's partition. That differs from the
                // bookkeeping shard only after a crossing made while the kill-switch was engaged
                // (no transfer is queued then; MP-052 resyncs on release).
                uint32 const shard = _map.ShardOf(lookup.Expected);
                bool const removedTarget = (lookup.Target->Ops & OP_REMOVE_SELF) != 0;
                if (shard != lookup.Target->SnapBookShard && !(removedTarget && shard == lookup.Target->SnapShard))
                    _violations.Report(Trinity::StringFormat("{}: ShardOf({}) is {}, expected {}", st.Guid.ToString(), lookup.Guid.ToString(), shard,
                        lookup.Target->SnapBookShard));
            }
        }

        if (st.Ops & OP_LOOKUP)
        {
            for (LookupPlan const& lookup : st.Lookups)
            {
                GameObject* found = _map.GetGameObject(lookup.Guid);
                bool const ok = lookup.Strict ? found == lookup.Expected : (!found || found == lookup.Expected);
                if (!ok)
                    _violations.Report(Trinity::StringFormat("{}: Map::GetGameObject({}) returned {} (expected {}{})",
                        st.Guid.ToString(), lookup.Guid.ToString(),
                        found ? "an object" : "nullptr", lookup.Expected ? "the object" : "nullptr", lookup.Strict ? "" : " or nullptr"));
            }
        }

        if (st.Ops & OP_FAR_CALLBACK)
        {
            for (uint32 i = 0; i < st.FarCallbacks; ++i)
            {
                uint32 const sequence = st.FarEnqueued++;
                bool const chain = i == 0;
                ++_farEnqueued;
                if (chain)
                    ++_farEnqueued;

                ObjState* state = &st;
                _map.AddFarSpellCallback([this, state, sequence, chain](Map* map)
                {
                    // always the Map::DelayedUpdate thread: plain members are fine here
                    ++_farRan;
                    if (std::this_thread::get_id() != _mainThread || map != &_map || Map::IsAnyFanOutInProgressOnThisThread())
                        ++_farContextErrors;
                    if (state->FarRan != sequence)
                        ++_farOrderErrors;
                    state->FarRan = sequence + 1;

                    // a callback enqueued while draining runs in the same drain
                    if (chain)
                        map->AddFarSpellCallback([this](Map* /*map*/) { ++_farRan; });
                });
            }
        }

        if (st.Ops & OP_GRID_SEARCH)
        {
            GameObjectListWalker walker(&self);
            Cell::VisitGridObjects(&self, walker, st.SearchRadius);
            st.SearchCount = walker.Count;
            st.SearchFoundSelf = walker.Found;
        }

        if (st.Ops & OP_TERRAIN_QUERY)
            st.AreaId = _map.GetAreaId(self.GetPhaseShift(), self.GetPositionX(), self.GetPositionY(), self.GetPositionZ());

        if (st.Ops & OP_GUID_GENERATE)
            for (uint32 i = 0; i < 3; ++i)
                st.GeneratedGuids.push_back(_map.GenerateLowGuid<HighGuid::GameObject>());

        if (st.Ops & OP_WORLD_STATE)
            _map.SetWorldStateValue(st.WorldStateId, st.WorldStateValue, false);

        if (st.Ops & OP_UPDATE_OBJECT)
            self.SetLevel(self.GetUInt32Value(GAMEOBJECT_LEVEL) + 1);

        if (st.Ops & OP_TOGGLE_ACTIVE)
            self.setActive(!self.isActiveObject());

        for (SpawnPlan const& plan : st.Spawns)
        {
            TestWorldObject* child = _fixture.CreateObject(plan.X, plan.Y, plan.Active);
            ObjState* childState = new ObjState();
            childState->Guid = child->GetGUID();
            childState->Object = child;
            childState->HomeX = plan.X;
            childState->HomeY = plan.Y;
            childState->SnapShard = plan.Shard;
            childState->BornThisTick = true;
            child->SetUpdateHook(MakeHook(childState));

            SpawnResult result;
            result.State = childState;
            result.Plan = plan;
            result.AddResult = _fixture.AddToMap(child);
            result.InWorldAfterAdd = child->IsInWorld();
            st.Spawned.push_back(result);
        }

        if (st.Ops & (OP_RELOCATE_SAME_CELL | OP_RELOCATE_CROSS_CELL))
            _map.GameObjectRelocation(&self, st.MoveX, st.MoveY, 0.0f, 0.0f);

        if (st.Ops & OP_REMOVE_SELF)
        {
            _map.AddObjectToRemoveList(&self);
            st.RemovedSelf = true;
        }

        --st.InHook;
    }

    // Main thread, between two ticks. Order matters: objects are destroyed before anything is
    // queued in Map's move list this round (DestroyObject deletes immediately, and the move list
    // keeps raw pointers until the next Map::Update).
    void StressRun::MainThreadChurn()
    {
        auto pickIndex = [this]() -> Optional<size_t>
        {
            if (_objects.empty())
                return {};

            for (uint32 attempt = 0; attempt < 8; ++attempt)
            {
                size_t index = Next(uint32(_objects.size()));
                ObjState const& st = *_objects[index];
                if (!st.Pinned && !st.PendingMainRemoval && st.Object->IsInWorld())
                    return index;
            }

            return {};
        };

        // immediate delete
        if (Chance(30))
        {
            if (Optional<size_t> index = pickIndex())
            {
                ObjState& st = *_objects[*index];
                _fixture.DestroyObject(st.Object);
                if (_fixture.IsAlive(st.Guid))
                    Fail(Trinity::StringFormat("{} still alive after DestroyObject", st.Guid.ToString()));
                _deadGuids.push_back(st.Guid);
                _objects.erase(_objects.begin() + std::ptrdiff_t(*index));
                ++_stats.MainChurnOps;
            }
        }

        // production removal path from the serial phase: deleted by the next DelayedUpdate
        if (Chance(30))
        {
            if (Optional<size_t> index = pickIndex())
            {
                ObjState& st = *_objects[*index];
                _map.AddObjectToRemoveList(st.Object);
                st.PendingMainRemoval = true;
                if (st.Object->IsInWorld() || !MapPartitioningTestAccess::IsInRemoveList(_map, st.Object))
                    Fail(Trinity::StringFormat("{}: serial AddObjectToRemoveList did not take effect immediately", st.Guid.ToString()));
                ++_stats.MainChurnOps;
            }
        }

        // teleport to another camp (remove from map, move, add again)
        if (Chance(30) && !_campCenters.empty())
        {
            if (Optional<size_t> index = pickIndex())
            {
                ObjState& st = *_objects[*index];
                std::pair<float, float> camp = _campCenters[Next(uint32(_campCenters.size()))];
                float x = camp.first + Range(-80.0f, 80.0f);
                float y = camp.second + Range(-80.0f, 80.0f);
                ClampToWorld(x, y);
                if (_config.AllowCrossShardMoves || _fixture.ShardAt(x, y) == _fixture.ShardAt(st.Object->GetPositionX(), st.Object->GetPositionY()))
                {
                    _fixture.RemoveFromMap(st.Object);
                    st.Object->TeleportRaw(x, y);
                    if (!_fixture.AddToMap(st.Object) || !st.Object->IsInWorld())
                        Fail(Trinity::StringFormat("{}: re-adding after a teleport failed", st.Guid.ToString()));
                    st.HomeX = x;
                    st.HomeY = y;
                    ++_stats.MainChurnOps;
                }
            }
        }

        // serial relocations (same cell: immediate; other cell: applied by the next Map::Update)
        for (uint32 i = 0, count = Next(4); i < count; ++i)
        {
            if (Optional<size_t> index = pickIndex())
            {
                ObjState& st = *_objects[*index];
                float x = st.HomeX + Range(-150.0f, 150.0f);
                float y = st.HomeY + Range(-150.0f, 150.0f);
                ClampToWorld(x, y);
                if (!_config.AllowCrossShardMoves && _fixture.ShardAt(x, y) != _fixture.ShardAt(st.Object->GetPositionX(), st.Object->GetPositionY()))
                    continue;

                _map.GameObjectRelocation(st.Object, x, y, 0.0f, 0.0f);
                ++_stats.MainChurnOps;
            }
        }

        if (Chance(30))
        {
            if (Optional<size_t> index = pickIndex())
            {
                ObjState& st = *_objects[*index];
                st.Object->setActive(!st.Object->isActiveObject());
                if (MapPartitioningTestAccess::IsInActiveNonPlayers(_map, st.Object) != st.Object->isActiveObject())
                    Fail(Trinity::StringFormat("{}: serial setActive did not update m_activeNonPlayers immediately", st.Guid.ToString()));
                ++_stats.MainChurnOps;
            }
        }

        for (uint32 i = 0, count = Next(3); i < count && _objects.size() < _config.MaxPopulation && !_campCenters.empty(); ++i)
        {
            std::pair<float, float> camp = _campCenters[Next(uint32(_campCenters.size()))];
            AddModelObject(camp.first + Range(-150.0f, 150.0f), camp.second + Range(-150.0f, 150.0f), Chance(20));
            ++_stats.MainChurnOps;
        }

        if (Chance(50))
        {
            ++_farEnqueued;
            _map.AddFarSpellCallback([this](Map* map)
            {
                ++_farRan;
                if (std::this_thread::get_id() != _mainThread || map != &_map)
                    ++_farContextErrors;
            });
            ++_stats.MainChurnOps;
        }
    }

    void StressRun::PlanTick()
    {
        _fanOutTick = !_killSwitch && _config.MinPopulationForFanout == 0;
        // Releasing the switch makes Map::Update run ResyncPartitionBookkeeping before anything is
        // updated: every hook of this tick already sees ShardOf == the position's partition.
        _resyncThisTick = _previousKillSwitch && !_killSwitch;
        _previousKillSwitch = _killSwitch;

        for (std::unique_ptr<ObjState> const& entry : _objects)
            if (entry->Object->IsInWorld())
                _knownGrids.insert(GridIdOf(entry->Object->GetPositionX(), entry->Object->GetPositionY()));

        // pass 1: snapshot and operations
        for (std::unique_ptr<ObjState> const& entry : _objects)
        {
            ObjState& st = *entry;
            TestWorldObject* object = st.Object;

            st.Updates = 0;
            st.Thread = std::thread::id();
            st.RanShard.reset();
            st.SelfUnsafe = false;
            st.RemovedSelf = false;
            st.UnsafeAnswers.clear();
            st.SearchFoundSelf = false;
            st.SearchCount = 0;
            st.AreaId = 0;
            st.GeneratedGuids.clear();
            st.Spawned.clear();
            st.BornThisTick = false;
            st.Ops = 0;
            st.FarCallbacks = 0;
            st.Lookups.clear();
            st.Spawns.clear();
            st.Component.reset();

            st.SnapInWorld = object->IsInWorld();
            st.SnapActive = object->isActiveObject();
            st.SnapX = object->GetPositionX();
            st.SnapY = object->GetPositionY();
            st.SnapCell = CellIdOf(st.SnapX, st.SnapY);
            st.SnapShard = _fixture.ShardAt(st.SnapX, st.SnapY);
            st.SnapBookShard = st.SnapInWorld && !_resyncThisTick ? _map.ShardOf(object) : st.SnapShard;
            st.SnapGrid = GridIdOf(st.SnapX, st.SnapY);
            st.SnapGridLoaded = _map.IsGridLoaded(st.SnapX, st.SnapY);

            if (!st.SnapInWorld || st.Pinned)
                continue;

            bool const anchor = st.SnapActive;
            bool const crowded = _objects.size() >= _config.MaxPopulation;

            if (Has(OP_FAR_CALLBACK) && Chance(15))
            {
                st.Ops |= OP_FAR_CALLBACK;
                st.FarCallbacks = 1 + Next(3);
            }

            if (Has(OP_LOOKUP) && Chance(30))
                st.Ops |= OP_LOOKUP;
            if (Has(OP_QUERY) && Chance(30))
                st.Ops |= OP_QUERY;
            if (Has(OP_UPDATE_OBJECT) && Chance(10))
                st.Ops |= OP_UPDATE_OBJECT;
            if (Has(OP_GRID_SEARCH) && Chance(15))
            {
                st.Ops |= OP_GRID_SEARCH;
                st.SearchRadius = Range(5.0f, 120.0f);
            }
            if (Has(OP_TERRAIN_QUERY) && Chance(10))
                st.Ops |= OP_TERRAIN_QUERY;
            if (Has(OP_GUID_GENERATE) && Chance(10))
                st.Ops |= OP_GUID_GENERATE;
            if (Has(OP_WORLD_STATE) && Chance(8))
            {
                st.Ops |= OP_WORLD_STATE;
                st.WorldStateId = StressWorldStateBase + int32(Next(StressWorldStateCount));
                st.WorldStateValue = int32(_tick * 100000 + st.Id + 1);
            }
            if (Has(OP_TOGGLE_ACTIVE) && Chance(anchor ? 4 : 2))
                st.Ops |= OP_TOGGLE_ACTIVE;
            if (Has(OP_REMOVE_SELF) && Chance(crowded ? 12 : 4))
                st.Ops |= OP_REMOVE_SELF;

            if (Has(OP_SPAWN) && !crowded && Chance(7))
            {
                for (uint32 i = 0, count = 1 + Next(2); i < count; ++i)
                {
                    SpawnPlan plan;
                    uint32 const kind = Next(10);
                    if (kind < 5)
                    {
                        // parent's own cell
                        plan.X = st.SnapX + Range(-1.0f, 1.0f);
                        plan.Y = st.SnapY + Range(-1.0f, 1.0f);
                        if (CellIdOf(plan.X, plan.Y) != st.SnapCell)
                        {
                            plan.X = st.SnapX;
                            plan.Y = st.SnapY;
                        }
                    }
                    else if (kind < 8)
                    {
                        // nearby: other cell, sometimes another grid or (edge camps) another shard
                        plan.X = st.SnapX + Range(-130.0f, 130.0f);
                        plan.Y = st.SnapY + Range(-130.0f, 130.0f);
                    }
                    else
                    {
                        // deep inside some other shard
                        Position center = _fixture.ShardCenter((st.SnapShard + 1 + Next(_shardCount - 1)) % _shardCount);
                        plan.X = center.GetPositionX() + Range(-200.0f, 200.0f);
                        plan.Y = center.GetPositionY() + Range(-200.0f, 200.0f);
                    }

                    ClampToWorld(plan.X, plan.Y);
                    plan.Active = Has(OP_SPAWN_ACTIVE) && Chance(25);
                    plan.SameCellAsParent = CellIdOf(plan.X, plan.Y) == st.SnapCell;
                    plan.GridLoaded = _map.IsGridLoaded(plan.X, plan.Y);
                    plan.Shard = _fixture.ShardAt(plan.X, plan.Y);
                    st.Spawns.push_back(plan);
                }

                st.Ops |= OP_SPAWN;
            }

            if (Has(OP_RELOCATE_SAME_CELL | OP_RELOCATE_CROSS_CELL) && Chance(18))
            {
                float x, y;
                if (Chance(50))
                {
                    x = st.SnapX + Range(-3.0f, 3.0f);
                    y = st.SnapY + Range(-3.0f, 3.0f);
                }
                else
                {
                    x = st.HomeX + Range(-150.0f, 150.0f);
                    y = st.HomeY + Range(-150.0f, 150.0f);
                }

                ClampToWorld(x, y);
                bool const sameCell = CellIdOf(x, y) == st.SnapCell;
                // An anchor never moves inside its cell: that would shift the cell area its own
                // visit covers mid-tick (see "an anchor's position is re-read at task time").
                bool allowed = sameCell ? (Has(OP_RELOCATE_SAME_CELL) && !anchor) : Has(OP_RELOCATE_CROSS_CELL);
                if (!_config.AllowCrossShardMoves && _fixture.ShardAt(x, y) != st.SnapShard)
                    allowed = false;

                if (allowed)
                {
                    st.Ops |= sameCell ? OP_RELOCATE_SAME_CELL : OP_RELOCATE_CROSS_CELL;
                    st.MoveX = x;
                    st.MoveY = y;
                }
            }
        }

        // pass 2: lookup / query targets (needs everybody's snapshot and Ops)
        for (std::unique_ptr<ObjState> const& entry : _objects)
        {
            ObjState& st = *entry;
            if (!(st.Ops & (OP_LOOKUP | OP_QUERY)))
                continue;

            for (uint32 i = 0; i < 4; ++i)
            {
                LookupPlan lookup;
                if (i == 3 && !_deadGuids.empty())
                    lookup.Guid = _deadGuids[Next(uint32(_deadGuids.size()))];
                else
                {
                    ObjState* target = _objects[Next(uint32(_objects.size()))].get();
                    lookup.Guid = target->Guid;
                    if (target->SnapInWorld)
                    {
                        lookup.Target = target;
                        lookup.Expected = target->Object;
                        lookup.Strict = !(target->Ops & OP_REMOVE_SELF);
                    }
                }

                st.Lookups.push_back(lookup);
            }
        }

        // pass 3: which cells will be visited, and the predicted fan-out plan (Map::BuildFanOutPlan:
        // footprint = cell visit area widened by MAX_NUMBER_OF_CELLS + 1 cells, as grids, plus the
        // registered cell's grid; footprints with fewer than FANOUT_GAP_GRIDS unowned grids between
        // them share a component; one group per active non-player)
        _stableCover.clear();
        _maxCover.clear();
        _cellComponent.clear();
        _gridComponent.clear();
        _componentShard.clear();
        _components = 0;
        _expectedAnchors = 0;
        _epochBefore = MapPartitioningTestAccess::GetFanOutEpoch(_map);
        float const radius = _map.GetVisibilityRange();

        struct Footprint
        {
            ObjState* State;
            CellArea Area;
            uint32 LowX, LowY, HighX, HighY;
        };
        std::vector<Footprint> footprints;
        for (std::unique_ptr<ObjState> const& entry : _objects)
        {
            ObjState& st = *entry;
            if (!st.SnapInWorld || !st.SnapActive)
                continue;

            ++_expectedAnchors;
            Footprint footprint;
            footprint.State = &st;
            footprint.Area = Cell::CalculateCellArea(st.SnapX, st.SnapY, radius);
            CellArea const& area = footprint.Area;
            footprint.LowX = (area.low_bound.x_coord > FanOutReachCells ? area.low_bound.x_coord - FanOutReachCells : 0) / MAX_NUMBER_OF_CELLS;
            footprint.LowY = (area.low_bound.y_coord > FanOutReachCells ? area.low_bound.y_coord - FanOutReachCells : 0) / MAX_NUMBER_OF_CELLS;
            footprint.HighX = std::min<uint32>(area.high_bound.x_coord + FanOutReachCells, TOTAL_NUMBER_OF_CELLS_PER_MAP - 1) / MAX_NUMBER_OF_CELLS;
            footprint.HighY = std::min<uint32>(area.high_bound.y_coord + FanOutReachCells, TOTAL_NUMBER_OF_CELLS_PER_MAP - 1) / MAX_NUMBER_OF_CELLS;
            // plus the grid of the registered cell (Map::FanOutRegisteredCell); at plan time the
            // registered cell is the position's cell, because cell moves wait for the move lists
            GridCoord const registered = PartitionTestMap::GridAt(st.SnapX, st.SnapY);
            footprint.LowX = std::min<uint32>(footprint.LowX, registered.x_coord);
            footprint.LowY = std::min<uint32>(footprint.LowY, registered.y_coord);
            footprint.HighX = std::max<uint32>(footprint.HighX, registered.x_coord);
            footprint.HighY = std::max<uint32>(footprint.HighY, registered.y_coord);
            footprints.push_back(footprint);

            // Fan-out visits every planned anchor still in the world with its activation range, and
            // the range drops to 0 once the anchor deactivated itself. Both branches skip an anchor
            // that left the world before its turn (removed itself in an update driven by an earlier
            // anchor), the serial loop also one that left the active set.
            bool const stable = !(st.Ops & OP_TOGGLE_ACTIVE) && !(st.Ops & OP_REMOVE_SELF);
            for (uint32 x = area.low_bound.x_coord; x <= area.high_bound.x_coord; ++x)
            {
                for (uint32 y = area.low_bound.y_coord; y <= area.high_bound.y_coord; ++y)
                {
                    uint32 const cell = y * TOTAL_NUMBER_OF_CELLS_PER_MAP + x;
                    _maxCover.insert(cell);
                    if (stable)
                        _stableCover.insert(cell);
                }
            }
        }

        // The serial loop walks m_activeNonPlayers live: an object that became active during the
        // tick (setActive from a hook, an active spawn added right away) is visited too when it
        // sorts after the iterator. A fan-out tick only visits the planned anchors.
        if (!_fanOutTick)
        {
            auto addMaybeCovered = [&](float x, float y)
            {
                CellArea area = Cell::CalculateCellArea(x, y, radius);
                for (uint32 cx = area.low_bound.x_coord; cx <= area.high_bound.x_coord; ++cx)
                    for (uint32 cy = area.low_bound.y_coord; cy <= area.high_bound.y_coord; ++cy)
                        _maxCover.insert(cy * TOTAL_NUMBER_OF_CELLS_PER_MAP + cx);
            };

            for (std::unique_ptr<ObjState> const& entry : _objects)
            {
                ObjState const& st = *entry;
                if (!st.SnapInWorld)
                    continue;
                if (!st.SnapActive && (st.Ops & OP_TOGGLE_ACTIVE))
                    addMaybeCovered(st.SnapX, st.SnapY);
                for (SpawnPlan const& plan : st.Spawns)
                    if (plan.Active)
                        addMaybeCovered(plan.X, plan.Y);
            }
        }

        std::vector<uint32> parent(footprints.size());
        for (uint32 i = 0; i < parent.size(); ++i)
            parent[i] = i;
        std::function<uint32(uint32)> find = [&](uint32 i) { return parent[i] == i ? i : (parent[i] = find(parent[i])); };
        for (uint32 i = 0; i < footprints.size(); ++i)
        {
            for (uint32 j = i + 1; j < footprints.size(); ++j)
            {
                Footprint const& l = footprints[i];
                Footprint const& r = footprints[j];
                if (l.LowX <= r.HighX + FanOutGapGrids && r.LowX <= l.HighX + FanOutGapGrids
                    && l.LowY <= r.HighY + FanOutGapGrids && r.LowY <= l.HighY + FanOutGapGrids)
                {
                    uint32 const a = find(i);
                    uint32 const b = find(j);
                    if (a != b)
                        parent[std::max(a, b)] = std::min(a, b);
                }
            }
        }

        std::unordered_map<uint32, uint32> rootComponent;
        for (uint32 i = 0; i < footprints.size(); ++i)
        {
            auto [itr, inserted] = rootComponent.try_emplace(find(i), _components);
            if (inserted)
            {
                ++_components;
                _componentShard.push_back(footprints[i].State->SnapShard);
            }

            Footprint const& footprint = footprints[i];
            for (uint32 x = footprint.LowX; x <= footprint.HighX; ++x)
                for (uint32 y = footprint.LowY; y <= footprint.HighY; ++y)
                    _gridComponent[x * MAX_NUMBER_OF_GRIDS + y] = itr->second;
            for (uint32 x = footprint.Area.low_bound.x_coord; x <= footprint.Area.high_bound.x_coord; ++x)
                for (uint32 y = footprint.Area.low_bound.y_coord; y <= footprint.Area.high_bound.y_coord; ++y)
                    _cellComponent[y * TOTAL_NUMBER_OF_CELLS_PER_MAP + x] = itr->second;
        }

        for (std::unique_ptr<ObjState> const& entry : _objects)
            if (auto itr = _cellComponent.find(entry->SnapCell); itr != _cellComponent.end())
                entry->Component = itr->second;
    }

    void StressRun::Verify()
    {
        std::thread::id const noThread;
        std::map<uint32, std::thread::id> shardThreads;

        for (std::string& message : _violations.TakeMessages())
            Fail("hook: " + std::move(message));

        if (_fanOutTick && _rendezvous.Overlapped.load())
            ++_stats.OverlapTicks;

        if (Map::IsAnyFanOutInProgressOnThisThread())
            Fail("the Map::Update thread still carries a fan-out context after the tick");
        if (MapPartitioningTestAccess::IsFanOutOwnershipLive(_map))
            Fail("grid ownership is still live after Map::Update");
        if (MapPartitioningTestAccess::IsTickForceDisabled(_map) != _killSwitch)
            Fail("the kill-switch latch does not match the switch state at the top of Map::Update");

        uint32 const slotCount = std::min<uint32>(_shardCount, 254);
        Map::FanOutTickStats const& tickStats = _map.GetLastFanOutTickStats();
        uint32 const epochAfter = MapPartitioningTestAccess::GetFanOutEpoch(_map);
        if (_fanOutTick)
        {
            if (epochAfter != _epochBefore + 1)
                Fail(Trinity::StringFormat("fan-out tick expected but the ownership epoch went from {} to {}", _epochBefore, epochAfter));
            if (tickStats.Anchors != _expectedAnchors)
                Fail(Trinity::StringFormat("the plan had {} anchors, {} active objects were in the world", tickStats.Anchors, _expectedAnchors));
            if (tickStats.Components != _components)
                Fail(Trinity::StringFormat("the plan had {} components, the model predicts {}", tickStats.Components, _components));
            if (tickStats.SlotsUsed != std::min(_components, slotCount))
                Fail(Trinity::StringFormat("the plan used {} slots, expected {}", tickStats.SlotsUsed, std::min(_components, slotCount)));
            if (tickStats.ForeignCellAccesses != 0)
                Fail(Trinity::StringFormat("{} cell visits into a grid owned by another running slot", tickStats.ForeignCellAccesses));
            if (tickStats.SuppressedGridLoads != 0)
                Fail(Trinity::StringFormat("{} grid loads were suppressed on slot tasks", tickStats.SuppressedGridLoads));
            // anchors never move inside their cell and cell moves wait for the move lists
            if (tickStats.SpilledAnchors != 0)
                Fail(Trinity::StringFormat("{} anchors spilled although none could leave its owned grids", tickStats.SpilledAnchors));

            _stats.Components += _components;
            if (tickStats.SlotsUsed >= 2)
                ++_stats.MultiSlotTicks;
        }
        else if (epochAfter != _epochBefore)
            Fail(Trinity::StringFormat("serial tick expected but the ownership epoch went from {} to {}", _epochBefore, epochAfter));

        std::vector<int32> componentSlot(_components, -1);

        // per object, first pass: exactly-once, one slot (and one thread) per component
        for (std::unique_ptr<ObjState> const& entry : _objects)
        {
            ObjState& st = *entry;
            std::string const name = st.Guid.ToString();
            uint32 const updates = st.Updates.load();

            if (st.InHook.load() != 0)
                Fail(Trinity::StringFormat("{}: Update() still running after Map::Update returned", name));

            if (!st.SnapInWorld)
            {
                if (updates != 0)
                    Fail(Trinity::StringFormat("{}: updated {} times although it was not in the world", name, updates));
            }
            else if (!_maxCover.count(st.SnapCell))
            {
                if (updates != 0)
                    Fail(Trinity::StringFormat("{}: updated {} times although no active object covers its cell", name, updates));
            }
            else if (_stableCover.count(st.SnapCell) && st.SnapGridLoaded)
            {
                if (updates != 1)
                    Fail(Trinity::StringFormat("{}: updated {} times, expected exactly once (shard {}, active {})", name, updates, st.SnapShard,
                        st.SnapActive));
            }
            else
            {
                ++_stats.AmbiguousUpdates;
                if (updates > 1)
                    Fail(Trinity::StringFormat("{}: updated {} times in one tick", name, updates));
            }

            if (!updates)
            {
                if (st.RemovedSelf || !st.Spawned.empty())
                    Fail(Trinity::StringFormat("{}: hook results without an update", name));
                continue;
            }

            _stats.Updates += updates;
            if (st.RanShard)
            {
                ++_stats.WorkerUpdates;
                if (!_fanOutTick)
                    Fail(Trinity::StringFormat("{}: updated inside a fan-out context on a tick that must not fan out", name));
                if (!st.Component)
                    Fail(Trinity::StringFormat("{}: updated by slot {} although the model has no component visiting its cell", name, *st.RanShard));
                else
                {
                    int32& slot = componentSlot[*st.Component];
                    if (slot < 0)
                        slot = int32(*st.RanShard);
                    else if (slot != int32(*st.RanShard))
                        Fail(Trinity::StringFormat("{}: component {} was run by slots {} and {}", name, *st.Component, slot, *st.RanShard));
                    if (st.SnapShard != _componentShard[*st.Component])
                        ++_stats.CrossLineUpdates;
                }

                std::thread::id& slotThread = shardThreads[*st.RanShard];
                if (slotThread == noThread)
                    slotThread = st.Thread;
                else if (slotThread != st.Thread)
                    Fail(Trinity::StringFormat("slot {} was processed by two different threads in one tick", *st.RanShard));
            }
            else
            {
                ++_stats.MainUpdates;
                if (st.Thread != _mainThread)
                    Fail(Trinity::StringFormat("{}: updated without a fan-out context on a thread other than Map::Update's", name));
                if (_fanOutTick)
                    Fail(Trinity::StringFormat("{}: updated outside every slot task on a fan-out tick with nothing to spill", name));
            }
        }

        if (_fanOutTick && _components <= slotCount)
        {
            std::set<int32> seenSlots;
            for (int32 slot : componentSlot)
                if (slot >= 0 && !seenSlots.insert(slot).second)
                    Fail(Trinity::StringFormat("slot {} ran two components although {} slots were available for {} components", slot, slotCount, _components));
        }

        // Expected answer of IsUnsafeForCurrentThreadToTouch(target) inside observer's Update: on a
        // slot task, unsafe unless the target's grid is owned by a component the observer's slot runs.
        // Empty when that slot is not known (no object of the owning component was updated).
        auto expectedUnsafe = [&](ObjState const& observer, ObjState const& target) -> Optional<bool>
        {
            if (!observer.RanShard)
                return false;
            auto owner = _gridComponent.find(target.SnapGrid);
            if (owner == _gridComponent.end())
                return true;
            if (componentSlot[owner->second] < 0)
                return {};
            return componentSlot[owner->second] != int32(*observer.RanShard);
        };

        // Expected outcome of AddToMap(x, y) from observer (Map::WouldDeferAddToMapAt): immediate off a
        // slot task; on one, only into a loaded grid with every grid of a SIZE_OF_GRIDS search around
        // the destination owned by the observer's slot. Empty when that cannot be decided.
        auto expectImmediateAdd = [&](ObjState const& observer, SpawnPlan const& plan) -> Optional<bool>
        {
            if (!observer.RanShard)
                return true;
            if (!plan.GridLoaded)
                return false;
            CellArea area = Cell::CalculateCellArea(plan.X, plan.Y, SIZE_OF_GRIDS);
            for (uint32 x = area.low_bound.x_coord / MAX_NUMBER_OF_CELLS; x <= area.high_bound.x_coord / MAX_NUMBER_OF_CELLS; ++x)
            {
                for (uint32 y = area.low_bound.y_coord / MAX_NUMBER_OF_CELLS; y <= area.high_bound.y_coord / MAX_NUMBER_OF_CELLS; ++y)
                {
                    auto owner = _gridComponent.find(x * MAX_NUMBER_OF_GRIDS + y);
                    if (owner == _gridComponent.end())
                        return false;
                    if (componentSlot[owner->second] < 0)
                        return {};
                    if (componentSlot[owner->second] != int32(*observer.RanShard))
                        return false;
                }
            }
            return true;
        };

        std::set<int32> worldStateWrites[StressWorldStateCount];

        // per object, second pass: query answers, operation results, spawn results
        for (std::unique_ptr<ObjState> const& entry : _objects)
        {
            ObjState& st = *entry;
            std::string const name = st.Guid.ToString();
            if (!st.Updates.load())
                continue;

            if (st.Ops & OP_QUERY)
            {
                Optional<bool> self = expectedUnsafe(st, st);
                if (self && st.SelfUnsafe != *self)
                    Fail(Trinity::StringFormat("{}: IsUnsafeForCurrentThreadToTouch(self) = {} (ran on slot {})", name, st.SelfUnsafe,
                        st.RanShard ? int32(*st.RanShard) : -1));

                size_t answer = 0;
                for (LookupPlan const& lookup : st.Lookups)
                {
                    if (!lookup.Target)
                        continue;

                    if (answer >= st.UnsafeAnswers.size())
                    {
                        Fail(Trinity::StringFormat("{}: missing query answers", name));
                        break;
                    }

                    bool const got = st.UnsafeAnswers[answer++];
                    ++_stats.Queries;
                    if (got)
                        ++_stats.UnsafeTrue;
                    Optional<bool> expected = expectedUnsafe(st, *lookup.Target);
                    if (expected && got != *expected)
                        Fail(Trinity::StringFormat("{}: IsUnsafeForCurrentThreadToTouch({}) = {} (ran on slot {}, target grid {}, target component {})", name,
                            lookup.Guid.ToString(), got, st.RanShard ? int32(*st.RanShard) : -1, lookup.Target->SnapGrid,
                            lookup.Target->Component ? int32(*lookup.Target->Component) : -1));
                }
            }

            if (st.Ops & OP_LOOKUP)
                _stats.Lookups += st.Lookups.size();
            if (st.Ops & OP_TOGGLE_ACTIVE)
                ++_stats.Toggles;
            if (st.Ops & OP_RELOCATE_SAME_CELL)
                ++_stats.SameCellMoves;
            if (st.Ops & OP_RELOCATE_CROSS_CELL)
                ++_stats.CrossCellMoves;
            if (st.Ops & OP_UPDATE_OBJECT)
                ++_stats.UpdateObjectCalls;
            if (st.Ops & OP_GRID_SEARCH)
            {
                ++_stats.GridSearches;
                // the standing cell is always visited and the object is still linked in it
                if (!st.SearchFoundSelf || st.SearchCount == 0)
                    Fail(Trinity::StringFormat("{}: a {} yard grid search around itself did not find it ({} objects seen)", name, st.SearchRadius,
                        st.SearchCount));
            }
            if (st.Ops & OP_TERRAIN_QUERY)
            {
                ++_stats.TerrainQueries;
                if (st.AreaId != _referenceAreaId)
                    Fail(Trinity::StringFormat("{}: Map::GetAreaId returned {} from a hook, {} on the main thread", name, st.AreaId, _referenceAreaId));
            }
            if (st.Ops & OP_GUID_GENERATE)
            {
                if (st.GeneratedGuids.size() != 3)
                    Fail(Trinity::StringFormat("{}: generated {} guids, planned 3", name, st.GeneratedGuids.size()));
                for (size_t i = 0; i < st.GeneratedGuids.size(); ++i)
                {
                    ++_stats.GuidsGenerated;
                    if (!_generatedGuids.insert(st.GeneratedGuids[i]).second)
                        Fail(Trinity::StringFormat("{}: Map::GenerateLowGuid handed out {} twice", name, st.GeneratedGuids[i]));
                    if (i && st.GeneratedGuids[i] <= st.GeneratedGuids[i - 1])
                        Fail(Trinity::StringFormat("{}: Map::GenerateLowGuid went backwards on one thread", name));
                }
            }
            if (st.Ops & OP_WORLD_STATE)
            {
                ++_stats.WorldStateWrites;
                worldStateWrites[st.WorldStateId - StressWorldStateBase].insert(st.WorldStateValue);
            }
            if (bool(st.Ops & OP_REMOVE_SELF) != st.RemovedSelf)
                Fail(Trinity::StringFormat("{}: planned removal and executed removal disagree", name));
            if (st.Spawned.size() != st.Spawns.size())
                Fail(Trinity::StringFormat("{}: spawned {} of {} planned objects", name, st.Spawned.size(), st.Spawns.size()));

            for (SpawnResult const& spawn : st.Spawned)
            {
                ObjState const& child = *spawn.State;
                std::string const childName = child.Guid.ToString();
                if (!spawn.AddResult)
                    Fail(Trinity::StringFormat("{}: Map::AddToMap returned false for {}", name, childName));

                Optional<bool> expectImmediate = expectImmediateAdd(st, spawn.Plan);
                if (expectImmediate && spawn.InWorldAfterAdd != *expectImmediate)
                    Fail(Trinity::StringFormat("{}: child {} in world right after AddToMap = {} (ran on slot {}, destination grid loaded {})", name,
                        childName, spawn.InWorldAfterAdd, st.RanShard ? int32(*st.RanShard) : -1, spawn.Plan.GridLoaded));

                ++(spawn.InWorldAfterAdd ? _stats.SpawnedImmediate : _stats.SpawnedDeferred);

                uint32 const childUpdates = child.Updates.load();
                if (childUpdates > 1 || (!spawn.InWorldAfterAdd && childUpdates != 0))
                    Fail(Trinity::StringFormat("{}: child {} updated {} times in its birth tick (in world immediately: {})", name, childName, childUpdates,
                        spawn.InWorldAfterAdd));
                // inserted inside the parent slot's own grids: nobody else can have updated it
                if (childUpdates && child.RanShard && st.RanShard && *child.RanShard != *st.RanShard)
                    Fail(Trinity::StringFormat("{}: child {} updated by slot {} but spawned by slot {}", name, childName, *child.RanShard, *st.RanShard));
                if (childUpdates && !child.RanShard && child.Thread != _mainThread)
                    Fail(Trinity::StringFormat("{}: child {} updated without fan-out context off the Map::Update thread", name, childName));
                if (!_fixture.IsAlive(child.Guid))
                    Fail(Trinity::StringFormat("{}: child {} did not survive its birth tick", name, childName));
                else if (!child.Object->IsInWorld())
                    Fail(Trinity::StringFormat("{}: child {} is still not in the world after DelayedUpdate", name, childName));
            }
        }

        if (MapPartitioningTestAccess::GetPendingDeferredAddCount(_map) != 0)
            Fail(Trinity::StringFormat("{} deferred AddToMap entries still pending after DelayedUpdate",
                MapPartitioningTestAccess::GetPendingDeferredAddCount(_map)));

        // world states: the stored value is one of this tick's writes (any of them: shards race for
        // the last word) or, without a write, still the previous one
        for (uint32 i = 0; i < StressWorldStateCount; ++i)
        {
            int32 const value = _map.GetWorldStateValue(StressWorldStateBase + int32(i));
            if (worldStateWrites[i].empty() ? value != _worldStateValues[i] : !worldStateWrites[i].count(value))
                Fail(Trinity::StringFormat("world state {} is {} after {} writes this tick (previous value {})", StressWorldStateBase + int32(i), value,
                    worldStateWrites[i].size(), _worldStateValues[i]));
            _worldStateValues[i] = value;
        }

        // life and death; adopt the newborns
        std::vector<std::unique_ptr<ObjState>> survivors;
        survivors.reserve(_objects.size());
        std::vector<ObjState*> newborns;
        for (std::unique_ptr<ObjState>& entry : _objects)
        {
            ObjState& st = *entry;
            for (SpawnResult const& spawn : st.Spawned)
                newborns.push_back(spawn.State);

            bool const mustBeDead = st.RemovedSelf || st.PendingMainRemoval;
            bool const alive = _fixture.IsAlive(st.Guid);
            if (alive == mustBeDead)
                Fail(Trinity::StringFormat("{}: alive = {} after the tick (removed itself: {}, removed by the main thread: {})", st.Guid.ToString(), alive,
                    st.RemovedSelf, st.PendingMainRemoval));
            if (st.RemovedSelf)
                ++_stats.RemovedByHook;

            if (mustBeDead)
            {
                _deadGuids.push_back(st.Guid);
                if (alive)
                {
                    // keep the model usable for the remaining ticks: do not track a zombie
                    st.Object->SetUpdateHook(nullptr);
                }
                continue;
            }

            survivors.push_back(std::move(entry));
        }

        _objects = std::move(survivors);
        for (ObjState* newborn : newborns)
        {
            newborn->Id = _nextId++;
            _objects.emplace_back(newborn);
        }

        // far-spell callbacks: everything enqueued before or during the tick ran exactly once
        if (_farRan != _farEnqueued.load())
            Fail(Trinity::StringFormat("{} far-spell callbacks ran, {} were enqueued", _farRan, _farEnqueued.load()));
        if (_farOrderErrors)
            Fail(Trinity::StringFormat("{} far-spell callbacks of one object ran out of enqueue order", _farOrderErrors));
        if (_farContextErrors)
            Fail(Trinity::StringFormat("{} far-spell callbacks ran off the DelayedUpdate thread or inside a fan-out context", _farContextErrors));
        _stats.FarCallbacksRun = _farRan;

        // containers
        if (_fixture.GetAliveObjectCount() != _objects.size())
            Fail(Trinity::StringFormat("{} objects alive, the model expects {}", _fixture.GetAliveObjectCount(), _objects.size()));
        if (MapPartitioningTestAccess::GetRemoveListSize(_map) != 0)
            Fail(Trinity::StringFormat("{} objects left in the remove list after DelayedUpdate", MapPartitioningTestAccess::GetRemoveListSize(_map)));
        if (MapPartitioningTestAccess::GetUpdateObjectsSize(_map) != 0)
            Fail(Trinity::StringFormat("{} objects left in _updateObjects after Map::Update", MapPartitioningTestAccess::GetUpdateObjectsSize(_map)));

        size_t activeCount = 0;
        std::vector<size_t> perShard(_shardCount, 0);
        for (std::unique_ptr<ObjState> const& entry : _objects)
        {
            ObjState const& st = *entry;
            TestWorldObject* object = st.Object;
            std::string const name = st.Guid.ToString();
            if (!object->IsInWorld() || !object->IsInGrid())
            {
                Fail(Trinity::StringFormat("{}: not in world / grid after the tick", name));
                continue;
            }

            // while the kill-switch is engaged no transfer is queued (MP-052): the store follows the
            // bookkeeping shard, which catches up when the switch is released
            uint32 const shard = _killSwitch ? _map.ShardOf(object) : _fixture.ShardAt(object->GetPositionX(), object->GetPositionY());
            ++perShard[shard];
            if (_map.ShardOf(object) != shard)
                Fail(Trinity::StringFormat("{}: bookkeeping shard {} but its position is in shard {}", name, _map.ShardOf(object), shard));
            if (!MapPartitioningTestAccess::HasObjectShardIndex(_map, st.Guid))
                Fail(Trinity::StringFormat("{}: no _objectShardIndex entry", name));
            if (_map.GetGameObject(st.Guid) != object)
                Fail(Trinity::StringFormat("{}: Map::GetGameObject does not find it", name));
            if (object->IsDestroyedObject())
                Fail(Trinity::StringFormat("{}: flagged destroyed but alive", name));

            bool const active = object->isActiveObject();
            if (active)
                ++activeCount;
            if (MapPartitioningTestAccess::IsInActiveNonPlayers(_map, object) != active)
                Fail(Trinity::StringFormat("{}: isActiveObject() = {} but m_activeNonPlayers disagrees", name, active));
        }

        if (MapPartitioningTestAccess::GetActiveNonPlayersSize(_map) != activeCount)
            Fail(Trinity::StringFormat("m_activeNonPlayers has {} entries, {} active objects are in the world",
                MapPartitioningTestAccess::GetActiveNonPlayersSize(_map),
                activeCount));
        if (_map.GetObjectsStoreSize<GameObject>() != _objects.size())
            Fail(Trinity::StringFormat("objects store holds {} GameObjects, expected {}", _map.GetObjectsStoreSize<GameObject>(), _objects.size()));
        for (uint32 shard = 0; shard < _shardCount; ++shard)
            if (_map.GetObjectsStoreShard(shard).Size<GameObject>() != perShard[shard])
                Fail(Trinity::StringFormat("objects store shard {} holds {} GameObjects, {} live there", shard,
                    _map.GetObjectsStoreShard(shard).Size<GameObject>(),
                    perShard[shard]));

        for (size_t i = 0, count = std::min<size_t>(_deadGuids.size(), 16); i < count; ++i)
        {
            ObjectGuid const& guid = _deadGuids[_deadGuids.size() - 1 - i];
            if (_map.GetGameObject(guid) || MapPartitioningTestAccess::HasObjectShardIndex(_map, guid))
                Fail(Trinity::StringFormat("{}: deleted but still known to the objects store", guid.ToString()));
        }

        if (_deadGuids.size() > 256)
            _deadGuids.erase(_deadGuids.begin(), _deadGuids.end() - 128);

        _stats.PeakPopulation = std::max<uint32>(_stats.PeakPopulation, uint32(_objects.size()));
    }

    std::vector<std::string> StressRun::Tick()
    {
        if (_config.ToggleKillSwitch && (_tick % 3) == 2)
        {
            _killSwitch = !_killSwitch;
            sMapPartitionMgr->SetForceDisabled(_fixture.GetMapId(), _killSwitch);
        }

        if (Has(OP_MAIN_CHURN))
            MainThreadChurn();

        PlanTick();
        _rendezvous.Reset();

        _fixture.Tick(1 + Next(250));

        Verify();
        ++_tick;
        ++_stats.Ticks;
        if (_fanOutTick)
            ++_stats.FanOutTicks;

        std::vector<std::string> failures = std::move(_failures);
        _failures.clear();
        if (_failureCount > failures.size())
            failures.push_back(Trinity::StringFormat("... and {} more", _failureCount - failures.size()));
        _failureCount = 0;
        return failures;
    }

    std::string Join(std::vector<std::string> const& lines)
    {
        std::string joined;
        for (std::string const& line : lines)
        {
            joined += "\n  ";
            joined += line;
        }

        return joined;
    }

    // Runs one configured stress scenario and asserts after every tick. Main thread only.
    StressStats RunStress(StressConfig const& config, char const* what)
    {
        Watchdog watchdog(what, WatchdogSeconds());
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 40, config.Layout, config.MinPopulationForFanout, 400.0f, config.VisibilityRange);
        StressRun run(fixture, config);
        run.Populate();

        for (uint32 tick = 0; tick < config.Ticks; ++tick)
        {
            std::vector<std::string> failures = run.Tick();
            if (!failures.empty())
            {
                INFO("layout " << config.Layout << " seed " << config.Seed << " ops 0x" << std::hex << config.Ops << std::dec << " tick " << tick
                    << " population " << run.GetPopulation());
                FAIL(Join(failures));
            }
        }

        REQUIRE(fixture.GetAliveObjectCount() == run.GetPopulation());
        return run.GetStats();
    }
}

// -------------------------------------------------------------------------------------------------
// the full mix

TEST_CASE("StressTick: seeded mix of every race-free hook operation keeps all invariants on a 3x3 layout", "[partition-hidden][stresstick][.stress]")
{
    for (uint32 seed : StressSeeds())
    {
        StressConfig config;
        config.Layout = "3x3";
        config.Seed = seed;
        config.Ticks = ScaledTicks(40);
        StressStats stats = RunStress(config, "3x3 full mix");

        CAPTURE(seed);
        // the run was not vacuous: every kind of thing actually happened
        CHECK(stats.FanOutTicks == stats.Ticks);
        CHECK(stats.WorkerUpdates > 0);
        CHECK(stats.MainUpdates == 0);
        CHECK(stats.MultiSlotTicks == stats.Ticks);
        CHECK(stats.CrossLineUpdates > 0);
        CHECK(stats.OverlapTicks > 0);
        CHECK(stats.FarCallbacksRun > 0);
        CHECK(stats.RemovedByHook > 0);
        CHECK(stats.SpawnedImmediate > 0);
        CHECK(stats.SpawnedDeferred > 0);
        CHECK(stats.Lookups > 0);
        CHECK(stats.Queries > 0);
        CHECK(stats.UnsafeTrue > 0);
        CHECK(stats.SameCellMoves > 0);
        CHECK(stats.CrossCellMoves > 0);
        CHECK(stats.Toggles > 0);
        CHECK(stats.GridSearches > 0);
        CHECK(stats.GuidsGenerated > 0);
        CHECK(stats.WorldStateWrites > 0);
        CHECK(stats.TerrainQueries > 0);
        CHECK(stats.MainChurnOps > 0);
    }
}

TEST_CASE("StressTick: seeded mix of every race-free hook operation keeps all invariants on a 2x2 layout", "[partition-hidden][stresstick][.stress]")
{
    for (uint32 seed : StressSeeds())
    {
        StressConfig config;
        config.Layout = "2x2";
        config.Seed = seed + 1000;
        config.Ticks = ScaledTicks(40);
        config.InteriorCampsPerShard = 3;
        config.MembersPerCamp = 8;
        StressStats stats = RunStress(config, "2x2 full mix");

        CAPTURE(seed);
        CHECK(stats.FanOutTicks == stats.Ticks);
        CHECK(stats.WorkerUpdates > 0);
        CHECK(stats.SpawnedImmediate + stats.SpawnedDeferred > 0);
    }
}

TEST_CASE("StressTick: the full mix on a 4x4 layout with sixteen overlapping shard tasks", "[partition-hidden][stresstick][.stress]")
{
    StressConfig config;
    config.Layout = "4x4";
    config.Seed = 4040;
    config.Ticks = ScaledTicks(25);
    config.InteriorCampsPerShard = 1;
    config.MembersPerCamp = 5;
    config.MaxPopulation = 480;
    StressStats stats = RunStress(config, "4x4 full mix");

    CHECK(stats.FanOutTicks == stats.Ticks);
    CHECK(stats.WorkerUpdates > 0);
    CHECK(stats.MultiSlotTicks == stats.Ticks);
    CHECK(stats.CrossLineUpdates > 0);
}

// -------------------------------------------------------------------------------------------------
// one operation family at a time (short runs; a failure here names the guilty operation)

TEST_CASE("StressTick: plain dispatch with no hook operations updates every covered object exactly once per tick", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 11;
    config.Ticks = ScaledTicks(12);
    config.Ops = 0;
    StressStats stats = RunStress(config, "plain dispatch");

    CHECK(stats.WorkerUpdates > 0);
    // on a fan-out tick nothing can spill in this model: every update ran in a slot task
    CHECK(stats.MainUpdates == 0);
    CHECK(stats.MultiSlotTicks == stats.Ticks);
    CHECK(stats.CrossLineUpdates > 0);
    // nothing deactivates and nothing is born: the model never has to accept "0 or 1"
    CHECK(stats.AmbiguousUpdates == 0);
    CHECK(stats.FarCallbacksRun == 0);
}

TEST_CASE("StressTick: far-spell callbacks enqueued from every shard run exactly once and in per-object order at the barrier", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 12;
    config.Ticks = ScaledTicks(15);
    config.Ops = OP_FAR_CALLBACK;
    StressStats stats = RunStress(config, "far callbacks");

    CHECK(stats.FarCallbacksRun > 100);
    CHECK(stats.WorkerUpdates > 0);
    CHECK(stats.AmbiguousUpdates == 0);
}

TEST_CASE("StressTick: objects removing themselves from slot tasks are deleted at the barrier of the same tick", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 13;
    config.Ticks = ScaledTicks(15);
    config.Ops = OP_REMOVE_SELF;
    StressStats stats = RunStress(config, "remove self");

    CHECK(stats.RemovedByHook > 20);
    // No AmbiguousUpdates == 0 here: an anchor that removed itself in an update driven by an
    // earlier anchor is skipped at its turn on both branches, as by the serial loop, so the cells
    // only it covers are visited or not depending on the order of m_activeNonPlayers (exact case:
    // "Fan-out tick: an active object that removed itself before its turn ..."). Every object is
    // still updated at most once and every stably covered one exactly once (checked per tick).
}

TEST_CASE("StressTick: objects spawned from hooks follow the AddToMap deferral rule and are in the world by the end of the tick", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 14;
    config.Ticks = ScaledTicks(15);
    config.Ops = OP_SPAWN | OP_SPAWN_ACTIVE | OP_REMOVE_SELF;
    StressStats stats = RunStress(config, "spawn");

    CHECK(stats.SpawnedImmediate > 10);
    CHECK(stats.SpawnedDeferred > 10);
    CHECK(stats.RemovedByHook > 0);
}

TEST_CASE("StressTick: setActive toggled from hooks keeps the active set consistent with the objects after every tick", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 15;
    config.Ticks = ScaledTicks(20);
    config.Ops = OP_TOGGLE_ACTIVE;
    StressStats stats = RunStress(config, "toggle active");

    CHECK(stats.Toggles > 20);
    CHECK(stats.WorkerUpdates > 0);
}

TEST_CASE("StressTick: guid lookups and thread-safety queries stay exact while other shards add and remove objects", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 16;
    config.Ticks = ScaledTicks(15);
    config.Ops = OP_LOOKUP | OP_QUERY | OP_SPAWN | OP_REMOVE_SELF;
    StressStats stats = RunStress(config, "lookups and queries");

    CHECK(stats.Lookups > 200);
    CHECK(stats.Queries > 200);
    // both answers of IsUnsafeForCurrentThreadToTouch were exercised
    CHECK(stats.UnsafeTrue > 0);
    CHECK(stats.UnsafeTrue < stats.Queries);
}

TEST_CASE("StressTick: self relocation from hooks is applied by the same tick and keeps shard bookkeeping in step with positions", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 17;
    config.Ticks = ScaledTicks(20);
    config.Ops = OP_RELOCATE_SAME_CELL | OP_RELOCATE_CROSS_CELL;
    StressStats stats = RunStress(config, "relocation");

    CHECK(stats.SameCellMoves > 20);
    CHECK(stats.CrossCellMoves > 20);
}

TEST_CASE("StressTick: update-field writes from hooks are flushed out of the update set by the same tick", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 18;
    config.Ticks = ScaledTicks(12);
    config.Ops = OP_UPDATE_OBJECT | OP_REMOVE_SELF;
    StressStats stats = RunStress(config, "update objects");

    CHECK(stats.UpdateObjectCalls > 50);
}

TEST_CASE("StressTick: main-thread add destroy relocate and teleport between ticks never desynchronises the next fan-out", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 19;
    config.Ticks = ScaledTicks(30);
    config.Ops = OP_MAIN_CHURN;
    StressStats stats = RunStress(config, "main churn");

    CHECK(stats.MainChurnOps > 50);
    CHECK(stats.WorkerUpdates > 0);
}

// -------------------------------------------------------------------------------------------------
// serial controls: the very same scenario and model with the fan-out switched off

TEST_CASE("StressTick: the same seeded mix below the population threshold runs entirely on the Map::Update thread", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 1;
    config.Ticks = ScaledTicks(25);
    config.MinPopulationForFanout = 1;
    StressStats stats = RunStress(config, "below threshold");

    CHECK(stats.FanOutTicks == 0);
    CHECK(stats.WorkerUpdates == 0);
    CHECK(stats.MainUpdates > 0);
    CHECK(stats.UnsafeTrue == 0);
    CHECK(stats.SpawnedDeferred == 0);
    CHECK(stats.SpawnedImmediate > 0);
}

TEST_CASE("StressTick: flipping the kill-switch between ticks alternates fan-out and serial ticks without losing or doubling an update",
    "[partition-hidden][stresstick][.stress]")
{
    for (uint32 seed : StressSeeds())
    {
        StressConfig config;
        config.Seed = seed + 2000;
        config.Ticks = ScaledTicks(36);
        config.ToggleKillSwitch = true;
        // MP-052: crossings while the switch is engaged are resynchronised on release, so moves
        // across partition lines are part of this scenario
        config.AllowCrossShardMoves = true;
        StressStats stats = RunStress(config, "kill-switch toggling");

        CAPTURE(seed);
        CHECK(stats.FanOutTicks > 0);
        CHECK(stats.FanOutTicks < stats.Ticks);
        CHECK(stats.WorkerUpdates > 0);
        CHECK(stats.MainUpdates > 0);
        CHECK(stats.CrossCellMoves > 0);
    }
}

TEST_CASE("MP/F62 StressTick: an object that crosses a shard boundary while the kill-switch is engaged has matching shard bookkeeping afterwards",
    "[partition][stresstick]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId + 41, "2x2", 0);
    Map& map = fixture.GetMap();

    Position start = fixture.PointNearBoundary(0, 30.0f);
    Position onTheOtherSide = fixture.PointNearBoundary(1, 30.0f);
    REQUIRE(fixture.ShardAt(start) == 0);
    REQUIRE(fixture.ShardAt(onTheOtherSide) == 1);

    // active, so that the destination grid is loaded for it and the cell move cannot be refused
    TestWorldObject* mover = fixture.AddObject(start, true);
    fixture.Tick();
    REQUIRE(map.ShardOf(mover) == 0);

    sMapPartitionMgr->SetForceDisabled(fixture.GetMapId(), true);
    map.GameObjectRelocation(mover, onTheOtherSide.GetPositionX(), onTheOtherSide.GetPositionY(), 0.0f, 0.0f);
    fixture.Tick();
    REQUIRE(mover->GetPositionX() == onTheOtherSide.GetPositionX());
    REQUIRE(fixture.ShardAt(mover->GetPositionX(), mover->GetPositionY()) == 1);

    sMapPartitionMgr->SetForceDisabled(fixture.GetMapId(), false);
    fixture.Tick();

    // No transfer is queued while the switch is engaged; releasing it resynchronises the
    // bookkeeping (MP-052, ResyncPartitionBookkeeping), and the object keeps being updated by a slot.
    CHECK(map.ShardOf(mover) == 1);
    CHECK(mover->GetUpdateCount() == 3);
    CHECK(mover->GetLastFanOutShard() >= 0);
    fixture.Tick();
    CHECK(map.ShardOf(mover) == 1);
    CHECK(mover->GetLastFanOutShard() >= 0);
}

TEST_CASE("StressTick: grid searches guid generation world states and terrain queries from every shard give exact results", "[partition][stresstick]")
{
    StressConfig config;
    config.Seed = 20;
    config.Ticks = ScaledTicks(15);
    config.Ops = OP_GRID_SEARCH | OP_GUID_GENERATE | OP_WORLD_STATE | OP_TERRAIN_QUERY | OP_SPAWN | OP_REMOVE_SELF;
    StressStats stats = RunStress(config, "map services");

    CHECK(stats.GridSearches > 50);
    CHECK(stats.GuidsGenerated > 50);
    CHECK(stats.WorldStateWrites > 20);
    CHECK(stats.TerrainQueries > 30);
}

// -------------------------------------------------------------------------------------------------
// Hidden reproductions of data races in production code. Each one is the smallest operation mix
// that makes ThreadSanitizer report; none of these operations is part of the default mix above.
// Run with:  test-one.sh --tsan tests/game/PartitionStressTick.cpp "[.tsan-known]"

namespace
{
    // Blocking meeting point of the reproductions. Their two anchors are far apart (two components
    // on distinct slots), and with at least one pool thread plus the helping Map::Update thread two
    // slot tasks can always run at once.
    struct Rendezvous
    {
        void Reset(uint32 expected)
        {
            Expected = expected;
            Arrived = 0;
        }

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

        uint32 Expected = 0;
        std::atomic<uint32> Arrived{ 0 };
        std::atomic<bool> TimedOut{ false };
    };

    // Shared shape of the reproductions: two hooks in two different slot tasks meet at a
    // rendezvous inside the same tick and then each runs its side once per tick.
    struct OverlapPair
    {
        template <class ActionA, class ActionB>
        void Install(TestWorldObject* a, TestWorldObject* b, ActionA actionA, ActionB actionB)
        {
            a->SetUpdateHook([this, actionA](TestWorldObject& self, uint32 /*diff*/)
            {
                ShardA = self.GetMap()->CurrentFanOutShardForThisMap();
                Meeting.ArriveAndWait();
                actionA(self);
            });
            b->SetUpdateHook([this, actionB](TestWorldObject& self, uint32 /*diff*/)
            {
                ShardB = self.GetMap()->CurrentFanOutShardForThisMap();
                Meeting.ArriveAndWait();
                actionB(self);
            });
        }

        Rendezvous Meeting;
        Optional<uint32> ShardA;
        Optional<uint32> ShardB;
    };
}

// Formerly F87 (a race between a cross-boundary grid search on shard A's worker and an in-shard
// AddToMap on shard B's worker). In the round 10 plan the searcher's anchor and the summoner are
// 1080 yards apart, so their footprints form one component: both hooks run in ONE slot task, one
// after the other, the search never meets a concurrent insertion, and the summon is still placed
// at once because every grid around it is owned by that slot.
TEST_CASE("MP/F87 StressTick: a grid search across a partition line and an AddToMap behind it run in one slot task", "[partition][stresstick]")
{
    Watchdog watchdog("F87 scenario", WatchdogSeconds());
    PartitionTestMap fixture(PartitionTestMap::FirstMapId + 42, "2x2", 0);
    Map& map = fixture.GetMap();

    Position nearEdge = fixture.PointNearBoundary(0, 1.0f);
    float const edgeX = nearEdge.GetPositionX() + 1.0f;
    float const y = nearEdge.GetPositionY();
    uint32 const shardA = fixture.ShardAt(edgeX - 20.0f, y);
    uint32 const shardB = fixture.ShardAt(edgeX + 20.0f, y);
    REQUIRE(shardA != shardB);

    fixture.AddObject(edgeX - 540.0f, y, true);                                   // anchor on side A
    // the searcher stands in the grid next to its anchor's: load it, or the anchor's visit skips it
    map.LoadGrid(edgeX - 450.0f, y);
    TestWorldObject* searcher = fixture.AddObject(edgeX - 450.0f, y, false);      // visited through it
    TestWorldObject* summoner = fixture.AddObject(edgeX + 540.0f, y, true);       // anchor on side B
    // loads the grid right behind the line, then stops being an anchor
    TestWorldObject* seed = fixture.AddObject(edgeX + 20.0f, y, true);
    seed->setActive(false);
    REQUIRE(map.IsGridLoaded(edgeX + 20.0f, y));

    std::vector<TestWorldObject*> summons;
    std::vector<bool> summonedInline;
    std::vector<uint32> seen;
    std::vector<int32> searcherSlots;
    std::vector<int32> summonerSlots;
    searcher->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        searcherSlots.push_back(self.GetMap()->CurrentFanOutShardForThisMap() ? int32(*self.GetMap()->CurrentFanOutShardForThisMap()) : -1);
        GameObjectListWalker walker(seed);
        Cell::VisitGridObjects(&self, walker, 533.0f);
        seen.push_back(walker.Found ? walker.Count : 0);
    });
    summoner->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        summonerSlots.push_back(self.GetMap()->CurrentFanOutShardForThisMap() ? int32(*self.GetMap()->CurrentFanOutShardForThisMap()) : -1);
        TestWorldObject* summon = fixture.CreateObject(edgeX + 20.0f, y, false);
        fixture.AddToMap(summon);
        summons.push_back(summon);
        summonedInline.push_back(summon->IsInWorld());
    });

    uint32 const ticks = 5;
    for (uint32 tick = 0; tick < ticks; ++tick)
    {
        fixture.Tick();
        Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
        REQUIRE(stats.Anchors == 2);
        REQUIRE(stats.Components == 1);
        REQUIRE(stats.ForeignCellAccesses == 0);
        REQUIRE(stats.SuppressedGridLoads == 0);
    }

    REQUIRE(summons.size() == ticks);
    REQUIRE(seen.size() == ticks);
    REQUIRE(searcherSlots.size() == ticks);
    REQUIRE(summonerSlots.size() == ticks);
    for (uint32 tick = 0; tick < ticks; ++tick)
    {
        CAPTURE(tick);
        CHECK(searcherSlots[tick] >= 0);
        CHECK(searcherSlots[tick] == summonerSlots[tick]);
        // the summon went into the grid inside the slot task, not deferred to the barrier ...
        CHECK(summonedInline[tick]);
        CHECK(summons[tick]->IsInWorld());
        // ... and the search saw itself, its anchor, the seed and the summons of the earlier
        // ticks, plus this tick's one if the summoner happened to run first
        CHECK(seen[tick] >= 3 + tick);
        CHECK(seen[tick] <= 4 + tick);
    }
}

// F83. Racing functions: TerrainInfo::LoadMapAndVMapImpl (writes one bit of _loadedGrids under
// _loadMutex, reached from TerrainInfo::GetGrid when a worker asks for terrain of a grid nobody
// loaded yet) against TerrainInfo::GetGrid's unlocked "_loadedGrids[...]" peek on another worker
// (a neighbouring bit of the same bitset word).
TEST_CASE("MP/F83 StressTick: a terrain query that lazily loads a grid does not race terrain queries of another shard",
    "[partition-hidden][stresstick][.tsan-known]")
{
    Watchdog watchdog("F83 reproduction", WatchdogSeconds());
    PartitionTestMap fixture(PartitionTestMap::FirstMapId + 43, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* loader = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* reader = fixture.AddObject(fixture.ShardCenter(1), true);
    float const readerX = reader->GetPositionX();
    float const readerY = reader->GetPositionY();
    uint32 const referenceArea = map.GetAreaId(PhaseShift(), readerX, readerY, 0.0f);

    std::atomic<uint32> tick{ 0 };
    std::vector<uint32> loaderAreas;
    std::vector<uint32> readerAreas;
    OverlapPair pair;
    pair.Install(loader, reader,
        [&](TestWorldObject& self)
        {
            // same grid row as the reader (same word of the bitset), a grid no object ever entered
            float const farY = readerY + float(2 + tick.load()) * SIZE_OF_GRIDS;
            loaderAreas.push_back(self.GetMap()->GetAreaId(self.GetPhaseShift(), readerX, farY, 0.0f));
        },
        [&](TestWorldObject& self)
        {
            readerAreas.push_back(self.GetMap()->GetAreaId(self.GetPhaseShift(), readerX, readerY, 0.0f));
        });

    uint32 const ticks = 5;
    for (; tick.load() < ticks; ++tick)
    {
        pair.Meeting.Reset(2);
        fixture.Tick();
        REQUIRE_FALSE(pair.Meeting.TimedOut.load());
    }

    REQUIRE(pair.ShardA.has_value());
    REQUIRE(pair.ShardB.has_value());
    REQUIRE(*pair.ShardA != *pair.ShardB);
    REQUIRE(loaderAreas == std::vector<uint32>(ticks, referenceArea));
    REQUIRE(readerAreas == std::vector<uint32>(ticks, referenceArea));
}

// F5 / F11 / F15 / F49. Racing function: Map::ScriptCommandStart on two workers (std::multimap
// insert into Map::m_scriptSchedule, plus the unsynchronised read of Map::i_scriptLock). Natively
// two truly simultaneous inserts corrupt the red-black tree, so this case can also crash.
TEST_CASE("MP/F5 StressTick: Map::ScriptCommandStart called from two shards in one tick does not race on the script schedule",
    "[partition-hidden][stresstick][.tsan-known]")
{
    static ScriptInfo script{ };

    Watchdog watchdog("F5 reproduction", WatchdogSeconds());
    PartitionTestMap fixture(PartitionTestMap::FirstMapId + 44, "2x2", 0);

    TestWorldObject* first = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* second = fixture.AddObject(fixture.ShardCenter(1), true);

    // far in the future: the command itself never executes, only the scheduling is under test
    uint32 const delaySeconds = 24 * HOUR;
    OverlapPair pair;
    auto schedule = [&](TestWorldObject& self) { self.GetMap()->ScriptCommandStart(script, delaySeconds, &self, nullptr); };
    pair.Install(first, second, schedule, schedule);

    REQUIRE_FALSE(sMapMgr->IsScriptScheduled());
    for (uint32 tick = 0; tick < 3; ++tick)
    {
        pair.Meeting.Reset(2);
        fixture.Tick();
        REQUIRE_FALSE(pair.Meeting.TimedOut.load());
    }

    REQUIRE(pair.ShardA.has_value());
    REQUIRE(pair.ShardB.has_value());
    REQUIRE(*pair.ShardA != *pair.ShardB);
    REQUIRE(sMapMgr->IsScriptScheduled());
}
