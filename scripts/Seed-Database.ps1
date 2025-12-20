# ESP32 Assistant Database Seeding Tool (PowerShell)
# Works natively on Windows with Python + SQLite3
# Reads security configuration from .env file

param(
    [switch]$Init,
    [switch]$ListUsers,
    [switch]$ImportEnv,
    [switch]$Help,
    [string]$User = "",
    [string]$Password = "",
    [string]$Pin = "",
    [string]$DisplayName = "",
    [int]$UserId = 0,
    [string]$App = "",
    [string]$Key = "",
    [string]$Value = "",
    [string]$Type = "api_token",
    [string]$DbPath = "data\database\esp-assistant.db",
    [string]$SchemaPath = "data\schema-embedded.sql",
    [string]$EnvPath = ".env"
)

# Colors - Use Show- prefix to avoid conflicts with built-in cmdlets
function Show-Success { param($msg) Write-Host "[OK] $msg" -ForegroundColor Green }
function Show-Error { param($msg) Write-Host "[ERROR] $msg" -ForegroundColor Red }
function Show-Warning { param($msg) Write-Host "[WARN] $msg" -ForegroundColor Yellow }
function Show-Info { param($msg) Write-Host "[INFO] $msg" -ForegroundColor Cyan }

# ============================================================
# Environment Configuration
# ============================================================
$script:HashAlgorithm = "SHA256"
$script:HashIterations = 1
$script:SaltLength = 8

function Load-EnvFile {
    param([string]$Path)

    if (!(Test-Path $Path)) {
        Show-Warning ".env file not found at $Path - using defaults"
        return
    }

    Show-Info "Loading configuration from $Path"

    Get-Content $Path | ForEach-Object {
        $line = $_.Trim()
        # Skip comments and empty lines
        if ($line -and !$line.StartsWith("#")) {
            $parts = $line -split "=", 2
            if ($parts.Count -eq 2) {
                $key = $parts[0].Trim()
                $value = $parts[1].Trim()

                switch ($key) {
                    "HASH_ALGORITHM" { $script:HashAlgorithm = $value }
                    "HASH_ITERATIONS" { $script:HashIterations = [int]$value }
                    "SALT_LENGTH" { $script:SaltLength = [int]$value }
                }
            }
        }
    }

    Show-Info "Hash Algorithm: $script:HashAlgorithm"
    Show-Info "Salt Length: $script:SaltLength bytes"
}

# Load .env file at startup
Load-EnvFile -Path $EnvPath

function Show-Help {
    Write-Host "`n" -NoNewline
    Write-Host "ESP32 Assistant Database Seeding Tool" -ForegroundColor Cyan
    Write-Host "====================================" -ForegroundColor Cyan
    Write-Host "`n"

    Write-Host "Configuration:" -ForegroundColor Yellow
    Write-Host "  Copy env.example to .env and configure security settings."
    Write-Host "  Hash settings MUST match ESP32 CryptoUtils for PIN validation!"
    Write-Host "`n"

    Write-Host "Initialize Database:" -ForegroundColor Green
    Write-Host "  .\Seed-Database.ps1 -Init"
    Write-Host "`n"

    Write-Host "Create User:" -ForegroundColor Green
    Write-Host "  .\Seed-Database.ps1 -User admin -Password SecurePass123"
    Write-Host "  .\Seed-Database.ps1 -User admin -Password pass123 -DisplayName 'Admin User'"
    Write-Host "  .\Seed-Database.ps1 -User admin -Password pass123 -Pin 1234"
    Write-Host "`n"

    Write-Host "Set User PIN:" -ForegroundColor Green
    Write-Host "  .\Seed-Database.ps1 -UserId 1 -Pin 1234"
    Write-Host "`n"

    Write-Host "Add App Credential:" -ForegroundColor Green
    Write-Host "  .\Seed-Database.ps1 -UserId 1 -App spotify -Key client_id -Value YOUR_CLIENT_ID"
    Write-Host "  .\Seed-Database.ps1 -UserId 1 -App slack -Key bot_token -Value xoxb-YOUR_TOKEN"
    Write-Host "`n"

    Write-Host "List Users:" -ForegroundColor Green
    Write-Host "  .\Seed-Database.ps1 -ListUsers"
    Write-Host "`n"

    Write-Host "Import All Credentials from .env:" -ForegroundColor Green
    Write-Host "  .\Seed-Database.ps1 -ImportEnv -UserId 1"
    Write-Host "  (Imports Spotify, Slack, Home Assistant, Weather, WiFi credentials)"
    Write-Host "`n"

    Write-Host "Available Apps:" -ForegroundColor Yellow
    Write-Host "  - spotify        (keys: client_id, client_secret, access_token, refresh_token)"
    Write-Host "  - slack          (keys: bot_token, user_token, app_token, signing_secret)"
    Write-Host "  - home_assistant (keys: access_token, server_url)"
    Write-Host "  - weather        (keys: api_key)"
    Write-Host "  - calendar       (keys: api_key, access_token)"
    Write-Host "`n"

    Write-Host "Security Settings (from .env):" -ForegroundColor Yellow
    Write-Host "  HASH_ALGORITHM  = SHA256 (must match ESP32)"
    Write-Host "  SALT_LENGTH     = 8 bytes"
    Write-Host "`n"
}

