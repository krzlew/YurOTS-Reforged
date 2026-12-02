-- conjures a Fireball rune (3 charges) from a blank rune in hand
function onCast(cid, creaturePos, level, maglv, var)
	return makeRune(cid, 2302, 3)
end
