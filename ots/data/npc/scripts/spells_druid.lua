-- name, words, price in gold (said on 'spells', 'offer' or 'list')
offer = {
	{'light healing', 'exura', 170},
	{'create food', 'exevo pan', 150},
	{'force strike', 'exori mort', 600},
	{'heavy magic missile', 'adori gran', 600},
	{'energy strike', 'exori vis', 800},
	{'flame strike', 'exori flam', 800},
	{'magic shield', 'utamo vita', 450},
	{'intense healing rune', 'adura gran', 600},
	{'intense healing', 'exura gran', 350},
	{'heal friend', 'exura sio', 800},
	{'strong haste', 'utani gran hur', 1300},
	{'haste', 'utani hur', 600},
	{'great fireball', 'adori gran flam', 1200},
	{'ultimate healing rune', 'adura vita', 1500},
	{'ultimate healing', 'exura vita', 1000},
	{'explosion', 'adevo mas hur', 1800},
	{'mass healing', 'exevo gran mas res', 2200},
	{'poison storm', 'exevo gran mas pox', 3400},
	{'ultimate light', 'utevo vis lux', 1600},
	{'greater light', 'utevo gran lux', 500},
	{'light', 'utevo lux', 100},
	{'invisible', 'utana vid', 1000},
	{'summon', 'utevo res', 2000},
	{'find person', 'exiva', 80},
	{'magic rope', 'exani tera', 200},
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

	if string.find(msg, '(%a*)hi(%a*)') and focus == 0 and getDistanceToCreature(cid) < 4 then
		if getPlayerVocation(cid) == 2 then
			selfSay('Hello ' .. creatureGetName(cid) .. '! What spell do you want to learn? Ask me for spells to hear my offer.')
			npcForget()
			focus = cid
			talk_start = os.time()
		else
			selfSay('Sorry, I sell spells for druids.')
		end

	elseif string.find(msg, '(%a*)hi(%a*)') and focus ~= cid and getDistanceToCreature(cid) < 4 then
		selfSay('Sorry, ' .. creatureGetName(cid) .. '! I talk to you in a minute.')

	elseif focus == cid then
		talk_start = os.time()
		if npcAnswer(cid, msg) then
			return
		end

		if string.find(msg, '(%a*)bye(%a*)') and getDistanceToCreature(cid) < 4 then
			selfSay('Good bye, ' .. creatureGetName(cid) .. '!')
			focus = 0
			talk_start = 0
		else
			spellSellerSay(cid, msg, offer)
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
