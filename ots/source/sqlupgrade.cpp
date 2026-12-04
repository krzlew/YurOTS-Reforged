//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - bring an older database up to date
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifdef __USE_MYSQL__

#include "sqlupgrade.h"
#include "database.h"

#include <iostream>

namespace {

bool hasColumn(Database& db, const std::string& table, const std::string& column)
{
	DBResultPtr result = db.storeQuery("SELECT 1 FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = DATABASE()"
	                                   " AND TABLE_NAME = " + db.escape(table) + " AND COLUMN_NAME = " + db.escape(column));
	return result && result->next();
}

// 0.11.0: premium belongs to the account (accounts.premium_ends_at, which MyAAC
// reads) instead of each character's online time (players.premticks). The
// account gets the most premium time any of its characters had left; premdays
// was only what the character list showed. MyAAC reads premium_ends_at only
// when there is no lastday column, so that goes too.
bool accountPremium(Database& db)
{
	if (!hasColumn(db, "accounts", "premium_ends_at"))
	{
		std::cout << "\nMoving premium time to the accounts...";
		if (!db.execute("ALTER TABLE accounts ADD COLUMN premium_ends_at INT UNSIGNED NOT NULL DEFAULT 0 AFTER type"))
			return false;
		if (hasColumn(db, "players", "premticks") &&
		    !db.execute("UPDATE accounts a JOIN (SELECT account_id, MAX(premticks) AS ticks FROM players"
		                " WHERE deleted = 0 GROUP BY account_id) p ON p.account_id = a.id"
		                " SET a.premium_ends_at = UNIX_TIMESTAMP() + p.ticks DIV 1000 WHERE p.ticks > 0"))
			return false;
	}
	const char* old[][2] = {{"accounts", "lastday"}, {"accounts", "premdays"}, {"players", "premticks"}};
	for (const auto& column : old)
	{
		if (hasColumn(db, column[0], column[1]) &&
		    !db.execute(std::string("ALTER TABLE ") + column[0] + " DROP COLUMN " + column[1]))
			return false;
	}
	return true;
}

} // namespace

bool upgradeDatabase()
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());
	return accountPremium(db);
}

#endif // __USE_MYSQL__
