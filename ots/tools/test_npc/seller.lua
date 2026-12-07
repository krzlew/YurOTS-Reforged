-- test NPC for npc_confirm_test.sh: sells a scarf for 10 gold through the
-- shared shop code in lib/npc.lua, so a trade waits for 'yes'
shop = {buy = {{'scarf', 'a scarf', 2661, 1, 10}}}
function onThingMove(creature, thing, oldpos, oldstackpos) end
function onCreatureAppear(creature) end
function onCreatureDisappear(cid, pos) end
function onCreatureTurn(creature) end
function onThink() end
function onCreatureSay(cid, type, msg)
	if not npcAnswer(cid, msg) then
		shopSay(cid, msg, shop)
	end
end
