-- Merry Christmas 2026: limited-edition city decoration (non-craftable, no decay).
-- Same behavior as the original city tree (christmas_tree.lua): placed with the city
-- "Place Decoration" radial by the mayor / militia with decoration permission.
-- Separate template, name and client template so the original tree is unaffected.
object_tangible_holiday_christmas_tree_2026 = object_tangible_holiday_shared_christmas_tree_2026:new {
	gameObjectType = 8203, -- GameObjectType::FURNITURE
	customName = "Merry Christmas 2026",
	objectMenuComponent = "CityDecorationMenuComponent",
}

ObjectTemplates:addTemplate(object_tangible_holiday_christmas_tree_2026, "object/tangible/holiday/christmas_tree_2026.iff")
