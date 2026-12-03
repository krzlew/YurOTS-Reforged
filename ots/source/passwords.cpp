//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - account password hashing (plain, md5, sha1 or pbkdf2)
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#include "passwords.h"

#include <algorithm>
#include <cctype>
#include <random>
#include <semaphore>

#include <openssl/evp.h>

namespace {

passwordType_t passwordType = PASSWORD_TYPE_PLAIN;

std::string toHex(const unsigned char* data, size_t size)
{
	static const char digits[] = "0123456789abcdef";
	std::string out;
	for (size_t i = 0; i < size; ++i)
	{
		out += digits[data[i] >> 4];
		out += digits[data[i] & 15];
	}
	return out;
}

std::string digestHex(const EVP_MD* type, const std::string& text)
{
	unsigned char digest[EVP_MAX_MD_SIZE];
	unsigned int size = 0;
	return EVP_Digest(text.data(), text.size(), digest, &size, type, NULL) == 1 ? toHex(digest, size) : "";
}

// PBKDF2-SHA256. MyAAC's encrypt() only gets salt + password in one string, so
// the PBKDF2 salt is its first 10 characters: the account's salt. The website
// does the same, see web/patch_myaac.php.
const int PBKDF2_ROUNDS = 600000;
std::counting_semaphore<2> pbkdf2Slots(2);	// slow on purpose: don't let a login flood take every core

std::string pbkdf2Hex(const std::string& text)
{
	unsigned char digest[32];
	pbkdf2Slots.acquire();
	int ok = PKCS5_PBKDF2_HMAC(text.data(), (int)text.size(), (const unsigned char*)text.data(),
	                           (int)std::min<size_t>(text.size(), 10), PBKDF2_ROUNDS, EVP_sha256(), sizeof(digest), digest);
	pbkdf2Slots.release();
	return ok == 1 ? toHex(digest, sizeof(digest)) : "";
}

std::string lower(std::string text)
{
	std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return (char)std::tolower(c); });
	return text;
}

} // namespace

bool setPasswordType(const std::string& passwordtype, const std::string& md5passwords, bool sql)
{
	std::string type = lower(passwordtype);
	if (type.empty())
		type = md5passwords == "yes" ? "md5" : "plain";

	if (type == "plain" && !sql)
		passwordType = PASSWORD_TYPE_PLAIN;
	else if (type == "md5")
		passwordType = PASSWORD_TYPE_MD5;
	else if (type == "sha1")
		passwordType = PASSWORD_TYPE_SHA1;
	else if (type == "pbkdf2")
		passwordType = PASSWORD_TYPE_PBKDF2;
	else
		return false;
	return true;
}

passwordType_t getPasswordType()
{
	return passwordType;
}

const char* getPasswordTypeName()
{
	switch (passwordType)
	{
		case PASSWORD_TYPE_MD5: return "md5";
		case PASSWORD_TYPE_SHA1: return "sha1";
		case PASSWORD_TYPE_PBKDF2: return "pbkdf2";
		default: return "plain";
	}
}

std::string hashPassword(const std::string& plain, const std::string& salt)
{
	switch (passwordType)
	{
		case PASSWORD_TYPE_MD5: return digestHex(EVP_md5(), salt + plain);
		case PASSWORD_TYPE_SHA1: return digestHex(EVP_sha1(), salt + plain);
		case PASSWORD_TYPE_PBKDF2: return pbkdf2Hex(salt + plain);
		default: return salt + plain;
	}
}

bool passwordTest(const std::string& plain, const std::string& stored, const std::string& salt)
{
	if (passwordType == PASSWORD_TYPE_PLAIN)
		return salt + plain == stored;
	std::string hash = hashPassword(plain, salt);
	return !hash.empty() && hash == lower(stored);
}

std::string newPasswordSalt()
{
	static const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
	std::random_device random;
	std::uniform_int_distribution<int> pick(0, (int)sizeof(chars) - 2);
	std::string salt;
	for (int i = 0; i < 10; ++i)
		salt += chars[pick(random)];
	return salt;
}

bool isPasswordHashed(const std::string& stored)
{
	size_t size = passwordType == PASSWORD_TYPE_MD5 ? 32 : passwordType == PASSWORD_TYPE_SHA1 ? 40
		: passwordType == PASSWORD_TYPE_PBKDF2 ? 64 : 0;
	if (size == 0)
		return true;
	return stored.size() == size && std::all_of(stored.begin(), stored.end(), [](unsigned char c) { return std::isxdigit(c); });
}