function Get-Timestamp {
    return [int][double]::Parse((Get-Date -UFormat %s))
}

function Get-Salt {
    # Generate cryptographically random salt
    $bytes = New-Object byte[] $script:SaltLength
    $rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()
    $rng.GetBytes($bytes)
    # Convert to hex string (uppercase to match ESP32)
    return [BitConverter]::ToString($bytes).Replace("-", "")
}

function Get-Hash {
    param([string]$Data, [string]$Salt)
    # MUST match ESP32 CryptoUtils::hashWithSalt()
    # Note: Do NOT use $input as parameter name - it's a reserved PowerShell variable!
    $combined = "$Data$Salt"
    $bytes = [System.Text.Encoding]::UTF8.GetBytes($combined)

    switch ($script:HashAlgorithm) {
        "SHA256" {
            $hasher = [System.Security.Cryptography.SHA256]::Create()
        }
        "SHA512" {
            $hasher = [System.Security.Cryptography.SHA512]::Create()
        }
        "MD5" {
            $hasher = [System.Security.Cryptography.MD5]::Create()
        }
        default {
            $hasher = [System.Security.Cryptography.SHA256]::Create()
        }
    }

    $hash = $hasher.ComputeHash($bytes)
    return [BitConverter]::ToString($hash).Replace("-", "").ToLower()
}

function Get-Base64 {
    param($input)
    $bytes = [System.Text.Encoding]::UTF8.GetBytes($input)
    return [Convert]::ToBase64String($bytes)
}

function Get-IV {
    $random = -join ((0..31) | ForEach-Object { "{0:X}" -f (Get-Random -Maximum 16) })
    return $random.ToLower()
}

function Initialize-Database {
    Show-Info "Initializing database: $DbPath"

    # Create directory
    $dir = Split-Path $DbPath
    if (!(Test-Path $dir)) {
        New-Item -ItemType Directory -Path $dir -Force | Out-Null
    }

    # Check if schema exists
    if (!(Test-Path $SchemaPath)) {
        Show-Error "Schema file not found: $SchemaPath"
        return $false
    }

    # Read schema
    $schema = Get-Content $SchemaPath -Raw

    # Execute with Python SQLite3
    $pythonScript = @"
import sqlite3
import sys

try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    conn.executescript('''$schema''')
    conn.close()
    print('SUCCESS')
except Exception as e:
    print(f'ERROR: {e}', file=sys.stderr)
    sys.exit(1)
"@

    $result = $pythonScript | python -

    if ($LASTEXITCODE -eq 0) {
        Show-Success "Database initialized successfully!"
        return $true
    } else {
        Show-Error "Failed to initialize database"
        return $false
    }
}

