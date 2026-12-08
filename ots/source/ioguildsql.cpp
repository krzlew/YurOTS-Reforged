//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - guilds in MySQL/MariaDB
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

#include <cctype>
#include <cstdlib>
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

namespace {

// MyAAC setting (myaac_settings, plugin 'core'), or its default when unset or
// when there is no website table
std::string websiteSetting(const std::string& key, const std::string& fallback)
{
	Database& db = Database::instance();
	DBResultPtr table = db.storeQuery("SELECT 1 FROM information_schema.TABLES"
	                                  " WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'myaac_settings'");
	if (!table || !table->next())
		return fallback;
	DBResultPtr result = db.storeQuery("SELECT value FROM myaac_settings WHERE name = 'core' AND `key` = " + db.escape(key));
	if (!result || !result->next() || result->isNull("value"))
		return fallback;
	return result->getString("value");
}

bool isTrue(const std::string& value)
{
	return value == "true" || value == "1";
}

// MyAAC Validator::guildName and guildNick: letters, digits, '-' and spaces,
// with 3 letters or spaces in a row
bool validGuildText(const std::string& text)
{
	if (text.find_first_not_of("qwertyuiopasdfghjklzxcvbnmQWERTYUIOPASDFGHJKLZXCVBNM0123456789- ") != std::string::npos)
		return false;
	int run = 0;
	for (char c : text)
	{
		run = (isalpha((unsigned char)c) || c == ' ') ? run + 1 : 0;
		if (run >= 3)
			return true;
	}
	return false;
}

struct Member {
	long long player = 0;	// players.id, 0 when no such character
	std::string name;	// as in the database
	long long guild = 0;	// 0 when in no guild
	std::string guildName;
	int level = 0;
	bool owner = false;
};

Member member(const std::string& name)
{
	Database& db = Database::instance();
	Member m;
	DBResultPtr result = db.storeQuery("SELECT id, name FROM players WHERE name = " + db.escape(name) + " AND deleted = 0");
	if (!result || !result->next())
		return m;
	m.player = result->getInt("id");
	m.name = result->getString("name");
	result = db.storeQuery("SELECT g.id, g.name, g.ownerid, r.level FROM guild_membership m"
	                       " JOIN guilds g ON g.id = m.guild_id JOIN guild_ranks r ON r.id = m.rank_id"
	                       " WHERE m.player_id = " + std::to_string(m.player));
	if (result && result->next())
	{
		m.guild = result->getInt("id");
		m.guildName = result->getString("name");
		m.level = (int)result->getInt("level");
		m.owner = result->getInt("ownerid") == m.player;
	}
	return m;
}

// the first rank of the guild at that level, 0 if none
long long rankAt(long long guild, int level)
{
	Database& db = Database::instance();
	DBResultPtr result = db.storeQuery("SELECT id FROM guild_ranks WHERE guild_id = " + std::to_string(guild) +
	                                   " AND level = " + std::to_string(level) + " ORDER BY id LIMIT 1");
	return result && result->next() ? result->getInt("id") : 0;
}

// the highest (or lowest) rank of the guild, as MyAAC's pass leadership takes it
long long rankEnd(long long guild, bool highest)
{
	Database& db = Database::instance();
	DBResultPtr result = db.storeQuery("SELECT id FROM guild_ranks WHERE guild_id = " + std::to_string(guild) +
	                                   " ORDER BY level " + (highest ? "DESC" : "ASC") + " LIMIT 1");
	return result && result->next() ? result->getInt("id") : 0;
}

const std::string FAILED = "Sorry, something went wrong. Try again later.";

} // namespace

GuildOfPlayer IOGuildSQL::playerGuild(const std::string& name)
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());
	GuildOfPlayer out;
	Member m = member(name);
	if (!m.player)
		return out;
	out.guild = m.guildName;
	out.level = m.level;
	out.owner = m.owner;
	DBResultPtr result = db.storeQuery("SELECT g.name FROM guild_invites i JOIN guilds g ON g.id = i.guild_id"
	                                   " WHERE i.player_id = " + std::to_string(m.player) + " ORDER BY g.name");
	while (result && result->next())
		out.invites.push_back(result->getString("name"));
	return out;
}

