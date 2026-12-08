#!/usr/bin/env python3
"""End-to-end test of the website and the game server together.

1. Creates an account with a (female) character on the website (MyAAC).
2. Logs in to the game with them (ots/tools/smoke_login.py) and casts a spell.
3. Checks the website's character page shows the character.
   The sign-up needs the proof of work (web/pow-guard.php); without it, it is refused.
4. Founds a guild on the website and checks the game shows the character in it,
   then deletes the guild.
   With --guild-master (a Guild Master next to where new characters start):
   founds a guild through the NPC and checks the website lists it; invites a
   second character on the website, joins and leaves in the game, joins again,
   is kicked in the game, and checks the website after each step.
5. Deletes the character on the website and checks the game refuses it.
6. Checks the Houses page lists the server's houses (from the database).

The Guilds step needs core.guild_need_premium off (the test account is free).

usage: e2e_test.py [--url http://localhost:8080] [--host 127.0.0.1] [--port 7171] [--guild-master]
"""
import argparse
import hashlib
import html
import json
import http.cookiejar
import os
import random
import re
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request

SMOKE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ots", "tools", "smoke_login.py")


def text_of(page):
    page = re.sub(r"<(script|style)\b.*?</\1>", " ", page, flags=re.S)
    return re.sub(r"\s+", " ", html.unescape(re.sub(r"<[^>]+>", " ", page)))


def solve_pow(page):
    """The sign-up proof of work (web/pow-guard.php), as the browser solves it."""
    m = re.search(r"window\.YUROTS_POW = (\{.*?\});", page)
    if not m:
        sys.exit("create account: no proof-of-work challenge on the form")
    pow_ = json.loads(m.group(1))
    limit = 1 << (256 - pow_["bits"])
    nonce = 0
    while int.from_bytes(hashlib.sha256(("%s:%d" % (pow_["challenge"], nonce)).encode()).digest(), "big") >= limit:
        nonce += 1
    return {"pow_challenge": pow_["challenge"], "pow_nonce": str(nonce)}


