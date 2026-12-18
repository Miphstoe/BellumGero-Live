/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.
*/

#include "SkillModManager.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/tangible/wearables/WearableObject.h"
#include "server/zone/objects/tangible/wearables/WearableContainerObject.h"
#include "server/zone/objects/structure/StructureObject.h"
#include "server/zone/objects/area/CampSiteActiveArea.h"
#include "templates/building/CampStructureTemplate.h"
#include "server/zone/ZoneServer.h"

// #define DEBUG_SKILL_MOD

SkillModManager::SkillModManager()
		: Logger("SkillModManager") {
	skillModMin.setNullValue(0);
	skillModMax.setNullValue(0);
	skillModNameMin.setNullValue(0);
	skillModNameMax.setNullValue(0);
	skillModNameType.setNullValue(0);
	disabledWearableSkillMods.setNoDuplicateInsertPlan();

	init();
}

SkillModManager::~SkillModManager() {

}

void SkillModManager::init() {
	Lua* lua = new Lua();
	lua->init();

	if (!lua->runFile("scripts/managers/skill_mod_manager.lua")) {
		error("Cannot read configuration, using default");
		setDefaults();
		delete lua;
		lua = nullptr;
		return;
	}

	LuaObject skillLimits = lua->getGlobalObject("skillModLimits");

	if (!skillLimits.isValidTable()) {
		error("Invalid configuration");
		setDefaults();
	} else {

		for(int i = 1; i <= skillLimits.getTableSize(); ++i) {
			LuaObject entry = skillLimits.getObjectAt(i);

			uint32 type = entry.getIntAt(1);
			int min = entry.getIntAt(2);
			int max = entry.getIntAt(3);

			skillModMin.put(type, min);
			skillModMax.put(type, max);

			entry.pop();
		}

		skillLimits.pop();
	}

	LuaObject disabledMods = lua->getGlobalObject("disabledWearableSkillMods");

	if (disabledMods.isValidTable()) {
		for(int i = 1; i <= disabledMods.getTableSize(); ++i) {
			String mod = disabledMods.getStringAt(i);
			disabledWearableSkillMods.put(mod);
		}

		disabledMods.pop();
	}

	// Per-mod-name cap overrides: { "modName", modType, minValue, maxValue }
	LuaObject nameLimits = lua->getGlobalObject("skillModNameLimits");

	if (nameLimits.isValidTable()) {
		for (int i = 1; i <= nameLimits.getTableSize(); ++i) {
			LuaObject entry = nameLimits.getObjectAt(i);

			String name    = entry.getStringAt(1);
			uint32 type    = (uint32)entry.getIntAt(2);
			int    minVal  = entry.getIntAt(3);
			int    maxVal  = entry.getIntAt(4);

			skillModNameType.put(name, type);
			skillModNameMin.put(name, minVal);
			skillModNameMax.put(name, maxVal);

			entry.pop();
		}

		nameLimits.pop();
	}

	delete lua;
	lua = nullptr;
	return;

}

void SkillModManager::setDefaults() {
	skillModMin.put(WEARABLE, -25);
	skillModMax.put(WEARABLE, 25);

	skillModMin.put(ABILITYBONUS, -125);
	skillModMax.put(ABILITYBONUS, 125);

	skillModMin.put(STRUCTURE, -125);
	skillModMax.put(STRUCTURE, 125);

	skillModMin.put(BUFF, -125);
	skillModMax.put(BUFF, 125);

	skillModMin.put(DROID, -110);
	skillModMax.put(DROID, 110);
}