std::string IOGuildSQL::guildAction(const std::string& action, Player* actor, const std::string& arg,
                                    bool check, std::vector<std::string>& changed)
{
	if (g_config.WAR_MODE)	// nothing is saved there; the website hides guilds too
		return "Guilds are closed in this world.";

	Database& db = Database::instance();
	DBTransaction transaction;	// holds the lock while checking, too
	if (!check && !transaction.begin())
		return FAILED;

	Member me = member(actor->getName());
	if (!me.player)
		return FAILED;
	std::string myId = std::to_string(me.player);
	std::string guildId = std::to_string(me.guild);
	std::string now = std::to_string((long long)std::time(NULL));

	if (action == "found")
	{
		if (me.guild)
			return "Sorry, you are a member of a guild.";
		int needLevel = atoi(websiteSetting("guild_need_level", "1").c_str());
		if (actor->getLevel() < needLevel)
			return "Sorry, you need level " + std::to_string(needLevel) + " to found a guild.";
		if (isTrue(websiteSetting("guild_need_premium", "true")) && !actor->isPremium())
			return "Sorry, you need a premium account to found a guild.";
		if (arg.empty())
			return "";
		if (arg.length() > 30)
			return "Sorry, guild name cannot be longer than 30 characters.";
		if (!validGuildText(arg))
			return "Sorry, a guild name can have letters, digits, spaces and '-', with 3 letters in a row.";
		DBResultPtr taken = db.storeQuery("SELECT id FROM guilds WHERE name = " + db.escape(arg));
		if (taken && taken->next())
			return "Sorry, there is already a guild with that name.";
		if (check)
			return "";

		std::string description = websiteSetting("guild_description_default", "New guild. Leader must edit this text :)");
		if (!db.execute("INSERT INTO guilds (name, ownerid, creationdata, description) VALUES (" + db.escape(arg) + "," +
		                myId + "," + now + "," + db.escape(description) + ")"))
			return FAILED;
		std::string newId = std::to_string(db.lastInsertId());
		long long leaderRank = 0;
		for (int level : {LEVEL_LEADER, LEVEL_VICE, LEVEL_MEMBER})
		{
			if (!db.execute("INSERT INTO guild_ranks (guild_id, name, level) VALUES (" + newId + "," +
			                db.escape(defaultRank(level)) + "," + std::to_string(level) + ")"))
				return FAILED;
			if (level == LEVEL_LEADER)
				leaderRank = (long long)db.lastInsertId();
		}
		if (!db.execute("INSERT INTO guild_membership (player_id, guild_id, rank_id, nick) VALUES (" + myId + "," +
		                newId + "," + std::to_string(leaderRank) + ",'')"))
			return FAILED;
		changed.push_back(me.name);
	}

	else if (action == "join")
	{
		if (me.guild)
			return "Sorry, you are a member of a guild.";
		GuildOfPlayer mine = playerGuild(me.name);
		if (mine.invites.empty())
			return "Sorry, you are not invited to any guild.";
		std::string name = arg;
		if (name.empty())
		{
			if (mine.invites.size() > 1)
				return "";	// the NPC asks which one
			name = mine.invites[0];
		}
		DBResultPtr invite = db.storeQuery("SELECT g.id FROM guild_invites i JOIN guilds g ON g.id = i.guild_id"
		                                   " WHERE i.player_id = " + myId + " AND g.name = " + db.escape(name));
		if (!invite || !invite->next())
			return "Sorry, you are not invited to " + name + ".";
		if (check)
			return "";

		long long guild = invite->getInt("id");
		long long rank = rankAt(guild, LEVEL_MEMBER);
		if (!rank)	// as MyAAC does when the guild has no member rank
		{
			if (!db.execute("INSERT INTO guild_ranks (guild_id, name, level) VALUES (" + std::to_string(guild) +
			                ",'New Members'," + std::to_string(LEVEL_MEMBER) + ")"))
				return FAILED;
			rank = (long long)db.lastInsertId();
		}
		if (!db.execute("INSERT INTO guild_membership (player_id, guild_id, rank_id, nick) VALUES (" + myId + "," +
		                std::to_string(guild) + "," + std::to_string(rank) + ",'')") ||
		    !db.execute("DELETE FROM guild_invites WHERE player_id = " + myId + " AND guild_id = " + std::to_string(guild)))
			return FAILED;
		changed.push_back(me.name);
	}

	else if (action == "leave")
	{
		if (!me.guild)
			return "You are not in a guild.";
		if (me.owner)
			return "You own " + me.guildName + ". Pass the leadership to another member first (say pass).";
		if (check)
			return "";
		if (!db.execute("DELETE FROM guild_membership WHERE player_id = " + myId))
			return FAILED;
		changed.push_back(me.name);
	}

	else if (action == "nick")
	{
		if (!me.guild)
			return "You are not in a guild.";
		if (arg.length() > 15)
			return "Sorry, nick cannot be longer than 15 characters.";
		if (!arg.empty() && !validGuildText(arg))
			return "Sorry, a nick can have letters, digits, spaces and '-', with 3 letters in a row.";
		if (check)
			return "";
		if (!db.execute("UPDATE guild_membership SET nick = " + db.escape(arg) + " WHERE player_id = " + myId))
			return FAILED;
		changed.push_back(me.name);
	}

	else if (action == "invite" || action == "kick" || action == "pass" || action == "vice" || action == "member")
	{
		// who may do it
		if (action == "invite" && !(me.owner || me.level >= LEVEL_VICE))
			return "Sorry, only leaders and vice-leaders can invite players to a guild.";
		if (action == "kick" && !(me.owner || me.level >= LEVEL_LEADER))
			return "Sorry, only leaders can kick players from a guild.";
		if (action == "pass" && !me.owner)
			return "Sorry, only the owner of a guild can pass the leadership.";
		if ((action == "vice" || action == "member") && !(me.owner || me.level >= LEVEL_LEADER))
			return "Sorry, only leaders can change ranks.";
		if (arg.empty())
			return "";

		// whom
		Member target = member(arg);
		if (!target.player)
			return "Sorry, there is no character named " + arg + ".";
		std::string targetId = std::to_string(target.player);
		if (target.player == me.player)
			return action == "kick" ? "To leave your guild say leave." : action == "pass" ? "You own the guild already."
			     : action == "invite" ? "You are in the guild already." : "To pass the leadership say pass.";

		if (action == "invite")
		{
			if (target.guild == me.guild)
				return target.name + " is in your guild already.";
			if (target.guild)
				return "Sorry, " + target.name + " is in another guild.";
			DBResultPtr invited = db.storeQuery("SELECT 1 FROM guild_invites WHERE player_id = " + targetId +
			                                    " AND guild_id = " + guildId);
			if (invited && invited->next())
				return target.name + " is invited already.";
			if (check)
				return "";
			if (!db.execute("INSERT INTO guild_invites (player_id, guild_id, date) VALUES (" + targetId + "," +
			                guildId + "," + now + ")"))
				return FAILED;
		}
		else
		{
			if (target.guild != me.guild)
				return "Sorry, " + target.name + " is not in your guild.";
			if (action == "kick")
			{
				if (target.owner)
					return "Sorry, the owner of a guild cannot be kicked.";
				if (!me.owner && target.level >= me.level)
					return "Sorry, you can kick only players of a lower rank.";
				if (check)
					return "";
				if (!db.execute("DELETE FROM guild_membership WHERE player_id = " + targetId))
					return FAILED;
			}
			else if (action == "pass")
			{
				long long high = rankEnd(me.guild, true), low = rankEnd(me.guild, false);
				if (!high || !low)
					return FAILED;
				if (check)
					return "";
				if (!db.execute("UPDATE guild_membership SET rank_id = " + std::to_string(high) + " WHERE player_id = " + targetId) ||
				    !db.execute("UPDATE guild_membership SET rank_id = " + std::to_string(low) + " WHERE player_id = " + myId) ||
				    !db.execute("UPDATE guilds SET ownerid = " + targetId + " WHERE id = " + guildId))
					return FAILED;
				changed.push_back(me.name);
			}
			else	// vice, member
			{
				int level = action == "vice" ? LEVEL_VICE : LEVEL_MEMBER;
				if (target.owner)
					return "Sorry, the rank of the owner cannot be changed.";
				if (!me.owner && target.level >= me.level)
					return "Sorry, you can change only the ranks of players below you.";
				if (target.level == level)
					return target.name + (level == LEVEL_VICE ? " is a vice-leader already." : " is a regular member already.");
				long long rank = rankAt(me.guild, level);
				if (!rank)
					return std::string("Sorry, your guild has no ") + (level == LEVEL_VICE ? "vice-leader" : "member") +
					       " rank. Add one on the website.";
				if (check)
					return "";
				if (!db.execute("UPDATE guild_membership SET rank_id = " + std::to_string(rank) + " WHERE player_id = " + targetId))
					return FAILED;
			}
		}
		changed.push_back(target.name);
	}

	else
		return FAILED;

	if (check)
		return "";
	return transaction.commit() ? "" : FAILED;
}

#endif
