# Rename Database File and Update All References
# Renames assistant.db to esp-assistant.db

$oldName = "assistant.db"
$newName = "esp-assistant.db"
$oldPath = "data\database\$oldName"
$newPath = "data\database\$newName"

Write-Host "`n" -NoNewline
Write-Host "ESP32 Assistant - Database Rename Tool" -ForegroundColor Cyan
Write-Host "=======================================" -ForegroundColor Cyan
Write-Host "`n"

# Check if old file exists
if (!(Test-Path $oldPath)) {
    Write-Host "✖ Old database not found: $oldPath" -ForegroundColor Red
    Write-Host "`nPossible reasons:" -ForegroundColor Yellow
    Write-Host "  1. Database already renamed" -ForegroundColor Yellow
    Write-Host "  2. Database not yet created (run: .\Seed-Database.ps1 -Init)" -ForegroundColor Yellow

    if (Test-Path $newPath) {
        Write-Host "`n✔ New database already exists: $newPath" -ForegroundColor Green
    }

    exit 0
}

# Check if file is locked
Write-Host "Checking if database is locked..." -ForegroundColor Cyan
try {
    $stream = [System.IO.File]::Open($oldPath, 'Open', 'ReadWrite', 'None')
    $stream.Close()
    Write-Host "✔ Database is not locked" -ForegroundColor Green
} catch {
    Write-Host "✖ Database is currently locked!" -ForegroundColor Red
    Write-Host "`nPlease:" -ForegroundColor Yellow
    Write-Host "  1. Close Database Client connection (right-click → Disconnect)" -ForegroundColor Yellow
    Write-Host "  2. Close any database tabs in Cursor" -ForegroundColor Yellow
    Write-Host "  3. Run this script again" -ForegroundColor Yellow
    Write-Host "`n"
    exit 1
}

# Rename the file
Write-Host "`nRenaming database..." -ForegroundColor Cyan
Write-Host "  From: $oldName" -ForegroundColor Yellow
Write-Host "  To:   $newName" -ForegroundColor Yellow
Write-Host "`n"

try {
    Rename-Item -Path $oldPath -NewName $newName -ErrorAction Stop
    Write-Host "✔ Database renamed successfully!" -ForegroundColor Green
} catch {
    Write-Host "✖ Failed to rename database: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}

# Update script references
Write-Host "`nUpdating script references..." -ForegroundColor Cyan

$filesToUpdate = @(
    "Seed-Database.ps1",
    "Update-User.ps1",
    "Setup-WiFi.ps1",
    "include\config\Config.h"
)

$updateCount = 0

foreach ($file in $filesToUpdate) {
    if (Test-Path $file) {
        $content = Get-Content $file -Raw
        if ($content -match [regex]::Escape($oldName)) {
            $newContent = $content -replace [regex]::Escape($oldName), $newName
            Set-Content $file $newContent -NoNewline
            Write-Host "  ✔ Updated: $file" -ForegroundColor Green
            $updateCount++
        }
    }
}

Write-Host "`n✔ Updated $updateCount file(s)" -ForegroundColor Green

Write-Host "`n"
Write-Host "═══════════════════════════════════════" -ForegroundColor Green
Write-Host "Database renamed successfully!" -ForegroundColor Green
Write-Host "═══════════════════════════════════════" -ForegroundColor Green
Write-Host "`n"
Write-Host "Next steps:" -ForegroundColor Cyan
Write-Host "  1. Reconnect in Database Client:" -ForegroundColor Yellow
Write-Host "     Right-click $newName → Open with Database Client" -ForegroundColor Yellow
Write-Host "`n  2. Update SD card filename when copying:" -ForegroundColor Yellow
Write-Host "     Copy-Item data\database\$newName E:\$newName" -ForegroundColor Yellow
Write-Host "`n"

