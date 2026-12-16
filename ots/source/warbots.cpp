//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - bots for war mode
//////////////////////////////////////////////////////////////////////

#include "warbots.h"

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <iostream>
#include <set>

#include "game.h"
#include "ioplayer.h"
#include "luascript.h"
#include "networkmessage.h"
#include "protocol76.h"
#include "spells.h"
#include "status.h"
#include "tile.h"
#include "tools.h"

extern Game g_game;
extern Spells spells;
extern LuaScript g_config;

namespace {

// Tuning. A bot should feel like an easy opponent, so it reacts and casts
// slower than a player can.
const int64_t TICK_MS = 200;
const int64_t BALANCE_MS = 2000;           // how often the number of bots is matched to the people online
const int64_t RESPAWN_MS = 10000;          // back in the game this long after dying
const int REACT_MIN_MS = 800, REACT_MAX_MS = 1600;   // before attacking a new target
const int RUNE_MIN_MS = 3000, RUNE_MAX_MS = 4000;    // between attack runes (a player: 2 s)
const int SPELL_MIN_MS = 6000, SPELL_MAX_MS = 9000;  // between a knight's exori
// heals below a health picked in a range, not every time, and runs from its target
// to heal when nearly dead, until it is back over FLEE_UNTIL. Sorcerers and druids
// have the least health and are hit hardest, so they heal earlier and more surely
struct Healing { int minPercent, maxPercent, chancePercent, fleeBelowPercent; };
const Healing HEAL_FIGHTER = {30, 50, 70, 10};   // knights and paladins
const Healing HEAL_MAGE = {55, 75, 85, 25};      // sorcerers and druids
const int FLEE_UNTIL_PERCENT = 50;
const int64_t HEAL_COOLDOWN_MS = 2000;
const int ROAM_STEPS = 20;                 // bots without a target roam this many steps around the temple's way out
const int FIELD_MAX_TILES = 100000;        // the field around the way out is mapped this far, to always find the way back
const int FIELD_MIN_TILES = 80;            // open ground outside a protection zone, not a pocket in the temple
const int ROUTE_NODES = 500;               // pathfinding limit for the way back (Map keeps 512 nodes)
const int64_t STUCK_MS = 4000;             // wanting to move without moving: give up on that
const int64_t IGNORE_MS = 20000;           // how long an unreachable target is left alone
const int64_t NO_HIT_MS = 8000;            // fighting this long without hitting: give up on that target
const int64_t FIGHT_MAX_MS = 60000;        // no one died in this long (both heal): leave it
const int64_t UNREACHABLE_MS = 10000;      // shooting through a window this long, with no way to walk there: give up
const int CALM_MIN_MS = 5000, CALM_MAX_MS = 15000;   // wandering after a login, so bots spread out
const int DODGE_CHANCE_PERCENT = 60;       // in a fight, how often a free step moves the bot aside
const int DODGE_PAUSE_MAX_MS = 500;        // and a short random pause after it, so it isn't a pattern
const int EXORI_MANA = 100;                // spells.xml: a war knight has mana for a few

const std::string BOT_PREFIX = "[Bot] ";

const unsigned short RUNE_SD = 2268, RUNE_GFB = 2304, RUNE_HMM = 2311, RUNE_UH = 2273, RUNE_MANA = 2275;

const char* nameFor(playervoc_t voc)
{
	switch (voc) {
		case VOCATION_SORCERER: return "Sorcerer";
		case VOCATION_DRUID: return "Druid";
		case VOCATION_PALADIN: return "Paladin";
		default: return "Knight";
	}
}

const playervoc_t ROTATION[] = {VOCATION_KNIGHT, VOCATION_PALADIN, VOCATION_SORCERER, VOCATION_DRUID};

int distance(const Position& a, const Position& b)
{
	return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y));
}

uint64_t key(const Position& p)
{
	return (uint64_t)p.x | ((uint64_t)p.y << 16) | ((uint64_t)p.z << 32);
}

bool walkable(const Position& p)
{
	Tile* tile = g_game.getTile(p);
	return tile && tile->isBlocking(BLOCK_SOLID | BLOCK_PATHFIND, true) == RET_NOERROR;
}

