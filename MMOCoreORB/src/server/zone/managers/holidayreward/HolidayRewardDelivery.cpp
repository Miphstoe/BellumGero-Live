/*
 * HolidayRewardDelivery.cpp
 *
 * Bellum Gero Holiday Login Rewards, Phase 3: selection windows, claim processing and item delivery.
 * Part of HolidayRewardManager (same class; there is no second framework). See HolidayRewardManager.cpp for the claim and
 * delivery state machines and the crash-recovery rules this file implements.
 *
 * Delivery sequence for ONE reward slot (every arrow is a separate durable step):
 *
 *   1. getNextObjectID("sceneobjects")                      pre-allocate the id the object will have
 *   2. recordDeliveryStarted(claim, slot, oid)              PLANNED -> CREATING   (MariaDB: intent + planned id, BEFORE creating)
 *   3. create the object with that id, mark it with its persistent delivery id (setLuaStringData)
 *   4. transfer it into the recipient's inventory           (Core3 object database; capacity enforced by transferObject)
 *   5. recordDeliveryCreated(claim, slot, oid)              CREATING -> CREATED
 *   6. recordDeliveryConfirmed(claim, slot)                 CREATED  -> CONFIRMED
 *   then, once EVERY slot is CONFIRMED:  completeClaim()    DELIVERY_PENDING -> CLAIMED
 *
 * Why a pre-allocated id plus an on-object marker: MariaDB and the Core3 object database share no transaction, so a crash can
 * land between any two steps. After a restart a CREATING/CREATED slot is reconciled by LOOKING THE OBJECT UP BY ITS PLANNED ID and
 * checking that it carries this slot's persistent delivery id (the id counter is only saved periodically, so an id alone could
 * have been re-issued to something else after a crash; the marker proves identity). Only a provably missing / provably ours
 * outcome is resolved automatically; anything else becomes RECOVERY_REQUIRED for staff. An item is never recreated merely because
 * it is not in the inventory (it may have been traded, stored, placed, tuned or redeemed).
 *
 * Lock order: no object lock is ever held while a database call is made. Objects are created unlocked, then the player is locked,
 * then the (still private) new item is cross-locked under it, matching existing Core3 item-grant code.
 */

#include "HolidayRewardManager.h"
#include "HolidayRewardSuiCallbacks.h"

#include "server/ServerCore.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/sui/SuiWindowType.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/player/sui/messagebox/SuiMessageBox.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/objects/tangible/deed/resource/ResourceDeed.h"
#include "server/zone/objects/tangible/component/lightsaber/LightsaberCrystalComponent.h"
#include "server/zone/objects/transaction/TransactionLog.h"
#include "server/zone/managers/loot/LootManager.h"
#include "server/zone/managers/loot/LootGroupMap.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/managers/resource/ResourceManager.h"
#include "templates/manager/TemplateManager.h"
#include "server/db/ServerDatabase.h"

#include <ctime>

namespace {

// The standard 30,000 unit deed already used by the veteran / vendor rewards. Its quantity is the global
// ResourceManager::RESOURCE_DEED_QUANTITY applied when the deed is redeemed, not a per-object property.
const char* const RESOURCE_DEED_TEMPLATE = "object/tangible/veteran_reward/resource.iff";

// Existing loot item used for natural power crystals; it is generated through the normal LootManager pipeline.
const char* const POWER_CRYSTAL_LOOT_ITEM = "force_power_crystal";

const char* const DELIVERY_MARKER_KEY = "holiday_delivery_id";

String toEngine(const std::string& s) {
	return String(s.c_str());
}

std::string toStd(const String& s) {
	return std::string(s.toCharArray());
}

ManagedReference<CreatureObject*> resolvePlayer(uint64 oid) {
	ZoneServer* zoneServer = ServerCore::getZoneServer();

	if (zoneServer == nullptr)
		return nullptr;

	ManagedReference<SceneObject*> object = zoneServer->getObject(oid);

	return object.castTo<CreatureObject*>();
}

String sqlEscape(const String& in) {
	String out = in;
	Database::escapeString(out);
	return out;
}

String configVersionOf(const HolidayRewardManager::EventConfig& ev) {
	return toEngine(HolidayRewardLogic::configVersion(ev));
}

} // namespace

// ---------------------------------------------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------------------------------------------

void HolidayRewardManager::tell(CreatureObject* player, const String& text) {
	if (player != nullptr && text.length() > 0)
		player->sendSystemMessage(text);
}

bool HolidayRewardManager::beginProcessing(const String& key) {
	Locker locker(&processingMutex);

	return processing.insert(toStd(key)).second;
}

void HolidayRewardManager::endProcessing(const String& key) {
	Locker locker(&processingMutex);
	processing.erase(toStd(key));
}

bool HolidayRewardManager::findReward(const EventConfig& ev, const String& rewardId, RewardDef& out) {
	std::string id = toStd(rewardId);

	for (const RewardDef& r : ev.guaranteedRewards) {
		if (r.rewardId == id) {
			out = r;
			return true;
		}
	}

	for (const RewardDef& r : ev.selectableRewards) {
		if (r.rewardId == id) {
			out = r;
			return true;
		}
	}

	return false;
}

