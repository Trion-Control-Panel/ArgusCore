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

#ifndef TRINITY_PARTITIONWORKERPOOL_H
#define TRINITY_PARTITIONWORKERPOOL_H

#include "Define.h"
#include "ProducerConsumerQueue.h"
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

// Thread pool of the "Continent Map Spatial Partitioning" design (ARGUSCORE_FIXES.md).
//
// MP-080 (round 10): ONE process-wide pool (MapPartitionMgr::AcquireWorkerPool) shared by every partitioned map and
// layer, sized once to the machine, instead of one private pool per Map. A map submits its slot tasks into its own
// TaskGroup and Wait()s only for that group. Deliberately not the MapUpdater pool: the waiting thread is a MapUpdater
// thread and MapUpdater::wait() has no notion of "only my own children".
//
// Deadlock and starvation: tasks never wait on each other (Map::Update's slot tasks are independent by construction),
// and Wait() does not just sleep - while its group is unfinished it pops and runs queued tasks itself (its own or
// another map's). So a group always completes even if every pool thread is busy with other maps' work, and the total
// number of threads running fan-out work is bounded by pool size + number of MapUpdater threads, never by
// maps x layers x shards.
class TC_GAME_API PartitionWorkerPool
{
public:
    // Completion counter of one batch of tasks (one Map::Update fan-out). Must outlive its tasks: Wait() on it.
    class TaskGroup
    {
        friend class PartitionWorkerPool;
        std::mutex _lock;
        std::condition_variable _condition;
        size_t _pending = 0;
    };

    // numThreads == 0 is treated as 1 (MP-054).
    explicit PartitionWorkerPool(size_t numThreads);
    ~PartitionWorkerPool();

    PartitionWorkerPool(PartitionWorkerPool const&) = delete;
    PartitionWorkerPool& operator=(PartitionWorkerPool const&) = delete;

    // Enqueues one task; returns immediately. Safe to call from the thread that will later
    // call WaitAll(), never from within a task itself (no re-entrant scheduling support).
    void Submit(std::function<void()> task);

    // Blocks until every task Submit()-ed since the last WaitAll() call has finished running.
    void WaitAll();

    // Enqueues a task counted against `group`.
    void Submit(TaskGroup& group, std::function<void()> task);

    // Returns once every task submitted to `group` has finished. Runs queued tasks on the calling thread meanwhile.
    void Wait(TaskGroup& group);

    size_t GetThreadCount() const { return _workerThreads.size(); }

private:
    void WorkerThread();
    void RunTask(std::function<void()>& task);

    ProducerConsumerQueue<std::function<void()>> _queue;
    std::vector<std::thread> _workerThreads;
    std::atomic<bool> _cancelationToken;

    std::mutex _lock;
    std::condition_variable _condition;
    size_t _pendingTasks;
};

#endif // TRINITY_PARTITIONWORKERPOOL_H
