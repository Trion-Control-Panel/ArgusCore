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

// Stress and protocol tests for PartitionWorkerPool, the private per-Map pool that runs the
// interior shard buckets of Map::Update's fan-out. tests/game/PartitionWorkerPool.cpp holds the
// small functional cases; this file pins what Map::Update actually relies on:
//  - WaitAll is a real join barrier (no task body is running, or still to run, when it returns),
//  - every task runs exactly once over many Submit/WaitAll rounds (lost-wakeup hunt),
//  - tasks really run in parallel, on the pool's threads only, never on the waiting thread,
//  - throwing tasks keep the pending counter balanced,
//  - construction/destruction is safe idle and busy,
//  - what happens to the task closure (copies, where and when it is destroyed).
//
// Catch2 assertions are not thread-safe: worker threads only write atomics or plain memory that
// the pool's own Submit/WaitAll ordering hands over, and every assertion runs on the main thread.
// Plain (non-atomic) memory is used on purpose wherever the pool is supposed to provide the
// happens-before edge, so a ThreadSanitizer run verifies that edge instead of the test hiding it.
//
// Iteration counts scale with the environment variable ARGUS_TEST_STRESS (integer multiplier,
// default 1) and are divided down under ThreadSanitizer.

#include "tc_catch2.h"

#include "PartitionWorkerPool.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <stdexcept>
#include <thread>
#include <vector>

#if defined(__SANITIZE_THREAD__)
#define ARGUS_POOL_TEST_TSAN 1
#elif defined(__has_feature)
#if __has_feature(thread_sanitizer)
#define ARGUS_POOL_TEST_TSAN 1
#endif
#endif

namespace
{
    using Seconds = std::chrono::seconds;

    size_t StressMultiplier()
    {
        if (char const* env = std::getenv("ARGUS_TEST_STRESS"))
        {
            long value = std::strtol(env, nullptr, 10);
            if (value > 1)
                return size_t(std::min<long>(value, 100000));
        }

        return 1;
    }

    // Scales a native default iteration count: multiplied by ARGUS_TEST_STRESS, divided by tsanDivisor
    // under ThreadSanitizer, never below 1.
    size_t Iterations(size_t nativeDefault, size_t tsanDivisor = 4)
    {
#ifdef ARGUS_POOL_TEST_TSAN
        nativeDefault = std::max<size_t>(1, nativeDefault / tsanDivisor);
#else
        (void)tsanDivisor;
#endif
        return nativeDefault * StressMultiplier();
    }

    // Last line of defence against a deadlocked pool: Catch2 has no per-test timeout and a blocked
    // WaitAll() or destructor on the main thread cannot be unwound, so on expiry this aborts the
    // process with a message (Catch2 reports the SIGABRT against the running test case).
    class Watchdog
    {
    public:
        explicit Watchdog(char const* what, Seconds limit = Seconds(120)) : _what(what), _limit(limit * StressMultiplier()), _done(false),
            _thread([this]() { Run(); }) { }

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
        void Run()
        {
            std::unique_lock<std::mutex> lock(_lock);
            if (!_condition.wait_for(lock, _limit, [this]() { return _done; }))
            {
                std::fprintf(stderr, "\nPartitionWorkerPoolStress WATCHDOG: '%s' did not finish in time - deadlock or lost wakeup, aborting\n", _what);
                std::fflush(stderr);
                std::abort();
            }
        }

        char const* _what;
        Seconds _limit;
        std::mutex _lock;
        std::condition_variable _condition;
        bool _done;
        std::thread _thread;
    };

    // Polls a condition with a deadline. Used only to wait for a state another thread is certain to
    // reach on a correct pool; returns false on timeout so the caller can fail instead of hanging.
    template <typename Predicate>
    bool WaitFor(Predicate&& predicate, Seconds timeout = Seconds(30))
    {
        auto const deadline = std::chrono::steady_clock::now() + timeout;
        while (!predicate())
        {
            if (std::chrono::steady_clock::now() > deadline)
                return predicate();

            std::this_thread::yield();
        }

        return true;
    }

    // A latch task bodies block on until the test opens it. Wait() times out (and reports it) so a
    // broken test or pool cannot park a worker forever.
    class Gate
    {
    public:
        void Open()
        {
            {
                std::lock_guard<std::mutex> lock(_lock);
                _open = true;
            }
            _condition.notify_all();
        }

        bool IsOpen()
        {
            std::lock_guard<std::mutex> lock(_lock);
            return _open;
        }

        void Wait()
        {
            std::unique_lock<std::mutex> lock(_lock);
            if (!_condition.wait_for(lock, Seconds(30), [this]() { return _open; }))
                TimedOut = true;
        }

        std::atomic<bool> TimedOut{ false };

    private:
        std::mutex _lock;
        std::condition_variable _condition;
        bool _open = false;
    };

    // Lets N task bodies prove they are inside the pool at the same time: each arrival blocks until
    // `expected` bodies have arrived. Later arrivals pass straight through.
    struct Rendezvous
    {
        explicit Rendezvous(uint32 expected) : Expected(expected) { }

        void ArriveAndWait()
        {
            ++Arrived;
            if (!WaitFor([this]() { return Arrived.load() >= Expected; }, Seconds(20)))
                TimedOut = true;
        }

        uint32 Expected;
        std::atomic<uint32> Arrived{ 0 };
        std::atomic<bool> TimedOut{ false };
    };

    struct NonStandardError
    {
        int Code;
    };

    // Bookkeeping shared by every ClosureToken of one test.
    struct ClosureStats
    {
        std::atomic<int> Live{ 0 };         // owning tokens currently alive
        std::atomic<int> Created{ 0 };      // tokens constructed from scratch
        std::atomic<int> Copies{ 0 };       // copy-constructions of an owning token
        std::atomic<int> Destroyed{ 0 };    // owning tokens destroyed
        std::function<void()> OnOwnedDestroy; // optional, runs on the destroying thread; set before the first Submit
    };

    // Captured by value in a task lambda to observe what the pool does with the closure. A moved-from
    // token owns nothing, so only real instances of the captured state are counted.
    class ClosureToken
    {
    public:
        explicit ClosureToken(ClosureStats& stats) : _stats(&stats), _owns(true)
        {
            ++_stats->Created;
            ++_stats->Live;
        }

