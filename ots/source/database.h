//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - MySQL/MariaDB connection
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __DATABASE_H__
#define __DATABASE_H__

#ifdef __USE_MYSQL__

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <mysql.h>

class DBResult
{
public:
	explicit DBResult(MYSQL_RES* res);
	~DBResult();
	DBResult(const DBResult&) = delete;
	DBResult& operator=(const DBResult&) = delete;

	// move to the next row; false when there are no more rows
	bool next();

	int64_t getInt(const std::string& column) const;
	std::string getString(const std::string& column) const;
	bool isNull(const std::string& column) const;

private:
	int index(const std::string& column) const;

	MYSQL_RES* m_res;
	MYSQL_ROW m_row;
	unsigned long* m_lengths;
	std::map<std::string, int> m_columns;
};

typedef std::unique_ptr<DBResult> DBResultPtr;

// One shared connection, guarded by a recursive mutex. Values are passed into
// queries with escape()/escapeInt() (client-side escaping with the
// connection's character set).
class Database
{
public:
	static Database& instance();

	// connect with sql_host/sql_port/sql_user/sql_pass/sql_db from config.lua
	bool connect();

	bool execute(const std::string& query);
	DBResultPtr storeQuery(const std::string& query);
	uint64_t lastInsertId();

	// returns the value quoted and escaped, ready to put into a query
	std::string escape(const std::string& value);

	bool beginTransaction();
	bool commit();
	bool rollback();

	std::recursive_mutex& getLock() { return m_lock; }

private:
	Database();
	~Database();
	bool reconnect();
	bool runQuery(const std::string& query);

	enum TransactionState { TX_NONE, TX_ACTIVE, TX_BROKEN };

	MYSQL* m_handle;
	bool m_connected;
	// a transaction that lost its connection stays broken until rollback(),
	// so later statements of a half-done save can't run in autocommit mode
	TransactionState m_transaction;
	std::recursive_mutex m_lock;
};

// Holds the database lock and a transaction; rolls back unless commit() was called.
class DBTransaction
{
public:
	DBTransaction();
	~DBTransaction();
	bool begin();
	bool commit();

private:
	std::lock_guard<std::recursive_mutex> m_guard;
	bool m_active;
};

#endif // __USE_MYSQL__

#endif // __DATABASE_H__
