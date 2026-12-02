//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - players stored in MySQL/MariaDB
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifdef __USE_MYSQL__

#include "ioplayersql.h"
#include "ioplayerxml.h"
#include "ioaccount.h"
#include "ioaccountsql.h"
#include "ioaccountxml.h"
#include "database.h"
#include "container.h"
#include "item.h"
#include "luascript.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <sstream>

#include <libxml/parser.h>

extern LuaScript g_config;

namespace {

enum ItemLocation {
	LOCATION_CONTAINER = 0,
	LOCATION_INVENTORY = 1,
	LOCATION_DEPOT = 2
};

// Item attributes as written by Item::serialize() (and Teleport::serialize()),
// mapped to player_items columns.
struct ItemAttribute {
	const char* xmlName;
	const char* column;
	bool isText;
};

const ItemAttribute itemAttributes[] = {
	{"count", "count", false},
	{"actionId", "action_id", false},
	{"uniqueId", "unique_id", false},
	{"charges", "charges", false},
	{"time", "decay_time", false},
	{"text", "text", true},
	{"special_description", "special_description", true},
	{"destx", "dest_x", false},
	{"desty", "dest_y", false},
	{"destz", "dest_z", false},
};

std::string sqlInt(const char* value)
{
	return value ? std::to_string(strtoll(value, NULL, 10)) : std::string("NULL");
}

std::string joinRows(const std::vector<std::string>& rows, size_t from, size_t to)
{
	std::string out;
	for (size_t i = from; i < to; ++i)
	{
		if (i != from)
			out += ",";
		out += rows[i];
	}
	return out;
}

// insert rows in batches to keep each statement small
bool insertRows(Database& db, const std::string& head, const std::vector<std::string>& rows)
{
	const size_t batch = 200;
	for (size_t i = 0; i < rows.size(); i += batch)
	{
		if (!db.execute(head + joinRows(rows, i, std::min(rows.size(), i + batch))))
			return false;
	}
	return true;
}

} // namespace

IOPlayerSQL::IOPlayerSQL()
{
}

bool IOPlayerSQL::playerExists(const std::string& name)
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());
	DBResultPtr result = db.storeQuery("SELECT id FROM players WHERE name = " + db.escape(name));
	return result && result->next();
}

bool IOPlayerSQL::loadPlayer(Player* player, std::string name)
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());

	DBResultPtr result = db.storeQuery("SELECT * FROM players WHERE name = " + db.escape(name));
	if (!result || !result->next())
		return false;

	unsigned long playerId = (unsigned long)result->getInt("id");
	int accountNumber = (int)result->getInt("account_id");

	Account account = IOAccount::instance()->loadAccount(accountNumber);
	player->password = account.password;
	if (account.accnumber == 0 || account.accnumber != (unsigned long)accountNumber)
		return false;

	player->accountNumber = accountNumber;
	player->sex = (playersex_t)result->getInt("sex");
	player->setDirection((Direction)result->getInt("lookdir"));
	player->experience = (exp_t)result->getInt("experience");
	player->level = (int)result->getInt("level");
	player->maglevel = (int)result->getInt("maglevel");
	player->vocation = (playervoc_t)result->getInt("vocation");
	player->access = (int)result->getInt("access");
#ifdef YUR_PREMIUM_PROMOTION
	player->premiumTicks = (int)result->getInt("premticks");
	player->promoted = result->getInt("promoted") != 0;
#endif //YUR_PREMIUM_PROMOTION
#ifdef TLM_SKULLS_PARTY
	player->banned = result->getInt("banned") != 0;
