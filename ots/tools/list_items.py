#!/usr/bin/env python3
"""Write the item list (server id, client id, group, name) from items.otb as TSV.

usage: list_items.py [data dir] > ../docs/items.tsv   (run from ots/)

items.otb names runes by their conjuring words; the rune names come from spells.xml.
"""
import re
import struct
import sys

GROUPS = ["", "ground", "container", "weapon", "ammunition", "armor", "rune",
          "teleport", "magic field", "writeable", "key", "splash", "fluid"]


def otb_items(path):
    """Yield the raw item nodes (children of the root node), with escapes removed."""
    raw = open(path, "rb").read()[4:]
    stack, i = [], 0
    while i < len(raw):
        b = raw[i]
        if b == 0xFE:
            stack.append(bytearray())
        elif b == 0xFF:
            node = stack.pop()
            if len(stack) == 1:
                yield bytes(node)
        else:
            if b == 0xFD:
                i += 1
                b = raw[i]
            if stack:
                stack[-1].append(b)
        i += 1


def main():
    datadir = (sys.argv[1] if len(sys.argv) > 1 else "data").rstrip("/") + "/"
    spells = open(datadir + "spells/spells.xml", encoding="latin-1").read()
    runes = {int(i): n for n, i in re.findall(r'<rune\s+name="([^"]+)"\s+id="(\d+)"', spells)}

    print("id\tclient id\tgroup\tname")
    for node in otb_items(datadir + "items/items.otb"):
        group, pos = node[0], 5  # group byte, 4 flag bytes, then attributes
        sid = cid = None
        name = ""
        while pos + 3 <= len(node):
            attr = node[pos]
            (size,) = struct.unpack_from("<H", node, pos + 1)
            data = node[pos + 3:pos + 3 + size]
            pos += 3 + size
            if attr == 0x10:
                (sid,) = struct.unpack("<H", data)
            elif attr == 0x11:
                (cid,) = struct.unpack("<H", data)
            elif attr == 0x12:
                name = data.decode("latin-1").rstrip("\0")
        if sid is None:
            continue
        if sid in runes:
            name = "%s rune (%s)" % (runes[sid].lower(), name) if name else runes[sid].lower() + " rune"
        print("%d\t%s\t%s\t%s" % (sid, cid if cid is not None else "", GROUPS[group] if group < len(GROUPS) else "", name))


if __name__ == "__main__":
    main()
