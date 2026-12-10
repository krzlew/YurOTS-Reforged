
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
-- is a keyword or a list of them. With plurals, 'hams' and 'torches' count
-- for 'ham' and 'torch'. Returns the entry and the keyword's length.
local function longestMatch(msg, list, best, len, plurals)
	for _, entry in ipairs(list or {}) do
		local words = entry[1]
		if type(words) == 'string' then
			words = {words}
		end
		for _, word in ipairs(words) do
			if #word > len and (msgcontains(msg, word)
					or plurals and (msgcontains(msg, word .. 's') or msgcontains(msg, word .. 'es'))) then
				best, len = entry, #word
			end
		end
	end
	return best, len
end

-- 'a scarf' -> 'scarfs', 'a torch' -> 'torches', 'a vial of beer' -> 'vials of
-- beer'; words already ending in s ('boots of haste', 'golden legs') stay
function plural(text)
	text = string.gsub(text, '^an? ', '')
	local head, tail = string.match(text, '^(.-)( of .*)$')
	if head == nil then
		head, tail = text, ''
	end
	if string.find(head, 's$') then
		return head .. tail
	elseif string.find(head, 'x$') or string.find(head, '[cs]h$') then
		return head .. 'es' .. tail
	end
	return head .. 's' .. tail
end

-- the first number in msg, or nil
function msgnumber(msg)
	local n = string.match(msg, '%f[%d]%d+%f[%D]')
	return n and tonumber(n)
end

maxamount = 100		-- items or charges in one trade
maxpayout = 1000000	-- the most gold an NPC pays at once (Player::payBack)

-- Shops. shop.buy and shop.sell list {keywords, text, id, count, price}: what
-- the player buys from the NPC or sells to it, with text said in the question
-- ('a scarf'). count is what one item is made with (1, or a fluid's type) and
-- price is for one item. A number in the message is how many: '5 ham', 'sell 3
-- swords'. An entry with charges = true is a rune: count is the charges it has
-- when none are asked for, price is per charge, and a number is the charges on
-- the one rune ('100 uh'). shop.say lists {keywords, reply} for lists of goods,
-- a reply being a line or a list of lines (the client cuts long ones); they
-- don't answer a message with a number. The longest keyword in the message
-- wins, so 'magic plate armor' beats 'plate armor'. Returns whether the
-- message named anything.
function shopSay(cid, msg, shop)
	local n = msgnumber(msg)
	local entry, len = longestMatch(msg, shop.buy, nil, 0, true)
	local kind = entry and 'buy'
	local e2
	e2, len = longestMatch(msg, shop.sell, nil, len, true)
	if e2 then
		entry, kind = e2, 'sell'
	end
	if n == nil then
		e2, len = longestMatch(msg, shop.say, nil, len)
		if e2 then
			entry, kind = e2, 'say'
		end
	end

	if kind == 'say' then
		local lines = entry[2]
		if type(lines) == 'string' then
			lines = {lines}
		end
		for _, line in ipairs(lines) do
			selfSay(line)
		end
		return true
	elseif kind == nil then
		return false
	end

	local id, count, price = entry[3], entry[4], entry[5]
	if entry.charges then
		n = n or count
	else
		n = n or 1
	end
	if n < 1 or n > maxamount then
		selfSay('Sorry, ' .. (entry.charges and 'a rune holds' or 'I trade') .. ' 1 to ' .. maxamount
				.. (entry.charges and ' charges.' or ' at once.'))
		return true
	end

	local what, total
	if entry.charges then
		what = entry[2] .. ' with ' .. n .. (n == 1 and ' charge' or ' charges')
		total = n * price
	else
		what = n == 1 and entry[2] or n .. ' ' .. (entry.plural or plural(entry[2]))
		total = n * price
	end

	if kind == 'buy' then
		npcAsk(cid, 'Do you want to buy ' .. what .. ' for ' .. total .. ' gold?', function()
			if entry.charges then
				buy(cid, id, n, total)
			else
				buy(cid, id, count, total, n)
			end
		end)
	elseif total > maxpayout then
		selfSay('Sorry, I cannot pay more than ' .. maxpayout .. ' gold at once.')
	else
		npcAsk(cid, 'Do you want to sell ' .. what .. ' for ' .. total .. ' gold?', function()
			sell(cid, id, count * n, total)
		end)
	end
	return true
end

-- Spell sellers. offer lists {name, words, price}. A message naming a spell
-- asks whether to teach it (the longest name wins, so 'greater light' beats
-- 'light'); asking for spells, an offer or a list gets the names and prices.
function spellSellerSay(cid, msg, offer)
	local best = longestMatch(msg, offer, nil, 0)
	if best then
		npcAsk(cid, 'Do you want to learn ' .. best[1] .. ' for ' .. best[3] .. ' gold?', function()
			learnSpell(cid, best[2], best[3], best[1])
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
