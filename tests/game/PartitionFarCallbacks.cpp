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

// PartitionTestFixture.h must come first: CrossPartitionGuard.h uses WorldObject members inside a
// template but only sees a forward declaration through its own includes (Map.h, ObjectAccessor.h).
#include "PartitionTestFixture.h"
#include "CrossPartitionGuard.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>

// Map Partitioning - the defer-to-barrier machinery on a real Map:
//  - Map::AddFarSpellCallback / the drain at the top of Map::DelayedUpdate
//  - Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair (CrossPartitionGuard.h)
//
// Round 10 model: a pair is deferred when either side is outside the executing slot's grids
// (IsUnsafeForCurrentThreadToTouch); the replay re-resolves both GUIDs and calls onReady, or
// onDropped when a side left the world (F73), and pins b to a's bookkeeping shard only with
// CrossPartitionPin::Yes (F72: no pin by default).

namespace
{
    using Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair;
    using Access = MapPartitioningTestAccess;

    // ARGUS_TEST_STRESS=<n> multiplies the iteration counts of the [stress] cases (default 1).
    uint32 StressScale()
    {
        if (char const* env = std::getenv("ARGUS_TEST_STRESS"))
        {
            int value = std::atoi(env);
            if (value > 1)
                return uint32(value);
        }

        return 1;
    }

    // Fails the whole run (abort) instead of hanging forever if the guarded scope does not finish.
    class Watchdog
    {
    public:
        explicit Watchdog(char const* what, uint32 seconds = 180) : _thread([this, what, seconds]
        {
            std::unique_lock<std::mutex> lock(_lock);
            if (!_cv.wait_for(lock, std::chrono::seconds(seconds), [this] { return _done; }))
            {
                std::fprintf(stderr, "WATCHDOG: '%s' did not finish within %u seconds - aborting\n", what, seconds);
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
            _cv.notify_one();
            _thread.join();
        }

    private:
        std::mutex _lock;
        std::condition_variable _cv;
        bool _done = false;
        std::thread _thread;
    };

    // Lets N threads wait for each other so that they are provably running at the same time.
    // Times out (and reports it) instead of hanging.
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

    // One executed far-spell callback. Callbacks only ever run in the serial drain, so a plain
    // vector of these (touched by the draining thread only) is enough.
    struct CallbackRun
    {
        uint32 Producer;
        uint32 Sequence;
        std::thread::id Thread;
        bool DuringMapUpdate;
        bool InFanOutContext;
        Map* MapArgument;
    };

    struct CallbackLog
    {
        std::vector<CallbackRun> Runs;
        // set by the test around Map::Update
        std::atomic<bool> InsideMapUpdate{ false };

        Map::FarSpellCallback Make(uint32 producer, uint32 sequence)
        {
            return [this, producer, sequence](Map* map)
            {
                Runs.push_back({ producer, sequence, std::this_thread::get_id(), InsideMapUpdate.load(),
                    Map::IsAnyFanOutInProgressOnThisThread(), map });
            };
        }

        // every producer's callbacks ran in the order that producer enqueued them, without gaps
        bool IsPerProducerFifo(std::map<uint32, uint32> const& expectedCounts) const
        {
            std::map<uint32, uint32> next;
            for (CallbackRun const& run : Runs)
                if (run.Sequence != next[run.Producer]++)
                    return false;

            for (auto const& [producer, count] : expectedCounts)
            {
                auto itr = next.find(producer);
                if ((itr == next.end() ? 0 : itr->second) != count)
                    return false;
            }

            return next.size() <= expectedCounts.size();
        }
    };

    // One onReady invocation of GuardAndDeferCrossPartitionPair (main thread only, see above).
    struct ReadyCall
    {
        WorldObject* A;
        WorldObject* B;
        uint32 ShardOfA;
        uint32 ShardOfB;
        bool BothInWorld;
        std::thread::id Thread;
        bool InFanOutContext;
    };

    struct ReadyLog
    {
        std::vector<ReadyCall> Calls;

        auto OnReady()
        {
            return [this](WorldObject* a, WorldObject* b)
            {
                Map* map = a->GetMap();
                Calls.push_back({ a, b, map->ShardOf(a), map->ShardOf(b), a->IsInWorld() && b->IsInWorld(), std::this_thread::get_id(),
                    Map::IsAnyFanOutInProgressOnThisThread() });
            };
        }
    };

    // The production shape of a guarded function (Unit::SetCharm, CombatManager::SetInCombatWith...):
    // it takes bypassPartitionGuard, and the deferred replay calls the same function again with
    // bypassPartitionGuard = true.
    struct GuardedOperation
    {
        uint32 Entered = 0;
        uint32 Deferred = 0;
        uint32 Applied = 0;
        uint32 AppliedWithBypass = 0;
        // safety net for the "no infinite re-defer" tests: stop recursing instead of hanging
        static constexpr uint32 MaxEntries = 64;

        bool Run(Map* map, WorldObject* a, WorldObject* b, bool bypassPartitionGuard, bool replayWithBypass = true)
        {
            if (++Entered > MaxEntries)
                return false;

            if (GuardAndDeferCrossPartitionPair(map, a, b, bypassPartitionGuard, [this, replayWithBypass](WorldObject* replayA, WorldObject* replayB)
            {
                Run(replayA->GetMap(), replayA, replayB, replayWithBypass, replayWithBypass);
            }))
            {
                ++Deferred;
                return false;
            }

            ++Applied;
            if (bypassPartitionGuard)
                ++AppliedWithBypass;
            return true;
        }
    };

    size_t StoreSize(Map& map, uint32 shard)
    {
        return map.GetObjectsStoreShard(shard).Size<GameObject>();
    }
}

// ---------------------------------------------------------------------------------------------
// Map::AddFarSpellCallback / Map::DelayedUpdate

TEST_CASE("Far callbacks: a callback enqueued on the main thread waits for DelayedUpdate and runs exactly once in FIFO order",
    "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    fixture.AddObject(fixture.ShardCenter(0), true);

    CallbackLog log;
    for (uint32 i = 0; i < 5; ++i)
        map.AddFarSpellCallback(log.Make(0, i));

    // Map::Update never drains the queue, however often it runs
    log.InsideMapUpdate = true;
    fixture.UpdateOnly();
    fixture.UpdateOnly();
    log.InsideMapUpdate = false;
    REQUIRE(log.Runs.empty());

    fixture.DelayedUpdateOnly();
    REQUIRE(log.Runs.size() == 5);
    for (uint32 i = 0; i < 5; ++i)
    {
        CAPTURE(i);
        REQUIRE(log.Runs[i].Sequence == i);
        REQUIRE(log.Runs[i].MapArgument == &map);
        REQUIRE(log.Runs[i].Thread == fixture.GetMainThread());
        REQUIRE_FALSE(log.Runs[i].InFanOutContext);
    }

    // nothing is kept: later barriers do not run them again
    fixture.DelayedUpdateOnly();
    fixture.Tick();
    REQUIRE(log.Runs.size() == 5);
    REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
}

TEST_CASE("Far callbacks: callbacks enqueued concurrently by every slot task run once each on the main thread in DelayedUpdate",
    "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("far callbacks from every shard worker");
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    uint32 const perProducer = 200;

    CallbackLog log;
    Rendezvous rendezvous(shardCount);
    std::atomic<uint32> enqueuedOnWorkers{ 0 };

    std::vector<TestWorldObject*> interior;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(shard), true);
        obj->SetUpdateHook([&, shard](TestWorldObject& self, uint32 /*diff*/)
        {
            // all slot tasks are inside Update() at the same time before anyone enqueues
            rendezvous.ArriveAndWait();
            for (uint32 i = 0; i < perProducer; ++i)
            {
                self.GetMap()->AddFarSpellCallback(log.Make(shard, i));
                ++enqueuedOnWorkers;
            }
        });
        interior.push_back(obj);
    }

    log.InsideMapUpdate = true;
    fixture.UpdateOnly();
    log.InsideMapUpdate = false;

    REQUIRE_FALSE(rendezvous.TimedOut.load());
    REQUIRE(enqueuedOnWorkers.load() == shardCount * perProducer);
    // not one callback ran during the parallel phase, the join or the serial tail
    REQUIRE(log.Runs.empty());
    REQUIRE(map.GetLastFanOutTickStats().SlotsUsed == shardCount);

