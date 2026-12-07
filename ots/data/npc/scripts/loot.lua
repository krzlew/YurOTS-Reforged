-- Mad buys loot.
-- Naming an item asks first, 'yes' trades it (shopSay in lib/npc.lua).
-- shop.buy / shop.sell: {keywords, text in the question, item id, count, price in gold}; see shopSay
-- shop.say: {keywords, reply}
shop = {
	sell = {
		{'royal helmet', 'a royal helmet', 2498, 1, 20000},
		{'warrior helmet', 'a warrior helmet', 2475, 1, 3000},
		{'crusader helmet', 'a crusader helmet', 2497, 1, 3000},
		{'crown helmet', 'a crown helmet', 2491, 1, 2000},
		{'devil helmet', 'a devil helmet', 2462, 1, 2000},
		{'mystic turban', 'a mystic turban', 2663, 1, 500},
		{'chain helmet', 'a chain helmet', 2458, 1, 35},
		{'iron helmet', 'an iron helmet', 2459, 1, 30},
		{'steel boots', 'steel boots', 2645, 1, 20000},
		{{'boh', 'boots of haste'}, 'boots of haste', 2195, 1, 4000},
		{{'mpa', 'magic plate armor'}, 'a magic plate armor', 2472, 1, 100000},
		{{'dsm', 'dragon scale mail'}, 'a dragon scale mail', 2492, 1, 30000},
		{'golden armor', 'a golden armor', 2466, 1, 10000},
		{'crown armor', 'a crown armor', 2487, 1, 5000},
		{'knight armor', 'a knight armor', 2476, 1, 3000},
		{'blue robe', 'a blue robe', 2656, 1, 3000},
		{'lady armor', 'a lady armor', 2500, 1, 1000},
		{'plate armor', 'a plate armor', 2463, 1, 300},
		{'brass armor', 'a brass armor', 2465, 1, 200},
		{'chain armor', 'a chain armor', 2464, 1, 100},
		{'golden legs', 'golden legs', 2470, 1, 80000},
		{'crown legs', 'crown legs', 2488, 1, 5000},
		{'knight legs', 'knight legs', 2477, 1, 3000},
		{'plate legs', 'plate legs', 2647, 1, 500},
		{'brass legs', 'brass legs', 2478, 1, 100},
		{'chain legs', 'chain legs', 2648, 1, 50},
		{{'mms', 'shield of the mastermind', 'mastermind shield'}, 'a shield of the mastermind', 2514, 1, 80000},
		{'demon shield', 'a demon shield', 2520, 1, 40000},
		{'vampire shield', 'a vampire shield', 2534, 1, 4000},
		{'medusa shield', 'a medusa shield', 2536, 1, 3500},
		{'amazon shield', 'an amazon shield', 2537, 1, 3000},
		{'crown shield', 'a crown shield', 2519, 1, 2000},
		{'tower shield', 'a tower shield', 2528, 1, 2000},
		{'dragon shield', 'a dragon shield', 2516, 1, 1500},
		{'guardian shield', 'a guardian shield', 2515, 1, 1200},
		{'beholder shield', 'a beholder shield', 2518, 1, 1000},
		{'dwarven shield', 'a dwarven shield', 2525, 1, 100},
		{'giant sword', 'a giant sword', 2393, 1, 10000},
		{'bright sword', 'a bright sword', 2407, 1, 6000},
		{'ice rapier', 'an ice rapier', 2396, 1, 4000},
		{'fire sword', 'a fire sword', 2392, 1, 3000},
		{'serpent sword', 'a serpent sword', 2409, 1, 1500},
		{'spike sword', 'a spike sword', 2383, 1, 800},
		{'two handed sword', 'a two handed sword', 2377, 1, 400},
		{'broad sword', 'a broad sword', 2413, 1, 70},
		{'short sword', 'a short sword', 2406, 1, 30},
		{'sabre', 'a sabre', 2385, 1, 25},
		{'sword', 'a sword', 2376, 1, 25},
		{'dragon lance', 'a dragon lance', 2414, 1, 10000},
		{'fire axe', 'a fire axe', 2432, 1, 10000},
		{'knight axe', 'a knight axe', 2430, 1, 2000},
		{'double axe', 'a double axe', 2387, 1, 200},
		{'halberd', 'a halberd', 2381, 1, 200},
		{'battle axe', 'a battle axe', 2378, 1, 100},
		{'hatchet', 'a hatchet', 2388, 1, 20},
		{'war hammer', 'a war hammer', 2391, 1, 4000},
		{'skull staff', 'a skull staff', 2436, 1, 4000},
		{'dragon hammer', 'a dragon hammer', 2434, 1, 2000},
		{'clerical mace', 'a clerical mace', 2423, 1, 200},
		{'battle hammer', 'a battle hammer', 2417, 1, 60},
		{'mace', 'a mace', 2398, 1, 30},
		{'platinum amulet', 'a platinum amulet', 2171, 1, 2000},
		{'scarf', 'a scarf', 2661, 1, 500},
	},
	say = {
		{'helmets', {
			'I buy royal (20000 gold), warrior (3000 gold), crusader (3000 gold), crown (2000 gold),',
			'devil (2000 gold), chain (35 gold) and iron helmets (30 gold), also mystic turbans (500 gold).',
		}},
		{'boots', 'I buy steel boots (20000 gold) and boots of haste (4000 gold).'},
		{'armors', {
			'I buy golden (10000 gold), crown (5000 gold), knight (3000 gold), lady (1000 gold),',
			'plate (300 gold), brass (200 gold) and chain armors (100 gold),',
			'also magic plate armors (100000 gold), dragon scale mails (30000 gold) and blue robes (3000 gold).',
		}},
		{'legs', {
			'I buy golden (80000 gold), crown (5000 gold), knight (3000 gold), plate (500 gold),',
			'brass (100 gold) and chain legs (50 gold).',
		}},
		{'shields', {
			'I buy demon (40000 gold), vampire (4000 gold), medusa (3500 gold), amazon (3000 gold),',
			'crown (2000 gold), tower (2000 gold), dragon (1500 gold), guardian (1200 gold),',
			'beholder (1000 gold) and dwarven shields (100 gold), also shields of the mastermind (80000 gold).',
		}},
		{'swords', {
			'I buy giant (10000 gold), bright (6000 gold), fire (3000 gold), serpent (1500 gold),',
			'spike (800 gold) and two handed swords (400 gold), also ice rapiers (4000 gold),',
			'broad swords (70 gold), short swords (30 gold), sabres (25 gold) and swords (25 gold).',
		}},
		{'axes', {
			'I buy fire (10000 gold), knight (2000 gold), double (200 gold) and battle axes (100 gold),',
			'also dragon lances (10000 gold), halberds (200 gold) and hatchets (20 gold).',
		}},
		{'clubs', {
			'I buy war (4000 gold), dragon (2000 gold) and battle hammers (60 gold),',
			'also skull staffs (4000 gold), clerical maces (200 gold) and maces (30 gold).',
		}},
		{'amulets', 'I buy platinum amulets (2000 gold) and scarfs (500 gold).'},
	},
}

