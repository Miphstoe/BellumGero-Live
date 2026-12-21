-- Faction Experience Exchange conversation handler (shared by the Imperial and Rebel Requisitions Officers).
-- The handler never decides anything about experience, rates or limits: it only opens the C++ exchange for a named list.
-- Faction, distance, balances, limits and city/public rules are all validated server side in FactionXPExchangeManager.

RequisitionsOfficerConvoHandler = conv_handler:new {}

function RequisitionsOfficerConvoHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	local convoTemplate = LuaConversationTemplate(pConvTemplate)

	if (pPlayer == nil or pNpc == nil) then
		return convoTemplate:getScreen("ro_unavailable")
	end

	if (not isFactionXPExchangeEnabled()) then
		return convoTemplate:getScreen("ro_unavailable")
	end

	if (CreatureObject(pPlayer):isNeutral()) then
		return convoTemplate:getScreen("ro_denied_neutral")
	end

	if (CreatureObject(pPlayer):getFaction() ~= CreatureObject(pNpc):getFaction()) then
		return convoTemplate:getScreen("ro_denied_wrong")
	end

	local pHub = convoTemplate:getScreen("ro_hub")

	-- Space experience is only offered while the server has enabled it.
	if (pHub ~= nil and isFactionXPExchangeSpaceEnabled()) then
		local pCloned = LuaConversationScreen(pHub):cloneScreen()
		LuaConversationScreen(pCloned):addOption("I would like to exchange space experience.", "ro_open_space")
		return pCloned
	end

	return pHub
end

function RequisitionsOfficerConvoHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	if (pConvScreen == nil or pPlayer == nil or pNpc == nil) then
		return pConvScreen
	end

	local screenID = LuaConversationScreen(pConvScreen):getScreenID()
	local view = string.match(screenID, "^ro_open_(%a+)$")

	if (view ~= nil) then
		openFactionXPExchange(pPlayer, pNpc, view)
	end

	return pConvScreen
end