    // the rendezvous proves the producers ran concurrently: distinct threads (one may be the main thread helping
    // in PartitionWorkerPool::Wait) and distinct slots
    std::set<std::thread::id> producerThreads;
    std::set<int32> producerSlots;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        REQUIRE(interior[shard]->GetLastFanOutShard() >= 0);
        producerThreads.insert(interior[shard]->GetLastUpdateThread());
        producerSlots.insert(interior[shard]->GetLastFanOutShard());
    }
    REQUIRE(producerThreads.size() == shardCount);
    REQUIRE(producerSlots.size() == shardCount);

    fixture.DelayedUpdateOnly();

    REQUIRE(map.GetLastFanOutTickStats().DeferredFromWorkers == shardCount * perProducer);
    REQUIRE(map.GetLastFanOutTickStats().DrainedCallbacks == shardCount * perProducer);
    REQUIRE(log.Runs.size() == shardCount * perProducer);
    std::map<uint32, uint32> expected;
    for (uint32 producer = 0; producer < shardCount; ++producer)
        expected[producer] = perProducer;
    REQUIRE(log.IsPerProducerFifo(expected));

    uint32 wrongThread = 0, wrongPhase = 0, wrongMap = 0, inFanOut = 0;
    for (CallbackRun const& run : log.Runs)
    {
        wrongThread += run.Thread != fixture.GetMainThread() ? 1 : 0;
        wrongPhase += run.DuringMapUpdate ? 1 : 0;
        wrongMap += run.MapArgument != &map ? 1 : 0;
        inFanOut += run.InFanOutContext ? 1 : 0;
    }
    REQUIRE(wrongThread == 0);
    REQUIRE(wrongPhase == 0);
    REQUIRE(wrongMap == 0);
    REQUIRE(inFanOut == 0);

    // exactly once: nothing left for a second barrier
    fixture.DelayedUpdateOnly();
    REQUIRE(log.Runs.size() == shardCount * perProducer);
}

TEST_CASE("Far callbacks: a thread that is not a slot task can enqueue while the slots fan out", "[partition][farcallback]")
{
    // Production shape: Spell.cpp's summon-player effect enqueues onto the TARGET's map from
    // another map's update thread. MapManager joins every map thread before any DelayedUpdate, so
    // the producer is joined here before the drain as well.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("far callbacks from a foreign thread");
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    uint32 const perProducer = 300;
    uint32 const foreignProducer = shardCount;

    CallbackLog log;
    Rendezvous rendezvous(shardCount + 1);

    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(shard), true);
        obj->SetUpdateHook([&, shard](TestWorldObject& self, uint32 /*diff*/)
        {
            rendezvous.ArriveAndWait();
            for (uint32 i = 0; i < perProducer; ++i)
                self.GetMap()->AddFarSpellCallback(log.Make(shard, i));
        });
    }

    std::thread foreign([&]
    {
        rendezvous.ArriveAndWait();
        for (uint32 i = 0; i < perProducer; ++i)
            map.AddFarSpellCallback(log.Make(foreignProducer, i));
    });

    log.InsideMapUpdate = true;
    fixture.UpdateOnly();
    log.InsideMapUpdate = false;
    foreign.join();

    REQUIRE_FALSE(rendezvous.TimedOut.load());
    REQUIRE(log.Runs.empty());

    fixture.DelayedUpdateOnly();

    REQUIRE(log.Runs.size() == (shardCount + 1) * perProducer);
    std::map<uint32, uint32> expected;
    for (uint32 producer = 0; producer <= shardCount; ++producer)
        expected[producer] = perProducer;
    REQUIRE(log.IsPerProducerFifo(expected));
    for (CallbackRun const& run : log.Runs)
    {
        if (run.Thread != fixture.GetMainThread() || run.DuringMapUpdate)
            FAIL("callback of producer " << run.Producer << " ran outside the serial drain");
    }
}

TEST_CASE("Far callbacks: a tick that does not fan out still defers callbacks to DelayedUpdate", "[partition][farcallback]")
{
    // one player required, none present: every object is updated on the calling thread
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 1);

    CallbackLog log;
    TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(2), true);
    obj->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        self.GetMap()->AddFarSpellCallback(log.Make(0, 0));
        self.GetMap()->AddFarSpellCallback(log.Make(0, 1));
    });

    log.InsideMapUpdate = true;
    fixture.UpdateOnly();
    log.InsideMapUpdate = false;
    REQUIRE(obj->GetUpdateCount() == 1);
    REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    REQUIRE(obj->GetLastUpdateThread() == fixture.GetMainThread());
    REQUIRE(log.Runs.empty());

    fixture.DelayedUpdateOnly();
    REQUIRE(log.Runs.size() == 2);
    REQUIRE(log.IsPerProducerFifo({ { 0, 2 } }));
    REQUIRE_FALSE(log.Runs[0].DuringMapUpdate);
}

TEST_CASE("Far callbacks: a callback enqueued by a callback runs in the same drain after everything already queued", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("re-entrant far callback drain");
    Map& map = fixture.GetMap();

    std::vector<std::string> order;
    map.AddFarSpellCallback([&order](Map* callbackMap)
    {
        order.push_back("first");
        callbackMap->AddFarSpellCallback([&order](Map* innerMap)
        {
            order.push_back("child of first");
            innerMap->AddFarSpellCallback([&order](Map* /*map*/) { order.push_back("grandchild of first"); });
        });
    });
    map.AddFarSpellCallback([&order](Map* callbackMap)
    {
        order.push_back("second");
        callbackMap->AddFarSpellCallback([&order](Map* /*map*/) { order.push_back("child of second"); });
    });
    map.AddFarSpellCallback([&order](Map* /*map*/) { order.push_back("third"); });

    // ONE DelayedUpdate runs the whole closure (the drain loops until the queue is empty), in
    // plain queue order: nested callbacks go to the back, they do not run inline and they are
    // not postponed to the next tick.
    fixture.DelayedUpdateOnly();
    REQUIRE(order == std::vector<std::string>{ "first", "second", "third", "child of first", "child of second", "grandchild of first" });

    REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
    fixture.DelayedUpdateOnly();
    REQUIRE(order.size() == 6);
}

TEST_CASE("Far callbacks: a long self-continuing chain completes inside one DelayedUpdate", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("far callback chain");
    Map& map = fixture.GetMap();

    // Each link enqueues the next one from inside the drain. The drain is a loop, not recursion,
    // so the depth is bounded only by the chain itself (no stack growth).
    uint32 const chainLength = 20000;
    struct Chain
    {
        uint32 Remaining;
        uint32 Ran = 0;
        uint32 MaxNesting = 0;
        uint32 Nesting = 0;

        void Step(Map* map)
        {
            ++Nesting;
            MaxNesting = std::max(MaxNesting, Nesting);
            ++Ran;
            if (--Remaining)
                map->AddFarSpellCallback([this](Map* next) { Step(next); });
            --Nesting;
        }
    } chain{ chainLength };

    map.AddFarSpellCallback([&chain](Map* callbackMap) { chain.Step(callbackMap); });
    fixture.DelayedUpdateOnly();

    REQUIRE(chain.Ran == chainLength);
    REQUIRE(chain.MaxNesting == 1);
    REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
}

TEST_CASE("Far callbacks: callbacks run before the remove list is processed in the same DelayedUpdate", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("far callbacks vs remove list");
    Map& map = fixture.GetMap();

    TestWorldObject* doomed = fixture.AddObject(fixture.ShardCenter(0), true);
    ObjectGuid doomedGuid = doomed->GetGUID();
    TestWorldObject* witness = fixture.AddObject(fixture.ShardCenter(3), true);
    ObjectGuid witnessGuid = witness->GetGUID();

    struct Observation
    {
        bool Ran = false;
        bool Alive = false;
        bool Destroyed = false;
        bool InWorld = false;
        bool ResolvableByGuid = false;
        bool InRemoveList = false;
    };
    Observation before, after;
    std::atomic<int32> hookShard{ -100 };

    auto observe = [&fixture, doomed, doomedGuid](Observation& out)
    {
        return [&fixture, &out, doomed, doomedGuid](Map* callbackMap)
        {
            out.Ran = true;
            out.Alive = fixture.IsAlive(doomedGuid);
            if (!out.Alive)
                return;

            out.Destroyed = doomed->IsDestroyedObject();
            out.InWorld = doomed->IsInWorld();
            out.ResolvableByGuid = callbackMap->GetGameObject(doomedGuid) != nullptr;
            out.InRemoveList = Access::IsInRemoveList(*callbackMap, doomed);
        };
    };

    doomed->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        Map* selfMap = self.GetMap();
        hookShard = selfMap->CurrentFanOutShardForThisMap() ? int32(*selfMap->CurrentFanOutShardForThisMap()) : -1;
        selfMap->AddFarSpellCallback(observe(before));
        selfMap->AddObjectToRemoveList(&self);
        selfMap->AddFarSpellCallback(observe(after));
    });

    fixture.UpdateOnly();
    // the object is its own slot's to remove (MP-017): the removal ran synchronously on the slot task
    REQUIRE(hookShard.load() >= 0);
    REQUIRE_FALSE(before.Ran);
    REQUIRE_FALSE(after.Ran);
    // the worker's remove request was merged into the real list at the end of Map::Update
    REQUIRE(Access::IsInRemoveList(map, doomed));
    REQUIRE(fixture.IsAlive(doomedGuid));

    fixture.DelayedUpdateOnly();

    // Both callbacks ran while the object was still valid memory (so a raw pointer captured by a
    // callback of the same tick is safe to dereference), but AddObjectToRemoveList had already
    // taken it out of the world synchronously on the worker: a GUID lookup no longer finds it,
    // whether the callback was enqueued before or after the remove request.
    for (Observation const* seen : { &before, &after })
    {
        REQUIRE(seen->Ran);
        REQUIRE(seen->Alive);
        REQUIRE(seen->Destroyed);
        REQUIRE_FALSE(seen->InWorld);
        REQUIRE_FALSE(seen->ResolvableByGuid);
        REQUIRE(seen->InRemoveList);
    }

    // ... and the delete happened later in that same DelayedUpdate
    REQUIRE_FALSE(fixture.IsAlive(doomedGuid));
    REQUIRE(Access::GetRemoveListSize(map) == 0);
    REQUIRE(fixture.IsAlive(witnessGuid));
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 1);

    fixture.Tick();
    REQUIRE(witness->GetUpdateCount() == 2);
}

