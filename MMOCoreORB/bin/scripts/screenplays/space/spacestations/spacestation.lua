SpaceStationScreenPlay = ScreenPlay:new {
	numberOfActs = 1,

	screenplayName = "SpaceStationScreenPlay",

	DEBUG_STATION_REPAIR = false,

	REPAIR_QUOTE_KEY_PREFIX = "SpaceStationRepairQuote:",

	travelPoints = {
		coronet = {"corellia", -66, 28, -4705},
		kor_vella = {"corellia", -3155, 31, 2880},
		doaba_guerfel = {"corellia", 3349, 308, 5598},
		tyrena = {"corellia", -5001, 21, -2228},
		dantooine_mining = {"dantooine", -640, 3, 2505},
		agro = {"dantooine", 1575, 4, -6420},
		dantooine_imperial = {"dantooine", -4205, 3, -2350},
		abandoned_rebel = {"dantooine", -6792, 46, 5575},
		trade = {"dathomir", 620, 7, 3090},
		science = {"dathomir", -50, 18, -1580},
		research = {"endor", 3200, 24, -3470},
		smuggler = {"endor", -950, 73, 1550},
		nym = {"lok", 480, 9, 5510},
		theed = {"naboo", -4860, 6, 4165},
		kaadara = {"naboo", 5280, -192, 6688},
		keren = {"naboo", 1370, 13, 2750},
		moenia = {"naboo", 4730, 4.2, -4678},
		narmle = {"rori", -5372, 80, -2191},
		restuss = {"rori", 5341, 80, 5735},
		dearic = {"talus", 265, 6, -2950},
		nashal = {"talus", 4452, 2, 5355},
		talus_imperial = {"talus", -2215, 20, 2305},
		bestine = {"tatooine", -1360, 12, -3600},
		eisley = {"tatooine", 3600, 5, -4785},
		espa = {"tatooine", -2835, 5, 2105},
		entha = {"tatooine", 1265, 7, 3065},
		yavin4_mining = {"yavin4", -267, 35, 4896},
		labor = {"yavin4", -6921, 73, -5726},
		yavin4_imperial = {"yavin4", 4054, 37, -6216},
	},
}

function SpaceStationScreenPlay:landShip(pPlayer, destination)
	if (pPlayer == nil or destination == nil) then
		return
	end

	local pShip = SceneObject(pPlayer):getRootParent()

	if (pShip == nil or not SceneObject(pShip):isShipObject()) then
		return
	end

	local destinationTable = self.travelPoints
	local destinationInfo = destinationTable[destination]

	-- Check if zone is disabled
	if (not isZoneEnabled(destinationInfo[1])) then
		CreatureObject(pPlayer):sendSystemMessage("You cannot land on this planet at this time.")
		return
	end

	local ownerID = ShipObject(pShip):getOwnerID()

	-- Player is the pilot of the ship or the owner
	if (CreatureObject(pPlayer):isPilotingShip() or SceneObject(pPlayer):getObjectID() == ownerID) then
		ShipObject(pShip):storeShip(pPlayer, destinationInfo[1], destinationInfo[2], destinationInfo[3], destinationInfo[4])
	else
		-- Players onboard a pob can /comm a nearby station and be transported to the ground
		SceneObject(pPlayer):switchZone(destinationInfo[1], destinationInfo[2], destinationInfo[3], destinationInfo[4], 0)
	end
end

-------------------------------------------------------------------------------
-- Space Station Ship Repair Service
-------------------------------------------------------------------------------

function SpaceStationScreenPlay:getRepairSettings()
	if (getSpaceStationRepairConfig ~= nil) then
		local cfg = getSpaceStationRepairConfig()
		if (cfg ~= nil) then
			return cfg
		end
	end

	-- Fail closed if the config function is unavailable.
	return {
		Enabled = false,
		MinimumRepairCost = 10,
		MaximumRepairCost = 100000,
		RequireOutOfCombat = true,
		CombatLockoutSeconds = 30,
		RepairCooldownSeconds = 10,
		QuoteExpirationSeconds = 30,
		AllowCashPayment = true,
		AllowBankPayment = true,
		AllowCombinedPayment = true,
		RepairChassis = true,
		RepairArmor = true,
		RepairComponents = true,
		LogTransactions = true,
	}
