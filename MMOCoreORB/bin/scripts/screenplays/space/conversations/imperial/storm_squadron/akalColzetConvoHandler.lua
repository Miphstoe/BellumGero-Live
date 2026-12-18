local SpaceHelpers = require("utils.space_helpers")

akalColzetConvoHandler = SquadronTrainerHandler:new {
	convoTable = "tatooine_imperial_trainer_1",

	pilotSkill = "imperial_navy",
	pilotProfession = "imperialPilot",
	starterShip = "imperial",
	skillPrefix = "pilot_imperial_navy_",

	groundFaction = FACTIONIMPERIAL,
	squadronConst = STORM_SQUADRON,
	squadronCheck = "isStormSquadron",

	q1 = 		{ type = "patrol", name = "tatooine_imperial_1", obj = patrol_tatooine_imperial_1, side = { type = "destroy_surpriseattack", name = "tatooine_imperial_1" }, sideObj = destroy_surpriseattack_tatooine_imperial_1 },
	q2 = 		{ type = "destroy", name = "tatooine_imperial_2", obj = destroy_tatooine_imperial_2 },
	q3 = 		{ type = "patrol", name = "tatooine_imperial_3", obj = patrol_tatooine_imperial_3, side = { type = "escort", name = "tatooine_imperial_3" }, sideObj = escort_tatooine_imperial_3 },
	q4 = 		{ type = "assassinate", name = "tatooine_imperial_4", obj = assassinate_tatooine_imperial_4 },
	dutyDestroy = { type = "destroy_duty", name = "tatooine_imperial_6", obj = destroy_duty_tatooine_imperial_6 },
	dutyEscort = { type = "escort_duty", name = "tatooine_imperial_7", obj = escort_duty_tatooine_imperial_7 },
}