def guilds_in_game(a, request, csrf, rnd, account, password, name):
    """Guilds managed through the Guild Master in SQL mode, seen on the website."""

    def talk(character, *texts, look=None):
        args = [sys.executable, SMOKE, "--host", a.host, "--port", str(a.port), "--account", account,
                "--password", password, "--character", character]
        for text in ("hi",) + texts:
            args += ["--say", text]
        if look:
            args += ["--expect-look", look]
        if subprocess.run(args).returncode != 0:
            sys.exit("%s talking to the Guild Master (%s) failed" % (character, ", ".join(texts)))

    def guild_page(guild):
        return text_of(request("index.php/guilds?" + urllib.parse.urlencode({"action": "show", "guild": guild})))

    # found in the game: the founder sees it at once, the website lists it
    guild = "Clan " + "".join(rnd.choice("bdfgklmnprstvz") + rnd.choice("aeiou") for _ in range(3)).capitalize()
    talk(name, "found", guild, "yes", look="You are the Leader of %s." % guild)
    if name not in guild_page(guild):
        sys.exit("the website does not list guild %s founded in the game: %s" % (guild, guild_page(guild)[:600]))
    print("game: founded guild %s, the website lists it" % guild)

    # a second character, invited on the website, joins in the game
    member = "Member " + "".join(rnd.choice("bdfgklmnprstvz") + rnd.choice("aeiou") for _ in range(3)).capitalize()
    form = request("index.php/account/characters/create")
    page = text_of(request("index.php/account/characters/create", {
        "csrf_token": csrf(form), "save": "1", "name": member, "sex": "1", "vocation": "4", "town": "1"}))
    if member not in page or "Errors" in page:
        sys.exit("creating character %s failed: %s" % (member, page[:600]))
    def invite_and_join():
        invite = "index.php/guilds?" + urllib.parse.urlencode({"action": "invite", "guild": guild})
        page = text_of(request(invite, {"csrf_token": csrf(request(invite)), "todo": "save", "name": member}))
        if "has been invited" not in page:
            sys.exit("inviting %s on the website failed: %s" % (member, page[:600]))
        talk(member, "join", "yes", look="You are a Member of %s." % guild)
        if member not in guild_page(guild):
            sys.exit("the website does not list %s, who joined %s in the game" % (member, guild))
        print("game: %s joined %s after a website invite, the website lists them" % (member, guild))

    invite_and_join()

    # left in the game
    talk(member, "leave", "yes")
    if member in guild_page(guild):
        sys.exit("the website still lists %s, who left %s in the game" % (member, guild))
    print("game: %s left %s, the website no longer lists them" % (member, guild))

    invite_and_join()

    # kicked in the game
    talk(name, "kick", member, "yes")
    if member in guild_page(guild):
        sys.exit("the website still lists %s, kicked from %s in the game" % (member, guild))
    print("game: kicked %s from %s, the website no longer lists them" % (member, guild))

    # the character can't be deleted while it owns a guild
    form = request("index.php/guilds?" + urllib.parse.urlencode({"action": "delete_guild", "guild": guild}))
    page = text_of(request("index.php/guilds?" + urllib.parse.urlencode({"action": "delete_guild", "guild": guild}),
                           {"csrf_token": csrf(form), "todo": "save"}))
    if "has been deleted" not in page:
        sys.exit("deleting guild %s failed: %s" % (guild, page[:600]))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--url", default="http://localhost:8080")
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=7171)
    ap.add_argument("--guild-master", action="store_true", help="a Guild Master stands next to new characters")
    a = ap.parse_args()

    base = a.url.rstrip("/") + "/"
    opener = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()))

    def request(path, data=None):
        body = urllib.parse.urlencode(data).encode() if data is not None else None
        with opener.open(base + path, body, timeout=60) as response:
            return response.read().decode("utf-8", "replace")

    rnd = random.Random()
    account = str(rnd.randint(1000000, 9999999))
    password = "Pw%06d" % rnd.randint(0, 999999)
    # MyAAC wants vowels in every word of a name
    name = "Tester " + "".join(rnd.choice("bdfgklmnprstvz") + rnd.choice("aeiou") for _ in range(3)).capitalize()

    form = request("index.php/account/create")
    token = re.search(r'name="csrf_token"\s+value="([^"]+)"', form) or re.search(r'value="([^"]+)"\s+name="csrf_token"', form)
    if not token:
        sys.exit("create account: no csrf_token in the form")
    fields = {
        "csrf_token": token.group(1),
        "save": "1",
        "account": account,
        "email": "tester%s@example.com" % account,
        "password": password,
        "password_confirm": password,
        "country": "pl",
        "name": name,
        "sex": "0",
        "vocation": "1",
        "town": "1",
        "accept_rules": "true",
    }
    # without the proof of work the website refuses the sign-up
    try:
        request("index.php/account/create", fields)
        sys.exit("create account: accepted without the proof of work")
    except urllib.error.HTTPError as e:
        if e.code != 400:
            raise
    page = request("index.php/account/create", dict(fields, **solve_pow(form)))
    text = text_of(page)
    if "Errors Have Occurred" in text or "error" in text.lower() and "has been created" not in text:
        m = re.search(r"Errors Have Occurred:(.{0,400})", text)
        sys.exit("create account failed: " + (m.group(1) if m else text[:600]))
    print("website: created account %s with character %s" % (account, name))

    result = subprocess.run([sys.executable, SMOKE, "--host", a.host, "--port", str(a.port), "--account", account,
                             "--password", password, "--character", name, "--say", "exura"])
    if result.returncode != 0:
        sys.exit("game login with the website account failed")

    page = text_of(request("index.php/characters/" + urllib.parse.quote(name)))
    if name not in page or "Sorcerer" not in page or "female" not in page.lower():
        sys.exit("character page does not show %s as a female Sorcerer: %s" % (name, page[:600]))
    print("website: character page shows %s" % name)

    def csrf(page):
        m = re.search(r'name="csrf_token"\s+value="([^"]+)"', page) or re.search(r'value="([^"]+)"\s+name="csrf_token"', page)
        if not m:
            sys.exit("no csrf_token on the page")
        return m.group(1)

    # log in on the website (unless account creation already did)
    manage = request("index.php/account/manage")
    if 'name="account_login"' in manage and account not in text_of(manage):
        manage = request("index.php/account/manage", {"csrf_token": csrf(manage), "account_login": account,
                                                       "password_login": password})
    manage = text_of(manage)
    if account not in manage or name not in manage:
        sys.exit("account management page does not show the account: " + manage[:600])
    print("website: logged in, account management page works")

    # guilds: founded on the website, read by the game at login
    guild = "Guild " + "".join(rnd.choice("bdfgklmnprstvz") + rnd.choice("aeiou") for _ in range(3)).capitalize()
    form = request("index.php/guilds?action=create")
    page = text_of(request("index.php/guilds?action=create", {
        "csrf_token": csrf(form), "todo": "save", "guild": guild, "name": name}))
    if "Errors" in page or guild not in page:
        sys.exit("founding guild %s failed: %s" % (guild, page[:600]))
    page = text_of(request("index.php/guilds?" + urllib.parse.urlencode({"action": "show", "guild": guild})))
    if name not in page:
        sys.exit("guild page does not list %s: %s" % (name, page[:600]))
    page = text_of(request("index.php/characters/" + urllib.parse.quote(name)))
    if guild not in page:
        sys.exit("character page does not show guild %s: %s" % (guild, page[:600]))
    print("website: founded guild %s" % guild)
    result = subprocess.run([sys.executable, SMOKE, "--host", a.host, "--port", str(a.port), "--account", account,
                             "--password", password, "--character", name,
                             "--expect-look", "You are the Leader of %s." % guild])
    if result.returncode != 0:
        sys.exit("the game does not show %s as the leader of %s" % (name, guild))
    print("game: %s is the leader of %s" % (name, guild))
    form = request("index.php/guilds?" + urllib.parse.urlencode({"action": "delete_guild", "guild": guild}))
    page = text_of(request("index.php/guilds?" + urllib.parse.urlencode({"action": "delete_guild", "guild": guild}),
                           {"csrf_token": csrf(form), "todo": "save"}))
    if "has been deleted" not in page:
        sys.exit("deleting guild %s failed: %s" % (guild, page[:600]))
    print("website: deleted guild %s" % guild)

    if a.guild_master:
        guilds_in_game(a, request, csrf, rnd, account, password, name)

    # delete the character on the website
    form = request("index.php/account/characters/delete")
    page = text_of(request("index.php/account/characters/delete", {
        "csrf_token": csrf(form), "deletecharactersave": "1", "delete_name": name, "delete_password": password}))
    if "has been deleted" not in page:
        sys.exit("deleting the character failed: " + page[:600])
    result = subprocess.run([sys.executable, SMOKE, "--host", a.host, "--port", str(a.port), "--account", account,
                             "--password", password, "--character", name], capture_output=True, text=True)
    if result.returncode == 0:
        sys.exit("the game still lets the deleted character log in:\n" + result.stdout)
    print("game: deleted character refused")

    # houses: the server writes them to the database at --import-xml / first start
    if 'index.php/houses"' not in request(""):
        sys.exit("the menu has no Houses link")
    page = text_of(request("index.php/houses", {"town": "1", "state": "", "order": "", "type": ""}))
    if not re.search(r"Small Street I 6 \d+ gold", page):
        sys.exit("houses list does not show Small Street I (size 6): " + page[:600])
    page = text_of(request("index.php/houses?" + urllib.parse.urlencode({"name": "Small Street I"})))
    if "size of 6" not in page:
        sys.exit("house page does not show the size of Small Street I: " + page[:600])
    print("website: houses page lists the houses")


if __name__ == "__main__":
    main()
