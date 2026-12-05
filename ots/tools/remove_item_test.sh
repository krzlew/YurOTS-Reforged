#!/bin/sh
# Taking part of a stack from an inventory slot leaves the rest (#32).
# Starts IMAGE in XML mode with a test NPC next to Yurez, who holds 73 platinum
# coins in the left hand; the NPC takes 72, and the saved player file must show 1.
#
# usage: ots/tools/remove_item_test.sh [IMAGE] [PORT]   (default yurots:ci 17171)
set -eu
image=${1:-yurots:ci}
port=${2:-17171}
tools=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
name=yurots-remove-item-test
trap 'docker rm -f $name >/dev/null 2>&1; rm -rf "$tmp"' EXIT

sed '$d' "$tools/../data/world/npc.xml" > "$tmp/npc.xml"
printf '<npc name="Tester" x="135" y="49" z="7" dir="3"/>\n</npclist>\n' >> "$tmp/npc.xml"

docker run -d --name $name -p 127.0.0.1:$port:7171 \
	-e OTS_SOURCEDATA=XML -e OTS_PASSWORD_TYPE=plain -e OTS_IP=127.0.0.1 \
	-v "$tmp/npc.xml:/srv/ots/data/world/npc.xml:ro" \
	-v "$tools/test_npc/tester.xml:/srv/ots/data/npc/tester.xml:ro" \
	-v "$tools/test_npc/tester.lua:/srv/ots/data/npc/scripts/tester.lua:ro" \
	"$image" >/dev/null
python3 "$tools/wait_server.py" 127.0.0.1 "$port"
python3 "$tools/smoke_login.py" --port "$port" --say take >/dev/null

# the player file is written on logout
slot=
for _ in 1 2 3 4 5 6 7 8 9 10; do
	slot=$(docker exec $name grep -o 'slotid="6"><item id="2152"[^/]*' state/players/yurez.xml || true)
	[ -n "$slot" ] && [ "${slot%count=\"73\"}" = "$slot" ] && break
	sleep 1
done
echo "left hand: ${slot:-empty}"
[ "$slot" = 'slotid="6"><item id="2152" count="1"' ]
