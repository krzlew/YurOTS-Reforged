-- The Guild Master founds and manages guilds. Each action collects the names it
-- needs, then says them back in one question (npcAsk in lib/npc.lua) and acts
-- only on 'yes'.
-- XML mode: guilds.xml, with the 2006 rules and rank names (onCreatureSay).
-- SQL mode: the website's tables and rules, shared with the website, which
-- also handles rank names, the message of the day, description and logo
-- (sqlSay; guildAction and guildInfo check and write in the server).
focus = 0
talk_start = 0
target = 0
following = false
attacking = false
talk_state = 0
gstat = 0		-- guild status
grank = ''		-- guild rank
gname = ''		-- guild name
cname = ''		-- name of player who talks to us
pname = ''		-- name of some other player
maxnamelen = 30
maxranklen = 20
maxnicklen = 20
leaderlevel = 50
NONE = 0
INVITED = 1
MEMBER = 2
VICE = 3
LEADER = 4
allow_pattern = '^[a-zA-Z0-9 -]+$'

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

function whatElse()
	selfSay('What else can I do for you?')
end

-- nil when text is fine as a name, rank or nick, else why not
function badText(text, what, maxlen)
	if string.len(text) > maxlen then
		return 'Sorry, ' .. what .. ' cannot be longer than ' .. maxlen .. ' characters.'
	elseif not string.find(text, allow_pattern) then
		return 'Sorry, ' .. what .. ' contains illegal characters.'
	end
	return nil
end

-- SQL mode: a check or write by the server; says why not and returns false
function sqlDo(cid, action, arg, check)
	local err = guildAction(cid, action, arg, check)
	if err then
		selfSay(err)
		return false
	end
	return true
end

-- SQL mode: arg as typed (a guild name, player name or nick) goes to the check,
-- then the question; 'yes' writes it and says done
function sqlAsk(cid, action, arg, question, done)
	if sqlDo(cid, action, arg, true) then
		npcAsk(cid, question, function()
			if sqlDo(cid, action, arg, false) then
				selfSay(done)
			end
		end, whatElse)
	end
end

-- SQL mode: the questions after a keyword, by talk_state
sql_asks = {
	found = {'What name should your guild have?', function(cid, g, arg)
		sqlAsk(cid, 'found', arg, 'Do you want to found the guild ' .. arg .. '?', 'You are now the leader of ' .. arg .. '.')
	end},
	join = {nil, function(cid, g, arg)
		sqlAsk(cid, 'join', arg, 'Do you want to join ' .. arg .. '?', 'You are now a member of ' .. arg .. '.')
	end},
	invite = {'Who do you want to invite to your guild?', function(cid, g, arg)
		sqlAsk(cid, 'invite', arg, 'Do you want to invite ' .. arg .. ' to ' .. g.guild .. '?', 'You have invited ' .. arg .. ' to your guild.')
	end},
	kick = {'Who do you want to kick today?', function(cid, g, arg)
		sqlAsk(cid, 'kick', arg, 'Do you want to kick ' .. arg .. ' from ' .. g.guild .. '?', 'You kicked ' .. arg .. ' from your guild.')
	end},
	pass = {'Who do you want to be the new leader?', function(cid, g, arg)
		sqlAsk(cid, 'pass', arg, 'Do you want to make ' .. arg .. ' the new leader of ' .. g.guild
				.. '? You will get the lowest rank.', arg .. ' is the new leader of ' .. g.guild .. '.')
	end},
	vice = {'Which member do you want to promote to vice-leader?', function(cid, g, arg)
		sqlAsk(cid, 'vice', arg, 'Do you want to make ' .. arg .. ' a vice-leader of ' .. g.guild .. '?', arg .. ' is now a vice-leader of your guild.')
	end},
	member = {'Which vice-leader do you want to demote to regular member?', function(cid, g, arg)
		sqlAsk(cid, 'member', arg, 'Do you want to make ' .. arg .. ' a regular member of ' .. g.guild .. '?', arg .. ' is now a regular member of your guild.')
	end},
	nick = {'What nick do you want (say none to clear it)?', function(cid, g, arg)
		if string.lower(arg) == 'none' then
			sqlAsk(cid, 'nick', '', 'Do you want to clear your nick?', 'You have no nick now.')
		else
			sqlAsk(cid, 'nick', arg, 'Do you want your nick to be ' .. arg .. '?', 'Your nick is now ' .. arg .. '.')
		end
	end},
}

