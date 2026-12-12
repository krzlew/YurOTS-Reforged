-- war mode: gives the target player about as much mana as a mana fluid

ManaRuneObject = MagicDamageObject(ATTACK_NONE, NM_ANI_NONE, NM_ME_NONE, NM_ME_MAGIC_ENERGIE, BLUE, false, false, 0, 0)

function onCast(cid, creaturePos, level, maglv, var)
	centerpos = {x=creaturePos.x, y=creaturePos.y, z=creaturePos.z}
	target = getCreatureId(centerpos)
	if target == 0 then
		return false
	end
	if not addMana(target, math.random(75, 125)) then
		return false
	end
	return doTargetMagic(cid, centerpos, ManaRuneObject:ordered())
end
