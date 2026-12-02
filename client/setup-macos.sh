#!/usr/bin/env bash
# Sets up OTClient (opentibiabr/otclient, prebuilt macOS app) for this 7.6 server.
#
# usage: client/setup-macos.sh <dir with Tibia.dat and Tibia.spr from a 7.60 client> [host] [port]
#
# The Tibia files are CipSoft's and are not in this repository; bring your own.
# Everything is installed into client/otclient/ (ignored by git). Run it again to update the files.
set -euo pipefail

TAG=4.2
REPO=opentibiabr/otclient
VERSION=760
DAT_SIGNATURE=439d5a33
SPR_SIGNATURE=439852be

assets=${1:?usage: $0 <dir with Tibia.dat and Tibia.spr> [host] [port]}
host=${2:-127.0.0.1}
port=${3:-7171}

here=$(cd "$(dirname "$0")" && pwd)
dest="$here/otclient"

signature() { xxd -l4 -e "$1" | awk '{print $2}'; }

for f in Tibia.dat Tibia.spr; do
	[ -f "$assets/$f" ] || { echo "missing $assets/$f" >&2; exit 1; }
done
if [ "$(signature "$assets/Tibia.dat")" != $DAT_SIGNATURE ] || [ "$(signature "$assets/Tibia.spr")" != $SPR_SIGNATURE ]; then
	echo "warning: these files are not the 7.60 ones (dat $DAT_SIGNATURE, spr $SPR_SIGNATURE); items may look wrong" >&2
fi

# the app holds only the binary; modules and data come from the sources of the same release
if [ ! -d "$dest/.git" ]; then
	git -c advice.detachedHead=false clone --quiet --depth 1 --branch "$TAG" "https://github.com/$REPO.git" "$dest"
fi

if [ ! -d "$dest/OTClient.app" ]; then
	tmp=$(mktemp -d)
	trap 'rm -rf "$tmp"' EXIT
	curl -fsSL -o "$tmp/release.zip" "https://github.com/$REPO/releases/download/$TAG/otclient-macos-release.zip"
	unzip -q "$tmp/release.zip" -d "$tmp/outer"
	unzip -q "$tmp"/outer/*.zip -d "$tmp/app"
	mv "$tmp/app/OTClient.app" "$dest/"
	xattr -cr "$dest/OTClient.app"
fi

mkdir -p "$dest/data/things/$VERSION"
cp "$assets/Tibia.dat" "$assets/Tibia.spr" "$dest/data/things/$VERSION/"

# one preset server: the login screen then needs only account and password
python3 - "$dest/init.lua" "$host" "$port" "$VERSION" <<'EOF'
import re, sys
path, host, port, version = sys.argv[1:]
src = open(path, encoding="utf-8").read()
servers = ('Servers_init = {\n        ["%s"] = { port = %s, protocol = %s, httpLogin = false }\n    }\nend'
           % (host, port, version))
src, n = re.subn(r"Servers_init = \{\n.*?\n    \}\nend", lambda m: servers, src, count=1, flags=re.S)
if n != 1:
    sys.exit("init.lua: server list not found, set the server by hand in the login screen")
# asset downloads are for clients 12.81 and newer
src = re.sub(r"(clientAssets = \{\s*enabled = )true", r"\1false", src, count=1)
open(path, "w", encoding="utf-8").write(src)
EOF

echo "OTClient $TAG ready for $host:$port (protocol $VERSION): open \"$dest/OTClient.app\""
