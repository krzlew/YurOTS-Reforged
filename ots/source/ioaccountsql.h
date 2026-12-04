//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - accounts stored in MySQL/MariaDB
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __IOACCOUNTSQL_H
#define __IOACCOUNTSQL_H

#ifdef __USE_MYSQL__

#include <string>
#include "ioaccount.h"

class IOAccountSQL : protected IOAccount {
  public:
	virtual const char* getSourceDescription(){return "Account source: SQL";};
	virtual Account loadAccount(unsigned long accno);
#ifdef YUR_BUILTIN_AAC
	virtual bool saveAccount(const Account& account);
#endif //YUR_BUILTIN_AAC
	virtual bool getPassword(unsigned long accno, const std::string &name, std::string &password, std::string &salt);
	virtual bool accountExists(unsigned long accno);
	virtual bool setPremiumEnds(unsigned long accno, time_t ends);
	IOAccountSQL();
	virtual ~IOAccountSQL(){};
};

#endif // __USE_MYSQL__

#endif
