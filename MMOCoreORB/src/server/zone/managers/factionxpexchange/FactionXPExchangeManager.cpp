/*
 * FactionXPExchangeManager.cpp - see FactionXPExchangeManager.h for the design and the transaction protocol.
 */

#include "FactionXPExchangeManager.h"
#include "FactionXPExchangeSuiCallbacks.h"

#include "conf/ConfigManager.h"
#include "server/ServerCore.h"
#include "server/db/ServerDatabase.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/Zone.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/sui/SuiWindowType.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/player/sui/inputbox/SuiInputBox.h"
#include "server/zone/objects/player/sui/messagebox/SuiMessageBox.h"
#include "server/zone/objects/region/CityRegion.h"
#include "server/zone/objects/transaction/TransactionLog.h"
#include "server/zone/managers/faction/FactionManager.h"

#include <cmath>
#include <ctime>

using namespace FactionXPExchangeLogic;

namespace {

const char* MSG_DISABLED = "The Faction Experience Exchange service is currently unavailable.";
const char* MSG_NEUTRAL = "You must enlist with the Empire or Rebel Alliance before exchanging experience for faction points.";
const char* MSG_WRONG_FACTION = "This Requisitions Officer only provides services to members of their faction.";
const char* MSG_NO_XP = "You do not have enough experience to complete this exchange.";
const char* MSG_STALE = "Your experience or faction point balance has changed. Please review the updated exchange before confirming.";
const char* MSG_CAP = "You have reached your current faction point capacity. No experience has been consumed.";
const char* MSG_TOO_FAR = "You are too far away from the Requisitions Officer.";

const int64 SESSION_SECONDS = 600;

String sqlEscape(const String& in) {
	String out = in;
	Database::escapeString(out);
	return out;
}

int64 nowEpoch() {
	return static_cast<int64>(time(nullptr));
}

// MySqlDatabase::executeStatement() is ASYNCHRONOUS (queued on a database thread), so a read right after it can run first.
// Every write here goes through executeQuery(), which is synchronous, so the read-backs that follow see the result.
void execSync(const String& sql) {
	UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql));
}

String lower(const String& s) {
	return s.toLowerCase();
}

ManagedReference<CreatureObject*> resolvePlayer(uint64 oid) {
	ZoneServer* zoneServer = ServerCore::getZoneServer();

	if (zoneServer == nullptr)
		return nullptr;

	ManagedReference<SceneObject*> object = zoneServer->getObject(oid);

	return object.castTo<CreatureObject*>();
}

ManagedReference<SceneObject*> resolveObject(uint64 oid) {
	ZoneServer* zoneServer = ServerCore::getZoneServer();

	if (zoneServer == nullptr)
		return nullptr;

	return zoneServer->getObject(oid);
}

String toEngine(const std::string& s) {
	return String(s.c_str());
}

std::string toStd(const String& s) {
	return std::string(s.toCharArray());
}

String factionDisplay(const String& faction) {
	return faction == "imperial" ? "Imperial" : "Rebel";
}

} // namespace

FactionXPExchangeManager::FactionXPExchangeManager() : Logger("FactionXPExchange"), configMutex("FactionXPExchange config"), cachedConfigVersion(-1),
		tablesOk(false), initialized(false), sessionMutex("FactionXPExchange sessions") {
}

String FactionXPExchangeManager::formatNumber(int64 value) {
	bool neg = value < 0;
	uint64 v = neg ? static_cast<uint64>(-(value + 1)) + 1 : static_cast<uint64>(value);
	String digits = String::valueOf(static_cast<uint64>(v));
	String out;
	int n = digits.length();

	for (int i = 0; i < n; ++i) {
		out += digits.subString(i, i + 1);

		if (i < n - 1 && (n - i - 1) % 3 == 0)
			out += ",";
	}

	return neg ? String("-") + out : out;
}

uint64 FactionXPExchangeManager::newToken() {
	uint64 t = ((uint64)System::random() << 32) ^ (uint64)System::random();
	t &= 0x3FFFFFFFFFFFFFFFULL;

	return t == 0 ? 1 : t;
}

String FactionXPExchangeManager::newTxId() {
	char buf[40];
	snprintf(buf, sizeof(buf), "%016llx%016llx", (unsigned long long)newToken() ^ (unsigned long long)nowEpoch(), (unsigned long long)newToken());

	return String(buf);
}

bool FactionXPExchangeManager::officerFaction(const String& templateName, String& faction) {
	if (templateName == "imperial_requisitions_officer") {
		faction = "imperial";
		return true;
	}

	if (templateName == "rebel_requisitions_officer") {
		faction = "rebel";
		return true;
	}

	return false;
}

// ---------------------------------------------------------------------------------------------------------------
// Configuration (Core3.FactionXPExchange.* in conf/config.lua, overridable in conf/config-local.lua)
// ---------------------------------------------------------------------------------------------------------------

void FactionXPExchangeManager::loadConfig(Config& c, bool logProblems) {
	ConfigManager* cm = ConfigManager::instance();
	const String b = "Core3.FactionXPExchange.";

	c = Config();
	c.valid = true;

	c.enabled = cm->getBool(b + "Enabled", false);
	c.publicOfficers = cm->getBool(b + "EnablePublicOfficers", true);
	c.cityOfficers = cm->getBool(b + "EnableCityOfficers", true);
	c.minCityRank = cm->getInt(b + "MinimumCityRank", 2);
	c.dailyEnabled = cm->getBool(b + "EnableDailyAccountLimit", true);
	c.dailyLimit = cm->getInt(b + "DailyAccountLimit", 25000);
	c.weeklyEnabled = cm->getBool(b + "EnableWeeklyAccountLimit", true);
	c.weeklyLimit = cm->getInt(b + "WeeklyAccountLimit", 100000);
	c.allowCustom = cm->getBool(b + "AllowCustomAmount", true);
	c.allowConvertAll = cm->getBool(b + "AllowConvertAll", true);
	c.allowJedi = cm->getBool(b + "AllowJediXP", true);
	c.allowSpace = cm->getBool(b + "AllowSpaceXP", false);
	c.allowShipwright = cm->getBool(b + "AllowShipwrightXP", true);
	c.range = cm->getFloat(b + "InteractionRange", 24.f);
	c.logOk = cm->getBool(b + "LogConversions", true);
	c.logFail = cm->getBool(b + "LogFailedConversions", true);

	auto problem = [&](const String& what) {
		c.valid = false;

		if (logProblems)
			error() << "invalid configuration: " << what << "; the exchange stays DISABLED until it is fixed";
	};

	if (c.dailyEnabled && (c.dailyLimit < 1 || c.dailyLimit > 1000000000))
		problem("DailyAccountLimit must be between 1 and 1,000,000,000");

	if (c.weeklyEnabled && (c.weeklyLimit < 1 || c.weeklyLimit > 1000000000))
		problem("WeeklyAccountLimit must be between 1 and 1,000,000,000");

	if (c.dailyEnabled && c.weeklyEnabled && c.weeklyLimit < c.dailyLimit && logProblems)
		warning() << "WeeklyAccountLimit (" << c.weeklyLimit << ") is lower than DailyAccountLimit (" << c.dailyLimit << "): the weekly limit always wins";

	if (c.minCityRank < 1 || c.minCityRank > 10)
		problem("MinimumCityRank must be between 1 and 10");

	if (c.range < 1.f || c.range > 128.f)
		problem("InteractionRange must be between 1 and 128");

	TimeZoneId zoneTz = TimeZoneId::EASTERN;
	String tz = cm->getString(b + "ResetTimeZone", "America/New_York");

	if (!parseZone(toStd(tz), zoneTz))
		problem(String("ResetTimeZone '") + tz + "' is not supported (use America/New_York or UTC)");

	int weekday = 1;
	String day = cm->getString(b + "WeeklyResetDay", "Monday");

	if (!parseWeekday(toStd(day), weekday))
		problem(String("WeeklyResetDay '") + day + "' is not a weekday name (Sunday..Saturday)");

	int dh = cm->getInt(b + "DailyResetHour", 0);
	int wh = cm->getInt(b + "WeeklyResetHour", 0);

	if (dh < 0 || dh > 23)
		problem("DailyResetHour must be 0-23");

	if (wh < 0 || wh > 23)
		problem("WeeklyResetHour must be 0-23");

	c.schedule.zone = zoneTz;
	c.schedule.weeklyDay = weekday;
	c.schedule.dailyHour = dh;
	c.schedule.weeklyHour = wh;

	// Hard policy, not configurable: warn if someone tried.
	if (logProblems) {
		if (cm->getBool(b + "AllowForceSensitiveXP", false))
			warning() << "AllowForceSensitiveXP is ignored: Force Sensitive experience is never convertible";

		if (cm->getInt(b + "RecruitmentCost", 0) != 0 || cm->getInt(b + "AdditionalMaintenanceCost", 0) != 0)
			warning() << "RecruitmentCost / AdditionalMaintenanceCost are ignored: city Requisitions Officers are always free and have no maintenance";
	}

	// Rates: only registered, non-forbidden types with a valid rate and an allowed pool become convertible.
	for (const XpTypeDef& d : registry()) {
		int64 rate = d.approvedRate;
		String key = b + "Rates." + d.id;

		if (cm->contains(key))
			rate = cm->getInt(key, 0);

		if (!isValidRate(rate)) {
			if (logProblems)
				error() << "rate for '" << d.id << "' is " << rate << " (must be 1.." << kMaxRate << "): that type is NOT convertible";
			continue;
		}

		if (d.space && !c.allowSpace)
			continue;

		if (std::string(d.id) == "jedi_general" && !c.allowJedi)
			continue;

		if (std::string(d.id) == "shipwright" && !c.allowShipwright)
			continue;

		c.rates[d.id] = rate;
	}

	// Identifiers in Rates that this build does not know about must not silently become eligible.
	if (logProblems) {
		try {
			JSONSerializationType json;

			if (cm->getAsJSON("Core3.FactionXPExchange.Rates", json) && json.contains("Core3") && json["Core3"].contains("FactionXPExchange")
					&& json["Core3"]["FactionXPExchange"].contains("Rates") && json["Core3"]["FactionXPExchange"]["Rates"].is_object()) {
				for (auto& el : json["Core3"]["FactionXPExchange"]["Rates"].items()) {
					const std::string& id = el.key();

					if (isForbidden(id))
						warning() << "Rates." << id.c_str() << " is a restricted experience type and is NOT convertible";
					else if (findType(id) == nullptr)
						warning() << "Rates." << id.c_str() << " is not a supported experience identifier and is NOT convertible";
				}
			}
		} catch (...) {
			warning() << "could not enumerate Core3.FactionXPExchange.Rates for validation";
		}
	}
}

