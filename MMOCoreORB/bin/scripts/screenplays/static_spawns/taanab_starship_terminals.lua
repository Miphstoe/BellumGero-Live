-- Starship Terminals (object/tangible/terminal/terminal_space.iff, "Starship Terminal": launch into space / JTL fast
-- travel) for the two Taanab starports. Both are object/building/military/outpost_starport.iff, the same building the
-- Dantooine, Lok and Talus starports use. On those planets the stock client snapshot places the terminal in cell 1
-- (the lobby with the ticket terminal) at local (-7.42, 0.1466, -19.2), identity rotation. Taanab's snapshot (Infinity
-- derived) has no terminal_space nodes, so they are spawned here at the same cell-local position.
-- Not persistent: respawned on every boot, so a restart cannot duplicate them. The cell OIDs are Taanab snapshot
-- cell objects (cell index 1 of each starport building); start() verifies cell -> building before spawning.
TaanabStarshipTerminals = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "TaanabStarshipTerminals",

	planet = "taanab",
	template = "object/tangible/terminal/terminal_space.iff",

	-- building = snapshot outpost_starport OID, cell = its cell 1 OID, x/z/y = cell-local, heading 0 = identity quaternion
	terminals = {
		{name = "Pandath Starport", building = 6035914, cell = 6036034, x = -7.42, z = 0.1466, y = -19.25, heading = 0},
		{name = "Starhunter Station", building = 6036687, cell = 6037072, x = -7.42, z = 0.1466, y = -19.25, heading = 0},
	},
}

registerScreenPlay("TaanabStarshipTerminals", true)

function TaanabStarshipTerminals:start()
	if (not isZoneEnabled(self.planet)) then
		return
	end

	local spawned = 0

	for _, t in ipairs(self.terminals) do
		local pCell = getSceneObject(t.cell)

		if (pCell == nil or SceneObject(pCell):getParentID() ~= t.building) then
			print(string.format("[TAANAB-STARSHIP] %s: cell %d is not a cell of building %d, terminal not spawned", t.name, t.cell, t.building))
		else
			local pTerminal = spawnSceneObject(self.planet, self.template, t.x, t.z, t.y, t.cell, t.heading)

			if (pTerminal ~= nil) then
				spawned = spawned + 1
			else
				print("[TAANAB-STARSHIP] " .. t.name .. ": spawnSceneObject failed")
			end
		end
	end

	print(string.format("[TAANAB-STARSHIP] spawned %d of %d Starship Terminals", spawned, #self.terminals))
end
