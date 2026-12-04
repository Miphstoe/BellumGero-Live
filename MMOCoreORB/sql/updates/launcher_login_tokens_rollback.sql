-- Rollback for schema version 1006 (launcher token login). See doc/launcher-token-login.md.
--
-- PREFERRED IMMEDIATE ROLLBACK: no SQL. Set Core3.Login.EnableLauncherTokenLogin = false (or
-- remove it) in conf/config-local.lua, restart Core3 and verify password login. Leave this additive
-- table in place; with the feature disabled Core3 never queries it.
--
-- FULL DATABASE ROLLBACK (this file): only when the database must match a Core3 binary without the
-- feature. Stop Core3, put the previous binary back, run this file, then start Core3.
--
-- How db_metadata.schema_version behaves:
--   * Core3 runs a migration only when schema_version is below its number and never rejects a
--     version that is too new, so the previous binary also starts normally on a 1006 database.
--   * Dropping the table does NOT lower the version. A feature binary on a 1006 database without the
--     table will not recreate it; with the feature enabled every token login then fails closed
--     (database error, generic "Automatic Login Failed"). Password login is unaffected.
--   * With the version reset to 1005, the next start of a feature binary recreates the table.
--   * A different migration numbered 1006 (for example a future upstream one) would be skipped on a
--     database left at 1006, which is why this file resets the version together with the drop.
--
-- Restoring the pre-deployment backup is the alternative full rollback, but it also discards every
-- change made since the backup (characters, accounts, items).

DROP TABLE IF EXISTS `launcher_login_tokens`;

UPDATE `db_metadata` SET `schema_version` = 1005 WHERE `schema_version` = 1006;

-- Verify:
--   SELECT schema_version FROM db_metadata;      -- expect 1005
--   SHOW TABLES LIKE 'launcher_login_tokens';    -- expect no rows