FactionXPExchangeManager::Config FactionXPExchangeManager::getConfig() {
	int version = ConfigManager::instance()->getConfigVersion();

	Locker locker(&configMutex);

	if (version != cachedConfigVersion) {
		loadConfig(cachedConfig, false);
		cachedConfigVersion = version;
	}

	return cachedConfig;
}

bool FactionXPExchangeManager::isEnabled() {
	Config cfg = getConfig();

	return cfg.enabled && cfg.valid && tablesOk.load();
}

void FactionXPExchangeManager::initialize() {
	try {
		Config cfg;
		loadConfig(cfg, true);

		{
			Locker locker(&configMutex);
			cachedConfig = cfg;
			cachedConfigVersion = ConfigManager::instance()->getConfigVersion();
		}

		if (!cfg.enabled) {
			tablesOk = false;
			initialized = true;
			info(true) << "Faction experience exchange is DISABLED (Core3.FactionXPExchange.Enabled = false). " << (int)cfg.rates.size() << " convertible XP types configured.";
			return;
		}

		if (!cfg.valid) {
			tablesOk = false;
			initialized = true;
			return;
		}

		if (!tablesAvailable()) {
			tablesOk = false;
			initialized = true;
			error() << "faction experience exchange is DISABLED: run sql/updates/bg_faction_xp_exchange_001.sql first";
			return;
		}

		tablesOk = true;
		initialized = true;

		info(true) << "Faction experience exchange ENABLED: " << (int)cfg.rates.size() << " convertible XP types, limits "
				<< (cfg.dailyEnabled ? formatNumber(cfg.dailyLimit) : String("off")) << "/day, "
				<< (cfg.weeklyEnabled ? formatNumber(cfg.weeklyLimit) : String("off")) << "/week, space XP " << (cfg.allowSpace ? "ON" : "off");

		// Reconcile transactions interrupted by a previous crash/restart, after the zones have loaded.
		Core::getTaskManager()->scheduleTask([this] () {
			try {
				sweepPending();
			} catch (const Exception& e) {
				error() << "startup reconciliation failed: " << e.getMessage();
			} catch (...) {
				error() << "startup reconciliation failed (unknown exception)";
			}
		}, "FactionXPExchangeSweep", 90000, "slowQueue");
	} catch (...) {
		tablesOk = false;
		error() << "initialize failed with an unknown exception, the exchange is DISABLED";
	}
}

bool FactionXPExchangeManager::tablesAvailable() {
	static const char* tables[] = { "faction_xp_exchange_usage", "faction_xp_exchange_transactions", "faction_xp_exchange_transaction_items" };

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

bool FactionXPExchangeManager::runUpdate(const String& sql) {
	try {
		// Synchronous on purpose: callers must know the statement completed before they read the result back.
		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql));
		return true;
	} catch (const Exception& e) {
		error() << "database error: " << e.getMessage();
		return false;
	}
}

void FactionXPExchangeManager::tell(CreatureObject* player, const String& text) {
	if (player != nullptr)
		player->sendSystemMessage(text);
}

void FactionXPExchangeManager::logFailure(const Snapshot& snap, const String& reason) {
	if (!getConfig().logFail)
		return;

	info(true) << "[FACTION-XP-EXCHANGE] Account: " << snap.accountId << " Character: " << snap.name << " Result: FAILED (" << reason << ")";
}

// ---------------------------------------------------------------------------------------------------------------
// Sessions: one active exchange conversation per player. A newer menu invalidates every older window.
// ---------------------------------------------------------------------------------------------------------------

uint64 FactionXPExchangeManager::openSession(uint64 playerOid, uint64 npcOid) {
	Locker locker(&sessionMutex);

	// Opportunistic cleanup keeps the map bounded without a timer.
	int64 now = nowEpoch();

	for (auto it = sessions.begin(); it != sessions.end();) {
		if (it->second.expiresAt < now)
			it = sessions.erase(it);
		else
			++it;
	}

	Session s;
	s.token = newToken();
	s.npcOid = npcOid;
	s.expiresAt = now + SESSION_SECONDS;
	sessions[playerOid] = s;

	return s.token;
}

bool FactionXPExchangeManager::sessionValid(uint64 playerOid, uint64 npcOid, uint64 token) {
	Locker locker(&sessionMutex);

	auto it = sessions.find(playerOid);

	if (it == sessions.end())
		return false;

	return it->second.token == token && it->second.npcOid == npcOid && it->second.expiresAt >= nowEpoch();
}

uint64 FactionXPExchangeManager::newConfirmId(uint64 playerOid) {
	Locker locker(&sessionMutex);

	auto it = sessions.find(playerOid);

	if (it == sessions.end())
		return 0;

	it->second.pendingConfirm = newToken();
	return it->second.pendingConfirm;
}

// One shot: a confirmation can be answered once, a replay finds pendingConfirm cleared.
bool FactionXPExchangeManager::consumeConfirm(uint64 playerOid, uint64 token, uint64 confirmId) {
	Locker locker(&sessionMutex);

	auto it = sessions.find(playerOid);

	if (it == sessions.end() || it->second.token != token || confirmId == 0 || it->second.pendingConfirm != confirmId || it->second.expiresAt < nowEpoch())
		return false;

	it->second.pendingConfirm = 0;
	return true;
}

// ---------------------------------------------------------------------------------------------------------------
// Validation
// ---------------------------------------------------------------------------------------------------------------

