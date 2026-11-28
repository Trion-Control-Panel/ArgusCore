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
#include "Creature.h"
#include "CreatureData.h"
#include "DB2Stores.h"
#include "GridDefines.h"
#include "MapManager.h"
#include "ObjectMgr.h"
#include "StringFormat.h"
#include "UpdateFields.h"
#include "Vehicle.h"
#include "World.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>

#ifndef _WIN32
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

// Regression tests for the CONFIRMED findings of the Map Partitioning review (b006fcbb) that
// can be reproduced in this harness. Naming: "MP/F<n> ..." is review finding F<n>, "MP-<nnn>"
// the fix entry of review round 9 / 10 (ARGUSCORE_FIXES.md).
//
// Every finding pinned here as [!shouldfail] / [.crash] / [.tsan-known] against b006fcbb is fixed
// in the round 9 / 10 code (MP-001, MP-003, MP-006, MP-017, MP-018, MP-049, MP-072, MP-080,
// MP-030 / MP-076 for the ownership model), so the cases now assert the fixed behaviour as
// ordinary passing tests. Cases that only described the removed interior / boundary dispatch were
// rewritten for the round 10 ownership model (see PartitionTestFixture.h): a slot is a fan-out
// task, not a layout shard, and anchors close to each other share one slot whatever partition line
// lies between them.
//
// The table at the end of this file lists the status of every finding F0..F101.

namespace
{
    // Iteration multiplier for the [stress] / race cases (environment ARGUS_TEST_STRESS, default 1).
    uint32 StressFactor()
    {
        if (char const* env = std::getenv("ARGUS_TEST_STRESS"))
        {
            long value = std::strtol(env, nullptr, 10);
            if (value > 1)
                return uint32(value > 1000 ? 1000 : value);
        }

        return 1;
    }

    constexpr std::chrono::seconds WatchdogTimeout{ 10 };

    // Waits (yielding) until flag is set. Returns false on timeout instead of hanging the suite.
    bool WaitUntilSet(std::atomic<bool> const& flag)
    {
        auto deadline = std::chrono::steady_clock::now() + WatchdogTimeout;
        while (!flag.load())
        {
            if (std::chrono::steady_clock::now() > deadline)
                return false;

            std::this_thread::yield();
        }

        return true;
    }

    // Lets N update hooks wait for each other, proving they are inside Update() at the same time.
    struct Rendezvous
    {
        explicit Rendezvous(uint32 expected) : Expected(expected) { }

        void ArriveAndWait()
        {
            ++Arrived;
            auto deadline = std::chrono::steady_clock::now() + WatchdogTimeout;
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

        void Reset() { Arrived = 0; }

        uint32 Expected;
        std::atomic<uint32> Arrived{ 0 };
        std::atomic<bool> TimedOut{ false };
    };

    std::atomic<uint64> nextTestCreatureGuid{ 1 };

    // A bare Creature: no template, no AI, never in a grid and never IsInWorld(). It is bound to
    // a Map and registered in the Map's objects store, which is all that Map::ShardOf,
    // ObjectAccessor::GetUnit / Map::GetCreature, Map::TransferWorldObjectToPartition and the DB
    // script engine (Map::ScriptsProcess) need. Must be destroyed before its Map (declare it
    // after the PartitionTestMap). Everything else a real Creature does is out of reach here.
    class TestCreature final : public Creature
    {
    public:
        TestCreature(Map& map, Position const& pos) : Creature(false)
        {
            _Create(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), 1, nextTestCreatureGuid++));
            SetEntry(1);
            // Creature::GetScriptId (reached from Vehicle::Uninstall) falls back to the creature
            // template unless the spawn data carries a script id; this id is bound to no script.
            m_creatureData = GetScriptedSpawnData();
            SetMap(&map);
            Relocate(pos.GetPositionX(), pos.GetPositionY(), 0.0f, 0.0f);
            map.AddToObjectsStore<Creature>(this);
        }

        ~TestCreature()
        {
            // ~Unit asserts that nothing is linked any more
            m_Controlled.clear();
            if (m_vehicleKit)
            {
                m_vehicleKit->Seats.clear();
                m_vehicleKit->Uninstall();
                m_vehicleKit.reset();
            }

            GetMap()->RemoveFromObjectsStore<Creature>(this);
            ResetMap();
        }

        // What Unit::CreateVehicleKit does, minus the VehicleEntry lookup and the client packet.
        void InstallEmptyVehicleKit()
        {
            static VehicleEntry const vehicleEntry = { };
            m_vehicleKit = Trinity::make_unique_trackable<Vehicle>(this, &vehicleEntry, 0);
            m_unitTypeMask |= UNIT_MASK_VEHICLE;
        }

        // What Vehicle::AddVehiclePassenger leaves behind in the seat map (Vehicle.cpp:
        // "Seat->second.Passenger.Guid = Passenger->GetGUID()").
        void SeatPassenger(int8 seatId, Unit const* passenger)
        {
            static VehicleSeatEntry const seatEntry = { };
            auto itr = m_vehicleKit->Seats.emplace(seatId, VehicleSeat(&seatEntry, nullptr)).first;
            itr->second.Passenger.Guid = passenger->GetGUID();
        }

        // What Unit::SetCharm(charm, true) / Unit::SetMinion(minion, true) leave behind.
        void AddControlled(Unit* controlled) { m_Controlled.insert(controlled); }

    private:
        static CreatureData const* GetScriptedSpawnData()
        {
            static CreatureData data;
            data.scriptId = 0x7FFFFFF0;
            return &data;
        }
    };

    // A Creature that was created but never bound to a Map, like the Player that
    // WorldSession::HandleCharCreate destroys when Player::Create fails.
    class MaplessTestCreature final : public Creature
    {
    public:
        MaplessTestCreature() : Creature(false)
        {
            _Create(ObjectGuid::Create<HighGuid::Creature>(PartitionTestMap::FirstMapId, 1, nextTestCreatureGuid++));
        }
    };

    // The finding F0 object graph: a vehicle creature whose seat 0 holds `driver`, while the
    // driver controls the vehicle (Unit::SetCharmedBy(driver, CHARM_TYPE_VEHICLE) ->
    // charmer->SetCharm(vehicle, true) -> m_Controlled.insert). In production the driver is a
    // Player; a Creature stands in for it here, Map::TransferWorldObjectToPartition treats both
    // through the same Unit branch.
    void BuildVehicleDriverCycle(TestCreature& vehicle, TestCreature& driver)
    {
        vehicle.InstallEmptyVehicleKit();
        vehicle.SeatPassenger(0, &driver);
        driver.AddControlled(&vehicle);
    }

    // An inactive object does not load its grid, and Map::VisitNearbyCellsOf only enters loaded
    // grids: load the grid by hand (what a player or active object anywhere in it would do).
    void LoadGridOf(Map& map, TestWorldObject const* obj)
    {
        map.LoadGrid(obj->GetPositionX(), obj->GetPositionY());
    }

    // Counts the GameObjects found by a grid search (walks the cells' intrusive object lists).
    struct GridObjectCounter
    {
        uint32 Count = 0;

        template <class T>
        void Visit(GridRefManager<T>& container)
        {
            for (auto itr = container.begin(); itr != container.end(); ++itr)
                ++Count;
        }
    };

    // Restores MapPartitionMgr to its pristine state (what PartitionTestMap's destructor does)
    // for the cases that build a raw Map without the fixture.
    struct PartitionConfigReset
    {
        ~PartitionConfigReset() { sMapPartitionMgr->Configure(false, "", 0, 0.0f); }
    };

    struct MapInstanceTypeRestore
    {
        explicit MapInstanceTypeRestore(MapEntry* entry) : Entry(entry), Saved(entry->InstanceType) { }
        ~MapInstanceTypeRestore() { Entry->InstanceType = Saved; }

        MapEntry* Entry;
        decltype(MapEntry::InstanceType) Saved;
    };

    // Spawn id far outside anything another test could use. The CreatureData is added to the
    // ObjectMgr singleton through its public API and stays there for the rest of the process.
    constexpr ObjectGuid::LowType RespawnTestSpawnId = UI64LIT(0x7FFF0000A5A50001);

    void EnsureRespawnTestSpawnData(uint32 mapId, Position const& spawnPoint)
    {
        CreatureData& data = sObjectMgr->NewOrExistCreatureData(RespawnTestSpawnId);
        data.spawnId = RespawnTestSpawnId;
        data.mapId = mapId;
        data.id = 1;
        data.spawnPoint.Relocate(spawnPoint.GetPositionX(), spawnPoint.GetPositionY(), 0.0f, 0.0f);
    }

