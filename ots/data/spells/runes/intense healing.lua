-- heals the target like exura gran (the Ultimate Healing rune matches exura vita)

attackType = ATTACK_NONE
animationEffect = NM_ANI_NONE
hitEffect = NM_ME_NONE
damageEffect = NM_ME_MAGIC_ENERGIE
animationColor = GREEN
offensive = false
drawblood = false

IntenseHealingObject = MagicDamageObject(attackType, animationEffect, hitEffect, damageEffect, animationColor, offensive, drawblood, 0, 0)

function onCast(cid, creaturePos, level, maglv, var)
	centerpos = {x=creaturePos.x, y=creaturePos.y, z=creaturePos.z}
	IntenseHealingObject.minDmg = (level * 2 + maglv * 3) * 0.30
	IntenseHealingObject.maxDmg = (level * 2 + maglv * 3) * 0.60
	return doTargetMagic(cid, centerpos, IntenseHealingObject:ordered())
end
