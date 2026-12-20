-- Bellum Gero Faction Experience Exchange - ROLLBACK of schema 001
--
-- *** DESTRUCTIVE ***  This permanently deletes every conversion record AND the account-wide daily/weekly counters.
-- After running it, players on the same day/week can convert again up to the full limits (the allowance is forgotten).
-- Experience and faction points already exchanged are NOT restored; those live in the character objects, not here.
--
-- Before running:
--   1. Disable the feature (Core3.FactionXPExchange.Enabled = false) and restart, so nothing writes while you drop the tables.
--   2. Take a backup of the three tables so the history is not lost:
--        mysqldump -u <user> -p <schema> faction_xp_exchange_usage faction_xp_exchange_transactions faction_xp_exchange_transaction_items > fxe_history_$(date +%F).sql
--   3. Make sure no row is stuck: SELECT state, COUNT(*) FROM faction_xp_exchange_transactions GROUP BY state;
--      (RESERVED / MANUAL_REVIEW rows mean a conversion was interrupted: resolve those first, see guides/FactionXPExchange.md.)
--
-- Disabling the feature is NOT a reason to run this file: a disabled feature keeps its history.

DROP TABLE IF EXISTS `faction_xp_exchange_transaction_items`;
DROP TABLE IF EXISTS `faction_xp_exchange_transactions`;
DROP TABLE IF EXISTS `faction_xp_exchange_usage`;