FactionXPExchangeManager::Service FactionXPExchangeManager::checkService(CreatureObject* player, SceneObject* npc, const Config& cfg) {
	Service svc;

	if (!cfg.enabled || !cfg.valid || !tablesOk.load()) {
		svc.failure = MSG_DISABLED;
		return svc;
	}

	if (player == nullptr || npc == nullptr || !npc->isAiAgent()) {
		svc.failure = MSG_DISABLED;
		return svc;
	}

	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr || !ghost->isOnline()) {
		svc.failure = MSG_DISABLED;
		return svc;
	}

	AiAgent* ai = npc->asAiAgent();

	if (ai == nullptr || ai->isDead() || ai->getCreatureTemplate() == nullptr) {
		svc.failure = MSG_DISABLED;
		return svc;
	}

	String faction;

	if (!officerFaction(ai->getCreatureTemplate()->getTemplateName(), faction)) {
		svc.failure = MSG_DISABLED;
		return svc;
	}

	if (player->getZone() == nullptr || player->getZone() != npc->getZone() || player->getDistanceTo(npc) > cfg.range) {
		svc.failure = MSG_TOO_FAR;
		return svc;
	}

	ManagedReference<CityRegion*> city = npc->getCityRegion().get();

	if (city != nullptr && city->containsRequisitionOfficer(npc)) {
		// Player city officer. Below the minimum rank the SERVICE is switched off, the NPC is never deleted for it.
		if (!cfg.cityOfficers || city->getCityRank() < cfg.minCityRank) {
			svc.failure = MSG_DISABLED;
			return svc;
		}

		svc.kind = NPC_CITY;
		svc.cityOid = city->getObjectID();
	} else {
		if (!cfg.publicOfficers) {
			svc.failure = MSG_DISABLED;
			return svc;
		}

		svc.kind = NPC_PUBLIC;
	}

	uint32 playerFaction = player->getFaction();

	if (playerFaction == 0) {
		svc.failure = MSG_NEUTRAL;
		return svc;
	}

	if (playerFaction != faction.hashCode()) {
		svc.failure = MSG_WRONG_FACTION;
		return svc;
	}

	svc.faction = faction;
	svc.ok = true;
	return svc;
}

FactionXPExchangeManager::Snapshot FactionXPExchangeManager::takeSnapshot(CreatureObject* player, const Service& svc, const Config& cfg) {
	Snapshot s;

	Locker locker(player);

	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr || !ghost->isOnline() || !svc.ok) {
		s.failure = MSG_DISABLED;
		return s;
	}

	// Never trust a cached faction: it is re-read from the character every time.
	if (player->getFaction() != svc.faction.hashCode()) {
		s.failure = MSG_WRONG_FACTION;
		return s;
	}

	s.faction = svc.faction;
	s.accountId = ghost->getAccountID();
	s.name = player->getFirstName();
	s.planet = player->getZone() != nullptr ? player->getZone()->getZoneName() : String("");
	s.fpCurrent = static_cast<int64>(std::floor(ghost->getFactionStanding(svc.faction)));
	s.fpCap = FactionManager::instance()->getFactionPointsCap(player->getFactionRank());
	s.capacity = s.fpCap > 0 ? std::max<int64>(0, s.fpCap - std::max<int64>(0, s.fpCurrent)) : 0;

	for (const auto& entry : cfg.rates) {
		int64 balance = ghost->getExperience(toEngine(entry.first));

		if (balance > 0)
			s.balances[entry.first] = balance;
	}

	s.ok = true;
	return s;
}

FactionXPExchangeManager::Allowance FactionXPExchangeManager::loadAllowance(uint32 accountId, const Config& cfg) {
	Allowance a;
	int64 now = nowEpoch();

	a.dailyPeriod = dailyPeriodId(cfg.schedule, now);
	a.weeklyPeriod = weeklyPeriodId(cfg.schedule, now);
	a.nextDailyReset = nextDailyReset(cfg.schedule, now);
	a.nextWeeklyReset = nextWeeklyReset(cfg.schedule, now);

	Usage u;

	try {
		StringBuffer sql;
		sql << "SELECT `daily_period`, `daily_used`, `weekly_period`, `weekly_used` FROM `faction_xp_exchange_usage` WHERE `account_id` = " << accountId;

		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql.toString()));

		if (res != nullptr && res->next()) {
			u.dailyPeriod = res->getLong(0);
			u.dailyUsed = res->getLong(1);
			u.weeklyPeriod = res->getLong(2);
			u.weeklyUsed = res->getLong(3);
		}
	} catch (const Exception& e) {
		error() << "database error reading usage of account " << accountId << ": " << e.getMessage();
		return a; // ok stays false: fail closed
	}

	a.dailyUsed = effectiveDaily(u, a.dailyPeriod);
	a.weeklyUsed = effectiveWeekly(u, a.weeklyPeriod);
	a.dailyRemaining = remaining(cfg.dailyEnabled, cfg.dailyLimit, a.dailyUsed);
	a.weeklyRemaining = remaining(cfg.weeklyEnabled, cfg.weeklyLimit, a.weeklyUsed);
	a.ok = true;

	return a;
}

FactionXPExchangeLogic::Allowance FactionXPExchangeManager::toLogicAllowance(const Allowance& a, const Snapshot& s) const {
	FactionXPExchangeLogic::Allowance l;
	l.dailyRemaining = a.dailyRemaining;
	l.weeklyRemaining = a.weeklyRemaining;
	l.capacity = s.capacity;
	return l;
}

bool FactionXPExchangeManager::inView(const XpTypeDef& d, const String& view) const {
	if (view == "all")
		return true;

	if (view == "crafting")
		return d.category == Category::CRAFTING;

	if (view == "combat")
		return d.category == Category::COMBAT;

	if (view == "medical")
		return d.category == Category::MEDICAL;

	if (view == "entertainment")
		return d.category == Category::ENTERTAINMENT;

	if (view == "support")
		return d.category == Category::SUPPORT;

	if (view == "space")
		return d.category == Category::SPACE;

	return false;
}

// xpType empty = every eligible pool in the view; otherwise exactly that pool. requestedXp = 0 means "all of it".
std::vector<PoolRequest> FactionXPExchangeManager::poolsFor(const Snapshot& s, const Config& cfg, const String& view, const String& xpType, int64 requestedXp) {
	std::vector<PoolRequest> pools;

	for (const auto& bal : s.balances) {
		const XpTypeDef* def = findType(bal.first);
		auto rate = cfg.rates.find(bal.first);

		if (def == nullptr || rate == cfg.rates.end())
			continue;

		if (!xpType.isEmpty() && xpType != "*") {
			if (toStd(xpType) != bal.first)
				continue;
		} else if (!inView(*def, view)) {
			continue;
		}

		PoolRequest p;
		p.xpType = bal.first;
		p.rate = rate->second;
		p.available = bal.second;
		p.requestedXp = requestedXp > 0 ? requestedXp : INT64_MAX;
		pools.push_back(p);
	}

	return pools;
}

// ---------------------------------------------------------------------------------------------------------------
// Entry points (asynchronous)
// ---------------------------------------------------------------------------------------------------------------

void FactionXPExchangeManager::requestOpen(uint64 playerOid, uint64 npcOid, const String& view) {
	Core::getTaskManager()->executeTask([this, playerOid, npcOid, view] () {
		try {
			openMenu(playerOid, npcOid, view);
		} catch (const Exception& e) {
			error() << "open failed for character " << playerOid << ": " << e.getMessage();
		} catch (...) {
			error() << "open failed for character " << playerOid << " (unknown exception)";
		}
	}, "FactionXPExchange", "slowQueue");
}

void FactionXPExchangeManager::requestTypeChosen(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType) {
	Core::getTaskManager()->executeTask([this, playerOid, npcOid, token, view, xpType] () {
		try {
			handleTypeChosen(playerOid, npcOid, token, view, xpType);
		} catch (const Exception& e) {
			error() << "selection failed for character " << playerOid << ": " << e.getMessage();
		} catch (...) {
			error() << "selection failed for character " << playerOid << " (unknown exception)";
		}
	}, "FactionXPExchange", "slowQueue");
}

void FactionXPExchangeManager::requestModeChosen(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType, bool custom) {
	Core::getTaskManager()->executeTask([this, playerOid, npcOid, token, view, xpType, custom] () {
		try {
			handleModeChosen(playerOid, npcOid, token, view, xpType, custom);
		} catch (const Exception& e) {
			error() << "mode selection failed for character " << playerOid << ": " << e.getMessage();
		} catch (...) {
			error() << "mode selection failed for character " << playerOid << " (unknown exception)";
		}
	}, "FactionXPExchange", "slowQueue");
}

void FactionXPExchangeManager::requestAmountEntered(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType, const String& text) {
	Core::getTaskManager()->executeTask([this, playerOid, npcOid, token, view, xpType, text] () {
		try {
			handleAmountEntered(playerOid, npcOid, token, view, xpType, text);
		} catch (const Exception& e) {
			error() << "amount entry failed for character " << playerOid << ": " << e.getMessage();
		} catch (...) {
			error() << "amount entry failed for character " << playerOid << " (unknown exception)";
		}
	}, "FactionXPExchange", "slowQueue");
}

