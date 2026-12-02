-- conjures a Poisonbomb rune (2 charges) from a blank rune in hand
function onCast(cid, creaturePos, level, maglv, var)
	return makeRune(cid, 2286, 2)
end
