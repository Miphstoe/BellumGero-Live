local SpaceHelpers = require("utils.space_helpers")

-- Direct pilot skill trainers. Teaches any pilot box the player is eligible for, for the
-- normal XP and credit cost. The squadron quest trainers remain the alternative path.
PilotSkillTrainerHandler = conv_handler:new {}

function PilotSkillTrainerHandler:hasPilotFaction(pPlayer)
	return self.groundFaction == nil or CreatureObject(pPlayer):getFaction() == self.groundFaction
end

function PilotSkillTrainerHandler:isOtherPilot(pPlayer)
	local player = CreatureObject(pPlayer)

	return (self.pilotProfession ~= "neutralPilot" and player:isNeutralPilot())
		or (self.pilotProfession ~= "rebelPilot" and player:isRebelPilot())
		or (self.pilotProfession ~= "imperialPilot" and player:isImperialPilot())
end

function PilotSkillTrainerHandler:getNoviceSkill()
	local skills = SpaceHelpers.pilotSkills[self.pilotProfession]

	return skills[#skills]
end

function PilotSkillTrainerHandler:isEnrolled(pPlayer)
	return CreatureObject(pPlayer):hasSkill(self:getNoviceSkill()) and SpaceHelpers:getPlayerSpaceFactionString(pPlayer) ~= ""
end

-- Boxes whose prerequisites are met. With requireXp, only those the player can pay XP for.
function PilotSkillTrainerHandler:getSkillList(pPlayer, requireXp)
	local skillManager = LuaSkillManager()
	local skills = SpaceHelpers.pilotSkills[self.pilotProfession]
	local list = {}

	-- pilotSkills is ordered master first, so walk it backwards
	for i = #skills - 1, 1, -1 do
		if (not CreatureObject(pPlayer):hasSkill(skills[i])) then
			if ((requireXp and skillManager:fulfillsSkillPrerequisitesAndXp(pPlayer, skills[i]))
				or (not requireXp and skillManager:fulfillsSkillPrerequisites(pPlayer, skills[i]))) then
				table.insert(list, skills[i])
			end
		end
	end

	return list
end

function PilotSkillTrainerHandler:getCosts(pPlayer, skillName)
	local pSkill = LuaSkillManager():getSkill(skillName)

	if (pSkill == nil) then
		return nil
	end

	local skill = LuaSkill(pSkill)
	local credits = skill:getMoneyRequired()
	local persuasion = CreatureObject(pPlayer):getSkillMod("force_persuade")

	if (persuasion > 0) then
		credits = math.floor(credits - ((credits * persuasion) / 100))
	end

	return credits, skill:getXpCost()
end

-- Returns true if the box was learned and paid for, otherwise false and a reason
function PilotSkillTrainerHandler:trainSkill(pPlayer, skillName)
	local credits = self:getCosts(pPlayer, skillName)

	if (credits == nil) then
		return false, "I can't teach that right now."
	end

	local cash = CreatureObject(pPlayer):getCashCredits()

	if (cash + CreatureObject(pPlayer):getBankCredits() < credits) then
		return false, "You need " .. credits .. " credits for that training."
	end

	if (not LuaSkillManager():awardSkill(pPlayer, skillName)) then
		return false, "You don't meet the requirements for that yet."
	end

	if (credits <= cash) then
		CreatureObject(pPlayer):subtractCashCredits(credits)
	else
		CreatureObject(pPlayer):subtractCashCredits(cash)
		CreatureObject(pPlayer):subtractBankCredits(credits - cash)
	end

	local message = LuaStringIdChatParameter("@skill_teacher:prose_skill_learned")
	message:setTO("@skl_n:" .. skillName)
	CreatureObject(pPlayer):sendSystemMessage(message:_getObject())
	CreatureObject(pPlayer):playMusicMessage("sound/music_themequest_acc_general.snd")

	return true
end

-- Keeps the pilot tier in step with the highest tier trained (ship AI and quests use it)
function PilotSkillTrainerHandler:syncPilotTier(pPlayer, skillName)
	local pGhost = CreatureObject(pPlayer):getPlayerObject()

	if (pGhost == nil) then
		return
	end

	local tier = 1

	if (string.find(skillName, "_master")) then
		tier = 5
	else
		tier = tonumber(string.match(skillName, "_0(%d)$")) or 1
	end

	while (PlayerObject(pGhost):getPilotTier() < tier) do
		PlayerObject(pGhost):incrementPilotTier()
	end
end

function PilotSkillTrainerHandler:getBlockedScreenID(pPlayer)
	if (not isJtlEnabled()) then
		return "no_jtl"
	elseif (self:isOtherPilot(pPlayer)) then
		return "wrong_pilot"
	elseif (not self:hasPilotFaction(pPlayer)) then
		return "wrong_faction"
	end

	return nil
end

function PilotSkillTrainerHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	local convoTemplate = LuaConversationTemplate(pConvTemplate)
	local blocked = self:getBlockedScreenID(pPlayer)

	if (blocked ~= nil) then
		return convoTemplate:getScreen(blocked)
	elseif (not self:isEnrolled(pPlayer)) then
		return convoTemplate:getScreen("join")
	end

	return convoTemplate:getScreen("skills")
end

function PilotSkillTrainerHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	local screen = LuaConversationScreen(pConvScreen)
	local screenID = screen:getScreenID()

	-- Re-check eligibility on every step, the player may have changed since the conversation began
	local blocked = self:getBlockedScreenID(pPlayer)

	if (blocked ~= nil and blocked ~= screenID) then
		local convoTemplate = LuaConversationTemplate(pConvTemplate)

		return convoTemplate:getScreen(blocked)
	end

	local pClonedScreen = screen:cloneScreen()
	local conversation = LuaConversationScreen(pClonedScreen)
	local playerID = SceneObject(pPlayer):getObjectID()
	local pickKey = playerID .. ":pilotTrainerPick"

	if (screenID == "join") then
		local text = "Choose the squadron you will fly for."

		if (not CreatureObject(pPlayer):hasSkill(self:getNoviceSkill())) then
			local credits = self:getCosts(pPlayer, self:getNoviceSkill())
			text = "I can sign you up as a pilot for " .. credits .. " credits. " .. text
		end

		conversation:setCustomDialogText(text)

		for i = 1, #self.squadrons, 1 do
			conversation:addOption(self.squadrons[i].name, "squadron_" .. i)
		end

		conversation:addOption("Not right now.", "goodbye")
	elseif (string.match(screenID, "^squadron_%d$")) then
		local squadron = self.squadrons[tonumber(string.match(screenID, "%d$"))]
		local noviceSkill = self:getNoviceSkill()

		if (not self:isEnrolled(pPlayer)) then
			if (not CreatureObject(pPlayer):hasSkill(noviceSkill)) then
				local success, reason = self:trainSkill(pPlayer, noviceSkill)

				if (not success) then
					conversation:setCustomDialogText(reason)
					conversation:setStopConversation(true)
					return pClonedScreen
				end
			end

			SpaceHelpers:setSquadronType(pPlayer, squadron.const)
			self:syncPilotTier(pPlayer, noviceSkill)

			if (not SpaceHelpers:hasCertifiedShip(pPlayer, true)) then
				grantStarterShip(pPlayer, self.starterShip)
			end
		end

		conversation:setCustomDialogText("Welcome aboard. Come back whenever you have the experience for more training.")
		conversation:addOption("What can I learn now?", "skills")
		conversation:addOption("Goodbye.", "goodbye")
	elseif (screenID == "skills") then
		deleteData(pickKey)

		if (not self:isEnrolled(pPlayer)) then
			return pClonedScreen
		end

		local skills = self:getSkillList(pPlayer, true)

		if (#skills > 0) then
			conversation:setCustomDialogText("What would you like to learn?")

			for i = 1, #skills, 1 do
				local credits, xp = self:getCosts(pPlayer, skills[i])
				conversation:addOption(getStringId("@skl_n:" .. skills[i]) .. " (" .. xp .. " XP, " .. credits .. " credits)", "learn")
			end
		else
			local upcoming = self:getSkillList(pPlayer, false)

			if (#upcoming == 0) then
				conversation:setCustomDialogText("There is nothing more I can teach you, pilot.")
			else
				local text = "You don't have enough space combat experience yet. Next available:"

				for i = 1, #upcoming, 1 do
					local credits, xp = self:getCosts(pPlayer, upcoming[i])
					text = text .. "\n" .. getStringId("@skl_n:" .. upcoming[i]) .. " - " .. xp .. " XP, " .. credits .. " credits"
				end

				conversation:setCustomDialogText(text)
			end
		end

		conversation:addOption("Nothing for now.", "goodbye")
	elseif (screenID == "learn") then
		local skillName = self:getSkillList(pPlayer, true)[selectedOption + 1]

		if (not self:isEnrolled(pPlayer) or skillName == nil) then
			conversation:setCustomDialogText("Let's go over that again.")
			conversation:addOption("Show me the training list.", "skills")
			return pClonedScreen
		end

		local credits, xp = self:getCosts(pPlayer, skillName)
		local skillList = SpaceHelpers.pilotSkills[self.pilotProfession]

		for i = 1, #skillList, 1 do
			if (skillList[i] == skillName) then
				writeData(pickKey, i)
			end
		end

		conversation:setCustomDialogText("Train " .. getStringId("@skl_n:" .. skillName) .. " for " .. xp .. " XP and " .. credits .. " credits?")
		conversation:addOption("Yes.", "confirm")
		conversation:addOption("No.", "skills")
	elseif (screenID == "confirm") then
		local skillName = SpaceHelpers.pilotSkills[self.pilotProfession][readData(pickKey)]
		deleteData(pickKey)

		local success, reason = false, "Let's go over that again."

		if (self:isEnrolled(pPlayer) and skillName ~= nil and not CreatureObject(pPlayer):hasSkill(skillName)) then
			success, reason = self:trainSkill(pPlayer, skillName)
		end

		if (success) then
			self:syncPilotTier(pPlayer, skillName)
			conversation:setCustomDialogText("Training complete. Fly safe.")
		else
			conversation:setCustomDialogText(reason)
		end

		conversation:addOption("Show me the training list.", "skills")
		conversation:addOption("Goodbye.", "goodbye")
	end

	return pClonedScreen
end

imperialPilotTrainerConvoHandler = PilotSkillTrainerHandler:new {
	pilotProfession = "imperialPilot",
	groundFaction = FACTIONIMPERIAL,
	starterShip = "imperial",
	squadrons = {
		{ name = "Black Epsilon Squadron", const = BLACK_EPSILON_SQUADRON },
		{ name = "Storm Squadron", const = STORM_SQUADRON },
		{ name = "Imperial Inquisition", const = INQUISITION_SQUADRON },
	},
}

rebelPilotTrainerConvoHandler = PilotSkillTrainerHandler:new {
	pilotProfession = "rebelPilot",
	groundFaction = FACTIONREBEL,
	starterShip = "rebel",
	squadrons = {
		{ name = "Havoc Squadron", const = HAVOC_SQUADRON },
		{ name = "Vortex Squadron", const = VORTEX_SQUADRON },
		{ name = "Crimson Phoenix Squadron", const = CRIMSON_PHOENIX_SQUADRON },
	},
}

neutralPilotTrainerConvoHandler = PilotSkillTrainerHandler:new {
	pilotProfession = "neutralPilot",
	starterShip = "neutral",
	squadrons = {
		{ name = "CorSec", const = CORSEC_SQUADRON },
		{ name = "Royal Security Forces (Naboo)", const = RSF_SQUADRON },
		{ name = "Smuggler's Alliance", const = SMUGGLER_SQUADRON },
	},
}

return PilotSkillTrainerHandler