        ClosureToken(ClosureToken const& other) : _stats(other._stats), _owns(other._owns)
        {
            if (_owns)
            {
                ++_stats->Copies;
                ++_stats->Live;
            }
        }

        ClosureToken(ClosureToken&& other) noexcept : _stats(other._stats), _owns(other._owns)
        {
            other._owns = false;
        }

        ClosureToken& operator=(ClosureToken const&) = delete;
        ClosureToken& operator=(ClosureToken&&) = delete;

        ~ClosureToken()
        {
            if (!_owns)
                return;

            if (_stats->OnOwnedDestroy)
                _stats->OnOwnedDestroy();

            ++_stats->Destroyed;
            --_stats->Live;
        }

    private:
        ClosureStats* _stats;
        bool _owns;
    };
}

// ---------------------------------------------------------------------------------------------
// WaitAll as a join barrier
// ---------------------------------------------------------------------------------------------

TEST_CASE("PartitionWorkerPool stress: WaitAll with nothing pending returns immediately", "[partition][pool]")
{
    Watchdog watchdog("WaitAll with nothing pending");

    PartitionWorkerPool pool(3);
    REQUIRE(pool.GetThreadCount() == 3);

    // fresh pool, never used
    for (int i = 0; i < 1000; ++i)
        pool.WaitAll();

    // and again once the pending counter has gone up and back down to zero
    std::atomic<int> ran{ 0 };
    pool.Submit([&ran]() { ++ran; });
    pool.WaitAll();
    for (int i = 0; i < 1000; ++i)
        pool.WaitAll();

    REQUIRE(ran.load() == 1);
}

TEST_CASE("PartitionWorkerPool stress: WaitAll does not return while a task body is still blocked", "[partition][pool]")
{
    // Map::Update drains the per-shard deferred buffers and runs the boundary bucket right after
    // WaitAll(), so WaitAll returning with a body still in flight would be a data race on the Map.
    // Every body blocks on a gate that a separate thread opens only once all workers are parked
    // in a body and the main thread has announced it is about to wait. Whatever the scheduling,
    // WaitAll returning before all bodies ran to their last statement is a failure. Every other
    // body leaves by throwing, so the barrier is checked for the catch path of WorkerThread too.
    Watchdog watchdog("WaitAll join barrier");

    size_t const rounds = Iterations(500);

    for (uint32 threads : { 1u, 2u, 4u })
    {
        PartitionWorkerPool pool(threads);
        uint32 const tasks = threads * 2;

        size_t earlyReturns = 0;
        size_t returnsWithGateClosed = 0;
        size_t wrongResults = 0;
        size_t timeouts = 0;

        for (size_t round = 0; round < rounds; ++round)
        {
            Gate gate;
            std::atomic<uint32> started{ 0 };
            std::atomic<uint32> finished{ 0 };
            std::atomic<bool> mainAboutToWait{ false };
            std::vector<uint32> results(tasks, 0); // plain memory, handed over by WaitAll

            for (uint32 i = 0; i < tasks; ++i)
            {
                pool.Submit([&gate, &started, &finished, &results, i, round]()
                {
                    ++started;
                    gate.Wait();
                    // keep the body alive a little after the gate so an early WaitAll return has room to show
                    for (int spin = 0; spin < 4; ++spin)
                        std::this_thread::yield();
                    results[i] = uint32(round) + 1;
                    ++finished;
                    if (i % 2)
                        throw NonStandardError{ int(i) };
                });
            }

            bool releaserTimedOut = false;
            std::thread releaser([&]()
            {
                // all `threads` workers are inside a body and the main thread is at (or in) WaitAll
                if (!WaitFor([&]() { return started.load() >= threads && mainAboutToWait.load(); }))
                    releaserTimedOut = true;
                for (int spin = 0; spin < 8; ++spin)
                    std::this_thread::yield();
                gate.Open();
            });

            mainAboutToWait = true;
            pool.WaitAll();
            uint32 const finishedAtReturn = finished.load();
            bool const gateOpenAtReturn = gate.IsOpen();
            releaser.join();

            if (finishedAtReturn != tasks)
                ++earlyReturns;
            if (!gateOpenAtReturn)
                ++returnsWithGateClosed;
            if (releaserTimedOut || gate.TimedOut.load())
                ++timeouts;
            for (uint32 i = 0; i < tasks; ++i)
                if (results[i] != uint32(round) + 1)
                    ++wrongResults;
        }

        CAPTURE(threads, rounds);
        REQUIRE(timeouts == 0);
        REQUIRE(returnsWithGateClosed == 0);
        REQUIRE(earlyReturns == 0);
        REQUIRE(wrongResults == 0);
    }
}

TEST_CASE("PartitionWorkerPool stress: every concurrent WaitAll caller is woken when the last task finishes", "[partition][pool]")
{
    // WorkerThread uses notify_all on the shared condition; with notify_one only one of the
    // waiters would be woken by the final decrement and the others would sleep on. The main thread
    // therefore does not wait itself: it gives the waiters a deadline, and if some are still asleep
    // it records the failure and then pumps no-op tasks (each completion signals the condition
    // again) so the stuck waiters can be joined and the case fails normally instead of hanging.
    Watchdog watchdog("concurrent WaitAll callers");

    constexpr uint32 threads = 2;
    constexpr uint32 tasks = 6;
    constexpr uint32 waiters = 3;

    PartitionWorkerPool pool(threads);
    Gate gate;
    std::atomic<uint32> started{ 0 };
    std::atomic<uint32> finished{ 0 };
    std::atomic<uint32> waitersEntering{ 0 };
    std::atomic<uint32> waitersSawAllFinished{ 0 };
    std::atomic<uint32> waitersReturned{ 0 };

    for (uint32 i = 0; i < tasks; ++i)
    {
        pool.Submit([&]()
        {
            ++started;
            gate.Wait();
            ++finished;
        });
    }

    std::vector<std::thread> waiterThreads;
    for (uint32 i = 0; i < waiters; ++i)
    {
        waiterThreads.emplace_back([&]()
        {
            ++waitersEntering;
            pool.WaitAll();
            if (finished.load() == tasks)
                ++waitersSawAllFinished;
            ++waitersReturned;
        });
    }

    REQUIRE(WaitFor([&]() { return started.load() >= threads && waitersEntering.load() == waiters; }));
    for (int spin = 0; spin < 16; ++spin)
        std::this_thread::yield();

    // nothing can have completed: both workers are parked on the gate
    REQUIRE(finished.load() == 0);
    REQUIRE(waitersReturned.load() == 0);

    gate.Open();

    bool const allWokenByLastTask = WaitFor([&]() { return waitersReturned.load() == waiters; }, Seconds(10));
    uint32 const wokenByLastTask = waitersReturned.load();

    // recovery only (never needed on a correct pool); if even this fails the join below trips the watchdog
    for (int pump = 0; pump < 1000 && waitersReturned.load() != waiters; ++pump)
    {
        pool.Submit([]() { });
        WaitFor([&]() { return waitersReturned.load() == waiters; }, Seconds(1));
    }

    for (std::thread& thread : waiterThreads)
        thread.join();
    pool.WaitAll();

    CAPTURE(wokenByLastTask);
    REQUIRE_FALSE(gate.TimedOut.load());
    REQUIRE(allWokenByLastTask);
    REQUIRE(finished.load() == tasks);
    REQUIRE(waitersReturned.load() == waiters);
    // a waiter that returned saw every body finished, not just "some task completed"
    REQUIRE(waitersSawAllFinished.load() == waiters);
}

