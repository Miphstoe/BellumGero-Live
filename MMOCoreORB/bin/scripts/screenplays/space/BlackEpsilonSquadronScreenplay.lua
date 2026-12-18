--[[

	BlackEpsilon Squadron Quests

]]
-- Tier 1 Main Quests
patrol_corellia_imperial_1 = SpacePatrolScreenplay:new {
	className = "patrol_corellia_imperial_1",

	questName = "corellia_imperial_1",
	questType = "patrol",

	questZone = "space_corellia",

	creditReward = 100,

	sideQuest = true,
	sideQuestType = "destroy_surpriseattack",
	sideQuestStart = 2,
	sideQuestDelay = 20,

	patrolPoints = {
		{zoneName = "space_corellia", x = 5948, z = -1938, y = 6031, patrolNumber = 1, radius = 150},
		{zoneName = "space_corellia", x = 4252, z = -2744, y = 6133, patrolNumber = 2, radius = 150},
		{zoneName = "space_corellia", x = 3435, z = -6177, y = 5145, patrolNumber = 3, radius = 150},
	},
}

registerScreenPlay("patrol_corellia_imperial_1", true)

destroy_surpriseattack_corellia_imperial_1 = SpaceSurpriseAttackScreenplay:new {
	className = "destroy_surpriseattack_corellia_imperial_1",

	questName = "corellia_imperial_1",
	questType = "destroy_surpriseattack",

	questZone = "space_corellia",

	sideQuest = false,
	sideQuestType = "",

	parentQuest = "patrol_corellia_imperial_1",
	parentQuestType = "patrol",

	surpriseAttackShips = {
		zone = "space_corellia",
		spawns = {{count = 1, shipName = "reb_ywing_tier1"}, {count = 3, shipName = "reb_xwing_tier1"}},
		total = 4,
	},
}

registerScreenPlay("destroy_surpriseattack_corellia_imperial_1", true)

destroy_corellia_imperial_2 = SpaceDestroyScreenplay:new {
	className = "destroy_corellia_imperial_2",

	questName = "corellia_imperial_2",
	questType = "destroy",

	questZone = "space_corellia",

	creditReward = 200,

	sideQuest = false,
	sideQuestType = "",

	killsRequired = 4,

	shipLocations = {
		{name = "epsilon_destroy_point_1", x = 590, z = -3500, y = -6000},
		{name = "epsilon_destroy_point_2", x = -1894, z = 3873, y = 3360},
		{name = "epsilon_destroy_point_3", x = 5981, z = 5575, y = 490},
		{name = "epsilon_destroy_point_4", x = 6984, z = 6594, y = 1498},
		{name = "epsilon_destroy_point_5", x = -2745, z = -5149, y = -4811},
	},

	shipTypes = {
		"reb_xwing_tier1",		"reb_ywing_tier1",		"reb_z95_tier1",
		"reb_xwing_tier2",		"reb_ywing_tier2",		"reb_z95_tier2",
		"reb_awing_tier2",
	},
}

registerScreenPlay("destroy_corellia_imperial_2", true)

escort_corellia_imperial_3 = SpaceEscortScreenplay:new {
	className = "escort_corellia_imperial_3",

	questName = "corellia_imperial_3",
	questType = "escort",

	questZone = "space_corellia",

	creditReward = 500,

	sideQuest = false,
	sideQuestType = "",

	escortShip = "freighterheavy_tier1",

	escortPoints = {
		{name = "epsilon_squad_escort_escort_1", zoneName = "space_corellia", x = -6416, z = -2568, y = -4512, escortNumber = 1, radius = 250},
		{name = "epsilon_squad_escort_escort_2", zoneName = "space_corellia", x = -476, z = 1137, y = -971, escortNumber = 2, radius = 250},
		{name = "epsilon_squad_escort_escort_3", zoneName = "space_corellia", x = -463, z = -5717, y = -5334, escortNumber = 3, radius = 250},
		{name = "epsilon_squad_escort_escort_4", zoneName = "space_corellia", x = 1183, z = -4940, y = -4298, escortNumber = 4, radius = 250},
	},

	attackDelay = 90,

	attackShips = {"reb_xwing_tier1", "reb_ywing_tier1", "reb_z95_tier1"},
}

registerScreenPlay("escort_corellia_imperial_3", true)

assassinate_corellia_imperial_4 = SpaceAssassinateScreenplay:new {
	className = "assassinate_corellia_imperial_4",

	questType = "assassinate",
	questName = "corellia_imperial_4",

	questZone = "space_corellia",

	creditReward = 1000,

	sideQuest = false,
	sideQuestType = "",

	arrivalDelay = 6,
	failTimer = 20,

	assassinateSpawns = {
		target = "reb_xwing_leader_tier2",
		escorts = {"reb_xwing_tier1", "reb_ywing_tier1", "reb_xwing_tier1"},
	},

	targetPatrols = {
		{name = "assassinate_1", x = 2650, z = -1672, y = -105},
		{name = "assassinate_2", x = -887, z = 951, y = 1312},
		{name = "assassinate_3", x = 1095, z = -1020, y = -364},
		{name = "assassinate_5", x = 4431, z = -1858, y = 2196},
	},
}

