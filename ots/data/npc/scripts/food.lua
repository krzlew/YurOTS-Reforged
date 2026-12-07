-- Lector sells food.
-- Naming an item asks first, 'yes' trades it (shopSay in lib/npc.lua).
-- shop.buy / shop.sell: {keywords, text in the question, item id, count, price in gold}; see shopSay
-- shop.say: {keywords, reply}
shop = {
	buy = {
		{'ham', 'a ham', 2671, 1, 8},
		{'meat', 'a piece of meat', 2666, 1, 8},
		{'carrot', 'a carrot', 2684, 1, 8},
		{'apple', 'an apple', 2674, 1, 8},
		{'brown bread', 'a brown bread', 2691, 1, 8},
		{'brown mushroom', 'a brown mushroom', 2789, 1, 8},
		{'egg', 'an egg', 2695, 1, 8},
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
		selfSay('Hello ' .. creatureGetName(cid) .. '! I sell ham, meat, carrots, apples, brown breads, brown mushrooms and eggs (8 gold each).')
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
