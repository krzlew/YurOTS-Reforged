-- Sally sells equipment for beginners.
-- Naming an item asks first, 'yes' trades it (shopSay in lib/npc.lua).
-- shop.buy / shop.sell: {keywords, text in the question, item id, count, price in gold}; see shopSay
-- shop.say: {keywords, reply}
shop = {
	buy = {
		{'hatchet', 'a hatchet', 2388, 1, 20},
		{'katana', 'a katana', 2412, 1, 20},
		{'mace', 'a mace', 2398, 1, 20},
		{'studded armor', 'a studded armor', 2484, 1, 30},
		{'chain armor', 'a chain armor', 2464, 1, 90},
		{'brass armor', 'a brass armor', 2465, 1, 300},
		{'leather boots', 'leather boots', 2643, 1, 5},
		{'brass helmet', 'a brass helmet', 2460, 1, 20},
		{'leather helmet', 'a leather helmet', 2461, 1, 5},
		{'brass shield', 'a brass shield', 2511, 1, 15},
		{'copper shield', 'a copper shield', 2530, 1, 50},
		{'torch', 'a torch', 2050, 1, 2},
		{'leather legs', 'leather legs', 2649, 1, 8},
		{'studded legs', 'studded legs', 2468, 1, 20},
	},
}

focus = 0
talk_start = 0
target = 0
following = false
attacking = false

function onThingMove(creature, thing, oldpos, oldstackpos)
end

function onCreatureAppear(creature)
end

function onCreatureDisappear(cid, pos)
	if focus == cid then
		selfSay('Good bye then.')
		focus = 0
		talk_start = 0
	end
end

function onCreatureTurn(creature)
end

function onCreatureSay(cid, type, msg)
	msg = string.lower(msg)

	if msgcontains(msg, 'hi') and focus == 0 and getDistanceToCreature(cid) < 4 then
		selfSay('Hello ' .. creatureGetName(cid) .. '! I sell katanas, maces and hatchets (20 gold), studded armors (30 gold), chain armors (90 gold),')
		selfSay('brass armors (300 gold), brass helmets (20 gold), leather helmets (5 gold), brass shields (15 gold),')
		selfSay('copper shields (50 gold), leather legs (8 gold), studded legs (20 gold), leather boots (5 gold)')
		selfSay('and torches (2 gold).')
		npcForget()
		focus = cid
		talk_start = os.time()

	elseif msgcontains(msg, 'hi') and focus ~= cid and getDistanceToCreature(cid) < 4 then
		selfSay('Sorry, ' .. creatureGetName(cid) .. '! I talk to you in a minute.')

	elseif focus == cid then
		talk_start = os.time()
		if npcAnswer(cid, msg) or shopSay(cid, msg, shop) then
			return
		end
		if (msgcontains(msg, 'bye') or msgcontains(msg, 'goodbye')) and getDistanceToCreature(cid) < 4 then
			selfSay('Good bye, ' .. creatureGetName(cid) .. '!')
			focus = 0
			talk_start = 0
		end
	end
end

function onCreatureChangeOutfit(creature)
end

function onThink()
	if (os.time() - talk_start) > 30 then
		if focus > 0 then
			selfSay('Next Please...')
		end
		focus = 0
	end
	if focus ~= 0 then
		if getDistanceToCreature(focus) > 5 then
			selfSay('Good bye then.')
			focus = 0
		end
	end
end