// how much room there is to move around a tile (0 to 24): low in a corner or a nook
int roomAround(const Position& p)
{
	int room = 0;
	for (int dx = -2; dx <= 2; ++dx)
		for (int dy = -2; dy <= 2; ++dy) {
			if (!dx && !dy)
				continue;
			Position n(p.x + dx, p.y + dy, p.z);
			Tile* tile = g_game.getTile(n);
			if (tile && !tile->isPz() && walkable(n))
				++room;
		}
	return room;
}

int manhattan(const Position& a, const Position& b)
{
	return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

} // namespace

WarBots& WarBots::instance()
{
	static WarBots bots;
	return bots;
}

void WarBots::start(int always, int minPlayers)
{
	if (!g_config.WAR_MODE)
		return;
	fixed = std::max(0, always);
	minimum = std::max(0, minPlayers);
	balance(OTSYS_TIME());
	schedule();
}

int WarBots::add(int n, playervoc_t vocation)
{
	if (!g_config.WAR_MODE)
		return 0;
	// the ones that can't log in now (no free tile by the temple, no room on the
	// server) still count, and the next balance brings them in
	int added = spawn(n, vocation);
	fixed += n;
	schedule();
	return added;
}

int WarBots::remove(int n)
{
	if (n < 0) {
		fixed = 0;
		minimum = 0;
	}
	else
		fixed = std::max(0, fixed - n);

	int removed = 0;
	while (!bots.empty() && (n < 0 || removed < n)) {
		release(bots.back());
		bots.pop_back();
		++removed;
	}
	if (bots.empty() && !fixed && !minimum && eventId) {
		g_game.stopEvent(eventId);
		eventId = 0;
	}
	return removed;
}

void WarBots::setMinPlayers(int n)
{
	minimum = std::max(0, n);
	nextBalance = 0;	// at the next tick
	schedule();
}

int WarBots::spawn(int n, playervoc_t vocation)
{
	int added = 0;
	for (int i = 0; i < n; ++i) {
		Bot bot;
		bot.vocation = vocation == VOCATION_NONE ? scarcest() : vocation;
		bot.name = nameFor(bot.vocation);
		bot.nick = pickNick(bot.name);
		bot.female = random_range(0, 1) == 1;
		if (!login(bot))
			break;
		bots.push_back(bot);
		++added;
	}
	return added;
}

playervoc_t WarBots::scarcest()
{
	// the vocation with the fewest bots; ties go round, so a fresh start mixes them
	playervoc_t best = VOCATION_NONE;
	int fewest = 0;
	for (int i = 0; i < 4; ++i) {
		playervoc_t voc = ROTATION[(nextVocation + i) % 4];
		int have = (int)std::count_if(bots.begin(), bots.end(), [voc](const Bot& b) { return b.vocation == voc; });
		if (best == VOCATION_NONE || have < fewest) {
			best = voc;
			fewest = have;
		}
	}
	++nextVocation;
	return best;
}

int WarBots::people() const
{
	// players who aren't bots or GMs
	int n = 0;
	for (AutoList<Player>::listiterator it = Player::listPlayer.list.begin(); it != Player::listPlayer.list.end(); ++it) {
		Player* player = it->second;
		if (player->access == 0 && player->getName().compare(0, BOT_PREFIX.size(), BOT_PREFIX) != 0)
			++n;
	}
	return n;
}

int WarBots::wanted(bool leaveRoom) const
{
	int want = std::max(fixed, minimum - people());
	if (leaveRoom) {
		// never the last free place: a player must be able to log in, and then a bot leaves
		int alive = (int)std::count_if(bots.begin(), bots.end(), [](const Bot& b) { return b.player != nullptr; });
		int others = (int)g_game.getPlayersOnline() - alive;
		want = std::min(want, std::max(0, (int)g_game.max_players - others - 1));
	}
	return want;
}

