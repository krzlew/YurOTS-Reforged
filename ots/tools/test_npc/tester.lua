-- test NPC for remove_item_test.sh: "take" removes 72 of the 73 platinum coins
-- Yurez holds in the left hand
function onThingMove(creature, thing, oldpos, oldstackpos) end
function onCreatureAppear(creature) end
function onCreatureDisappear(cid, pos) end
function onCreatureTurn(creature) end
function onThink() end
function onCreatureSay(cid, type, msg)
	if msg == 'take' then
		sell(cid, 2152, 72, 0)
	end
end
