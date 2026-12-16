# YurOTS Reforged

A modernized fork of YurOTS, Yurez's Open Tibia Server for **Tibia 7.6** from 2006, based on the OTServ CVS from 2006-01-14. This repository starts from the original **YurOTS 0.9.4f**, imported as-is in the first commit.

## Status

| Goal | State |
| --- | --- |
| Build with CMake on a current Linux toolchain and modern C++ | Done: GCC 14, C++20, Lua 5.4, no Boost, no compiler warnings |
| Run in Docker: database, server and website | Done: MariaDB 11.4, the server, [MyAAC](https://github.com/slawkens/myaac); a release needs only `compose.yml` and `.env` |
| Keep the 7.6 protocol and the original gameplay | Kept, and tested with the original Tibia 7.6 client. Bug fixes and the completed spells change some behaviour |

What the server does today:
- **Accounts and characters** are made on the website and stored in MariaDB. Passwords are `pbkdf2` with a salt per account.
- **Houses** are bought in the game with `!buyhouse`.
- **Guilds** are managed on the website and by the Guild Master in the game.
- **NPCs** ask before every trade, trip or other paid or lasting action, and act on `yes`. They take amounts ("5 ham", "100 uh").
- **Premium** belongs to the account. Orlan sells it by the day.
- **Two game modes:**
  - **normal:** levelling, houses and guilds;
  - **war:** a public account with level 100 characters, where nothing is saved. Bots can fill the server.
- **Protection:** wrong-password and connection limits, and a proof of work on website sign-ups.
- **Backups:** scripts for backup and restore.
- **Upkeep:** a weekly pull request moves the website to the newest MyAAC commit, and CI tests it.

See [Changes](docs/changes.md) for everything that differs from the 2006 code.

## Quick start

Download `compose.yml` and `env.example` from the [latest release](https://github.com/krzlew/YurOTS-Reforged/releases/latest) into an empty folder, then:

```sh
mv env.example .env                         # set OTS_IP and the two passwords
docker compose up -d                        # pulls the released images
docker compose run --rm ots --import-xml    # once: fill the database
```

To build from this repository instead, copy `.env.example` to `.env` and uncomment `COMPOSE_FILE=compose.yml:compose.dev.yml` there.

Then install the website once:
1. Put your IP in `MYAAC_INSTALL_IPS` in `.env`.
2. Run `docker compose up -d web`.
3. Open `http://localhost:8080/install`.
4. Empty `MYAAC_INSTALL_IPS` again.

Players connect with the original Tibia 7.6 client through an IP changer pointed at `OTS_IP`, or with [YurOTS Client](https://github.com/krzlew/YurOTS-Client) using the original 7.60 `Tibia.dat` and `Tibia.spr`. For a server on your own machine, `ots/tools/patch_client.py` makes a copy of the client that logs in to it (see [Development](docs/development.md#a-local-client)). The sample account is `111111` / `tibia`; change its password before going public.

## Documentation

| Page | Content |
| --- | --- |
| [Installation](docs/install.md) | Docker from the released images or a checkout, XML mode, building locally |
| [Configuration](docs/configuration.md) | Environment variables and every `config.lua` setting |
| [Website](docs/website.md) | MyAAC setup, accounts, sign-up protection, war mode |
| [Game modes](docs/game-modes.md) | Normal and war, the war equipment generator |
| [Houses, guilds and premium](docs/gameplay.md) | How they work in the game and on the website |
| [Commands](docs/commands.md) | GM and player commands |
| [Customizing](docs/customizing.md) | Templates, map, houses, quests, level doors |
| [Database](docs/database.md) | SQL and XML, the schema, `--import-xml`, upgrades |
| [Operations](docs/operations.md) | Backups, logs, upgrading, before going public |
| [Development](docs/development.md) | Layout, build options, tests, CI, releases |

## Credits and license

The original features and their credits are listed in [History](docs/history.md): YurOTS by Yurez, built on OTServ and contributions from many members of the OT community.

The server is licensed under the **GNU General Public License v2**, see [`LICENSE`](LICENSE). The website image contains MyAAC, licensed under the GNU General Public License v3.
