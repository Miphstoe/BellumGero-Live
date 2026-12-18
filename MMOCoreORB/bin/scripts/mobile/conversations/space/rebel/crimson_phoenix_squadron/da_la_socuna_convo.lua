da_la_socuna_convo_template = ConvoTemplate:new {
	initialScreen = "",
	templateType = "Lua",
	luaClassHandler = "daLaSocunaConvoHandler",
	screens = {}
}

da_la_socuna_convo_template_no_jtl = ConvoScreen:new {
	id = "no_jtl",
	leftDialog = "@conversation/corellia_privateer_trainer:s_698d80f7",
	animation = "shake_head_no",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_no_jtl);

da_la_socuna_convo_template_wrong_pilot = ConvoScreen:new {
	id = "wrong_pilot",
	leftDialog = "@conversation/tatooine_rebel_trainer_1:s_57c3f83e",
	animation = "wave_on_dismissing",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_wrong_pilot);

da_la_socuna_convo_template_recruitment = ConvoScreen:new {
	id = "recruitment",
	leftDialog = "@conversation/tatooine_rebel_trainer_1:s_1622e456",
	animation = "greet",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_370822d1", "join_accept"},
		{"@conversation/corellia_privateer_trainer:s_457a7010", "decline"},
	}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_recruitment);

da_la_socuna_convo_template_decline = ConvoScreen:new {
	id = "decline",
	leftDialog = "@conversation/corellia_privateer_trainer:s_c8c21783",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_decline);

da_la_socuna_convo_template_join_accept = ConvoScreen:new {
	id = "join_accept",
	leftDialog = "@conversation/tatooine_rebel_trainer_1:s_2fdfe99f",
	animation = "nod_head_once",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_b9b27823", "offer_quest"},
	}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_join_accept);

da_la_socuna_convo_template_no_ship = ConvoScreen:new {
	id = "no_ship",
	leftDialog = "@conversation/tatooine_rebel_trainer_1:s_19ec1fce",
	animation = "nod_head_once",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_b9b27823", "offer_quest"},
	}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_no_ship);

da_la_socuna_convo_template_has_mission = ConvoScreen:new {
	id = "has_mission",
	leftDialog = "@conversation/corellia_privateer_trainer:s_333f5da9",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_has_mission);

da_la_socuna_convo_template_offer_quest = ConvoScreen:new {
	id = "offer_quest",
	leftDialog = "@conversation/corellia_privateer_trainer:s_80a724aa",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_offer_quest);

da_la_socuna_convo_template_excellent_work = ConvoScreen:new {
	id = "excellent_work",
	leftDialog = "@conversation/corellia_privateer_trainer:s_f053b088",
	animation = "applause_polite",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_a78a4ac3", "offer_quest"},
	}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_excellent_work);

da_la_socuna_convo_template_what_now = ConvoScreen:new {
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
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_what_now);

da_la_socuna_convo_template_more_training = ConvoScreen:new {
	id = "more_training",
	leftDialog = "@conversation/corellia_privateer_trainer:s_5e6c7400",
	animation = "salute1",
	stopConversation = "false",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_more_training);

da_la_socuna_convo_template_train_player_fighters = ConvoScreen:new {
	id = "train_player_fighters",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_train_player_fighters);

da_la_socuna_convo_template_train_player_component = ConvoScreen:new {
	id = "train_player_component",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_train_player_component);

da_la_socuna_convo_template_train_player_basics = ConvoScreen:new {
	id = "train_player_basics",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_train_player_basics);

da_la_socuna_convo_template_train_player_droid = ConvoScreen:new {
	id = "train_player_droid",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_train_player_droid);

da_la_socuna_convo_template_train_player_fighters_free = ConvoScreen:new {
	id = "train_player_fighters_free",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_train_player_fighters_free);

da_la_socuna_convo_template_train_player_component_free = ConvoScreen:new {
	id = "train_player_component_free",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_train_player_component_free);

da_la_socuna_convo_template_train_player_basics_free = ConvoScreen:new {
	id = "train_player_basics_free",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_train_player_basics_free);

da_la_socuna_convo_template_train_player_droid_free = ConvoScreen:new {
	id = "train_player_droid_free",
	leftDialog = "@conversation/corellia_privateer_trainer:s_db7653ed",
	animation = "nod_head_once",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_train_player_droid_free);

da_la_socuna_convo_template_completed_tier = ConvoScreen:new {
	id = "completed_tier",
	leftDialog = "@conversation/naboo_privateer_trainer_1:s_7c4368e",
	animation = "salute1",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_completed_tier);

da_la_socuna_convo_template_duty_missions = ConvoScreen:new {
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
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_duty_missions);

da_la_socuna_convo_template_what_is_duty = ConvoScreen:new {
	id = "what_is_duty",
	leftDialog = "@conversation/corellia_privateer_trainer:s_d43b2932",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_1a7f1a1b", "what_missions"},
		{"@conversation/corellia_privateer_trainer:s_2883b989", "not_right_now"},
	}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_what_is_duty);

da_la_socuna_convo_template_what_missions = ConvoScreen:new {
	id = "what_missions",
	leftDialog = "@conversation/corellia_privateer_trainer:s_d6a6a9fc",
	stopConversation = "false",
	options = {
		{"@conversation/corellia_privateer_trainer:s_9e417b37", "destroy_duty"},
		{"@conversation/corellia_privateer_trainer:s_221daf73", "escort_duty"},
		{"@conversation/corellia_privateer_trainer:s_c35e70d2", "not_right_now"},
	}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_what_missions);

da_la_socuna_convo_template_destroy_duty = ConvoScreen:new {
	id = "destroy_duty",
	leftDialog = "@conversation/corellia_privateer_trainer:s_d43b2932",
	animation = "pound_fist_palm",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_destroy_duty);

da_la_socuna_convo_template_escort_duty = ConvoScreen:new {
	id = "escort_duty",
	leftDialog = "@conversation/corellia_privateer_trainer:s_d43b2932",
	animation = "nod_head_multiple",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_escort_duty);

da_la_socuna_convo_template_not_right_now = ConvoScreen:new {
	id = "not_right_now",
	leftDialog = "@conversation/corellia_privateer_trainer:s_27d40413",
	stopConversation = "true",
	options = {}
}
da_la_socuna_convo_template:addScreen(da_la_socuna_convo_template_not_right_now);


addConversationTemplate("da_la_socuna_convo_template", da_la_socuna_convo_template);
