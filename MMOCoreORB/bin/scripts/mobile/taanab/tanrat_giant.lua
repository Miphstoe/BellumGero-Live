-- Bellum Gero Tanrat, manual spawn only
tanrat_giant = Creature:new {
	objectName = "",
	customName = "a Giant Tanrat",
	socialGroup = "tanrat",
	faction = "",
	mobType = MOB_CARNIVORE,
	level = 330,
	chanceHit = 27.0,
	damageMin = 2270,
	damageMax = 4250,
	baseXp = 32549,
	baseHAM = 510000,
	baseHAMmax = 601000,
	armor = 3,
	resists = {185,185,185,185,165,185,185,185,125},
	meatType = "meat_carnivore",
	meatAmount = 1000,
	hideType = "hide_leathery",
	hideAmount = 1000,
	boneType = "bone_mammal",
	boneAmount = 1000,
	milk = 0,
	tamingChance = 0,
	ferocity = 30,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = NONE,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,
	templates = {"object/mobile/sr/taanab/tanrat_giant.iff"},
	scale = 1.5,
	lootGroups = {

    {
        groups = {
            {group = "krayt_tissue_epic", chance = 500000},          -- 5.00% of group, 5.00% total
            {group = "krayt_tissue_rare", chance = 2679487},         -- 26.79% of group
            --{group = "krayt_dragon_common", chance = 2000000},
            {group = "krayt_pearls", chance = 2923077},              -- 29.23% of group
            {group = "armor_attachments", chance = 1948718},         -- 19.49% of group
            {group = "clothing_attachments", chance = 1948718},      -- 19.49% of group
        },

        lootChance = 10000000, -- 100.00% chance this loot roll occurs
    },

    {
        groups = {
            {group = "krayt_tissue_epic", chance = 500000},          -- 5.00% of group, 2.50% total
            {group = "krayt_tissue_rare", chance = 3653846},         -- 36.54% of group
            --{group = "krayt_dragon_common", chance = 3500000},
            {group = "krayt_pearls", chance = 2923077},              -- 29.23% of group
            {group = "armor_attachments", chance = 1461539},         -- 14.62% of group
            {group = "clothing_attachments", chance = 1461538},      -- 14.62% of group
        },

        lootChance = 5000000, -- 50.00% chance this loot roll occurs
    },

    {
        groups = {
            {group = "krayt_tissue_epic", chance = 500000},          -- 5.00% of group, 1.50% total
            {group = "krayt_tissue_rare", chance = 3653846},         -- 36.54% of group
            --{group = "krayt_dragon_common", chance = 3500000},
            {group = "krayt_pearls", chance = 2923077},              -- 29.23% of group
            {group = "armor_attachments", chance = 1461539},         -- 14.62% of group
            {group = "clothing_attachments", chance = 1461538},      -- 14.62% of group
        },

        lootChance = 3000000, -- 30.00% chance this loot roll occurs
    },

    {
        groups = {
            {group = "krayt_tissue_epic", chance = 500000},          -- 5.00% of group, 0.50% total
            {group = "krayt_tissue_rare", chance = 3653846},         -- 36.54% of group
            --{group = "krayt_dragon_common", chance = 3500000},
            {group = "krayt_pearls", chance = 2923077},              -- 29.23% of group
            {group = "armor_attachments", chance = 1461539},         -- 14.62% of group
            {group = "clothing_attachments", chance = 1461538},      -- 14.62% of group
        },

        lootChance = 1000000, -- 10.00% chance this loot roll occurs
    },
	{
        groups = {
			{group = "krayt_pearls", chance = 10000000},             -- 100.00% of group, 10.00% total
		},
		lootChance = 1000000, -- 10.00% total chance
	},
	{
        groups = {
			{group = "krayt_dragon_common", chance = 10000000},             -- 100.00% of group, 5.00% total
		},
		lootChance = 5000000, -- 50.00% total chance
	},
	{
        groups = {
		    {group = "endgame_weapon_schematics", chance = 10000000}
	    },
	    lootChance = 500000, -- 5.00% total chance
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
	primaryAttacks = { {"creatureareacombo","stateAccuracyBonus=100"}, {"creatureareaknockdown","stateAccuracyBonus=100"} },
	secondaryAttacks = { }
}

CreatureTemplates:addCreatureTemplate(tanrat_giant, "tanrat_giant")
