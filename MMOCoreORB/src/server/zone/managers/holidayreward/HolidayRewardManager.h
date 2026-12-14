/*
 * HolidayRewardManager.h
 *
 * Bellum Gero Holiday Login Reward Framework (Phase 2: eligibility, recipient assignment, claim state machine and
 * delivery tracking. Phase 3 adds the selection SUI and the actual item generation/delivery on top of the
 * interfaces below. NOTHING in this class creates or hands out items.)
 *
 * Architecture
 *   - Event definitions live in scripts/managers/holiday_rewards/holiday_events.lua (+ optional conf/holiday_events-local.lua). The master
 *     switch lives in config.lua / config-local.lua as Core3.HolidayRewards.Enabled (default false).
 *   - Durable state is in MariaDB (holiday_reward_claims / _deliveries / _audit, see sql/updates/bg_holiday_rewards_001.sql).
 *   - The login hook is PlayerObjectImplementation::notifyOnline(): it runs after the character is in the zone.
 *
 * Concurrency guarantees (all enforced by the database, never by an in-memory check):
 *   - Recipient assignment: INSERT ... ON DUPLICATE KEY UPDATE against UNIQUE(event_id, account_id, claim_slot),
 *     followed by a SELECT of the authoritative row. Exactly one row can exist, so exactly one character is
 *     designated; every other attempt reads and respects it.
 *   - State changes: conditional UPDATE ... WHERE state = <expected>, each stamped with a random write_token, then a
 *     SELECT that must show the new state AND our token. Affected-row counts are NOT used: ResultSet::getRowsAffected()
 *     reads mysql_affected_rows() after the connection mutex is released, so another thread's statement on the same
 *     connection could be reported instead.
 *   - Every database error fails closed (the call reports an error and nothing is granted).
 *
 * Thread safety: all public methods are safe to call from any thread and take no object locks. Callers (Phase 3)
 * must NOT hold a player/creature lock while calling methods that touch the database; do the database step first,
 * then lock the player to create/transfer items.
 */

#ifndef HOLIDAYREWARDMANAGER_H_
#define HOLIDAYREWARDMANAGER_H_

#include "engine/engine.h"

#include <atomic>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "HolidayRewardLogic.h"

namespace server { namespace zone { namespace objects { namespace creature { class CreatureObject; } namespace tangible { class TangibleObject; } } } }
using namespace server::zone::objects::creature;
using namespace server::zone::objects::tangible;

class HolidayRewardManager : public Singleton<HolidayRewardManager>, public Logger, public Object {
public:
	using ClaimState = HolidayRewardLogic::ClaimState;
	using DeliveryState = HolidayRewardLogic::DeliveryState;
	using EventConfig = HolidayRewardLogic::EventConfig;
	using RewardDef = HolidayRewardLogic::RewardDef;

	enum EligibilityCode : int {
		ELIG_DISABLED = 0,          // framework switched off or tables unavailable
		ELIG_UNKNOWN_EVENT,
		ELIG_EVENT_NOT_ACTIVE,      // outside [start, end) and no existing claim for this account
		ELIG_ACCOUNT_INELIGIBLE,    // account creation cutoff / minimum age / unknown account
		ELIG_NO_ASSIGNMENT,         // eligible account, nothing assigned yet (only when assignIfMissing = false)
		ELIG_RECIPIENT_SELF,        // this character is the designated recipient; claim.state says how far it got
		ELIG_RECIPIENT_OTHER,       // another character on the account is the designated recipient
		ELIG_ALREADY_CLAIMED,       // this character's claim is complete
		ELIG_RECOVERY_REQUIRED,     // this character's claim needs administrator reconciliation
		ELIG_DB_ERROR               // database problem: fail closed
	};

	enum OpResult : int {
		OP_OK = 0,
		OP_OK_RESUMED,              // reservation already existed with the same selection (idempotent repeat)
		OP_DISABLED,
		OP_UNKNOWN_EVENT,
		OP_EVENT_NOT_ACTIVE,
		OP_NOT_RECIPIENT,
		OP_NO_CLAIM,
		OP_INVALID_SELECTION,
		OP_INVALID_STATE,           // the transition is not allowed from the current state
		OP_ALREADY_RESERVED_DIFFERENT, // a different selection is already frozen
		OP_LOST_RACE,               // another caller performed the transition first; re-read and respect it
		OP_CONFIG_CHANGED,          // reward configuration changed since the claim was assigned/reserved
		OP_INCOMPLETE,              // completeClaim(): not every slot is CONFIRMED
		OP_DB_ERROR
	};

	struct ClaimRecord {
		bool found = false;
		uint64 claimId = 0;
		String eventId;
		uint32 accountId = 0;
		uint64 characterOid = 0;
		ClaimState state = ClaimState::INVALID;
		String selectedRewardId;
		String configVersion;
		String packageSnapshot;
		uint64 writeToken = 0;
		int64 firstLoginEpoch = 0;
		String recoveryNote;
	};

