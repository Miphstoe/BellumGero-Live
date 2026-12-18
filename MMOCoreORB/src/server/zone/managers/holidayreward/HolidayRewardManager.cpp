/*
 * HolidayRewardManager.cpp
 *
 * See HolidayRewardManager.h for the architecture and the concurrency guarantees.
 *
 * Crash-safe delivery design for Phase 3 (documented here because it constrains how these methods must be used):
 *
 *   MariaDB rows and Core3 object persistence (BerkeleyDB/ObjectManager) do not share a transaction, so "create item"
 *   and "record delivery" can never be one atomic step. The framework therefore records INTENT before every
 *   non-repeatable step and treats an interrupted intent as AMBIGUOUS rather than guessing:
 *
 *     1. reserveClaim()               claim RESERVED, one PLANNED delivery row per slot (selection frozen in snapshot)
 *     2. beginDelivery()              claim DELIVERY_PENDING                       (selection now immutable)
 *     3. recordDeliveryStarted()      slot PLANNED -> CREATING   written BEFORE the object is created
 *     4. create object, transfer to inventory
 *     5. recordDeliveryCreated(oid)   slot CREATING -> CREATED
 *     6. object persisted             slot CREATED  -> CONFIRMED (recordDeliveryConfirmed)
 *     7. completeClaim()              only if EVERY slot is CONFIRMED
 *
 *   Recovery rules (Phase 3 implements them; never auto-recreate an item just because it is not in the inventory,
 *   it may have been traded, stored or placed legitimately):
 *     - crash before step 3 / slot still PLANNED ............ safe to continue; nothing was created.
 *     - slot CREATING with no object id ..................... AMBIGUOUS -> RECOVERY_REQUIRED. Phase 3 should
 *                                                             pre-allocate the object id and store it in step 3 so
 *                                                             recovery can look the id up instead of guessing
 *                                                             (ZoneServer::createObject accepts an explicit objectID).
 *     - slot CREATED with an object id ....................... look the object up by id; found -> CONFIRMED,
 *                                                             not found -> RECOVERY_REQUIRED.
 *     - claim crash after all slots CONFIRMED but before 7 ... completeClaim() is idempotent and retried.
 *     - database unavailable mid-delivery .................... every call fails closed; the claim stays where it was.
 *     - player disconnects mid-delivery ...................... the state is in the database, not on the player.
 *   Exactly-once delivery is NOT claimed by Phase 2. It is only claimed for the bookkeeping in this file.
 */

#include "HolidayRewardManager.h"

#include "conf/ConfigManager.h"
#include "server/db/ServerDatabase.h"

#include <ctime>

namespace {

String sqlEscape(const String& in) {
	String out = in;
	Database::escapeString(out);
	return out;
}

String toEngine(const std::string& s) {
	return String(s.c_str());
}

std::string toStd(const String& s) {
	return std::string(s.toCharArray());
}

String truncateText(const String& s, int maxLen) {
	if (s.length() <= maxLen)
		return s;

	return s.subString(0, maxLen);
}

int64 nowEpoch() {
	return static_cast<int64>(time(nullptr));
}

String cacheKey(const String& eventId, uint32 accountId) {
	return eventId + "|" + String::valueOf(accountId);
}

} // namespace

HolidayRewardManager::HolidayRewardManager() : Logger("HolidayRewards"), configMutex("HolidayRewardManager config"), frameworkEnabled(false),
		initialized(false), cacheMutex("HolidayRewardManager cache") {
	lastActiveSet = "\x01";
}

uint64 HolidayRewardManager::newToken() {
	uint64 t = ((uint64)System::random() << 32) ^ (uint64)System::random();
	t &= 0x3FFFFFFFFFFFFFFFULL;

	return t == 0 ? 1 : t;
}

const char* HolidayRewardManager::resultName(OpResult r) {
	switch (r) {
	case OP_OK: return "OK";
	case OP_OK_RESUMED: return "OK_RESUMED";
	case OP_DISABLED: return "DISABLED";
	case OP_UNKNOWN_EVENT: return "UNKNOWN_EVENT";
	case OP_EVENT_NOT_ACTIVE: return "EVENT_NOT_ACTIVE";
	case OP_NOT_RECIPIENT: return "NOT_RECIPIENT";
	case OP_NO_CLAIM: return "NO_CLAIM";
	case OP_INVALID_SELECTION: return "INVALID_SELECTION";
	case OP_INVALID_STATE: return "INVALID_STATE";
	case OP_ALREADY_RESERVED_DIFFERENT: return "ALREADY_RESERVED_DIFFERENT";
	case OP_LOST_RACE: return "LOST_RACE";
	case OP_CONFIG_CHANGED: return "CONFIG_CHANGED";
	case OP_INCOMPLETE: return "INCOMPLETE";
	case OP_DB_ERROR: return "DB_ERROR";
	}

	return "UNKNOWN";
}

const char* HolidayRewardManager::eligibilityName(EligibilityCode c) {
	switch (c) {
	case ELIG_DISABLED: return "DISABLED";
	case ELIG_UNKNOWN_EVENT: return "UNKNOWN_EVENT";
	case ELIG_EVENT_NOT_ACTIVE: return "EVENT_NOT_ACTIVE";
	case ELIG_ACCOUNT_INELIGIBLE: return "ACCOUNT_INELIGIBLE";
	case ELIG_NO_ASSIGNMENT: return "NO_ASSIGNMENT";
	case ELIG_RECIPIENT_SELF: return "RECIPIENT_SELF";
	case ELIG_RECIPIENT_OTHER: return "RECIPIENT_OTHER";
	case ELIG_ALREADY_CLAIMED: return "ALREADY_CLAIMED";
	case ELIG_RECOVERY_REQUIRED: return "RECOVERY_REQUIRED";
	case ELIG_DB_ERROR: return "DB_ERROR";
	}

	return "UNKNOWN";
}

// ---------------------------------------------------------------------------------------------------------------
// Configuration
// ---------------------------------------------------------------------------------------------------------------

bool HolidayRewardManager::isEnabled() const {
	return frameworkEnabled.load() && ConfigManager::instance()->getBool("Core3.HolidayRewards.Enabled", false);
}

bool HolidayRewardManager::logClaims() const {
	return ConfigManager::instance()->getBool("Core3.HolidayRewards.LogClaims", true);
}