end

local function formatPercent(value)
	local text = string.format("%.2f", value)
	if (string.find(text, "%.")) then
		text = string.gsub(text, "0+$", "")
		text = string.gsub(text, "%.$", "")
	end
	return text
end

local function formatCredits(value)
	local text = tostring(math.floor(value))
	local formatted
	repeat
		formatted, _ = string.gsub(text, "^(-?%d+)(%d%d%d)", "%1,%2")
		if (formatted ~= text) then
			text = formatted
		end
	until formatted == text
	return text
end

function SpaceStationScreenPlay:getDamagePercent(pShip)
	local percent = ShipObject(pShip):getRepairableDamagePercent()

	if (percent == nil) then
		return 0
	end

	-- NaN check
	if (percent ~= percent) then
		return 0
	end

	if (percent < 0) then
		percent = 0
	elseif (percent > 100) then
		percent = 100
	end

	return percent
end

function SpaceStationScreenPlay:calculateRepairCost(percent, settings)
	if (percent == nil or percent <= 0) then
		return 0
	end

	if (percent > 100) then
		percent = 100
	end

	local cost = math.floor((percent / 100.0) * settings.MaximumRepairCost + 0.5)

	if (cost < settings.MinimumRepairCost) then
		cost = settings.MinimumRepairCost
	end

	if (cost > settings.MaximumRepairCost) then
		cost = settings.MaximumRepairCost
	end

	return cost
end

function SpaceStationScreenPlay:isAuthorizedPilot(pPlayer, pShip)
	if (pPlayer == nil or pShip == nil) then
		return false
	end

	local playerID = SceneObject(pPlayer):getObjectID()
	local pilotID = ShipObject(pShip):getPilotID()

	if (pilotID == nil or pilotID == 0 or pilotID ~= playerID) then
		return false
	end

	return CreatureObject(pPlayer):isPilotingShip()
end

function SpaceStationScreenPlay:isStationInRange(pPlayer, pShip, pNpc)
	if (pNpc == nil) then
		return false
	end

	local shipZone = SceneObject(pShip):getZoneName()
	local stationZone = SceneObject(pNpc):getZoneName()

	if (shipZone == nil or stationZone == nil or shipZone ~= stationZone) then
		return false
	end

	return SceneObject(pShip):checkInConversationRange(pNpc)
end

function SpaceStationScreenPlay:getRepairBlockReason(pPlayer, pShip, pNpc, settings)
	if (not self:isAuthorizedPilot(pPlayer, pShip)) then
		return "Only the pilot of this starship can request repairs."
	end

	if (not self:isStationInRange(pPlayer, pShip, pNpc)) then
		return "You are no longer in communication range with the space station."
	end

	if (ShipObject(pShip):isHyperspacing()) then
		return "Repairs cannot be requested while hyperspacing."
	end

	local now = getTimestampMilli()

	if (settings.RequireOutOfCombat) then
		local lastDamage = ShipObject(pShip):getLastDamageReceivedMili()

		if (lastDamage ~= nil and lastDamage > 0 and now >= lastDamage and (now - lastDamage) < (settings.CombatLockoutSeconds * 1000)) then
			return "Repairs are unavailable while your starship is in combat. Please wait a moment and try again."
		end
	end

	local lastRepair = ShipObject(pShip):getLastStationRepairMili()

	if (lastRepair ~= nil and lastRepair > 0 and now >= lastRepair and (now - lastRepair) < (settings.RepairCooldownSeconds * 1000)) then
		return "Repair services are on cooldown. Please wait a moment and try again."
	end

	return nil
end

function SpaceStationScreenPlay:getQuoteKey(pPlayer)
	return self.REPAIR_QUOTE_KEY_PREFIX .. tostring(SceneObject(pPlayer):getObjectID())
end

