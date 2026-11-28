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

#include "MapDeferredBuffer.h"
#include "PartitionTestFixture.h"
#include "PartitionWorkerPool.h"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <random>
#include <set>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

// PerShardDeferredBuffer<Entry> (MapDeferredBuffer.h) and the Map-level use of it that the shared
// fixture can observe (_updateObjectsBuffer -> _updateObjects, _objectsToRemoveBuffer ->
// i_objectsToRemove).
//
// Facts about the class these tests rely on (read from the header, not assumed):
//  - Init(shardCount) creates exactly shardCount slots. There is NO sentinel slot: the serial
//    spill pass runs without a fan-out context and writes the real containers directly, so
//    nothing ever pushes with shard == GetShardCount(). (A fan-out slot index is always below
//    min(GetShardCount(), 254), so it always has a buffer slot.) Push with an out-of-range shard, or
//    before Init, indexes past the end of a std::vector (undefined behaviour) - deliberately
//    not exercised here.
//  - Entry must be copy-constructible: Init is `_slots.assign(n, {})`, which instantiates the copy
//    constructor of std::vector<Entry>, so PerShardDeferredBuffer<std::unique_ptr<T>>::Init does
//    not compile (see the report). The "move-only" cases below therefore use a counting type
//    and std::shared_ptr use counts to prove that nothing is copied at run time.
//  - Pushing into the slot currently being drained from inside apply() invalidates the range-for
//    iterators (undefined behaviour) - deliberately not exercised either.

namespace
{
    using Access = MapPartitioningTestAccess;

    // Iteration multiplier for the [stress] cases: ARGUS_TEST_STRESS=<n>, default 1.
    uint32 StressScale()
    {
        char const* env = std::getenv("ARGUS_TEST_STRESS");
        if (!env)
            return 1;

        long value = std::strtol(env, nullptr, 10);
        if (value < 1)
            return 1;
        if (value > 1000)
            return 1000;
        return uint32(value);
    }

    // Lets N pool tasks wait for each other so that they are provably running at the same time
    // (on N different threads) before they start pushing. Times out instead of hanging.
    struct StartGate
    {
        explicit StartGate(uint32 expected) : Expected(expected) { }

