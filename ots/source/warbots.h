//////////////////////////////////////////////////////////////////////
// YurOTS Reforged - bots for war mode
//////////////////////////////////////////////////////////////////////
// Server-side players with no connection: clones of the war characters
// that walk, fight and heal like an easy opponent, to fill the server.
// Every function here expects the caller to hold g_game.gameLock.
//////////////////////////////////////////////////////////////////////

#ifndef __WARBOTS_H__
#define __WARBOTS_H__

#include <cstdint>
#include <list>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "position.h"
#include "player.h"

class Game;

class WarBots
{
public:
	static WarBots& instance();

	// at startup: always this many bots, and enough for this many players
	void start(int always, int minPlayers);
	// n more bots play always, logged in now or as soon as there is room; vocation 0 takes the
	// one with the fewest bots
	int add(int n, playervoc_t vocation = VOCATION_NONE);
	// logs out n bots, newest first, and that many fewer play always;
	// all of them when n < 0, which also turns off filling up to a minimum
	int remove(int n);
	// fill the server with bots up to this many players (people and bots); 0: off
	void setMinPlayers(int n);
	int count() const { return (int)bots.size(); }
	int always() const { return fixed; }
	int minPlayers() const { return minimum; }
	int people() const;
	// war mode: a man or a woman, in the same outfit; for bots and for people logging in
	static void setSex(Player* player, bool female);

private:
	struct Bot {
		std::string name;                  // the war character it is a clone of
		playervoc_t vocation = VOCATION_NONE;
		std::string nick;                  // what it is called in the game, kept after a death
		bool female = false;               // picked once and kept after a death
		Player* player = nullptr;          // our reference (useThing), freed with FreeThing
		int64_t respawnAt = 0;             // after a death: when to log in again
		unsigned long target = 0;
		int64_t attackFrom = 0;            // reaction delay after picking a target
		int64_t nextTargetSearch = 0;
		int64_t nextRune = 0;
		int64_t nextHeal = 0;
		int64_t nextSpell = 0;
		Position goal;                     // where it wanders to without a target
		bool hasGoal = false;
		Position lastPos;                  // to notice a bot that wants to move and can't
		int64_t lastProgress = 0;
		unsigned long ignored = 0;         // a target it couldn't reach
		int64_t ignoredUntil = 0;
		int64_t calmUntil = 0;             // after logging in: wander off before fighting
		int64_t nextDodge = 0;
		int healBelow = 40;                // percent of health
		bool fleeing = false;              // nearly dead: running and healing
		int64_t lastHit = 0;               // the target last lost health, or a rune of ours landed
		int64_t fightStart = 0;            // when it took on its current target
		int64_t reachableAt = 0;           // the target could last be walked to (not only shot through a window)
		int64_t nextReachCheck = 0;
		int targetHealth = 0;
		std::list<Position> route;          // to the wander goal, kept until it is blocked
	};

	std::vector<Bot> bots;
	int fixed = 0;                        // bots that play however many people do
	int minimum = 0;                      // players the server is filled up to with bots
	int64_t nextBalance = 0;
	unsigned long eventId = 0;
	unsigned int nextVocation = 0;
	std::map<uint64_t, Position> gates;   // temple -> where its protection zone opens to the field
	std::set<uint64_t> pockets;           // small spots outside the protection zone inside a temple
	// temple -> steps from its way out to each tile of the field around it
	std::map<uint64_t, std::unordered_map<uint64_t, int>> fields;
	// temple -> open ground near its way out, reached without crossing a protection zone
	std::map<uint64_t, std::vector<Position>> roams;

	int spawn(int n, playervoc_t vocation);
	playervoc_t scarcest();
	int wanted(bool leaveRoom) const;
	void balance(int64_t now);
	std::string pickNick(const std::string& character);
	bool login(Bot& bot);
	void release(Bot& bot);
	void schedule();
	void tick(Game* game);
	void think(Bot& bot, int64_t now);

	Player* findTarget(Player* self, unsigned long ignored);
	bool validTarget(Player* self, Player* target);
	bool castRune(Player* self, unsigned short runeId, const Position& at);
	void giveUp(Bot& bot, Player* target, int64_t now);
	void walkTowards(Player* self, const Position& to, bool creaturesBlock);
	void stepAway(Player* self, const Position& from);
	void step(Player* self, const Position& to);
	bool pickWanderGoal(Bot& bot);
	const Position& gateFor(const Position& temple);
	const std::unordered_map<uint64_t, int>& fieldFor(const Position& temple);
	bool stepTowardsGate(Player* self);
	void followRoute(Bot& bot);
	void dodge(Player* self, Player* target, int minDist, int maxDist);
};

#endif // __WARBOTS_H__
