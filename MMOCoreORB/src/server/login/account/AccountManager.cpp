/*
 * AccountManager.cpp
 *
 *  Created on: Oct 13, 2010
 *      Author: crush
 */

#include "server/login/account/Account.h"
#include "AccountManager.h"
#include "server/login/LoginClient.h"
#include "server/login/LoginServer.h"
#ifdef WITH_SESSION_API
#include "server/login/SessionAPIClient.h"
#endif // WITH_SESSION_API
#include "server/login/packets/AccountVersionMessage.h"
#include "server/login/packets/EnumerateCharacterId.h"
#include "server/login/packets/LoginClientToken.h"
#include "server/login/packets/LoginClusterStatus.h"
#include "server/login/packets/LoginEnumCluster.h"
#include "server/ServerCore.h"

#include "server/zone/managers/object/ObjectManager.h"

#include <openssl/rand.h>

// Launcher token claiming (consumeLauncherToken) relies on each UPDATE being committed before the
// follow-up SELECT, which may run on another pooled connection. MySqlDatabase disables autocommit
// only under WITH_STM, so refuse to build that configuration rather than fail open or deadlock.
#ifdef WITH_STM
#error "Launcher token login requires autocommit database connections (WITH_STM is not supported)."
#endif

ReadWriteLock AccountManager::mutex;

AccountManager::AccountManager(LoginServer* loginserv) : Logger("AccountManager") {
	loginServer = loginserv;

	autoRegistration = false;
	requiredVersion = "";
	maxOnlineCharacters = 1;

	setLogging(false);
	setGlobalLogging(false);

	if (ServerCore::truncateDatabases()) {
		try {
			String query = "TRUNCATE TABLE characters";

			UniqueReference<ResultSet*> res(ServerDatabase::instance()->executeQuery(query));

			info("characters table truncated", true);
		} catch (const Exception& e) {
			error(e.getMessage());
		}
	}
}

AccountManager::~AccountManager() {

}

void AccountManager::loginAccount(LoginClient* client, Message* packet) {
	String username, password, version;
	AccountVersionMessage::parse(packet, username, password, version);

	Database::escapeString(username);
	Database::escapeString(password);

	if (!isRequiredVersion(version)) {
		client->sendErrorMessage("Login Error", "The client you are attempting to connect with does not match that required by the server.");
		return;
	}

	Reference<Account*> account = validateAccountCredentials(client, username, password);

	if (account == nullptr)
		return;

#ifdef WITH_SESSION_API
	SessionAPIClient::instance()->approveNewSession(client->getIPAddress(), account->getAccountID(),
			[this,
			loginClient = Reference<LoginClient*>(client),
			loginAccount = Reference<Account*>(account)
			](const SessionApprovalResult& result) {

		if (result.isActionTemporaryFailure()) {
			error()
			    << "Unexpected failure in approveNewSession for user ["
				<< (loginAccount == nullptr ? "<unknown user>" : loginAccount->getUsername())
				<< "]: " << result.getLogMessage();
		}

		if (loginClient == nullptr || loginAccount == nullptr)
			return;

		if (!result.isActionAllowed()) {
			loginClient->sendErrorMessage(result.getTitle(), result.getMessage(true));
			return;
		}

		loginApprovedAccount(loginClient, loginAccount);
	});
};

void AccountManager::loginApprovedAccount(LoginClient* client, ManagedReference<Account*> account) {
#endif // WITH_SESSION_API
	String sessionID = account->getSessionId();

	if (sessionID.isEmpty()) {
		sessionID = Crypto::randomSalt<64>();
		client->debug() << "generated sessionID: " << sessionID;
	} else {
		client->debug() << "logged in with sessionID: " << sessionID;
	}

	auto* lct = new LoginClientToken(account, sessionID);
	client->sendMessage(lct);

	uint32 accountID = account->getAccountID();

	client->setAccountID(accountID);

	String ip = client->getSession()->getAddress().getIPAddress();

#ifdef WITH_SESSION_API
	SessionAPIClient::instance()->notifySessionStart(ip, accountID);
#endif // WITH_SESSION_API

	String sessionDuration = ConfigManager::instance()->getString("Core3.Login.SessionDuration", "00:15");
	StringBuffer sessionQuery;
	sessionQuery << "REPLACE INTO sessions (account_id, session_id, ip, expires) VALUES (";
	sessionQuery << accountID << ", '" << sessionID << "', '" << ip << "' , ADDTIME(NOW(), '" << sessionDuration << "'));";

	StringBuffer logQuery;
	logQuery << "INSERT INTO account_log (account_id, ip_address, timestamp) VALUES (" << accountID << ", '" << ip << "', NOW());";

	try {
		ServerDatabase::instance()->executeStatement(sessionQuery);
		ServerDatabase::instance()->executeStatement(logQuery);
	} catch (const DatabaseException& e) {
		client->error() << e.getMessage();
	}

	client->sendMessage(loginServer->getLoginEnumClusterMessage(account));
	client->sendMessage(loginServer->getLoginClusterStatusMessage(account));

	auto eci = new EnumerateCharacterId(account);
	client->sendMessage(eci);
}