#endif //TLM_SKULLS_PARTY
	player->capacity = (double)result->getInt("capacity");
	player->setNormalSpeed();
	player->lastLoginSaved = (time_t)result->getInt("lastlogin");

	player->level_percent = (unsigned char)(100*(player->experience-player->getExpForLv(player->level))/(1.*player->getExpForLv(player->level+1)-player->getExpForLv(player->level)));

	player->mana = (int)result->getInt("mana");
	player->manamax = (int)result->getInt("manamax");
	player->manaspent = (int)result->getInt("manaspent");
	player->maglevel_percent = (unsigned char)(100*(player->manaspent/(1.*player->getReqMana(player->maglevel+1, player->vocation))));

	player->health = (int)result->getInt("health");
	player->healthmax = (int)result->getInt("healthmax");
	player->food = (int)result->getInt("food");

	player->looktype = (int)result->getInt("looktype");
	player->lookmaster = player->looktype;
	player->lookhead = (int)result->getInt("lookhead");
	player->lookbody = (int)result->getInt("lookbody");
	player->looklegs = (int)result->getInt("looklegs");
	player->lookfeet = (int)result->getInt("lookfeet");

	player->pos.x = (int)result->getInt("pos_x");
	player->pos.y = (int)result->getInt("pos_y");
	player->pos.z = (int)result->getInt("pos_z");
	player->masterPos.x = (int)result->getInt("temple_x");
	player->masterPos.y = (int)result->getInt("temple_y");
	player->masterPos.z = (int)result->getInt("temple_z");

#ifdef TLM_SKULLS_PARTY
	player->skullType = (skull_t)result->getInt("skull_type");
	player->skullKills = (int)result->getInt("skull_kills");
	player->skullTicks = (int)result->getInt("skull_ticks");
	player->absolveTicks = (int)result->getInt("absolve_ticks");
#endif //TLM_SKULLS_PARTY

	std::string pid = std::to_string(playerId);

	result = db.storeQuery("SELECT skill_id, level, tries FROM player_skills WHERE player_id = " + pid);
	while (result && result->next())
	{
		int s_id = (int)result->getInt("skill_id");
		if (s_id < 0 || s_id > 6)
			continue;
		player->skills[s_id][SKILL_LEVEL] = (unsigned int)result->getInt("level");
		player->skills[s_id][SKILL_TRIES] = (unsigned int)result->getInt("tries");
		player->skills[s_id][SKILL_PERCENT] = (unsigned int)(100*(player->skills[s_id][SKILL_TRIES])/(1.*player->getReqSkillTries(s_id, (player->skills[s_id][SKILL_LEVEL]+1), player->vocation)));
	}

#ifdef YUR_LEARN_SPELLS
	result = db.storeQuery("SELECT words FROM player_spells WHERE player_id = " + pid);
	while (result && result->next())
		player->learnSpell(result->getString("words"));
#endif //YUR_LEARN_SPELLS

#ifdef JD_DEATH_LIST
	result = db.storeQuery("SELECT killer, level, time FROM player_deaths WHERE player_id = " + pid + " ORDER BY position");
	while (result && result->next())
	{
		Death death;
		death.killer = result->getString("killer");
		death.level = (int)result->getInt("level");
		death.time = (time_t)result->getInt("time");
		player->deathList.push_back(death);
	}
#endif //JD_DEATH_LIST

	// items: parents always come before their children in sid order
	result = db.storeQuery("SELECT * FROM player_items WHERE player_id = " + pid + " ORDER BY sid");
	std::map<unsigned long, Container*> containers;
	while (result && result->next())
	{
		unsigned int itemId = (unsigned int)result->getInt("item_id");

		// rebuild the attribute node that Item::unserialize() expects
		xmlNodePtr node = xmlNewNode(NULL, (const xmlChar*)"item");
		xmlSetProp(node, (const xmlChar*)"id", (const xmlChar*)std::to_string(itemId).c_str());
		for (const ItemAttribute& attr : itemAttributes)
		{
			if (result->isNull(attr.column))
				continue;
			std::string value = attr.isText ? result->getString(attr.column) : std::to_string(result->getInt(attr.column));
			xmlSetProp(node, (const xmlChar*)attr.xmlName, (const xmlChar*)value.c_str());
		}

		Item* item = Item::CreateItem(itemId);
		item->unserialize(node);
		xmlFreeNode(node);

		Container* container = dynamic_cast<Container*>(item);
		unsigned long sid = (unsigned long)result->getInt("sid");
		unsigned long parentSid = (unsigned long)result->getInt("parent_sid");
		int location = (int)result->getInt("location");
		int position = (int)result->getInt("position");

		if (parentSid != 0)
		{
			std::map<unsigned long, Container*>::iterator parent = containers.find(parentSid);
			if (parent == containers.end())
			{
				std::cout << "Player " << name << ": item " << sid << " has no parent container" << std::endl;
				delete item;
				continue;
			}
			parent->second->addItem(item);
		}
		else if (location == LOCATION_INVENTORY)
		{
			//we dont want to sendinventory before login
			player->addItemInventory(item, position, true);
		}
		else if (location == LOCATION_DEPOT && container)
		{
			player->addDepot(container, position);
		}
		else
		{
			delete item;
			continue;
		}

		if (container)
			containers[sid] = container;
	}

	result = db.storeQuery("SELECT `key`, value FROM player_storage WHERE player_id = " + pid);
	while (result && result->next())
		player->addStorageValue((unsigned long)result->getInt("key"), (long)result->getInt("value"));

	player->updateInventoryWeigth();

