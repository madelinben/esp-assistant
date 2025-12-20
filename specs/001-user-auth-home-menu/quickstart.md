# Quickstart: User Authentication & Home Menu

**Feature**: 001-user-auth-home-menu  
**Date**: 2025-12-20

## Prerequisites

Before implementing this feature, ensure:

1. ✅ Display driver working (health check passes)
2. ✅ Touch controller initialized (CST816 responding)
3. ✅ Database on SD card with user data
4. ✅ User has PIN configured in database

## Setup Steps

### 1. Configure User PIN

Run the seed script to add a PIN for an existing user:

```powershell
# Windows PowerShell
.\scripts\Seed-Database.ps1 -UserId 1 -App settings -Key pin -Value "1234"
```

Or manually in SQLite:

```sql
-- Generate hash externally, then:
UPDATE users 
SET pin_hash = 'your_generated_hash', 
    pin_salt = 'your_salt' 
WHERE id = 1;
```

### 2. Copy Assets to SD Card

Ensure fallback icons are on the SD card:

```bash
# Copy all app icons
cp data/assets/icons/apps/*.svg /sdcard/assets/icons/apps/

# Verify fallbacks exist
ls /sdcard/assets/icons/apps/user-fallback.svg
ls /sdcard/assets/icons/apps/app-fallback.svg
```

### 3. Build and Flash

```bash
# Build firmware
python3 -m platformio run

# Flash to device (hold BOOT + RESET to enter bootloader)
python3 -m platformio run --target upload

# Monitor output
python3 -m platformio device monitor --baud 115200
```

## Expected Behavior

### Boot Sequence

1. Device powers on
2. Display health check runs (RED → GREEN → BLUE → WHITE → BLACK)
3. Login screen appears with user profile and name
4. Serial output shows:
   ```
   [BOOT] Display health check PASSED
   [UI] Loading Login Screen...
   [UI] User: admin (ID: 1)
   ```

### Authentication Flow

1. Tap user profile image
2. PIN entry view appears with number pad
3. Enter 4-digit PIN (e.g., 1234)
4. On correct PIN: Home menu loads
5. On wrong PIN: Error shake, retry allowed

### Home Menu Navigation

1. See center app with surrounding apps in hexagonal pattern
2. Tap any app icon to open that app
3. Drag to scroll/pan the grid
4. App view opens with navigation back to home

## Troubleshooting

### Login Screen Not Appearing

- Check serial output for boot errors
- Verify database exists on SD card: `/db/esp-assistant.db`
- Confirm at least one user exists: `SELECT * FROM users;`

### PIN Entry Not Responding

- Verify touch controller initialized (I2C address 0x15)
- Check touch events in serial: `[Touch] TAP at (x, y)`

### Wrong PIN Always Fails

- Verify PIN hash in database matches expected value
- Check salt is stored correctly
- Test hash generation manually

### Home Menu Icons Missing

- Verify SVG files exist in `/assets/icons/apps/`
- Check for fallback icons: `user-fallback.svg`, `app-fallback.svg`
- Look for asset loading errors in serial output

## Key Files to Modify

| File | Purpose |
|------|---------|
| `src/main.cpp` | Add LoginView initialization after health check |
| `include/views/pages/LoginView.h` | Login screen header |
| `src/views/pages/LoginView.cpp` | Login screen implementation |
| `include/views/pages/PinEntryView.h` | PIN entry header |
| `src/views/pages/PinEntryView.cpp` | PIN entry implementation |
| `include/views/pages/HomeMenuView.h` | Home menu header |
| `src/views/pages/HomeMenuView.cpp` | Home menu implementation |
| `include/controllers/AuthController.h` | Auth controller header |
| `src/controllers/AuthController.cpp` | Auth controller implementation |
| `include/services/AuthService.h` | Add PIN validation methods |
| `src/services/AuthService.cpp` | Implement PIN validation |

## Validation Checklist

- [ ] Health check completes successfully
- [ ] Login screen shows user profile image
- [ ] Login screen shows user display name
- [ ] Tapping profile opens PIN entry
- [ ] Number pad buttons are responsive
- [ ] 4 dots show PIN progress
- [ ] Correct PIN navigates to home menu
- [ ] Wrong PIN shows error, allows retry
- [ ] Home menu shows apps in hexagonal grid
- [ ] Tapping app navigates to app view
- [ ] Dragging pans the grid smoothly
- [ ] Navigation back to home works