// Real capacity is enforced again by transferObject() itself; this is the early, user friendly check.
bool HolidayRewardManager::hasInventoryRoom(CreatureObject* player, int itemsNeeded) {
	if (player == nullptr)
		return false;

	Locker locker(player);

	ManagedReference<SceneObject*> inventory = player->getSlottedObject("inventory");

	if (inventory == nullptr)
		return false;

	int limit = (int)inventory->getContainerVolumeLimit();
	int used = inventory->getCountableObjectsRecursive();

	return (limit - used) >= itemsNeeded;
}

// Checks, before anything is reserved or created, that every reward of the event can actually be produced by the existing
// mechanisms. A failure here means a configuration/content problem and nothing is consumed.
bool HolidayRewardManager::preflightRewards(const EventConfig& ev, String& error) {
	TemplateManager* templates = TemplateManager::instance();
	ZoneServer* zoneServer = ServerCore::getZoneServer();

	std::vector<RewardDef> all = ev.guaranteedRewards;
	all.insert(all.end(), ev.selectableRewards.begin(), ev.selectableRewards.end());

	for (const RewardDef& r : all) {
		if (r.rewardType == "item") {
			if (templates->getTemplate(toEngine(r.templatePath).hashCode()) == nullptr) {
				error = String("reward '") + toEngine(r.rewardId) + "': template " + toEngine(r.templatePath) + " is not registered";
				return false;
			}
		} else if (r.rewardType == "resource_deed") {
			String path = r.templatePath.empty() ? String(RESOURCE_DEED_TEMPLATE) : toEngine(r.templatePath);

			if (templates->getTemplate(path.hashCode()) == nullptr) {
				error = String("reward '") + toEngine(r.rewardId) + "': template " + path + " is not registered";
				return false;
			}

			// The deed's quantity is the global redemption constant; refuse to promise anything else.
			if ((int)r.resourceQuantity != ResourceManager::RESOURCE_DEED_QUANTITY) {
				error = String("reward '") + toEngine(r.rewardId) + "': resource deeds redeem for exactly " + String::valueOf(ResourceManager::RESOURCE_DEED_QUANTITY) + " units";
				return false;
			}
		} else if (r.rewardType == "power_crystal") {
			ManagedReference<LootManager*> lootManager = zoneServer != nullptr ? zoneServer->getLootManager() : nullptr;

			if (lootManager == nullptr || lootManager->getLootMap()->getLootItemTemplate(POWER_CRYSTAL_LOOT_ITEM) == nullptr) {
				error = String("reward '") + toEngine(r.rewardId) + "': loot item " + POWER_CRYSTAL_LOOT_ITEM + " is not available";
				return false;
			}
		} else {
			error = String("reward '") + toEngine(r.rewardId) + "': unsupported type " + toEngine(r.rewardType);
			return false;
		}
	}

	return true;
}

String HolidayRewardManager::deliveredMessage(const EventConfig& ev, const ClaimRecord& claim) {
	std::string guaranteed;

	for (const RewardDef& r : ev.guaranteedRewards)
		guaranteed += (guaranteed.empty() ? "" : " and ") + HolidayRewardLogic::rewardMessageName(r);

	std::string bonus;
	RewardDef selected;

	if (claim.selectedRewardId.length() > 0 && findReward(ev, claim.selectedRewardId, selected))
		bonus = HolidayRewardLogic::rewardMessageName(selected);

	std::map<std::string, std::string> values;
	values["guaranteed"] = guaranteed;
	values["bonus"] = bonus;
	values["event"] = ev.eventName;

	return toEngine(HolidayRewardLogic::substitutePlaceholders(HolidayRewardLogic::eventMessage(ev, "DeliveredMessage",
			"Merry Christmas! You have successfully received your {guaranteed} and {bonus}."), values));
}

// ---------------------------------------------------------------------------------------------------------------
// Entry points (thread safe, return immediately)
// ---------------------------------------------------------------------------------------------------------------

void HolidayRewardManager::requestGift(uint64 playerOid, bool fromCommand, uint64 delayMs) {
	auto work = [this, playerOid, fromCommand] () {
		try {
			runGift(playerOid, fromCommand);
		} catch (const Exception& e) {
			error() << "gift processing failed for character " << playerOid << ": " << e.getMessage();
		} catch (...) {
			error() << "gift processing failed for character " << playerOid << " (unknown exception)";
		}
	};

	if (delayMs > 0)
		Core::getTaskManager()->scheduleTask(work, "HolidayRewardGift", delayMs, "slowQueue");
	else
		Core::getTaskManager()->executeTask(work, "HolidayRewardGift", "slowQueue");
}

void HolidayRewardManager::requestConfirmationWindow(uint64 playerOid, const String& eventId, const String& configVersion, const String& rewardId) {
	Core::getTaskManager()->executeTask([this, playerOid, eventId, configVersion, rewardId] () {
		try {
			buildConfirmationWindow(playerOid, eventId, configVersion, rewardId);
		} catch (const Exception& e) {
			error() << "confirmation window failed for character " << playerOid << ": " << e.getMessage();
		} catch (...) {
			error() << "confirmation window failed for character " << playerOid << " (unknown exception)";
		}
	}, "HolidayRewardConfirmWindow", "slowQueue");
}

