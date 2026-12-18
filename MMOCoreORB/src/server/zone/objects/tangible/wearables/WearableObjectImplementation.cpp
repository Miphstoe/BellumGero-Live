/*
 * WearableObjectImplementation.cpp
 *
 *  Created on: 02/08/2009
 *      Author: victor
 */

#include "server/zone/objects/tangible/wearables/WearableObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/manufactureschematic/craftingvalues/CraftingValues.h"
#include "server/zone/objects/manufactureschematic/ManufactureSchematic.h"
#include "server/zone/objects/draftschematic/DraftSchematic.h"
#include "server/zone/objects/tangible/attachment/Attachment.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include "server/zone/objects/tangible/wearables/ModSortingHelper.h"
#include "server/zone/objects/transaction/TransactionLog.h"
#include "server/zone/objects/scene/components/ObjectMenuComponent.h" // for setObjectMenuComponent()
#include "server/zone/objects/tangible/wearables/ArmorObject.h"
#include "conf/ConfigManager.h"
#include "server/zone/objects/scene/SceneObjectType.h"

void WearableObjectImplementation::initializeTransientMembers() {
	TangibleObjectImplementation::initializeTransientMembers();

	// Give CLOTHING the exact same radial/UI as armor by attaching the armor menu component.
	// Templates that specify their own menu component (rings, hero rings, robes, goggles, etc.) keep it --
	// only plain clothing with the generic default menu component falls back to the armor menu.
	//
	// Note: bin/scripts/object/tangible/wearables/base/wearables_base.lua defaults objectMenuComponent
	// to "WearableObjectMenuComponent" for ordinary clothing, so plain clothing never actually reports
	// an empty value here -- treat that inherited default the same as empty.
	if (!isArmorObject() && templateObject != nullptr) {
		String currentMenuComponent = templateObject->getObjectMenuComponent();

		if (currentMenuComponent.isEmpty() || currentMenuComponent == "WearableObjectMenuComponent") {
			setObjectMenuComponent("ArmorObjectMenuComponent");
		}
	}

	// Wearable has too many attachments on it for the allowed socket count
	while (usedSocketCount > socketCount) {
		wearableSkillMods.removeElementAt(wearableSkillMods.size() - 1);
		usedSocketCount--;
	}
}

void WearableObjectImplementation::fillAttributeList(AttributeListMessage* alm, CreatureObject* object) {
	TangibleObjectImplementation::fillAttributeList(alm, object);

	for (int i = 0; i < wearableSkillMods.size(); ++i) {
		String key = wearableSkillMods.elementAt(i).getKey();
		String statname = "cat_skill_mod_bonus.@stat_n:" + key;
		int value = wearableSkillMods.get(key);

		if (value > 0)
			alm->insertAttribute(statname, value);
	}

	// Anti Decay Kit
	if (hasAntiDecayKit() && !isArmorObject()) {
		alm->insertAttribute("@veteran_new:antidecay_examine_title", "@veteran_new:antidecay_examine_text");
	}
}

void WearableObjectImplementation::updateCraftingValues(CraftingValues* values, bool initialUpdate) {
	/*
	 * Values available:	Range:
	 * sockets				0-0(novice artisan) (Don't use)
	 * hitpoints			1000-1000 (Don't Use)
	 */
	if (initialUpdate) {
		// Jewelry sockets: independent of the draft IFF exposing a "sockets" attribute.
		if (!socketsGenerated && (gameObjectType == SceneObjectType::RING || gameObjectType == SceneObjectType::BRACELET)) {
			auto config = ConfigManager::instance();

			if (config->getBool("Core3.JewelrySockets.Enabled", false)) {
				int limit = (gameObjectType == SceneObjectType::RING)
						? config->getInt("Core3.JewelrySockets.MaxRingSockets", 2)
						: config->getInt("Core3.JewelrySockets.MaxBraceletSockets", 2);

				setMaxSockets(limit); // clamps to 0..MAXSOCKETS

				if (config->getBool("Core3.JewelrySockets.Debug", false)) {
					info(true) << "JewelrySockets: crafted " << getDisplayedName() << " with " << socketCount << " sockets";
				}
			}

			return;
		}

		if (values->hasExperimentalAttribute("sockets") && values->getCurrentValue("sockets") >= 0)
			generateSockets(values);
	}
}

void WearableObjectImplementation::generateSockets(CraftingValues* craftingValues) {
	if (socketsGenerated) {
		return;
	}

	// Always assign max sockets without randomness
	socketCount = MAXSOCKETS;
	usedSocketCount = 0;

	socketsGenerated = true;
}

