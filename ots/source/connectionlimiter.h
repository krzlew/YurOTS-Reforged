//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - limit on open connections
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __CONNECTIONLIMITER_H
#define __CONNECTIONLIMITER_H

#include <cstdint>
#include <map>
#include <mutex>

// Counts open connections, players in the game included. Every connection has
// its own thread, so without a limit one machine could exhaust the server.
class ConnectionLimiter {
public:
	// 0 turns a limit off
	void configure(int total, int perIp);

	bool acquire(uint32_t ip);	// false = refuse the connection
	void release(uint32_t ip);	// once for every successful acquire()

private:
	std::mutex m_lock;
	std::map<uint32_t, int> m_ips;
	int m_open = 0;
	int m_total = 500;
	int m_perIp = 50;
};

extern ConnectionLimiter g_connectionLimiter;

#endif