// ---------------------------------------------------------------------------------------------
// Exactly-once execution
// ---------------------------------------------------------------------------------------------

TEST_CASE("PartitionWorkerPool stress: every task runs exactly once over many Submit and WaitAll rounds", "[partition][pool][stress]")
{
    // Lost-wakeup hunt. Tiny tasks and tiny rounds (0..2*threads tasks, including empty rounds and
    // single-task rounds) maximise the number of sleep/wake transitions on both condition
    // variables (queue side and pending-counter side). The slots are plain memory: a task executed
    // twice, a task still running after WaitAll, or a missing happens-before edge is a TSan report
    // as well as a wrong count.
    Watchdog watchdog("exactly-once rounds");

    size_t const rounds = Iterations(20000);

    for (uint32 threads : { 1u, 2u, 3u, 4u, 8u, 16u })
    {
        PartitionWorkerPool pool(threads);
        std::mt19937 rng(0xA5C0DEu + threads);

        uint32 const maxTasks = threads * 2;
        std::vector<uint32> slots(maxTasks, 0);
        std::atomic<uint64> executed{ 0 };
        uint64 submitted = 0;
        size_t badSlots = 0;
        size_t badTotals = 0;
        size_t emptyRounds = 0;

        for (size_t round = 0; round < rounds; ++round)
        {
            uint32 const tasks = rng() % (maxTasks + 1);
            if (!tasks)
                ++emptyRounds;

            for (uint32 i = 0; i < tasks; ++i)
            {
                slots[i] = 0;
                pool.Submit([&slots, &executed, i]()
                {
                    ++slots[i];
                    executed.fetch_add(1, std::memory_order_relaxed);
                });
            }
            submitted += tasks;

            pool.WaitAll();

            for (uint32 i = 0; i < tasks; ++i)
                if (slots[i] != 1)
                    ++badSlots;
            if (executed.load() != submitted)
                ++badTotals;
        }

        CAPTURE(threads, rounds, submitted, emptyRounds);
        REQUIRE(badSlots == 0);
        REQUIRE(badTotals == 0);
        REQUIRE(executed.load() == submitted);
        REQUIRE(pool.GetThreadCount() == threads);
    }
}

TEST_CASE("PartitionWorkerPool stress: one large round with far more tasks than threads runs each task once", "[partition][pool][stress]")
{
    Watchdog watchdog("large round");

    constexpr uint32 threads = 4;
    size_t const tasks = Iterations(200000);

    PartitionWorkerPool pool(threads);
    std::vector<uint32> slots(tasks, 0);
    std::atomic<uint32> inFlight{ 0 };
    std::atomic<uint32> maxInFlight{ 0 };

    for (size_t i = 0; i < tasks; ++i)
    {
        pool.Submit([&slots, &inFlight, &maxInFlight, i]()
        {
            uint32 const now = ++inFlight;
            uint32 seen = maxInFlight.load();
            while (seen < now && !maxInFlight.compare_exchange_weak(seen, now))
            {
            }
            ++slots[i];
            --inFlight;
        });
    }

    pool.WaitAll();

    size_t badSlots = 0;
    for (size_t i = 0; i < tasks; ++i)
        if (slots[i] != 1)
            ++badSlots;

    REQUIRE(badSlots == 0);
    REQUIRE(inFlight.load() == 0);
    // never more bodies in flight than the pool has threads (nothing runs on an extra thread)
    REQUIRE(maxInFlight.load() >= 1);
    REQUIRE(maxInFlight.load() <= threads);
}

TEST_CASE("PartitionWorkerPool stress: a single-thread pool runs tasks in submission order", "[partition][pool]")
{
    // ProducerConsumerQueue is FIFO and one worker drains it, so a one-shard-wide pool is strictly
    // ordered. The teardown test below relies on the same property.
    Watchdog watchdog("FIFO order");

    PartitionWorkerPool pool(1);
    std::vector<uint32> order; // plain: written by the single worker only, read after WaitAll

    constexpr uint32 tasks = 2000;
    for (int round = 0; round < 3; ++round)
    {
        order.clear();
        for (uint32 i = 0; i < tasks; ++i)
            pool.Submit([&order, i]() { order.push_back(i); });
        pool.WaitAll();

        REQUIRE(order.size() == tasks);
        bool inOrder = true;
        for (uint32 i = 0; i < tasks; ++i)
            inOrder = inOrder && order[i] == i;
        REQUIRE(inOrder);
    }
}

