<#
.SYNOPSIS
  DEVELOPMENT / TEST CENTER ONLY. Issues one launcher login token and starts the SWG client with it.

.DESCRIPTION
  Phase 2 validation tool for Core3 launcher token login. Not for production use; the production
  issuer is the HTTPS launcher authentication API (Phase 3).

  - Generates a 256-bit token with the OS cryptographic RNG (64 lowercase hex characters).
  - Sends only SHA-256(token) to the database, as SQL on the database command's stdin.
  - Never writes the token to disk, logs or the console. It exists only in this process and in the
    game client's command line (single-use, expires in seconds).
  - Starts the client with the verified syntax:
      SWGEmu.exe -- -s ClientGame autoConnectToLoginServer=1 autoConnectToGameServer=0 -s Station sessionId=<token>

.PARAMETER Username
  Core3 account the token is bound to (use a disposable Test Center account).

.PARAMETER ServerId
  Must equal Core3.Login.LauncherTokenServerId on the target server (e.g. "testcenter").

.PARAMETER DbCommand
  PowerShell snippet that pipes $input (the SQL text) into a client for the target swgemu database:
    '$input | ssh testcenter "mysql swgemu"'
    '$input | wsl -d Ubuntu-24.04 -- docker exec -i docker-db-1 sh -c ''mariadb -u"$MYSQL_USER" -p"$MYSQL_PASSWORD" "$MYSQL_DATABASE"'''
  It receives only the token hash, never the token. Database credentials stay with that client.

.PARAMETER Scenario
  Valid (default) or one of the negative test cases:
    Expired       expires_at already in the past
    WrongServer   server_id = <ServerId>-other
    LongLifetime  expires_at - created_at = 3600 s (exceeds LauncherTokenMaxLifetime)
    Unknown       nothing is inserted (token unknown to the server)
    Malformed     uppercase token sent; nothing is inserted

.PARAMETER Clients
  Number of clients to start with the SAME token at the same time (concurrency test). Default 1.

.EXAMPLE
  .\Issue-TestLauncherToken.ps1 -Username tc_disposable -ServerId testcenter -DbCommand '$input | ssh testcenter "mysql swgemu"'
#>
param(
  [Parameter(Mandatory)] [ValidatePattern('^[A-Za-z0-9_.-]{1,32}$')] [string]$Username,
  [Parameter(Mandatory)] [ValidatePattern('^[a-z0-9_-]{1,32}$')] [string]$ServerId,
  [Parameter(Mandatory)] [string]$DbCommand,
  [ValidateRange(5, 300)] [int]$LifetimeSeconds = 120,
  [ValidateSet('Valid', 'Expired', 'WrongServer', 'LongLifetime', 'Unknown', 'Malformed')] [string]$Scenario = 'Valid',
  [ValidateRange(1, 4)] [int]$Clients = 1,
  [string]$ClientDir = 'C:\BellumGeroTest',
  [switch]$NoLaunch
)
$ErrorActionPreference = 'Stop'

if ($ClientDir -notmatch 'Test') {
  throw "Refusing to run: ClientDir '$ClientDir' does not look like a Test Center install."
}

# 1. Token (32 random bytes -> 64 lowercase hex) and its SHA-256 (hex of the token's ASCII bytes).
$bytes = New-Object byte[] 32
[System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($bytes)
$token = -join ($bytes | ForEach-Object { $_.ToString('x2') })
[Array]::Clear($bytes, 0, $bytes.Length)
$sha = [System.Security.Cryptography.SHA256]::Create()
$hash = -join ($sha.ComputeHash([Text.Encoding]::ASCII.GetBytes($token)) | ForEach-Object { $_.ToString('x2') })

# 2. Insert the hash (never the token) for the scenario.
$server = $ServerId; $created = 'UTC_TIMESTAMP()'; $expires = "UTC_TIMESTAMP() + INTERVAL $LifetimeSeconds SECOND"
switch ($Scenario) {
  'Expired'      { $created = 'UTC_TIMESTAMP() - INTERVAL 200 SECOND'; $expires = 'UTC_TIMESTAMP() - INTERVAL 80 SECOND' }
  'WrongServer'  { $server = "$ServerId-other".Substring(0, [Math]::Min(32, "$ServerId-other".Length)) }
  'LongLifetime' { $expires = 'UTC_TIMESTAMP() + INTERVAL 3600 SECOND' }
}
if ($Scenario -notin 'Unknown', 'Malformed') {
  $sql = "INSERT INTO launcher_login_tokens (account_id, token_hash, server_id, created_at, expires_at) " +
         "SELECT account_id, '$hash', '$server', $created, $expires FROM accounts WHERE username = '$Username' LIMIT 1; " +
         "SELECT ROW_COUNT() AS inserted;"
  $out = $sql | & ([scriptblock]::Create($DbCommand)) 2>&1 | Out-String
  if ($out -notmatch '(?m)^\s*1\s*$') { throw "Token insert did not report 1 row (account missing or DB error). Output:`n$out" }
  Write-Host "[$Scenario] token record inserted for '$Username' (server_id=$server, lifetime=${LifetimeSeconds}s). Token not shown."
} else {
  Write-Host "[$Scenario] no token record inserted."
}
$hash = $null

if ($Scenario -eq 'Malformed') { $token = $token.ToUpperInvariant() }

# 3. Launch client(s) with the token. The token is visible only in the client's command line.
if (-not $NoLaunch) {
  $exe = Join-Path $ClientDir 'SWGEmu.exe'
  $clientArgs = "-- -s ClientGame autoConnectToLoginServer=1 autoConnectToGameServer=0 -s Station sessionId=$token"
  $procs = 1..$Clients | ForEach-Object { Start-Process -FilePath $exe -WorkingDirectory $ClientDir -ArgumentList $clientArgs -PassThru }
  Write-Host "[$Scenario] started client pid(s): $(($procs | ForEach-Object Id) -join ', ')"
  $clientArgs = $null
}
$token = $null
