# Installation

## With Docker

You need Docker with the compose plugin. The stack has three services:

| Service | What it is | Port | Data |
| --- | --- | --- | --- |
| `db` | MariaDB 11.4 | none (internal) | volume `db-data` |
| `ots` | the game server | 7171 | volume `ots-state` |
| `web` | the website (MyAAC) | `OTS_WEB_PORT`, default 8080 | volume `web-config` |

### First run

```sh
cp .env.example .env                        # set OTS_IP and the two passwords
docker compose up -d --build                # builds both images and starts everything
docker compose run --rm ots --import-xml    # once: fill the database from ots/data/
```

1. **`.env`**: set at least these three values. [Configuration](configuration.md#environment-variables) lists every variable.
   - `OTS_IP`: the address the server hands to clients in the character list. Use your LAN or public IP. `127.0.0.1` only works for a client on the same machine.
   - `OTS_SQL_PASS`: the database user's password.
   - `OTS_SQL_ROOT_PASS`: the database root password.
2. **`docker compose up -d --build`**:
   - creates the database from `ots/sql/schema.sql`. This runs only when the `db-data` volume is new.
   - starts the server and the website.
3. **`--import-xml`** copies these into the database:
   - the sample account `111111` (password `tibia`, characters "GM Yurez" and "Yurez");
   - the character templates that new characters are copied from (`Rook Sample`, `Sorcerer Sample`, ...);
   - the house owners and the guilds from `ots/data/`.

   Run it once, on an empty database. Running it again overwrites what it imports: the accounts and players of the same number or name, the houses, and guilds of the same name. Other accounts and characters stay.
4. **Set up the website** once, as described in [Website](website.md#setting-it-up).

Change the password of `111111` before the server goes public (see [Operations](operations.md#before-going-public)).

### Connecting

- **The original Tibia 7.6 client**: use an IP changer pointed at `OTS_IP`. Keep the host port at 7171, because the character list advertises port 7171.
- **[YurOTS Client](https://github.com/krzlew/YurOTS-Client)**: an OTClient preset for this server.

### Where things are

The image holds the game data: map, items, scripts, monsters and NPCs. `docker compose up -d --build` applies changes to them.

What the server writes is kept in volumes, so it survives rebuilds:
- **`ots-state`** (`/srv/ots/state`) holds `queue.xml` and `report.log` (bug reports from `!report`). In XML mode it also holds `players/`, `accounts/`, `vip/`, `houses/`, `houseitems.xml` and `guilds.xml`. On the first start these are copied from `ots/data/`.
- **`db-data`** holds the database.
- **`web-config`** holds the website's install state and its sign-up key.

`docker compose stop` (and Ctrl+C) logs every player out and saves before the server exits.

### Prebuilt images

Released versions are on the GitHub Container Registry for amd64 and arm64:
- `ghcr.io/krzlew/yurots` and `ghcr.io/krzlew/yurots-web`;
- tags `X.Y.Z`, `X.Y` and `latest`.

To use them instead of building, keep a checkout of the same version (compose loads `ots/sql/schema.sql` from it) and set the images:

```sh
OTS_IMAGE=ghcr.io/krzlew/yurots:0.11.0 OTS_WEB_IMAGE=ghcr.io/krzlew/yurots-web:0.11.0 docker compose up -d --no-build
```

You can put `OTS_IMAGE` and `OTS_WEB_IMAGE` in `.env` too.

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
