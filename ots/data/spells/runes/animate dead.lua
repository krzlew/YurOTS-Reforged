-- raises a skeleton summon from a corpse on the target tile; the loot stays on the tile

function onCast(cid, creaturePos, level, maglv, var)
	centerpos = {x=creaturePos.x, y=creaturePos.y, z=creaturePos.z}
	return animateDead(cid, centerpos)
end
