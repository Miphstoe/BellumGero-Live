/*
 * RingObjectMenuComponent.cpp
 *
 *  Created on: 5/2/2014
 *      Author: Klivian
 */

#include "RingObjectMenuComponent.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/tangible/wearables/WearableObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/managers/player/PlayerManager.h"
#include "server/zone/packets/object/ObjectMenuResponse.h"
#include "server/zone/objects/player/sui/callbacks/JewelryAttachmentSuiCallback.h"
#include "server/zone/objects/player/sui/messagebox/SuiMessageBox.h"
#include "server/zone/objects/player/sui/callbacks/ExtractSEASuiCallback.h"
#include "templates/SharedObjectTemplate.h"

namespace {
	// Same id and tool detection as ArmorObjectMenuComponent so rings behave like other wearables.
	static const uint8 MENU_EXTRACT_SEA = 165;

	bool containerHasSEATool(SceneObject* container) {
		if (container == nullptr)
			return false;

		for (int i = 0; i < container->getContainerObjectsSize(); ++i) {
			SceneObject* child = container->getContainerObject(i);

			if (child == nullptr)
				continue;

			SharedObjectTemplate* tmpl = child->getObjectTemplate();

			if (tmpl != nullptr && tmpl->getFullTemplateString().indexOf("sea_removal_tool.iff") != -1)
				return true;

			if (child->isContainerObject() && containerHasSEATool(child))
				return true;
		}

		return false;
	}
}

void RingObjectMenuComponent::fillObjectMenuResponse(SceneObject* sceneObject, ObjectMenuResponse* menuResponse, CreatureObject* player) const {
	if (!sceneObject->isTangibleObject())
		return;

	WearableObject* wearable = cast<WearableObject*>(sceneObject);
	if (wearable == nullptr)
		return;

	ZoneServer* server = player->getZoneServer();
	PlayerObject* ghost = player->getPlayerObject();

	if (server == nullptr || ghost == nullptr)
		return;

	if (!wearable->isNoTrade()) {
		if (ghost->isMarried()) {
			menuResponse->addRadialMenuItem(234, 3, "@unity:mnu_divorce"); // Divorce
		} else {
			uint64 targetID = player->getTargetID();
			ManagedReference<CreatureObject*> target = server->getObject(targetID, true).castTo<CreatureObject*>();

			if (target != nullptr && target->isPlayerCreature()) {
				menuResponse->addRadialMenuItem(22, 3, "@unity:mnu_propose"); // Propose Unity
			}
		}
	}

	JewelryAttachmentSuiCallback::addRadial(sceneObject, menuResponse, player);

	// SEA extraction (item must be in the inventory and the player must carry a SEA Removal Tool)
	ManagedReference<SceneObject*> inventory = player->getSlottedObject("inventory");

	if (inventory != nullptr && sceneObject->isASubChildOf(inventory) && containerHasSEATool(inventory))
		menuResponse->addRadialMenuItem(MENU_EXTRACT_SEA, 3, "Extract SEA(s) (destroys item)");

	TangibleObjectMenuComponent::fillObjectMenuResponse(sceneObject, menuResponse, player);

}

int RingObjectMenuComponent::handleObjectMenuSelect(SceneObject* sceneObject, CreatureObject* player, byte selectedID) const {
	if (selectedID == JewelryAttachmentSuiCallback::MENU_APPLY_ATTACHMENT) {
		JewelryAttachmentSuiCallback::openSelector(sceneObject, player);
		return 0;
	}

	if (selectedID == MENU_EXTRACT_SEA) {
		ManagedReference<SceneObject*> inventory = player->getSlottedObject("inventory");

		if (inventory == nullptr || !sceneObject->isASubChildOf(inventory))
			return 0;

		if (!containerHasSEATool(inventory)) {
			player->sendSystemMessage("SEA: You need a SEA Removal Tool in your inventory.");
			return 0;
		}

		ManagedReference<SuiMessageBox*> box = new SuiMessageBox(player, SuiWindowType::NONE);
		box->setPromptText("This will extract all skill modifiers into new attachments, and DESTROY the wearable and the tool. Proceed?");
		box->setOkButton(true, "@ok");
		box->setCancelButton(true, "@cancel");
		box->setUsingObject(sceneObject);
		box->setCallback(new ExtractSEASuiCallback(player->getZoneServer()));

		player->getPlayerObject()->addSuiBox(box);
		player->sendMessage(box->generateMessage());
		return 0;
	}

	if (selectedID == 22) { // Propose Unity
		if (!sceneObject->isASubChildOf(player))
			return 0;

		ManagedReference<SceneObject*> target = player->getZoneServer()->getObject(player->getTargetID());

		if (target != nullptr && target->isPlayerCreature()) {
			PlayerManager* playerManager = player->getZoneServer()->getPlayerManager();

			if (playerManager != nullptr) {
				playerManager->proposeUnity(player, cast<CreatureObject*>(target.get()), sceneObject);
			}

			return 0;
		} else {
			player->sendSystemMessage("@unity:bad_target"); // "You must have a valid player target to Propose Unity."
			return 0;
		}

	} else if (selectedID == 234) { // Divorce
		if (!sceneObject->isASubChildOf(player))
			return 0;

		PlayerManager* playerManager = player->getZoneServer()->getPlayerManager();

		if (playerManager != nullptr)
			playerManager->promptDivorce(player);

		return 0;
	}

	return TangibleObjectMenuComponent::handleObjectMenuSelect(sceneObject, player, selectedID);
}