Reference<Account*> AccountManager::validateAccountCredentials(LoginClient* client, const String& username, const String& password) {
	if (client == nullptr) {
		return nullptr;
	}

	bool isSessionIdLogin = false;
	bool isLauncherTokenLogin = false;
	String passwordStored;
	Reference<Account*> account = nullptr;

	auto config = ConfigManager::instance();

	// Launcher token login (Station sessionId sent by the client: empty username, token in the
	// password field). It replaces only the password verification step: on success the account
	// still goes through the active/ban checks below and the normal approval flow. A failed
	// attempt never falls through to session-id lookup, password checks or auto registration.
	// While enabled, every empty-username request takes this path, so the legacy (reusable)
	// session-id lookup below is never reached for them. If Core3.Login.EnableSessionId is also
	// enabled, consumeLauncherToken refuses all tokens (fail closed): the two are not supported together.
	if (username.isEmpty() && config->getBool("Core3.Login.EnableLauncherTokenLogin", false)) {
		account = consumeLauncherToken(client, password);

		if (account == nullptr) {
			sendLauncherTokenFailure(client);
			return nullptr;
		}

		isLauncherTokenLogin = true;
	}

	if (!isLauncherTokenLogin && config->getLoginEnableSessionId()) {
		StringBuffer sessionIdQuery;
		sessionIdQuery << "SELECT a.active, a.username, a.password, a.salt, a.account_id, a.station_id, "
			     "UNIX_TIMESTAMP(a.created), a.admin_level, IFNULL(s.session_id, '') AS session_id "
			     "FROM accounts a, sessions s "
			     "WHERE s.account_id = a.account_id AND s.session_id = '" << password << "'";

		if (!username.isEmpty()) {
			sessionIdQuery << " AND a.username = '" << username << "'";
		}

		sessionIdQuery << "LIMIT 1;";

		account = getAccount(sessionIdQuery.toString(), passwordStored, true);

		if (account != nullptr) {
			isSessionIdLogin = true;
		}
	}

	if (account == nullptr) {
		StringBuffer query;
		query << "SELECT a.account_id, a.username, a.password, a.salt, a.account_id, a.station_id, "
			"UNIX_TIMESTAMP(a.created), a.admin_level, '' as session_id FROM accounts a WHERE a.username = '" << username << "' LIMIT 1;";

		account = getAccount(query.toString(), passwordStored, true);
	}

	if (account == nullptr) {
		// The user name didn't exist, so we check if auto registration is enabled and create a new account
		if (isAutoRegistrationEnabled()) {
			if (username.isEmpty()) {
				client->sendErrorMessage("Login Error", "You must choose a valid username!");
				return nullptr;
			}

			account = createAccount(username, password, passwordStored);
		} else {
			client->sendErrorMessage("Login Error",
				ConfigManager::instance()->getString("Core3.RegistrationMessage",
					"Automatic registration is currently disabled. "
					"Please contact the administrators of the server in order to get an authorized account."
				)
			);

			return nullptr;
		}
	}

	if (!account->isActive()) {
		const String& inactTitle = ConfigManager::instance()->getInactiveAccountTitle();
		const String& inactText = ConfigManager::instance()->getInactiveAccountText();

		client->sendErrorMessage(
			inactTitle.length() == 0 ? "Account Disabled" : inactTitle,
			inactText.length() == 0 ? "The server administrators have disabled your account." : inactText
		);

		return nullptr;
	}

	// Handle username / password login
	if (!isSessionIdLogin && !isLauncherTokenLogin) {
		// Check hash version
		String passwordHashed;

		if (account->getSalt() == "") {
			passwordHashed = Crypto::SHA1Hash(password);
		} else {
			passwordHashed = Crypto::SHA256Hash(dbSecret + password + account->getSalt());
		}

		if (passwordStored != passwordHashed) {
			client->sendErrorMessage("Wrong Password", "The password you entered was incorrect.");

			return nullptr;
		}

		// update hash if unsalted
		if (account->getSalt() == "")
			updateHash(username, password);
	}

	// Check if they are banned
	if (account->isBanned()) {
		StringBuffer reason;

		reason << "Your account has been banned from the server by the administrators.\n\n";
		int totalBan = account->getBanExpires() - time(0);

		int daysBanned = floor((float)totalBan / 60.f / 60.f / 24.f);
		totalBan -= (daysBanned * 60 * 60 * 24);

		int hoursBanned = floor(((float)totalBan / 60.0f) / 60.f);
		totalBan -= (hoursBanned * 60 * 60);

		int minutesBanned = floor((float)totalBan / 60.0f);
		totalBan -= (minutesBanned * 60);

		reason << "Time remaining: ";

		if (daysBanned > 0)
			reason << daysBanned << " Days ";

		if (hoursBanned > 0)
			reason << hoursBanned << " Hours ";

		if (minutesBanned > 0)
			reason << minutesBanned << " Minutes ";

		reason << totalBan << " Seconds\n";

		reason << "Reason: " << account->getBanReason();

		client->sendErrorMessage("Account Banned", reason.toString());

		return nullptr;
	}

	return account;
}

