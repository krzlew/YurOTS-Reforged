#!/usr/bin/env python3
"""End-to-end test of the website and the game server together.

1. Creates an account with a character on the website (MyAAC).
2. Logs in to the game with them (ots/tools/smoke_login.py) and casts a spell.
3. Checks the website's character page shows the character.

usage: e2e_test.py [--url http://localhost:8080] [--host 127.0.0.1] [--port 7171]
"""
import argparse
import html
import http.cookiejar
import os
import random
import re
import subprocess
import sys
import urllib.parse
import urllib.request

SMOKE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ots", "tools", "smoke_login.py")


def text_of(page):
    page = re.sub(r"<(script|style)\b.*?</\1>", " ", page, flags=re.S)
    return re.sub(r"\s+", " ", html.unescape(re.sub(r"<[^>]+>", " ", page)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--url", default="http://localhost:8080")
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=7171)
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
    page = request("index.php/account/create", {
        "csrf_token": token.group(1),
        "save": "1",
        "account": account,
        "email": "tester%s@example.com" % account,
        "password": password,
        "password_confirm": password,
        "country": "pl",
        "name": name,
        "sex": "1",
        "vocation": "1",
        "town": "1",
        "accept_rules": "true",
    })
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
    if name not in page or "Sorcerer" not in page:
        sys.exit("character page does not show %s: %s" % (name, page[:600]))
    print("website: character page shows %s" % name)


if __name__ == "__main__":
    main()
