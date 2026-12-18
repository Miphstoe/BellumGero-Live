/*
 * HolidayRewardSuiCallbacks.h
 *
 * Bellum Gero Holiday Login Rewards: selection list and confirmation dialog callbacks.
 *
 * Everything that decides a reward (event id, configuration version, the reward id behind each list row) is captured on the
 * SERVER when the window is created and stored in the callback object. The client only reports which button was pressed and
 * which row index was highlighted; the index is range checked and mapped back through the server-side list. A callback is bound
 * to exactly one window instance, and the SUI framework removes a window from the player's open windows once it has answered,
 * so a replayed or forged answer for a closed window finds nothing to act on.
 *
 * The callbacks do no database or locking work: they hand over to HolidayRewardManager, which runs it on the slowQueue.
 */

#ifndef HOLIDAYREWARDSUICALLBACKS_H_
#define HOLIDAYREWARDSUICALLBACKS_H_

#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "HolidayRewardManager.h"

class HolidayRewardSelectSuiCallback : public SuiCallback {
	String eventId;
	String configVersion;
	Vector<String> rewardIds; // row index -> server-side reward id, fixed when the window was built

public:
	HolidayRewardSelectSuiCallback(ZoneServer* server, const String& event, const String& version, const Vector<String>& ids)
			: SuiCallback(server), eventId(event), configVersion(version), rewardIds(ids) {
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		if (player == nullptr || suiBox == nullptr || !suiBox->isListBox())
			return;

		// Cancel / closing the window never consumes eligibility; the player can reopen it (relog or /claimgift).
		if (eventIndex == 1)
			return;

		if (args == nullptr || args->size() < 1)
			return;

		int index = -1;

		try {
			index = Integer::valueOf(args->get(0).toString());
		} catch (Exception&) {
			return;
		}

		if (index < 0 || index >= rewardIds.size())
			return;

		HolidayRewardManager::instance()->requestConfirmationWindow(player->getObjectID(), eventId, configVersion, rewardIds.get(index));
	}
};

class HolidayRewardConfirmSuiCallback : public SuiCallback {
	String eventId;
	String configVersion;
	String rewardId;

public:
	HolidayRewardConfirmSuiCallback(ZoneServer* server, const String& event, const String& version, const String& reward)
			: SuiCallback(server), eventId(event), configVersion(version), rewardId(reward) {
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		if (player == nullptr || suiBox == nullptr || !suiBox->isMessageBox())
			return;

		// "Back" (or closing the window): nothing is reserved, show the selection list again.
		if (eventIndex == 1) {
			HolidayRewardManager::instance()->requestGift(player->getObjectID(), false, 300);
			return;
		}

		HolidayRewardManager::instance()->requestClaimProcessing(player->getObjectID(), eventId, configVersion, rewardId);
	}
};

#endif /* HOLIDAYREWARDSUICALLBACKS_H_ */
