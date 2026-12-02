# YurOTS Reforged

A modernized fork of the original YurOTS Open Tibia Server from 2006.

YurOTS is Yurez's Open Tibia Server for **Tibia 7.6**, based on the OTServ CVS from 2006-01-14.
This repository starts from the original **YurOTS 0.9.4f** release, imported as-is in the first commit.

## Status

| Goal | State |
| --- | --- |
| Build with CMake on a current Linux toolchain and modern C++ | Done: GCC 14, C++20, Lua 5.4, no Boost |
| Run in Docker with a compose file: MySQL and the server | Done: MariaDB 11.4 + server |
| Keep the 7.6 protocol and the original gameplay | Kept. Bug fixes and the completed spells below change behaviour |

What changed against the 2006 code:

- **Build**: CMake replaces the Dev-C++/MSVC projects. The feature switches (`YUR_*`, `TLM_*`, ...) from the Dev-C++ project are in `ots/CMakeLists.txt`. Windows-only code is removed.
- **Lua 5.0 → 5.4**: the C++ binding is ported. Numbers are passed to scripts as integers, so texts show `100`, not `100.0`. `fishing.lua` uses `//` where 5.4 requires integer arguments. Errors in action, spell and NPC scripts are now logged with file and line. Before, failing action and spell scripts stopped working without any message.
- **Standard library**: threads, locks and timers use `std::thread`/`std::recursive_mutex`/`std::chrono`. Boost (`bind`, `function`, `regex`, `tokenizer`) and `hash_map` are replaced by their `std` counterparts.
- **64-bit fixes**: the 2006 code assumed a 4-byte `long`. Fixed: reading `items.otb`/OTBM headers, client IP checks, IP bans, `/info`, and `rand()` overflows (Linux `RAND_MAX` is 2^31-1) in hit, defense and loot chances.
- **Linux fixes**: NPC files are lowercase, because the server looks them up in lowercase and Linux file names are case-sensitive (before, no NPC loaded on Linux). SIGTERM/SIGINT log everyone out, save and exit, so `docker compose stop` and Ctrl+C no longer lose progress since the last autosave.
- **Other fixes**: undefined behaviour and memory errors found with ASan/UBSan, including a stack overwrite in `/info`, a race when handing sockets to connection threads, and unaligned reads.
- **Spells and runes**: the 2006 release declared spells and runes in `spells.xml` without scripts, so casting them did nothing. Added:
  - the runes Intense Healing, Antidote, Paralyze, Chameleon, Desintegrate, Animate Dead and Convince Creature;
  - a working Destroy Field rune (the old script only showed a puff);
  - the 13 spells that make runes from a blank rune.
  New Lua functions for spell scripts (`getCreatureId`, `getTopItemId`, `canCastAt`, `sendMagicEffect`, `curePoison`, `paralyze`, `destroyFields`, `desintegrate`, `animateDead`, `convinceCreature`) back them. Monster attacks that pointed at missing spells (Demon, Witch, Old Widow, Orshabaal, fire devils and others) now work.
- **MySQL backend** (new): `sourcedata = "SQL"` stores accounts, players, items, depots, storage, deaths, spells and VIP lists in MySQL/MariaDB. The XML backend still works.
- **Config**: `config.lua` is read from the working directory, falling back to `~/.otserv/config.lua`. Selected settings can be overridden by environment variables (see below). The new `localips` option is needed behind NAT/Docker.

## Running with Docker

```sh
cp .env.example .env          # set OTS_IP and the passwords
docker compose up -d --build
docker compose run --rm ots --import-xml   # once: copy data/ accounts and players into the database
```

- `OTS_IP` is the address the server hands out in the character list. Use your LAN or public IP so the client can reach it (`127.0.0.1` only works for a client on the same machine). Keep the host port at 7171, because the character list advertises port 7171.
- `--import-xml` copies `ots/data/accounts`, `players` and `vip` into the database: the sample account `111111` / `tibia` and the character templates `0`–`4` used by the built-in account maker. Run it once on an empty database. It updates players that already exist.
- The image holds the game data (map, items, scripts, monsters, NPCs), so `docker compose up -d --build` applies changes to them. What the server writes lives in the volume `ots-state` (`/srv/ots/state`): houses, `houseitems.xml`, `guilds.xml`, `queue.xml`, `report.log`, and in XML mode also `players`, `accounts` and `vip`. These start as copies of the files in `ots/data/` on the first run. The database lives in the volume `db-data`.
- `docker compose stop` logs online players out and saves before the server exits.
- Set `OTS_SOURCEDATA=XML` to use the XML files instead of MySQL. The MariaDB service still starts, but the server doesn't use it.

