-- Bellum Gero Tanrat, manual spawn only
tanrat_legendary = Creature:new {
	objectName = "",
	customName = "a Legendary Tanrat",
	socialGroup = "tanrat",
	faction = "",
	mobType = MOB_CARNIVORE,
	level = 350,
	chanceHit = 30.0,
	damageMin = 2951,
	damageMax = 5525,
	baseXp = 42824,
	baseHAM = 1000000,
	baseHAMmax = 1200000,
	armor = 3,
	resists = {195,195,195,195,195,195,195,195,140},
	meatType = "meat_carnivore",
	meatAmount = 1200,
	hideType = "hide_leathery",
	hideAmount = 1200,
	boneType = "bone_mammal",
	boneAmount = 1200,
	milk = 0,
	tamingChance = 0,
	ferocity = 30,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = NONE,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,
	templates = {"object/mobile/sr/taanab/tanrat_legendary.iff"},
	scale = 1.0,
	lootGroups = {
	{
        groups = {
			{group = "krayt_tissue_epic", chance = 1000000},          -- 10.00% of group, 5.00% total
			{group = "krayt_tissue_rare", chance = 3000000},         -- 30.00% of group, 35.00% total
			--{group = "krayt_dragon_common", chance = 3000000},       -- 30.00% of group, 30.00% total
			{group = "krayt_pearls", chance = 3000000},              -- 20.00% of group, 20.00% total
			{group = "armor_attachments", chance = 1500000},         -- 10.00% of group, 10.00% total
			{group = "clothing_attachments", chance = 1500000},      -- 10.00% of group, 10.00% total
		},
		lootChance = 10000000, -- 100.00% total chance
	},
	{
        groups = {
			{group = "krayt_tissue_epic", chance = 1000000},          -- 10.00% of group, 3.50% total
			{group = "krayt_tissue_rare", chance = 3000000},         -- 30.00% of group, 17.50% total
			--{group = "krayt_dragon_common", chance = 3500000},       -- 35.00% of group, 24.50% total
			{group = "krayt_pearls", chance = 3000000},              -- 30.00% of group, 14.00% total
			{group = "armor_attachments", chance = 1500000},         -- 15.00% of group, 7.00% total
			{group = "clothing_attachments", chance = 1500000},      -- 15.00% of group, 7.00% total
		},
		lootChance = 7000000, -- 70.00% total chance
	},
	{
        groups = {
			{group = "krayt_tissue_epic", chance = 1000000},          -- 5.00% of group, 2.50% total
			{group = "krayt_tissue_rare", chance = 3000000},         -- 30.00% of group, 17.50% total
			--{group = "krayt_dragon_common", chance = 3500000},       -- 35.00% of group, 24.50% total
			{group = "krayt_pearls", chance = 3000000},              -- 30.00% of group, 14.00% total
			{group = "armor_attachments", chance = 1500000},         -- 15.00% of group, 7.00% total
			{group = "clothing_attachments", chance = 1500000},      -- 15.00% of group, 7.00% total
		},
		lootChance = 5000000, -- 50.00% total chance
	},
	{
        groups = {
			{group = "krayt_tissue_epic", chance = 1000000},          -- 10.00% of group, 1.25% total
			{group = "krayt_tissue_rare", chance = 3000000},         -- 30.00% of group, 17.50% total
			--{group = "krayt_dragon_common", chance = 3500000},       -- 35.00% of group, 24.50% total
			{group = "krayt_pearls", chance = 3000000},              -- 30.00% of group, 14.00% total
			{group = "armor_attachments", chance = 1500000},         -- 15.00% of group, 7.00% total
			{group = "clothing_attachments", chance = 1500000},      -- 15.00% of group, 7.00% total
		},
		lootChance = 2500000, -- 25.00% total chance
	},
	{
        groups = {
			{group = "krayt_pearls", chance = 10000000},             -- 100.00% of group, 15.00% total
		},
		lootChance = 1500000, -- 15.00% total chance
	},
	{
        groups = {
			{group = "krayt_dragon_common", chance = 10000000},             -- 100.00% of group, 10.00% total
		},
		lootChance = 5000000, -- 50.00% total chance
	},
	{
        groups = {
		    {group = "endgame_weapon_schematics", chance = 10000000}
	    },
	    lootChance = 1500000, -- 15.00% total chance
	},
		{
			groups = {
				{group = "bg_token_group", chance = 10000000}
			},
			lootChance = 350000
		}
},
	primaryWeapon = "unarmed",
	secondaryWeapon = "none",
	conversationTemplate = "",
	primaryAttacks = {{"creatureareacombo","stateAccuracyBonus=100"}, {"creatureareaknockdown","stateAccuracyBonus=100"}},
	secondaryAttacks = { }
}

CreatureTemplates:addCreatureTemplate(tanrat_legendary, "tanrat_legendary")
