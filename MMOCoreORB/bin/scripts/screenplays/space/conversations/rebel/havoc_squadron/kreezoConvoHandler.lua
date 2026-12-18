local SpaceHelpers = require("utils.space_helpers")

kreezoConvoHandler = SquadronTrainerHandler:new {
	convoTable = "corellia_rebel_trainer_1",

	pilotSkill = "rebel_navy",
	pilotProfession = "rebelPilot",
	starterShip = "rebel",
	skillPrefix = "pilot_rebel_navy_",

	groundFaction = FACTIONREBEL,
	squadronConst = HAVOC_SQUADRON,
	squadronCheck = "isHavocSquadron",

	q1 = 		{ type = "patrol", name = "corellia_rebel_1", obj = patrol_corellia_rebel_1, side = { type = "destroy_surpriseattack", name = "corellia_rebel_1" }, sideObj = destroy_surpriseattack_corellia_rebel_1 },
	q2 = 		{ type = "destroy", name = "corellia_rebel_2", obj = destroy_corellia_rebel_2 },
	q3 = 		{ type = "patrol", name = "corellia_rebel_3", obj = patrol_corellia_rebel_3, side = { type = "escort", name = "corellia_rebel_3" }, sideObj = escort_corellia_rebel_3 },
	q4 = 		{ type = "assassinate", name = "corellia_rebel_4", obj = assassinate_corellia_rebel_4 },
	dutyDestroy = { type = "destroy_duty", name = "corellia_rebel_6", obj = destroy_duty_corellia_rebel_6 },
	dutyEscort = { type = "escort_duty", name = "corellia_rebel_7", obj = escort_duty_corellia_rebel_7 },
}
