# Research: User Authentication & Home Menu

**Feature**: 001-user-auth-home-menu  
**Date**: 2025-12-20

## Research Tasks

### 1. PIN Hashing Strategy

**Decision**: Use same PBKDF2-based hashing as passwords with shorter iteration count

**Rationale**: 
- Consistent with existing password hashing in AuthService
- PBKDF2 is proven and available on ESP32
- 4-digit PIN has limited entropy, so salt is essential
- Lower iterations acceptable since PIN lockout prevents brute force

**Alternatives Considered**:
- Simple MD5: Rejected - too weak, no salt support by default
- bcrypt: Rejected - higher memory usage on ESP32
- Plain SHA256: Rejected - needs manual salting implementation

**Implementation Notes**:
- Use existing `Get-Hash` and `Get-Salt` functions from Seed-Database.ps1
- Store `pin_hash` and `pin_salt` in users table (already added to schema)
- Validate by hashing input PIN with stored salt and comparing

---

### 2. Hexagonal Grid Layout Algorithm

**Decision**: Use polar coordinates with 60° angular spacing for rings

**Rationale**:
- Apple Watch uses a honeycomb pattern with center focus
- Hexagonal arrangement maximizes icon density on circular display
- 360×360 display fits center icon (80px) + 6 surrounding icons

**Layout Specification**:
```
Ring 0 (center): 1 icon at (0, 0) - radius 0
Ring 1 (inner):  6 icons at 60° intervals - radius 90px
Ring 2 (outer):  12 icons at 30° intervals - radius 160px (partial visible)
```

**Icon Sizing**:
- Center icon: 80×80px (prominent)
- Ring 1 icons: 60×60px
- Ring 2 icons: 50×50px (scaled down at edges)

**Alternatives Considered**:
- Fixed grid positions: Rejected - doesn't scale with app count
- Spiral layout: Rejected - less intuitive navigation
- List view: Rejected - doesn't match Apple Watch aesthetic

---

### 3. Touch Gesture Handling for Home Menu

**Decision**: Use drag delta for panning, tap for selection

**Rationale**:
- CST816 touch controller provides gesture detection (TAP, SWIPE, DRAG)
- Existing TouchController already handles basic gestures
- Need to add drag-to-pan for shifting center focus

**Gesture Mapping**:
| Gesture | Action |
|---------|--------|
| TAP | Select icon under touch point |
| DRAG | Pan grid, shift center icon |
| SWIPE_UP | Reserved for quick settings |
| SWIPE_DOWN | Reserved for notifications |

**Implementation Notes**:
- Calculate drag delta in TouchController
- HomeMenuView applies delta to grid offset
- Snap to nearest icon when drag ends
- Use momentum scrolling for smooth feel

---

### 4. SVG Rendering on ESP32

**Decision**: Pre-render SVGs to RGB565 bitmaps at startup

**Rationale**:
- Real-time SVG parsing too slow for 30+ FPS
- 24×24 SVG → 60×60 bitmap = 7.2KB per icon (acceptable)
- Can cache ~20 icons in PSRAM without issue

**Rendering Pipeline**:
1. Load SVG from SD card at app startup
2. Parse SVG paths (simplified - lines, circles, rects only)
3. Rasterize to RGB565 buffer at target size
4. Cache in PSRAM for fast blitting

**Alternatives Considered**:
- Runtime SVG rendering: Rejected - too slow
- Pre-converted PNG files: Rejected - larger storage
- Font-based icons: Rejected - less flexibility

**Simplification**: For MVP, use simple filled shapes from SVGs. Complex paths can be added later.

---

### 5. Navigation Stack Implementation

**Decision**: Extend existing NavigationController with stack-based navigation

**Rationale**:
- Already have NavigationController skeleton
- Stack pattern matches mobile navigation UX
- Enables back navigation from app views to home

**Stack Operations**:
```cpp
void push(PageView* view);     // Navigate to new view
void pop();                     // Go back one level
void popToRoot();               // Return to home menu
PageView* current();            // Get current view
```

**View Lifecycle**:
- `onEnter()`: Called when view becomes active
- `onExit()`: Called when view is replaced/popped
- `update()`: Called every frame
- `render()`: Called every frame to draw

---

### 6. PIN Entry UI Design

**Decision**: Circular number pad with 4 indicator dots

**Rationale**:
- Fits circular display well
- Familiar pattern from smartphone lock screens
- Touch targets sized for finger input (60×60 minimum)

**Layout**:
```
        [1] [2] [3]
        [4] [5] [6]
        [7] [8] [9]
        [⌫] [0] [✓]
```

**Visual Feedback**:
- Empty dot (○) for unset digits
- Filled dot (●) for entered digits
- Brief shake animation on wrong PIN
- Color flash on correct PIN

---

## Unresolved Items

None - all technical decisions resolved.

## Dependencies

| Component | Source | Status |
|-----------|--------|--------|
| DisplayDriver | lib/waveshare-drivers | ✅ Exists |
| TouchDriver | lib/waveshare-drivers | ✅ Exists |
| AuthService | src/services | ⚠️ Needs PIN methods |
| NavigationController | src/controllers | ⚠️ Needs stack impl |
| DatabaseService | src/services | ✅ Exists |
| User model | src/models | ⚠️ Needs session state |

