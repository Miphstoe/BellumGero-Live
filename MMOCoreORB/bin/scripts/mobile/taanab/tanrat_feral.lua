-- Bellum Gero Tanrat, manual spawn only
tanrat_feral = Creature:new {
	objectName = "",
	customName = "a Feral Tanrat",
	socialGroup = "tanrat",
	faction = "",
	mobType = MOB_CARNIVORE,
	level = 150,
	chanceHit = 8.0,
	damageMin = 900,
	damageMax = 1500,
	baseXp = 15250,
	baseHAM = 105000,
	baseHAMmax = 125000,
	armor = 2,
	resists = {160,160,150,150,120,150,150,150,-1},
	meatType = "meat_carnivore",
	meatAmount = 850,
	hideType = "hide_leathery",
	hideAmount = 850,
	boneType = "bone_mammal",
	boneAmount = 850,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = NONE,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,
	templates = {"object/mobile/sr/taanab/tanrat_feral.iff"},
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

CreatureTemplates:addCreatureTemplate(tanrat_feral, "tanrat_feral")
