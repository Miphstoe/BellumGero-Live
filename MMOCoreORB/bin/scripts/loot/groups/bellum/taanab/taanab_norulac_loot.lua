-- Taanab boss loot. Weights total 10,000,000. The Taanab paintings are their own group (taanab_art).
-- 15% tcg_group, 15% xeno, 70% original Norulac items (7,000,000 split evenly; remainder on first entry).
taanab_norulac_loot = {
	description = "",
	minimumLevel = 0,
	maximumLevel = 0,
	lootItems = {
		{groupTemplate = "tcg_group", weight = 1500000},
		{groupTemplate = "xeno", weight = 1500000},
		{itemTemplate = "taanab_norulac_captains_coat", weight = 2333334},
		{itemTemplate = "taanab_kessics_scourge", weight = 2333333},
		{itemTemplate = "taanab_norulac_war_banner", weight = 2333333},
	}
}

addLootGroupTemplate("taanab_norulac_loot", taanab_norulac_loot)
