--[[

	Rsf Squadron Quests

]]
-- Tier 1 Main Quests
patrol_naboo_privateer_1 = SpacePatrolScreenplay:new {
	className = "patrol_naboo_privateer_1",

	questName = "naboo_privateer_1",
	questType = "patrol",

	questZone = "space_naboo",

	creditReward = 100,

	sideQuest = true,
	sideQuestType = "destroy_surpriseattack",
	sideQuestStart = 2,
	sideQuestDelay = 20,

	patrolPoints = {
		{zoneName = "space_naboo", x = -7060, z = 1785, y = -1125, patrolNumber = 1, radius = 150},
		{zoneName = "space_naboo", x = 3218, z = -5734, y = -5191, patrolNumber = 2, radius = 150},
		{zoneName = "space_naboo", x = 4895, z = 6528, y = 6078, patrolNumber = 3, radius = 150},
	},
}

registerScreenPlay("patrol_naboo_privateer_1", true)

destroy_surpriseattack_naboo_privateer_1 = SpaceSurpriseAttackScreenplay:new {
	className = "destroy_surpriseattack_naboo_privateer_1",

	questName = "naboo_privateer_1",
	questType = "destroy_surpriseattack",

	questZone = "space_naboo",

	sideQuest = false,
	sideQuestType = "",

	parentQuest = "patrol_naboo_privateer_1",
	parentQuestType = "patrol",

	surpriseAttackShips = {
		zone = "space_naboo",
		spawns = {{count = 1, shipName = "blacksun_fighter_s02_tier1"}, {count = 3, shipName = "blacksun_fighter_s01_tier1"}},
		total = 4,
	},
}

registerScreenPlay("destroy_surpriseattack_naboo_privateer_1", true)

destroy_naboo_privateer_2 = SpaceDestroyScreenplay:new {
	className = "destroy_naboo_privateer_2",

	questName = "naboo_privateer_2",
	questType = "destroy",

	questZone = "space_naboo",

	creditReward = 200,

	sideQuest = false,
	sideQuestType = "",

	killsRequired = 4,

	shipLocations = {
		{name = "rsf_destroy_point_1", x = 3168, z = -1441, y = -1209},
		{name = "rsf_destroy_point_2", x = -21, z = -289, y = -960},
		{name = "rsf_destroy_point_3", x = -5000, z = -3200, y = -5000},
		{name = "rsf_destroy_point_4", x = -1915, z = -2006, y = -1455},
		{name = "rsf_destroy_point_5", x = 2736, z = 6039, y = 5438},
	},

	shipTypes = {
		"blacksun_fighter_s01_tier1",		"blacksun_fighter_s02_tier1",		"blacksun_fighter_s03_tier1",
		"blacksun_fighter_s01_tier2",		"blacksun_fighter_s02_tier2",		"blacksun_bomber_s01_tier2",
		"blacksun_aggressor_tier2",		"blacksun_ace_s04_tier2",		"blacksun_marauder_tier2",
	},
}

registerScreenPlay("destroy_naboo_privateer_2", true)

patrol_naboo_privateer_3 = SpacePatrolScreenplay:new {
	className = "patrol_naboo_privateer_3",

	questName = "naboo_privateer_3",
	questType = "patrol",

	questZone = "space_naboo",

	creditReward = 500,

	sideQuest = true,
	sideQuestType = "escort",
	sideQuestStart = 2,
	sideQuestDelay = 20,

	patrolPoints = {
		{zoneName = "space_naboo", x = 247, z = 5339, y = -5468, patrolNumber = 1, radius = 150},
		{zoneName = "space_naboo", x = 1427, z = 5044, y = -4184, patrolNumber = 2, radius = 150},
		{zoneName = "space_naboo", x = 2588, z = 2886, y = -4190, patrolNumber = 3, radius = 150},
	},
}

registerScreenPlay("patrol_naboo_privateer_3", true)

escort_naboo_privateer_3 = SpaceEscortScreenplay:new {
	className = "escort_naboo_privateer_3",

	questName = "naboo_privateer_3",
	questType = "escort",

	questZone = "space_naboo",

	creditReward = 500,

	sideQuest = false,
	sideQuestType = "",

	parentQuest = "patrol_naboo_privateer_3",
	parentQuestType = "patrol",

	escortShip = "freighterheavy_tier1",

	escortPoints = {
		{name = "rsf_squad_escort_escort_1", zoneName = "space_naboo", x = 2702, z = 1659, y = 895, escortNumber = 1, radius = 250},
		{name = "rsf_squad_escort_escort_2", zoneName = "space_naboo", x = 2353, z = 1646, y = 834, escortNumber = 2, radius = 250},
		{name = "rsf_squad_escort_escort_3", zoneName = "space_naboo", x = 2163, z = 1643, y = 802, escortNumber = 3, radius = 250},
		{name = "rsf_squad_escort_escort_4", zoneName = "space_naboo", x = 2017, z = 1642, y = 777, escortNumber = 4, radius = 250},
	},

	attackDelay = 90,

	attackShips = {"blacksun_fighter_s01_tier1", "blacksun_fighter_s02_tier1", "blacksun_fighter_s03_tier1"},
}

registerScreenPlay("escort_naboo_privateer_3", true)