TEST_CASE("Far callbacks: a removal requested by a callback is processed by the same DelayedUpdate", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* victim = fixture.AddObject(fixture.ShardCenter(1), true);
    ObjectGuid victimGuid = victim->GetGUID();
    bool resolvedInCallback = false;
    bool laterCallbackStillResolves = true;
    bool laterCallbackSeesMemory = false;

    map.AddFarSpellCallback([&, victimGuid](Map* callbackMap)
    {
        // the GUID is re-resolved at replay time, as production replays do
        if (GameObject* go = callbackMap->GetGameObject(victimGuid))
        {
            resolvedInCallback = true;
            callbackMap->AddObjectToRemoveList(go);
        }
    });
    map.AddFarSpellCallback([&, victimGuid](Map* callbackMap)
    {
        laterCallbackStillResolves = callbackMap->GetGameObject(victimGuid) != nullptr;
        laterCallbackSeesMemory = fixture.IsAlive(victimGuid);
    });

    fixture.DelayedUpdateOnly();

    REQUIRE(resolvedInCallback);
    // a later callback of the same drain no longer finds it by GUID, but it is not deleted yet
    REQUIRE_FALSE(laterCallbackStillResolves);
    REQUIRE(laterCallbackSeesMemory);
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    REQUIRE(Access::GetRemoveListSize(map) == 0);
    REQUIRE(Access::GetActiveNonPlayersSize(map) == 0);
}

TEST_CASE("Far callbacks: a deferred AddToMap replays before callbacks the same producer enqueued after it", "[partition][farcallback]")
{
    // Map::SummonCreature relies on this: when AddToMap defers, the summon initialisation is
    // queued behind AddToMap's own replay on the same queue and expects the object in world.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* summoned = nullptr;
    ObjectGuid summonedGuid;
    bool inWorldBeforeReplay = true;
    bool inWorldAfterReplay = false;
    uint32 shardAfterReplay = 99;

    {
        Access::ShardScope scope(map, 0);
        // no grid is owned by this slot (no live ownership) and the destination grid does not exist: deferred
        summoned = fixture.CreateObject(fixture.ShardCenter(1), false);
        summonedGuid = summoned->GetGUID();
        REQUIRE(map.WouldDeferAddToMapAt(summoned->GetPositionX(), summoned->GetPositionY()));

        map.AddFarSpellCallback([&, summonedGuid](Map* callbackMap) { inWorldBeforeReplay = callbackMap->GetGameObject(summonedGuid) != nullptr; });
        REQUIRE(fixture.AddToMap(summoned));
        REQUIRE_FALSE(summoned->IsInWorld());
        // MP-083: remembered until the replay
        REQUIRE(Access::IsPendingDeferredAdd(map, summoned));
        map.AddFarSpellCallback([&, summonedGuid](Map* callbackMap)
        {
            if (GameObject* go = callbackMap->GetGameObject(summonedGuid))
            {
                inWorldAfterReplay = go->IsInWorld();
                shardAfterReplay = callbackMap->ShardOf(go);
            }
        });
    }

    REQUIRE(map.GetGameObject(summonedGuid) == nullptr);
    REQUIRE(Access::DrainFarSpellCallbacks(map) == 3);

    REQUIRE_FALSE(inWorldBeforeReplay);
    REQUIRE(inWorldAfterReplay);
    REQUIRE(shardAfterReplay == 1);
    REQUIRE(summoned->IsInWorld());
    REQUIRE(StoreSize(map, 1) == 1);
    REQUIRE(Access::GetPendingDeferredAddCount(map) == 0);
}

TEST_CASE("Far callbacks: a deferred AddToMap is skipped when the object was scheduled for removal before the barrier", "[partition][farcallback]")
{
    // TempSummon::UnSummon(0) right after a deferred summon: AddObjectToRemoveList marks the
    // object destroyed, the replay must not put it into the world, the remove list deletes it.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    ObjectGuid summonedGuid;
    bool observerRan = false;
    bool aliveAtObserver = false;
    bool inWorldAtObserver = true;
    bool resolvableAtObserver = true;

    {
        Access::ShardScope scope(map, 0);
        TestWorldObject* summoned = fixture.CreateObject(fixture.ShardCenter(1), true);
        summonedGuid = summoned->GetGUID();
        REQUIRE(fixture.AddToMap(summoned));
        REQUIRE_FALSE(summoned->IsInWorld());
        REQUIRE(Access::IsPendingDeferredAdd(map, summoned));
        map.AddObjectToRemoveList(summoned);

        map.AddFarSpellCallback([&, summoned, summonedGuid](Map* callbackMap)
        {
            observerRan = true;
            aliveAtObserver = fixture.IsAlive(summonedGuid);
            if (aliveAtObserver)
                inWorldAtObserver = summoned->IsInWorld();
            resolvableAtObserver = callbackMap->GetGameObject(summonedGuid) != nullptr;
        });
    }

    // what the end of Map::Update does with the worker's remove request
    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::GetRemoveListSize(map) == 1);

    fixture.DelayedUpdateOnly();

    REQUIRE(observerRan);
    REQUIRE(aliveAtObserver);
    REQUIRE_FALSE(inWorldAtObserver);
    REQUIRE_FALSE(resolvableAtObserver);
    REQUIRE_FALSE(fixture.IsAlive(summonedGuid));
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 0);
    REQUIRE(Access::GetActiveNonPlayersSize(map) == 0);
    REQUIRE_FALSE(Access::HasObjectShardIndex(map, summonedGuid));
    // MP-083: the removal consumed the pending deferred add (no RemoveFromGrid assert, nothing left over)
    REQUIRE(Access::GetPendingDeferredAddCount(map) == 0);

    // the map keeps ticking normally afterwards
    fixture.Tick();
    fixture.Tick();
}

TEST_CASE("Far callbacks: callbacks pending when a Map is destroyed are destroyed without being run", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);

    // a raw second Map (unpartitioned: only the fixture's id is opted in), destroyed by plain
    // production teardown - no fixture code discards its queue first
    auto token = std::make_shared<int>(0);
    uint32 ran = 0;
    {
        auto raw = std::make_unique<Map>(PartitionTestMap::FirstMapId + 7, time_t(300000), 0, DIFFICULTY_NONE);
        for (uint32 i = 0; i < 3; ++i)
            raw->AddFarSpellCallback([token, &ran](Map* /*map*/) { ++ran; });
        REQUIRE(token.use_count() == 4);

        // Update does not consume them either
        raw->Update(1);
        REQUIRE(ran == 0);
        REQUIRE(token.use_count() == 4);

        raw->UnloadAll();
        REQUIRE(ran == 0);
        REQUIRE(token.use_count() == 4);
    }

    REQUIRE(ran == 0);
    // the callback objects (and what they captured) were released, not leaked
    REQUIRE(token.use_count() == 1);
}

TEST_CASE("Far callbacks: callbacks enqueued concurrently and still pending when a Map is destroyed are all released without running",
    "[partition][farcallback]")
{
    // Same production teardown as above (Map::~Map, no fixture code touches the queue; the
    // fixture's own destructor discards its map's queue by hand, so its map cannot show this),
    // but with several producers enqueueing at the same time: not one node may be lost or run.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("teardown with concurrently enqueued far callbacks");

    uint32 const producers = 4;
    uint32 const perProducer = 250;
    auto token = std::make_shared<int>(0);
    std::atomic<uint32> ran{ 0 };
    Rendezvous rendezvous(producers);
    {
        auto raw = std::make_unique<Map>(PartitionTestMap::FirstMapId + 8, time_t(300000), 0, DIFFICULTY_NONE);
        std::vector<std::thread> threads;
        for (uint32 producer = 0; producer < producers; ++producer)
        {
            threads.emplace_back([&rendezvous, &ran, map = raw.get(), token, perProducer]
            {
                rendezvous.ArriveAndWait();
                for (uint32 i = 0; i < perProducer; ++i)
                    map->AddFarSpellCallback([token, &ran](Map* /*map*/) { ++ran; });
            });
        }

        for (std::thread& thread : threads)
            thread.join();
        threads.clear();

        REQUIRE_FALSE(rendezvous.TimedOut.load());
        // every enqueued callback is held by the queue (one copy of the token each)
        REQUIRE(token.use_count() == long(1 + producers * perProducer));

        raw->Update(1);
        raw->UnloadAll();
        REQUIRE(ran.load() == 0);
        REQUIRE(token.use_count() == long(1 + producers * perProducer));
    }

    REQUIRE(ran.load() == 0);
    REQUIRE(token.use_count() == 1);
}

