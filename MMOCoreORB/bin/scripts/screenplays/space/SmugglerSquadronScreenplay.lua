--[[

	Smuggler Squadron Quests

]]
-- Tier 1 Main Quests
patrol_tatooine_privateer_1 = SpacePatrolScreenplay:new {
	className = "patrol_tatooine_privateer_1",

	questName = "tatooine_privateer_1",
	questType = "patrol",

	questZone = "space_tatooine",

	creditReward = 100,

	sideQuest = true,
	sideQuestType = "destroy_surpriseattack",
	sideQuestStart = 2,
	sideQuestDelay = 20,

	patrolPoints = {
		{zoneName = "space_tatooine", x = 3311, z = -194, y = -2736, patrolNumber = 1, radius = 150},
		{zoneName = "space_tatooine", x = 1558, z = 4845, y = -5452, patrolNumber = 2, radius = 150},
		{zoneName = "space_tatooine", x = -3194, z = 1005, y = -3259, patrolNumber = 3, radius = 150},
	},
}

registerScreenPlay("patrol_tatooine_privateer_1", true)

destroy_surpriseattack_tatooine_privateer_1 = SpaceSurpriseAttackScreenplay:new {
	className = "destroy_surpriseattack_tatooine_privateer_1",

	questName = "tatooine_privateer_1",
	questType = "destroy_surpriseattack",

	questZone = "space_tatooine",

	sideQuest = false,
	sideQuestType = "",

	parentQuest = "patrol_tatooine_privateer_1",
	parentQuestType = "patrol",

	surpriseAttackShips = {
		zone = "space_tatooine",
		spawns = {{count = 1, shipName = "blacksun_fighter_s02_tier1"}, {count = 3, shipName = "blacksun_fighter_s01_tier1"}},
		total = 4,
	},
}

registerScreenPlay("destroy_surpriseattack_tatooine_privateer_1", true)

destroy_tatooine_privateer_2 = SpaceDestroyScreenplay:new {
	className = "destroy_tatooine_privateer_2",

	questName = "tatooine_privateer_2",
	questType = "destroy",

	questZone = "space_tatooine",

	creditReward = 200,

	sideQuest = false,
	sideQuestType = "",

	killsRequired = 4,

	shipLocations = {
		{name = "smuggler_destroy_point_1", x = 1428, z = 7355, y = -5554},
		{name = "smuggler_destroy_point_2", x = -2875, z = -2740, y = -2927},
		{name = "smuggler_destroy_point_3", x = 1098, z = 767, y = -2978},
		{name = "smuggler_destroy_point_4", x = -2010, z = 1612, y = -2227},
		{name = "smuggler_destroy_point_5", x = 3535, z = -793, y = 4323},
	},

	shipTypes = {
		"blacksun_fighter_s01_tier1",		"blacksun_fighter_s02_tier1",		"blacksun_fighter_s03_tier1",
		"blacksun_fighter_s01_tier2",		"blacksun_fighter_s02_tier2",		"blacksun_bomber_s01_tier2",
		"blacksun_aggressor_tier2",		"blacksun_ace_s04_tier2",		"blacksun_marauder_tier2",
	},
}

registerScreenPlay("destroy_tatooine_privateer_2", true)

patrol_tatooine_privateer_3 = SpacePatrolScreenplay:new {
	className = "patrol_tatooine_privateer_3",

	questName = "tatooine_privateer_3",
	questType = "patrol",

	questZone = "space_tatooine",

	creditReward = 500,

	sideQuest = true,
	sideQuestType = "escort",
	sideQuestStart = 2,
	sideQuestDelay = 20,

	patrolPoints = {
		{zoneName = "space_tatooine", x = -2884, z = -2708, y = -2921, patrolNumber = 1, radius = 150},
		{zoneName = "space_tatooine", x = -2225, z = -1993, y = -2542, patrolNumber = 2, radius = 150},
		{zoneName = "space_tatooine", x = -1568, z = -1259, y = -2130, patrolNumber = 3, radius = 150},
		{zoneName = "space_tatooine", x = -1208, z = -632, y = -1682, patrolNumber = 4, radius = 150},
	},
}