void HolidayRewardManager::initialize() {
	try {
		loadConfiguration();

		bool configEnabled = ConfigManager::instance()->getBool("Core3.HolidayRewards.Enabled", false);

		if (!configEnabled) {
			frameworkEnabled = false;
			info(true) << "Holiday login rewards are DISABLED (Core3.HolidayRewards.Enabled = false). " << (int)events.size() << " event definition(s) loaded and validated.";
			initialized = true;
			return;
		}

		if (!tablesAvailable()) {
			frameworkEnabled = false;
			error() << "Holiday login rewards are enabled in config but the database tables are missing or unreadable. "
					<< "Run sql/updates/bg_holiday_rewards_001.sql. The framework stays DISABLED; logins are unaffected.";
			initialized = true;
			return;
		}

		frameworkEnabled = true;
		initialized = true;

		info(true) << "Holiday login rewards ENABLED. " << (int)events.size() << " valid event(s) loaded.";

		Vector<String> active = getActiveEventIds();

		if (active.size() == 0)
			info(true) << "No holiday event is active right now.";
	} catch (const Exception& e) {
		frameworkEnabled = false;
		error() << "initialize failed, framework DISABLED: " << e.getMessage();
	} catch (...) {
		frameworkEnabled = false;
		error() << "initialize failed with an unknown exception, framework DISABLED";
	}
}

bool HolidayRewardManager::tablesAvailable() {
	static const char* tables[] = { "holiday_reward_claims", "holiday_reward_deliveries", "holiday_reward_audit" };

	for (const char* table : tables) {
		try {
			String sql = String("SELECT 1 FROM `") + table + "` LIMIT 1";
			UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql));
		} catch (const Exception& e) {
			error() << "table `" << table << "` is not available: " << e.getMessage();
			return false;
		}
	}

	return true;
}

static void readRewardList(LuaObject& list, std::vector<HolidayRewardLogic::RewardDef>& out) {
	if (!list.isValidTable())
		return;

	for (int i = 1; i <= list.getTableSize(); ++i) {
		LuaObject r = list.getObjectAt(i);

		HolidayRewardLogic::RewardDef d;

		if (r.isValidTable()) {
			d.rewardId = std::string(r.getStringField("RewardId").toCharArray());
			d.rewardType = std::string(r.getStringField("RewardType").toCharArray());
			d.displayName = std::string(r.getStringField("DisplayName").toCharArray());
			d.messageName = std::string(r.getStringField("MessageName").toCharArray());
			d.templatePath = std::string(r.getStringField("Template").toCharArray());
			d.quality = std::string(r.getStringField("Quality").toCharArray());
			d.quantity = r.getIntField("Quantity", 1);
			d.resourceQuantity = r.getIntField("ResourceQuantity", 0);
			d.untuned = r.getBooleanField("Untuned", false);
		}

		r.pop();

		out.push_back(d);
	}
}

bool HolidayRewardManager::loadEventFile(const char* path, const char* globalName, std::vector<EventConfig>& out, bool optional) {
	File file(path);

	if (!file.setReadOnly()) {
		if (!optional)
			error() << "event file " << path << " not found";

		return optional;
	}

	Lua* lua = new Lua();
	lua->init();

	if (!lua->runFile(path)) {
		error() << "failed to parse " << path << "; its events are ignored";
		delete lua;
		return false;
	}

	LuaObject table = lua->getGlobalObject(globalName);

	if (!table.isValidTable()) {
		error() << path << " does not define a table named " << globalName;
		table.pop();
		delete lua;
		return false;
	}

	static const char* messageKeys[] = { "SelectionTitle", "SelectionPrompt", "SelectionFooter", "ConfirmTitle", "ConfirmWarning",
			"AlreadyClaimedMessage", "NotRecipientMessage", "IneligibleMessage", "DeliveredMessage", "RecoveryMessage",
			"EventExpiredMessage", "InventoryFullMessage", "NoActiveGiftMessage", "ConfigChangedMessage", "BusyMessage" };

	for (int i = 1; i <= table.getTableSize(); ++i) {
		LuaObject e = table.getObjectAt(i);

		EventConfig ev;

		if (e.isValidTable()) {
			ev.enabled = e.getBooleanField("Enabled", false);
			ev.eventId = toStd(e.getStringField("EventId"));
			ev.eventName = toStd(e.getStringField("EventName"));
			ev.timeZone = toStd(e.getStringField("TimeZone"));

			int64_t t = 0; // std type on purpose: the pure-logic parser takes int64_t&, engine int64 is long long

			if (HolidayRewardLogic::parseUtcIso8601(toStd(e.getStringField("StartUtc")), t))
				ev.startUtc = t;

			t = 0;

			if (HolidayRewardLogic::parseUtcIso8601(toStd(e.getStringField("EndUtc")), t))
				ev.endUtc = t;

			std::string cutoff = toStd(e.getStringField("AccountCreationCutoffUtc"));

			if (!cutoff.empty()) {
				ev.hasAccountCreationCutoff = true;
				t = 0;

				if (HolidayRewardLogic::parseUtcIso8601(cutoff, t))
					ev.accountCreationCutoffUtc = t;
			}

			ev.minimumAccountAgeDays = (int)e.getIntField("MinimumAccountAgeDays", 0);
			ev.claimScope = toStd(e.getStringField("ClaimScope", "account"));
			ev.maxClaimsPerAccount = (int)e.getIntField("MaxClaimsPerAccount", 1);
			ev.recipientPolicy = toStd(e.getStringField("RecipientPolicy", "first_login"));
			ev.requiredSelections = (int)e.getIntField("RequiredSelections", 1);

			// LuaObject::getStringField(key, default) returns "" for a missing key (it builds the string with length 0), so
			// string defaults must be applied here.
			if (ev.claimScope.empty())
				ev.claimScope = "account";

			if (ev.recipientPolicy.empty())
				ev.recipientPolicy = "first_login";

			LuaObject guaranteed = e.getObjectField("GuaranteedRewards");
			readRewardList(guaranteed, ev.guaranteedRewards);
			guaranteed.pop();

			LuaObject selectable = e.getObjectField("SelectableRewards");
			readRewardList(selectable, ev.selectableRewards);
			selectable.pop();

			LuaObject messages = e.getObjectField("Messages");

			if (messages.isValidTable()) {
				for (const char* key : messageKeys) {
					String value = messages.getStringField(key);

					if (value.length() > 0)
						ev.messages[key] = toStd(value);
				}
			}

			messages.pop();
		}

		e.pop();

		out.push_back(ev);
	}

	table.pop();
	delete lua;

	return true;
}

