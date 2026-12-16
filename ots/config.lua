---------------------------- OTServ configuration ------------------------------

-- datadir
datadir = "data/"

-- sets what map to load
map = "data/world/test.otbm"

-- OTBM for binary maps, XML for OTX maps
mapkind = "OTBM"

-- SQL for acc/player info from SQL, XML for acc/player info from XML
-- (settings below marked with os.getenv can be overridden by environment variables, e.g. in Docker)
sourcedata = os.getenv("OTS_SOURCEDATA") or "XML"

-- the message the player gets when he logs in
loginmsg = "Welcome to YurOTS"

-- the port otserv listens on
port = os.getenv("OTS_PORT") or "7171"

-- name of our server
servername = "YurOTS"

-- name of the owner of our server
ownername = "Yurez"

-- email of the owner of our server
owneremail = ""

-- the url for more server info
url = ""

-- the location of the server
location = "Poland"

-- the ip the server should redirect too (auto - set as first local ip)
ip = os.getenv("OTS_IP") or "auto"

-- give clients from the server's local networks the local address instead of the ip above (yes/no)
-- set to "no" behind NAT or in Docker, where port-forwarded clients look local
localips = os.getenv("OTS_LOCAL_IPS") or "yes"

-- The messagebox you sometimes get before you choose characters
motd = "Welcome to YurOTS"
motdnum="0"

-- how account passwords are stored: pbkdf2 (slow hash, use this one), sha1, md5, or
-- plain (XML mode only; the sample XML accounts are plain). The website
-- (MyAAC) must use the same type. The old md5passwords = "yes" still means md5.
passwordtype = os.getenv("OTS_PASSWORD_TYPE") or (sourcedata == "SQL" and "pbkdf2" or "plain")

-- wrong passwords allowed per IP and account, and per IP, within logintriestime
-- seconds (0 = no limit)
logintries = 10
logintriesperip = 100
logintriestime = 300

-- open connections (players in the game included), in total and per IP (0 = no limit)
-- Docker on Mac/Windows shows all players with one IP: keep the second above maxplayers
maxconnections = 500
maxconnectionsperip = 50

-- game mode (OTS_GAMEMODE). options:
--   normal: players make accounts and characters on the website, level up, buy
--           houses and form guilds; everything is saved
--   war:    the public account 1 (password 1) holds level 100 characters, one
--           per vocation, with full gear (data/war/); several people can play
--           one character at a time, nothing is saved, houses are closed
gamemode = os.getenv("OTS_GAMEMODE") or "normal"

-- world type (OTS_WORLDTYPE). options: pvp, no-pvp, pvp-enforced
worldtype = os.getenv("OTS_WORLDTYPE") or "pvp"

-- max number of players allowed
maxplayers = "28"

-- exhausted time in ms (1000 = 1sec)
exhausted = 2000

-- exhaustion time for healing spells (1000 = 1sec)
exhaustedheal = 1000

-- how many ms to add if the player is already exhausted and tries to cast a spell (1000 = 1sec)
exhaustedadd = 300

-- how long does the player has to stay out of fight to get pz unlocked in ms (1000 = 1sec)
pzlocked = 10*1000

-- allow multiple logins of the same char
allowclones = gamemode == "war" and 1 or 0

-- war mode: how many bots log in with the server (OTS_WARBOTS); clones of the
-- war characters that walk, fight and heal like an easy opponent. GMs add and
-- remove bots while the server runs with /bot
warbots = tonumber(os.getenv("OTS_WARBOTS") or "0")
-- war mode: fill the server with bots up to this many players (OTS_WARBOTS_MIN):
-- a bot leaves when a player logs in and comes back when one logs out. GMs don't
-- count, and bots never take the last free place. /bot min changes it
warbotsmin = tonumber(os.getenv("OTS_WARBOTS_MIN") or "0")

-- vocation names
vocations = {"a sorcerer", "a druid", "a paladin", "a knight"}
promoted_vocations = {"a master sorcerer", "an elder druid", "a royal paladin", "an elite knight"}


--- SQL part
sql_host = os.getenv("OTS_SQL_HOST") or "localhost"
sql_port = os.getenv("OTS_SQL_PORT") or "3306"
sql_user = os.getenv("OTS_SQL_USER") or "root"
sql_pass = os.getenv("OTS_SQL_PASS") or ""
sql_db   = os.getenv("OTS_SQL_DB") or "otserv"


------------------------- YurOTS basic configuration ---------------------------

-- name of your world (seen on the character list when logging in)
worldname = os.getenv("OTS_WORLDNAME") or "YurOTS"