void AccountManager::updateHash(const String& username, const String& password) {
	String salt = Crypto::randomSalt();
	String hash = Crypto::SHA256Hash(dbSecret + password + salt);

	StringBuffer query;
	query << "UPDATE accounts SET password = '" << hash << "', ";
	query << "salt = '" << salt << "' ";
	query << "WHERE username = '" << username << "';";

	try {
		ServerDatabase::instance()->executeStatement(query);
	} catch (const DatabaseException& e) {
		error(e.getMessage());
	}
}

Reference<Account*> AccountManager::createAccount(const String& username, const String& password, String& passwordStored) {
	uint32 stationID = System::random();

	String salt = Crypto::randomSalt();
	String hash = Crypto::SHA256Hash(dbSecret + password + salt);

	StringBuffer query;
	query << "INSERT INTO accounts (username, password, station_id, salt) VALUES (";
	query << "'" << username << "',";
	query << "'" << hash << "',";
	query << stationID << ",";
	query << "'" << salt << "');";

	UniqueReference<ResultSet*> result(ServerDatabase::instance()->executeQuery(query.toString()));

	if (result == nullptr)
		return nullptr;

	uint32 accountID = result->getLastAffectedRow();

	return getAccount(accountID, passwordStored, true);
}

Reference<Account*> AccountManager::getAccount(uint32 accountID, bool forceSqlUpdate) {
	static Logger logger("AccountManager");

	Locker locker(&mutex);

	Reference<Account*> accObj;

	static uint64 databaseID = ObjectDatabaseManager::instance()->getDatabaseID("accounts");

	uint64 oid = (accountID | (databaseID << 48));

	accObj = Core::getObjectBroker()->lookUp(oid).castTo<Account*>();

	if (accObj == nullptr) {
		// Lazily create account object
		accObj = dynamic_cast<Account*>(ObjectManager::instance()->createObject("Account", 3, "accounts", oid));

		if (accObj == nullptr) {
			logger.error("Error creating account object with account ID " + String::hexvalueOf((int64)oid));

			return nullptr;
		}
	} else if (!forceSqlUpdate && accObj->isSqlLoaded()) {
		return accObj;
	}

	StringBuffer query;
	query << "SELECT a.active, a.username, a.password, a.salt, a.account_id, a.station_id, UNIX_TIMESTAMP(a.created), a.admin_level, '' AS session_id FROM accounts a WHERE a.account_id = '" << accountID << "' LIMIT 1;";

	UniqueReference<ResultSet*> result(ServerDatabase::instance()->executeQuery(query.toString()));

	if (result->next()) {
		Locker locker(accObj);

		accObj->setActive(result->getBoolean(0));
		accObj->setUsername(result->getString(1));
		accObj->setSalt(result->getString(3));
		accObj->setAccountID(accountID);
		accObj->setStationID(result->getUnsignedInt(5));

		if (!ConfigManager::instance()->getBool("Core3.AccountManager.CreatedDateFirstConnect", false)) {
			accObj->setTimeCreated(result->getUnsignedInt(6));
		} else {
			if (accObj->getTimeCreated() == 0) {
				Time now;
				accObj->setTimeCreated(now.getTime());
			}
		}

		accObj->setAdminLevel(result->getInt(7));

		accObj->updateFromDatabase();

		return accObj;
	}

	return nullptr;
}

