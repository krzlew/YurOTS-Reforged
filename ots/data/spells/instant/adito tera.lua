-- conjures a Desintegrate rune (3 charges) from a blank rune in hand
function onCast(cid, creaturePos, level, maglv, var)
	return makeRune(cid, 2310, 3)
end