-- how often do server saves it's state (0 = off, 5 = 5min, 60 = hour)
autosave = 10

-- builtin account maker in the client's "create account" (rook/main/none). Off:
-- accounts and characters are made on the website, which limits them per IP and
-- asks for a proof of work
accmaker = "none"

-- how many accounts one IP can make with it within accmakertime seconds (0 = no limit)
accmakerlimit = 5
accmakertime = 3600

-- do you want to enable cap system? (yes/no)
capsystem = "no"

-- do you want players to learn spells before they can use them? (yes/no)
learnspells = gamemode == "war" and "no" or "yes"

-- do you want to give premium account to all players? (yes/no)
freepremmy = gamemode == "war" and "yes" or "no"

-- do you want premium players to wait in queue as others? (yes/no)
queuepremmy = "yes"

-- how much % of {exp, mana, skill, eq, bp} do you lose when dying
diepercent = {"7", "7", "7", "7", "100"}

-- how many summons player can have
maxsummons = 2

-- do you want to give summons for all vocations? (yes/no)
summonsallvoc = "no"

-- chance of losing a spear when shot (0 - none lost, 100000 - all lost)
spearlosechance = 50

-- anti-afk - maximum idle time to kick player (1 = 1min)
kicktime = 15

-- maximum number of items player can keep in his/her depot
maxdepotitems = 1000

-- maximum number of items on a house tile (including those in containers)
maxhousetileitems = 10

-- !buyhouse (facing the door of a free house): the price is the number of the
-- house's tiles times housepricepertile gold; only premium accounts of at least
-- houselevel can buy, one house per account
housepricepertile = 1000
houselevel = 20

-- how much death entries are saved in players file (old are deleted)
maxdeathentries = 10

-- mana consumend by {snakebite, moonlight, volcanic, quagmire, tempest} rod
rodmana = {"2", "3", "5", "8", "13"}

-- mana consumed by wand of {vortex, dragonbreath, plague, cosmic energy, inferno}
wandmana = {"2", "3", "5", "8", "13"}

-- shooting range of {snakebite, moonlight, volcanic, quagmire, tempest} rod
rodrange = {"4", "3", "2", "1", "3"}

-- shooting range of  wand of {vortex, dragonbreath, plague, cosmic energy, inferno}
wandrange = {"4", "3", "2", "1", "3"}

-- damage of burst arrows blast
-- default is from (1*lvl+5*mlvl)*0.24 to (1*lvl+5*mlvl)*0.55
burstarrowdmg = {"1.0", "5.0", "0.24", "0.55"}

--------------------------- Multipliers and gains ------------------------------

-- experience multiplier (how much faster you got exp from monsters)
expmul = 10

-- experience multiplier for pvp-enforced (how much faster you got exp from players)
expmulpvp = 2

-- skill multipliers: 1 - rl tibia, 10 - ten times faster etc. {no-voc, sorcerer, druid, paladin, knight}
weaponmul = {"1", "1", "1", "1", "40"}
distmul = {"1", "1", "1", "40", "1"}
shieldmul = {"1", "1", "1", "20", "20"}
manamul = {"1", "3", "3", "2", "2"}

-- how much points of life,mana,cap do you get when advancing {no-voc, sorcerer, druid, paladin, knight}
capgain = {"10", "10", "10", "20", "25"}
managain = {"5", "30", "30", "15", "5"}
hpgain = {"5", "5", "5", "10", "15"}

-- how much faster do you recovery life,mana after eating food (1 - rl tibia)
healthtickmul = 5
manatickmul = 5

-------------------------------- Skull system ----------------------------------

-- how many unjustified kills to get a red skull
redunjust = 3

-- how many unjustified kills to get banned
banunjust = 6

-- how long do you have white skull after attacking player (1 = 1min)
hittime = 1

-- how long do you have white skull after killing player (1 = 1min)
whitetime = 15

-- how long do you have red skull (1 = 1min)
redtime = 6*60

-- how long do you have to wait to lose 1 unjustified kill (1 = 1min)
fragtime = 12*60

------------------------------ GM access rights --------------------------------

-- access to walk into houses and open house doors
accesshouse = 3

-- access to login without waiting in the queue or when server is closed
accessenter = 2

-- access to ignore damage, exhaustion, cap limit and be ignored by monsters
accessprotect = 2

-- access to broadcast messages and talk in colors (#c blabla - in public channels)
accesstalk = 1

-- access to move distant items from/to distant locations
accessremote = 3

-- access to see id and position of the item you are looking at
accesslook = 2