        void ArriveAndWait()
        {
            ++Arrived;
            auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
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

    struct LifeStats
    {
        std::atomic<int64> Constructed{ 0 };
        std::atomic<int64> Copied{ 0 };
        std::atomic<int64> Moved{ 0 };
        std::atomic<int64> CopyAssigned{ 0 };
        std::atomic<int64> Destroyed{ 0 };

        // Objects currently alive (moved-from shells included). Negative = double destruction.
        int64 Live() const { return Constructed.load() + Copied.load() + Moved.load() - Destroyed.load(); }
    };

    // Non-trivial entry type that counts every special member call.
    class Tracked
    {
    public:
        Tracked(LifeStats& stats, uint32 value) : _stats(&stats), _value(value) { ++_stats->Constructed; }
        Tracked(Tracked const& other) : _stats(other._stats), _value(other._value) { ++_stats->Copied; }
        Tracked(Tracked&& other) noexcept : _stats(other._stats), _value(other._value) { ++_stats->Moved; }
        ~Tracked() { ++_stats->Destroyed; }

        // Assignments do not change the number of live objects; a copy assignment is still a copy.
        Tracked& operator=(Tracked const& other)
        {
            _stats = other._stats;
            _value = other._value;
            ++_stats->CopyAssigned;
            return *this;
        }

        Tracked& operator=(Tracked&& other) noexcept
        {
            _stats = other._stats;
            _value = other._value;
            return *this;
        }

        uint32 GetValue() const { return _value; }

    private:
        LifeStats* _stats;
        uint32 _value;
    };

    using ShardSeq = std::pair<uint32, uint32>;

    template <typename Entry>
    std::vector<Entry> DrainToVector(PerShardDeferredBuffer<Entry>& buffer)
    {
        std::vector<Entry> out;
        buffer.DrainInto([&out](Entry& entry) { out.push_back(entry); });
        return out;
    }

    // Functor with state, to prove DrainInto uses the caller's callable and does not copy it.
    struct CountingApply
    {
        void operator()(int& entry)
        {
            ++Calls;
            Sum += entry;
        }

        uint32 Calls = 0;
        int Sum = 0;
    };
}

// ---------------------------------------------------------------------------------------------
// PerShardDeferredBuffer in isolation

TEST_CASE("PerShardDeferredBuffer: a freshly initialised buffer drains nothing", "[partition][buffer]")
{
    for (uint32 shardCount : { 0u, 1u, 4u, 9u, 64u })
    {
        CAPTURE(shardCount);
        PerShardDeferredBuffer<int> buffer;
        buffer.Init(shardCount);

        uint32 calls = 0;
        buffer.DrainInto([&calls](int& /*entry*/) { ++calls; });
        REQUIRE(calls == 0);
    }

    // a default-constructed buffer (never initialised) has no slots: draining it is a no-op too
    PerShardDeferredBuffer<int> neverInitialised;
    uint32 calls = 0;
    neverInitialised.DrainInto([&calls](int& /*entry*/) { ++calls; });
    REQUIRE(calls == 0);
}

TEST_CASE("PerShardDeferredBuffer: Init creates one usable slot per shard", "[partition][buffer]")
{
    for (uint32 shardCount : { 1u, 2u, 4u, 9u, 16u, 256u })
    {
        CAPTURE(shardCount);
        PerShardDeferredBuffer<uint32> buffer;
        buffer.Init(shardCount);

        // highest index first, so that a slot count that was one too small would be hit at once
        for (uint32 shard = shardCount; shard-- > 0;)
            buffer.Push(shard, shard);

        std::vector<uint32> drained = DrainToVector(buffer);
        REQUIRE(drained.size() == shardCount);
        for (uint32 shard = 0; shard < shardCount; ++shard)
            REQUIRE(drained[shard] == shard);
    }
}

TEST_CASE("PerShardDeferredBuffer: drain replays shard-major then push order", "[partition][buffer]")
{
    PerShardDeferredBuffer<ShardSeq> buffer;
    buffer.Init(3);

    // chronological push order deliberately disagrees with shard order
    uint32 stamp = 0;
    for (uint32 shard : { 2u, 0u, 1u, 0u, 2u, 2u, 1u, 0u })
        buffer.Push(shard, { shard, stamp++ });

    std::vector<ShardSeq> const expected =
    {
        { 0, 1 }, { 0, 3 }, { 0, 7 },
        { 1, 2 }, { 1, 6 },
        { 2, 0 }, { 2, 4 }, { 2, 5 }
    };
    REQUIRE(DrainToVector(buffer) == expected);
}

TEST_CASE("PerShardDeferredBuffer: empty slots are skipped wherever they are", "[partition][buffer]")
{
    PerShardDeferredBuffer<int> buffer;
    buffer.Init(5);

    SECTION("only the last slot")
    {
        buffer.Push(4, 40);
        buffer.Push(4, 41);
        REQUIRE(DrainToVector(buffer) == std::vector<int>{ 40, 41 });
    }

    SECTION("only the first slot")
    {
        buffer.Push(0, 1);
        REQUIRE(DrainToVector(buffer) == std::vector<int>{ 1 });
    }

    SECTION("holes between used slots")
    {
        buffer.Push(3, 30);
        buffer.Push(1, 10);
        buffer.Push(3, 31);
        REQUIRE(DrainToVector(buffer) == std::vector<int>{ 10, 30, 31 });
    }
}

TEST_CASE("PerShardDeferredBuffer: duplicate entries are kept and replayed individually", "[partition][buffer]")
{
    // The buffer is a log, not a set: de-duplication is the job of the real container
    // (e.g. i_objectsToRemove is a std::set).
    PerShardDeferredBuffer<int> buffer;
    buffer.Init(2);
    buffer.Push(0, 7);
    buffer.Push(0, 7);
    buffer.Push(1, 7);
    buffer.Push(0, 7);

    REQUIRE(DrainToVector(buffer) == std::vector<int>{ 7, 7, 7, 7 });
}

TEST_CASE("PerShardDeferredBuffer: drain empties every slot and the buffer is reusable", "[partition][buffer]")
{
    PerShardDeferredBuffer<ShardSeq> buffer;
    buffer.Init(4);

    for (uint32 round = 0; round < 50; ++round)
    {
        CAPTURE(round);
        std::vector<ShardSeq> expected;
        // a different slot is left empty every round, and sizes change from round to round
        for (uint32 shard = 0; shard < 4; ++shard)
        {
            if (shard == round % 4)
                continue;

            for (uint32 seq = 0; seq <= (round + shard) % 7; ++seq)
                expected.emplace_back(shard, round * 100 + seq);
        }

        // push in reverse so that shard-major ordering is the buffer's doing, not the caller's
        for (auto itr = expected.rbegin(); itr != expected.rend(); ++itr)
            buffer.Push(itr->first, *itr);

        std::vector<ShardSeq> drained = DrainToVector(buffer);
        // within a shard the reversed pushes come back reversed; compare per shard
        std::vector<ShardSeq> expectedDrain;
        for (uint32 shard = 0; shard < 4; ++shard)
            for (auto itr = expected.rbegin(); itr != expected.rend(); ++itr)
                if (itr->first == shard)
                    expectedDrain.push_back(*itr);
        REQUIRE(drained == expectedDrain);

        // nothing from this round (or any earlier one) is replayed a second time
        REQUIRE(DrainToVector(buffer).empty());
        REQUIRE(DrainToVector(buffer).empty());
    }
}

TEST_CASE("PerShardDeferredBuffer: Init after use drops stale entries and resizes", "[partition][buffer]")
{
    LifeStats stats;
    {
        PerShardDeferredBuffer<Tracked> buffer;
        buffer.Init(4);
        for (uint32 i = 0; i < 12; ++i)
            buffer.Push(i % 4, Tracked(stats, i));
        REQUIRE(stats.Live() == 12);

        SECTION("same shard count")
        {
            buffer.Init(4);
        }

        SECTION("fewer shards")
        {
            buffer.Init(2);
        }

        SECTION("more shards")
        {
            buffer.Init(9);
        }

        SECTION("zero shards")
        {
            buffer.Init(0);
        }

        // the stale entries were destroyed by Init itself, not leaked and not kept for replay
        REQUIRE(stats.Live() == 0);
        uint32 calls = 0;
        buffer.DrainInto([&calls](Tracked& /*entry*/) { ++calls; });
        REQUIRE(calls == 0);
    }
    REQUIRE(stats.Live() == 0);
    REQUIRE(stats.Copied.load() == 0);
    REQUIRE(stats.CopyAssigned.load() == 0);
}

TEST_CASE("PerShardDeferredBuffer: Init can grow and shrink the slot count between uses", "[partition][buffer]")
{
    PerShardDeferredBuffer<uint32> buffer;
    for (uint32 shardCount : { 2u, 9u, 1u, 16u, 4u })
    {
        CAPTURE(shardCount);
        buffer.Init(shardCount);

        std::vector<uint32> expected;
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            buffer.Push(shardCount - 1 - shard, shardCount - 1 - shard);
            expected.push_back(shard);
        }

        REQUIRE(DrainToVector(buffer) == expected);
        REQUIRE(DrainToVector(buffer).empty());
    }
}

TEST_CASE("PerShardDeferredBuffer: entries are moved in and can be moved out by apply", "[partition][buffer]")
{
    PerShardDeferredBuffer<std::shared_ptr<int>> buffer;
    buffer.Init(3);

    std::shared_ptr<int> first = std::make_shared<int>(11);
    std::weak_ptr<int> const firstWatch = first;
    int* const firstAddress = first.get();
    buffer.Push(1, std::move(first));
    REQUIRE(first == nullptr);
    // the buffer holds the only reference: the pointer was moved all the way in, never copied
    REQUIRE(firstWatch.use_count() == 1);
    buffer.Push(0, std::make_shared<int>(22));
    buffer.Push(2, std::make_shared<int>(33));
    buffer.Push(1, std::make_shared<int>(44));
    REQUIRE(firstWatch.use_count() == 1);

    // apply receives the stored element itself (a mutable lvalue), so ownership can be taken
    std::vector<std::shared_ptr<int>> taken;
    long extraOwnersInApply = 0;
    buffer.DrainInto([&](std::shared_ptr<int>& entry)
    {
        // the buffer's element is the only owner until apply takes it
        extraOwnersInApply += entry.use_count() - 1;
        taken.push_back(std::move(entry));
    });
    REQUIRE(extraOwnersInApply == 0);

    REQUIRE(taken.size() == 4);
    REQUIRE(*taken[0] == 22);
    REQUIRE(*taken[1] == 11);
    REQUIRE(taken[1].get() == firstAddress);
    REQUIRE(*taken[2] == 44);
    REQUIRE(*taken[3] == 33);
    for (std::shared_ptr<int> const& ptr : taken)
        REQUIRE(ptr.use_count() == 1);

    // an entry that apply leaves alone is released by the drain itself and never replayed
    std::shared_ptr<int> kept = std::make_shared<int>(55);
    std::weak_ptr<int> const keptWatch = kept;
    buffer.Push(0, std::move(kept));
    uint32 calls = 0;
    buffer.DrainInto([&calls](std::shared_ptr<int>& entry) { calls += (entry && *entry == 55) ? 1 : 0; });
    REQUIRE(calls == 1);
    REQUIRE(keptWatch.expired());
    buffer.DrainInto([&calls](std::shared_ptr<int>& /*entry*/) { ++calls; });
    REQUIRE(calls == 1);
}

TEST_CASE("PerShardDeferredBuffer: entries are never copied behind the caller's back", "[partition][buffer]")
{
    LifeStats stats;
    PerShardDeferredBuffer<Tracked> buffer;
    buffer.Init(2);

    // rvalue pushes: no copy at all, however often the slot's vector reallocates
    for (uint32 i = 0; i < 1000; ++i)
        buffer.Push(i % 2, Tracked(stats, i));
    REQUIRE(stats.Constructed.load() == 1000);
    REQUIRE(stats.Copied.load() == 0);
    REQUIRE(stats.Live() == 1000);

    // lvalue push: exactly the one copy made for the by-value parameter
    Tracked keeper(stats, 5000);
    buffer.Push(1, keeper);
    REQUIRE(stats.Copied.load() == 1);
    REQUIRE(keeper.GetValue() == 5000);
    REQUIRE(stats.Live() == 1002);

    // draining hands out references: no copy, no move
    int64 const movedBeforeDrain = stats.Moved.load();
    uint64 sum = 0;
    uint32 calls = 0;
    buffer.DrainInto([&](Tracked& entry)
    {
        ++calls;
        sum += entry.GetValue();
    });
    REQUIRE(calls == 1001);
    REQUIRE(sum == uint64(999) * 1000 / 2 + 5000);
    REQUIRE(stats.Copied.load() == 1);
    REQUIRE(stats.CopyAssigned.load() == 0);
    REQUIRE(stats.Moved.load() == movedBeforeDrain);

    // every buffered entry was destroyed by the drain, while the buffer itself is still alive;
    // only `keeper` remains
    REQUIRE(stats.Live() == 1);
}

TEST_CASE("PerShardDeferredBuffer: undrained entries are destroyed exactly once with the buffer", "[partition][buffer]")
{
    LifeStats stats;
    {
        PerShardDeferredBuffer<Tracked> buffer;
        buffer.Init(3);
        for (uint32 i = 0; i < 100; ++i)
            buffer.Push(i % 3, Tracked(stats, i));

        // drain once, push again, and leave the second batch undrained
        buffer.DrainInto([](Tracked& /*entry*/) { });
        REQUIRE(stats.Live() == 0);

        for (uint32 i = 0; i < 37; ++i)
            buffer.Push(i % 3, Tracked(stats, i));
        REQUIRE(stats.Live() == 37);
    }

    REQUIRE(stats.Constructed.load() == 137);
    REQUIRE(stats.Copied.load() == 0);
    // constructions (including move constructions) and destructions balance: no leak, no double destroy
    REQUIRE(stats.Live() == 0);
}

TEST_CASE("PerShardDeferredBuffer: DrainInto uses the caller's callable without copying it", "[partition][buffer]")
{
    PerShardDeferredBuffer<int> buffer;
    buffer.Init(3);
    for (int i = 1; i <= 10; ++i)
        buffer.Push(uint32(i) % 3, i);

    // an lvalue functor keeps its state: it was not copied into the drain
    CountingApply apply;
    buffer.DrainInto(apply);
    REQUIRE(apply.Calls == 10);
    REQUIRE(apply.Sum == 55);

    // a callable taking the entry by value or by const reference works as well
    buffer.Push(0, 3);
    buffer.Push(2, 4);
    int byValue = 0;
    buffer.DrainInto([&byValue](int entry) { byValue += entry; });
    REQUIRE(byValue == 7);

    buffer.Push(1, 8);
    int byConstRef = 0;
    buffer.DrainInto([&byConstRef](int const& entry) { byConstRef += entry; });
    REQUIRE(byConstRef == 8);
}

TEST_CASE("PerShardDeferredBuffer: apply is handed the stored element itself and not a copy", "[partition][buffer]")
{
    // Map::DrainDeferredBuffers's lambdas take `Entry&`. Each entry is the ONLY owner of its
    // value, so inside apply a use count of 1 means "this is the buffer's own element" (a
    // temporary copy would show 2), and resetting it must release the value at once (resetting a
    // copy would keep the value alive until the slot is cleared).
    PerShardDeferredBuffer<std::shared_ptr<uint32>> buffer;
    buffer.Init(2);

    std::vector<std::weak_ptr<uint32>> watches;
    for (uint32 i = 0; i < 3; ++i)
    {
        std::shared_ptr<uint32> value = std::make_shared<uint32>(i);
        watches.push_back(value);
        buffer.Push(i == 1 ? 0 : 1, std::move(value));
    }

    std::vector<uint32> order;
    std::vector<long> useCountsInApply;
    std::vector<bool> releasedByReset;
    buffer.DrainInto([&](std::shared_ptr<uint32>& entry)
    {
        uint32 const index = *entry;
        order.push_back(index);
        useCountsInApply.push_back(entry.use_count());
        entry.reset();
        releasedByReset.push_back(watches[index].expired());
    });

    REQUIRE(order == std::vector<uint32>{ 1, 0, 2 });
    REQUIRE(useCountsInApply == std::vector<long>{ 1, 1, 1 });
    REQUIRE(releasedByReset == std::vector<bool>{ true, true, true });
}

TEST_CASE("PerShardDeferredBuffer: an exception from apply propagates and loses no entry", "[partition][buffer]")
{
    PerShardDeferredBuffer<int> buffer;
    buffer.Init(3);
    buffer.Push(0, 1);
    buffer.Push(0, 2);
    buffer.Push(1, 3);
    buffer.Push(1, 4);
    buffer.Push(1, 5);
    buffer.Push(2, 6);

    std::vector<uint32> applied(7, 0);
    bool throwOnFour = true;
    auto apply = [&](int& entry)
    {
        if (entry == 4 && throwOnFour)
            throw std::runtime_error("apply failed");
        ++applied[size_t(entry)];
    };

    REQUIRE_THROWS_AS(buffer.DrainInto(apply), std::runtime_error);

    // everything before the failing entry was applied, nothing after it was touched
    REQUIRE(applied[1] == 1);
    REQUIRE(applied[2] == 1);
    REQUIRE(applied[3] == 1);
    REQUIRE(applied[4] == 0);
    REQUIRE(applied[5] == 0);
    REQUIRE(applied[6] == 0);

    // the buffer is still usable; the failing entry and everything after it is still there
    throwOnFour = false;
    buffer.DrainInto(apply);

    // slots that were completely drained before the failure are not replayed
    REQUIRE(applied[1] == 1);
    REQUIRE(applied[2] == 1);
    // No entry was lost. Entry 3 shares the failing slot; a slot is only cleared once it was
    // replayed completely, so today entry 3 is applied a second time. Only "at least once" is
    // pinned: exactly-once would be the better contract and must not fail this test if adopted.
    REQUIRE(applied[3] >= 1);
    REQUIRE(applied[3] <= 2);
    REQUIRE(applied[4] == 1);
    REQUIRE(applied[5] == 1);
    REQUIRE(applied[6] == 1);

    uint32 calls = 0;
    buffer.DrainInto([&calls](int& /*entry*/) { ++calls; });
    REQUIRE(calls == 0);
}

TEST_CASE("PerShardDeferredBuffer: two buffers do not share slots", "[partition][buffer]")
{
    // Map owns eight of these side by side, all initialised with the same shard count.
    PerShardDeferredBuffer<int> first;
    PerShardDeferredBuffer<int> second;
    first.Init(2);
    second.Init(2);

    first.Push(0, 1);
    second.Push(0, 2);
    first.Push(1, 3);

    REQUIRE(DrainToVector(second) == std::vector<int>{ 2 });
    REQUIRE(DrainToVector(first) == std::vector<int>{ 1, 3 });

    // re-initialising one leaves the other's pending entries alone
    first.Push(1, 4);
    second.Push(1, 5);
    second.Init(2);
    REQUIRE(DrainToVector(first) == std::vector<int>{ 4 });
    REQUIRE(DrainToVector(second).empty());
}

TEST_CASE("PerShardDeferredBuffer: large volume in one slot keeps push order", "[partition][buffer]")
{
    uint32 const count = 200000;
    PerShardDeferredBuffer<uint32> buffer;
    buffer.Init(4);
    for (uint32 i = 0; i < count; ++i)
        buffer.Push(2, i);

    uint32 next = 0;
    uint32 outOfOrder = 0;
    buffer.DrainInto([&](uint32& entry)
    {
        if (entry != next)
            ++outOfOrder;
        ++next;
    });
    REQUIRE(next == count);
    REQUIRE(outOfOrder == 0);
    REQUIRE(DrainToVector(buffer).empty());
}

TEST_CASE("PerShardDeferredBuffer: the largest configurable shard count works sparsely", "[partition][buffer]")
{
    // 64x64 is the largest layout the Map.Partitioning.MapIds parser accepts
    uint32 const shardCount = 64 * 64;
    PerShardDeferredBuffer<ShardSeq> buffer;
    buffer.Init(shardCount);

    buffer.Push(shardCount - 1, { shardCount - 1, 0 });
    buffer.Push(0, { 0, 1 });
    buffer.Push(2048, { 2048, 2 });
    buffer.Push(0, { 0, 3 });

    std::vector<ShardSeq> const expected = { { 0, 1 }, { 0, 3 }, { 2048, 2 }, { shardCount - 1, 0 } };
    REQUIRE(DrainToVector(buffer) == expected);

    // dense: one entry in every slot, pushed in a scrambled order (1031 is coprime with 4096)
    for (uint32 i = 0; i < shardCount; ++i)
    {
        uint32 shard = (i * 1031) % shardCount;
        buffer.Push(shard, { shard, i });
    }

    std::vector<ShardSeq> dense = DrainToVector(buffer);
    REQUIRE(dense.size() == shardCount);
    uint32 misplaced = 0;
    for (uint32 shard = 0; shard < shardCount; ++shard)
        if (dense[shard].first != shard)
            ++misplaced;
    REQUIRE(misplaced == 0);
}

// ---------------------------------------------------------------------------------------------
// PerShardDeferredBuffer + real PartitionWorkerPool workers

TEST_CASE("PerShardDeferredBuffer: concurrent pushes into disjoint slots are all drained exactly once in order", "[partition][buffer]")
{
    uint32 const shardCount = 8;
    uint32 const basePerShard = 20000;

    PerShardDeferredBuffer<ShardSeq> buffer;
    buffer.Init(shardCount);

    StartGate gate(shardCount);
    {
        PartitionWorkerPool pool(shardCount);
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            pool.Submit([&buffer, &gate, shard, basePerShard]()
            {
                // every task is inside its body before the first push happens anywhere
                gate.ArriveAndWait();
                uint32 const count = basePerShard + shard * 37;
                for (uint32 seq = 0; seq < count; ++seq)
                    buffer.Push(shard, { shard, seq });
            });
        }
        pool.WaitAll();
    }

