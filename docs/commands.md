# Commands

Commands, the access level they need, their usage and a short description are set in `ots/data/commands.xml`. In game, `!commands` lists the commands your access level allows, from that file; keep its descriptions and the tables below saying the same. A character's access level is the `access` attribute in its player file (XML) or the `players.access` column (SQL); 3 is a full GM.

## GM commands

| Command | Access | Description |
| --- | --- | --- |
| `/a x` | 3 | Jump forward x squares |
| `/B message` | 1 | Broadcast a message to all players |
| `/b nick` | 3 | Ban the player's IP (until the server restarts) |
| `/bot add n [vocation]`, `/bot remove n\|all`, `/bot min n` | 3 | War mode: add or remove [bots](game-modes.md#bots), or fill the server with bots up to n players (`/bot min 0` turns it off); `/bot` alone shows how many play |
| `/ban nick` | 3 | Ban the character |
| `/c nick` | 3 | Teleport a player to you |
| `/clean` | 2 | Remove portable items from the ground |
| `/closeserver` | 3 | Only GMs can log in |
| `/openserver` | 3 | Everyone can log in |
| `/down`, `/up` | 3 | Teleport one floor down or up |
| `/getonline` | 2 | List players online with their levels |
| `/goto nick` | 3 | Teleport next to a player |
| `/goto x y z` | 3 | Teleport to a position |
| `/i id count` | 3 | Create an item (ids in [items.tsv](items.tsv)) |
| `/info nick` | 2 | Show information about a player |
| `/invisible` | 3 | Switch GM invisibility |
| `/kick nick` | 2 | Kick a player |
| `/m name` | 2 | Place a monster |
| `/max x` | 3 | Set the maximum number of players online |
| `/owner nick` | 3 | Set the owner of the house you stand in |
| `/owner` | 3 | Clear the owner of the house you stand in |
| `/pos` | 1 | Show your position |
| `/premmy x nick` | 3 | Give x days of premium to the (online) player's account: all its characters |
| `/promote nick` | 3 | Promote a player |
| `/pvp x` | 3 | Set the world type: 0 no-PvP, 1 PvP, 2 PvP-enforced |
| `/q amount` | 3 | Take money from yourself; without an amount, show how much you have |
| `/reload what` | 3 | Reload `actions`, `commands`, `monsters` or `config` |
| `/s name` | 3 | Place an NPC |
| `/save` | 2 | Save the server now |
| `/send nick, x y z` | 3 | Teleport a player to a position |
| `/shutdown m` | 3 | Shut the server down in m minutes |
| `/summon name` | 3 | Place a monster as your summon (it drops no loot, so use `/m` for bosses) |
| `/t` | 2 | Teleport to the temple |
| `/z effect` | 1 | Show a magic effect on your position (for testing effect numbers) |

## Player commands

| Command | Description |
| --- | --- |
| `!commands` | The commands you can use, one line each |
| `!commands name` | One command, e.g. `!commands buyhouse` |
| `!exp` | Experience needed for the next level |
| `!mana` | Mana needed for the next magic level |
| `!online` | Players online |
| `!house` | Reload house rights |
| `!buyhouse` | Buy the free house whose door you face (see `housepricepertile` and `houselevel` in `config.lua`) |
| `!leavehouse` | Give up the house you stand in (no refund; items stay) |
| `!frags` | Unjustified kills |
| `!report message` | Send a bug report to the server owner (saved in `report.log`) |
| `!uptime` | Server uptime |
| `!premmy` | When your account's premium ends |

## Guild master keywords

Say these to the guild master NPC. Each action names what it will do and waits for `yes`. `job`, `offer` or `help` lists them. In SQL mode the website's rules apply (see [Houses, guilds and premium](gameplay.md#guilds)): there are no rank questions, `nick` sets your own nick, and `join` asks which guild when several invited you.

| Keyword | Description |
| --- | --- |
| `found` | Found a new guild |
| `invite` | Invite a player to your guild |
| `kick`, `exclude` | Remove a player from your guild |
| `join` | Join the guild that invited you |
| `leave` | Leave your guild |
| `pass` | Pass leadership to another member |
| `vice` | Promote a member to vice-leader |
| `member` | Demote a vice-leader to member |
| `nick`, `title` | Change a member's title |

## House spells

| Spell | Description |
| --- | --- |
| `aleta gom` | Edit the owner (only one) |
| `aleta som` | Edit the sub-owners |
| `aleta grav` | Edit who may open a door (stand next to it) |
| `aleta sio` | Edit the guests |
| `alana sio "name` | Kick a player out of the house |
| `alana sio` | Leave the house |