void WarBots::balance(int64_t now)
{
	if (now < nextBalance)
		return;
	nextBalance = now + BALANCE_MS;

	int have = (int)bots.size();
	int want = wanted(true);
	if (have < want) {
		spawn(want - have, VOCATION_NONE);
		return;
	}

	int excess = have - wanted(false);
	if (excess <= 0)
		return;
	// a dead bot doesn't come back first; then one that isn't fighting logs out,
	// of the vocation with the most bots. A bot in a fight stays until it ends
	for (std::vector<Bot>::iterator it = bots.begin(); it != bots.end() && excess > 0; ) {
		if (!it->player) {
			it = bots.erase(it);
			--excess;
		}
		else
			++it;
	}
	while (excess > 0) {
		std::vector<Bot>::iterator leave = bots.end();
		int most = 0;
		for (std::vector<Bot>::iterator it = bots.begin(); it != bots.end(); ++it) {
			if (it->target || it->fleeing || !it->player || it->player->isRemoved)
				continue;
			playervoc_t voc = it->vocation;
			int same = (int)std::count_if(bots.begin(), bots.end(), [voc](const Bot& b) { return b.vocation == voc; });
			if (same >= most) {	// the newest of them
				leave = it;
				most = same;
			}
		}
		if (leave == bots.end())
			break;	// all in a fight: next time
		release(*leave);
		bots.erase(leave);
		--excess;
	}
}

std::string WarBots::pickNick(const std::string& character)
{
	// "Knight 1", "Knight 2", ...: the lowest number no bot of that character has
	for (int n = 1; ; ++n) {
		std::string nick = character + " " + std::to_string(n);
		bool taken = false;
		for (const Bot& bot : bots)
			taken = taken || bot.nick == nick;	// a dead bot keeps its name too
		if (!taken)
			return nick;
	}
}

static const Healing& healing(playervoc_t vocation)
{
	return vocation == VOCATION_SORCERER || vocation == VOCATION_DRUID? HEAL_MAGE : HEAL_FIGHTER;
}

void WarBots::setSex(Player* player, bool female)
{
	// the female outfits follow the male ones in the same order, 8 ids later
	int offset = player->looktype - (player->sex == PLAYERSEX_FEMALE? PLAYER_FEMALE_1 : PLAYER_MALE_1);
	if (offset < 0 || offset >= PLAYER_FEMALE_1 - PLAYER_MALE_1)
		return;	// not a player outfit (a GM's, say): leave it
	player->sex = female? PLAYERSEX_FEMALE : PLAYERSEX_MALE;
	player->looktype = (female? PLAYER_FEMALE_1 : PLAYER_MALE_1) + offset;
	player->lookmaster = player->looktype;
}

bool WarBots::login(Bot& bot)
{
	// the same steps as a login from the client (otserv.cpp), without a socket:
	// everything sent to the bot is dropped when the buffer is flushed
	Protocol76* protocol = new Protocol76(-1);
	Player* player = new Player(bot.name, protocol);
	player->useThing();
	player->setID();

	int placeInQueue = -1;
	if (!IOPlayer::instance()->loadPlayer(player, bot.name)) {
		g_game.FreeThing(player);
		return false;
	}
	// so players know who they fight; it also keeps bots out of the website's
	// online flags, which go by the character's name
	player->name = BOT_PREFIX + bot.nick;
	setSex(player, bot.female);
	if (!g_game.placeCreature(player->pos, player, &placeInQueue)) {
		g_game.FreeThing(player);
		return false;
	}

	Status::instance()->addPlayer();
	player->lastlogin = std::time(NULL);

	gateFor(player->masterPos);	// finds the way out and the pockets once per temple
	bot.player = player;
	bot.target = 0;
	bot.hasGoal = false;
	bot.respawnAt = 0;
	bot.route.clear();
	bot.healBelow = random_range(healing(bot.vocation).minPercent, healing(bot.vocation).maxPercent);
	bot.fleeing = false;
	bot.calmUntil = OTSYS_TIME() + random_range(CALM_MIN_MS, CALM_MAX_MS);
	return true;
}

void WarBots::release(Bot& bot)
{
	if (!bot.player)
		return;
	if (!bot.player->isRemoved)
		bot.player->kickPlayer();
	Status::instance()->removePlayer();
	g_game.FreeThing(bot.player);
	bot.player = nullptr;
	bot.target = 0;
}

void WarBots::schedule()
{
	if (eventId || (bots.empty() && !fixed && !minimum))
		return;
	eventId = g_game.addEvent(makeTask(TICK_MS, std::bind(&WarBots::tick, this, std::placeholders::_1)));
}

