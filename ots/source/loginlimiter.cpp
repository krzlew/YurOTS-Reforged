//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - limit on wrong passwords
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#include "loginlimiter.h"

#include <algorithm>

LoginLimiter g_loginLimiter;
LoginLimiter g_accountLimiter;

void LoginLimiter::configure(int triesPerAccount, int triesPerIp, int seconds)
{
	std::lock_guard<std::mutex> guard(m_lock);
	m_triesPerAccount = triesPerAccount;
	m_triesPerIp = triesPerIp;
	m_window = std::chrono::seconds(std::max(1, seconds));
}

template <typename Map>
void LoginLimiter::purge(Map& entries, Clock::time_point now)
{
	for (typename Map::iterator it = entries.begin(); it != entries.end(); )
	{
		if (now - it->second.start >= m_window)
			it = entries.erase(it);
		else
			++it;
	}
}

template <typename Map, typename K>
LoginLimiter::Entry& LoginLimiter::get(Map& entries, const K& key, Clock::time_point now)
{
	Entry& entry = entries[key];
	if (entry.tries == 0 || now - entry.start >= m_window)
	{
		entry.tries = 0;
		entry.start = now;
	}
	return entry;
}

bool LoginLimiter::begin(uint32_t ip, uint32_t account)
{
	std::lock_guard<std::mutex> guard(m_lock);
	Clock::time_point now = Clock::now();
	if (now - m_lastPurge >= m_window)
	{
		purge(m_accounts, now);
		purge(m_ips, now);
		m_lastPurge = now;
	}

	// the IP first: a blocked IP must not fill m_accounts with new accounts
	Entry& byIp = get(m_ips, ip, now);
	if (m_triesPerIp > 0 && byIp.tries >= m_triesPerIp)
		return false;
	Entry& byAccount = get(m_accounts, Key(ip, account), now);
	if (m_triesPerAccount > 0 && byAccount.tries >= m_triesPerAccount)
		return false;
	++byIp.tries;
	++byAccount.tries;
	return true;
}

void LoginLimiter::success(uint32_t ip, uint32_t account)
{
	std::lock_guard<std::mutex> guard(m_lock);
	std::map<uint32_t, Entry>::iterator byIp = m_ips.find(ip);
	if (byIp != m_ips.end() && byIp->second.tries > 0)
		--byIp->second.tries;
	std::map<Key, Entry>::iterator byAccount = m_accounts.find(Key(ip, account));
	if (byAccount != m_accounts.end() && byAccount->second.tries > 0)
		--byAccount->second.tries;
}
