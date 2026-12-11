/*
 * HolidayRewardsCommand.h
 *
 * Bellum Gero "/holidayrewards" -- READ-ONLY diagnostics for the Holiday Login Reward Framework.
 *
 *   /holidayrewards status
 *       framework state, loaded events, and per-event counts (assigned / eligible / reserved / claimed / recovery)
 *   /holidayrewards account <eventId> <accountId>
 *       the designated recipient, claim state and delivery slots for one account
 *   /holidayrewards claim <claimId>
 *   /holidayrewards recover <claimId> <slot> confirm|retry <reason>
 *
 * Only 'recover' mutates anything, and only to record a staff-verified outcome for one ambiguous delivery slot. There is intentionally
 * no reset, reassign or reissue subcommand.
 * Requires admin level 15 and the "admin" ability (same gate as /worldreset).
 */

#ifndef HOLIDAYREWARDSCOMMAND_H_
#define HOLIDAYREWARDSCOMMAND_H_

#include "server/zone/objects/creature/commands/QueueCommand.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/managers/holidayreward/HolidayRewardManager.h"

class HolidayRewardsCommand : public QueueCommand {
public:
	static constexpr int REQUIRED_ADMIN_LEVEL = 15;

	HolidayRewardsCommand(const String& name, ZoneProcessServer* server) : QueueCommand(name, server) {
		setCharacterAbility("admin");
	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {
		if (creature == nullptr)
			return GENERALERROR;

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		StringTokenizer args(arguments.toString());
		args.setDelimeter(" ");

		return runDiagnostics(creature, args);
	}

	// Shared by /holidayrewards and the existing admin command's "/object holidayrewards ..." entry point (the client
	// already knows /object, whereas a new slash command needs a client command_table row). Performs the permission check.
	static int runDiagnostics(CreatureObject* creature, StringTokenizer& args) {
		PlayerObject* ghost = creature->getPlayerObject();

		if (ghost == nullptr || (int)ghost->getAdminLevel() < REQUIRED_ADMIN_LEVEL || !ghost->hasAbility("admin")) {
			creature->sendSystemMessage("You are not authorized to use this command.");
			return INSUFFICIENTPERMISSION;
		}

		String sub;

		if (args.hasMoreTokens())
			args.getStringToken(sub);

		sub = sub.toLowerCase();

		HolidayRewardManager* manager = HolidayRewardManager::instance();

		if (sub == "status") {
			sendLines(creature, manager->describeStatus());
			return SUCCESS;
		}

		if (sub == "account") {
			String eventId;
			uint32 accountId = 0;

			if (args.hasMoreTokens())
				args.getStringToken(eventId);

			if (args.hasMoreTokens())
				accountId = args.getIntToken();

			if (eventId.isEmpty() || accountId == 0) {
				creature->sendSystemMessage("Usage: holidayrewards account <eventId> <accountId>");
				return SUCCESS;
			}

			sendLines(creature, manager->describeAccount(eventId, accountId));
			return SUCCESS;
		}

		if (sub == "claim") {
			uint64 claimId = args.hasMoreTokens() ? args.getUnsignedLongToken() : 0;

			if (claimId == 0) {
				creature->sendSystemMessage("Usage: holidayrewards claim <claimId>");
				return SUCCESS;
			}

			sendLines(creature, manager->describeClaimById(claimId));
			return SUCCESS;
		}

		// The ONLY mutating subcommand: explicit, audited resolution of ONE ambiguous delivery slot of a RECOVERY_REQUIRED claim.
		// It can never reset a claim to eligible or issue a new package; it only records what staff verified in the game world.
		//   holidayrewards recover <claimId> <slot> confirm <reason>   (staff verified the item exists)
		//   holidayrewards recover <claimId> <slot> retry   <reason>   (staff verified the item was never created)
		if (sub == "recover") {
			uint64 claimId = args.hasMoreTokens() ? args.getUnsignedLongToken() : 0;
			uint32 slotId = args.hasMoreTokens() ? (uint32)args.getIntToken() : 0;
			String action;

			if (args.hasMoreTokens())
				args.getStringToken(action);

			action = action.toLowerCase();

			String reason = args.hasMoreTokens() ? args.getRemainingString().trim() : String("");

			if (claimId == 0 || slotId == 0 || (action != "confirm" && action != "retry") || reason.length() < 8) {
				creature->sendSystemMessage("Usage: holidayrewards recover <claimId> <slot> confirm|retry <reason, at least 8 characters>");
				creature->sendSystemMessage("Use 'holidayrewards claim <claimId>' first and verify in the game world whether the item exists.");
				return SUCCESS;
			}

			HolidayRewardManager::OpResult r = manager->adminResolveSlot(claimId, slotId, action, creature->getFirstName(), creature->getObjectID(), reason);

			creature->sendSystemMessage(String("Recovery result: ") + HolidayRewardManager::resultName(r));

			if (r == HolidayRewardManager::OP_OK)
				sendLines(creature, manager->describeClaimById(claimId));

			return SUCCESS;
		}

		creature->sendSystemMessage("Usage: holidayrewards status | account <eventId> <accountId> | claim <claimId> | recover <claimId> <slot> confirm|retry <reason>");

		return SUCCESS;
	}

private:
	static void sendLines(CreatureObject* creature, const String& text) {
		StringTokenizer lines(text);
		lines.setDelimeter("\n");

		while (lines.hasMoreTokens()) {
			String line;
			lines.getStringToken(line);

			if (!line.isEmpty())
				creature->sendSystemMessage(line);
		}
	}
};

#endif /* HOLIDAYREWARDSCOMMAND_H_ */
