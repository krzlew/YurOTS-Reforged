-- Obi sells furniture.
-- Naming an item asks first, 'yes' trades it (shopSay in lib/npc.lua).
-- shop.buy / shop.sell: {keywords, text in the question, item id, count, price in gold}; see shopSay
-- shop.say: {keywords, reply}
shop = {
	buy = {
		{'wooden chair', 'a wooden chair', 3901, 1, 500},
		{'sofa chair', 'a sofa chair', 3902, 1, 500},
		{'red cushioned chair', 'a red cushioned chair', 3903, 1, 500},
		{'green cushioned chair', 'a green cushioned chair', 3904, 1, 500},
		{'tusk chair', 'a tusk chair', 3905, 1, 500},
		{'ivory chair', 'an ivory chair', 3906, 1, 500},
		{'big table', 'a big table', 3909, 1, 500},
		{'square table', 'a square table', 3910, 1, 500},
		{'round table', 'a round table', 3911, 1, 500},
		{'small table', 'a small table', 3912, 1, 500},
		{'stone table', 'a stone table', 3913, 1, 500},
		{'tusk table', 'a tusk table', 3914, 1, 500},
		{'bamboo table', 'a bamboo table', 3919, 1, 500},
		{'pink flower', 'a pink flower', 3928, 1, 500},
		{'green flower', 'a green flower', 3929, 1, 500},
		{'christmas tree', 'a christmas tree', 3931, 1, 500},
		{'large trunk', 'a large trunk', 3938, 1, 500},
		{'drawer', 'a drawer', 3921, 1, 500},
		{'dresser', 'a dresser', 3932, 1, 500},
		{'locker', 'a locker', 3934, 1, 500},
		{'trough', 'a trough', 3935, 1, 500},
		{'box', 'a box', 3915, 1, 500},
		{'coal basin', 'a coal basin', 3908, 1, 500},
		{'birdcage', 'a birdcage', 3918, 1, 500},
		{'harp', 'a harp', 3917, 1, 500},
		{'piano', 'a piano', 3926, 1, 500},
		{'globe', 'a globe', 3927, 1, 500},
		{'clock', 'a clock', 3933, 1, 500},
		{'lamp', 'a lamp', 3937, 1, 500},
		{'blue tapestry', 'a blue tapestry', 1872, 1, 500},
		{'green tapestry', 'a green tapestry', 1860, 1, 500},
		{'orange tapestry', 'an orange tapestry', 1866, 1, 500},
		{{'purple tapestry', 'pink tapestry'}, 'a purple tapestry', 1857, 1, 500},
		{'red tapestry', 'a red tapestry', 1869, 1, 500},
		{'white tapestry', 'a white tapestry', 1880, 1, 500},
		{'yellow tapestry', 'a yellow tapestry', 1863, 1, 500},
		{'small purple pillow', 'a small purple pillow', 1678, 1, 500},
		{'small green pillow', 'a small green pillow', 1679, 1, 500},
		{'small red pillow', 'a small red pillow', 1680, 1, 500},
		{'small blue pillow', 'a small blue pillow', 1681, 1, 500},
		{'small orange pillow', 'a small orange pillow', 1682, 1, 500},
		{{'small turquoise pillow', 'small turquiose pillow'}, 'a small turquoise pillow', 1683, 1, 500},
		{'small white pillow', 'a small white pillow', 1684, 1, 500},
		{'heart pillow', 'a heart pillow', 1685, 1, 500},
		{'blue pillow', 'a blue pillow', 1686, 1, 500},
		{'red pillow', 'a red pillow', 1687, 1, 500},
		{'green pillow', 'a green pillow', 1688, 1, 500},
		{'yellow pillow', 'a yellow pillow', 1689, 1, 500},
		{'round blue pillow', 'a round blue pillow', 1690, 1, 500},
		{'round red pillow', 'a round red pillow', 1691, 1, 500},
		{'round purple pillow', 'a round purple pillow', 1692, 1, 500},
		{{'round turquoise pillow', 'round turquiose pillow'}, 'a round turquoise pillow', 1693, 1, 500},
	},
	say = {
		{{'chair', 'chairs'}, 'I sell wooden, sofa, red cushioned, green cushioned, tusk and ivory chairs.'},
		{{'table', 'tables'}, 'I sell big, square, round, small, stone, tusk and bamboo tables.'},
		{{'plant', 'plants'}, 'I sell pink and green flowers, also christmas trees.'},
		{{'container', 'containers'}, 'I sell large trunks, boxes, drawers, dressers, lockers and troughs.'},
		{'more', 'I sell coal basins, birdcages, harps, pianos, globes, clocks and lamps.'},
		{{'tapestry', 'tapestries'}, 'I sell blue, green, orange, purple, red, white and yellow tapestries.'},
		{{'pillow', 'pillows'}, 'I sell heart, small, square and round pillows.'},
		{'small', 'I sell small purple, green, red, blue, orange, turquoise and white pillows.'},
		{'round', 'I sell round blue, red, purple and turquoise pillows.'},
		{'square', 'I sell blue, red, green and yellow pillows.'},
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
		selfSay('Hello ' .. creatureGetName(cid) .. '! I sell chairs, tables, plants, containers, pillows, tapestries and more. Everything for 500 gold.')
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
