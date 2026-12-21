/*
 * FactionXPExchangeLogic.h
 *
 * Bellum Gero Faction Experience Exchange - pure (engine-free) logic.
 *
 * Deterministic and free of engine, Lua and database dependencies so it can be unit tested
 * (src/tests/FactionXPExchangeLogicTest.cpp). FactionXPExchangeManager layers config loading, MariaDB access, player
 * locking and the SUI flow on top of it.
 *
 * All timestamps are UTC epoch seconds. Reset periods are calendar based in a configured time zone. Only
 * "America/New_York" (US DST rules in force since 2007) and "UTC" are supported on purpose: it keeps the result
 * independent of the host's tzdata and of the non thread safe libc time zone functions.
 */

#ifndef FACTIONXPEXCHANGELOGIC_H_
#define FACTIONXPEXCHANGELOGIC_H_

#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace FactionXPExchangeLogic {

// ---------------------------------------------------------------------------------------------------------
// XP registry (identifiers verified against datatables/skill/xp_limits.iff and the awardExperience() call sites)
// ---------------------------------------------------------------------------------------------------------

enum class Category { CRAFTING, COMBAT, MEDICAL, ENTERTAINMENT, SUPPORT, SPACE };

struct XpTypeDef {
	const char* id;          // Core3 experience type identifier (key in PlayerObject::experienceList)
	const char* displayName; // player facing, shared pools list every profession that feeds them
	Category category;
	int64_t approvedRate;    // XP per faction point, approved design value (already includes the 10x server multiplier)
	bool space;              // gated by AllowSpaceXP
};

// One entry per UNDERLYING pool: a pool shared by several professions is registered exactly once.
inline const std::vector<XpTypeDef>& registry() {
	static const std::vector<XpTypeDef> r = {
		// Tier 1 / 2: crafting (Artisan Engineering has no pool of its own: Artisan feeds crafting_general)
		{"crafting_general",                 "General Crafting (incl. Artisan)", Category::CRAFTING, 500, false},
		{"crafting_weapons_general",         "Weaponsmith",                      Category::CRAFTING, 1000, false},
		{"crafting_clothing_armor",          "Armorsmith",                       Category::CRAFTING, 1000, false},
		{"crafting_structure_general",       "Architect",                        Category::CRAFTING, 1000, false},
		{"crafting_droid_general",           "Droid Engineer",                   Category::CRAFTING, 1000, false},
		{"crafting_clothing_general",        "Tailor",                           Category::CRAFTING, 1000, false},
		{"crafting_food_general",            "Chef",                             Category::CRAFTING, 1000, false},
		{"crafting_bio_engineer_creature",   "Bio-Engineer (Crafting)",          Category::CRAFTING, 1000, false},
		{"crafting_medicine_general",        "Medicine Crafting",                Category::CRAFTING, 1000, false},
		{"shipwright",                       "Shipwright",                       Category::CRAFTING, 1000, false},
		// Tier 2: medical (Combat Medic feeds "medical" too: one pool, one entry)
		{"medical",                          "Medical / Combat Medic",           Category::MEDICAL, 1000, false},
		// Tier 3: specialized support
		{"squadleader",                      "Squad Leader",                     Category::SUPPORT, 2500, false},
		{"bountyhunter",                     "Bounty Hunter",                    Category::SUPPORT, 2500, false},
		{"entertainer_healing",              "Entertainer Healing",              Category::ENTERTAINMENT, 2500, false},
		{"imagedesigner",                    "Image Designer",                   Category::SUPPORT, 2500, false},
		{"creaturehandler",                  "Creature Handler",                 Category::SUPPORT, 2500, false},
		{"camp",                             "Wilderness Survival",              Category::SUPPORT, 2500, false},
		{"bio_engineer_dna_harvesting",      "Bio-Engineer DNA Sampling",        Category::SUPPORT, 2500, false},
		// Tier 4: general combat and other support
		{"combat_general",                   "Combat General",                   Category::COMBAT, 5000, false},
		{"trapping",                         "Trapping",                         Category::SUPPORT, 5000, false},
		{"dance",                            "Dancing",                          Category::ENTERTAINMENT, 5000, false},
		{"music",                            "Music",                            Category::ENTERTAINMENT, 5000, false},
		{"scout",                            "Scouting",                         Category::SUPPORT, 5000, false},
		{"resource_harvesting_inorganic",    "Surveying",                        Category::SUPPORT, 5000, false},
		{"jedi_general",                     "Jedi General",                     Category::COMBAT, 5000, false},
		// Tier 5: weapon combat
		{"combat_rangedspecialize_rifle",    "Rifle",                            Category::COMBAT, 10000, false},
		{"combat_rangedspecialize_carbine",  "Carbine",                          Category::COMBAT, 10000, false},
		{"combat_rangedspecialize_pistol",   "Pistol",                           Category::COMBAT, 10000, false},
		{"combat_meleespecialize_onehand",   "One-Handed Melee",                 Category::COMBAT, 10000, false},
		{"combat_meleespecialize_twohand",   "Two-Handed Melee",                 Category::COMBAT, 10000, false},
		{"combat_meleespecialize_polearm",   "Polearm",                          Category::COMBAT, 10000, false},
		{"combat_meleespecialize_unarmed",   "Unarmed",                          Category::COMBAT, 10000, false},
		{"combat_rangedspecialize_heavy",    "Heavy Weapons",                    Category::COMBAT, 10000, false},
		{"combat_meleespecialize_onehandlightsaber",  "Lightsaber (One-Handed)", Category::COMBAT, 10000, false},
		{"combat_meleespecialize_twohandlightsaber",  "Lightsaber (Two-Handed)", Category::COMBAT, 10000, false},
		{"combat_meleespecialize_polearmlightsaber",  "Lightsaber (Polearm)",    Category::COMBAT, 10000, false},
		// JTL (disabled by default). Only space_combat_general is registered; the design lists it twice (10,000 / 2,500).
		// The more conservative 10,000 is used until an administrator decides.
		{"space_combat_general",             "Space Combat",                     Category::SPACE, 10000, true},
	};

	return r;
}