void HolidayRewardManager::loadConfiguration() {
	std::vector<EventConfig> base;
	std::vector<EventConfig> local;

	loadEventFile("scripts/managers/holiday_rewards/holiday_events.lua", "HolidayEvents", base, false);
	loadEventFile("conf/holiday_events-local.lua", "HolidayEvents", local, true);

	// A local event with the same EventId replaces the shipped one wholesale (this is how an administrator
	// adjusts dates or rewards without editing the tracked file).
	std::vector<EventConfig> merged;

	for (const EventConfig& b : base) {
		bool replaced = false;

		for (const EventConfig& l : local) {
			if (!l.eventId.empty() && l.eventId == b.eventId)
				replaced = true;
		}

		if (!replaced)
			merged.push_back(b);
	}

	for (const EventConfig& l : local)
		merged.push_back(l);

	// Duplicate ids make every copy ambiguous: reject all of them.
	std::map<std::string, int> counts;

	for (const EventConfig& ev : merged)
		counts[ev.eventId]++;

	std::vector<EventConfig> valid;

	for (const EventConfig& ev : merged) {
		std::vector<std::string> errors;

		if (counts[ev.eventId] > 1) {
			error() << "event id '" << ev.eventId.c_str() << "' is defined " << counts[ev.eventId] << " times; all copies rejected";
			continue;
		}

		if (!HolidayRewardLogic::validateEvent(ev, errors)) {
			for (const std::string& msg : errors)
				error() << "invalid configuration, event not loaded: " << msg.c_str();

			continue;
		}

		valid.push_back(ev);

		info(true) << "event '" << ev.eventId.c_str() << "' (" << ev.eventName.c_str() << ") loaded: " << (ev.enabled ? "enabled" : "event-disabled")
				<< ", " << HolidayRewardLogic::formatUtcIso8601(ev.startUtc).c_str() << " <= t < " << HolidayRewardLogic::formatUtcIso8601(ev.endUtc).c_str()
				<< ", rewards cfg=" << HolidayRewardLogic::configVersion(ev).c_str();
	}

	Locker locker(&configMutex);
	events = valid;
}

Vector<String> HolidayRewardManager::getActiveEventIds() {
	Vector<String> ids;
	std::vector<std::string> activeIds;
	int64 now = nowEpoch();

	{
		Locker locker(&configMutex);

		for (const EventConfig& ev : events) {
			if (HolidayRewardLogic::isEventActive(ev, now)) {
				ids.add(toEngine(ev.eventId));
				activeIds.push_back(ev.eventId);
			}
		}
	}

	logActiveSetChange(activeIds);

	return ids;
}

void HolidayRewardManager::logActiveSetChange(const std::vector<std::string>& activeIds) {
	std::string joined;

	for (const std::string& id : activeIds)
		joined += id + ",";

	Locker locker(&configMutex);

	if (joined == lastActiveSet)
		return;

	std::string previous = lastActiveSet;
	lastActiveSet = joined;

	if (previous == "\x01")
		return; // first evaluation; initialize() already reported the starting state

	info(true) << "active holiday events changed: [" << previous.c_str() << "] -> [" << joined.c_str() << "]";
}

bool HolidayRewardManager::isEventActive(const String& eventId) {
	EventConfig ev;

	if (!getEvent(eventId, ev))
		return false;

	return HolidayRewardLogic::isEventActive(ev, nowEpoch());
}

bool HolidayRewardManager::getEvent(const String& eventId, EventConfig& out) {
	std::string id = toStd(eventId);

	Locker locker(&configMutex);

	for (const EventConfig& ev : events) {
		if (ev.eventId == id) {
			out = ev;
			return true;
		}
	}

	return false;
}

bool HolidayRewardManager::getGuaranteedRewards(const String& eventId, std::vector<RewardDef>& out) {
	EventConfig ev;

	if (!getEvent(eventId, ev))
		return false;

	out = ev.guaranteedRewards;
	return true;
}

bool HolidayRewardManager::getSelectableRewards(const String& eventId, std::vector<RewardDef>& out) {
	EventConfig ev;

	if (!getEvent(eventId, ev))
		return false;

	out = ev.selectableRewards;
	return true;
}

// The ONLY way a selection becomes a reward definition. The client sends at most an id that must match one of the
// server's own SelectableRewards; templates, quantities and quality always come from the server configuration.
bool HolidayRewardManager::validateSelection(const String& eventId, const String& rewardId, RewardDef& selected) {
	EventConfig ev;

	if (!getEvent(eventId, ev))
		return false;

	std::string id = toStd(rewardId);

	for (const RewardDef& r : ev.selectableRewards) {
		if (r.rewardId == id) {
			selected = r;
			return true;
		}
	}

	return false;
}

// ---------------------------------------------------------------------------------------------------------------
// Database helpers
// ---------------------------------------------------------------------------------------------------------------

bool HolidayRewardManager::runUpdate(const String& sql) {
	try {
		// Synchronous on purpose: callers must know the statement completed before they verify it.
		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql));
		return true;
	} catch (const Exception& e) {
		error() << "database error: " << e.getMessage();
		return false;
	}
}

bool HolidayRewardManager::fetchAccountCreated(uint32 accountId, int64& createdEpoch) {
	createdEpoch = 0;

	try {
		StringBuffer sql;
		sql << "SELECT UNIX_TIMESTAMP(`created`) FROM `accounts` WHERE `account_id` = " << accountId;

		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql.toString()));

		if (res != nullptr && res->next())
			createdEpoch = res->getLong(0);

		return true;
	} catch (const Exception& e) {
		error() << "database error reading account " << accountId << ": " << e.getMessage();
		return false;
	}
}

static const char* CLAIM_COLUMNS = "`claim_id`, `character_oid`, `state`, COALESCE(`selected_reward_id`, ''), `config_version`, "
		"COALESCE(`package_snapshot`, ''), `write_token`, UNIX_TIMESTAMP(`first_login_at`), `event_id`, `account_id`, COALESCE(`recovery_note`, '')";

static void readClaimRow(ResultSet* res, HolidayRewardManager::ClaimRecord& out) {
	out.found = true;
	out.claimId = res->getUnsignedLong(0);
	out.characterOid = res->getUnsignedLong(1);
	out.state = HolidayRewardLogic::parseClaimState(std::string(res->getString(2)));
	out.selectedRewardId = res->getString(3);
	out.configVersion = res->getString(4);
	out.packageSnapshot = res->getString(5);
	out.writeToken = res->getUnsignedLong(6);
	out.firstLoginEpoch = res->getLong(7);
	out.eventId = res->getString(8);
	out.accountId = res->getUnsignedInt(9);
	out.recoveryNote = res->getString(10);
}

bool HolidayRewardManager::selectClaim(const String& eventId, uint32 accountId, ClaimRecord& out) {
	out = ClaimRecord();

	try {
		StringBuffer sql;
		sql << "SELECT " << CLAIM_COLUMNS << " FROM `holiday_reward_claims` WHERE `event_id` = '" << sqlEscape(eventId)
				<< "' AND `account_id` = " << accountId << " AND `claim_slot` = 1";

		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql.toString()));

		if (res != nullptr && res->next())
			readClaimRow(res.get(), out);

		return true;
	} catch (const Exception& e) {
		error() << "database error reading claim: " << e.getMessage();
		return false;
	}
}

