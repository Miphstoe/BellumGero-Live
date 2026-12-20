-- Faction Experience Exchange: Requisitions Officer conversations (Imperial and Rebel share every screen except the greeting).
-- Handler: screenplays/bellum/convos/requisitions_officer_conv_handler.lua. The exchange itself is C++ (FactionXPExchangeManager).

local function buildRequisitionsConvo(templateName, greeting)
	local convo = ConvoTemplate:new {
		initialScreen = "ro_hub",
		templateType = "Lua",
		luaClassHandler = "RequisitionsOfficerConvoHandler",
		screens = {}
	}

	local function add(id, text, stop, options)
		convo:addScreen(ConvoScreen:new {
			id = id,
			leftDialog = "",
			customDialogText = text,
			stopConversation = stop,
			options = options or {}
		})
	end

	add("ro_hub", greeting, "false", {
		{"I would like to exchange crafting experience.", "ro_open_crafting"},
		{"I would like to exchange combat experience.", "ro_open_combat"},
		{"I would like to exchange medical experience.", "ro_open_medical"},
		{"I would like to exchange entertainment experience.", "ro_open_entertainment"},
		{"I would like to exchange support experience.", "ro_open_support"},
		{"Show me all available experience.", "ro_open_all"},
		{"Show me the experience conversion rates.", "ro_open_rates"},
		{"Show me my remaining conversion allowance.", "ro_open_allowance"},
		{"Explain the experience exchange system.", "ro_explain"},
		{"I have nothing to exchange at this time.", "ro_goodbye"},
	})

	local openText = "Very well. Review the list that has just appeared in front of you."
	local backOptions = {
		{"Back", "ro_hub"},
		{"Goodbye", "ro_goodbye"},
	}

	for _, view in ipairs({"crafting", "combat", "medical", "entertainment", "support", "all", "rates", "allowance", "space"}) do
		add("ro_open_" .. view, openText, "false", backOptions)
	end

	add("ro_explain",
		"Your accumulated experience can be exchanged for faction points. The experience you exchange is permanently consumed and cannot be recovered. " ..
		"Crafting experience is worth far more per point than combat experience. You must be a member of my faction, and your normal faction point " ..
		"capacity still applies: nothing is consumed beyond what you can hold. Every character on your account shares a daily and a weekly conversion limit, " ..
		"no matter which officer you visit. Whole faction points only: any remainder stays with you. Force Sensitive experience cannot be exchanged.",
		"false", backOptions)

	add("ro_denied_wrong", "This Requisitions Officer only provides services to members of their faction.", "true")
	add("ro_denied_neutral", "You must enlist with the Empire or Rebel Alliance before exchanging experience for faction points.", "true")
	add("ro_unavailable", "The Faction Experience Exchange service is currently unavailable.", "true")
	add("ro_goodbye", "Return when you have more to contribute.", "true")

	addConversationTemplate(templateName, convo)
end

buildRequisitionsConvo("imperial_requisitions_officer_conv",
	"The Empire recognizes your continued service. Your experience, skills, and contributions are valuable to the Imperial war effort. I am authorized to exchange your accumulated experience for Imperial faction points.")

buildRequisitionsConvo("rebel_requisitions_officer_conv",
	"Every contribution brings us closer to victory. The Alliance appreciates your dedication to our cause. Your accumulated experience can be exchanged for Rebel faction points.")