void FactionXPExchangeManager::requestConfirm(uint64 playerOid, uint64 npcOid, uint64 token, uint64 confirmId, const String& view, const std::vector<QuoteLine>& txLines) {
	Core::getTaskManager()->executeTask([this, playerOid, npcOid, token, confirmId, view, txLines] () {
		try {
			handleConfirm(playerOid, npcOid, token, confirmId, view, txLines);
		} catch (const Exception& e) {
			error() << "confirmation failed for character " << playerOid << ": " << e.getMessage();
		} catch (...) {
			error() << "confirmation failed for character " << playerOid << " (unknown exception)";
		}
	}, "FactionXPExchange", "slowQueue");
}

// ---------------------------------------------------------------------------------------------------------------
// Windows
// ---------------------------------------------------------------------------------------------------------------

void FactionXPExchangeManager::clearWindows(CreatureObject* player) {
	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr)
		return;

	// Windows are saved with the player, so a stale one can survive a restart: never stack, always replace.
	ghost->removeSuiBoxType(SuiWindowType::FXE_LIST);
	ghost->removeSuiBoxType(SuiWindowType::FXE_MODE);
	ghost->removeSuiBoxType(SuiWindowType::FXE_AMOUNT);
	ghost->removeSuiBoxType(SuiWindowType::FXE_CONFIRM);
	ghost->removeSuiBoxType(SuiWindowType::FXE_INFO);
}

String FactionXPExchangeManager::headerText(const Service& svc, const Snapshot& snap, const Allowance& al, const Config& cfg) {
	StringBuffer t;

	t << "Current " << factionDisplay(svc.faction) << " Faction Points: " << formatNumber(snap.fpCurrent) << "\n";
	t << "Maximum Faction Points: " << formatNumber(snap.fpCap) << " (room for " << formatNumber(snap.capacity) << " more)\n";

	if (cfg.dailyEnabled)
		t << "Daily Conversion Remaining: " << formatNumber(al.dailyRemaining) << " of " << formatNumber(cfg.dailyLimit) << "\n";

	if (cfg.weeklyEnabled)
		t << "Weekly Conversion Remaining: " << formatNumber(al.weeklyRemaining) << " of " << formatNumber(cfg.weeklyLimit) << "\n";

	return t.toString();
}

void FactionXPExchangeManager::showInfo(CreatureObject* player, const String& title, const String& text) {
	Locker locker(player);

	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr)
		return;

	clearWindows(player);

	ManagedReference<SuiMessageBox*> box = new SuiMessageBox(player, SuiWindowType::FXE_INFO);
	box->setCallback(new FxeInfoSuiCallback(ServerCore::getZoneServer()));
	box->setPromptTitle(title);
	box->setPromptText(text);
	box->setOkButton(true, "@ok");
	box->setCancelButton(false, "");

	ghost->addSuiBox(box);
	player->sendMessage(box->generateMessage());
}

void FactionXPExchangeManager::openMenu(uint64 playerOid, uint64 npcOid, const String& viewIn) {
	ManagedReference<CreatureObject*> player = resolvePlayer(playerOid);
	ManagedReference<SceneObject*> npc = resolveObject(npcOid);

	if (player == nullptr)
		return;

	Config cfg = getConfig();
	String view = lower(viewIn);

	if (view == "rates") {
		if (!cfg.enabled || !cfg.valid) {
			tell(player, MSG_DISABLED);
			return;
		}

		showRates(player, cfg);
		return;
	}

	Service svc = checkService(player, npc, cfg);

	if (!svc.ok) {
		tell(player, svc.failure);
		return;
	}

	if (view == "space" && !cfg.allowSpace) {
		tell(player, MSG_DISABLED);
		return;
	}

	if (view != "allowance" && view != "crafting" && view != "combat" && view != "medical" && view != "entertainment" && view != "support" && view != "space" && view != "all")
		return;

	Snapshot snap = takeSnapshot(player, svc, cfg);

	if (!snap.ok) {
		tell(player, snap.failure);
		return;
	}

	Allowance al = loadAllowance(snap.accountId, cfg);

	if (!al.ok) {
		tell(player, MSG_DISABLED);
		return;
	}

	if (view == "allowance") {
		showAllowance(player, snap, al, cfg);
		return;
	}

	uint64 token = openSession(playerOid, npcOid);
	showList(player, npcOid, token, view, svc, snap, al, cfg);
}

void FactionXPExchangeManager::showList(CreatureObject* player, uint64 npcOid, uint64 token, const String& view, const Service& svc, const Snapshot& snap, const Allowance& al, const Config& cfg) {
	std::vector<PoolRequest> pools = poolsFor(snap, cfg, view, "", 0);
	std::vector<PoolRequest> rows;

	for (const PoolRequest& p : pools) {
		if (p.available >= p.rate)
			rows.push_back(p);
	}

	// Most favorable rate first, then name: the same order "convert all" uses.
	std::sort(rows.begin(), rows.end(), [](const PoolRequest& a, const PoolRequest& b) {
		if (a.rate != b.rate)
			return a.rate < b.rate;
		return a.xpType < b.xpType;
	});

	String header = headerText(svc, snap, al, cfg);

	if (rows.empty()) {
		showInfo(player, "Faction Experience Exchange", header + "\nYou have no experience of this kind that can be exchanged for at least one faction point.");
		return;
	}

	if (snap.capacity <= 0) {
		showInfo(player, "Faction Experience Exchange", header + "\n" + MSG_CAP);
		return;
	}

	StringBuffer prompt;
	prompt << header << "\nAvailable Experience (select one, then choose how much):";

	Vector<String> ids;

	Locker locker(player);

	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr)
		return;

	clearWindows(player);

	ManagedReference<SuiListBox*> box = new SuiListBox(player, SuiWindowType::FXE_LIST, SuiListBox::HANDLETWOBUTTON);

	if (cfg.allowConvertAll && rows.size() > 1) {
		box->addMenuItem("[ Convert ALL eligible experience listed below ]", (uint64)ids.size());
		ids.add("*");
	}

	for (const PoolRequest& p : rows) {
		const XpTypeDef* def = findType(p.xpType);
		int64 fp = p.available / p.rate;

		StringBuffer row;
		row << (def != nullptr ? def->displayName : p.xpType.c_str()) << ": " << formatNumber(p.available) << " XP - " << formatNumber(fp) << " FP (" << formatNumber(p.rate) << " XP per FP)";

		box->addMenuItem(row.toString(), (uint64)ids.size());
		ids.add(toEngine(p.xpType));
	}

	box->setCallback(new FxeListSuiCallback(ServerCore::getZoneServer(), npcOid, token, view, ids));
	box->setPromptTitle("Faction Experience Exchange");
	box->setPromptText(prompt.toString());
	box->setOkButton(true, "@ok");
	box->setCancelButton(true, "@cancel");
	box->setForceCloseDistance(cfg.range + 8.f);

	ghost->addSuiBox(box);
	player->sendMessage(box->generateMessage());
}

void FactionXPExchangeManager::showMode(CreatureObject* player, uint64 npcOid, uint64 token, const String& view, const String& xpType, const Snapshot& snap, const Config& cfg) {
	const XpTypeDef* def = findType(toStd(xpType));
	auto rate = cfg.rates.find(toStd(xpType));
	auto bal = snap.balances.find(toStd(xpType));

	if (def == nullptr || rate == cfg.rates.end() || bal == snap.balances.end())
		return;

	StringBuffer prompt;
	prompt << def->displayName << "\nAvailable: " << formatNumber(bal->second) << " XP at " << formatNumber(rate->second) << " XP per faction point.\n\nHow much do you want to exchange?";

	Locker locker(player);

	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr)
		return;

	clearWindows(player);

	ManagedReference<SuiListBox*> box = new SuiListBox(player, SuiWindowType::FXE_MODE, SuiListBox::HANDLETWOBUTTON);
	box->addMenuItem("Exchange all available experience of this type", 0);

	if (cfg.allowCustom)
		box->addMenuItem("Exchange a custom amount", 1);

	box->setCallback(new FxeModeSuiCallback(ServerCore::getZoneServer(), npcOid, token, view, xpType));
	box->setPromptTitle("Faction Experience Exchange");
	box->setPromptText(prompt.toString());
	box->setOkButton(true, "@ok");
	box->setCancelButton(true, "@cancel");
	box->setForceCloseDistance(cfg.range + 8.f);

	ghost->addSuiBox(box);
	player->sendMessage(box->generateMessage());
}

