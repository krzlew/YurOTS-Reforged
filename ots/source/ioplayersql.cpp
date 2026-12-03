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
#include "passwords.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <map>
#include <sstream>

#include <libxml/parser.h>
#include <arpa/inet.h>

extern LuaScript g_config;

namespace {

// Item attributes as written by Item::serialize() (and Teleport::serialize()).
// "count" goes in its own column; the others are packed into the attributes
// blob as records of: 1 byte tag, 2 bytes length (little endian), the value
// as text. Unknown tags are skipped on load.
struct ItemAttribute {
	unsigned char tag;
	const char* xmlName;
};

const ItemAttribute itemAttributes[] = {
	{1, "actionId"},
	{2, "uniqueId"},
	{3, "charges"},
	{4, "time"},
	{5, "text"},
	{6, "special_description"},
	{7, "destx"},
	{8, "desty"},
	{9, "destz"},
};

// player_items: pid 1-10 is an inventory slot. player_depotitems: pid up to
// MAX_DEPOT_ID is a depot id. A larger pid is the sid of the parent container.
const int FIRST_SID = 101;
const int MAX_DEPOT_ID = 100;

std::string packAttributes(xmlNodePtr node)
{
	std::string blob;
	for (const ItemAttribute& attr : itemAttributes)
	{
		char* value = (char*)xmlGetProp(node, (const xmlChar*)attr.xmlName);
		if (!value)
			continue;
		std::string text(value);
		xmlFree(value);
		if (text.size() > 0xFFFF)
			text.resize(0xFFFF);
		blob += (char)attr.tag;
		blob += (char)(text.size() & 0xFF);
		blob += (char)(text.size() >> 8);
		blob += text;
	}
	return blob;
}

void unpackAttributes(const std::string& blob, xmlNodePtr node)
{
	size_t pos = 0;
	while (pos + 3 <= blob.size())
	{
		unsigned char tag = (unsigned char)blob[pos];
		size_t size = (unsigned char)blob[pos + 1] | ((size_t)(unsigned char)blob[pos + 2] << 8);
		pos += 3;
		if (pos + size > blob.size())
			break;
		std::string value = blob.substr(pos, size);
		pos += size;
		for (const ItemAttribute& attr : itemAttributes)
		{
			if (attr.tag == tag)
				xmlSetProp(node, (const xmlChar*)attr.xmlName, (const xmlChar*)value.c_str());
		}
	}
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

// Builds the items of one table (player_items or player_depotitems). Rows come
// in sid order, so a container is always loaded before the items inside it.
// place(pid, item) puts a top-level item; it returns false when it can't.
template <typename Place>
void loadItems(Database& db, const std::string& table, const std::string& pid, const std::string& name, Place place)
{
	DBResultPtr result = db.storeQuery("SELECT sid, pid, itemtype, count, attributes FROM " + table +
	                                   " WHERE player_id = " + pid + " ORDER BY sid");
	std::map<int, Container*> containers;
	while (result && result->next())
	{
		unsigned int itemId = (unsigned int)result->getInt("itemtype");
		int sid = (int)result->getInt("sid");
		int parentId = (int)result->getInt("pid");
		int count = (int)result->getInt("count");

		// rebuild the attribute node that Item::unserialize() expects
		xmlNodePtr node = xmlNewNode(NULL, (const xmlChar*)"item");
		xmlSetProp(node, (const xmlChar*)"id", (const xmlChar*)std::to_string(itemId).c_str());
		if (count > 0)
			xmlSetProp(node, (const xmlChar*)"count", (const xmlChar*)std::to_string(count).c_str());
		if (!result->isNull("attributes"))
			unpackAttributes(result->getString("attributes"), node);

		Item* item = Item::CreateItem(itemId);
		if (!item)
		{
			std::cout << "Player " << name << ": unknown item " << itemId << " in " << table << std::endl;
			xmlFreeNode(node);
			continue;
		}
		item->unserialize(node);
		xmlFreeNode(node);

		Container* container = dynamic_cast<Container*>(item);
		bool placed;
		if (parentId >= FIRST_SID)
		{
			std::map<int, Container*>::iterator parent = containers.find(parentId);
			placed = parent != containers.end();
			if (placed)
				parent->second->addItem(item);
		}
		else
			placed = place(parentId, item, container);

		if (!placed)
		{
			std::cout << "Player " << name << ": item " << sid << " in " << table << " has no place" << std::endl;
			delete item;
			continue;
		}
		if (container)
			containers[sid] = container;
	}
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

void IOPlayerSQL::setOnline(Player* player, bool online)
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());
	db.execute(std::string("UPDATE players SET online = ") + (online ? "1" : "0") +
	           " WHERE name = " + db.escape(player->getName()));
}

bool IOPlayerSQL::loadPlayer(Player* player, std::string name)
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());

	DBResultPtr result = db.storeQuery("SELECT * FROM players WHERE name = " + db.escape(name) + " AND deleted = 0");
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
	int direction = (int)result->getInt("direction");
	player->setDirection((Direction)(direction >= NORTH && direction <= WEST ? direction : SOUTH));
	player->experience = (exp_t)result->getInt("experience");
	player->level = (int)result->getInt("level");
	player->maglevel = (int)result->getInt("maglevel");
	player->vocation = (playervoc_t)result->getInt("vocation");
	player->access = (int)result->getInt("access");
