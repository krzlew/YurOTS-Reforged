#!/usr/bin/env python3
"""Build tools/war_gear.html, the war-mode equipment generator.

usage: make_war_gear.py [data dir]   (run from ots/, writes tools/war_gear.html)

The page is a single offline file: it embeds the items a character can carry
(name, slot, attack, defence, armor, rune magic level ... from items.otb, charges
and duration from items.xml), the level gains from config.lua and the current
war templates (data/war/players/*.xml). It writes new template files.
"""
import json
import os
import re
import struct
import sys
import xml.etree.ElementTree as ET

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from list_items import GROUPS, otb_items  # noqa: E402

FLAG_PICKUPABLE = 32
FLAG_STACKABLE = 128
# ITEM_ATTR_* in source/itemloader.h
ATTR_SERVERID, ATTR_NAME, ATTR_SLOT, ATTR_MAXITEMS, ATTR_WEIGHT = 0x10, 0x12, 0x15, 0x16, 0x17
ATTR_WEAPON, ATTR_AMU, ATTR_ARMOR, ATTR_MAGLEVEL = 0x18, 0x19, 0x1A, 0x1B
ATTR_WEAPON2, ATTR_AMU2, ATTR_ARMOR2 = 0x26, 0x27, 0x28
# slotsOTB_t
OTB_SLOTS = {1: "head", 2: "body", 3: "legs", 4: "backpack", 6: "twohand", 7: "feet", 8: "amulet", 9: "ring"}
WEAPON_TYPES = ["", "sword", "club", "axe", "shield", "distance", "magic", "ammunition"]


def read_items(datadir):
    spells = open(datadir + "spells/spells.xml", encoding="latin-1").read()
    runes = {int(i): n.lower() for n, i in re.findall(r'<rune\s+name="([^"]+)"\s+id="(\d+)"', spells)}
    extra = {}
    for item in ET.parse(datadir + "items/items.xml").getroot().iter("item"):
        sid = int(item.get("id"))
        for key in ("charges", "time"):
            if item.get(key):
                extra.setdefault(sid, {})[key] = int(item.get(key))

    items = []
    for node in otb_items(datadir + "items/items.otb"):
        group = node[0]
        (flags,) = struct.unpack_from("<I", node, 1)
        item = {"group": GROUPS[group] if group < len(GROUPS) else ""}
        pos = 5
        while pos + 3 <= len(node):
            attr = node[pos]
            (size,) = struct.unpack_from("<H", node, pos + 1)
            data = node[pos + 3:pos + 3 + size]
            pos += 3 + size
            if attr == ATTR_SERVERID:
                (item["id"],) = struct.unpack("<H", data)
            elif attr == ATTR_NAME:
                item["name"] = data.decode("latin-1").rstrip("\0")
            elif attr == ATTR_SLOT:
                (slot,) = struct.unpack("<H", data)
                if slot in OTB_SLOTS:
                    item["slot"] = OTB_SLOTS[slot]
            elif attr == ATTR_MAXITEMS:
                (item["capacity"],) = struct.unpack("<H", data)
            elif attr in (ATTR_WEAPON, ATTR_WEAPON2) and len(data) == 5:
                wtype, _amu, _shoot, attack, defence = data
                item["type"] = WEAPON_TYPES[wtype] if wtype < len(WEAPON_TYPES) else ""
                item["attack"], item["defence"] = attack, defence
            elif attr in (ATTR_AMU, ATTR_AMU2) and len(data) == 3:
                item["type"] = "ammunition"
                item["attack"] = data[2]
            elif attr in (ATTR_ARMOR, ATTR_ARMOR2) and len(data) >= 2:
                (item["armor"],) = struct.unpack_from("<H", data)
            elif attr == ATTR_MAGLEVEL:
                (item["maglevel"],) = struct.unpack("<H", data)
        if "id" not in item or not item.get("name"):
            continue
        if not (flags & FLAG_PICKUPABLE) and item["group"] not in ("container", "weapon", "ammunition", "armor", "rune", "fluid"):
            continue
        if item["id"] in runes:
            name = runes[item["id"]]
            item["name"] = name if name.endswith(" rune") else name + " rune"
        if flags & FLAG_STACKABLE:
            item["stackable"] = 1
        item.update(extra.get(item["id"], {}))
        if not item["group"]:
            del item["group"]
        items.append(item)
    items.sort(key=lambda i: (i["name"].lower(), i["id"]))
    return items


def read_gains(config):
    text = open(config, encoding="latin-1").read()
    gains = {}
    for key in ("hpgain", "managain", "capgain"):
        m = re.search(r'^%s\s*=\s*\{([^}]*)\}' % key, text, re.M)
        gains[key] = [int(v) for v in re.findall(r'"(\d+)"', m.group(1))]
    return gains


def item_tree(node):
    out = {"id": int(node.get("id"))}
    if node.get("count"):
        out["count"] = int(node.get("count"))
    inside = node.find("inside")
    if inside is not None:
        out["inside"] = [item_tree(i) for i in inside.findall("item")]
    return out


def read_templates(datadir):
    chars = []
    folder = datadir + "war/players/"
    for name in sorted(os.listdir(folder)):
        if not name.endswith(".xml"):
            continue
        root = ET.parse(folder + name).getroot()
        if root.get("account") != "1":  # the war characters; GM Yurez is on 111111
            continue
        look = root.find("look")
        char = {
            "file": name,
            "name": root.get("name"),
            "voc": int(root.get("voc")),
            "sex": int(root.get("sex", "1")),
            "level": int(root.get("level")),
            "maglevel": int(root.get("maglevel")),
            "promoted": root.get("promoted") == "1",
            "temple": [int(root.find("temple").get(k)) for k in "xyz"],
            "look": [int(look.get(k)) for k in ("type", "head", "body", "legs", "feet")],
            "skills": [int(s.get("level")) for s in sorted(root.find("skills"), key=lambda s: int(s.get("skillid")))],
            "slots": {},
        }
        for slot in root.find("inventory"):
            char["slots"][slot.get("slotid")] = item_tree(slot.find("item"))
        chars.append(char)
    chars.sort(key=lambda c: -c["voc"])  # knight, paladin, druid, sorcerer
    return chars


def main():
    datadir = (sys.argv[1] if len(sys.argv) > 1 else "data").rstrip("/") + "/"
    here = os.path.dirname(os.path.abspath(__file__))
    data = {
        "items": read_items(datadir),
        "gains": read_gains(os.path.join(datadir, "..", "config.lua")),
        "templates": read_templates(datadir),
    }
    page = open(os.path.join(here, "war_gear.template.html"), encoding="utf-8").read()
    blob = json.dumps(data, separators=(",", ":")).replace("</", "<\\/")
    out = os.path.join(here, "war_gear.html")
    open(out, "w", encoding="utf-8").write(page.replace("/*DATA*/null", blob))
    print("wrote %s (%d items, %d templates)" % (out, len(data["items"]), len(data["templates"])))


if __name__ == "__main__":
    main()
