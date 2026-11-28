# ArgusCore

<p align="center">
  <img src="assets/logo/ArgusCore.png" alt="ArgusCore" width="400"/>
</p>

<p align="center">
  <a href="#about">About</a> &nbsp;|&nbsp;
  <a href="#building">Building</a> &nbsp;|&nbsp;
  <a href="#configuration">Configuration</a> &nbsp;|&nbsp;
  <a href="#map-partitioning">Map Partitioning</a> &nbsp;|&nbsp;
  <a href="#world-layering">World Layering</a> &nbsp;|&nbsp;
  <a href="#contributing">Contributing</a>
</p>

| Platform | Status |
|----------|--------|
| Linux (GCC) | [![Linux Build](../../actions/workflows/build-linux.yml/badge.svg)](../../actions/workflows/build-linux.yml) |
| Windows x64 | [![Windows Build](../../actions/workflows/build-windows.yml/badge.svg)](../../actions/workflows/build-windows.yml) |

---

## About

ArgusCore is a server emulator for World of Warcraft 7.3.5 (Legion), written in C++. It started as a fork of
[TrinityCore](https://github.com/TrinityCore/TrinityCore) and still shares most of its internals - you will see
`Trinity::` and `TC_LOG_*` all over the code, and that is on purpose.

What we care about, in this order:

1. The server stays stable and playable after every change.
2. Gameplay behaves like Legion did. Engine work must not change it unless that is the point of the change.
3. The code gets modernized a piece at a time, not in big rewrites.

On top of TrinityCore, ArgusCore adds two optional engine features for busy realms:
[Map Partitioning](#map-partitioning) and [World Layering](#world-layering). Both are off (or dormant) until you
configure them.

---

## Building

You need a separate build directory; building inside the source tree is blocked.

<details open>
<summary><b>Linux</b></summary>

| Dependency | Minimum version |
|------------|-----------------|
| CMake | 3.28 |
| GCC | 12 |
| OpenSSL | 3.0 |
| Boost | 1.74 |
| MySQL | 8.0.34 (or MariaDB 10.6.3) |

On Ubuntu 24.04:

```bash
sudo apt-get install cmake gcc-13 g++-13 ninja-build \
  libboost-all-dev libssl-dev libmysqlclient-dev \
  libreadline-dev zlib1g-dev
```

Then:

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DSCRIPTS=static -DTOOLS=ON -DSERVERS=ON

cmake --build build --parallel $(nproc)
```

</details>

<details>
<summary><b>Windows</b></summary>

| Dependency | Minimum version |
|------------|-----------------|
| CMake | 3.28 |
| Visual Studio | 2022 (MSVC 14.3+) |
| OpenSSL | 3.0 |
| Boost | 1.83 |
| MySQL | 8.0.34 |

With Chocolatey:

```powershell
choco install cmake openssl boost-msvc-14.3
```

For the MySQL connector, download the Windows ZIP from [dev.mysql.com](https://dev.mysql.com/downloads/mysql/)
and point `MYSQL_ROOT_DIR` at the extracted folder.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DSCRIPTS=static -DTOOLS=ON -DSERVERS=ON `
  -DMYSQL_ROOT_DIR="C:\mysql"

cmake --build build --config RelWithDebInfo --parallel 4
```

</details>

<details>
<summary><b>Useful build options and running the tests</b></summary>

| Option | What it does |
|--------|--------------|
| `-DTOOLS=OFF` | Skips the map/vmap/mmap extractors. Much faster if you already have the data. |
| `-DBUILD_TESTING=ON` | Builds the unit tests (off by default). |
| `-DWITH_WARNINGS=ON` | Same warning level CI uses. |
| `-DSCRIPTS=static\|dynamic\|minimal-static\|none` | How the content scripts are built. |

The tests are a separate `tests` program and are never part of the server:

```bash
cmake -S . -B build -G Ninja -DBUILD_TESTING=ON ...
cmake --build build --target tests
cd build && ctest --output-on-failure
```

</details>

---

## Configuration

Copy the sample configs next to the binaries and edit them:

```
src/server/worldserver/worldserver.conf.dist  ->  worldserver.conf
src/server/bnetserver/bnetserver.conf.dist    ->  bnetserver.conf
```

The default database user and password are both `arguscore`. The server applies SQL updates by itself at
startup, so after pulling new commits you usually just restart it.

---

## Map Partitioning

**Status: experimental, off by default.** It passes the automated test suite (including ThreadSanitizer and
AddressSanitizer runs), but it has not been through real in-game testing yet. Try it on a test realm first.

### The problem

A normal TrinityCore-style server updates each map on one thread. That is fine for dungeons, but on a busy realm
a whole continent - every player, creature and spell on it - ends up on a single CPU core, while the other
cores have nothing to do. Adding cores does not help, because one map cannot be split.

### What partitioning does

With partitioning on, a continent's update is spread over several cores. Every tick the server looks at where
things are happening:

- Players and active objects that are close to each other are put in the same group. So are things that are
  linked: a player and their pet, a vehicle and its passengers, anything that is in combat with each other.
- Groups that are far enough apart (roughly 3-4 km at default view distance) run at the same time on
  different cores.
- Each part of the map belongs to exactly one group during a tick, so two cores never update the same thing.

Players still see each other, chase each other, fight and target across the whole map exactly as before.
There are no walls or borders between groups; the groups are rebuilt every tick and are only a way of
scheduling work.

When something does need to touch another group - for example a spell cast on a target far away - that one
action is held back and done right after the parallel part of the tick, in order. The rest of the map keeps
running in parallel.

### How much faster is it?

It depends entirely on how spread out your players are. From the benchmark in the test suite (768 objects,
23 worker threads):

| Situation | Parallel | Single thread |
|-----------|----------|---------------|
| Players spread over the continent | 0.63 ms per tick | 7.96 ms per tick |
| Everyone standing in one place | 7.97 ms per tick | 7.98 ms per tick |

So you get roughly 12x when people are spread out, and nothing (but also no loss) when everyone is in one
spot, like a capital city or a world boss. That spot still runs on one core. These numbers come from test
objects, not real players, so treat them as a rough idea.

With partitioning disabled, or on a map below the player threshold, the server runs exactly the same way it
did before - no extra cost was measurable.

### Turning it on

In `worldserver.conf`:

```ini
Map.Partitioning.Enabled = 1
# mapId:ColumnsxRows - Eastern Kingdoms and Kalimdor here, 4x4 = up to 16 tasks per map
Map.Partitioning.MapIds = "0:4x4,1:4x4"
# below this many players the map updates the normal way
Map.Partitioning.MinPopulationForFanout = 50
```

Only open-world continents can be partitioned. Dungeons, raids, battlegrounds, arenas, garrisons and order
halls are ignored even if you list them. Do not add a map that runs an OutdoorPvP or Battlefield script
(Wintergrasp, Tol Barad, Ashran and so on). Changing these keys needs a restart.

In game, GMs can use:

```
.partition status         - groups, threads, timings and deferred work of the last tick
.partition disable <map>  - switch a map back to normal updates on the fly (e.g. .partition disable 0)
.partition enable <map>   - switch it on again
```

<details>
<summary><b>Known limitations</b></summary>

- A crowd in one place does not get faster. Splitting a single fight across cores would change how the game
  behaves, so it is not done.
- A search that starts very far away from its group (some spells with a far-away target location from spell
  data) can miss objects that belong to another group running at the same time. This is counted and logged.
- Some lookups by GUID and some map-wide loops still read objects another core may be updating. Writes from
  those paths are held back safely, but the reads themselves are not fully protected yet.
- The full list, with the reasoning behind each item, is kept in the project's fix log (section
  "Map Partitioning round 10").

</details>

---

## World Layering

Layering is the other way of handling a crowded continent. Instead of splitting one world over several
cores, it makes extra copies of the open world when it gets full - like the "layers" on Blizzard's servers.

- A new layer is opened when one has more than `Layer.MaxPlayersPerLayer` players (default 400).
- Players are placed on a layer when they enter a zone. When you join a group you follow the group leader to
  their layer.
- Quiet layers are merged back once they drop under `Layer.MinPlayersPerLayer` (default 80).
- Players cannot be moved between layers more than once every `Layer.ChangeCooldownSecs` (default 30 minutes).

Each layer is its own map, so layers already run on different cores if `MapUpdate.Threads` is above 1.
Dungeons and other instances are not layered.

### Layering and partitioning together

They are independent and you can use either one, both, or neither:

| Layering | Partitioning | What happens |
|----------|--------------|--------------|
| off | off | Classic behaviour: one continent, one thread. |
| off | on | One shared world, spread over several cores. Everyone can meet everyone. |
| on | off | Several copies of the world, each on its own thread. |
| on | on | Several copies, and each copy is spread over several cores. |

Partitioning keeps the whole population in one world, which is what most people want. Layering is the
fallback when even that is too much.

---

## Contributing

Pull requests are welcome. Please keep them small: one fix or one feature per PR, and do not mix gameplay
changes with engine/threading changes. Commit messages look like `fix(engine): short summary`, with a body that
explains what changed and why.

Found a bug? Open an issue in the [issue tracker](../../issues). Check for an existing one first, and include
your server log, database version and the steps to reproduce it.

## License

GPL 2.0, see [COPYING](COPYING).

ArgusCore is based on TrinityCore. The original TrinityCore code is copyright the TrinityCore developers
(2008 - present).