void WarBots::tick(Game*)
{
	OTSYS_THREAD_LOCK_CLASS lockClass(g_game.gameLock, "WarBots::tick()");
	eventId = 0;

	int64_t now = OTSYS_TIME();
	for (Bot& bot : bots)
		think(bot, now);
	balance(now);

	g_game.flushSendBuffers();
	schedule();
}

void WarBots::think(Bot& bot, int64_t now)
{
	Player* self = bot.player;
	if (!self) {
		if (now >= bot.respawnAt && g_game.getGameState() == GAME_STATE_NORMAL)
			login(bot);
		return;
	}
	if (self->isRemoved) {
		// died, or was kicked: come back like a player logging in again
		release(bot);
		bot.respawnAt = now + RESPAWN_MS;
		return;
	}

	self->notAfk();

	const Healing& heal = healing(bot.vocation);
	if (self->health <= self->healthmax * heal.fleeBelowPercent / 100)
		bot.fleeing = true;
	else if (self->health >= self->healthmax * FLEE_UNTIL_PERCENT / 100)
		bot.fleeing = false;

	if (self->health < self->healthmax * bot.healBelow / 100 && now >= bot.nextHeal) {
		bot.nextHeal = now + HEAL_COOLDOWN_MS;
		if (bot.fleeing || random_range(1, 100) <= heal.chancePercent) {
			castRune(self, RUNE_UH, self->pos);
			bot.healBelow = random_range(heal.minPercent, heal.maxPercent);
		}
	}

	Player* target = bot.target ? g_game.getPlayerByID(bot.target) : nullptr;
	if (target && !validTarget(self, target))
		target = nullptr;
	if (!target && now >= bot.nextTargetSearch && now >= bot.calmUntil) {
		bot.nextTargetSearch = now + 1000;
		target = findTarget(self, now < bot.ignoredUntil ? bot.ignored : 0);
		if (target)
			bot.attackFrom = now + random_range(REACT_MIN_MS, REACT_MAX_MS);
	}

	unsigned long targetId = target ? target->getID() : 0;
	if (targetId != bot.target) {
		bot.target = targetId;
		bot.lastHit = now;
		bot.fightStart = now;
		bot.reachableAt = now;
		bot.targetHealth = target ? target->health : 0;
		if (!targetId && self->attackedCreature)
			g_game.playerSetAttackedCreature(self, 0);
	}
	if (target && target->health < bot.targetHealth)
		bot.lastHit = now;	// the fight is going somewhere
	if (target)
		bot.targetHealth = target->health;

	if (target && now >= bot.nextReachCheck) {
		bot.nextReachCheck = now + 1000;
		if (distance(self->pos, target->pos) <= 1 ||
		    !g_game.map->getPathTo(self, self->pos, target->pos, false, false, ROUTE_NODES).empty())
			bot.reachableAt = now;
	}
	if (target && !bot.fleeing && now >= bot.attackFrom &&
	    (now - bot.lastHit > NO_HIT_MS || now - bot.reachableAt > UNREACHABLE_MS ||
	     now - bot.fightStart > FIGHT_MAX_MS)) {
		// a wall, a ledge, no line of sight: neither side gets hurt. Or a window: both
		// do, from spots the other can't walk to. Leave this one and go back towards
		// the temple's way out to find someone else
		giveUp(bot, target, now);
		target = nullptr;
		targetId = 0;
	}

	playervoc_t voc = self->getVocation();
	if (bot.fleeing && self->attackedCreature)
		g_game.playerSetAttackedCreature(self, 0);	// running away, not fighting
	if (target && now >= bot.attackFrom && !bot.fleeing) {
		if (self->attackedCreature != targetId)
			g_game.playerSetAttackedCreature(self, targetId);

		if (voc != VOCATION_KNIGHT && now >= bot.nextRune &&
		    g_game.map->canThrowObjectTo(self->pos, target->pos) == RET_NOERROR) {
			// paladins: sudden death or heavy magic missile; sorcerers and druids: sudden death or great fireball
			unsigned short rune = random_range(1, 3) == 1 ? (voc == VOCATION_PALADIN ? RUNE_HMM : RUNE_GFB) : RUNE_SD;
			if (castRune(self, rune, target->pos))
				bot.lastHit = now;
			bot.nextRune = now + random_range(RUNE_MIN_MS, RUNE_MAX_MS);
		}
		else if (voc == VOCATION_KNIGHT) {
			// exori takes a good part of a knight's mana: one blow now and then,
			// and a mana rune (instead of an attack rune) to get it back
			if (self->mana >= EXORI_MANA && now >= bot.nextSpell && distance(self->pos, target->pos) <= 1) {
				bool refused = false;
				if (g_game.creatureSaySpell(self, "exori", &refused))
					g_game.creatureSay(self, SPEAK_SAY, "exori");
				bot.nextSpell = now + random_range(SPELL_MIN_MS, SPELL_MAX_MS);
			}
			else if (self->mana < EXORI_MANA && now >= bot.nextRune) {
				castRune(self, RUNE_MANA, self->pos);
				bot.nextRune = now + random_range(RUNE_MIN_MS, RUNE_MAX_MS);
			}
		}
	}

	if (self->getSleepTicks() > 0)
		return;

	if (!(self->pos == bot.lastPos)) {
		bot.lastPos = self->pos;
		bot.lastProgress = now;
	}
	bool stuck = now - bot.lastProgress > STUCK_MS;

	if ((stuck || !target) && self->pos.z != gateFor(self->masterPos).z) {
		// off the field's floor (up a stair) with nothing to do there: bots can't
		// path between floors, so back to the temple
		g_game.teleport(self, self->masterPos);
		bot.route.clear();
		bot.hasGoal = false;
		bot.lastProgress = now;
		return;
	}

	Tile* here = g_game.getTile(self->pos);
	if (target && here && (here->isPz() || pockets.count(key(self->pos)))) {
		// no one fights in a protection zone: out through the temple's way out first
		const Position& gate = gateFor(self->masterPos);
		if (!(bot.goal == gate)) {
			bot.goal = gate;
			bot.hasGoal = true;
			bot.route.clear();
		}
		if (!stuck) {
			followRoute(bot);
			return;
		}
	}

	if (target && bot.fleeing) {
		bot.lastProgress = now;
		stepAway(self, target->pos);
		return;
	}

	if (target) {
		// how far from the target it fights: knights next to it, paladins close
		// behind, sorcerers and druids a bit further
		int minDist = 3, maxDist = 5;
		if (voc == VOCATION_KNIGHT)
			minDist = maxDist = 1;
		else if (voc == VOCATION_PALADIN)
			minDist = 2, maxDist = 4;

		int dist = distance(self->pos, target->pos);
		bool sight = voc == VOCATION_KNIGHT || g_game.map->canThrowObjectTo(self->pos, target->pos) == RET_NOERROR;
		if (dist <= maxDist && !sight && !stuck) {
			walkTowards(self, target->pos, false);	// in range but behind something: find a line of sight
			return;
		}
		if (dist <= maxDist) {
			bot.lastProgress = now;
			if (dist < minDist)
				stepAway(self, target->pos);
			else if (now >= bot.nextDodge && random_range(1, 100) <= DODGE_CHANCE_PERCENT) {
				// keep moving inside that range, so it is harder to aim at
				dodge(self, target, minDist, maxDist);
				bot.nextDodge = now + random_range(0, DODGE_PAUSE_MAX_MS);
			}
			return;
		}
		if (stuck) {
			// can't reach it (a wall, a river): leave it alone for a while
			giveUp(bot, target, now);
			return;
		}
		walkTowards(self, target->pos, false);
		return;
	}

	// no one to fight: roam the field around where the temple opens to it
	if (!bot.hasGoal || self->pos == bot.goal || stuck || random_range(1, 60) == 1) {
		bot.hasGoal = pickWanderGoal(bot);
		bot.route.clear();
		bot.lastProgress = now;
	}
	if (bot.hasGoal)
		followRoute(bot);
}

