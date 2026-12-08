//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - guilds in MySQL/MariaDB
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//////////////////////////////////////////////////////////////////////

#ifndef __IOGUILDSQL_H
#define __IOGUILDSQL_H

#if defined(__USE_MYSQL__) && defined(YUR_GUILD_SYSTEM)

#include <string>
#include <vector>

class Player;

// a player's guild as the Guild Master sees it
struct GuildOfPlayer {
	std::string guild;			// "" when in no guild
	int level = 0;				// guild_ranks.level: 3 leader, 2 vice-leader, 1 member
	bool owner = false;			// guilds.ownerid
	std::vector<std::string> invites;	// guilds that invited the player
};

// In SQL mode the website (MyAAC) and the Guild Master manage guilds in the
// tables guilds, guild_ranks, guild_membership and guild_invites, under the
// same rules.
class IOGuildSQL
{
public:
	static GuildOfPlayer playerGuild(const std::string& name);
	// The Guild Master's actions, as the website does them: found (arg: guild
	// name), invite, kick, pass, vice, member (arg: player name), join (arg:
	// guild name, or "" for the only invite), leave, nick (arg: nick, "" to
	// clear). Returns "" or what to tell the player. With check, only checks
	// (arg may be "" to check the actor alone). changed gets the names of the
	// players whose guild changed.
	static std::string guildAction(const std::string& action, Player* actor, const std::string& arg,
	                               bool check, std::vector<std::string>& changed);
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
