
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

-- Spell sellers. offer lists {name, words, price}. A message naming a spell
-- teaches it (the longest name wins, so 'greater light' beats 'light'); asking
-- for spells, an offer or a list gets the names and prices.
function spellSellerSay(cid, msg, offer)
	local best = nil
	for _, spell in ipairs(offer) do
		local s, e = string.find(msg, spell[1], 1, true)
		if s and not string.find(string.sub(msg, s - 1, s - 1), '%w')
		     and not string.find(string.sub(msg, e + 1, e + 1), '%w')
		     and (best == nil or #spell[1] > #best[1]) then
			best = spell
		end
	end
	if best then
		learnSpell(cid, best[2], best[3])
		return true
	end

	for _, word in ipairs({'spell', 'spells', 'offer', 'list', 'trade'}) do
		local s, e = string.find(msg, word, 1, true)
		if s and not string.find(string.sub(msg, s - 1, s - 1), '%w')
		     and not string.find(string.sub(msg, e + 1, e + 1), '%w') then
			local sorted = {}
			for _, spell in ipairs(offer) do
				table.insert(sorted, spell)
			end
			table.sort(sorted, function(a, b) return a[3] < b[3] end)
			-- a few short lines rather than one the client cuts
			local line = 'I teach'
			for i, spell in ipairs(sorted) do
				local item = spell[1] .. ' (' .. spell[3] .. ')'
				if #line + #item > 150 then
					selfSay(line .. ',')
					line = item
				else
					line = line .. (line == 'I teach' and ': ' or ', ') .. item
				end
			end
			selfSay(line .. '. Prices in gold; say a name to learn it.')
			return true
		end
	end
	return false
end