#ifndef _WIN32
    // Process isolation for reproductions that kill the process on today's code (unbounded
    // recursion, ASSERT): the body runs in a forked child, the parent only looks at how the
    // child ended. The child never returns into Catch2 and never runs destructors.
    struct ChildOutcome
    {
        bool Forked = false;
        bool ExitedNormally = false;
        int ExitCode = -1;
        int Signal = 0;

        // The body ran to completion and returned 0.
        bool Completed() const { return Forked && ExitedNormally && ExitCode == 0; }
        // The child was killed (signal) or died through exit(), i.e. it did not survive the body.
        bool Died() const { return Forked && !(ExitedNormally && (ExitCode == 0 || ExitCode == BodyReportedFailure)); }

        // Exit code a body returns to say "I survived, but a post-condition did not hold".
        static constexpr int BodyReportedFailure = 3;
    };

    template <typename Body>
    ChildOutcome RunInChildProcess(Body&& body)
    {
        ChildOutcome outcome;
        std::fflush(stdout);
        std::fflush(stderr);

        pid_t pid = ::fork();
        if (pid < 0)
            return outcome;

        if (pid == 0)
        {
            // die fast and quietly: no core file, no sanitizer / assert report, default actions
            struct rlimit noCore = { 0, 0 };
            ::setrlimit(RLIMIT_CORE, &noCore);
            for (int sig : { SIGSEGV, SIGBUS, SIGABRT, SIGILL, SIGFPE })
                ::signal(sig, SIG_DFL);

            int devNull = ::open("/dev/null", O_WRONLY);
            if (devNull >= 0)
            {
                ::dup2(devNull, STDOUT_FILENO);
                ::dup2(devNull, STDERR_FILENO);
            }

            // watchdog: a hanging body is killed by SIGALRM instead of hanging the suite
            ::alarm(30);

            int code = 98;
            try
            {
                code = body();
            }
            catch (...)
            {
                code = 99;
            }

            ::_exit(code);
        }

        outcome.Forked = true;
        int status = 0;
        pid_t waited;
        do
        {
            waited = ::waitpid(pid, &status, 0);
        } while (waited < 0 && errno == EINTR);

        if (waited == pid)
        {
            if (WIFEXITED(status))
            {
                outcome.ExitedNormally = true;
                outcome.ExitCode = WEXITSTATUS(status);
            }
            else if (WIFSIGNALED(status))
                outcome.Signal = WTERMSIG(status);
        }

        return outcome;
    }
#endif
}

// ---------------------------------------------------------------------------------------------
// F0 - Map::TransferWorldObjectToPartition recursion over m_Controlled and vehicle seats

TEST_CASE("Partition regression: TransferWorldObjectToPartition moves the whole controlled and passenger chain", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();
    Position const home = fixture.ShardCenter(0);

    // owner -controls-> guardian (a Creature that is not a Pet) -carries-> passenger
    TestCreature owner(map, home);
    TestCreature guardian(map, home);
    TestCreature passenger(map, home);
    TestCreature bystander(map, home);
    owner.AddControlled(&guardian);
    guardian.InstallEmptyVehicleKit();
    guardian.SeatPassenger(0, &passenger);

    for (TestCreature* creature : { &owner, &guardian, &passenger, &bystander })
    {
        REQUIRE(map.ShardOf(creature) == 0);
        REQUIRE(map.GetCreature(creature->GetGUID()) == creature);
    }
    REQUIRE(map.GetObjectsStoreShard(0).Size<Creature>() == 4);

    map.TransferWorldObjectToPartition(&owner, 3);

    REQUIRE(map.ShardOf(&owner) == 3);
    REQUIRE(map.ShardOf(&guardian) == 3);
    REQUIRE(map.ShardOf(&passenger) == 3);
    REQUIRE(map.ShardOf(&bystander) == 0);
    REQUIRE(map.GetObjectsStoreShard(3).Size<Creature>() == 3);
    REQUIRE(map.GetObjectsStoreShard(0).Size<Creature>() == 1);
    REQUIRE(map.GetObjectsStoreSize<Creature>() == 4);

    // a pure bookkeeping move: positions are untouched and guid lookups keep working
    for (TestCreature* creature : { &owner, &guardian, &passenger, &bystander })
    {
        REQUIRE(map.GetPartitionIndexForObject(creature) == 0);
        REQUIRE(map.GetCreature(creature->GetGUID()) == creature);
    }

    // already there: nothing changes
    map.TransferWorldObjectToPartition(&owner, 3);
    REQUIRE(map.GetObjectsStoreShard(3).Size<Creature>() == 3);

    // ResolveCrossPartitionPair moves the transferable side (b) onto a's shard, chain included
    REQUIRE(map.ShardOf(&bystander) != map.ShardOf(&owner));
    map.ResolveCrossPartitionPair(&bystander, &owner);
    REQUIRE(map.ShardOf(&owner) == 0);
    REQUIRE(map.ShardOf(&guardian) == 0);
    REQUIRE(map.ShardOf(&passenger) == 0);
    REQUIRE(map.GetObjectsStoreShard(0).Size<Creature>() == 4);
    REQUIRE(map.GetObjectsStoreShard(3).Size<Creature>() == 0);
}

#ifndef _WIN32
TEST_CASE("MP/F0 TransferWorldObjectToPartition returns for a vehicle whose driver controls it", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    TestCreature vehicle(map, fixture.ShardCenter(0));
    TestCreature driver(map, fixture.ShardCenter(0));
    BuildVehicleDriverCycle(vehicle, driver);

    // b006fcbb: vehicle -> seat walk -> driver -> m_Controlled walk -> vehicle -> ... until the
    // stack overflowed. MP-001 walks the group with a visited worklist. Still run in a child
    // process, so that a regression fails this case instead of killing the suite.
    ChildOutcome outcome = RunInChildProcess([&]
    {
        map.TransferWorldObjectToPartition(&vehicle, 1);
        return map.ShardOf(&vehicle) == 1 && map.ShardOf(&driver) == 1 ? 0 : ChildOutcome::BodyReportedFailure;
    });

    REQUIRE(outcome.Forked);
    CAPTURE(outcome.ExitedNormally, outcome.ExitCode, outcome.Signal);
    CHECK_FALSE(outcome.Died());
    CHECK(outcome.Completed());
}
#endif

// ---------------------------------------------------------------------------------------------
// F2 - SetVignette's "if (Map* map = GetMap())" asserts instead of null-checking