void SkillModManager::verifyWearableSkillMods(CreatureObject* creature) {
	if (creature == nullptr) {
		return;
	}

	Locker locker(creature);

	// SEA/attachment contributions tracked separately from robe/template contributions
	// so that the WEARABLE cap (±25 for jedi_force_power_regen) does not consume the
	// TEMPLATE budget, which is uncapped and additive on top.
	VectorMap<String, int> wearableMods;
	wearableMods.setAllowOverwriteInsertPlan();
	wearableMods.setNullValue(0);

	VectorMap<String, int> templateMods;
	templateMods.setAllowOverwriteInsertPlan();
	templateMods.setNullValue(0);

	SortedVector<uint64> usedObjects;
	usedObjects.setNoDuplicateInsertPlan();

#ifdef DEBUG_SKILL_MOD
	info(true) << "SkillModManager::verifyWearableSkillMods - Player: " << creature->getDisplayedName() << " ID: " << creature->getObjectID();
#endif // DEBUG_SKILL_MOD

	for (int i = 0; i < creature->getSlottedObjectsSize(); i++) {
		ManagedReference<TangibleObject*> object = creature->getSlottedObject(i).castTo<TangibleObject*>();

		// Check if null and verify mods have not been calculated already
		if (object == nullptr || usedObjects.contains(object->getObjectID())) {
			continue;
		}

		if (object->isWearableObject()) {
			WearableObject* wearable = cast<WearableObject*>(object.get());

			if (wearable == nullptr) {
				continue;
			}

			const VectorMap<String, int>* itemWearableMods = wearable->getWearableSkillMods();

#ifdef DEBUG_SKILL_MOD
			info(true) << "Checking Wearable - " << wearable->getDisplayedName() << " Total Wearable Mods: " << itemWearableMods->size();
#endif // DEBUG_SKILL_MOD

			for (int j = 0; j < itemWearableMods->size(); j++) {
				String name = itemWearableMods->elementAt(j).getKey();

				if (isWearableModDisabled(name)) {
					continue;
				}

				int value = itemWearableMods->get(name);

				if (wearableMods.contains(name)) {
					value += wearableMods.get(name);
				}

#ifdef DEBUG_SKILL_MOD
				info(true) << "Modifier: " << name << " Value: " << value;
#endif // DEBUG_SKILL_MOD

				wearableMods.put(name, value);
			}

			// Template skill mods
			const VectorMap<String, int>* itemTemplateMods = wearable->getTemplateSkillMods();

#ifdef DEBUG_SKILL_MOD
			info(true) << "Checking Wearable - " << wearable->getDisplayedName() << " Total Template Mods: " << itemTemplateMods->size();
#endif // DEBUG_SKILL_MOD

			for (int j = 0; j < itemTemplateMods->size(); j++) {
				String name = itemTemplateMods->elementAt(j).getKey();

				if (isWearableModDisabled(name)) {
					continue;
				}

				int value = itemTemplateMods->get(name);

				if (templateMods.contains(name)) {
					value += templateMods.get(name);
				}

#ifdef DEBUG_SKILL_MOD
				info(true) << "Template Modifier: " << name << " Value: " << value;
#endif // DEBUG_SKILL_MOD

				templateMods.put(name, value);
			}
		} else if (object->isWearableContainerObject()) {
			WearableContainerObject* wearable = cast<WearableContainerObject*>(object.get());

			if (wearable == nullptr) {
				continue;
			}

			// Wearable skill mods
			const VectorMap<String, int>* itemWearableMods = wearable->getWearableSkillMods();

#ifdef DEBUG_SKILL_MOD
			info(true) << "Checking Wearable Container - " << wearable->getDisplayedName() << " Total Wearable Mods: " << itemWearableMods->size();
#endif // DEBUG_SKILL_MOD

			for (int j = 0; j < itemWearableMods->size(); j++) {
				String name = itemWearableMods->elementAt(j).getKey();

				if (isWearableModDisabled(name)) {
					continue;
				}

				int value = itemWearableMods->get(name);

				if (wearableMods.contains(name)) {
					value += wearableMods.get(name);
				}

#ifdef DEBUG_SKILL_MOD
				info(true) << "Modifier: " << name << " Value: " << value;
#endif // DEBUG_SKILL_MOD

				wearableMods.put(name, value);
			}

			// Template skill mods
			const VectorMap<String, int>* itemTemplateMods = wearable->getTemplateSkillMods();

#ifdef DEBUG_SKILL_MOD
			info(true) << "Checking Wearable Container - " << wearable->getDisplayedName() << " Total Template Mods: " << itemTemplateMods->size();
#endif // DEBUG_SKILL_MOD

			for (int j = 0; j < itemTemplateMods->size(); j++) {
				String name = itemTemplateMods->elementAt(j).getKey();

				if (isWearableModDisabled(name)) {
					continue;
				}

				int value = itemTemplateMods->get(name);

				if (templateMods.contains(name)) {
					value += templateMods.get(name);
				}

#ifdef DEBUG_SKILL_MOD
				info(true) << "Template Modifier: " << name << " Value: " << value;
#endif // DEBUG_SKILL_MOD

				templateMods.put(name, value);
			}
		} else if (object->isWeaponObject()) {
			WeaponObject* weapon = cast<WeaponObject*>(object.get());

			if (weapon == nullptr) {
				continue;
			}

			const VectorMap<String, int>* itemWearableMods = weapon->getWearableSkillMods();

#ifdef DEBUG_SKILL_MOD
			info(true) << "Checking Weapon - " << weapon->getDisplayedName() << " Total Wearable Mods: " << itemWearableMods->size();
#endif // DEBUG_SKILL_MOD

			for (int j = 0; j < itemWearableMods->size(); j++) {
				String name = itemWearableMods->elementAt(j).getKey();

				if (isWearableModDisabled(name)) {
					continue;
				}

				int value = itemWearableMods->get(name);

				if (wearableMods.contains(name)) {
					value += wearableMods.get(name);
				}

#ifdef DEBUG_SKILL_MOD
				info(true) << "Modifier: " << name << " Value: " << value;
#endif // DEBUG_SKILL_MOD

				wearableMods.put(name, value);
			}

			// Template skill mods
			const VectorMap<String, int>* itemTemplateMods = weapon->getTemplateSkillMods();

#ifdef DEBUG_SKILL_MOD
			info(true) << "Checking Weapon - " << weapon->getDisplayedName() << " Total Template Mods: " << itemTemplateMods->size();
#endif // DEBUG_SKILL_MOD

			for (int j = 0; j < itemTemplateMods->size(); j++) {
				String name = itemTemplateMods->elementAt(j).getKey();

				if (isWearableModDisabled(name)) {
					continue;
				}

				int value = itemTemplateMods->get(name);

				if (templateMods.contains(name)) {
					value += templateMods.get(name);
				}

#ifdef DEBUG_SKILL_MOD
				info(true) << "Template Modifier: " << name << " Value: " << value;
#endif // DEBUG_SKILL_MOD

				templateMods.put(name, value);
			}
		}

		usedObjects.put(object->getObjectID());
	}

	if (!compareMods(wearableMods, creature, SkillModManager::WEARABLE)) {
		warning() << "Wearable mods don't match for " << creature->getFirstName() << " ID: " << creature->getObjectID();
	}

	if (!compareMods(templateMods, creature, SkillModManager::TEMPLATE)) {
		warning() << "Template mods don't match for " << creature->getFirstName() << " ID: " << creature->getObjectID();
	}
}