#ifdef YUR_PREMIUM_PROMOTION
	player->premiumTicks = (int)result->getInt("premticks");
	player->promoted = result->getInt("promotion") != 0;
#endif //YUR_PREMIUM_PROMOTION
#ifdef TLM_SKULLS_PARTY
	player->banned = result->getInt("banned") != 0;
#endif //TLM_SKULLS_PARTY
	player->capacity = (double)result->getInt("cap");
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

	player->pos.x = (int)result->getInt("posx");
	player->pos.y = (int)result->getInt("posy");
	player->pos.z = (int)result->getInt("posz");
	player->masterPos.x = (int)result->getInt("temple_x");
	player->masterPos.y = (int)result->getInt("temple_y");
	player->masterPos.z = (int)result->getInt("temple_z");
	int townId = (int)result->getInt("town_id");

#ifdef TLM_SKULLS_PARTY
	player->skullType = (skull_t)result->getInt("skull_type");
	player->skullKills = (int)result->getInt("skull_kills");
	player->skullTicks = (int)result->getInt("skull_time");
	player->absolveTicks = (int)result->getInt("absolve_ticks");
#endif //TLM_SKULLS_PARTY

	// characters made on the website have no temple and no position yet
	if (player->masterPos.x == 0 && player->masterPos.y == 0 && player->masterPos.z == 0)
	{
		result = db.storeQuery("SELECT posx, posy, posz FROM towns WHERE id = " + std::to_string(townId));
		bool found = result && result->next();
		if (!found)
		{
			result = db.storeQuery("SELECT posx, posy, posz FROM towns ORDER BY id LIMIT 1");
			found = result && result->next();
		}
		if (!found)
		{
			std::cout << "Player " << name << " has no temple and town " << townId << " is not in the towns table" << std::endl;
			return false;
		}
		player->masterPos.x = (int)result->getInt("posx");
		player->masterPos.y = (int)result->getInt("posy");
		player->masterPos.z = (int)result->getInt("posz");
	}
	if (player->pos.x == 0 && player->pos.y == 0 && player->pos.z == 0)
		player->pos = player->masterPos;

	std::string pid = std::to_string(playerId);

	result = db.storeQuery("SELECT skillid, value, count FROM player_skills WHERE player_id = " + pid);
	while (result && result->next())
	{
		int s_id = (int)result->getInt("skillid");
		if (s_id < 0 || s_id > 6)
			continue;
		player->skills[s_id][SKILL_LEVEL] = (unsigned int)result->getInt("value");
		player->skills[s_id][SKILL_TRIES] = (unsigned int)result->getInt("count");
		player->skills[s_id][SKILL_PERCENT] = (unsigned int)(100*(player->skills[s_id][SKILL_TRIES])/(1.*player->getReqSkillTries(s_id, (player->skills[s_id][SKILL_LEVEL]+1), player->vocation)));
	}

#ifdef YUR_LEARN_SPELLS
	result = db.storeQuery("SELECT words FROM player_spells WHERE player_id = " + pid);
	while (result && result->next())
		player->learnSpell(result->getString("words"));
#endif //YUR_LEARN_SPELLS

