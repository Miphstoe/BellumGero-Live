-- Bellum Gero Holiday Login Reward Framework - schema 001 (Phase 2)
--
-- NON-DESTRUCTIVE and re-runnable: only CREATE TABLE IF NOT EXISTS. It never touches accounts, characters or any
-- existing table. Run it manually against the schema the zone server uses (default `swgemu`), AFTER taking a backup.
-- It is NOT run automatically by the server (ServerDatabase::alterDatabase is deliberately not used).
--
--   mysql -u <user> -p <schema> < bg_holiday_rewards_001.sql
--
-- Requires MariaDB >= 10.2 (InnoDB, utf8mb4, DEFAULT CURRENT_TIMESTAMP on several TIMESTAMP columns).
-- If these tables are missing, the framework logs one error at startup and stays disabled: logins are unaffected.

-- One row per (event, account, claim slot). The UNIQUE key is what makes recipient assignment and the
-- one-claim-per-account limit atomic: concurrent logins can insert at most one row; the loser reads the winner.
-- Christmas 2026 only ever uses claim_slot = 1. A future multi-claim event would use slots 1..N under the same key.
CREATE TABLE IF NOT EXISTS `holiday_reward_claims` (
  `claim_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `event_id` VARCHAR(64) NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `claim_slot` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `character_oid` BIGINT UNSIGNED NOT NULL COMMENT 'designated recipient; never changes except by audited admin recovery',
  `state` ENUM('ELIGIBLE','RESERVED','DELIVERY_PENDING','CLAIMED','RECOVERY_REQUIRED') NOT NULL DEFAULT 'ELIGIBLE',
  `selected_reward_id` VARCHAR(64) NULL,
  `config_version` VARCHAR(32) NOT NULL DEFAULT '' COMMENT 'hash of the reward configuration at assignment/reservation',
  `package_snapshot` TEXT NULL COMMENT 'immutable snapshot of the reserved package',
  `write_token` BIGINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'random token of the last writer; used instead of affected-row counts',
  `first_login_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `reserved_at` TIMESTAMP NULL DEFAULT NULL,
  `completed_at` TIMESTAMP NULL DEFAULT NULL,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  `recovery_note` VARCHAR(255) NULL,
  `admin_note` VARCHAR(255) NULL,
  PRIMARY KEY (`claim_id`),
  UNIQUE KEY `uq_event_account_slot` (`event_id`, `account_id`, `claim_slot`),
  KEY `idx_event_state` (`event_id`, `state`),
  KEY `idx_character` (`character_oid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- One row per reward inside a package (Christmas 2026: slot 1 = guaranteed tree, slot 2 = selected bonus).
CREATE TABLE IF NOT EXISTS `holiday_reward_deliveries` (
  `delivery_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `claim_id` BIGINT UNSIGNED NOT NULL,
  `slot_id` TINYINT UNSIGNED NOT NULL,
  `slot_kind` ENUM('GUARANTEED','SELECTED') NOT NULL,
  `reward_id` VARCHAR(64) NOT NULL,
  `persistent_delivery_id` VARCHAR(128) NOT NULL COMMENT '<event>:<account>:<slot>, a stable idempotency key',
  `recipient_oid` BIGINT UNSIGNED NOT NULL,
  `created_object_id` BIGINT UNSIGNED NULL,
  `state` ENUM('PLANNED','CREATING','CREATED','CONFIRMED','RECOVERY_REQUIRED') NOT NULL DEFAULT 'PLANNED',
  `write_token` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `confirmed_at` TIMESTAMP NULL DEFAULT NULL,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  `recovery_note` VARCHAR(255) NULL,
  PRIMARY KEY (`delivery_id`),
  UNIQUE KEY `uq_claim_slot` (`claim_id`, `slot_id`),
  UNIQUE KEY `uq_persistent_delivery` (`persistent_delivery_id`),
  KEY `idx_object` (`created_object_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Append-only audit trail of every transition (best effort; the two tables above are authoritative).
CREATE TABLE IF NOT EXISTS `holiday_reward_audit` (
  `audit_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `claim_id` BIGINT UNSIGNED NULL,
  `event_id` VARCHAR(64) NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `character_oid` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `action` VARCHAR(32) NOT NULL,
  `from_state` VARCHAR(24) NULL,
  `to_state` VARCHAR(24) NULL,
  `detail` VARCHAR(255) NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`audit_id`),
  KEY `idx_claim` (`claim_id`),
  KEY `idx_event_account` (`event_id`, `account_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Verify:
--   SHOW TABLES LIKE 'holiday_reward_%';
--   SHOW CREATE TABLE holiday_reward_claims\G
