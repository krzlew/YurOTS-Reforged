-- conjures a Energy Wall rune (4 charges) from a blank rune in hand
function onCast(cid, creaturePos, level, maglv, var)
	return makeRune(cid, 2279, 4)
end
