local SpaceHelpers = require("utils.space_helpers")

dravisConvoHandler = SquadronTrainerHandler:new {
	convoTable = "tatooine_privateer_trainer_1",

	pilotSkill = "neutral",
	pilotProfession = "neutralPilot",
	starterShip = "neutral",
	skillPrefix = "pilot_neutral_",

	squadronConst = SMUGGLER_SQUADRON,
	squadronCheck = "isSmugglerSquadron",

	q1 = 		{ type = "patrol", name = "tatooine_privateer_1", obj = patrol_tatooine_privateer_1, side = { type = "destroy_surpriseattack", name = "tatooine_privateer_1" }, sideObj = destroy_surpriseattack_tatooine_privateer_1 },
	q2 = 		{ type = "destroy", name = "tatooine_privateer_2", obj = destroy_tatooine_privateer_2 },
	q3 = 		{ type = "patrol", name = "tatooine_privateer_3", obj = patrol_tatooine_privateer_3, side = { type = "escort", name = "tatooine_privateer_3" }, sideObj = escort_tatooine_privateer_3 },
	q4 = 		{ type = "assassinate", name = "tatooine_privateer_tier1_4a", obj = assassinate_tatooine_privateer_tier1_4a },
	dutyDestroy = { type = "destroy_duty", name = "tatooine_privateer_6", obj = destroy_duty_tatooine_privateer_6 },
	dutyEscort = { type = "escort_duty", name = "tatooine_privateer_7", obj = escort_duty_tatooine_privateer_7 },
}