#ifndef _WIN32
TEST_CASE("MP/F2 SetVignette on an object that has no map does not abort", "[partition][regression]")
{
    // Unit::CleanupBeforeRemoveFromMap calls SetVignette(0) unconditionally; a Player whose
    // Player::Create failed (crafted CMSG_CREATE_CHARACTER) reaches it without ever having had
    // a map. With no vignette and id 0 the call must be a no-op (MP-003: FindMap, not GetMap).
    MaplessTestCreature unit;
    GameObject gameObject;
    REQUIRE(unit.FindMap() == nullptr);
    REQUIRE(gameObject.FindMap() == nullptr);

    ChildOutcome unitOutcome = RunInChildProcess([&]
    {
        unit.SetVignette(0);
        return unit.GetVignette() == nullptr ? 0 : ChildOutcome::BodyReportedFailure;
    });
    ChildOutcome gameObjectOutcome = RunInChildProcess([&]
    {
        gameObject.SetVignette(0);
        return gameObject.GetVignette() == nullptr ? 0 : ChildOutcome::BodyReportedFailure;
    });

    REQUIRE(unitOutcome.Forked);
    REQUIRE(gameObjectOutcome.Forked);
    CAPTURE(unitOutcome.ExitCode, unitOutcome.Signal, gameObjectOutcome.ExitCode, gameObjectOutcome.Signal);
    CHECK(unitOutcome.Completed());
    CHECK(gameObjectOutcome.Completed());
}
#endif

// ---------------------------------------------------------------------------------------------
// F5 / F11 / F15 / F49 - Map::ScriptsStart / ScriptCommandStart / ScriptsProcess on workers

TEST_CASE("MP/F5 a delay 0 DB script started from a fan-out worker does not run its commands on that worker", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    // the script's source lives in shard 1, in grids no slot owns; the script is started by an
    // anchor of shard 0
    TestCreature foreign(map, fixture.ShardCenter(1));
    REQUIRE(map.ShardOf(&foreign) == 1);

    static constexpr uint32 Field = UNIT_NPC_EMOTESTATE;
    static constexpr uint32 Value = 0xC0FFEE;
    static ScriptInfo script = { };
    script.type = SCRIPTS_EVENT;
    script.id = 1;
    script.command = SCRIPT_COMMAND_FIELD_SET;
    script.FieldSet.FieldID = Field;
    script.FieldSet.FieldValue = Value;
    REQUIRE(Field < foreign.GetValuesCount());
    REQUIRE(foreign.GetUInt32Value(Field) == 0);

    std::atomic<bool> hookRan{ false };
    std::atomic<bool> ranOnWorker{ false };
    std::atomic<bool> foreignWasUnsafe{ false };
    std::atomic<uint32> valueSeenOnWorker{ 0 };

    TestWorldObject* starter = fixture.AddObject(fixture.ShardCenter(0), true);
    starter->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (hookRan.exchange(true))
            return;

        ranOnWorker = self.GetMap()->CurrentFanOutShardForThisMap().has_value();
        foreignWasUnsafe = self.GetMap()->IsUnsafeForCurrentThreadToTouch(&foreign);
        // what GameEvents::Trigger / Spell::EffectSendEvent / SMART_ACTION_TRIGGER_GAME_EVENT do
        self.GetMap()->ScriptCommandStart(script, 0, &foreign, nullptr);
        valueSeenOnWorker = foreign.GetUInt32Value(Field);
    });

    fixture.Tick();

    REQUIRE(hookRan.load());
    REQUIRE(ranOnWorker.load());
    REQUIRE(foreignWasUnsafe.load());
    // b006fcbb entered Map::ScriptsProcess inline and executed FIELD_SET on the foreign creature
    // from the worker; MP-006 defers the whole start to the barrier.
    REQUIRE(valueSeenOnWorker.load() == 0);

    // the command still has to run, serially, by the end of the tick (or of the next one)
    fixture.Tick();
    REQUIRE(foreign.GetUInt32Value(Field) == Value);
    REQUIRE_FALSE(sMapMgr->IsScriptScheduled());
}

// Findings F5 / F11 / F15 / F49: b006fcbb inserted into Map::m_scriptSchedule (std::multimap) from
// two fan-out workers at once (a TSan report and real tree corruption). MP-006 defers every
// ScriptsStart / ScriptCommandStart made on a worker, so the two slots below only queue far
// callbacks and the inserts happen serially at the barrier. Run under TSan for the race half.
TEST_CASE("MP/F5 MP/F11 MP/F15 MP/F49 two slots scheduling DB scripts in the same tick do not race on the schedule",
    "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    // one hour in the future: only inserted, never processed, dropped with the map
    static ScriptInfo script = { };
    script.type = SCRIPTS_EVENT;
    script.id = 2;
    script.command = SCRIPT_COMMAND_FIELD_SET;

    Rendezvous rendezvous(2);
    std::atomic<uint32> started{ 0 };
    std::vector<TestWorldObject*> starters;
    for (uint32 shard = 0; shard < 2; ++shard)
    {
        TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(shard), true);
        starters.push_back(obj);
        obj->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            rendezvous.ArriveAndWait();
            self.GetMap()->ScriptCommandStart(script, HOUR, &self, nullptr);
            ++started;
        });
    }

    uint32 const ticks = 3 * StressFactor();
    for (uint32 tick = 0; tick < ticks; ++tick)
    {
        rendezvous.Reset();
        fixture.Tick();
    }

    REQUIRE_FALSE(rendezvous.TimedOut.load());
    REQUIRE(started.load() == 2 * ticks);
    // two different slots, concurrently (the rendezvous), and every insert done by the barrier
    REQUIRE(starters[0]->GetLastFanOutShard() >= 0);
    REQUIRE(starters[1]->GetLastFanOutShard() >= 0);
    REQUIRE(starters[0]->GetLastFanOutShard() != starters[1]->GetLastFanOutShard());
    REQUIRE(map.GetLastFanOutTickStats().DeferredFromWorkers >= 2);
    REQUIRE(sMapMgr->IsScriptScheduled());
}

// ---------------------------------------------------------------------------------------------
// F22 - Map::AddObjectToRemoveList tears a foreign-shard object down on the calling worker

TEST_CASE("MP/F22 AddObjectToRemoveList from a worker does not tear down an object another slot is updating", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* actor = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* victim = fixture.AddObject(fixture.ShardCenter(1), true);
    ObjectGuid const victimGuid = victim->GetGUID();

    std::atomic<bool> victimInUpdate{ false };
    std::atomic<bool> actorDone{ false };
    std::atomic<bool> timedOut{ false };
    std::atomic<bool> victimWasUnsafeForActor{ false };
    std::atomic<bool> victimInWorldDuringOwnUpdate{ false };
    std::atomic<bool> victimDestroyedDuringOwnUpdate{ true };
    // the victim is deleted by the barrier inside Tick(), so its slot is recorded while it is still alive
    std::atomic<int32> victimSlot{ TestWorldObject::NeverUpdated };

    victim->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        victimSlot = self.GetLastFanOutShard();
        victimInUpdate = true;
        if (!WaitUntilSet(actorDone))
            timedOut = true;

        // still inside our own Update(), on our own slot
        victimInWorldDuringOwnUpdate = self.IsInWorld();
        victimDestroyedDuringOwnUpdate = self.IsDestroyedObject();
    });
    actor->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (actorDone.load())
            return;

        if (!WaitUntilSet(victimInUpdate))
            timedOut = true;

        victimWasUnsafeForActor = self.GetMap()->IsUnsafeForCurrentThreadToTouch(victim);
        // what SummonList::DespawnAll / SMART_ACTION_FORCE_DESPAWN / Creature::LoadFromDB's
        // despawn list do with an object they resolved by guid or spawn id
        self.GetMap()->AddObjectToRemoveList(victim);
        actorDone = true;
    });

    fixture.Tick();

    REQUIRE_FALSE(timedOut.load());
    REQUIRE(actorDone.load());
    REQUIRE(victimWasUnsafeForActor.load());
    // b006fcbb ran SetDestroyedObject(true) and CleanupsBeforeDelete() (RemoveFromWorld, ...) on
    // the actor's worker while the victim's worker was inside its Update(); MP-017 defers it.
    REQUIRE(victimInWorldDuringOwnUpdate.load());
    REQUIRE_FALSE(victimDestroyedDuringOwnUpdate.load());
    REQUIRE(actor->GetLastFanOutShard() != victimSlot.load());

    // the removal itself must still happen at the barrier
    REQUIRE_FALSE(fixture.IsAlive(victimGuid));
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE(fixture.GetAliveObjectCount() == 1);
}

