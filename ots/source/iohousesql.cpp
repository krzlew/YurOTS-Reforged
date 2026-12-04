//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - house owners, access lists and items in MySQL/MariaDB
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#if defined(__USE_MYSQL__) && defined(TLM_HOUSE_SYSTEM)

#include "iohousesql.h"
#include "database.h"
#include "game.h"
#include "luascript.h"

#include <cstring>
#include <iostream>
#include <map>

#include <libxml/parser.h>

extern LuaScript g_config;

namespace {

const int LIST_DOOR = 0;
const int LIST_GUESTS = 256;
const int LIST_SUBOWNERS = 257;

// same as sql/schema.sql
const char* const tables[] = {
	"CREATE TABLE IF NOT EXISTS houses ("
	" id INT UNSIGNED NOT NULL, owner INT NOT NULL DEFAULT 0, paid INT UNSIGNED NOT NULL DEFAULT 0,"
	" warnings INT NOT NULL DEFAULT 0, name VARCHAR(255) NOT NULL, rent INT NOT NULL DEFAULT 0,"
	" town_id INT NOT NULL DEFAULT 0, bid INT NOT NULL DEFAULT 0, bid_end INT NOT NULL DEFAULT 0,"
	" last_bid INT NOT NULL DEFAULT 0, highest_bidder INT NOT NULL DEFAULT 0, size INT NOT NULL DEFAULT 0,"
	" beds INT NOT NULL DEFAULT 0, PRIMARY KEY (id), KEY idx_houses_owner (owner)"
	") ENGINE=InnoDB DEFAULT CHARSET=latin1",

	"CREATE TABLE IF NOT EXISTS house_lists ("
	" house_id INT UNSIGNED NOT NULL, listid INT NOT NULL, posx INT NOT NULL DEFAULT 0,"
	" posy INT NOT NULL DEFAULT 0, posz INT NOT NULL DEFAULT 0, list TEXT NOT NULL,"
	" PRIMARY KEY (house_id, listid, posx, posy, posz),"
	" CONSTRAINT fk_house_lists_house FOREIGN KEY (house_id) REFERENCES houses (id) ON DELETE CASCADE"
	") ENGINE=InnoDB DEFAULT CHARSET=latin1",

	"CREATE TABLE IF NOT EXISTS house_items ("
	" house_id INT UNSIGNED NOT NULL, posx INT NOT NULL, posy INT NOT NULL, posz INT NOT NULL,"
	" sid INT NOT NULL, pid INT NOT NULL DEFAULT 0, itemtype INT NOT NULL, count INT NOT NULL DEFAULT 0,"
	" attributes BLOB NULL, PRIMARY KEY (house_id, sid),"
	" CONSTRAINT fk_house_items_house FOREIGN KEY (house_id) REFERENCES houses (id) ON DELETE CASCADE"
	") ENGINE=InnoDB DEFAULT CHARSET=latin1",
};

// list: one name per line, as House::getGuests() etc. return it
std::string listRow(Database& db, int houseId, int listId, const Position& pos, std::string list)
{
	while (!list.empty() && list.back() == '\n')
		list.pop_back();
	return "(" + std::to_string(houseId) + "," + std::to_string(listId) + "," + std::to_string(pos.x) + "," +
	       std::to_string(pos.y) + "," + std::to_string(pos.z) + "," + db.escape(list) + ")";
}

} // namespace

bool IOHouseSQL::ensureTables()
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());
	for (const char* table : tables)
	{
		if (!db.execute(table))
			return false;
	}
	return true;
}

bool IOHouseSQL::isEmpty()
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());
	DBResultPtr result = db.storeQuery("SELECT id FROM houses LIMIT 1");
	return !result || !result->next();
}

bool IOHouseSQL::save(const std::vector<House*>& houses, const ItemRows& itemRows)
{
	Database& db = Database::instance();
	DBTransaction transaction;
	if (!transaction.begin())
		return false;

	std::vector<std::string> houseRows, listRows, itemRowList;
	std::string ids;
	for (House* house : houses)
	{
		std::string id = std::to_string(house->getId());
		ids += (ids.empty() ? "" : ",") + id;

		// the website wants the owner's id; names that are no character are dropped
		long long ownerId = 0;
		std::string owner = house->getOwner();
		if (!owner.empty())
		{
			DBResultPtr result = db.storeQuery("SELECT id FROM players WHERE name = " + db.escape(owner) +
			                                   " AND deleted = 0");
			if (result && result->next())
				ownerId = result->getInt("id");
			else
				std::cout << "House " << house->getName() << ": owner " << owner << " is not a character" << std::endl;
		}

		// rent: the website shows it, relabelled as the price (see web/patch_myaac.php)
		houseRows.push_back("(" + id + "," + db.escape(house->getName()) + "," + std::to_string(house->getTownId()) +
		                    "," + std::to_string(house->tiles.size()) + "," + std::to_string(ownerId) + "," +
		                    std::to_string(house->getPrice()) + ")");

		if (!house->getGuests().empty())
			listRows.push_back(listRow(db, house->getId(), LIST_GUESTS, Position(0, 0, 0), house->getGuests()));
		if (!house->getSubOwners().empty())
			listRows.push_back(listRow(db, house->getId(), LIST_SUBOWNERS, Position(0, 0, 0), house->getSubOwners()));
		for (const auto& door : house->getDoorOwnersMap())
		{
			std::string list = house->getDoorOwners(door.first);
			if (!list.empty())
				listRows.push_back(listRow(db, house->getId(), LIST_DOOR, door.first, list));
		}

		itemRows(house, itemRowList);
	}

	if (!db.execute(ids.empty() ? std::string("DELETE FROM houses") : "DELETE FROM houses WHERE id NOT IN (" + ids + ")") ||
	    !itemrows::insertRows(db, "INSERT INTO houses (id, name, town_id, size, owner, rent) VALUES ", houseRows,
	                          " ON DUPLICATE KEY UPDATE name = VALUES(name), town_id = VALUES(town_id),"
	                          " size = VALUES(size), owner = VALUES(owner), rent = VALUES(rent)") ||
	    !db.execute("DELETE FROM house_lists") ||
	    !itemrows::insertRows(db, "INSERT INTO house_lists (house_id, listid, posx, posy, posz, list) VALUES ", listRows) ||
	    !db.execute("DELETE FROM house_items") ||
	    !itemrows::insertRows(db, "INSERT INTO house_items (house_id, posx, posy, posz, sid, pid, itemtype, count, "
	                              "attributes) VALUES ", itemRowList))
		return false;

	return transaction.commit();
}