    REQUIRE_FALSE(gate.TimedOut.load());
    REQUIRE(gate.Arrived.load() == shardCount);

    // serial drain on the main thread: shard-major, each shard's own push order, nothing missing
    // and nothing twice
    uint32 expectedShard = 0;
    uint32 expectedSeq = 0;
    uint64 total = 0;
    uint64 violations = 0;
    buffer.DrainInto([&](ShardSeq& entry)
    {
        ++total;
        while (expectedShard < shardCount && expectedSeq == basePerShard + expectedShard * 37)
        {
            ++expectedShard;
            expectedSeq = 0;
        }

        if (entry.first != expectedShard || entry.second != expectedSeq)
            ++violations;
        ++expectedSeq;
    });

    uint64 expectedTotal = 0;
    for (uint32 shard = 0; shard < shardCount; ++shard)
        expectedTotal += basePerShard + shard * 37;
    REQUIRE(violations == 0);
    REQUIRE(total == expectedTotal);
    REQUIRE(DrainToVector(buffer).empty());
}

TEST_CASE("PerShardDeferredBuffer: non-trivial entries pushed by workers are neither leaked nor copied", "[partition][buffer]")
{
    uint32 const shardCount = 4;
    uint32 const perShard = 5000;

    LifeStats stats;
    PerShardDeferredBuffer<Tracked> tracked;
    PerShardDeferredBuffer<std::shared_ptr<uint32>> owned;
    tracked.Init(shardCount);
    owned.Init(shardCount);

    StartGate gate(shardCount);
    {
        PartitionWorkerPool pool(shardCount);
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            pool.Submit([&, shard]()
            {
                gate.ArriveAndWait();
                for (uint32 seq = 0; seq < perShard; ++seq)
                {
                    tracked.Push(shard, Tracked(stats, shard * perShard + seq));
                    owned.Push(shard, std::make_shared<uint32>(shard * perShard + seq));
                }
            });
        }
        pool.WaitAll();
    }

    REQUIRE_FALSE(gate.TimedOut.load());
    REQUIRE(stats.Constructed.load() == int64(shardCount) * perShard);
    REQUIRE(stats.Copied.load() == 0);
    REQUIRE(stats.Live() == int64(shardCount) * perShard);

    // values were generated so that shard-major + push order is simply 0, 1, 2, ...
    uint32 next = 0;
    uint32 violations = 0;
    tracked.DrainInto([&](Tracked& entry)
    {
        if (entry.GetValue() != next)
            ++violations;
        ++next;
    });
    REQUIRE(violations == 0);
    REQUIRE(next == shardCount * perShard);
    REQUIRE(stats.Live() == 0);

    std::vector<std::shared_ptr<uint32>> taken;
    owned.DrainInto([&taken](std::shared_ptr<uint32>& entry) { taken.push_back(std::move(entry)); });
    REQUIRE(taken.size() == size_t(shardCount) * perShard);
    violations = 0;
    for (uint32 i = 0; i < taken.size(); ++i)
        if (!taken[i] || *taken[i] != i || taken[i].use_count() != 1)
            ++violations;
    REQUIRE(violations == 0);
}

