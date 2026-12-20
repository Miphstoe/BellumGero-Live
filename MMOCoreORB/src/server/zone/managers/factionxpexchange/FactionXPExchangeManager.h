/*
 * FactionXPExchangeManager.h
 *
 * Bellum Gero Faction Experience Exchange: Requisitions Officers convert accumulated experience into Imperial or Rebel
 * faction points. See guides/FactionXPExchange.md for the design, configuration, deployment and recovery procedures.
 *
 * Transaction safety (the important part)
 *   Experience and faction standing both live in ONE persistent object (the player's PlayerObject), and the in-memory change
 *   is made under one player lock, so the Core3 object database can never persist "XP deducted but no points" or the reverse.
 *   The only second store is MariaDB (the account wide daily/weekly counters + the audit trail). It is kept consistent with a
 *   write-ahead protocol:
 *     1. take the account stripe mutex (serialises every conversion of one account inside this process)
 *     2. reconcile any interrupted transaction of the account (recoverAccount)
 *     3. re-txLines from live balances; a changed txLines is NEVER applied silently, the player must confirm the new one
 *     4. DB: insert the transaction (RESERVED) and atomically take the allowance (one conditional multi-table UPDATE that only
 *        succeeds while the daily AND weekly limit still hold; the database is the arbiter, not the in-memory check)
 *     5. lock the player, re-validate everything, deduct the XP, award the points and write a marker with the transaction id into
 *        the same player object (atomic with the change)
 *     6. DB: RESERVED -> COMPLETED
 *   Crash / failure handling:
 *     before 4: nothing happened.   4-5 failed: the reservation is rolled back (allowance returned).
 *     crash between 4 and 6: recovery inspects the character: marker present -> the change was persisted -> COMPLETED;
 *     marker absent -> the change was not persisted -> allowance returned, ROLLED_BACK. A character that cannot be loaded goes to
 *     MANUAL_REVIEW with the allowance kept held (fail closed).
 *
 * Thread safety: public methods are safe to call from any thread; all real work runs on the "slowQueue". No method holds an
 * object lock while it talks to the database, except the short player-locked apply step which does no I/O.
 */

#ifndef FACTIONXPEXCHANGEMANAGER_H_
#define FACTIONXPEXCHANGEMANAGER_H_

#include "engine/engine.h"

#include <atomic>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "FactionXPExchangeLogic.h"

namespace server { namespace zone { namespace objects { namespace creature { class CreatureObject; } namespace scene { class SceneObject; } } } }
using namespace server::zone::objects::creature;
using namespace server::zone::objects::scene;

class FactionXPExchangeManager : public Singleton<FactionXPExchangeManager>, public Logger, public Object {
public:
	using QuoteLine = FactionXPExchangeLogic::QuoteLine;

	enum NpcKind : int { NPC_PUBLIC = 0, NPC_CITY = 1 };

	struct Config {
		bool enabled = false;
		bool publicOfficers = true;
		bool cityOfficers = true;
		int minCityRank = 2;
		bool dailyEnabled = true;
		int64 dailyLimit = 25000;
		bool weeklyEnabled = true;
		int64 weeklyLimit = 100000;
		FactionXPExchangeLogic::ResetSchedule schedule;
		bool allowCustom = true;
		bool allowConvertAll = true;
		bool allowJedi = true;
		bool allowSpace = false;
		bool allowShipwright = true;
		float range = 24.f;
		bool logOk = true;
		bool logFail = true;
		std::map<std::string, int64> rates; // ONLY types that are valid, allowed and enabled
		bool valid = false;
	};

	// Everything read from the player while locked; used to build a txLines and to re-validate before applying.
	struct Snapshot {
		bool ok = false;
		String failure;
		String faction;       // "imperial" | "rebel"
		uint32 accountId = 0;
		String name;
		String planet;
		int64 fpCurrent = 0;
		int64 fpCap = 0;
		int64 capacity = 0;
		std::map<std::string, int64> balances; // eligible types only
	};

	struct Service {
		bool ok = false;
		String failure;
		String faction;
		NpcKind kind = NPC_PUBLIC;
		uint64 cityOid = 0;
	};

	struct Allowance {
		bool ok = false;
		int64 dailyUsed = 0, weeklyUsed = 0, dailyRemaining = 0, weeklyRemaining = 0;
		int64 dailyPeriod = 0, weeklyPeriod = 0;
		int64 nextDailyReset = 0, nextWeeklyReset = 0;
	};

public:
	FactionXPExchangeManager();

	// Reads and validates the configuration, verifies the tables, schedules the startup reconciliation. Safe to call twice.
	void initialize();
	bool isEnabled();

	// Mobile template name -> faction ("imperial"/"rebel"); false if it is not a Requisitions Officer.
	static bool officerFaction(const String& templateName, String& faction);

	// ---- entry points (all asynchronous, never block the caller) ------------------------------------------------
	// view: crafting | combat | medical | entertainment | support | space | all | rates | allowance
	void requestOpen(uint64 playerOid, uint64 npcOid, const String& view);
	void requestTypeChosen(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType);
	void requestModeChosen(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType, bool custom);
	void requestAmountEntered(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType, const String& text);
	void requestConfirm(uint64 playerOid, uint64 npcOid, uint64 token, uint64 confirmId, const String& view, const std::vector<QuoteLine>& txLines);

