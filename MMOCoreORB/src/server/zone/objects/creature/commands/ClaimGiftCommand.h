/*
 * ClaimGiftCommand.h
 *
 * Bellum Gero "/claimgift": reopens the holiday gift selection (or resumes an interrupted delivery) for the DESIGNATED recipient.
 *
 * It grants nothing by itself. It only asks HolidayRewardManager to run exactly the same checks as the login path (server time,
 * event active, account eligibility, designated recipient, persistent claim state) and then open the normal selection window; the
 * claim is still reserved only after the explicit Confirm in the second window. Non-recipients, completed accounts, expired events
 * and recovery-required claims just get the corresponding message.
 *
 * CLIENT NOTE: a typed slash command only reaches the server if the client's datatables/command/command_table.iff has a row for
 * it (that table lives in bg_custom1.tre). This command is registered server side so it works the moment such a row exists; until
 * then players reopen an unclaimed selection by relogging with the designated character.
 */

#ifndef CLAIMGIFTCOMMAND_H_
#define CLAIMGIFTCOMMAND_H_

#include "server/zone/objects/creature/commands/QueueCommand.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/managers/holidayreward/HolidayRewardManager.h"

class ClaimGiftCommand : public QueueCommand {
public:
	ClaimGiftCommand(const String& name, ZoneProcessServer* server) : QueueCommand(name, server) {
	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {
		if (creature == nullptr || !creature->isPlayerCreature())
			return GENERALERROR;

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		HolidayRewardManager::instance()->requestGift(creature->getObjectID(), true, 0);

		return SUCCESS;
	}
};

#endif /* CLAIMGIFTCOMMAND_H_ */
