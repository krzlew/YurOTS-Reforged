-- Sells promotion and premium time. Both ask first (npcAsk in lib/npc.lua).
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
		selfSay('Hello ' .. creatureGetName(cid) .. '! I sell premiums and promotions.')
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

		elseif msgcontains(msg, 'premium') or msgcontains(msg, 'premmy') then
			npcAsk(cid, 'Do you want to buy 10 premmy hours for 10000 gold?', function()
				if pay(cid, 10000) then
					selfSay('/premmy 10 ' .. creatureGetName(cid))
					selfSay('You have 10 premmy hours more!')
				else
					selfSay('Sorry, you do not have enough money.')
				end
			end)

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
