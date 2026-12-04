//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - guilds read from MySQL/MariaDB
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#if defined(__USE_MYSQL__) && defined(YUR_GUILD_SYSTEM)

#include "ioguildsql.h"
#include "database.h"
#include "guilds.h"
#include "luascript.h"
#include "player.h"

#include <cstring>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <vector>

#include <libxml/parser.h>

extern LuaScript g_config;

namespace {

// guild_ranks.level as MyAAC uses it
const int LEVEL_LEADER = 3;
const int LEVEL_VICE = 2;
const int LEVEL_MEMBER = 1;

// rank names of a guild created on the website
const char* defaultRank(int level)
{
	return level == LEVEL_LEADER ? "the Leader" : level == LEVEL_VICE ? "a Vice-Leader" : "a Member";
}

int levelOf(gstat_t status)
{
	return status == GUILD_LEADER ? LEVEL_LEADER : status == GUILD_VICE ? LEVEL_VICE : LEVEL_MEMBER;
}

std::string prop(xmlNodePtr node, const char* name)
{
	std::string out;
	char* value = (char*)xmlGetProp(node, (const xmlChar*)name);
	if (value)
	{
		out = value;
		xmlFree(value);
	}
	return out;
}

struct XmlMember {
	gstat_t status;
	std::string name, rank, nick;
};

} // namespace

void IOGuildSQL::loadPlayerGuild(Player* player)
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());
	DBResultPtr result = db.storeQuery(
		"SELECT g.id, g.name, r.name AS rank_name, r.level, m.nick FROM players p"
		" JOIN guild_membership m ON m.player_id = p.id"
		" JOIN guilds g ON g.id = m.guild_id"
		" JOIN guild_ranks r ON r.id = m.rank_id"
		" WHERE p.name = " + db.escape(player->getName()));
	if (!result || !result->next())
	{
		player->setGuildInfo(GUILD_NONE, 0, "", "", "");
		return;
	}

	int level = (int)result->getInt("level");
	gstat_t status = level >= LEVEL_LEADER ? GUILD_LEADER : level == LEVEL_VICE ? GUILD_VICE : GUILD_MEMBER;
	player->setGuildInfo(status, (unsigned long)result->getInt("id"), result->getString("name"),
	                     result->getString("rank_name"), result->getString("nick"));
}

bool IOGuildSQL::importIfNew()
{
	Database& db = Database::instance();
	{
		std::lock_guard<std::recursive_mutex> guard(db.getLock());
		DBResultPtr result = db.storeQuery("SELECT AUTO_INCREMENT AS next FROM information_schema.TABLES"
		                                   " WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'guilds'");
		if (!result || !result->next())
			return false;
		if (!result->isNull("next") && result->getInt("next") > 1)
			return true;
	}
	if (!std::filesystem::exists(g_config.getGlobalString("datadir") + "guilds.xml"))
		return true;
	int imported = 0;
	bool ok = importXml(imported);
	if (imported)
		std::cout << "\nCopied " << imported << " guilds from guilds.xml to the database...";
	return ok;
}