bool HolidayRewardManager::selectClaimById(uint64 claimId, ClaimRecord& out) {
	out = ClaimRecord();

	try {
		StringBuffer sql;
		sql << "SELECT " << CLAIM_COLUMNS << " FROM `holiday_reward_claims` WHERE `claim_id` = " << claimId;

		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql.toString()));

		if (res != nullptr && res->next())
			readClaimRow(res.get(), out);

		return true;
	} catch (const Exception& e) {
		error() << "database error reading claim " << claimId << ": " << e.getMessage();
		return false;
	}
}

bool HolidayRewardManager::getClaim(const String& eventId, uint32 accountId, ClaimRecord& out, bool& dbError) {
	dbError = !selectClaim(eventId, accountId, out);

	return !dbError && out.found;
}

void HolidayRewardManager::auditRaw(uint64 claimId, const String& eventId, uint32 accountId, uint64 characterOid, const char* action,
		const char* fromState, const char* toState, const String& detail) {
	// Best effort and asynchronous: the audit trail must never slow down or fail a claim operation.
	try {
		StringBuffer sql;
		sql << "INSERT INTO `holiday_reward_audit` (`claim_id`, `event_id`, `account_id`, `character_oid`, `action`, `from_state`, `to_state`, `detail`) VALUES ("
				<< (claimId == 0 ? String("NULL") : String::valueOf(claimId)) << ", '" << sqlEscape(eventId) << "', " << accountId << ", " << characterOid
				<< ", '" << action << "', " << (fromState != nullptr ? String("'") + fromState + "'" : String("NULL")) << ", "
				<< (toState != nullptr ? String("'") + toState + "'" : String("NULL")) << ", '" << sqlEscape(truncateText(detail, 250)) << "')";

		ServerDatabase::instance()->executeStatement(sql.toString());
	} catch (const Exception& e) {
		error() << "audit write failed: " << e.getMessage();
	}
}

void HolidayRewardManager::audit(const ClaimRecord& claim, const char* action, const char* fromState, const char* toState, const String& detail) {
	auditRaw(claim.claimId, claim.eventId, claim.accountId, claim.characterOid, action, fromState, toState, detail);
}

// ---------------------------------------------------------------------------------------------------------------
// Cache (only ever a shortcut; every decision that matters re-reads the database)
// ---------------------------------------------------------------------------------------------------------------

void HolidayRewardManager::cachePut(const EligibilityResult& r, const String& eventId, uint32 accountId, int64 now, bool permanent) {
	CacheEntry entry;
	entry.result = r;

	// Terminal facts never change (a completed claim, an account created after the cutoff). Everything else is a short
	// lived shortcut so a database edit made by an administrator is seen within a few minutes.
	if (permanent || (r.claim.found && r.claim.state == ClaimState::CLAIMED))
		entry.expiresAt = 0;
	else
		entry.expiresAt = now + 300;

	Locker locker(&cacheMutex);
	cache[toStd(cacheKey(eventId, accountId))] = entry;
}

bool HolidayRewardManager::cacheGet(const String& eventId, uint32 accountId, int64 now, EligibilityResult& out) {
	Locker locker(&cacheMutex);

	auto it = cache.find(toStd(cacheKey(eventId, accountId)));

	if (it == cache.end())
		return false;

	if (it->second.expiresAt != 0 && it->second.expiresAt <= now) {
		cache.erase(it);
		return false;
	}

	out = it->second.result;
	return true;
}

void HolidayRewardManager::cacheInvalidate(const String& eventId, uint32 accountId) {
	Locker locker(&cacheMutex);
	cache.erase(toStd(cacheKey(eventId, accountId)));
}

void HolidayRewardManager::cacheInvalidateClaim(uint64 claimId) {
	Locker locker(&cacheMutex);

	for (auto it = cache.begin(); it != cache.end();) {
		if (it->second.result.claim.found && it->second.result.claim.claimId == claimId)
			it = cache.erase(it);
		else
			++it;
	}
}

// ---------------------------------------------------------------------------------------------------------------
// Login hook and eligibility
// ---------------------------------------------------------------------------------------------------------------

void HolidayRewardManager::onPlayerOnline(uint32 accountId, uint64 characterOid) {
	// Fast exits first: no database, no task, no allocation when the feature is off or no event is running.
	if (!isEnabled() || accountId == 0 || characterOid == 0)
		return;

	Vector<String> active = getActiveEventIds();

	// An event that has already ended can still have a claim that was reserved while it was active and must be completed.
	bool hasEndedEvent = false;

	{
		int64 now = nowEpoch();
		Locker locker(&configMutex);

		for (const EventConfig& ev : events) {
			if (ev.enabled && now >= ev.endUtc)
				hasEndedEvent = true;
		}
	}

	if (active.size() == 0 && !hasEndedEvent)
		return;

	Core::getTaskManager()->executeTask([this, accountId, characterOid, active] () {
		for (int i = 0; i < active.size(); ++i) {
			try {
				processLogin(active.get(i), accountId, characterOid);
			} catch (const Exception& e) {
				error() << "login processing failed for account " << accountId << ": " << e.getMessage();
			} catch (...) {
				error() << "login processing failed for account " << accountId << " (unknown exception)";
			}
		}

		// Phase 3: after the recipient is designated, offer the gift (or resume an interrupted delivery) once the login has
		// settled. Non-recipients and completed accounts get nothing here.
		requestGift(characterOid, false, 10000);
	}, "HolidayRewardLogin", "slowQueue");
}

void HolidayRewardManager::processLogin(const String& eventId, uint32 accountId, uint64 characterOid) {
	EligibilityResult r = checkEligibility(eventId, accountId, characterOid, true);

	if (r.code == ELIG_DB_ERROR)
		error() << "event '" << eventId << "' account " << accountId << " character " << characterOid << ": database error, no assignment made";
}

HolidayRewardManager::EligibilityResult HolidayRewardManager::buildResult(const EventConfig&, const ClaimRecord& claim, uint64 characterOid, bool active) {
	EligibilityResult r;
	r.claim = claim;
	r.eventActive = active;

	if (claim.characterOid != characterOid) {
		r.code = ELIG_RECIPIENT_OTHER;
	} else if (claim.state == ClaimState::CLAIMED) {
		r.code = ELIG_ALREADY_CLAIMED;
	} else if (claim.state == ClaimState::RECOVERY_REQUIRED) {
		r.code = ELIG_RECOVERY_REQUIRED;
	} else {
		r.code = ELIG_RECIPIENT_SELF;
	}

	return r;
}

