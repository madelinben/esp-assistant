# Link User to App in ESP32 Assistant Database
# Enables an app for a specific user

param(
    [Parameter(Mandatory=$true)]
    [int]$UserId,

    [Parameter(Mandatory=$true)]
    [string]$AppName,

    [int]$DisplayOrder = 0,
    [string]$DbPath = "data\database\esp-assistant.db"
)

function Write-Success { param($msg) Write-Host "✔ $msg" -ForegroundColor Green }
function Write-Error { param($msg) Write-Host "✖ $msg" -ForegroundColor Red }
function Write-Info { param($msg) Write-Host "ℹ $msg" -ForegroundColor Cyan }

# Check if database exists
if (!(Test-Path $DbPath)) {
    Write-Error "Database not found: $DbPath"
    Write-Info "Run: .\Seed-Database.ps1 -Init"
    exit 1
}

# Get app_id from app_name
$getAppIdQuery = "SELECT id, display_name FROM apps WHERE app_name = '$AppName'"
$appResult = python -c "import sqlite3; conn=sqlite3.connect('$DbPath'); cursor=conn.execute(`"$getAppIdQuery`"); row=cursor.fetchone(); print(f'{row[0]}|{row[1]}' if row else ''); conn.close()"

if ([string]::IsNullOrEmpty($appResult)) {
    Write-Error "App not found: $AppName"
    Write-Info "Available apps: spotify, slack, home_assistant, weather, calendar, settings"
    exit 1
}

$parts = $appResult -split '\|'
$appId = $parts[0]
$displayName = $parts[1]

Write-Info "Linking User ID $UserId to $displayName (ID: $appId)..."

# Check if link already exists
$checkQuery = "SELECT id, is_enabled FROM user_apps WHERE user_id = $UserId AND app_id = $appId"
$existingLink = python -c "import sqlite3; conn=sqlite3.connect('$DbPath'); cursor=conn.execute(`"$checkQuery`"); row=cursor.fetchone(); print(f'{row[0]}|{row[1]}' if row else ''); conn.close()"

if (![string]::IsNullOrEmpty($existingLink)) {
    $linkParts = $existingLink -split '\|'
    $linkId = $linkParts[0]
    $isEnabled = $linkParts[1]

    if ($isEnabled -eq "1") {
        Write-Info "Link already exists and is enabled"
        exit 0
    }

    # Update existing link to enable it
    Write-Info "Re-enabling existing link..."
    $updateQuery = "UPDATE user_apps SET is_enabled = 1, display_order = $DisplayOrder WHERE id = $linkId"
    python -c "import sqlite3; conn=sqlite3.connect('$DbPath'); conn.execute(`"$updateQuery`"); conn.commit(); conn.close()"
    Write-Success "App enabled for user!"
} else {
    # Create new link
    $timestamp = [int][double]::Parse((Get-Date -UFormat %s))
    $insertQuery = "INSERT INTO user_apps (user_id, app_id, is_enabled, display_order, added_at) VALUES ($UserId, $appId, 1, $DisplayOrder, $timestamp)"

    python -c "import sqlite3; conn=sqlite3.connect('$DbPath'); conn.execute(`"$insertQuery`"); conn.commit(); conn.close()"
    Write-Success "User linked to $displayName!"
}

# Show all user's apps
Write-Info "`nUser's enabled apps:"
$listQuery = "SELECT a.display_name, ua.display_order FROM user_apps ua JOIN apps a ON ua.app_id = a.id WHERE ua.user_id = $UserId AND ua.is_enabled = 1 ORDER BY ua.display_order"
python -c "import sqlite3; conn=sqlite3.connect('$DbPath'); cursor=conn.execute(`"$listQuery`"); [print(f'  • {row[0]} (order: {row[1]})') for row in cursor]; conn.close()"