TEST_CASE("PartitionWorkerPool stress: concurrent producers lose no task", "[partition][pool][stress]")
{
    // The header only promises Submit from the thread that later calls WaitAll (Map::Update), but
    // Submit bumps the pending counter and pushes under the pool lock, so producers on several
    // threads must not lose or duplicate a task either. WaitAll is called once every producer has
    // been joined.
    Watchdog watchdog("multi-producer Submit");

    constexpr uint32 producers = 4;
    size_t const perProducer = Iterations(20000);

    PartitionWorkerPool pool(4);
    std::vector<uint32> slots(producers * perProducer, 0);
    std::atomic<uint64> executed{ 0 };
    Rendezvous startLine(producers);

    std::vector<std::thread> producerThreads;
    for (uint32 p = 0; p < producers; ++p)
    {
        producerThreads.emplace_back([&, p]()
        {
            startLine.ArriveAndWait();
            for (size_t i = 0; i < perProducer; ++i)
            {
                size_t const slot = p * perProducer + i;
                pool.Submit([&slots, &executed, slot]()
                {
                    ++slots[slot];
                    executed.fetch_add(1, std::memory_order_relaxed);
                });
            }
        });
    }

    for (std::thread& thread : producerThreads)
        thread.join();
    pool.WaitAll();

    size_t badSlots = 0;
    for (uint32 slot : slots)
        if (slot != 1)
            ++badSlots;

    REQUIRE_FALSE(startLine.TimedOut.load());
    REQUIRE(badSlots == 0);
    REQUIRE(executed.load() == uint64(producers) * perProducer);
}

// ---------------------------------------------------------------------------------------------
// Real concurrency
// ---------------------------------------------------------------------------------------------

TEST_CASE("PartitionWorkerPool stress: N tasks are inside their bodies at the same time on N distinct pool threads", "[partition][pool]")
{
    // The first N bodies block until N have arrived, which is only possible if the pool really runs
    // N tasks in parallel. 3N tasks are submitted so the same threads are then reused.
    Watchdog watchdog("rendezvous concurrency");

    std::thread::id const mainThread = std::this_thread::get_id();

    for (uint32 threads : { 2u, 4u, 8u })
    {
        PartitionWorkerPool pool(threads);
        uint32 const tasks = threads * 3;

        Rendezvous rendezvous(threads);
        std::atomic<uint32> inFlight{ 0 };
        std::atomic<uint32> maxInFlight{ 0 };
        std::vector<std::thread::id> taskThread(tasks); // plain, one slot per task

        for (uint32 i = 0; i < tasks; ++i)
        {
            pool.Submit([&, i]()
            {
                uint32 const now = ++inFlight;
                uint32 seen = maxInFlight.load();
                while (seen < now && !maxInFlight.compare_exchange_weak(seen, now))
                {
                }
                taskThread[i] = std::this_thread::get_id();
                rendezvous.ArriveAndWait();
                --inFlight;
            });
        }

        pool.WaitAll();

        std::set<std::thread::id> distinct(taskThread.begin(), taskThread.end());

        CAPTURE(threads);
        REQUIRE_FALSE(rendezvous.TimedOut.load());
        REQUIRE(rendezvous.Arrived.load() == tasks);
        REQUIRE(inFlight.load() == 0);
        // exactly N: all N threads were parked in the rendezvous at once, and there is no N+1th
        REQUIRE(maxInFlight.load() == threads);
        REQUIRE(distinct.size() == threads);
        // the thread blocked in WaitAll never helps out by running tasks itself (Map::Update relies
        // on that: the map thread must never carry a fan-out shard context)
        REQUIRE(distinct.count(mainThread) == 0);
        REQUIRE(distinct.count(std::thread::id()) == 0);
    }
}

// ---------------------------------------------------------------------------------------------
// Reuse across ticks, in the shape Map::Update uses the pool
// ---------------------------------------------------------------------------------------------

TEST_CASE("PartitionWorkerPool stress: one pool is reused for thousands of ticks in the Map Update shape", "[partition][pool][stress]")
{
    // Mirrors Map.cpp's fan-out block: one pool sized to the shard count, per tick at most one task
    // per non-empty shard, each task capturing its bucket by value (moved in) and writing only its
    // own shard's output; after WaitAll the calling thread drains every output serially. All
    // buffers are plain memory, so TSan checks both hand-over directions (main -> worker through
    // Submit, worker -> main through WaitAll) on every tick.
    Watchdog watchdog("pool reuse across ticks");

    constexpr uint32 shards = 8;
    size_t const ticks = Iterations(20000);

    std::thread::id const mainThread = std::this_thread::get_id();
    PartitionWorkerPool pool(shards);
    std::mt19937 rng(0xC0FFEEu);

    std::vector<std::vector<uint32>> shardOutput(shards);
    std::vector<std::thread::id> shardThread(shards);
    std::set<std::thread::id> workerThreads;

    uint64 expectedSum = 0;
    uint64 drainedSum = 0;
    uint64 expectedCount = 0;
    uint64 drainedCount = 0;
    size_t wrongShardOutputs = 0;
    size_t emptyTicks = 0;
    uint32 nextObject = 1;

    for (size_t tick = 0; tick < ticks; ++tick)
    {
        std::vector<std::vector<uint32>> buckets(shards);
        std::vector<size_t> bucketSize(shards, 0);
        bool anySubmitted = false;

        for (uint32 shard = 0; shard < shards; ++shard)
        {
            // roughly a third of the shards have no interior object on a given tick
            uint32 const count = (rng() % 3 == 0) ? 0 : (1 + rng() % 12);
            for (uint32 i = 0; i < count; ++i)
            {
                buckets[shard].push_back(nextObject);
                expectedSum += nextObject;
                ++nextObject;
            }
            bucketSize[shard] = count;
            expectedCount += count;
        }

        for (uint32 shard = 0; shard < shards; ++shard)
        {
            if (buckets[shard].empty())
                continue;

            anySubmitted = true;
            pool.Submit([shard, objects = std::move(buckets[shard]), &shardOutput, &shardThread]()
            {
                shardThread[shard] = std::this_thread::get_id();
                for (uint32 object : objects)
                    shardOutput[shard].push_back(object);
            });
        }
        pool.WaitAll();

        if (!anySubmitted)
            ++emptyTicks;

        // serial drain on the calling thread, like DrainDeferredBuffers
        for (uint32 shard = 0; shard < shards; ++shard)
        {
            if (shardOutput[shard].size() != bucketSize[shard])
                ++wrongShardOutputs;

            for (uint32 object : shardOutput[shard])
                drainedSum += object;
            drainedCount += shardOutput[shard].size();
            shardOutput[shard].clear();

            if (bucketSize[shard])
                workerThreads.insert(shardThread[shard]);
        }
    }

    CAPTURE(ticks, emptyTicks);
    REQUIRE(wrongShardOutputs == 0);
    REQUIRE(drainedCount == expectedCount);
    REQUIRE(drainedSum == expectedSum);
    // no thread churn: over the whole run only the pool's own threads ever executed a task
    REQUIRE(pool.GetThreadCount() == shards);
    REQUIRE(workerThreads.size() >= 1);
    REQUIRE(workerThreads.size() <= shards);
    REQUIRE(workerThreads.count(mainThread) == 0);
}

