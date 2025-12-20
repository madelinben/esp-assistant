# ESP32 Assistant User Update Tool
# Updates user information in the database

param(
    [string]$Username = "",
    [int]$UserId = 0,
    [string]$DisplayName = "",
    [string]$NewPassword = "",
    [string]$DbPath = "data\database\esp-assistant.db",
    [switch]$Help
)

# Define output functions first
function Write-SuccessMsg { param($msg) Write-Host "✔ $msg" -ForegroundColor Green }
function Write-ErrorMsg { param($msg) Write-Host "✖ $msg" -ForegroundColor Red }
function Write-InfoMsg { param($msg) Write-Host "ℹ $msg" -ForegroundColor Cyan }

function Show-Help {
    Write-Host "`n"
    Write-Host "ESP32 Assistant User Update Tool" -ForegroundColor Cyan
    Write-Host "================================" -ForegroundColor Cyan
    Write-Host "`n"
    Write-Host "Update user information" -ForegroundColor Green
    Write-Host "`n"
    Write-Host "Usage:" -ForegroundColor Yellow
    Write-Host "  .\Update-User.ps1 -Username admin -DisplayName 'Ben'"
    Write-Host "  .\Update-User.ps1 -UserId 1 -DisplayName 'Ben'"
    Write-Host "  .\Update-User.ps1 -Username admin -NewPassword 'NewPass123'"
    Write-Host "`n"
    Write-Host "Examples:" -ForegroundColor Yellow
    Write-Host "  .\Update-User.ps1 -Username admin -DisplayName 'Ben Madelin'"
    Write-Host "  .\Update-User.ps1 -UserId 1 -DisplayName 'Ben'"
    Write-Host "`n"
}

if ($Help) {
    Show-Help
    exit 0
}

if ($Username -eq "" -and $UserId -eq 0) {
    Write-ErrorMsg "Either Username or UserId is required!"
    Write-InfoMsg "Usage: .\Update-User.ps1 -Username admin -DisplayName 'Ben'"
    exit 1
}

if ($DisplayName -eq "" -and $NewPassword -eq "") {
    Write-ErrorMsg "Either DisplayName or NewPassword must be specified!"
    Write-InfoMsg "Usage: .\Update-User.ps1 -Username admin -DisplayName 'Ben'"
    exit 1
}

if ($DisplayName -ne "") {
    Write-InfoMsg "Updating display name to: $DisplayName"

    # Use parameterized queries - safer and no quote escaping issues
    if ($Username -ne "") {
        $pythonScript = @"
import sqlite3
import sys

try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    cursor = conn.cursor()

    cursor.execute('UPDATE users SET display_name=? WHERE username=?', ('$DisplayName', '$Username'))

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
    } else {
        $pythonScript = @"
import sqlite3
import sys

try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    cursor = conn.cursor()

    cursor.execute('UPDATE users SET display_name=? WHERE id=?', ('$DisplayName', $UserId))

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
    }

    $result = $pythonScript | python -

    if ($LASTEXITCODE -eq 0) {
        Write-SuccessMsg "Display name updated to: $DisplayName"
    } else {
        Write-ErrorMsg "Failed to update display name"
        exit 1
    }
}

if ($NewPassword -ne "") {
    Write-InfoMsg "Updating password..."

    # Generate new salt and hash
    $salt = (Get-Date -Format "yyyyMMddHHmmss") + (Get-Random)
    $salt = [System.BitConverter]::ToString([System.Security.Cryptography.MD5]::Create().ComputeHash([System.Text.Encoding]::UTF8.GetBytes($salt))).Replace("-", "").ToLower()

    $combined = $NewPassword + $salt
    $passwordHash = [System.BitConverter]::ToString([System.Security.Cryptography.MD5]::Create().ComputeHash([System.Text.Encoding]::UTF8.GetBytes($combined))).Replace("-", "").ToLower()

    $pythonScript = @"
import sqlite3
import sys

try:
    conn = sqlite3.connect('$($DbPath.Replace('\', '/'))')
    cursor = conn.cursor()

    cursor.execute('UPDATE users SET password_hash=?, password_salt=? WHERE $whereClause', ('$passwordHash', '$salt'))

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
        Write-SuccessMsg "Password updated successfully"
    } else {
        Write-ErrorMsg "Failed to update password"
        exit 1
    }
}

Write-Host ""
Write-InfoMsg "User updated successfully!"