bool WarBots::validTarget(Player* self, Player* target)
{
	if (target == self || target->isRemoved || target->pos.z != self->pos.z)
		return false;
	if (std::abs(target->pos.x - self->pos.x) > 7 || std::abs(target->pos.y - self->pos.y) > 5)
		return false;
	Tile* tile = g_game.getTile(target->pos);
	if (!tile || tile->isPz())
		return false;
	return g_game.canAttackTarget(self, target);
}

Player* WarBots::findTarget(Player* self, unsigned long ignored)
{
	SpectatorVec list;
	g_game.getSpectators(Range(self->pos, false), list);

	Player* best = nullptr;
	int bestDist = 0;
	for (Creature* creature : list) {
		Player* player = dynamic_cast<Player*>(creature);
		if (!player || player->getID() == ignored || !validTarget(self, player))
			continue;
		int dist = distance(self->pos, player->pos);
		if (!best || dist < bestDist) {
			best = player;
			bestDist = dist;
		}
	}
	return best;
}

bool WarBots::castRune(Player* self, unsigned short runeId, const Position& at)
{
	// the rune's spell, without an item: bots never run out of runes
	std::map<unsigned short, Spell*>* runes = spells.getAllRuneSpells();
	std::map<unsigned short, Spell*>::iterator it = runes->find(runeId);
	if (it == runes->end())
		return false;
	std::string var;
	return it->second->getSpellScript()->castSpell(self, at, var);
}

