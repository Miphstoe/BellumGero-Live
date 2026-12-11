/*
 * HolidayRewardLogic.h
 *
 * Bellum Gero Holiday Login Reward Framework - pure (engine-free) logic.
 *
 * Everything in here is deterministic and free of engine, Lua and database dependencies so it can be unit tested
 * (see src/tests/HolidayRewardLogicTest.cpp). The manager (HolidayRewardManager) layers Lua loading, MariaDB
 * access and the login hook on top of it.
 *
 * All timestamps are UTC epoch seconds. Event windows are [startUtc, endUtc): start inclusive, end exclusive.
 */

#ifndef HOLIDAYREWARDLOGIC_H_
#define HOLIDAYREWARDLOGIC_H_

#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace HolidayRewardLogic {

// ---------------------------------------------------------------------------------------------------------
// Time
// ---------------------------------------------------------------------------------------------------------

// Days since 1970-01-01 for a proleptic Gregorian civil date (Howard Hinnant's algorithm). No libc time zone use.
inline int64_t daysFromCivil(int64_t y, unsigned m, unsigned d) {
	y -= m <= 2;
	const int64_t era = (y >= 0 ? y : y - 399) / 400;
	const unsigned yoe = static_cast<unsigned>(y - era * 400);
	const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
	const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

inline bool isLeapYear(int y) {
	return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

inline int daysInMonth(int y, int m) {
	static const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

	if (m < 1 || m > 12)
		return 0;

	return (m == 2 && isLeapYear(y)) ? 29 : days[m - 1];
}

// Strict parser for "YYYY-MM-DDTHH:MM:SSZ" (UTC only; offsets and local times are rejected on purpose so the
// configured instant can never depend on the server's time zone or on daylight saving rules).
inline bool parseUtcIso8601(const std::string& s, int64_t& out) {
	if (s.size() != 20)
		return false;

	if (s[4] != '-' || s[7] != '-' || s[10] != 'T' || s[13] != ':' || s[16] != ':' || s[19] != 'Z')
		return false;

	auto num = [&s](size_t pos, size_t len, int& v) -> bool {
		v = 0;

		for (size_t i = pos; i < pos + len; ++i) {
			if (s[i] < '0' || s[i] > '9')
				return false;

			v = v * 10 + (s[i] - '0');
		}

		return true;
	};

	int year, month, day, hour, minute, second;

	if (!num(0, 4, year) || !num(5, 2, month) || !num(8, 2, day) || !num(11, 2, hour) || !num(14, 2, minute) || !num(17, 2, second))
		return false;

	if (year < 1970 || year > 2200 || month < 1 || month > 12 || day < 1 || day > daysInMonth(year, month))
		return false;

	if (hour > 23 || minute > 59 || second > 59)
		return false;

	out = daysFromCivil(year, static_cast<unsigned>(month), static_cast<unsigned>(day)) * 86400 + hour * 3600 + minute * 60 + second;

	return true;
}

inline std::string formatUtcIso8601(int64_t t) {
	int64_t days = t / 86400;
	int64_t rem = t % 86400;

	if (rem < 0) {
		rem += 86400;
		--days;
	}

	// civil_from_days
	int64_t z = days + 719468;
	const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
	const unsigned doe = static_cast<unsigned>(z - era * 146097);
	const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	int64_t y = static_cast<int64_t>(yoe) + era * 400;
	const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	const unsigned mp = (5 * doy + 2) / 153;
	const unsigned d = doy - (153 * mp + 2) / 5 + 1;
	const unsigned m = mp < 10 ? mp + 3 : mp - 9;
	y += (m <= 2);

	char buf[96];
	snprintf(buf, sizeof(buf), "%04lld-%02u-%02uT%02d:%02d:%02dZ", static_cast<long long>(y), m, d,
			static_cast<int>(rem / 3600), static_cast<int>((rem % 3600) / 60), static_cast<int>(rem % 60));

	return std::string(buf);
}

// ---------------------------------------------------------------------------------------------------------
// Event configuration model
// ---------------------------------------------------------------------------------------------------------

struct RewardDef {
	std::string rewardId;
	std::string rewardType;     // "item" | "power_crystal" | "resource_deed"
	std::string displayName;    // shown in the selection / confirmation windows (defaults to rewardId)
	std::string messageName;    // used inside sentences such as the delivery message (defaults to displayName)
	std::string templatePath;   // item (required) and resource_deed (optional, handler default) only
	std::string quality;        // power_crystal only
	uint32_t quantity = 1;
	uint32_t resourceQuantity = 0; // resource_deed only
	bool untuned = false;       // power_crystal only
};

struct EventConfig {
	bool enabled = false;

	std::string eventId;
	std::string eventName;
	std::string timeZone;       // informational only; all decisions use the UTC instants below

	int64_t startUtc = 0;
	int64_t endUtc = 0;

	bool hasAccountCreationCutoff = false;
	int64_t accountCreationCutoffUtc = 0;
	int minimumAccountAgeDays = 0;

	std::string claimScope = "account";
	int maxClaimsPerAccount = 1;
	std::string recipientPolicy = "first_login";

	std::vector<RewardDef> guaranteedRewards;
	std::vector<RewardDef> selectableRewards;
	int requiredSelections = 1;

	// Player facing text for the future SUI (Phase 3). Never used for any decision.
	std::map<std::string, std::string> messages;
};

inline bool isSafeToken(const std::string& s, size_t maxLen, bool allowPath) {
	if (s.empty() || s.size() > maxLen)
		return false;

	for (char c : s) {
		bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';

		if (allowPath && (c == '/' || c == '.'))
			ok = true;

		if (!ok)
			return false;
	}

	return true;
}

inline bool validateReward(const RewardDef& r, std::vector<std::string>& errors, const std::string& where) {
	bool ok = true;

	if (!isSafeToken(r.rewardId, 64, false)) {
		errors.push_back(where + ": RewardId missing or contains invalid characters");
		ok = false;
	}

	if (r.displayName.size() > 80 || r.messageName.size() > 120) {
		errors.push_back(where + ": DisplayName (max 80) / MessageName (max 120) too long");
		ok = false;
	}

	if (r.quantity < 1 || r.quantity > 1000) {
		errors.push_back(where + ": Quantity must be 1..1000");
		ok = false;
	}

	if (r.rewardType == "item") {
		const std::string suffix = ".iff";

		if (!isSafeToken(r.templatePath, 200, true) || r.templatePath.compare(0, 7, "object/") != 0 || r.templatePath.size() <= suffix.size() ||
				r.templatePath.compare(r.templatePath.size() - suffix.size(), suffix.size(), suffix) != 0) {
			errors.push_back(where + ": item reward needs a Template like object/.../name.iff");
			ok = false;
		}
	} else if (r.rewardType == "power_crystal") {
		if (r.quality != "flawless" && r.quality != "premium") {
			errors.push_back(where + ": power_crystal Quality must be 'flawless' or 'premium'");
			ok = false;
		}
	} else if (r.rewardType == "resource_deed") {
		if (r.resourceQuantity < 1 || r.resourceQuantity > 1000000) {
			errors.push_back(where + ": resource_deed ResourceQuantity must be 1..1000000");
			ok = false;
		}

		// Optional override of the deed template; when empty the delivery handler uses the standard deed.
		if (!r.templatePath.empty() && (!isSafeToken(r.templatePath, 200, true) || r.templatePath.compare(0, 7, "object/") != 0)) {
			errors.push_back(where + ": resource_deed Template must look like object/.../name.iff");
			ok = false;
		}
	} else {
		errors.push_back(where + ": unknown RewardType '" + r.rewardType + "'");
		ok = false;
	}

	return ok;
}

// Returns true when the event is safe to use. Every problem found is appended to errors.
inline bool validateEvent(const EventConfig& ev, std::vector<std::string>& errors) {
	const size_t errorsBefore = errors.size();
	const std::string where = "event '" + ev.eventId + "'";

	auto fail = [&](const std::string& msg) {
		errors.push_back(where + ": " + msg);
	};

	if (!isSafeToken(ev.eventId, 64, false))
		fail("EventId missing or contains characters other than letters, digits, '_' and '-' (max 64)");

	if (ev.eventName.empty() || ev.eventName.size() > 120)
		fail("EventName missing or longer than 120 characters");

	if (ev.startUtc <= 0)
		fail("StartUtc missing or invalid (expected YYYY-MM-DDTHH:MM:SSZ)");

	if (ev.endUtc <= 0)
		fail("EndUtc missing or invalid (expected YYYY-MM-DDTHH:MM:SSZ)");

	if (ev.startUtc > 0 && ev.endUtc > 0 && ev.endUtc <= ev.startUtc)
		fail("EndUtc must be later than StartUtc");

	if (ev.hasAccountCreationCutoff && ev.accountCreationCutoffUtc <= 0)
		fail("AccountCreationCutoffUtc invalid");

	if (ev.minimumAccountAgeDays < 0 || ev.minimumAccountAgeDays > 3650)
		fail("MinimumAccountAgeDays must be 0..3650");

	if (ev.claimScope != "account")
		fail("ClaimScope '" + ev.claimScope + "' is not supported (only 'account')");

	// Only single-claim events are implemented. The schema carries a claim_slot column so multi-claim events can be
	// added later without weakening the one-claim guarantee, but until then anything else fails safe.
	if (ev.maxClaimsPerAccount != 1)
		fail("MaxClaimsPerAccount must be 1 (multi-claim events are not implemented)");

	if (ev.recipientPolicy != "first_login")
		fail("RecipientPolicy '" + ev.recipientPolicy + "' is not supported (only 'first_login')");

	if (ev.guaranteedRewards.empty() && ev.selectableRewards.empty()) {
		fail("no rewards defined");
	}

	if (ev.guaranteedRewards.size() + ev.selectableRewards.size() > 16)
		fail("too many rewards (max 16)");

	if (ev.selectableRewards.empty()) {
		if (ev.requiredSelections != 0)
			fail("RequiredSelections must be 0 when there are no SelectableRewards");
	} else if (ev.requiredSelections != 1) {
		fail("RequiredSelections must be exactly 1 when SelectableRewards exist");
	}

	std::set<std::string> ids;

	for (size_t i = 0; i < ev.guaranteedRewards.size(); ++i) {
		const RewardDef& r = ev.guaranteedRewards[i];

		validateReward(r, errors, where + " GuaranteedRewards[" + std::to_string(i + 1) + "]");

		if (!ids.insert(r.rewardId).second)
			fail("duplicate RewardId '" + r.rewardId + "'");
	}

	for (size_t i = 0; i < ev.selectableRewards.size(); ++i) {
		const RewardDef& r = ev.selectableRewards[i];

		validateReward(r, errors, where + " SelectableRewards[" + std::to_string(i + 1) + "]");

		if (!ids.insert(r.rewardId).second)
			fail("duplicate RewardId '" + r.rewardId + "'");
	}

	return errors.size() == errorsBefore;
}

// ---------------------------------------------------------------------------------------------------------
// Event timeframe and account eligibility
// ---------------------------------------------------------------------------------------------------------

inline bool isEventActive(const EventConfig& ev, int64_t nowUtc) {
	return ev.enabled && nowUtc >= ev.startUtc && nowUtc < ev.endUtc;
}

enum class AccountEligibility {
	ELIGIBLE = 0,
	CREATED_AFTER_CUTOFF,
	TOO_YOUNG,
	UNKNOWN_ACCOUNT
};

// accountCreatedUtc <= 0 means the account row could not be found/read: fail closed.
// An account created exactly AT the cutoff is NOT eligible (must be created strictly before it).
inline AccountEligibility evaluateAccountEligibility(const EventConfig& ev, int64_t accountCreatedUtc, int64_t nowUtc) {
	if (accountCreatedUtc <= 0)
		return AccountEligibility::UNKNOWN_ACCOUNT;

	if (ev.hasAccountCreationCutoff && accountCreatedUtc >= ev.accountCreationCutoffUtc)
		return AccountEligibility::CREATED_AFTER_CUTOFF;

	if (ev.minimumAccountAgeDays > 0 && (nowUtc - accountCreatedUtc) < static_cast<int64_t>(ev.minimumAccountAgeDays) * 86400)
		return AccountEligibility::TOO_YOUNG;

	return AccountEligibility::ELIGIBLE;
}

inline const char* accountEligibilityName(AccountEligibility e) {
	switch (e) {
	case AccountEligibility::ELIGIBLE: return "ELIGIBLE";
	case AccountEligibility::CREATED_AFTER_CUTOFF: return "CREATED_AFTER_CUTOFF";
	case AccountEligibility::TOO_YOUNG: return "TOO_YOUNG";
	case AccountEligibility::UNKNOWN_ACCOUNT: return "UNKNOWN_ACCOUNT";
	}

	return "UNKNOWN";
}

// ---------------------------------------------------------------------------------------------------------
// Claim state machine
// ---------------------------------------------------------------------------------------------------------

enum class ClaimState {
	INVALID = 0,
	ELIGIBLE,           // recipient assigned, nothing selected
	RESERVED,           // selection recorded, delivery not started (selection can still be released)
	DELIVERY_PENDING,   // delivery started; selection is immutable
	CLAIMED,            // every slot confirmed delivered. Terminal.
	RECOVERY_REQUIRED   // interrupted/ambiguous delivery; needs reconciliation
};

inline const char* claimStateName(ClaimState s) {
	switch (s) {
	case ClaimState::ELIGIBLE: return "ELIGIBLE";
	case ClaimState::RESERVED: return "RESERVED";
	case ClaimState::DELIVERY_PENDING: return "DELIVERY_PENDING";
	case ClaimState::CLAIMED: return "CLAIMED";
	case ClaimState::RECOVERY_REQUIRED: return "RECOVERY_REQUIRED";
	default: return "INVALID";
	}
}

inline ClaimState parseClaimState(const std::string& s) {
	if (s == "ELIGIBLE") return ClaimState::ELIGIBLE;
	if (s == "RESERVED") return ClaimState::RESERVED;
	if (s == "DELIVERY_PENDING") return ClaimState::DELIVERY_PENDING;
	if (s == "CLAIMED") return ClaimState::CLAIMED;
	if (s == "RECOVERY_REQUIRED") return ClaimState::RECOVERY_REQUIRED;
	return ClaimState::INVALID;
}

// ELIGIBLE -> RESERVED -> DELIVERY_PENDING -> CLAIMED
//             RESERVED -> ELIGIBLE            (release before any delivery step; capacity check failed, etc.)
//             RESERVED / DELIVERY_PENDING -> RECOVERY_REQUIRED
//             RECOVERY_REQUIRED -> DELIVERY_PENDING | CLAIMED   (explicit, audited recovery only)
// CLAIMED has no outgoing transitions. Nothing ever returns to ELIGIBLE after delivery began.
inline bool isValidClaimTransition(ClaimState from, ClaimState to) {
	switch (from) {
	case ClaimState::ELIGIBLE:
		return to == ClaimState::RESERVED;
	case ClaimState::RESERVED:
		return to == ClaimState::ELIGIBLE || to == ClaimState::DELIVERY_PENDING || to == ClaimState::RECOVERY_REQUIRED;
	case ClaimState::DELIVERY_PENDING:
		return to == ClaimState::CLAIMED || to == ClaimState::RECOVERY_REQUIRED;
	case ClaimState::RECOVERY_REQUIRED:
		return to == ClaimState::DELIVERY_PENDING || to == ClaimState::CLAIMED;
	default:
		return false;
	}
}

// ---------------------------------------------------------------------------------------------------------
// Per-reward delivery state machine
// ---------------------------------------------------------------------------------------------------------

enum class DeliveryState {
	INVALID = 0,
	PLANNED,            // slot exists, nothing created yet. Safe to (re)start.
	CREATING,           // intent recorded BEFORE the object is created. A crash here is ambiguous.
	CREATED,            // object id recorded
	CONFIRMED,          // object persisted in the recipient's inventory. Terminal.
	RECOVERY_REQUIRED
};

inline const char* deliveryStateName(DeliveryState s) {
	switch (s) {
	case DeliveryState::PLANNED: return "PLANNED";
	case DeliveryState::CREATING: return "CREATING";
	case DeliveryState::CREATED: return "CREATED";
	case DeliveryState::CONFIRMED: return "CONFIRMED";
	case DeliveryState::RECOVERY_REQUIRED: return "RECOVERY_REQUIRED";
	default: return "INVALID";
	}
}

inline DeliveryState parseDeliveryState(const std::string& s) {
	if (s == "PLANNED") return DeliveryState::PLANNED;
	if (s == "CREATING") return DeliveryState::CREATING;
	if (s == "CREATED") return DeliveryState::CREATED;
	if (s == "CONFIRMED") return DeliveryState::CONFIRMED;
	if (s == "RECOVERY_REQUIRED") return DeliveryState::RECOVERY_REQUIRED;
	return DeliveryState::INVALID;
}

inline bool isValidDeliveryTransition(DeliveryState from, DeliveryState to) {
	switch (from) {
	case DeliveryState::PLANNED:
		return to == DeliveryState::CREATING;
	case DeliveryState::CREATING:
		// back to PLANNED only when creation provably produced no object
		return to == DeliveryState::CREATED || to == DeliveryState::RECOVERY_REQUIRED || to == DeliveryState::PLANNED;
	case DeliveryState::CREATED:
		return to == DeliveryState::CONFIRMED || to == DeliveryState::RECOVERY_REQUIRED;
	case DeliveryState::RECOVERY_REQUIRED:
		// explicit, audited recovery only: object verified present -> CONFIRMED, verified never created -> PLANNED
		return to == DeliveryState::CONFIRMED || to == DeliveryState::PLANNED;
	default:
		return false;
	}
}

// ---------------------------------------------------------------------------------------------------------
// Immutable package snapshot / configuration version
// ---------------------------------------------------------------------------------------------------------

inline uint64_t fnv1a64(const std::string& s) {
	uint64_t h = 1469598103934665603ULL;

	for (unsigned char c : s) {
		h ^= c;
		h *= 1099511628211ULL;
	}

	return h;
}

inline std::string rewardToString(const RewardDef& r) {
	return r.rewardId + ":" + r.rewardType + ":" + r.templatePath + ":" + r.quality + ":" + std::to_string(r.quantity) + ":" +
			std::to_string(r.resourceQuantity) + ":" + (r.untuned ? "1" : "0");
}

// Canonical form of everything that decides WHAT is delivered (not the display text).
inline std::string canonicalRewardConfig(const EventConfig& ev) {
	std::string s = ev.eventId + "|g=";

	for (const RewardDef& r : ev.guaranteedRewards)
		s += rewardToString(r) + ",";

	s += "|s=";

	for (const RewardDef& r : ev.selectableRewards)
		s += rewardToString(r) + ",";

	s += "|n=" + std::to_string(ev.requiredSelections);

	return s;
}

inline std::string configVersion(const EventConfig& ev) {
	char buf[24];
	snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(fnv1a64(canonicalRewardConfig(ev))));
	return std::string(buf);
}

// What is frozen into the claim row at reservation time: the guaranteed rewards plus the ONE selected reward.
inline std::string buildPackageSnapshot(const EventConfig& ev, const RewardDef& selected, bool hasSelected) {
	std::string s = "v1;event=" + ev.eventId + ";cfg=" + configVersion(ev) + ";guaranteed=";

	for (const RewardDef& r : ev.guaranteedRewards)
		s += rewardToString(r) + ",";

	s += ";selected=" + (hasSelected ? rewardToString(selected) : std::string());

	return s;
}

// Stable idempotency key of one reward slot: never changes, so a repeated callback maps onto the same row.
inline std::string persistentDeliveryId(const std::string& eventId, uint32_t accountId, uint32_t slotId) {
	return eventId + ":" + std::to_string(accountId) + ":" + std::to_string(slotId);
}

// ---------------------------------------------------------------------------------------------------------
// Player facing text
// ---------------------------------------------------------------------------------------------------------

inline std::string rewardDisplayName(const RewardDef& r) {
	return r.displayName.empty() ? r.rewardId : r.displayName;
}

inline std::string rewardMessageName(const RewardDef& r) {
	return !r.messageName.empty() ? r.messageName : rewardDisplayName(r);
}

// Replaces every {key} with its value in one pass (a value that itself contains "{...}" is never re-expanded).
inline std::string substitutePlaceholders(const std::string& text, const std::map<std::string, std::string>& values) {
	std::string out;
	size_t i = 0;

	while (i < text.size()) {
		if (text[i] == '{') {
			size_t close = text.find('}', i + 1);

			if (close != std::string::npos) {
				auto it = values.find(text.substr(i + 1, close - i - 1));

				if (it != values.end()) {
					out += it->second;
					i = close + 1;
					continue;
				}
			}
		}

		out += text[i++];
	}

	return out;
}

// Configured text with a built-in fallback so a missing Messages entry never produces an empty player message.
inline std::string eventMessage(const EventConfig& ev, const std::string& key, const std::string& fallback) {
	auto it = ev.messages.find(key);

	return (it != ev.messages.end() && !it->second.empty()) ? it->second : fallback;
}

// ---------------------------------------------------------------------------------------------------------
// What a login (or a retry) does for the character, decided from authoritative state only
// ---------------------------------------------------------------------------------------------------------

enum class GiftAction {
	NONE = 0,            // nothing to show: not the recipient, completed, or the event is over and nothing was reserved
	OFFER_SELECTION,     // recipient, nothing reserved, event active: (re)open the normal selection window
	RESUME_DELIVERY,     // a reservation / interrupted delivery exists: continue it (never the selection window)
	SHOW_RECOVERY        // ambiguous delivery waiting for staff: tell the player, never the selection window
};

inline GiftAction decideGiftAction(bool isDesignatedRecipient, ClaimState state, bool eventActive) {
	if (!isDesignatedRecipient)
		return GiftAction::NONE;

	switch (state) {
	case ClaimState::ELIGIBLE:
		// Reopening only while the event is active; an unreserved claim of an ended event is simply over.
		return eventActive ? GiftAction::OFFER_SELECTION : GiftAction::NONE;
	case ClaimState::RESERVED:
	case ClaimState::DELIVERY_PENDING:
		// A reservation made while the event was active may always be completed, even after the end.
		return GiftAction::RESUME_DELIVERY;
	case ClaimState::RECOVERY_REQUIRED:
		return GiftAction::SHOW_RECOVERY;
	default: // CLAIMED / INVALID
		return GiftAction::NONE;
	}
}

enum class NoRoomAction {
	RELEASE_AND_REOFFER, // nothing started and the event is active: back out and let the player choose again
	KEEP_RESERVED        // keep the reservation (event over or delivery already begun): the player retries delivery later
};

// Only a RESERVED claim in an ACTIVE event may be released. After the event ends a release would forfeit a valid reservation.
inline NoRoomAction decideNoRoomAction(ClaimState state, bool eventActive) {
	return (state == ClaimState::RESERVED && eventActive) ? NoRoomAction::RELEASE_AND_REOFFER : NoRoomAction::KEEP_RESERVED;
}

} // namespace HolidayRewardLogic

#endif /* HOLIDAYREWARDLOGIC_H_ */
