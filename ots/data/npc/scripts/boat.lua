-- Boatmen (Fargum in The City, Nimral in Dragon Land) share this script. Each one
-- offers the destinations away from where it stands, so nobody pays to be moved
-- a step along the same pier.
destinations = {
	{name = 'The City', keyword = 'city', price = 20, x = 171, y = 65, z = 7},
	{name = 'Dragon Land', keyword = 'dragon land', price = 50, x = 122, y = 119, z = 7},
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

-- the destinations more than 10 squares from this boatman
function reachable()
	local sx, sy, sz = selfGetPosition()
	local list = {}
	for _, d in ipairs(destinations) do
		if sz ~= d.z or math.max(math.abs(sx - d.x), math.abs(sy - d.y)) > 10 then
			table.insert(list, d)
		end
	end
	return list
end

function onCreatureSay(cid, type, msg)
	msg = string.lower(msg)

	if msgcontains(msg, 'hi') and focus == 0 and getDistanceToCreature(cid) < 4 then
		if isPremium(cid) then
			local offer = {}
			for _, d in ipairs(reachable()) do
				table.insert(offer, d.name .. ' (' .. d.price .. ' gold)')
			end
			selfSay('Hello ' .. creatureGetName(cid) .. '! I can take you to ' .. table.concat(offer, ' or ') .. '. Where do you want to go?')
			npcForget()
			focus = cid
			talk_start = os.time()
		else
			selfSay('Sorry, only premium players can travel by boat.')
			focus = 0
			talk_start = 0
		end

	elseif msgcontains(msg, 'hi') and focus ~= cid and getDistanceToCreature(cid) < 4 then
		selfSay('Sorry, ' .. creatureGetName(cid) .. '! I talk to you in a minute.')

	elseif focus == cid then
		talk_start = os.time()
		if npcAnswer(cid, msg) then
			return
		end

		if msgcontains(msg, 'bye') and getDistanceToCreature(cid) < 4 then
			selfSay('Good bye, ' .. creatureGetName(cid) .. '!')
			focus = 0
			talk_start = 0
			return
		end

		for _, d in ipairs(destinations) do
			if msgcontains(msg, d.keyword) then
				local here = true
				for _, r in ipairs(reachable()) do
					if r == d then
						here = false
					end
				end
				if here then
					selfSay('We are already in ' .. d.name .. '.')
				else
					npcAsk(cid, 'Do you want to sail to ' .. d.name .. ' for ' .. d.price .. ' gold?', function()
						if pay(cid, d.price) then
							selfSay('Let\'s go!')
							-- drop the focus first: the passenger leaving is not a good bye
							focus = 0
							talk_start = 0
							selfSay('/send ' .. creatureGetName(cid) .. ', ' .. d.x .. ' ' .. d.y .. ' ' .. d.z)
						else
							selfSay('Sorry, you don\'t have enough money.')
						end
					end)
				end
				return
			end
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
