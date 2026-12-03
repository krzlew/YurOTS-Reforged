#!/usr/bin/env python3
"""Check that a running server limits wrong passwords, per account.

usage: login_limit_test.py [HOST] [PORT]   (uses the non-existent account 999)
"""
import struct
import sys

import smoke_login as t

host = sys.argv[1] if len(sys.argv) > 1 else "127.0.0.1"
port = int(sys.argv[2]) if len(sys.argv) > 2 else 7171


def answer(account, password):
    payload = b"\x01\x02" + struct.pack("<H", 760) + b"\x00" * 13 + struct.pack("<I", account) + t.tstr(password)
    with t.connect(host, port) as s:
        s.sendall(t.frame(payload))
        return t.recv_frame(s)


for i in range(10):
    if b"Too many" in answer(999, "wrong"):
        sys.exit("refused too early, at attempt %d" % (i + 1))
if b"Too many" not in answer(999, "wrong"):
    sys.exit("the 11th wrong password was not refused")
if answer(111111, "tibia")[:1] != b"\x14":
    sys.exit("another account from the same IP can't log in")
print("login limit ok")