void WarBots::giveUp(Bot& bot, Player* target, int64_t now)
{
	bot.ignored = target->getID();
	bot.ignoredUntil = now + IGNORE_MS;
	bot.target = 0;
	if (bot.player->attackedCreature)
		g_game.playerSetAttackedCreature(bot.player, 0);
	bot.goal = gateFor(bot.player->masterPos);
	bot.hasGoal = true;
	bot.route.clear();
	bot.lastProgress = now;
}

void WarBots::walkTowards(Player* self, const Position& to, bool creaturesBlock)
{
	std::list<Position> route = g_game.map->getPathTo(self, self->pos, to, creaturesBlock, false, 100);
	if (!route.empty() && route.front() == self->pos)
		route.pop_front();

	Position next;
	if (!route.empty())
		next = route.front();
	else {
		// no path: a plain step in the right direction, along the longer way
		next = self->pos;
		if (std::abs(to.x - self->pos.x) >= std::abs(to.y - self->pos.y))
			next.x += (to.x > self->pos.x) - (to.x < self->pos.x);
		else
			next.y += (to.y > self->pos.y) - (to.y < self->pos.y);
	}
	if (next == to && !creaturesBlock)
		return;	// the target stands there
	if (next == self->pos)
		return;

	step(self, next);
}

void WarBots::stepAway(Player* self, const Position& from)
{
	// away from it, but not into a corner or a nook, where it gets caught: a step is
	// worth its distance from the threat and the room around it. Never closer, and
	// north, east, south or west rather than diagonally, as players walk
	int dist = manhattan(self->pos, from);
	Position best = self->pos;
	int bestScore = 3 * dist + roomAround(self->pos);
	for (int dx = -1; dx <= 1; ++dx) {
		for (int dy = -1; dy <= 1; ++dy) {
			if (!dx && !dy)
				continue;
			Position p(self->pos.x + dx, self->pos.y + dy, self->pos.z);
			Tile* tile = g_game.getTile(p);
			if (!tile || tile->isPz() || pockets.count(key(p)) || tile->isBlocking(BLOCK_SOLID | BLOCK_PATHFIND) != RET_NOERROR)
				continue;
			int to = manhattan(p, from);
			if (to < dist)
				continue;
			int score = 3 * to + roomAround(p) - (dx && dy ? 2 : 0);
			if (score > bestScore) {
				best = p;
				bestScore = score;
			}
		}
	}
	if (best == self->pos)
		return;
	step(self, best);
}

