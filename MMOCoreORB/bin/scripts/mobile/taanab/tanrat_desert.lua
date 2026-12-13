-- Bellum Gero Tanrat, manual spawn only
tanrat_desert = Creature:new {
	objectName = "",
	customName = "a Desert Tanrat",
	socialGroup = "tanrat",
	faction = "",
	mobType = MOB_CARNIVORE,
	level = 125,
	chanceHit = 6.5,
	damageMin = 700,
	damageMax = 1150,
	baseXp = 10000,
	baseHAM = 75000,
	baseHAMmax = 90000,
	armor = 1,
	resists = {140,140,125,125,100,125,125,125,-1},
	meatType = "meat_carnivore",
	meatAmount = 750,
	hideType = "hide_leathery",
	hideAmount = 750,
	boneType = "bone_mammal",
	boneAmount = 750,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = NONE,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,
	templates = {"object/mobile/sr/taanab/tanrat_desert.iff"},
	scale = 1.0,
	lootGroups = {
	{
        groups = {
			--{group = "krayt_tissue_epic", chance = 50000},
			--{group = "krayt_tissue_rare", chance = 100000},
			{group = "krayt_tissue_rare", chance = 1000000},         -- 10.00% of group, 8.00% total
			{group = "krayt_dragon_uncommon", chance = 4000000},           -- 40.00% of group, 32.00% total
			{group = "krayt_pearls", chance = 1000000},                  -- 10.00% of group, 8.00% total
			{group = "armor_attachments", chance = 1500000},             -- 15.00% of group, 12.00% total
			{group = "clothing_attachments", chance = 1500000},          -- 15.00% of group, 12.00% total
			{group = "weapon_component_advanced", chance = 1000000},     -- 10.00% of group, 8.00% total
		},
		lootChance = 8000000, -- 80.00% total chance
	},
	{
        groups = {
			--{group = "krayt_tissue_epic", chance = 50000},
			--{group = "krayt_tissue_rare", chance = 100000},
			{group = "krayt_tissue_rare", chance = 2000000},         -- 20.00% of group, 4.00% total
			{group = "krayt_dragon_uncommon", chance = 3000000},           -- 30.00% of group, 6.00% total
			{group = "krayt_pearls", chance = 2000000},                  -- 20.00% of group, 4.00% total
			{group = "armor_attachments", chance = 1000000},             -- 10.00% of group, 2.00% total
			{group = "clothing_attachments", chance = 1000000},          -- 10.00% of group, 2.00% total
			{group = "weapon_component_advanced", chance = 1000000},     -- 10.00% of group, 2.00% total
		},
		lootChance = 2000000, -- 20.00% total chance
	},
	{
		groups = {
			{group = "krayt_dragon_common", chance = 10000000},                 -- 100.00% of group, 5.00% total
		},
		lootChance = 5000000, -- 50.00% total chance
	},
	{
		groups = {
			{group = "bg_token_group", chance = 10000000},
		},
		lootChance = 350000,
	},
},
	primaryWeapon = "unarmed",
	secondaryWeapon = "none",
	conversationTemplate = "",
	primaryAttacks = { {"intimidationattack",""} },
	secondaryAttacks = { }
}

CreatureTemplates:addCreatureTemplate(tanrat_desert, "tanrat_desert")
