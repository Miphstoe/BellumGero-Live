-- Tanrat Hunting Grounds (Taanab): a permanent, open hunting ground modelled on the Tatooine Krayt Graveyard.
-- 15 Tanrats in loose concentric rings around a Legendary Tanrat, weaker toward the rim. Offsets (dx, dy) are metres
-- from CENTER; the nearest two spawns are ~85 m apart. Each mobile is spawned once with an engine-managed respawn
-- timer (spawnMobile), so every creature respawns independently and there is no secondary timer.
-- Mythic Tanrat (tanrat_mythic) is intentionally not spawned yet: add a row to `spawns` when its placement is decided.
TaanabTanratHuntingGroundsScreenPlay = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "TaanabTanratHuntingGroundsScreenPlay",

	planet = "taanab",
	CENTER_X = -4915.0,
	CENTER_Y = 4746.0,
	CENTER_Z = 40.0, -- reference elevation; used only if the terrain query fails

	-- Respawn seconds. Krayt Graveyard: ancient 2700, grand 2700 (giant canyon 7200), adolescent 2100.
	-- Ordered longest -> shortest by tier as requested.
	respawn = { legendary = 5400, giant = 3600, desert = 2700, feral = 2100, whelp = 1200 },

	-- {template, tier, dx, dy, heading}
	spawns = {
		{"tanrat_legendary",   "legendary",    0,    0,   90},
		{"tanrat_giant",       "giant",     -104,    7,  -40},
		{"tanrat_giant",       "giant",      104,   -7,  145},
		{"tanrat_desert",      "desert",     123,   82,  -75},
		{"tanrat_desert",      "desert",    -131,   89,   30},
		{"tanrat_desert",      "desert",      46, -146,  -160},
		{"tanrat_feral",       "feral",       30,  198,  120},
		{"tanrat_feral",       "feral",     -190,    3,  -95},
		{"tanrat_feral",       "feral",      -29, -192,   60},
		{"tanrat_feral",       "feral",      194,  -27,  -20},
		{"tanrat_whelp",       "whelp",      235,   56,  170},
		{"tanrat_whelp",       "whelp",      -55,  225,  -130},
		{"tanrat_whelp",       "whelp",     -223,   82,   75},
		{"tanrat_whelp",       "whelp",     -149, -175,  -10},
		{"tanrat_whelp",       "whelp",      166, -177,  110},
	},
}

registerScreenPlay("TaanabTanratHuntingGroundsScreenPlay", true)

function TaanabTanratHuntingGroundsScreenPlay:start()
	if not isZoneEnabled(self.planet) then
		return
	end

	-- Guard against repeated initialization (in-memory only, resets on restart).
	if readData("TaanabTanratHuntingGrounds:spawned") == 1 then
		return
	end
	writeData("TaanabTanratHuntingGrounds:spawned", 1)

	self:spawnMobiles()
end

function TaanabTanratHuntingGroundsScreenPlay:spawnMobiles()
	local count = 0

	for _, s in ipairs(self.spawns) do
		local x = self.CENTER_X + s[3]
		local y = self.CENTER_Y + s[4]
		local z = self.CENTER_Z
		pcall(function() z = getWorldFloor(x, y, self.planet) or self.CENTER_Z end)

		-- spawnMobile(planet, template, respawn, x, z, y, heading, cell)
		local pMobile = spawnMobile(self.planet, s[1], self.respawn[s[2]], x, z, y, s[5], 0)
		if pMobile ~= nil then
			count = count + 1
		else
			print("[TAANAB-TANRAT-HG] failed to spawn " .. s[1] .. " at " .. x .. ", " .. y)
		end
	end

	print("[TAANAB-TANRAT-HG] spawned " .. count .. " of " .. #self.spawns .. " Tanrats")
end