// ---------------------------------------------------------------------------------------------
// Throwing tasks
// ---------------------------------------------------------------------------------------------

TEST_CASE("PartitionWorkerPool stress: throwing tasks under load neither hang WaitAll nor lose other tasks", "[partition][pool][stress]")
{
    // The pending counter must be released on every exit path of a task: normal return,
    // std::exception, an int, and a class type unrelated to std::exception. Each task mutates its
    // slot BEFORE throwing, so a throwing task still counts as executed exactly once.
    Watchdog watchdog("throwing tasks under load");

    size_t const rounds = Iterations(2000);

    for (uint32 threads : { 1u, 4u })
    {
        PartitionWorkerPool pool(threads);
        std::mt19937 rng(0xBADF00Du + threads);

        uint32 const tasks = threads * 4;
        std::vector<uint32> slots(tasks, 0);
        std::atomic<uint64> completedNormally{ 0 };
        uint64 expectedNormal = 0;
        uint64 thrown = 0;
        size_t badSlots = 0;
        size_t badNormalCounts = 0;

        for (size_t round = 0; round < rounds; ++round)
        {
            // 0%, ~50% or 100% throwers, rotating
            uint32 const throwPercent = (round % 3) * 50;

            for (uint32 i = 0; i < tasks; ++i)
            {
                slots[i] = 0;
                uint32 const kind = (rng() % 100 < throwPercent) ? (1 + rng() % 3) : 0;
                if (kind)
                    ++thrown;
                else
                    ++expectedNormal;

                pool.Submit([&slots, &completedNormally, i, kind]()
                {
                    ++slots[i];
                    switch (kind)
                    {
                        case 1:
                            throw std::runtime_error("deliberate test exception");
                        case 2:
                            throw 42;
                        case 3:
                            throw NonStandardError{ 7 };
                        default:
                            break;
                    }
                    completedNormally.fetch_add(1, std::memory_order_relaxed);
                });
            }

            pool.WaitAll();

            for (uint32 i = 0; i < tasks; ++i)
                if (slots[i] != 1)
                    ++badSlots;
            if (completedNormally.load() != expectedNormal)
                ++badNormalCounts;
        }

        CAPTURE(threads, rounds, thrown, expectedNormal);
        REQUIRE(thrown > 0);
        REQUIRE(badSlots == 0);
        REQUIRE(badNormalCounts == 0);

        // still fully usable afterwards
        std::atomic<uint32> after{ 0 };
        for (uint32 i = 0; i < tasks; ++i)
            pool.Submit([&after]() { ++after; });
        pool.WaitAll();
        REQUIRE(after.load() == tasks);
        REQUIRE(pool.GetThreadCount() == threads);
    }
}

TEST_CASE("PartitionWorkerPool stress: all workers throwing at the same instant leaves the pool intact", "[partition][pool]")
{
    // Every pool thread is inside a body simultaneously (rendezvous), then each throws a different
    // kind of exception. No worker thread may die: the next round needs all of them at once again.
    Watchdog watchdog("simultaneous throwers");

    constexpr uint32 threads = 6;
    size_t const rounds = Iterations(200);

    PartitionWorkerPool pool(threads);
    size_t rendezvousTimeouts = 0;
    size_t badArrivals = 0;
    size_t badThreadSets = 0;

    for (size_t round = 0; round < rounds; ++round)
    {
        Rendezvous rendezvous(threads);
        std::vector<std::thread::id> taskThread(threads);

        for (uint32 i = 0; i < threads; ++i)
        {
            pool.Submit([&rendezvous, &taskThread, i]()
            {
                taskThread[i] = std::this_thread::get_id();
                rendezvous.ArriveAndWait();
                switch (i % 3)
                {
                    case 0:
                        throw std::logic_error("deliberate simultaneous test exception");
                    case 1:
                        throw NonStandardError{ int(i) };
                    default:
                        throw "deliberate string literal exception";
                }
            });
        }
        pool.WaitAll();

        if (rendezvous.TimedOut.load())
            ++rendezvousTimeouts;
        if (rendezvous.Arrived.load() != threads)
            ++badArrivals;
        // a rendezvous of `threads` bodies needs every pool thread alive, round after round
        if (std::set<std::thread::id>(taskThread.begin(), taskThread.end()).size() != threads)
            ++badThreadSets;
    }

    CAPTURE(rounds);
    REQUIRE(rendezvousTimeouts == 0);
    REQUIRE(badArrivals == 0);
    REQUIRE(badThreadSets == 0);
    REQUIRE(pool.GetThreadCount() == threads);
}

// ---------------------------------------------------------------------------------------------
// Construction / destruction
// ---------------------------------------------------------------------------------------------

TEST_CASE("PartitionWorkerPool stress: idle construct and destroy churn never hangs", "[partition][pool][stress]")
{
    // Destroying a pool whose workers may not even have reached their first WaitAndPop yet: the
    // queue's shutdown flag is checked before sleeping, so a Cancel that wins that race must still
    // terminate every worker. A hang trips the watchdog.
    Watchdog watchdog("idle construct/destroy churn");

    size_t const iterations = Iterations(4000);
    size_t threadsCreated = 0;
    size_t expectedThreads = 0;

    for (size_t i = 0; i < iterations; ++i)
    {
        size_t const threads = 1 + i % 8;
        expectedThreads += threads;

        PartitionWorkerPool pool(threads);
        threadsCreated += pool.GetThreadCount();

        // every third pool also takes a WaitAll on the never-used counter before dying
        if (i % 3 == 0)
            pool.WaitAll();
    }

    REQUIRE(threadsCreated == expectedThreads);
}

