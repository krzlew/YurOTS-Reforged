#!/usr/bin/env python3
"""Smoke test for a running YurOTS server (Tibia 7.6 protocol, no encryption).

Steps: status query, account login (character list), game login, logout.
Exit code 0 when every step passes.

usage: smoke_login.py [--host H] [--port P] [--account N] [--password PW] [--character NAME]
                      [--say TEXT] [--use-slot N] [--expect-look TEXT]
                      [--expect-text TEXT] [--refuse-text TEXT]
       smoke_login.py --create "Name,password,sex,vocation"   (built-in account maker, then log in)
"""
import argparse
import socket
import struct
import sys
import time


def frame(payload: bytes) -> bytes:
    return struct.pack("<H", len(payload)) + payload


def tstr(s: str) -> bytes:
    b = s.encode("latin-1")
    return struct.pack("<H", len(b)) + b


def recv_exact(sock, n):
    buf = b""
    while len(buf) < n:
        chunk = sock.recv(n - len(buf))
        if not chunk:
            raise ConnectionError("connection closed after %d of %d bytes" % (len(buf), n))
        buf += chunk
    return buf


def recv_frame(sock) -> bytes:
    (size,) = struct.unpack("<H", recv_exact(sock, 2))
    return recv_exact(sock, size)


class Reader:
    def __init__(self, data):
        self.data, self.pos = data, 0

    def u8(self):
        v = self.data[self.pos]
        self.pos += 1
        return v

    def u16(self):
        (v,) = struct.unpack_from("<H", self.data, self.pos)
        self.pos += 2
        return v

    def u32(self):
        (v,) = struct.unpack_from("<I", self.data, self.pos)
        self.pos += 4
        return v

    def str(self):
        n = self.u16()
        s = self.data[self.pos:self.pos + n].decode("latin-1")
        self.pos += n
        return s


def connect(host, port):
    s = socket.create_connection((host, port), timeout=10)
    s.settimeout(10)
    return s


def status(host, port):
    with connect(host, port) as s:
        s.sendall(frame(b"\xff\xff" + b"info"))
        data = b""
        while True:
            chunk = s.recv(4096)
            if not chunk:
                break
            data += chunk
    text = data.decode("latin-1", "replace")
    if "<tsqp" not in text:
        raise AssertionError("unexpected status reply: %r" % text[:200])
    return text


def create_account(host, port, request):
    with connect(host, port) as s:
        s.sendall(frame(b"\xac\xff" + request.encode("latin-1")))
        reply = Reader(recv_frame(s)).str()
    prefix = "Your account number is "
    if not reply.startswith(prefix):
        raise AssertionError("account maker: " + reply)
    return int(reply[len(prefix):])


def account_login(host, port, account, password):
    # 0x01 = login protocol, 0x02 = client OS, then version 760 and 12 bytes of file signatures
    payload = b"\x01\x02" + struct.pack("<H", 760) + b"\x00" * 13 + struct.pack("<I", account) + tstr(password)
    with connect(host, port) as s:
        s.sendall(frame(payload))
        r = Reader(recv_frame(s))
    chars = []
    while r.pos < len(r.data):
        op = r.u8()
        if op == 0x0A:
            raise AssertionError("login refused: " + r.str())
        if op == 0x14:
            r.str()  # motd
        elif op == 0x64:
            for _ in range(r.u8()):
                name, world, ip, port_ = r.str(), r.str(), r.u32(), r.u16()
                chars.append((name, world, socket.inet_ntoa(struct.pack("<I", ip)), port_))
            r.u16()  # premium days
        else:
            raise AssertionError("unexpected opcode 0x%02x in login reply" % op)
    if not chars:
        raise AssertionError("empty character list")
    return chars


