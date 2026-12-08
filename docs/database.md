# Database

## SQL and XML

`sourcedata` (`OTS_SOURCEDATA`) chooses where accounts and players are stored.

| | SQL (compose default) | XML (server default) |
| --- | --- | --- |
| Accounts, players, items, depots, VIP lists | MySQL / MariaDB tables | `data/accounts/`, `data/players/`, `data/vip/` |
| House owners, lists, items | `houses`, `house_lists`, `house_items` | `data/houses/`, `data/houseitems.xml` |
| Guilds | website tables, managed on the website and by the Guild Master | `data/guilds.xml`, managed by the Guild Master |
| Premium | `accounts.premium_ends_at` | `premiumEnds` in the account file |
| Website | works | does not work (MyAAC reads the database) |
| Passwords | `pbkdf2` with a random salt per account | `plain` in the sample files; `pbkdf2`/`sha1`/`md5` possible |

In both modes the map, spawns, NPCs, scripts and the house definitions (`houses.xml`) stay in files under `data/`. The `ots/perl/` scripts read `data/players/*.xml` and only work in XML mode.

## The schema

The schema is `ots/sql/schema.sql`. Compose loads it when the `db-data` volume is created.

- **Names:** tables and columns use the OTHire/TFS names MyAAC expects: `players.posx`, `player_skills.skillid`, `player_items.pid/sid/itemtype`, `player_depotitems`, the TFS 1.x `player_deaths`.
- **Marked columns:** columns only the website uses, and the YurOTS-only ones, are marked in the file.
- **Character set:** tables are `latin1`, because the 7.6 client sends names and texts as Windows-1252.

| Tables | Content |
| --- | --- |
| `accounts`, `account_vips` | Accounts (password hash, salt, premium end date, email), VIP lists |
| `players`, `player_skills`, `player_spells`, `player_storage`, `player_deaths` | Characters |
| `player_items`, `player_depotitems` | Inventory and depots: one row per item. `sid` numbers the items; `pid` is the slot or depot, or the `sid` of the container the item is in |
| `towns` | Towns and their temples |
| `houses`, `house_lists`, `house_items` | House owners (player ids), access lists, items left in houses |
| `guilds`, `guild_ranks`, `guild_membership`, `guild_invites` | Guilds (written by the website and the Guild Master) |
| `myaac_*` | The website's own tables, created by its installer |

## Importing the XML data

`yurots --import-xml` (`docker compose run --rm ots --import-xml`) copies the XML data into the database:
- the accounts, players and VIP lists from `data/accounts`, `data/players` and `data/vip`;
- the house owners, lists and items;
- `guilds.xml`.

Then it exits.

Along the way it:
- hashes plain passwords;
- gives account 1, which owns the character templates, a random password;
- hides the templates on the website;
- sets each player's town from its temple.

In war mode it imports `data/war/` instead (the public account and the war characters, with account 1 keeping password `1`), and no houses or guilds.

It is meant for an empty database. Running it again overwrites what it imports:
- accounts and players of the same number or name;
- the houses;
- guilds of the same name.

Other data stays.

## Upgrades

`schema.sql` only runs on an empty database, so the server upgrades an existing one itself: it checks at every start, in `ots/source/sqlupgrade.cpp`, and before `--import-xml`. Back up first (see [Operations](operations.md#upgrading)).

### From 0.10.x to 0.11.0

On its first start, 0.11.0 makes these changes:
- **Houses:** it creates `houses`, `house_lists` and `house_items`, and copies the house owners, lists and items from the XML files in the `ots-state` volume.
- **Guilds:** it copies `guilds.xml` into the guild tables. This happens only while no guild was ever created in the database, so guilds deleted on the website do not come back.
- **Premium:** it moves premium to the account. Each account gets the most premium time any of its characters had left (`players.premticks`). Then it drops `accounts.premdays`, `accounts.lastday` and `players.premticks`, because MyAAC reads `premium_ends_at` only when `lastday` is gone.

The website waits for these tables before it clears MyAAC's cache.

Compose changes to know:
- **`compose.yaml` is now `compose.yml`, and it runs the released images** (`OTS_VERSION`, default `latest`). To keep building from your checkout, add `COMPOSE_FILE=compose.yml:compose.dev.yml` to `.env`. The project name and the volumes stay the same.
- **The database needs no schema mount any more:** the server creates the tables in an empty database itself.

Behaviour changes to know:
- **Guilds:** they are now managed on the website.
- **Premium:** it counts down in real time, and `/premmy` takes days instead of hours.
- **In-game account maker:** it is off.
- **War characters:** the `data/war/` characters only matter in war mode.

### From 0.10.0 to 0.10.1

0.10.1 hashes passwords with `pbkdf2` by default. A 0.10.0 database has `sha1` passwords, and they can't be converted. To keep it, set `OTS_PASSWORD_TYPE=sha1`; the 0.10.0 `.env.example` already did.

### From 0.9.5

0.10.0 changed the schema. A 0.9.5 database can't be upgraded in place:
1. Start with an empty database (`docker compose down -v` deletes the old one).
2. Run `--import-xml`.