void SkillModManager::verifyStructureSkillMods(TangibleObject* tano) {
	if (tano == nullptr || !tano->isCreatureObject()) {
		return;
	}

	auto creature = tano->asCreatureObject();

	if (creature == nullptr) {
		return;
	}

#ifdef DEBUG_SKILL_MOD
	info(true) << "SkillModManager::verifyStructureSkillMods - Player: " << creature->getDisplayedName() << " ID: " << creature->getObjectID();
#endif // DEBUG_SKILL_MOD

	VectorMap<String, int> mods;
	mods.setAllowOverwriteInsertPlan();
	mods.setNullValue(0);

	ManagedReference<SceneObject*> parent = creature->getRootParent();

	if (parent == nullptr) {
		ManagedReference<CampSiteActiveArea*> campArea = creature->getCurrentCamp();

		if (campArea != nullptr) {
			parent = campArea->getCamp();
		}
	}

	if (parent != nullptr && parent->isStructureObject()) {
		StructureObject* structure = parent.castTo<StructureObject*>();

		if (structure != nullptr) {
			const auto templateMods = structure->getTemplateSkillMods();

#ifdef DEBUG_SKILL_MOD
			info(true) << "Checking Structure - " << structure->getDisplayedName() << " Total Template Mods: " << templateMods->size();
#endif // DEBUG_SKILL_MOD

			for (int i = 0; i < templateMods->size(); i++) {
				String name = templateMods->elementAt(i).getKey();
				int value = templateMods->get(name);

				if (mods.contains(name)) {
					value += mods.get(name);
				}

#ifdef DEBUG_SKILL_MOD
				info(true) << "Template Modifier: " << name << " Value: " << value;
#endif // DEBUG_SKILL_MOD

				mods.put(name, value);
			}
		}
	}

	if (!compareMods(mods, creature, SkillModManager::STRUCTURE)) {
		warning() << "Structure mods don't match for Player: " << creature->getFirstName() << " ID: " << creature->getObjectID();
	}
}

