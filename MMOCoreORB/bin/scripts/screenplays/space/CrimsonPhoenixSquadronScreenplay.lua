--[[

	CrimsonPhoenix Squadron Quests

]]
-- Tier 1 Main Quests
patrol_tatooine_rebel_1 = SpacePatrolScreenplay:new {
	className = "patrol_tatooine_rebel_1",

	questName = "tatooine_rebel_1",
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

registerScreenPlay("patrol_tatooine_rebel_1", true)

destroy_surpriseattack_tatooine_rebel_1 = SpaceSurpriseAttackScreenplay:new {
	className = "destroy_surpriseattack_tatooine_rebel_1",

	questName = "tatooine_rebel_1",
	questType = "destroy_surpriseattack",

	questZone = "space_tatooine",

	sideQuest = false,
	sideQuestType = "",

	parentQuest = "patrol_tatooine_rebel_1",
	parentQuestType = "patrol",

	surpriseAttackShips = {
		zone = "space_tatooine",
		spawns = {{count = 1, shipName = "imp_tie_interceptor_tier1"}, {count = 3, shipName = "imp_tie_fighter_tier1"}},
		total = 4,
	},
}

registerScreenPlay("destroy_surpriseattack_tatooine_rebel_1", true)

patrol_tatooine_rebel_2 = SpacePatrolScreenplay:new {
	className = "patrol_tatooine_rebel_2",

	questName = "tatooine_rebel_2",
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

registerScreenPlay("patrol_tatooine_rebel_2", true)

escort_tatooine_rebel_2 = SpaceEscortScreenplay:new {
	className = "escort_tatooine_rebel_2",

	questName = "tatooine_rebel_2",
	questType = "escort",

	questZone = "space_tatooine",

	creditReward = 500,

	sideQuest = false,
	sideQuestType = "",

	parentQuest = "patrol_tatooine_rebel_2",
	parentQuestType = "patrol",

	escortShip = "freighterheavy_tier1",

	escortPoints = {
		{name = "crimson_squad_escort_escort_1", zoneName = "space_tatooine", x = -2148, z = 821, y = 769, escortNumber = 1, radius = 250},
		{name = "crimson_squad_escort_escort_2", zoneName = "space_tatooine", x = -2164, z = 806, y = 651, escortNumber = 2, radius = 250},
		{name = "crimson_squad_escort_escort_3", zoneName = "space_tatooine", x = -2111, z = 787, y = 521, escortNumber = 3, radius = 250},
		{name = "crimson_squad_escort_escort_4", zoneName = "space_tatooine", x = -1984, z = 749, y = 329, escortNumber = 4, radius = 250},
	},

	attackDelay = 90,

	attackShips = {"imp_tie_fighter_tier1", "imp_tie_interceptor_tier1", "imp_tie_bomber_tier1"},
}

registerScreenPlay("escort_tatooine_rebel_2", true)

destroy_tatooine_rebel_3 = SpaceDestroyScreenplay:new {
	className = "destroy_tatooine_rebel_3",

	questName = "tatooine_rebel_3",
	questType = "destroy",

	questZone = "space_tatooine",

	creditReward = 200,

	sideQuest = false,
	sideQuestType = "",

	killsRequired = 4,

	shipLocations = {
		{name = "crimson_destroy_point_1", x = 1428, z = 7355, y = -5554},
		{name = "crimson_destroy_point_2", x = -2875, z = -2740, y = -2927},
		{name = "crimson_destroy_point_3", x = 1098, z = 767, y = -2978},
		{name = "crimson_destroy_point_4", x = -2010, z = 1612, y = -2227},
		{name = "crimson_destroy_point_5", x = 3535, z = -793, y = 4323},
	},

	shipTypes = {
		"imp_tie_fighter_tier1",		"imp_tie_interceptor_tier1",		"imp_tie_bomber_tier1",
		"imp_tie_fighter_tier2",		"imp_tie_interceptor_tier2",		"imp_tie_bomber_tier2",
		"imp_tie_advanced_tier2",		"imp_tie_aggressor_tier2",		"imp_tie_oppressor_tier2",
	},
}

registerScreenPlay("destroy_tatooine_rebel_3", true)

assassinate_tatooine_rebel_4 = SpaceAssassinateScreenplay:new {
	className = "assassinate_tatooine_rebel_4",

	questType = "assassinate",
	questName = "tatooine_rebel_4",

	questZone = "space_tatooine",

	creditReward = 1000,

	sideQuest = false,
	sideQuestType = "",

	arrivalDelay = 6,
	failTimer = 20,

	assassinateSpawns = {
		target = "imp_tie_fighter_veteran_tier2",
		escorts = {"imp_tie_fighter_tier1", "imp_tie_interceptor_tier1", "imp_tie_fighter_tier1"},
	},

	targetPatrols = {
		{name = "rebel_convoy_01_00", x = 3308, z = -192, y = -2776},
		{name = "rebel_convoy_01_01", x = 3267, z = -199, y = -3256},
		{name = "rebel_convoy_01_02", x = 3349, z = -229, y = -3609},
		{name = "rebel_convoy_01_03", x = 3574, z = -244, y = -3818},
	},
}

registerScreenPlay("assassinate_tatooine_rebel_4", true)

-- Tier 1 Duty Missions

destroy_duty_tatooine_rebel_6 = SpaceDutyDestroyScreenplay:new {
	className = "destroy_duty_tatooine_rebel_6",

	questName = "tatooine_rebel_6",
	questType = "destroy_duty",

	questZone = "space_tatooine",

	creditReward = 100,

	sideQuest = false,
	sideQuestType = "",

	killsRequired = 4,

	shipLocations = {
		{name = "crimson_destroy_point_1", x = 1428, z = 7355, y = -5554},
		{name = "crimson_destroy_point_2", x = -2875, z = -2740, y = -2927},
		{name = "crimson_destroy_point_3", x = 1098, z = 767, y = -2978},
		{name = "crimson_destroy_point_4", x = -2010, z = 1612, y = -2227},
		{name = "crimson_destroy_point_5", x = 3535, z = -793, y = 4323},
	},

	shipTypes = {
		"imp_tie_fighter_tier1",		"imp_tie_interceptor_tier1",		"imp_tie_bomber_tier1",
		"imp_tie_fighter_tier2",		"imp_tie_interceptor_tier2",		"imp_tie_bomber_tier2",
		"imp_tie_advanced_tier2",		"imp_tie_aggressor_tier2",		"imp_tie_oppressor_tier2",
	},
}

registerScreenPlay("destroy_duty_tatooine_rebel_6", true)

escort_duty_tatooine_rebel_7 = SpaceDutyEscortScreenplay:new {
	className = "escort_duty_tatooine_rebel_7",

	questName = "tatooine_rebel_7",
	questType = "escort_duty",

	questZone = "space_tatooine",

	creditReward = 1000,

	sideQuest = false,
	sideQuestType = "",

	escortShips = {"freighterheavy_tier1", "freighterlight_tier1", "freightermedium_tier1"},

	escortPoints = {
		{name = "crimson_squad_escort_duty_escort_1", zoneName = "space_tatooine", x = -2148, z = 821, y = 769, escortNumber = 1, radius = 250},
		{name = "crimson_squad_escort_duty_escort_2", zoneName = "space_tatooine", x = -2164, z = 806, y = 651, escortNumber = 2, radius = 250},
		{name = "crimson_squad_escort_duty_escort_3", zoneName = "space_tatooine", x = -2111, z = 787, y = 521, escortNumber = 3, radius = 250},
		{name = "crimson_squad_escort_duty_escort_4", zoneName = "space_tatooine", x = -1984, z = 749, y = 329, escortNumber = 4, radius = 250},
	},

	attackDelay = 90,

	totalAttackGroups = 2,

	attackGroups = {
		{"imp_tie_fighter_tier1", "imp_tie_interceptor_tier1"},
		{"imp_tie_bomber_tier1", "imp_tie_fighter_tier1"},
	},

	creditKillBonus = 100,
}

registerScreenPlay("escort_duty_tatooine_rebel_7", true)

--[[

	CrimsonPhoenixSquadronScreenplay

]]

CrimsonPhoenixSquadronScreenplay = ScreenPlay:new {
	screenplayName = "CrimsonPhoenixSquadronScreenplay",
}

registerScreenPlay("CrimsonPhoenixSquadronScreenplay", false)

function CrimsonPhoenixSquadronScreenplay:start()
end

function CrimsonPhoenixSquadronScreenplay:resetQuests(pPlayer)
	if (pPlayer == nil) then
		return
	end

	patrol_tatooine_rebel_1:failQuest(pPlayer, "false")
	destroy_surpriseattack_tatooine_rebel_1:failQuest(pPlayer, "false")
	patrol_tatooine_rebel_2:failQuest(pPlayer, "false")
	destroy_tatooine_rebel_3:failQuest(pPlayer, "false")
	escort_tatooine_rebel_2:failQuest(pPlayer, "false")
	assassinate_tatooine_rebel_4:failQuest(pPlayer, "false")

	SpaceHelpers:failSpaceQuest(pPlayer, "patrol", "tatooine_rebel_1", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "patrol", "tatooine_rebel_1", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "destroy_surpriseattack", "tatooine_rebel_1", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "destroy_surpriseattack", "tatooine_rebel_1", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "patrol", "tatooine_rebel_2", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "patrol", "tatooine_rebel_2", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "destroy", "tatooine_rebel_3", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "destroy", "tatooine_rebel_3", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "escort", "tatooine_rebel_2", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "escort", "tatooine_rebel_2", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "assassinate", "tatooine_rebel_4", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "assassinate", "tatooine_rebel_4", false)

	local playerID = SceneObject(pPlayer):getObjectID()

	removeQuestStatus(playerID .. "tatooine_rebel_1:reward")
	removeQuestStatus(playerID .. "tatooine_rebel_2:reward")
	removeQuestStatus(playerID .. "tatooine_rebel_3:reward")
	removeQuestStatus(playerID .. "tatooine_rebel_4:reward")
end
