/*
 * FactionXPExchangeSuiCallbacks.h
 *
 * Bellum Gero Faction Experience Exchange: window callbacks.
 *
 * Everything that decides a conversion (NPC, session token, view, XP type behind each row, the txLines being confirmed) is fixed on
 * the SERVER when the window is created and stored in the callback object. The client only reports which button was pressed, the
 * highlighted row index (range checked, mapped back through the server side list) and, for the amount window, the typed text
 * (parsed strictly). The callbacks do no database or locking work: they hand over to FactionXPExchangeManager, which runs
 * everything on the slowQueue and re-validates it.
 */

#ifndef FACTIONXPEXCHANGESUICALLBACKS_H_
#define FACTIONXPEXCHANGESUICALLBACKS_H_

#include <vector>

#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/objects/player/sui/SuiBox.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "FactionXPExchangeManager.h"

class FxeListSuiCallback : public SuiCallback {
	uint64 npcOid;
	uint64 token;
	String view;
	Vector<String> typeIds; // row index -> XP type id; "*" = every eligible type shown

public:
	FxeListSuiCallback(ZoneServer* server, uint64 npc, uint64 tok, const String& v, const Vector<String>& ids)
			: SuiCallback(server), npcOid(npc), token(tok), view(v), typeIds(ids) {
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		if (player == nullptr || suiBox == nullptr || !suiBox->isListBox() || eventIndex == 1 || args == nullptr || args->size() < 1)
			return;

		int index = -1;

		try {
			index = Integer::valueOf(args->get(0).toString());
		} catch (Exception&) {
			return;
		}

		if (index < 0 || index >= typeIds.size())
			return;

		FactionXPExchangeManager::instance()->requestTypeChosen(player->getObjectID(), npcOid, token, view, typeIds.get(index));
	}
};

class FxeModeSuiCallback : public SuiCallback {
	uint64 npcOid;
	uint64 token;
	String view;
	String xpType;

public:
	FxeModeSuiCallback(ZoneServer* server, uint64 npc, uint64 tok, const String& v, const String& type)
			: SuiCallback(server), npcOid(npc), token(tok), view(v), xpType(type) {
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		if (player == nullptr || suiBox == nullptr || !suiBox->isListBox() || eventIndex == 1 || args == nullptr || args->size() < 1)
			return;

		int index = -1;

		try {
			index = Integer::valueOf(args->get(0).toString());
		} catch (Exception&) {
			return;
		}

		if (index != 0 && index != 1)
			return;

		FactionXPExchangeManager::instance()->requestModeChosen(player->getObjectID(), npcOid, token, view, xpType, index == 1);
	}
};

class FxeAmountSuiCallback : public SuiCallback {
	uint64 npcOid;
	uint64 token;
	String view;
	String xpType;

public:
	FxeAmountSuiCallback(ZoneServer* server, uint64 npc, uint64 tok, const String& v, const String& type)
			: SuiCallback(server), npcOid(npc), token(tok), view(v), xpType(type) {
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		if (player == nullptr || suiBox == nullptr || !suiBox->isInputBox() || eventIndex == 1 || args == nullptr || args->size() < 1)
			return;

		FactionXPExchangeManager::instance()->requestAmountEntered(player->getObjectID(), npcOid, token, view, xpType, args->get(0).toString());
	}
};

class FxeConfirmSuiCallback : public SuiCallback {
	uint64 npcOid;
	uint64 token;
	uint64 confirmId;
	String view;
	std::vector<FactionXPExchangeLogic::QuoteLine> txLines;

public:
	FxeConfirmSuiCallback(ZoneServer* server, uint64 npc, uint64 tok, uint64 confirm, const String& v, const std::vector<FactionXPExchangeLogic::QuoteLine>& q)
			: SuiCallback(server), npcOid(npc), token(tok), confirmId(confirm), view(v), txLines(q) {
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		// Cancel or closing the window: nothing was deducted, nothing is awarded.
		if (player == nullptr || suiBox == nullptr || !suiBox->isMessageBox() || eventIndex == 1)
			return;

		FactionXPExchangeManager::instance()->requestConfirm(player->getObjectID(), npcOid, token, confirmId, view, txLines);
	}
};

class FxeInfoSuiCallback : public SuiCallback {
public:
	FxeInfoSuiCallback(ZoneServer* server) : SuiCallback(server) {
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
	}
};

#endif /* FACTIONXPEXCHANGESUICALLBACKS_H_ */
