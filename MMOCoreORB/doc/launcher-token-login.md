# Launcher token login

Lets the Bellum Gero launcher log a player in without the SWG login screen. The launcher gets a
short-lived, single-use token from the launcher authentication service and starts the client with:

```
SWGEmu.exe -- -s ClientGame autoConnectToLoginServer=1 autoConnectToGameServer=0 -s Station sessionId=<token>
```

With `[Station] sessionId` set, the stock client sends an **empty username** and the token in the
**password** field of `LoginClientId` (verified by packet capture). Core3 exchanges the token for the
account it was issued to, then runs the normal account checks and character selection.

The token replaces only the password check. Everything after it is unchanged: inactive accounts and
bans are enforced, `loginApprovedAccount` creates a fresh game session ID, and galaxy access, galaxy
bans, character lists and zone-side connection limits behave exactly as for a password login.

This does not use `Core3.Login.EnableSessionId` or the `sessions` table, and it is **not supported
together with `EnableSessionId`**. Leave that setting off (see
[Legacy session login](#legacy-session-login-enablesessionid)).

## Configuration

Defaults are in `bin/conf/config.lua`. Enable per server in `bin/conf/config-local.lua`:

```lua
Core3.Login.EnableLauncherTokenLogin = true
Core3.Login.LauncherTokenServerId = "testcenter"   -- Live would use e.g. "live"
-- Core3.Login.LauncherTokenMaxLifetime = 300      -- optional, seconds, 1-3600
```

| Setting | Default | Meaning |
|---|---|---|
| `Core3.Login.EnableLauncherTokenLogin` | `false` | Off: login behaves exactly as before. |
| `Core3.Login.LauncherTokenServerId` | `""` | Environment this server accepts tokens for. 1-32 chars `a-z 0-9 _ -`. Must differ between Live and Test Center. Missing or invalid: every token is rejected. |
| `Core3.Login.LauncherTokenMaxLifetime` | `300` | Largest `expires_at - created_at` accepted, as a guard against wrongly issued long-lived tokens. |
| `Core3.Login.EnableSessionId` | `false` | Must stay `false`. If it is `true`, every launcher token is rejected and an error is logged. |

Expected configuration on a server using launcher login: `EnableLauncherTokenLogin = true`, a
`LauncherTokenServerId` unique to that environment, `EnableSessionId = false`.

The server identifier comes only from the server's own config, never from the client. The galaxy ID
is not used because Live and Test Center can share the same galaxy ID.

## Database

Table `launcher_login_tokens`, created automatically at startup as schema version 1006
(`ServerDatabase::updateDatabaseSchema`). Manual SQL: `sql/updates/launcher_login_tokens.sql`.

Automatic migration behaviour (`ServerDatabase::alterDatabase`):

- It runs only when `db_metadata.schema_version` is below 1006, as one `CREATE TABLE IF NOT EXISTS`
  statement. It touches no existing table or row.
- `schema_version` is set to 1006 only after that statement succeeds. If it fails, Core3 logs
  "Failed to update database schema", leaves the version at 1005 and keeps starting. Launcher token
  logins then fail closed (missing table) and password login is unaffected.
- If the table is created but the version update fails, the next start runs the statement again,
  which is a no-op, and then records 1006.
- Core3 never refuses a schema version that is too new, so a binary without this feature runs on a
  1006 database.
- The migration runs on every startup of this binary whether or not the feature is enabled. Back up
  the database first. A disabled feature never queries the table.

| Column | Type | Notes |
|---|---|---|
| `id` | bigint unsigned, PK | |
| `account_id` | int(10) unsigned | Same type as `accounts.account_id`. No foreign key: `accounts` is MyISAM. |
| `token_hash` | char(64) ascii_bin, unique | Lowercase hex SHA-256 of the token's ASCII text. The token itself is never stored. |
| `server_id` | varchar(32) ascii_bin | Must match `LauncherTokenServerId`. |
| `created_at`, `expires_at` | datetime | UTC. Issuers must use `UTC_TIMESTAMP()`. |
| `consumed_at` | datetime, null | Set once when the token is used. |
| `consume_nonce` | char(64), null | Per-attempt random value used for atomic claiming. |
| `consumed_ip` | varchar(45), null | Address that used the token (audit). |

Indexes: unique `token_hash` (lookup and claim), `account_id`, `expires_at` (cleanup). InnoDB, so the
claim is a row-level operation and does not lock the table.

Issuing a token (what the Phase 3 API must do; only the hash goes into the database):

```sql
INSERT INTO launcher_login_tokens (account_id, token_hash, server_id, created_at, expires_at)
VALUES (<account_id>, '<sha256 hex of token>', 'testcenter', UTC_TIMESTAMP(), UTC_TIMESTAMP() + INTERVAL 120 SECOND);
```

## Login flow

1. `AccountManager::validateAccountCredentials` sees an empty username with the feature enabled.
   Every such request takes this path; none reaches the legacy session lookup, the password check or
   automatic registration.
2. `EnableSessionId` must be off, `LauncherTokenServerId` must be valid, and the token must match
   `^[0-9a-f]{64}$`. All three are checked before any database access.
3. Atomic claim. One conditional statement:
   ```sql
   UPDATE launcher_login_tokens
      SET consumed_at = UTC_TIMESTAMP(), consume_nonce = '<random>', consumed_ip = '<ip>'
    WHERE token_hash = '<sha256>' AND server_id = '<server id>'
      AND consumed_at IS NULL AND consume_nonce IS NULL
      AND expires_at > UTC_TIMESTAMP()
      AND created_at <= UTC_TIMESTAMP() + INTERVAL 5 SECOND
      AND TIMESTAMPDIFF(SECOND, created_at, expires_at) BETWEEN 1 AND <max lifetime>
    LIMIT 1;
   ```
   then `SELECT account_id ... WHERE token_hash = '<sha256>' AND server_id = '<server id>' AND consume_nonce = '<random>'`.
   Only the attempt whose UPDATE claimed the row finds its own nonce, so two simultaneous logins with
   one token cannot both succeed. Expiry, server binding and unused status are all checked inside the
   claim. This does not depend on `mysql_affected_rows()`, which the database wrapper reads after
   releasing the connection lock.

   - The nonce is 32 bytes (256 bits) straight from OpenSSL `RAND_bytes`. If it fails, the login is
     rejected. `Crypto::randomSalt` is deliberately not used, because it silently falls back to a
     non-cryptographic generator.
   - The UPDATE and the SELECT may run on different pooled connections. This is correct because
     connections use autocommit, so the claim is committed before the SELECT. The only build option
     that turns autocommit off, `WITH_STM`, is refused at compile time.
   - Any database error (in the UPDATE or the SELECT) rejects the login, even if the claim may have
     committed. The token is then spent and the player presses Play again.
4. The account is loaded by the claimed `account_id` and goes through the normal inactive and ban
   checks, then the normal approval flow (`loginApprovedAccount`, or the session API first when built
   with `WITH_SESSION_API`).
5. A consumed token is never restored, even if the account is then rejected (for example banned).

Any failure sends one generic message and disconnects:

> **Automatic Login Failed** - Automatic login failed. Close the game and press Play again, or
> disable automatic login in the launcher.

It does not reveal whether the token existed, expired, was used, belonged to another server, or
whether the account exists. A failed token never reaches automatic account registration. Account
problems found after a valid token (inactive, banned) show the same messages as a password login.

Client limitation: after a rejected token the client stays in session mode ("Failed to Log In" with
Quit / Try Again, and Try Again resends the same, now useless, token). The player must restart the
client. Changing this would need a client or TRE change and is out of scope.

## Logging

- `Launcher token login accepted for account_id=N (ip=...)`
- `Launcher token login rejected (reason=malformed|not_claimable|invalid_account|account_not_found, ip=...)`
  (at most 20 per minute, with a count of suppressed entries)
- `Launcher token login is enabled but Core3.Login.LauncherTokenServerId is missing or invalid ...`
- `Launcher token login is enabled together with Core3.Login.EnableSessionId, which is not supported ...`
- `Launcher token login database operation failed; rejecting (fail closed).`
- `Launcher token login could not obtain secure random bytes; rejecting (fail closed).`

The token is never logged. On a database error the database layer logs the failing statement, which
contains the token **hash** (not reversible to the token, and the token is single-use). That
database-layer message is not rate-limited, and Core3's own messages above are.

## Legacy session login (`EnableSessionId`)

The legacy path is reached only with `Core3.Login.EnableSessionId = true`. It looks up the
password-field value in the `sessions` table, which `loginApprovedAccount` fills on every successful
login. Issues found in the existing code:

- **Reusable:** sessions are not consumed, and its query does not check `sessions.expires`.
- **Same format as launcher tokens:** session IDs are `Crypto::randomSalt<64>()`, which is 64
  lowercase hex characters, the launcher token format.
- **Not escaped:** its query inserts the password field without escaping.

So that the two cannot be mixed up:

- With launcher login enabled, empty-username requests never reach the legacy path.
- A game session ID sent as a launcher token is just an unknown hash and is rejected.
- If both settings are enabled, all launcher tokens are refused and an error is logged. A server must
  choose one.

Enabling `EnableSessionId` would still expose its own reusable username + session-ID login. That
existing behaviour is unchanged here and is the reason it must stay off.

## Cleanup

At most every 10 minutes, triggered by a token login and run asynchronously on the database queue:
`DELETE FROM launcher_login_tokens WHERE expires_at < UTC_TIMESTAMP() - INTERVAL 1 DAY LIMIT 1000`.
Records are kept for a day for auditing. Nothing runs inline with a login.

## Testing (Test Center only)

`tools/launcher_tokens/Issue-TestLauncherToken.ps1` is a development-only issuer. It generates a
token, inserts only its hash through a database command you supply, and starts the Test Center
client with it. Scenarios: `Valid`, `Expired`, `WrongServer`, `LongLifetime`, `Unknown`, `Malformed`,
and `-Clients 2` for two clients sharing one token.

## Rollback

**Immediate (preferred):**

1. Set `Core3.Login.EnableLauncherTokenLogin = false` (or remove it) in `config-local.lua`.
2. Restart Core3.
3. Verify a normal password login and a wrong-password rejection.
4. Leave the additive `launcher_login_tokens` table and schema version 1006 in place. With the
   feature off, the table is never queried.

**Previous binary only:** stop Core3, restore the preserved previous binary and configuration, and
start Core3. The previous binary runs on a 1006 database and ignores the table, so no database
change is needed.

**Full database rollback:** with Core3 stopped and the previous binary in place, run
`sql/updates/launcher_login_tokens_rollback.sql`. It drops the table **and** resets
`schema_version` to 1005. Dropping the table alone is not a complete rollback:

- A feature binary would not recreate the table at version 1006.
- A different future migration numbered 1006 would be skipped.

Restoring the pre-deployment backup is the last resort, because it also discards all game and
account changes made since the backup.