// ---------------------------------------------------------------------------------------------
// F23 / F51 - respawn times saved from a fan-out worker

TEST_CASE("Partition regression: a respawn time saved from a fan-out context is stored at the barrier in the spawn's shard", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();
    EnsureRespawnTestSpawnData(fixture.GetMapId(), fixture.ShardCenter(2));

    time_t const respawnTime = 2000000000;
    auto respawnInfos = [&map]
    {
        std::vector<RespawnInfo const*> infos;
        map.GetRespawnInfo(infos, SPAWN_TYPEMASK_ALL);
        return infos;
    };
    REQUIRE(map.GetCreatureRespawnTime(RespawnTestSpawnId) == 0);

    // MP-018 replays the whole SaveRespawnTime at the barrier, DB write included; startup = true
    // keeps it in memory (this harness has no CharacterDatabase), exactly like the loader does.
    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        map.SaveRespawnTime(SPAWN_TYPE_CREATURE, RespawnTestSpawnId, 1, respawnTime, 1, nullptr, true);
        // the whole save is deferred: nothing visible yet, not even to the caller
        REQUIRE(map.GetCreatureRespawnTime(RespawnTestSpawnId) == 0);
        REQUIRE(respawnInfos().empty());
    }

    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
    REQUIRE(map.GetCreatureRespawnTime(RespawnTestSpawnId) == respawnTime);
    std::vector<RespawnInfo const*> all = respawnInfos();
    REQUIRE(all.size() == 1);
    RespawnInfo const* info = all.front();
    REQUIRE(info->type == SPAWN_TYPE_CREATURE);
    REQUIRE(info->spawnId == RespawnTestSpawnId);
    REQUIRE(info->entry == 1);
    REQUIRE(info->gridId == 1);
    REQUIRE(info->respawnTime == respawnTime);

    // a deferred save with a LATER time loses against the existing entry when replayed
    {
        MapPartitioningTestAccess::ShardScope scope(map, 3);
        map.SaveRespawnTime(SPAWN_TYPE_CREATURE, RespawnTestSpawnId, 1, respawnTime + HOUR, 1, nullptr, true);
    }
    REQUIRE(MapPartitioningTestAccess::DrainFarSpellCallbacks(map) == 1);
    REQUIRE(map.GetCreatureRespawnTime(RespawnTestSpawnId) == respawnTime);
    REQUIRE(respawnInfos() == std::vector<RespawnInfo const*>{ info });
}

#ifndef _WIN32
TEST_CASE("MP/F23 MP/F51 a respawn time saved from a fan-out worker reaches the character database like a serial save", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();
    EnsureRespawnTestSpawnData(fixture.GetMapId(), fixture.ShardCenter(2));
    time_t const respawnTime = 2000000000;

    // This harness has no CharacterDatabase: Map::SaveRespawnInfoDB (CHAR_REP_RESPAWN) cannot
    // return, the process dies inside DatabaseWorkerPool::GetPreparedStatement. That makes
    // "did the save get as far as the database layer" observable as "did the child die", and
    // the two paths must agree on it. Each path runs in its own child process.
    ChildOutcome serial = RunInChildProcess([&]
    {
        map.SaveRespawnTime(SPAWN_TYPE_CREATURE, RespawnTestSpawnId, 1, respawnTime, 1);
        map.DelayedUpdate(1);
        return 0;
    });
    ChildOutcome fanOut = RunInChildProcess([&]
    {
        {
            MapPartitioningTestAccess::ShardScope scope(map, 0);
            map.SaveRespawnTime(SPAWN_TYPE_CREATURE, RespawnTestSpawnId, 1, respawnTime, 1);
        }
        map.DelayedUpdate(1);
        return map.GetCreatureRespawnTime(RespawnTestSpawnId) == respawnTime ? 0 : ChildOutcome::BodyReportedFailure;
    });

    REQUIRE(serial.Forked);
    REQUIRE(fanOut.Forked);
    CAPTURE(serial.ExitCode, serial.Signal, fanOut.ExitCode, fanOut.Signal);
    // harness precondition: the serial save does reach the database layer
    REQUIRE(serial.Died());
    // b006fcbb skipped SaveRespawnInfoDB on the deferred path (the child survived, the row was
    // never written); MP-018 replays the whole save, DB write included.
    REQUIRE(fanOut.Died() == serial.Died());
}
#endif

// ---------------------------------------------------------------------------------------------
// F36 (and the root shared with F25 / F31 / F41) - a pinned object and the safety predicate

TEST_CASE("MP/F36 a pinned object is unsafe for every slot but the one updating it whatever its bookkeeping shard", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* leader = fixture.AddObject(fixture.ShardCenter(0), true);
    TestWorldObject* anchor = fixture.AddObject(fixture.ShardCenter(1), true);
    Position const center1 = fixture.ShardCenter(1);
    // inactive: updated only because the shard 1 anchor activates its cell
    TestWorldObject* member = fixture.AddObject(center1.GetPositionX() + 10.0f, center1.GetPositionY() + 10.0f, false);

    // what every deferred cross-partition replay does (CrossPartitionGuard.h): pin b to a's shard
    map.ResolveCrossPartitionPair(leader, member);
    REQUIRE(map.ShardOf(member) == 0);
    REQUIRE(map.GetPartitionIndexForObject(member) == 1);

    std::atomic<bool> memberInUpdate{ false };
    std::atomic<bool> leaderDone{ false };
    std::atomic<bool> timedOut{ false };
    std::atomic<bool> unsafeForLeaderThread{ false };
    std::atomic<bool> unsafeForOwnThread{ true };

    member->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        unsafeForOwnThread = self.GetMap()->IsUnsafeForCurrentThreadToTouch(&self);
        memberInUpdate = true;
        if (!WaitUntilSet(leaderDone))
            timedOut = true;
    });
    leader->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (!WaitUntilSet(memberInUpdate))
            timedOut = true;

        // the anchor's slot is inside member->Update() right now
        unsafeForLeaderThread = self.GetMap()->IsUnsafeForCurrentThreadToTouch(member);
        leaderDone = true;
    });

    fixture.Tick();

    REQUIRE_FALSE(timedOut.load());
    REQUIRE(leader->GetLastFanOutShard() >= 0);
    REQUIRE(anchor->GetLastFanOutShard() >= 0);
    REQUIRE(leader->GetLastFanOutShard() != anchor->GetLastFanOutShard());
    // the member was updated by the anchor's slot, concurrently with the leader's hook
    REQUIRE(member->GetUpdateCount() == 1);
    REQUIRE(member->GetLastFanOutShard() == anchor->GetLastFanOutShard());
    REQUIRE(member->GetLastUpdateThread() == anchor->GetLastUpdateThread());
    REQUIRE(member->GetLastUpdateThread() != leader->GetLastUpdateThread());

    // b006fcbb trusted the pinned bookkeeping shard and answered exactly backwards; the round 10
    // predicate answers by the owner of the grid the object is registered in.
    REQUIRE(unsafeForLeaderThread.load());
    REQUIRE_FALSE(unsafeForOwnThread.load());
}

// ---------------------------------------------------------------------------------------------
// F55 / F67 / F87 - what a slot really visits

