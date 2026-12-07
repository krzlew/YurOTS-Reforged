-- Dark Rodo sells runes, wands and rods.
-- Naming an item asks first, 'yes' trades it (shopSay in lib/npc.lua).
-- shop.buy / shop.sell: {keywords, text in the question, item id, count, price in gold}; see shopSay
-- shop.say: {keywords, reply}
shop = {
	buy = {
		{{'hmm', 'heavy magic missile'}, 'a heavy magic missile rune', 2311, 5, 8, charges = true},
		{{'uh', 'ultimate healing'}, 'an ultimate healing rune', 2273, 1, 40, charges = true},
		{{'gfb', 'great fireball'}, 'a great fireball rune', 2304, 3, 20, charges = true},
		{{'explosion'}, 'an explosion rune', 2313, 3, 20, charges = true},
		{{'sd', 'sudden death'}, 'a sudden death rune', 2268, 1, 90, charges = true},
		{{'blank', 'blank rune'}, 'a blank rune', 2260, 1, 5},
		{{'inferno', 'wand of inferno'}, 'a wand of inferno', 2187, 1, 15000},
		{{'plague', 'wand of plague'}, 'a wand of plague', 2188, 1, 5000},
		{{'cosmic energy', 'wand of cosmic energy'}, 'a wand of cosmic energy', 2189, 1, 10000},
		{{'vortex', 'wand of vortex'}, 'a wand of vortex', 2190, 1, 500},
		{{'dragonbreath', 'wand of dragonbreath'}, 'a wand of dragonbreath', 2191, 1, 1000},
		{{'quagmire', 'quagmire rod'}, 'a quagmire rod', 2181, 1, 10000},
		{{'snakebite', 'snakebite rod'}, 'a snakebite rod', 2182, 1, 500},
		{{'tempest', 'tempest rod'}, 'a tempest rod', 2183, 1, 15000},
		{{'volcanic', 'volcanic rod'}, 'a volcanic rod', 2185, 1, 5000},
		{{'moonlight', 'moonlight rod'}, 'a moonlight rod', 2186, 1, 1000},
	},
	say = {
		{'runes', {
			'I sell runes by the charge: heavy magic missile (8 gold), ultimate healing (40 gold),',
			'great fireball and explosion (20 gold), sudden death (90 gold), and blank runes (5 gold).',
			'"uh" gets the charges the spell makes, "10 uh" a rune with 10 charges.',
		}},
		{'wands', {
			'I sell wands of inferno (15000 gold), plague (5000 gold), cosmic energy (10000 gold),',
			'vortex (500 gold) and dragonbreath (1000 gold).',
		}},
		{'rods', {
			'I sell quagmire (10000 gold), snakebite (500 gold), tempest (15000 gold),',
			'volcanic (5000 gold) and moonlight rods (1000 gold).',
		}},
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
		selfSay('Hello ' .. creatureGetName(cid) .. '! I sell runes, wands and rods.')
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
