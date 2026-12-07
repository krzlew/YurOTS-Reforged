-- Dark Rodo sells runes, wands and rods.
-- Naming an item asks first, 'yes' trades it (shopSay in lib/npc.lua).
-- shop.buy / shop.sell: {keywords, text in the question, item id, count, price in gold}
-- shop.say: {keywords, reply}
shop = {
	buy = {
		{{'hmm', 'heavy magic missile'}, 'a heavy magic missile rune with 5 charges', 2311, 5, 40},
		{{'10 hmm', '10 heavy magic missile'}, 'a heavy magic missile rune with 10 charges', 2311, 10, 80},
		{{'100 hmm', '100 heavy magic missile'}, 'a heavy magic missile rune with 100 charges', 2311, 100, 800},
		{{'uh', 'ultimate healing'}, 'an ultimate healing rune with 1 charge', 2273, 1, 40},
		{{'10 uh', '10 ultimate healing'}, 'an ultimate healing rune with 10 charges', 2273, 10, 400},
		{{'100 uh', '100 ultimate healing'}, 'an ultimate healing rune with 100 charges', 2273, 100, 4000},
		{{'gfb', 'great fireball'}, 'a great fireball rune with 3 charges', 2304, 3, 60},
		{{'10 gfb', '10 great fireball'}, 'a great fireball rune with 10 charges', 2304, 10, 200},
		{{'100 gfb', '100 great fireball'}, 'a great fireball rune with 100 charges', 2304, 100, 2000},
		{{'explosion'}, 'an explosion rune with 3 charges', 2313, 3, 60},
		{{'10 explosion'}, 'an explosion rune with 10 charges', 2313, 10, 200},
		{{'100 explosion'}, 'an explosion rune with 100 charges', 2313, 100, 2000},
		{{'sd', 'sudden death'}, 'a sudden death rune with 1 charge', 2268, 1, 90},
		{{'10 sd', '10 sudden death'}, 'a sudden death rune with 10 charges', 2268, 10, 900},
		{{'100 sd', '100 sudden death'}, 'a sudden death rune with 100 charges', 2268, 100, 9000},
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
			'I sell heavy magic missile (5 charges, 40 gold), ultimate healing (1 charge, 40 gold),',
			'great fireball and explosion (3 charges, 60 gold), sudden death (1 charge, 90 gold)',
			'and blank runes (5 gold). For more charges say "10 uh" or "100 sd".',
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
