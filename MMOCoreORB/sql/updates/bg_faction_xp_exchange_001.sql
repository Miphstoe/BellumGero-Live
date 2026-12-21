-- Bellum Gero Faction Experience Exchange - schema 001
--
-- NON-DESTRUCTIVE and re-runnable: only CREATE TABLE IF NOT EXISTS. Never touches accounts, characters or any existing table.
-- Run it MANUALLY, against the schema the zone server uses (default `swgemu`), on the TEST CENTER database first, AFTER a backup.
-- It is NOT run automatically (ServerDatabase::alterDatabase is deliberately not used).
--
--   mysqldump -u <user> -p --single-transaction <schema> > swgemu_before_fxe_$(date +%F).sql
--   mysql -u <user> -p <schema> < bg_faction_xp_exchange_001.sql
--
-- Requires MariaDB >= 10.2. If these tables are missing the exchange logs one error at startup and stays disabled.

-- One row per account. The two counters belong to the period named in the same row; a counter from an older period is
-- worth zero (rolled forward lazily by the first conversion of a new period), so no scheduled reset job is needed.
CREATE TABLE IF NOT EXISTS `faction_xp_exchange_usage` (
  `account_id` INT UNSIGNED NOT NULL,
  `daily_period` BIGINT NOT NULL DEFAULT -1 COMMENT 'local calendar day number (days since 1970-01-01) of the current daily period',
  `daily_used` INT UNSIGNED NOT NULL DEFAULT 0,
  `weekly_period` BIGINT NOT NULL DEFAULT -1 COMMENT 'local day number of the first day of the current weekly period',
  `weekly_used` INT UNSIGNED NOT NULL DEFAULT 0,
  `write_token` BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'random token of the last writer, read back instead of trusting affected-row counts',
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`account_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- One row per exchange. RESERVED = allowance held, player object not yet confirmed changed. COMPLETED / ROLLED_BACK are terminal.
-- MANUAL_REVIEW = recovery could not inspect the character; an administrator decides (see guides/FactionXPExchange.md).
CREATE TABLE IF NOT EXISTS `faction_xp_exchange_transactions` (
  `tx_id` CHAR(32) NOT NULL COMMENT 'server generated unique transaction identifier',
  `account_id` INT UNSIGNED NOT NULL,
  `character_oid` BIGINT UNSIGNED NOT NULL,
  `character_name` VARCHAR(64) NOT NULL DEFAULT '',
  `faction` VARCHAR(16) NOT NULL,
  `npc_oid` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `npc_type` ENUM('PUBLIC','CITY') NOT NULL DEFAULT 'PUBLIC',
  `planet` VARCHAR(32) NOT NULL DEFAULT '',
  `city_oid` BIGINT UNSIGNED NULL,
  `total_xp` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `total_fp` INT UNSIGNED NOT NULL DEFAULT 0,
  `fp_before` INT NOT NULL DEFAULT 0,
  `fp_after` INT NOT NULL DEFAULT 0,
  `daily_period` BIGINT NOT NULL,
  `weekly_period` BIGINT NOT NULL,
  `allowance_held` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '1 while total_fp is counted in faction_xp_exchange_usage for the two periods above',
  `state` ENUM('RESERVED','COMPLETED','ROLLED_BACK','MANUAL_REVIEW') NOT NULL DEFAULT 'RESERVED',
  `note` VARCHAR(255) NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  `completed_at` TIMESTAMP NULL DEFAULT NULL,
  PRIMARY KEY (`tx_id`),
  KEY `idx_account_created` (`account_id`, `created_at`),
  KEY `idx_state` (`state`, `created_at`),
  KEY `idx_character` (`character_oid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- One row per XP pool consumed by a transaction.
CREATE TABLE IF NOT EXISTS `faction_xp_exchange_transaction_items` (
  `item_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `tx_id` CHAR(32) NOT NULL,
  `xp_type` VARCHAR(64) NOT NULL,
  `rate` INT UNSIGNED NOT NULL COMMENT 'XP per faction point used for this line',
  `balance_before` INT UNSIGNED NOT NULL,
  `xp_consumed` INT UNSIGNED NOT NULL,
  `balance_after` INT UNSIGNED NOT NULL,
  `faction_points` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`item_id`),
  UNIQUE KEY `uq_tx_type` (`tx_id`, `xp_type`),
  KEY `idx_type` (`xp_type`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Verify:
--   SHOW TABLES LIKE 'faction_xp_exchange_%';        -- expect 3 rows
--   SHOW CREATE TABLE faction_xp_exchange_usage\G
--   SELECT COUNT(*) FROM faction_xp_exchange_transactions;   -- 0 on a fresh install
