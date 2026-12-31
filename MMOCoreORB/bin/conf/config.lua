--Copyright (C) 2007 <SWGEmu>

--This File is part of Core3.

--This program is free software; you can redistribute
--it and/or modify it under the terms of the GNU Lesser
--General Public License as published by the Free Software
--Foundation; either version 2 of the License,
--or (at your option) any later version.

--This program is distributed in the hope that it will be useful,
--but WITHOUT ANY WARRANTY; without even the implied warranty of
--MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
--See the GNU Lesser General Public License for
--more details.

--You should have received a copy of the GNU Lesser General
--Public License along with this program; if not, write to
--the Free Software Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301 USA

--Linking Engine3 statically or dynamically with other modules
--is making a combined work based on Engine3.
--Thus, the terms and conditions of the GNU Lesser General Public License
--cover the whole combination.

--In addition, as a special exception, the copyright holders of Engine3
--give you permission to combine Engine3 program with free software
--programs or libraries that are released under the GNU LGPL and with
--code included in the standard release of Core3 under the GNU LGPL
--license (or modified versions of such code, with unchanged license).
--You may copy and distribute such a system following the terms of the
--GNU LGPL for Engine3 and the licenses of the other code concerned,
--provided that you include the source code of that other code when
--and as the GNU LGPL requires distribution of source code.

--Note that people who make modified versions of Engine3 are not obligated
--to grant this special exception for their modified versions;
--it is their choice whether to do so. The GNU Lesser General Public License
--gives permission to release a modified version without this exception;
--this exception also makes it possible to release a modified version
--which carries forward this exception.
-- Core3 Config File
-- 0 = false, 1 = true

