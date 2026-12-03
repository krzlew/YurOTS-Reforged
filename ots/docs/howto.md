# How to

Running the server (Docker or a local build) is described in the [main README](../../README.md).

## Change the password of the sample account

The sample account is `111111` with the password `tibia`. It holds the characters "GM Yurez" (a GM) and "Yurez". Change the password before making the server public.

- On the website: log in with the account and change the password there.
- SQL mode: run the SQL that `ots/tools/hash_password.py 111111` prints (for `sha1`: `UPDATE accounts SET password = SHA1(CONCAT(salt, 'new password')) WHERE id = 111111;`).
- XML mode: edit `accounts/111111.xml`. Under Docker it is in the `ots-state` volume (`/srv/ots/state/accounts/`), not in `ots/data/`.

`passwordtype` in `config.lua` (`OTS_PASSWORD_TYPE`) says how passwords are stored: `pbkdf2` (PBKDF2-SHA256, 600,000 rounds), `sha1` or `md5` as lowercase hex, or `plain` (XML mode only). Changing it makes existing hashes useless, because a hash can't be converted without the password. In SQL mode each account has a random `salt` that goes in front of the password before hashing, the same way MyAAC does it.

The templates below belong to account 1. Its sample password is `1`; `--import-xml` replaces it with a random one, so nobody can log in as a template.

## Accounts on the website

With the compose setup, players create accounts and characters on the website (see the main README). A new character is a copy of the template of its vocation, including its items, and starts in the temple of its town. Towns and temples are in the `towns` table.

## Account maker

The server also has a built-in account maker. Turn it off (`accmaker = "none"`) when the website runs: it has no limit per IP. A client sends it `name,password,sex,vocation`: sex is 0 (female) or 1 (male), vocation 1–4. It answers with the new account number. Names are 3–20 letters and spaces and may not start with "GM". `ots/tools/smoke_login.py --create "Name,password,1,1"` uses it.

New characters are copies of template players. Set the mode with `accmaker` in `config.lua`:

- `"main"`: the templates are `Sorcerer Sample`, `Druid Sample`, `Paladin Sample` and `Knight Sample`.
- `"rook"`: every new character starts from `Rook Sample` (no vocation, Rookgaard).
- `"none"`: the account maker is off.

The templates are `data/players/rook sample.xml` and the others. In SQL mode they are the players of those names that `--import-xml` copies into the database (hidden on the website); edit them there. The website uses the same templates (`Character Samples` in its settings).

## Change the map

Set `map` in `config.lua` to the new `.otbm` file. Then empty the files that belong to the old map:

| File | Empty content |
| --- | --- |
| `data/houseitems.xml` | `<?xml version="1.0"?><houseitems/>` |
| `data/houses.xml` | `<?xml version="1.0"?><houses/>` |
| `data/pvparenas.xml` | `<?xml version="1.0"?><pvparenas/>` |
| `data/readables.xml` | `<?xml version="1.0"?><readables/>` |
| `data/world/npc.xml` | `<?xml version="1.0"?><npclist/>` |

Also remove the house files in `data/houses/` (one per house: owner, sub-owners, guests).

Under Docker, `houseitems.xml` and `houses/` live in the `ots-state` volume, so clear them there as well, or start with a new volume. Rebuild the image so the other files and the map are included.

## Make a simple quest

In a map editor, place a chest (item 1740, 1747, 1748 or 1749) and set its `uniqueId` to the id of the reward item (between 1000 and 5000). A player gets the item once; the script is `data/actions/scripts/quest.lua`. Item ids are listed in [items.tsv](items.tsv).

## Make a level door

In a map editor, place a level door (item 1227, 1229, 1245, 1247, 1256, 1261, 3540 or 3549) and set its `actionId` to 1000 + the required level. For level 50, use 1050. The script is `data/actions/scripts/leveldoor.lua`.