TEST_CASE("PerShardDeferredBuffer: add and remove pairs replayed after a parallel phase match a serial reference", "[partition][buffer]")
{
    // Mirrors Map::_updateObjectsBuffer / _worldObjectsBuffer: one buffer carries {key, add?},
    // every key is only ever touched by one shard, and the drain replays insert/erase into a
    // std::set. The result must equal applying each shard's operations chronologically.
    uint32 const shardCount = 4;
    uint32 const keysPerShard = 300;
    uint32 const opsPerShard = 20000;

    std::vector<std::vector<std::pair<uint32, bool>>> ops(shardCount);
    std::set<uint32> reference;
    std::set<uint32> real;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        std::mt19937 rng(1234u + shard);
        // some keys are already present before the "tick"
        for (uint32 key = 0; key < keysPerShard; key += 3)
        {
            reference.insert(shard * keysPerShard + key);
            real.insert(shard * keysPerShard + key);
        }

        ops[shard].reserve(opsPerShard);
        for (uint32 i = 0; i < opsPerShard; ++i)
        {
            uint32 key = shard * keysPerShard + rng() % keysPerShard;
            bool add = (rng() & 1) != 0;
            ops[shard].emplace_back(key, add);
            if (add)
                reference.insert(key);
            else
                reference.erase(key);
        }
    }

    PerShardDeferredBuffer<std::pair<uint32, bool>> buffer;
    buffer.Init(shardCount);

    StartGate gate(shardCount);
    {
        PartitionWorkerPool pool(shardCount);
        // submitted last shard first: submission order must not matter
        for (uint32 shard = shardCount; shard-- > 0;)
        {
            pool.Submit([&buffer, &gate, &ops, shard]()
            {
                gate.ArriveAndWait();
                for (std::pair<uint32, bool> const& op : ops[shard])
                    buffer.Push(shard, op);
            });
        }
        pool.WaitAll();
    }
    REQUIRE_FALSE(gate.TimedOut.load());

    uint32 applied = 0;
    buffer.DrainInto([&](std::pair<uint32, bool>& entry)
    {
        ++applied;
        if (entry.second)
            real.insert(entry.first);
        else
            real.erase(entry.first);
    });

    REQUIRE(applied == shardCount * opsPerShard);
    REQUIRE(real == reference);
}

TEST_CASE("PerShardDeferredBuffer: many parallel push and serial drain rounds on one buffer", "[partition][buffer][stress]")
{
    // Fewer threads than shards: which thread serves a given slot changes from round to round,
    // exactly as with Map's lazily created pool; only "one task per slot per round" is constant.
    uint32 const shardCount = 6;
    uint32 const rounds = 600 * StressScale();

    PerShardDeferredBuffer<ShardSeq> buffer;
    buffer.Init(shardCount);
    PartitionWorkerPool pool(3);

    std::mt19937 rng(987654321u);
    std::vector<uint32> counts(shardCount);
    uint64 violations = 0;
    uint64 drained = 0;
    uint64 expectedDrained = 0;
    uint64 leftovers = 0;

    for (uint32 round = 0; round < rounds; ++round)
    {
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            // 0..400 entries, with empty slots now and then
            counts[shard] = (rng() % 5 == 0) ? 0 : rng() % 401;
            expectedDrained += counts[shard];
            if (!counts[shard])
                continue;

            uint32 const count = counts[shard];
            pool.Submit([&buffer, shard, round, count]()
            {
                for (uint32 seq = 0; seq < count; ++seq)
                    buffer.Push(shard, { shard, round * 1000 + seq });
            });
        }
        pool.WaitAll();

        uint32 shard = 0;
        uint32 seq = 0;
        buffer.DrainInto([&](ShardSeq& entry)
        {
            ++drained;
            while (shard < shardCount && seq == counts[shard])
            {
                ++shard;
                seq = 0;
            }

            if (shard >= shardCount || entry.first != shard || entry.second != round * 1000 + seq)
                ++violations;
            ++seq;
        });

        buffer.DrainInto([&leftovers](ShardSeq& /*entry*/) { ++leftovers; });
    }

    REQUIRE(violations == 0);
    REQUIRE(leftovers == 0);
    REQUIRE(drained == expectedDrained);
}

namespace
{
    // Single-threaded fan-out ownership (see PartitionDeferredOps.cpp): builds the plan of a fan-out
    // tick for `anchors` and ends it on destruction; declare the ShardScope after it.
    class OwnershipScope
    {
    public:
        OwnershipScope(Map& map, std::vector<WorldObject*> const& anchors) : _map(map) { Access::BuildFanOutPlan(map, anchors); }
        ~OwnershipScope() { Access::EndFanOutOwnership(_map); }

        OwnershipScope(OwnershipScope const&) = delete;
        OwnershipScope& operator=(OwnershipScope const&) = delete;

        uint32 SlotAt(Position const& pos) const
        {
            GridCoord grid = PartitionTestMap::GridAt(pos);
            Optional<uint32> owner = _map.GetFanOutGridOwner(grid.x_coord, grid.y_coord);
            if (!owner)
                throw std::logic_error("OwnershipScope::SlotAt: no slot owns this position");
            return *owner;
        }

    private:
        Map& _map;
    };

    // A hook point inside Map::Update after the slot tasks joined and the per-shard buffers were
    // drained: the serial spill pass (MP-057), whose cell visits run on the calling thread without a
    // fan-out context. Two active "jumper" objects stand at `home` (put it next to an existing anchor
    // so they join its component and do not take a slot of their own). When armed, the first update
    // of either of them teleports both (raw, no grid bookkeeping) into a loaded grid no anchor owns;
    // whichever of them is visited after that cannot visit its cells from its slot and is handed to
    // the spill pass, which visits Observer's cell exactly once. Restore() after every armed update.
    class SpillProbe
    {
    public:
        SpillProbe(PartitionTestMap& fixture, Position const& home, Position const& spillPos)
            : _homeA(home), _homeB(home.GetPositionX() + 5.0f, home.GetPositionY(), 0.0f, 0.0f), _spillPos(spillPos)
        {
            // only an active object loads a grid: load it with one and take that away again
            TestWorldObject* loader = fixture.AddObject(spillPos.GetPositionX() + 20.0f, spillPos.GetPositionY() + 20.0f, true);
            fixture.DestroyObject(loader);

            JumperA = fixture.AddObject(_homeA, true);
            JumperB = fixture.AddObject(_homeB, true);
            Observer = fixture.AddObject(spillPos, false);

            auto jump = [this](TestWorldObject& /*self*/, uint32 /*diff*/)
            {
                if (!_armed.exchange(false))
                    return;
                JumperA->TeleportRaw(_spillPos.GetPositionX() + 2.0f, _spillPos.GetPositionY());
                JumperB->TeleportRaw(_spillPos.GetPositionX() - 2.0f, _spillPos.GetPositionY());
            };
            JumperA->SetUpdateHook(jump);
            JumperB->SetUpdateHook(jump);
        }

