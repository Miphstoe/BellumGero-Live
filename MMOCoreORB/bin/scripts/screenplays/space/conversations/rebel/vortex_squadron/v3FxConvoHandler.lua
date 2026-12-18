local SpaceHelpers = require("utils.space_helpers")

v3FxConvoHandler = SquadronTrainerHandler:new {
	convoTable = "naboo_rebel_trainer_1",

	pilotSkill = "rebel_navy",
	pilotProfession = "rebelPilot",
	starterShip = "rebel",
	skillPrefix = "pilot_rebel_navy_",

	groundFaction = FACTIONREBEL,
	squadronConst = VORTEX_SQUADRON,
	squadronCheck = "isVortexSquadron",

	q1 = 		{ type = "patrol", name = "naboo_rebel_1", obj = patrol_naboo_rebel_1, side = { type = "destroy_surpriseattack", name = "naboo_rebel_1" }, sideObj = destroy_surpriseattack_naboo_rebel_1 },
	q2 = 		{ type = "destroy", name = "naboo_rebel_2", obj = destroy_naboo_rebel_2 },
	q3 = 		{ type = "patrol", name = "naboo_rebel_3", obj = patrol_naboo_rebel_3, side = { type = "escort", name = "naboo_rebel_3" }, sideObj = escort_naboo_rebel_3 },
	q4 = 		{ type = "assassinate", name = "naboo_rebel_4", obj = assassinate_naboo_rebel_4 },
	dutyDestroy = { type = "destroy_duty", name = "naboo_rebel_6", obj = destroy_duty_naboo_rebel_6 },
	dutyEscort = { type = "escort_duty", name = "naboo_rebel_7", obj = escort_duty_naboo_rebel_7 },
}