TEST_CASE("MP/F67 MP-057 an anchor displaced after the plan was built never visits unowned grids from its slot", "[partition][regression]")
{
    // b006fcbb let an interior anchor that moved after classification walk into the neighbouring
    // shard's cells. Round 10: a slot never visits a cell in a grid it does not own; an anchor
    // whose cell area left its owned grids is handed to the serial spill pass instead.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x1", 0, 400.0f, 100.0f);
    Map& map = fixture.GetMap();

    Position const start = fixture.ShardCenter(0);
    // 3 grids away: outside the footprint (cell area + MAX_NUMBER_OF_CELLS + 1 cells) of an anchor at start
    Position const displaced(start.GetPositionX(), start.GetPositionY() + 3.0f * SIZE_OF_GRIDS, 0.0f, 0.0f);

    TestWorldObject* first = fixture.AddObject(start, true);
    TestWorldObject* second = fixture.AddObject(start, true);
    TestWorldObject* foreign = fixture.AddObject(displaced, false);
    LoadGridOf(map, foreign);

    // Whichever anchor is visited first updates both (same cell) and moves both, so the second
    // anchor's own visit starts from a position its slot owns no grid around.
    std::atomic<bool> moved{ false };
    std::atomic<int32> foreignOwnerSeen{ -2 };
    Map* mapPtr = &map;
    auto displace = [&, mapPtr](TestWorldObject& /*self*/, uint32 /*diff*/)
    {
        if (moved.exchange(true))
            return;
        GridCoord const grid = PartitionTestMap::GridAt(displaced);
        Optional<uint32> owner = mapPtr->GetFanOutGridOwner(grid.x_coord, grid.y_coord);
        foreignOwnerSeen = owner ? int32(*owner) : -1;
        first->TeleportRaw(displaced.GetPositionX(), displaced.GetPositionY());
        second->TeleportRaw(displaced.GetPositionX(), displaced.GetPositionY());
    };
    first->SetUpdateHook(displace);
    second->SetUpdateHook(displace);

    fixture.Tick();

    Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
    REQUIRE(moved.load());
    REQUIRE(foreignOwnerSeen.load() == -1);
    REQUIRE(first->GetUpdateCount() == 1);
    REQUIRE(second->GetUpdateCount() == 1);
    REQUIRE(first->GetLastFanOutShard() >= 0);
    REQUIRE(second->GetLastFanOutShard() == first->GetLastFanOutShard());
    // the unowned cells were visited by the spill pass, serially, and only once
    REQUIRE(stats.SpilledAnchors == 1);
    REQUIRE(stats.ForeignCellAccesses == 0);
    REQUIRE(foreign->GetUpdateCount() == 1);
    REQUIRE(foreign->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);

    // put position and registered cell back in agreement: nothing spills any more
    first->SetUpdateHook({});
    second->SetUpdateHook({});
    first->TeleportRaw(start.GetPositionX(), start.GetPositionY());
    second->TeleportRaw(start.GetPositionX(), start.GetPositionY());
    fixture.Tick();
    REQUIRE(map.GetLastFanOutTickStats().SpilledAnchors == 0);
    REQUIRE(first->GetUpdateCount() == 2);
    REQUIRE(foreign->GetUpdateCount() == 1);
}

TEST_CASE("Partition regression: objects a few yards apart across a partition line are updated by one slot", "[partition][regression]")
{
    // The premise of findings F55 and F87 under b006fcbb was that such a pair is updated
    // concurrently by two workers. Round 10: the anchors' footprints come within two grids of
    // each other, so they form one component and one slot updates both sides of the line.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x1", 0, 400.0f, 533.0f);
    Map& map = fixture.GetMap();

    TestWorldObject* anchor0 = fixture.AddObject(fixture.PointNearBoundary(0, 535.0f), true);
    TestWorldObject* anchor1 = fixture.AddObject(fixture.PointNearBoundary(1, 535.0f), true);
    TestWorldObject* near0 = fixture.AddObject(fixture.PointNearBoundary(0, 5.0f), false);
    TestWorldObject* near1 = fixture.AddObject(fixture.PointNearBoundary(1, 5.0f), false);
    REQUIRE(near0->GetExactDist2d(near1) == Approx(10.0f).margin(0.01));
    REQUIRE(fixture.ShardAt(*near0) != fixture.ShardAt(*near1));
    LoadGridOf(map, near0);
    LoadGridOf(map, near1);

    std::atomic<int32> near1UnsafeForNear0{ -1 };
    std::atomic<int32> near0UnsafeForNear1{ -1 };
    near0->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        near1UnsafeForNear0 = self.GetMap()->IsUnsafeForCurrentThreadToTouch(near1) ? 1 : 0;
    });
    near1->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        near0UnsafeForNear1 = self.GetMap()->IsUnsafeForCurrentThreadToTouch(near0) ? 1 : 0;
    });

    fixture.Tick();

    Map::FanOutTickStats const& stats = map.GetLastFanOutTickStats();
    REQUIRE(stats.Anchors == 2);
    REQUIRE(stats.Components == 1);
    REQUIRE(stats.SlotsUsed == 1);
    REQUIRE(stats.ForeignCellAccesses == 0);
    int32 const slot = anchor0->GetLastFanOutShard();
    REQUIRE(slot >= 0);
    for (TestWorldObject* obj : { anchor1, near0, near1 })
    {
        REQUIRE(obj->GetLastFanOutShard() == slot);
        REQUIRE(obj->GetUpdateCount() == 1);
        REQUIRE(obj->GetMaxConcurrentUpdates() == 1);
    }
    // the pair is one execution context: nothing to defer between them
    REQUIRE(near1UnsafeForNear0.load() == 0);
    REQUIRE(near0UnsafeForNear1.load() == 0);
}

// Finding F87 under b006fcbb: one worker linked a new object into a grid cell's intrusive list
// (Map::AddToMap -> Map::AddToGrid) while another shard's worker walked the same list from a
// grid search across the shard boundary (a TSan report). Round 10: the searcher and the summoner
// are in one component, so the search and the insert run in order on one slot; the insert is
// synchronous because every grid within SIZE_OF_GRIDS of the summon point is owned by that slot.
TEST_CASE("MP/F87 a grid search across the partition line and an AddToMap next to it run in one slot", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x1", 0, 400.0f, 533.0f);
    Map& map = fixture.GetMap();

    fixture.AddObject(fixture.PointNearBoundary(0, 535.0f), true);
    fixture.AddObject(fixture.PointNearBoundary(1, 535.0f), true);
    TestWorldObject* searcher = fixture.AddObject(fixture.PointNearBoundary(0, 30.0f), false);
    Position const summonPos = fixture.PointNearBoundary(1, 30.0f);
    TestWorldObject* summoner = fixture.AddObject(summonPos, false);
    LoadGridOf(map, searcher);
    LoadGridOf(map, summoner);

    uint32 const rounds = 20 * StressFactor();
    std::atomic<uint32> found{ 0 };
    std::atomic<uint32> summonedInWorld{ 0 };
    std::atomic<uint32> deferredAdds{ 0 };
    std::atomic<bool> searchDone{ false };
    std::atomic<bool> summonDone{ false };

    searcher->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (searchDone.exchange(true))
            return;

        for (uint32 i = 0; i < rounds * 4; ++i)
        {
            GridObjectCounter counter;
            Cell::VisitGridObjects(&self, counter, 100.0f);
            found = counter.Count;
        }
    });
    summoner->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        if (summonDone.exchange(true))
            return;

        for (uint32 i = 0; i < rounds; ++i)
        {
            if (self.GetMap()->WouldDeferAddToMapAt(summonPos.GetPositionX(), summonPos.GetPositionY()))
                ++deferredAdds;
            TestWorldObject* summon = fixture.CreateObject(summonPos, false);
            if (fixture.AddToMap(summon) && summon->IsInWorld())
                ++summonedInWorld;
        }
    });

    fixture.Tick();

    REQUIRE(searchDone.load());
    REQUIRE(summonDone.load());
    REQUIRE(searcher->GetLastFanOutShard() >= 0);
    REQUIRE(summoner->GetLastFanOutShard() == searcher->GetLastFanOutShard());
    REQUIRE(map.GetLastFanOutTickStats().ForeignCellAccesses == 0);
    REQUIRE(deferredAdds.load() == 0);
    REQUIRE(summonedInWorld.load() == rounds);
    // the search really reached across: it saw at least itself and the summoner
    REQUIRE(found.load() >= 2);
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 4 + rounds);
}