void HolidayRewardManager::requestClaimProcessing(uint64 playerOid, const String& eventId, const String& configVersion, const String& rewardId) {
	Core::getTaskManager()->executeTask([this, playerOid, eventId, configVersion, rewardId] () {
		try {
			processConfirmation(playerOid, eventId, configVersion, rewardId);
		} catch (const Exception& e) {
			error() << "claim processing failed for character " << playerOid << ": " << e.getMessage();
		} catch (...) {
			error() << "claim processing failed for character " << playerOid << " (unknown exception)";
		}
	}, "HolidayRewardClaim", "slowQueue");
}

// ---------------------------------------------------------------------------------------------------------------
// Opening the selection window / resuming (login hook and /claimgift)
// ---------------------------------------------------------------------------------------------------------------

void HolidayRewardManager::runGift(uint64 playerOid, bool fromCommand) {
	ManagedReference<CreatureObject*> player = resolvePlayer(playerOid);

	if (player == nullptr)
		return;

	PlayerObject* ghost = player->getPlayerObject();

	// Only a character that is fully in the game gets a window; a link dead or logging out character does not.
	if (ghost == nullptr || !ghost->isOnline() || ghost->isLinkDead() || ghost->isLoggingOut())
		return;

	if (!isEnabled()) {
		if (fromCommand)
			tell(player, "Holiday gifts are not available right now.");

		return;
	}

	uint32 accountId = ghost->getAccountID();

	std::vector<EventConfig> candidates;

	{
		Locker locker(&configMutex);
		candidates = events;
	}

	int64 now = static_cast<int64>(time(nullptr));
	String commandMessage;
	int commandPriority = 0; // 3 already claimed, 2 not recipient, 1 expired

	for (const EventConfig& ev : candidates) {
		if (!ev.enabled)
			continue;

		String eventId = toEngine(ev.eventId);
		bool active = HolidayRewardLogic::isEventActive(ev, now);

		EligibilityResult r = checkEligibility(eventId, accountId, playerOid, false);

		switch (r.code) {
		case ELIG_RECIPIENT_SELF: {
			HolidayRewardLogic::GiftAction action = HolidayRewardLogic::decideGiftAction(true, r.claim.state, active);

			if (action == HolidayRewardLogic::GiftAction::OFFER_SELECTION) {
				presentSelection(player, ev);
				return; // one event at a time; the next is offered after this one completes
			}

			if (action == HolidayRewardLogic::GiftAction::RESUME_DELIVERY) {
				String key = eventId + "|" + String::valueOf(accountId);

				if (beginProcessing(key)) {
					struct Guard {
						HolidayRewardManager* m;
						String k;
						~Guard() { m->endProcessing(k); }
					} guard{this, key};

					deliverClaim(player, ev, r.claim);
				}

				return;
			}

			// NONE: an unreserved claim whose event has ended
			if (r.claim.state == ClaimState::ELIGIBLE && commandPriority < 1) {
				commandMessage = toEngine(HolidayRewardLogic::eventMessage(ev, "EventExpiredMessage", "The Christmas 2026 reward event has ended."));
				commandPriority = 1;
			}

			break;
		}

		case ELIG_RECOVERY_REQUIRED:
			tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "RecoveryMessage",
					"Your holiday reward delivery could not be safely completed. Please contact the Bellum Gero Staff for assistance. Your claim has been recorded.")));
			return;

		case ELIG_ALREADY_CLAIMED:
			if (fromCommand && commandPriority < 3) {
				commandMessage = toEngine(HolidayRewardLogic::eventMessage(ev, "AlreadyClaimedMessage", "Your account has already claimed its Christmas 2026 reward package."));
				commandPriority = 3;
			}
			break;

		case ELIG_RECIPIENT_OTHER:
			if (fromCommand && commandPriority < 2) {
				commandMessage = toEngine(HolidayRewardLogic::eventMessage(ev, "NotRecipientMessage",
						"Your Christmas reward has been assigned to the first character on your account that logged in during the event."));
				commandPriority = 2;
			}
			break;

		case ELIG_ACCOUNT_INELIGIBLE:
			if (fromCommand && commandPriority < 1) {
				commandMessage = toEngine(HolidayRewardLogic::eventMessage(ev, "IneligibleMessage", "This account is not eligible for the holiday gift."));
				commandPriority = 1;
			}
			break;

		case ELIG_DB_ERROR:
			if (fromCommand)
				tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "BusyMessage", "The holiday gift is temporarily unavailable. Please try again in a moment.")));

			return;

		default:
			break;
		}
	}

	if (fromCommand)
		tell(player, commandMessage.length() > 0 ? commandMessage : String("You have no holiday gift to claim right now."));
}

