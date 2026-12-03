#!/usr/bin/env python3
"""Print the SQL that sets an account's password (passwordtype = "pbkdf2").

usage: hash_password.py ACCOUNT      (asks for the password)
"""
import getpass
import hashlib
import secrets
import string
import sys


def pbkdf2(salt, password):
    """Same as ots/source/passwords.cpp and web/patch_myaac.php."""
    text = (salt + password).encode("latin-1")
    return hashlib.pbkdf2_hmac("sha256", text, text[:10], 600000).hex()


if __name__ == "__main__":
    account = int(sys.argv[1])
    salt = "".join(secrets.choice(string.ascii_letters + string.digits) for _ in range(10))
    print("UPDATE accounts SET salt = '%s', password = '%s' WHERE id = %d;"
          % (salt, pbkdf2(salt, getpass.getpass()), account))
