# YurOTS Reforged

A modernized fork of the original YurOTS Open Tibia Server from 2006.

YurOTS is Yurez's Open Tibia Server for **Tibia 7.6**, based on the OTServ CVS from 2006-01-14.
This repository starts from the original **YurOTS 0.9.4f** release, imported as-is in the first commit.

## Status

| Goal | State |
| --- | --- |
| Build with CMake on a current Linux toolchain and modern C++ | Done: GCC 14, C++20, Lua 5.4, no Boost |
| Run in Docker with a compose file: MySQL and the server | Done: MariaDB 11.4 + server |
| A website for accounts, characters and highscores | Done: [MyAAC](https://github.com/slawkens/myaac) in compose |
| Keep the 7.6 protocol and the original gameplay | Kept. Bug fixes and the completed spells below change behaviour |

What changed against the 2006 code:

- **Build**: CMake replaces the Dev-C++/MSVC projects. The feature switches (`YUR_*`, `TLM_*`, ...) from the Dev-C++ project are in `ots/CMakeLists.txt`. Windows-only code is removed.
- **Lua 5.0 → 5.4**: the C++ binding is ported. Numbers are passed to scripts as integers, so texts show `100`, not `100.0`. `fishing.lua` uses `//` where 5.4 requires integer arguments. Errors in action, spell and NPC scripts are now logged with file and line. Before, failing action and spell scripts stopped working without any message.
- **Standard library**: threads, locks and timers use `std::thread`/`std::recursive_mutex`/`std::chrono`. Boost (`bind`, `function`, `regex`, `tokenizer`) and `hash_map` are replaced by their `std` counterparts.
- **64-bit fixes**: the 2006 code assumed a 4-byte `long`. Fixed: reading `items.otb`/OTBM headers, client IP checks, IP bans, MD5 passwords, `/info`, and `rand()` overflows (Linux `RAND_MAX` is 2^31-1) in hit, defense and loot chances.
- **Linux fixes**: NPC files are lowercase, because the server looks them up in lowercase and Linux file names are case-sensitive (before, no NPC loaded on Linux). SIGTERM/SIGINT log everyone out, save and exit, so `docker compose stop` and Ctrl+C no longer lose progress since the last autosave.
- **Other fixes**: undefined behaviour and memory errors found with ASan/UBSan, including a stack overwrite in `/info`, a race when handing sockets to connection threads, and unaligned reads.
- **Spells and runes**: the 2006 release declared spells and runes in `spells.xml` without scripts, so casting them did nothing. Added:
  - the runes Intense Healing, Antidote, Paralyze, Chameleon, Desintegrate, Animate Dead and Convince Creature;
  - a working Destroy Field rune (the old script only showed a puff);
  - the 13 spells that make runes from a blank rune.
  New Lua functions for spell scripts (`getCreatureId`, `getTopItemId`, `canCastAt`, `sendMagicEffect`, `curePoison`, `paralyze`, `destroyFields`, `desintegrate`, `animateDead`, `convinceCreature`) back them. Monster attacks that pointed at missing spells (Demon, Witch, Old Widow, Orshabaal, fire devils and others) now work.
- **MySQL backend** (new): `sourcedata = "SQL"` stores accounts, players, items, depots, storage, deaths, spells and VIP lists in MySQL/MariaDB, in the table layout of OTHire/TFS that MyAAC reads. The XML backend still works.
- **Website** (new): MyAAC runs next to the server. Players create accounts and characters there; it shows highscores, the online list and character pages.
- **Passwords**: `passwordtype` stores account passwords as `pbkdf2` (PBKDF2-SHA256 with 600,000 rounds, the default in SQL mode), `sha1`, `md5` or, in XML mode only, `plain` (`md5passwords = "yes"` still works). In SQL mode every account has a random salt, as in MyAAC. MyAAC has no slow hash of its own, so the website image patches `pbkdf2` in (`web/patch_myaac.php`). The game login refuses an IP after 10 wrong passwords for an account, or 100 in total, within 5 minutes (`logintries` in `config.lua`). The built-in account maker now stores the hash too; before, its accounts could not log in with md5 passwords.
- **Connections**: on Linux the server accepted one new connection per second (a wrong argument to `select`); now it accepts them right away. Open connections are limited to 500 in total and 50 per IP (`maxconnections`, `maxconnectionsperip`), and a client that sends nothing is dropped after 10 seconds. Behind Docker on Mac or Windows all players share one IP, so keep `maxconnectionsperip` above `maxplayers` there.
- **Config**: `config.lua` is read from the working directory, falling back to `~/.otserv/config.lua`. Selected settings can be overridden by environment variables (see below). The new `localips` option is needed behind NAT/Docker.

## Running with Docker

```sh
cp .env.example .env          # set OTS_IP and the passwords
docker compose up -d --build
docker compose run --rm ots --import-xml   # once: copy data/ accounts, players and houses into the database
```

Then set up the website once (see [Website](#website)).

- `OTS_IP` is the address the server hands out in the character list. Use your LAN or public IP so the client can reach it (`127.0.0.1` only works for a client on the same machine). Keep the host port at 7171, because the character list advertises port 7171.
- `--import-xml` copies `ots/data/accounts`, `players`, `vip`, `guilds.xml` and the house owners, access lists and items (`houses/`, `houseitems.xml`) into the database: the sample account `111111` / `tibia` and the character templates (`Rook Sample`, `Sorcerer Sample`, `Druid Sample`, `Paladin Sample`, `Knight Sample`) that new characters are copied from, on the website and in the built-in account maker. Plain passwords from the XML files are hashed on the way in. Run it once on an empty database. It updates players that already exist.
- The image holds the game data (map, items, scripts, monsters, NPCs), so `docker compose up -d --build` applies changes to them. What the server writes lives in the volume `ots-state` (`/srv/ots/state`): `queue.xml`, `report.log`, and in XML mode also `players`, `accounts`, `vip`, `houses`, `houseitems.xml` and `guilds.xml`. These start as copies of the files in `ots/data/` on the first run. The database lives in the volume `db-data`.
- `docker compose stop` logs online players out and saves before the server exits.
- Set `OTS_SOURCEDATA=XML` to use the XML files instead of MySQL. The MariaDB service still starts, but the server doesn't use it. The sample XML accounts have plain passwords, so also set `OTS_PASSWORD_TYPE=plain`.

### Website

The `web` service is [MyAAC](https://github.com/slawkens/myaac) (develop branch, pinned in `web/Dockerfile`) on `http://localhost:8080` (`OTS_WEB_PORT`). Players create accounts and characters there; a new character is a copy of the sample character of its vocation and starts in the temple of its town (table `towns`).

Set it up once:

1. Put your IP in `MYAAC_INSTALL_IPS` in `.env` (or `*` on a private machine) and run `docker compose up -d web`.
2. Open `http://localhost:8080/install` and follow the steps. Keep the server path `/srv/yurots`. The last step creates your admin account (a game account too) and a character.
   Without a browser: `web/install.py --account 1234567 --password ... --email ...`.
3. Empty `MYAAC_INSTALL_IPS` again. The installer also closes itself when it finishes, and stays closed for new containers (the state is in the `web-config` volume).

After the install the container points MyAAC's server status at `ots:7171` and removes the Monk sample character that MyAAC adds for modern clients. The website and the server must use the same `OTS_PASSWORD_TYPE`. A character deleted on the website (`players.deleted = 1`) can no longer log in to the game.

Accounts and characters are made on the website only: the in-game account maker (the client's "create account") is off (`accmaker = "none"` in `ots/config.lua`; when turned on, it allows 5 new accounts per IP per hour, `accmakerlimit` and `accmakertime`).

Against sign-up spam, the website asks for a proof of work before it creates an account (`web/pow-guard.php`). The sign-up form gets a challenge, signed with a key kept in the `web-config` volume and bound to the visitor's IP, and the browser searches for a nonce whose SHA-256 starts with `OTS_WEB_POW_BITS` zero bits (default 20: about a second or two). A sign-up without it is refused. It needs no third-party service, and it comes on top of MyAAC's limit of one account per IP every few minutes. Raise `OTS_WEB_POW_BITS` by 1 to double the work.

### Prebuilt images

Released versions are published to the GitHub Container Registry as `ghcr.io/krzlew/yurots` and `ghcr.io/krzlew/yurots-web` (tags `X.Y.Z`, `X.Y`, `latest`; amd64 and arm64). To run them without building, keep the repository checkout (compose loads `ots/sql/schema.sql` from it) and set the images:

```sh
OTS_IMAGE=ghcr.io/krzlew/yurots:0.10.2 OTS_WEB_IMAGE=ghcr.io/krzlew/yurots-web:0.10.2 docker compose up -d --no-build
```

Connect with a Tibia 7.6 client through an IP changer pointed at `OTS_IP`, or with [YurOTS Client](https://github.com/krzlew/YurOTS-Client) (OTClient preset for this server).

### Environment variables

| Variable | config.lua key | Default |
| --- | --- | --- |
| `OTS_IP` | `ip` | `auto` |
| `OTS_LOCAL_IPS` | `localips` | `yes` (`no` in compose) |
| `OTS_PORT` | `port` | `7171` |
| `OTS_WORLDNAME` | `worldname` | `YurOTS` |
| `OTS_GAMEMODE` | `gamemode` | `normal` (see [Game modes](#game-modes)) |
| `OTS_WORLDTYPE` | `worldtype` | `pvp` (`no-pvp`, `pvp-enforced`) |
| `OTS_SOURCEDATA` | `sourcedata` | `XML` (`SQL` in compose) |
| `OTS_PASSWORD_TYPE` | `passwordtype` | `pbkdf2` in SQL mode, `plain` in XML mode (`pbkdf2` in compose) |
| `OTS_SQL_HOST`, `OTS_SQL_PORT`, `OTS_SQL_DB`, `OTS_SQL_USER`, `OTS_SQL_PASS` | `sql_*` | `localhost`, `3306`, `otserv`, `root`, empty |

### Game modes

- **normal**: players make accounts and characters on the website, level up, buy houses, form guilds and hunt together. Everything is saved. `OTS_WORLDTYPE` makes the world `pvp`, `no-pvp` or `pvp-enforced`.
- **war**: the public account 1 (password 1) holds four characters, one per vocation (`ots/data/war/`): level 100, promoted, with full gear, runes, fluids and tools.
  - Several people can play the same character at once (`allowclones`), and spells need no learning.
  - Nothing is saved: after dying or logging out, a character comes back as it was. Kills are not recorded.
  - Everyone starts in the same temple, and houses are closed.
  - The website only informs. It shows news (including how to log in), downloads, server info and the online list. It has no account or character pages, and no houses, guilds, highscores, kills or forum. A PHP guard (`web/war-guard.php`, installed by the web container in war mode) sends those addresses to the front page and refuses any website login as account 1, so nobody can change the public account's password.

  A war server needs its own database. Set `OTS_GAMEMODE=war` in `.env` before the first `docker compose run --rm ots --import-xml`, which then imports `ots/data/war/`.

  To change the war characters, open `ots/tools/war_gear.html` in a browser. It is a single offline page with the 7.6 items: their slot, attack, defence and armor, and their magic level and charges.
  - For each character, pick an item for every slot and fill the backpacks (runes with charges, mana and life fluids, tools, more backpacks). You can also set level, magic level, skills, outfit and temple. Health, mana, capacity and experience follow from the level.
  - The page warns about runes above the character's magic level, wands or rods for the wrong vocation, two-handed weapons with a shield, and full containers. It keeps your edits in the browser.
  - Download the four files into `ots/data/war/players/`, rebuild the image and run `--import-xml` again.
  - After changing those files or the item data, run `python3 tools/make_war_gear.py` in `ots/` to rebuild the page. CI checks it is up to date.

## Building locally

Needs CMake ≥ 3.25, a C++20 compiler, and the development packages for Lua 5.4, libxml2, OpenSSL 3 and (for the SQL backend) MariaDB Connector/C. On Debian/Ubuntu:

```sh
sudo apt install build-essential cmake pkg-config liblua5.4-dev libxml2-dev libmariadb-dev libssl-dev
cd ots
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
./build/yurots        # run from ots/ so config.lua and data/ are found; refuses to run as root
```

CMake options: `-DYUROTS_MYSQL=OFF` builds without MySQL (XML only). `-DYUROTS_SANITIZE=ON` adds ASan and UBSan.

`ots/tools/smoke_login.py` checks a running server: it queries the status, logs in to account and game, and logs out. With `--create "Name,password,sex,vocation"` it creates an account through the built-in account maker (when `accmaker` is on); `--expect-look TEXT` looks at the character and checks its description.

## CI and releases

- Every pull request and push to `main` runs `.github/workflows/ci.yml`: Lua syntax check, both image builds, then against the compose stack:
  - the smoke test in SQL mode (after `--import-xml`; the built-in account maker must refuse);
  - the website: `web/install.py` installs MyAAC, `web/e2e_test.py` creates an account and a character on the website (solving the proof of work, after checking a sign-up without it is refused) and logs in to the game with them, and the installer's admin account logs in too;
  - the smoke test in XML mode;
  - war mode in a second compose project: the public account, two people on one character at once.
  The job fails if the server log contains a Lua error.
- Pushing a tag `vX.Y.Z` runs `.github/workflows/release.yml`: it checks the tag matches the version in `ots/CMakeLists.txt`, pushes both amd64/arm64 images and creates a GitHub release with generated notes. To release, bump `project(YurOTS VERSION ...)`, merge, then `git tag vX.Y.Z && git push origin vX.Y.Z`.

## Backups

`tools/backup.sh` backs up a running stack into `backups/<date>/`, as three files:
- `db.sql.gz`: a `mariadb-dump` of the game database. It is taken in one transaction, so it is consistent while players are online.
- `ots-state.tar.gz` and `web-config.tar.gz`: the two volumes. The second holds the installer lock and the sign-up key.

It keeps the newest 14 backups (`KEEP=...`). Run it in the repository, next to `.env`. For a daily backup, add this line to the host's crontab:

```sh
0 4 * * * cd /path/to/YurOTS-Reforged && tools/backup.sh >> backups/backup.log 2>&1
```

`tools/restore.sh backups/<date>` puts one back:
1. It stops the server and the website.
2. It replaces the database and the two volumes.
3. It starts the server and the website again.

It asks first, unless you add `--yes`. For another compose project, set `COMPOSE`, for example `COMPOSE="docker compose -p yurots-war" tools/backup.sh`. Copy `backups/` off the machine too: a backup on the same disk does not survive the disk. CI tests a backup, a deleted character and its restore.

## Database

The schema is in `ots/sql/schema.sql` and is loaded automatically by the compose setup. It uses the OTHire/TFS names MyAAC expects (`players.posx`, `player_skills.skillid`, `player_items.pid/sid/itemtype`, `player_depotitems`, TFS 1.x `player_deaths`). Columns only the website uses, and the YurOTS-only ones, are marked in the file. Tables are `latin1`, because the 7.6 client sends names and texts as Windows-1252. The map and spawns stay in XML files under `ots/data/`.

Guilds are managed on the website: founding, invitations, ranks, nicks and leaving all happen there, and the Guild Master NPC only points players to the website. The server reads a character's guild, rank and nick from the database when the character logs in and at every server save (`autosave` minutes), so changes reach online players within that time. MyAAC requires a premium account and level 1 to found a guild by default; change `Guild Need Premium` and `Guild Need Level` in the admin panel's settings. In XML mode the Guild Master manages guilds in `guilds.xml` as before.

Premium belongs to the account: all its characters are premium until `accounts.premium_ends_at` (in XML mode the account file's `premiumEnds`). The website shows and sets the same date (Admin Panel → Accounts, or Mass Account Actions), the character list shows the days left, `/premmy DAYS NAME` adds days to an online player's account and `!premmy` shows the end date. A change on the website reaches online players at the next server save. MyAAC's shop (points, offers) is not available: it needs a separate plugin and item delivery in the server.

Houses are defined in `ots/data/houses.xml`: each `<house>` has a unique `houseid`, a `townid` (from the `towns` table), the entrance (`entryx`, `entryy`, `entryz`) and its tiles. In SQL mode the server keeps the owner, the access lists and the items left in houses in `houses`, `house_lists` and `house_items`, and writes each house's name, town, size (number of tiles) and price for the website's Houses page. A house's owner must be an existing character.

Players buy a free house in the game: standing in front of its door and facing it, `!buyhouse` takes size × `housepricepertile` gold (config.lua, default 1000). Only premium accounts with a character of at least `houselevel` (default 20) can buy, and an account can own one house. `!leavehouse`, said inside your house, gives it up (no refund; items stay). There is no rent and no auction; a GM can still set an owner with `/owner NAME` inside the house.

0.11.0 adds the house tables, moves guilds to the database and makes premium an account end date. An older database gets the house tables on the server's first start, which also copies the house owners, lists and items and the guilds from the XML files in `ots-state` (guilds only while no guild was ever created in the database). It also gives each account the most premium time any of its characters had left (`players.premticks`) and drops `accounts.premdays`, `accounts.lastday` and `players.premticks`.

0.10.1 hashes passwords with `pbkdf2` by default. To keep a 0.10.0 database, set `OTS_PASSWORD_TYPE=sha1` (its `.env.example` already did); the passwords can't be converted.

0.10.0 changed the schema. A 0.9.5 database can't be upgraded in place: start with an empty database and run `--import-xml` (`docker compose down -v` deletes the old one).

The `ots/perl/` scripts read `data/players/*.xml` and only work in XML mode.

## Layout

| Path | Content |
| --- | --- |
| `ots/` | The server: `config.lua`, `data/`, `perl/` scripts, `CMakeLists.txt`, `Dockerfile` |
| `ots/docs/` | How-to, GM and player commands, item id list, history of the original releases |
| `ots/source/` | C++ source (unpacked from the `source/otserv.rar` in the original release) |
| `ots/sql/` | MySQL schema |
| `ots/tools/` | Smoke test, the wait-for-server helper used by CI, the item list generator and the war equipment generator (`war_gear.html`, built by `make_war_gear.py` from `war_gear.template.html`) |
| `tools/` | `backup.sh` and `restore.sh` for the compose stack |
| `web/` | The website image (MyAAC) and its install and end-to-end test scripts |
| `.github/workflows/` | CI and release pipelines |

Left out of the import: Windows binaries (`YurOTS.exe`, DLLs, `YurAAC.exe`), the client IP changer
tool, and the nested RAR archives (their sources are unpacked instead). The source of YurAAC, the
2006 Windows account maker, was removed in 0.10.0; the website replaces it.

## Credits and license

Credits for the original features are listed in [`ots/docs/history.md`](ots/docs/history.md) (YurOTS by Yurez, built on OTServ and
contributions from many members of the OT community).
The server is licensed under the **GNU General Public License v2**, see [`LICENSE`](LICENSE).
The website image contains MyAAC, licensed under the GNU General Public License v3.