        void Arm() { _armed = true; }

        void Restore()
        {
            JumperA->TeleportRaw(_homeA.GetPositionX(), _homeA.GetPositionY());
            JumperB->TeleportRaw(_homeB.GetPositionX(), _homeB.GetPositionY());
        }

        // Arm + Map::Update + Restore.
        void ArmedUpdate(PartitionTestMap& fixture)
        {
            Arm();
            fixture.UpdateOnly();
            Restore();
        }

        static constexpr uint32 ObjectCount = 3;

        TestWorldObject* JumperA = nullptr;
        TestWorldObject* JumperB = nullptr;
        TestWorldObject* Observer = nullptr;

    private:
        Position _homeA;
        Position _homeB;
        Position _spillPos;
        std::atomic<bool> _armed{ false };
    };

    // Far from every ShardCenter of 2x2 and 3x3 layouts (3.75 grids), so no anchor footprint reaches it.
    Position FarSpillPoint(PartitionTestMap const& fixture, uint32 shard)
    {
        Position center = fixture.ShardCenter(shard);
        return Position(center.GetPositionX() + 100.0f, center.GetPositionY() + 2100.0f, 0.0f, 0.0f);
    }

    Position NextTo(Position const& pos)
    {
        return Position(pos.GetPositionX() + 20.0f, pos.GetPositionY() + 20.0f, 0.0f, 0.0f);
    }
}

// ---------------------------------------------------------------------------------------------
// Map-level use: _updateObjectsBuffer

TEST_CASE("Map deferred buffers: AddUpdateObject outside a fan-out context writes the real container directly", "[partition][buffer]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(2));

    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);

    map.AddUpdateObject(obj);
    REQUIRE(Access::IsInUpdateObjects(map, obj));
    REQUIRE(Access::GetUpdateObjectsSize(map) == 1);

    // nothing was buffered on the side: a drain neither removes nor duplicates it
    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::IsInUpdateObjects(map, obj));
    REQUIRE(Access::GetUpdateObjectsSize(map) == 1);

    map.RemoveUpdateObject(obj);
    REQUIRE_FALSE(Access::IsInUpdateObjects(map, obj));
    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
}

TEST_CASE("Map deferred buffers: AddUpdateObject from a shard worker is invisible until the drain", "[partition][buffer]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(1));

    {
        Access::ShardScope scope(map, 1);
        map.AddUpdateObject(obj);
        REQUIRE_FALSE(Access::IsInUpdateObjects(map, obj));
        REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
    }

    // leaving the worker context does not flush anything by itself
    REQUIRE_FALSE(Access::IsInUpdateObjects(map, obj));

    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::IsInUpdateObjects(map, obj));
    REQUIRE(Access::GetUpdateObjectsSize(map) == 1);

    // the drain consumed the entry: after a direct removal a second drain does not bring it back
    map.RemoveUpdateObject(obj);
    Access::DrainDeferredBuffers(map);
    REQUIRE_FALSE(Access::IsInUpdateObjects(map, obj));
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
}

TEST_CASE("Map deferred buffers: RemoveUpdateObject from a shard worker keeps the object until the drain", "[partition][buffer]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(3));

    map.AddUpdateObject(obj);
    REQUIRE(Access::IsInUpdateObjects(map, obj));

    {
        Access::ShardScope scope(map, 3);
        map.RemoveUpdateObject(obj);
        REQUIRE(Access::IsInUpdateObjects(map, obj));
    }
    REQUIRE(Access::IsInUpdateObjects(map, obj));

    Access::DrainDeferredBuffers(map);
    REQUIRE_FALSE(Access::IsInUpdateObjects(map, obj));
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);

    // consumed: a direct add is not undone by a later drain
    map.AddUpdateObject(obj);
    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::IsInUpdateObjects(map, obj));
    map.RemoveUpdateObject(obj);
}

TEST_CASE("Map deferred buffers: add and remove of one object within one shard replay chronologically", "[partition][buffer]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    TestWorldObject* addedThenRemoved = fixture.AddObject(fixture.ShardCenter(0));
    Position center = fixture.ShardCenter(0);
    TestWorldObject* removedThenAdded = fixture.AddObject(center.GetPositionX() + 5.0f, center.GetPositionY());
    TestWorldObject* toggledOften = fixture.AddObject(center.GetPositionX(), center.GetPositionY() + 5.0f);

    // removedThenAdded starts inside the real container
    map.AddUpdateObject(removedThenAdded);

    {
        Access::ShardScope scope(map, 0);
        map.AddUpdateObject(addedThenRemoved);
        map.RemoveUpdateObject(removedThenAdded);
        map.RemoveUpdateObject(addedThenRemoved);
        map.AddUpdateObject(removedThenAdded);

        // interleaved with the others; the last word is "add"
        for (uint32 i = 0; i < 5; ++i)
        {
            map.AddUpdateObject(toggledOften);
            map.RemoveUpdateObject(toggledOften);
        }
        map.AddUpdateObject(toggledOften);

        // nothing has been applied yet
        REQUIRE_FALSE(Access::IsInUpdateObjects(map, addedThenRemoved));
        REQUIRE(Access::IsInUpdateObjects(map, removedThenAdded));
        REQUIRE_FALSE(Access::IsInUpdateObjects(map, toggledOften));
    }

    Access::DrainDeferredBuffers(map);
    REQUIRE_FALSE(Access::IsInUpdateObjects(map, addedThenRemoved));
    REQUIRE(Access::IsInUpdateObjects(map, removedThenAdded));
    REQUIRE(Access::IsInUpdateObjects(map, toggledOften));
    REQUIRE(Access::GetUpdateObjectsSize(map) == 2);

    map.RemoveUpdateObject(removedThenAdded);
    map.RemoveUpdateObject(toggledOften);
}

TEST_CASE("Map deferred buffers: entries of different shards replay shard-major not chronologically", "[partition][buffer]")
{
    // Documented at Map::AddUpdateObject: DrainInto replays all of shard 0's entries, then shard
    // 1's and so on. That is only sound because one object's calls always come from one shard.
    // This pins what happens if that precondition is ever broken, so that a change to the replay
    // order (or to the precondition) cannot go unnoticed.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    TestWorldObject* lateRemoveLoses = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* lateAddLoses = fixture.AddObject(fixture.ShardCenter(1));

    // chronologically: add (shard 1) THEN remove (shard 0); replay: remove, add -> present
    {
        Access::ShardScope scope(map, 1);
        map.AddUpdateObject(lateRemoveLoses);
    }
    {
        Access::ShardScope scope(map, 0);
        map.RemoveUpdateObject(lateRemoveLoses);
    }

    // chronologically: remove (shard 3) THEN add (shard 2); replay: add, remove -> absent
    {
        Access::ShardScope scope(map, 3);
        map.RemoveUpdateObject(lateAddLoses);
    }
    {
        Access::ShardScope scope(map, 2);
        map.AddUpdateObject(lateAddLoses);
    }

    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::IsInUpdateObjects(map, lateRemoveLoses));
    REQUIRE_FALSE(Access::IsInUpdateObjects(map, lateAddLoses));

    map.RemoveUpdateObject(lateRemoveLoses);
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
}