inline const XpTypeDef* findType(const std::string& id) {
	for (const XpTypeDef& d : registry())
		if (id == d.id)
			return &d;

	return nullptr;
}

// Never convertible, whatever the configuration says.
inline bool isForbidden(const std::string& id) {
	if (id.compare(0, 3, "fs_") == 0 || id.compare(0, 6, "force_") == 0 || id.compare(0, 9, "prestige_") == 0)
		return true;

	return id == "jedi" || id == "force_rank_xp" || id == "merchant" || id == "political" || id == "slicing" || id == "apprenticeship" || id == "crafting_spice";
}

inline const char* categoryName(Category c) {
	switch (c) {
	case Category::CRAFTING: return "Crafting";
	case Category::COMBAT: return "Combat";
	case Category::MEDICAL: return "Medical";
	case Category::ENTERTAINMENT: return "Entertainment";
	case Category::SUPPORT: return "Support";
	case Category::SPACE: return "Space";
	}
	return "";
}

// ---------------------------------------------------------------------------------------------------------
// Conversion math (integer only)
// ---------------------------------------------------------------------------------------------------------

constexpr int64_t kMaxRate = 1000000000LL; // sanity ceiling for a configured rate

inline bool isValidRate(int64_t rate) {
	return rate >= 1 && rate <= kMaxRate;
}

// FinalFP = min(floor(min(requested, available) / rate), dailyRemaining, weeklyRemaining, capacity). Any negative input
// is treated as zero so the result can never be negative.
inline int64_t computeFactionPoints(int64_t requestedXp, int64_t availableXp, int64_t rate, int64_t dailyRemaining, int64_t weeklyRemaining, int64_t capacity) {
	if (rate < 1 || requestedXp < 1 || availableXp < 1)
		return 0;

	int64_t xp = std::min(requestedXp, availableXp);
	int64_t fp = xp / rate;

	fp = std::min(fp, std::max<int64_t>(0, dailyRemaining));
	fp = std::min(fp, std::max<int64_t>(0, weeklyRemaining));
	fp = std::min(fp, std::max<int64_t>(0, capacity));

	return fp < 0 ? 0 : fp;
}

struct QuoteLine {
	std::string xpType;
	int64_t rate = 0;
	int64_t balanceBefore = 0;
	int64_t xpConsumed = 0;
	int64_t factionPoints = 0;
};

