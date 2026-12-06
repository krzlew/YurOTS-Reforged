#!/usr/bin/env python3
"""Make a copy of the Tibia 7.6 client that logs in to a local server.

    python3 -I ots/tools/patch_client.py Tibia.exe Tibia-local.exe [--host 127.0.0.1]

The client has its login servers' host names built in. This replaces each of
them with --host (127.0.0.1 by default, or for example a LAN address) in a
copy of the client; the original is left alone. 7.6 sends the login without
encryption, so there is no RSA key to change (that came with 7.7).

For development only: use your own copy of the client. The project doesn't
ship client files.
"""
import argparse
import pathlib
import re
import sys

# login host names in 7.x clients, each stored as a NUL-terminated string
HOSTS = re.compile(rb"(?<![\w.-])(?:login\d*|tibia\d*|server\d*|test)\.(?:tibia|cipsoft)[\w.-]*\.(?:com|de)(?=\0)")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("client", type=pathlib.Path, help="the original Tibia.exe (7.6)")
    parser.add_argument("output", type=pathlib.Path, help="where to write the patched copy")
    parser.add_argument("--host", default="127.0.0.1", help="address to log in to (default 127.0.0.1)")
    args = parser.parse_args()

    if args.output.exists() and args.output.resolve() == args.client.resolve():
        sys.exit("refusing to overwrite the original client")
    host = args.host.encode("ascii")

    data = args.client.read_bytes()
    found = sorted(set(HOSTS.findall(data)))
    if not found:
        sys.exit("no login host names found: not a 7.x client, packed, or already patched")

    for name in found:
        # the new name must fit in the old one's space; the rest is padded with NULs
        if len(host) > len(name):
            sys.exit("--host %s is longer than %s, the space it has to fit in" % (args.host, name.decode()))
        count = data.count(name + b"\0")
        data = data.replace(name + b"\0", host.ljust(len(name), b"\0") + b"\0")
        print("%s -> %s (%d)" % (name.decode(), args.host, count))

    args.output.write_bytes(data)
    print("wrote", args.output)


if __name__ == "__main__":
    main()
