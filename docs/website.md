# Website

The `web` service runs [MyAAC](https://github.com/slawkens/myaac) on `http://localhost:8080` (`OTS_WEB_PORT`). The image downloads MyAAC at a pinned commit of its develop branch (`MYAAC_COMMIT` in `web/Dockerfile`). A weekly workflow proposes moving the pin forward, see [Development](development.md#myaac-updates).

In normal mode it offers:
- accounts and characters;
- highscores and the online list;
- character pages, houses and guilds;
- news, a forum and an admin panel.

In war mode it only informs (see [below](#war-mode)).

## Setting it up

Do this once, after the first `docker compose up`.

1. Allow your IP to run the installer: put it in `MYAAC_INSTALL_IPS` in `.env` (or `*` on a private machine), then run `docker compose up -d web`.
2. Open `http://localhost:8080/install` and follow the steps.
   - Keep the server path `/srv/yurots`.
   - The last step creates your admin account, which is a game account too, and a character.
   - Without a browser: `web/install.py --url http://localhost:8080 --account 1234567 --password ... --email ...`.
3. Empty `MYAAC_INSTALL_IPS` again.

The installer also closes itself when it finishes. It stays closed for new containers, because its state (`install.lock`) is in the `web-config` volume.

## What the container sets up

On every start, `web/entrypoint.sh` does the following:

- **Server files:** it writes the `config.lua` MyAAC reads from `/srv/yurots`. That file holds the world name, the database settings, the password type (`OTS_PASSWORD_TYPE`) and "no rent" for houses.
  - The rest of the server directory MyAAC needs is in the image: `web/server/` (vocations, groups) and an `items.xml` built from `docs/items.tsv`.
- **Once the site is installed:**
  - it points MyAAC's server status at `ots:7171`;
  - it turns guild management on;
  - it removes the Monk sample character MyAAC adds for newer clients;
  - it removes the shop links (Buy Points, Shop Offer, Shop History). The shop is a MyAAC plugin and would also need item delivery in the server.
  - it restores the Houses and Guilds menu entries, which older versions hid;
  - it applies the game mode to the menu.
- **Guard:** it installs a PHP guard that runs before every page: the sign-up proof of work in normal mode, the war-mode guard in war mode.

The image also patches MyAAC at build time (`web/patch_myaac.php`). The patch adds the `pbkdf2` password type, and calls the house rent column "Price".

The website and the server must use the same `OTS_PASSWORD_TYPE`.

## Accounts and characters

Players create accounts and characters on the website only. The in-game account maker is off (`accmaker = "none"`, see [Configuration](configuration.md#accounts-and-security)).

- **New characters:** a new character is a copy of the template of its vocation (`Sorcerer Sample`, ... in the database, hidden on the website), items included. It starts in the temple of its town. Towns and temples are in the `towns` table.
- **Deleting a character:** a character deleted on the website gets `players.deleted = 1` and can no longer log in to the game.
- **Templates:** see [Customizing](customizing.md#character-templates) to change them.

## Sign-up protection

Before it creates an account, the website asks the browser for a proof of work (`web/pow-guard.php` and `web/pow-solver.js`):

1. The sign-up form carries a challenge. It is signed with a random key kept in the `web-config` volume (`/config/pow.key`), bound to the visitor's IP, and valid for 15 minutes.
2. The browser searches for a number whose SHA-256, together with the challenge, starts with `OTS_WEB_POW_BITS` zero bits.
   - The default is 20 bits: about a million tries, a second or two.
   - It starts when the page loads, so it is usually done before the visitor presses the button.
3. A sign-up without a valid answer gets an error page.

It needs no third-party service and sends nothing anywhere. It comes on top of MyAAC's limit of one new account per IP every few minutes (Admin Panel → Settings).

The work makes mass sign-ups expensive, but it does not stop a determined attacker. If spam gets through, raise `OTS_WEB_POW_BITS`: each extra bit doubles the work.

## Guilds, houses and premium

- **Guilds:** founded and managed on the website. MyAAC's defaults require a premium account and level 1; change "Guild Need Premium" and "Guild Need Level" in Admin Panel → Settings.
- **Houses:** the Houses page lists every house with its town, size, price and owner. Houses are bought in the game, not on the website.
- **Premium:** an account's premium end date. Admin Panel → Accounts and Mass Account Actions change it.

How these work in the game: [Houses, guilds and premium](gameplay.md).

## War mode

With `OTS_GAMEMODE=war` the website only informs. It shows:
- the news, with a post explaining how to log in (account 1, password 1);
- downloads and server information;
- the online list.

It hides the account pages, character creation, highscores, last kills, houses, guilds and the forum.

`web/war-guard.php` runs before every page and enforces this:
- **Hidden pages:** it sends their addresses to the front page, however they are spelled (case, %-encoding, the old `?subtopic=` links).
- **Account 1:** it refuses any website login as account 1, so nobody can change the public account's password.

The admin panel keeps working. Switching back to normal mode undoes all of this on the next start.
