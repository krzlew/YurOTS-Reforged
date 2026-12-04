//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - item trees stored as database rows
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __ITEMROWS_H
#define __ITEMROWS_H

#ifdef __USE_MYSQL__

#include <iostream>
#include <map>
#include <string>
#include <vector>

#include <libxml/parser.h>

#include "container.h"
#include "database.h"
#include "item.h"

// Items are stored one row per item: (owner columns..., sid, pid, itemtype,
// count, attributes). sid numbers the items from FIRST_SID; pid is the sid of
// the parent container, or a smaller number that says where a top-level item
// lies (an inventory slot, a depot id, 0 for a house tile).
namespace itemrows {

const int FIRST_SID = 101;

// The attributes Item::serialize() writes, except "count", as a blob.
std::string packAttributes(xmlNodePtr node);
void unpackAttributes(const std::string& blob, xmlNodePtr node);

// Inserts rows in batches to keep each statement small; tail ends each statement.
bool insertRows(Database& db, const std::string& head, const std::vector<std::string>& rows,
                const std::string& tail = "");

// Appends rows for item and everything inside it. owner is the first columns
// of each row without the trailing comma, e.g. "5" or "3,160,54,7".
void addItemRows(std::vector<std::string>& rows, const std::string& owner, Item* item, int& sid, int parentId);

// Same for an <item> node as written by Item::serialize(), with the items of a
// container in an <inside> child (as in houseitems.xml).
void addNodeRows(std::vector<std::string>& rows, const std::string& owner, xmlNodePtr node, int& sid, int parentId);

// Builds the items of a query that returns sid, pid, itemtype, count and
// attributes in sid order, so a container comes before the items inside it.
// place(row, pid, item, container) puts a top-level item and returns false
// when it can't; label names the owner in log messages.
template <typename Place>
void loadItems(Database& db, const std::string& query, const std::string& label, Place place)
{
	DBResultPtr result = db.storeQuery(query);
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
			std::cout << label << ": unknown item " << itemId << std::endl;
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
			placed = place(*result, parentId, item, container);

		if (!placed)
		{
			std::cout << label << ": item " << sid << " has no place" << std::endl;
			delete item;
			continue;
		}
		if (container)
			containers[sid] = container;
	}
}

} // namespace itemrows

#endif // __USE_MYSQL__

#endif
