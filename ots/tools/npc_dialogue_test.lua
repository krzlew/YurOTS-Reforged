-- NPC dialogues without a server (#39): loads lib/npc.lua and an NPC script
-- with the server functions stubbed, plays conversations and checks what the
-- NPC says and does. Every trade, trip, spell and guild action must ask first.
--
-- usage: lua5.4 ots/tools/npc_dialogue_test.lua
local dir = (arg and arg[0] or ''):match('^(.*)/[^/]*$') or '.'
local scripts = dir .. '/../data/npc/scripts/'

local failed = 0
local function check(what, ok)
	print((ok and 'ok   ' or 'FAIL ') .. what)
	if not ok then
		failed = failed + 1
	end
end

-- a fresh NPC: its own globals, the lib and the script loaded into them
local function npc(script, opts)
	opts = opts or {}
	local n = {said = {}, done = {}}
	local env = setmetatable({}, {__index = _G})
	local names = {[1] = 'Yurez', [2] = 'Bob'}
	local guilds = opts.guilds or {}	-- player name -> {status, guild, rank, nick}
	local function did(...)
		table.insert(n.done, table.concat({...}, ' '))
	end
	env.selfSay = function(text) table.insert(n.said, text) end
	env.selfGetPosition = function() return 100, 100, 7 end
	env.creatureGetPosition = function() return 101, 100, 7 end
	env.selfMoveTo = function() end
	env.selfAttackCreature = function() end
	env.creatureGetName = function(cid) return names[cid] end
	env.buy = function(cid, id, count, price, amount) did('buy', id, count, price, amount) end
	env.sell = function(cid, id, count, price) did('sell', id, count, price) end
	env.pay = function(cid, price) did('pay', price) return opts.money ~= false end
	env.learnSpell = function(cid, words, price, name) did('learn', words, price, name) end
	env.isPremium = function() return true end
	env.isPromoted = function() return false end
	env.buyPremium = function(cid, days, price)
		if opts.money == false then
			return 'Sorry, you do not have enough money.'
		end
		did('premium', days, price)
	end
	env.getPlayerLevel = function(name) return opts.level or 100 end
	env.getPlayerVocation = function() return opts.vocation or 1 end
	env.setPlayerVocation = function(cid, v) did('vocation', v) end
	env.setPlayerMasterPos = function(cid, x, y, z) did('temple', x, y, z) end
	env.getPlayerStorageValue = function() return -1 end
	env.setPlayerStorageValue = function() end
	env.doPlayerRemoveItem = function() return -1 end
	env.guildsOnWebsite = function() return opts.sql == true end
	-- SQL mode: opts.refuse[action .. ' ' .. arg] is the server's answer to a
	-- check; writes are recorded
	env.guildAction = function(cid, action, arg, check)
		local err = (opts.refuse or {})[action .. ' ' .. arg]
		if not check and not err then
			did(action, arg)
		end
		return err
	end
	env.guildInfo = function() return opts.info or {guild = '', level = 0, owner = false, invites = {}} end
	env.foundNewGuild = function(g) did('found', g) return 1 end
	env.getPlayerGuildStatus = function(p) return guilds[p] and guilds[p][1] or 0 end
	env.getPlayerGuildName = function(p) return guilds[p] and guilds[p][2] or '' end
	env.setPlayerGuild = function(p, s, r, g) did('guild', p, s, r, g) end
	env.setPlayerGuildStatus = function(p, s) did('status', p, s) end
	env.clearPlayerGuild = function(p) did('clear', p) end
	env.setPlayerGuildNick = function(p, nick) did('nick', p, nick) end
	assert(loadfile(scripts .. 'lib/npc.lua', 't', env))()
	assert(loadfile(scripts .. script, 't', env))()
	n.env = env
	-- the player says text; returns what the NPC said and did in reply
	function n.say(text, cid)
		n.said, n.done = {}, {}
		env.onCreatureSay(cid or 1, 1, text)
		return table.concat(n.said, ' | '), table.concat(n.done, ', ')
	end
	return n
end

local function has(text, part)
	return string.find(text, part, 1, true) ~= nil
end

-- msgcontains: whole words, plain text
do
	local n = npc('aol.lua')
	local m = n.env.msgcontains
	check('msgcontains finds a word', m('i want a sword', 'sword'))
	check('msgcontains skips a word inside another', not m('swords', 'sword') and not m('uhs', 'uh'))
	check('msgcontains finds a later whole word', m('swords and a sword', 'sword'))
	check('msgcontains takes no patterns', not m('magic plate armor', 'm.a') and m('10 uh', '10 uh'))
	check('msgcontains ignores case', m('Hi there', 'hi'))
end

-- buying asks first
do
	local n = npc('aol.lua')
	n.say('hi')
	local said, done = n.say('scarf')
	check('naming an item asks', said == 'Do you want to buy a scarf for 1000 gold?' and done == '')
	said, done = n.say('yes')
	check('yes buys it', done == 'buy 2661 1 1000 1')
	said, done = n.say('yes')
	check('a second yes buys nothing', done == '')

	n.say('scarf')
	said, done = n.say('no')
	check('no buys nothing', said == 'Then not.' and done == '')

	n.say('scarf')
	said, done = n.say('aol')
	check('another item asks about that one', said == 'Do you want to buy an amulet of loss for 10000 gold?' and done == '')
	said, done = n.say('yes')
	check('yes then buys only the second', done == 'buy 2173 1 10000 1')

	n.say('scarf')
	said, done = n.say('yes', 2)
	check('another player cannot answer', done == '')
	n.env.focus = 0	-- timeout
	n.say('hi')
	said, done = n.say('yes')
	check('a new conversation forgets the question', done == '')
end

-- selling asks first; the longest keyword wins; lists are not items
do
	local n = npc('loot.lua')
	n.say('hi')
	local said, done = n.say('magic plate armor')
	check('longest keyword wins', said == 'Do you want to sell a magic plate armor for 100000 gold?')
	n.say('yes')
	said, done = n.say('swords')
	check('a list is said, not sold', has(said, 'I buy giant (10000 gold)') and done == '')
	said = n.say('chain legs')
	n.say('yes')
	check('chain legs are chain legs', n.done[1] == 'sell 2648 1 50')
end

-- runes: charges in the question
do
	local n = npc('runes.lua')
	n.say('hi')
	check('10 uh', n.say('10 uh') == 'Do you want to buy an ultimate healing rune with 10 charges for 400 gold?')
	check('uh', n.say('uh') == 'Do you want to buy an ultimate healing rune with 1 charge for 40 gold?')
	check('100 sd', n.say('100 sd') == 'Do you want to buy a sudden death rune with 100 charges for 9000 gold?')
	local _, done = n.say('yes')
	check('100 sd bought', done == 'buy 2268 100 9000')
end

-- amounts: items, stacks, fluids, runes by the charge
do
	local n = npc('food.lua')
	n.say('hi')
	local said, done = n.say('5 ham')
	check('5 ham asks for the total', said == 'Do you want to buy 5 hams for 40 gold?' and done == '')
	said, done = n.say('yes')
	check('5 ham bought in one trade', done == 'buy 2671 1 40 5')
	check('2 meat', n.say('i want 2 meat') == 'Do you want to buy 2 pieces of meat for 16 gold?')
	check('hams counts as ham', n.say('3 hams') == 'Do you want to buy 3 hams for 24 gold?')
	check('101 ham is too many', n.say('101 ham') == 'Sorry, I trade 1 to 100 at once.')
	check('0 ham is too few', n.say('0 ham') == 'Sorry, I trade 1 to 100 at once.')
	check('100 ham', n.say('100 ham') == 'Do you want to buy 100 hams for 800 gold?')

	n = npc('bows.lua')
	n.say('hi')
	check('a bare arrow is one arrow', n.say('arrow') == 'Do you want to buy an arrow for 2 gold?')
	check('arrows is one arrow too', n.say('arrows') == 'Do you want to buy an arrow for 2 gold?')
	said = n.say('30 arrows')
	local _, done2 = n.say('yes')
	check('30 arrows', said == 'Do you want to buy 30 arrows for 60 gold?' and done2 == 'buy 2544 1 60 30')

	n = npc('seller.lua')
	n.say('hi')
	said = n.say('5 mana fluids')
	_, done2 = n.say('yes')
	check('5 mana fluids', said == 'Do you want to buy 5 mana fluids for 500 gold?' and done2 == 'buy 2006 7 500 5')
	check('2 torches', n.say('2 torches') == 'Do you want to buy 2 torches for 4 gold?')
	said = n.say('sell 4 vials')
	_, done2 = n.say('yes')
	check('selling 4 vials', said == 'Do you want to sell 4 vials for 40 gold?' and done2 == 'sell 2006 4 40')

	n = npc('runes.lua')
	n.say('hi')
	check('hmm gets the spell\'s charges', n.say('hmm') == 'Do you want to buy a heavy magic missile rune with 5 charges for 40 gold?')
	said = n.say('2 uh')
	_, done2 = n.say('yes')
	check('2 uh is one rune with 2 charges', said == 'Do you want to buy an ultimate healing rune with 2 charges for 80 gold?'
			and done2 == 'buy 2273 2 80')
	check('101 charges are too many', n.say('101 sd') == 'Sorry, a rune holds 1 to 100 charges.')
	check('3 wands of vortex', n.say('3 wands of vortex') == 'Do you want to buy 3 wands of vortex for 1500 gold?')

	n = npc('loot.lua')
	n.say('hi')
	said = n.say('sell 3 swords')
	_, done2 = n.say('yes')
	check('selling 3 swords', said == 'Do you want to sell 3 swords for 75 gold?' and done2 == 'sell 2376 3 75')
	check('swords without a number is the list', has(n.say('swords'), 'I buy giant'))
	check('2 boots of haste', n.say('2 boots of haste') == 'Do you want to sell 2 boots of haste for 8000 gold?')
	check('a payout over 1000000 gold is refused', n.say('20 mpa') == 'Sorry, I cannot pay more than 1000000 gold at once.')
	check('10 mpa is paid', n.say('10 mpa') == 'Do you want to sell 10 magic plate armors for 1000000 gold?')

	n = npc('furniture.lua')
	n.say('hi')
	check('5 boxes', n.say('5 boxes') == 'Do you want to buy 5 boxes for 2500 gold?')
end

-- every keyword of every shop reaches its own entry
for _, script in ipairs({'aol.lua', 'bows.lua', 'food.lua', 'furniture.lua', 'jack.lua', 'loot.lua',
		'rookeq.lua', 'runes.lua', 'seller.lua'}) do
	local n = npc(script)
	local bad = {}
	for _, kind in ipairs({'buy', 'sell'}) do
		for _, e in ipairs(n.env.shop[kind] or {}) do
			for _, word in ipairs(type(e[1]) == 'string' and {e[1]} or e[1]) do
				n.say('hi')
				n.say(word)
				local _, done = n.say('yes')
				local want = kind .. ' ' .. e[3] .. ' ' .. e[4] .. ' ' .. e[5] .. (kind == 'buy' and ' 1' or '')
				if e.charges then
					want = 'buy ' .. e[3] .. ' ' .. e[4] .. ' ' .. e[4] * e[5]
				end
				if done ~= want then
					table.insert(bad, word)
				end
				n.env.focus = 0
			end
		end
	end
	check(script .. ': every keyword trades its own item' .. (#bad > 0 and ' (' .. table.concat(bad, ', ') .. ')' or ''), #bad == 0)
end

-- nothing an NPC says from a shop greeting or list is priced in k or gp
for _, script in ipairs({'aol.lua', 'bows.lua', 'food.lua', 'furniture.lua', 'jack.lua', 'loot.lua',
		'rookeq.lua', 'runes.lua', 'seller.lua', 'boat.lua', 'promote.lua'}) do
	local n = npc(script)
	local text = n.say('hi')
	for _, e in ipairs(n.env.shop and n.env.shop.say or {}) do
		text = text .. ' ' .. table.concat(type(e[2]) == 'string' and {e[2]} or e[2], ' ')
	end
	check(script .. ': prices in gold', not string.find(text, '%d+k%f[%W]') and not string.find(text, '%f[%w]gps?%f[%W]'))
end

-- boat
do
	local n = npc('boat.lua')
	n.say('hi')
	local said, done = n.say('dragon land')
	check('boat asks', said == 'Do you want to sail to Dragon Land for 50 gold?' and done == '')
	said, done = n.say('yes')
	check('yes pays and sails', done == 'pay 50' and has(said, '/send Yurez, 122 119 7'))
end

-- spells
do
	local n = npc('spells_sorc.lua')
	n.say('hi')
	local said, done = n.say('great fireball')
	check('a spell asks', has(said, 'Do you want to learn great fireball for') and done == '')
	said, done = n.say('yes')
	check('yes teaches it, with the name', has(done, 'learn adori gran flam') and has(done, 'great fireball'))
end

-- promotion
do
	local n = npc('promote.lua')
	n.say('hi')
	local said, done = n.say('promotion')
	check('promotion asks in gold', said == 'Do you want to buy promotion for 20000 gold?' and done == '')
	said, done = n.say('yes')
	check('yes promotes', done == 'pay 20000' and has(said, '/promote Yurez'))
end

-- premium in days (#51)
do
	local n = npc('promote.lua')
	n.say('hi')
	local said, done = n.say('premium')
	check('premium lists the days', has(said, '1, 7 or 30 days') and has(said, '10000 gold a day') and done == '')
	said, done = n.say('7')
	check('a number asks with the total', said == 'Do you want to buy 7 days of premium for 70000 gold?' and done == '')
	said, done = n.say('yes')
	check('yes buys the days', done == 'premium 7 70000' and has(said, '7 days of premium more'))
	said, done = n.say('1 day premium')
	check('one day', said == 'Do you want to buy 1 day of premium for 10000 gold?')
	said, done = n.say('premium 5')
	check('other numbers are refused', has(said, 'only 1, 7 or 30') and done == '')

	n = npc('promote.lua', {money = false})
	n.say('hi')
	n.say('30 days')
	said, done = n.say('yes')
	check('no money, no premium', said == 'Sorry, you do not have enough money.' and done == '')
end

-- oracle: one question with both answers
do
	local n = npc('oracle.lua')
	n.say('hi')
	n.say('yes')
	n.say('sorcerer')
	local said, done = n.say('city')
	check('oracle asks with both answers', has(said, 'So you want to be a sorcerer and live in The City?') and done == '')
	said, done = n.say('no')
	check('no goes back to the vocation', has(said, 'What vocation') and done == '')
	n.say('druid')
	n.say('the city')
	said, done = n.say('yes')
	check('yes sets the vocation and sends', done == 'vocation 2, temple 160 54 7' and has(said, '/send Yurez, 160 54 7'))
end

-- guild master: names said back before acting
do
	local guilds = {Yurez = {4, 'Dark Knights'}, Bob = {2, 'Dark Knights'}}
	local n = npc('guild.lua', {guilds = guilds})
	n.say('hi')
	n.say('invite')
	n.say('Alice')
	local said, done = n.say('Recruit')
	check('invite says it back', said == 'Do you want to invite Alice to Dark Knights as Recruit?' and done == '')
	said, done = n.say('yes')
	check('yes invites', done == 'guild Alice 1 Recruit Dark Knights')

	n.say('kick')
	said, done = n.say('Bob')
	check('kick says it back', said == 'Do you want to kick Bob from Dark Knights?' and done == '')
	said, done = n.say('no')
	check('no keeps Bob', done == '')

	n.say('pass')
	said = n.say('Bob')
	check('pass leadership says it back', has(said, 'make Bob the new leader of Dark Knights'))
	n.say('no')

	n.say('nick')
	n.say('Bob')
	said = n.say('Slayer')
	check('nick says it back', said == 'Do you want to set Bob\'s nick to Slayer?')
	local _, done2 = n.say('yes')
	check('yes sets the nick', done2 == 'nick Bob Slayer')
end

do
	local n = npc('guild.lua', {guilds = {}})
	n.say('hi')
	n.say('found')
	local said, done = n.say('New Order')
	check('the guild is not made on its name', done == '')
	said, done = n.say('Lord')
	check('found says it back', said == 'Do you want to found the guild New Order and take the rank Lord?' and done == '')
	said, done = n.say('yes')
	check('yes founds it', done == 'found New Order, guild Yurez 4 Lord New Order')
end

-- guild master, SQL mode: the server checks, the NPC says the names back
do
	local info = {guild = 'Dark Knights', level = 3, owner = true, invites = {}}
	local n = npc('guild.lua', {sql = true, info = info, refuse = {['invite Nobody'] = 'Sorry, there is no character named Nobody.'}})
	n.say('hi')
	check('sql: invite asks whom', n.say('invite') == 'Who do you want to invite to your guild?')
	local said, done = n.say('Alice')
	check('sql: invite says it back', said == 'Do you want to invite Alice to Dark Knights?' and done == '')
	said, done = n.say('yes')
	check('sql: yes invites', done == 'invite Alice' and said == 'You have invited Alice to your guild.')
	n.say('invite')
	said, done = n.say('Nobody')
	check('sql: a failing check answers before any question', said == 'Sorry, there is no character named Nobody.' and done == '')
	check('sql: and asks nothing', n.say('yes') == '')

	n.say('pass')
	said = n.say('Bob')
	check('sql: pass says it back', has(said, 'make Bob the new leader of Dark Knights'))
	_, done = n.say('no')
	check('sql: no passes nothing', done == '')

	n.say('nick')
	said = n.say('Slayer')
	_, done = n.say('yes')
	check('sql: own nick', said == 'Do you want your nick to be Slayer?' and done == 'nick Slayer')
	n.say('nick')
	n.say('none')
	_, done = n.say('yes')
	check('sql: none clears the nick', done == 'nick ')

	check('sql: job mentions the website', has(n.say('job'), 'on the website'))
end

do
	local n = npc('guild.lua', {sql = true, refuse = {['leave '] = 'You are not in a guild.'}})
	n.say('hi')
	n.say('found')
	local said, done = n.say('New Order')
	check('sql: found says it back', said == 'Do you want to found the guild New Order?' and done == '')
	said, done = n.say('yes')
	check('sql: yes founds it', done == 'found New Order' and said == 'You are now the leader of New Order.')
	check('sql: leave outside a guild', n.say('leave') == 'You are not in a guild.')
end

do
	local n = npc('guild.lua', {sql = true, info = {guild = '', level = 0, owner = false, invites = {'Dark Knights'}}})
	n.say('hi')
	local said, done = n.say('join')
	check('sql: one invite asks about it', said == 'Do you want to join Dark Knights?' and done == '')
	_, done = n.say('yes')
	check('sql: yes joins', done == 'join Dark Knights')

	n = npc('guild.lua', {sql = true, info = {guild = '', level = 0, owner = false, invites = {'Dark Knights', 'Old Guard'}}})
	n.say('hi')
	said = n.say('join')
	check('sql: several invites ask which', said == 'You are invited to Dark Knights and Old Guard. Which guild do you want to join?')
	said = n.say('Old Guard')
	_, done = n.say('yes')
	check('sql: then joins that one', said == 'Do you want to join Old Guard?' and done == 'join Old Guard')
end

-- NPCs whose greeting doesn't say what they do answer job, offer and help
do
	local n = npc('guild.lua', {guilds = {}})
	n.say('hi')
	local said, done = n.say('job')
	check('guild master explains on job', has(said, 'Say found to found one (level 50)') and has(said, 'invite or kick') and done == '')
	check('guild master explains on offer', has(n.say('offer'), 'I found and manage guilds'))

	n = npc('oracle.lua')
	n.say('hi')
	said = n.say('job')
	check('oracle explains on job', has(said, 'From level 8 I give you a vocation'))
	said = n.say('help')
	check('oracle explains on help and still waits', has(said, 'Are you ready?'))
	n.say('yes')
	check('then yes still asks the vocation', has(n.said[1], 'What vocation'))
end

if failed > 0 then
	print(failed .. ' failed')
	os.exit(1)
end
print('all passed')
