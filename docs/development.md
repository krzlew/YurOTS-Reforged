# Development

## Repository layout

| Path | Content |
| --- | --- |
| `ots/` | The server: `config.lua`, `CMakeLists.txt`, `Dockerfile` |
| `ots/source/` | C++ source (unpacked from the `source/otserv.rar` of the original release) |
| `ots/data/` | Game data: map, items, scripts, monsters, NPCs, XML accounts and players; `war/` for war mode |
| `ots/sql/` | Database schema |
| `ots/tools/` | Test and helper scripts, the war equipment generator |
| `ots/perl/` | The original Perl scripts (XML mode only) |
| `web/` | The website image: `Dockerfile`, entrypoint, MyAAC patch, PHP guards, install and end-to-end test scripts |
| `tools/` | `backup.sh` and `restore.sh` |
| `docs/` | This documentation and the item list |
| `compose.yml`, `compose.dev.yml` | The stack from the released images; the overlay that builds them from the checkout |
| `.github/workflows/` | CI and release pipelines |

Left out of the import:
- the Windows binaries (`YurOTS.exe`, DLLs, `YurAAC.exe`);
- the client IP changer;
- the nested RAR archives, whose sources are unpacked instead.

The source of YurAAC, the 2006 Windows account maker, was removed in 0.10.0; the website replaces it.

## Build options

| CMake option | Default | Effect |
| --- | --- | --- |
| `YUROTS_MYSQL` | `ON` | The SQL backend. `OFF` builds an XML-only server without MariaDB Connector/C |
| `YUROTS_SANITIZE` | `OFF` | ASan and UBSan, for finding memory errors |
| `YUROTS_WERROR` | `OFF` | Treat compiler warnings as errors. The server builds without warnings on GCC 14; CI builds with this on, so new warnings fail it |

The original feature switches (`YUR_*`, `TLM_*`, `JD_*`, ...) from the Dev-C++ project are compile definitions in `ots/CMakeLists.txt`.

The Docker image takes the same options as build arguments:

```sh
docker build --build-arg YUROTS_SANITIZE=ON --build-arg CMAKE_BUILD_TYPE=Debug -t yurots:asan ots
```

The runtime image then also needs `libasan8` and `libubsan1`.

## Tests and tools

