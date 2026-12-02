-- the caster takes the look of the item on the target tile for a while

chameleonTime = 60 -- seconds

function onCast(cid, creaturePos, level, maglv, var)
	centerpos = {x=creaturePos.x, y=creaturePos.y, z=creaturePos.z}
	item = getTopItemId(centerpos)
	-- looktypes above 1000 are item looks; lower ids would show as a creature outfit
	if item <= 1000 or not canCastAt(cid, centerpos) then
		return false
	end
	sendMagicEffect(centerpos, NM_ME_MAGIC_ENERGIE)
	changeOutfit(cid, chameleonTime, item)
	return true
end
