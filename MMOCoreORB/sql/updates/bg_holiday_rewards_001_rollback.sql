-- Rollback for bg_holiday_rewards_001.sql.
--
-- Does NOT drop or delete anything: reward history must survive a rollback. It only RENAMEs the three tables to
-- timestamp-free archive names so the framework (which looks for the original names) finds nothing and stays
-- disabled. Historical rows remain intact and can be renamed back.
--
-- Run only with the server stopped or the HolidayRewards.Enabled switch off, so nothing is writing to the tables.
-- If an *_archived table already exists the RENAME fails and nothing is changed (rename them by hand first).
--
--   mysql -u <user> -p <schema> < bg_holiday_rewards_001_rollback.sql

RENAME TABLE
  `holiday_reward_claims`     TO `holiday_reward_claims_archived`,
  `holiday_reward_deliveries` TO `holiday_reward_deliveries_archived`,
  `holiday_reward_audit`      TO `holiday_reward_audit_archived`;

-- To restore:
--   RENAME TABLE `holiday_reward_claims_archived` TO `holiday_reward_claims`,
--                `holiday_reward_deliveries_archived` TO `holiday_reward_deliveries`,
--                `holiday_reward_audit_archived` TO `holiday_reward_audit`;