// ---------------------------------------------------------------------------------------------
// F83 - TerrainInfo::GetGrid's unlocked peek at _loadedGrids

// Finding F83: b006fcbb read TerrainInfo::_loadedGrids without _loadMutex in TerrainInfo::GetGrid
// while another worker set a bit of the same word under the lock (a TSan report). MP-072 peeks
// under the shared lock. Four slots run the lookups concurrently; run under TSan for the race half.
TEST_CASE("MP/F83 terrain lookups from four slots do not race on the loaded-grids bitset", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    uint32 const shardCount = fixture.GetShardCount();

    Rendezvous rendezvous(shardCount);
    std::atomic<uint32> lookups{ 0 };
    std::atomic<bool> done{ false };
    int32 const span = 3;

    for (uint32 shard = 0; shard < shardCount; ++shard)
    {
        TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(shard), true);
        obj->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
        {
            if (done.load())
                return;

            rendezvous.ArriveAndWait();
            // grids around the anchor that nothing has loaded terrain for yet
            for (int32 dx = -span; dx <= span; ++dx)
            {
                for (int32 dy = -span; dy <= span; ++dy)
                {
                    float x = self.GetPositionX() + float(dx) * SIZE_OF_GRIDS;
                    float y = self.GetPositionY() + float(dy) * SIZE_OF_GRIDS;
                    self.GetMap()->GetAreaId(self.GetPhaseShift(), x, y, 0.0f);
                    ++lookups;
                }
            }
        });
    }

    fixture.Tick();
    done = true;

    REQUIRE_FALSE(rendezvous.TimedOut.load());
    REQUIRE(lookups.load() == shardCount * uint32((2 * span + 1) * (2 * span + 1)));
}

// ---------------------------------------------------------------------------------------------
// F59 / F93 - nothing stops an instanceable map from being partitioned

TEST_CASE("MP/F59 MP/F93 an opted-in map id that is not a continent is never sharded", "[partition][regression]")
{
    PartitionTestMap::EnsureMapEntries();
    uint32 const mapId = PartitionTestMap::FirstMapId + 20;
    MapEntry* entry = const_cast<MapEntry*>(sMapStore.LookupEntry(mapId));
    REQUIRE(entry != nullptr);

    PartitionConfigReset configReset;
    MapInstanceTypeRestore typeRestore(entry);

    auto shardCountFor = [&](uint32 instanceType)
    {
        entry->InstanceType = instanceType;
        // configured after the type is known, so a fix inside MapPartitionMgr::Configure counts too
        sMapPartitionMgr->Configure(true, Trinity::StringFormat("{}:2x2", mapId), 0, 400.0f);
        Map map(mapId, time_t(300000), 1, DIFFICULTY_NONE);
        return map.GetObjectsStoreShardCount();
    };

    // control: the same id as an ordinary continent is split in four
    REQUIRE_FALSE(entry->Instanceable());
    REQUIRE(shardCountFor(MAP_COMMON) == 4);

    // MP-049: only an open-world MapEntry is sharded; dungeons, raids, battlegrounds and arenas
    // sharing an opted-in id stay single-shard
    CHECK(shardCountFor(MAP_INSTANCE) == 1);
    CHECK(shardCountFor(MAP_RAID) == 1);
    CHECK(shardCountFor(MAP_BATTLEGROUND) == 1);
    CHECK(shardCountFor(MAP_ARENA) == 1);
    CHECK(shardCountFor(MAP_SCENARIO) == 1);
    // and the same id as a continent again is split
    CHECK(shardCountFor(MAP_COMMON) == 4);
}

// ---------------------------------------------------------------------------------------------
// F95 - worker pools are never released (MP-080: one process-wide pool, released when idle)

TEST_CASE("MP/F95 MP-080 the shared fan-out pool is released after an idle period and recreated on demand", "[partition][regression]")
{
    uint32 const mapId = PartitionTestMap::FirstMapId + 21;
    PartitionTestMap fixture(mapId, "2x2");
    Map& map = fixture.GetMap();
    TestWorldObject* obj = fixture.AddObject(fixture.ShardCenter(0), true);

    PartitionTestMap::ReleaseSharedWorkerPool();
    REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());
    fixture.Tick();
    REQUIRE(sMapPartitionMgr->HasWorkerPool());
    REQUIRE(obj->GetLastFanOutShard() >= 0);

    // the first world tick after a fan-out tick only restarts the idle period, however long it was
    uint32 const quarter = MapPartitionMgr::WORKER_POOL_IDLE_RELEASE_MS / 4;
    sMapPartitionMgr->ReleaseIdleWorkerPool(MapPartitionMgr::WORKER_POOL_IDLE_RELEASE_MS);
    REQUIRE(sMapPartitionMgr->HasWorkerPool());

    // the operator turns partitioning off for this map at runtime (.partition disable)
    sMapPartitionMgr->SetForceDisabled(mapId, true);
    for (uint32 i = 0; i < 3; ++i)
    {
        fixture.Tick();
        sMapPartitionMgr->ReleaseIdleWorkerPool(quarter);
        REQUIRE(sMapPartitionMgr->HasWorkerPool());
    }

    REQUIRE(MapPartitioningTestAccess::IsTickForceDisabled(map));
    REQUIRE(obj->GetUpdateCount() == 4);
    REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);

    // a full idle period without any fan-out: the pool (and its threads) is gone
    fixture.Tick();
    sMapPartitionMgr->ReleaseIdleWorkerPool(quarter);
    REQUIRE_FALSE(sMapPartitionMgr->HasWorkerPool());

    // and the next fan-out tick creates it again
    sMapPartitionMgr->SetForceDisabled(mapId, false);
    fixture.Tick();
    REQUIRE(sMapPartitionMgr->HasWorkerPool());
    REQUIRE(obj->GetUpdateCount() == 6);
    REQUIRE(obj->GetLastFanOutShard() >= 0);
}

// ---------------------------------------------------------------------------------------------
// F100 - Map::RemoveFromMap no longer asserts on an object that is not in a grid

TEST_CASE("Partition regression: an object whose AddToMap was deferred and that is despawned before the barrier is deleted cleanly", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    // the case the IsInGrid() guard in Map::RemoveFromMap was added for
    TestWorldObject* summon = fixture.CreateObject(fixture.ShardCenter(2), false);
    ObjectGuid const guid = summon->GetGUID();
    {
        MapPartitioningTestAccess::ShardScope scope(map, 0);
        // no ownership is live and the destination grid does not exist: deferred, yet reported as success
        REQUIRE(map.WouldDeferAddToMapAt(summon->GetPositionX(), summon->GetPositionY()));
        REQUIRE(fixture.AddToMap(summon));
        REQUIRE_FALSE(summon->IsInWorld());
        REQUIRE_FALSE(summon->IsInGrid());
        REQUIRE(MapPartitioningTestAccess::IsPendingDeferredAdd(map, summon));
        // TempSummon::UnSummon(0) in the same Update()
        map.AddObjectToRemoveList(summon);
        REQUIRE(summon->IsDestroyedObject());
        REQUIRE_FALSE(MapPartitioningTestAccess::IsInRemoveList(map, summon));
    }

    MapPartitioningTestAccess::DrainDeferredBuffers(map);
    REQUIRE(MapPartitioningTestAccess::IsInRemoveList(map, summon));
    REQUIRE(fixture.IsAlive(guid));

    // barrier: the AddToMap replay must skip the destroyed object, then RemoveFromMap runs on
    // an object that never entered a grid and consumes its pending entry (MP-083)
    fixture.DelayedUpdateOnly();

    REQUIRE(MapPartitioningTestAccess::GetPendingDeferredAddCount(map) == 0);
    REQUIRE_FALSE(fixture.IsAlive(guid));
    REQUIRE(MapPartitioningTestAccess::GetRemoveListSize(map) == 0);
    REQUIRE(map.GetObjectsStoreSize<GameObject>() == 0);
    REQUIRE_FALSE(MapPartitioningTestAccess::HasObjectShardIndex(map, guid));
    REQUIRE(fixture.GetAliveObjectCount() == 0);
}