function Set-UserPin {
    if ($UserId -le 0 -or $Pin -eq "") {
        Show-Error "UserId and Pin are required!"
        return $false
    }

    if ($Pin.Length -ne 4 -or $Pin -notmatch '^\d{4}$') {
        Show-Error "PIN must be exactly 4 digits!"
        return $false
    }

    Show-Info "Setting PIN for user ID: $UserId"

    $pinSalt = Get-Salt
    $pinHash = Get-Hash -Data $Pin -Salt $pinSalt

    $pythonScript = @"
import sqlite3
import sys

try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    cursor = conn.cursor()

    # Update PIN
    cursor.execute('''
        UPDATE users SET pin_hash=?, pin_salt=? WHERE id=?
    ''', ('$pinHash', '$pinSalt', $UserId))

    if cursor.rowcount == 0:
        print('ERROR: User not found', file=sys.stderr)
        sys.exit(1)

    conn.commit()
    conn.close()
    print('SUCCESS')
except Exception as e:
    print(f'ERROR: {e}', file=sys.stderr)
    sys.exit(1)
"@

    $result = $pythonScript | python -

    if ($LASTEXITCODE -eq 0) {
        Show-Success "PIN set successfully for user $UserId"
        return $true
    } else {
        Show-Error "Failed to set PIN"
        return $false
    }
}

function New-User {
    if ($User -eq "" -or $Password -eq "") {
        Show-Error "Username and password are required!"
        return $false
    }

    Show-Info "Creating user: $User"

    $salt = Get-Salt
    $passwordHash = Get-Hash -Data $Password -Salt $salt
    $pinSalt = ""
    $pinHash = ""

    # Handle optional PIN
    if ($Pin -ne "") {
        if ($Pin.Length -ne 4 -or $Pin -notmatch '^\d{4}$') {
            Show-Error "PIN must be exactly 4 digits!"
            return $false
        }
        $pinSalt = Get-Salt
        $pinHash = Get-Hash -Data $Pin -Salt $pinSalt
        Show-Info "PIN will be set for this user"
    }

    $display = if ($DisplayName -eq "") { $User } else { $DisplayName }
    $timestamp = Get-Timestamp

    $pythonScript = @"
import sqlite3
import sys

try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    cursor = conn.cursor()

    # Insert user with PIN fields
    cursor.execute('''
        INSERT INTO users (username, password_hash, password_salt, pin_hash, pin_salt, display_name, created_at, is_active)
        VALUES (?, ?, ?, ?, ?, ?, ?, 1)
    ''', ('$User', '$passwordHash', '$salt', '$pinHash' if '$pinHash' else None, '$pinSalt' if '$pinSalt' else None, '$display', $timestamp))

    user_id = cursor.lastrowid

    # Enable settings app
    cursor.execute('''
        INSERT INTO user_apps (user_id, app_id, is_enabled, display_order, added_at)
        VALUES (?, (SELECT id FROM apps WHERE app_name='settings'), 1, 0, ?)
    ''', (user_id, $timestamp))

    conn.commit()
    conn.close()

    print(f'SUCCESS:{user_id}')
except sqlite3.IntegrityError:
    print('ERROR: User already exists', file=sys.stderr)
    sys.exit(1)
except Exception as e:
    print(f'ERROR: {e}', file=sys.stderr)
    sys.exit(1)
"@

    $result = $pythonScript | python -

    if ($LASTEXITCODE -eq 0) {
        $userId = $result.Split(':')[1]
        Show-Success "User created successfully!"
        Show-Info "User ID: $userId"
        Show-Info "Username: $User"
        return $true
    } else {
        Show-Error "Failed to create user"
        return $false
    }
}