Reference<Account*> AccountManager::getAccount(uint32 accountID, String& passwordStored, bool forceSqlUpdate) {
	StringBuffer query;
	query << "SELECT a.active, a.username, a.password, a.salt, a.account_id, a.station_id, UNIX_TIMESTAMP(a.created), a.admin_level, '' AS session_id FROM accounts a WHERE a.account_id = '" << accountID << "' LIMIT 1;";

	return getAccount(query.toString(), passwordStored, forceSqlUpdate);
}

Reference<Account*> AccountManager::getAccount(String query, String& passwordStored, bool forceSqlUpdate) {
	static Logger logger("AccountManager");

	Locker locker(&mutex);

	Reference<Account*> account;

	UniqueReference<ResultSet*> result(ServerDatabase::instance()->executeQuery(query));

	if (result->next()) {
		static uint64 databaseID = ObjectDatabaseManager::instance()->getDatabaseID("accounts");
		uint64 accountID = result->getUnsignedInt(4);

		uint64 oid = (accountID | (databaseID << 48));

		account = Core::getObjectBroker()->lookUp(oid).castTo<Account*>();

		if (account == nullptr) {
			// Lazily create account object
			account = dynamic_cast<Account*>(ObjectManager::instance()->createObject("Account", 3, "accounts", oid));

			if (account == nullptr) {
				logger.error("Error creating account object with account ID " + String::hexvalueOf((int64)oid));

				return nullptr;
			}
		} else if (!forceSqlUpdate && account->isSqlLoaded()) {
			return account;
		}

		if (account == nullptr) {
			return nullptr;
		}

		Locker locker(account);

		account->setActive(result->getBoolean(0));
		account->setUsername(result->getString(1));

		passwordStored = result->getString(2);

		account->setSalt(result->getString(3));
		account->setAccountID(accountID);
		account->setStationID(result->getUnsignedInt(5));

		if (!ConfigManager::instance()->getBool("Core3.AccountManager.CreatedDateFirstConnect", false)) {
			account->setTimeCreated(result->getUnsignedInt(6));
		} else {
			if (account->getTimeCreated() == 0) {
				Time now;
				account->setTimeCreated(now.getTime());
			}
		}

		account->setAdminLevel(result->getInt(7));

		account->setSessionId(result->getString(8));

		account->updateFromDatabase();

		return account;
	}

	return nullptr;
}

Reference<Account*> AccountManager::getAccount(const String& accountName, bool forceSqlUpdate) {
	String name = accountName;

	Database::escapeString(name);

	StringBuffer query;
	query << "SELECT a.active, a.username, a.password, a.salt, a.account_id, a.station_id, UNIX_TIMESTAMP(a.created), a.admin_level, '' AS session_id FROM accounts a WHERE a.username = '" << name << "' LIMIT 1;";

	String temp;

	return getAccount(query.toString(), temp, forceSqlUpdate);
}

void AccountManager::expireSession(Reference<Account*> account, const String& sessionID) {
	if (account == nullptr || sessionID.isEmpty()) {
		return;
	}

	StringBuffer delQuery;
	delQuery << "DELETE FROM sessions WHERE account_id = " << account->getAccountID();

	if (!account->getSessionId().isEmpty()) {
		delQuery << " AND `expires` < NOW()";
	}

	delQuery << ";";

	try {
		ServerDatabase::instance()->executeStatement(delQuery);
	} catch (const DatabaseException& e) {
		static Logger logger("AccountManager");
		logger.error() << e.getMessage();
	}
}

/*
 * Launcher token login
 *
 * Tokens are 256-bit random values (64 lowercase hex characters) issued by the launcher
 * authentication service. Only SHA-256(token) is stored, in launcher_login_tokens. A token is
 * bound to one account and one server environment (Core3.Login.LauncherTokenServerId), expires
 * quickly and can be consumed exactly once.
 *
 * Atomic consumption: a single conditional UPDATE claims the row and stamps it with a random
 * per-attempt nonce; the account is then read back by (token_hash, nonce). Only the attempt whose
 * UPDATE actually claimed the row can find its own nonce, so concurrent attempts with the same
 * token cannot both succeed. This deliberately does not rely on mysql_affected_rows(), which the
 * database wrapper reads outside the connection lock. Any database error fails closed.
 */

