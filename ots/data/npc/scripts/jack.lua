-- Pirate Jack sells beer and wine and gives the ship steering quest (storage 5019).
-- Naming a drink asks first, 'yes' buys it (shopSay in lib/npc.lua).
shop = {
	buy = {
		{'beer', 'a vial of beer', 2006, 3, 10},
		{'wine', 'a vial of wine', 2006, 15, 10},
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
		selfSay('Hello, ' .. creatureGetName(cid) .. '! I sell beer and wine for 10 gold.')
		npcForget()
		focus = cid
		talk_start = os.time()

	elseif msgcontains(msg, 'hi') and focus ~= cid and getDistanceToCreature(cid) < 4 then
		selfSay('Leave us alone, ' .. creatureGetName(cid) .. '!')

	elseif focus == cid then
		talk_start = os.time()
		if npcAnswer(cid, msg) or shopSay(cid, msg, shop) then
			return
		end

		local queststatus = getPlayerStorageValue(cid, 5019)
		if msgcontains(msg, 'quest') then
			if queststatus == -1 then
				selfSay('When I was leaving my ship, I hide priceless artifact in one of the barrels. You could bring it to me.')
			else
				selfSay('Bloody adventurers, always looking for trouble!')
			end

		elseif msgcontains(msg, 'ship') then
			selfSay('My ship is on the desert. It doesn\'t look well but still can sail. Of course if you know how to steer it.')

		elseif msgcontains(msg, 'steer') then
			if queststatus == -1 then
				selfSay('If you want to learn steering, bring me artifact from the ship.')
			else
				selfSay('You know everything I do.')
			end

		elseif msgcontains(msg, 'artifact') then
			if queststatus == -1 then
				if doPlayerRemoveItem(cid, 2342) == -1 then
					selfSay('It\'s in one of the barrels. Look under the deck.')
				else
					setPlayerStorageValue(cid, 5019, 1)
					selfSay('Thank you! To steer a ship, just use a steering wheel.')
				end
			else
				selfSay('This helmet belongs to me.')
			end

		elseif (msgcontains(msg, 'bye') or msgcontains(msg, 'goodbye')) and getDistanceToCreature(cid) < 4 then
			selfSay('Bye, ' .. creatureGetName(cid) .. '!')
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
			selfSay('Go away.')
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
