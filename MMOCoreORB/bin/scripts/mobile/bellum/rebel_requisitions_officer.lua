-- Faction Experience Exchange: Rebel Requisitions Officer.
-- Non-attackable, stationary service NPC (no AIENABLED, INVULNERABLE + CONVERSABLE like the faction recruiters).
-- The service itself is C++ (FactionXPExchangeManager); the conversation only picks which list to open.
rebel_requisitions_officer = Creature:new {
	customName = "Rebel Requisitions Officer",
	socialGroup = "rebel",
	faction = "rebel",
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

	templates = { "rebel_officer" },
	lootGroups = {},

	primaryWeapon = "unarmed",
	secondaryWeapon = "none",

	conversationTemplate = "rebel_requisitions_officer_conv",

	primaryAttacks = {},
	secondaryAttacks = {}
}

CreatureTemplates:addCreatureTemplate(rebel_requisitions_officer, "rebel_requisitions_officer")
