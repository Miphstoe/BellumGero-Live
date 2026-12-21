local Logger = require("utils.logger")
require("utils.helpers")

SpacestationTatooineConvoHandler = conv_handler:new {}

function SpacestationTatooineConvoHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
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

	return convoTemplate:getScreen("spacestation_tatooine_greeting")
end

function SpacestationTatooineConvoHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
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
	if (screenID == "spacestation_tatooine_greeting" and SpaceStationScreenPlay:canRequestRepair(pPlayer, pShip, pNpc)) then
		pClonedConvo:addOption("Request ship repairs", "spacestation_tatooine_repair")
	end

	-- Handle Landing
	if (screenID == "spacestation_tatooine_land_bestine_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "bestine")
	elseif (screenID == "spacestation_tatooine_land_eisley_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "eisley")
	elseif (screenID == "spacestation_tatooine_land_espa_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "espa")
	elseif (screenID == "spacestation_tatooine_land_entha_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "entha")
	end

	-- Handle Repair Options
	if (screenID == "spacestation_tatooine_repair") then
		SpaceStationScreenPlay:handleRepairRequestScreen(pPlayer, pShip, pNpc, pClonedConvo, "spacestation_tatooine_repair_deny")
	end

	-- Handle Repair Authorization
	if (screenID == "accept_repair_full") then
		SpaceStationScreenPlay:handleRepairAuthorize(pPlayer, pShip, pNpc, pClonedConvo, "spacestation_tatooine_repair_deny")
	end

	return pScreenClone
end
