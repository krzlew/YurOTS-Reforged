-- The seller sells tools and fluids and buys vials.
-- Naming an item asks first, 'yes' trades it (shopSay in lib/npc.lua).
-- shop.buy / shop.sell: {keywords, text in the question, item id, count, price in gold}; see shopSay
-- shop.say: {keywords, reply}
shop = {
	buy = {
		{'rope', 'a rope', 2120, 1, 50},
		{'shovel', 'a shovel', 2554, 1, 20},
		{'backpack', 'a backpack', 1988, 1, 10},
		{{'manafluid', 'mana fluid'}, 'a mana fluid', 2006, 7, 100},
		{{'lifefluid', 'life fluid'}, 'a life fluid', 2006, 10, 60},
		{'fishing rod', 'a fishing rod', 2580, 1, 100},
		{'torch', 'a torch', 2050, 1, 2},
	},
	sell = {
		{{'vial', 'flask'}, 'a vial', 2006, 1, 10},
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
		selfSay('Hello ' .. creatureGetName(cid) .. '! I sell ropes (50 gold), shovels (20 gold), backpacks (10 gold), mana fluids (100 gold),')
		selfSay('life fluids (60 gold), fishing rods (100 gold) and torches (2 gold). I buy vials (10 gold).')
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
