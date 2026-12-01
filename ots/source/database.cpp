//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - MySQL/MariaDB connection
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifdef __USE_MYSQL__

#include "database.h"
#include "luascript.h"

#include <cstdlib>
#include <iostream>
#include <errmsg.h>

extern LuaScript g_config;

//////////////////////////////////////////////////////////////////////
// DBResult

DBResult::DBResult(MYSQL_RES* res) : m_res(res), m_row(NULL), m_lengths(NULL)
{
	unsigned int count = mysql_num_fields(m_res);
	MYSQL_FIELD* fields = mysql_fetch_fields(m_res);
	for (unsigned int i = 0; i < count; ++i)
		m_columns[fields[i].name] = (int)i;
}

DBResult::~DBResult()
{
	mysql_free_result(m_res);
}

bool DBResult::next()
{
	m_row = mysql_fetch_row(m_res);
	m_lengths = m_row ? mysql_fetch_lengths(m_res) : NULL;
	return m_row != NULL;
}

int DBResult::index(const std::string& column) const
{
	std::map<std::string, int>::const_iterator it = m_columns.find(column);
	if (it == m_columns.end())
	{
		std::cout << "Database: no column '" << column << "' in result" << std::endl;
		return -1;
	}
	return it->second;
}

int64_t DBResult::getInt(const std::string& column) const
{
	int i = index(column);
	if (i < 0 || !m_row || !m_row[i])
		return 0;
	return strtoll(m_row[i], NULL, 10);
}

std::string DBResult::getString(const std::string& column) const
{
	int i = index(column);
	if (i < 0 || !m_row || !m_row[i])
		return "";
	return std::string(m_row[i], m_lengths[i]);
}

bool DBResult::isNull(const std::string& column) const
{
	int i = index(column);
	return i < 0 || !m_row || !m_row[i];
}

//////////////////////////////////////////////////////////////////////
// Database

Database& Database::instance()
{
	static Database db;
	return db;
}

Database::Database() : m_handle(NULL), m_connected(false), m_transaction(TX_NONE)
{
}

Database::~Database()
{
	if (m_handle)
		mysql_close(m_handle);
}

bool Database::connect()
{
	std::lock_guard<std::recursive_mutex> guard(m_lock);

	if (m_handle)
		mysql_close(m_handle);

	m_connected = false;
	m_handle = mysql_init(NULL);
	if (!m_handle)
	{
		std::cout << "Database: mysql_init failed" << std::endl;
		return false;
	}

	// players' names and texts come from the 7.6 client as Windows-1252,
	// which MySQL calls latin1
	mysql_options(m_handle, MYSQL_SET_CHARSET_NAME, "latin1");

	std::string host = g_config.getGlobalString("sql_host", "localhost");
	std::string user = g_config.getGlobalString("sql_user", "root");
	std::string pass = g_config.getGlobalString("sql_pass", "");
	std::string db = g_config.getGlobalString("sql_db", "otserv");
	unsigned int port = (unsigned int)atoi(g_config.getGlobalString("sql_port", "3306").c_str());

	if (!mysql_real_connect(m_handle, host.c_str(), user.c_str(), pass.c_str(), db.c_str(), port, NULL, 0))
	{
		std::cout << "Database: cannot connect to " << user << "@" << host << ":" << port << "/" << db
		          << ": " << mysql_error(m_handle) << std::endl;
		return false;
	}

	m_connected = true;
	return true;
}

bool Database::reconnect()
{
	std::cout << "Database: connection lost, reconnecting..." << std::endl;
	return connect();
}

bool Database::runQuery(const std::string& query)
{
	if (m_transaction == TX_BROKEN)
		return false;

	if (!m_connected && !connect())
		return false;

	if (mysql_real_query(m_handle, query.c_str(), (unsigned long)query.size()) == 0)
		return true;

	unsigned int err = mysql_errno(m_handle);
	bool connectionLost = (err == CR_SERVER_GONE_ERROR || err == CR_SERVER_LOST);
	if (connectionLost && m_transaction == TX_ACTIVE)
	{
		// the server rolled the transaction back; don't retry its statements
		std::cout << "Database: connection lost during a transaction" << std::endl;
		m_transaction = TX_BROKEN;
		m_connected = false;
		return false;
	}
	if (connectionLost && reconnect())
	{
		if (mysql_real_query(m_handle, query.c_str(), (unsigned long)query.size()) == 0)
			return true;
	}

	std::cout << "Database: query failed: " << mysql_error(m_handle) << std::endl
	          << "  query: " << query.substr(0, 500) << std::endl;
	return false;
}

bool Database::execute(const std::string& query)
{
	std::lock_guard<std::recursive_mutex> guard(m_lock);
	if (!runQuery(query))
		return false;

	// drain a result set if the statement returned one
	MYSQL_RES* res = mysql_store_result(m_handle);
	if (res)
		mysql_free_result(res);
	return true;
}

DBResultPtr Database::storeQuery(const std::string& query)
{
	std::lock_guard<std::recursive_mutex> guard(m_lock);
	if (!runQuery(query))
		return DBResultPtr();

	MYSQL_RES* res = mysql_store_result(m_handle);
	if (!res)
	{
		if (mysql_field_count(m_handle) != 0)
			std::cout << "Database: cannot read result: " << mysql_error(m_handle) << std::endl;
		return DBResultPtr();
	}
	return DBResultPtr(new DBResult(res));
}

bool Database::beginTransaction()
{
	std::lock_guard<std::recursive_mutex> guard(m_lock);
	m_transaction = TX_NONE;
	if (!execute("START TRANSACTION"))
		return false;
	m_transaction = TX_ACTIVE;
	return true;
}

bool Database::commit()
{
	std::lock_guard<std::recursive_mutex> guard(m_lock);
	bool ok = execute("COMMIT");
	m_transaction = TX_NONE;
	return ok;
}

bool Database::rollback()
{
	std::lock_guard<std::recursive_mutex> guard(m_lock);
	bool ok = true;
	if (m_transaction == TX_ACTIVE)
		ok = execute("ROLLBACK");
	m_transaction = TX_NONE;
	return ok;
}

uint64_t Database::lastInsertId()
{
	std::lock_guard<std::recursive_mutex> guard(m_lock);
	return m_handle ? (uint64_t)mysql_insert_id(m_handle) : 0;
}

std::string Database::escape(const std::string& value)
{
	std::lock_guard<std::recursive_mutex> guard(m_lock);
	if (!m_connected)
		connect();

	std::string buf(value.size() * 2 + 1, '\0');
	unsigned long len = m_handle
		? mysql_real_escape_string(m_handle, &buf[0], value.c_str(), (unsigned long)value.size())
		: 0;
	buf.resize(len);
	return "'" + buf + "'";
}

//////////////////////////////////////////////////////////////////////
// DBTransaction

DBTransaction::DBTransaction() : m_guard(Database::instance().getLock()), m_active(false)
{
}

DBTransaction::~DBTransaction()
{
	if (m_active)
		Database::instance().rollback();
}

bool DBTransaction::begin()
{
	m_active = Database::instance().beginTransaction();
	return m_active;
}

bool DBTransaction::commit()
{
	if (!m_active)
		return false;
	m_active = false;
	return Database::instance().commit();
}

#endif // __USE_MYSQL__
