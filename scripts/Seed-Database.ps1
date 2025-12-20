# ESP32 Assistant Database Seeding Tool (PowerShell)
# Works natively on Windows with Python + SQLite3

param(
    [switch]$Init,
    [switch]$ListUsers,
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
    [string]$SchemaPath = "data\schema.sql"
)

# Colors - Use Show- prefix to avoid conflicts with built-in cmdlets
function Show-Success { param($msg) Write-Host "[OK] $msg" -ForegroundColor Green }
function Show-Error { param($msg) Write-Host "[ERROR] $msg" -ForegroundColor Red }
function Show-Warning { param($msg) Write-Host "[WARN] $msg" -ForegroundColor Yellow }
function Show-Info { param($msg) Write-Host "[INFO] $msg" -ForegroundColor Cyan }

function Show-Help {
    Write-Host "`n" -NoNewline
    Write-Host "ESP32 Assistant Database Seeding Tool" -ForegroundColor Cyan
    Write-Host "====================================" -ForegroundColor Cyan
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

    Write-Host "Available Apps:" -ForegroundColor Yellow
    Write-Host "  • spotify        (keys: client_id, client_secret, access_token, refresh_token)"
    Write-Host "  • slack          (keys: bot_token, user_token, app_token, signing_secret)"
    Write-Host "  • home_assistant (keys: access_token, server_url)"
    Write-Host "  • weather        (keys: api_key)"
    Write-Host "  • calendar       (keys: api_key, access_token)"
    Write-Host "`n"
}

function Get-Timestamp {
    return [int][double]::Parse((Get-Date -UFormat %s))
}

function Get-Salt {
    $timestamp = Get-Date -Format "yyyyMMddHHmmss"
    $random = Get-Random
    return "$timestamp$random".GetHashCode().ToString("X")
}

function Get-Hash {
    param($input, $salt)
    $combined = "$input$salt"
    $md5 = [System.Security.Cryptography.MD5]::Create()
    $bytes = [System.Text.Encoding]::UTF8.GetBytes($combined)
    $hash = $md5.ComputeHash($bytes)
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
    $pinHash = Get-Hash $Pin $pinSalt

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
    $passwordHash = Get-Hash $Password $salt
    $pinSalt = ""
    $pinHash = ""

    # Handle optional PIN
    if ($Pin -ne "") {
        if ($Pin.Length -ne 4 -or $Pin -notmatch '^\d{4}$') {
            Show-Error "PIN must be exactly 4 digits!"
            return $false
        }
        $pinSalt = Get-Salt
        $pinHash = Get-Hash $Pin $pinSalt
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
    Write-Host "──────────────────────────────────────────────" -ForegroundColor Cyan

    foreach ($line in $result) {
        if ($line -match "^(\d+)\|(.+)\|(.+)\|(\d+)\|(\d+)$") {
            Write-Host "ID: $($matches[1])" -ForegroundColor Green
            Write-Host "  Username: $($matches[2])"
            Write-Host "  Display Name: $($matches[3])"
            $active = if ($matches[5] -eq "1") { "Yes" } else { "No" }
            Write-Host "  Active: $active"
            Write-Host "──────────────────────────────────────────────" -ForegroundColor Cyan
        }
    }
    Write-Host "`n"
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