sql_keywords = {
	{'found', 'found'}, {'join', 'join'}, {'leave', 'leave'}, {'invite', 'invite'},
	{'kick', 'kick'}, {'exclude', 'kick'}, {'pass', 'pass'}, {'vice', 'vice'},
	{'member', 'member'}, {'nick', 'nick'}, {'title', 'nick'},
}

sql_action = nil	-- the action whose name, player or nick comes next

function sqlSay(cid, msg)
	local g = guildInfo(cid)

	if sql_action then	-- msg is a name, player or nick, as typed
		local action = sql_action
		sql_action = nil
		sql_asks[action][2](cid, g, msg)
		return
	end

	if msgcontains(msg, 'job') or msgcontains(msg, 'offer') or msgcontains(msg, 'help') then
		selfSay('I found and manage guilds. Say found to found one, join to accept an invitation, leave to leave'
				.. ' your guild or nick to set your nick.')
		selfSay('Leaders and vice-leaders can invite. Leaders can kick, pass the leadership, and make a member'
				.. ' vice or a vice-leader member again. Ranks, the message of the day, description and logo are on the website.')
		return
	end

	local action = nil
	for _, k in ipairs(sql_keywords) do
		if action == nil and msgcontains(msg, k[1]) then
			action = k[2]
		end
	end
	if action == nil then
		return
	end

	if action == 'leave' then
		sqlAsk(cid, 'leave', '', 'Do you want to leave ' .. g.guild .. '?', 'You have left ' .. g.guild .. '.')
	elseif action == 'join' then
		if sqlDo(cid, 'join', '', true) then
			if #g.invites == 1 then
				sql_asks.join[2](cid, g, g.invites[1])
			else
				selfSay('You are invited to ' .. table.concat(g.invites, ' and ') .. '. Which guild do you want to join?')
				sql_action = 'join'
			end
		end
	elseif sqlDo(cid, action, '', true) then
		selfSay(sql_asks[action][1])
		sql_action = action
	end
end