| Script | What it does |
| --- | --- |
| `ots/tools/smoke_login.py` | Logs in to a running server: status, account login (character list), game login, logout. Options: `--account`/`--password`/`--character`, `--say TEXT` (repeatable), `--use-slot N` (use an inventory item), `--expect-look TEXT` (look at the character and check its description), `--create` (the in-game account maker, off by default) |
| `ots/tools/wait_server.py` | Waits until the server answers a status query (a port check is not enough behind Docker) |
| `ots/tools/login_limit_test.py` | Checks the wrong-password limit |
| `ots/tools/connection_test.py` | Checks many connections at once, the idle timeout, the limit per IP, and that the in-game account maker is off |
| `ots/tools/npc_dialogue_test.lua` | Plays NPC conversations without a server (`lua5.4`, server functions stubbed): every trade, trip, spell, promotion, premium purchase, guild action and the Oracle's choice asks first and acts only on `yes`, amounts and rune charges give the right totals, every shop keyword reaches its own item, prices are said in gold |
| `ots/tools/remove_item_test.sh` | Starts the server image with a test NPC and checks what NPC trades take from a player |
| `ots/tools/npc_confirm_test.sh` | Starts the server image with a test NPC that sells through `lib/npc.lua` and checks that a trade waits for `yes`, and that amounts give separate items or one stack |
| `ots/tools/hash_password.py` | Prints the SQL that sets an account's `pbkdf2` password |
| `ots/tools/list_items.py` | Writes `docs/items.tsv` from `items.otb`: `cd ots && tools/list_items.py data > ../docs/items.tsv` |
| `ots/tools/make_war_gear.py` | Builds `ots/tools/war_gear.html`, see [Game modes](game-modes.md#equipment-generator) |
| `ots/tools/patch_client.py` | Makes a copy of the 7.6 client that logs in to a local server, see [below](#a-local-client) |
| `web/install.py` | Runs the MyAAC installer over HTTP |
| `web/e2e_test.py` | End to end, website and game together. It signs up with the proof of work, after checking a sign-up without it is refused. It logs in to the game, founds a guild and checks the game shows it. With `--guild-master` (CI places one next to new characters) it founds a guild through the NPC, invites a second character on the website, joins and kicks in the game, and checks the website after each step. Then it deletes the character and checks the Houses page |

The Python scripts need only the standard library. They default to `127.0.0.1:7171` and `http://localhost:8080`.

## A local client

The original 7.6 client logs in to the servers whose host names are built into `Tibia.exe`. For a server on your machine, make a patched copy instead of using an IP changer:

```sh
python3 -I ots/tools/patch_client.py Tibia.exe Tibia-local.exe            # 127.0.0.1
python3 -I ots/tools/patch_client.py Tibia.exe Tibia-lan.exe --host 192.168.1.20
```

- **What it changes:** each login host name in the copy becomes `--host`, padded to the same length (so the address can be at most as long as the shortest host name, 16 characters). The original is left alone. The port stays 7171.
- **No RSA key:** 7.6 sends the login unencrypted; the key came with 7.7.
- **Your own copy:** the project ships no client files. Put the patched copy next to the original's `Tibia.dat`, `Tibia.spr` and `Tibia.pic`.
- **Windows client:** on macOS or Linux it runs under Wine or CrossOver.

## CI

Every pull request and every push to `main` runs `.github/workflows/ci.yml`:

1. a Lua syntax check of every script, the NPC dialogue test, and a check that `war_gear.html` is up to date;
2. both image builds, the server with `YUROTS_WERROR=ON` (no compiler warnings);
3. against the compose stack:
   - **SQL mode:** `--import-xml` (39 houses), the smoke test, the wrong-password and connection tests, and account 1 refused. Then a restart, which saves and reloads the houses.
   - **Website:** `web/install.py`, `web/e2e_test.py`, and the installer's admin account logging in to the game.
   - **Backup and restore:** back up, delete a character, restore, check it is back.
   - **XML mode:** the smoke test, then the NPC trade tests with a test NPC.
   - **War mode,** in a second compose project: the public account, and two people on one character at once.

The job fails if a server log contains a Lua error.

## MyAAC updates

The website follows MyAAC's `develop` branch, where MyAAC's own Docker support lives, pinned to one commit (`MYAAC_COMMIT` in `web/Dockerfile`).

Every Monday `.github/workflows/myaac-update.yml` compares the pin with the newest `develop` commit. If they differ, it:
1. pushes the branch `myaac-update` with the new commit;
2. opens a pull request, or updates the open one. The PR lists the upstream commits and links the comparison;
3. starts CI on the branch. A push made with the workflow's own token does not start CI by itself.

CI decides whether the update is safe:
- the image build fails if `web/patch_myaac.php` no longer applies;
- the install and the end-to-end test check the rest.

Read the upstream changes before merging. You can also start the workflow by hand: Actions → MyAAC update → Run workflow.

It needs "Allow GitHub Actions to create and approve pull requests" under Settings → Actions → General, so it can open the pull request.

## Releases

Pushing a tag `vX.Y.Z` runs `.github/workflows/release.yml`:
1. it checks that the tag matches the version in `ots/CMakeLists.txt`;
2. it pushes both images for amd64 and arm64 to `ghcr.io/krzlew/yurots` and `ghcr.io/krzlew/yurots-web` (tags `X.Y.Z`, `X.Y`, `latest`);
3. it creates a GitHub release with generated notes, and attaches what a server needs without a checkout: `compose.yml`, `env.example` (`.env.example`, renamed because release files can't start with a dot), `backup.sh` and `restore.sh`.

`compose.yml` pulls the released images (`OTS_VERSION`, default `latest`). `compose.dev.yml` adds the build sections for a checkout, and CI uses both (`COMPOSE_FILE=compose.yml:compose.dev.yml`). CI also runs a server from `compose.yml` alone, in an empty folder, to check a release works without the repository.

To release:
1. bump `project(YurOTS VERSION ...)`;
2. merge;
3. `git tag vX.Y.Z && git push origin vX.Y.Z`.
