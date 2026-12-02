-- cures the poison of the target creature

AntidoteObject = MagicDamageObject(ATTACK_NONE, NM_ANI_NONE, NM_ME_NONE, NM_ME_MAGIC_ENERGIE, GREEN, false, false, 0, 0)

function onCast(cid, creaturePos, level, maglv, var)
	centerpos = {x=creaturePos.x, y=creaturePos.y, z=creaturePos.z}
	target = getCreatureId(centerpos)
	if target == 0 then
		return false
	end
	if not doTargetMagic(cid, centerpos, AntidoteObject:ordered()) then
		return false
	end
	return curePoison(target)
end