const Position& WarBots::gateFor(const Position& temple)
{
	std::map<uint64_t, Position>::iterator found = gates.find(key(temple));
	if (found != gates.end())
		return found->second;

	// walk out from the temple; the first tile outside the protection zone that
	// opens to a large field (not a pocket inside the temple) is the way out
	Position gate = temple;
	std::set<uint64_t> seen;
	std::list<Position> queue;
	queue.push_back(temple);
	seen.insert(key(temple));
	while (!queue.empty() && seen.size() < 5000) {
		Position p = queue.front();
		queue.pop_front();
		Tile* tile = g_game.getTile(p);
		if (tile && !tile->isPz() && !pockets.count(key(p))) {
			// how big is the open ground here?
			std::set<uint64_t> field;
			std::list<Position> flood;
			flood.push_back(p);
			field.insert(key(p));
			while (!flood.empty() && (int)field.size() < FIELD_MIN_TILES) {
				Position f = flood.front();
				flood.pop_front();
				for (int dx = -1; dx <= 1; ++dx)
					for (int dy = -1; dy <= 1; ++dy) {
						Position n(f.x + dx, f.y + dy, f.z);
						Tile* t = g_game.getTile(n);
						if (t && !t->isPz() && walkable(n) && field.insert(key(n)).second)
							flood.push_back(n);
					}
			}
			if ((int)field.size() >= FIELD_MIN_TILES) {
				gate = p;
				break;
			}
			pockets.insert(field.begin(), field.end());
		}
		for (int dx = -1; dx <= 1; ++dx)
			for (int dy = -1; dy <= 1; ++dy) {
				Position n(p.x + dx, p.y + dy, p.z);
				if (walkable(n) && seen.insert(key(n)).second)
					queue.push_back(n);
			}
	}
	std::cout << ":: War bots: temple " << temple << " opens to the field at " << gate << std::endl;
	return gates[key(temple)] = gate;
}

const std::unordered_map<uint64_t, int>& WarBots::fieldFor(const Position& temple)
{
	std::map<uint64_t, std::unordered_map<uint64_t, int>>::iterator found = fields.find(key(temple));
	if (found != fields.end())
		return found->second;

	// steps from the way out to every tile a bot can walk on from there, through
	// protection zones too: a hall that only opens through the temple still leads back
	std::unordered_map<uint64_t, int>& field = fields[key(temple)];
	const Position gate = gateFor(temple);
	std::list<Position> queue;
	queue.push_back(gate);
	field[key(gate)] = 0;
	int farthest = 0;
	while (!queue.empty() && (int)field.size() < FIELD_MAX_TILES) {
		Position p = queue.front();
		queue.pop_front();
		int steps = field[key(p)];
		farthest = std::max(farthest, steps);
		for (int dx = -1; dx <= 1; ++dx)
			for (int dy = -1; dy <= 1; ++dy) {
				Position n(p.x + dx, p.y + dy, p.z);
				Tile* tile = g_game.getTile(n);
				if (!tile || !walkable(n) || field.count(key(n)))
					continue;
				field[key(n)] = steps + 1;
				queue.push_back(n);
			}
	}

	// where bots roam: a few steps from the way out over open ground only, so not
	// into a hall that opens through the temple
	std::vector<Position>& roam = roams[key(temple)];
	std::unordered_map<uint64_t, int> open;
	queue.push_back(gate);
	open[key(gate)] = 0;
	while (!queue.empty()) {
		Position p = queue.front();
		queue.pop_front();
		roam.push_back(p);
		int steps = open[key(p)];
		if (steps >= ROAM_STEPS)
			continue;
		for (int dx = -1; dx <= 1; ++dx)
			for (int dy = -1; dy <= 1; ++dy) {
				Position n(p.x + dx, p.y + dy, p.z);
				Tile* tile = g_game.getTile(n);
				if (!tile || tile->isPz() || pockets.count(key(n)) || !walkable(n) || open.count(key(n)))
					continue;
				open[key(n)] = steps + 1;
				queue.push_back(n);
			}
	}
	std::cout << ":: War bots: " << field.size() << " tiles to walk, up to " << farthest
	          << " steps from " << gate << ", " << roam.size() << " to roam" << std::endl;
	return field;
}

