-- Faction Experience Exchange: Imperial Requisitions Officer.
-- Non-attackable, stationary service NPC (no AIENABLED, INVULNERABLE + CONVERSABLE like the faction recruiters).
-- The service itself is C++ (FactionXPExchangeManager); the conversation only picks which list to open.
imperial_requisitions_officer = Creature:new {
	customName = "Imperial Requisitions Officer",
	socialGroup = "imperial",
	faction = "imperial",
	mobType = MOB_NPC,
	level = 50,
	chanceHit = 0.5,
	damageMin = 0,
	damageMax = 0,
	baseXp = 0,
	baseHAM = 10000,
	baseHAMmax = 10000,
	armor = 0,
	resists = { -1, -1, -1, -1, -1, -1, -1, -1, -1 },
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = NONE,
	creatureBitmask = NONE,
	optionsBitmask = INVULNERABLE + CONVERSABLE,
	diet = HERBIVORE,

	templates = { "imperial_officer" },
	lootGroups = {},

	primaryWeapon = "unarmed",
	secondaryWeapon = "none",

	conversationTemplate = "imperial_requisitions_officer_conv",

	primaryAttacks = {},
	secondaryAttacks = {}
}

CreatureTemplates:addCreatureTemplate(imperial_requisitions_officer, "imperial_requisitions_officer")
