# Changes against the 2006 code

YurOTS Reforged starts from the original YurOTS 0.9.4f, which is imported as-is in the first commit. The 7.6 protocol and the original gameplay are kept. Bug fixes and the completed spells change some behaviour.

## Building and running

- **Build:** CMake replaces the Dev-C++ and MSVC projects. Windows-only code is removed. It builds with GCC 14 and C++20.
- **Lua 5.0 → 5.4:** the C++ binding is ported.
  - Numbers reach scripts as integers, so texts show `100`, not `100.0`.
  - `fishing.lua` uses `//` where 5.4 needs integer arguments.
  - Errors in action, spell and NPC scripts are logged with file and line. Before, failing scripts stopped working silently.
- **Standard library:** threads, locks and timers use `std::thread`, `std::recursive_mutex` and `std::chrono`. Boost (`bind`, `function`, `regex`, `tokenizer`) and `hash_map` are replaced by their `std` counterparts.
- **Docker:** MariaDB, the server and the website run with one compose file.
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
- **Connections:** on Linux the server accepted one new connection per second (a wrong argument to `select`). Now it accepts them right away.
- **Memory:** undefined behaviour and memory errors found with ASan and UBSan, including:
  - a stack overwrite in `/info`;
  - a race when handing sockets to connection threads;
  - unaligned reads.
- **Runes:** they show their charges in the client.

## Spells and runes

The 2006 release declared spells and runes in `spells.xml` without scripts, so casting them did nothing. Added:

- **Runes:** Intense Healing, Antidote, Paralyze, Chameleon, Desintegrate, Animate Dead and Convince Creature. Destroy Field now works; the old script only showed a puff.
- **Rune-making spells:** the 13 spells that make runes from a blank rune.
- **Lua functions:** new functions for spell scripts back them: `getCreatureId`, `getTopItemId`, `canCastAt`, `sendMagicEffect`, `curePoison`, `paralyze`, `destroyFields`, `desintegrate`, `animateDead`, `convinceCreature`.
- **Monster attacks:** attacks that pointed at missing spells now work (Demon, Witch, Old Widow, Orshabaal, fire devils and others).

## New features

| Version | Feature |
| --- | --- |
| 0.10.0 | SQL backend in the OTHire/TFS table layout, MyAAC website |
| 0.10.1 | `pbkdf2` passwords with a salt per account, limits on wrong passwords |
| 0.10.2 | Limits on connections per IP and in total, idle timeout |
| 0.11.0 | Houses in SQL and on the website, `!buyhouse`/`!leavehouse` |
| | Guilds managed on the website |
| | Premium per account, the same in the game and on the website |
| | Game modes (normal and war) and the war equipment generator |
| | Proof of work on website sign-ups; the in-game account maker is off |
| | Backup and restore scripts |

Details are in the other pages of this documentation. The original features and credits are in [History](history.md).