void HolidayRewardManager::presentSelection(CreatureObject* player, const EventConfig& ev) {
	String eventId = toEngine(ev.eventId);

	String error;

	if (!preflightRewards(ev, error)) {
		this->error() << "event '" << eventId << "' cannot be offered: " << error;
		tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "BusyMessage", "The holiday gift is temporarily unavailable. Please try again later.")));
		return;
	}

	// No bonus to choose: go straight to the confirmation of the guaranteed rewards.
	if (ev.selectableRewards.empty()) {
		buildConfirmationWindow(player->getObjectID(), eventId, configVersionOf(ev), "");
		return;
	}

	Vector<String> rewardIds;

	for (const RewardDef& r : ev.selectableRewards)
		rewardIds.add(toEngine(r.rewardId));

	ZoneServer* zoneServer = ServerCore::getZoneServer();

	Locker playerLocker(player);

	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr)
		return;

	// Never stack windows: one selection or confirmation window per player at a time.
	if (ghost->hasSuiBoxWindowType(SuiWindowType::HOLIDAY_REWARD_SELECT) || ghost->hasSuiBoxWindowType(SuiWindowType::HOLIDAY_REWARD_CONFIRM))
		return;

	ManagedReference<SuiListBox*> box = new SuiListBox(player, SuiWindowType::HOLIDAY_REWARD_SELECT, SuiListBox::HANDLETWOBUTTON);
	box->setCallback(new HolidayRewardSelectSuiCallback(zoneServer, eventId, configVersionOf(ev), rewardIds));
	box->setPromptTitle(toEngine(HolidayRewardLogic::eventMessage(ev, "SelectionTitle", ev.eventName)));
	box->setPromptText(toEngine(HolidayRewardLogic::eventMessage(ev, "SelectionPrompt", "Please select one of the following gifts:")));
	box->setOkButton(true, "@ok");
	box->setCancelButton(true, "@cancel");

	for (size_t i = 0; i < ev.selectableRewards.size(); ++i)
		box->addMenuItem(toEngine(HolidayRewardLogic::rewardDisplayName(ev.selectableRewards[i])), (uint64)i);

	ghost->addSuiBox(box);
	player->sendMessage(box->generateMessage());

	if (logClaims())
		info(true) << "event '" << eventId << "' selection window opened for character " << player->getObjectID();
}

void HolidayRewardManager::buildConfirmationWindow(uint64 playerOid, const String& eventId, const String& configVersion, const String& rewardId) {
	ManagedReference<CreatureObject*> player = resolvePlayer(playerOid);

	if (player == nullptr || !isEnabled())
		return;

	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr || !ghost->isOnline())
		return;

	EventConfig ev;

	if (!getEvent(eventId, ev))
		return;

	// Stale window: the reward configuration changed after it was opened.
	if (toStd(configVersion) != HolidayRewardLogic::configVersion(ev)) {
		tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "ConfigChangedMessage", "The gift options have changed. Please choose again.")));
		requestGift(playerOid, false, 300);
		return;
	}

	RewardDef selected;
	bool hasSelection = !ev.selectableRewards.empty();

	if (hasSelection && !validateSelection(eventId, rewardId, selected))
		return;

	// Cheap server-side re-check that this character may still claim (does NOT reserve anything).
	EligibilityResult r = checkEligibility(eventId, ghost->getAccountID(), playerOid, false);

	if (r.code != ELIG_RECIPIENT_SELF || r.claim.state != ClaimState::ELIGIBLE) {
		if (r.code == ELIG_ALREADY_CLAIMED)
			tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "AlreadyClaimedMessage", "Your account has already claimed its Christmas 2026 reward package.")));

		return;
	}

	if (!r.eventActive) {
		tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "EventExpiredMessage", "The Christmas 2026 reward event has ended.")));
		return;
	}

	StringBuffer text;

	for (const RewardDef& g : ev.guaranteedRewards)
		text << "Guaranteed reward: " << toEngine(HolidayRewardLogic::rewardDisplayName(g)) << "\n";

	if (hasSelection)
		text << "Selected bonus reward: " << toEngine(HolidayRewardLogic::rewardDisplayName(selected)) << "\n";

	text << "\n" << toEngine(HolidayRewardLogic::eventMessage(ev, "ConfirmWarning",
			"Your selection becomes final when claim processing begins. Select Confirm to receive your gifts, or Back to choose again."));

	std::string footer = HolidayRewardLogic::eventMessage(ev, "SelectionFooter", "");

	if (!footer.empty())
		text << "\n\n" << toEngine(footer);

	Locker playerLocker(player);

	if (ghost->hasSuiBoxWindowType(SuiWindowType::HOLIDAY_REWARD_CONFIRM))
		return;

	ManagedReference<SuiMessageBox*> box = new SuiMessageBox(player, SuiWindowType::HOLIDAY_REWARD_CONFIRM);
	box->setCallback(new HolidayRewardConfirmSuiCallback(ServerCore::getZoneServer(), eventId, configVersion, rewardId));
	box->setPromptTitle(toEngine(HolidayRewardLogic::eventMessage(ev, "ConfirmTitle", "Confirm Your Gift")));
	box->setPromptText(text.toString());
	box->setOkButton(true, "Confirm");
	box->setCancelButton(true, "Back");

	ghost->addSuiBox(box);
	player->sendMessage(box->generateMessage());
}

// ---------------------------------------------------------------------------------------------------------------
// Confirmation -> reservation -> delivery
// ---------------------------------------------------------------------------------------------------------------

