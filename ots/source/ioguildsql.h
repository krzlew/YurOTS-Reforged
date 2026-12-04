//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - guilds read from MySQL/MariaDB
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __IOGUILDSQL_H
#define __IOGUILDSQL_H

#if defined(__USE_MYSQL__) && defined(YUR_GUILD_SYSTEM)

class Player;

// In SQL mode the website (MyAAC) manages guilds in the tables guilds,
// guild_ranks, guild_membership and guild_invites; the server only reads them.
class IOGuildSQL
{
public:
	// sets the player's guild, rank and nick (or none) from the database
	static void loadPlayerGuild(Player* player);
	// `yurots --import-xml`: copies data/guilds.xml into the guild tables
	// (a guild that is there already is replaced)
	static bool importXml(int& imported);
	// first start in SQL mode: imports guilds.xml if no guild was ever created
	// in the database (so guilds deleted on the website don't come back)
	static bool importIfNew();
};

#endif

#endif