#ifdef ELEM_VIP_LIST
	result = db.storeQuery("SELECT position, name FROM account_vips WHERE account_id = " + std::to_string(accountNumber) + " ORDER BY position");
	int vipIndex = 0;
	while (result && result->next() && vipIndex < MAX_VIPS)
		player->vip[vipIndex++] = result->getString("name");
#endif //ELEM_VIP_LIST

	std::cout << "loaded player " << name << " (SQL)" << std::endl;
	return true;
}

void IOPlayerSQL::addItemRows(std::vector<std::string>& rows, unsigned long playerId, Item* item,
                              unsigned long& sid, unsigned long parentSid, int location, int position)
{
	Database& db = Database::instance();
	unsigned long mySid = ++sid;

	xmlNodePtr node = item->serialize();
	std::ostringstream row;
	row << "(" << playerId << "," << mySid << "," << parentSid << "," << location << "," << position
	    << "," << item->getID();
	for (const ItemAttribute& attr : itemAttributes)
	{
		char* value = (char*)xmlGetProp(node, (const xmlChar*)attr.xmlName);
		if (!value)
			row << ",NULL";
		else if (attr.isText)
			row << "," << db.escape(value);
		else
			row << "," << sqlInt(value);
		if (value)
			xmlFree(value);
	}
	row << ")";
	xmlFreeNode(node);
	rows.push_back(row.str());

	// same child order as IOPlayerXML::SaveContainer, so loading restores it
	Container* container = dynamic_cast<Container*>(item);
	if (container)
	{
		for (int i = (int)container->size() - 1; i >= 0; --i)
			addItemRows(rows, playerId, container->getItem(i), sid, mySid, LOCATION_CONTAINER, 0);
	}
}

