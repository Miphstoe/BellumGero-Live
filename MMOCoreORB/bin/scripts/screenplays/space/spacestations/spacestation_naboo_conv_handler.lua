local Logger = require("utils.logger")
require("utils.helpers")

SpacestationNabooConvoHandler = conv_handler:new {}

function SpacestationNabooConvoHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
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


	return convoTemplate:getScreen("spacestation_naboo_greeting")
end

function SpacestationNabooConvoHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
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
	if (screenID == "spacestation_naboo_greeting" and SpaceStationScreenPlay:canRequestRepair(pPlayer, pShip, pNpc)) then
		pClonedConvo:addOption("Request ship repairs", "spacestation_naboo_repair")
	end

	if (screenID == "spacestation_naboo_land_theed_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "theed")
	elseif (screenID == "spacestation_naboo_land_kaadara_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "kaadara")
	elseif (screenID == "spacestation_naboo_land_keren_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "keren")
	elseif (screenID == "spacestation_naboo_land_moenia_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "moenia")
	end

	-- Handle Repair Options
	if (screenID == "spacestation_naboo_repair") then
		SpaceStationScreenPlay:handleRepairRequestScreen(pPlayer, pShip, pNpc, pClonedConvo, "spacestation_naboo_repair_deny")
	end

	-- Handle Repair Authorization
	if (screenID == "accept_repair_full") then
		SpaceStationScreenPlay:handleRepairAuthorize(pPlayer, pShip, pNpc, pClonedConvo, "spacestation_naboo_repair_deny")
	end

	return pScreenClone
end