TEST_CASE("PartitionWorkerPool stress: destroying a busy pool runs each task at most once and nothing after the destructor returns",
    "[partition][pool][stress]")
{
    // Current teardown semantics: the destructor sets the cancel token, waits for the pending
    // counter, cancels the queue and joins. A task dequeued after the token is set is counted as
    // done WITHOUT being executed, so destroying a pool with queued work may drop tasks:
    // executed <= submitted, never more, never twice. Once the destructor has returned every
    // thread is joined, so no body can observe poolDestroyed == true, and every task closure
    // (executed or skipped) has been released.
    Watchdog watchdog("busy construct/destroy churn");

    size_t const iterations = Iterations(3000);
    std::mt19937 rng(0xD15EA5Eu);

    uint64 totalSubmitted = 0;
    uint64 totalExecuted = 0;
    size_t slotsRunTwice = 0;
    size_t executedMismatches = 0;
    size_t executedOverSubmitted = 0;
    size_t leakedClosures = 0;
    size_t closureCountMismatches = 0;
    std::atomic<uint32> bodiesAfterDestructor{ 0 };

    for (size_t iteration = 0; iteration < iterations; ++iteration)
    {
        uint32 const threads = 1 + rng() % 6;
        uint32 const tasks = rng() % 65;

        ClosureStats stats;
        std::atomic<bool> poolDestroyed{ false };
        std::atomic<uint32> executed{ 0 };
        std::vector<std::atomic<uint32>> slots(tasks);
        for (std::atomic<uint32>& slot : slots)
            slot = 0;

        {
            PartitionWorkerPool pool(threads);
            for (uint32 i = 0; i < tasks; ++i)
            {
                bool const throws = rng() % 8 == 0;
                pool.Submit([token = ClosureToken(stats), &poolDestroyed, &bodiesAfterDestructor, &executed, &slots, i, throws]()
                {
                    if (poolDestroyed.load())
                        ++bodiesAfterDestructor;
                    ++slots[i];
                    ++executed;
                    if (throws)
                        throw NonStandardError{ int(i) };
                });
            }

            // half the pools are destroyed with the queue still full, half after a proper WaitAll
            if (iteration % 2 == 1)
            {
                pool.WaitAll();
                if (executed.load() != tasks)
                    ++executedMismatches;
            }
        }
        poolDestroyed = true;

        uint32 const executedAtDestruction = executed.load();
        uint32 slotSum = 0;
        for (std::atomic<uint32>& slot : slots)
        {
            if (slot.load() > 1)
                ++slotsRunTwice;
            slotSum += slot.load();
        }

        if (slotSum != executedAtDestruction)
            ++executedMismatches;
        if (executedAtDestruction > tasks)
            ++executedOverSubmitted;
        if (stats.Live.load() != 0)
            ++leakedClosures;
        if (stats.Created.load() != int(tasks) || stats.Destroyed.load() != stats.Created.load() + stats.Copies.load())
            ++closureCountMismatches;

        totalSubmitted += tasks;
        totalExecuted += executedAtDestruction;
    }

    CAPTURE(iterations, totalSubmitted, totalExecuted);
    REQUIRE(bodiesAfterDestructor.load() == 0);
    REQUIRE(slotsRunTwice == 0);
    REQUIRE(executedMismatches == 0);
    REQUIRE(executedOverSubmitted == 0);
    REQUIRE(totalExecuted <= totalSubmitted);
    REQUIRE(leakedClosures == 0);
    REQUIRE(closureCountMismatches == 0);
}

TEST_CASE("PartitionWorkerPool stress: the destructor waits for the in-flight body and a single-thread pool only drops a queue suffix",
    "[partition][pool]")
{
    // One worker is parked inside task 0 while 100 more tasks sit in the queue and another thread
    // runs the pool destructor. The destructor must not return while that body is blocked. Because
    // a single worker dequeues in FIFO order and the cancel token never goes back to false, the
    // tasks that did execute must be an unbroken prefix 0..k-1 of the submission order; whatever
    // was still queued when the token was observed is skipped (current semantics, see above).
    Watchdog watchdog("destructor waits for in-flight body");

    constexpr uint32 queued = 100;

    Gate gate;
    std::atomic<bool> firstBodyStarted{ false };
    std::atomic<bool> firstBodyFinished{ false };
    std::atomic<bool> destructorReturned{ false };
    std::atomic<bool> bodyEndSawDestructorReturned{ false };
    std::vector<uint32> order; // plain: single worker writes, read after the destroyer thread is joined

    auto pool = std::make_unique<PartitionWorkerPool>(1);
    pool->Submit([&]()
    {
        firstBodyStarted = true;
        gate.Wait();
        if (destructorReturned.load())
            bodyEndSawDestructorReturned = true;
        order.push_back(0);
        firstBodyFinished = true;
    });
    for (uint32 i = 1; i <= queued; ++i)
        pool->Submit([&order, i]() { order.push_back(i); });

    REQUIRE(WaitFor([&]() { return firstBodyStarted.load(); }));

    std::atomic<bool> destroyerStarted{ false };
    std::thread destroyer([&]()
    {
        destroyerStarted = true;
        pool.reset();
        destructorReturned = true;
    });

    // Give the destructor every chance to return early (it must not): wait for the destroyer thread
    // to be running, then keep yielding. A correct pool cannot set the flag while the gate is shut.
    REQUIRE(WaitFor([&]() { return destroyerStarted.load(); }));
    for (int spin = 0; spin < 2000 && !destructorReturned.load(); ++spin)
        std::this_thread::yield();
    bool const returnedWhileBodyBlocked = destructorReturned.load();

    gate.Open();
    destroyer.join();

    REQUIRE_FALSE(gate.TimedOut.load());
    REQUIRE_FALSE(returnedWhileBodyBlocked);
    REQUIRE_FALSE(bodyEndSawDestructorReturned.load());
    REQUIRE(destructorReturned.load());
    REQUIRE(firstBodyFinished.load());

    // task 0 was already running, so it always completes; the rest is a FIFO prefix
    REQUIRE(order.size() >= 1);
    REQUIRE(order.size() <= queued + 1);
    bool isPrefix = true;
    for (size_t i = 0; i < order.size(); ++i)
        isPrefix = isPrefix && order[i] == uint32(i);
    REQUIRE(isPrefix);
}

