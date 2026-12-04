#!/usr/bin/env bash
# Back up a running compose stack into backups/<date>/:
#   db.sql.gz            mariadb-dump of the game database (consistent: one transaction)
#   ots-state.tar.gz     the ots-state volume (report.log, queue, XML-mode saves)
#   web-config.tar.gz    the web-config volume (installer lock, sign-up key)
#
# usage: tools/backup.sh [backup dir]     (run in the repository, next to compose.yaml and .env)
#   KEEP=14     how many dated backups to keep in backups/ (older ones are deleted; 0 keeps all)
#   COMPOSE     the compose command, e.g. "docker compose -p yurots-war" (default: docker compose)
#
# For a daily backup at 4:00, add to the host's crontab (crontab -e):
#   0 4 * * * cd /path/to/YurOTS-Reforged && tools/backup.sh >> backups/backup.log 2>&1
set -euo pipefail
# the backups hold password hashes, emails and the sign-up key: owner only
umask 077
compose=${COMPOSE:-docker compose}
keep=${KEEP:-14}
dest=${1:-backups/$(date +%Y%m%d-%H%M%S)}

mkdir -p "$dest"
chmod 700 "$dest"
[ -d backups ] && chmod 700 backups
echo "backup to $dest"

# the dump runs in the db container, with its own credentials
$compose exec -T db sh -c 'exec mariadb-dump -uroot -p"$MARIADB_ROOT_PASSWORD" --single-transaction --quick \
	--routines --triggers --default-character-set=latin1 "$MARIADB_DATABASE"' | gzip > "$dest/db.sql.gz.part"
# a complete dump ends with "-- Dump completed"
if ! gzip -dc "$dest/db.sql.gz.part" | tail -n 1 | grep -q "Dump completed"; then
	echo "the database dump is incomplete" >&2
	exit 1
fi
mv "$dest/db.sql.gz.part" "$dest/db.sql.gz"

# the images have tar but no gzip: compress here
$compose run --rm -T --no-deps --entrypoint tar ots -cf - -C /srv/ots/state . | gzip > "$dest/ots-state.tar.gz.part"
mv "$dest/ots-state.tar.gz.part" "$dest/ots-state.tar.gz"
$compose run --rm -T --no-deps --entrypoint tar web -cf - -C /config . | gzip > "$dest/web-config.tar.gz.part"
mv "$dest/web-config.tar.gz.part" "$dest/web-config.tar.gz"

ls -l "$dest"

# keep the newest $keep dated backups in backups/ (the glob sorts oldest first)
shopt -s nullglob
dated=(backups/[0-9]*-[0-9]*/)
if [ "$keep" -gt 0 ] && [ "${#dated[@]}" -gt "$keep" ]; then
	for old in "${dated[@]:0:${#dated[@]}-keep}"; do
		echo "removing ${old%/}"
		rm -rf "${old%/}"
	done
fi
