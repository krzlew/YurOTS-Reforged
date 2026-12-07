-- The Oracle sends players of level mainlevel to the mainland with a vocation.
-- It asks for the vocation, then the city, then once more with both answers:
-- the choice can't be undone.
focus = 0
talk_start = 0
target = 0
following = false
attacking = false
talk_state = 0
cname = ''
vocation = 0
mainlevel = 8

vocations = {
	{word = 'sorcerer', id = 1, text = 'a sorcerer'},
	{word = 'druid', id = 2, text = 'a druid'},
	{word = 'paladin', id = 3, text = 'a paladin'},
	{word = 'knight', id = 4, text = 'a knight'},
}

cities = {
	{word = 'city', name = 'The City', x = 160, y = 54, z = 7},
}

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

function askVocation()
	selfSay('What vocation do you want: knight, paladin, sorcerer or druid?')
	talk_state = 1
end

-- the last question, with both answers; 'no' goes back to the vocation
function askSure(cid)
	npcAsk(cid, 'So you want to be ' .. vocation.text .. ' and live in ' .. city.name
			.. '? This cannot be undone. Are you sure?', function()
		selfSay('Good luck, young adventurer!')
		setPlayerVocation(cid, vocation.id)
		setPlayerMasterPos(cid, city.x, city.y, city.z)
		selfSay('/send ' .. creatureGetName(cid) .. ', ' .. city.x .. ' ' .. city.y .. ' ' .. city.z)
		talk_state = 0
		focus = 0
		talk_start = 0
	end, askVocation)
	talk_state = 3
end

function onCreatureSay(cid, type, msg)
	cname = creatureGetName(cid)
	msg = string.lower(msg)

	if msgcontains(msg, 'hi') and focus == 0 and getDistanceToCreature(cid) < 4 then
		selfSay('Hello ' .. cname .. '! Are you ready to face your destiny?')
		npcForget()
		talk_state = 0
		focus = cid
		talk_start = os.time()

	elseif msgcontains(msg, 'hi') and focus ~= cid and getDistanceToCreature(cid) < 4 then
		selfSay('Sorry, ' .. cname .. '! I talk to you in a minute.')

	elseif msgcontains(msg, 'bye') and focus == cid and getDistanceToCreature(cid) < 4 then
		selfSay('Good bye, ' .. cname .. '!')
		npcForget()
		talk_state = 0
		focus = 0
		talk_start = 0

	elseif focus == cid then
		talk_start = os.time()
		if npcAnswer(cid, msg) then
			return
		end

		if talk_state == 0 then		-- ready to go to the mainland?
			if msgcontains(msg, 'job') or msgcontains(msg, 'offer') or msgcontains(msg, 'help') then
				selfSay('From level ' .. mainlevel .. ' I give you a vocation and send you to the mainland.'
						.. ' You choose only once. Are you ready?')
			elseif msgcontains(msg, 'yes') then
				if getPlayerLevel(cname) >= mainlevel then
					askVocation()
				else
					selfSay('Sorry, you need level ' .. mainlevel .. ' to go to the mainland.')
				end
			else
				selfSay('Come back when you are ready then.')
			end

		elseif talk_state == 1 then	-- vocation
			vocation = nil
			for _, v in ipairs(vocations) do
				if msgcontains(msg, v.word) then
					vocation = v
				end
			end
			if vocation then
				local names = {}
				for _, c in ipairs(cities) do
					table.insert(names, c.name)
				end
				selfSay('So be it, ' .. vocation.word .. '. I can send you to ' .. table.concat(names, ' or ')
						.. '. Where do you want to live?')
				talk_state = 2
			else
				selfSay('Sorry, there is no such vocation.')
			end

		elseif talk_state == 2 then	-- city
			city = nil
			for _, c in ipairs(cities) do
				if msgcontains(msg, c.word) then
					city = c
				end
			end
			if city then
				askSure(cid)
			else
				selfSay('Sorry, there is no such city.')
			end

		elseif talk_state == 3 then	-- neither yes nor no to the last question
			askSure(cid)
		end
	end
end

function onCreatureChangeOutfit(creature)
end

function onThink()
	if (os.time() - talk_start) > 45 then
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
