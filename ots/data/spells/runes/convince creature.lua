-- makes the target monster a summon; costs the mana listed for it in summons.xml

ConvinceObject = MagicDamageObject(ATTACK_NONE, NM_ANI_NONE, NM_ME_NONE, NM_ME_MAGIC_ENERGIE, GREEN, true, false, 0, 0)

function onCast(cid, creaturePos, level, maglv, var)
	centerpos = {x=creaturePos.x, y=creaturePos.y, z=creaturePos.z}
	target = getCreatureId(centerpos)
	if target == 0 or target == cid then
		return false
	end
	if not doTargetMagic(cid, centerpos, ConvinceObject:ordered()) then
		return false
	end
	return convinceCreature(cid, target)
end
