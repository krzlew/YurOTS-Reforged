-- test NPC for npc_confirm_test.sh: sells scarfs (they don't stack) and ham
-- (it stacks) for 1 gold each through the shared shop code in lib/npc.lua
shop = {buy = {{'scarf', 'a scarf', 2661, 1, 1}, {'ham', 'a ham', 2671, 1, 1}}}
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
