-- conjures a Paralyze rune (1 charges) from a blank rune in hand
function onCast(cid, creaturePos, level, maglv, var)
	return makeRune(cid, 2278, 1)
end