bool WarBots::stepTowardsGate(Player* self)
{
	const std::unordered_map<uint64_t, int>& field = fieldFor(self->masterPos);
	std::unordered_map<uint64_t, int>::const_iterator here = field.find(key(self->pos));
	if (here == field.end() || here->second == 0)
		return false;
	// north, east, south or west first, as players walk
	for (int diagonal = 0; diagonal <= 1; ++diagonal)
		for (int dx = -1; dx <= 1; ++dx)
			for (int dy = -1; dy <= 1; ++dy) {
				if ((!dx && !dy) || (dx && dy) != (diagonal == 1))
					continue;
				Position n(self->pos.x + dx, self->pos.y + dy, self->pos.z);
				std::unordered_map<uint64_t, int>::const_iterator it = field.find(key(n));
				if (it == field.end() || it->second >= here->second)
					continue;
				Tile* tile = g_game.getTile(n);
				if (!tile || tile->isBlocking(BLOCK_SOLID | BLOCK_PATHFIND) != RET_NOERROR)
					continue;	// someone stands there
				step(self, n);
				return true;
			}
	return false;
}

bool WarBots::pickWanderGoal(Bot& bot)
{
	// a tile of open ground a few steps from the way out
	Player* self = bot.player;
	fieldFor(self->masterPos);
	const std::vector<Position>& roam = roams[key(self->masterPos)];
	if (!roam.empty()) {
		bot.goal = roam[random_range(0, (int)roam.size() - 1)];
		return true;
	}
	bot.goal = gateFor(self->masterPos);
	return true;
}

void WarBots::followRoute(Bot& bot)
{
	Player* self = bot.player;
	if (!bot.route.empty() && bot.route.front() == self->pos)
		bot.route.pop_front();
	if (bot.route.empty()) {
		bot.route = g_game.map->getPathTo(self, self->pos, bot.goal, true, false, ROUTE_NODES);
		if (!bot.route.empty() && bot.route.front() == self->pos)
			bot.route.pop_front();
	}
	if (bot.route.empty()) {
		// too far for the pathfinder: back towards the way out over the mapped field,
		// which leads out of a dead end, and try again from closer
		if (!stepTowardsGate(self))
			walkTowards(self, bot.goal, true);
		return;
	}
	Position next = bot.route.front();
	if (distance(next, self->pos) > 1) {
		bot.route.clear();	// pushed off the route
		return;
	}
	step(self, next);
	if (!(self->pos == next))
		bot.route.clear();	// blocked (another player): plan again next time
}

void WarBots::dodge(Player* self, Player* target, int minDist, int maxDist)
{
	// north, east, south or west, as players move; a diagonal only when none fits
	std::vector<Position> options;
	for (int diagonal = 0; diagonal <= 1 && options.empty(); ++diagonal)
	for (int dx = -1; dx <= 1; ++dx) {
		for (int dy = -1; dy <= 1; ++dy) {
			if ((!dx && !dy) || (dx && dy) != (diagonal == 1))
				continue;
			Position p(self->pos.x + dx, self->pos.y + dy, self->pos.z);
			int dist = distance(p, target->pos);
			if (dist < minDist || dist > maxDist)
				continue;
			Tile* tile = g_game.getTile(p);
			if (!tile || tile->isPz() || pockets.count(key(p)) || tile->isBlocking(BLOCK_SOLID | BLOCK_PATHFIND) != RET_NOERROR)
				continue;
			if (maxDist > 1 && g_game.map->canThrowObjectTo(p, target->pos) != RET_NOERROR)
				continue;	// keep a line of sight for the runes
			options.push_back(p);
		}
	}
	if (options.empty())
		return;
	// any of them, as long as it isn't much tighter than the roomiest: out of nooks
	int most = 0;
	for (const Position& p : options)
		most = std::max(most, roomAround(p));
	std::vector<Position> roomy;
	for (const Position& p : options)
		if (roomAround(p) >= most - 3)
			roomy.push_back(p);
	step(self, roomy[random_range(0, (int)roomy.size() - 1)]);
}

void WarBots::step(Player* self, const Position& to)
{
	// never up or down stairs, a ladder hole or a teleport: the field is on one floor
	Tile* tile = g_game.getTile(to);
	if (!tile || tile->floorChange() || tile->getTeleportItem())
		return;
	// a diagonal step takes longer, as in 7.6: the next one waits an extra step
	bool diagonal = to.x != self->pos.x && to.y != self->pos.y;
	self->lastmove = OTSYS_TIME() + (diagonal ? self->getStepDuration() : 0);
	g_game.thingMove(self, self, to.x, to.y, to.z, 1);
}