function Add-AppCredential {
    if ($UserId -le 0 -or $App -eq "" -or $Key -eq "" -or $Value -eq "") {
        Show-Error "UserId, App, Key, and Value are required!"
        return $false
    }

    Show-Info "Adding $Key for $App"

    $encrypted = Get-Base64 $Value
    $iv = Get-IV
    $timestamp = Get-Timestamp

    $pythonScript = @"
import sqlite3
import sys

try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    cursor = conn.cursor()

    # Get app ID
    cursor.execute('SELECT id FROM apps WHERE app_name=?', ('$App',))
    row = cursor.fetchone()
    if not row:
        print('ERROR: App not found: $App', file=sys.stderr)
        sys.exit(1)

    app_id = row[0]

    # Insert or replace credential
    cursor.execute('''
        INSERT OR REPLACE INTO app_credentials
        (user_id, app_id, credential_type, credential_key, credential_value, encryption_iv, created_at, updated_at)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?)
    ''', ($UserId, app_id, '$Type', '$Key', '$encrypted', '$iv', $timestamp, $timestamp))

    # Enable app for user
    cursor.execute('''
        INSERT OR IGNORE INTO user_apps (user_id, app_id, is_enabled, display_order, added_at)
        VALUES (?, ?, 1, (SELECT COALESCE(MAX(display_order), 0) + 1 FROM user_apps WHERE user_id=?), ?)
    ''', ($UserId, app_id, $UserId, $timestamp))

    conn.commit()
    conn.close()
    print('SUCCESS')
except Exception as e:
    print(f'ERROR: {e}', file=sys.stderr)
    sys.exit(1)
"@

    $result = $pythonScript | python -

    if ($LASTEXITCODE -eq 0) {
        Show-Success "Credential added successfully!"
        return $true
    } else {
        Show-Error "Failed to add credential"
        return $false
    }
}

function Show-Users {
    $pythonScript = @"
import sqlite3

try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    cursor = conn.cursor()

    cursor.execute('SELECT id, username, display_name, created_at, is_active FROM users')
    users = cursor.fetchall()

    if not users:
        print('NONE')
    else:
        for user in users:
            print(f'{user[0]}|{user[1]}|{user[2]}|{user[3]}|{user[4]}')

    conn.close()
except Exception as e:
    print(f'ERROR: {e}', file=sys.stderr)
"@

    $result = $pythonScript | python -

    if ($result -eq "NONE") {
        Show-Warning "No users found. Create one with: -User <username> -Password <password>"
        return
    }

    Write-Host "`n"
    Write-Host "Users in database:" -ForegroundColor Cyan
    Write-Host "----------------------------------------------" -ForegroundColor Cyan

    foreach ($line in $result) {
        if ($line -match "^(\d+)\|(.+)\|(.+)\|(\d+)\|(\d+)$") {
            Write-Host "ID: $($matches[1])" -ForegroundColor Green
            Write-Host "  Username: $($matches[2])"
            Write-Host "  Display Name: $($matches[3])"
            $active = if ($matches[5] -eq "1") { "Yes" } else { "No" }
            Write-Host "  Active: $active"
            Write-Host "----------------------------------------------" -ForegroundColor Cyan
        }
    }
    Write-Host "`n"
}

