# Game modes

`OTS_GAMEMODE` (`gamemode` in `config.lua`) chooses one of two modes. `OTS_WORLDTYPE` sets the world type independently: `pvp`, `no-pvp` or `pvp-enforced` (see [World types](#world-types)).

## Normal

The usual game:
- players make accounts and characters on the website;
- they level up, buy houses, form guilds and hunt together;
- everything is saved.

## War

A ready-to-fight server:
- **Characters:** the public account **1, password 1** holds four characters, one per vocation (Knight, Paladin, Sorcerer, Druid). Each login comes in as a man or a woman at random, in the same outfit. They are level 100, promoted, and carry full gear, runes and tools. Healing and mana come from runes (ultimate healing, the mana rune), so they carry no fluids.
- **Mana rune:** every war character carries one with 100 charges. It gives 75–125 mana, about as much as a mana fluid.
- **GM:** the sample account **111111, password `tibia`**, holds "GM Yurez" (access 3), as in normal mode. Change its password before the server goes public (see [Operations](operations.md#before-going-public)).
- **Clones:** several people can play the same character at once (`allowclones`).
- **Spells:** every spell of the vocation works without learning it (`learnspells = "no"`). Everybody is premium (`freepremmy`).
- **Nothing is saved:** after dying or logging out, a character comes back as it was. Kills and deaths are not recorded. In the database the server only updates the online flag the website shows.
- **One temple:** everyone starts and respawns in the same temple, the one set in the character files.
- **Houses are closed:** no owners, and `!buyhouse` is refused.
- **Guilds are closed:** the Guild Master refuses every guild action.
- **Website:** it only informs, see [Website](website.md#war-mode).

### Bots

Bots fill a war server, like the bots of a shooter: they look and fight like players and are fairly easy to beat.

- **Who they are:** clones of the four war characters (Knight, Paladin, Sorcerer, Druid), logged in by the server itself, without a connection. Each is numbered, keeps its name after a death, and the name starts with `[Bot]` ("[Bot] Knight 2"), so players know who they fight; each is a man or a woman at random; otherwise they are ordinary characters on the screen, in the battle list and on look. They count towards the players online in the game, but not on the website.
- **What they do:**
  - They start in the temple and walk out to where its protection zone opens to the field: the first large open ground, found by the server, not a small spot inside the temple. They roam the field up to about 20 steps' walk from it, stay on its floor (no stairs), and head back that way after a fight to look for the next one, also out of a dead end.
  - They fight the nearest player in sight outside a protection zone, humans and other bots alike.
  - They keep moving in a fight, so they are harder to aim at, and when they back off they keep to open ground rather than a corner where they would be caught. Like players, they step north, east, south or west, rarely diagonally, and a diagonal step costs them an extra step of time. Knights circle the target next to it, paladins stay 2–4 squares away, sorcerers and druids 3–5.
  - Knights attack in melee and now and then with `exori`, which takes a good part of their mana. They use the mana rune to get it back.
  - Paladins use sudden death and heavy magic missiles, sorcerers and druids sudden death and great fireball.
  - They heal with ultimate healing, though not every time: knights and paladins when their health drops somewhere between 50% and 30%, sorcerers and druids, who have less health, already between 75% and 55%. Nearly dead (10% health, 25% for sorcerers and druids) they run from their opponent and heal until they are back over 50%.
  - They never run out of runes.
- **Easy to beat:** a bot reacts to a new target with a delay of about a second, uses an attack rune every 3–4 s (a player can every 2 s), and doesn't always heal in time.
- **Death:** a bot that dies comes back after 10 seconds. A bot that can't reach its target (a wall, water), fights 8 seconds without either side getting hurt (a ledge, no line of sight), shoots it 10 seconds through a window with no way to walk there, or fights it a minute with no one dying, leaves it alone for 20 seconds and heads back towards the temple's way out for someone else.
- **How many:** two settings, as bots in shooters have, and the larger number of bots wins.
  - **Always:** `OTS_WARBOTS` in `.env` (`warbots` in `config.lua`, default 0) bots play however many people do.
  - **Filling up:** `OTS_WARBOTS_MIN` (`warbotsmin`, default 0) fills the server with bots up to that many players. When a player logs in, a bot leaves: the next one to die doesn't come back, or one that isn't fighting logs out, of the vocation with the most bots. When a player logs out, a bot logs in, of the vocation with the fewest. GMs don't count as players.
  - For example, `OTS_WARBOTS=2` and `OTS_WARBOTS_MIN=8`: 8 bots on an empty server, 5 with 3 people online, and still 2 with 10 people online.
  - GMs change it while the server runs: `/bot add 3`, `/bot add 2 knight` and `/bot remove 2` change how many play always, `/bot min 8` the number to fill up to (`/bot min 0` turns it off), `/bot remove all` logs out every bot and turns both off, and `/bot` shows how many play.
  - Bots count as players towards the maximum online, but never take the last free place, so a player can always log in.
- **Only in war mode:** in normal mode the settings are ignored and `/bot` refuses.

### Setting up a war server

A war server needs its own database:
- either a separate compose project, for example `docker compose -p yurots-war ...`;
- or a fresh `db-data` volume.

```sh
# in .env: OTS_GAMEMODE=war
docker compose up -d
docker compose run --rm ots --import-xml    # imports data/war/ instead of data/
```

Account 1 keeps the password `1` in war mode. In a database that also holds the normal-mode templates on account 1, those stay out of reach: hidden characters cannot log in and are not listed.

### The war characters

The characters are XML player files in `ots/data/war/players/`. The public account is `ots/data/war/accounts/1.xml`, and the GM's is `ots/data/war/accounts/111111.xml` (the equipment generator leaves "GM Yurez" out). They are part of the image, so after changing them:
1. rebuild the image from a checkout (`docker compose up -d --build` with `compose.dev.yml`);
2. run `--import-xml` again.

#### Equipment generator

`ots/tools/war_gear.html` is a single page that works offline: open it in a browser.

- **Starting point:** it starts from the current war characters and lists the items a character can carry. For each item it shows the slot, attack, defence, armor, the rune's magic level and the charges.
- **Character:** set name, vocation, sex, level, magic level, promotion, skills, outfit colours and temple. Health, mana, capacity and experience follow from the level and the gains in `config.lua`.
- **Equipment:** pick an item for every slot. Fill the backpacks with:
  - runes with charges;
  - stacks with counts;
  - vials with mana or life fluid;
  - tools;
  - more backpacks.

  Quick-add buttons cover the usual runes, fluids and tools.
- **Checks:** it warns about:
  - runes above the character's magic level;
  - a wand or rod on the wrong vocation;
  - a two-handed weapon with something in the other hand;
  - containers over capacity;
  - a missing backpack.
- **Saving:** it keeps your edits in the browser. "Download all four" saves the files for `ots/data/war/players/`. "Import XML…" loads existing files.

The page is built by `ots/tools/make_war_gear.py` from:
- `war_gear.template.html`;
- `items.otb`, `items.xml` and `spells.xml`;
- the gains in `config.lua`;
- the war characters.

After changing any of these, rebuild the page with `cd ots && python3 tools/make_war_gear.py`. CI fails when the committed page is out of date.

## World types

`OTS_WORLDTYPE` (`worldtype` in `config.lua`); a GM changes it while the server runs with `/pvp 0`, `/pvp 1` or `/pvp 2`.

- **pvp:** players can attack each other. Killing a player gives a skull.
- **pvp-enforced:** players can attack each other, and killing a player gives experience instead of a skull.
- **no-pvp:** players can't hurt each other or each other's summons:
  - no direct attacks, and area runes and spells (great fireball, explosion, poison storm, ...) leave other players untouched;
  - fields and bombs made by a player don't burn, poison or shock other players, neither when they land nor when a player walks in, even after their maker has left the game;
  - nobody gets a skull.

  These still work in no-PvP:
  - area runes hit monsters;
  - area healing heals other players;
  - fields made by monsters hurt players;
  - fights inside a PvP arena (`data/pvparenas.xml`);
  - GMs (access 3) can hurt anyone;
  - magic walls can be made anywhere outside protection zones, as in the original game, so a player can still be walled in.

On Rookgaard, rookies can't hurt each other in any world type.