	// Administrator diagnostics (read only).
	String describeStatus();
	String describeAccount(uint32 accountId);

	// Reconciles every interrupted (RESERVED) transaction. Runs once at startup; also callable by an administrator.
	void sweepPending();

	static String formatNumber(int64 value);

private:
	struct Session {
		uint64 token = 0;
		uint64 npcOid = 0;
		uint64 pendingConfirm = 0;
		int64 expiresAt = 0;
	};

	Config getConfig();
	void loadConfig(Config& out, bool logProblems);

	// ---- validation ------------------------------------------------------------------------------------------
	Service checkService(CreatureObject* player, SceneObject* npc, const Config& cfg);
	Snapshot takeSnapshot(CreatureObject* player, const Service& svc, const Config& cfg);
	Allowance loadAllowance(uint32 accountId, const Config& cfg);
	FactionXPExchangeLogic::Allowance toLogicAllowance(const Allowance& a, const Snapshot& s) const;
	std::vector<FactionXPExchangeLogic::PoolRequest> poolsFor(const Snapshot& s, const Config& cfg, const String& view, const String& xpType, int64 requestedXp);
	bool inView(const FactionXPExchangeLogic::XpTypeDef& d, const String& view) const;

	// ---- sessions --------------------------------------------------------------------------------------------
	uint64 openSession(uint64 playerOid, uint64 npcOid);
	bool sessionValid(uint64 playerOid, uint64 npcOid, uint64 token);
	uint64 newConfirmId(uint64 playerOid);
	bool consumeConfirm(uint64 playerOid, uint64 token, uint64 confirmId);

	// ---- windows (all create the window under the player lock and never stack windows) ------------------------
	void openMenu(uint64 playerOid, uint64 npcOid, const String& view);
	void showList(CreatureObject* player, uint64 npcOid, uint64 token, const String& view, const Service& svc, const Snapshot& snap, const Allowance& al, const Config& cfg);
	void showMode(CreatureObject* player, uint64 npcOid, uint64 token, const String& view, const String& xpType, const Snapshot& snap, const Config& cfg);
	void showAmount(CreatureObject* player, uint64 npcOid, uint64 token, const String& view, const String& xpType, const String& defaultText);
	void showConfirm(CreatureObject* player, uint64 npcOid, uint64 token, const String& view, const Service& svc, const Snapshot& snap, const Allowance& al, const Config& cfg, const std::vector<QuoteLine>& txLines, bool refreshed);
	void showInfo(CreatureObject* player, const String& title, const String& text);
	void showRates(CreatureObject* player, const Config& cfg);
	void showAllowance(CreatureObject* player, const Snapshot& snap, const Allowance& al, const Config& cfg);
	void clearWindows(CreatureObject* player);
	String headerText(const Service& svc, const Snapshot& snap, const Allowance& al, const Config& cfg);

	void handleTypeChosen(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType);
	void handleModeChosen(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType, bool custom);
	void handleAmountEntered(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType, const String& text);
	void handleConfirm(uint64 playerOid, uint64 npcOid, uint64 token, uint64 confirmId, const String& view, const std::vector<QuoteLine>& txLines);
	void presentQuote(CreatureObject* player, uint64 npcOid, uint64 token, const String& view, const String& xpType, int64 requestedXp);

	// ---- the transaction -------------------------------------------------------------------------------------
	enum ApplyResult : int { APPLY_OK = 0, APPLY_STALE, APPLY_LIMIT, APPLY_ERROR };
	ApplyResult executeExchange(CreatureObject* player, SceneObject* npc, const Service& svc, const Config& cfg, const std::vector<QuoteLine>& txLines, String& txIdOut, int64& fpAfter, const Allowance& before);

	// ---- database --------------------------------------------------------------------------------------------
	bool tablesAvailable();
	bool runUpdate(const String& sql);
	bool insertReservation(const String& txId, const Snapshot& snap, uint64 playerOid, uint64 npcOid, const Service& svc, int64 dp, int64 wp, const std::vector<QuoteLine>& txLines);
	bool takeAllowance(const String& txId, uint32 accountId, int64 dp, int64 wp, int64 fp, const Config& cfg, bool& taken);
	bool markCompleted(const String& txId, int64 fpAfter);
	bool rollbackTx(const String& txId, const String& note);
	bool setManualReview(const String& txId, const String& note);
	String txState(const String& txId, bool& dbError);
	void recoverAccount(uint32 accountId);
	void recoverTx(const String& txId, uint64 characterOid, uint32 accountId);

	String newTxId();
	static uint64 newToken();
	void tell(CreatureObject* player, const String& text);
	void logFailure(const Snapshot& snap, const String& reason);

private:
	Mutex configMutex;
	Config cachedConfig;
	int cachedConfigVersion;
	std::atomic<bool> tablesOk;
	std::atomic<bool> initialized;

	static constexpr int STRIPES = 64;
	std::mutex accountStripes[STRIPES]; // one conversion per account at a time (stripe by account id)

	Mutex sessionMutex;
	std::map<uint64, Session> sessions; // by player oid
};

#endif /* FACTIONXPEXCHANGEMANAGER_H_ */
