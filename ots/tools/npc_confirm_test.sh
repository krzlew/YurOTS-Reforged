#!/bin/sh
# NPC trades ask first (#39): a test NPC (test_npc/seller.lua) sells a scarf for
# 10 gold through lib/npc.lua. Yurez says scarf, no, scarf, yes: one scarf
# bought, 10 of his 17 gold coins paid. Checked in the player file saved on
# logout.
#
# usage: ots/tools/npc_confirm_test.sh [IMAGE] [PORT]   (default yurots:ci 17172)
set -eu
image=${1:-yurots:ci}
port=${2:-17172}
tools=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
name=yurots-npc-confirm-test
trap 'docker rm -f $name >/dev/null 2>&1; rm -rf "$tmp"' EXIT

sed '$d' "$tools/../data/world/npc.xml" > "$tmp/npc.xml"
printf '<npc name="Test Seller" x="135" y="49" z="7" dir="3"/>\n</npclist>\n' >> "$tmp/npc.xml"

docker run -d --name $name -p 127.0.0.1:$port:7171 \
	-e OTS_SOURCEDATA=XML -e OTS_PASSWORD_TYPE=plain -e OTS_IP=127.0.0.1 \
	-v "$tmp/npc.xml:/srv/ots/data/world/npc.xml:ro" \
	-v "$tools/../data/npc/scripts/lib/npc.lua:/srv/ots/data/npc/scripts/lib/npc.lua:ro" \
	-v "$tools/test_npc/seller.xml:/srv/ots/data/npc/test seller.xml:ro" \
	-v "$tools/test_npc/seller.lua:/srv/ots/data/npc/scripts/test_seller.lua:ro" \
	"$image" >/dev/null
python3 "$tools/wait_server.py" 127.0.0.1 "$port"
python3 "$tools/smoke_login.py" --port "$port" \
	--say scarf --say no --say scarf --say yes >/dev/null

# the player file is written on logout: wait until the gold is paid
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
check "7 of 17 gold coins left" '<item id="2148" count="7"/>' yes
check "a scarf bought" '<item id="2661"/>' yes
inv=${inv#*<item id=\"2661\"/>}
check "only one scarf bought" '<item id="2661"/>' no
if docker logs $name 2>&1 | grep -q "Lua error"; then echo "FAIL Lua error in the log"; fail=1; fi
exit $fail
