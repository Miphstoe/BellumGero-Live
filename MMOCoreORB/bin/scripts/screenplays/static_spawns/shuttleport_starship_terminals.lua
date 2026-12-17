-- Starship Terminals (object/tangible/terminal/terminal_space.iff) beside the ticket terminal at every NPC shuttleport
-- (NPC cities + Dathomir Village). Player-city shuttleports are separate templates and are not touched.
--
-- Why a screenplay and not a template childObjects edit: snapshot buildings keep their child objects in
-- clientobjects.db after the first boot, and PlanetManager never calls createChildObjects() on a building it loads
-- from there, so a template edit never reaches the existing shuttleports.
--
-- Each entry is the shuttleport building's world position + heading (from the snapshot .ws / planet_manager
-- planetObjects). The terminal is placed with the same math SceneObject::createChildObjects uses for the ticket
-- terminal (terminal_travel at local x=-13, y=-10, rotated -90 degrees), at local y=-6.5 so it stands beside it.
-- Not persistent: respawned on every boot, so a restart cannot duplicate them.
ShuttleportStarshipTerminals = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "ShuttleportStarshipTerminals",

	template = "object/tangible/terminal/terminal_space.iff",

	-- local offset from the shuttleport building (same side as the ticket terminal)
	localX = -13.0,
	localY = -6.5,
	localZ = 0.6,
	-- child rotation of the ticket terminal (-90 degrees)
	childYaw = -1.5708,

	shuttleports = {
		{planet = "corellia", x = -25.672, z = 28.000, y = -4389.785, yaw = -1.57079}, -- 1855555
		{planet = "corellia", x = -329.766, z = 28.000, y = -4621.230, yaw = 4.71239}, -- 1855572
		{planet = "corellia", x = -5003.955, z = 21.000, y = -2367.031, yaw = -1.50080}, -- 1935704
		{planet = "corellia", x = -5620.637, z = 21.000, y = -2790.743, yaw = 3.14159}, -- 2116098
		{planet = "corellia", x = 6624.307, z = 330.000, y = -5921.292, yaw = 3.20319}, -- 2365824
		{planet = "corellia", x = 6950.402, z = 330.000, y = -5538.882, yaw = 0.20080}, -- 2365842
		{planet = "corellia", x = -5551.947, z = 15.890, y = -6039.967, yaw = -1.57079}, -- 2775506
		{planet = "corellia", x = 3065.496, z = 280.000, y = 4993.010, yaw = 3.14159}, -- 3055747
		{planet = "corellia", x = -3775.271, z = 86.000, y = 3254.220, yaw = 4.71159}, -- 3375406
		{planet = "naboo", x = -5876.105, z = 6.000, y = 4172.161, yaw = 3.14159}, -- 1340362
		{planet = "naboo", x = -5411.017, z = 6.000, y = 4302.332, yaw = 1.57079}, -- 1340373
		{planet = "naboo", x = 2041.003, z = 19.000, y = 2525.679, yaw = 0.00000}, -- 1401881
		{planet = "naboo", x = 5351.937, z = 327.028, y = -1576.781, yaw = 0.00539}, -- 1419154
		{planet = "naboo", x = -5474.422, z = -150.000, y = -21.837, yaw = 0.00000}, -- 1689098
		{planet = "naboo", x = 1567.935, z = 25.000, y = 2857.873, yaw = -1.55000}, -- 1692459
		{planet = "naboo", x = -4989.610, z = 6.000, y = 4090.927, yaw = -0.86540}, -- 1697357
		{planet = "naboo", x = 4981.941, z = 3.750, y = -4892.700, yaw = 0.00000}, -- 1717565
		{planet = "naboo", x = 5137.242, z = -192.000, y = 6601.604, yaw = 0.80540}, -- 1741553
		{planet = "rori", x = -5241.270, z = 80.664, y = -2147.485, yaw = -0.78540}, -- 4635477
		{planet = "rori", x = 5213.028, z = 80.000, y = 5810.525, yaw = 4.71239}, -- 4635652
		{planet = "talus", x = 699.297, z = 6.000, y = -3061.420, yaw = 1.57079}, -- 4265353
		{planet = "talus", x = 4314.580, z = 9.900, y = 5431.242, yaw = 3.15160}, -- 4355454
		{planet = "tatooine", x = 47.533, z = 52.000, y = -5318.907, yaw = 4.71080}, -- 1213342
		{planet = "tatooine", x = 1730.883, z = 7.000, y = 3204.614, yaw = -1.57079}, -- 1227958
		{planet = "tatooine", x = 1395.663, z = 7.000, y = 3487.010, yaw = -1.55998}, -- 1232910
		{planet = "tatooine", x = -3131.508, z = 5.000, y = 2172.013, yaw = 2.89159}, -- 1256013
		{planet = "tatooine", x = -2799.224, z = 5.000, y = 2163.430, yaw = 1.35477}, -- 1261667
		{planet = "tatooine", x = -2891.952, z = 5.000, y = 1914.087, yaw = 1.31079}, -- 1263648
		{planet = "tatooine", x = 3433.530, z = 5.000, y = -4658.934, yaw = 0.57000}, -- 1280059
		{planet = "tatooine", x = -1078.604, z = 12.000, y = -3565.730, yaw = 0.11001}, -- 6595463
		{planet = "lok", x = -1933.000, z = 12.000, y = -3146.000, yaw = 3.14159}, -- planet_manager planetObjects (Imperial Outpost)
		{planet = "tatooine", x = -5064.000, z = 75.000, y = -6549.000, yaw = 3.14159}, -- planet_manager planetObjects (Wayfar)
		{planet = "tatooine", x = 3717.000, z = 7.000, y = 2301.000, yaw = 3.14159}, -- planet_manager planetObjects (Mos Taike)
		{planet = "dathomir", x = 5240.000, z = 78.000, y = -4069.000, yaw = 0.00000}, -- planet_manager planetObjects (Village)
	},
}

registerScreenPlay("ShuttleportStarshipTerminals", true)

function ShuttleportStarshipTerminals:start()
	local spawned = 0

	for _, s in ipairs(self.shuttleports) do
		if (isZoneEnabled(s.planet)) then
			local cosA = math.cos(s.yaw)
			local sinA = math.sin(s.yaw)

			local x = s.x + (cosA * self.localX) + (self.localY * sinA)
			local y = s.y + (cosA * self.localY) - (self.localX * sinA)
			local z = s.z + self.localZ

			local pTerminal = spawnSceneObject(s.planet, self.template, x, z, y, 0, s.yaw + self.childYaw)

			if (pTerminal ~= nil) then
				spawned = spawned + 1
			else
				print(string.format("[SHUTTLE-STARSHIP] spawnSceneObject failed on %s at %.1f, %.1f", s.planet, s.x, s.y))
			end
		end
	end

	print(string.format("[SHUTTLE-STARSHIP] spawned %d of %d Starship Terminals", spawned, #self.shuttleports))
end
