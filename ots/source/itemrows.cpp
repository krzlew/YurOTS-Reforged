//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - item trees stored as database rows
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifdef __USE_MYSQL__

#include "itemrows.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <sstream>

namespace itemrows {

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

// the row of one item node, without its children
void addRow(std::vector<std::string>& rows, const std::string& owner, xmlNodePtr node, int itemId, int sid, int parentId)
{
	char* count = (char*)xmlGetProp(node, (const xmlChar*)"count");
	std::string attributes = packAttributes(node);
	std::ostringstream row;
	row << "(" << owner << "," << sid << "," << parentId << "," << itemId << ","
	    << (count ? strtol(count, NULL, 10) : 0) << ","
	    << (attributes.empty() ? std::string("NULL") : Database::instance().escape(attributes)) << ")";
	if (count)
		xmlFree(count);
	rows.push_back(row.str());
}

} // namespace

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

bool insertRows(Database& db, const std::string& head, const std::vector<std::string>& rows, const std::string& tail)
{
	const size_t batch = 200;
	for (size_t i = 0; i < rows.size(); i += batch)
	{
		if (!db.execute(head + joinRows(rows, i, std::min(rows.size(), i + batch)) + tail))
			return false;
	}
	return true;
}

void addItemRows(std::vector<std::string>& rows, const std::string& owner, Item* item, int& sid, int parentId)
{
	int mySid = sid++;
	xmlNodePtr node = item->serialize();
	addRow(rows, owner, node, item->getID(), mySid, parentId);
	xmlFreeNode(node);

	// same child order as the XML saves (last item first), so loading restores it
	Container* container = dynamic_cast<Container*>(item);
	if (container)
	{
		for (int i = (int)container->size() - 1; i >= 0; --i)
			addItemRows(rows, owner, container->getItem(i), sid, mySid);
	}
}

void addNodeRows(std::vector<std::string>& rows, const std::string& owner, xmlNodePtr node, int& sid, int parentId)
{
	char* id = (char*)xmlGetProp(node, (const xmlChar*)"id");
	int itemId = id ? atoi(id) : 0;
	if (id)
		xmlFree(id);
	if (itemId <= 0)
		return;

	int mySid = sid++;
	addRow(rows, owner, node, itemId, mySid, parentId);

	for (xmlNodePtr child = node->children; child; child = child->next)
	{
		if (strcmp((const char*)child->name, "inside") != 0)
			continue;
		for (xmlNodePtr inner = child->children; inner; inner = inner->next)
		{
			if (strcmp((const char*)inner->name, "item") == 0)
				addNodeRows(rows, owner, inner, sid, mySid);
		}
	}
}

} // namespace itemrows

#endif // __USE_MYSQL__