void FactionXPExchangeManager::showAmount(CreatureObject* player, uint64 npcOid, uint64 token, const String& view, const String& xpType, const String& defaultText) {
	Locker locker(player);

	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr)
		return;

	clearWindows(player);

	ManagedReference<SuiInputBox*> box = new SuiInputBox(player, SuiWindowType::FXE_AMOUNT);
	box->setCallback(new FxeAmountSuiCallback(ServerCore::getZoneServer(), npcOid, token, view, xpType));
	box->setPromptTitle("Faction Experience Exchange");
	box->setPromptText("Enter the amount of experience to exchange (whole number). Only whole faction points are paid; any remainder is kept.");
	box->setDefaultInput(defaultText);
	box->setMaxInputSize(10);
	box->setForceCloseDistance(32.f);

	ghost->addSuiBox(box);
	player->sendMessage(box->generateMessage());
}

void FactionXPExchangeManager::showConfirm(CreatureObject* player, uint64 npcOid, uint64 token, const String& view, const Service& svc, const Snapshot& snap, const Allowance& al, const Config& cfg, const std::vector<QuoteLine>& txLines, bool refreshed) {
	int64 fp = totalFactionPoints(txLines);
	int64 xp = totalXp(txLines);

	StringBuffer t;

	if (refreshed)
		t << MSG_STALE << "\n\n";

	if (txLines.size() == 1) {
		const QuoteLine& l = txLines[0];
		const XpTypeDef* def = findType(l.xpType);

		t << "Experience Type: " << (def != nullptr ? def->displayName : l.xpType.c_str()) << "\n";
		t << "Available Experience: " << formatNumber(l.balanceBefore) << " XP\n";
		t << "Conversion Rate: " << formatNumber(l.rate) << " XP per faction point\n";
	} else {
		t << "Itemized exchange (most favorable rate first):\n";

		for (const QuoteLine& l : txLines) {
			const XpTypeDef* def = findType(l.xpType);
			t << "  " << (def != nullptr ? def->displayName : l.xpType.c_str()) << ": " << formatNumber(l.xpConsumed) << " of " << formatNumber(l.balanceBefore) << " XP at "
					<< formatNumber(l.rate) << ":1 = " << formatNumber(l.factionPoints) << " FP\n";
		}
	}

	t << "\nExperience to be Consumed: " << formatNumber(xp) << " XP\n";
	t << "Faction Points to be Awarded: " << formatNumber(fp) << "\n";
	t << "Current Faction Points: " << formatNumber(snap.fpCurrent) << "\n";
	t << "New Faction Point Balance: " << formatNumber(snap.fpCurrent + fp) << "\n";

	if (cfg.dailyEnabled)
		t << "Daily Conversion Remaining After Exchange: " << formatNumber(al.dailyRemaining - fp) << "\n";

	if (cfg.weeklyEnabled)
		t << "Weekly Conversion Remaining After Exchange: " << formatNumber(al.weeklyRemaining - fp) << "\n";

	t << "\nWarning: This exchange permanently consumes your experience points. This action cannot be reversed.";

	uint64 confirmId = newConfirmId(player->getObjectID());

	if (confirmId == 0)
		return;

	Locker locker(player);

	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr)
		return;

	clearWindows(player);

	ManagedReference<SuiMessageBox*> box = new SuiMessageBox(player, SuiWindowType::FXE_CONFIRM);
	box->setCallback(new FxeConfirmSuiCallback(ServerCore::getZoneServer(), npcOid, token, confirmId, view, txLines));
	box->setPromptTitle("Confirm Faction Experience Exchange");
	box->setPromptText(t.toString());
	box->setOkButton(true, "Confirm Exchange");
	box->setCancelButton(true, "Cancel");
	box->setForceCloseDistance(cfg.range + 8.f);

	ghost->addSuiBox(box);
	player->sendMessage(box->generateMessage());
}

void FactionXPExchangeManager::showRates(CreatureObject* player, const Config& cfg) {
	StringBuffer t;
	t << "XP required for ONE faction point. Rates already include the server's 10x experience multiplier.\n";

	std::vector<std::pair<int64, std::string>> order;

	for (const auto& r : cfg.rates)
		order.push_back({r.second, r.first});

	std::sort(order.begin(), order.end());

	int64 lastRate = -1;

	for (const auto& o : order) {
		if (o.first != lastRate) {
			t << "\n" << formatNumber(o.first) << " XP per faction point:\n";
			lastRate = o.first;
		}

		const XpTypeDef* def = findType(o.second);
		t << "  - " << (def != nullptr ? def->displayName : o.second.c_str()) << "\n";
	}

	t << "\nForce Sensitive experience cannot be exchanged.";

	showInfo(player, "Experience Conversion Rates", t.toString());
}

void FactionXPExchangeManager::showAllowance(CreatureObject* player, const Snapshot& snap, const Allowance& al, const Config& cfg) {
	StringBuffer t;
	t << "Limits are shared by every character on your account, both factions and every Requisitions Officer.\n\n";

	if (cfg.dailyEnabled) {
		t << "Daily faction points converted: " << formatNumber(al.dailyUsed) << " of " << formatNumber(cfg.dailyLimit) << "\n";
		t << "Daily allowance remaining: " << formatNumber(al.dailyRemaining) << "\n";
		t << "Next daily reset: " << formatNumber((al.nextDailyReset - nowEpoch()) / 3600) << " hour(s) from now\n\n";
	} else {
		t << "There is no daily limit.\n\n";
	}

	if (cfg.weeklyEnabled) {
		t << "Weekly faction points converted: " << formatNumber(al.weeklyUsed) << " of " << formatNumber(cfg.weeklyLimit) << "\n";
		t << "Weekly allowance remaining: " << formatNumber(al.weeklyRemaining) << "\n";
		t << "Next weekly reset: " << formatNumber((al.nextWeeklyReset - nowEpoch()) / 3600) << " hour(s) from now\n\n";
	} else {
		t << "There is no weekly limit.\n\n";
	}

	t << "Faction point capacity remaining: " << formatNumber(snap.capacity);

	showInfo(player, "Conversion Allowance", t.toString());
}

// ---------------------------------------------------------------------------------------------------------------
// Window answers
// ---------------------------------------------------------------------------------------------------------------

void FactionXPExchangeManager::presentQuote(CreatureObject* player, uint64 npcOid, uint64 token, const String& view, const String& xpType, int64 requestedXp) {
	ManagedReference<SceneObject*> npc = resolveObject(npcOid);
	Config cfg = getConfig();

	Service svc = checkService(player, npc, cfg);

	if (!svc.ok) {
		tell(player, svc.failure);
		return;
	}

	Snapshot snap = takeSnapshot(player, svc, cfg);

	if (!snap.ok) {
		tell(player, snap.failure);
		return;
	}

	Allowance al = loadAllowance(snap.accountId, cfg);

	if (!al.ok) {
		tell(player, MSG_DISABLED);
		return;
	}

	if (snap.capacity <= 0) {
		tell(player, MSG_CAP);
		return;
	}

	if (al.dailyRemaining <= 0) {
		tell(player, String("You have reached your daily experience conversion limit of ") + formatNumber(cfg.dailyLimit) + " faction points.");
		return;
	}

	if (al.weeklyRemaining <= 0) {
		tell(player, String("You have reached your weekly experience conversion limit of ") + formatNumber(cfg.weeklyLimit) + " faction points.");
		return;
	}

	std::vector<QuoteLine> txLines = allocate(poolsFor(snap, cfg, view, xpType, requestedXp), toLogicAllowance(al, snap));

	if (txLines.empty()) {
		tell(player, MSG_NO_XP);
		return;
	}

	showConfirm(player, npcOid, token, view, svc, snap, al, cfg, txLines, false);
}