function SpaceStationScreenPlay:saveQuote(pPlayer, pShip, pNpc, cost, settings)
	local expires = getTimestampMilli() + (settings.QuoteExpirationSeconds * 1000)
	local data = tostring(SceneObject(pShip):getObjectID()) .. "|" .. tostring(SceneObject(pNpc):getObjectID()) .. "|" .. tostring(cost) .. "|" .. tostring(expires)

	writeStringSharedMemory(self:getQuoteKey(pPlayer), data)
end

function SpaceStationScreenPlay:clearQuote(pPlayer)
	deleteStringSharedMemory(self:getQuoteKey(pPlayer))
end

function SpaceStationScreenPlay:readQuote(pPlayer)
	local data = readStringSharedMemory(self:getQuoteKey(pPlayer))

	if (data == nil or data == "") then
		return nil
	end

	local shipID, stationID, cost, expires = string.match(data, "^([^|]+)|([^|]+)|([^|]+)|([^|]+)$")

	if (shipID == nil or stationID == nil or cost == nil or expires == nil) then
		return nil
	end

	return {
		shipID = shipID,
		stationID = stationID,
		cost = tonumber(cost),
		expires = tonumber(expires),
	}
end

function SpaceStationScreenPlay:buildQuoteText(pShip, percent, cost)
	local shipName = ShipObject(pShip):getShipName()

	if (shipName == nil or shipName == "") then
		shipName = SceneObject(pShip):getObjectName()
	end

	return "Space Station Repair Services\n\n" ..
		"Our technicians have completed an assessment of your starship.\n\n" ..
		"Ship: " .. tostring(shipName) .. "\n\n" ..
		"Overall damage: " .. formatPercent(percent) .. "%\n\n" ..
		"Total repair cost: " .. formatCredits(cost) .. " credits\n\n" ..
		"Would you like to authorize repairs?"
end

function SpaceStationScreenPlay:showTerminalMessage(pClonedConvo, message)
	if (pClonedConvo == nil) then
		return
	end

	pClonedConvo:removeAllOptions()
	pClonedConvo:setCustomDialogText(message)
	pClonedConvo:setStopConversation(true)
end

function SpaceStationScreenPlay:canRequestRepair(pPlayer, pShip, pNpc)
	if (pPlayer == nil or pShip == nil or pNpc == nil) then
		return false
	end

	local settings = self:getRepairSettings()

	if (not settings.Enabled) then
		return false
	end

	if (not self:isAuthorizedPilot(pPlayer, pShip)) then
		return false
	end

	return self:isStationInRange(pPlayer, pShip, pNpc)
end

function SpaceStationScreenPlay:populateRepairQuoteScreen(pPlayer, pShip, pNpc, pClonedConvo, denyScreenID)
	local settings = self:getRepairSettings()

	pClonedConvo:removeAllOptions()
	pClonedConvo:setStopConversation(false)

	if (not settings.Enabled) then
		self:showTerminalMessage(pClonedConvo, "Space station repair services are currently unavailable.")
		return
	end

	local blockReason = self:getRepairBlockReason(pPlayer, pShip, pNpc, settings)

	if (blockReason ~= nil) then
		self:showTerminalMessage(pClonedConvo, blockReason)
		return
	end

	local percent = self:getDamagePercent(pShip)

	if (percent <= 0) then
		self:clearQuote(pPlayer)
		pClonedConvo:setCustomDialogText("Your starship is currently in excellent condition and does not require repairs.")
		pClonedConvo:addOption("Cancel repairs.", denyScreenID)
		return
	end

	local cost = self:calculateRepairCost(percent, settings)
	self:saveQuote(pPlayer, pShip, pNpc, cost, settings)

	pClonedConvo:setCustomDialogText(self:buildQuoteText(pShip, percent, cost))
	pClonedConvo:addOption("Authorize repairs.", "accept_repair_full")
	pClonedConvo:addOption("Cancel repairs.", denyScreenID)
end

function SpaceStationScreenPlay:handleRepairRequestScreen(pPlayer, pShip, pNpc, pClonedConvo, denyScreenID)
	if (pPlayer == nil or pShip == nil or pClonedConvo == nil) then
		return
	end

	self:populateRepairQuoteScreen(pPlayer, pShip, pNpc, pClonedConvo, denyScreenID)
