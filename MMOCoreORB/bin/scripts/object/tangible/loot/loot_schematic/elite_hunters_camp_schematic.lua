object_tangible_loot_loot_schematic_elite_hunters_camp_schematic = object_tangible_loot_loot_schematic_shared_campfire_schematic:new {
	templateType = LOOTSCHEMATIC,
	customName = "Elite Hunters Camp Draft Schematic",
	objectMenuComponent = "LootSchematicMenuComponent",
	attributeListComponent = "LootSchematicAttributeListComponent",
	requiredSkill = "outdoors_ranger_master",
	targetDraftSchematic = "object/draft_schematic/scout/item_camp_elite_hunters.iff",
	targetUseCount = 1,
}

ObjectTemplates:addTemplate(object_tangible_loot_loot_schematic_elite_hunters_camp_schematic, "object/tangible/loot/loot_schematic/elite_hunters_camp_schematic.iff")
