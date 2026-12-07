
 -- get the distance to a creature
 function getDistanceToCreature(id)
 	if id == 0 or id == nil then
 		selfGotoIdle()
 	end
 	cx, cy, cz = creatureGetPosition(id)
 	if cx == nil then
 		return nil
 	end
 	sx, sy, sz = selfGetPosition()
 	return math.max(math.abs(sx-cx), math.abs(sy-cy))	
 end
 
 -- do one step to reach position
 function moveToPosition(x,y,z)
 	selfMoveTo(x, y, z)
 end
 
 -- do one step to reach creature
 function moveToCreature(id)
 	if id == 0 or id == nil then
 		selfGotoIdle()
 	end
 	tx,ty,tz=creatureGetPosition(id)
 	if tx == nil then
 		selfGotoIdle()
 	else
 	   moveToPosition(tx, ty, tz)
    end
 end
 
 function selfGotoIdle()
 		following = false
 		attacking = false
 		selfAttackCreature(0)
 		target = 0
 end

-- whether msg holds word as a whole word: 'sword' is not found in 'swords',
-- 'uh' not in 'uhs'. Plain text, no Lua patterns; case doesn't matter.
function msgcontains(msg, word)
	msg = string.lower(msg)
	word = string.lower(word)
	local init = 1
	while true do
		local s, e = string.find(msg, word, init, true)
		if s == nil then
			return false
		end
		if not string.find(string.sub(msg, s - 1, s - 1), '%w')
		     and not string.find(string.sub(msg, e + 1, e + 1), '%w') then
			return true
		end
		init = s + 1
	end
end

-- Questions before an action that costs gold or can't be undone. An NPC talks
-- to one player at a time, so it keeps one question: npcAsk says it and keeps
-- the action, npcAnswer runs it on 'yes'. Greeting a player forgets it, so an
-- old question can't be answered in a new conversation.
npc_question = nil

-- decline, when given, runs on 'no' instead of saying 'Then not.'
function npcAsk(cid, question, action, decline)
	selfSay(question)
	npc_question = {cid = cid, action = action, decline = decline}
end

function npcForget()
	npc_question = nil
end

-- Call first when the player in focus speaks. 'yes' runs the action and 'no'
-- drops it (both return true). Anything else drops the question quietly and
-- returns false, so the message counts as a new request.
function npcAnswer(cid, msg)
	local q = npc_question
	if q == nil or q.cid ~= cid then
		return false
	end
	npc_question = nil
	if msgcontains(msg, 'yes') then
		q.action()
		return true
	elseif msgcontains(msg, 'no') then
		if q.decline then
			q.decline()
		else
			selfSay('Then not.')
		end
		return true
	end
	return false
end

-- the entry in list whose keyword is the longest whole word in msg; entry[1]
-- is a keyword or a list of them. Returns the entry and the keyword's length.
local function longestMatch(msg, list, best, len)
	for _, entry in ipairs(list or {}) do
		local words = entry[1]
		if type(words) == 'string' then
			words = {words}
		end
		for _, word in ipairs(words) do
			if #word > len and msgcontains(msg, word) then
				best, len = entry, #word
			end
		end
	end
	return best, len
end

-- Shops. shop.buy and shop.sell list {keywords, text, id, count, price}: what
-- the player buys from the NPC or sells to it. text is said in the question
-- ('a scarf'), count goes to buy or sell as it is (a stack, a rune's charges
-- or a fluid). shop.say lists {keywords, reply} for lists of goods, a reply
-- being a line or a list of lines (the client cuts long ones). The longest
-- keyword in the message wins, so 'magic plate armor' beats 'plate armor'.
-- Returns whether the message named anything.
function shopSay(cid, msg, shop)
	local entry, len = longestMatch(msg, shop.buy, nil, 0)
	local kind = entry and 'buy'
	local e2
	e2, len = longestMatch(msg, shop.sell, nil, len)
	if e2 then
		entry, kind = e2, 'sell'
	end
	e2, len = longestMatch(msg, shop.say, nil, len)
	if e2 then
		entry, kind = e2, 'say'
	end

	if kind == 'buy' then
		npcAsk(cid, 'Do you want to buy ' .. entry[2] .. ' for ' .. entry[5] .. ' gold?', function()
			buy(cid, entry[3], entry[4], entry[5])
		end)
	elseif kind == 'sell' then
		npcAsk(cid, 'Do you want to sell ' .. entry[2] .. ' for ' .. entry[5] .. ' gold?', function()
			sell(cid, entry[3], entry[4], entry[5])
		end)
	elseif kind == 'say' then
		local lines = entry[2]
		if type(lines) == 'string' then
			lines = {lines}
		end
		for _, line in ipairs(lines) do
			selfSay(line)
		end
	end
	return kind ~= nil
end

-- Spell sellers. offer lists {name, words, price}. A message naming a spell
-- asks whether to teach it (the longest name wins, so 'greater light' beats
-- 'light'); asking for spells, an offer or a list gets the names and prices.
function spellSellerSay(cid, msg, offer)
	local best = longestMatch(msg, offer, nil, 0)
	if best then
		npcAsk(cid, 'Do you want to learn ' .. best[1] .. ' for ' .. best[3] .. ' gold?', function()
			learnSpell(cid, best[2], best[3])
		end)
		return true
	end

	for _, word in ipairs({'spell', 'spells', 'offer', 'list', 'trade'}) do
		if msgcontains(msg, word) then
			local sorted = {}
			for _, spell in ipairs(offer) do
				table.insert(sorted, spell)
			end
			table.sort(sorted, function(a, b) return a[3] < b[3] end)
			-- a few short lines rather than one the client cuts
			local line = 'I teach'
			for i, spell in ipairs(sorted) do
				local item = spell[1] .. ' (' .. spell[3] .. ' gold)'
				if #line + #item > 150 then
					selfSay(line .. ',')
					line = item
				else
					line = line .. (line == 'I teach' and ': ' or ', ') .. item
				end
			end
			selfSay(line .. '. Say a name to learn it.')
			return true
		end
	end
	return false
end
