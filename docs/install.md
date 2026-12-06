# Installation

## With Docker

You need Docker with the compose plugin. The stack has three services:

| Service | What it is | Port | Data |
| --- | --- | --- | --- |
| `db` | MariaDB 11.4 | none (internal) | volume `db-data` |
| `ots` | the game server | 7171 | volume `ots-state` |
| `web` | the website (MyAAC) | `OTS_WEB_PORT`, default 8080 | volume `web-config` |

### First run

You need two files: `compose.yml` and `.env`. They come either from the release page or from a checkout.

- **From a release:** download `compose.yml` and `env.example` from the [release page](https://github.com/krzlew/YurOTS-Reforged/releases) into an empty folder. Rename `env.example` to `.env`. The images are pulled from the GitHub Container Registry for amd64 and arm64 (`ghcr.io/krzlew/yurots` and `ghcr.io/krzlew/yurots-web`). `OTS_VERSION` in `.env` picks the release, for example `0.11.0`; `latest` is the newest.
- **From a checkout,** to build the images yourself: `cp .env.example .env`, and uncomment `COMPOSE_FILE=compose.yml:compose.dev.yml` there. `compose.dev.yml` adds the build sections, so `docker compose up -d --build` builds both images from the checkout.

Then:

```sh
docker compose up -d                        # pulls (or builds) the images and starts everything
docker compose run --rm ots --import-xml    # once: fill the database
```

1. **`.env`**: set at least these three values. [Configuration](configuration.md#environment-variables) lists every variable.
   - `OTS_IP`: the address the server hands to clients in the character list. Use your LAN or public IP. `127.0.0.1` only works for a client on the same machine.
   - `OTS_SQL_PASS`: the database user's password.
   - `OTS_SQL_ROOT_PASS`: the database root password.
2. **`docker compose up -d`** starts the database, the server and the website. On its first start, the server creates the tables in the empty database from the schema in its image (`ots/sql/schema.sql`).
3. **`--import-xml`** copies these into the database:
   - the sample account `111111` (password `tibia`, characters "GM Yurez" and "Yurez");
   - the character templates that new characters are copied from (`Rook Sample`, `Sorcerer Sample`, ...);
   - the house owners and the guilds from the game data.

   Run it once, on an empty database. Running it again overwrites what it imports: the accounts and players of the same number or name, the houses, and guilds of the same name. Other accounts and characters stay.
4. **Set up the website** once, as described in [Website](website.md#setting-it-up).

Change the password of `111111` before the server goes public (see [Operations](operations.md#before-going-public)).

### Connecting

- **The original Tibia 7.6 client**: use an IP changer pointed at `OTS_IP`. Keep the host port at 7171, because the character list advertises port 7171.
- **[YurOTS Client](https://github.com/krzlew/YurOTS-Client)**: an OTClient preset for this server. It needs the original 7.60 `Tibia.dat` and `Tibia.spr`: community-extended files mark runes as stackable, and the client then misreads every packet with a rune in it.
- **A server on your own machine:** `ots/tools/patch_client.py` makes a copy of the 7.6 client that logs in to it, see [Development](development.md#a-local-client).

### Where things are

The server image holds the game data: map, items, scripts, monsters and NPCs. To change it, work in a checkout with `compose.dev.yml` and rebuild (`docker compose up -d --build`).

What the server writes is kept in volumes, so it survives new images:
- **`ots-state`** (`/srv/ots/state`) holds `queue.xml` and `report.log` (bug reports from `!report`). In XML mode it also holds `players/`, `accounts/`, `vip/`, `houses/`, `houseitems.xml` and `guilds.xml`. On the first start these are copied from the image.
- **`db-data`** holds the database.
- **`web-config`** holds the website's install state and its sign-up key.

`docker compose stop` (and Ctrl+C) logs every player out and saves before the server exits.

### XML mode

Set `OTS_SOURCEDATA=XML` to keep accounts and players in XML files instead of the database. The sample XML accounts have plain passwords, so also set `OTS_PASSWORD_TYPE=plain`.

MariaDB still starts, but the server doesn't use it, and the website does not work with XML mode. Use it for a quick local game or for the old `ots/perl/` scripts. See [Database](database.md#sql-and-xml) for the differences.

## Building locally

You need CMake 3.25 or newer, a C++20 compiler, and the development packages for:
- Lua 5.4;
- libxml2;
- OpenSSL 3;
- MariaDB Connector/C, for the SQL backend.

On Debian or Ubuntu:

```sh
sudo apt install build-essential cmake pkg-config liblua5.4-dev libxml2-dev libmariadb-dev libssl-dev
cd ots
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
./build/yurots
```

- **Working directory**: run the server from `ots/`. It reads `config.lua` from the working directory, then from `~/.otserv/config.lua`, and finds `data/` from there.
- **Root**: the server refuses to run as root.
- **Build options**: see [Development](development.md#build-options), for example a build without MySQL or with sanitizers.

Without Docker, the server's defaults apply: XML mode, `localhost` for MySQL, and so on. Set the environment variables or edit `config.lua`; [Configuration](configuration.md) lists both.

For SQL mode:
1. Create a database and load `ots/sql/schema.sql` into it.
2. Point `OTS_SQL_*` at it.
3. Run `./build/yurots --import-xml` once.