void WearableObjectImplementation::applyAttachment(CreatureObject* player, Attachment* attachment) {
	if (attachment == nullptr || !isASubChildOf(player)) {
		return;
	}

	// Jewelry only accepts Clothing Attachments; Armor Attachments are rejected.
	if ((gameObjectType == SceneObjectType::RING || gameObjectType == SceneObjectType::BRACELET) && !attachment->isClothingAttachment()) {
		player->sendSystemMessage("That attachment cannot be applied to jewelry.");
		return;
	}

	if (getRemainingSockets() < 1 || wearableSkillMods.size() > 5) {
		return;
	}

	const bool jewelryDebug = (gameObjectType == SceneObjectType::RING || gameObjectType == SceneObjectType::BRACELET)
			&& ConfigManager::instance()->getBool("Core3.JewelrySockets.Debug", false);

	if (jewelryDebug) {
		StringBuffer before;
		for (int i = 0; i < wearableSkillMods.size(); ++i)
			before << wearableSkillMods.elementAt(i).getKey() << "=" << wearableSkillMods.elementAt(i).getValue() << " ";

		StringBuffer attMods;
		VectorMap<String, int>* am = attachment->getSkillMods();
		for (int i = 0; i < am->size(); ++i)
			attMods << am->elementAt(i).getKey() << "=" << am->elementAt(i).getValue() << " ";

		info(true) << "JewelrySockets applyAttachment: jewelry=" << getObjectID() << " attachment=" << attachment->getObjectID()
				<< " attMods[" << attMods.toString() << "] jewelryModsBefore[" << before.toString() << "] used=" << usedSocketCount
				<< "/" << socketCount << " equipped=" << isEquipped();
	}

	bool applyModsWhileEquipped = isEquipped();

	if (applyModsWhileEquipped) {
		removeSkillModsFrom(player);
	}

	Locker clocker(attachment, player);

	SortedVector<ModSortingHelper> sortedMods;
	VectorMap<String, int>* skillModifiers = attachment->getSkillMods();
	bool appliedAnyMod = false;

	for (int i = 0; i < skillModifiers->size(); i++) {
		auto key = skillModifiers->elementAt(i).getKey();
		auto value = skillModifiers->elementAt(i).getValue();

		sortedMods.put(ModSortingHelper(key, value));
	}

	// Select the next mod in the SEA, sorted high-to-low. If that skill mod is already on the
	// wearable with higher or equal value, don't apply and continue.
	for (int i = 0; i < sortedMods.size(); i++) {
		String modName = sortedMods.elementAt(i).getKey();
		int modValue = sortedMods.elementAt(i).getValue();

		int existingValue = -26;

		if (wearableSkillMods.contains(modName)) {
			existingValue = wearableSkillMods.get(modName);
		}

		if (modValue > existingValue) {
			wearableSkillMods.put(modName, modValue);
			socketedSkillMods.put(modName, modValue);
			appliedAnyMod = true;
		}
	}

	if (!appliedAnyMod) {
		if (applyModsWhileEquipped) {
			applySkillModsTo(player);
		}

		return;
	}

	usedSocketCount++;
	addMagicBit(true);

	if (jewelryDebug) {
		StringBuffer after;
		for (int i = 0; i < wearableSkillMods.size(); ++i)
			after << wearableSkillMods.elementAt(i).getKey() << "=" << wearableSkillMods.elementAt(i).getValue() << " ";

		info(true) << "JewelrySockets applyAttachment done: jewelryModsAfter[" << after.toString() << "] used=" << usedSocketCount << "/" << socketCount;
	}

	TransactionLog trx(player, asSceneObject(), attachment, TrxCode::APPLYATTACHMENT);

	if (trx.isVerbose()) {
		// Force a synchronous export because the object will be deleted before we can export it!
		trx.addRelatedObject(attachment, true);
		trx.setExportRelatedObjects(true);
		trx.exportRelated();
	}

	trx.addState("subjectSkillModMap", sortedMods);
	trx.addState("dstSkillModMap", wearableSkillMods);

	attachment->destroyObjectFromWorld(true);
	attachment->destroyObjectFromDatabase(true);

	if (applyModsWhileEquipped) {
		applySkillModsTo(player);
	}
}

void WearableObjectImplementation::applySkillModsTo(CreatureObject* creature) const {
	if (creature == nullptr) {
		return;
	}

	for (int i = 0; i < wearableSkillMods.size(); ++i) {
		String name = wearableSkillMods.elementAt(i).getKey();
		int value = wearableSkillMods.get(name);

		if (!SkillModManager::instance()->isWearableModDisabled(name)) {
			creature->addSkillMod(SkillModManager::WEARABLE, name, value, true);
			creature->updateSpeedAndAccelerationMods();
		}
	}

	SkillModManager::instance()->verifyWearableSkillMods(creature);
}

void WearableObjectImplementation::removeSkillModsFrom(CreatureObject* creature) {
	if (creature == nullptr) {
		return;
	}

	for (int i = 0; i < wearableSkillMods.size(); ++i) {
		String name = wearableSkillMods.elementAt(i).getKey();
		int value = wearableSkillMods.get(name);

		if (!SkillModManager::instance()->isWearableModDisabled(name)) {
			creature->removeSkillMod(SkillModManager::WEARABLE, name, value, true);
			creature->updateSpeedAndAccelerationMods();
		}
	}

	SkillModManager::instance()->verifyWearableSkillMods(creature);
}

bool WearableObjectImplementation::isEquipped() {
	ManagedReference<SceneObject*> parent = getParent().get();
	if (parent != nullptr && parent->isPlayerCreature())
		return true;

	return false;
}

String WearableObjectImplementation::repairAttempt(int repairChance) {
	String message = "@error_message:";

	if (repairChance < 10) {
		message += "sys_repair_failed";
		setMaxCondition(getMaxCondition() * 0.50f, true);
		setConditionDamage(0, true);

	} else if (repairChance < 25) {
		message += "sys_repair_imperfect";
		setMaxCondition(getMaxCondition() * .80f, true);
		setConditionDamage(0, true);

	} else if (repairChance < 50) {
		setMaxCondition(getMaxCondition() * .90f, true);
		setConditionDamage(0, true);
		message += "sys_repair_slight";

	} else {
		setMaxCondition(getMaxCondition() * .97f, true);
		setConditionDamage(0, true);
		message += "sys_repair_perfect";
	}
	return message;
}
