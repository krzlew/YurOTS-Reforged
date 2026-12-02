-- conjures a Fire Wall rune (4 charges) from a blank rune in hand
function onCast(cid, creaturePos, level, maglv, var)
	return makeRune(cid, 2303, 4)
end
