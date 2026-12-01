-- YurOTS Reforged: accounts and players for sourcedata = "SQL" (MySQL 8 / MariaDB 10.5+)
--
-- Text columns are latin1: names, texts and descriptions come from the Tibia 7.6
-- client as Windows-1252 (latin1 in MySQL). Guilds, houses, the map and spawns
-- stay in XML files under data/.

CREATE TABLE IF NOT EXISTS accounts (
  id          INT UNSIGNED NOT NULL,              -- account number
  password    VARCHAR(255) NOT NULL DEFAULT '',   -- plain text or md5 (md5passwords in config.lua)
  type        INT NOT NULL DEFAULT 0,
  premdays    INT NOT NULL DEFAULT 0,
  PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS account_vips (
  account_id  INT UNSIGNED NOT NULL,
  position    TINYINT UNSIGNED NOT NULL,          -- index in the VIP list (0-29)
  name        VARCHAR(32) NOT NULL,
  PRIMARY KEY (account_id, position),
  CONSTRAINT fk_account_vips_account FOREIGN KEY (account_id) REFERENCES accounts (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS players (
  id            INT UNSIGNED NOT NULL AUTO_INCREMENT,
  name          VARCHAR(32) NOT NULL,
  account_id    INT UNSIGNED NOT NULL,
  sex           TINYINT NOT NULL DEFAULT 0,
  lookdir       TINYINT NOT NULL DEFAULT 2,
  experience    BIGINT NOT NULL DEFAULT 0,
  level         INT NOT NULL DEFAULT 1,
  maglevel      INT NOT NULL DEFAULT 0,
  vocation      TINYINT NOT NULL DEFAULT 0,
  access        INT NOT NULL DEFAULT 0,
  capacity      INT NOT NULL DEFAULT 0,
  lastlogin     BIGINT NOT NULL DEFAULT 0,
  premticks     BIGINT NOT NULL DEFAULT 0,
  promoted      TINYINT NOT NULL DEFAULT 0,
  banned        TINYINT NOT NULL DEFAULT 0,
  pos_x         INT NOT NULL DEFAULT 0,
  pos_y         INT NOT NULL DEFAULT 0,
  pos_z         INT NOT NULL DEFAULT 0,
  temple_x      INT NOT NULL DEFAULT 0,
  temple_y      INT NOT NULL DEFAULT 0,
  temple_z      INT NOT NULL DEFAULT 0,
  skull_type    TINYINT NOT NULL DEFAULT 0,
  skull_kills   INT NOT NULL DEFAULT 0,
  skull_ticks   BIGINT NOT NULL DEFAULT 0,
  absolve_ticks BIGINT NOT NULL DEFAULT 0,
  health        INT NOT NULL DEFAULT 0,
  healthmax     INT NOT NULL DEFAULT 0,
  food          INT NOT NULL DEFAULT 0,
  mana          INT NOT NULL DEFAULT 0,
  manamax       INT NOT NULL DEFAULT 0,
  manaspent     BIGINT NOT NULL DEFAULT 0,
  looktype      INT NOT NULL DEFAULT 0,
  lookhead      INT NOT NULL DEFAULT 0,
  lookbody      INT NOT NULL DEFAULT 0,
  looklegs      INT NOT NULL DEFAULT 0,
  lookfeet      INT NOT NULL DEFAULT 0,
  PRIMARY KEY (id),
  UNIQUE KEY uk_players_name (name),
  KEY idx_players_account (account_id),
  CONSTRAINT fk_players_account FOREIGN KEY (account_id) REFERENCES accounts (id)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS player_skills (
  player_id   INT UNSIGNED NOT NULL,
  skill_id    TINYINT UNSIGNED NOT NULL,          -- 0 fist .. 6 fishing
  level       INT NOT NULL,
  tries       BIGINT NOT NULL,
  PRIMARY KEY (player_id, skill_id),
  CONSTRAINT fk_player_skills_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS player_spells (
  player_id   INT UNSIGNED NOT NULL,
  words       VARCHAR(64) NOT NULL,
  PRIMARY KEY (player_id, words),
  CONSTRAINT fk_player_spells_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS player_deaths (
  player_id   INT UNSIGNED NOT NULL,
  position    SMALLINT UNSIGNED NOT NULL,         -- order in the death list
  killer      VARCHAR(64) NOT NULL,
  level       INT NOT NULL,
  time        BIGINT NOT NULL,
  PRIMARY KEY (player_id, position),
  CONSTRAINT fk_player_deaths_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

CREATE TABLE IF NOT EXISTS player_storage (
  player_id   INT UNSIGNED NOT NULL,
  `key`       INT UNSIGNED NOT NULL,
  value       BIGINT NOT NULL,
  PRIMARY KEY (player_id, `key`),
  CONSTRAINT fk_player_storage_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- Inventory and depot items as a tree. Top-level rows have parent_sid = 0 and
-- location 1 (inventory, position = slot 1-10) or 2 (depot, position = depot id).
-- Items inside a container have parent_sid = sid of that container and are
-- loaded in sid order. Optional attributes are NULL when unset.
CREATE TABLE IF NOT EXISTS player_items (
  player_id           INT UNSIGNED NOT NULL,
  sid                 INT UNSIGNED NOT NULL,
  parent_sid          INT UNSIGNED NOT NULL DEFAULT 0,
  location            TINYINT NOT NULL DEFAULT 0,   -- 0 inside a container, 1 inventory, 2 depot
  position            INT NOT NULL DEFAULT 0,
  item_id             SMALLINT UNSIGNED NOT NULL,
  count               INT NULL,
  action_id           INT NULL,
  unique_id           INT NULL,
  charges             INT NULL,
  decay_time          INT NULL,
  text                TEXT NULL,
  special_description TEXT NULL,
  dest_x              INT NULL,                      -- teleport destination
  dest_y              INT NULL,
  dest_z              INT NULL,
  PRIMARY KEY (player_id, sid),
  CONSTRAINT fk_player_items_player FOREIGN KEY (player_id) REFERENCES players (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=latin1;