TEST_CASE("PartitionWorkerPool stress: the destructor waits for every in-flight body on a multi-thread pool", "[partition][pool]")
{
    // All four workers are parked inside a body at once (rendezvous, then a gate) with more work
    // queued behind them while another thread destroys the pool. The destructor may drop what is
    // still queued, but it must not return before each of the four in-flight bodies has run to its
    // end, and nothing may run once it has returned.
    Watchdog watchdog("destructor waits for all in-flight bodies");

    constexpr uint32 threads = 4;
    constexpr uint32 queued = 64;

    Gate gate;
    Rendezvous allParked(threads);
    std::atomic<uint32> executed{ 0 };
    std::atomic<uint32> finished{ 0 };
    std::atomic<uint32> inFlightFinished{ 0 };
    std::atomic<uint32> lateBodies{ 0 };
    std::atomic<bool> destructorReturned{ false };
    std::atomic<uint32> inFlightFinishedAtDestructorReturn{ 0 };
    std::atomic<uint32> finishedAtDestructorReturn{ 0 };

    auto pool = std::make_unique<PartitionWorkerPool>(threads);
    for (uint32 i = 0; i < threads; ++i)
    {
        pool->Submit([&]()
        {
            ++executed;
            allParked.ArriveAndWait();
            gate.Wait();
            if (destructorReturned.load())
                ++lateBodies;
            ++inFlightFinished;
            ++finished;
        });
    }
    for (uint32 i = 0; i < queued; ++i)
    {
        pool->Submit([&]()
        {
            ++executed;
            if (destructorReturned.load())
                ++lateBodies;
            ++finished;
        });
    }

    REQUIRE(WaitFor([&]() { return allParked.Arrived.load() == threads; }));

    std::atomic<bool> destroyerStarted{ false };
    std::thread destroyer([&]()
    {
        destroyerStarted = true;
        pool.reset();
        inFlightFinishedAtDestructorReturn = inFlightFinished.load();
        finishedAtDestructorReturn = finished.load();
        destructorReturned = true;
    });

    REQUIRE(WaitFor([&]() { return destroyerStarted.load(); }));
    for (int spin = 0; spin < 2000 && !destructorReturned.load(); ++spin)
        std::this_thread::yield();
    bool const returnedWhileBodiesBlocked = destructorReturned.load();

    gate.Open();
    destroyer.join();

    REQUIRE_FALSE(gate.TimedOut.load());
    REQUIRE_FALSE(allParked.TimedOut.load());
    REQUIRE_FALSE(returnedWhileBodiesBlocked);
    REQUIRE(inFlightFinishedAtDestructorReturn.load() == threads);
    REQUIRE(lateBodies.load() == 0);
    // nothing started or finished after the destructor returned, and every started body finished
    REQUIRE(finished.load() == finishedAtDestructorReturn.load());
    REQUIRE(executed.load() == finished.load());
    REQUIRE(finished.load() >= threads);
    REQUIRE(finished.load() <= threads + queued);
}

// ---------------------------------------------------------------------------------------------
// Task closure lifetime
// ---------------------------------------------------------------------------------------------

TEST_CASE("PartitionWorkerPool stress: Submit moves the closure into the queue without copying it", "[partition][pool]")
{
    // The single worker is parked in a blocker task, so the second task provably stays queued while
    // the counters are read: exactly one instance of the captured state exists and no copy was made
    // on the way in (Submit takes the std::function by value and Push()es it as an rvalue).
    Watchdog watchdog("Submit moves the closure");

    ClosureStats stats;
    Gate gate;
    std::atomic<bool> blockerStarted{ false };
    std::atomic<uint32> ran{ 0 };

    PartitionWorkerPool pool(1);
    pool.Submit([&]()
    {
        blockerStarted = true;
        gate.Wait();
    });
    REQUIRE(WaitFor([&]() { return blockerStarted.load(); }));

    pool.Submit([token = ClosureToken(stats), &ran]() { ++ran; });

    int const copiesWhileQueued = stats.Copies.load();
    int const liveWhileQueued = stats.Live.load();
    uint32 const ranWhileQueued = ran.load();

    gate.Open();
    pool.WaitAll();

    REQUIRE_FALSE(gate.TimedOut.load());
    REQUIRE(stats.Created.load() == 1);
    REQUIRE(copiesWhileQueued == 0);
    REQUIRE(liveWhileQueued == 1);
    REQUIRE(ranWhileQueued == 0);
    REQUIRE(ran.load() == 1);
}

TEST_CASE("MP/F65 PartitionWorkerPool does not copy a task closure after Submit returned", "[partition][pool]")
{
    // F65: ProducerConsumerQueue::WaitAndPop does `value = _queue.front()`, a std::function COPY,
    // under the queue mutex, so every dispatched closure (in Map::Update: each shard's whole
    // interior bucket vector) is deep-copied once on dequeue although Submit moved it in.
    // Correct behaviour asserted here: zero copies between Submit returning and the task having
    // run. Failed with exactly one copy until WaitAndPop moved out of the queue; now a regression test.
    Watchdog watchdog("F65 closure copy on dequeue");

    ClosureStats stats;
    Gate gate;
    std::atomic<bool> blockerStarted{ false };
    std::atomic<uint32> ran{ 0 };

    PartitionWorkerPool pool(1);
    pool.Submit([&]()
    {
        blockerStarted = true;
        gate.Wait();
    });
    REQUIRE(WaitFor([&]() { return blockerStarted.load(); }));

    pool.Submit([token = ClosureToken(stats), &ran]() { ++ran; });
    int const copiesAfterSubmit = stats.Copies.load(); // the worker is parked: nothing was dequeued yet

    gate.Open();
    pool.WaitAll();

    REQUIRE(ran.load() == 1);
    REQUIRE(copiesAfterSubmit == 0);
    REQUIRE(stats.Copies.load() == copiesAfterSubmit);
}