#ifndef _WIN32
TEST_CASE("MP/F100 MP-083 RemoveFromMap of an object that never entered a grid and has no pending deferred add still asserts",
    "[partition][regression]")
{
    // b006fcbb made Map::RemoveFromMap skip RemoveFromGrid for any object not in a grid, on every
    // map (finding F100, part 2). MP-083 narrowed that again: only an object whose AddToMap was
    // deferred and not replayed yet may get there without a grid (previous case); anything else is
    // a double removal and hits RemoveFromGrid's ASSERT(IsInGrid()) as without partitioning.
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "");
    Map& map = fixture.GetMap();
    REQUIRE(fixture.GetShardCount() == 1);

    TestWorldObject* obj = fixture.CreateObject(0.0f, 0.0f, false);
    ObjectGuid const guid = obj->GetGUID();
    REQUIRE(obj->FindMap() == &map);
    REQUIRE_FALSE(obj->IsInGrid());

    // straight to Map::RemoveFromMap: the fixture's own RemoveFromMap skips objects not in a grid
    ChildOutcome outcome = RunInChildProcess([&]
    {
        map.RemoveFromMap(static_cast<GameObject*>(obj), false);
        return 0;
    });
    REQUIRE(outcome.Forked);
    CAPTURE(outcome.ExitedNormally, outcome.ExitCode, outcome.Signal);
    CHECK(outcome.Died());

    // the parent never ran the removal: the object is still usable
    REQUIRE(fixture.IsAlive(guid));
    REQUIRE(fixture.AddToMap(obj));
    REQUIRE(obj->IsInWorld());
    REQUIRE(obj->IsInGrid());
    REQUIRE(map.GetGameObject(guid) == obj);
}
#endif

// ---------------------------------------------------------------------------------------------
// F85 - spawn id lookups prefer a spawned GameObject

TEST_CASE("MP/F85 GetGameObjectBySpawnId prefers a spawned instance whatever the insertion order", "[partition][regression]")
{
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "2x2");
    Map& map = fixture.GetMap();

    TestWorldObject* spawned = fixture.AddObject(fixture.ShardCenter(0));
    TestWorldObject* despawned = fixture.AddObject(fixture.ShardCenter(3));
    TestWorldObject* alsoDespawned = fixture.AddObject(fixture.ShardCenter(1));
    despawned->SetSpawnedByDefault(false);
    alsoDespawned->SetSpawnedByDefault(false);
    REQUIRE(spawned->isSpawned());
    REQUIRE_FALSE(despawned->isSpawned());
    REQUIRE_FALSE(alsoDespawned->isSpawned());

    ObjectGuid::LowType const spawnedFirst = UI64LIT(0x7FFF0000A5A50010);
    ObjectGuid::LowType const spawnedLast = UI64LIT(0x7FFF0000A5A50011);
    ObjectGuid::LowType const noneSpawned = UI64LIT(0x7FFF0000A5A50012);
    REQUIRE(map.GetGameObjectBySpawnId(spawnedFirst) == nullptr);

    map.AddGameObjectToSpawnIdStore(spawnedFirst, spawned);
    map.AddGameObjectToSpawnIdStore(spawnedFirst, despawned);
    map.AddGameObjectToSpawnIdStore(spawnedLast, despawned);
    map.AddGameObjectToSpawnIdStore(spawnedLast, spawned);
    map.AddGameObjectToSpawnIdStore(noneSpawned, despawned);
    map.AddGameObjectToSpawnIdStore(noneSpawned, alsoDespawned);

    // SmartScript::FindGameObjectNear and Map::_FindGameObject (DB script commands) now resolve
    // through this accessor instead of taking the first entry of the multimap
    REQUIRE(map.GetGameObjectBySpawnId(spawnedFirst) == spawned);
    REQUIRE(map.GetGameObjectBySpawnId(spawnedLast) == spawned);
    REQUIRE(map.GetGameObjectsBySpawnId(spawnedFirst).size() == 2);

    // nothing spawned: falls back to the first entry of the range
    Map::GameObjectBySpawnIdResult all = map.GetGameObjectsBySpawnId(noneSpawned);
    REQUIRE(all.size() == 2);
    REQUIRE(map.GetGameObjectBySpawnId(noneSpawned) == all.front());

    // the same spawn id is found from inside any shard's fan-out context
    {
        MapPartitioningTestAccess::ShardScope scope(map, 2);
        REQUIRE(map.GetGameObjectBySpawnId(spawnedLast) == spawned);
    }

    map.RemoveGameObjectFromSpawnIdStore(spawnedFirst, spawned);
    REQUIRE(map.GetGameObjectBySpawnId(spawnedFirst) == despawned);
    map.RemoveGameObjectFromSpawnIdStore(spawnedFirst, despawned);
    REQUIRE(map.GetGameObjectBySpawnId(spawnedFirst) == nullptr);

    map.RemoveGameObjectFromSpawnIdStore(spawnedLast, despawned);
    map.RemoveGameObjectFromSpawnIdStore(spawnedLast, spawned);
    map.RemoveGameObjectFromSpawnIdStore(noneSpawned, despawned);
    map.RemoveGameObjectFromSpawnIdStore(noneSpawned, alsoDespawned);
    REQUIRE(map.GetGameObjectsBySpawnId(spawnedLast).empty());
    REQUIRE(map.GetGameObjectsBySpawnId(noneSpawned).empty());
}

// ---------------------------------------------------------------------------------------------
// F98 - the disabled path

TEST_CASE("MP/F98 a map that is not opted in keeps every partition code path on the serial side", "[partition][regression]")
{
    // partitioning enabled globally, but this map id is not in Map.Partitioning.MapIds
    PartitionTestMap fixture(PartitionTestMap::FirstMapId, "");
    Map& map = fixture.GetMap();
    REQUIRE(fixture.GetShardCount() == 1);
    REQUIRE(map.GetObjectsStoreShardCount() == 1);

    TestWorldObject* a = fixture.AddObject(-3000.0f, -3000.0f, true);
    TestWorldObject* b = fixture.AddObject(3000.0f, 3000.0f, true);
    TestWorldObject* onOrigin = fixture.AddObject(1.0f, 1.0f, true);
    TestWorldObject* doomed = fixture.AddObject(3010.0f, 3010.0f, false);
    ObjectGuid const doomedGuid = doomed->GetGUID();

    std::atomic<bool> sawFanOut{ false };
    std::atomic<bool> sawUnsafe{ false };
    std::atomic<bool> removeListedImmediately{ false };
    a->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        Map* m = self.GetMap();
        if (m->CurrentFanOutShardForThisMap() || Map::IsAnyFanOutInProgressOnThisThread())
            sawFanOut = true;
        if (m->IsUnsafeForCurrentThreadToTouch(b) || m->IsCrossPartition(&self, b))
            sawUnsafe = true;
    });
    b->SetUpdateHook([&](TestWorldObject& self, uint32 /*diff*/)
    {
        // no per-shard buffer in between: the request is in the real container at once
        self.GetMap()->AddObjectToRemoveList(doomed);
        removeListedImmediately = MapPartitioningTestAccess::IsInRemoveList(*self.GetMap(), doomed);
    });

    fixture.Tick();

    for (TestWorldObject* obj : { a, b, onOrigin })
    {
        REQUIRE(obj->GetUpdateCount() == 1);
        REQUIRE(obj->GetLastUpdateThread() == fixture.GetMainThread());
        REQUIRE(obj->GetLastFanOutShard() == TestWorldObject::NoFanOutShard);
        REQUIRE(map.ShardOf(obj) == 0);
        REQUIRE(map.GetPartitionIndexForObject(obj) == 0);
    }
    REQUIRE_FALSE(sawFanOut.load());
    REQUIRE_FALSE(sawUnsafe.load());
    REQUIRE(removeListedImmediately.load());
    REQUIRE_FALSE(fixture.IsAlive(doomedGuid));
    REQUIRE(MapPartitioningTestAccess::GetFanOutEpoch(map) == 0);
    REQUIRE_FALSE(map.IsNearPartitionBoundary(1.0f, 1.0f, 1000.0f));
    REQUIRE(map.GetObjectsStoreShard(0).Size<GameObject>() == 3);
}