HolidayRewardManager::EligibilityResult HolidayRewardManager::checkEligibility(const String& eventId, uint32 accountId, uint64 characterOid, bool assignIfMissing) {
	EligibilityResult r;

	if (!isEnabled()) {
		r.code = ELIG_DISABLED;
		return r;
	}

	EventConfig ev;

	if (!getEvent(eventId, ev)) {
		r.code = ELIG_UNKNOWN_EVENT;
		return r;
	}

	int64 now = nowEpoch();
	bool active = HolidayRewardLogic::isEventActive(ev, now);

	EligibilityResult cached;

	if (cacheGet(eventId, accountId, now, cached)) {
		if (cached.code == ELIG_ACCOUNT_INELIGIBLE || (cached.code == ELIG_EVENT_NOT_ACTIVE && !active)) {
			cached.eventActive = active;
			return cached;
		}

		if (cached.claim.found)
			return buildResult(ev, cached.claim, characterOid, active);
	}

	ClaimRecord claim;

	if (!selectClaim(eventId, accountId, claim)) {
		r.code = ELIG_DB_ERROR;
		return r;
	}

	if (claim.found) {
		EligibilityResult existing = buildResult(ev, claim, characterOid, active);
		cachePut(existing, eventId, accountId, now, false);
		return existing;
	}

	// No designated recipient yet.
	r.eventActive = active;

	if (!active) {
		r.code = ELIG_EVENT_NOT_ACTIVE;

		// Once an event is over no new recipient can ever be designated: remember "no claim" so later logins skip the database.
		if (now >= ev.endUtc)
			cachePut(r, eventId, accountId, now, true);

		return r;
	}

	if (!assignIfMissing) {
		r.code = ELIG_NO_ASSIGNMENT;
		return r;
	}

	int64 created = 0;

	if (!fetchAccountCreated(accountId, created)) {
		r.code = ELIG_DB_ERROR;
		return r;
	}

	HolidayRewardLogic::AccountEligibility elig = HolidayRewardLogic::evaluateAccountEligibility(ev, created, now);

	if (elig != HolidayRewardLogic::AccountEligibility::ELIGIBLE) {
		r.code = ELIG_ACCOUNT_INELIGIBLE;

		if (elig != HolidayRewardLogic::AccountEligibility::UNKNOWN_ACCOUNT) {
			// An account created after the cutoff never becomes eligible (cache forever); one that is merely too young eventually does.
			cachePut(r, eventId, accountId, now, elig == HolidayRewardLogic::AccountEligibility::CREATED_AFTER_CUTOFF);

			if (logClaims())
				info(true) << "event '" << eventId << "' account " << accountId << " not eligible: " << HolidayRewardLogic::accountEligibilityName(elig);
		}

		return r;
	}

	// Atomic designation. If another character of this account got here first the INSERT is a no-op and the SELECT
	// below returns THEIR row.
	uint64 token = newToken();
	String version = toEngine(HolidayRewardLogic::configVersion(ev));

	StringBuffer insert;
	insert << "INSERT INTO `holiday_reward_claims` (`event_id`, `account_id`, `claim_slot`, `character_oid`, `state`, `config_version`, `write_token`) VALUES ('"
			<< sqlEscape(eventId) << "', " << accountId << ", 1, " << characterOid << ", 'ELIGIBLE', '" << sqlEscape(version) << "', " << token
			<< ") ON DUPLICATE KEY UPDATE `claim_id` = `claim_id`";

	if (!runUpdate(insert.toString())) {
		r.code = ELIG_DB_ERROR;
		return r;
	}

	if (!selectClaim(eventId, accountId, claim) || !claim.found) {
		error() << "event '" << eventId << "' account " << accountId << ": claim row missing right after insert; failing closed";
		r.code = ELIG_DB_ERROR;
		return r;
	}

	EligibilityResult result = buildResult(ev, claim, characterOid, active);
	result.newlyAssigned = (claim.writeToken == token && claim.characterOid == characterOid);

	if (result.newlyAssigned) {
		info(true) << "event '" << eventId << "' account " << accountId << ": character " << characterOid << " designated as reward recipient (claim " << claim.claimId << ")";
		audit(claim, "ASSIGNED", nullptr, "ELIGIBLE", "first login during event");
	} else if (logClaims() && claim.characterOid != characterOid) {
		// Another character was designated first (or won a concurrent login). Logged once: the result is cached.
		info(true) << "event '" << eventId << "' account " << accountId << ": character " << characterOid << " is not the designated recipient (" << claim.characterOid << ")";
	}

	cachePut(result, eventId, accountId, now, false);

	return result;
}

bool HolidayRewardManager::canReopenSelection(const String& eventId, uint32 accountId, uint64 characterOid) {
	EligibilityResult r = checkEligibility(eventId, accountId, characterOid, false);

	return r.code == ELIG_RECIPIENT_SELF && r.eventActive && r.claim.state == ClaimState::ELIGIBLE;
}

// ---------------------------------------------------------------------------------------------------------------
// Claim lifecycle
// ---------------------------------------------------------------------------------------------------------------

HolidayRewardManager::OpResult HolidayRewardManager::transitionClaim(uint64 claimId, ClaimState from, ClaimState to, const String& extraSet,
		const String& extraWhere, const String& auditDetail) {
	if (!HolidayRewardLogic::isValidClaimTransition(from, to)) {
		warning() << "invalid claim transition " << HolidayRewardLogic::claimStateName(from) << " -> " << HolidayRewardLogic::claimStateName(to) << " for claim " << claimId;
		return OP_INVALID_STATE;
	}

	ClaimRecord before;

	if (!selectClaimById(claimId, before))
		return OP_DB_ERROR;

	if (!before.found)
		return OP_NO_CLAIM;

	uint64 token = newToken();

	StringBuffer update;
	update << "UPDATE `holiday_reward_claims` SET `state` = '" << HolidayRewardLogic::claimStateName(to) << "', `write_token` = " << token
			<< (extraSet.length() > 0 ? String(", ") + extraSet : String("")) << " WHERE `claim_id` = " << claimId << " AND `state` = '"
			<< HolidayRewardLogic::claimStateName(from) << "' " << extraWhere;

	if (!runUpdate(update.toString()))
		return OP_DB_ERROR;

	// Verify by re-reading (never by affected-row count): did OUR statement make the change?
	ClaimRecord after;

	if (!selectClaimById(claimId, after) || !after.found)
		return OP_DB_ERROR;

	cacheInvalidateClaim(claimId);

	if (after.state == to && after.writeToken == token) {
		if (logClaims())
			info(true) << "claim " << claimId << " " << HolidayRewardLogic::claimStateName(from) << " -> " << HolidayRewardLogic::claimStateName(to);

		audit(after, "TRANSITION", HolidayRewardLogic::claimStateName(from), HolidayRewardLogic::claimStateName(to), auditDetail);
		return OP_OK;
	}

	if (after.state == to)
		return OP_LOST_RACE; // somebody else made the identical transition first

	if (after.state == from)
		return OP_INCOMPLETE; // state unchanged: the extra precondition (extraWhere) was not satisfied

	warning() << "claim " << claimId << " expected " << HolidayRewardLogic::claimStateName(from) << " but found " << HolidayRewardLogic::claimStateName(after.state)
			<< "; refusing transition to " << HolidayRewardLogic::claimStateName(to);

	return OP_INVALID_STATE;
}

