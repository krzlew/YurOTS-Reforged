-- slows the target creature down to a fifth of its speed for a while

paralyzeTime = 10 -- seconds

ParalyzeObject = MagicDamageObject(ATTACK_NONE, NM_ANI_NONE, NM_ME_NONE, NM_ME_MAGIC_POISEN, GREEN, true, false, 0, 0)

function onCast(cid, creaturePos, level, maglv, var)
	centerpos = {x=creaturePos.x, y=creaturePos.y, z=creaturePos.z}
	target = getCreatureId(centerpos)
	if target == 0 or target == cid then
		return false
	end
	-- offensive: the usual PZ, no-PvP and protection checks apply
	if not doTargetMagic(cid, centerpos, ParalyzeObject:ordered()) then
		return false
	end
	return paralyze(target, paralyzeTime)
end
