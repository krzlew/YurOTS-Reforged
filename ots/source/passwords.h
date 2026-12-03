//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - account password hashing (plain, md5, sha1 or pbkdf2)
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __PASSWORDS_H
#define __PASSWORDS_H

#include <string>

enum passwordType_t {
	PASSWORD_TYPE_PLAIN,
	PASSWORD_TYPE_MD5,
	PASSWORD_TYPE_SHA1,
	PASSWORD_TYPE_PBKDF2,
};

// Reads passwordtype (plain/md5/sha1/pbkdf2, or the old md5passwords = "yes") from
// config.lua. Returns false for an unknown type, or for plain in SQL mode.
bool setPasswordType(const std::string& passwordtype, const std::string& md5passwords, bool sql);
passwordType_t getPasswordType();
const char* getPasswordTypeName();

// The value to store for a password typed by a player: salt + password, as
// plain text or hashed (lowercase hex), the way MyAAC stores it when the
// accounts table has a salt column.
std::string hashPassword(const std::string& plain, const std::string& salt = "");

// Does a typed password match the stored value? Hex hashes compare case-insensitively.
bool passwordTest(const std::string& plain, const std::string& stored, const std::string& salt = "");

// A new random salt (10 letters and digits, like MyAAC's).
std::string newPasswordSalt();

// Is the stored value already a hash of the configured type (hex of the right length)?
bool isPasswordHashed(const std::string& stored);

#endif
