//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - limit on wrong passwords
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __LOGINLIMITER_H
#define __LOGINLIMITER_H

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <mutex>
#include <utility>

// Counts failed logins per IP and account, and per IP. The limit per IP is the
// loose one: behind some Docker port forwards all players share one address.
class LoginLimiter {
public:
	// 0 turns a limit off
	void configure(int triesPerAccount, int triesPerIp, int seconds);

	// Call before checking a password. Counts the attempt as failed right away,
	// so parallel connections can't exceed the limit; false = refuse.
	bool begin(uint32_t ip, uint32_t account);
	// Call when the password was right: takes the attempt back.
	void success(uint32_t ip, uint32_t account);

private:
	typedef std::chrono::steady_clock Clock;
	typedef std::pair<uint32_t, uint32_t> Key;
	struct Entry {
		int tries = 0;
		Clock::time_point start;
	};

	template <typename Map> void purge(Map& entries, Clock::time_point now);
	template <typename Map, typename K> Entry& get(Map& entries, const K& key, Clock::time_point now);

	std::mutex m_lock;
	std::map<Key, Entry> m_accounts;
	std::map<uint32_t, Entry> m_ips;
	Clock::time_point m_lastPurge;
	int m_triesPerAccount = 10;
	int m_triesPerIp = 100;
	std::chrono::seconds m_window{300};
};

extern LoginLimiter g_loginLimiter;
extern LoginLimiter g_accountLimiter;	// new accounts per IP (built-in account maker)

#endif