HolidayRewardManager::ReserveResult HolidayRewardManager::reserveClaim(const String& eventId, uint32 accountId, uint64 characterOid, const String& selectedRewardId) {
	ReserveResult out;

	if (!isEnabled()) {
		out.result = OP_DISABLED;
		return out;
	}

	EventConfig ev;

	if (!getEvent(eventId, ev)) {
		out.result = OP_UNKNOWN_EVENT;
		return out;
	}

	RewardDef selected;
	bool hasSelection = !ev.selectableRewards.empty();

	if (hasSelection) {
		if (!validateSelection(eventId, selectedRewardId, selected)) {
			out.result = OP_INVALID_SELECTION;
			return out;
		}
	} else if (selectedRewardId.length() > 0) {
		out.result = OP_INVALID_SELECTION;
		return out;
	}

	ClaimRecord claim;
	bool dbError = false;

	if (!getClaim(eventId, accountId, claim, dbError)) {
		out.result = dbError ? OP_DB_ERROR : OP_NO_CLAIM;
		return out;
	}

	out.claim = claim;

	if (claim.characterOid != characterOid) {
		out.result = OP_NOT_RECIPIENT;
		return out;
	}

	String version = toEngine(HolidayRewardLogic::configVersion(ev));
	bool resumed = false;

	if (claim.state == ClaimState::RESERVED) {
		if (hasSelection && toStd(claim.selectedRewardId) != toStd(selectedRewardId)) {
			out.result = OP_ALREADY_RESERVED_DIFFERENT;
			return out;
		}

		if (toStd(claim.configVersion) != toStd(version)) {
			out.result = OP_CONFIG_CHANGED;
			return out;
		}

		resumed = true;
	} else if (claim.state == ClaimState::DELIVERY_PENDING) {
		out.result = (hasSelection && toStd(claim.selectedRewardId) != toStd(selectedRewardId)) ? OP_ALREADY_RESERVED_DIFFERENT : OP_INVALID_STATE;
		return out;
	} else if (claim.state != ClaimState::ELIGIBLE) {
		out.result = OP_INVALID_STATE; // CLAIMED or RECOVERY_REQUIRED
		return out;
	}

	if (!resumed) {
		if (!HolidayRewardLogic::isEventActive(ev, nowEpoch())) {
			out.result = OP_EVENT_NOT_ACTIVE;
			return out;
		}

		String snapshot = toEngine(HolidayRewardLogic::buildPackageSnapshot(ev, selected, hasSelection));

		StringBuffer extra;
		extra << "`selected_reward_id` = " << (hasSelection ? String("'") + sqlEscape(selectedRewardId) + "'" : String("NULL"))
				<< ", `config_version` = '" << sqlEscape(version) << "', `package_snapshot` = '" << sqlEscape(snapshot) << "', `reserved_at` = NOW()";

		OpResult t = transitionClaim(claim.claimId, ClaimState::ELIGIBLE, ClaimState::RESERVED, extra.toString(), "", "reserved " + selectedRewardId);

		if (t != OP_OK) {
			out.result = t;
			return out;
		}

		// Remove leftovers of an earlier, released reservation before planning this one.
		StringBuffer cleanup;
		cleanup << "DELETE FROM `holiday_reward_deliveries` WHERE `claim_id` = " << claim.claimId << " AND `state` = 'PLANNED'";

		if (!runUpdate(cleanup.toString())) {
			out.result = OP_DB_ERROR;
			return out;
		}
	}

	// Plan one delivery row per slot. Idempotent: the unique keys turn a repeat into a no-op.
	StringBuffer values;
	int slot = 0;

	for (const RewardDef& r : ev.guaranteedRewards) {
		++slot;
		values << (slot > 1 ? ", (" : "(") << claim.claimId << ", " << slot << ", 'GUARANTEED', '" << sqlEscape(toEngine(r.rewardId)) << "', '"
				<< sqlEscape(toEngine(HolidayRewardLogic::persistentDeliveryId(toStd(eventId), accountId, slot))) << "', " << characterOid << ")";
	}

	if (hasSelection) {
		++slot;
		values << (slot > 1 ? ", (" : "(") << claim.claimId << ", " << slot << ", 'SELECTED', '" << sqlEscape(toEngine(selected.rewardId)) << "', '"
				<< sqlEscape(toEngine(HolidayRewardLogic::persistentDeliveryId(toStd(eventId), accountId, slot))) << "', " << characterOid << ")";
	}

	StringBuffer insert;
	insert << "INSERT INTO `holiday_reward_deliveries` (`claim_id`, `slot_id`, `slot_kind`, `reward_id`, `persistent_delivery_id`, `recipient_oid`) VALUES "
			<< values.toString() << " ON DUPLICATE KEY UPDATE `delivery_id` = `delivery_id`";

	if (!runUpdate(insert.toString())) {
		out.result = OP_DB_ERROR; // the claim stays RESERVED; calling again resumes and plans the missing rows
		return out;
	}

	if (!selectClaimById(claim.claimId, out.claim) || !getDeliveries(claim.claimId, out.deliveries)) {
		out.result = OP_DB_ERROR;
		return out;
	}

	out.result = resumed ? OP_OK_RESUMED : OP_OK;

	return out;
}

HolidayRewardManager::OpResult HolidayRewardManager::releaseReservation(uint64 claimId) {
	// Only while every slot is still PLANNED. A slot can only leave PLANNED after beginDelivery() moved the claim to
	// DELIVERY_PENDING, and RESERVED -> ELIGIBLE / RESERVED -> DELIVERY_PENDING are mutually exclusive conditional updates.
	StringBuffer where;
	where << "AND NOT EXISTS (SELECT 1 FROM `holiday_reward_deliveries` d WHERE d.`claim_id` = " << claimId << " AND d.`state` <> 'PLANNED')";

	OpResult t = transitionClaim(claimId, ClaimState::RESERVED, ClaimState::ELIGIBLE,
			"`selected_reward_id` = NULL, `package_snapshot` = NULL, `reserved_at` = NULL", where.toString(), "released");

	if (t == OP_OK) {
		StringBuffer cleanup;
		cleanup << "DELETE FROM `holiday_reward_deliveries` WHERE `claim_id` = " << claimId << " AND `state` = 'PLANNED'";
		runUpdate(cleanup.toString()); // reserveClaim() repeats this cleanup, so a failure here is harmless
	}

	return t;
}

