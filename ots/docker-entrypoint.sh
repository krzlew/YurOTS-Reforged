#!/bin/sh
# Mutable server state lives in /srv/ots/state (a volume); data/ in the image keeps
# the game data (map, items, scripts, monsters, NPCs) so image updates take effect.
# data/<path> are symlinks into state/, seeded from the image on first start.
set -e
for path in players accounts vip houses houseitems.xml guilds.xml queue.xml; do
	if [ ! -e "/srv/ots/state/$path" ]; then
		cp -a "/srv/ots/seed/$path" "/srv/ots/state/$path"
	fi
done
exec yurots "$@"