TEST_CASE("Far callbacks: repeated fan-out ticks deliver every worker callback exactly once in the tick that produced it",
    "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3", 0);
    Watchdog watchdog("far callback stress", 600);
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    uint32 const ticks = 100 * StressScale();
    uint32 const perProducer = 25;

    // (tick, producer) -> next expected sequence; touched by the drain (main thread) only
    struct Delivery
    {
        uint32 CurrentTick = 0;
        std::vector<uint32> NextSequence;
        uint32 Delivered = 0;
        uint32 OrderViolations = 0;
        uint32 WrongTick = 0;
        uint32 WrongThread = 0;
        uint32 NestedDelivered = 0;
    } delivery;
    delivery.NextSequence.assign(shardCount, 0);
    std::thread::id const mainThread = fixture.GetMainThread();
    // written by the main thread between ticks, read by the workers during the tick
    std::atomic<uint32> producingTick{ 0 };

    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(shard), true);
        obj->SetUpdateHook([&, shard](TestWorldObject& self, uint32 /*diff*/)
        {
            uint32 const tick = producingTick.load();
            for (uint32 i = 0; i < perProducer; ++i)
            {
                self.GetMap()->AddFarSpellCallback([&delivery, mainThread, shard, i, tick](Map* callbackMap)
                {
                    ++delivery.Delivered;
                    delivery.OrderViolations += delivery.NextSequence[shard]++ != i ? 1 : 0;
                    delivery.WrongTick += delivery.CurrentTick != tick ? 1 : 0;
                    delivery.WrongThread += std::this_thread::get_id() != mainThread ? 1 : 0;
                    // every fifth callback continues with a follow-up, as a deferred replay may
                    if (i % 5 == 0)
                        callbackMap->AddFarSpellCallback([&delivery, tick](Map* /*map*/)
                        {
                            ++delivery.NestedDelivered;
                            delivery.WrongTick += delivery.CurrentTick != tick ? 1 : 0;
                        });
                });
            }
        });
    }

    for (uint32 tick = 0; tick < ticks; ++tick)
    {
        producingTick = tick;
        delivery.CurrentTick = tick;
        delivery.NextSequence.assign(shardCount, 0);
        uint32 const deliveredBefore = delivery.Delivered;

        fixture.UpdateOnly();
        if (delivery.Delivered != deliveredBefore)
            FAIL("callbacks ran inside Map::Update in tick " << tick);

        fixture.DelayedUpdateOnly();
        if (delivery.Delivered != deliveredBefore + shardCount * perProducer)
            FAIL("tick " << tick << " delivered " << (delivery.Delivered - deliveredBefore) << " callbacks");
    }

    REQUIRE(delivery.Delivered == ticks * shardCount * perProducer);
    REQUIRE(delivery.NestedDelivered == ticks * shardCount * (perProducer / 5));
    REQUIRE(delivery.OrderViolations == 0);
    REQUIRE(delivery.WrongTick == 0);
    REQUIRE(delivery.WrongThread == 0);
    REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
}

// ---------------------------------------------------------------------------------------------
// Trinity::MapPartitioning::GuardAndDeferCrossPartitionPair

namespace
{
    using Trinity::MapPartitioning::CrossPartitionPin;

    // One onDropped invocation (main thread only): which side could not be re-resolved.
    struct DroppedLog
    {
        struct Call
        {
            WorldObject* A;
            WorldObject* B;
        };
        std::vector<Call> Calls;

        auto OnDropped()
        {
            return [this](WorldObject* a, WorldObject* b) { Calls.push_back({ a, b }); };
        }
    };

    // A live fan-out ownership over `anchors` (one component each unless close together) for single-threaded
    // guard tests; ended again on destruction. Must not be alive across a Map::Update.
    class LivePlan
    {
    public:
        LivePlan(Map& map, std::vector<WorldObject*> const& anchors) : _map(map), _slots(Access::BuildFanOutPlan(map, anchors)) { }
        ~LivePlan() { Access::EndFanOutOwnership(_map); }

        LivePlan(LivePlan const&) = delete;
        LivePlan& operator=(LivePlan const&) = delete;

        uint32 SlotOf(WorldObject const* anchor) const
        {
            for (uint32 slot = 0; slot < _slots.size(); ++slot)
                for (WorldObject const* obj : _slots[slot])
                    if (obj == anchor)
                        return slot;
            FAIL("not an anchor of this plan");
            return 0;
        }

    private:
        Map& _map;
        std::vector<std::vector<WorldObject*>> _slots;
    };
}

TEST_CASE("CrossPartitionGuard: outside a fan-out context nothing is deferred and onReady is never called", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* sameShard = fixture.AddObject(fixture.PointNearBoundary(0, 600.0f));
    TestWorldObject* otherShard = fixture.AddObject(fixture.ShardCenter(3));
    ReadyLog log;

    // off a worker nothing is cross-partition, so the caller proceeds
    REQUIRE_FALSE(map.IsCrossPartition(a, otherShard));
    REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, otherShard, false, log.OnReady()));
    REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, otherShard, a, false, log.OnReady()));
    REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, sameShard, false, log.OnReady()));
    REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, a, false, log.OnReady()));

    // not even while an ownership is live in which the partner belongs to another slot
    {
        LivePlan plan(map, { a, otherShard });
        REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, otherShard, false, log.OnReady(), CrossPartitionPin::Yes));
    }

    // "false" means "the caller does the work itself now": the helper does not call onReady, and
    // it did not touch the queue or the bookkeeping
    REQUIRE(log.Calls.empty());
    REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
    fixture.Tick();
    REQUIRE(log.Calls.empty());
    REQUIRE(map.ShardOf(a) == 0);
    REQUIRE(map.ShardOf(otherShard) == 3);
}

TEST_CASE("CrossPartitionGuard: bypassPartitionGuard never defers", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* otherSlot = fixture.AddObject(fixture.ShardCenter(1));
    TestWorldObject* unowned = fixture.AddObject(fixture.PointNearBoundary(0, 50.0f));
    ReadyLog log;

    {
        LivePlan plan(map, { a, otherSlot });
        Access::ShardScope scope(map, plan.SlotOf(a));

        // control: without bypass each of these pairs would be deferred
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(otherSlot));
        REQUIRE(map.IsUnsafeForCurrentThreadToTouch(unowned));

        REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, otherSlot, true, log.OnReady()));
        REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, otherSlot, a, true, log.OnReady()));
        REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, unowned, true, log.OnReady(), CrossPartitionPin::Yes));
        REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, otherSlot, unowned, true, log.OnReady()));
    }

    REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
    REQUIRE(log.Calls.empty());
    REQUIRE(map.ShardOf(otherSlot) == 1);
    REQUIRE(StoreSize(map, 0) == 2);
    REQUIRE(StoreSize(map, 1) == 1);
}

TEST_CASE("CrossPartitionGuard: a pair owned by the executing slot is not deferred", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    Position const center = fixture.ShardCenter(2);
    TestWorldObject* a = fixture.AddObject(center, true);
    TestWorldObject* plain = fixture.AddObject(center.GetPositionX() + 40.0f, center.GetPositionY());
    TestWorldObject* secondAnchor = fixture.AddObject(center.GetPositionX() + 300.0f, center.GetPositionY(), true);
    ReadyLog log;

    {
        LivePlan plan(map, { a, secondAnchor });
        REQUIRE(plan.SlotOf(a) == plan.SlotOf(secondAnchor));
        Access::ShardScope scope(map, plan.SlotOf(a));

        SECTION("a plain object in the slot's grids")
        {
            REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, plain, false, log.OnReady()));
            REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, plain, a, false, log.OnReady()));
            REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, a, false, log.OnReady()));
        }

        SECTION("two anchors of one component")
        {
            REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, secondAnchor, false, log.OnReady(), CrossPartitionPin::Yes));
            REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, secondAnchor, plain, false, log.OnReady()));
        }
    }

    REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
    REQUIRE(log.Calls.empty());
}

