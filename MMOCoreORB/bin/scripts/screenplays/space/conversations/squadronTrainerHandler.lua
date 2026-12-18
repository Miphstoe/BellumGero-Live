local SpaceHelpers = require("utils.space_helpers")

SquadronTrainerHandler = conv_handler:new {}

function SquadronTrainerHandler:isQuestComplete(pPlayer, quest)
	if (quest == nil) then
		return true
	end

	if (not SpaceHelpers:isSpaceQuestComplete(pPlayer, quest.type, quest.name)) then
		return false
	end

	if (quest.side ~= nil and not SpaceHelpers:isSpaceQuestComplete(pPlayer, quest.side.type, quest.side.name)) then
		return false
	end

	return true
end

function SquadronTrainerHandler:isQuestActive(pPlayer, quest)
	if (quest == nil) then
		return false
	end

	if (SpaceHelpers:isSpaceQuestActive(pPlayer, quest.type, quest.name)) then
		return true
	end

	if (quest.side ~= nil and SpaceHelpers:isSpaceQuestActive(pPlayer, quest.side.type, quest.side.name)) then
		return true
	end

	return false
end

function SquadronTrainerHandler:isCorrectProfession(pPlayer)
	local skill = self.pilotSkill

	if (skill == "neutral") then
		return SpaceHelpers:isNeutralPilot(pPlayer)
	elseif (skill == "rebel_navy") then
		return SpaceHelpers:isRebelPilot(pPlayer)
	elseif (skill == "imperial_navy") then
		return SpaceHelpers:isImperialPilot(pPlayer)
	end

	return false
end

function SquadronTrainerHandler:isAnyOtherProfessionPilot(pPlayer)
	local skill = self.pilotSkill

	if (skill == "neutral") then
		return SpaceHelpers:isRebelPilot(pPlayer) or SpaceHelpers:isImperialPilot(pPlayer)
	elseif (skill == "rebel_navy") then
		return SpaceHelpers:isNeutralPilot(pPlayer) or SpaceHelpers:isImperialPilot(pPlayer)
	elseif (skill == "imperial_navy") then
		return SpaceHelpers:isNeutralPilot(pPlayer) or SpaceHelpers:isRebelPilot(pPlayer)
	end

	return false
end

function SquadronTrainerHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	local convoTemplate = LuaConversationTemplate(pConvTemplate)

	if (not isJtlEnabled()) then
		return convoTemplate:getScreen("no_jtl")
	end

	local faction = CreatureObject(pPlayer):getFaction()
	local playerID = CreatureObject(pPlayer):getObjectID()

	if (self:isAnyOtherProfessionPilot(pPlayer)) then
		return convoTemplate:getScreen("wrong_pilot")
	end

	local isCorrectProfession = self:isCorrectProfession(pPlayer)

	if (isCorrectProfession) then
		if (self.groundFaction ~= nil and faction ~= self.groundFaction) then
			return convoTemplate:getScreen("wrong_pilot")
		end

		local squadronCheck = SpaceHelpers[self.squadronCheck]

		if (not squadronCheck(SpaceHelpers, pPlayer)) then
			return convoTemplate:getScreen("wrong_pilot")
		end
	else
		if (self.groundFaction ~= nil and faction ~= self.groundFaction) then
			return convoTemplate:getScreen("wrong_pilot")
		end

		return convoTemplate:getScreen("recruitment")
	end

	-- Player destroyed their ship control device; grant a starter ship
	if (not SpaceHelpers:hasCertifiedShip(pPlayer, true)) then
		grantStarterShip(pPlayer, self.starterShip)
	end

	local q1 = self.q1
	local q2 = self.q2
	local q3 = self.q3
	local q4 = self.q4

	local q1Started = self:isQuestActive(pPlayer, q1)
	local q2Started = self:isQuestActive(pPlayer, q2)
	local q3Started = self:isQuestActive(pPlayer, q3)
	local q4Started = self:isQuestActive(pPlayer, q4)

	local q1Complete = self:isQuestComplete(pPlayer, q1)
	local q2Complete = self:isQuestComplete(pPlayer, q2)
	local q3Complete = self:isQuestComplete(pPlayer, q3)
	local q4Complete = self:isQuestComplete(pPlayer, q4)

	local destroyDutyStarted = SpaceHelpers:isSpaceQuestActive(pPlayer, self.dutyDestroy.type, self.dutyDestroy.name)
	local escortDutyStarted = SpaceHelpers:isSpaceQuestActive(pPlayer, self.dutyEscort.type, self.dutyEscort.name)
	local destroyDutyComplete = SpaceHelpers:isSpaceQuestComplete(pPlayer, self.dutyDestroy.type, self.dutyDestroy.name)
	local escortDutyComplete = SpaceHelpers:isSpaceQuestComplete(pPlayer, self.dutyEscort.type, self.dutyEscort.name)

	-- Player has an active quest
	if ((q1Started and not q1Complete) or (q2Started and not q2Complete) or (q3Started and not q3Complete) or (q4Started and not q4Complete)
		or (destroyDutyStarted and not destroyDutyComplete) or (escortDutyStarted and not escortDutyComplete)) then
		return convoTemplate:getScreen("has_mission")
	-- Check if players have all the tier1 skill boxes, send them to next trainer.
	elseif (SpaceHelpers:hasCompletedPilotTier(pPlayer, self.pilotSkill, 1)) then
		return convoTemplate:getScreen("completed_tier")
	-- Player is in the squadron and has at least one of the Tier1 skill boxes
	elseif (SpaceHelpers:hasPilotTierSkill(pPlayer, self.pilotSkill, 1)) then
		if (SpaceHelpers:hasExperienceForTraining(pPlayer, 1)) then
			return convoTemplate:getScreen("more_training")
		else
			CreatureObject(pPlayer):doAnimation("salute1")
			return convoTemplate:getScreen("duty_missions")
		end
	-- Player has finished 4 and has received the reward, but needs to accept training of first pilot skill
	elseif (q4Complete and getQuestStatus(playerID .. q4.name .. ":reward") == "1") then
		return convoTemplate:getScreen("what_now")
	-- Player has completed quest 4 and needs reward
	elseif (q4Complete and getQuestStatus(playerID .. q4.name .. ":reward") ~= "1") then
		setQuestStatus(playerID .. q4.name .. ":reward", 1)
		q4.obj:rewardPlayer(pPlayer)
		return convoTemplate:getScreen("what_now")
	-- Player has finished 3, has received the reward and needs to start quest 4
	elseif (q3Complete and not q4Started and getQuestStatus(playerID .. q3.name .. ":reward") == "1") then
		return convoTemplate:getScreen("excellent_work")
	-- Player has completed quest 3 and needs reward
	elseif (q3Complete and getQuestStatus(playerID .. q3.name .. ":reward") ~= "1") then
		setQuestStatus(playerID .. q3.name .. ":reward", 1)
		q3.obj:rewardPlayer(pPlayer)
		return convoTemplate:getScreen("excellent_work")
	-- Player has finished 2, has received the reward and needs to start quest 3
	elseif (q2Complete and not q3Started and getQuestStatus(playerID .. q2.name .. ":reward") == "1") then
		return convoTemplate:getScreen("excellent_work")
	-- Player has completed quest 2 and needs reward
	elseif (q2Complete and getQuestStatus(playerID .. q2.name .. ":reward") ~= "1") then
		setQuestStatus(playerID .. q2.name .. ":reward", 1)
		q2.obj:rewardPlayer(pPlayer)
		return convoTemplate:getScreen("excellent_work")
	-- Player has finished quest 1, has received the reward and needs to start quest 2
	elseif (q1Complete and not q2Started and getQuestStatus(playerID .. q1.name .. ":reward") == "1") then
		return convoTemplate:getScreen("excellent_work")
	-- Player has finished quest 1 and needs reward
	elseif (q1Complete and getQuestStatus(playerID .. q1.name .. ":reward") ~= "1") then
		setQuestStatus(playerID .. q1.name .. ":reward", 1)
		q1.obj:rewardPlayer(pPlayer)
		return convoTemplate:getScreen("excellent_work")
	end

	return convoTemplate:getScreen("offer_quest")
end

function SquadronTrainerHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	if (pPlayer == nil or pConvScreen == nil) then
		return
	end

	local screen = LuaConversationScreen(pConvScreen)
	local screenID = screen:getScreenID()

	local pClonedScreen = screen:cloneScreen()
	local clonedConversation = LuaConversationScreen(pClonedScreen)

	-- Handle additional training
	if (screenID == "more_training") then
		local skillManager = LuaSkillManager()
		local prefix = self.skillPrefix

		if (not CreatureObject(pPlayer):hasSkill(prefix .. "starships_01") and skillManager:fulfillsSkillPrerequisitesAndXp(pPlayer, prefix .. "starships_01")) then
			clonedConversation:addOption("@conversation/corellia_privateer_trainer:s_c06c7aa9", "train_player_fighters")
		end
		if (not CreatureObject(pPlayer):hasSkill(prefix .. "weapons_01") and skillManager:fulfillsSkillPrerequisitesAndXp(pPlayer, prefix .. "weapons_01")) then
			clonedConversation:addOption("@conversation/corellia_privateer_trainer:s_d1431f95", "train_player_component")
		end
		if (not CreatureObject(pPlayer):hasSkill(prefix .. "procedures_01") and skillManager:fulfillsSkillPrerequisitesAndXp(pPlayer, prefix .. "procedures_01")) then
			clonedConversation:addOption("@conversation/corellia_privateer_trainer:s_8523e1fc", "train_player_basics")
		end
		if (not CreatureObject(pPlayer):hasSkill(prefix .. "droid_01") and skillManager:fulfillsSkillPrerequisitesAndXp(pPlayer, prefix .. "droid_01")) then
			clonedConversation:addOption("@conversation/corellia_privateer_trainer:s_b7fc5e5d", "train_player_droid")
		end
	-- Handle Skill box granting
	elseif (string.find(screenID, "train_player_")) then
		local skillManager = LuaSkillManager()
		local deductExperience = (string.find(screenID, "_free") == nil)
		local cleanID = string.gsub(screenID, "_free", "")
		local prefix = self.skillPrefix
		local skillName = ""

		if (cleanID == "train_player_droid") then
			skillName = prefix .. "droid_01"
		elseif (cleanID == "train_player_basics") then
			skillName = prefix .. "procedures_01"
		elseif (cleanID == "train_player_fighters") then
			skillName = prefix .. "starships_01"
		elseif (cleanID == "train_player_component") then
			skillName = prefix .. "weapons_01"
		end

		if (skillName ~= "" and (not deductExperience or skillManager:fulfillsSkillPrerequisitesAndXp(pPlayer, skillName))) then
			SpaceHelpers:grantSpaceSkill(pPlayer, skillName, deductExperience)
		end

		return pClonedScreen
	elseif (screenID == "destroy_duty") then
		self.dutyDestroy.obj:startQuest(pPlayer, pNpc)
	elseif (screenID == "escort_duty") then
		self.dutyEscort.obj:startQuest(pPlayer, pNpc)
	elseif (screenID == "join_accept") then
		CreatureObject(pPlayer):doAnimation("nod_head_once")
		CreatureObject(pNpc):doAnimation("point_to_self")

		if (not SpaceHelpers:isPilot(pPlayer)) then
			SpaceHelpers:grantNovicePilot(pPlayer, self.pilotProfession)
		end

		SpaceHelpers:setSquadronType(pPlayer, self.squadronConst)

		local pGhost = CreatureObject(pPlayer):getPlayerObject()

		if (pGhost ~= nil and not SpaceHelpers:hasPilotTierSkill(pPlayer, self.pilotSkill, 1)) then
			PlayerObject(pGhost):incrementPilotTier()
		end

		if (not SpaceHelpers:hasCertifiedShip(pPlayer, true)) then
			grantStarterShip(pPlayer, self.starterShip)
		end
	elseif (screenID == "no_ship") then
		if (not SpaceHelpers:hasCertifiedShip(pPlayer, true)) then
			grantStarterShip(pPlayer, self.starterShip)
		end
	elseif (screenID == "offer_quest") then
		local q1 = self.q1
		local q2 = self.q2
		local q3 = self.q3
		local q4 = self.q4

		if (self:isQuestComplete(pPlayer, q3) and not self:isQuestComplete(pPlayer, q4)) then
			q4.obj:startQuest(pPlayer, pNpc)
		elseif (self:isQuestComplete(pPlayer, q2) and not self:isQuestComplete(pPlayer, q3)) then
			q3.obj:startQuest(pPlayer, pNpc)
		elseif (self:isQuestComplete(pPlayer, q1) and not self:isQuestComplete(pPlayer, q2)) then
			q2.obj:startQuest(pPlayer, pNpc)
		elseif (not self:isQuestComplete(pPlayer, q1)) then
			q1.obj:startQuest(pPlayer, pNpc)
		end
	elseif (screenID == "what_missions") then
		CreatureObject(pNpc):doAnimation("explain")
	end

	return pClonedScreen
end

return SquadronTrainerHandler