end

function SpaceStationScreenPlay:handleRepairAuthorize(pPlayer, pShip, pNpc, pClonedConvo, denyScreenID)
	if (pPlayer == nil or pShip == nil or pClonedConvo == nil) then
		return
	end

	local settings = self:getRepairSettings()

	if (not settings.Enabled) then
		self:showTerminalMessage(pClonedConvo, "Space station repair services are currently unavailable.")
		return
	end

	local blockReason = self:getRepairBlockReason(pPlayer, pShip, pNpc, settings)

	if (blockReason ~= nil) then
		self:clearQuote(pPlayer)
		self:showTerminalMessage(pClonedConvo, blockReason)
		return
	end

	local now = getTimestampMilli()
	local quote = self:readQuote(pPlayer)
	local shipID = tostring(SceneObject(pShip):getObjectID())
	local stationID = tostring(SceneObject(pNpc):getObjectID())

	if (quote == nil or quote.shipID ~= shipID or quote.stationID ~= stationID or quote.cost == nil or quote.expires == nil or now > quote.expires) then
		-- Missing, stale, or expired quote: present a fresh confirmation.
		self:populateRepairQuoteScreen(pPlayer, pShip, pNpc, pClonedConvo, denyScreenID)
		return
	end

	local percent = self:getDamagePercent(pShip)

	if (percent <= 0) then
		self:clearQuote(pPlayer)
		self:showTerminalMessage(pClonedConvo, "Your starship is currently in excellent condition and does not require repairs.")
		return
	end

	local cost = self:calculateRepairCost(percent, settings)

	if (cost ~= quote.cost) then
		-- The estimate changed since the player confirmed it. Ask again.
		self:populateRepairQuoteScreen(pPlayer, pShip, pNpc, pClonedConvo, denyScreenID)
		return
	end

	local result = ShipObject(pShip):performSpaceStationRepair(pPlayer, pNpc, cost)

	if (result == 0) then
		self:clearQuote(pPlayer)
		pClonedConvo:removeAllOptions()
		pClonedConvo:setCustomDialogText("Repairs have been completed successfully. Your starship is ready to return to service.\n\nTotal credits charged: " .. formatCredits(cost) .. " credits.")
		pClonedConvo:setStopConversation(true)
	elseif (result == 8) then
		-- Server recomputed a different cost. Present a fresh confirmation.
		self:populateRepairQuoteScreen(pPlayer, pShip, pNpc, pClonedConvo, denyScreenID)
	elseif (result == 7) then
		self:clearQuote(pPlayer)
		self:showTerminalMessage(pClonedConvo, "You do not have sufficient credits to complete the requested repairs.")
	elseif (result == 4) then
		self:clearQuote(pPlayer)
		self:showTerminalMessage(pClonedConvo, "Repairs are unavailable while your starship is in combat. Please wait a moment and try again.")
	elseif (result == 5) then
		self:clearQuote(pPlayer)
		self:showTerminalMessage(pClonedConvo, "Repair services are on cooldown. Please wait a moment and try again.")
	elseif (result == 6) then
		self:clearQuote(pPlayer)
		self:showTerminalMessage(pClonedConvo, "Your starship is currently in excellent condition and does not require repairs.")
	elseif (result == 2) then
		self:clearQuote(pPlayer)
		self:showTerminalMessage(pClonedConvo, "Only the pilot of this starship can request repairs.")
	elseif (result == 3) then
		self:clearQuote(pPlayer)
		self:showTerminalMessage(pClonedConvo, "You are no longer in communication range with the space station.")
	elseif (result == 1) then
		self:clearQuote(pPlayer)
		self:showTerminalMessage(pClonedConvo, "Space station repair services are currently unavailable.")
	elseif (result == 10) then
		self:showTerminalMessage(pClonedConvo, "A repair transaction is already in progress for this starship.")
	else
		self:clearQuote(pPlayer)
		self:showTerminalMessage(pClonedConvo, "Your repair request could not be completed. Please try again.")
	end
end
