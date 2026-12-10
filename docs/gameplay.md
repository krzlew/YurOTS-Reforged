# Houses, guilds and premium

## Houses

The houses are defined in `ots/data/houses.xml`, see [Customizing](customizing.md#houses).

### Buying and leaving

- **Buying:** stand in front of the door of a free house, face it, and say `!buyhouse`.
  - **Price:** the house's size (number of tiles) × `housepricepertile` gold (default 1000). The money is taken from the inventory and backpacks.
  - **Who can buy:** only premium accounts can buy, the character needs at least `houselevel` (default 20), and an account can own one house, counted across all its characters.
  - **Access lists:** a new owner starts with empty guest, sub-owner and door lists.
- **Leaving:** say `!leavehouse` inside your house to give it up. There is no refund, and the items stay in the house for the next owner.
- **No rent, no auctions.**
- **GMs:** `/owner NAME` inside a house sets its owner; `/owner` clears it.

### Access

Owners and sub-owners manage access with house spells (see [Commands](commands.md#house-spells)):
- `aleta sio` for guests;
- `aleta som` for sub-owners;
- `aleta grav` for door lists;
- `alana sio` to kick a player out.

`!house` reloads your own rights after a change.

### Storage

- **SQL mode:** the owner, the access lists and the items left in a house are in the tables `houses`, `house_lists` and `house_items`. The owner must be an existing character, stored as its id.
  - The server also writes each house's name, town, size and price there for the website's Houses page.
  - Changes are saved at every server save and on shutdown.
- **XML mode:** they are in `data/houses/<name>.xml` and `data/houseitems.xml`, which live in the `ots-state` volume under Docker.
- **War mode:** houses are closed.

## Guilds

In SQL mode guilds are managed both on the website and by the Guild Master NPC, in the same database tables and under the same rules:
- **Both:** founding (MyAAC's "Guild Need Level" and "Guild Need Premium" settings apply to both), inviting, joining, kicking, leaving, passing the leadership, vice-leader and member ranks, and nicks.
- **Website only:** rank names, the message of the day, description and logo, and disbanding.
- **Rules from the website:**
  - vice-leaders and leaders invite;
  - leaders kick and change ranks;
  - the owner can't leave or be kicked, and passes the leadership first;
  - a player sets their own nick (up to 15 characters).

The server reads a character's guild, rank and nick from the database:
- when the character logs in;
- right after the Guild Master changes it, for everyone involved who is online;
- at every server save (`autosave`, 10 minutes by default), so website changes reach online players within that time.

The look text shows them, for example "He is the Leader of Old Guard (Boss)", and guild members share a guild chat channel.

In XML mode there is no website, and the Guild Master manages guilds in `guilds.xml` as in 2006. Its keywords are in [Commands](commands.md#guild-master-keywords).

## Premium

Premium belongs to the account: all its characters are premium until the account's end date.
- In SQL mode the date is `accounts.premium_ends_at`; in XML mode it is the account file's `premiumEnds`.
- Premium counts down in real time, not only while playing.

| Where | What |
| --- | --- |
| Character list | The days of premium left |
| `!premmy` | The end date |
| Orlan | Sells 1, 7 or 30 days for 10000 gold a day |
| `/premmy DAYS NAME` (GM) | Adds days to the account of an online player |
| Website | Shows the same date; Admin Panel → Accounts and Mass Account Actions change it |

Premium given on the website reaches online players at the next server save, and everyone else at login.

Premium matters for:
- the premium outfits;
- promotion (a promoted vocation counts only while premium);
- buying a house;
- NPCs that check it;
- founding a guild on the website, by default.

With `freepremmy = "yes"` everybody is premium (the default in war mode).
