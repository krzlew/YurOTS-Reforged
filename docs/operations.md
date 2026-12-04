# Operations

## Before going public

- **Sample account:** change the password of `111111` (see [below](#changing-an-account-password)), or delete the account. Its character "GM Yurez" is a GM.
- **Installer:** empty `MYAAC_INSTALL_IPS` once the website is installed.
- **HTTPS:** put the website behind a reverse proxy with a certificate. Otherwise passwords travel unencrypted. See [HTTPS with nginx](website.md#https-with-nginx).
- **Address:** set `OTS_IP` to the address players reach. Keep the game port at 7171.
- **Passwords:** keep the database passwords in `.env` secret. `.env` is not committed.
- **Backups:** set up a daily backup and copy it off the machine.

Already in place:
- The game refuses an IP after 10 wrong passwords for one account, or 100 in total, within 5 minutes.
- Connections are limited in total and per IP.
- The in-game account maker is off.
- Website sign-ups need a proof of work.

See [Configuration](configuration.md#accounts-and-security) for these limits.

## Changing an account password

| Where | How |
| --- | --- |
| On the website | Log in with the account and change the password there |
| SQL mode | Run the SQL that `ots/tools/hash_password.py 111111` prints. It asks for the new password and works for `pbkdf2`. For `sha1`: `UPDATE accounts SET password = SHA1(CONCAT(salt, 'new password')) WHERE id = 111111;` |
| XML mode | Edit `accounts/111111.xml`. Under Docker it is in the `ots-state` volume (`/srv/ots/state/accounts/`), not in `ots/data/` |

`passwordtype` says how passwords are stored. Changing it makes existing passwords unusable, because a hash can't be converted without the password.

## Backups

`tools/backup.sh` backs up a running stack into `backups/<date>/`:

| File | Content |
| --- | --- |
| `db.sql.gz` | `mariadb-dump` of the game database, taken in one transaction, so it is consistent while players are online. The script fails if the dump is incomplete |
| `ots-state.tar.gz` | The `ots-state` volume |
| `web-config.tar.gz` | The `web-config` volume: the installer lock and the sign-up key |

Usage:
- **Where to run it:** next to `compose.yml` and `.env`. The scripts come with every release and are in `tools/` in the repository.
- **Privacy:** the files are readable by their owner only, because they hold password hashes and emails.
- **Retention:** it keeps the newest 14 dated backups (`KEEP=...`, 0 keeps all).
- **Daily backup:** add this line to the host's crontab (`crontab -e`):

```sh
0 4 * * * cd /path/to/YurOTS-Reforged && tools/backup.sh >> backups/backup.log 2>&1
```

`tools/restore.sh backups/<date>` puts a backup back:
1. It stops the server and the website.
2. It replaces the database and the two volumes.
3. It starts them again.

It asks first, unless you add `--yes`.

For another compose project, set `COMPOSE`, for example `COMPOSE="docker compose -p yurots-war" tools/backup.sh`.

Copy `backups/` off the machine: a backup on the same disk does not survive the disk.

## Logs

- **Server and website:** `docker compose logs -f ots` and `docker compose logs -f web`.
  - The server logs startup, server saves, logins, Lua script errors (with file and line) and database errors.
  - A Lua error in the log means a script is broken. CI fails on them.
- **Bug reports:** `!report` writes players' reports to `report.log` in the `ots-state` volume:

```sh
docker compose exec ots cat /srv/ots/state/report.log
```

## Stopping and saving

- **Stopping:** `docker compose stop` (or a SIGTERM/SIGINT to the server) logs every player out, saves, and exits. Compose gives it 30 seconds.
- **Saving:** the server also saves every `autosave` minutes (10 by default), and on `/save`.
- **In-memory state:** houses and online players' state are written at these saves. A crash loses what changed since the last one.

## Upgrading

1. Back up: `tools/backup.sh`.
2. Get the new version:
   - **Released images:** set `OTS_VERSION` in `.env` to the new release (or keep `latest`), take the new `compose.yml` from the release page if it changed, then `docker compose pull && docker compose up -d`.
   - **From a checkout:** `git pull`, then `docker compose up -d --build` (with `compose.dev.yml`).
3. Watch `docker compose logs -f ots`. The server upgrades the database on its first start (see [Database](database.md#upgrades)).

Read the upgrade notes for your version in [Database](database.md#upgrades) first.
