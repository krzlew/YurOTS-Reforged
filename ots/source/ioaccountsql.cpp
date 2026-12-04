//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - accounts stored in MySQL/MariaDB
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifdef __USE_MYSQL__

#include "ioaccountsql.h"
#include "database.h"
#include "luascript.h"

#include <sstream>

extern LuaScript g_config;

IOAccountSQL::IOAccountSQL()
{
}

Account IOAccountSQL::loadAccount(unsigned long accno)
{
	Account acc;
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());

	std::ostringstream query;
	query << "SELECT password, salt, type, premium_ends_at FROM accounts WHERE id = " << accno;
	DBResultPtr result = db.storeQuery(query.str());
	if (!result || !result->next())
		return acc;

	acc.password = result->getString("password");
	acc.salt = result->getString("salt");
	acc.accType = (int)result->getInt("type");
	acc.premiumEnds = (time_t)result->getInt("premium_ends_at");

	query.str("");
	// characters deleted on the website stay in the table with deleted = 1
	query << "SELECT name FROM players WHERE account_id = " << accno << " AND deleted = 0";
	// war mode: account 1 is public, its hidden normal-mode templates stay out of reach
	if (g_config.WAR_MODE)
		query << " AND hide = 0";
	result = db.storeQuery(query.str());
	if (result)
	{
		while (result->next())
			acc.charList.push_back(result->getString("name"));
	}

	// same order as the XML backend (byte-wise sort)
	acc.charList.sort();
	acc.accnumber = accno;
	return acc;
}

bool IOAccountSQL::getPassword(unsigned long accno, const std::string &name, std::string &password, std::string &salt)
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());

	std::ostringstream query;
	query << "SELECT a.password, a.salt, p.name FROM accounts a JOIN players p ON p.account_id = a.id"
	      << " WHERE a.id = " << accno << " AND p.name = " << db.escape(name) << " AND p.deleted = 0"
	      << (g_config.WAR_MODE ? " AND p.hide = 0" : "");
	DBResultPtr result = db.storeQuery(query.str());
	if (!result || !result->next())
		return false;

	// the XML backend matches the character name case-sensitively
	if (result->getString("name") != name)
		return false;

	password = result->getString("password");
	salt = result->getString("salt");
	return true;
}

bool IOAccountSQL::setPremiumEnds(unsigned long accno, time_t ends)
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());
	return db.execute("UPDATE accounts SET premium_ends_at = " + std::to_string((long long)ends) +
	                  " WHERE id = " + std::to_string(accno));
}

bool IOAccountSQL::accountExists(unsigned long accno)
{
	std::ostringstream query;
	query << "SELECT id FROM accounts WHERE id = " << accno;
	DBResultPtr result = Database::instance().storeQuery(query.str());
	return result && result->next();
}

#ifdef YUR_BUILTIN_AAC
// The character list is not stored here: characters belong to an account
// through players.account_id, written when the player is saved.
bool IOAccountSQL::saveAccount(const Account& account)
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());

	std::ostringstream query;
	query << "INSERT INTO accounts (id, password, salt, type, premium_ends_at) VALUES ("
	      << account.accnumber << ", " << db.escape(account.password) << ", " << db.escape(account.salt) << ", "
	      << account.accType << ", " << (long long)account.premiumEnds << ")"
	      << " ON DUPLICATE KEY UPDATE password = VALUES(password), salt = VALUES(salt), type = VALUES(type),"
	      << " premium_ends_at = VALUES(premium_ends_at)";
	return db.execute(query.str());
}
#endif //YUR_BUILTIN_AAC

#endif // __USE_MYSQL__