namespace {
	// Bounds rejection logging so malformed or flooded requests cannot spam the log.
	class LauncherTokenLogLimiter {
		Mutex limiterMutex;
		uint64 windowStart = 0;
		int loggedInWindow = 0;
		int suppressedInWindow = 0;

	public:
		static constexpr int MAX_PER_MINUTE = 20;

		bool allow(int& suppressedPreviously) {
			Locker guard(&limiterMutex);

			const uint64 now = System::getMiliTime();
			suppressedPreviously = 0;

			if (windowStart == 0 || now - windowStart >= 60000) {
				suppressedPreviously = suppressedInWindow;
				windowStart = now;
				loggedInWindow = 0;
				suppressedInWindow = 0;
			}

			if (loggedInWindow < MAX_PER_MINUTE) {
				++loggedInWindow;
				return true;
			}

			++suppressedInWindow;
			return false;
		}
	};

	LauncherTokenLogLimiter launcherTokenLogLimiter;

	const char* const LAUNCHER_TOKEN_FAILURE_TITLE = "Automatic Login Failed";
	const char* const LAUNCHER_TOKEN_FAILURE_TEXT =
		"Automatic login failed. Close the game and press Play again, or disable automatic login in the launcher.";
}

bool AccountManager::isLauncherTokenFormat(const String& value) {
	if (value.length() != 64) {
		return false;
	}

	for (int i = 0; i < value.length(); ++i) {
		const char c = value.charAt(i);

		if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
			return false;
		}
	}

	return true;
}

bool AccountManager::isValidLauncherTokenServerId(const String& value) {
	if (value.length() < 1 || value.length() > 32) {
		return false;
	}

	for (int i = 0; i < value.length(); ++i) {
		const char c = value.charAt(i);

		if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || c == '_' || c == '-')) {
			return false;
		}
	}

	return true;
}

void AccountManager::sendLauncherTokenFailure(LoginClient* client) {
	// Deliberately generic: never reveals whether a token existed, expired, was already used,
	// belonged to another server, or whether an account exists.
	client->sendErrorMessage(LAUNCHER_TOKEN_FAILURE_TITLE, LAUNCHER_TOKEN_FAILURE_TEXT);
}