void FactionXPExchangeManager::handleTypeChosen(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType) {
	if (!sessionValid(playerOid, npcOid, token))
		return;

	ManagedReference<CreatureObject*> player = resolvePlayer(playerOid);

	if (player == nullptr)
		return;

	Config cfg = getConfig();

	// "*" = convert every eligible type in the view: straight to the itemized confirmation.
	if (xpType == "*") {
		if (!cfg.allowConvertAll) {
			tell(player, MSG_DISABLED);
			return;
		}

		presentQuote(player, npcOid, token, view, "*", 0);
		return;
	}

	ManagedReference<SceneObject*> npc = resolveObject(npcOid);
	Service svc = checkService(player, npc, cfg);

	if (!svc.ok) {
		tell(player, svc.failure);
		return;
	}

	Snapshot snap = takeSnapshot(player, svc, cfg);

	if (!snap.ok) {
		tell(player, snap.failure);
		return;
	}

	// The chosen type must still be an enabled, eligible pool with a balance.
	if (cfg.rates.find(toStd(xpType)) == cfg.rates.end() || snap.balances.find(toStd(xpType)) == snap.balances.end()) {
		tell(player, MSG_NO_XP);
		return;
	}

	if (!cfg.allowCustom) {
		presentQuote(player, npcOid, token, view, xpType, 0);
		return;
	}

	showMode(player, npcOid, token, view, xpType, snap, cfg);
}

void FactionXPExchangeManager::handleModeChosen(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType, bool custom) {
	if (!sessionValid(playerOid, npcOid, token))
		return;

	ManagedReference<CreatureObject*> player = resolvePlayer(playerOid);

	if (player == nullptr)
		return;

	Config cfg = getConfig();

	if (!custom) {
		presentQuote(player, npcOid, token, view, xpType, 0);
		return;
	}

	if (!cfg.allowCustom) {
		tell(player, MSG_DISABLED);
		return;
	}

	showAmount(player, npcOid, token, view, xpType, "");
}

void FactionXPExchangeManager::handleAmountEntered(uint64 playerOid, uint64 npcOid, uint64 token, const String& view, const String& xpType, const String& text) {
	if (!sessionValid(playerOid, npcOid, token))
		return;

	ManagedReference<CreatureObject*> player = resolvePlayer(playerOid);

	if (player == nullptr)
		return;

	int64_t parsed = 0; // std type on purpose: parseAmount takes int64_t&, engine int64 is long long

	if (!parseAmount(toStd(text), parsed)) {
		tell(player, "Invalid amount. Enter a whole number greater than zero, with no signs, decimals or separators.");
		showAmount(player, npcOid, token, view, xpType, "");
		return;
	}

	int64 amount = parsed;

	Config cfg = getConfig();
	auto rate = cfg.rates.find(toStd(xpType));

	if (rate == cfg.rates.end()) {
		tell(player, MSG_NO_XP);
		return;
	}

	if (amount < rate->second) {
		tell(player, String("That amount is not enough for even one faction point (") + formatNumber(rate->second) + " XP needed).");
		showAmount(player, npcOid, token, view, xpType, "");
		return;
	}

	presentQuote(player, npcOid, token, view, xpType, amount);
}

void FactionXPExchangeManager::handleConfirm(uint64 playerOid, uint64 npcOid, uint64 token, uint64 confirmId, const String& view, const std::vector<QuoteLine>& txLines) {
	if (txLines.empty() || !consumeConfirm(playerOid, token, confirmId))
		return; // stale, replayed or expired window: it does nothing

	ManagedReference<CreatureObject*> player = resolvePlayer(playerOid);
	ManagedReference<SceneObject*> npc = resolveObject(npcOid);

	if (player == nullptr)
		return;

	Config cfg = getConfig();
	PlayerObject* ghost = player->getPlayerObject();

	if (ghost == nullptr)
		return;

	uint32 accountId = ghost->getAccountID();

	// Account level serialisation: two characters of one account can never run a conversion at the same time in this process.
	std::lock_guard<std::mutex> accountGuard(accountStripes[accountId % STRIPES]);

	recoverAccount(accountId);

	Service svc = checkService(player, npc, cfg);

	if (!svc.ok) {
		tell(player, svc.failure);
		return;
	}

	Snapshot snap = takeSnapshot(player, svc, cfg);

	if (!snap.ok) {
		tell(player, snap.failure);
		return;
	}

	Allowance al = loadAllowance(snap.accountId, cfg);

	if (!al.ok) {
		tell(player, MSG_DISABLED);
		return;
	}

	// Re-txLines with the SAME requested amounts against the live state. Any difference is shown again, never applied silently.
	std::vector<PoolRequest> pools;

	for (const QuoteLine& l : txLines) {
		auto bal = snap.balances.find(l.xpType);
		auto rate = cfg.rates.find(l.xpType);

		if (bal == snap.balances.end() || rate == cfg.rates.end())
			continue;

		PoolRequest p;
		p.xpType = l.xpType;
		p.rate = rate->second;
		p.available = bal->second;
		p.requestedXp = l.xpConsumed;
		pools.push_back(p);
	}

	std::vector<QuoteLine> requote = allocate(pools, toLogicAllowance(al, snap));

	if (!sameQuote(txLines, requote)) {
		tell(player, MSG_STALE);

		if (requote.empty()) {
			openMenu(playerOid, npcOid, view);
			return;
		}

		showConfirm(player, npcOid, token, view, svc, snap, al, cfg, requote, true);
		return;
	}

	String txId;
	int64 fpAfter = 0;
	ApplyResult result = executeExchange(player, npc, svc, cfg, requote, txId, fpAfter, al);

	switch (result) {
	case APPLY_OK:
		return;

	case APPLY_STALE:
		tell(player, MSG_STALE);
		openMenu(playerOid, npcOid, view);
		return;

	case APPLY_LIMIT: {
		Allowance now = loadAllowance(snap.accountId, cfg);

		if (now.ok && now.weeklyRemaining <= 0)
			tell(player, String("You have reached your weekly experience conversion limit of ") + formatNumber(cfg.weeklyLimit) + " faction points.");
		else if (now.ok && now.dailyRemaining <= 0)
			tell(player, String("You have reached your daily experience conversion limit of ") + formatNumber(cfg.dailyLimit) + " faction points.");
		else
			tell(player, MSG_STALE);

		logFailure(snap, "allowance exhausted by a concurrent conversion");
		return;
	}

	default:
		tell(player, MSG_DISABLED);
		return;
	}
}

// ---------------------------------------------------------------------------------------------------------------
// The transaction
// ---------------------------------------------------------------------------------------------------------------