void SkillModManager::verifySkillBoxSkillMods(CreatureObject* creature) {
	if (creature == nullptr) {
		return;
	}

	Locker locker(creature);

#ifdef DEBUG_SKILL_MOD
	info(true) << "SkillModManager::verifySkillBoxSkillMods - Player: " << creature->getDisplayedName() << " ID: " << creature->getObjectID();
#endif // DEBUG_SKILL_MOD

	VectorMap<String, int> mods;
	mods.setAllowOverwriteInsertPlan();
	mods.setNullValue(0);

	const SkillList* skillList = creature->getSkillList();

	for (int i = 0; i < skillList->size(); i++) {
		Reference<Skill*> skill = skillList->get(i);
		auto skillMods = skill->getSkillModifiers();

#ifdef DEBUG_SKILL_MOD
		info(true) << "Skill: " << skill->getSkillName() << " Total Mods: " << skillMods->size();
#endif // DEBUG_SKILL_MOD

		for (int j = 0; j < skillMods->size(); j++) {
			const String& name = skillMods->elementAt(j).getKey();
			int value = skillMods->get(name);

			if (mods.contains(name)) {
				value += mods.get(name);
			}

#ifdef DEBUG_SKILL_MOD
			info(true) << "Skill Modifier: " << name << " Value: " << value;
#endif // DEBUG_SKILL_MOD

			mods.put(name, value);
		}
	}

	if (!compareMods(mods, creature, SkillModManager::SKILLBOX)) {
		warning() << "SkillBox mods don't match for " << creature->getFirstName() << " ID: " << creature->getObjectID();
	}
}

void SkillModManager::verifyBuffSkillMods(CreatureObject* creature) {
	Locker locker(creature);

	VectorMap<String, int> mods;
	mods.setAllowOverwriteInsertPlan();
	mods.setNullValue(0);

	const BuffList* buffList = creature->getBuffList();
	for (int i = 0; i < buffList->getBuffListSize(); i++) {
		ManagedReference<Buff*> buff = buffList->getBuffByIndex(i);
		const VectorMap<String, int>* skillMods = buff->getSkillModifiers();

		for (int j = 0; j < skillMods->size(); j++) {
			const String& name = skillMods->elementAt(j).getKey();
			int value = skillMods->elementAt(j).getValue();

			if (mods.contains(name)) {
				value += mods.get(name);
			}

			mods.put(name, value);
		}
	}

	if (!compareMods(mods, creature, SkillModManager::BUFF)) {
		warning() << "Buff mods don't match for Player: " << creature->getFirstName() << " ID: " << creature->getObjectID();
	}
}

