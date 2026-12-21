local Logger = require("utils.logger")
require("utils.helpers")

SpacestationYavin4ConvoHandler = conv_handler:new {}

function SpacestationYavin4ConvoHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	if (pPlayer == nil or pNpc == nil or pConvTemplate == nil) then
		return
	end

	local convoTemplate = LuaConversationTemplate(pConvTemplate)

	local pShip = SceneObject(pPlayer):getRootParent()

	if (pShip == nil or not SceneObject(pShip):isShipObject()) then
		return
	end

	if (not SceneObject(pShip):checkInConversationRange(pNpc)) then
		return convoTemplate:getScreen("out_of_range")
	end

	return convoTemplate:getScreen("spacestation_yavin4_greeting")
end

function SpacestationYavin4ConvoHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	if (pPlayer == nil or pConvScreen == nil) then
		return
	end

	local screen = LuaConversationScreen(pConvScreen)
	local screenID = screen:getScreenID()

	local pScreenClone = screen:cloneScreen()
	local pClonedConvo = LuaConversationScreen(pScreenClone)

	pClonedConvo:setDialogTextTU(CreatureObject(pPlayer):getFirstName())

	local pShip = SceneObject(pPlayer):getRootParent()

	if (pShip == nil or not SceneObject(pShip):isShipObject()) then
		return
	end

	-- Offer ship repair service when the player is authorized and in range
	if (screenID == "spacestation_yavin4_greeting" and SpaceStationScreenPlay:canRequestRepair(pPlayer, pShip, pNpc)) then
		pClonedConvo:addOption("Request ship repairs", "spacestation_yavin4_repair")
	end

	-- Handle Landing
	if (screenID == "spacestation_yavin4_land_mining_land") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "yavin4_mining")
	elseif (screenID == "spacestation_yavin4_land_labor_land") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "labor")
	elseif (screenID == "spacestation_yavin4_land_imperial_land") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "yavin4_imperial")
	end

	-- Handle Repair Options
	if (screenID == "spacestation_yavin4_repair") then
		SpaceStationScreenPlay:handleRepairRequestScreen(pPlayer, pShip, pNpc, pClonedConvo, "spacestation_yavin4_repair_deny")
	end

	-- Handle Repair Authorization
	if (screenID == "accept_repair_full") then
		SpaceStationScreenPlay:handleRepairAuthorize(pPlayer, pShip, pNpc, pClonedConvo, "spacestation_yavin4_repair_deny")
	end

	return pScreenClone
end
