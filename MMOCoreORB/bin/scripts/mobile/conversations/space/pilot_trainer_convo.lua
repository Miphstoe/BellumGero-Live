-- Conversation templates for the direct pilot skill trainers
local function createPilotTrainerConvoTemplate(templateName, handlerName, wrongFactionText)
	local template = ConvoTemplate:new {
		initialScreen = "",
		templateType = "Lua",
		luaClassHandler = handlerName,
		screens = {}
	}

	local function addScreen(id, text, stop)
		template:addScreen(ConvoScreen:new {
			id = id,
			leftDialog = "",
			customDialogText = text,
			stopConversation = stop,
			options = {}
		})
	end

	addScreen("no_jtl", "Flight training isn't available right now.", "true")
	addScreen("wrong_pilot", "You already fly for someone else. Retire from that service before training with me.", "true")
	addScreen("wrong_faction", wrongFactionText, "true")
	addScreen("join", "", "false")

	for i = 1, 3, 1 do
		addScreen("squadron_" .. i, "", "false")
	end

	addScreen("skills", "", "false")
	addScreen("learn", "", "false")
	addScreen("confirm", "", "false")
	addScreen("goodbye", "Clear skies.", "true")

	addConversationTemplate(templateName, template)
end

createPilotTrainerConvoTemplate("imperial_pilot_trainer_convo_template", "imperialPilotTrainerConvoHandler", "I only train members of the Imperial faction. See an Imperial recruiter first.")
createPilotTrainerConvoTemplate("rebel_pilot_trainer_convo_template", "rebelPilotTrainerConvoHandler", "I only train members of the Rebel Alliance. See a Rebel recruiter first.")
createPilotTrainerConvoTemplate("neutral_pilot_trainer_convo_template", "neutralPilotTrainerConvoHandler", "I can't help you.")