struct Allowance {
	int64_t dailyRemaining = 0;
	int64_t weeklyRemaining = 0;
	int64_t capacity = 0; // remaining faction point capacity
};

// Request for one XP pool. requestedXp = INT64_MAX means "everything available".
struct PoolRequest {
	std::string xpType;
	int64_t rate = 0;
	int64_t available = 0;
	int64_t requestedXp = 0;
};

// Deterministic allocation: most favorable rate first (lowest XP per FP), ties by identifier. The shared allowance is
// consumed in that order, so a capped "convert all" always spends the cheapest XP first. Lines that yield 0 FP are dropped.
inline std::vector<QuoteLine> allocate(std::vector<PoolRequest> pools, Allowance allowance) {
	std::sort(pools.begin(), pools.end(), [](const PoolRequest& a, const PoolRequest& b) {
		if (a.rate != b.rate)
			return a.rate < b.rate;
		return a.xpType < b.xpType;
	});

	std::vector<QuoteLine> out;

	for (const PoolRequest& p : pools) {
		int64_t fp = computeFactionPoints(p.requestedXp, p.available, p.rate, allowance.dailyRemaining, allowance.weeklyRemaining, allowance.capacity);

		if (fp < 1)
			continue;

		QuoteLine l;
		l.xpType = p.xpType;
		l.rate = p.rate;
		l.balanceBefore = p.available;
		l.factionPoints = fp;
		l.xpConsumed = fp * p.rate; // fp <= available / rate, so this cannot exceed available or overflow

		allowance.dailyRemaining -= fp;
		allowance.weeklyRemaining -= fp;
		allowance.capacity -= fp;

		out.push_back(l);
	}

	return out;
}

inline int64_t totalFactionPoints(const std::vector<QuoteLine>& lines) {
	int64_t t = 0;
	for (const QuoteLine& l : lines)
		t += l.factionPoints;
	return t;
}

inline int64_t totalXp(const std::vector<QuoteLine>& lines) {
	int64_t t = 0;
	for (const QuoteLine& l : lines)
		t += l.xpConsumed;
	return t;
}

// A confirmed txLines may only be applied if re-quoting with the CURRENT state gives exactly the same lines.
inline bool sameQuote(const std::vector<QuoteLine>& a, const std::vector<QuoteLine>& b) {
	if (a.size() != b.size())
		return false;

	for (size_t i = 0; i < a.size(); ++i) {
		if (a[i].xpType != b[i].xpType || a[i].rate != b[i].rate || a[i].xpConsumed != b[i].xpConsumed || a[i].factionPoints != b[i].factionPoints)
			return false;
	}

	return true;
}

// Strict, overflow safe parse of a positive whole number typed by a player. Rejects empty, signs, decimals, separators,
// letters and anything above INT32_MAX (an experience balance is a 32 bit int in Core3).
inline bool parseAmount(const std::string& text, int64_t& out) {
	std::string s = text;

	while (!s.empty() && (s.front() == ' ' || s.front() == '\t'))
		s.erase(s.begin());
	while (!s.empty() && (s.back() == ' ' || s.back() == '\t'))
		s.pop_back();

	if (s.empty() || s.size() > 10)
		return false;

	int64_t v = 0;

	for (char c : s) {
		if (c < '0' || c > '9')
			return false;

		v = v * 10 + (c - '0');
	}

	if (v < 1 || v > 2147483647LL)
		return false;

	out = v;
	return true;
}

// ---------------------------------------------------------------------------------------------------------
// Calendar periods
// ---------------------------------------------------------------------------------------------------------