void HolidayRewardManager::processConfirmation(uint64 playerOid, const String& eventId, const String& configVersion, const String& rewardId) {
	ManagedReference<CreatureObject*> player = resolvePlayer(playerOid);

	if (player == nullptr)
		return;

	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr || !ghost->isOnline() || !isEnabled())
		return;

	EventConfig ev;

	if (!getEvent(eventId, ev))
		return;

	uint32 accountId = ghost->getAccountID();

	if (toStd(configVersion) != HolidayRewardLogic::configVersion(ev)) {
		tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "ConfigChangedMessage", "The gift options have changed. Please choose again.")));
		requestGift(playerOid, false, 300);
		return;
	}

	// Repeated Confirm clicks / duplicate callbacks while a claim is being processed are simply ignored.
	String key = eventId + "|" + String::valueOf(accountId);

	if (!beginProcessing(key))
		return;

	struct Guard {
		HolidayRewardManager* m;
		String k;
		~Guard() { m->endProcessing(k); }
	} guard{this, key};

	ClaimRecord claim;
	bool dbError = false;

	if (!getClaim(eventId, accountId, claim, dbError)) {
		tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "BusyMessage", "The holiday gift is temporarily unavailable. Please try again in a moment.")));
		return;
	}

	if (claim.characterOid != playerOid) {
		tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "NotRecipientMessage",
				"Your Christmas reward has been assigned to the first character on your account that logged in during the event.")));
		return;
	}

	if (claim.state == ClaimState::CLAIMED) {
		tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "AlreadyClaimedMessage", "Your account has already claimed its Christmas 2026 reward package.")));
		return;
	}

	if (claim.state == ClaimState::RECOVERY_REQUIRED) {
		tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "RecoveryMessage",
				"Your holiday reward delivery could not be safely completed. Please contact the Bellum Gero Staff for assistance. Your claim has been recorded.")));
		return;
	}

	if (claim.state == ClaimState::ELIGIBLE) {
		if (!HolidayRewardLogic::isEventActive(ev, static_cast<int64>(time(nullptr)))) {
			tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "EventExpiredMessage", "The Christmas 2026 reward event has ended.")));
			return;
		}

		RewardDef selected;

		if (!ev.selectableRewards.empty() && !validateSelection(eventId, rewardId, selected))
			return; // not a server-defined choice: ignored, nothing consumed

		String error;

		if (!preflightRewards(ev, error)) {
			this->error() << "event '" << eventId << "' cannot be delivered: " << error;
			tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "BusyMessage", "The holiday gift is temporarily unavailable. Please try again later.")));
			return;
		}

		int needed = (int)ev.guaranteedRewards.size() + (ev.selectableRewards.empty() ? 0 : 1);

		// Capacity first: nothing is reserved or created when there is not room for the whole package.
		if (!hasInventoryRoom(player, needed)) {
			tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "InventoryFullMessage",
					"Please make sufficient inventory space to receive both Christmas gifts. Your reward remains available.")));

			// Nothing was reserved. Offer the selection again so the player can free space and retry without relogging.
			requestGift(playerOid, false, 1500);
			return;
		}

		ReserveResult rr = reserveClaim(eventId, accountId, playerOid, rewardId);

		if (rr.result != OP_OK && rr.result != OP_OK_RESUMED) {
			if (rr.result == OP_ALREADY_RESERVED_DIFFERENT) {
				tell(player, "Your gift selection has already been recorded.");
			} else if (rr.result == OP_EVENT_NOT_ACTIVE) {
				tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "EventExpiredMessage", "The Christmas 2026 reward event has ended.")));
			} else {
				warning() << "event '" << eventId << "' account " << accountId << ": reservation refused (" << resultName(rr.result) << ")";
				tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "BusyMessage", "The holiday gift is temporarily unavailable. Please try again in a moment.")));
			}

			return;
		}

		claim = rr.claim;

		// Capacity may have changed while reserving: re-check immediately before delivery and back out cleanly if needed.
		if (!hasInventoryRoom(player, needed)) {
			tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "InventoryFullMessage",
					"Please make sufficient inventory space to receive both Christmas gifts. Your reward remains available.")));

			if (HolidayRewardLogic::decideNoRoomAction(claim.state, HolidayRewardLogic::isEventActive(ev, static_cast<int64>(time(nullptr)))) ==
					HolidayRewardLogic::NoRoomAction::RELEASE_AND_REOFFER) {
				releaseReservation(claim.claimId);
				requestGift(playerOid, false, 1500);
			}

			return;
		}
	}

	// RESERVED (including a repeated confirmation) and DELIVERY_PENDING both continue here; the frozen selection is used.
	deliverClaim(player, ev, claim);
}

