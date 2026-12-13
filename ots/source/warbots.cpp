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
const int64_t RESPAWN_MS = 10000;          // back in the game this long after dying
const int REACT_MIN_MS = 800, REACT_MAX_MS = 1600;   // before attacking a new target
const int RUNE_MIN_MS = 3000, RUNE_MAX_MS = 4000;    // between attack runes (a player: 2 s)
const int SPELL_MIN_MS = 6000, SPELL_MAX_MS = 9000;  // between a knight's exori
const int HEAL_MIN_PERCENT = 30, HEAL_MAX_PERCENT = 50;   // heals below a health picked in this range
const int HEAL_CHANCE_PERCENT = 70;
const int FLEE_BELOW_PERCENT = 10;         // runs from its target to heal, until it is back over 50%
const int FLEE_UNTIL_PERCENT = 50;
const int64_t HEAL_COOLDOWN_MS = 2000;
const int ROAM_RADIUS = 15;                // bots without a target roam this far around the temple's way out
const int FIELD_MIN_TILES = 80;            // open ground outside a protection zone, not a pocket in the temple
const int ROUTE_NODES = 500;               // pathfinding limit for the way back (Map keeps 512 nodes)
const int64_t STUCK_MS = 4000;             // wanting to move without moving: give up on that
const int64_t IGNORE_MS = 20000;           // how long an unreachable target is left alone
const int64_t NO_HIT_MS = 8000;            // fighting this long without hitting: give up on that target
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

} // namespace

WarBots& WarBots::instance()
{
	static WarBots bots;
	return bots;
}

int WarBots::add(int n, playervoc_t vocation)
{
	if (!g_config.WAR_MODE)
		return 0;

	int added = 0;
	for (int i = 0; i < n; ++i) {
		playervoc_t voc = vocation;
		if (voc == VOCATION_NONE)
			voc = ROTATION[nextVocation++ % 4];

		Bot bot;
		bot.name = nameFor(voc);
		if (!login(bot))
			break;
		bots.push_back(bot);
		++added;
	}
	schedule();
	return added;
}

int WarBots::remove(int n)
{
	int removed = 0;
	while (!bots.empty() && (n < 0 || removed < n)) {
		release(bots.back());
		bots.pop_back();
		++removed;
	}
	if (bots.empty() && eventId) {
		g_game.stopEvent(eventId);
		eventId = 0;
	}
	return removed;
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
	player->name = BOT_PREFIX + bot.name;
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
	bot.healBelow = random_range(HEAL_MIN_PERCENT, HEAL_MAX_PERCENT);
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
	if (eventId || bots.empty())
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

	if (self->health <= self->healthmax * FLEE_BELOW_PERCENT / 100)
		bot.fleeing = true;
	else if (self->health >= self->healthmax * FLEE_UNTIL_PERCENT / 100)
		bot.fleeing = false;

	if (self->health < self->healthmax * bot.healBelow / 100 && now >= bot.nextHeal) {
		bot.nextHeal = now + HEAL_COOLDOWN_MS;
		if (bot.fleeing || random_range(1, 100) <= HEAL_CHANCE_PERCENT) {
			castRune(self, RUNE_UH, self->pos);
			bot.healBelow = random_range(HEAL_MIN_PERCENT, HEAL_MAX_PERCENT);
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
		bot.targetHealth = target ? target->health : 0;
		if (!targetId && self->attackedCreature)
			g_game.playerSetAttackedCreature(self, 0);
	}
	if (target && target->health < bot.targetHealth)
		bot.lastHit = now;	// the fight is going somewhere
	if (target)
		bot.targetHealth = target->health;

	if (target && !bot.fleeing && now >= bot.attackFrom && now - bot.lastHit > NO_HIT_MS) {
		// a wall, a ledge, no line of sight: neither side gets hurt. Leave this one
		// and go back towards the temple's way out to find someone else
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
	// players step north, east, south or west; a diagonal only when none of those helps
	Position best = self->pos;
	int bestDist = std::abs(self->pos.x - from.x) + std::abs(self->pos.y - from.y);
	for (int diagonal = 0; diagonal <= 1 && best == self->pos; ++diagonal) {
		for (int dx = -1; dx <= 1; ++dx) {
			for (int dy = -1; dy <= 1; ++dy) {
				if ((dx && dy) != (diagonal == 1) || (!dx && !dy))
					continue;
				Position p(self->pos.x + dx, self->pos.y + dy, self->pos.z);
				Tile* tile = g_game.getTile(p);
				if (!tile || tile->isPz() || pockets.count(key(p)) || tile->isBlocking(BLOCK_SOLID) != RET_NOERROR)
					continue;
				int dist = std::abs(p.x - from.x) + std::abs(p.y - from.y);
				if (dist > bestDist) {
					best = p;
					bestDist = dist;
				}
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

bool WarBots::pickWanderGoal(Bot& bot)
{
	Player* self = bot.player;
	const Position& gate = gateFor(self->masterPos);
	for (int tries = 0; tries < 20; ++tries) {
		Position p(gate.x + random_range(-ROAM_RADIUS, ROAM_RADIUS),
		           gate.y + random_range(-ROAM_RADIUS, ROAM_RADIUS), gate.z);
		Tile* tile = g_game.getTile(p);
		if (!tile || tile->isPz() || !walkable(p))
			continue;
		bot.goal = p;
		return true;
	}
	bot.goal = gate;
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
		// too far for the pathfinder: head that way and try again from closer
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
			if (!tile || tile->isPz() || pockets.count(key(p)) || tile->isBlocking(BLOCK_SOLID) != RET_NOERROR)
				continue;
			if (maxDist > 1 && g_game.map->canThrowObjectTo(p, target->pos) != RET_NOERROR)
				continue;	// keep a line of sight for the runes
			options.push_back(p);
		}
	}
	if (options.empty())
		return;
	const Position& to = options[random_range(0, (int)options.size() - 1)];
	step(self, to);
}

void WarBots::step(Player* self, const Position& to)
{
	// a diagonal step takes longer, as in 7.6: the next one waits an extra step
	bool diagonal = to.x != self->pos.x && to.y != self->pos.y;
	self->lastmove = OTSYS_TIME() + (diagonal ? self->getStepDuration() : 0);
	g_game.thingMove(self, self, to.x, to.y, to.z, 1);
}