// ---------------------------------------------------------------------------------------------
// Status of every review finding (F0..F101) with respect to the unit-test harness.
//
//  here      = covered by a TEST_CASE in this file (name starts with MP/F<n>, or named below)
//  other     = covered by another area file of the Map Partitioning test set
//  unit      = out of reach: needs a real Unit / Creature with template, AI, auras, combat,
//              threat or spells (the harness has GameObjects and bare, data-less Creatures only)
//  player    = out of reach: needs a Player (WorldSession, DB)
//  data      = out of reach: needs client data files or world-DB content
//  private   = out of reach: needs private state no public API or test accessor exposes
//  n/a       = not unit-testable (documentation, performance, operator tooling)
//
//  F0   here    fixed (MP-001); child-process case
//  F1   unit    single-target aura bookkeeping (Aura, SpellInfo)
//  F2   here    fixed (MP-003); child-process case
//  F3   unit    Minion / TempSummon despawn with SetMinion deferral
//  F4   unit    VignetteData lifetime; also needs AddressSanitizer to be observable
//  F5   here    fixed (MP-006); deterministic case + two-slot race case (run under TSan)
//  F6   unit    charm teardown (auras, Player charmer)
//  F7   unit    CombatManager references (faction data, combat rules)
//  F8   player  KillRewarder over group members
//  F9   unit    proc system (auras, SpellInfo)
//  F10  player  AreaTrigger actions on a Player
//  F11  here    same root as F5, covered by the two F5 cases
//  F12  data    DynamicMapTree lazy balance needs a GameObjectModel (private constructor,
//               GameObjectModel::Create needs the client model list)
//  F13  data    with an empty _dynamicTree the unlocked readers and the locked writers touch
//               no common memory; a conflicting insert/remove needs a GameObjectModel
//  F14  data    as F12 / F13
//  F15  here    same root as F5, covered by the two F5 cases
//  F16  player  Unit::Kill over tappers, groups and pets
//  F17  player  Player::m_clientGUIDs through shared vision
//  F18  data    as F12
//  F19  data    as F13
//  F20  data    MMapManager nav mesh queries need mmap files
//  F21  player  Map::PlayerRelocation on a vehicle passenger
//  F22  here    fixed (MP-017); real two-slot case
//  F23  here    fixed (MP-018); in-memory half + DB half as a differential child-process case
//  F24  other   deferred-op area
//  F25  other   safety-predicate area
//  F26  unit    SummonCreature with minion summon properties
//  F27  player  Player::StopCastingCharm
//  F28  unit    RemoveCharmedBy
//  F29  unit    CombatManager::SetInCombatWith
//  F30  unit    UpdateOwnerCombatState
//  F31  other   safety-predicate area
//  F32  unit    Unit::Attack / AttackStart and motion master
//  F33  unit    Unit::StopAttackFaction (attackers, faction templates)
//  F34  unit    RemoveVehicleKit with seated passengers (control-vehicle auras)
//  F35  unit    as F26
//  F36  here    fixed by the round 10 ownership predicate; real two-slot case
//  F37  unit    VehicleJoinEvent (control-vehicle aura)
//  F38  unit    VehicleJoinEvent
//  F39  unit    TempSummon::UnSummon and summoner AI
//  F40  unit    Spell aura application
//  F41  other   safety-predicate area (the own-thread half is also asserted by the F36 case here)
//  F42  unit    persistent area aura (DynamicObject + spell)
//  F43  unit    spell hit phase procs
//  F44  unit    GameObject owner link (Unit::RemoveGameObject, needs a GameObjectTemplate)
//  F45  unit    AreaTrigger / DynamicObject caster link
//  F46  player  GameObject per-player state
//  F47  data    PathGenerator needs nav mesh queries (mmap files)
//  F48  data    as F20
//  F49  here    same root as F5, covered by the two F5 cases
//  F50  private Map::SetSpawnGroupActive returns before touching _toggledSpawnGroupIds unless
//               ObjectMgr::_spawnGroupDataStore has the group; that store has no public mutator
//               (only LoadSpawnGroupTemplates, which needs the world DB)
//  F51  here    same root as F23, covered by the two F23 cases
//  F52  private as F50
//  F53  player  Group / Guild from Unit::Kill
//  F54  player  Totem::UnSummon over group members
//  F55  private there is no validation function to call; the geometric premise is pinned by
//               "objects a few yards apart across a shard boundary ..." and the racing
//               visibility path itself needs a Player
//  F56  other
//  F57  other
//  F58  other   layout area
//  F59  here    fixed (MP-049) together with F93
//  F60  n/a     documentation; the frozen-at-construction contract is F57's test
//  F61  other   layout area
//  F62  other
//  F63  other   layout area
//  F64  other   worker-pool area
//  F65  other   worker-pool area
//  F66  n/a     comment-only defect
//  F67  here    mechanism removed; the round 10 equivalent (MP-057 spill of a displaced anchor) is
//               pinned
//  F68  other   safety-predicate area
//  F69  other   deferred-op area
//  F70  other   deferred-op area
//  F71  other
//  F72  other
//  F73  other
//  F74  unit    CombatManager::InheritCombatStatesFrom
//  F75  unit    ThreatManager (threat lists need creature templates and combat)
//  F76  unit    ThreatManager::FixateTarget
//  F77  unit    ThreatManager::AddThreat
//  F78  unit    ThreatManager::ClearThreat
//  F79  unit    Unit::Attack
//  F80  player  Pet::Remove -> Player::RemovePet
//  F81  unit    spell hit on a foreign target
//  F82  unit    SummonCreatureGroup needs ObjectMgr summon groups and Creature::Create (templates)
//  F83  here    fixed (MP-072); four-slot case (run under TSan)
//  F84  unit    SmartScript::ProcessAction (SmartAI on a Creature)
//  F85  here    passing pin of the new lookup semantics
//  F86  data    VMapManager2 tile loading (vmap files); a latency issue, not a correctness one
//  F87  here    premise gone in round 10 (one slot); pinned by two cases
//  F88  private as F50 (spawn group data)
//  F89  player  OutdoorPvP zone scripts
//  F90  n/a     documentation
//  F91  data    as F86
//  F92  unit    CreatureGroup with live members and AI
//  F93  here    fixed (MP-049) together with F59
//  F94  n/a     documentation
//  F95  here    fixed (MP-080, shared pool released when idle); the shard-count cap is F58 / F97
//  F96  n/a     needs a ChatHandler; the underlying divergence is F57's test
//  F97  other   layout area
//  F98  here    passing functional pin of the not-opted-in path (the cost itself is a benchmark)
//  F99  n/a     documentation
//  F100 here    part 2 (RemoveFromMap guard) narrowed by MP-083, pinned by two cases; part 1
//               (MonsterSight clamp) lives in World::LoadConfigSettings, which needs a loaded config file
//  F101 other