TEST_CASE("CrossPartitionGuard: a partner outside the slot defers and only CrossPartitionPin Yes pins b to the shard of a",
    "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* local = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* foreign1 = fixture.AddObject(fixture.ShardCenter(1));
    TestWorldObject* foreign1b = fixture.AddObject(fixture.PointNearBoundary(1, 700.0f));
    TestWorldObject* foreign2 = fixture.AddObject(fixture.ShardCenter(2));
    REQUIRE(StoreSize(map, 0) == 1);
    REQUIRE(StoreSize(map, 1) == 2);
    REQUIRE(StoreSize(map, 2) == 1);

    TestWorldObject* a = nullptr;
    TestWorldObject* b = nullptr;
    uint32 expectedPinnedShard = 0;

    SECTION("a is local and b is in an unowned grid")
    {
        a = local;
        b = foreign1;
        expectedPinnedShard = 0;
    }

    SECTION("a is in an unowned grid and b is local: b still follows a")
    {
        a = foreign1;
        b = local;
        expectedPinnedShard = 1;
    }

    SECTION("both in unowned grids of the same layout shard")
    {
        a = foreign1;
        b = foreign1b;
        expectedPinnedShard = 1;
    }

    SECTION("both in unowned grids of two different layout shards")
    {
        a = foreign1;
        b = foreign2;
        expectedPinnedShard = 1;
    }

    uint32 const shardOfABefore = map.ShardOf(a);
    uint32 const shardOfBBefore = map.ShardOf(b);
    Position const positionOfB = b->GetPosition();

    for (CrossPartitionPin pin : { CrossPartitionPin::No, CrossPartitionPin::Yes })
    {
        bool const pinned = pin == CrossPartitionPin::Yes;
        CAPTURE(pinned);
        ReadyLog log;
        {
            LivePlan plan(map, { local });
            Access::ShardScope scope(map, plan.SlotOf(local));
            REQUIRE(GuardAndDeferCrossPartitionPair(&map, a, b, false, log.OnReady(), pin));

            // deferred means deferred: no synchronous onReady, no bookkeeping change on the worker
            REQUIRE(log.Calls.empty());
            REQUIRE(map.ShardOf(a) == shardOfABefore);
        }

        REQUIRE(log.Calls.empty());
        REQUIRE(Access::DrainFarSpellCallbacks(map) == 1);

        REQUIRE(log.Calls.size() == 1);
        ReadyCall const& call = log.Calls[0];
        REQUIRE(call.A == a);
        REQUIRE(call.B == b);
        REQUIRE(call.BothInWorld);
        REQUIRE(call.Thread == fixture.GetMainThread());
        REQUIRE_FALSE(call.InFanOutContext);
        REQUIRE(call.ShardOfA == shardOfABefore);
        // F72: without a pin the bookkeeping stays geographic; with one, b moved to a before onReady ran
        REQUIRE(call.ShardOfB == (pinned ? expectedPinnedShard : shardOfBBefore));
        REQUIRE(map.ShardOf(a) == shardOfABefore);
        REQUIRE(map.ShardOf(b) == (pinned ? expectedPinnedShard : shardOfBBefore));

        // a pure ownership transfer at most: the position is untouched and GUID lookups keep working
        REQUIRE(b->GetPositionX() == positionOfB.GetPositionX());
        REQUIRE(b->GetPositionY() == positionOfB.GetPositionY());
        REQUIRE(map.GetGameObject(a->GetGUID()) == a);
        REQUIRE(map.GetGameObject(b->GetGUID()) == b);
        REQUIRE(map.GetObjectsStoreSize<GameObject>() == 4);
        REQUIRE_FALSE(map.IsCrossPartition(a, b));

        // exactly once
        REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
        fixture.Tick();
        REQUIRE(log.Calls.size() == 1);
    }
}

TEST_CASE("CrossPartitionGuard: grid ownership decides and not the bookkeeping shard", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* local = fixture.AddObject(fixture.ShardCenter(0));
    Position const center = fixture.ShardCenter(0);
    TestWorldObject* localPartner = fixture.AddObject(center.GetPositionX() + 30.0f, center.GetPositionY());
    TestWorldObject* foreign = fixture.AddObject(fixture.ShardCenter(1));
    map.TransferObjectToPartition<GameObject>(localPartner, 1);
    map.TransferObjectToPartition<GameObject>(foreign, 0);
    ReadyLog log;

    {
        LivePlan plan(map, { local });
        Access::ShardScope scope(map, plan.SlotOf(local));

        // bookkeeping says "shard 1", but the partner stands in this slot's grids
        REQUIRE(map.ShardOf(localPartner) == 1);
        REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, local, localPartner, false, log.OnReady()));

        // bookkeeping says "shard 0", but the partner stands in a grid this slot does not own
        REQUIRE(map.ShardOf(foreign) == 0);
        REQUIRE(GuardAndDeferCrossPartitionPair(&map, local, foreign, false, log.OnReady()));
        REQUIRE(log.Calls.empty());
    }

    // only the second call was queued; no pin requested, nothing transferred
    REQUIRE(Access::DrainFarSpellCallbacks(map) == 1);
    REQUIRE(log.Calls.size() == 1);
    REQUIRE(log.Calls[0].A == local);
    REQUIRE(log.Calls[0].B == foreign);
    REQUIRE(map.ShardOf(foreign) == 0);
    REQUIRE(map.ShardOf(localPartner) == 1);
}

TEST_CASE("CrossPartitionGuard: a partner in an unowned grid defers even inside the same layout shard", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* unowned = fixture.AddObject(fixture.PointNearBoundary(0, 50.0f));
    REQUIRE(map.ShardOf(unowned) == 0);
    ReadyLog log;

    {
        LivePlan plan(map, { a });
        Access::ShardScope scope(map, plan.SlotOf(a));

        REQUIRE(GuardAndDeferCrossPartitionPair(&map, a, unowned, false, log.OnReady()));
        REQUIRE(GuardAndDeferCrossPartitionPair(&map, unowned, a, false, log.OnReady()));
        // an unowned object is unsafe for a worker even against itself
        REQUIRE(GuardAndDeferCrossPartitionPair(&map, unowned, unowned, false, log.OnReady(), CrossPartitionPin::Yes));
        REQUIRE(log.Calls.empty());
    }

    REQUIRE(Access::DrainFarSpellCallbacks(map) == 3);
    REQUIRE(log.Calls.size() == 3);
    REQUIRE(log.Calls[0].A == a);
    REQUIRE(log.Calls[0].B == unowned);
    REQUIRE(log.Calls[1].A == unowned);
    REQUIRE(log.Calls[1].B == a);
    REQUIRE(log.Calls[2].A == unowned);
    REQUIRE(log.Calls[2].B == unowned);
    for (ReadyCall const& call : log.Calls)
    {
        REQUIRE(call.ShardOfA == 0);
        REQUIRE(call.ShardOfB == 0);
    }

    // bookkeeping already agreed: nothing to transfer
    REQUIRE(StoreSize(map, 0) == 2);
}

TEST_CASE("CrossPartitionGuard: the latched kill-switch and an unpartitioned map never defer", "[partition][farcallback]")
{
    ReadyLog log;

    SECTION("kill-switch latched for this tick")
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
        Map& map = fixture.GetMap();
        TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0));
        TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(1));

        {
            LivePlan plan(map, { a, b });
            Access::ShardScope scope(map, plan.SlotOf(a));
            Access::SetTickForceDisabled(map, true);
            REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, b, false, log.OnReady()));

            Access::SetTickForceDisabled(map, false);
            REQUIRE(GuardAndDeferCrossPartitionPair(&map, a, b, false, log.OnReady()));
        }

        REQUIRE(Access::DrainFarSpellCallbacks(map) == 1);
        REQUIRE(log.Calls.size() == 1);
    }

    SECTION("map with a single shard")
    {
        PartitionTestMap fixture(PartitionTestMap::FirstMapId, "1x1", 0);
        Map& map = fixture.GetMap();
        TestWorldObject* a = fixture.AddObject(1000.0f, 1000.0f);
        TestWorldObject* b = fixture.AddObject(-9000.0f, -9000.0f);

        {
            Access::ShardScope scope(map, 0);
            REQUIRE_FALSE(GuardAndDeferCrossPartitionPair(&map, a, b, false, log.OnReady(), CrossPartitionPin::Yes));
        }

        REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
        REQUIRE(log.Calls.empty());
    }
}