bool IOPlayerSQL::savePlayer(Player* player)
{
	Database& db = Database::instance();
	DBTransaction transaction;
	if (!transaction.begin())
		return false;

	player->preSave();

	std::string name = db.escape(player->getName());
	unsigned long playerId = 0;
	DBResultPtr result = db.storeQuery("SELECT id FROM players WHERE name = " + name);
	if (result && result->next())
		playerId = (unsigned long)result->getInt("id");

	int lookdir = (int)player->getDirection();
	if (lookdir < NORTH || lookdir > WEST)	// XML save writes only the 4 main directions
		lookdir = NORTH;

	std::ostringstream values;
	values << "account_id = " << player->accountNumber
	       << ", sex = " << (int)player->sex
	       << ", lookdir = " << lookdir
	       << ", experience = " << (long long)player->experience
	       << ", level = " << player->level
	       << ", maglevel = " << player->maglevel
	       << ", vocation = " << (int)player->vocation
	       << ", access = " << player->access
	       << ", capacity = " << (long long)player->getCapacity()
	       << ", lastlogin = " << (long long)player->lastlogin
#ifdef YUR_PREMIUM_PROMOTION
	       << ", premticks = " << player->premiumTicks
	       << ", promoted = " << (player->promoted ? 1 : 0)
#endif //YUR_PREMIUM_PROMOTION
#ifdef TLM_SKULLS_PARTY
	       << ", banned = " << (player->banned ? 1 : 0)
	       << ", skull_type = " << (int)player->skullType
	       << ", skull_kills = " << player->skullKills
	       << ", skull_ticks = " << player->skullTicks
	       << ", absolve_ticks = " << player->absolveTicks
#endif //TLM_SKULLS_PARTY
	       << ", pos_x = " << player->pos.x << ", pos_y = " << player->pos.y << ", pos_z = " << player->pos.z
	       << ", temple_x = " << player->masterPos.x << ", temple_y = " << player->masterPos.y
	       << ", temple_z = " << player->masterPos.z
	       << ", health = " << player->health << ", healthmax = " << player->healthmax
	       << ", food = " << player->food
	       << ", mana = " << player->mana << ", manamax = " << player->manamax
	       << ", manaspent = " << player->manaspent
	       << ", looktype = " << player->lookmaster << ", lookhead = " << player->lookhead
	       << ", lookbody = " << player->lookbody << ", looklegs = " << player->looklegs
	       << ", lookfeet = " << player->lookfeet;

	if (playerId == 0)
	{
		if (!db.execute("INSERT INTO players SET name = " + name + ", " + values.str()))
			return false;
		playerId = (unsigned long)db.lastInsertId();
	}
	else if (!db.execute("UPDATE players SET " + values.str() + " WHERE id = " + std::to_string(playerId)))
		return false;

	std::string pid = std::to_string(playerId);
	const char* childTables[] = {"player_skills", "player_spells", "player_deaths", "player_storage", "player_items"};
	for (const char* table : childTables)
	{
		if (!db.execute(std::string("DELETE FROM ") + table + " WHERE player_id = " + pid))
			return false;
	}

	std::vector<std::string> rows;
	for (int i = 0; i <= 6; i++)
	{
		rows.push_back("(" + pid + "," + std::to_string(i) + "," + std::to_string(player->skills[i][SKILL_LEVEL])
		               + "," + std::to_string(player->skills[i][SKILL_TRIES]) + ")");
	}
	if (!insertRows(db, "INSERT INTO player_skills (player_id, skill_id, level, tries) VALUES ", rows))
		return false;

#ifdef YUR_LEARN_SPELLS
	rows.clear();
	std::vector<std::string> spells(player->learnedSpells.begin(), player->learnedSpells.end());
	std::sort(spells.begin(), spells.end());
	spells.erase(std::unique(spells.begin(), spells.end()), spells.end());
	for (const std::string& words : spells)
		rows.push_back("(" + pid + "," + db.escape(words) + ")");
	if (!insertRows(db, "INSERT INTO player_spells (player_id, words) VALUES ", rows))
		return false;
#endif //YUR_LEARN_SPELLS

#ifdef JD_DEATH_LIST
	rows.clear();
	int deathPos = 0;
	for (std::list<Death>::iterator it = player->deathList.begin(); it != player->deathList.end(); ++it)
	{
		rows.push_back("(" + pid + "," + std::to_string(deathPos++) + "," + db.escape(it->killer) + ","
		               + std::to_string(it->level) + "," + std::to_string((long long)it->time) + ")");
	}
	if (!insertRows(db, "INSERT INTO player_deaths (player_id, position, killer, level, time) VALUES ", rows))
		return false;
#endif //JD_DEATH_LIST

	rows.clear();
	for (StorageMap::const_iterator it = player->getStorageIteratorBegin(); it != player->getStorageIteratorEnd(); ++it)
		rows.push_back("(" + pid + "," + std::to_string(it->first) + "," + std::to_string(it->second) + ")");
	if (!insertRows(db, "INSERT INTO player_storage (player_id, `key`, value) VALUES ", rows))
		return false;

	rows.clear();
	unsigned long sid = 0;
	for (int i = 1; i <= 10; i++)
	{
		if (player->items[i])
			addItemRows(rows, playerId, player->items[i], sid, 0, LOCATION_INVENTORY, i);
	}
	for (DepotMap::reverse_iterator it = player->depots.rbegin(); it != player->depots.rend(); ++it)
		addItemRows(rows, playerId, it->second, sid, 0, LOCATION_DEPOT, (int)it->first);
	if (!insertRows(db, "INSERT INTO player_items (player_id, sid, parent_sid, location, position, item_id, "
	                    "count, action_id, unique_id, charges, decay_time, text, special_description, "
	                    "dest_x, dest_y, dest_z) VALUES ", rows))
		return false;

#ifdef ELEM_VIP_LIST
	std::string accountId = std::to_string(player->accountNumber);
	if (!db.execute("DELETE FROM account_vips WHERE account_id = " + accountId))
		return false;
	rows.clear();
	for (int i = 0; i < MAX_VIPS; i++)
	{
		if (!player->vip[i].empty())
			rows.push_back("(" + accountId + "," + std::to_string(i) + "," + db.escape(player->vip[i]) + ")");
	}
	if (!insertRows(db, "INSERT INTO account_vips (account_id, position, name) VALUES ", rows))
		return false;
#endif //ELEM_VIP_LIST

	return transaction.commit();
}

