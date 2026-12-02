-- removes the moveable items on the target tile (not in protection zones or houses)

function onCast(cid, creaturePos, level, maglv, var)
	centerpos = {x=creaturePos.x, y=creaturePos.y, z=creaturePos.z}
	return desintegrate(cid, centerpos)
end
