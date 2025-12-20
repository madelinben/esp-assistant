# ESP32 Assistant WiFi Configuration Tool
# Sets WiFi credentials in the database from .env file

param(
    [string]$SSID = "",
    [string]$Password = "",
    [string]$DbPath = "data\database\esp-assistant.db",
    [string]$EnvFile = ".env",
    [switch]$Help
)

function Write-Success { param($msg) Write-Host "✔ $msg" -ForegroundColor Green }
function Write-Error { param($msg) Write-Host "✖ $msg" -ForegroundColor Red }
function Write-Info { param($msg) Write-Host "ℹ $msg" -ForegroundColor Cyan }
function Write-Warning { param($msg) Write-Host "⚠ $msg" -ForegroundColor Yellow }

function Show-Help {
    Write-Host "`n"
    Write-Host "ESP32 Assistant WiFi Configuration Tool" -ForegroundColor Cyan
    Write-Host "=======================================" -ForegroundColor Cyan
    Write-Host "`n"
    Write-Host "Configure WiFi credentials for ESP32 device" -ForegroundColor Green
    Write-Host "`n"
    Write-Host "Usage:" -ForegroundColor Yellow
    Write-Host "  .\Setup-WiFi.ps1                              # Read from .env file"
    Write-Host "  .\Setup-WiFi.ps1 -SSID 'Network' -Password 'Pass'  # Override .env"
    Write-Host "`n"
    Write-Host "Environment File:" -ForegroundColor Yellow
    Write-Host "  Copy env.example to .env and set WIFI_SSID and WIFI_PASSWORD"
    Write-Host "`n"
}

function Load-EnvFile {
    param($path)

    if (!(Test-Path $path)) {
        return $null
    }

    $env = @{}
    Get-Content $path | ForEach-Object {
        if ($_ -match "^\s*([^#][^=]+)=(.*)$") {
            $key = $matches[1].Trim()
            $value = $matches[2].Trim()
            # Remove quotes if present
            if ($value -match "^[`"'](.*)['`"]$") {
                $value = $matches[1]
            }
            $env[$key] = $value
        }
    }
    return $env
}

if ($Help) {
    Show-Help
    exit 0
}

# Try to load from .env if parameters not provided
if ($SSID -eq "" -or $Password -eq "") {
    Write-Info "Loading configuration from $EnvFile..."

    if (!(Test-Path $EnvFile)) {
        Write-Error ".env file not found!"
        Write-Info "Copy env.example to .env and configure your WiFi credentials"
        Write-Info "  cp env.example .env"
        Write-Info "  # Edit .env with your values"
        exit 1
    }

    $envVars = Load-EnvFile $EnvFile

    if ($null -eq $envVars) {
        Write-Error "Failed to load .env file"
        exit 1
    }

    if ($SSID -eq "" -and $envVars.ContainsKey("WIFI_SSID")) {
        $SSID = $envVars["WIFI_SSID"]
    }

    if ($Password -eq "" -and $envVars.ContainsKey("WIFI_PASSWORD")) {
        $Password = $envVars["WIFI_PASSWORD"]
    }
}

if ($SSID -eq "" -or $Password -eq "") {
    Write-Error "WiFi SSID and password are required!"
    Write-Info "Set WIFI_SSID and WIFI_PASSWORD in your .env file"
    Write-Info "Or use: .\Setup-WiFi.ps1 -SSID 'YourNetwork' -Password 'your-password'"
    exit 1
}

Write-Info "Configuring WiFi settings..."
Write-Host ""
Write-Host "  SSID: $SSID" -ForegroundColor Yellow
Write-Host "  Password: " -NoNewline -ForegroundColor Yellow
Write-Host ("*" * $Password.Length) -ForegroundColor Yellow
Write-Host ""

# Encrypt password (Base64 placeholder - real encryption on device)
$passwordBase64 = [Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes($Password))

$pythonScript = @"
import sqlite3
import sys

try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    cursor = conn.cursor()

    # Update WiFi SSID
    cursor.execute('''
        INSERT OR REPLACE INTO device_settings (setting_category, setting_key, setting_value, setting_type, updated_at)
        VALUES ('network', 'wifi_ssid', ?, 'string', strftime('%s', 'now'))
    ''', ('$SSID',))

    # Update WiFi Password (encrypted)
    cursor.execute('''
        INSERT OR REPLACE INTO device_settings (setting_category, setting_key, setting_value, setting_type, updated_at)
        VALUES ('network', 'wifi_password', ?, 'string', strftime('%s', 'now'))
    ''', ('$passwordBase64',))

    conn.commit()
    conn.close()
    print('SUCCESS')
except Exception as e:
    print(f'ERROR: {e}', file=sys.stderr)
    sys.exit(1)
"@

$result = $pythonScript | python -

if ($LASTEXITCODE -eq 0) {
    Write-Success "WiFi credentials saved to database!"
    Write-Host ""
    Write-Info "Next steps:"
    Write-Host "  1. Copy database to SD card: Copy-Item data\database\esp-assistant.db E:\esp-assistant.db"
    Write-Host "  2. Upload firmware to ESP32: python -m platformio run -t upload"
    Write-Host "  3. Device will automatically connect on boot"
    Write-Host ""
} else {
    Write-Error "Failed to save WiFi credentials"
    exit 1
}
