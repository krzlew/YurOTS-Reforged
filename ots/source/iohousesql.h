//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - house owners, access lists and items in MySQL/MariaDB
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __IOHOUSESQL_H
#define __IOHOUSESQL_H

#if defined(__USE_MYSQL__) && defined(TLM_HOUSE_SYSTEM)

#include <functional>
#include <string>
#include <vector>

#include "houses.h"
#include "itemrows.h"

class Game;

// Tables houses, house_lists and house_items (see sql/schema.sql). The house
// definitions themselves (tiles, entrance) stay in data/houses.xml.
class IOHouseSQL
{
public:
	// adds the rows of house_items for one house, see itemrows::addItemRows();
	// each row starts with "house_id,posx,posy,posz"
	typedef std::function<void(House*, std::vector<std::string>&)> ItemRows;

	// creates the tables when a database from before 0.11.0 lacks them
	static bool ensureTables();
	// true when no house was ever saved to the database
	static bool isEmpty();
	// replaces all house rows in one transaction
	static bool save(const std::vector<House*>& houses, const ItemRows& itemRows);
	// owners, lists and items of houses whose tiles are on the map
	static bool load(const std::vector<House*>& houses, Game* game);
	// `yurots --import-xml`: data/houses/*.xml and houseitems.xml, without the map
	static bool importXml(int& imported);
};

#endif

#endif
