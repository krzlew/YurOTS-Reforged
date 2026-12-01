//////////////////////////////////////////////////////////////////////
// OpenTibia - an opensource roleplaying game
//////////////////////////////////////////////////////////////////////
// 
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software Foundation,
// Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
//////////////////////////////////////////////////////////////////////


#ifndef __OTTHREAD_H__
#define __OTTHREAD_H__

#include "definitions.h"
#include "logger.h"

#include <list>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>

// Thread helpers. The OTSYS_* names are kept from the original pthread/Win32
// layer; they are now backed by the C++ standard library.

typedef std::recursive_mutex OTSYS_THREAD_LOCKVAR;
typedef std::condition_variable_any OTSYS_THREAD_SIGNALVAR;

#define OTSYS_THREAD_TIMEOUT ETIMEDOUT

inline void OTSYS_CREATE_THREAD(void *(*func)(void*), void *arg)
{
	std::thread(func, arg).detach();
}

inline void OTSYS_THREAD_LOCKVARINIT(OTSYS_THREAD_LOCKVAR&) {}
inline void OTSYS_THREAD_LOCKVARRELEASE(OTSYS_THREAD_LOCKVAR&) {}
inline void OTSYS_THREAD_SIGNALVARINIT(OTSYS_THREAD_SIGNALVAR&) {}

#define OTSYS_THREAD_LOCK(a, b)          (a).lock();
#define OTSYS_THREAD_UNLOCK(a, b)        (a).unlock();
#define OTSYS_THREAD_UNLOCK_PTR(a, b)    (a)->unlock();
#define OTSYS_THREAD_SIGNAL_SEND(a)      (a).notify_one();

inline void OTSYS_SLEEP(int t)
{
	std::this_thread::sleep_for(std::chrono::milliseconds(t));
}

// wall clock in milliseconds since the epoch (used for timestamps and scheduling)
inline __int64 OTSYS_TIME()
{
	return std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::system_clock::now().time_since_epoch()).count();
}

// lock must be held (once) by the caller; returns 0 when signalled
inline int OTSYS_THREAD_WAITSIGNAL(OTSYS_THREAD_SIGNALVAR& signal, OTSYS_THREAD_LOCKVAR& lock)
{
	signal.wait(lock);
	return 0;
}

// waits until signalled or until the absolute time 'cycle' (OTSYS_TIME() scale);
// returns OTSYS_THREAD_TIMEOUT on timeout, 0 when signalled
inline int OTSYS_THREAD_WAITSIGNAL_TIMED(OTSYS_THREAD_SIGNALVAR& signal, OTSYS_THREAD_LOCKVAR& lock, __int64 cycle)
{
	std::chrono::system_clock::time_point until{std::chrono::milliseconds(cycle)};
	if (signal.wait_until(lock, until) == std::cv_status::timeout)
		return OTSYS_THREAD_TIMEOUT;
	return 0;
}

#ifndef SOCKET
#define SOCKET int
#endif

#ifndef closesocket
#define closesocket close
#endif

class OTSYS_THREAD_LOCK_CLASS{
public:
	inline OTSYS_THREAD_LOCK_CLASS(OTSYS_THREAD_LOCKVAR &a){
		mutex = &a;
		OTSYS_THREAD_LOCK(a, NULL)
	};

	inline OTSYS_THREAD_LOCK_CLASS(OTSYS_THREAD_LOCKVAR &a, const char* s){
		mutex = &a;
		OTSYS_THREAD_LOCK(a, NULL)
	}

	inline ~OTSYS_THREAD_LOCK_CLASS(){
		OTSYS_THREAD_UNLOCK_PTR(mutex, NULL)
	};

	OTSYS_THREAD_LOCKVAR *mutex;
};

#endif // #ifndef __OTTHREAD_H__
