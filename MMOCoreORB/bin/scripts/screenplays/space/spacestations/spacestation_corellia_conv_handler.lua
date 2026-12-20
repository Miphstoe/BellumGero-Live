local Logger = require("utils.logger")
require("utils.helpers")

SpacestationCorelliaConvoHandler = conv_handler:new {}

function SpacestationCorelliaConvoHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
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

	return convoTemplate:getScreen("spacestation_corellia_greeting")
end

function SpacestationCorelliaConvoHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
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

	-- Offer repair service only for the authorized pilot in range
	if (screenID == "spacestation_corellia_greeting" and SpaceStationScreenPlay:canRequestRepair(pPlayer, pShip, pNpc)) then
		pClonedConvo:addOption("Request ship repairs", "spacestation_corellia_repair")
	elseif (screenID == "spacestation_corellia_land") then
		if (SpaceHelpers:isCorsecSquadron(pPlayer)) then
			pClonedConvo:addOption("@conversation/station_corellia:s_f6948278", "spacestation_corellia_land_coronet") -- Coronet Starport (Freelance Pilot Trainer).
		else
			pClonedConvo:addOption("@conversation/station_corellia:s_c3399297", "spacestation_corellia_land_coronet") -- Coronet Starport.
		end

		pClonedConvo:addOption("@conversation/station_corellia:s_ccc6f3ed", "spacestation_corellia_land_kor_vella") --Kor Vella Starport.
		pClonedConvo:addOption("@conversation/station_corellia:s_19bf16ff", "spacestation_corellia_land_doaba_guerfel") --Doaba Guerfel Starport.
		pClonedConvo:addOption("@conversation/station_corellia:s_63ccb695", "spacestation_corellia_land_tyrena") --Tyrena Starport.


	-- Handle Landing
	elseif (screenID == "spacestation_corellia_land_coronet_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "coronet")
	elseif (screenID == "spacestation_corellia_land_kor_vella_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "kor_vella")
	elseif (screenID == "spacestation_corellia_land_doaba_guerfel_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "doaba_guerfel")
	elseif (screenID == "spacestation_corellia_land_tyrena_complete") then
		createEvent(3500, "SpaceStationScreenPlay", "landShip", pPlayer, "tyrena")

	-- Handle Repair Options
	elseif (screenID == "spacestation_corellia_repair") then
		SpaceStationScreenPlay:handleRepairRequestScreen(pPlayer, pShip, pNpc, pClonedConvo, "spacestation_corellia_repair_deny")

	-- Handle Repair Authorization
	elseif (screenID == "accept_repair_full") then
		SpaceStationScreenPlay:handleRepairAuthorize(pPlayer, pShip, pNpc, pClonedConvo, "spacestation_corellia_repair_deny")
	end

	return pScreenClone
end