HolidayRewardManager::OpResult HolidayRewardManager::beginDelivery(uint64 claimId) {
	StringBuffer where;
	where << "AND EXISTS (SELECT 1 FROM `holiday_reward_deliveries` d WHERE d.`claim_id` = " << claimId << ")";

	return transitionClaim(claimId, ClaimState::RESERVED, ClaimState::DELIVERY_PENDING, "", where.toString(), "delivery started");
}

HolidayRewardManager::OpResult HolidayRewardManager::completeClaim(uint64 claimId) {
	StringBuffer where;
	where << "AND EXISTS (SELECT 1 FROM `holiday_reward_deliveries` d1 WHERE d1.`claim_id` = " << claimId << ") "
			<< "AND NOT EXISTS (SELECT 1 FROM `holiday_reward_deliveries` d2 WHERE d2.`claim_id` = " << claimId << " AND d2.`state` <> 'CONFIRMED')";

	return transitionClaim(claimId, ClaimState::DELIVERY_PENDING, ClaimState::CLAIMED, "`completed_at` = NOW()", where.toString(), "all slots confirmed");
}

HolidayRewardManager::OpResult HolidayRewardManager::markRecoveryRequired(uint64 claimId, const String& note) {
	ClaimRecord c;

	if (!selectClaimById(claimId, c))
		return OP_DB_ERROR;

	if (!c.found)
		return OP_NO_CLAIM;

	String extra = String("`recovery_note` = '") + sqlEscape(truncateText(note, 250)) + "'";

	warning() << "claim " << claimId << " marked RECOVERY_REQUIRED: " << note;

	return transitionClaim(claimId, c.state, ClaimState::RECOVERY_REQUIRED, extra, "", note);
}

// ---------------------------------------------------------------------------------------------------------------
// Delivery slots
// ---------------------------------------------------------------------------------------------------------------

bool HolidayRewardManager::getDeliveries(uint64 claimId, std::vector<DeliveryRecord>& out) {
	out.clear();

	try {
		StringBuffer sql;
		sql << "SELECT `delivery_id`, `claim_id`, `slot_id`, `slot_kind`, `reward_id`, `persistent_delivery_id`, `recipient_oid`, COALESCE(`created_object_id`, 0), `state`, COALESCE(UNIX_TIMESTAMP(`confirmed_at`), 0), COALESCE(`recovery_note`, '') "
				<< "FROM `holiday_reward_deliveries` WHERE `claim_id` = " << claimId << " ORDER BY `slot_id`";

		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql.toString()));

		while (res != nullptr && res->next()) {
			DeliveryRecord d;
			d.deliveryId = res->getUnsignedLong(0);
			d.claimId = res->getUnsignedLong(1);
			d.slotId = res->getUnsignedInt(2);
			d.slotKind = res->getString(3);
			d.rewardId = res->getString(4);
			d.persistentDeliveryId = res->getString(5);
			d.recipientOid = res->getUnsignedLong(6);
			d.createdObjectId = res->getUnsignedLong(7);
			d.state = HolidayRewardLogic::parseDeliveryState(std::string(res->getString(8)));
			d.confirmedEpoch = res->getLong(9);
			d.recoveryNote = res->getString(10);
			out.push_back(d);
		}

		return true;
	} catch (const Exception& e) {
		error() << "database error reading deliveries: " << e.getMessage();
		return false;
	}
}

HolidayRewardManager::OpResult HolidayRewardManager::transitionDelivery(uint64 claimId, uint32 slotId, DeliveryState from, DeliveryState to,
		const String& extraSet, const String& claimStates, const String& detail) {
	if (!HolidayRewardLogic::isValidDeliveryTransition(from, to)) {
		warning() << "invalid delivery transition " << HolidayRewardLogic::deliveryStateName(from) << " -> " << HolidayRewardLogic::deliveryStateName(to)
				<< " for claim " << claimId << " slot " << slotId;
		return OP_INVALID_STATE;
	}

	ClaimRecord claim;

	if (!selectClaimById(claimId, claim))
		return OP_DB_ERROR;

	if (!claim.found)
		return OP_NO_CLAIM;

	uint64 token = newToken();

	// The join makes the slot change conditional on the CLAIM state too, e.g. a slot cannot enter CREATING unless the
	// claim is DELIVERY_PENDING, which is what keeps releaseReservation() and beginDelivery() mutually exclusive.
	StringBuffer update;
	update << "UPDATE `holiday_reward_deliveries` d JOIN `holiday_reward_claims` c ON c.`claim_id` = d.`claim_id` SET d.`state` = '"
			<< HolidayRewardLogic::deliveryStateName(to) << "', d.`write_token` = " << token
			<< (extraSet.length() > 0 ? String(", ") + extraSet : String("")) << " WHERE d.`claim_id` = " << claimId << " AND d.`slot_id` = " << slotId
			<< " AND d.`state` = '" << HolidayRewardLogic::deliveryStateName(from) << "'"
			<< (claimStates.length() > 0 ? String(" AND c.`state` IN (") + claimStates + ")" : String(""));

	if (!runUpdate(update.toString()))
		return OP_DB_ERROR;

	cacheInvalidateClaim(claimId);

	// Verify by re-reading state AND token (state alone cannot tell us whether OUR statement made the change).
	DeliveryState state = DeliveryState::INVALID;
	uint64 stored = 0;
	bool found = false;

	try {
		StringBuffer check;
		check << "SELECT `state`, `write_token` FROM `holiday_reward_deliveries` WHERE `claim_id` = " << claimId << " AND `slot_id` = " << slotId;

		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(check.toString()));

		if (res != nullptr && res->next()) {
			found = true;
			state = HolidayRewardLogic::parseDeliveryState(std::string(res->getString(0)));
			stored = res->getUnsignedLong(1);
		}
	} catch (const Exception& e) {
		error() << "database error verifying delivery: " << e.getMessage();
		return OP_DB_ERROR;
	}

	if (!found)
		return OP_NO_CLAIM;

	if (state == to && stored == token) {
		if (logClaims())
			info(true) << "claim " << claimId << " slot " << slotId << " " << HolidayRewardLogic::deliveryStateName(from) << " -> " << HolidayRewardLogic::deliveryStateName(to);

		audit(claim, "DELIVERY", HolidayRewardLogic::deliveryStateName(from), HolidayRewardLogic::deliveryStateName(to), String("slot ") + String::valueOf(slotId) + " " + detail);
		return OP_OK;
	}

	if (state == to)
		return OP_LOST_RACE;

	if (state == from)
		return OP_INCOMPLETE; // claim-state precondition not met

	return OP_INVALID_STATE;
}

HolidayRewardManager::OpResult HolidayRewardManager::recordDeliveryStarted(uint64 claimId, uint32 slotId, uint64 plannedObjectId) {
	if (plannedObjectId == 0)
		return OP_INVALID_STATE;

	// The object id is pre-allocated and written together with the intent, so an interrupted creation can be looked up by id.
	return transitionDelivery(claimId, slotId, DeliveryState::PLANNED, DeliveryState::CREATING, String("d.`created_object_id` = ") + String::valueOf(plannedObjectId),
			"'DELIVERY_PENDING'", String("creation intent, planned object ") + String::valueOf(plannedObjectId));
}