bool HolidayRewardManager::deliverClaim(CreatureObject* player, const EventConfig& ev, ClaimRecord claim) {
	uint64 playerOid = player->getObjectID();

	// The reward definitions this claim was reserved against must still be the ones configured.
	if (toStd(claim.configVersion) != HolidayRewardLogic::configVersion(ev)) {
		error() << "claim " << claim.claimId << ": reward configuration changed since reservation; refusing automatic delivery";
		tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "RecoveryMessage",
				"Your holiday reward delivery could not be safely completed. Please contact the Bellum Gero Staff for assistance. Your claim has been recorded.")));
		return false;
	}

	std::vector<DeliveryRecord> slots;

	if (!getDeliveries(claim.claimId, slots) || slots.empty()) {
		error() << "claim " << claim.claimId << ": delivery rows missing or unreadable";
		return false;
	}

	int remaining = 0;

	for (const DeliveryRecord& d : slots) {
		if (d.state == DeliveryState::PLANNED)
			++remaining;
	}

	String fullMessage = toEngine(HolidayRewardLogic::eventMessage(ev, "InventoryFullMessage",
			"Please make sufficient inventory space to receive both Christmas gifts. Your reward remains available."));

	if (claim.state == ClaimState::RESERVED) {
		if (!hasInventoryRoom(player, remaining)) {
			tell(player, fullMessage);

			// Nothing was started, so while the event is active the player may choose again. After the event has ended the
			// reservation is KEPT: releasing it would forfeit a claim that was validly reserved in time.
			if (HolidayRewardLogic::decideNoRoomAction(claim.state, HolidayRewardLogic::isEventActive(ev, static_cast<int64>(time(nullptr)))) ==
					HolidayRewardLogic::NoRoomAction::RELEASE_AND_REOFFER) {
				releaseReservation(claim.claimId);
				requestGift(playerOid, false, 1500);
			}

			return false;
		}

		OpResult b = beginDelivery(claim.claimId);

		if (b != OP_OK) {
			if (b != OP_LOST_RACE)
				warning() << "claim " << claim.claimId << ": could not begin delivery (" << resultName(b) << ")";

			return false;
		}

		claim.state = ClaimState::DELIVERY_PENDING;
	} else if (claim.state == ClaimState::DELIVERY_PENDING) {
		if (remaining > 0 && !hasInventoryRoom(player, remaining)) {
			tell(player, fullMessage);
			return false; // state unchanged; retry after making room
		}
	} else {
		return false;
	}

	for (const DeliveryRecord& slot : slots) {
		if (slot.state == DeliveryState::CONFIRMED)
			continue;

		RewardDef def;

		if (!findReward(ev, slot.rewardId, def)) {
			markRecoveryRequired(claim.claimId, "reward definition missing for slot " + String::valueOf(slot.slotId));
			tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "RecoveryMessage",
					"Your holiday reward delivery could not be safely completed. Please contact the Bellum Gero Staff for assistance. Your claim has been recorded.")));
			return false;
		}

		SlotOutcome outcome = SLOT_ERROR;

		switch (slot.state) {
		case DeliveryState::PLANNED:
			outcome = deliverNewSlot(player, ev, claim, slot, def);
			break;

		case DeliveryState::CREATING:
		case DeliveryState::CREATED:
			outcome = reconcileSlot(player, claim, slot);
			break;

		default: // RECOVERY_REQUIRED or unreadable
			outcome = SLOT_AMBIGUOUS;
			break;
		}

		if (outcome == SLOT_OK)
			continue;

		if (outcome == SLOT_RETRY_LATER) {
			tell(player, fullMessage);
		} else if (outcome == SLOT_AMBIGUOUS) {
			markRecoveryRequired(claim.claimId, "ambiguous delivery of slot " + String::valueOf(slot.slotId));
			tell(player, toEngine(HolidayRewardLogic::eventMessage(ev, "RecoveryMessage",
					"Your holiday reward delivery could not be safely completed. Please contact the Bellum Gero Staff for assistance. Your claim has been recorded.")));
		}

		return false;
	}

	// Every slot is CONFIRMED (or reconciled to CONFIRMED): only now may the claim complete.
	OpResult c = completeClaim(claim.claimId);

	if (c != OP_OK) {
		if (c != OP_LOST_RACE)
			warning() << "claim " << claim.claimId << ": completion refused (" << resultName(c) << ")";

		return false;
	}

	info(true) << "event '" << claim.eventId << "' account " << claim.accountId << ": package delivered to character " << playerOid << " (claim " << claim.claimId << ")";

	// The success message is only ever sent after the claim is durably CLAIMED.
	tell(player, deliveredMessage(ev, claim));

	// Another overlapping event may be waiting; offer it after a short pause rather than stacking windows.
	requestGift(playerOid, false, 4000);

	return true;
}

// ---------------------------------------------------------------------------------------------------------------
// One slot: create, transfer, record
// ---------------------------------------------------------------------------------------------------------------

bool HolidayRewardManager::transferToInventory(CreatureObject* player, TangibleObject* item) {
	Locker playerLocker(player);
	Locker itemLocker(item, player);

	ManagedReference<SceneObject*> inventory = player->getSlottedObject("inventory");

	if (inventory == nullptr)
		return false;

	// allowOverflow is false: a full inventory makes this fail instead of silently exceeding capacity or dropping the item.
	if (!inventory->transferObject(item, -1, true))
		return false;

	inventory->broadcastObject(item, true);
	item->updateToDatabase();

	return true;
}

