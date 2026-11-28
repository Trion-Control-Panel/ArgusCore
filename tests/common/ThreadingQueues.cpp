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

// Tests for the two queues Map Partitioning is built on:
//  - ProducerConsumerQueue (PartitionWorkerPool's task queue): Push / Pop / WaitAndPop / Cancel
//  - MPSCQueue (Map::_farSpellCallbacks, the cross-partition deferral queue): Enqueue / Dequeue / destructor
//
// Rules followed here: Catch2 assertions run on the main thread only (worker threads record into atomics or
// thread-owned vectors that are read after join), every blocking wait has a deadline, and anything that could
// hang forever is covered by a Watchdog that aborts the process with a message.
//
// The Vyukov MPSC queue may transiently report "empty" while a producer is between its head exchange and its
// Next store. Nothing in this file asserts on a false Dequeue while producers are still running; "false means
// empty" is only asserted after every producer thread has been joined.

#include "tc_catch2.h"

#include "Define.h"
#include "MPSCQueue.h"
#include "ProducerConsumerQueue.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
    // Iteration multiplier for the [stress] cases: ARGUS_TEST_STRESS=<n>, default 1.
    uint32 StressScale()
    {
        if (char const* env = std::getenv("ARGUS_TEST_STRESS"))
        {
            long value = std::strtol(env, nullptr, 10);
            if (value > 1)
                return uint32(value > 1000 ? 1000 : value);
        }

        return 1;
    }

    // Deadline for the bounded waits. Scales with ARGUS_TEST_STRESS because the amount of work does.
    std::chrono::seconds WaitDeadline() { return std::chrono::seconds(30) * StressScale(); }

    // Last-resort guard for waits that cannot be given a deadline (a thread parked inside WaitAndPop, a join).
    // Aborts the process with a message rather than letting the test binary hang forever. The limit scales with
    // ARGUS_TEST_STRESS for the same reason as WaitDeadline().
    class Watchdog
    {
    public:
        explicit Watchdog(char const* what) : _what(what), _limit(std::chrono::seconds(120) * StressScale()), _done(false),
            _thread([this] { Run(); }) { }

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
            if (!_condition.wait_for(lock, _limit, [this] { return _done; }))
            {
                std::fprintf(stderr, "ThreadingQueues watchdog: '%s' did not finish in time, aborting\n", _what);
                std::fflush(stderr);
                std::abort();
            }
        }

        char const* _what;
        std::chrono::seconds _limit;
        std::mutex _lock;
        std::condition_variable _condition;
        bool _done;
        std::thread _thread;
    };

    // Starting line: threads park in Wait() until the main thread calls Open().
    class Gate
    {
    public:
        void Wait()
        {
            std::unique_lock<std::mutex> lock(_lock);
            _condition.wait(lock, [this] { return _open; });
        }

        void Open()
        {
            {
                std::lock_guard<std::mutex> lock(_lock);
                _open = true;
            }

            _condition.notify_all();
        }

    private:
        std::mutex _lock;
        std::condition_variable _condition;
        bool _open = false;
    };

    // Counter with a blocking "reached at least N" wait.
    class Progress
    {
    public:
        void Add(uint64 amount = 1)
        {
            {
                std::lock_guard<std::mutex> lock(_lock);
                _count += amount;
            }

            _condition.notify_all();
        }

        // false on timeout
        bool WaitForAtLeast(uint64 target, std::chrono::seconds limit = WaitDeadline())
        {
            std::unique_lock<std::mutex> lock(_lock);
            return _condition.wait_for(lock, limit, [&] { return _count >= target; });
        }

        uint64 Get()
        {
            std::lock_guard<std::mutex> lock(_lock);
            return _count;
        }

    private:
        std::mutex _lock;
        std::condition_variable _condition;
        uint64 _count = 0;
    };

    // Gives other threads a chance to run. Used only to widen windows; never decides pass or fail.
    void YieldABit()
    {
        for (uint32 i = 0; i < 200; ++i)
            std::this_thread::yield();
    }

    struct CopyStats
    {
        int CopyConstructs = 0;
        int CopyAssigns = 0;
        int MoveConstructs = 0;
        int MoveAssigns = 0;

        int Copies() const { return CopyConstructs + CopyAssigns; }
        int Moves() const { return MoveConstructs + MoveAssigns; }
    };

    constexpr int MovedFromValue = -2;

    // Counts how it is transferred. Single-threaded use only.
    struct Tracked
    {
        Tracked(CopyStats* stats, int value) : Stats(stats), Value(value) { }

        Tracked(Tracked const& other) : Stats(other.Stats), Value(other.Value)
        {
            if (Stats)
                ++Stats->CopyConstructs;
        }

        Tracked(Tracked&& other) noexcept : Stats(other.Stats), Value(other.Value)
        {
            other.Value = MovedFromValue;
            if (Stats)
                ++Stats->MoveConstructs;
        }

        Tracked& operator=(Tracked const& other)
        {
            Stats = other.Stats;
            Value = other.Value;
            if (Stats)
                ++Stats->CopyAssigns;
            return *this;
        }

        Tracked& operator=(Tracked&& other) noexcept
        {
            Stats = other.Stats;
            Value = other.Value;
            other.Value = MovedFromValue;
            if (Stats)
                ++Stats->MoveAssigns;
            return *this;
        }

        CopyStats* Stats;
        int Value;
    };

    // Tracks the number of live instances (constructions minus destructions), thread-safe.
    struct Counted
    {
        Counted(std::atomic<int>* live, uint64 value) : Live(live), Value(value) { ++*Live; }
        Counted(Counted const& other) : Live(other.Live), Value(other.Value) { ++*Live; }
        Counted& operator=(Counted const& other) = default; // same counter on both sides in every test; the live count does not change
        ~Counted() { --*Live; }

        std::atomic<int>* Live;
        uint64 Value;
    };

    constexpr uint64 NoValue = ~uint64(0);

    uint64 MakeTag(uint32 producer, uint32 sequence) { return (uint64(producer) << 32) | sequence; }
    uint32 TagProducer(uint64 tag) { return uint32(tag >> 32); }
    uint32 TagSequence(uint64 tag) { return uint32(tag & 0xFFFFFFFFu); }

    // Result of checking what a set of consumers received against what P producers x N sequence numbers pushed.
    struct DeliveryCheck
    {
        uint64 Delivered = 0;
        uint64 Duplicates = 0;
        uint64 Unknown = 0;         // tags nobody pushed
        uint64 Missing = 0;
        uint64 OrderViolations = 0; // within one consumer's stream a producer's sequence numbers went backwards
    };

    DeliveryCheck CheckDelivery(std::vector<std::vector<uint64>> const& perConsumer, uint32 producers, uint32 perProducer)
    {
        DeliveryCheck result;
        std::vector<std::vector<uint8>> seen(producers, std::vector<uint8>(perProducer, 0));
        for (std::vector<uint64> const& stream : perConsumer)
        {
            std::vector<int64> last(producers, -1);
            for (uint64 tag : stream)
            {
                uint32 producer = TagProducer(tag);
                uint32 sequence = TagSequence(tag);
                if (producer >= producers || sequence >= perProducer)
                {
                    ++result.Unknown;
                    continue;
                }

                ++result.Delivered;
                if (seen[producer][sequence]++)
                    ++result.Duplicates;

                if (int64(sequence) <= last[producer])
                    ++result.OrderViolations;

                last[producer] = sequence;
            }
        }

        for (std::vector<uint8> const& row : seen)
            for (uint8 count : row)
                if (!count)
                    ++result.Missing;

        return result;
    }

    // Payload for the MPSC tests.
    struct Item
    {
        Item(std::atomic<int>* live, uint32 producer, uint32 sequence) : Live(live), Producer(producer), Sequence(sequence) { ++*Live; }
        ~Item() { --*Live; }

        Item(Item const&) = delete;
        Item& operator=(Item const&) = delete;

        std::atomic<int>* Live;
        uint32 Producer;
        uint32 Sequence;
    };

    struct IntrusiveItem
    {
        IntrusiveItem(std::atomic<int>* live, uint32 producer, uint32 sequence) : Live(live), Producer(producer), Sequence(sequence) { ++*Live; }
        ~IntrusiveItem() { --*Live; }

        IntrusiveItem(IntrusiveItem const&) = delete;
        IntrusiveItem& operator=(IntrusiveItem const&) = delete;

        std::atomic<int>* Live;
        uint32 Producer;
        uint32 Sequence;
        std::atomic<IntrusiveItem*> Link;
    };

    using ItemQueue = MPSCQueue<Item>;
    using IntrusiveItemQueue = MPSCQueue<IntrusiveItem, &IntrusiveItem::Link>;

    // What a single consumer observed from P producers each enqueueing sequence numbers 0..N-1 in order.
    struct FifoCheck
    {
        uint64 Received = 0;
        uint64 OutOfOrder = 0;      // sequence was not exactly "previous + 1" for that producer: lost, duplicated or reordered
        uint64 UnknownProducer = 0;
        std::vector<uint32> NextExpected;

        explicit FifoCheck(uint32 producers) : NextExpected(producers, 0) { }

        void Record(uint32 producer, uint32 sequence)
        {
            ++Received;
            if (producer >= NextExpected.size())
            {
                ++UnknownProducer;
                return;
            }

            if (sequence != NextExpected[producer])
                ++OutOfOrder;

            NextExpected[producer] = sequence + 1;
        }

        bool AllProducersComplete(uint32 perProducer) const
        {
            for (uint32 next : NextExpected)
                if (next != perProducer)
                    return false;

            return true;
        }
    };

    // N producers enqueue while the calling thread consumes concurrently. Returns false if the consumer timed out.
    template <typename Queue, typename Element>
    bool RunConcurrentProducersWithLiveConsumer(Queue& queue, std::atomic<int>& live, uint32 producers, uint32 perProducer, FifoCheck& check)
    {
        Gate gate;
        std::vector<std::thread> threads;
        for (uint32 producer = 0; producer < producers; ++producer)
        {
            threads.emplace_back([&queue, &live, &gate, producer, perProducer]
            {
                gate.Wait();
                for (uint32 sequence = 0; sequence < perProducer; ++sequence)
                    queue.Enqueue(new Element(&live, producer, sequence));
            });
        }

        uint64 const total = uint64(producers) * perProducer;
        bool timedOut = false;
        std::chrono::steady_clock::time_point const deadline = std::chrono::steady_clock::now() + WaitDeadline();
        gate.Open();
        while (check.Received < total)
        {
            Element* element = nullptr;
            if (queue.Dequeue(element))
            {
                check.Record(element->Producer, element->Sequence);
                delete element;
                continue;
            }

            // A false return here may be the documented transient "empty"; it is never treated as a failure,
            // only the overall deadline is.
            if (std::chrono::steady_clock::now() > deadline)
            {
                timedOut = true;
                break;
            }

            std::this_thread::yield();
        }

        for (std::thread& thread : threads)
            thread.join();

        return !timedOut;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// ProducerConsumerQueue: single-threaded contract
// ---------------------------------------------------------------------------------------------------------------------

TEST_CASE("ProducerConsumerQueue starts empty and Pop on an empty queue leaves the output untouched", "[partition][queues]")
{
    ProducerConsumerQueue<int> queue;

    REQUIRE(queue.Empty());
    REQUIRE(queue.Size() == 0);

    int value = 1234;
    REQUIRE_FALSE(queue.Pop(value));
    REQUIRE(value == 1234);
}

TEST_CASE("ProducerConsumerQueue Pop returns items in push order and tracks Size and Empty", "[partition][queues]")
{
    ProducerConsumerQueue<int> queue;

    for (int i = 0; i < 100; ++i)
    {
        int const copy = i;
        if (i % 2)
            queue.Push(copy);       // T const& overload
        else
            queue.Push(int(i));     // T&& overload

        REQUIRE(queue.Size() == size_t(i + 1));
    }

    REQUIRE_FALSE(queue.Empty());

    for (int i = 0; i < 100; ++i)
    {
        int value = -1;
        REQUIRE(queue.Pop(value));
        REQUIRE(value == i);
        REQUIRE(queue.Size() == size_t(99 - i));
    }

    REQUIRE(queue.Empty());

    int value = -1;
    REQUIRE_FALSE(queue.Pop(value));
    REQUIRE(value == -1);
}

TEST_CASE("ProducerConsumerQueue WaitAndPop returns already queued items in push order without blocking", "[partition][queues]")
{
    Watchdog watchdog("WaitAndPop on a non-empty queue");
    ProducerConsumerQueue<int> queue;

    for (int i = 0; i < 50; ++i)
        queue.Push(int(i));

    for (int i = 0; i < 50; ++i)
    {
        int value = -1;
        queue.WaitAndPop(value);
        REQUIRE(value == i);
    }

    REQUIRE(queue.Empty());
}

TEST_CASE("ProducerConsumerQueue Pop and WaitAndPop share one FIFO order", "[partition][queues]")
{
    Watchdog watchdog("mixed Pop and WaitAndPop");
    ProducerConsumerQueue<int> queue;

    for (int i = 0; i < 20; ++i)
        queue.Push(int(i));

    for (int i = 0; i < 20; ++i)
    {
        int value = -1;
        if (i % 3 == 0)
            queue.WaitAndPop(value);
        else
            REQUIRE(queue.Pop(value));

        REQUIRE(value == i);
    }

    REQUIRE(queue.Empty());
}

TEST_CASE("ProducerConsumerQueue Push by const reference copies exactly once and leaves the source intact", "[partition][queues]")
{
    CopyStats stats;
    ProducerConsumerQueue<Tracked> queue;

    Tracked const source(&stats, 7);
    queue.Push(source);

    REQUIRE(stats.Copies() == 1);
    REQUIRE(stats.Moves() == 0);
    REQUIRE(source.Value == 7);
    REQUIRE(queue.Size() == 1);
}

TEST_CASE("ProducerConsumerQueue Push by rvalue moves the element in without copying", "[partition][queues]")
{
    CopyStats stats;
    ProducerConsumerQueue<Tracked> queue;

    Tracked source(&stats, 7);
    queue.Push(std::move(source));

    REQUIRE(stats.Copies() == 0);
    REQUIRE(stats.Moves() >= 1);
    REQUIRE(source.Value == MovedFromValue);
    REQUIRE(queue.Size() == 1);
}

TEST_CASE("ProducerConsumerQueue Pop moves the element out without copying", "[partition][queues]")
{
    CopyStats stats;
    ProducerConsumerQueue<Tracked> queue;
    queue.Push(Tracked(&stats, 7));
    REQUIRE(stats.Copies() == 0);

    Tracked out(nullptr, -1);
    REQUIRE(queue.Pop(out));

    REQUIRE(out.Value == 7);
    REQUIRE(stats.Copies() == 0);
    REQUIRE(queue.Empty());
}

TEST_CASE("ProducerConsumerQueue Pop hands over a task closure without reallocating its captured vector", "[partition][queues]")
{
    // Passing counterpart of the MP/F65 closure case below: Pop() uses std::move(_queue.front()).
    std::vector<int> objects(4096, 42);
    int const* const originalStorage = objects.data();

    ProducerConsumerQueue<std::function<int const*()>> queue;
    std::function<int const*()> task = [objects = std::move(objects)] { return objects.data(); };
    queue.Push(std::move(task));

    std::function<int const*()> out;
    REQUIRE(queue.Pop(out));
    REQUIRE(out);
    REQUIRE(out() == originalStorage);
}

// F65 (confirmed, low, performance only): WaitAndPop does `value = _queue.front();`, a copy assignment, although the
// element is popped on the next line. Pop() moves. This asserts the correct behaviour and so fails on today's code.
TEST_CASE("MP/F65 ProducerConsumerQueue WaitAndPop moves the element out instead of copying it", "[partition][queues]")
{
    Watchdog watchdog("F65 WaitAndPop copy count");
    CopyStats stats;
    ProducerConsumerQueue<Tracked> queue;
    queue.Push(Tracked(&stats, 7));
    REQUIRE(stats.Copies() == 0);

    Tracked out(nullptr, -1);
    queue.WaitAndPop(out);

    REQUIRE(out.Value == 7);
    CHECK(stats.CopyAssigns == 0);
    CHECK(stats.Copies() == 0);
    CHECK(stats.MoveAssigns == 1);
}

// F65 as PartitionWorkerPool hits it: Map::Update submits a std::function whose closure owns the shard's bucket
// vector. A moved-out closure keeps the vector's storage; a copied one owns a fresh allocation (the original is
// still alive inside the queue while the copy is made, so the addresses must differ).
TEST_CASE("MP/F65 ProducerConsumerQueue WaitAndPop hands over a task closure without deep-copying its captured vector",
    "[partition][queues]")
{
    Watchdog watchdog("F65 WaitAndPop closure copy");
    std::vector<int> objects(4096, 42);
    int const* const originalStorage = objects.data();

    ProducerConsumerQueue<std::function<int const*()>> queue;
    std::function<int const*()> task = [objects = std::move(objects)] { return objects.data(); };
    queue.Push(std::move(task));

    std::function<int const*()> out;
    queue.WaitAndPop(out);

    REQUIRE(out);
    CHECK(out() == originalStorage);
}

TEST_CASE("ProducerConsumerQueue carries move-only elements through Push and Pop", "[partition][queues]")
{
    // Only Push(T&&), Pop and Cancel are instantiated: these must not require a copyable T.
    std::atomic<int> live(0);
    {
        ProducerConsumerQueue<std::unique_ptr<Counted>> queue;
        for (uint64 i = 0; i < 5; ++i)
            queue.Push(std::make_unique<Counted>(&live, i));

        REQUIRE(live.load() == 5);

        std::unique_ptr<Counted> out;
        REQUIRE(queue.Pop(out));
        REQUIRE(out);
        REQUIRE(out->Value == 0);
        REQUIRE(queue.Pop(out));
        REQUIRE(out->Value == 1);
        REQUIRE(live.load() == 4);

        // Cancel destroys the three still queued; the one already handed out stays alive
        queue.Cancel();
        REQUIRE(live.load() == 1);
        REQUIRE(out->Value == 1);
    }

    REQUIRE(live.load() == 0);
}

// ---------------------------------------------------------------------------------------------------------------------
// ProducerConsumerQueue: Cancel
// ---------------------------------------------------------------------------------------------------------------------

TEST_CASE("ProducerConsumerQueue Cancel destroys queued values and empties the queue", "[partition][queues]")
{
    std::atomic<int> live(0);
    ProducerConsumerQueue<Counted> queue;
    for (uint64 i = 0; i < 10; ++i)
        queue.Push(Counted(&live, i));

    REQUIRE(live.load() == 10);

    queue.Cancel();

    REQUIRE(live.load() == 0);
    REQUIRE(queue.Empty());
    REQUIRE(queue.Size() == 0);
}

TEST_CASE("ProducerConsumerQueue Cancel deletes queued raw pointers exactly once", "[partition][queues]")
{
    std::atomic<int> live(0);
    ProducerConsumerQueue<Counted*> queue;
    for (uint64 i = 0; i < 10; ++i)
        queue.Push(new Counted(&live, i));

    // one element is handed to a consumer before the cancel: ownership moved with it
    Counted* taken = nullptr;
    REQUIRE(queue.Pop(taken));
    REQUIRE(taken != nullptr);
    REQUIRE(live.load() == 10);

    queue.Cancel();
    REQUIRE(live.load() == 1);
    REQUIRE(taken->Value == 0);

    // a second Cancel is a no-op (no double delete, counter unchanged)
    queue.Cancel();
    REQUIRE(live.load() == 1);

    delete taken;
    REQUIRE(live.load() == 0);
}

TEST_CASE("ProducerConsumerQueue WaitAndPop after Cancel returns immediately and leaves the output untouched", "[partition][queues]")
{
    Watchdog watchdog("WaitAndPop after Cancel");
    ProducerConsumerQueue<int> queue;
    queue.Push(1);
    queue.Push(2);
    queue.Cancel();

    // PartitionWorkerPool::WorkerThread relies on this: an untouched (empty) std::function is its exit signal
    for (int i = 0; i < 3; ++i)
    {
        int value = -77;
        queue.WaitAndPop(value);
        REQUIRE(value == -77);
    }

    std::function<void()> task;
    ProducerConsumerQueue<std::function<void()>> taskQueue;
    taskQueue.Push([] { });
    taskQueue.Cancel();
    taskQueue.WaitAndPop(task);
    REQUIRE_FALSE(task);
}

TEST_CASE("ProducerConsumerQueue Pop after Cancel returns false and leaves the output untouched", "[partition][queues]")
{
    ProducerConsumerQueue<int> queue;
    queue.Push(1);
    queue.Cancel();

    int value = -77;
    REQUIRE_FALSE(queue.Pop(value));
    REQUIRE(value == -77);
}

TEST_CASE("ProducerConsumerQueue never delivers an item pushed after Cancel", "[partition][queues]")
{
    // Shutdown is permanent: both pop paths test _shutdown before handing anything out.
    Watchdog watchdog("push after Cancel");
    std::atomic<int> live(0);
    {
        ProducerConsumerQueue<Counted> queue;
        queue.Cancel();
        queue.Push(Counted(&live, 5));

        Counted out(&live, NoValue);
        REQUIRE_FALSE(queue.Pop(out));
        REQUIRE(out.Value == NoValue);

        queue.WaitAndPop(out);
        REQUIRE(out.Value == NoValue);
    }

    // value elements stranded behind the shutdown flag are still destroyed with the queue
    REQUIRE(live.load() == 0);
}

// ---------------------------------------------------------------------------------------------------------------------
// ProducerConsumerQueue: blocking and wake-up
// ---------------------------------------------------------------------------------------------------------------------

TEST_CASE("ProducerConsumerQueue WaitAndPop blocks on an empty queue until an item is pushed", "[partition][queues]")
{
    Watchdog watchdog("WaitAndPop blocks until Push");
    ProducerConsumerQueue<int> queue;
    Progress started;
    std::atomic<bool> returned(false);
    int received = -1;

    std::thread consumer([&]
    {
        started.Add();
        int value = -1;
        queue.WaitAndPop(value);
        received = value;
        returned.store(true);
    });

    REQUIRE(started.WaitForAtLeast(1));
    YieldABit();

    // Nothing was pushed and nothing was cancelled, so a correct WaitAndPop cannot have returned yet,
    // whether or not the consumer has reached the wait.
    bool const returnedBeforePush = returned.load();

    queue.Push(42);
    consumer.join();

    REQUIRE_FALSE(returnedBeforePush);
    REQUIRE(received == 42);
    REQUIRE(queue.Empty());
}

TEST_CASE("ProducerConsumerQueue Cancel releases every consumer blocked in WaitAndPop without handing out a value", "[partition][queues]")
{
    Watchdog watchdog("Cancel wakes blocked consumers");
    constexpr uint32 Consumers = 8;

    ProducerConsumerQueue<uint64> queue;
    Progress started;
    std::atomic<uint32> returned(0);
    std::vector<uint64> results(Consumers, NoValue);
    std::vector<std::thread> threads;

    for (uint32 i = 0; i < Consumers; ++i)
    {
        threads.emplace_back([&, i]
        {
            started.Add();
            uint64 value = NoValue;
            queue.WaitAndPop(value);
            results[i] = value;
            ++returned;
        });
    }

    REQUIRE(started.WaitForAtLeast(Consumers));
    YieldABit();
    uint32 const returnedBeforeCancel = returned.load();

    queue.Cancel();
    for (std::thread& thread : threads)
        thread.join();          // a consumer Cancel failed to wake trips the watchdog here

    REQUIRE(returnedBeforeCancel == 0);
    REQUIRE(returned.load() == Consumers);
    for (uint64 value : results)
        REQUIRE(value == NoValue);
}

TEST_CASE("ProducerConsumerQueue wakes one single-shot consumer per pushed item", "[partition][queues][stress]")
{
    // K consumers each call WaitAndPop exactly once, then K items are pushed one at a time. Every consumer must
    // return with a distinct item: a lost notify_one would leave one parked forever (watchdog).
    Watchdog watchdog("one wake-up per push");
    constexpr uint32 Consumers = 6;
    uint32 const rounds = 100 * StressScale();

    uint64 wrongResults = 0;
    uint64 leftovers = 0;
    bool startTimedOut = false;

    for (uint32 round = 0; round < rounds; ++round)
    {
        ProducerConsumerQueue<uint64> queue;
        Progress started;
        std::vector<uint64> results(Consumers, NoValue);
        std::vector<std::thread> threads;

        for (uint32 i = 0; i < Consumers; ++i)
        {
            threads.emplace_back([&, i]
            {
                started.Add();
                uint64 value = NoValue;
                queue.WaitAndPop(value);
                results[i] = value;
            });
        }

        if (!started.WaitForAtLeast(Consumers))
            startTimedOut = true;

        if (round % 2)
            YieldABit();        // alternate between "consumers already parked" and "consumers still arriving"

        for (uint32 i = 0; i < Consumers; ++i)
            queue.Push(uint64(i));

        for (std::thread& thread : threads)
            thread.join();

        std::vector<uint8> seen(Consumers, 0);
        for (uint64 value : results)
        {
            if (value >= Consumers || seen[value]++)
                ++wrongResults;
        }

        leftovers += queue.Size();
    }

    REQUIRE_FALSE(startTimedOut);
    REQUIRE(wrongResults == 0);
    REQUIRE(leftovers == 0);
}

TEST_CASE("ProducerConsumerQueue Cancel racing consumers that are entering WaitAndPop never strands one", "[partition][queues][stress]")
{
    // PartitionWorkerPool's destructor can call Cancel before a freshly started worker reached WaitAndPop.
    // Whichever side wins, every consumer must return, with no value.
    Watchdog watchdog("Cancel racing WaitAndPop entry");
    constexpr uint32 Consumers = 3;
    uint32 const rounds = 600 * StressScale();

    uint64 gotValue = 0;
    for (uint32 round = 0; round < rounds; ++round)
    {
        ProducerConsumerQueue<uint64> queue;
        std::vector<uint64> results(Consumers, NoValue);
        std::vector<std::thread> threads;
        Progress started;

        for (uint32 i = 0; i < Consumers; ++i)
        {
            threads.emplace_back([&, i]
            {
                started.Add();
                uint64 value = NoValue;
                queue.WaitAndPop(value);
                results[i] = value;
            });
        }

        // three flavours: cancel immediately, cancel once all threads exist, cancel once they most likely parked
        if (round % 3 >= 1)
            started.WaitForAtLeast(Consumers);
        if (round % 3 == 2)
            YieldABit();

        queue.Cancel();
        for (std::thread& thread : threads)
            thread.join();

        for (uint64 value : results)
            if (value != NoValue)
                ++gotValue;
    }

    REQUIRE(gotValue == 0);
}

// ---------------------------------------------------------------------------------------------------------------------
// ProducerConsumerQueue: multi-producer / multi-consumer
// ---------------------------------------------------------------------------------------------------------------------

TEST_CASE("ProducerConsumerQueue delivers every item exactly once with many producers and consumers", "[partition][queues][stress]")
{
    Watchdog watchdog("MPMC exactly-once");
    constexpr uint32 Producers = 4;
    constexpr uint32 BlockingConsumers = 4;
    constexpr uint32 PollingConsumers = 1;
    uint32 const perProducer = 8000 * StressScale();
    uint64 const total = uint64(Producers) * perProducer;

    ProducerConsumerQueue<uint64> queue;
    Gate gate;
    Progress consumed;
    std::atomic<bool> stopPolling(false);
    std::vector<std::vector<uint64>> perConsumer(BlockingConsumers + PollingConsumers);
    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;

    for (uint32 i = 0; i < BlockingConsumers; ++i)
    {
        consumers.emplace_back([&, i]
        {
            gate.Wait();
            for (;;)
            {
                uint64 value = NoValue;
                queue.WaitAndPop(value);
                if (value == NoValue)       // only happens once the queue was cancelled
                    break;

                perConsumer[i].push_back(value);
                consumed.Add();
            }
        });
    }

    for (uint32 i = 0; i < PollingConsumers; ++i)
    {
        consumers.emplace_back([&, i]
        {
            gate.Wait();
            while (!stopPolling.load())
            {
                uint64 value = NoValue;
                if (!queue.Empty() && queue.Pop(value))
                {
                    perConsumer[BlockingConsumers + i].push_back(value);
                    consumed.Add();
                }
                else
                    std::this_thread::yield();
            }
        });
    }

    for (uint32 producer = 0; producer < Producers; ++producer)
    {
        producers.emplace_back([&, producer]
        {
            gate.Wait();
            for (uint32 sequence = 0; sequence < perProducer; ++sequence)
            {
                uint64 tag = MakeTag(producer, sequence);
                if (sequence % 2)
                    queue.Push(tag);                // T const&
                else
                    queue.Push(std::move(tag));     // T&&
            }
        });
    }

    gate.Open();
    for (std::thread& thread : producers)
        thread.join();

    bool const allConsumed = consumed.WaitForAtLeast(total);
    size_t const sizeWhenDone = queue.Size();

    stopPolling.store(true);
    queue.Cancel();             // releases the blocking consumers, also the rescue path if the wait above timed out
    for (std::thread& thread : consumers)
        thread.join();

    DeliveryCheck const check = CheckDelivery(perConsumer, Producers, perProducer);

    REQUIRE(allConsumed);
    REQUIRE(sizeWhenDone == 0);
    REQUIRE(consumed.Get() == total);
    REQUIRE(check.Unknown == 0);
    REQUIRE(check.Duplicates == 0);
    REQUIRE(check.Missing == 0);
    REQUIRE(check.Delivered == total);
    // elements are popped under the queue lock, so one consumer can never see one producer's items out of order
    REQUIRE(check.OrderViolations == 0);
}

TEST_CASE("ProducerConsumerQueue Cancel in the middle of production delivers nothing twice and destroys every element",
    "[partition][queues][stress]")
{
    Watchdog watchdog("Cancel racing producers");
    constexpr uint32 Producers = 3;
    constexpr uint32 Consumers = 3;
    uint32 const perProducer = 6000 * StressScale();
    uint64 const cancelAfter = 200;

    std::atomic<int> live(0);
    std::vector<std::vector<uint64>> perConsumer(Consumers);
    bool reachedThreshold = false;

    {
        ProducerConsumerQueue<Counted> queue;
        Gate gate;
        Progress consumed;
        std::vector<std::thread> threads;

        for (uint32 i = 0; i < Consumers; ++i)
        {
            threads.emplace_back([&, i]
            {
                gate.Wait();
                for (;;)
                {
                    Counted out(&live, NoValue);
                    queue.WaitAndPop(out);
                    if (out.Value == NoValue)
                        break;

                    perConsumer[i].push_back(out.Value);
                    consumed.Add();
                }
            });
        }

        for (uint32 producer = 0; producer < Producers; ++producer)
        {
            threads.emplace_back([&, producer]
            {
                gate.Wait();
                for (uint32 sequence = 0; sequence < perProducer; ++sequence)
                    queue.Push(Counted(&live, MakeTag(producer, sequence)));    // keeps pushing after the cancel
            });
        }

        gate.Open();
        reachedThreshold = consumed.WaitForAtLeast(cancelAfter);
        queue.Cancel();

        for (std::thread& thread : threads)
            thread.join();
    }

    DeliveryCheck const check = CheckDelivery(perConsumer, Producers, perProducer);

    REQUIRE(reachedThreshold);
    REQUIRE(check.Delivered >= cancelAfter);
    REQUIRE(check.Unknown == 0);
    REQUIRE(check.Duplicates == 0);
    REQUIRE(check.OrderViolations == 0);
    // delivered, cancelled and stranded-after-cancel elements were all destroyed exactly once
    REQUIRE(live.load() == 0);
}

// ---------------------------------------------------------------------------------------------------------------------
// MPSCQueue (non-intrusive, the variant behind Map::_farSpellCallbacks): single-threaded contract
// ---------------------------------------------------------------------------------------------------------------------

TEST_CASE("MPSCQueue alias selects the non-intrusive queue without a link and the intrusive queue with one", "[partition][queues]")
{
    REQUIRE((std::is_same<MPSCQueue<Item>, Trinity::Impl::MPSCQueueNonIntrusive<Item>>::value));
    REQUIRE((std::is_same<MPSCQueue<IntrusiveItem, &IntrusiveItem::Link>,
        Trinity::Impl::MPSCQueueIntrusive<IntrusiveItem, &IntrusiveItem::Link>>::value));
    REQUIRE_FALSE(std::is_copy_constructible<ItemQueue>::value);
    REQUIRE_FALSE(std::is_copy_assignable<ItemQueue>::value);
}

TEST_CASE("MPSCQueue Dequeue on an empty queue returns false and leaves the output untouched", "[partition][queues]")
{
    std::atomic<int> live(0);
    ItemQueue queue;

    Item marker(&live, 0, 0);
    Item* result = &marker;
    REQUIRE_FALSE(queue.Dequeue(result));
    REQUIRE(result == &marker);
    REQUIRE_FALSE(queue.Dequeue(result));
    REQUIRE(result == &marker);
}

TEST_CASE("MPSCQueue returns the very pointers that were enqueued in FIFO order and does not destroy them", "[partition][queues]")
{
    constexpr uint32 Count = 64;
    std::atomic<int> live(0);
    ItemQueue queue;

    std::vector<Item*> enqueued;
    for (uint32 i = 0; i < Count; ++i)
    {
        enqueued.push_back(new Item(&live, 0, i));
        queue.Enqueue(enqueued.back());
    }

    for (uint32 i = 0; i < Count; ++i)
    {
        Item* result = nullptr;
        REQUIRE(queue.Dequeue(result));
        REQUIRE(result == enqueued[i]);
        REQUIRE(result->Sequence == i);
    }

    Item* result = nullptr;
    REQUIRE_FALSE(queue.Dequeue(result));
    REQUIRE(result == nullptr);

    // ownership went back to the caller: nothing was freed by the queue
    REQUIRE(live.load() == int(Count));
    for (Item* item : enqueued)
        delete item;

    REQUIRE(live.load() == 0);
}

TEST_CASE("MPSCQueue Dequeue reports a queued null pointer as an item and not as an empty queue", "[partition][queues]")
{
    // The return value, not the output pointer, is the only "empty" signal: a drain loop written as
    // `while (queue.Dequeue(p))` must not stop early (or skip the items behind it) because of a null payload.
    std::atomic<int> live(0);
    {
        ItemQueue queue;
        Item* first = new Item(&live, 0, 1);
        Item* last = new Item(&live, 0, 2);
        queue.Enqueue(first);
        queue.Enqueue(nullptr);
        queue.Enqueue(last);

        Item* result = nullptr;
        REQUIRE(queue.Dequeue(result));
        REQUIRE(result == first);
        delete result;

        result = last;
        REQUIRE(queue.Dequeue(result));
        REQUIRE(result == nullptr);

        REQUIRE(queue.Dequeue(result));
        REQUIRE(result == last);
        delete result;

        REQUIRE_FALSE(queue.Dequeue(result));

        // a null payload left behind must be survivable for the destructor as well
        queue.Enqueue(nullptr);
        queue.Enqueue(new Item(&live, 0, 3));
        REQUIRE(live.load() == 1);
    }

    REQUIRE(live.load() == 0);
}

TEST_CASE("MPSCQueue keeps FIFO order across repeated drain-to-empty and refill cycles", "[partition][queues]")
{
    // Map::DelayedUpdate drains the queue to empty every tick and the next tick refills it.
    std::atomic<int> live(0);
    ItemQueue queue;
    uint32 nextEnqueue = 0;
    uint32 nextDequeue = 0;

    for (uint32 cycle = 1; cycle <= 40; ++cycle)
    {
        for (uint32 i = 0; i < cycle; ++i)
            queue.Enqueue(new Item(&live, 0, nextEnqueue++));

        // leave one behind on odd cycles so "partially drained then refilled" is covered too
        uint32 const toTake = (cycle % 2) ? cycle - 1 : cycle + 1;
        for (uint32 i = 0; i < toTake; ++i)
        {
            Item* result = nullptr;
            REQUIRE(queue.Dequeue(result));
            REQUIRE(result->Sequence == nextDequeue++);
            delete result;
        }

        if (cycle % 2 == 0)
        {
            Item* result = nullptr;
            REQUIRE_FALSE(queue.Dequeue(result));
            REQUIRE(nextDequeue == nextEnqueue);
        }
    }

    REQUIRE(live.load() == int(nextEnqueue - nextDequeue));
}

TEST_CASE("MPSCQueue destructor frees every undrained item and none that was already dequeued", "[partition][queues]")
{
    std::atomic<int> live(0);

    SECTION("never drained")
    {
        {
            ItemQueue queue;
            for (uint32 i = 0; i < 100; ++i)
                queue.Enqueue(new Item(&live, 0, i));

            REQUIRE(live.load() == 100);
        }

        REQUIRE(live.load() == 0);
    }

    SECTION("partially drained")
    {
        std::vector<Item*> taken;
        {
            ItemQueue queue;
            for (uint32 i = 0; i < 100; ++i)
                queue.Enqueue(new Item(&live, 0, i));

            for (uint32 i = 0; i < 30; ++i)
            {
                Item* result = nullptr;
                REQUIRE(queue.Dequeue(result));
                taken.push_back(result);
            }
        }

        // the 70 left inside were freed, the 30 handed out are still the caller's
        REQUIRE(live.load() == 30);
        for (uint32 i = 0; i < taken.size(); ++i)
            REQUIRE(taken[i]->Sequence == i);

        for (Item* item : taken)
            delete item;

        REQUIRE(live.load() == 0);
    }

    SECTION("fully drained then refilled")
    {
        {
            ItemQueue queue;
            for (uint32 i = 0; i < 10; ++i)
                queue.Enqueue(new Item(&live, 0, i));

            Item* result = nullptr;
            while (queue.Dequeue(result))
                delete result;

            REQUIRE(live.load() == 0);

            for (uint32 i = 0; i < 7; ++i)
                queue.Enqueue(new Item(&live, 0, i));

            REQUIRE(live.load() == 7);
        }

        REQUIRE(live.load() == 0);
    }

    SECTION("empty queue")
    {
        for (uint32 i = 0; i < 1000; ++i)
        {
            ItemQueue queue;
            Item* result = nullptr;
            if (queue.Dequeue(result))
                ++live;         // would make the final check fail
        }

        REQUIRE(live.load() == 0);
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// MPSCQueue used the way Map does: heap-allocated std::function callbacks, drained by one thread
// ---------------------------------------------------------------------------------------------------------------------

namespace
{
    struct FakeMap
    {
        std::vector<uint32> Executed;
    };

    using FakeCallback = std::function<void(FakeMap*)>;
    using FakeCallbackQueue = MPSCQueue<FakeCallback>;

    // Same shape as Map::AddFarSpellCallback / the drain loop at the top of Map::DelayedUpdate.
    void AddCallback(FakeCallbackQueue& queue, FakeCallback&& callback)
    {
        queue.Enqueue(new FakeCallback(std::move(callback)));
    }

    uint32 Drain(FakeCallbackQueue& queue, FakeMap* map)
    {
        uint32 executed = 0;
        FakeCallback* callback;
        while (queue.Dequeue(callback))
        {
            (*callback)(map);
            delete callback;
            ++executed;
        }

        return executed;
    }
}

TEST_CASE("MPSCQueue of callbacks destroyed undrained releases the captures without invoking the callbacks", "[partition][queues]")
{
    // On Map destruction undrained far callbacks must not run against a half-destroyed map, but must not leak either.
    std::shared_ptr<int> captured = std::make_shared<int>(0);
    uint32 invoked = 0;

    {
        FakeCallbackQueue queue;
        for (uint32 i = 0; i < 25; ++i)
            AddCallback(queue, [captured, &invoked](FakeMap* /*map*/) { ++invoked; });

        REQUIRE(captured.use_count() == 26);
    }

    REQUIRE(invoked == 0);
    REQUIRE(captured.use_count() == 1);
}

TEST_CASE("MPSCQueue drain runs callbacks in enqueue order and a callback enqueued during the drain runs last in the same drain",
    "[partition][queues]")
{
    // A replayed far callback may defer again (or schedule a follow-up). The single drain loop must pick the new
    // entry up after everything that was queued before it, and the queue must be reusable afterwards.
    FakeCallbackQueue queue;
    FakeMap map;

    AddCallback(queue, [&queue](FakeMap* m)
    {
        m->Executed.push_back(1);
        AddCallback(queue, [&queue](FakeMap* inner)
        {
            inner->Executed.push_back(4);
            AddCallback(queue, [](FakeMap* innermost) { innermost->Executed.push_back(5); });
        });
    });
    AddCallback(queue, [](FakeMap* m) { m->Executed.push_back(2); });
    AddCallback(queue, [](FakeMap* m) { m->Executed.push_back(3); });

    REQUIRE(Drain(queue, &map) == 5);
    REQUIRE(map.Executed == std::vector<uint32>({ 1, 2, 3, 4, 5 }));

    // the last callback ran while the queue was down to its stub node; the next tick must still work
    REQUIRE(Drain(queue, &map) == 0);
    AddCallback(queue, [](FakeMap* m) { m->Executed.push_back(6); });
    REQUIRE(Drain(queue, &map) == 1);
    REQUIRE(map.Executed.back() == 6);
}

TEST_CASE("MPSCQueue drain after the producers were joined sees exactly the callbacks of that tick", "[partition][queues][stress]")
{
    // Models Map::Update / DelayedUpdate: workers enqueue during the parallel phase, the pool is joined, then one
    // thread drains. Once the producers are joined the queue is quiescent, so the drain must not miss anything.
    Watchdog watchdog("tick-shaped enqueue then drain");
    constexpr uint32 Producers = 4;
    constexpr uint32 PerProducer = 250;
    uint32 const ticks = 60 * StressScale();

    FakeCallbackQueue queue;
    uint64 wrongDrainCounts = 0;
    uint64 orderViolations = 0;
    uint64 nonEmptyAfterDrain = 0;

    for (uint32 tick = 0; tick < ticks; ++tick)
    {
        Gate gate;
        std::vector<std::thread> threads;
        for (uint32 producer = 0; producer < Producers; ++producer)
        {
            threads.emplace_back([&queue, &gate, producer]
            {
                gate.Wait();
                for (uint32 sequence = 0; sequence < PerProducer; ++sequence)
                    AddCallback(queue, [producer, sequence](FakeMap* m) { m->Executed.push_back(producer * PerProducer + sequence); });
            });
        }

        gate.Open();
        for (std::thread& thread : threads)
            thread.join();

        FakeMap map;
        if (Drain(queue, &map) != Producers * PerProducer)
            ++wrongDrainCounts;

        // every producer's callbacks replay in the order that producer deferred them
        std::vector<uint32> next(Producers, 0);
        for (uint32 id : map.Executed)
        {
            uint32 const producer = id / PerProducer;
            if (producer >= Producers || id % PerProducer != next[producer]++)
                ++orderViolations;
        }

        FakeCallback* leftover = nullptr;
        if (queue.Dequeue(leftover))
        {
            ++nonEmptyAfterDrain;
            delete leftover;
        }
    }

    REQUIRE(wrongDrainCounts == 0);
    REQUIRE(orderViolations == 0);
    REQUIRE(nonEmptyAfterDrain == 0);
}

// ---------------------------------------------------------------------------------------------------------------------
// MPSCQueue: concurrent producers
// ---------------------------------------------------------------------------------------------------------------------

TEST_CASE("MPSCQueue delivers every item exactly once and in per-producer order with a consumer running concurrently",
    "[partition][queues][stress]")
{
    Watchdog watchdog("MPSC live consumer");
    constexpr uint32 Producers = 6;
    uint32 const perProducer = 20000 * StressScale();

    std::atomic<int> live(0);
    FifoCheck check(Producers);
    bool finishedInTime = false;
    bool emptyAfterJoin = false;

    {
        ItemQueue queue;
        finishedInTime = RunConcurrentProducersWithLiveConsumer<ItemQueue, Item>(queue, live, Producers, perProducer, check);

        // producers are joined: "false" now really means empty
        Item* leftover = nullptr;
        emptyAfterJoin = !queue.Dequeue(leftover);
        delete leftover;
    }

    REQUIRE(finishedInTime);
    REQUIRE(check.Received == uint64(Producers) * perProducer);
    REQUIRE(check.UnknownProducer == 0);
    REQUIRE(check.OutOfOrder == 0);
    REQUIRE(check.AllProducersComplete(perProducer));
    REQUIRE(emptyAfterJoin);
    REQUIRE(live.load() == 0);
}

TEST_CASE("MPSCQueue holds everything concurrent producers enqueued once they are joined", "[partition][queues][stress]")
{
    // The whole backlog is held in memory before the drain, so the stress factor adds rounds instead of items.
    Watchdog watchdog("MPSC drain after join");
    constexpr uint32 Producers = 6;
    constexpr uint32 PerProducer = 15000;
    uint32 const rounds = StressScale();

    std::atomic<int> live(0);
    uint64 wrongLiveBeforeDrain = 0;
    uint64 wrongReceived = 0;
    uint64 unknownProducers = 0;
    uint64 outOfOrder = 0;
    uint64 incompleteProducers = 0;
    uint64 leakedAfterDrain = 0;

    for (uint32 round = 0; round < rounds; ++round)
    {
        ItemQueue queue;
        Gate gate;
        std::vector<std::thread> threads;
        for (uint32 producer = 0; producer < Producers; ++producer)
        {
            threads.emplace_back([&queue, &live, &gate, producer]
            {
                gate.Wait();
                for (uint32 sequence = 0; sequence < PerProducer; ++sequence)
                    queue.Enqueue(new Item(&live, producer, sequence));
            });
        }

        gate.Open();
        for (std::thread& thread : threads)
            thread.join();

        if (live.load() != int(Producers * PerProducer))
            ++wrongLiveBeforeDrain;

        // producers are joined: the first false Dequeue really means empty
        FifoCheck check(Producers);
        Item* item = nullptr;
        while (queue.Dequeue(item))
        {
            check.Record(item->Producer, item->Sequence);
            delete item;
        }

        if (check.Received != uint64(Producers) * PerProducer)
            ++wrongReceived;

        unknownProducers += check.UnknownProducer;
        outOfOrder += check.OutOfOrder;
        if (!check.AllProducersComplete(PerProducer))
            ++incompleteProducers;

        if (live.load() != 0)
            ++leakedAfterDrain;
    }

    REQUIRE(wrongLiveBeforeDrain == 0);
    REQUIRE(wrongReceived == 0);
    REQUIRE(unknownProducers == 0);
    REQUIRE(outOfOrder == 0);
    REQUIRE(incompleteProducers == 0);
    REQUIRE(leakedAfterDrain == 0);
}

TEST_CASE("MPSCQueue destructor frees what concurrent producers left behind after a partial drain", "[partition][queues][stress]")
{
    Watchdog watchdog("MPSC destructor after concurrent producers");
    constexpr uint32 Producers = 4;
    constexpr uint32 PerProducer = 8000;        // the undrained backlog stays in memory: scale rounds, not items
    uint32 const rounds = 5 * StressScale();

    std::atomic<int> live(0);
    uint64 wrongLiveBeforeDestruction = 0;
    uint64 leakedAfterDestruction = 0;

    for (uint32 round = 0; round < rounds; ++round)
    {
        uint32 consumedDuringProduction = 0;
        {
            ItemQueue queue;
            Gate gate;
            std::vector<std::thread> threads;
            for (uint32 producer = 0; producer < Producers; ++producer)
            {
                threads.emplace_back([&queue, &live, &gate, producer]
                {
                    gate.Wait();
                    for (uint32 sequence = 0; sequence < PerProducer; ++sequence)
                        queue.Enqueue(new Item(&live, producer, sequence));
                });
            }

            gate.Open();

            // take a bounded number of items while the producers run; how many succeed is irrelevant
            for (uint32 attempt = 0; attempt < PerProducer; ++attempt)
            {
                Item* item = nullptr;
                if (queue.Dequeue(item))
                {
                    delete item;
                    ++consumedDuringProduction;
                }
            }

            for (std::thread& thread : threads)
                thread.join();

            if (live.load() != int(Producers * PerProducer - consumedDuringProduction))
                ++wrongLiveBeforeDestruction;
        }

        if (live.load() != 0)
            ++leakedAfterDestruction;
    }

    REQUIRE(wrongLiveBeforeDestruction == 0);
    REQUIRE(leakedAfterDestruction == 0);
}

// ---------------------------------------------------------------------------------------------------------------------
// MPSCQueue intrusive variant (used by Metric, which worker threads log through): parity with the above
// ---------------------------------------------------------------------------------------------------------------------

TEST_CASE("MPSCQueue intrusive variant is FIFO including the single-element case and never returns its dummy node", "[partition][queues]")
{
    std::atomic<int> live(0);
    IntrusiveItemQueue queue;

    IntrusiveItem* result = nullptr;
    REQUIRE_FALSE(queue.Dequeue(result));
    REQUIRE(result == nullptr);

    // single element: Dequeue has to re-enqueue the dummy to release the last real node
    for (uint32 i = 0; i < 5; ++i)
    {
        IntrusiveItem* item = new IntrusiveItem(&live, 0, i);
        queue.Enqueue(item);

        REQUIRE(queue.Dequeue(result));
        REQUIRE(result == item);
        delete result;

        result = nullptr;
        REQUIRE_FALSE(queue.Dequeue(result));
        REQUIRE(result == nullptr);
    }

    std::vector<IntrusiveItem*> enqueued;
    for (uint32 i = 0; i < 50; ++i)
    {
        enqueued.push_back(new IntrusiveItem(&live, 0, i));
        queue.Enqueue(enqueued.back());
    }

    for (uint32 i = 0; i < 50; ++i)
    {
        REQUIRE(queue.Dequeue(result));
        REQUIRE(result == enqueued[i]);
        delete result;
    }

    REQUIRE_FALSE(queue.Dequeue(result));
    REQUIRE(live.load() == 0);
}

TEST_CASE("MPSCQueue intrusive variant destructor frees every undrained item", "[partition][queues]")
{
    std::atomic<int> live(0);

    {
        IntrusiveItemQueue queue;
        for (uint32 i = 0; i < 40; ++i)
            queue.Enqueue(new IntrusiveItem(&live, 0, i));

        // drain a few, including through the dummy re-enqueue path, then refill
        for (uint32 i = 0; i < 40; ++i)
        {
            IntrusiveItem* result = nullptr;
            REQUIRE(queue.Dequeue(result));
            REQUIRE(result->Sequence == i);
            delete result;
        }

        REQUIRE(live.load() == 0);

        for (uint32 i = 0; i < 15; ++i)
            queue.Enqueue(new IntrusiveItem(&live, 0, i));

        REQUIRE(live.load() == 15);
    }

    REQUIRE(live.load() == 0);

    {
        IntrusiveItemQueue untouched;
    }

    REQUIRE(live.load() == 0);
}

TEST_CASE("MPSCQueue intrusive variant delivers every item exactly once and in per-producer order with a consumer running concurrently",
    "[partition][queues][stress]")
{
    Watchdog watchdog("intrusive MPSC live consumer");
    constexpr uint32 Producers = 6;
    uint32 const perProducer = 20000 * StressScale();

    std::atomic<int> live(0);
    FifoCheck check(Producers);
    bool finishedInTime = false;
    bool emptyAfterJoin = false;

    {
        IntrusiveItemQueue queue;
        finishedInTime = RunConcurrentProducersWithLiveConsumer<IntrusiveItemQueue, IntrusiveItem>(queue, live, Producers, perProducer, check);

        IntrusiveItem* leftover = nullptr;
        emptyAfterJoin = !queue.Dequeue(leftover);
        delete leftover;
    }

    REQUIRE(finishedInTime);
    REQUIRE(check.Received == uint64(Producers) * perProducer);
    REQUIRE(check.UnknownProducer == 0);
    REQUIRE(check.OutOfOrder == 0);
    REQUIRE(check.AllProducersComplete(perProducer));
    REQUIRE(emptyAfterJoin);
    REQUIRE(live.load() == 0);
}