def game_login(host, port, account, password, character, say=(), use_slot=None, expect_look=None,
               expect_text=(), refuse_text=(), say_fast=False):
    # 0x0A = game protocol; then OS (u16), version, GM flag, account, name, password
    payload = (b"\x0a" + struct.pack("<HHB", 2, 760, 0) + struct.pack("<I", account)
               + tstr(character) + tstr(password))
    with connect(host, port) as s:
        s.sendall(frame(payload))
        first = recv_frame(s)
        if first[0] in (0x14, 0x16):
            raise AssertionError("game login refused: " + Reader(first[1:]).str())
        if first[0] != 0x0A:
            raise AssertionError("unexpected first game opcode 0x%02x" % first[0])
        player_id = struct.unpack_from("<I", first, 1)[0]
        # the self-info and the map description (0x64) arrive in the first frames
        seen_map = 0x64 in first[:16] or b"\x64" in first
        deadline = time.time() + 5
        while not seen_map and time.time() < deadline:
            seen_map = b"\x64" in recv_frame(s)
        if not seen_map:
            raise AssertionError("no map description received")
        heard = b""  # what the server sent while we were talking
        s.settimeout(0.3)
        for n, text in enumerate(say):  # say something: 0x96, type 0x01 (say), text
            s.sendall(frame(b"\x96\x01" + tstr(text)))
            if say_fast and n < len(say) - 1:
                continue  # the next one goes out at once, while still exhausted
            deadline = time.time() + 2.5  # spells are exhausted for 2 s
            while time.time() < deadline:
                try:
                    heard += recv_frame(s)
                except socket.timeout:
                    pass
        s.settimeout(10)
        for text in expect_text:
            if text.encode("latin-1") not in heard:
                raise AssertionError("the server never sent %r" % text)
        for text in refuse_text:
            if text.encode("latin-1") in heard:
                raise AssertionError("the server sent %r" % text)
        if use_slot is not None:
            # client item id as sent in the inventory packet (0x78 slot id)
            marker = b"\x78" + bytes([use_slot])
            if marker not in first:
                raise AssertionError("no item in inventory slot %d" % use_slot)
            client_id = struct.unpack_from("<H", first, first.index(marker) + 2)[0]
            # use item: position (0xFFFF, slot, 0), item id, stackpos, index
            s.sendall(frame(b"\x82" + struct.pack("<HHBHBB", 0xFFFF, use_slot, 0, client_id, 0, 0)))
            time.sleep(1)
        if expect_look is not None:
            # look at our own tile (0x8C: position, item id, stackpos); the map
            # description after the login header (0x64 at byte 8) gives the position
            if first[8] != 0x64:
                raise AssertionError("no position after the login header")
            x, y, z = struct.unpack_from("<HHB", first, 9)
            s.settimeout(0.5)
            try:  # drop what is queued, so the reply is easy to find
                while recv_frame(s):
                    pass
            except (socket.timeout, ConnectionError):
                pass
            s.settimeout(10)
            s.sendall(frame(b"\x8c" + struct.pack("<HHBHB", x, y, z, 0x63, 1)))
            text, deadline = None, time.time() + 5
            while text is None and time.time() < deadline:
                data = recv_frame(s)
                i = data.find(b"\xb4")
                while i >= 0 and text is None:
                    try:
                        candidate = Reader(data[i + 2:]).str()
                        if candidate.startswith("You see"):
                            text = candidate
                    except (IndexError, struct.error):
                        pass
                    i = data.find(b"\xb4", i + 1)
            if text is None:
                raise AssertionError("no reply to looking at ourselves")
            print("look: " + text)
            if expect_look not in text:
                raise AssertionError("look text has no %r: %r" % (expect_look, text))
        s.settimeout(0.5)
        try:  # drain whatever the server sent meanwhile
            while recv_frame(s):
                pass
        except (socket.timeout, ConnectionError):
            pass
        s.settimeout(10)
        s.sendall(frame(b"\x14"))  # logout
        time.sleep(1)
    return player_id, len(first)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=7171)
    ap.add_argument("--account", type=int, default=111111)
    ap.add_argument("--password", default="tibia")
    ap.add_argument("--character", default="Yurez")
    ap.add_argument("--create", metavar="NAME,PASS,SEX,VOC")
    ap.add_argument("--say", action="append", default=[], help="text to say after login (repeatable)")
    ap.add_argument("--say-fast", action="store_true",
                    help="send the --say texts back to back, without waiting out the exhaustion")
    ap.add_argument("--use-slot", type=int, help="use the item in this inventory slot (1-10)")
    ap.add_argument("--expect-look", metavar="TEXT", help="look at the character; the description must contain TEXT")
    ap.add_argument("--expect-text", action="append", default=[], metavar="TEXT",
                    help="after the --say texts, the server must have sent TEXT (repeatable)")
    ap.add_argument("--refuse-text", action="append", default=[], metavar="TEXT",
                    help="after the --say texts, the server must not have sent TEXT (repeatable)")
    a = ap.parse_args()

    try:
        status(a.host, a.port)
        print("status ok")
        if a.create:
            a.account = create_account(a.host, a.port, a.create)
            a.character, a.password = a.create.split(",")[:2]
            print("account created:", a.account)
        chars = account_login(a.host, a.port, a.account, a.password)
        print("account login ok:", ", ".join("%s @ %s:%d" % (c[0], c[2], c[3]) for c in chars))
        pid, size = game_login(a.host, a.port, a.account, a.password, a.character, a.say, a.use_slot,
                               a.expect_look, a.expect_text, a.refuse_text, a.say_fast)
        print("game login ok: %s (id %d, first frame %d bytes), logged out" % (a.character, pid, size))
    except Exception as e:  # noqa: BLE001 - report any failure as a test failure
        print("FAIL:", e)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
