# Customizing

The game data is in `ots/data/`. Under Docker it is part of the server image, so rebuild after a change from a checkout with `compose.dev.yml` (`docker compose up -d --build`). Item ids are listed in [items.tsv](items.tsv).

## Character templates

New characters are copies of template players, items included:
- **Vocation templates:** `Sorcerer Sample`, `Druid Sample`, `Paladin Sample` and `Knight Sample` belong to account 1.
- **Rookgaard template:** `Rook Sample` is used when the in-game account maker runs with `accmaker = "rook"`.
- **Account 1's password:** its sample password is `1`, but `--import-xml` replaces it with a random one in normal mode, so nobody can log in as a template.

- **XML mode:** the templates are `data/players/<name>.xml`.
- **SQL mode:** they are the players of those names that `--import-xml` copies into the database, hidden on the website. Edit them in the database, for example with the website's admin panel, or edit the XML files and run `--import-xml` again.

The website copies the same templates. They are listed under Admin Panel → Settings → "Character Samples".

The war-mode characters are separate, in `data/war/`; see [Game modes](game-modes.md#the-war-characters).

## Changing the map

1. Put the new `.otbm` file in `data/world/` and set `map` in `config.lua`.
2. Empty the files that belong to the old map:

   | File | Empty content |
   | --- | --- |
   | `data/houses.xml` | `<?xml version="1.0"?><houses/>` |
   | `data/houseitems.xml` | `<?xml version="1.0"?><houseitems/>` |
   | `data/pvparenas.xml` | `<?xml version="1.0"?><pvparenas/>` |
   | `data/readables.xml` | `<?xml version="1.0"?><readables/>` |
   | `data/world/npc.xml` | `<?xml version="1.0"?><npclist/>` |

3. Remove the house files in `data/houses/`, one per house.
4. Set the new towns and temples in the `towns` table (SQL mode). Players' temples are stored with each player.

Under Docker the XML-mode files `houseitems.xml` and `houses/` live in the `ots-state` volume, so clear them there too, or start with a new volume.

In SQL mode, a house that is no longer in `houses.xml` loses its row in `houses`, and its lists and items with it, at the next server save.

## Houses

Each house in `data/houses.xml` has these attributes:
- **`houseid`:** a unique number above 0. It must not change, because owners and items are stored by it.
- **`townid`:** a town from the `towns` table.
- **`entryx`, `entryy`, `entryz`:** the entrance, the door tile players face for `!buyhouse`.
- **`name`.**

Inside, the house lists its tiles, as single `<tile x y z/>` entries or as `<tiles fromx fromy fromz tox toy toz/>` boxes:

```xml
<house name="Small Street I" houseid="1" townid="1" entryx="144" entryy="42" entryz="7">
<tiles fromx="143" fromy="43" fromz="7" tox="144" toy="45" toz="7"/>
</house>
```

Every tile must exist on the map and belong to one house only; otherwise the server refuses to start. The house's size, and so its price, is the number of tiles.

In XML mode each house also needs `data/houses/<name>.xml` with its owner and lists. Start with `<?xml version="1.0"?><house><owner name=""/></house>`.

## A simple quest

In a map editor:
1. Place a chest (item 1740, 1747, 1748 or 1749).
2. Set its `uniqueId` to the id of the reward item (between 1000 and 5000).

A player gets the item once. The script is `data/actions/scripts/quest.lua`.

## A level door

In a map editor:
1. Place a level door (item 1227, 1229, 1245, 1247, 1256, 1261, 3540 or 3549).
2. Set its `actionId` to 1000 + the required level. For level 50, use 1050.

The script is `data/actions/scripts/leveldoor.lua`.

## Commands

Which access level may use each command is set in `data/commands.xml`. The commands are described in [Commands](commands.md).
