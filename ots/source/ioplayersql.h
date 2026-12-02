//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - players stored in MySQL/MariaDB
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __IOPLAYERSQL_H
#define __IOPLAYERSQL_H

#ifdef __USE_MYSQL__

#include <string>
#include <vector>

#include "ioplayer.h"
#include "player.h"

class IOPlayerSQL : protected IOPlayer {
  public:
	virtual const char* getSourceDescription(){return "Player source: SQL";};
	virtual bool loadPlayer(Player* player, std::string name);
	virtual bool savePlayer(Player* player);
	virtual bool playerExists(const std::string& name);
	// see importXmlToSql()
	static bool importXml();
	IOPlayerSQL();
	virtual ~IOPlayerSQL(){};

  private:
	void addItemRows(std::vector<std::string>& rows, unsigned long playerId, Item* item,
	                 unsigned long& sid, unsigned long parentSid, int location, int position);
};

// Copies every account, player and VIP list from data/ (XML) into the database.
// Used by `yurots --import-xml`; needs items.otb/items.xml loaded.
bool importXmlToSql();

#endif // __USE_MYSQL__

#endif