Reference<Account*> AccountManager::consumeLauncherToken(LoginClient* client, const String& token) {
	const String ip = client->getIPAddress();

	auto reject = [this, &ip](const char* reason) -> Reference<Account*> {
		int suppressed = 0;

		if (launcherTokenLogLimiter.allow(suppressed)) {
			if (suppressed > 0) {
				info(true) << "Launcher token login: " << suppressed << " rejection log entries suppressed in the previous minute";
			}

			info(true) << "Launcher token login rejected (reason=" << reason << ", ip=" << ip << ")";
		}

		return nullptr;
	};

	auto config = ConfigManager::instance();

	// Not supported together with the legacy session-id login, whose session IDs are reusable and
	// share the launcher token format. Refuse every token so a misconfiguration fails closed.
	if (config->getLoginEnableSessionId()) {
		int suppressed = 0;

		if (launcherTokenLogLimiter.allow(suppressed)) {
			error() << "Launcher token login is enabled together with Core3.Login.EnableSessionId, which is not "
					"supported; rejecting launcher token logins. Disable one of the two settings.";
		}

		return nullptr;
	}

	const String serverId = config->getString("Core3.Login.LauncherTokenServerId", "");

	if (!isValidLauncherTokenServerId(serverId)) {
		int suppressed = 0;

		if (launcherTokenLogLimiter.allow(suppressed)) {
			error() << "Launcher token login is enabled but Core3.Login.LauncherTokenServerId is missing or invalid "
					"(expected 1-32 characters of a-z, 0-9, '_' or '-'); rejecting launcher token logins.";
		}

		return nullptr;
	}

	// Reject malformed input before any database access.
	if (!isLauncherTokenFormat(token)) {
		return reject("malformed");
	}

	int maxLifetime = config->getInt("Core3.Login.LauncherTokenMaxLifetime", 300);

	if (maxLifetime < 1) {
		maxLifetime = 1;
	} else if (maxLifetime > 3600) {
		maxLifetime = 3600;
	}

	// Claim nonce: 256 bits from the OpenSSL CSPRNG. Called directly rather than through
	// Crypto::randomSalt, which silently falls back to a non-cryptographic PRNG (and can report
	// success with an empty OpenSSL error queue) if RAND_bytes fails. Two attempts producing the
	// same nonce could both read the claimed row, so any RNG failure rejects the login.
	uint8 nonceBytes[32];

	if (RAND_bytes(nonceBytes, sizeof(nonceBytes)) != 1) {
		error() << "Launcher token login could not obtain secure random bytes; rejecting (fail closed).";

		return nullptr;
	}

	static const char hexDigits[] = "0123456789abcdef";
	StringBuffer nonceHex;

	for (const uint8 byte : nonceBytes) {
		nonceHex << hexDigits[byte >> 4] << hexDigits[byte & 0x0F];
	}

	// Only fixed-format values are interpolated: tokenHash and nonce are lowercase hex,
	// serverId is validated above, maxLifetime is an integer and ip is escaped.
	const String tokenHash = Crypto::SHA256Hash(token);
	const String nonce = nonceHex.toString();

	if (tokenHash.length() != 64 || nonce.length() != 64) {
		error() << "Launcher token login produced an unexpected hash or nonce length; rejecting (fail closed).";

		return nullptr;
	}

	String escapedIp = ip;
	Database::escapeString(escapedIp);

	StringBuffer claimQuery;
	claimQuery << "UPDATE launcher_login_tokens"
		<< " SET consumed_at = UTC_TIMESTAMP(), consume_nonce = '" << nonce << "', consumed_ip = '" << escapedIp << "'"
		<< " WHERE token_hash = '" << tokenHash << "'"
		<< " AND server_id = '" << serverId << "'"
		<< " AND consumed_at IS NULL AND consume_nonce IS NULL"
		<< " AND expires_at > UTC_TIMESTAMP()"
		<< " AND created_at <= UTC_TIMESTAMP() + INTERVAL 5 SECOND"
		<< " AND TIMESTAMPDIFF(SECOND, created_at, expires_at) BETWEEN 1 AND " << maxLifetime
		<< " LIMIT 1;";

	StringBuffer lookupQuery;
	lookupQuery << "SELECT account_id FROM launcher_login_tokens"
		<< " WHERE token_hash = '" << tokenHash << "'"
		<< " AND server_id = '" << serverId << "'"
		<< " AND consume_nonce = '" << nonce << "'"
		<< " AND consumed_at IS NOT NULL LIMIT 1;";

	uint32 accountID = 0;

	try {
		UniqueReference<ResultSet*> claimResult(ServerDatabase::instance()->executeQuery(claimQuery.toString()));

		UniqueReference<ResultSet*> lookupResult(ServerDatabase::instance()->executeQuery(lookupQuery.toString()));

		if (lookupResult == nullptr || !lookupResult->next()) {
			scheduleLauncherTokenCleanup();

			// Unknown, expired, already consumed, wrong server or lifetime out of bounds.
			return reject("not_claimable");
		}

		accountID = lookupResult->getUnsignedInt(0);
	} catch (const Exception&) {
		// The database layer has already logged the failing statement (it contains only the
		// token hash, never the token). Do not authenticate, whether or not the claim committed.
		int suppressed = 0;

		if (launcherTokenLogLimiter.allow(suppressed)) {
			error() << "Launcher token login database operation failed; rejecting (fail closed).";
		}

		return nullptr;
	}

	if (accountID == 0) {
		return reject("invalid_account");
	}

	// The token has been consumed at this point. It is never restored, even if the account is
	// later rejected: a new token must be issued.
	String passwordStored;
	Reference<Account*> account = getAccount(accountID, passwordStored, true);

	if (account == nullptr) {
		return reject("account_not_found");
	}

	info(true) << "Launcher token login accepted for account_id=" << accountID << " (ip=" << ip << ")";

	scheduleLauncherTokenCleanup();

	return account;
}

void AccountManager::scheduleLauncherTokenCleanup() {
	// Runs at most every 10 minutes, asynchronously on the database task queue, never inline
	// with a login. Keeps expired and consumed records for one day for auditing.
	static AtomicLong lastCleanup;

	const uint64 now = System::getMiliTime();
	const uint64 last = lastCleanup.get();

	if (last != 0 && now - last < 10 * 60 * 1000) {
		return;
	}

	if (!lastCleanup.compareAndSet(last, now)) {
		return;
	}

	ServerDatabase::instance()->executeStatement(String(
		"DELETE FROM launcher_login_tokens WHERE expires_at < UTC_TIMESTAMP() - INTERVAL 1 DAY LIMIT 1000;"));
}
