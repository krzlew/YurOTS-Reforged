# Configuration

The server reads `ots/config.lua`, a Lua file. The settings that differ between installations can be set from the environment, and compose passes them from `.env`. Changes to `config.lua` need a rebuild of the image from a checkout (with `compose.dev.yml`, `docker compose up -d --build`), because the file is part of it.

## Environment variables

### Server and database

| Variable | Used by | Default | Meaning |
| --- | --- | --- | --- |
| `OTS_IP` | ots | `auto` (compose: required) | Address handed to clients in the character list |
| `OTS_LOCAL_IPS` | ots | `yes` (compose: `no`) | Give clients from the server's local networks the local address. Use `no` behind NAT or Docker, where forwarded clients look local |
| `OTS_PORT` | ots | `7171` | Port the server listens on. Under compose, change the published port instead; the character list must advertise the port clients reach |
| `OTS_WORLDNAME` | ots, web | `YurOTS` | World name in the character list and on the website |
| `OTS_GAMEMODE` | ots, web | `normal` | `normal` or `war`, see [Game modes](game-modes.md) |
| `OTS_WORLDTYPE` | ots | `pvp` | `pvp`, `no-pvp` or `pvp-enforced` |
| `OTS_WARBOTS` | ots | `0` | War mode: how many bots always play, see [Bots](game-modes.md#bots) |
| `OTS_WARBOTS_MIN` | ots | `0` | War mode: fill the server with bots up to this many players, see [Bots](game-modes.md#bots) |
| `OTS_SOURCEDATA` | ots | `XML` (compose: `SQL`) | Where accounts and players are stored: `SQL` or `XML` |
| `OTS_PASSWORD_TYPE` | ots, web | `pbkdf2` in SQL mode, `plain` in XML mode | How passwords are stored: `pbkdf2`, `sha1`, `md5`, or `plain` (XML only). Server and website must agree |
| `OTS_SQL_HOST`, `OTS_SQL_PORT` | ots, web | `localhost`, `3306` (compose: `db`, `3306`) | Database server |
| `OTS_SQL_DB` | ots, web, db | `otserv` (compose: `yurots`) | Database name |
| `OTS_SQL_USER` | ots, web, db | `root` (compose: `yurots`) | Database user |
| `OTS_SQL_PASS` | ots, web, db | empty (compose: required) | Database user's password |
| `OTS_SQL_ROOT_PASS` | db | compose: required | MariaDB root password, used by the backup scripts |

### Website and compose

| Variable | Used by | Default | Meaning |
| --- | --- | --- | --- |
| `OTS_WEB_PORT` | compose | `8080` | Host port of the website |
| `MYAAC_INSTALL_IPS` | web | empty | IPs allowed to run the website installer (space separated, `*` for any). Empty after the install |
| `OTS_WEB_POW_BITS` | web | `20` | Proof of work for a new website account, see [Website](website.md#sign-up-protection) |
| `OTS_STATUS_HOST`, `OTS_STATUS_PORT` | web | `ots`, `7171` | Where the website asks the game server for its status |
| `OTS_VERSION` | compose | `latest` | The release to run: the tag of `ghcr.io/krzlew/yurots` and `yurots-web`, e.g. `0.11.1` |
| `COMPOSE_FILE` | compose | `compose.yml` | `compose.yml:compose.dev.yml` builds the images from a checkout instead of pulling them, see [Installation](install.md#first-run) |
| `OTS_IMAGE`, `OTS_WEB_IMAGE` | compose.dev.yml | `yurots:dev`, `yurots-web:dev` | Names of the images built from a checkout |

## config.lua

Times are in milliseconds unless the setting says minutes or seconds. Settings with a list of five values follow the order {no vocation, sorcerer, druid, paladin, knight}, unless noted.

### Server

| Setting | Default | Meaning |
| --- | --- | --- |
| `datadir` | `data/` | Folder with the game data |
| `map`, `mapkind` | `data/world/test.otbm`, `OTBM` | The map file and its format: `OTBM` or `XML` |
| `sourcedata` | `OTS_SOURCEDATA` | `SQL` or `XML` |
| `port`, `ip`, `localips` | from the environment | See above |
| `servername`, `ownername`, `owneremail`, `url`, `location` | | Shown in the server status (server lists, the website) |
| `worldname` | `OTS_WORLDNAME` | World name in the character list |
| `loginmsg` | `Welcome to YurOTS` | Message after logging in to the game |
| `motd`, `motdnum` | | Message box before the character list; raise `motdnum` to show a changed message again |
| `maxplayers` | `28` | Players online at once; more wait in the login queue |
| `autosave` | `10` | Minutes between server saves (0 = off). Also how often online players pick up website changes to guilds and premium |
| `gamemode`, `worldtype` | from the environment | See [Game modes](game-modes.md) |

### Accounts and security

| Setting | Default | Meaning |
| --- | --- | --- |
| `passwordtype` | `OTS_PASSWORD_TYPE` | `pbkdf2` (PBKDF2-SHA256, 600,000 rounds), `sha1`, `md5`, `plain`. The old `md5passwords = "yes"` still means `md5`. Changing it makes existing passwords unusable |
| `logintries`, `logintriesperip`, `logintriestime` | `10`, `100`, `300` | Wrong passwords allowed per IP and account, and per IP in total, within `logintriestime` seconds (0 = no limit) |
| `maxconnections`, `maxconnectionsperip` | `500`, `50` | Open connections in total and per IP (0 = no limit). Behind Docker on Mac or Windows all players share one IP: keep the second above `maxplayers` |
| `accmaker` | `none` | The client's "create account": `none` (accounts come from the website), `main` (copies a vocation template) or `rook` (copies `Rook Sample`) |
| `accmakerlimit`, `accmakertime` | `5`, `3600` | Accounts one IP can make with it within `accmakertime` seconds |

### Game rules

| Setting | Default | Meaning |
| --- | --- | --- |
| `allowclones` | `1` in war mode, else `0` | Several logins on one character |
| `learnspells` | `no` in war mode, else `yes` | Players must learn a spell before casting it |
| `freepremmy` | `yes` in war mode, else `no` | Everybody is premium |
| `queuepremmy` | `yes` | Premium players wait in the login queue like others |
| `capsystem` | `no` | Item weight limits what a player carries |
| `exhausted`, `exhaustedheal`, `exhaustedadd` | `2000`, `1000`, `300` | Exhaustion after a spell, after a healing spell, and the extra time when casting while exhausted |
| `pzlocked` | `10000` | Time out of fight before a player may enter a protection zone |
| `diepercent` | `7, 7, 7, 7, 100` | % of {experience, mana, skills, equipment, backpack} lost on death |
| `maxsummons`, `summonsallvoc` | `2`, `no` | Summons per player; whether all vocations may summon |
| `spearlosechance` | `50` | Chance of losing a thrown spear, out of 100,000 |
| `kicktime` | `15` | Minutes before an idle player is kicked |
| `maxdepotitems` | `1000` | Items a player can keep in a depot |
| `maxhousetileitems` | `10` | Items on one house tile, containers included |
| `housepricepertile`, `houselevel` | `1000`, `20` | `!buyhouse`: gold per house tile, and the level needed |
| `maxdeathentries` | `10` | Deaths kept per player |
| `rodmana`, `wandmana` | `2, 3, 5, 8, 13` | Mana per shot, in the order {snakebite, moonlight, volcanic, quagmire, tempest} rod and wand of {vortex, dragonbreath, plague, cosmic energy, inferno} |
| `rodrange`, `wandrange` | `4, 3, 2, 1, 3` | Shooting range, same order |
| `burstarrowdmg` | `1.0, 5.0, 0.24, 0.55` | Burst arrow damage: from (a·level + b·magic level)·min to (a·level + b·magic level)·max |
| `vocations`, `promoted_vocations` | `a sorcerer` ... | Vocation names in descriptions (sorcerer, druid, paladin, knight) |

### Rates and gains

| Setting | Default | Meaning |
| --- | --- | --- |
| `expmul`, `expmulpvp` | `10`, `2` | Experience from monsters, and from players in pvp-enforced |
| `weaponmul`, `distmul`, `shieldmul`, `manamul` | see the file | Skill and magic level speed per vocation (1 = real Tibia) |
| `capgain`, `managain`, `hpgain` | `10/10/10/20/25`, `5/30/30/15/5`, `5/5/5/10/15` | Capacity, mana and health per level |
| `healthtickmul`, `manatickmul` | `5`, `5` | Regeneration speed after eating (1 = real Tibia) |

### Skulls

| Setting | Default | Meaning |
| --- | --- | --- |
| `redunjust`, `banunjust` | `3`, `6` | Unjustified kills for a red skull, and for a ban |
| `hittime`, `whitetime`, `redtime` | `1`, `15`, `360` | Minutes of white skull after attacking, after killing, and of red skull |
| `fragtime` | `720` | Minutes until one unjustified kill is forgotten |

### GM access levels

A character's access level is `players.access` (SQL) or the `access` attribute (XML). 3 is a full GM. The commands each level may use are in `data/commands.xml`, see [Commands](commands.md).

| Setting | Default | Lets a character... |
| --- | --- | --- |
| `accesshouse` | `3` | walk into any house and open its doors |
| `accessenter` | `2` | log in without queueing, and while the server is closed |
| `accessprotect` | `2` | ignore damage, exhaustion and capacity, and be ignored by monsters |
| `accesstalk` | `1` | broadcast and talk in colour (`#c text`) |
| `accessremote` | `3` | move items from and to far away |
| `accesslook` | `2` | see an item's id and position when looking at it |
