-- Sells promotion and premium days. Both ask first (npcAsk in lib/npc.lua).
-- Premium is on the account: buyPremium adds the days to its end date.
focus = 0
talk_start = 0
target = 0
following = false
attacking = false

premiumdays = {1, 7, 30}	-- what can be bought at once
dayprice = 10000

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
		selfSay('Hello ' .. creatureGetName(cid) .. '! I sell premium days and promotions.')
		npcForget()
		focus = cid
		talk_start = os.time()

	elseif msgcontains(msg, 'hi') and focus ~= cid and getDistanceToCreature(cid) < 4 then
		selfSay('Sorry, ' .. creatureGetName(cid) .. '! I talk to you in a minute.')

	elseif focus == cid then
		talk_start = os.time()
		if npcAnswer(cid, msg) then
			return
		end

		if msgcontains(msg, 'promotion') or msgcontains(msg, 'promote') then
			if isPromoted(cid) then
				selfSay('Sorry, you are already promoted.')
			elseif getPlayerLevel(creatureGetName(cid)) < 20 then
				selfSay('Sorry, you need level 20 to buy promotion.')
			elseif not isPremium(cid) then
				selfSay('Sorry, you must be premium to buy promotion.')
			else
				npcAsk(cid, 'Do you want to buy promotion for 20000 gold?', function()
					if pay(cid, 20000) then
						selfSay('/promote ' .. creatureGetName(cid))
						selfSay('You are now promoted!')
					else
						selfSay('Sorry, you do not have enough money.')
					end
				end)
			end

		elseif msgcontains(msg, 'premium') or msgcontains(msg, 'premmy') or msgcontains(msg, 'day')
				or msgcontains(msg, 'days') or msgnumber(msg) then	-- '7' answers 'how many days?'
			local days = msgnumber(msg)
			local ok = false
			for _, d in ipairs(premiumdays) do
				ok = ok or d == days
			end
			if not days then
				selfSay('I sell 1, 7 or 30 days of premium for ' .. dayprice .. ' gold a day. How many days?')
			elseif not ok then
				selfSay('Sorry, I sell only 1, 7 or 30 days of premium.')
			else
				local text = days == 1 and '1 day' or days .. ' days'
				npcAsk(cid, 'Do you want to buy ' .. text .. ' of premium for ' .. days*dayprice .. ' gold?', function()
					local err = buyPremium(cid, days, days*dayprice)
					if err then
						selfSay(err)
					else
						selfSay('Your account has ' .. text .. ' of premium more!')
					end
				end)
			end

		elseif msgcontains(msg, 'bye') and getDistanceToCreature(cid) < 4 then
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
