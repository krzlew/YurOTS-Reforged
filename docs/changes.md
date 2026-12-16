# Changes against the 2006 code

YurOTS Reforged starts from the original YurOTS 0.9.4f, which is imported as-is in the first commit. The 7.6 protocol and the original gameplay are kept. Bug fixes and the completed spells change some behaviour.

## Building and running

- **Build:** CMake replaces the Dev-C++ and MSVC projects. Windows-only code is removed. It builds with GCC 14 and C++20 without a single compiler warning, and CI builds with warnings as errors (`YUROTS_WERROR`).
- **Lua 5.0 → 5.4:** the C++ binding is ported.
  - Numbers reach scripts as integers, so texts show `100`, not `100.0`.
  - `fishing.lua` uses `//` where 5.4 needs integer arguments.
  - Errors in action, spell and NPC scripts are logged with file and line. Before, failing scripts stopped working silently.
- **Standard library:** threads, locks and timers use `std::thread`, `std::recursive_mutex` and `std::chrono`. Boost (`bind`, `function`, `regex`, `tokenizer`) and `hash_map` are replaced by their `std` counterparts.
- **Docker:** MariaDB, the server and the website run with one compose file. `compose.yml` and `.env` from a release are enough: the images come from the GitHub Container Registry, and the server creates the database tables itself. `compose.dev.yml` builds the images from a checkout.
- **Config:** `config.lua` is read from the working directory, falling back to `~/.otserv/config.lua`. Selected settings come from environment variables. The new `localips` option is needed behind NAT or Docker.

## Fixes

- **64-bit:** the 2006 code assumed a 4-byte `long`. Fixed:
  - reading the `items.otb` and OTBM headers;
  - client IP checks and IP bans;
  - MD5 passwords;
  - `/info`;
  - `rand()` overflows in hit, defense and loot chances (Linux `RAND_MAX` is 2^31-1).
- **Linux:**
  - NPC files are lowercase, because the server looks them up in lowercase and Linux file names are case-sensitive. Before, no NPC loaded on Linux.
  - SIGTERM and SIGINT log everyone out, save and exit.
  - NPCs timed their conversations with `os.clock()`, which counts CPU time on Linux, so they never said "Next Please..." and stayed with a player who neither left nor said bye. They now use `os.time()`.
- **Connections:** on Linux the server accepted one new connection per second (a wrong argument to `select`). Now it accepts them right away.
- **Memory:** undefined behaviour and memory errors found with ASan and UBSan, including:
  - a stack overwrite in `/info`;
  - a race when handing sockets to connection threads;
  - unaligned reads.
