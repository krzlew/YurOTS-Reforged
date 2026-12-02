-- conjures a Antidote rune (1 charges) from a blank rune in hand
function onCast(cid, creaturePos, level, maglv, var)
	return makeRune(cid, 2266, 1)
end