registerScreenPlay("assassinate_corellia_imperial_4", true)

-- Tier 1 Duty Missions

destroy_duty_corellia_imperial_6 = SpaceDutyDestroyScreenplay:new {
	className = "destroy_duty_corellia_imperial_6",

	questName = "corellia_imperial_6",
	questType = "destroy_duty",

	questZone = "space_corellia",

	creditReward = 100,

	sideQuest = false,
	sideQuestType = "",

	killsRequired = 4,

	shipLocations = {
		{name = "epsilon_destroy_point_1", x = 590, z = -3500, y = -6000},
		{name = "epsilon_destroy_point_2", x = -1894, z = 3873, y = 3360},
		{name = "epsilon_destroy_point_3", x = 5981, z = 5575, y = 490},
		{name = "epsilon_destroy_point_4", x = 6984, z = 6594, y = 1498},
		{name = "epsilon_destroy_point_5", x = -2745, z = -5149, y = -4811},
	},

	shipTypes = {
		"reb_xwing_tier1",		"reb_ywing_tier1",		"reb_z95_tier1",
		"reb_xwing_tier2",		"reb_ywing_tier2",		"reb_z95_tier2",
		"reb_awing_tier2",
	},
}

registerScreenPlay("destroy_duty_corellia_imperial_6", true)

escort_duty_corellia_imperial_7 = SpaceDutyEscortScreenplay:new {
	className = "escort_duty_corellia_imperial_7",

	questName = "corellia_imperial_7",
	questType = "escort_duty",

	questZone = "space_corellia",

	creditReward = 1000,

	sideQuest = false,
	sideQuestType = "",

	escortShips = {"freighterheavy_tier1", "freighterlight_tier1", "freightermedium_tier1"},

	escortPoints = {
		{name = "epsilon_squad_escort_duty_escort_1", zoneName = "space_corellia", x = -6416, z = -2568, y = -4512, escortNumber = 1, radius = 250},
		{name = "epsilon_squad_escort_duty_escort_2", zoneName = "space_corellia", x = -476, z = 1137, y = -971, escortNumber = 2, radius = 250},
		{name = "epsilon_squad_escort_duty_escort_3", zoneName = "space_corellia", x = -463, z = -5717, y = -5334, escortNumber = 3, radius = 250},
		{name = "epsilon_squad_escort_duty_escort_4", zoneName = "space_corellia", x = 1183, z = -4940, y = -4298, escortNumber = 4, radius = 250},
	},

	attackDelay = 90,

	totalAttackGroups = 2,

	attackGroups = {
		{"reb_xwing_tier1", "reb_ywing_tier1"},
		{"reb_z95_tier1", "reb_xwing_tier1"},
	},

	creditKillBonus = 100,
}

registerScreenPlay("escort_duty_corellia_imperial_7", true)

--[[

	BlackEpsilonSquadronScreenplay

]]

BlackEpsilonSquadronScreenplay = ScreenPlay:new {
	screenplayName = "BlackEpsilonSquadronScreenplay",
}

registerScreenPlay("BlackEpsilonSquadronScreenplay", false)

function BlackEpsilonSquadronScreenplay:start()
end

function BlackEpsilonSquadronScreenplay:resetQuests(pPlayer)
	if (pPlayer == nil) then
		return
	end

	patrol_corellia_imperial_1:failQuest(pPlayer, "false")
	destroy_surpriseattack_corellia_imperial_1:failQuest(pPlayer, "false")
	destroy_corellia_imperial_2:failQuest(pPlayer, "false")
	escort_corellia_imperial_3:failQuest(pPlayer, "false")
	assassinate_corellia_imperial_4:failQuest(pPlayer, "false")

	SpaceHelpers:failSpaceQuest(pPlayer, "patrol", "corellia_imperial_1", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "patrol", "corellia_imperial_1", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "destroy_surpriseattack", "corellia_imperial_1", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "destroy_surpriseattack", "corellia_imperial_1", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "destroy", "corellia_imperial_2", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "destroy", "corellia_imperial_2", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "escort", "corellia_imperial_3", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "escort", "corellia_imperial_3", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "assassinate", "corellia_imperial_4", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "assassinate", "corellia_imperial_4", false)

	local playerID = SceneObject(pPlayer):getObjectID()

	removeQuestStatus(playerID .. "corellia_imperial_1:reward")
	removeQuestStatus(playerID .. "corellia_imperial_2:reward")
	removeQuestStatus(playerID .. "corellia_imperial_3:reward")
	removeQuestStatus(playerID .. "corellia_imperial_4:reward")
end
