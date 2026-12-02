#!/usr/bin/env python3
"""Runs the MyAAC installer over HTTP, without a browser.

The web container must allow your IP to install (MYAAC_INSTALL_IPS in .env).

usage: install.py [--url http://localhost:8080] --account 1234567 --password PW --email ADDR
                  [--player-name NAME] [--site-url URL]

Creates the website admin account (a game account too) with one character.
"""
import argparse
import http.cookiejar
import re
import sys
import urllib.parse
import urllib.request


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--url", default="http://localhost:8080")
    ap.add_argument("--site-url", help="public address of the website (default: --url)")
    ap.add_argument("--account", required=True, help="admin account number")
    ap.add_argument("--password", required=True)
    ap.add_argument("--email", required=True)
    ap.add_argument("--player-name", default="Admin")
    ap.add_argument("--timezone", default="Europe/Warsaw")
    a = ap.parse_args()

    base = a.url.rstrip("/") + "/"
    opener = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()))

    def request(path, data=None):
        body = urllib.parse.urlencode(data).encode() if data is not None else None
        with opener.open(base + path, body, timeout=300) as response:
            return response.read().decode("utf-8", "replace")

    def check(page, step):
        for pattern in (r'class="alert alert-danger"[^>]*>(.*?)</div>', r"Fatal error[^<]*(.*?)<"):
            m = re.search(pattern, page, re.S)
            if m:
                sys.exit("%s: %s" % (step, re.sub(r"<[^>]+>|\s+", " ", m.group(1)).strip()))
        if "installation_disabled" in page or "is disabled" in page:
            sys.exit("%s: the installer is closed for this IP (set MYAAC_INSTALL_IPS)" % step)

    check(request("install/?step=welcome"), "welcome")
    for step, data in [
        ("license", {"lang": "en"}),
        ("requirements", {}),
        ("config", {}),
        ("database", {
            "vars[site_url]": a.site_url or base,
            "vars[server_path]": "/srv/yurots",
            "vars[date_timezone]": a.timezone,
            "vars[client]": "760",
            "vars[usage]": "0",
        }),
    ]:
        data["step"] = step
        check(request("install/", data), step)
    page = request("install/tools/5-database.php")
    check(page, "database schema")

    page = request("install/", {
        "step": "finish",
        "vars[email]": a.email,
        "vars[account_id]": a.account,
        "vars[password]": a.password,
        "vars[password_confirm]": a.password,
        "vars[player_name]": a.player_name,
    })
    check(page, "admin")
    page = request("install/tools/7-finish.php")
    check(page, "finish")
    if "install.lock" in page or "Congratulations" in page or "successfully" in page.lower():
        print("MyAAC installed")
    else:
        print(re.sub(r"<[^>]+>|\s+", " ", page)[-500:])
        sys.exit("finish: unexpected answer")


if __name__ == "__main__":
    main()