registerScreenPlay("patrol_tatooine_privateer_3", true)

escort_tatooine_privateer_3 = SpaceEscortScreenplay:new {
	className = "escort_tatooine_privateer_3",

	questName = "tatooine_privateer_3",
	questType = "escort",

	questZone = "space_tatooine",

	creditReward = 500,

	sideQuest = false,
	sideQuestType = "",

	parentQuest = "patrol_tatooine_privateer_3",
	parentQuestType = "patrol",

	escortShip = "freighterheavy_tier1",

	escortPoints = {
		{name = "smuggler_squad_escort_escort_1", zoneName = "space_tatooine", x = -2148, z = 821, y = 769, escortNumber = 1, radius = 250},
		{name = "smuggler_squad_escort_escort_2", zoneName = "space_tatooine", x = -2164, z = 806, y = 651, escortNumber = 2, radius = 250},
		{name = "smuggler_squad_escort_escort_3", zoneName = "space_tatooine", x = -2111, z = 787, y = 521, escortNumber = 3, radius = 250},
		{name = "smuggler_squad_escort_escort_4", zoneName = "space_tatooine", x = -1984, z = 749, y = 329, escortNumber = 4, radius = 250},
	},

	attackDelay = 90,

	attackShips = {"blacksun_fighter_s01_tier1", "blacksun_fighter_s02_tier1", "blacksun_fighter_s03_tier1"},
}

registerScreenPlay("escort_tatooine_privateer_3", true)

assassinate_tatooine_privateer_tier1_4a = SpaceAssassinateScreenplay:new {
	className = "assassinate_tatooine_privateer_tier1_4a",

	questType = "assassinate",
	questName = "tatooine_privateer_tier1_4a",

	questZone = "space_tatooine",

	creditReward = 1000,

	sideQuest = false,
	sideQuestType = "",

	arrivalDelay = 6,
	failTimer = 20,

	assassinateSpawns = {
		target = "blacksun_ace_s04_tier2",
		escorts = {"blacksun_fighter_s01_tier1", "blacksun_fighter_s02_tier1", "blacksun_fighter_s03_tier1"},
	},

	targetPatrols = {
		{name = "rebel_convoy_01_00", x = 3308, z = -192, y = -2776},
		{name = "rebel_convoy_01_01", x = 3267, z = -199, y = -3256},
		{name = "rebel_convoy_01_02", x = 3349, z = -229, y = -3609},
		{name = "rebel_convoy_01_03", x = 3574, z = -244, y = -3818},
	},
}

registerScreenPlay("assassinate_tatooine_privateer_tier1_4a", true)

-- Tier 1 Duty Missions

destroy_duty_tatooine_privateer_6 = SpaceDutyDestroyScreenplay:new {
	className = "destroy_duty_tatooine_privateer_6",

	questName = "tatooine_privateer_6",
	questType = "destroy_duty",

	questZone = "space_tatooine",

	creditReward = 100,

	sideQuest = false,
	sideQuestType = "",

	killsRequired = 4,

	shipLocations = {
		{name = "smuggler_destroy_point_1", x = 1428, z = 7355, y = -5554},
		{name = "smuggler_destroy_point_2", x = -2875, z = -2740, y = -2927},
		{name = "smuggler_destroy_point_3", x = 1098, z = 767, y = -2978},
		{name = "smuggler_destroy_point_4", x = -2010, z = 1612, y = -2227},
		{name = "smuggler_destroy_point_5", x = 3535, z = -793, y = 4323},
	},

	shipTypes = {
		"blacksun_fighter_s01_tier1",		"blacksun_fighter_s02_tier1",		"blacksun_fighter_s03_tier1",
		"blacksun_fighter_s01_tier2",		"blacksun_fighter_s02_tier2",		"blacksun_bomber_s01_tier2",
		"blacksun_aggressor_tier2",		"blacksun_ace_s04_tier2",		"blacksun_marauder_tier2",
	},
}

