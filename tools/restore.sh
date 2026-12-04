#!/usr/bin/env bash
# Restore a backup made by tools/backup.sh: stops the server and the website,
# replaces the game database and the ots-state and web-config volumes with the
# backup's, then starts them again. The db service must be running.
#
# usage: tools/restore.sh backups/<date> [--yes]   (run in the repository, next to compose.yaml and .env)
#   COMPOSE     the compose command, e.g. "docker compose -p yurots-war" (default: docker compose)
set -euo pipefail
compose=${COMPOSE:-docker compose}
src=${1:?usage: tools/restore.sh backups/<date> [--yes]}

for file in db.sql.gz ots-state.tar.gz web-config.tar.gz; do
	[ -s "$src/$file" ] || { echo "$src/$file is missing" >&2; exit 1; }
done
gzip -t "$src/db.sql.gz" "$src/ots-state.tar.gz" "$src/web-config.tar.gz"

if [ "${2:-}" != --yes ]; then
	read -r -p "Replace the database and the server and website state with $src? [y/N] " answer
	[ "$answer" = y ] || [ "$answer" = Y ] || exit 1
fi

# no saves while the old state goes away (the server saves on stop: that is fine,
# it is replaced below)
$compose stop ots web

echo "restoring the database"
gzip -dc "$src/db.sql.gz" | $compose exec -T db sh -c '
	mariadb -uroot -p"$MARIADB_ROOT_PASSWORD" -e "DROP DATABASE IF EXISTS \`$MARIADB_DATABASE\`; CREATE DATABASE \`$MARIADB_DATABASE\`" &&
	exec mariadb -uroot -p"$MARIADB_ROOT_PASSWORD" "$MARIADB_DATABASE"'

echo "restoring ots-state"
gzip -dc "$src/ots-state.tar.gz" | $compose run --rm -T --no-deps --entrypoint sh ots -c \
	'cd /srv/ots/state && rm -rf ./* ./.[!.]* 2>/dev/null; exec tar -xf -'
echo "restoring web-config"
gzip -dc "$src/web-config.tar.gz" | $compose run --rm -T --no-deps --entrypoint sh web -c \
	'cd /config && rm -rf ./* ./.[!.]* 2>/dev/null; exec tar -xf -'

$compose up -d --no-build ots web
echo "restored $src"