ManagedReference<TangibleObject*> HolidayRewardManager::createRewardObject(CreatureObject* recipient, const RewardDef& def, uint64 objectId, const String& persistentId, String& error) {
	ZoneServer* zoneServer = ServerCore::getZoneServer();

	if (zoneServer == nullptr) {
		error = "zone server unavailable";
		return nullptr;
	}

	ManagedReference<TangibleObject*> item;

	if (def.rewardType == "power_crystal") {
		// Existing generation pipeline: the normal loot item for a power crystal, generated at the top of the level range so it
		// is a natural Flawless crystal (level >= 330), then verified. Nothing is renamed and no stat is invented here.
		ManagedReference<LootManager*> lootManager = zoneServer->getLootManager();

		if (lootManager == nullptr) {
			error = "loot manager unavailable";
			return nullptr;
		}

		auto lootItem = lootManager->getLootMap()->getLootItemTemplate(POWER_CRYSTAL_LOOT_ITEM);

		if (lootItem == nullptr) {
			error = "power crystal loot item missing";
			return nullptr;
		}

		const bool flawless = (def.quality == "flawless");
		int wantedQuality = flawless ? LightsaberCrystalComponent::FLAWLESS : LightsaberCrystalComponent::PREMIUM;

		TransactionLog trx(TrxCode::VETERANREWARD, recipient);

		item = lootManager->createLootObject(trx, lootItem, flawless ? (int)LootManager::LEVELMAX : 300, true, objectId);

		if (item == nullptr) {
			error = "loot manager could not create the crystal";
			return nullptr;
		}

		LightsaberCrystalComponent* crystal = cast<LightsaberCrystalComponent*>(item.get());

		if (crystal == nullptr || crystal->getColor() != 31) {
			item->destroyObjectFromDatabase(true);
			error = "generated object is not a power crystal";
			return nullptr;
		}

		// Normally already at the wanted tier. If not, use the same existing mechanism the rare-quality roll uses: move the
		// item level into the tier's range and let the crystal regenerate its own stats.
		if (crystal->getQuality() != wantedQuality) {
			Locker crystalLocker(crystal);
			crystal->setItemLevel(flawless ? 330 + System::random(20) : 280 + System::random(49));
			crystal->generateCrystalStats();
		}

		if (crystal->getQuality() != wantedQuality || crystal->getOwnerID() != 0) {
			item->destroyObjectFromDatabase(true);
			error = "generated crystal is not an untuned crystal of the requested quality";
			return nullptr;
		}

		info(true) << "crystal generated for " << persistentId << ": quality=" << crystal->getQuality() << " damage=" << crystal->getDamage()
				<< " attackSpeed=" << crystal->getAttackSpeed() << " forceCost=" << crystal->getForceCost() << " sacHealth=" << crystal->getSacHealth()
				<< " sacAction=" << crystal->getSacAction() << " sacMind=" << crystal->getSacMind() << " woundChance=" << crystal->getWoundChance()
				<< " condition=" << crystal->getMaxCondition() << " owner=" << crystal->getOwnerID() << " oid=" << objectId;
	} else if (def.rewardType == "item" || def.rewardType == "resource_deed") {
		String path = (def.rewardType == "resource_deed" && def.templatePath.empty()) ? String(RESOURCE_DEED_TEMPLATE) : toEngine(def.templatePath);

		item = zoneServer->createObject(path.hashCode(), 2, objectId).castTo<TangibleObject*>();

		if (item == nullptr) {
			error = String("could not create ") + path;
			return nullptr;
		}

		if (def.rewardType == "resource_deed" && cast<ResourceDeed*>(item.get()) == nullptr) {
			item->destroyObjectFromDatabase(true);
			error = "template is not a resource deed";
			return nullptr;
		}
	} else {
		error = String("unsupported reward type ") + toEngine(def.rewardType);
		return nullptr;
	}

	if (item->getObjectID() != objectId) {
		// The id is what recovery relies on. Refuse rather than deliver an object recovery could not find.
		error = "object was created with an unexpected id";
		item->destroyObjectFromDatabase(true);
		return nullptr;
	}

	// The persistent marker that lets recovery PROVE this object belongs to this delivery slot.
	Locker markerLocker(item);
	item->setLuaStringData(DELIVERY_MARKER_KEY, persistentId);

	return item;
}

HolidayRewardManager::SlotOutcome HolidayRewardManager::deliverNewSlot(CreatureObject* player, const EventConfig&, const ClaimRecord& claim, const DeliveryRecord& slot, const RewardDef& def) {
	uint64 objectId = ObjectManager::instance()->getNextObjectID("sceneobjects");

	// Intent and planned id are made durable BEFORE the object exists.
	OpResult started = recordDeliveryStarted(claim.claimId, slot.slotId, objectId);

	if (started == OP_LOST_RACE || started == OP_INCOMPLETE)
		return SLOT_LOST_RACE;

	if (started != OP_OK)
		return SLOT_ERROR; // nothing was created; the slot is still PLANNED

	String error;
	ManagedReference<TangibleObject*> item = createRewardObject(player, def, objectId, slot.persistentDeliveryId, error);

	if (item == nullptr) {
		this->error() << "claim " << claim.claimId << " slot " << slot.slotId << ": creation failed: " << error;

		// Creation reported failure. Prove no object exists under the planned id before returning the slot to PLANNED.
		ZoneServer* zoneServer = ServerCore::getZoneServer();
		ManagedReference<SceneObject*> leftover = zoneServer != nullptr ? zoneServer->getObject(objectId) : nullptr;

		if (leftover == nullptr) {
			recordDeliveryCreationFailed(claim.claimId, slot.slotId);
			return SLOT_RETRY_LATER;
		}

		return SLOT_AMBIGUOUS;
	}

	if (!transferToInventory(player, item)) {
		// The object has never been placed anywhere reachable, so destroying it is safe, and the slot can be retried.
		Locker cleanup(item);
		item->destroyObjectFromDatabase(true);
		cleanup.release();

		recordDeliveryCreationFailed(claim.claimId, slot.slotId);
		return SLOT_RETRY_LATER;
	}

	OpResult created = recordDeliveryCreated(claim.claimId, slot.slotId, objectId);
	OpResult confirmed = created == OP_OK ? recordDeliveryConfirmed(claim.claimId, slot.slotId) : created;

	if (confirmed != OP_OK) {
		// The item is in the inventory but the bookkeeping did not complete (database problem). The slot stays CREATING/CREATED
		// with its object id, so the next run finds the object by id, proves it is ours and finishes the record. No second item.
		warning() << "claim " << claim.claimId << " slot " << slot.slotId << ": item delivered but record incomplete (" << resultName(confirmed) << "); will reconcile";
		return SLOT_ERROR;
	}

	return SLOT_OK;
}