### Prebuilt image

Released versions are published to the GitHub Container Registry as `ghcr.io/krzlew/yurots` (tags `0.9.5`, `0.9`, `latest`; amd64 and arm64). To run one without building, keep the repository checkout (compose loads `ots/sql/schema.sql` from it) and set the image:

```sh
OTS_IMAGE=ghcr.io/krzlew/yurots:0.9.5 docker compose up -d --no-build
```

Connect with a Tibia 7.6 client through an IP changer pointed at `OTS_IP`, or with [YurOTS Client](https://github.com/krzlew/YurOTS-Client) (OTClient preset for this server).

### Environment variables

| Variable | config.lua key | Default |
| --- | --- | --- |
| `OTS_IP` | `ip` | `auto` |
| `OTS_LOCAL_IPS` | `localips` | `yes` (`no` in compose) |
| `OTS_PORT` | `port` | `7171` |
| `OTS_WORLDNAME` | `worldname` | `YurOTS` |
| `OTS_SOURCEDATA` | `sourcedata` | `XML` (`SQL` in compose) |
| `OTS_SQL_HOST`, `OTS_SQL_PORT`, `OTS_SQL_DB`, `OTS_SQL_USER`, `OTS_SQL_PASS` | `sql_*` | `localhost`, `3306`, `otserv`, `root`, empty |

## Building locally

Needs CMake ≥ 3.25, a C++20 compiler, and the development packages for Lua 5.4, libxml2 and (for the SQL backend) MariaDB Connector/C. On Debian/Ubuntu:

```sh
sudo apt install build-essential cmake pkg-config liblua5.4-dev libxml2-dev libmariadb-dev
cd ots
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
./build/yurots        # run from ots/ so config.lua and data/ are found; refuses to run as root
```

CMake options: `-DYUROTS_MYSQL=OFF` builds without MySQL (XML only). `-DYUROTS_SANITIZE=ON` adds ASan and UBSan.

`ots/tools/smoke_login.py` checks a running server: it queries the status, logs in to account and game, and logs out. With `--create "Name,password,sex,vocation"` it also creates an account through the built-in account maker.

## CI and releases

- Every pull request and push to `main` runs `.github/workflows/ci.yml`: Lua syntax check, image build, then the smoke test against the compose stack in SQL mode (after `--import-xml`, including account creation) and in XML mode. The job fails if the server log contains a Lua error.
- Pushing a tag `vX.Y.Z` runs `.github/workflows/release.yml`: it checks the tag matches the version in `ots/CMakeLists.txt`, pushes the amd64/arm64 image to `ghcr.io/krzlew/yurots` and creates a GitHub release with generated notes. To release, bump `project(YurOTS VERSION ...)`, merge, then `git tag v0.9.6 && git push origin v0.9.6`.

## Database

The schema is in `ots/sql/schema.sql` and is loaded automatically by the compose setup. Tables are `latin1`, because the 7.6 client sends names and texts as Windows-1252. Guilds, houses, the map and spawns stay in XML files under `ots/data/`.

The `ots/perl/` scripts read `data/players/*.xml` and only work in XML mode.

## Layout

| Path | Content |
| --- | --- |
| `ots/` | The server: `config.lua`, `data/`, `perl/` scripts, `CMakeLists.txt`, `Dockerfile` |
| `ots/docs/` | How-to, GM and player commands, item id list, history of the original releases |
| `ots/source/` | C++ source (unpacked from the `source/otserv.rar` in the original release) |
| `ots/sql/` | MySQL schema |
| `ots/tools/` | Smoke test, the wait-for-server helper used by CI, and the item list generator |
| `.github/workflows/` | CI and release pipelines |
| `aac/source/` | Source of the Windows account maker (Borland C++ Builder), not built or maintained here |

Left out of the import: Windows binaries (`YurOTS.exe`, DLLs, `YurAAC.exe`), the client IP changer
tool, and the nested RAR archives (their sources are unpacked instead).

## Credits and license

Credits for the original features are listed in [`ots/docs/history.md`](ots/docs/history.md) (YurOTS by Yurez, built on OTServ and
contributions from many members of the OT community).
The server is licensed under the **GNU General Public License v2**, see [`LICENSE`](LICENSE).