HolidayRewardManager::OpResult HolidayRewardManager::recordDeliveryCreated(uint64 claimId, uint32 slotId, uint64 objectId) {
	if (objectId == 0)
		return OP_INVALID_STATE;

	return transitionDelivery(claimId, slotId, DeliveryState::CREATING, DeliveryState::CREATED, String("d.`created_object_id` = ") + String::valueOf(objectId),
			"'DELIVERY_PENDING'", String("object ") + String::valueOf(objectId));
}

HolidayRewardManager::OpResult HolidayRewardManager::recordDeliveryConfirmed(uint64 claimId, uint32 slotId) {
	return transitionDelivery(claimId, slotId, DeliveryState::CREATED, DeliveryState::CONFIRMED, "d.`confirmed_at` = NOW()", "'DELIVERY_PENDING'", "confirmed");
}

HolidayRewardManager::OpResult HolidayRewardManager::recordDeliveryCreationFailed(uint64 claimId, uint32 slotId) {
	return transitionDelivery(claimId, slotId, DeliveryState::CREATING, DeliveryState::PLANNED, "d.`created_object_id` = NULL", "'DELIVERY_PENDING'", "creation failed, no object exists");
}

HolidayRewardManager::OpResult HolidayRewardManager::markDeliveryRecoveryRequired(uint64 claimId, uint32 slotId, const String& note) {
	std::vector<DeliveryRecord> rows;

	if (!getDeliveries(claimId, rows))
		return OP_DB_ERROR;

	for (const DeliveryRecord& d : rows) {
		if (d.slotId == slotId) {
			warning() << "claim " << claimId << " slot " << slotId << " marked RECOVERY_REQUIRED: " << note;

			return transitionDelivery(claimId, slotId, d.state, DeliveryState::RECOVERY_REQUIRED,
					String("d.`recovery_note` = '") + sqlEscape(truncateText(note, 250)) + "'", "", note);
		}
	}

	return OP_NO_CLAIM;
}

// ---------------------------------------------------------------------------------------------------------------
// Diagnostics (read-only)
// ---------------------------------------------------------------------------------------------------------------

String HolidayRewardManager::describeStatus() {
	StringBuffer out;

	bool configEnabled = ConfigManager::instance()->getBool("Core3.HolidayRewards.Enabled", false);

	out << "Holiday rewards: config " << (configEnabled ? "ENABLED" : "disabled") << ", framework " << (frameworkEnabled.load() ? "running" : "NOT running")
			<< (configEnabled && !frameworkEnabled.load() ? " (tables missing or startup failed, see log)" : "") << "\n";

	std::vector<EventConfig> copy;

	{
		Locker locker(&configMutex);
		copy = events;
	}

	int64 now = nowEpoch();

	out << "Events loaded: " << (int)copy.size() << "\n";

	for (const EventConfig& ev : copy) {
		bool active = HolidayRewardLogic::isEventActive(ev, now);

		out << "- " << toEngine(ev.eventId) << " \"" << toEngine(ev.eventName) << "\" event " << (ev.enabled ? "enabled" : "disabled") << ", "
				<< (active ? "ACTIVE" : (now < ev.startUtc ? "upcoming" : "ended")) << ", " << toEngine(HolidayRewardLogic::formatUtcIso8601(ev.startUtc)) << " <= t < "
				<< toEngine(HolidayRewardLogic::formatUtcIso8601(ev.endUtc)) << "\n";

		if (!frameworkEnabled.load())
			continue;

		try {
			StringBuffer sql;
			sql << "SELECT `state`, COUNT(*) FROM `holiday_reward_claims` WHERE `event_id` = '" << sqlEscape(toEngine(ev.eventId)) << "' GROUP BY `state`";

			UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql.toString()));

			int eligible = 0, reserved = 0, pending = 0, claimed = 0, recovery = 0;

			while (res != nullptr && res->next()) {
				ClaimState s = HolidayRewardLogic::parseClaimState(std::string(res->getString(0)));
				int n = res->getInt(1);

				switch (s) {
				case ClaimState::ELIGIBLE: eligible = n; break;
				case ClaimState::RESERVED: reserved = n; break;
				case ClaimState::DELIVERY_PENDING: pending = n; break;
				case ClaimState::CLAIMED: claimed = n; break;
				case ClaimState::RECOVERY_REQUIRED: recovery = n; break;
				default: break;
				}
			}

			out << "    recipients assigned: " << (eligible + reserved + pending + claimed + recovery) << " (eligible/unclaimed " << eligible << ", reserved " << reserved
					<< ", delivery pending " << pending << ", claimed " << claimed << ", recovery required " << recovery << ")\n";
		} catch (const Exception&) {
			out << "    (database error reading counts)\n";
		}
	}

	return out.toString();
}

String HolidayRewardManager::describeAccount(const String& eventId, uint32 accountId) {
	StringBuffer out;

	ClaimRecord claim;
	bool dbError = false;

	if (!getClaim(eventId, accountId, claim, dbError)) {
		out << (dbError ? "Database error reading the claim." : "No recipient has been designated for that account and event.");
		return out.toString();
	}

	out << "Event " << claim.eventId << ", account " << claim.accountId << ", claim " << claim.claimId << "\n"
			<< "Designated character: " << claim.characterOid << ", state " << HolidayRewardLogic::claimStateName(claim.state) << "\n"
			<< "First eligible login: " << toEngine(HolidayRewardLogic::formatUtcIso8601(claim.firstLoginEpoch)) << "\n"
			<< "Selected reward: " << (claim.selectedRewardId.length() > 0 ? claim.selectedRewardId : String("(none)")) << ", config " << claim.configVersion
			<< (claim.recoveryNote.length() > 0 ? String("\nClaim recovery note: ") + claim.recoveryNote : String(""));

	std::vector<DeliveryRecord> rows;

	if (getDeliveries(claim.claimId, rows)) {
		for (const DeliveryRecord& d : rows)
			out << "\nSlot " << d.slotId << " " << d.slotKind << " " << d.rewardId << ": " << HolidayRewardLogic::deliveryStateName(d.state)
					<< (d.createdObjectId != 0 ? String(", object ") + String::valueOf(d.createdObjectId) : String(""))
					<< (d.confirmedEpoch != 0 ? String(", confirmed ") + toEngine(HolidayRewardLogic::formatUtcIso8601(d.confirmedEpoch)) : String(""))
					<< (d.recoveryNote.length() > 0 ? String(", note: ") + d.recoveryNote : String(""));
	}

	return out.toString();
}