TEST_CASE("CrossPartitionGuard: F73 the replay calls onDropped instead of onReady when a side left the world", "[partition][farcallback]")
{
    // What must hold in every variant: no crash, no onReady with a stale object, exactly one onDropped naming the
    // side(s) that could not be re-resolved by GUID, no bookkeeping transfer.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(1));
    ObjectGuid aGuid = a->GetGUID();
    ObjectGuid bGuid = b->GetGUID();
    ReadyLog log;
    DroppedLog dropped;
    size_t expectedCalls = 0;
    size_t expectedDropped = 1;

    {
        // no live ownership: every object is unsafe for a worker, the pair defers
        Access::ShardScope scope(map, 0);
        REQUIRE(GuardAndDeferCrossPartitionPair(&map, a, b, false, log.OnReady(), dropped.OnDropped(), CrossPartitionPin::Yes));
    }

    auto requireDropped = [&](bool aGone, bool bGone)
    {
        REQUIRE(dropped.Calls.size() == 1);
        REQUIRE((dropped.Calls[0].A == nullptr) == aGone);
        REQUIRE((dropped.Calls[0].B == nullptr) == bGone);
        if (!aGone)
            REQUIRE(dropped.Calls[0].A == a);
        if (!bGone)
            REQUIRE(dropped.Calls[0].B == b);
    };

    SECTION("b was removed from the map but still exists")
    {
        fixture.RemoveFromMap(b);
        fixture.DelayedUpdateOnly();
        REQUIRE(log.Calls.empty());
        requireDropped(false, true);
        REQUIRE(fixture.IsAlive(bGuid));
        REQUIRE(map.ShardOf(a) == 0);
        REQUIRE(StoreSize(map, 0) == 1);
        REQUIRE(StoreSize(map, 1) == 0);
    }

    SECTION("b was deleted")
    {
        fixture.DestroyObject(b);
        fixture.DelayedUpdateOnly();
        REQUIRE(log.Calls.empty());
        requireDropped(false, true);
        REQUIRE(StoreSize(map, 0) == 1);
    }

    SECTION("a was deleted")
    {
        fixture.DestroyObject(a);
        fixture.DelayedUpdateOnly();
        REQUIRE(log.Calls.empty());
        requireDropped(true, false);
        // b was not pinned to a shard nobody asked for
        REQUIRE(map.ShardOf(b) == 1);
        REQUIRE(StoreSize(map, 1) == 1);
    }

    SECTION("b is on the remove list of the same tick")
    {
        map.AddObjectToRemoveList(b);
        REQUIRE(fixture.IsAlive(bGuid));
        // the drain runs BEFORE the remove list is processed, yet b is already out of the world
        fixture.DelayedUpdateOnly();
        REQUIRE(log.Calls.empty());
        requireDropped(false, true);
        REQUIRE_FALSE(fixture.IsAlive(bGuid));
        REQUIRE(fixture.IsAlive(aGuid));
    }

    SECTION("a is on the remove list of the same tick")
    {
        map.AddObjectToRemoveList(a);
        fixture.DelayedUpdateOnly();
        REQUIRE(log.Calls.empty());
        requireDropped(true, false);
        REQUIRE_FALSE(fixture.IsAlive(aGuid));
        REQUIRE(map.ShardOf(b) == 1);
    }

    SECTION("both sides are gone")
    {
        fixture.DestroyObject(a);
        fixture.DestroyObject(b);
        fixture.DelayedUpdateOnly();
        REQUIRE(log.Calls.empty());
        requireDropped(true, true);
        REQUIRE(map.GetObjectsStoreSize<GameObject>() == 0);
    }

    SECTION("control: b left and came back before the barrier - resolved again by GUID at its new place")
    {
        fixture.RemoveFromMap(b);
        Position elsewhere = fixture.ShardCenter(3);
        b->TeleportRaw(elsewhere.GetPositionX(), elsewhere.GetPositionY());
        REQUIRE(fixture.AddToMap(b));
        REQUIRE(map.ShardOf(b) == 3);

        fixture.DelayedUpdateOnly();
        REQUIRE(dropped.Calls.empty());
        REQUIRE(log.Calls.size() == 1);
        REQUIRE(log.Calls[0].A == a);
        REQUIRE(log.Calls[0].B == b);
        REQUIRE(log.Calls[0].BothInWorld);
        // pinned, as requested
        REQUIRE(log.Calls[0].ShardOfA == 0);
        REQUIRE(log.Calls[0].ShardOfB == 0);
        REQUIRE(StoreSize(map, 3) == 0);
        expectedCalls = 1;
        expectedDropped = 0;
    }

    // whatever happened, nothing is left behind and the map keeps ticking
    REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
    fixture.Tick();
    REQUIRE(log.Calls.size() == expectedCalls);
    REQUIRE(dropped.Calls.size() == expectedDropped);
}

TEST_CASE("CrossPartitionGuard: the replay passes through the guarded function without deferring again", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("guard replay");
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(1));
    GuardedOperation operation;

    SECTION("replay with bypassPartitionGuard = true (the documented contract)")
    {
        {
            Access::ShardScope scope(map, 0);
            REQUIRE_FALSE(operation.Run(&map, a, b, false));
        }
        REQUIRE(operation.Entered == 1);
        REQUIRE(operation.Deferred == 1);
        REQUIRE(operation.Applied == 0);

        REQUIRE(Access::DrainFarSpellCallbacks(map) == 1);
        REQUIRE(operation.Entered == 2);
        REQUIRE(operation.Deferred == 1);
        REQUIRE(operation.Applied == 1);
        REQUIRE(operation.AppliedWithBypass == 1);
    }

    SECTION("even a replay that forgets the bypass cannot loop: the serial drain has no fan-out context")
    {
        {
            Access::ShardScope scope(map, 0);
            REQUIRE_FALSE(operation.Run(&map, a, b, false, false));
        }

        REQUIRE(Access::DrainFarSpellCallbacks(map) == 1);
        REQUIRE(operation.Entered == 2);
        REQUIRE(operation.Deferred == 1);
        REQUIRE(operation.Applied == 1);
        REQUIRE(operation.AppliedWithBypass == 0);
    }

    SECTION("a pair that defers on every worker call replays exactly once per deferral")
    {
        for (uint32 round = 0; round < 5; ++round)
        {
            {
                Access::ShardScope scope(map, 2);
                REQUIRE_FALSE(operation.Run(&map, a, b, false));
            }
            REQUIRE(Access::DrainFarSpellCallbacks(map) == 1);
            REQUIRE(operation.Applied == round + 1);
        }
        REQUIRE(operation.Entered == 10);
        REQUIRE(operation.Deferred == 5);
    }

    REQUIRE(operation.Entered < GuardedOperation::MaxEntries);
    REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);
    // GuardedOperation does not ask for a pin: the bookkeeping is untouched
    REQUIRE(map.ShardOf(a) == 0);
    REQUIRE(map.ShardOf(b) == 1);
}

TEST_CASE("CrossPartitionGuard: several deferrals of one tick replay in call order", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(1));
    TestWorldObject* c = fixture.AddObject(fixture.ShardCenter(2));

    std::vector<int> order;
    std::vector<std::pair<uint32, uint32>> shards;
    auto onReady = [&](int id)
    {
        return [&order, &shards, id](WorldObject* readyA, WorldObject* readyB)
        {
            order.push_back(id);
            shards.emplace_back(readyA->GetMap()->ShardOf(readyA), readyA->GetMap()->ShardOf(readyB));
        };
    };

    bool pinned = false;
    SECTION("without a pin") { pinned = false; }
    SECTION("with CrossPartitionPin Yes every pair is co-located at replay time and transferred only once") { pinned = true; }
    CrossPartitionPin const pin = pinned ? CrossPartitionPin::Yes : CrossPartitionPin::No;

    {
        Access::ShardScope scope(map, 0);
        REQUIRE(GuardAndDeferCrossPartitionPair(&map, a, b, false, onReady(1), pin));
        REQUIRE(GuardAndDeferCrossPartitionPair(&map, a, b, false, onReady(2), pin));
        // with a pin the third pair drags c to wherever b is AT REPLAY TIME (shard 0 by then), not to the
        // shard b had when the call was deferred
        REQUIRE(GuardAndDeferCrossPartitionPair(&map, b, c, false, onReady(3), pin));
        // an lvalue callback is copied into the queue and stays usable by the caller
        auto reusable = onReady(4);
        REQUIRE(GuardAndDeferCrossPartitionPair(&map, c, a, false, reusable, pin));
        reusable(a, a);
    }
    REQUIRE(order == std::vector<int>{ 4 });
    order.clear();
    shards.clear();

    REQUIRE(Access::DrainFarSpellCallbacks(map) == 4);
    REQUIRE(order == std::vector<int>{ 1, 2, 3, 4 });
    if (pinned)
    {
        for (auto const& [shardOfA, shardOfB] : shards)
        {
            REQUIRE(shardOfA == 0);
            REQUIRE(shardOfB == 0);
        }
        REQUIRE(StoreSize(map, 0) == 3);
        REQUIRE(StoreSize(map, 1) == 0);
        REQUIRE(StoreSize(map, 2) == 0);
    }
    else
    {
        REQUIRE(shards == std::vector<std::pair<uint32, uint32>>{ { 0, 1 }, { 0, 1 }, { 1, 2 }, { 2, 0 } });
        REQUIRE(StoreSize(map, 0) == 1);
        REQUIRE(StoreSize(map, 1) == 1);
        REQUIRE(StoreSize(map, 2) == 1);
    }
}

TEST_CASE("CrossPartitionGuard: a pinned object is still removed cleanly from the shard it was pinned to", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(1), true);
    ObjectGuid bGuid = b->GetGUID();
    ReadyLog log;

    {
        Access::ShardScope scope(map, 0);
        REQUIRE(GuardAndDeferCrossPartitionPair(&map, a, b, false, log.OnReady(), CrossPartitionPin::Yes));
    }
    REQUIRE(Access::DrainFarSpellCallbacks(map) == 1);
    REQUIRE(map.ShardOf(b) == 0);
    REQUIRE(map.GetPartitionIndexForObject(b) == 1);
    REQUIRE(StoreSize(map, 0) == 2);
    REQUIRE(StoreSize(map, 1) == 0);

    map.AddObjectToRemoveList(b);
    fixture.Tick();

    REQUIRE_FALSE(fixture.IsAlive(bGuid));
    REQUIRE_FALSE(Access::HasObjectShardIndex(map, bGuid));
    REQUIRE(map.GetGameObject(bGuid) == nullptr);
    REQUIRE(StoreSize(map, 0) == 1);
    REQUIRE(StoreSize(map, 1) == 0);
    REQUIRE(Access::GetActiveNonPlayersSize(map) == 1);

    fixture.Tick();
    REQUIRE(a->GetUpdateCount() == 2);
}

