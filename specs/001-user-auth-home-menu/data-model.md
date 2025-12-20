# Data Model: User Authentication & Home Menu

**Feature**: 001-user-auth-home-menu  
**Date**: 2025-12-20

## Entities

### User (Updated)

Extends existing `User` model with PIN authentication fields.

| Field | Type | Description | Validation |
|-------|------|-------------|------------|
| id | int | Primary key | Auto-increment |
| username | string | Unique login name | Required, unique, 3-32 chars |
| password_hash | string | PBKDF2 hashed password | Required |
| password_salt | string | Salt for password | Required |
| **pin_hash** | string | PBKDF2 hashed 4-digit PIN | Optional (nullable) |
| **pin_salt** | string | Salt for PIN | Optional (nullable) |
| display_name | string | Name shown on login screen | Optional |
| profile_image_path | string | Path to profile JPEG | Optional |
| created_at | int | Unix timestamp | Required |
| last_login | int | Unix timestamp | Optional |
| is_active | bool | Account status | Default true |
| preferences | string | JSON preferences | Optional |

**Relationships**:
- Has many `UserApp` (enabled apps)
- Has many `AppCredential` (API tokens)
- Has one `UserSession` (runtime only, not persisted)

---

### App (Existing)

No changes to existing model.

| Field | Type | Description |
|-------|------|-------------|
| id | int | Primary key |
| app_name | string | Internal name (e.g., "spotify") |
| display_name | string | UI name (e.g., "Spotify") |
| description | string | App description |
| icon_path | string | Path to SVG icon |
| is_system_app | bool | System vs user app |
| created_at | int | Unix timestamp |

**Relationships**:
- Has many `UserApp` (user subscriptions)

---

### UserSession (New - Runtime Only)

Tracks authentication state in memory (not persisted to database).

| Field | Type | Description |
|-------|------|-------------|
| user_id | int | Authenticated user ID |
| is_authenticated | bool | Current auth state |
| authenticated_at | int | Unix timestamp of last auth |
| failed_attempts | int | Consecutive wrong PINs |
| locked_until | int | Lockout expiry timestamp (0 = not locked) |

**Validation Rules**:
- `failed_attempts` >= 3 triggers lockout
- Lockout duration: 30 seconds per failed attempt over 3
- Session expires after configurable inactivity timeout

---

### NavigationState (New - Runtime Only)

Tracks view navigation stack in memory.

| Field | Type | Description |
|-------|------|-------------|
| view_stack | PageView*[] | Stack of active views |
| current_index | int | Index of current view |
| home_view | PageView* | Reference to home menu |

**Operations**:
- `push(view)`: Add view to stack, call onEnter()
- `pop()`: Remove top view, call onExit(), call onEnter() on new top
- `popToRoot()`: Clear stack except home, return to home menu

---

### HomeMenuState (New - Runtime Only)

Tracks home menu grid state.

| Field | Type | Description |
|-------|------|-------------|
| apps | App[] | List of user's enabled apps |
| center_index | int | Index of app at center |
| scroll_offset | float | Current drag offset (pixels) |
| is_dragging | bool | Currently being dragged |
| cached_icons | map<string, uint16_t*> | Pre-rendered icon bitmaps |

---

## State Transitions

### Authentication Flow

```
[Boot] 
   ↓
[Health Check] → Pass → [Login Screen]
   ↓ Fail               ↓ Tap profile
[Error Screen]       [PIN Entry]
                        ↓ Enter 4 digits
                     [Validate PIN]
                        ↓ Correct        ↓ Wrong (< 3 attempts)
                     [Home Menu]      [Shake + Retry]
                                         ↓ Wrong (≥ 3 attempts)
                                      [Lockout Screen]
                                         ↓ Timeout expires
                                      [PIN Entry]
```

### Navigation Flow

```
[Home Menu]
   ↓ Tap app icon
[App View (pushed)]
   ↓ Back gesture or button
[Home Menu (popped)]
   ↓ Inactivity timeout
[Login Screen]
```

---

## Database Schema Changes

Already applied in `data/schema.sql`:

```sql
-- Added to users table:
pin_hash TEXT,    -- Hashed 4-digit PIN for quick login
pin_salt TEXT,    -- Salt for PIN hashing
```

---

## Icon Asset Paths

| Asset | Path | Format |
|-------|------|--------|
| User fallback | `data/assets/icons/apps/user-fallback.svg` | SVG 24×24 |
| App fallback | `data/assets/icons/apps/app-fallback.svg` | SVG 24×24 |
| Spotify | `data/assets/icons/apps/spotify.svg` | SVG 24×24 |
| Slack | `data/assets/icons/apps/slack.svg` | SVG 24×24 |
| Home Assistant | `data/assets/icons/apps/home-assistant.svg` | SVG 24×24 |
| Settings | `data/assets/icons/apps/settings.svg` | SVG 24×24 |
| Weather | `data/assets/icons/apps/weather.svg` | SVG 24×24 |
| Calendar | `data/assets/icons/apps/calendar.svg` | SVG 24×24 |
| AI Assistant | `data/assets/icons/apps/ai-assistant.svg` | SVG 24×24 |
| Desktop Launcher | `data/assets/icons/apps/desktop-launcher.svg` | SVG 24×24 |

