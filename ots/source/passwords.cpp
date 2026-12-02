//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - account password hashing (plain, md5 or sha1)
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#include "passwords.h"
#include "md5.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <random>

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

std::string md5Hex(const std::string& text)
{
	MD5_CTX ctx;
	MD5Init(&ctx, 0);
	MD5Update(&ctx, (const unsigned char*)text.data(), (unsigned int)text.size());
	MD5Final(&ctx);
	return toHex(ctx.digest, 16);
}

uint32_t rotl(uint32_t value, int bits)
{
	return (value << bits) | (value >> (32 - bits));
}

// SHA-1 (FIPS 180-4)
std::string sha1Hex(const std::string& text)
{
	uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};

	std::string msg = text;
	uint64_t bits = (uint64_t)text.size() * 8;
	msg += (char)0x80;
	while (msg.size() % 64 != 56)
		msg += (char)0;
	for (int i = 7; i >= 0; --i)
		msg += (char)((bits >> (i * 8)) & 0xFF);

	for (size_t chunk = 0; chunk < msg.size(); chunk += 64)
	{
		uint32_t w[80];
		for (int i = 0; i < 16; ++i)
		{
			const unsigned char* p = (const unsigned char*)msg.data() + chunk + i * 4;
			w[i] = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
		}
		for (int i = 16; i < 80; ++i)
			w[i] = rotl(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

		uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
		for (int i = 0; i < 80; ++i)
		{
			uint32_t f, k;
			if (i < 20)      { f = (b & c) | (~b & d);          k = 0x5A827999; }
			else if (i < 40) { f = b ^ c ^ d;                   k = 0x6ED9EBA1; }
			else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
			else             { f = b ^ c ^ d;                   k = 0xCA62C1D6; }
			uint32_t temp = rotl(a, 5) + f + e + k + w[i];
			e = d; d = c; c = rotl(b, 30); b = a; a = temp;
		}
		h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
	}

	unsigned char digest[20];
	for (int i = 0; i < 5; ++i)
	{
		digest[i * 4] = (unsigned char)(h[i] >> 24);
		digest[i * 4 + 1] = (unsigned char)(h[i] >> 16);
		digest[i * 4 + 2] = (unsigned char)(h[i] >> 8);
		digest[i * 4 + 3] = (unsigned char)h[i];
	}
	return toHex(digest, 20);
}

std::string lower(std::string text)
{
	std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return (char)std::tolower(c); });
	return text;
}

} // namespace

bool setPasswordType(const std::string& passwordtype, const std::string& md5passwords)
{
	std::string type = lower(passwordtype);
	if (type.empty())
		type = md5passwords == "yes" ? "md5" : "plain";

	if (type == "plain")
		passwordType = PASSWORD_TYPE_PLAIN;
	else if (type == "md5")
		passwordType = PASSWORD_TYPE_MD5;
	else if (type == "sha1")
		passwordType = PASSWORD_TYPE_SHA1;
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
		default: return "plain";
	}
}

std::string hashPassword(const std::string& plain, const std::string& salt)
{
	switch (passwordType)
	{
		case PASSWORD_TYPE_MD5: return md5Hex(salt + plain);
		case PASSWORD_TYPE_SHA1: return sha1Hex(salt + plain);
		default: return salt + plain;
	}
}

bool passwordTest(const std::string& plain, const std::string& stored, const std::string& salt)
{
	if (passwordType == PASSWORD_TYPE_PLAIN)
		return salt + plain == stored;
	return hashPassword(plain, salt) == lower(stored);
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
	size_t size = passwordType == PASSWORD_TYPE_MD5 ? 32 : passwordType == PASSWORD_TYPE_SHA1 ? 40 : 0;
	if (size == 0)
		return true;
	return stored.size() == size && std::all_of(stored.begin(), stored.end(), [](unsigned char c) { return std::isxdigit(c); });
}
