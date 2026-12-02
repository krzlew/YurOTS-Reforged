-- conjures a Destroy Field rune (3 charges) from a blank rune in hand
function onCast(cid, creaturePos, level, maglv, var)
	return makeRune(cid, 2261, 3)
end