TEST_CASE("MP/F72 CrossPartitionGuard: bookkeeping shard returns to the geographic shard once the deferred operation is over",
    "[partition][farcallback]")
{
    // Review finding F72 (fixed by CrossPartitionPin, default No): a deferred replay must not leave the partner with
    // ShardOf != geographic shard. Real fan-out tick: a's slot guards a "teardown" operation against b, an active
    // object in another slot, and against an inactive object next to it.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("MP/F72");
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
    Position nearB = fixture.ShardCenter(1);
    TestWorldObject* anchorB = fixture.AddObject(nearB, true);
    TestWorldObject* b = fixture.AddObject(nearB.GetPositionX() + 10.0f, nearB.GetPositionY() + 10.0f, false);

    std::atomic<int> deferredAnchor{ -1 };
    std::atomic<int> deferredPassive{ -1 };
    uint32 teardownCalls = 0;
    a->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        auto teardown = [&teardownCalls](WorldObject* /*a*/, WorldObject* /*b*/) { ++teardownCalls; };
        deferredAnchor = GuardAndDeferCrossPartitionPair(self.GetMap(), &self, anchorB, false, teardown) ? 1 : 0;
        deferredPassive = GuardAndDeferCrossPartitionPair(self.GetMap(), &self, b, false, teardown) ? 1 : 0;
    });
    fixture.Tick();
    a->SetUpdateHook({});
    REQUIRE(deferredAnchor.load() == 1);
    REQUIRE(deferredPassive.load() == 1);
    REQUIRE(teardownCalls == 2);

    for (uint32 tick = 0; tick < 10; ++tick)
        fixture.Tick();

    REQUIRE(anchorB->GetLastFanOutShard() >= 0);
    REQUIRE(b->GetLastFanOutShard() == anchorB->GetLastFanOutShard());
    CHECK(map.ShardOf(b) == map.GetPartitionIndexForObject(b));
    CHECK(map.ShardOf(anchorB) == map.GetPartitionIndexForObject(anchorB));
    CHECK(StoreSize(map, 1) == 2);
}

TEST_CASE("CrossPartitionGuard: a pin requested by a real slot task does not change who updates the pinned objects", "[partition][farcallback]")
{
    // The old design took an active object whose bookkeeping disagreed with its position off its worker (serial
    // boundary bucket) and inverted the guard's view of an inactive one (F72 consequences). Grid ownership ignores
    // the bookkeeping: both keep being updated by the slot owning their grid, and the guard answers by grid.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("pin from a real worker");
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(1), true);
    Position nearB = fixture.ShardCenter(1);
    TestWorldObject* passiveNearB = fixture.AddObject(nearB.GetPositionX() + 10.0f, nearB.GetPositionY() + 10.0f, false);

    std::atomic<int> deferredB{ -1 };
    std::atomic<int> deferredPassive{ -1 };
    uint32 readyCalls = 0;
    a->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        auto ready = [&readyCalls](WorldObject* /*a*/, WorldObject* /*b*/) { ++readyCalls; };
        deferredB = GuardAndDeferCrossPartitionPair(self.GetMap(), &self, b, false, ready, CrossPartitionPin::Yes) ? 1 : 0;
        deferredPassive = GuardAndDeferCrossPartitionPair(self.GetMap(), &self, passiveNearB, false, ready, CrossPartitionPin::Yes) ? 1 : 0;
    });

    fixture.Tick();
    a->SetUpdateHook({});

    REQUIRE(deferredB.load() == 1);
    REQUIRE(deferredPassive.load() == 1);
    REQUIRE(readyCalls == 2);
    for (TestWorldObject* pinned : { b, passiveNearB })
    {
        REQUIRE(map.ShardOf(pinned) == 0);
        REQUIRE(map.GetPartitionIndexForObject(pinned) == 1);
    }

    std::atomic<int32> passiveUnsafeForItsUpdater{ -1 };
    std::atomic<int32> passiveUnsafeForA{ -1 };
    passiveNearB->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        passiveUnsafeForItsUpdater = self.GetMap()->IsUnsafeForCurrentThreadToTouch(&self) ? 1 : 0;
    });
    a->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        passiveUnsafeForA = self.GetMap()->IsUnsafeForCurrentThreadToTouch(passiveNearB) ? 1 : 0;
    });

    for (uint32 tick = 0; tick < 5; ++tick)
    {
        fixture.Tick();
        CAPTURE(tick);
        REQUIRE(b->GetLastFanOutShard() >= 0);
        REQUIRE(a->GetLastFanOutShard() >= 0);
        REQUIRE(b->GetLastFanOutShard() != a->GetLastFanOutShard());
        REQUIRE(passiveNearB->GetLastFanOutShard() == b->GetLastFanOutShard());
        REQUIRE(passiveUnsafeForItsUpdater.load() == 0);
        REQUIRE(passiveUnsafeForA.load() == 1);
        // the pin itself persists until a kill-switch release resyncs the bookkeeping (MP-052)
        REQUIRE(map.ShardOf(b) == 0);
    }
    REQUIRE(b->GetMaxConcurrentUpdates() == 1);
    REQUIRE(passiveNearB->GetMaxConcurrentUpdates() == 1);
}

TEST_CASE("CrossPartitionGuard: on a real slot task only partners outside the slot's own grids are deferred", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("guard on a real worker");
    Map& map = fixture.GetMap();

    Position center = fixture.ShardCenter(0);
    TestWorldObject* anchor = fixture.AddObject(center, true);
    TestWorldObject* passive = fixture.AddObject(center.GetPositionX() + 10.0f, center.GetPositionY() + 10.0f, false);
    TestWorldObject* secondAnchor = fixture.AddObject(center.GetPositionX() - 20.0f, center.GetPositionY(), true);
    // inactive, near a partition line of the same layout shard, far from every anchor: nobody's grid
    TestWorldObject* unowned = fixture.AddObject(fixture.PointNearBoundary(0, 50.0f), false);
    Position foreignCenter = fixture.ShardCenter(1);
    TestWorldObject* foreign = fixture.AddObject(foreignCenter, true);
    TestWorldObject* foreignPassive = fixture.AddObject(foreignCenter.GetPositionX() + 10.0f, foreignCenter.GetPositionY() + 10.0f, false);
    REQUIRE(map.ShardOf(unowned) == 0);

    ReadyLog log;
    enum Partner { Self, Passive, SecondAnchor, Unowned, Foreign, ForeignPassive, PartnerCount };
    std::array<std::atomic<int>, PartnerCount> deferred;
    for (std::atomic<int>& value : deferred)
        value = -1;
    std::atomic<int32> anchorSlot{ -100 };

    anchor->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        Map* selfMap = self.GetMap();
        anchorSlot = selfMap->CurrentFanOutShardForThisMap() ? int32(*selfMap->CurrentFanOutShardForThisMap()) : -1;
        deferred[Self] = GuardAndDeferCrossPartitionPair(selfMap, &self, &self, false, log.OnReady()) ? 1 : 0;
        deferred[Passive] = GuardAndDeferCrossPartitionPair(selfMap, &self, passive, false, log.OnReady()) ? 1 : 0;
        deferred[SecondAnchor] = GuardAndDeferCrossPartitionPair(selfMap, &self, secondAnchor, false, log.OnReady()) ? 1 : 0;
        deferred[Unowned] = GuardAndDeferCrossPartitionPair(selfMap, &self, unowned, false, log.OnReady()) ? 1 : 0;
        deferred[Foreign] = GuardAndDeferCrossPartitionPair(selfMap, &self, foreign, false, log.OnReady()) ? 1 : 0;
        deferred[ForeignPassive] = GuardAndDeferCrossPartitionPair(selfMap, &self, foreignPassive, false, log.OnReady()) ? 1 : 0;
    });

    fixture.UpdateOnly();

    REQUIRE(anchorSlot.load() >= 0);
    REQUIRE(secondAnchor->GetLastFanOutShard() == anchorSlot.load());
    REQUIRE(foreign->GetLastFanOutShard() >= 0);
    REQUIRE(foreign->GetLastFanOutShard() != anchorSlot.load());
    REQUIRE(unowned->GetUpdateCount() == 0);

    REQUIRE(deferred[Self].load() == 0);
    REQUIRE(deferred[Passive].load() == 0);
    REQUIRE(deferred[SecondAnchor].load() == 0);
    REQUIRE(deferred[Unowned].load() == 1);
    REQUIRE(deferred[Foreign].load() == 1);
    REQUIRE(deferred[ForeignPassive].load() == 1);
    // onReady never ran on the worker or anywhere else inside Map::Update
    REQUIRE(log.Calls.empty());
    REQUIRE(map.ShardOf(foreign) == 1);

    fixture.DelayedUpdateOnly();

    REQUIRE(map.GetLastFanOutTickStats().DeferredFromWorkers == 3);
    REQUIRE(log.Calls.size() == 3);
    std::array<WorldObject*, 3> expectedPartners = { unowned, foreign, foreignPassive };
    std::array<uint32, 3> expectedPartnerShards = { 0, 1, 1 };
    for (size_t i = 0; i < log.Calls.size(); ++i)
    {
        CAPTURE(i);
        REQUIRE(log.Calls[i].A == anchor);
        REQUIRE(log.Calls[i].B == expectedPartners[i]);
        REQUIRE(log.Calls[i].Thread == fixture.GetMainThread());
        REQUIRE_FALSE(log.Calls[i].InFanOutContext);
        REQUIRE(log.Calls[i].BothInWorld);
        REQUIRE(log.Calls[i].ShardOfA == 0);
        // no pin requested: geographic bookkeeping
        REQUIRE(log.Calls[i].ShardOfB == expectedPartnerShards[i]);
    }
}

