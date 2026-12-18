local SpaceHelpers = require("utils.space_helpers")

dingeConvoHandler = SquadronTrainerHandler:new {
	convoTable = "naboo_privateer_trainer_1",

	pilotSkill = "neutral",
	pilotProfession = "neutralPilot",
	starterShip = "neutral",
	skillPrefix = "pilot_neutral_",

	squadronConst = RSF_SQUADRON,
	squadronCheck = "isRSFSquadron",

	q1 = 		{ type = "patrol", name = "naboo_privateer_1", obj = patrol_naboo_privateer_1, side = { type = "destroy_surpriseattack", name = "naboo_privateer_1" }, sideObj = destroy_surpriseattack_naboo_privateer_1 },
	q2 = 		{ type = "destroy", name = "naboo_privateer_2", obj = destroy_naboo_privateer_2 },
	q3 = 		{ type = "patrol", name = "naboo_privateer_3", obj = patrol_naboo_privateer_3, side = { type = "escort", name = "naboo_privateer_3" }, sideObj = escort_naboo_privateer_3 },
	q4 = 		{ type = "assassinate", name = "naboo_privateer_tier1_4a", obj = assassinate_naboo_privateer_tier1_4a },
	dutyDestroy = { type = "destroy_duty", name = "naboo_privateer_6", obj = destroy_duty_naboo_privateer_6 },
	dutyEscort = { type = "escort_duty", name = "naboo_privateer_7", obj = escort_duty_naboo_privateer_7 },
}