FactionXPExchangeManager::ApplyResult FactionXPExchangeManager::executeExchange(CreatureObject* player, SceneObject* npc, const Service& svc, const Config& cfg, const std::vector<QuoteLine>& txLines, String& txIdOut, int64& fpAfter, const Allowance& before) {
	int64 totalFp = totalFactionPoints(txLines);
	int64 totalXpConsumed = totalXp(txLines);

	if (totalFp < 1 || totalXpConsumed < 1)
		return APPLY_STALE;

	Snapshot snap = takeSnapshot(player, svc, cfg);

	if (!snap.ok)
		return APPLY_STALE;

	String txId = newTxId();
	txIdOut = txId;

	// (4) durable reservation first: transaction row, then the atomic allowance take.
	if (!insertReservation(txId, snap, player->getObjectID(), npc != nullptr ? npc->getObjectID() : 0, svc, before.dailyPeriod, before.weeklyPeriod, txLines))
		return APPLY_ERROR;

	bool taken = false;

	if (!takeAllowance(txId, snap.accountId, before.dailyPeriod, before.weeklyPeriod, totalFp, cfg, taken)) {
		// Unknown outcome of the take: the recovery path settles it from the row's allowance_held flag.
		rollbackTx(txId, "allowance take failed");
		return APPLY_ERROR;
	}

	if (!taken) {
		rollbackTx(txId, "daily/weekly limit reached");
		return APPLY_LIMIT;
	}

	// (5) apply under ONE player lock. No database or other slow work in here.
	bool applied = false;
	String failure;
	int64 fpNow = 0;
	String summary;

	{
		Locker locker(player);

		Snapshot live = takeSnapshot(player, svc, cfg); // recursive lock, re-reads everything
		Service svcLive = checkService(player, npc, cfg);

		bool valid = live.ok && svcLive.ok && live.accountId == snap.accountId && live.capacity >= totalFp;

		if (valid) {
			for (const QuoteLine& l : txLines) {
				auto bal = live.balances.find(l.xpType);

				if (bal == live.balances.end() || bal->second < l.xpConsumed || bal->second != l.balanceBefore) {
					valid = false;
					break;
				}
			}
		}

		if (!valid) {
			failure = "state changed before apply";
		} else {
			PlayerObject* ghost = player->getPlayerObject();

			for (const QuoteLine& l : txLines) {
				TransactionLog trx(TrxCode::EXPERIENCE, player);
				ghost->addExperience(trx, toEngine(l.xpType), -static_cast<int>(l.xpConsumed), true);
			}

			float standing = ghost->getFactionStanding(svc.faction);
			ghost->setFactionStanding(svc.faction, standing + static_cast<float>(totalFp));

			// The marker is written into the SAME persistent object as the XP and faction change, so it is saved atomically with them.
			// Recovery uses it to tell "applied" from "never applied" after a crash.
			std::string markers = toStd(player->getLuaStringData("fxe_tx"));
			player->setLuaStringData("fxe_tx", toEngine(addMarker(markers, toStd(txId))));

			fpNow = static_cast<int64>(std::floor(ghost->getFactionStanding(svc.faction)));

			StringBuffer sb;

			for (const QuoteLine& l : txLines) {
				const XpTypeDef* def = findType(l.xpType);
				sb << "You have exchanged " << formatNumber(l.xpConsumed) << " " << (def != nullptr ? def->displayName : l.xpType.c_str()) << " experience for "
						<< formatNumber(l.factionPoints) << " " << factionDisplay(svc.faction) << " faction points.\n";
			}

			summary = sb.toString();
			applied = true;
		}
	}

	if (!applied) {
		rollbackTx(txId, failure);
		logFailure(snap, failure);
		return APPLY_STALE;
	}

	fpAfter = fpNow;

	// (6) finish the record. If this fails the row stays RESERVED and the marker lets recovery complete it later; the player is NOT told it failed.
	if (!markCompleted(txId, fpNow)) {
		if (!markCompleted(txId, fpNow))
			error() << "transaction " << txId << " was applied but could not be marked COMPLETED; recovery will finish it";
	}

	// One message per line; the client shows each as a system message.
	StringTokenizer lines(summary);
	lines.setDelimeter("\n");

	while (lines.hasMoreTokens()) {
		String line;
		lines.getStringToken(line);

		if (!line.isEmpty())
			tell(player, line);
	}

	if (cfg.logOk) {
		StringBuffer log;
		log << "[FACTION-XP-EXCHANGE]\nTransaction: " << txId << "\nAccount: " << snap.accountId << "\nCharacter: " << snap.name << "\nFaction: " << factionDisplay(svc.faction) << "\n";

		for (const QuoteLine& l : txLines)
			log << "XPType: " << l.xpType.c_str() << " XPConsumed: " << l.xpConsumed << " FactionPointsAwarded: " << l.factionPoints << "\n";

		log << "DailyUsed: " << (before.dailyUsed + totalFp) << "/" << (cfg.dailyEnabled ? cfg.dailyLimit : 0) << "\nWeeklyUsed: " << (before.weeklyUsed + totalFp) << "/"
				<< (cfg.weeklyEnabled ? cfg.weeklyLimit : 0) << "\nResult: SUCCESS";

		info(true) << log.toString();
	}

	return APPLY_OK;
}

// ---------------------------------------------------------------------------------------------------------------
// Database
// ---------------------------------------------------------------------------------------------------------------

bool FactionXPExchangeManager::insertReservation(const String& txId, const Snapshot& snap, uint64 playerOid, uint64 npcOid, const Service& svc, int64 dp, int64 wp, const std::vector<QuoteLine>& txLines) {
	try {
		StringBuffer sql;
		sql << "INSERT INTO `faction_xp_exchange_transactions` (`tx_id`, `account_id`, `character_oid`, `character_name`, `faction`, `npc_oid`, `npc_type`, `planet`, `city_oid`, "
				"`total_xp`, `total_fp`, `fp_before`, `fp_after`, `daily_period`, `weekly_period`, `allowance_held`, `state`) VALUES ('"
				<< txId << "', " << snap.accountId << ", " << playerOid << ", '" << sqlEscape(snap.name) << "', '" << snap.faction << "', " << npcOid << ", '"
				<< (svc.kind == NPC_CITY ? "CITY" : "PUBLIC") << "', '" << sqlEscape(snap.planet) << "', "
				<< (svc.kind == NPC_CITY ? String::valueOf(svc.cityOid) : String("NULL")) << ", " << totalXp(txLines) << ", " << totalFactionPoints(txLines) << ", " << snap.fpCurrent
				<< ", " << (snap.fpCurrent + totalFactionPoints(txLines)) << ", " << dp << ", " << wp << ", 0, 'RESERVED')";

		execSync(sql.toString());

		for (const QuoteLine& l : txLines) {
			StringBuffer item;
			item << "INSERT INTO `faction_xp_exchange_transaction_items` (`tx_id`, `xp_type`, `rate`, `balance_before`, `xp_consumed`, `balance_after`, `faction_points`) VALUES ('"
					<< txId << "', '" << sqlEscape(toEngine(l.xpType)) << "', " << l.rate << ", " << l.balanceBefore << ", " << l.xpConsumed << ", " << (l.balanceBefore - l.xpConsumed)
					<< ", " << l.factionPoints << ")";

			execSync(item.toString());
		}

		bool dbError = false;
		return txState(txId, dbError) == "RESERVED";
	} catch (const Exception& e) {
		error() << "could not record transaction " << txId << ": " << e.getMessage();
		return false;
	}
}

// Atomic: ONE statement checks both limits and the transaction state, increments both counters and sets allowance_held.
bool FactionXPExchangeManager::takeAllowance(const String& txId, uint32 accountId, int64 dp, int64 wp, int64 fp, const Config& cfg, bool& taken) {
	taken = false;

	try {
		uint64 token = newToken();
		int64 dailyCeiling = cfg.dailyEnabled ? cfg.dailyLimit : 2000000000LL;
		int64 weeklyCeiling = cfg.weeklyEnabled ? cfg.weeklyLimit : 2000000000LL;

		StringBuffer ensure;
		ensure << "INSERT IGNORE INTO `faction_xp_exchange_usage` (`account_id`, `daily_period`, `weekly_period`) VALUES (" << accountId << ", " << dp << ", " << wp << ")";
		execSync(ensure.toString());

		// Lazy period roll-forward: a counter belongs to the period stored beside it; moving to a newer period starts it at zero.
		StringBuffer rollDaily;
		rollDaily << "UPDATE `faction_xp_exchange_usage` SET `daily_used` = 0, `daily_period` = " << dp << " WHERE `account_id` = " << accountId << " AND `daily_period` < " << dp;
		execSync(rollDaily.toString());

		StringBuffer rollWeekly;
		rollWeekly << "UPDATE `faction_xp_exchange_usage` SET `weekly_used` = 0, `weekly_period` = " << wp << " WHERE `account_id` = " << accountId << " AND `weekly_period` < " << wp;
		execSync(rollWeekly.toString());

		StringBuffer take;
		take << "UPDATE `faction_xp_exchange_usage` u JOIN `faction_xp_exchange_transactions` t ON t.`tx_id` = '" << txId << "' AND t.`account_id` = u.`account_id` "
				"SET u.`daily_used` = u.`daily_used` + " << fp << ", u.`weekly_used` = u.`weekly_used` + " << fp << ", u.`write_token` = " << token << ", t.`allowance_held` = 1 "
				"WHERE u.`account_id` = " << accountId << " AND u.`daily_period` = " << dp << " AND u.`weekly_period` = " << wp
				<< " AND u.`daily_used` + " << fp << " <= " << dailyCeiling << " AND u.`weekly_used` + " << fp << " <= " << weeklyCeiling
				<< " AND t.`state` = 'RESERVED' AND t.`allowance_held` = 0";
		execSync(take.toString());

		// Read the outcome back instead of trusting affected-row counts (another thread may share the connection).
		StringBuffer check;
		check << "SELECT `allowance_held` FROM `faction_xp_exchange_transactions` WHERE `tx_id` = '" << txId << "'";
		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(check.toString()));

		taken = res != nullptr && res->next() && res->getInt(0) == 1;
		return true;
	} catch (const Exception& e) {
		error() << "allowance take failed for transaction " << txId << ": " << e.getMessage();
		return false;
	}
}

bool FactionXPExchangeManager::markCompleted(const String& txId, int64 fpAfter) {
	StringBuffer sql;
	sql << "UPDATE `faction_xp_exchange_transactions` SET `state` = 'COMPLETED', `fp_after` = " << fpAfter << ", `completed_at` = NOW() WHERE `tx_id` = '" << txId << "' AND `state` = 'RESERVED'";

	if (!runUpdate(sql.toString()))
		return false;

	bool dbError = false;
	return txState(txId, dbError) == "COMPLETED";
}