inline int64_t daysFromCivil(int64_t y, unsigned m, unsigned d) {
	y -= m <= 2;
	const int64_t era = (y >= 0 ? y : y - 399) / 400;
	const unsigned yoe = static_cast<unsigned>(y - era * 400);
	const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
	const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

inline void civilFromDays(int64_t z, int64_t& y, unsigned& m, unsigned& d) {
	z += 719468;
	const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
	const unsigned doe = static_cast<unsigned>(z - era * 146097);
	const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	y = static_cast<int64_t>(yoe) + era * 400;
	const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	const unsigned mp = (5 * doy + 2) / 153;
	d = doy - (153 * mp + 2) / 5 + 1;
	m = mp < 10 ? mp + 3 : mp - 9;
	y += (m <= 2);
}

inline int64_t floorDiv(int64_t a, int64_t b) {
	int64_t q = a / b;
	if ((a % b != 0) && ((a < 0) != (b < 0)))
		--q;
	return q;
}

inline int64_t floorMod(int64_t a, int64_t b) {
	return a - floorDiv(a, b) * b;
}

// 0 = Sunday ... 6 = Saturday for a day count since 1970-01-01 (a Thursday).
inline int weekdayFromDays(int64_t days) {
	return static_cast<int>(floorMod(days + 4, 7));
}

// Day count of the n-th (1-based) given weekday of a month.
inline int64_t nthWeekdayOfMonth(int64_t year, unsigned month, int weekday, int n) {
	int64_t first = daysFromCivil(year, month, 1);
	int offset = static_cast<int>(floorMod(weekday - weekdayFromDays(first), 7));
	return first + offset + (n - 1) * 7;
}

enum class TimeZoneId { UTC, EASTERN };

inline bool parseZone(const std::string& name, TimeZoneId& out) {
	if (name == "UTC" || name == "Etc/UTC") {
		out = TimeZoneId::UTC;
		return true;
	}

	if (name == "America/New_York") {
		out = TimeZoneId::EASTERN;
		return true;
	}

	return false;
}

// Offset from UTC in seconds that applies at the UTC instant (EST -18000, EDT -14400). US rule: DST starts the second
// Sunday of March at 02:00 local standard time (07:00 UTC) and ends the first Sunday of November at 02:00 local
// daylight time (06:00 UTC).
inline int64_t offsetAt(TimeZoneId zone, int64_t utc) {
	if (zone == TimeZoneId::UTC)
		return 0;

	int64_t y; unsigned m, d;
	civilFromDays(floorDiv(utc - 5 * 3600, 86400), y, m, d);

	int64_t start = nthWeekdayOfMonth(y, 3, 0, 2) * 86400 + 7 * 3600;
	int64_t end = nthWeekdayOfMonth(y, 11, 0, 1) * 86400 + 6 * 3600;

	return (utc >= start && utc < end) ? -4 * 3600 : -5 * 3600;
}

inline int64_t toLocal(TimeZoneId zone, int64_t utc) {
	return utc + offsetAt(zone, utc);
}

// Local wall clock -> UTC. During the fall-back overlap the earlier instant wins; inside the spring-forward gap the
// standard offset is used. Resets are scheduled at whole hours, normally midnight, so neither case moves a reset by more than an hour.
inline int64_t fromLocal(TimeZoneId zone, int64_t local) {
	if (zone == TimeZoneId::UTC)
		return local;

	int64_t edt = local + 4 * 3600;
	if (offsetAt(zone, edt) == -4 * 3600)
		return edt;

	return local + 5 * 3600;
}

struct ResetSchedule {
	TimeZoneId zone = TimeZoneId::EASTERN;
	int dailyHour = 0;   // 0-23
	int weeklyDay = 1;   // 0 = Sunday ... 6 = Saturday (default Monday)
	int weeklyHour = 0;  // 0-23
};

inline bool parseWeekday(const std::string& name, int& out) {
	static const char* names[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

	for (int i = 0; i < 7; ++i) {
		if (name == names[i]) {
			out = i;
			return true;
		}
	}

	return false;
}

// Period identifiers are the day count (local calendar) on which the period started: stable, ordered and compact.
inline int64_t dailyPeriodId(const ResetSchedule& s, int64_t utc) {
	int64_t local = toLocal(s.zone, utc) - s.dailyHour * 3600;
	return floorDiv(local, 86400);
}

inline int64_t weeklyPeriodId(const ResetSchedule& s, int64_t utc) {
	int64_t local = toLocal(s.zone, utc) - s.weeklyHour * 3600;
	int64_t day = floorDiv(local, 86400);
	int sinceReset = static_cast<int>(floorMod(weekdayFromDays(day) - s.weeklyDay, 7));
	return day - sinceReset;
}

inline int64_t nextDailyReset(const ResetSchedule& s, int64_t utc) {
	int64_t id = dailyPeriodId(s, utc);
	return fromLocal(s.zone, (id + 1) * 86400 + s.dailyHour * 3600);
}

inline int64_t nextWeeklyReset(const ResetSchedule& s, int64_t utc) {
	int64_t id = weeklyPeriodId(s, utc);
	return fromLocal(s.zone, (id + 7) * 86400 + s.weeklyHour * 3600);
}

// ---------------------------------------------------------------------------------------------------------
// Account usage
// ---------------------------------------------------------------------------------------------------------

struct Usage {
	int64_t dailyPeriod = -1;
	int64_t dailyUsed = 0;
	int64_t weeklyPeriod = -1;
	int64_t weeklyUsed = 0;
};

// Usage that counts NOW: a stored counter from an older period is worth zero.
inline int64_t effectiveDaily(const Usage& u, int64_t currentDailyPeriod) {
	return (u.dailyPeriod == currentDailyPeriod && u.dailyUsed > 0) ? u.dailyUsed : 0;
}

inline int64_t effectiveWeekly(const Usage& u, int64_t currentWeeklyPeriod) {
	return (u.weeklyPeriod == currentWeeklyPeriod && u.weeklyUsed > 0) ? u.weeklyUsed : 0;
}

inline int64_t remaining(bool limitEnabled, int64_t limit, int64_t used) {
	if (!limitEnabled)
		return INT32_MAX; // effectively unlimited, still bounded so arithmetic stays safe
	return std::max<int64_t>(0, limit - used);
}

// ---------------------------------------------------------------------------------------------------------
// Transaction states (durable, see sql/updates/bg_faction_xp_exchange_001.sql)
// ---------------------------------------------------------------------------------------------------------

enum class TxState { RESERVED, COMPLETED, ROLLED_BACK, MANUAL_REVIEW };

inline const char* txStateName(TxState s) {
	switch (s) {
	case TxState::RESERVED: return "RESERVED";
	case TxState::COMPLETED: return "COMPLETED";
	case TxState::ROLLED_BACK: return "ROLLED_BACK";
	case TxState::MANUAL_REVIEW: return "MANUAL_REVIEW";
	}
	return "";
}

inline bool isValidTxTransition(TxState from, TxState to) {
	if (from != TxState::RESERVED)
		return false; // COMPLETED and ROLLED_BACK are terminal; MANUAL_REVIEW is resolved by an administrator only
	return to == TxState::COMPLETED || to == TxState::ROLLED_BACK || to == TxState::MANUAL_REVIEW;
}

// What recovery does with a RESERVED transaction, given what the (atomically persisted) player object shows.
enum class RecoveryAction { COMPLETE, ROLL_BACK, MANUAL_REVIEW };

inline RecoveryAction decideRecovery(bool playerLoaded, bool markerPresent) {
	if (!playerLoaded)
		return RecoveryAction::MANUAL_REVIEW; // never guess when the character cannot be inspected
	return markerPresent ? RecoveryAction::COMPLETE : RecoveryAction::ROLL_BACK;
}

// Persistent per-character list of the most recently APPLIED transaction ids, stored inside the player object so it is
// saved atomically with the experience and faction point changes it describes. Comma separated, newest last.
constexpr size_t kMarkerKeep = 16;

inline std::string addMarker(const std::string& list, const std::string& txId) {
	std::vector<std::string> parts;
	size_t pos = 0;

	while (pos <= list.size()) {
		size_t next = list.find(',', pos);
		if (next == std::string::npos)
			next = list.size();
		if (next > pos)
			parts.push_back(list.substr(pos, next - pos));
		pos = next + 1;
	}

	parts.push_back(txId);

	while (parts.size() > kMarkerKeep)
		parts.erase(parts.begin());

	std::string out;
	for (size_t i = 0; i < parts.size(); ++i) {
		if (i)
			out += ",";
		out += parts[i];
	}
	return out;
}

inline bool hasMarker(const std::string& list, const std::string& txId) {
	if (txId.empty())
		return false;

	size_t pos = 0;

	while (pos <= list.size()) {
		size_t next = list.find(',', pos);
		if (next == std::string::npos)
			next = list.size();
		if (list.compare(pos, next - pos, txId) == 0 && next - pos == txId.size())
			return true;
		pos = next + 1;
	}

	return false;
}

} // namespace FactionXPExchangeLogic

#endif /* FACTIONXPEXCHANGELOGIC_H_ */
