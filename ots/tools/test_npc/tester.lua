-- test NPC for remove_item_test.sh; Yurez carries:
--   backpack: 17 gold coins (2148), an amulet of loss (2173)
--   worn: an amulet of loss (2173), boots of haste (2195); left hand: 73 platinum coins (2152)
function onThingMove(creature, thing, oldpos, oldstackpos) end
function onCreatureAppear(creature) end
function onCreatureDisappear(cid, pos) end
function onCreatureTurn(creature) end
function onThink() end
local takes = {
	gold = {2148, 16},	-- part of a stack in the backpack: 1 stays
	coins = {2152, 72},	-- in a hand: out of reach, nothing taken
	amulets = {2173, 2},	-- only one in reach: nothing taken
	amulet = {2173, 1},	-- the one in the backpack, not the worn one
	boots = {2195, 1},	-- worn only: nothing taken
}
function onCreatureSay(cid, type, msg)
	local take = takes[msg]
	if take then
		sell(cid, take[1], take[2], 0)
	end
end