TEST_CASE("Map deferred buffers: every shard of the layout has its own slot", "[partition][buffer]")
{
    struct LayoutCase
    {
        char const* Layout;
        uint32 ShardCount;
    };

    // "" = map not opted in at all: still one shard and one slot
    for (LayoutCase const& layoutCase : { LayoutCase{ "2x2", 4 }, LayoutCase{ "3x3", 9 }, LayoutCase{ "4x2", 8 }, LayoutCase{ "1x1", 1 },
        LayoutCase{ "", 1 } })
    {
        CAPTURE(layoutCase.Layout);
        PartitionTestMap fixture(PartitionTestMap::FirstMapId + 7, layoutCase.Layout, 0);
        Map& map = fixture.GetMap();
        uint32 const shardCount = fixture.GetShardCount();
        REQUIRE(shardCount == layoutCase.ShardCount);

        std::vector<TestWorldObject*> updateObjects;
        std::vector<TestWorldObject*> victims;
        std::vector<ObjectGuid> doomed;
        for (uint32 shard = 0; shard < shardCount; ++shard)
        {
            // ShardCenter needs a layout; any world position will do for the map that has none
            Position center = layoutCase.Layout[0] ? fixture.ShardCenter(shard) : Position(100.0f, 100.0f);
            updateObjects.push_back(fixture.AddObject(center));
            victims.push_back(fixture.AddObject(center.GetPositionX() + 5.0f, center.GetPositionY()));
            doomed.push_back(victims.back()->GetGUID());
        }

        // A removal is buffered only by a slot that owns the object (MP-017), so on a partitioned map
        // let every victim anchor its own component: one slot each, every buffer slot used once.
        // A single-shard map has no ownership at all (and nothing is ever unsafe on it).
        std::unique_ptr<OwnershipScope> ownership;
        if (shardCount > 1)
            ownership = std::make_unique<OwnershipScope>(map, std::vector<WorldObject*>(victims.begin(), victims.end()));

        std::set<uint32> slotsUsed;
        for (uint32 i = shardCount; i-- > 0;)  // highest shard first
        {
            uint32 const slot = ownership ? ownership->SlotAt(*victims[i]) : 0;
            slotsUsed.insert(slot);
            Access::ShardScope scope(map, slot);
            REQUIRE(map.CurrentFanOutShardForThisMap() == Optional<uint32>(slot));
            map.AddUpdateObject(updateObjects[i]);
            map.AddObjectToRemoveList(victims[i]);
        }
        ownership.reset();
        REQUIRE(slotsUsed.size() == shardCount);
        REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);

        REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
        REQUIRE(Access::GetRemoveListSize(map) == 0);

        Access::DrainDeferredBuffers(map);
        REQUIRE(Access::GetUpdateObjectsSize(map) == shardCount);
        REQUIRE(Access::GetRemoveListSize(map) == shardCount);
        for (TestWorldObject* obj : updateObjects)
            REQUIRE(Access::IsInUpdateObjects(map, obj));

        for (TestWorldObject* obj : updateObjects)
            map.RemoveUpdateObject(obj);

        // a second drain replays nothing
        Access::DrainDeferredBuffers(map);
        REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
        REQUIRE(Access::GetRemoveListSize(map) == shardCount);

        fixture.DelayedUpdateOnly();
        REQUIRE(Access::GetRemoveListSize(map) == 0);
        for (ObjectGuid const& guid : doomed)
            REQUIRE_FALSE(fixture.IsAlive(guid));
        REQUIRE(fixture.GetAliveObjectCount() == shardCount);
    }
}

TEST_CASE("Map deferred buffers: a worker context of another Map does not buffer", "[partition][buffer]")
{
    // Map::CurrentFanOutShardForThisMap compares the owning Map: a thread fanning out for map A
    // that calls into map B is "not fanning out" as far as B is concerned, so B writes directly
    // (B's buffers are indexed by B's own shard layout, which A's shard index knows nothing about).
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    std::unique_ptr<Map> other = std::make_unique<Map>(PartitionTestMap::FirstMapId + 1, time_t(300000), 0, DIFFICULTY_NONE);
    REQUIRE(Access::GetShardCount(*other) == 1);

    // only used as opaque keys of the two _updateObjects sets; never dereferenced through `other`
    TestWorldObject* first = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* second = fixture.AddObject(fixture.ShardCenter(3));

    {
        // shard 3 does not even exist on `other`
        Access::ShardScope scope(map, 3);
        REQUIRE(map.CurrentFanOutShardForThisMap() == Optional<uint32>(3));
        REQUIRE_FALSE(other->CurrentFanOutShardForThisMap().has_value());

        other->AddUpdateObject(first);
        REQUIRE(Access::IsInUpdateObjects(*other, first));

        map.AddUpdateObject(second);
        REQUIRE_FALSE(Access::IsInUpdateObjects(map, second));
    }

    {
        Access::ShardScope scope(*other, 0);
        REQUIRE_FALSE(map.CurrentFanOutShardForThisMap().has_value());

        map.AddUpdateObject(first);
        REQUIRE(Access::IsInUpdateObjects(map, first));

        other->RemoveUpdateObject(first);
        REQUIRE(Access::IsInUpdateObjects(*other, first));
    }

    // each map drains only its own buffers
    Access::DrainDeferredBuffers(*other);
    REQUIRE_FALSE(Access::IsInUpdateObjects(*other, first));
    REQUIRE(Access::GetUpdateObjectsSize(*other) == 0);
    REQUIRE_FALSE(Access::IsInUpdateObjects(map, second));

    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::IsInUpdateObjects(map, second));
    REQUIRE(Access::GetUpdateObjectsSize(map) == 2);

    map.RemoveUpdateObject(first);
    map.RemoveUpdateObject(second);
}

TEST_CASE("Map deferred buffers: the update-object drain uses entries as opaque keys and never dereferences them", "[partition][buffer]")
{
    // An object can push its own "remove" entry from its destructor chain on a worker and be gone
    // by the time the serial drain runs, so the drain must only insert/erase the pointer value.
    // The key used here is not a mapped address: dereferencing it anywhere in AddUpdateObject,
    // RemoveUpdateObject or the drain would crash this test.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    Object* const ghost = reinterpret_cast<Object*>(std::uintptr_t(0x10));

    {
        Access::ShardScope scope(map, 2);
        map.RemoveUpdateObject(ghost);
        map.AddUpdateObject(ghost);
    }
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);

    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::IsInUpdateObjects(map, ghost));
    REQUIRE(Access::GetUpdateObjectsSize(map) == 1);

    {
        Access::ShardScope scope(map, 0);
        map.RemoveUpdateObject(ghost);
    }
    REQUIRE(Access::IsInUpdateObjects(map, ghost));

    Access::DrainDeferredBuffers(map);
    REQUIRE_FALSE(Access::IsInUpdateObjects(map, ghost));
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
}

// ---------------------------------------------------------------------------------------------
// Map-level use: _objectsToRemoveBuffer

TEST_CASE("Map deferred buffers: AddObjectToRemoveList from the owning slot reaches the remove list only at the drain", "[partition][buffer]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* direct = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* buffered = fixture.AddObject(fixture.ShardCenter(1));
    TestWorldObject* survivor = fixture.AddObject(fixture.ShardCenter(2));
    ObjectGuid const directGuid = direct->GetGUID();
    ObjectGuid const bufferedGuid = buffered->GetGUID();
    ObjectGuid const survivorGuid = survivor->GetGUID();

    // serial path: immediate
    map.AddObjectToRemoveList(direct);
    REQUIRE(Access::IsInRemoveList(map, direct));
    REQUIRE(Access::GetRemoveListSize(map) == 1);

    {
        OwnershipScope ownership(map, { buffered });
        Access::ShardScope scope(map, ownership.SlotAt(*buffered));
        map.AddObjectToRemoveList(buffered);
        REQUIRE_FALSE(Access::IsInRemoveList(map, buffered));
        REQUIRE(Access::GetRemoveListSize(map) == 1);
    }

    // the part of AddObjectToRemoveList that is NOT buffered already happened on the "worker"
    REQUIRE(buffered->IsDestroyedObject());
    REQUIRE_FALSE(Access::IsInRemoveList(map, buffered));
    REQUIRE(Access::DrainFarSpellCallbacks(map) == 0);

    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::IsInRemoveList(map, direct));
    REQUIRE(Access::IsInRemoveList(map, buffered));
    REQUIRE(Access::GetRemoveListSize(map) == 2);

    // draining only merges; the delete happens at the DelayedUpdate barrier
    REQUIRE(fixture.IsAlive(directGuid));
    REQUIRE(fixture.IsAlive(bufferedGuid));

    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(directGuid));
    REQUIRE_FALSE(fixture.IsAlive(bufferedGuid));
    REQUIRE(fixture.IsAlive(survivorGuid));
    REQUIRE(Access::GetRemoveListSize(map) == 0);

    // the buffer was consumed: later drains and barriers have nothing left to delete
    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::GetRemoveListSize(map) == 0);
    fixture.DelayedUpdateOnly();
    REQUIRE(fixture.GetAliveObjectCount() == 1);
}