//////////////////////////////////////////////////////////////////////
// XML -> SQL import

bool importXmlToSql()
{
	return IOPlayerSQL::importXml();
}

bool IOPlayerSQL::importXml()
{
	namespace fs = std::filesystem;

	if (!Database::instance().connect())
		return false;

	std::string datadir = g_config.getGlobalString("datadir");
	IOAccountXML accountsXml;
	IOPlayerXML playersXml;
	IOAccountSQL accountsSql;
	IOPlayerSQL playersSql;
	int accounts = 0, players = 0, failed = 0;

	std::error_code ec;
	for (const fs::directory_entry& entry : fs::directory_iterator(datadir + "accounts", ec))
	{
		if (entry.path().extension() != ".xml")
			continue;
		std::string stem = entry.path().stem().string();
		if (stem.empty() || stem.find_first_not_of("0123456789") != std::string::npos)
			continue;

		unsigned long accno = strtoul(stem.c_str(), NULL, 10);
		Account account = accountsXml.loadAccount(accno);
		if (account.accnumber != accno)
		{
			std::cout << "skipped account file " << entry.path() << std::endl;
			++failed;
			continue;
		}
		if (!accountsSql.saveAccount(account))
		{
			++failed;
			continue;
		}
		++accounts;
	}

	for (const fs::directory_entry& entry : fs::directory_iterator(datadir + "players", ec))
	{
		if (entry.path().extension() != ".xml")
			continue;

		// the real (case-preserving) name is stored in the file
		std::string name;
		xmlDocPtr doc = xmlParseFile(entry.path().c_str());
		if (doc)
		{
			xmlNodePtr root = xmlDocGetRootElement(doc);
			char* value = root ? (char*)xmlGetProp(root, (const xmlChar*)"name") : NULL;
			if (value)
			{
				name = value;
				xmlFree(value);
			}
			xmlFreeDoc(doc);
		}
		if (name.empty())
		{
			std::cout << "skipped player file " << entry.path() << " (no name)" << std::endl;
			++failed;
			continue;
		}

		Player* player = new Player(name, NULL);
		playersXml.loadPlayer(player, name);	// fails without a VIP file, data is loaded anyway
		player->lastlogin = player->lastLoginSaved;
		if (player->accountNumber == 0 || !accountsSql.accountExists(player->accountNumber))
		{
			std::cout << "skipped player " << name << " (account " << player->accountNumber << " not found)" << std::endl;
			++failed;
		}
		else if (playersSql.savePlayer(player))
			++players;
		else
			++failed;
		delete player;
	}

	if (ec)
		std::cout << "cannot read " << datadir << ": " << ec.message() << std::endl;

	std::cout << ":: Imported " << accounts << " accounts and " << players << " players";
	if (failed)
		std::cout << ", " << failed << " skipped";
	std::cout << std::endl;
	return failed == 0 && !ec;
}

#endif // __USE_MYSQL__
