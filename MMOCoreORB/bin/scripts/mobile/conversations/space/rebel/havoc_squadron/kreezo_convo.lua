kreezo_convo_template = ConvoTemplate:new {
	initialScreen = "",
	templateType = "Lua",
	luaClassHandler = "kreezoConvoHandler",
	screens = {}
}

kreezo_convo_template_no_jtl = ConvoScreen:new {
	id = "no_jtl",
	leftDialog = "@conversation/corellia_privateer_trainer:s_698d80f7",
	animation = "shake_head_no",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_no_jtl);

kreezo_convo_template_wrong_pilot = ConvoScreen:new {
	id = "wrong_pilot",
	leftDialog = "@conversation/corellia_rebel_trainer_1:s_afcdcdf",
	animation = "wave_on_dismissing",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_wrong_pilot);

kreezo_convo_template_recruitment = ConvoScreen:new {
	id = "recruitment",
	leftDialog = "@conversation/corellia_rebel_trainer_1:s_3d8dd8ba",
	animation = "greet",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_370822d1", "join_accept"},
		{"@conversation/corellia_privateer_trainer:s_457a7010", "decline"},
	}
}
kreezo_convo_template:addScreen(kreezo_convo_template_recruitment);

kreezo_convo_template_decline = ConvoScreen:new {
	id = "decline",
	leftDialog = "@conversation/corellia_privateer_trainer:s_c8c21783",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_decline);

kreezo_convo_template_join_accept = ConvoScreen:new {
	id = "join_accept",
	leftDialog = "@conversation/corellia_rebel_trainer_1:s_13b7333c",
	animation = "nod_head_once",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_b9b27823", "offer_quest"},
	}
}
kreezo_convo_template:addScreen(kreezo_convo_template_join_accept);

kreezo_convo_template_no_ship = ConvoScreen:new {
	id = "no_ship",
	leftDialog = "@conversation/corellia_rebel_trainer_1:s_d9d2746c",
	animation = "nod_head_once",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_b9b27823", "offer_quest"},
	}
}
kreezo_convo_template:addScreen(kreezo_convo_template_no_ship);

kreezo_convo_template_has_mission = ConvoScreen:new {
	id = "has_mission",
	leftDialog = "@conversation/corellia_privateer_trainer:s_333f5da9",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_has_mission);

kreezo_convo_template_offer_quest = ConvoScreen:new {
	id = "offer_quest",
	leftDialog = "@conversation/corellia_privateer_trainer:s_80a724aa",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_offer_quest);

kreezo_convo_template_excellent_work = ConvoScreen:new {
	id = "excellent_work",
	leftDialog = "@conversation/corellia_privateer_trainer:s_f053b088",
	animation = "applause_polite",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_a78a4ac3", "offer_quest"},
	}
}
kreezo_convo_template:addScreen(kreezo_convo_template_excellent_work);

kreezo_convo_template_what_now = ConvoScreen:new {
	id = "what_now",
	leftDialog = "@conversation/corellia_privateer_trainer:s_5e6c7400",
	animation = "nod_head_multiple",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_c06c7aa9", "train_player_fighters_free"},
		{"@conversation/corellia_privateer_trainer:s_d1431f95", "train_player_component_free"},
		{"@conversation/corellia_privateer_trainer:s_8523e1fc", "train_player_basics_free"},
		{"@conversation/corellia_privateer_trainer:s_b7fc5e5d", "train_player_droid_free"},
	}
}
kreezo_convo_template:addScreen(kreezo_convo_template_what_now);

kreezo_convo_template_more_training = ConvoScreen:new {
	id = "more_training",
	leftDialog = "@conversation/corellia_privateer_trainer:s_5e6c7400",
	animation = "salute1",
	stopConversation = "false",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_more_training);

kreezo_convo_template_train_player_fighters = ConvoScreen:new {
	id = "train_player_fighters",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_train_player_fighters);

kreezo_convo_template_train_player_component = ConvoScreen:new {
	id = "train_player_component",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_train_player_component);

kreezo_convo_template_train_player_basics = ConvoScreen:new {
	id = "train_player_basics",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_train_player_basics);

kreezo_convo_template_train_player_droid = ConvoScreen:new {
	id = "train_player_droid",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_train_player_droid);

kreezo_convo_template_train_player_fighters_free = ConvoScreen:new {
	id = "train_player_fighters_free",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_train_player_fighters_free);

kreezo_convo_template_train_player_component_free = ConvoScreen:new {
	id = "train_player_component_free",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_train_player_component_free);

kreezo_convo_template_train_player_basics_free = ConvoScreen:new {
	id = "train_player_basics_free",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_train_player_basics_free);

kreezo_convo_template_train_player_droid_free = ConvoScreen:new {
	id = "train_player_droid_free",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_train_player_droid_free);

kreezo_convo_template_completed_tier = ConvoScreen:new {
	id = "completed_tier",
	leftDialog = "@conversation/naboo_privateer_trainer_1:s_7c4368e",
	animation = "salute1",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_completed_tier);

kreezo_convo_template_duty_missions = ConvoScreen:new {
	id = "duty_missions",
	leftDialog = "@conversation/corellia_privateer_trainer:s_a48c20c8",
	animation = "salute1",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_6106187c", "what_is_duty"},
		{"@conversation/corellia_privateer_trainer:s_1a7f1a1b", "what_missions"},
		{"@conversation/corellia_privateer_trainer:s_2883b989", "not_right_now"},
	}
}
kreezo_convo_template:addScreen(kreezo_convo_template_duty_missions);

kreezo_convo_template_what_is_duty = ConvoScreen:new {
	id = "what_is_duty",
	leftDialog = "@conversation/corellia_privateer_trainer:s_d43b2932",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_1a7f1a1b", "what_missions"},
		{"@conversation/corellia_privateer_trainer:s_2883b989", "not_right_now"},
	}
}
kreezo_convo_template:addScreen(kreezo_convo_template_what_is_duty);

kreezo_convo_template_what_missions = ConvoScreen:new {
	id = "what_missions",
	leftDialog = "@conversation/corellia_privateer_trainer:s_d6a6a9fc",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_9e417b37", "destroy_duty"},
		{"@conversation/corellia_privateer_trainer:s_221daf73", "escort_duty"},
		{"@conversation/corellia_privateer_trainer:s_c35e70d2", "not_right_now"},
	}
}
kreezo_convo_template:addScreen(kreezo_convo_template_what_missions);

kreezo_convo_template_destroy_duty = ConvoScreen:new {
	id = "destroy_duty",
	leftDialog = "@conversation/corellia_privateer_trainer:s_d43b2932",
	animation = "pound_fist_palm",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_destroy_duty);

kreezo_convo_template_escort_duty = ConvoScreen:new {
	id = "escort_duty",
	leftDialog = "@conversation/corellia_privateer_trainer:s_d43b2932",
	animation = "nod_head_multiple",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_escort_duty);

kreezo_convo_template_not_right_now = ConvoScreen:new {
	id = "not_right_now",
	leftDialog = "@conversation/corellia_privateer_trainer:s_27d40413",
	stopConversation = "true",
	options = {}
}
kreezo_convo_template:addScreen(kreezo_convo_template_not_right_now);


addConversationTemplate("kreezo_convo_template", kreezo_convo_template);