TEST_CASE("PartitionWorkerPool stress: current behaviour - WaitAll returns before the worker has destroyed the task closure", "[partition][pool]")
{
    // scout-stress finding 2 (latent hazard, harmless for today's Map::Update captures).
    // In WorkerThread the dequeued std::function is declared BEFORE the lock_guard that releases
    // the pending slot, so the order at the end of an iteration is: --_pendingTasks, notify_all,
    // unlock, and only then the closure's captures are destroyed - on the worker thread, possibly
    // while the WaitAll caller is already running its serial phase. The header only promises that
    // WaitAll "blocks until every task ... has finished running", which says nothing about the
    // closure's lifetime, so this is a plain test that documents the behaviour exactly, not a
    // [!shouldfail]:
    //   - the capture that the body ran with is destroyed on the worker thread, never on the
    //     thread that called Submit/WaitAll;
    //   - it is still alive when WaitAll returns (made deterministic: its destructor refuses to
    //     finish until the main thread has reported that WaitAll returned);
    //   - it is destroyed without any further pool call (no next Submit/WaitAll/destructor needed).
    // Consequence for callers: never capture by value anything whose destructor touches state the
    // WaitAll caller uses afterwards (shared_ptr to map state, RAII guards, ...).
    // If the pool is changed to destroy the closure before releasing the pending slot, the capture
    // destructor below times out after 2 seconds, liveAtWaitAllReturn becomes 0 and this case must
    // be inverted to pin the stronger guarantee.
    Watchdog watchdog("closure destruction ordering");

    std::thread::id const mainThread = std::this_thread::get_id();

    ClosureStats stats;
    std::atomic<bool> bodyRan{ false };
    std::atomic<bool> waitAllReturned{ false };
    std::atomic<bool> destructorSawWaitAllReturn{ false };
    std::atomic<bool> destructorTimedOut{ false };
    std::atomic<uint32> destructionsAfterBody{ 0 };
    std::mutex recordLock;
    std::vector<std::thread::id> destroyingThreads;
    std::thread::id bodyThread;

    stats.OnOwnedDestroy = [&]()
    {
        {
            std::lock_guard<std::mutex> lock(recordLock);
            destroyingThreads.push_back(std::this_thread::get_id());
        }

        // the queue's own copy (F65) dies before the body runs; only the instance the body ran with waits
        if (!bodyRan.load())
            return;

        ++destructionsAfterBody;
        if (WaitFor([&]() { return waitAllReturned.load(); }, Seconds(2)))
            destructorSawWaitAllReturn = true;
        else
            destructorTimedOut = true;
    };

    PartitionWorkerPool pool(1);
    pool.Submit([token = ClosureToken(stats), &bodyRan, &bodyThread]()
    {
        bodyThread = std::this_thread::get_id();
        bodyRan = true;
    });

    pool.WaitAll();
    int const liveAtWaitAllReturn = stats.Live.load();
    waitAllReturned = true;

    // no further pool call: the worker finishes destroying the closure on its own
    REQUIRE(WaitFor([&]() { return stats.Live.load() == 0; }));

    std::vector<std::thread::id> destroyedOn;
    {
        std::lock_guard<std::mutex> lock(recordLock);
        destroyedOn = destroyingThreads;
    }

    REQUIRE(bodyRan.load());
    REQUIRE(bodyThread != mainThread);
    REQUIRE(liveAtWaitAllReturn == 1);
    REQUIRE(destructorSawWaitAllReturn.load());
    REQUIRE_FALSE(destructorTimedOut.load());
    REQUIRE(destructionsAfterBody.load() == 1);
    REQUIRE(stats.Created.load() == 1);
    REQUIRE(stats.Destroyed.load() == 1 + stats.Copies.load());
    REQUIRE_FALSE(destroyedOn.empty());
    for (std::thread::id const& id : destroyedOn)
        REQUIRE(id == bodyThread);
}

TEST_CASE("PartitionWorkerPool stress: every task closure is released by the time the pool destructor returns", "[partition][pool]")
{
    // The weaker guarantee that does hold for closure lifetime: joining the workers in the
    // destructor is the point after which no captured state is alive, whether the task ran, threw,
    // or was skipped during teardown.
    Watchdog watchdog("closures released by destructor");

    ClosureStats stats;
    std::atomic<uint32> executed{ 0 };
    constexpr uint32 tasks = 400;

    {
        PartitionWorkerPool pool(3);

        // round 1: fully waited
        for (uint32 i = 0; i < tasks; ++i)
            pool.Submit([token = ClosureToken(stats), &executed]() { ++executed; });
        pool.WaitAll();
        REQUIRE(executed.load() == tasks);

        // round 2: left to the destructor, a quarter of them throwing
        for (uint32 i = 0; i < tasks; ++i)
        {
            pool.Submit([token = ClosureToken(stats), &executed, i]()
            {
                ++executed;
                if (i % 4 == 0)
                    throw std::runtime_error("deliberate teardown test exception");
            });
        }
    }

    REQUIRE(stats.Created.load() == int(tasks * 2));
    REQUIRE(stats.Live.load() == 0);
    REQUIRE(stats.Destroyed.load() == stats.Created.load() + stats.Copies.load());
    REQUIRE(executed.load() >= tasks);
    REQUIRE(executed.load() <= tasks * 2);
}

// ---------------------------------------------------------------------------------------------
// F64: zero-thread pool
// ---------------------------------------------------------------------------------------------

// HIDDEN ([.crash]): reproduction of a hang, never part of a default run.
// F64: PartitionWorkerPool(0) starts no worker, so the first Submit can never be consumed and both
// WaitAll() and the destructor block forever. Correct behaviour asserted here: the task runs and
// WaitAll returns (e.g. by clamping to one thread). On today's code the helper thread hangs inside
// WaitAll; the test then fails after 2 seconds, detaches the helper and deliberately LEAKS the pool
// (its destructor would hang the process too). If the fix is an ASSERT in the constructor instead
// of a clamp, running this case aborts the process - the other reason it is hidden.
TEST_CASE("MP/F64 PartitionWorkerPool with zero threads still runs submitted tasks and returns from WaitAll", "[partition-hidden][pool][.crash][!shouldfail]")
{
    struct State
    {
        PartitionWorkerPool Pool{ 0 };
        std::atomic<bool> Ran{ false };
        std::promise<void> WaitAllReturned;
    };

    auto state = std::make_shared<State>();
    std::future<void> waitAllReturned = state->WaitAllReturned.get_future();

    std::thread helper([state]()
    {
        state->Pool.Submit([raw = state.get()]() { raw->Ran = true; });
        state->Pool.WaitAll();
        state->WaitAllReturned.set_value();
    });

    bool const completed = waitAllReturned.wait_for(Seconds(2)) == std::future_status::ready;
    if (completed)
        helper.join();
    else
        helper.detach(); // parked in WaitAll forever; it keeps `state` (and the pool) alive, which is the intended leak

    REQUIRE(completed);
    REQUIRE(state->Ran.load());
}