bool IOGuildSQL::importXml(int& imported)
{
	imported = 0;
	std::string file = g_config.getGlobalString("datadir") + "guilds.xml";
	xmlDocPtr doc = xmlParseFile(file.c_str());
	xmlNodePtr root = doc ? xmlDocGetRootElement(doc) : NULL;
	if (!root || xmlStrcmp(root->name, (const xmlChar*)"guilds"))
	{
		if (doc)
			xmlFreeDoc(doc);
		std::cout << "cannot read " << file << std::endl;
		return false;
	}

	std::vector<std::pair<std::string, std::vector<XmlMember>>> guilds;
	for (xmlNodePtr guildNode = root->children; guildNode; guildNode = guildNode->next)
	{
		if (strcmp((const char*)guildNode->name, "guild") != 0)
			continue;
		std::vector<XmlMember> members;
		for (xmlNodePtr node = guildNode->children; node; node = node->next)
		{
			if (strcmp((const char*)node->name, "member") != 0)
				continue;
			XmlMember m;
			m.status = (gstat_t)atoi(prop(node, "status").c_str());
			m.name = prop(node, "name");
			m.rank = prop(node, "rank");
			m.nick = xmlHasProp(node, (const xmlChar*)"nick") ? prop(node, "nick") : prop(node, "title");	// old
			members.push_back(m);
		}
		guilds.push_back(std::make_pair(prop(guildNode, "name"), members));
	}
	xmlFreeDoc(doc);

	Database& db = Database::instance();
	bool ok = true;
	std::string now = std::to_string((long long)std::time(NULL));
	for (const auto& guild : guilds)
	{
		DBTransaction transaction;
		if (!transaction.begin())
			return false;

		// player ids; members that are no character are left out
		std::map<std::string, long long> ids;
		for (const XmlMember& m : guild.second)
		{
			DBResultPtr result = db.storeQuery("SELECT id FROM players WHERE name = " + db.escape(m.name) + " AND deleted = 0");
			if (result && result->next())
				ids[m.name] = result->getInt("id");
			else
				std::cout << "guild " << guild.first << ": " << m.name << " is not a character, left out" << std::endl;
		}

		// the owner is the leader, or else the highest member
		long long owner = 0;
		for (int status = GUILD_LEADER; status >= GUILD_MEMBER && !owner; --status)
			for (const XmlMember& m : guild.second)
				if (m.status == status && ids.count(m.name) && !owner)
					owner = ids[m.name];
		if (!owner)
		{
			std::cout << "guild " << guild.first << " has no members, not imported" << std::endl;
			continue;
		}

		// importing again replaces the guild
		std::string name = db.escape(guild.first);
		DBResultPtr old = db.storeQuery("SELECT id FROM guilds WHERE name = " + name);
		if (old && old->next())
		{
			std::string oldId = std::to_string(old->getInt("id"));
			if (!db.execute("DELETE FROM guild_membership WHERE guild_id = " + oldId) ||
			    !db.execute("DELETE FROM guild_invites WHERE guild_id = " + oldId) ||
			    !db.execute("DELETE FROM guild_ranks WHERE guild_id = " + oldId) ||
			    !db.execute("DELETE FROM guilds WHERE id = " + oldId))
			{
				ok = false;
				continue;
			}
		}
		if (!db.execute("INSERT INTO guilds (name, ownerid, creationdata) VALUES (" + name + "," +
		                std::to_string(owner) + "," + now + ")"))
		{
			ok = false;
			continue;
		}
		std::string guildId = std::to_string(db.lastInsertId());

		// one rank per rank name and level; every level gets at least one
		std::map<std::pair<int, std::string>, long long> ranks;
		std::set<int> levels;
		for (const XmlMember& m : guild.second)
		{
			if (m.status >= GUILD_MEMBER && ids.count(m.name))
				ranks[std::make_pair(levelOf(m.status), m.rank.empty() ? defaultRank(levelOf(m.status)) : m.rank)] = 0;
		}
		for (const auto& rank : ranks)
			levels.insert(rank.first.first);
		for (int level : {LEVEL_LEADER, LEVEL_VICE, LEVEL_MEMBER})
			if (!levels.count(level))
				ranks[std::make_pair(level, std::string(defaultRank(level)))] = 0;

		bool failed = false;
		for (auto& rank : ranks)
		{
			if (!db.execute("INSERT INTO guild_ranks (guild_id, name, level) VALUES (" + guildId + "," +
			                db.escape(rank.first.second) + "," + std::to_string(rank.first.first) + ")"))
			{
				failed = true;
				break;
			}
			rank.second = (long long)db.lastInsertId();
		}

		for (const XmlMember& m : guild.second)
		{
			if (failed || !ids.count(m.name))
				continue;
			std::string playerId = std::to_string(ids[m.name]);
			if (m.status == GUILD_INVITED)
				failed = !db.execute("INSERT IGNORE INTO guild_invites (player_id, guild_id, date) VALUES (" +
				                     playerId + "," + guildId + "," + now + ")");
			else if (m.status >= GUILD_MEMBER)
			{
				int level = levelOf(m.status);
				long long rankId = ranks[std::make_pair(level, m.rank.empty() ? defaultRank(level) : m.rank)];
				std::string nick = m.nick.substr(0, 15);	// guild_membership.nick is 15
				nick.erase(nick.find_last_not_of(' ') + 1);
				failed = !db.execute("REPLACE INTO guild_membership (player_id, guild_id, rank_id, nick) VALUES (" +
				                     playerId + "," + guildId + "," + std::to_string(rankId) + "," +
				                     db.escape(nick) + ")");
			}
		}

		if (failed || !transaction.commit())
			ok = false;
		else
			++imported;
	}
	return ok;
}

#endif