bool SkillModManager::compareMods(VectorMap<String, int>& mods, CreatureObject* creature, uint32 type) {
	mods.setAllowOverwriteInsertPlan();
	mods.setNullValue(0);

	auto skillModMutex = creature->getSkillModMutex();

	Locker skillModLocker(skillModMutex);

	SkillModList* skillModList = creature->getSkillModList();

	if (skillModList == nullptr) {
		error() << "SkillmodList is a nullptr for " + creature->getFirstName() << " ID: " << creature->getObjectID();
		return false;
	}

	const SkillModGroup* group = skillModList->getSkillModGroup(type);

	if (group == nullptr) {
		error() << "SkillModGroup is a nullptr for " + creature->getFirstName() << " ID: " << creature->getObjectID();
		return false;
	}

	bool match = true;

	StringBuffer compare;
	compare << "SkillModManager::compareMods\nPlayer: " << creature->getDisplayedName() << " ID: " << creature->getObjectID() << " Modifier Type: " << type << " Mod Group Size: " << group->size() << "\n";

	if (group->size() > 0) {
		SkillModGroup checkGroup = *group;

		// Check the SkillModGroup for the passed type
		for (int i = 0; i < checkGroup.size(); i++) {
			String key = checkGroup.elementAt(i).getKey();
			int value = checkGroup.elementAt(i).getValue();

			int properValue = mods.get(key);
			mods.drop(key);

			compare << "Modifier: " << key << " Current Value on Player: " << value << " Proper Value from Equipped Items: " << properValue << "\n";

			// If the mod values are different, adjust to proper value
			if (value != properValue) {
				creature->removeSkillMod(type, key, value, false);
				creature->addSkillMod(type, key, properValue, true);

				match = false;
			}
		}
	}

	// Playery current has more modifiers then their equipped items should allow for
	if (!mods.isEmpty()) {
		match = false;

		// Player has improper mods on them, remove the remaining
		for (int i = 0; i < mods.size(); i++) {
			String key = mods.elementAt(i).getKey();
			int value = mods.elementAt(i).getValue();

			compare << "Excess Modifier: " << key << " Value: " << value << "\n";
		}
	}

	if (match == false) {
#ifdef DEBUG_SKILL_MOD
		// Send output to log
		creature->info(true) << compare;
#endif // DEBUG_SKILL_MOD

		// Only send system message if player is actively set to debug
		auto ghost = creature->getPlayerObject();

		if (ghost != nullptr && ghost->getDebug()) {
			creature->sendSystemMessage(compare.toString());
		}
	}

	return match;
}

void SkillModManager::applyCampOwnerSkillMods(CreatureObject* player, const CampStructureTemplate* campTemplate) {
	if (player == nullptr)
		return;

	if (campTemplate == nullptr) {
		removeCampOwnerSkillMods(player);
		return;
	}

	const auto ownerMods = campTemplate->getOwnerSkillMods();

	// CAMPOWNER is used by nothing else, so set the group to exactly the template values (never stacks)
	Locker skillModLocker(player->getSkillModMutex());

	SkillModGroup* group = player->getSkillModList()->getSkillModGroup(CAMPOWNER);

	for (int i = group->size() - 1; i >= 0; --i) {
		String name = group->elementAt(i).getKey();
		int value = group->elementAt(i).getValue();

		if (!ownerMods->contains(name))
			player->removeSkillMod(CAMPOWNER, name, value, true);
	}

	for (int i = 0; i < ownerMods->size(); ++i) {
		const String& name = ownerMods->elementAt(i).getKey();
		int delta = ownerMods->elementAt(i).getValue() - player->getSkillModOfType(name, CAMPOWNER);

		if (delta != 0)
			player->addSkillMod(CAMPOWNER, name, delta, true);
	}
}

void SkillModManager::removeCampOwnerSkillMods(CreatureObject* player) {
	if (player == nullptr)
		return;

	player->removeAllSkillModsOfType(CAMPOWNER, true);
}

// Makes the player's CAMPOWNER group match reality: they hold the bonus only while they own a deployed camp
// whose template grants one. Run at login to cover restarts, camps that despawned while offline, etc.
void SkillModManager::reconcileCampOwnerSkillMods(CreatureObject* player) {
	if (player == nullptr)
		return;

	auto ghost = player->getPlayerObject();
	auto zoneServer = player->getZoneServer();

	const CampStructureTemplate* campTemplate = nullptr;

	if (ghost != nullptr && zoneServer != nullptr) {
		for (int i = 0; i < ghost->getTotalOwnedStructureCount(); ++i) {
			ManagedReference<StructureObject*> structure = zoneServer->getObject(ghost->getOwnedStructure(i)).castTo<StructureObject*>();

			if (structure == nullptr || !structure->isCampStructure())
				continue;

			campTemplate = dynamic_cast<CampStructureTemplate*>(structure->getObjectTemplate());
			break;
		}
	}

	applyCampOwnerSkillMods(player, campTemplate);
}
