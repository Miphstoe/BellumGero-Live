-- Faction Experience Exchange: permanent public Requisitions Officers.
--
-- Spawned (non-persistent, recreated at every boot, so a restart can never duplicate them) next to existing faction recruiters.
-- Every position is 3 m to the side of a verified, walkable, existing static spawn (the anchor named in the comment) so the
-- officers never sit in walls, on doors or on the recruiters themselves. Anchors were read from the city/poi screenplays;
-- the exact spot still has to be eyeballed once in the Test Center (see guides/FactionXPExchange.md, "Public locations").
--
-- Switch: Core3.FactionXPExchange.Enabled AND Core3.FactionXPExchange.EnablePublicOfficers (read at boot; change + restart).
-- Public officers do not count toward any city NPC limit (they belong to no city).
FactionXPExchangeScreenPlay = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "FactionXPExchangeScreenPlay",

	spawned = false,

	-- {planet, template, x, z, y, heading, label / anchor}
	officers = {
		-- Corellia: Coronet has no outdoor recruiter (its rebel recruiter is in an interior cell). Anchor: imperial_army_captain static NPC (-177.7, 28, -4766.5).
		{"corellia", "imperial_requisitions_officer", -177.5, 28, -4769.5, 86, "Corellia - Coronet"},
		-- Corellia has no "Rebel Outpost" city. Alternative: Vreni Island, anchor rebel_recruiter (-5516.1, 23.4, -6204.0).
		{"corellia", "rebel_requisitions_officer", -5513.1, 23.4, -6204.0, 0, "Corellia - Vreni Island (Rebel presence)"},
		-- Naboo Theed, anchor imperial_recruiter (-4928, 6, 4231).
		{"naboo", "imperial_requisitions_officer", -4931.0, 6, 4230.7, 174, "Naboo - Theed"},
		-- Tatooine Bestine, anchor imperial_recruiter (-1072.7, 12, -3594).
		{"tatooine", "imperial_requisitions_officer", -1075.0, 12, -3592.1, 220, "Tatooine - Bestine"},
		-- Tatooine Anchorhead, anchor rebel_recruiter (69.6872, 52, -5349.47).
		{"tatooine", "rebel_requisitions_officer", 72.7, 52, -5349.5, 360, "Tatooine - Anchorhead"},
		-- Dantooine Imperial Outpost, anchor imperial_recruiter (-4197, 3, -2411).
		{"dantooine", "imperial_requisitions_officer", -4197.0, 3, -2408.0, 270, "Dantooine - Imperial Outpost"},
		-- Dantooine has no "Rebel Outpost" city. Alternative: the Abandoned Rebel Base, anchor rebel_recruiter (-6817, 46, 5511).
		{"dantooine", "rebel_requisitions_officer", -6820.0, 46, 5510.7, 174, "Dantooine - Rebel base"},
		-- Rori Rebel Outpost, anchor rebel_recruiter (3683, 96, -6460).
		{"rori", "rebel_requisitions_officer", 3682.4, 96, -6457.1, -101, "Rori - Rebel Outpost"},
	},
}

registerScreenPlay("FactionXPExchangeScreenPlay", true)

function FactionXPExchangeScreenPlay:start()
	if (self.spawned) then
		return
	end

	if (not isFactionXPExchangePublicSpawnEnabled()) then
		return
	end

	self.spawned = true
	self:spawnOfficers()
end

function FactionXPExchangeScreenPlay:spawnOfficers()
	local count = 0

	for _, o in ipairs(self.officers) do
		if (isZoneEnabled(o[1])) then
			local z = o[4]
			pcall(function() z = getWorldFloor(o[3], o[5], o[1]) or o[4] end)

			-- spawnMobile(planet, template, respawn, x, z, y, heading, cell)
			local pMobile = spawnMobile(o[1], o[2], 0, o[3], z, o[5], o[6], 0)

			if (pMobile ~= nil) then
				count = count + 1
			else
				print("[FACTION-XP-OFFICER] failed to spawn " .. o[2] .. " at " .. o[7])
			end
		end
	end

	print("[FACTION-XP-OFFICER] spawned " .. count .. " of " .. #self.officers .. " public Requisitions Officers")
end
