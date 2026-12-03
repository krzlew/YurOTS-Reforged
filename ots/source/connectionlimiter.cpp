//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - limit on open connections
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#include "connectionlimiter.h"

ConnectionLimiter g_connectionLimiter;

void ConnectionLimiter::configure(int total, int perIp)
{
	std::lock_guard<std::mutex> guard(m_lock);
	m_total = total;
	m_perIp = perIp;
}

bool ConnectionLimiter::acquire(uint32_t ip)
{
	std::lock_guard<std::mutex> guard(m_lock);
	if (m_total > 0 && m_open >= m_total)
		return false;
	std::map<uint32_t, int>::iterator it = m_ips.find(ip);
	if (m_perIp > 0 && it != m_ips.end() && it->second >= m_perIp)
		return false;
	++m_ips[ip];
	++m_open;
	return true;
}

void ConnectionLimiter::release(uint32_t ip)
{
	std::lock_guard<std::mutex> guard(m_lock);
	std::map<uint32_t, int>::iterator it = m_ips.find(ip);
	if (it == m_ips.end())
		return;
	if (--it->second == 0)
		m_ips.erase(it);
	--m_open;
}
