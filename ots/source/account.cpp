#include <algorithm>
#include <functional>
#include <iostream>

#include "definitions.h"

#include "account.h"

Account::Account()
{
	accnumber = 0;
	accType = 0;
	premiumEnds = 0;
}

int Account::premiumDays() const
{
	time_t left = premiumEnds - time(NULL);
	if (left <= 0)
		return 0;
	long long days = (left + 24*60*60 - 1) / (24*60*60);
	return days > 0xFFFF ? 0xFFFF : (int)days;
}

Account::~Account()
{
	charList.clear();
}