bool IOHouseSQL::load(const std::vector<House*>& houses, Game* game)
{
	Database& db = Database::instance();
	std::lock_guard<std::recursive_mutex> guard(db.getLock());

	std::map<int, House*> byId;
	for (House* house : houses)
		byId[house->getId()] = house;

	DBResultPtr result = db.storeQuery("SELECT h.id, p.name FROM houses h "
	                                   "LEFT JOIN players p ON p.id = h.owner AND p.deleted = 0");
	if (!result)
		return false;
	while (result->next())
	{
		std::map<int, House*>::iterator it = byId.find((int)result->getInt("id"));
		if (it != byId.end() && !result->isNull("name"))
			it->second->setOwner(result->getString("name"));
	}

	result = db.storeQuery("SELECT house_id, listid, posx, posy, posz, list FROM house_lists");
	if (!result)
		return false;
	while (result->next())
	{
		std::map<int, House*>::iterator it = byId.find((int)result->getInt("house_id"));
		if (it == byId.end())
			continue;
		std::string list = result->getString("list");
		switch ((int)result->getInt("listid"))
		{
			case LIST_GUESTS: it->second->setGuests(list); break;
			case LIST_SUBOWNERS: it->second->setSubOwners(list); break;
			case LIST_DOOR:
				it->second->setDoorOwners(list, Position((int)result->getInt("posx"), (int)result->getInt("posy"),
				                                         (int)result->getInt("posz")));
				break;
		}
	}

	// one query per house: sids start again in every house
	for (House* house : houses)
	{
		itemrows::loadItems(db, "SELECT posx, posy, posz, sid, pid, itemtype, count, attributes FROM house_items "
		                        "WHERE house_id = " + std::to_string(house->getId()) + " ORDER BY sid",
		                    "House " + house->getName(), [game](DBResult& row, int, Item* item, Container*) {
			Position pos((int)row.getInt("posx"), (int)row.getInt("posy"), (int)row.getInt("posz"));
			Tile* tile = game->getTile(pos.x, pos.y, pos.z);
			if (!tile)
				return false;
			item->pos = pos;
			tile->addThing(item);
			return true;
		});
	}
	return true;
}

bool IOHouseSQL::importXml(int& imported)
{
	std::vector<House*> houses;
	if (!Houses::ReadDefinitions(houses))
	{
		std::cout << "cannot read " << g_config.DATA_DIR << "houses.xml" << std::endl;
		return false;
	}

	std::map<Position, House*> tileHouses;
	for (House* house : houses)
	{
		if (!house->load())
			std::cout << "no file for house " << house->getName() << ", it has no owner" << std::endl;
		for (const Position& pos : house->tiles)
			tileHouses[pos] = house;
	}

	// items in the order of houseitems.xml, which is the stack order on load
	std::map<House*, std::vector<std::string>> items;
	std::map<House*, int> sids;
	xmlDocPtr doc = xmlParseFile((g_config.DATA_DIR + "houseitems.xml").c_str());
	xmlNodePtr root = doc ? xmlDocGetRootElement(doc) : NULL;
	for (xmlNodePtr tileNode = root ? root->children : NULL; tileNode; tileNode = tileNode->next)
	{
		if (strcmp((const char*)tileNode->name, "tile") != 0)
			continue;
		Position pos(0, 0, 0);
		char* value;
		if ((value = (char*)xmlGetProp(tileNode, (const xmlChar*)"x"))) { pos.x = atoi(value); xmlFree(value); }
		if ((value = (char*)xmlGetProp(tileNode, (const xmlChar*)"y"))) { pos.y = atoi(value); xmlFree(value); }
		if ((value = (char*)xmlGetProp(tileNode, (const xmlChar*)"z"))) { pos.z = atoi(value); xmlFree(value); }

		std::map<Position, House*>::iterator it = tileHouses.find(pos);
		if (it == tileHouses.end())
		{
			std::cout << "houseitems.xml: tile " << pos << " is in no house, skipped" << std::endl;
			continue;
		}
		House* house = it->second;
		if (!sids.count(house))
			sids[house] = itemrows::FIRST_SID;
		std::string owner = std::to_string(house->getId()) + "," + std::to_string(pos.x) + "," +
		                    std::to_string(pos.y) + "," + std::to_string(pos.z);
		for (xmlNodePtr itemNode = tileNode->children; itemNode; itemNode = itemNode->next)
		{
			if (strcmp((const char*)itemNode->name, "item") == 0)
				itemrows::addNodeRows(items[house], owner, itemNode, sids[house], 0);
		}
	}
	if (doc)
		xmlFreeDoc(doc);

	bool ok = ensureTables() && save(houses, [&items](House* house, std::vector<std::string>& rows) {
		std::vector<std::string>& mine = items[house];
		rows.insert(rows.end(), mine.begin(), mine.end());
	});
	imported = ok ? (int)houses.size() : 0;
	for (House* house : houses)
		delete house;
	return ok;
}

#endif