TEST_CASE("Map deferred buffers: the same object queued for removal from two slots is deleted once", "[partition][buffer]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    TestWorldObject* victim = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* bystander = fixture.AddObject(fixture.ShardCenter(1));
    ObjectGuid const victimGuid = victim->GetGUID();
    ObjectGuid const bystanderGuid = bystander->GetGUID();

    {
        OwnershipScope ownership(map, { victim, bystander });
        {
            // the owner: buffered twice
            Access::ShardScope scope(map, ownership.SlotAt(*victim));
            map.AddObjectToRemoveList(victim);
            map.AddObjectToRemoveList(victim);
        }
        {
            // another slot: not buffered, a far callback (MP-017)
            Access::ShardScope scope(map, ownership.SlotAt(*bystander));
            map.AddObjectToRemoveList(victim);
        }
    }
    REQUIRE(Access::GetRemoveListSize(map) == 0);

    // two buffered entries collapse into one element of the real std::set
    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::GetRemoveListSize(map) == 1);
    REQUIRE(Access::IsInRemoveList(map, victim));

    // and once more through the serial path
    map.AddObjectToRemoveList(victim);
    REQUIRE(Access::GetRemoveListSize(map) == 1);

    // the foreign request replays first in DelayedUpdate and finds nothing any more
    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    REQUIRE(fixture.IsAlive(bystanderGuid));
    REQUIRE(fixture.GetAliveObjectCount() == 1);
    REQUIRE(Access::GetRemoveListSize(map) == 0);
}

// ---------------------------------------------------------------------------------------------
// Map-level use: real fan-out ticks

TEST_CASE("Map deferred buffers: a fan-out tick drains update-object pushes after the join and before the spill pass", "[partition][buffer]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();

    StartGate gate(shardCount);
    std::atomic<bool> pushEnabled{ true };
    std::atomic<uint32> pushes{ 0 };
    std::atomic<uint32> visibleOnWorker{ 0 };
    std::atomic<uint32> wrongContext{ 0 };

    std::vector<TestWorldObject*> anchors;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(shard), true);
        obj->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            if (!pushEnabled.load())
                return;

            // all four slot tasks are inside Update() before the first push
            gate.ArriveAndWait();
            if (!self.GetMap()->CurrentFanOutShardForThisMap())
                ++wrongContext;

            self.GetMap()->AddUpdateObject(&self);
            ++pushes;
            // the real container is not written during the parallel phase
            if (Access::IsInUpdateObjects(*self.GetMap(), &self) || Access::GetUpdateObjectsSize(*self.GetMap()) != 0)
                ++visibleOnWorker;
        });
        anchors.push_back(obj);
    }

    // The observer is updated serially by the spill pass, after the drain. It takes the entries out
    // again so that Map::SendObjectUpdates (end of Map::Update) has nothing to build for them.
    SpillProbe probe(fixture, NextTo(fixture.ShardCenter(0)), FarSpillPoint(fixture, 2));
    std::atomic<uint32> observerRuns{ 0 };
    std::atomic<uint32> seenByObserver{ 0 };
    std::atomic<uint32> sizeSeenByObserver{ 0 };
    std::atomic<uint32> pushesBeforeObserver{ 0 };
    probe.Observer->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        ++observerRuns;
        pushesBeforeObserver = pushes.load();
        sizeSeenByObserver = uint32(Access::GetUpdateObjectsSize(*self.GetMap()));
        uint32 seen = 0;
        for (TestWorldObject* obj : anchors)
        {
            if (Access::IsInUpdateObjects(*self.GetMap(), obj))
                ++seen;
            // no fan-out context here: this is the direct path
            self.GetMap()->RemoveUpdateObject(obj);
        }
        seenByObserver = seen;
    });

    probe.ArmedUpdate(fixture);

    REQUIRE_FALSE(gate.TimedOut.load());
    REQUIRE(wrongContext.load() == 0);
    REQUIRE(pushes.load() == shardCount);
    REQUIRE(visibleOnWorker.load() == 0);
    REQUIRE(map.GetLastFanOutTickStats().SpilledAnchors >= 1);
    REQUIRE(observerRuns.load() == 1);
    REQUIRE(probe.Observer->GetLastUpdateThread() == fixture.GetMainThread());
    REQUIRE(probe.Observer->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
    // every slot task had finished and every buffered add had been merged when the spill pass ran
    REQUIRE(pushesBeforeObserver.load() == shardCount);
    REQUIRE(seenByObserver.load() == shardCount);
    REQUIRE(sizeSeenByObserver.load() == shardCount);
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
    for (TestWorldObject* obj : anchors)
        REQUIRE(obj->GetLastFanOutShard() >= 0);

    // next tick without pushes: the slots were emptied by the drain, nothing is replayed
    pushEnabled = false;
    fixture.DelayedUpdateOnly();
    probe.ArmedUpdate(fixture);
    REQUIRE(observerRuns.load() == 2);
    REQUIRE(seenByObserver.load() == 0);
    REQUIRE(sizeSeenByObserver.load() == 0);
    fixture.DelayedUpdateOnly();
}

TEST_CASE("Map deferred buffers: a fan-out tick merges worker remove requests before the spill pass and deletes at the barrier",
    "[partition][buffer]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();

    StartGate gate(shardCount);
    std::atomic<uint32> requests{ 0 };
    std::atomic<uint32> visibleOnWorker{ 0 };

    std::vector<TestWorldObject*> anchors;
    std::vector<ObjectGuid> anchorGuids;
    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(shard), true);
        obj->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            gate.ArriveAndWait();
            self.GetMap()->AddObjectToRemoveList(&self);
            ++requests;
            if (Access::IsInRemoveList(*self.GetMap(), &self) || Access::GetRemoveListSize(*self.GetMap()) != 0)
                ++visibleOnWorker;
        });
        anchors.push_back(obj);
        anchorGuids.push_back(obj->GetGUID());
    }

    SpillProbe probe(fixture, NextTo(fixture.ShardCenter(3)), FarSpillPoint(fixture, 2));
    std::atomic<uint32> observerRuns{ 0 };
    std::atomic<uint32> seenByObserver{ 0 };
    std::atomic<uint32> sizeSeenByObserver{ 0 };
    ObjectGuid const observerGuid = probe.Observer->GetGUID();
    probe.Observer->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        ++observerRuns;
        sizeSeenByObserver = uint32(Access::GetRemoveListSize(*self.GetMap()));
        uint32 seen = 0;
        // the pointers are still valid: nothing is deleted before DelayedUpdate
        for (TestWorldObject* obj : anchors)
            if (Access::IsInRemoveList(*self.GetMap(), obj))
                ++seen;
        seenByObserver = seen;
    });

    probe.ArmedUpdate(fixture);

    REQUIRE_FALSE(gate.TimedOut.load());
    REQUIRE(requests.load() == shardCount);
    REQUIRE(visibleOnWorker.load() == 0);
    REQUIRE(observerRuns.load() == 1);
    REQUIRE(seenByObserver.load() == shardCount);
    REQUIRE(sizeSeenByObserver.load() == shardCount);

    // Map::Update only merged the requests
    REQUIRE(Access::GetRemoveListSize(map) == shardCount);
    for (ObjectGuid const& guid : anchorGuids)
        REQUIRE(fixture.IsAlive(guid));

    fixture.DelayedUpdateOnly();
    for (ObjectGuid const& guid : anchorGuids)
        REQUIRE_FALSE(fixture.IsAlive(guid));
    REQUIRE(fixture.IsAlive(observerGuid));
    REQUIRE(Access::GetRemoveListSize(map) == 0);
    REQUIRE(fixture.GetAliveObjectCount() == SpillProbe::ObjectCount);

    // the map keeps ticking with the survivors only
    probe.ArmedUpdate(fixture);
    fixture.DelayedUpdateOnly();
    REQUIRE(observerRuns.load() == 2);
    REQUIRE(sizeSeenByObserver.load() == 0);
    REQUIRE(requests.load() == shardCount);
}

