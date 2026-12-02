#include "scheduler.h"


SchedulerTask* makeTask(std::function<void(Game*)> f) {
	return new TSchedulerTask(f);
}

SchedulerTask* makeTask(__int64 ticks, std::function<void(Game*)> f) {
	SchedulerTask* ret = new TSchedulerTask(f);
	//ret->setEventId(0);
	ret->setTicks(ticks);
	return ret;
}