registerScreenPlay("destroy_duty_tatooine_privateer_6", true)

escort_duty_tatooine_privateer_7 = SpaceDutyEscortScreenplay:new {
	className = "escort_duty_tatooine_privateer_7",

	questName = "tatooine_privateer_7",
	questType = "escort_duty",

	questZone = "space_tatooine",

	creditReward = 1000,

	sideQuest = false,
	sideQuestType = "",

	escortShips = {"freighterheavy_tier1", "freighterlight_tier1", "freightermedium_tier1"},

	escortPoints = {
		{name = "smuggler_squad_escort_duty_escort_1", zoneName = "space_tatooine", x = -2148, z = 821, y = 769, escortNumber = 1, radius = 250},
		{name = "smuggler_squad_escort_duty_escort_2", zoneName = "space_tatooine", x = -2164, z = 806, y = 651, escortNumber = 2, radius = 250},
		{name = "smuggler_squad_escort_duty_escort_3", zoneName = "space_tatooine", x = -2111, z = 787, y = 521, escortNumber = 3, radius = 250},
		{name = "smuggler_squad_escort_duty_escort_4", zoneName = "space_tatooine", x = -1984, z = 749, y = 329, escortNumber = 4, radius = 250},
	},

	attackDelay = 90,

	totalAttackGroups = 2,

	attackGroups = {
		{"blacksun_fighter_s01_tier1", "blacksun_fighter_s02_tier1"},
		{"blacksun_fighter_s03_tier1", "blacksun_fighter_s01_tier1"},
	},

	creditKillBonus = 100,
}

registerScreenPlay("escort_duty_tatooine_privateer_7", true)

--[[

	SmugglerSquadronScreenplay

]]

SmugglerSquadronScreenplay = ScreenPlay:new {
	screenplayName = "SmugglerSquadronScreenplay",
}

registerScreenPlay("SmugglerSquadronScreenplay", false)

function SmugglerSquadronScreenplay:start()
end

function SmugglerSquadronScreenplay:resetQuests(pPlayer)
	if (pPlayer == nil) then
		return
	end

	patrol_tatooine_privateer_1:failQuest(pPlayer, "false")
	destroy_surpriseattack_tatooine_privateer_1:failQuest(pPlayer, "false")
	destroy_tatooine_privateer_2:failQuest(pPlayer, "false")
	patrol_tatooine_privateer_3:failQuest(pPlayer, "false")
	escort_tatooine_privateer_3:failQuest(pPlayer, "false")
	assassinate_tatooine_privateer_tier1_4a:failQuest(pPlayer, "false")

	SpaceHelpers:failSpaceQuest(pPlayer, "patrol", "tatooine_privateer_1", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "patrol", "tatooine_privateer_1", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "destroy_surpriseattack", "tatooine_privateer_1", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "destroy_surpriseattack", "tatooine_privateer_1", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "destroy", "tatooine_privateer_2", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "destroy", "tatooine_privateer_2", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "patrol", "tatooine_privateer_3", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "patrol", "tatooine_privateer_3", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "escort", "tatooine_privateer_3", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "escort", "tatooine_privateer_3", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "assassinate", "tatooine_privateer_tier1_4a", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "assassinate", "tatooine_privateer_tier1_4a", false)

	local playerID = SceneObject(pPlayer):getObjectID()

	removeQuestStatus(playerID .. "tatooine_privateer_1:reward")
	removeQuestStatus(playerID .. "tatooine_privateer_2:reward")
	removeQuestStatus(playerID .. "tatooine_privateer_3:reward")
	removeQuestStatus(playerID .. "tatooine_privateer_tier1_4a:reward")
end