TEST_CASE("Map deferred buffers: entries pushed by a slot task that then throws are still drained before the spill pass",
    "[partition][buffer]")
{
    // Map::UpdateFanOut catches whatever a slot task throws, so the task still "completes" and the
    // drain after the join must not skip that slot (or the whole drain).
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 0);
    Map& map = fixture.GetMap();

    std::atomic<uint32> throwsOnWorker{ 0 };
    std::atomic<uint32> throwsElsewhere{ 0 };
    TestWorldObject* thrower = fixture.AddObject(fixture.ShardCenter(0), true);
    ObjectGuid const throwerGuid = thrower->GetGUID();
    thrower->SetUpdateHook([&throwsOnWorker, &throwsElsewhere](TestWorldObject& self, uint32 /*diff*/)
    {
        Map* own = self.GetMap();
        own->AddUpdateObject(&self);
        own->AddObjectToRemoveList(&self);
        if (own->CurrentFanOutShardForThisMap())
            ++throwsOnWorker;
        else
            ++throwsElsewhere;
        throw std::runtime_error("PartitionDeferredBuffer: deliberate failure after pushing");
    });

    TestWorldObject* quiet = fixture.AddObject(fixture.ShardCenter(3), true);
    quiet->SetUpdateHook([](TestWorldObject& self, uint32 /*diff*/) { self.GetMap()->AddUpdateObject(&self); });

    // the jumpers join quiet's component: the throw aborts the rest of the thrower's slot task only
    SpillProbe probe(fixture, NextTo(fixture.ShardCenter(3)), FarSpillPoint(fixture, 2));
    std::atomic<uint32> observerRuns{ 0 };
    std::atomic<bool> throwerUpdateSeen{ false };
    std::atomic<bool> throwerRemoveSeen{ false };
    std::atomic<bool> quietUpdateSeen{ false };
    probe.Observer->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        ++observerRuns;
        Map* own = self.GetMap();
        throwerUpdateSeen = Access::IsInUpdateObjects(*own, thrower);
        throwerRemoveSeen = Access::IsInRemoveList(*own, thrower);
        quietUpdateSeen = Access::IsInUpdateObjects(*own, quiet);
        // direct path: leave nothing for Map::SendObjectUpdates to build for the fake objects
        own->RemoveUpdateObject(thrower);
        own->RemoveUpdateObject(quiet);
    });

    probe.ArmedUpdate(fixture);

    REQUIRE(throwsOnWorker.load() == 1);
    REQUIRE(throwsElsewhere.load() == 0);
    REQUIRE(observerRuns.load() == 1);
    REQUIRE(throwerUpdateSeen.load());
    REQUIRE(throwerRemoveSeen.load());
    REQUIRE(quietUpdateSeen.load());
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
    REQUIRE(Access::GetRemoveListSize(map) == 1);
    REQUIRE(fixture.IsAlive(throwerGuid));

    fixture.DelayedUpdateOnly();
    REQUIRE_FALSE(fixture.IsAlive(throwerGuid));
    REQUIRE(Access::GetRemoveListSize(map) == 0);

    // the thrower is gone: the next tick has nothing left over from the failed task
    probe.ArmedUpdate(fixture);
    REQUIRE(throwsOnWorker.load() == 1);
    REQUIRE(observerRuns.load() == 2);
    REQUIRE_FALSE(throwerRemoveSeen.load());
    REQUIRE(quietUpdateSeen.load());
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
    fixture.DelayedUpdateOnly();
}

TEST_CASE("Map deferred buffers: a tick below the fan-out threshold writes the containers directly", "[partition][buffer]")
{
    // one player required, none present: the "disabled" path must not touch the buffers at all
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2", 1);
    Map& map = fixture.GetMap();

    std::atomic<uint32> runs{ 0 };
    std::atomic<uint32> immediatelyVisible{ 0 };
    std::atomic<uint32> removeListVisible{ 0 };
    std::vector<ObjectGuid> guids;
    for (uint32 shard = 0; shard < fixture.GetShardCount(); ++shard)
    {
        TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(shard), true);
        guids.push_back(obj->GetGUID());
        obj->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            ++runs;
            Map* own = self.GetMap();
            own->AddUpdateObject(&self);
            if (Access::IsInUpdateObjects(*own, &self))
                ++immediatelyVisible;
            own->RemoveUpdateObject(&self);
            if (Access::IsInUpdateObjects(*own, &self))
                --immediatelyVisible;

            own->AddObjectToRemoveList(&self);
            if (Access::IsInRemoveList(*own, &self))
                ++removeListVisible;
        });
    }

    fixture.UpdateOnly();

    REQUIRE(runs.load() == fixture.GetShardCount());
    REQUIRE(immediatelyVisible.load() == fixture.GetShardCount());
    REQUIRE(removeListVisible.load() == fixture.GetShardCount());
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
    REQUIRE(Access::GetRemoveListSize(map) == fixture.GetShardCount());

    // nothing was buffered on the side
    Access::DrainDeferredBuffers(map);
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
    REQUIRE(Access::GetRemoveListSize(map) == fixture.GetShardCount());

    fixture.DelayedUpdateOnly();
    for (ObjectGuid const& guid : guids)
        REQUIRE_FALSE(fixture.IsAlive(guid));
}

TEST_CASE("Map deferred buffers: repeated fan-out ticks with worker pushes stay consistent", "[partition][buffer][stress]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "3x3", 0);
    Map& map = fixture.GetMap();
    uint32 const shardCount = fixture.GetShardCount();
    uint32 const satellitesPerShard = 6;
    uint32 const ticks = 200 * StressScale();

    // Every object (the active anchor and its inactive satellites in the same cell area) toggles
    // its own _updateObjects membership a few times from its slot task; the tick number
    // decides whether the last word is "add" or "remove".
    std::atomic<uint32> tick{ 0 };
    std::atomic<uint32> visibleOnWorker{ 0 };
    std::vector<TestWorldObject*> all;
    auto hook = [&](TestWorldObject& self, uint32 /*diff*/)
    {
        Map* own = self.GetMap();
        uint32 const toggles = 1 + (self.GetGUID().GetCounter() + tick.load()) % 4;
        for (uint32 i = 0; i < toggles; ++i)
        {
            if (i % 2 == 0)
                own->AddUpdateObject(&self);
            else
                own->RemoveUpdateObject(&self);
        }

        if (Access::IsInUpdateObjects(*own, &self))
            ++visibleOnWorker;
    };

    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        Position center = fixture.ShardCenter(shard);
        TestWorldObject* anchor = fixture.AddObject(center, true);
        anchor->SetUpdateHook(hook);
        all.push_back(anchor);
        for (uint32 i = 0; i < satellitesPerShard; ++i)
        {
            // Positive offsets only: a 3x3 shard centre can sit exactly on a grid line, and an
            // inactive object in the neighbouring (created but never loaded) grid is not visited.
            TestWorldObject* satellite = fixture.AddObject(center.GetPositionX() + 3.0f * float(i + 1), center.GetPositionY() + 2.0f * float(i + 1));
            satellite->SetUpdateHook(hook);
            all.push_back(satellite);
        }
    }

    // serial observer (spill pass): compares the merged container against the expectation, then
    // empties it
    SpillProbe probe(fixture, NextTo(fixture.ShardCenter(4)), FarSpillPoint(fixture, 4));
    std::atomic<uint32> observerRuns{ 0 };
    std::atomic<uint32> mismatches{ 0 };
    probe.Observer->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        ++observerRuns;
        Map* own = self.GetMap();
        for (TestWorldObject* obj : all)
        {
            uint32 const toggles = 1 + (obj->GetGUID().GetCounter() + tick.load()) % 4;
            bool const expectPresent = toggles % 2 == 1;
            if (Access::IsInUpdateObjects(*own, obj) != expectPresent)
                ++mismatches;
            own->RemoveUpdateObject(obj);
        }

        if (Access::GetUpdateObjectsSize(*own) != 0)
            ++mismatches;
    });

    for (uint32 i = 0; i < ticks; ++i)
    {
        tick = i;
        probe.ArmedUpdate(fixture);
        fixture.DelayedUpdateOnly();
    }

    REQUIRE(observerRuns.load() == ticks);
    REQUIRE(visibleOnWorker.load() == 0);
    REQUIRE(mismatches.load() == 0);
    REQUIRE(Access::GetUpdateObjectsSize(map) == 0);
    for (TestWorldObject* obj : all)
    {
        REQUIRE(obj->GetUpdateCount() == ticks);
        REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
        REQUIRE(obj->GetLastFanOutShard() >= 0);
    }
}