assassinate_naboo_privateer_tier1_4a = SpaceAssassinateScreenplay:new {
	className = "assassinate_naboo_privateer_tier1_4a",

	questType = "assassinate",
	questName = "naboo_privateer_tier1_4a",

	questZone = "space_naboo",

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
		{name = "imperial_boss_00", x = 2702, z = 1659, y = 895},
		{name = "imperial_boss_01", x = 2353, z = 1646, y = 834},
		{name = "imperial_boss_02", x = 2163, z = 1643, y = 802},
		{name = "imperial_boss_03", x = 2017, z = 1642, y = 777},
	},
}

registerScreenPlay("assassinate_naboo_privateer_tier1_4a", true)

-- Tier 1 Duty Missions

destroy_duty_naboo_privateer_6 = SpaceDutyDestroyScreenplay:new {
	className = "destroy_duty_naboo_privateer_6",

	questName = "naboo_privateer_6",
	questType = "destroy_duty",

	questZone = "space_naboo",

	creditReward = 100,

	sideQuest = false,
	sideQuestType = "",

	killsRequired = 4,

	shipLocations = {
		{name = "rsf_destroy_point_1", x = 3168, z = -1441, y = -1209},
		{name = "rsf_destroy_point_2", x = -21, z = -289, y = -960},
		{name = "rsf_destroy_point_3", x = -5000, z = -3200, y = -5000},
		{name = "rsf_destroy_point_4", x = -1915, z = -2006, y = -1455},
		{name = "rsf_destroy_point_5", x = 2736, z = 6039, y = 5438},
	},

	shipTypes = {
		"blacksun_fighter_s01_tier1",		"blacksun_fighter_s02_tier1",		"blacksun_fighter_s03_tier1",
		"blacksun_fighter_s01_tier2",		"blacksun_fighter_s02_tier2",		"blacksun_bomber_s01_tier2",
		"blacksun_aggressor_tier2",		"blacksun_ace_s04_tier2",		"blacksun_marauder_tier2",
	},
}

registerScreenPlay("destroy_duty_naboo_privateer_6", true)

escort_duty_naboo_privateer_7 = SpaceDutyEscortScreenplay:new {
	className = "escort_duty_naboo_privateer_7",

	questName = "naboo_privateer_7",
	questType = "escort_duty",

	questZone = "space_naboo",

	creditReward = 1000,

	sideQuest = false,
	sideQuestType = "",

	escortShips = {"freighterheavy_tier1", "freighterlight_tier1", "freightermedium_tier1"},

	escortPoints = {
		{name = "rsf_squad_escort_duty_escort_1", zoneName = "space_naboo", x = 2702, z = 1659, y = 895, escortNumber = 1, radius = 250},
		{name = "rsf_squad_escort_duty_escort_2", zoneName = "space_naboo", x = 2353, z = 1646, y = 834, escortNumber = 2, radius = 250},
		{name = "rsf_squad_escort_duty_escort_3", zoneName = "space_naboo", x = 2163, z = 1643, y = 802, escortNumber = 3, radius = 250},
		{name = "rsf_squad_escort_duty_escort_4", zoneName = "space_naboo", x = 2017, z = 1642, y = 777, escortNumber = 4, radius = 250},
	},

	attackDelay = 90,

	totalAttackGroups = 2,

	attackGroups = {
		{"blacksun_fighter_s01_tier1", "blacksun_fighter_s02_tier1"},
		{"blacksun_fighter_s03_tier1", "blacksun_fighter_s01_tier1"},
	},

	creditKillBonus = 100,
}

registerScreenPlay("escort_duty_naboo_privateer_7", true)

--[[

	RsfSquadronScreenplay

]]

RsfSquadronScreenplay = ScreenPlay:new {
	screenplayName = "RsfSquadronScreenplay",
}

registerScreenPlay("RsfSquadronScreenplay", false)

function RsfSquadronScreenplay:start()
end

function RsfSquadronScreenplay:resetQuests(pPlayer)
	if (pPlayer == nil) then
		return
	end

	patrol_naboo_privateer_1:failQuest(pPlayer, "false")
	destroy_surpriseattack_naboo_privateer_1:failQuest(pPlayer, "false")
	destroy_naboo_privateer_2:failQuest(pPlayer, "false")
	patrol_naboo_privateer_3:failQuest(pPlayer, "false")
	escort_naboo_privateer_3:failQuest(pPlayer, "false")
	assassinate_naboo_privateer_tier1_4a:failQuest(pPlayer, "false")

	SpaceHelpers:failSpaceQuest(pPlayer, "patrol", "naboo_privateer_1", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "patrol", "naboo_privateer_1", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "destroy_surpriseattack", "naboo_privateer_1", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "destroy_surpriseattack", "naboo_privateer_1", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "destroy", "naboo_privateer_2", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "destroy", "naboo_privateer_2", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "patrol", "naboo_privateer_3", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "patrol", "naboo_privateer_3", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "escort", "naboo_privateer_3", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "escort", "naboo_privateer_3", false)
	SpaceHelpers:failSpaceQuest(pPlayer, "assassinate", "naboo_privateer_tier1_4a", false)
	SpaceHelpers:clearSpaceQuest(pPlayer, "assassinate", "naboo_privateer_tier1_4a", false)

	local playerID = SceneObject(pPlayer):getObjectID()

	removeQuestStatus(playerID .. "naboo_privateer_1:reward")
	removeQuestStatus(playerID .. "naboo_privateer_2:reward")
	removeQuestStatus(playerID .. "naboo_privateer_3:reward")
	removeQuestStatus(playerID .. "naboo_privateer_tier1_4a:reward")
end