TEST_CASE("CrossPartitionGuard: every slot task defers against its neighbour concurrently and each pinned replay sees a co-located pair",
    "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("guard ring");
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();

    Rendezvous rendezvous(shardCount);
    ReadyLog log;
    std::vector<TestWorldObject*> interior;
    for (uint32 shard = 0; shard < shardCount; ++shard)
        interior.push_back(fixture.AddObject(fixture.ShardCenter(shard), true));

    std::vector<std::atomic<int>> deferred(shardCount);
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        deferred[shard] = -1;
        interior[shard]->SetUpdateHook([&, shard](TestWorldObject& self, uint32 /*diff*/)
        {
            rendezvous.ArriveAndWait();
            deferred[shard] = GuardAndDeferCrossPartitionPair(self.GetMap(), &self, interior[(shard + 1) % shardCount], false, log.OnReady(),
                CrossPartitionPin::Yes) ? 1 : 0;
        });
    }

    fixture.UpdateOnly();
    REQUIRE_FALSE(rendezvous.TimedOut.load());
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        CAPTURE(shard);
        REQUIRE(deferred[shard].load() == 1);
        REQUIRE(map.ShardOf(interior[shard]) == shard);
    }
    REQUIRE(log.Calls.empty());

    fixture.DelayedUpdateOnly();

    // The replay order across producers is whatever order the slots reached the queue in, and
    // the final bookkeeping depends on it; what holds for EVERY order is that each onReady ran
    // once, on the main thread, with its own pair already in one shard.
    REQUIRE(log.Calls.size() == shardCount);
    std::set<WorldObject*> seenA;
    for (ReadyCall const& call : log.Calls)
    {
        auto itr = std::find(interior.begin(), interior.end(), call.A);
        REQUIRE(itr != interior.end());
        uint32 const shard = uint32(std::distance(interior.begin(), itr));
        CAPTURE(shard);
        REQUIRE(seenA.insert(call.A).second);
        REQUIRE(call.B == interior[(shard + 1) % shardCount]);
        REQUIRE(call.ShardOfA == call.ShardOfB);
        REQUIRE(call.Thread == fixture.GetMainThread());
        REQUIRE_FALSE(call.InFanOutContext);
    }
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == shardCount);
    for (TestWorldObject* obj : interior)
        REQUIRE(map.GetGameObject(obj->GetGUID()) == obj);

    // next tick still updates everything exactly once, in its own slot, pinned objects included
    for (TestWorldObject* obj : interior)
        obj->SetUpdateHook({});
    fixture.Tick();
    std::set<int32> slots;
    for (TestWorldObject* obj : interior)
    {
        REQUIRE(obj->GetUpdateCount() == 2);
        REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
        slots.insert(obj->GetLastFanOutShard());
    }
    REQUIRE(slots.size() == shardCount);
}

TEST_CASE("CrossPartitionGuard: F73 a worker that defers and then schedules itself for removal gets onDropped and never onReady",
    "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Watchdog watchdog("F73 on a real worker");
    Map& map = fixture.GetMap();

    TestWorldObject* a = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* b = fixture.AddObject(fixture.ShardCenter(1), true);
    ObjectGuid aGuid = a->GetGUID();
    ReadyLog log;
    DroppedLog dropped;
    std::atomic<int> deferred{ -1 };

    a->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        deferred = GuardAndDeferCrossPartitionPair(self.GetMap(), &self, b, false, log.OnReady(), dropped.OnDropped(), CrossPartitionPin::Yes) ? 1 : 0;
        // e.g. a despawn later in the same Update(): the object leaves the world on the slot task
        self.GetMap()->AddObjectToRemoveList(&self);
    });

    fixture.Tick();

    REQUIRE(deferred.load() == 1);
    REQUIRE(log.Calls.empty());
    REQUIRE(dropped.Calls.size() == 1);
    REQUIRE(dropped.Calls[0].A == nullptr);
    REQUIRE(dropped.Calls[0].B == b);
    REQUIRE_FALSE(fixture.IsAlive(aGuid));
    // the surviving side was not re-homed
    REQUIRE(map.ShardOf(b) == 1);
    REQUIRE(StoreSize(map, 0) == 0);
    REQUIRE(StoreSize(map, 1) == 1);

    fixture.Tick();
    REQUIRE(b->GetUpdateCount() == 2);
    REQUIRE(b->GetLastFanOutShard() >= 0);
}

TEST_CASE("CrossPartitionGuard: repeated fan-out ticks replay every deferred pair exactly once", "[partition][farcallback]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3", 0);
    Watchdog watchdog("guard stress", 600);
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    uint32 const ticks = 100 * StressScale();
    uint32 const targetsPerShard = 8;

    std::vector<TestWorldObject*> anchors;
    // targets[shard] stand next to `shard`'s anchor (its slot's grids); they are the partners of the PREVIOUS
    // shard's anchor, so every guard call is against another slot
    std::vector<std::vector<TestWorldObject*>> targets(shardCount);
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        Position center = fixture.ShardCenter(shard);
        anchors.push_back(fixture.AddObject(center, true));
        for (uint32 i = 0; i < targetsPerShard; ++i)
            targets[shard].push_back(fixture.AddObject(center.GetPositionX() + 5.0f + float(i), center.GetPositionY() + 5.0f, false));
    }

    struct Totals
    {
        uint32 Ready = 0;
        uint32 NotCoLocated = 0;
        uint32 WrongThread = 0;
        uint32 WrongPair = 0;
    } totals;
    std::thread::id const mainThread = fixture.GetMainThread();
    std::atomic<uint32> deferredCount{ 0 };
    std::atomic<uint32> notDeferredCount{ 0 };

    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        anchors[shard]->SetUpdateHook([&, shard](TestWorldObject& self, uint32 /*diff*/)
        {
            uint32 const next = (shard + 1) % shardCount;
            ObjectGuid selfGuid = self.GetGUID();
            for (TestWorldObject* target : targets[next])
            {
                bool const wasDeferred = GuardAndDeferCrossPartitionPair(self.GetMap(), &self, target, false,
                    [&totals, mainThread, selfGuid, shard](WorldObject* readyA, WorldObject* readyB)
                {
                    Map* readyMap = readyA->GetMap();
                    ++totals.Ready;
                    totals.NotCoLocated += readyMap->ShardOf(readyA) != readyMap->ShardOf(readyB) ? 1 : 0;
                    totals.NotCoLocated += readyMap->ShardOf(readyB) != shard ? 1 : 0;
                    totals.WrongThread += std::this_thread::get_id() != mainThread ? 1 : 0;
                    totals.WrongPair += readyA->GetGUID() != selfGuid ? 1 : 0;
                }, CrossPartitionPin::Yes);
                ++(wasDeferred ? deferredCount : notDeferredCount);
            }
        });
    }

    for (uint32 tick = 0; tick < ticks; ++tick)
    {
        // undo the previous tick's pins on the main thread (serial phase) so that every tick
        // starts from "bookkeeping == geography"
        for (uint32 shard = 0; shard < shardCount; ++shard)
            for (TestWorldObject* target : targets[shard])
                map.ResolveCrossPartitionPair(anchors[shard], target);

        uint32 const readyBefore = totals.Ready;
        fixture.UpdateOnly();
        if (totals.Ready != readyBefore)
            FAIL("onReady ran inside Map::Update in tick " << tick);

        fixture.DelayedUpdateOnly();
        if (totals.Ready != readyBefore + shardCount * targetsPerShard)
            FAIL("tick " << tick << " replayed " << (totals.Ready - readyBefore) << " pairs");
    }

    REQUIRE(deferredCount.load() == ticks * shardCount * targetsPerShard);
    REQUIRE(notDeferredCount.load() == 0);
    REQUIRE(totals.Ready == ticks * shardCount * targetsPerShard);
    REQUIRE(totals.NotCoLocated == 0);
    REQUIRE(totals.WrongThread == 0);
    REQUIRE(totals.WrongPair == 0);
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        CAPTURE(shard);
        REQUIRE(anchors[shard]->GetUpdateCount() == ticks);
        REQUIRE(anchors[shard]->GetMaxConcurrentUpdates() == 1);
        REQUIRE(map.ShardOf(anchors[shard]) == shard);
    }
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == shardCount * (1 + targetsPerShard));
}