Core3 = {
	------Server Make Options------
	MakeLogin = 1,
	MakeZone = 1,
	MakePing = 1,
	MakeStatus = 1,
	MakeWeb = 0,

	------ORB Server Config------
	ORB = "",
	ORBPort = 44419,

	------Main Database Config------
	DBHost = "db",
	DBPort = 3306,
	DBName = "swgemu",
	DBUser = "swgemu",
	DBPass = "123456",
	DBInstances = 2,
	DBSecret = "swgemus3cr37!", -- Change this! This value should be unique and of reasonable length.

	------Login Server Config------
	LoginPort = 44453,
	LoginProcessingThreads = 1,
	LoginAllowedConnections = 3000,
	LoginRequiredVersion = "20050408-18:00",

	------Mantis Database Config------
	MantisHost = "127.0.0.1",
	MantisPort = 3306,
	MantisName = "swgemu",
	MantisUser = "swgemu",
	MantisPass = "123456",
	MantisPrfx = "mantis_", -- The prefix for your mantis tables.

	------Metrics Server Config------
	MetricsHost = "localhost",
	MetricsPort = 8125,
	MetricsPrefix = "",

	------Ping Server Config------
	PingPort = 44462,
	PingAllowedConnections = 3000,

	------Zone Server config------
	ZoneProcessingThreads = 10,
	ZoneAllowedConnections = 30000,
	ZoneGalaxyID = 2, --The actual zone server's galaxyID. Should coordinate with your login server.

	------Read-only live resource snapshots------
	ResourceSnapshot = {
		Enabled = false,
		OutputPath = "log/resource-snapshot.json", -- Relative to runtime working directory (normally MMOCoreORB/bin), or absolute.
		IntervalSeconds = 300, -- Fixed delay after each export completes.
		SourceInstance = "bellum-gero-live", -- Replace with a persistent database-lineage ID before production use.
	},

	-------- GROUND ZONES -------
	ZonesEnabled = {

	"corellia",
	"dantooine",
	"dathomir",
	"dungeon1",
	"endor",
	"lok",
	"naboo",
	"rori",
	"talus",
	"tatooine",
	"tutorial",
	"yavin4",
	"hoth",
	"taanab"
	-------- TEST ZONES -------
	--"09",
	--"10",
	--"11",
	--"character_farm",
	--"cinco_city_test_m5",
	--"creature_test",
	--"endor_asommers",
	--"floratest",
	--"godclient_test",
	--"otoh_gunga",
	--"rivertest",
	--"runtimerules",
	--"simple",
	--"taanab",
	--"test_wearables",
	--"umbra",
	--"watertabletest",
	},
	-------- SPACE ZONES -------
	SpaceZonesEnabled = {
		"space_corellia",
		"space_dantooine",
		"space_dathomir",
		"space_endor",
		"space_heavy1",
		"space_light1",
		"space_lok",
		"space_naboo",
		"space_tatooine",
		"space_yavin4"
		---- TEST ZONES ----
		--"space_09",
		--"space_corellia_2",
		--"space_env",
		--"space_halos",
		--"space_naboo_2",
		--"space_tatooine_2",
	},

	------TRE config------
	TrePath = "/trefiles",
	TreFiles = {
		"bg_worldbuilder.tre",
		"bg_species1.tre",
		"bg_custom1.tre",
		"bg_mtg_assets.tre",
		"default_patch.tre",
		"patch_sku1_14_00.tre",
		"patch_14_00.tre",
		"patch_sku1_13_00.tre",
		"patch_13_00.tre",
		"patch_sku1_12_00.tre",
		"patch_12_00.tre",
		"patch_11_03.tre",
		"data_sku1_07.tre",
		"patch_11_02.tre",
		"data_sku1_06.tre",
		"patch_11_01.tre",
		"patch_11_00.tre",
		"data_sku1_05.tre",
		"data_sku1_04.tre",
		"data_sku1_03.tre",
		"data_sku1_02.tre",
		"data_sku1_01.tre",
		"data_sku1_00.tre",
		"patch_10.tre",
		"patch_09.tre",
		"patch_08.tre",
		"patch_07.tre",
		"patch_06.tre",
		"patch_05.tre",
		"patch_04.tre",
		"patch_03.tre",
		"patch_02.tre",
		"patch_01.tre",
		"patch_00.tre",
		"data_other_00.tre",
		"data_static_mesh_01.tre",
		"data_static_mesh_00.tre",
		"data_texture_07.tre",
		"data_texture_06.tre",
		"data_texture_05.tre",
		"data_texture_04.tre",
		"data_texture_03.tre",
		"data_texture_02.tre",
		"data_texture_01.tre",
		"data_texture_00.tre",
		"data_skeletal_mesh_01.tre",
		"data_skeletal_mesh_00.tre",
		"data_animation_00.tre",
		"data_sample_04.tre",
		"data_sample_03.tre",
		"data_sample_02.tre",
		"data_sample_01.tre",
		"data_sample_00.tre",
		"data_music_00.tre",
		"bottom.tre"
	},

	------TreManager Config------
	TreManager = {
    	ReloadStrings = true,
	},

	------Jewelry Sockets (ring/bracelet SEA sockets for newly crafted jewelry)------
	JewelrySockets = {
		Enabled = true, -- turning off never removes sockets/attachments already on items
		MaxRingSockets = 4, -- 0-4
		MaxBraceletSockets = 4, -- 0-4
		Debug = true,
	},

	------Status Server Config------
	StatusPort = 44455,
	StatusAllowedConnections = 500,
	StatusInterval = 30, -- interval to check if zone is locked up (in seconds)

	------Web Server Config------
	WebPorts = 44460, -- Can be multiple ports 44460,44461
	WebAccessLog = "../log/webaccess.log",
	WebErrorLog = "../log/weberror.log",
	WebSessionTimeout = 600, -- Length that inactive web sessions expire

	------Logging Config------
	LogFile = "log/core3.log",
	LogFileLevel = 4, -- -1 NONE, 0 FATAL, 1 ERROR, 2 WARNING, 3 LOG, 4 INFO, 5 DEBUG
	LogJSON = 0, -- global log output in JSON format
	LogSync = 0, -- flush global log file after each write
	LuaLogJSON = 0,
	PathfinderLogJSON = 0,
	PlayerLogLevel = 4, -- -1 NONE, 0 FATAL, 1 ERROR, 2 WARNING, 3 LOG, 4 INFO, 5 DEBUG
	MaxLogLines = 1000000, -- how often to rotate log (currently only log/player.log rotates)

	------REST Server Config------
	RESTServerPort = 0,

	------Account Config------
	InactiveAccountTitle = "Account Disabled",
	InactiveAccountText = "The server administrators have disabled your account.",

	------Character Config------
	CleanupMailCount = 25000,
	DeleteCharacters = 10, -- How often in minutes to purge deleted characters

	------Extra Config ------
	MaxNavMeshJobs = 6,
	MaxAuctionSearchJobs = 1,
	DumpObjFiles = 1,
	ProgressMonitors = "true",
	UnloadContainers = 1, -- Whether to unload container contents from RAM after the container hasn't been accessed for a time

	------Server Config------
	CharacterBuilderEnabled = "true",
	AutoReg = 0,

	------TOS Config------
	TermsOfServiceVersion = 0,
	TermsOfService = "",

	------Player Manager Config------
    PlayerManager = {
        AdvancedWaypoints = true,
    	WipeFillingOnClone = true,
    	DisableGroupVisibility = true, -- Group members do not generate Jedi visibility for each other
    	DisableMobVisibility = true, -- NPC/mob creatures do not generate Jedi visibility
    },

	------Mission Manager Config------
	MissionManager = {
		PlayerBountyCooldown = false, -- Set to true to enable cooldown between bounty missions on same target
		PlayerBountyCooldownTime = 86400000, -- Cooldown time in milliseconds (default 24 hours)
		MaxBountiesPerJedi = 5, -- Maximum number of concurrent bounty missions per target
	},

	------ Crafting Experimentation Precision (Bellum Gero) ------
	-- After each experimentation attempt, send the crafter the exact percentages as a system message. Display only:
	-- crafting math, rolls and item stats are unaffected. The stock client window itself cannot show decimals.
	-- Enabled = false restores the original behavior. Players can switch to standard feedback from a crafting tool's radial.
	CraftingExperimentationPrecision = {
		Enabled = true,
		DecimalPlaces = 2, -- 0-4, anything else falls back to 2
		DetailedFeedback = true,
		ShowPreviousValue = true,
		ShowImprovement = true,
		ShowMaximumPotential = true,
		ShowRemainingPotential = true,
	},

	------ Rare Crystal and Pearl Quality Rolls ------
	-- Small per-item chance for an ELIGIBLE creature's power crystal / Krayt Dragon pearl to be upgraded to
	-- Premium or Flawless, in addition to the normal creature-level based quality. Never downgrades.
	-- One roll per generated item at loot creation only. Chances are fractions: 0.005 = 0.50%, 0.0005 = 0.05%.
	-- Resolution is 1 in 1,000,000. Invalid values (negative, >1, or sum > 1) disable the feature and log an error.
	-- An empty EligibleCreatures list enables nothing. Edits take effect on config reload / restart (no rebuild).
	RareCrystalQuality = {
		Enabled = true, -- Master switch (set true on Test Center to test)
		PowerCrystalsEnabled = true,
		KraytDragonPearlsEnabled = true,
		PremiumChance = 0.005,
		FlawlessChance = 0.0005,
		EnableUpgradeLogging = true, -- logs [RARE-CRYSTAL-QUALITY] only for successful upgrades

		-- Creature template names (all must match; creatures AND zone/interior restrictions are combined)
		EligibleCreatures = {
			"hoth_wampa", "hoth_wampa_t2", "hoth_wampa_t3", "hoth_wampa_t4",
			"hoth_elder_wampa", "hoth_elder_wampa_t2", "hoth_elder_wampa_t3", "hoth_elder_wampa_t4",
		},
		-- Zone names; empty = any zone (creature list still applies)
		EligibleZones = { "hoth" },
		-- true = creature must be inside a building cell (Wampa Ice Caves are interiors; open-world wampas are not)
		RequireInterior = true,
	},

	------ Holiday Login Rewards (Bellum Gero) ------
	-- Master switch for the reusable holiday login reward framework. DEFAULT OFF: nothing is assigned or recorded
	-- until an administrator sets Enabled = true (normally in conf/config-local.lua) AND has run
	-- sql/updates/bg_holiday_rewards_001.sql. Event definitions (dates, rewards) live in scripts/managers/holiday_rewards/holiday_events.lua,
	-- with optional per-server overrides in conf/holiday_events-local.lua.
	HolidayRewards = {
		Enabled = true,
		LogClaims = true, -- log [HolidayRewards] assignments and claim state changes (never logs per-login noise)
	},

	------ Faction Experience Exchange (Bellum Gero) ------
	-- Imperial / Rebel Requisitions Officers exchange accumulated experience for faction points. DEFAULT OFF: nothing happens
	-- until an administrator has run sql/updates/bg_faction_xp_exchange_001.sql AND sets Enabled = true (normally in
	-- conf/config-local.lua: Core3.FactionXPExchange.Enabled = true). Full documentation: guides/FactionXPExchange.md.
	-- Rates are XP per ONE faction point and ALREADY include the server's 10x XP multiplier: never multiply or divide them again.
	-- Disabling the feature never deletes NPCs, experience, faction points or conversion history.
	FactionXPExchange = {
		Enabled = true,
		EnablePublicOfficers = true,  -- the permanent officers placed by screenplays/bellum/faction_xp_exchange.lua
		EnableCityOfficers = true,    -- officers recruited with /recruitskilltrainer
		MinimumCityRank = 2,          -- city rank needed to recruit AND to use a city officer (below it the service pauses, the NPC stays)

		-- Account wide limits (all characters, both factions, public and city officers share them).
		EnableDailyAccountLimit = true,
		DailyAccountLimit = 25000,
		EnableWeeklyAccountLimit = true,
		WeeklyAccountLimit = 100000,
		-- Supported time zones: "America/New_York" (US daylight saving rules) and "UTC". Timestamps are stored in UTC.
		ResetTimeZone = "America/New_York",
		DailyResetHour = 0,
		WeeklyResetDay = "Monday",
		WeeklyResetHour = 0,

		AllowCustomAmount = true,
		AllowConvertAll = true,
		AllowJediXP = true,           -- jedi_general only; Force Sensitive (fs_*) experience is never convertible
		AllowShipwrightXP = true,
		AllowSpaceXP = false,         -- JTL space experience: OFF until explicitly enabled
		InteractionRange = 24.0,      -- metres between player and officer, checked again when a conversion is confirmed

		LogConversions = true,        -- [FACTION-XP-EXCHANGE] one entry per successful conversion
		LogFailedConversions = true,

		-- XP per faction point, keyed by the verified Core3 experience identifier. Omit a key to use the approved default; set it
		-- to 0 or a negative number to REMOVE that type from the exchange. Unknown identifiers are ignored with a startup warning.
		Rates = {
			crafting_general = 500,

			crafting_weapons_general = 1000,
			crafting_clothing_armor = 1000,
			crafting_structure_general = 1000,
			crafting_droid_general = 1000,
			crafting_clothing_general = 1000,
			crafting_food_general = 1000,
			crafting_bio_engineer_creature = 1000,
			crafting_medicine_general = 1000,
			shipwright = 1000,
			medical = 1000,

			squadleader = 2500,
			bountyhunter = 2500,
			entertainer_healing = 2500,
			imagedesigner = 2500,
			creaturehandler = 2500,
			camp = 2500,
			bio_engineer_dna_harvesting = 2500,

			combat_general = 5000,
			trapping = 5000,
			dance = 5000,
			music = 5000,
			scout = 5000,
			resource_harvesting_inorganic = 5000,
			jedi_general = 5000,

			combat_rangedspecialize_rifle = 10000,
			combat_rangedspecialize_carbine = 10000,
			combat_rangedspecialize_pistol = 10000,
			combat_meleespecialize_onehand = 10000,
			combat_meleespecialize_twohand = 10000,
			combat_meleespecialize_polearm = 10000,
			combat_meleespecialize_unarmed = 10000,
			combat_rangedspecialize_heavy = 10000,
			combat_meleespecialize_onehandlightsaber = 10000,
			combat_meleespecialize_twohandlightsaber = 10000,
			combat_meleespecialize_polearmlightsaber = 10000,

			space_combat_general = 10000, -- only used while AllowSpaceXP = true
		},
	},
}

-- NOTE: conf/config-local.lua is parsed after this file if it exists