// Returns the allowance (if held) and ends the transaction, atomically. Idempotent: it only matches a RESERVED row.
bool FactionXPExchangeManager::rollbackTx(const String& txId, const String& note) {
	StringBuffer held;
	held << "UPDATE `faction_xp_exchange_usage` u JOIN `faction_xp_exchange_transactions` t ON t.`tx_id` = '" << txId << "' AND t.`account_id` = u.`account_id` "
			"SET u.`daily_used` = IF(u.`daily_period` = t.`daily_period`, IF(u.`daily_used` >= t.`total_fp`, u.`daily_used` - t.`total_fp`, 0), u.`daily_used`), "
			"u.`weekly_used` = IF(u.`weekly_period` = t.`weekly_period`, IF(u.`weekly_used` >= t.`total_fp`, u.`weekly_used` - t.`total_fp`, 0), u.`weekly_used`), "
			"t.`allowance_held` = 0, t.`state` = 'ROLLED_BACK', t.`note` = '" << sqlEscape(note.length() > 250 ? note.subString(0, 250) : note) << "' "
			"WHERE t.`state` = 'RESERVED' AND t.`allowance_held` = 1";

	StringBuffer none;
	none << "UPDATE `faction_xp_exchange_transactions` SET `state` = 'ROLLED_BACK', `note` = '" << sqlEscape(note.length() > 250 ? note.subString(0, 250) : note)
			<< "' WHERE `tx_id` = '" << txId << "' AND `state` = 'RESERVED' AND `allowance_held` = 0";

	bool a = runUpdate(held.toString());
	bool b = runUpdate(none.toString());

	bool dbError = false;
	String state = txState(txId, dbError);

	if (!a || !b || dbError || state != "ROLLED_BACK") {
		error() << "transaction " << txId << " could not be rolled back (state " << state << "); it stays for reconciliation";
		return false;
	}

	return true;
}

bool FactionXPExchangeManager::setManualReview(const String& txId, const String& note) {
	StringBuffer sql;
	sql << "UPDATE `faction_xp_exchange_transactions` SET `state` = 'MANUAL_REVIEW', `note` = '" << sqlEscape(note.length() > 250 ? note.subString(0, 250) : note)
			<< "' WHERE `tx_id` = '" << txId << "' AND `state` = 'RESERVED'";

	return runUpdate(sql.toString());
}

String FactionXPExchangeManager::txState(const String& txId, bool& dbError) {
	dbError = false;

	try {
		StringBuffer sql;
		sql << "SELECT `state` FROM `faction_xp_exchange_transactions` WHERE `tx_id` = '" << txId << "'";

		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql.toString()));

		if (res != nullptr && res->next())
			return String(res->getString(0));
	} catch (const Exception& e) {
		error() << "database error reading transaction " << txId << ": " << e.getMessage();
		dbError = true;
	}

	return "";
}

// ---------------------------------------------------------------------------------------------------------------
// Recovery
// ---------------------------------------------------------------------------------------------------------------

// Caller holds the account stripe (or runs at startup before any conversion can happen for the account).
void FactionXPExchangeManager::recoverAccount(uint32 accountId) {
	struct Pending { String txId; uint64 characterOid; };
	std::vector<Pending> pending;

	try {
		StringBuffer sql;
		sql << "SELECT `tx_id`, `character_oid` FROM `faction_xp_exchange_transactions` WHERE `account_id` = " << accountId << " AND `state` = 'RESERVED'";

		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(sql.toString()));

		while (res != nullptr && res->next())
			pending.push_back({String(res->getString(0)), res->getUnsignedLong(1)});
	} catch (const Exception& e) {
		error() << "could not look for interrupted transactions of account " << accountId << ": " << e.getMessage();
		return;
	}

	for (const Pending& p : pending)
		recoverTx(p.txId, p.characterOid, accountId);
}

void FactionXPExchangeManager::recoverTx(const String& txId, uint64 characterOid, uint32 accountId) {
	ManagedReference<CreatureObject*> character = resolvePlayer(characterOid);

	RecoveryAction action = decideRecovery(character != nullptr, false);
	std::string markers;

	if (character != nullptr) {
		Locker locker(character);
		markers = toStd(character->getLuaStringData("fxe_tx"));
		action = decideRecovery(true, hasMarker(markers, toStd(txId)));
	}

	switch (action) {
	case RecoveryAction::COMPLETE: {
		StringBuffer sql;
		sql << "UPDATE `faction_xp_exchange_transactions` SET `state` = 'COMPLETED', `completed_at` = NOW(), `note` = 'recovered: change was persisted' WHERE `tx_id` = '" << txId << "' AND `state` = 'RESERVED'";
		runUpdate(sql.toString());
		info(true) << "[FACTION-XP-EXCHANGE] recovery: transaction " << txId << " (account " << accountId << ") was applied; marked COMPLETED";
		break;
	}

	case RecoveryAction::ROLL_BACK:
		if (rollbackTx(txId, "recovered: change was never persisted"))
			info(true) << "[FACTION-XP-EXCHANGE] recovery: transaction " << txId << " (account " << accountId << ") was never applied; allowance returned, ROLLED_BACK";
		break;

	case RecoveryAction::MANUAL_REVIEW:
		setManualReview(txId, "recovery could not load the character; allowance stays held");
		error() << "[FACTION-XP-EXCHANGE] recovery: transaction " << txId << " (account " << accountId << ") needs MANUAL REVIEW";
		break;
	}
}

void FactionXPExchangeManager::sweepPending() {
	std::vector<uint32> accounts;

	try {
		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery("SELECT DISTINCT `account_id` FROM `faction_xp_exchange_transactions` WHERE `state` = 'RESERVED'"));

		while (res != nullptr && res->next())
			accounts.push_back(res->getUnsignedInt(0));
	} catch (const Exception& e) {
		error() << "reconciliation query failed: " << e.getMessage();
		return;
	}

	if (accounts.empty())
		return;

	info(true) << "[FACTION-XP-EXCHANGE] reconciling interrupted transactions for " << (int)accounts.size() << " account(s)";

	for (uint32 accountId : accounts) {
		std::lock_guard<std::mutex> guard(accountStripes[accountId % STRIPES]);
		recoverAccount(accountId);
	}
}

// ---------------------------------------------------------------------------------------------------------------
// Diagnostics (read only)
// ---------------------------------------------------------------------------------------------------------------

String FactionXPExchangeManager::describeStatus() {
	Config cfg = getConfig();
	StringBuffer out;

	out << "Faction XP exchange: config " << (cfg.enabled ? "ENABLED" : "disabled") << ", configuration " << (cfg.valid ? "valid" : "INVALID (see log)") << ", tables "
			<< (tablesOk.load() ? "ok" : "MISSING/unchecked") << "\n";
	out << "Public officers " << (cfg.publicOfficers ? "on" : "off") << ", city officers " << (cfg.cityOfficers ? "on" : "off") << " (min rank " << cfg.minCityRank << "), space XP "
			<< (cfg.allowSpace ? "ON" : "off") << ", " << (int)cfg.rates.size() << " convertible types\n";

	try {
		UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery("SELECT `state`, COUNT(*), COALESCE(SUM(`total_fp`), 0) FROM `faction_xp_exchange_transactions` GROUP BY `state`"));

		while (res != nullptr && res->next())
			out << "  " << res->getString(0) << ": " << res->getLong(1) << " transaction(s), " << res->getLong(2) << " FP\n";
	} catch (const Exception& e) {
		out << "  (database unavailable: " << e.getMessage() << ")\n";
	}

	return out.toString();
}

String FactionXPExchangeManager::describeAccount(uint32 accountId) {
	Config cfg = getConfig();
	Allowance al = loadAllowance(accountId, cfg);
	StringBuffer out;

	if (!al.ok)
		return "database unavailable";

	out << "Account " << accountId << ": daily " << al.dailyUsed << "/" << (cfg.dailyEnabled ? cfg.dailyLimit : 0) << " (remaining " << al.dailyRemaining << "), weekly " << al.weeklyUsed << "/"
			<< (cfg.weeklyEnabled ? cfg.weeklyLimit : 0) << " (remaining " << al.weeklyRemaining << ")\n";
	out << "Next daily reset in " << ((al.nextDailyReset - nowEpoch()) / 60) << " min, weekly in " << ((al.nextWeeklyReset - nowEpoch()) / 60) << " min\n";

	return out.toString();
}
