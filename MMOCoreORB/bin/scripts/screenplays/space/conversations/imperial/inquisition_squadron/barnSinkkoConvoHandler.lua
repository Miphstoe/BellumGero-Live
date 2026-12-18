local SpaceHelpers = require("utils.space_helpers")

barnSinkkoConvoHandler = SquadronTrainerHandler:new {
	convoTable = "naboo_imperial_trainer_1",

	pilotSkill = "imperial_navy",
	pilotProfession = "imperialPilot",
	starterShip = "imperial",
	skillPrefix = "pilot_imperial_navy_",

	groundFaction = FACTIONIMPERIAL,
	squadronConst = INQUISITION_SQUADRON,
	squadronCheck = "isInquisitionSquadron",

	q1 = 		{ type = "patrol", name = "naboo_imperial_1", obj = patrol_naboo_imperial_1, side = { type = "destroy_surpriseattack", name = "naboo_imperial_1" }, sideObj = destroy_surpriseattack_naboo_imperial_1 },
	q2 = 		{ type = "destroy", name = "naboo_imperial_2", obj = destroy_naboo_imperial_2 },
	q3 = 		{ type = "patrol", name = "naboo_imperial_3", obj = patrol_naboo_imperial_3, side = { type = "escort", name = "naboo_imperial_3" }, sideObj = escort_naboo_imperial_3 },
	q4 = 		{ type = "assassinate", name = "naboo_imperial_4", obj = assassinate_naboo_imperial_4 },
	dutyDestroy = { type = "destroy_duty", name = "naboo_imperial_6", obj = destroy_duty_naboo_imperial_6 },
	dutyEscort = { type = "escort_duty", name = "naboo_imperial_7", obj = escort_duty_naboo_imperial_7 },
}
