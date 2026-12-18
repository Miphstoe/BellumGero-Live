/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

/**
 * JewelryAttachmentSuiCallback.h
 *
 * Radial/SUI path for applying Clothing Attachments to rings and bracelets,
 * for when the client refuses the drag-and-drop. It reuses
 * WearableObject::applyAttachment() for all validation and consumption.
 *
 * The list of attachment IDs lives only in this callback on a one-shot SuiBox;
 * every object is re-validated when the player confirms.
 */

#ifndef JEWELRYATTACHMENTSUICALLBACK_H_
#define JEWELRYATTACHMENTSUICALLBACK_H_

#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/tangible/wearables/WearableObject.h"
#include "server/zone/objects/tangible/attachment/Attachment.h"
#include "server/zone/objects/scene/SceneObjectType.h"
#include "server/zone/ZoneServer.h"

class JewelryAttachmentSuiCallback : public SuiCallback {
	uint64 wearableID;
	Vector<uint64> attachmentIDs;

public:
	static const uint8 MENU_APPLY_ATTACHMENT = 166;

	JewelryAttachmentSuiCallback(ZoneServer* serv, uint64 jewelryID) : SuiCallback(serv), wearableID(jewelryID) {
	}

	static bool isSocketableJewelry(SceneObject* so) {
		if (so == nullptr || !so->isWearableObject())
			return false;

		uint32 type = so->getGameObjectType();

		return type == SceneObjectType::RING || type == SceneObjectType::BRACELET;
	}

	// Adds the radial entry when the jewelry is carried by the player and has a free socket.
	static void addRadial(SceneObject* sceneObject, ObjectMenuResponse* menuResponse, CreatureObject* player) {
		if (!isSocketableJewelry(sceneObject) || player == nullptr || !sceneObject->isASubChildOf(player))
			return;

		WearableObject* wearable = cast<WearableObject*>(sceneObject);

		if (wearable != nullptr && wearable->getRemainingSockets() > 0)
			menuResponse->addRadialMenuItem(MENU_APPLY_ATTACHMENT, 3, "Apply Clothing Attachment");
	}

	static void collectAttachments(SceneObject* container, Vector<ManagedReference<Attachment*> >& found, int depth = 0) {
		if (container == nullptr || depth > 4)
			return;

		for (int i = 0; i < container->getContainerObjectsSize(); ++i) {
			ManagedReference<SceneObject*> child = container->getContainerObject(i);

			if (child == nullptr)
				continue;

			if (child->isAttachment()) {
				Attachment* attachment = cast<Attachment*>(child.get());

				if (attachment != nullptr && attachment->isClothingAttachment())
					found.add(attachment);
			} else if (child->isContainerObject()) {
				collectAttachments(child, found, depth + 1);
			}
		}
	}

	static void openSelector(SceneObject* sceneObject, CreatureObject* player) {
		if (!isSocketableJewelry(sceneObject) || player == nullptr || !sceneObject->isASubChildOf(player))
			return;

		WearableObject* wearable = cast<WearableObject*>(sceneObject);
		PlayerObject* ghost = player->getPlayerObject();
		ManagedReference<SceneObject*> inventory = player->getSlottedObject("inventory");

		if (wearable == nullptr || ghost == nullptr || inventory == nullptr)
			return;

		if (wearable->getRemainingSockets() < 1) {
			player->sendSystemMessage("This item has no free sockets.");
			return;
		}

		Vector<ManagedReference<Attachment*> > found;
		collectAttachments(inventory, found);

		if (found.size() == 0) {
			player->sendSystemMessage("You have no Clothing Attachments in your inventory.");
			return;
		}

		ghost->closeSuiWindowType(SuiWindowType::JEWELRY_APPLY_ATTACHMENT);

		ManagedReference<SuiListBox*> box = new SuiListBox(player, SuiWindowType::JEWELRY_APPLY_ATTACHMENT);
		Reference<JewelryAttachmentSuiCallback*> callback = new JewelryAttachmentSuiCallback(player->getZoneServer(), wearable->getObjectID());

		box->setPromptTitle("Apply Clothing Attachment");
		box->setPromptText("Select an attachment to apply. It is consumed on success.");
		box->setOkButton(true, "@ok");
		box->setCancelButton(true, "@cancel");
		box->setCallback(callback);
		box->setUsingObject(wearable);

		for (int i = 0; i < found.size(); ++i) {
			Attachment* attachment = found.get(i);
			StringBuffer line;
			line << attachment->getDisplayedName();

			VectorMap<String, int>* mods = attachment->getSkillMods();

			for (int j = 0; j < mods->size(); ++j) {
				line << (j == 0 ? " (" : ", ") << mods->elementAt(j).getKey() << " +" << mods->elementAt(j).getValue();

				if (j == mods->size() - 1)
					line << ")";
			}

			box->addMenuItem(line.toString());
			callback->attachmentIDs.add(attachment->getObjectID());
		}

		ghost->addSuiBox(box);
		player->sendMessage(box->generateMessage());
	}

	void run(CreatureObject* player, SuiBox* sui, uint32 eventIndex, Vector<UnicodeString>* args) {
		bool cancelPressed = (eventIndex == 1);

		if (!sui->isListBox() || cancelPressed || args == nullptr || args->size() < 1)
			return;

		if (!player->isPlayerCreature() || server == nullptr)
			return;

		int index = Integer::valueOf(args->get(0).toString());

		if (index < 0 || index >= attachmentIDs.size())
			return;

		ManagedReference<SceneObject*> jewelry = server->getObject(wearableID);

		if (!isSocketableJewelry(jewelry) || !jewelry->isASubChildOf(player))
			return;

		ManagedReference<SceneObject*> object = server->getObject(attachmentIDs.get(index));

		if (object == nullptr || !object->isAttachment() || !object->isASubChildOf(player))
			return;

		ManagedReference<Attachment*> attachment = cast<Attachment*>(object.get());
		ManagedReference<WearableObject*> wearable = cast<WearableObject*>(jewelry.get());

		if (attachment == nullptr || wearable == nullptr || !attachment->isClothingAttachment())
			return;

		// Same locking pattern as GiveItemCommand.
		Locker clock(wearable, player);

		wearable->applyAttachment(player, attachment);
	}
};

#endif /* JEWELRYATTACHMENTSUICALLBACK_H_ */
