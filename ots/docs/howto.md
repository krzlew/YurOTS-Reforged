# How to

Running the server (Docker or a local build) is described in the [main README](../../README.md).

## Change the password of the sample account

The sample account is `111111` with the password `tibia`. It holds the characters "GM Yurez" (a GM) and "Yurez". Change the password before making the server public.

- SQL mode: `UPDATE accounts SET password = 'new password' WHERE id = 111111;`
- XML mode: edit `accounts/111111.xml`. Under Docker it is in the `ots-state` volume (`/srv/ots/state/accounts/`), not in `ots/data/`.

With `md5passwords = "yes"` in `config.lua`, store the MD5 hash of the password instead.

## Account maker

The server has a built-in account maker. A client sends it `name,password,sex,vocation`: sex is 0 (female) or 1 (male), vocation 1–4. It answers with the new account number. Names are 3–20 letters and spaces and may not start with "GM". `ots/tools/smoke_login.py --create "Name,password,1,1"` uses it.

New characters are copies of template players. Set the mode with `accmaker` in `config.lua`:

- `"main"`: the templates are the players `1` to `4`, one per vocation.
- `"rook"`: every new character starts from the player `0` (no vocation, Rookgaard).
- `"none"`: the account maker is off.

The templates are `data/players/0.xml` to `4.xml`. In SQL mode they are the players named `0` to `4` that `--import-xml` copies into the database; edit them there.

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
