-- YurOTS Reforged: accounts and players for sourcedata = "SQL" (MySQL 8 / MariaDB 10.5+)
--
-- Table and column names follow the OTHire / TFS layout that MyAAC (the website,
-- see compose.yaml) reads and writes. Columns marked "web" are used only by the
-- website; the server never writes them. Columns marked "server" are YurOTS-only.
--
-- Text columns are latin1: names, texts and descriptions come from the Tibia 7.6
-- client as Windows-1252 (latin1 in MySQL). The map and spawns stay in XML
-- files under data/. House definitions (tiles, entrance) stay in
-- data/houses.xml; their owners, access lists and items are stored here.

CREATE TABLE IF NOT EXISTS accounts (
  id          INT UNSIGNED NOT NULL,              -- account number
  password    VARCHAR(255) NOT NULL DEFAULT '',   -- hash of salt + password (passwordtype in config.lua)
  salt        VARCHAR(40) NOT NULL DEFAULT '',    -- random per account; MyAAC uses it too
  type        INT NOT NULL DEFAULT 0,
  premdays    INT NOT NULL DEFAULT 0,             -- shown in the character list; premium itself is players.premticks
  lastday     INT NOT NULL DEFAULT 0,             -- web: when premdays was last counted down (MyAAC)
  email       VARCHAR(255) NOT NULL DEFAULT '',   -- web
  created     INT NOT NULL DEFAULT 0,             -- web
  PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS account_vips (        -- server
  account_id  INT UNSIGNED NOT NULL,
  position    TINYINT UNSIGNED NOT NULL,          -- index in the VIP list (0-29)
  name        VARCHAR(32) NOT NULL,
  PRIMARY KEY (account_id, position),
  CONSTRAINT fk_account_vips_account FOREIGN KEY (account_id) REFERENCES accounts (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- Temples. A character with temple 0,0,0 gets the temple of its town_id, and a
-- character at position 0,0,0 (new from the website) starts in its temple.
CREATE TABLE IF NOT EXISTS towns (
  id          INT UNSIGNED NOT NULL,
  name        VARCHAR(255) NOT NULL,
  posx        INT NOT NULL DEFAULT 0,
  posy        INT NOT NULL DEFAULT 0,
  posz        INT NOT NULL DEFAULT 0,
  PRIMARY KEY (id),
  UNIQUE KEY uk_towns_name (name)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

INSERT IGNORE INTO towns (id, name, posx, posy, posz) VALUES
  (1, 'Main', 160, 54, 7),
  (2, 'Rookgaard', 85, 211, 7);

CREATE TABLE IF NOT EXISTS players (
  id              INT UNSIGNED NOT NULL AUTO_INCREMENT,
  name            VARCHAR(32) NOT NULL,
  account_id      INT UNSIGNED NOT NULL,
  group_id        INT NOT NULL DEFAULT 1,           -- web (the server uses access)
  access          INT NOT NULL DEFAULT 0,           -- server: 0 player .. 3 GM
  sex             TINYINT NOT NULL DEFAULT 0,
  direction       TINYINT NOT NULL DEFAULT 2,
  experience      BIGINT NOT NULL DEFAULT 0,
  level           INT NOT NULL DEFAULT 1,
  maglevel        INT NOT NULL DEFAULT 0,
  vocation        TINYINT NOT NULL DEFAULT 0,
  promotion       TINYINT NOT NULL DEFAULT 0,
  health          INT NOT NULL DEFAULT 150,
  healthmax       INT NOT NULL DEFAULT 150,
  mana            INT NOT NULL DEFAULT 0,
  manamax         INT NOT NULL DEFAULT 0,
  manaspent       BIGINT NOT NULL DEFAULT 0,
  soul            INT NOT NULL DEFAULT 0,           -- web (no soul points in 7.6)
  food            INT NOT NULL DEFAULT 0,           -- server
  cap             INT NOT NULL DEFAULT 0,
  looktype        INT NOT NULL DEFAULT 128,
  lookhead        INT NOT NULL DEFAULT 0,
  lookbody        INT NOT NULL DEFAULT 0,
  looklegs        INT NOT NULL DEFAULT 0,
  lookfeet        INT NOT NULL DEFAULT 0,
  posx            INT NOT NULL DEFAULT 0,
  posy            INT NOT NULL DEFAULT 0,
  posz            INT NOT NULL DEFAULT 0,
  town_id         INT NOT NULL DEFAULT 1,
  temple_x        INT NOT NULL DEFAULT 0,           -- server
  temple_y        INT NOT NULL DEFAULT 0,           -- server
  temple_z        INT NOT NULL DEFAULT 0,           -- server
  lastlogin       BIGINT NOT NULL DEFAULT 0,
  lastlogout      BIGINT NOT NULL DEFAULT 0,
  lastip          INT UNSIGNED NOT NULL DEFAULT 0,
  online          TINYINT NOT NULL DEFAULT 0,
  premticks       BIGINT NOT NULL DEFAULT 0,        -- server
  banned          TINYINT NOT NULL DEFAULT 0,       -- server
  skull_type      TINYINT NOT NULL DEFAULT 0,
  skull_time      BIGINT NOT NULL DEFAULT 0,
  skull_kills     INT NOT NULL DEFAULT 0,           -- server
  absolve_ticks   BIGINT NOT NULL DEFAULT 0,        -- server
  balance         INT NOT NULL DEFAULT 0,           -- web
  conditions      BLOB NULL,                        -- web
  save            TINYINT NOT NULL DEFAULT 1,       -- web
  created         INT NOT NULL DEFAULT 0,           -- web
  comment         VARCHAR(5000) NOT NULL DEFAULT '',-- web
  hide            TINYINT NOT NULL DEFAULT 0,       -- web
  deleted         TINYINT NOT NULL DEFAULT 0,       -- web
  PRIMARY KEY (id),
  UNIQUE KEY uk_players_name (name),
  KEY idx_players_account (account_id),
  KEY idx_players_online (online),
  CONSTRAINT fk_players_account FOREIGN KEY (account_id) REFERENCES accounts (id)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS player_skills (
  player_id   INT UNSIGNED NOT NULL,
  skillid     TINYINT UNSIGNED NOT NULL,          -- 0 fist .. 6 fishing
  value       INT NOT NULL DEFAULT 10,
  count       BIGINT NOT NULL DEFAULT 0,          -- tries
  PRIMARY KEY (player_id, skillid),
  CONSTRAINT fk_player_skills_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS player_spells (       -- server
  player_id   INT UNSIGNED NOT NULL,
  words       VARCHAR(64) NOT NULL,
  PRIMARY KEY (player_id, words),
  CONSTRAINT fk_player_spells_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- TFS 1.x layout. killed_by is a player or monster name; is_player says which.
CREATE TABLE IF NOT EXISTS player_deaths (
  id              INT UNSIGNED NOT NULL AUTO_INCREMENT,
  player_id       INT UNSIGNED NOT NULL,
  time            BIGINT NOT NULL,
  level           INT NOT NULL,
  killed_by       VARCHAR(255) NOT NULL,
  is_player       TINYINT NOT NULL DEFAULT 0,
  mostdamage_by   VARCHAR(255) NOT NULL DEFAULT '',
  mostdamage_is_player TINYINT NOT NULL DEFAULT 0,
  unjustified     TINYINT NOT NULL DEFAULT 0,
  mostdamage_unjustified TINYINT NOT NULL DEFAULT 0,
  PRIMARY KEY (id),
  KEY idx_player_deaths_player (player_id, time),
  KEY idx_player_deaths_killed_by (killed_by),
  CONSTRAINT fk_player_deaths_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS player_storage (
  player_id   INT UNSIGNED NOT NULL,
  `key`       INT UNSIGNED NOT NULL,
  value       BIGINT NOT NULL,
  PRIMARY KEY (player_id, `key`),
  CONSTRAINT fk_player_storage_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- Items as a tree (OTHire layout). sid numbers the items of one player.
-- player_items: pid 1-10 is the inventory slot; a larger pid is the sid of the
-- container the item is in. player_depotitems: pid is the depot id for a depot
-- chest; a larger pid (> 100) is the sid of the container. sids start at 101.
-- attributes holds the optional attributes (see ioplayersql.cpp: action id,
-- unique id, charges, decay time, text, description, teleport destination).
CREATE TABLE IF NOT EXISTS player_items (
  player_id   INT UNSIGNED NOT NULL,
  sid         INT NOT NULL,
  pid         INT NOT NULL DEFAULT 0,
  itemtype    INT NOT NULL,
  count       INT NOT NULL DEFAULT 0,
  attributes  BLOB NULL,
  PRIMARY KEY (player_id, sid),
  CONSTRAINT fk_player_items_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS player_depotitems (
  player_id   INT UNSIGNED NOT NULL,
  sid         INT NOT NULL,
  pid         INT NOT NULL DEFAULT 0,
  itemtype    INT NOT NULL,
  count       INT NOT NULL DEFAULT 0,
  attributes  BLOB NULL,
  PRIMARY KEY (player_id, sid),
  CONSTRAINT fk_player_depotitems_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- Houses. The server writes one row per house in data/houses.xml (id, name,
-- town_id, size = number of tiles) and the owner; rows of houses no longer in
-- houses.xml are deleted. The server also creates these three tables when
-- they are missing (iohousesql.cpp); keep both in sync.
CREATE TABLE IF NOT EXISTS houses (
  id              INT UNSIGNED NOT NULL,              -- houseid in data/houses.xml
  owner           INT NOT NULL DEFAULT 0,             -- players.id, 0 = nobody
  paid            INT UNSIGNED NOT NULL DEFAULT 0,    -- web (no rent in 7.6)
  warnings        INT NOT NULL DEFAULT 0,             -- web
  name            VARCHAR(255) NOT NULL,
  rent            INT NOT NULL DEFAULT 0,             -- web
  town_id         INT NOT NULL DEFAULT 0,
  bid             INT NOT NULL DEFAULT 0,             -- web (auctions)
  bid_end         INT NOT NULL DEFAULT 0,             -- web
  last_bid        INT NOT NULL DEFAULT 0,             -- web
  highest_bidder  INT NOT NULL DEFAULT 0,             -- web
  size            INT NOT NULL DEFAULT 0,
  beds            INT NOT NULL DEFAULT 0,             -- web (no beds in 7.6)
  PRIMARY KEY (id),
  KEY idx_houses_owner (owner)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- Access lists, one name per line. listid 256 = guests, 257 = subowners, 0 = the
-- owners of the door at posx/posy/posz.
CREATE TABLE IF NOT EXISTS house_lists (
  house_id    INT UNSIGNED NOT NULL,
  listid      INT NOT NULL,
  posx        INT NOT NULL DEFAULT 0,
  posy        INT NOT NULL DEFAULT 0,
  posz        INT NOT NULL DEFAULT 0,
  list        TEXT NOT NULL,
  PRIMARY KEY (house_id, listid, posx, posy, posz),
  CONSTRAINT fk_house_lists_house FOREIGN KEY (house_id) REFERENCES houses (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- Movable items in houses, like player_items: pid 0 = lying on the tile at
-- posx/posy/posz (stacked in sid order), a larger pid is the sid of the container.
CREATE TABLE IF NOT EXISTS house_items (
  house_id    INT UNSIGNED NOT NULL,
  posx        INT NOT NULL,
  posy        INT NOT NULL,
  posz        INT NOT NULL,
  sid         INT NOT NULL,
  pid         INT NOT NULL DEFAULT 0,
  itemtype    INT NOT NULL,
  count       INT NOT NULL DEFAULT 0,
  attributes  BLOB NULL,
  PRIMARY KEY (house_id, sid),
  CONSTRAINT fk_house_items_house FOREIGN KEY (house_id) REFERENCES houses (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- Guilds are managed on the website (MyAAC). The server reads a player's guild,
-- rank (level 3 leader, 2 vice-leader, 1 member) and nick from here at login
-- and at each server save; guild invites are website only.
CREATE TABLE IF NOT EXISTS guilds (
  id            INT NOT NULL AUTO_INCREMENT,
  name          VARCHAR(255) NOT NULL,
  ownerid       INT NOT NULL,
  creationdata  INT NOT NULL,
  motd          VARCHAR(255) NOT NULL DEFAULT '',
  description   VARCHAR(5000) NOT NULL DEFAULT '',
  logo_name     VARCHAR(255) NOT NULL DEFAULT 'default.gif',
  PRIMARY KEY (id),
  UNIQUE KEY uk_guilds_name (name)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS guild_ranks (
  id          INT NOT NULL AUTO_INCREMENT,
  guild_id    INT NOT NULL,
  name        VARCHAR(255) NOT NULL,
  level       INT NOT NULL,
  PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS guild_membership (
  player_id   INT NOT NULL,
  guild_id    INT NOT NULL,
  rank_id     INT NOT NULL,
  nick        VARCHAR(15) NOT NULL DEFAULT '',
  PRIMARY KEY (player_id)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS guild_invites (
  player_id   INT NOT NULL DEFAULT 0,
  guild_id    INT NOT NULL DEFAULT 0,
  date        INT NOT NULL,
  PRIMARY KEY (player_id, guild_id)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;
