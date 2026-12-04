-- Bellum Gero launcher token login: schema version 1006
--
-- Core3 applies this automatically at startup (ServerDatabase::updateDatabaseSchema, version 1006)
-- when db_metadata.schema_version < 1006. Use this file only to apply it by hand, for example to
-- create the table before deploying the new binary. It is additive and safe to run more than once.
--
-- Stores only SHA-256(token) as lowercase hex. All DATETIME values are UTC (UTC_TIMESTAMP()).
-- No foreign key to accounts: accounts is MyISAM and cannot participate in foreign keys.
--
-- Back up the database before applying.

CREATE TABLE IF NOT EXISTS `launcher_login_tokens` (
  `id` bigint(20) unsigned NOT NULL AUTO_INCREMENT,
  `account_id` int(10) unsigned NOT NULL,
  `token_hash` char(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `server_id` varchar(32) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
  `created_at` datetime NOT NULL,
  `expires_at` datetime NOT NULL,
  `consumed_at` datetime DEFAULT NULL,
  `consume_nonce` char(64) CHARACTER SET ascii COLLATE ascii_bin DEFAULT NULL,
  `consumed_ip` varchar(45) DEFAULT NULL,
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_token_hash` (`token_hash`),
  KEY `idx_account_id` (`account_id`),
  KEY `idx_expires_at` (`expires_at`)
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

-- Record the schema version only if it is currently below 1006, so Core3 does not try again.
UPDATE `db_metadata` SET `schema_version` = 1006 WHERE `schema_version` < 1006;
