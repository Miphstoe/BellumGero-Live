local SpaceHelpers = require("utils.space_helpers")

daLaSocunaConvoHandler = SquadronTrainerHandler:new {
	convoTable = "tatooine_rebel_trainer_1",

	pilotSkill = "rebel_navy",
	pilotProfession = "rebelPilot",
	starterShip = "rebel",
	skillPrefix = "pilot_rebel_navy_",

	groundFaction = FACTIONREBEL,
	squadronConst = CRIMSON_PHOENIX_SQUADRON,
	squadronCheck = "isCrimsonPhoenixSquadron",

	q1 = 		{ type = "patrol", name = "tatooine_rebel_1", obj = patrol_tatooine_rebel_1, side = { type = "destroy_surpriseattack", name = "tatooine_rebel_1" }, sideObj = destroy_surpriseattack_tatooine_rebel_1 },
	q2 = 		{ type = "patrol", name = "tatooine_rebel_2", obj = patrol_tatooine_rebel_2, side = { type = "escort", name = "tatooine_rebel_2" }, sideObj = escort_tatooine_rebel_2 },
	q3 = 		{ type = "destroy", name = "tatooine_rebel_3", obj = destroy_tatooine_rebel_3 },
	q4 = 		{ type = "assassinate", name = "tatooine_rebel_4", obj = assassinate_tatooine_rebel_4 },
	dutyDestroy = { type = "destroy_duty", name = "tatooine_rebel_6", obj = destroy_duty_tatooine_rebel_6 },
	dutyEscort = { type = "escort_duty", name = "tatooine_rebel_7", obj = escort_duty_tatooine_rebel_7 },
}
