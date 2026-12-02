-- removes the fields (fire, poison, energy) on the target tile; a magic wall blocks the throw

function onCast(cid, creaturePos, level, maglv, var)
	centerpos = {x=creaturePos.x, y=creaturePos.y, z=creaturePos.z}
	return destroyFields(cid, centerpos)
end