HolidayRewardManager::SlotOutcome HolidayRewardManager::reconcileSlot(CreatureObject* player, const ClaimRecord& claim, const DeliveryRecord& slot) {
	// No planned id recorded: nothing can be looked up, so the outcome is unknowable.
	if (slot.createdObjectId == 0)
		return SLOT_AMBIGUOUS;

	ZoneServer* zoneServer = ServerCore::getZoneServer();

	if (zoneServer == nullptr)
		return SLOT_ERROR;

	ManagedReference<SceneObject*> found = zoneServer->getObject(slot.createdObjectId);

	// Not found: it may never have been persisted, or it may have been consumed after delivery. Cannot tell: never recreate.
	if (found == nullptr)
		return SLOT_AMBIGUOUS;

	TangibleObject* item = found->asTangibleObject();

	// Found, but not provably this slot's object (the id may have been re-issued after a crash): never trust the id alone.
	if (item == nullptr || toStd(item->getLuaStringData(DELIVERY_MARKER_KEY)) != toStd(slot.persistentDeliveryId))
		return SLOT_AMBIGUOUS;

	if (slot.state == DeliveryState::CREATING) {
		// The object exists and is ours. If it was never placed anywhere, finish the transfer; otherwise it was delivered.
		if (item->getParent().get() == nullptr) {
			if (!transferToInventory(player, item))
				return SLOT_RETRY_LATER;
		}

		OpResult created = recordDeliveryCreated(claim.claimId, slot.slotId, slot.createdObjectId);

		if (created != OP_OK)
			return created == OP_LOST_RACE ? SLOT_LOST_RACE : SLOT_ERROR;
	}

	OpResult confirmed = recordDeliveryConfirmed(claim.claimId, slot.slotId);

	if (confirmed == OP_OK)
		return SLOT_OK;

	return confirmed == OP_LOST_RACE ? SLOT_LOST_RACE : SLOT_ERROR;
}

// ---------------------------------------------------------------------------------------------------------------
// Administrator recovery (explicit, audited, never creates a new entitlement)
// ---------------------------------------------------------------------------------------------------------------

HolidayRewardManager::OpResult HolidayRewardManager::adminResolveSlot(uint64 claimId, uint32 slotId, const String& action, const String& adminName, uint64 adminOid, const String& reason) {
	if (reason.length() < 8)
		return OP_INVALID_SELECTION; // a written reason is mandatory

	bool confirm = (action == "confirm");

	if (!confirm && action != "retry")
		return OP_INVALID_SELECTION;

	ClaimRecord claim;

	if (!selectClaimById(claimId, claim))
		return OP_DB_ERROR;

	if (!claim.found)
		return OP_NO_CLAIM;

	if (claim.state != ClaimState::RECOVERY_REQUIRED)
		return OP_INVALID_STATE; // only an ambiguous claim may be resolved this way

	std::vector<DeliveryRecord> slots;

	if (!getDeliveries(claimId, slots))
		return OP_DB_ERROR;

	bool slotFound = false;

	for (const DeliveryRecord& d : slots) {
		if (d.slotId == slotId) {
			slotFound = (d.state == DeliveryState::RECOVERY_REQUIRED);
			break;
		}
	}

	if (!slotFound)
		return OP_INVALID_STATE;

	String note = String("admin ") + adminName + " (" + String::valueOf(adminOid) + ") " + action + ": " + reason;

	warning() << "ADMIN RECOVERY claim " << claimId << " slot " << slotId << " " << note;

	OpResult r = transitionDelivery(claimId, slotId, DeliveryState::RECOVERY_REQUIRED, confirm ? DeliveryState::CONFIRMED : DeliveryState::PLANNED,
			confirm ? String("d.`confirmed_at` = NOW(), d.`recovery_note` = '") + sqlEscape(note.length() > 240 ? note.subString(0, 240) : note) + "'"
					: String("d.`created_object_id` = NULL, d.`recovery_note` = '") + sqlEscape(note.length() > 240 ? note.subString(0, 240) : note) + "'",
			"'RECOVERY_REQUIRED'", note);

	if (r != OP_OK)
		return r;

	auditRaw(claimId, claim.eventId, claim.accountId, claim.characterOid, "ADMIN_RECOVERY", "RECOVERY_REQUIRED", confirm ? "CONFIRMED" : "PLANNED", note);

	if (!getDeliveries(claimId, slots))
		return OP_DB_ERROR;

	for (const DeliveryRecord& d : slots) {
		if (d.state == DeliveryState::RECOVERY_REQUIRED)
			return OP_OK; // more ambiguous slots remain; the claim stays RECOVERY_REQUIRED
	}

	// No ambiguous slot left: the claim returns to DELIVERY_PENDING (NEVER to ELIGIBLE). The recipient's next login or /claimgift
	// delivers whatever is still PLANNED and completes the claim; already confirmed slots are never repeated.
	return transitionClaim(claimId, ClaimState::RECOVERY_REQUIRED, ClaimState::DELIVERY_PENDING, "", "", note);
}

String HolidayRewardManager::describeClaimById(uint64 claimId) {
	ClaimRecord claim;

	if (!selectClaimById(claimId, claim))
		return "Database error reading the claim.";

	if (!claim.found)
		return "No such claim.";

	return describeAccount(claim.eventId, claim.accountId);
}