#ifdef JD_DEATH_LIST
	result = db.storeQuery("SELECT killed_by, level, time FROM player_deaths WHERE player_id = " + pid + " ORDER BY time, id");
	while (result && result->next())
	{
		Death death;
		death.killer = result->getString("killed_by");
		death.level = (int)result->getInt("level");
		death.time = (time_t)result->getInt("time");
		player->deathList.push_back(death);
	}
#endif //JD_DEATH_LIST

	loadItems(db, "player_items", pid, name, [player](int slot, Item* item, Container*) {
		if (slot < 1 || slot > 10)
			return false;
		//we dont want to sendinventory before login
		player->addItemInventory(item, slot, true);
		return true;
	});
	loadItems(db, "player_depotitems", pid, name, [player](int depotId, Item*, Container* container) {
		if (!container)
			return false;
		player->addDepot(container, depotId);
		return true;
	});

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
                              int& sid, int parentId)
{
	Database& db = Database::instance();
	int mySid = sid++;

	xmlNodePtr node = item->serialize();
	char* count = (char*)xmlGetProp(node, (const xmlChar*)"count");
	std::string attributes = packAttributes(node);
	std::ostringstream row;
	row << "(" << playerId << "," << mySid << "," << parentId << "," << item->getID() << ","
	    << (count ? strtol(count, NULL, 10) : 0) << ","
	    << (attributes.empty() ? std::string("NULL") : db.escape(attributes)) << ")";
	if (count)
		xmlFree(count);
	xmlFreeNode(node);
	rows.push_back(row.str());

	// same child order as IOPlayerXML::SaveContainer, so loading restores it
	Container* container = dynamic_cast<Container*>(item);
	if (container)
	{
		for (int i = (int)container->size() - 1; i >= 0; --i)
			addItemRows(rows, playerId, container->getItem(i), sid, mySid);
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

	int direction = (int)player->getDirection();
	if (direction < NORTH || direction > WEST)	// XML save writes only the 4 main directions
		direction = NORTH;

	// removed from the map = saved on logout (or a player that never logged in)
	bool online = !player->isRemoved;

	std::ostringstream values;
	values << "account_id = " << player->accountNumber
	       << ", sex = " << (int)player->sex
	       << ", direction = " << direction
	       << ", experience = " << (long long)player->experience
	       << ", level = " << player->level
	       << ", maglevel = " << player->maglevel
	       << ", vocation = " << (int)player->vocation
	       << ", access = " << player->access
	       << ", group_id = " << player->access + 1	// web/server/data/XML/groups.xml
	       << ", cap = " << (long long)player->getCapacity()
	       << ", lastlogin = " << (long long)player->lastlogin
	       << ", lastip = " << ntohl((uint32_t)player->lastip)
	       << ", online = " << (online ? 1 : 0)
#ifdef YUR_PREMIUM_PROMOTION
	       << ", premticks = " << player->premiumTicks
	       << ", promotion = " << (player->promoted ? 1 : 0)
#endif //YUR_PREMIUM_PROMOTION
#ifdef TLM_SKULLS_PARTY
	       << ", banned = " << (player->banned ? 1 : 0)
	       << ", skull_type = " << (int)player->skullType
	       << ", skull_kills = " << player->skullKills
	       << ", skull_time = " << player->skullTicks
	       << ", absolve_ticks = " << player->absolveTicks
#endif //TLM_SKULLS_PARTY
	       << ", posx = " << player->pos.x << ", posy = " << player->pos.y << ", posz = " << player->pos.z
	       << ", temple_x = " << player->masterPos.x << ", temple_y = " << player->masterPos.y
	       << ", temple_z = " << player->masterPos.z
	       << ", health = " << player->health << ", healthmax = " << player->healthmax
	       << ", food = " << player->food
	       << ", mana = " << player->mana << ", manamax = " << player->manamax
	       << ", manaspent = " << player->manaspent
	       << ", looktype = " << player->lookmaster << ", lookhead = " << player->lookhead
	       << ", lookbody = " << player->lookbody << ", looklegs = " << player->looklegs
	       << ", lookfeet = " << player->lookfeet;
	if (!online && player->lastlogin)
		values << ", lastlogout = " << (long long)std::time(NULL);

	if (playerId == 0)
	{
		if (!db.execute("INSERT INTO players SET name = " + name + ", created = " +
		                std::to_string((long long)std::time(NULL)) + ", " + values.str()))
			return false;
		playerId = (unsigned long)db.lastInsertId();
	}
	else if (!db.execute("UPDATE players SET " + values.str() + " WHERE id = " + std::to_string(playerId)))
		return false;

	std::string pid = std::to_string(playerId);
	const char* childTables[] = {"player_skills", "player_spells", "player_deaths", "player_storage",
	                             "player_items", "player_depotitems"};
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
	if (!insertRows(db, "INSERT INTO player_skills (player_id, skillid, value, count) VALUES ", rows))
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
	for (std::list<Death>::iterator it = player->deathList.begin(); it != player->deathList.end(); ++it)
	{
		// the death list keeps only the killer's name; it is a player if one has that name
		std::string killer = db.escape(it->killer);
		std::string isPlayer = "EXISTS(SELECT 1 FROM players WHERE name = " + killer + ")";
		rows.push_back("(" + pid + "," + std::to_string((long long)it->time) + "," + std::to_string(it->level) + ","
		               + killer + "," + isPlayer + "," + killer + "," + isPlayer + ")");
	}
	if (!insertRows(db, "INSERT INTO player_deaths (player_id, time, level, killed_by, is_player, "
	                    "mostdamage_by, mostdamage_is_player) VALUES ", rows))
		return false;
#endif //JD_DEATH_LIST

	rows.clear();
	for (StorageMap::const_iterator it = player->getStorageIteratorBegin(); it != player->getStorageIteratorEnd(); ++it)
		rows.push_back("(" + pid + "," + std::to_string(it->first) + "," + std::to_string(it->second) + ")");
	if (!insertRows(db, "INSERT INTO player_storage (player_id, `key`, value) VALUES ", rows))
		return false;

	const std::string itemColumns = " (player_id, sid, pid, itemtype, count, attributes) VALUES ";
	rows.clear();
	int sid = FIRST_SID;
	for (int i = 1; i <= 10; i++)
	{
		if (player->items[i])
			addItemRows(rows, playerId, player->items[i], sid, i);
	}
	if (!insertRows(db, "INSERT INTO player_items" + itemColumns, rows))
		return false;

	rows.clear();
	sid = FIRST_SID;
	for (DepotMap::reverse_iterator it = player->depots.rbegin(); it != player->depots.rend(); ++it)
	{
		if (it->first > (unsigned long)MAX_DEPOT_ID)
		{
			std::cout << "Player " << player->getName() << ": depot " << it->first << " not saved (ids above "
			          << MAX_DEPOT_ID << " are not supported)" << std::endl;
			continue;
		}
		addItemRows(rows, playerId, it->second, sid, (int)it->first);
	}
	if (!insertRows(db, "INSERT INTO player_depotitems" + itemColumns, rows))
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
	if (!setPasswordType(g_config.getGlobalString("passwordtype"), g_config.getGlobalString("md5passwords"), true))
	{
		std::cout << "unknown passwordtype (use pbkdf2, sha1 or md5)" << std::endl;
		return false;
	}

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
		// Account 1 owns the character templates that new characters are copied
		// from; its sample password is "1". Nobody needs to log in to it.
		if (accno == 1)
			account.password = newPasswordSalt() + newPasswordSalt() + newPasswordSalt();

		// XML accounts kept plain passwords unless md5passwords was on
		if (!isPasswordHashed(account.password))
		{
			account.salt = newPasswordSalt();
			account.password = hashPassword(account.password, account.salt);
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

	// the website shows the town of the temple and hides the character templates
	Database& db = Database::instance();
	if (!db.execute("UPDATE players p JOIN towns t ON p.temple_x = t.posx AND p.temple_y = t.posy AND p.temple_z = t.posz"
	                " SET p.town_id = t.id") ||
	    !db.execute("UPDATE players SET hide = 1 WHERE name IN ('Rook Sample', 'Sorcerer Sample', 'Druid Sample',"
	                " 'Paladin Sample', 'Knight Sample')"))
		++failed;

	std::cout << ":: Imported " << accounts << " accounts and " << players << " players";
	if (failed)
		std::cout << ", " << failed << " skipped";
	std::cout << std::endl;
	return failed == 0 && !ec;
}

#endif // __USE_MYSQL__
