#!/usr/bin/env python3
"""Check a running server's connections: many at once, the idle timeout, the
limit per IP and the in-game account maker: refused when it is off (the
default), otherwise limited to ACCOUNTS new accounts per IP.

usage: connection_test.py [HOST] [PORT]   (expects the limits of the default config.lua;
run it last: with the account maker on, afterwards this IP can't make more accounts)
"""
from concurrent.futures import ThreadPoolExecutor
import random
import socket
import string
import sys
import time

import smoke_login as t

PER_IP = 50
ACCOUNTS = 5

host = sys.argv[1] if len(sys.argv) > 1 else "127.0.0.1"
port = int(sys.argv[2]) if len(sys.argv) > 2 else 7171


def closed(s, timeout):
    """True when the server has closed s within the timeout."""
    s.settimeout(timeout)
    try:
        return s.recv(1) == b""
    except socket.timeout:
        return False
    except ConnectionError:
        return True


# the old server took one connection per second: 60 s for this
start = time.time()
with ThreadPoolExecutor(10) as pool:
    list(pool.map(lambda i: t.status(host, port), range(60)))
    list(pool.map(lambda i: t.account_login(host, port, 111111, "tibia"), range(20)))
took = time.time() - start
if took > 20:
    sys.exit("80 connections took %.1f s" % took)
print("80 connections in %.1f s" % took)

# fill the limit, then one more; the first ones must be dropped after 10 s
start = time.time()
idle = [t.connect(host, port) for _ in range(PER_IP)]
time.sleep(1)
if any(closed(s, 0.01) for s in idle):
    sys.exit("refused below the limit of %d connections" % PER_IP)
extra = t.connect(host, port)
if not closed(extra, 3):
    sys.exit("connection %d was not refused" % (PER_IP + 1))
if not all(closed(s, 15) for s in idle):
    sys.exit("idle connections are not dropped")
if time.time() - start < 8:
    sys.exit("idle connections were dropped too early")
for s in idle + [extra]:
    s.close()
time.sleep(0.5)
t.status(host, port)
print("limit per IP and idle timeout ok")

# a player in the game may stay silent longer than that
payload = b"\x0a" + t.struct.pack("<HHB", 2, 760, 0) + t.struct.pack("<I", 111111) + t.tstr("Yurez") + t.tstr("tibia")
with t.connect(host, port) as s:
    s.sendall(t.frame(payload))
    first = t.recv_frame(s)
    if first[0] != 0x0A:
        sys.exit("game login refused: %r" % first[:60])
    s.settimeout(1)
    end = time.time() + 14
    while time.time() < end:
        try:
            if s.recv(65536) == b"":
                sys.exit("a silent player was disconnected")
        except socket.timeout:
            pass
    s.sendall(t.frame(b"\x14"))
    time.sleep(1)
print("silent player stays online")


def create(i):
    name = "Limit " + "".join(random.choices(string.ascii_lowercase, k=8))
    try:
        return t.create_account(host, port, name + ",secret1,1,1")
    except AssertionError as e:
        if "account creator disabled" in str(e):
            return "off"
        if "too many new accounts" not in str(e):
            raise
        return None


with ThreadPoolExecutor(4) as pool:
    made = [a for a in pool.map(create, range(ACCOUNTS + 3)) if a]
if made and all(a == "off" for a in made):
    print("account maker off: every request refused")
else:
    # the smoke test may have made one already
    if "off" in made or not ACCOUNTS - 1 <= len(made) <= ACCOUNTS or len(set(made)) != len(made):
        sys.exit("accounts made: %r" % made)
    print("account limit ok (%d made)" % len(made))
