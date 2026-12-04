//////////////////////////////////////////////////////////////////////
// OpenTibia - an opensource roleplaying game
//////////////////////////////////////////////////////////////////////
// Base class for the Account Loader/Saver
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


#ifndef __IOACCOUNT_H
#define __IOACCOUNT_H

#include <string>

#include "account.h"

/** Baseclass for all Player-Loaders */
class IOAccount {
  public:
	static IOAccount* instance();
	/** Get a textual description of what source is used
	  * \returns Name of the source*/
	virtual const char* getSourceDescription(){return "Account source: NULL";};
	virtual Account loadAccount(unsigned long accno);

#ifdef YUR_BUILTIN_AAC
	virtual bool saveAccount(const Account& account);
#endif //YUR_BUILTIN_AAC
	
	// sets when the account's premium ends (all its characters)
	virtual bool setPremiumEnds(unsigned long accno, time_t ends);

	virtual bool getPassword(unsigned long accno, const std::string &name, std::string &password, std::string &salt);
	virtual bool accountExists(unsigned long accno);

  protected:
	IOAccount(){};
	virtual ~IOAccount(){};
	static IOAccount* _instance;
};

#endif