- **Runes:** their charges stay on the server and show on look, as in the original 7.6 client. A charge byte in item packets made the client crash (debug assertion) when it saw a rune, for example in an opened backpack.
- **Crash:** when a monster's ground spell failed (for example "not enough room"), the server read a missing player and crashed.
- **Invisible GMs:** a teleporting invisible GM (`/a`, `/goto`, ...) no longer sends players who can't see him a "creature removed" for a creature their client doesn't know, which showed the client's debug screen.
- **No-PvP:** switching the world to no-PvP (`/pvp 0`) now stops fights already going on. Before, it only stopped new targets.
- **No-PvP fields and bombs:** a fire, poison or energy bomb or field thrown on a player left its burn on them. It did no harm while the thrower was online, but hurt once they logged out. A field made by a monster didn't hurt a player walking into it. Now no-PvP keeps every player-made field and burn off other players, and monster fields hurt as usual. Rookies can't hurt each other with area runes either. See [Game modes](game-modes.md#world-types).
- **Runes on the floor:** a rune lying on the floor could be used from one floor up or down, and the server used whatever rune lay at the stack position the client named. So a great fireball dropped on a sudden death rune was cast, and charged, when a player used the sudden death rune. Now a rune on the floor has to be on the player's floor and be the item the client named, as for every other item.
- **Commands on 64-bit:** command parameters were cut wrongly, because a 32-bit copy of "not found" never matched on 64-bit systems.
- **Spell words:** words of a spell of the player's vocation that the player hasn't learned, or lacks the magic level for, went out as plain chat with no reason given. Now nothing is said and the player gets "You need to learn this spell first." or "You do not have enough magic level."
- **Failed spells:** a spell that failed (not enough mana, exhausted, a protection zone, no blank rune, ...) was still said aloud. As in 7.6, now only the caster sees the puff and the reason, and nothing is said. Rune, arrow and food spells counted a puff as success.
- **Smaller ones:**
  - `maxdepotitems` was read under a wrong name and ignored;
  - the depot limit didn't count the backpack being put in;
  - status icons were sent on every tick to players in a fight;
  - burning and other conditions showed distance shots they were meant to hide;
  - a thrown weapon could clear a random inventory slot;
  - copied items got a random fluid type;
  - an `npc.xml` entry without `name`, `x`, `y` or `z` crashed the server at startup; now it is skipped with a message;
  - action scripts got a random `stackpos` in the target position when an item was used on nothing;
  - using an item on another item on the same tile gave the script no target;
  - selling or giving an NPC part of a stack held in a hand or the ammo slot took the whole stack when one item would have been left;
  - NPCs bought and took items the player was wearing or holding; now selling and quest NPCs take only what is in backpacks and bags. Asking for several items that don't stack took one and paid for all;
  - a death in a player XML file without `level` or `time` loaded random values;
  - NPCs kept their mana in a second variable that the rest of the server never read.
  - the druid and sorcerer spell sellers taught Force Strike (`exori mort`) for Energy Strike; now they teach `exori vis`;
  - the boatmen Fargum and Nimral share one script that offered both destinations, so each sold a trip to its own town (a step along the pier). Now each offers only the other town, and the passenger leaving no longer gets "Good bye then.";
  - Mad bought "chain legs" as brass legs; the furniture seller sold a purple tapestry as "pink tapestry"; it sold the square blue and red pillows for "round blue pillow" and "round red pillow", because "blue pillow" matched first; Lector's greeting said 9 gold where he charges 8;
  - a command (`!exp`, `/a`, ...) came back to the player as a red line after its answer, attached to nothing. Now the player sees it as their own orange speech before the answer ("Yurez: !exp"), and nobody else sees it;

## NPC dialogue

The 2006 NPCs acted on the first word they recognised: saying "scarf" bought a scarf, and a guild leader's typed name was acted on as typed. Now:

- **Asking first:** buying, selling to an NPC, boat travel, learning a spell, promotion and premium ask "Do you want to buy a scarf for 1000 gold?" and act only on `yes`. `no` cancels; naming something else asks about that instead.
- **Guild Master:** found, invite, kick, pass leadership, vice-leader, member and nick say the names back before acting ("Do you want to invite Bob to Dark Knights as Recruit?"). A guild is made only on `yes`; before, typing its name made it, and a founding left half way left an empty guild.
- **Guild Master in SQL mode:** it founds, invites, joins, kicks, leaves, passes the leadership, changes vice-leader and member ranks and sets nicks in the website's tables, with the website's rules and settings. Before, it only said "Guilds are founded and managed on our website now." The players involved who are online see the change at once.
- **Asking what they do:** the Guild Master and the Oracle, whose greetings don't say it, answer `job`, `offer` and `help`. The Guild Master lists what can be said to it.
- **The Oracle:** asks for the vocation, then the city, then once with both answers ("So you want to be a sorcerer and live in The City? This cannot be undone."). `no` goes back to the vocation.
- **Amounts:** a number in the message is how many, with the total in the question: "5 ham", "30 arrows", "5 mana fluids", "sell 3 swords". A bare item name is one item. 1 to 100 at once, and an NPC pays at most 1000000 gold at once (it refuses before taking the items). Before, a number was ignored, apart from fixed packs: 50 arrows, 10 spears, and Dark Rodo's 10- and 100-charge runes.
- **Runes by the charge:** the number is the charges on one rune: "2 uh" is an ultimate healing rune with 2 charges, "100 sd" one with 100. A bare "uh" has the charges the spell makes. The price per charge is as before.
- **Premium by the day:** Orlan sells 1, 7 or 30 days of premium for 10000 gold a day ("7 days") and adds them to the account himself. He offered "10 premmy hours for 10000" and then gave 10 days, because `/premmy` counts days since premium moved to the account.
- **Learning a spell:** everyone around sees blue sparkles on the learner, as when a spell is cast, and the learner gets a status line: "You have learned light. To use it say: utevo lux." Before, only the learner got the effect, and it was easy to miss.
- **Prices in gold:** NPCs say "1000 gold", not "1k" or "gp".
- **Shared code:** shops are tables of keywords, items and prices in their scripts; `data/npc/scripts/lib/npc.lua` matches whole words, the longest first ("magic plate armor" before "plate armor"), and keeps the question.

## Spells and runes

The 2006 release declared spells and runes in `spells.xml` without scripts, so casting them did nothing. Added:

- **Runes:** Intense Healing, Antidote, Paralyze, Chameleon, Desintegrate, Animate Dead and Convince Creature. Destroy Field now works; the old script only showed a puff.
- **Rune-making spells:** the 13 spells that make runes from a blank rune.
- **Lua functions:** new functions for spell scripts back them: `getCreatureId`, `getTopItemId`, `canCastAt`, `sendMagicEffect`, `curePoison`, `paralyze`, `destroyFields`, `desintegrate`, `animateDead`, `convinceCreature`.
- **Monster attacks:** attacks that pointed at missing spells now work (Demon, Witch, Old Widow, Orshabaal, fire devils and others).
- **Spell sellers:** they answer `spells`, `offer` or `list` with what they teach and the prices, and say so in their greeting. The four scripts share one helper in `data/npc/scripts/lib/npc.lua`.

## New features

| Version | Feature |
| --- | --- |
| 0.10.0 | SQL backend in the OTHire/TFS table layout, MyAAC website |
| 0.10.1 | `pbkdf2` passwords with a salt per account, limits on wrong passwords |
| 0.10.2 | Limits on connections per IP and in total, idle timeout |
| 0.11.0 | Houses in SQL and on the website, `!buyhouse`/`!leavehouse`, the price on the door of a free house |
| | Guilds managed on the website |
| | Premium per account, the same in the game and on the website |
| | Game modes (normal and war) and the war equipment generator |
| | Proof of work on website sign-ups; the in-game account maker is off |
| | Backup and restore scripts |
| | Running a release from `compose.yml` and `.env` alone; the server creates the database tables |
| | A weekly pull request that moves the website to the newest MyAAC `develop` commit, checked by CI |
| | Documentation split into `docs/`, including HTTPS for the website behind nginx |
| 0.11.1 | NPCs ask before every paid or lasting action, take amounts ("5 ham") and sell runes by the charge |
| | The Guild Master manages guilds in the game alongside the website (SQL mode) |
| | Orlan sells premium by the day |
| | Learning a spell shows sparkles to everyone around and a status line |
| 0.11.2 | War mode has the sample GM account (111111, GM Yurez) |
| | `!commands` lists the commands your access level allows, `!commands name` shows one; usage and descriptions in `data/commands.xml` |
| | War mode bots: server-side players that fight like an easy opponent, a fixed number of them or filling the server up to a number of players (`OTS_WARBOTS`, `OTS_WARBOTS_MIN`, `/bot`) |
| | War mode mana rune (100 charges, about a mana fluid each) |

Details are in the other pages of this documentation. The original features and credits are in [History](history.md).