	struct DeliveryRecord {
		uint64 deliveryId = 0;
		uint64 claimId = 0;
		uint32 slotId = 0;
		String slotKind;            // "GUARANTEED" | "SELECTED"
		String rewardId;
		String persistentDeliveryId;
		uint64 recipientOid = 0;
		uint64 createdObjectId = 0; // 0 = none recorded
		DeliveryState state = DeliveryState::INVALID;
		int64 confirmedEpoch = 0;
		String recoveryNote;
	};

	struct EligibilityResult {
		EligibilityCode code = ELIG_DISABLED;
		bool eventActive = false;
		bool newlyAssigned = false; // this very call created the assignment
		ClaimRecord claim;
	};

	struct ReserveResult {
		OpResult result = OP_DB_ERROR;
		ClaimRecord claim;
		std::vector<DeliveryRecord> deliveries;
	};

public:
	HolidayRewardManager();

	// Reads configuration, validates it, verifies the tables exist. Safe to call more than once. Never throws.
	void initialize();

	// ---- Event configuration (server authoritative, never taken from a client) -----------------------------
	// True only when the config switch is on AND startup verified the database tables (re-read on every call, so a
	// config reload takes effect without a restart).
	bool isEnabled() const;
	Vector<String> getActiveEventIds();
	bool isEventActive(const String& eventId);
	bool getEvent(const String& eventId, EventConfig& out);
	bool getGuaranteedRewards(const String& eventId, std::vector<RewardDef>& out);
	bool getSelectableRewards(const String& eventId, std::vector<RewardDef>& out);
	bool validateSelection(const String& eventId, const String& rewardId, RewardDef& selected);

	// ---- Login hook -----------------------------------------------------------------------------------------
	// Called from PlayerObject::notifyOnline(). Cheap when no event is active: no database access, no task.
	void onPlayerOnline(uint32 accountId, uint64 characterOid);

	// ---- Eligibility / recipient ----------------------------------------------------------------------------
	// assignIfMissing = true is the login path: atomically designates this character if nobody is designated yet.
	EligibilityResult checkEligibility(const String& eventId, uint32 accountId, uint64 characterOid, bool assignIfMissing);
	bool getClaim(const String& eventId, uint32 accountId, ClaimRecord& out, bool& dbError);
	// True only for the designated recipient while the claim is still ELIGIBLE (nothing reserved, event active).
	bool canReopenSelection(const String& eventId, uint32 accountId, uint64 characterOid);

	// ---- Claim lifecycle (Phase 3 calls these) ---------------------------------------------------------------
	// ELIGIBLE -> RESERVED. Freezes the selection, writes the package snapshot and PLANNED delivery rows.
	// Idempotent: repeating with the same selection returns OP_OK_RESUMED and creates nothing new.
	ReserveResult reserveClaim(const String& eventId, uint32 accountId, uint64 characterOid, const String& selectedRewardId);
	// RESERVED -> ELIGIBLE, only while every delivery slot is still PLANNED (e.g. inventory capacity check failed).
	OpResult releaseReservation(uint64 claimId);
	// RESERVED -> DELIVERY_PENDING. From here the selection is immutable.
	OpResult beginDelivery(uint64 claimId);
	// DELIVERY_PENDING -> CLAIMED, only when every slot is CONFIRMED.
	OpResult completeClaim(uint64 claimId);
	// RESERVED | DELIVERY_PENDING -> RECOVERY_REQUIRED.
	OpResult markRecoveryRequired(uint64 claimId, const String& note);

	// ---- Per-slot delivery tracking --------------------------------------------------------------------------
	bool getDeliveries(uint64 claimId, std::vector<DeliveryRecord>& out);
	OpResult recordDeliveryStarted(uint64 claimId, uint32 slotId, uint64 plannedObjectId); // PLANNED -> CREATING, BEFORE creating; stores the pre-allocated object id
	OpResult recordDeliveryCreated(uint64 claimId, uint32 slotId, uint64 objectId);      // CREATING -> CREATED
	OpResult recordDeliveryConfirmed(uint64 claimId, uint32 slotId);                     // CREATED  -> CONFIRMED
	OpResult recordDeliveryCreationFailed(uint64 claimId, uint32 slotId);                // CREATING -> PLANNED (provably no object)
	OpResult markDeliveryRecoveryRequired(uint64 claimId, uint32 slotId, const String& note);

	// ---- Phase 3: selection windows and delivery -----------------------------------------------------------
	// All of these are thread safe, return immediately and do their work on the slowQueue (database first, player locks last).
	// Opens the selection window / resumes an interrupted delivery for the character, if it is the designated recipient of an
	// eligible event. Used by the login hook (delayed) and the /claimgift command (immediate, with player feedback).
	void requestGift(uint64 playerOid, bool fromCommand, uint64 delayMs);
	// SUI callbacks only forward server-captured identifiers; nothing the client sends decides a reward.
	void requestConfirmationWindow(uint64 playerOid, const String& eventId, const String& configVersion, const String& rewardId);
	void requestClaimProcessing(uint64 playerOid, const String& eventId, const String& configVersion, const String& rewardId);