focus = 0
talk_start = 0
target = 0
following = false
attacking = false

function onThingMove(creature, thing, oldpos, oldstackpos)
end

function onCreatureAppear(creature)
end

function onCreatureDisappear(cid, pos)
	if focus == cid then
		selfSay('Good bye then.')
		focus = 0
		talk_start = 0
	end
end

function onCreatureTurn(creature)
end

function onCreatureSay(cid, type, msg)
	msg = string.lower(msg)

	if msgcontains(msg, 'hi') and focus == 0 and getDistanceToCreature(cid) < 4 then
		selfSay('Hello ' .. creatureGetName(cid) .. '! I buy swords, clubs, axes, helmets, boots, legs, shields, armors and amulets.')
		npcForget()
		focus = cid
		talk_start = os.time()

	elseif msgcontains(msg, 'hi') and focus ~= cid and getDistanceToCreature(cid) < 4 then
		selfSay('Sorry, ' .. creatureGetName(cid) .. '! I talk to you in a minute.')

	elseif focus == cid then
		talk_start = os.time()
		if npcAnswer(cid, msg) or shopSay(cid, msg, shop) then
			return
		end
		if (msgcontains(msg, 'bye') or msgcontains(msg, 'goodbye')) and getDistanceToCreature(cid) < 4 then
			selfSay('Good bye, ' .. creatureGetName(cid) .. '!')
			focus = 0
			talk_start = 0
		end
	end
end

function onCreatureChangeOutfit(creature)
end

function onThink()
	if (os.time() - talk_start) > 30 then
		if focus > 0 then
			selfSay('Next Please...')
		end
		focus = 0
	end
	if focus ~= 0 then
		if getDistanceToCreature(focus) > 5 then
			selfSay('Good bye then.')
			focus = 0
		end
	end
end
