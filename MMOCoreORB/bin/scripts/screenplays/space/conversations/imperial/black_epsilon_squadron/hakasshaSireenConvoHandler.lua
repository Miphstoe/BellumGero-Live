local SpaceHelpers = require("utils.space_helpers")

hakasshaSireenConvoHandler = SquadronTrainerHandler:new {
	convoTable = "corellia_imperial_trainer_1",

	pilotSkill = "imperial_navy",
	pilotProfession = "imperialPilot",
	starterShip = "imperial",
	skillPrefix = "pilot_imperial_navy_",

	groundFaction = FACTIONIMPERIAL,
	squadronConst = BLACK_EPSILON_SQUADRON,
	squadronCheck = "isBlackEpsilonSquadron",

	q1 = 		{ type = "patrol", name = "corellia_imperial_1", obj = patrol_corellia_imperial_1, side = { type = "destroy_surpriseattack", name = "corellia_imperial_1" }, sideObj = destroy_surpriseattack_corellia_imperial_1 },
	q2 = 		{ type = "destroy", name = "corellia_imperial_2", obj = destroy_corellia_imperial_2 },
	q3 = 		{ type = "escort", name = "corellia_imperial_3", obj = escort_corellia_imperial_3 },
	q4 = 		{ type = "assassinate", name = "corellia_imperial_4", obj = assassinate_corellia_imperial_4 },
	dutyDestroy = { type = "destroy_duty", name = "corellia_imperial_6", obj = destroy_duty_corellia_imperial_6 },
	dutyEscort = { type = "escort_duty", name = "corellia_imperial_7", obj = escort_duty_corellia_imperial_7 },
}
