#!/bin/sh
# What NPC trades take from a player (#32, #36): only items inside containers,
# never worn ones, and an item that doesn't stack counts as one.
# Starts IMAGE in XML mode with a test NPC (test_npc/) next to Yurez, says what
# it should take, and checks the player file saved on logout.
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
python3 "$tools/smoke_login.py" --port "$port" \
	--say gold --say coins --say amulets --say amulet --say boots >/dev/null

# the player file is written on logout: wait until the gold is taken
inv=
for _ in 1 2 3 4 5 6 7 8 9 10; do
	inv=$(docker exec $name grep -o '<inventory>.*</inventory>' state/players/yurez.xml)
	case "$inv" in *'id="2148" count="17"'*) sleep 1;; *) break;; esac
done

fail=0
check() {	# description, pattern, expected (yes: present, no: absent)
	case "$inv" in *"$2"*) got=yes;; *) got=no;; esac
	if [ "$got" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; fail=1; fi
}
backpack=${inv#*<slot slotid=\"3\">}; backpack=${backpack%%</slot>*}
check "1 of 17 gold coins left in the backpack" '<item id="2148" count="1"/>' yes
check "73 platinum coins still in the left hand" '<slot slotid="6"><item id="2152" count="73"/>' yes
check "worn amulet of loss kept" '<slot slotid="2"><item id="2173"/>' yes
check "worn boots of haste kept" '<slot slotid="8"><item id="2195"/>' yes
inv=$backpack
check "amulet of loss taken from the backpack" '<item id="2173"/>' no
exit $fail