	// Explicit, audited administrator recovery of ONE ambiguous delivery slot. action = "confirm" (staff verified the item exists)
	// or "retry" (staff verified it was never created). Never resets a claim to ELIGIBLE and never creates a new entitlement.
	OpResult adminResolveSlot(uint64 claimId, uint32 slotId, const String& action, const String& adminName, uint64 adminOid, const String& reason);
	String describeClaimById(uint64 claimId);

	// ---- Read-only diagnostics -------------------------------------------------------------------------------
	String describeStatus();
	String describeAccount(const String& eventId, uint32 accountId);

	static const char* resultName(OpResult r);
	static const char* eligibilityName(EligibilityCode c);

private:
	struct CacheEntry {
		EligibilityResult result;
		int64 expiresAt = 0; // epoch seconds; 0 = never (terminal states)
	};

	void loadConfiguration();
	bool loadEventFile(const char* path, const char* globalName, std::vector<EventConfig>& out, bool optional);
	bool tablesAvailable();

	void processLogin(const String& eventId, uint32 accountId, uint64 characterOid);
	bool fetchAccountCreated(uint32 accountId, int64& createdEpoch);
	bool selectClaim(const String& eventId, uint32 accountId, ClaimRecord& out);
	bool selectClaimById(uint64 claimId, ClaimRecord& out);
	bool runUpdate(const String& sql);
	EligibilityResult buildResult(const EventConfig& ev, const ClaimRecord& claim, uint64 characterOid, bool active);

	OpResult transitionClaim(uint64 claimId, ClaimState from, ClaimState to, const String& extraSet, const String& extraWhere, const String& auditDetail);
	OpResult transitionDelivery(uint64 claimId, uint32 slotId, DeliveryState from, DeliveryState to, const String& extraSet, const String& claimStates, const String& detail);

	void cachePut(const EligibilityResult& r, const String& eventId, uint32 accountId, int64 now, bool permanent);
	bool cacheGet(const String& eventId, uint32 accountId, int64 now, EligibilityResult& out);
	void cacheInvalidate(const String& eventId, uint32 accountId);
	void cacheInvalidateClaim(uint64 claimId);

	void audit(const ClaimRecord& claim, const char* action, const char* fromState, const char* toState, const String& detail);
	void auditRaw(uint64 claimId, const String& eventId, uint32 accountId, uint64 characterOid, const char* action,
			const char* fromState, const char* toState, const String& detail);

	// ---- Phase 3 internals (HolidayRewardDelivery.cpp) ----
	enum SlotOutcome : int { SLOT_OK = 0, SLOT_RETRY_LATER, SLOT_AMBIGUOUS, SLOT_LOST_RACE, SLOT_ERROR };

	void runGift(uint64 playerOid, bool fromCommand);
	void presentSelection(CreatureObject* player, const EventConfig& ev);
	void buildConfirmationWindow(uint64 playerOid, const String& eventId, const String& configVersion, const String& rewardId);
	void processConfirmation(uint64 playerOid, const String& eventId, const String& configVersion, const String& rewardId);
	// Delivers / reconciles every slot of an already RESERVED or DELIVERY_PENDING claim. Returns true when the claim is CLAIMED.
	bool deliverClaim(CreatureObject* player, const EventConfig& ev, ClaimRecord claim);
	SlotOutcome deliverNewSlot(CreatureObject* player, const EventConfig& ev, const ClaimRecord& claim, const DeliveryRecord& slot, const RewardDef& def);
	SlotOutcome reconcileSlot(CreatureObject* player, const ClaimRecord& claim, const DeliveryRecord& slot);
	ManagedReference<TangibleObject*> createRewardObject(CreatureObject* recipient, const RewardDef& def, uint64 objectId, const String& persistentId, String& error);
	bool transferToInventory(CreatureObject* player, TangibleObject* item);
	bool preflightRewards(const EventConfig& ev, String& error);
	bool hasInventoryRoom(CreatureObject* player, int itemsNeeded);
	bool findReward(const EventConfig& ev, const String& rewardId, RewardDef& out);
	String deliveredMessage(const EventConfig& ev, const ClaimRecord& claim);
	void tell(CreatureObject* player, const String& text);
	bool beginProcessing(const String& key);
	void endProcessing(const String& key);

	void logActiveSetChange(const std::vector<std::string>& activeIds);
	bool logClaims() const;
	static uint64 newToken();

private:
	Mutex configMutex;
	std::vector<EventConfig> events;        // validated events only
	std::atomic<bool> frameworkEnabled;
	std::atomic<bool> initialized;
	std::string lastActiveSet;              // for activation/expiration logging (guarded by configMutex)

	Mutex cacheMutex;
	std::map<std::string, CacheEntry> cache; // key "event|account"

	Mutex processingMutex;
	std::set<std::string> processing;        // "event|account" claims being delivered right now (same-process duplicate suppression; the database stays authoritative)
};

#endif /* HOLIDAYREWARDMANAGER_H_ */
