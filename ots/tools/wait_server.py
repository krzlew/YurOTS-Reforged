#!/usr/bin/env python3
"""Wait until the server answers a status query. usage: wait_server.py [HOST] [PORT] [SECONDS]

A plain port check is not enough behind Docker: the port forward accepts connections
before the server has loaded the map and started listening.
"""
import socket
import struct
import sys
import time

host = sys.argv[1] if len(sys.argv) > 1 else "127.0.0.1"
port = int(sys.argv[2]) if len(sys.argv) > 2 else 7171
deadline = time.time() + (float(sys.argv[3]) if len(sys.argv) > 3 else 180)
request = b"\xff\xffinfo"
while True:
    try:
        with socket.create_connection((host, port), timeout=3) as s:
            s.sendall(struct.pack("<H", len(request)) + request)
            if s.recv(1):
                break
    except OSError:
        pass
    if time.time() > deadline:
        sys.exit("no status reply from %s:%d" % (host, port))
    time.sleep(1)