function onCreatureSay(cid, type, msg)
	cname = creatureGetName(cid)

	if msgcontains(msg, 'hi') and focus == 0 and getDistanceToCreature(cid) < 4 then
		selfSay('Hello ' .. cname .. '! How can I help you?')
		npcForget()
		talk_state = 0
		sql_action = nil
		focus = cid
		talk_start = os.time()

	elseif msgcontains(msg, 'hi') and focus ~= cid and getDistanceToCreature(cid) < 4 then
		selfSay('Sorry, ' .. cname .. '! I talk to you in a minute.')

	elseif msgcontains(msg, 'bye') and focus == cid and getDistanceToCreature(cid) < 4 then
		selfSay('Good bye, ' .. cname .. '!')
		npcForget()
		talk_state = 0
		focus = 0
		talk_start = 0

	elseif focus == cid and guildsOnWebsite() then	-- SQL mode
		talk_start = os.time()
		if not npcAnswer(cid, msg) then
			sqlSay(cid, msg)
		end

	elseif focus == cid then
		talk_start = os.time()
		if npcAnswer(cid, msg) then
			return
		end

		if talk_state == 0 then
			msg = string.lower(msg)

			if msgcontains(msg, 'job') or msgcontains(msg, 'offer') or msgcontains(msg, 'help') then
				selfSay('I found and manage guilds. Say found to found one (level ' .. leaderlevel
						.. '), join to accept an invitation or leave to leave your guild.')
				selfSay('Leaders and vice-leaders can invite or kick. Leaders can pass the leadership,'
						.. ' make a member vice or a vice-leader member again, and set a nick.')

			elseif msgcontains(msg, 'found') then	-- found a new guild
				if getPlayerLevel(cname) >= leaderlevel then
					gstat = getPlayerGuildStatus(cname)

					if gstat == NONE or gstat == INVITED then
						selfSay('What name your guild should have?')
						talk_state = 1
					else
						selfSay('Sorry, you are member of a guild.')
					end
				else
					selfSay('Sorry, you need level ' .. leaderlevel .. ' to found a guild.')
				end

			elseif msgcontains(msg, 'join') then	-- join a guild when invited
				gstat = getPlayerGuildStatus(cname)

				if gstat == NONE then
					selfSay('Sorry, you are not invited to any guild.')
				elseif gstat == INVITED then
					local g = getPlayerGuildName(cname)
					npcAsk(cid, 'Do you want to join ' .. g .. '?', function()
						setPlayerGuildStatus(cname, MEMBER)
						selfSay('You are now member of ' .. g .. '.')
					end, whatElse)
				else
					selfSay('Sorry, you are a member of a guild.')
				end

			elseif msgcontains(msg, 'exclude') or msgcontains(msg, 'kick') then	-- kick player from a guild
				gstat = getPlayerGuildStatus(cname)

				if gstat == VICE or gstat == LEADER then
					selfSay('Who do you want to kick today?')
					talk_state = 4
				else
					selfSay('Sorry, only leader and vice-leaders can kick players from a guild.')
				end

			elseif msgcontains(msg, 'invite') then	-- invite player to a guild
				gstat = getPlayerGuildStatus(cname)

				if gstat == VICE or gstat == LEADER then
					selfSay('Who do you want to invite to your guild?')
					talk_state = 5
				else
					selfSay('Sorry, only leader and vice-leaders can invite players to a guild.')
				end

			elseif msgcontains(msg, 'leave') then	-- leave a guild
				gstat = getPlayerGuildStatus(cname)

				if gstat == NONE or gstat == INVITED then
					selfSay('You are not in a guild.')
				else
					local g = getPlayerGuildName(cname)
					local question = 'Do you want to leave ' .. g .. '?'
					if gstat == LEADER then
						question = 'You are the leader of ' .. g .. '. If you leave, no one can invite new players. Are you sure?'
					end
					npcAsk(cid, question, function()
						clearPlayerGuild(cname)
						selfSay('You have left ' .. g .. '.')
					end, whatElse)
				end

			elseif msgcontains(msg, 'pass') then	-- pass leadership
				if getPlayerGuildStatus(cname) == LEADER then
					selfSay('Who do you want to be a new leader?')
					talk_state = 8
				else
					selfSay('Sorry, only leader can resign from his position.')
				end

			elseif msgcontains(msg, 'vice') then	-- set vice leader
				if getPlayerGuildStatus(cname) == LEADER then
					selfSay('Which member do you want to promote to vice-leader?')
					talk_state = 9
				else
					selfSay('Sorry, only leader can promote member to vice-leader.')
				end

			elseif msgcontains(msg, 'member') then	-- remove vice-leader
				if getPlayerGuildStatus(cname) == LEADER then
					selfSay('Which vice-leader do you want to demote to regular member?')
					talk_state = 10
				else
					selfSay('Sorry, only leader can demote vice-leaders to members.')
				end

			elseif msgcontains(msg, 'nick') or msgcontains(msg, 'title') then	-- set nick
				if getPlayerGuildStatus(cname) == LEADER then
					selfSay('Whose nick do you want to change?')
					talk_state = 11
				else
					selfSay('Sorry, only leader can change nicks.')
				end
			end

		else	-- talk_state != 0: msg is a name, rank or nick, as typed
			local state = talk_state
			talk_state = 0

			if state == 1 then		-- name of the new guild
				local bad = badText(msg, 'guild name', maxnamelen)
				if bad then
					selfSay(bad)
				else
					gname = msg
					selfSay('And what rank do you wish to have?')
					talk_state = 2
				end

			elseif state == 2 then	-- rank of the leader
				local bad = badText(msg, 'rank name', maxranklen)
				if bad then
					selfSay(bad)
				else
					local g, r = gname, msg
					-- the guild is made only now: a founding left half way leaves no empty guild
					npcAsk(cid, 'Do you want to found the guild ' .. g .. ' and take the rank ' .. r .. '?', function()
						if foundNewGuild(g) == 0 then
							selfSay('Sorry, there is already a guild with that name.')
						else
							setPlayerGuild(cname, LEADER, r, g)
							selfSay('You are now leader of ' .. g .. '.')
						end
					end, whatElse)
				end

			elseif state == 4 then	-- kick player
				local p = msg
				local g = getPlayerGuildName(cname)

				if cname == p then
					selfSay('To kick yourself say leave.')
				elseif g ~= getPlayerGuildName(p) then
					selfSay('Sorry, ' .. p .. ' is not in your guild.')
				elseif getPlayerGuildStatus(cname) <= getPlayerGuildStatus(p) then
					selfSay('Sorry, vice-leaders can kick only regular members.')
				else
					npcAsk(cid, 'Do you want to kick ' .. p .. ' from ' .. g .. '?', function()
						clearPlayerGuild(p)
						selfSay('You kicked ' .. p .. ' from your guild.')
					end, whatElse)
				end

			elseif state == 5 then	-- name of the invited player
				gstat = getPlayerGuildStatus(msg)

				if gstat == MEMBER or gstat == VICE or gstat == LEADER then
					selfSay('Sorry, ' .. msg .. ' is in another guild.')
				else
					pname = msg
					selfSay('And what rank do you wish to give him/her?')
					talk_state = 6
				end

			elseif state == 6 then	-- rank of the invited player
				local bad = badText(msg, 'rank name', maxranklen)
				if bad then
					selfSay(bad)
				else
					local p, r, g = pname, msg, getPlayerGuildName(cname)
					npcAsk(cid, 'Do you want to invite ' .. p .. ' to ' .. g .. ' as ' .. r .. '?', function()
						setPlayerGuild(p, INVITED, r, g)
						selfSay('You have invited ' .. p .. ' to your guild.')
					end, whatElse)
				end

			elseif state == 8 then	-- pass leadership
				local p = msg
				local g = getPlayerGuildName(cname)

				if getPlayerLevel(p) < leaderlevel then
					selfSay('Sorry, ' .. p .. ' is not online.')
				elseif g ~= getPlayerGuildName(p) then
					selfSay('Sorry, ' .. p .. ' is not in your guild.')
				else
					npcAsk(cid, 'Do you want to make ' .. p .. ' the new leader of ' .. g
							.. '? You will become a regular member.', function()
						setPlayerGuildStatus(cname, MEMBER)
						setPlayerGuildStatus(p, LEADER)
						selfSay(p .. ' is a new leader of ' .. g .. '.')
					end, whatElse)
				end

			elseif state == 9 or state == 10 then	-- set vice-leader or regular member
				local p = msg
				local g = getPlayerGuildName(cname)
				local s = getPlayerGuildStatus(p)

				if cname == p then
					selfSay('To resign from leadership say pass.')
				elseif g ~= getPlayerGuildName(p) then
					selfSay('Sorry, ' .. p .. ' is not in your guild.')
				elseif s == INVITED then
					selfSay('Sorry, ' .. p .. ' hasn\'t joined your guild yet.')
				elseif state == 9 and s == VICE then
					selfSay(p .. ' is already a vice-leader.')
				elseif state == 10 and s == MEMBER then
					selfSay(p .. ' is already a regular member.')
				elseif state == 9 then
					npcAsk(cid, 'Do you want to make ' .. p .. ' a vice-leader of ' .. g .. '?', function()
						setPlayerGuildStatus(p, VICE)
						selfSay(p .. ' is now a vice-leader of your guild.')
					end, whatElse)
				else
					npcAsk(cid, 'Do you want to make ' .. p .. ' a regular member of ' .. g .. '?', function()
						setPlayerGuildStatus(p, MEMBER)
						selfSay(p .. ' is now a regular member of your guild.')
					end, whatElse)
				end

			elseif state == 11 then	-- name of player to change nick
				if getPlayerGuildName(cname) == getPlayerGuildName(msg) then
					pname = msg
					selfSay('And what nick do you want him to have (say none to clear)?')
					talk_state = 12
				else
					selfSay('Sorry, ' .. msg .. ' is not in your guild.')
				end

			elseif state == 12 then	-- nick
				local p = pname
				if string.lower(msg) == 'none' then
					npcAsk(cid, 'Do you want to clear ' .. p .. '\'s nick?', function()
						setPlayerGuildNick(p, '')
						selfSay(p .. ' now has no nick.')
					end, whatElse)
				else
					local bad = badText(msg, 'nick', maxnicklen)
					if bad then
						selfSay(bad)
					else
						local n = msg
						npcAsk(cid, 'Do you want to set ' .. p .. '\'s nick to ' .. n .. '?', function()
							setPlayerGuildNick(p, n)
							selfSay('You have changed ' .. p .. '\'s nick.')
						end, whatElse)
					end
				end
			end
		end
	end
end

function onCreatureChangeOutfit(creature)
end

function onThink()
	if (os.time() - talk_start) > 45 then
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
