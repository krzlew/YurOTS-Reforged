//////////////////////////////////////////////////////////////////////
// OpenTibia - an opensource roleplaying game
//////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software Foundation,
// Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
//////////////////////////////////////////////////////////////////////
#ifdef YUR_BUILTIN_AAC

#include "aac.h"
#include "ioaccount.h"
#include "ioplayer.h"
#include "player.h"
#include "passwords.h"
#include "loginlimiter.h"
#include <fstream>
#include <mutex>
#include <random>
#include <sstream>
#include <regex>

std::string AccountCreator::process(std::string request, uint32_t ip)
{
	if (!g_config.ACCMAKER)
		return "Sorry, account creator disabled";

	std::regex pattern("^([a-zA-Z ]{3,20}),([a-zA-Z0-9]{3,20}),([01]),([1-4])$");
	std::smatch part;
	if (!std::regex_match(request, part, pattern))
		return "Sorry, invalid request format";

		// gm check
	if (tolower(request[0]) == 'g' && tolower(request[1]) == 'm')
		return "Sorry, name has GM prefix";

		// get data
	std::string name(part[1]);
	std::string pass(part[2]);
	int sex = std::string(part[3]).at(0) - '0';
	int voc = std::string(part[4]).at(0) - '0';

		// set rook mode
	if (g_config.ACCMAKER_ROOK)
		voc = 0;

		// one at a time: two requests must not get the same name or account number
	static std::mutex lock;
	std::lock_guard<std::mutex> guard(lock);

		// check if name exists
	if (IOPlayer::instance()->playerExists(name))
		return "Sorry, name already in use";

		// counts from here on, even if saving fails
	if (!g_accountLimiter.begin(ip, 0))
		return "Sorry, too many new accounts from your address, try again later";

		// create account
	long accnumber = uniqueAccountNumber();
	if (accnumber < 0)
		return "Sorry, not enough free account numbers";

	Account account;
	account.accnumber = accnumber;
	if (g_config.getGlobalString("sourcedata") == "SQL")	// XML account files have no salt
		account.salt = newPasswordSalt();
	account.password = hashPassword(pass, account.salt);
	account.charList.push_back(name);

		// load player template (same names as the website's character samples)
	static const char* templates[] = {"Rook Sample", "Sorcerer Sample", "Druid Sample", "Paladin Sample", "Knight Sample"};
	Player* player = new Player(name, NULL);
	if (!IOPlayer::instance()->loadPlayer(player, templates[voc]))
	{
		delete player;
		return "Sorry, vocation not available";
	}

		// fill with provided data
	player->setName(name);
	player->setAccountNumber(account.accnumber);
	player->setSex((playersex_t)sex);
	player->looktype = sex? PLAYER_MALE_1 : PLAYER_FEMALE_1;
	player->lookmaster = player->looktype;

		// save all to new files
	if (!IOAccount::instance()->saveAccount(account))
	{
		delete player;
		return "Sorry, could not create account";
	}

	if (!IOPlayer::instance()->savePlayer(player)) 
	{
		delete player;
		return "Sorry, could not create player";
	}

	delete player;
	return std::string("Your account number is ") + str(account.accnumber);
}

long AccountCreator::uniqueAccountNumber()
{
	static const long ACCNUM_MIN = 100000L, ACCNUM_MAX = 999999L;
	std::random_device random;
	std::uniform_int_distribution<long> pick(ACCNUM_MIN, ACCNUM_MAX);
	int maxAttempts = 10000;

	while (maxAttempts-- > 0)
	{
		long num = pick(random);
		if (!IOAccount::instance()->accountExists(num))
			return num;
	}

	return -1;
}

#endif //YUR_BUILTIN_AAC