function Import-EnvCredentials {
    if (!(Test-Path $EnvPath)) {
        Show-Error ".env file not found at $EnvPath"
        return $false
    }

    Show-Info "Importing credentials from $EnvPath..."

    # Parse .env file
    $envVars = @{}
    Get-Content $EnvPath | ForEach-Object {
        $line = $_.Trim()
        if ($line -and !$line.StartsWith("#")) {
            $parts = $line -split "=", 2
            if ($parts.Count -eq 2) {
                $envVars[$parts[0].Trim()] = $parts[1].Trim()
            }
        }
    }

    # Check if user exists
    if ($UserId -le 0) {
        Show-Error "Please specify -UserId for importing credentials"
        return $false
    }

    $imported = 0

    # Import Spotify credentials
    if ($envVars["SPOTIFY_CLIENT_ID"]) {
        Add-AppCredentialDirect $UserId "spotify" "client_id" $envVars["SPOTIFY_CLIENT_ID"]
        $imported++
    }
    if ($envVars["SPOTIFY_CLIENT_SECRET"]) {
        Add-AppCredentialDirect $UserId "spotify" "client_secret" $envVars["SPOTIFY_CLIENT_SECRET"]
        $imported++
    }
    if ($envVars["SPOTIFY_REFRESH_TOKEN"]) {
        Add-AppCredentialDirect $UserId "spotify" "refresh_token" $envVars["SPOTIFY_REFRESH_TOKEN"]
        $imported++
    }

    # Import Slack credentials
    if ($envVars["SLACK_BOT_TOKEN"]) {
        Add-AppCredentialDirect $UserId "slack" "bot_token" $envVars["SLACK_BOT_TOKEN"]
        $imported++
    }
    if ($envVars["SLACK_SIGNING_SECRET"]) {
        Add-AppCredentialDirect $UserId "slack" "signing_secret" $envVars["SLACK_SIGNING_SECRET"]
        $imported++
    }

    # Import Home Assistant credentials
    if ($envVars["HOME_ASSISTANT_URL"]) {
        Add-AppSettingDirect $UserId "ha_server_url" $envVars["HOME_ASSISTANT_URL"]
        $imported++
    }
    if ($envVars["HOME_ASSISTANT_TOKEN"]) {
        Add-AppCredentialDirect $UserId "home_assistant" "access_token" $envVars["HOME_ASSISTANT_TOKEN"]
        $imported++
    }

    # Import Weather credentials
    if ($envVars["WEATHER_API_KEY"]) {
        Add-AppCredentialDirect $UserId "weather" "api_key" $envVars["WEATHER_API_KEY"]
        $imported++
    }
    if ($envVars["WEATHER_LOCATION"]) {
        Add-AppSettingDirect $UserId "weather_location" $envVars["WEATHER_LOCATION"]
        $imported++
    }

    # Import WiFi credentials
    if ($envVars["WIFI_SSID"]) {
        Add-AppSettingDirect $UserId "wifi_ssid" $envVars["WIFI_SSID"]
        $imported++
    }
    if ($envVars["WIFI_PASSWORD"]) {
        Add-AppCredentialDirect $UserId "wifi" "password" $envVars["WIFI_PASSWORD"]
        $imported++
    }

    Show-Success "Imported $imported credentials from .env"
    return $true
}

function Add-AppCredentialDirect {
    param($userId, $appName, $keyName, $value)

    $encrypted = Get-Base64 $value
    $iv = Get-IV
    $timestamp = Get-Timestamp

    $pythonScript = @"
import sqlite3
try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    cursor = conn.cursor()
    cursor.execute('SELECT id FROM apps WHERE app_name=?', ('$appName',))
    row = cursor.fetchone()
    if not row:
        print('App not found: $appName')
    else:
        app_id = row[0]
        cursor.execute('''
            INSERT OR REPLACE INTO app_credentials
            (user_id, app_id, credential_type, credential_key, credential_value, encryption_iv, created_at, updated_at)
            VALUES (?, ?, 'api_token', ?, ?, ?, ?, ?)
        ''', ($userId, app_id, '$keyName', '$encrypted', '$iv', $timestamp, $timestamp))
        conn.commit()
        print('OK')
    conn.close()
except Exception as e:
    print(f'ERROR: {e}')
"@
    $pythonScript | python - | Out-Null
    Show-Info "  $appName.$keyName imported"
}

function Add-AppSettingDirect {
    param($userId, $keyName, $value)

    $timestamp = Get-Timestamp

    $pythonScript = @"
import sqlite3
try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    cursor = conn.cursor()
    cursor.execute('''
        INSERT OR REPLACE INTO user_settings (user_id, setting_key, setting_value, updated_at)
        VALUES (?, ?, ?, ?)
    ''', ($userId, '$keyName', '$value', $timestamp))
    conn.commit()
    conn.close()
    print('OK')
except Exception as e:
    print(f'ERROR: {e}')
"@
    $pythonScript | python - | Out-Null
    Show-Info "  setting.$keyName imported"
}

# Main execution
if ($Help -or $PSBoundParameters.Count -eq 0) {
    Show-Help
    exit 0
}

if ($Init) {
    Initialize-Database
    exit 0
}

if ($ImportEnv) {
    Import-EnvCredentials
    exit 0
}

if ($User -ne "" -and $Password -ne "") {
    New-User
    exit 0
}

# Set PIN for existing user
if ($UserId -gt 0 -and $Pin -ne "" -and $App -eq "") {
    Set-UserPin
    exit 0
}

if ($UserId -gt 0 -and $App -ne "") {
    Add-AppCredential
    exit 0
}

if ($ListUsers) {
    Show-Users
    exit 0
}

Show-Error "Invalid arguments. Use -Help for usage information."
exit 1
