# Tasks: User Authentication & Apple Watch Style Home Menu

**Input**: Design documents from `/specs/001-user-auth-home-menu/`
**Prerequisites**: plan.md ✅, spec.md ✅, research.md ✅, data-model.md ✅, contracts/ ✅
**Tests**: Not included (hardware testing on device, no unit test framework per plan.md)

**Organization**: Tasks are grouped by user story to enable independent implementation and testing of each story.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (e.g., US1, US2, US3, US4)
- Include exact file paths in descriptions

## Path Conventions

Following established MVC structure per constitution:
- Headers in `include/`
- Implementations in `src/`
- Views in `views/pages/`
- Controllers in `controllers/`
- Models in `models/`
- Services in `services/`
- Utilities in `utils/`

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Project initialization and base class creation

- [x] T001 Create PageView base class header in include/views/pages/PageView.h (EXISTS in NavigationController.h)
- [x] T002 Create PageView base class implementation in src/views/pages/PageView.cpp (EXISTS - abstract class)
- [x] T003 [P] Add TouchEvent enum and TouchPoint struct to include/controllers/TouchController.h (EXISTS)
- [x] T004 [P] Add UI constants (SCREEN_WIDTH, SCREEN_CENTER_X, etc.) to include/config/Config.h (UPDATED)

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Core infrastructure that MUST be complete before ANY user story can be implemented

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

- [x] T005 Create UserSession model header in include/models/UserSession.h
- [x] T006 Create UserSession model implementation in src/models/UserSession.cpp
- [x] T007 [P] Extend AuthService header with PIN validation methods in include/services/AuthService.h
- [x] T008 [P] Implement PIN validation (hashPin, validatePin, hasPin) in src/services/AuthService.cpp
- [x] T009 Create AuthController header with singleton pattern in include/controllers/AuthController.h
- [x] T010 Implement AuthController (validatePin, lockout, session) in src/controllers/AuthController.cpp
- [x] T011 [P] Extend NavigationController header with stack operations in include/controllers/NavigationController.h
- [x] T012 [P] Implement NavigationController stack (push, pop, popToRoot) in src/controllers/NavigationController.cpp
- [x] T013 [P] Create SvgLoader utility header in include/utils/SvgLoader.h
- [x] T014 [P] Implement SvgLoader (load, pre-render to RGB565) in src/utils/SvgLoader.cpp
- [x] T015 Add PIN seed script support in scripts/Seed-Database.ps1

**Checkpoint**: Foundation ready - user story implementation can now begin

---

## Phase 3: User Story 1 - View Login Screen (Priority: P1) 🎯 MVP

**Goal**: Display user profile image and name on login screen after health check

**Independent Test**: Boot device → health check completes → login screen shows user image and name

### Implementation for User Story 1

- [x] T016 [US1] Create LoginView header with interface per contracts in include/views/pages/LoginView.h
- [x] T017 [US1] Implement LoginView constructor and destructor in src/views/pages/LoginView.cpp
- [x] T018 [US1] Implement loadUserProfile() to fetch user from database in src/views/pages/LoginView.cpp
- [x] T019 [US1] Implement drawProfileImage() with circular mask in src/views/pages/LoginView.cpp
- [x] T020 [US1] Implement drawUsername() centered below image in src/views/pages/LoginView.cpp
- [x] T021 [US1] Implement fallback icon loading when no profile image in src/views/pages/LoginView.cpp
- [x] T022 [US1] Implement render() combining profile and username in src/views/pages/LoginView.cpp
- [x] T023 [US1] Update main.cpp to show LoginView after health check in src/main.cpp

**Checkpoint**: User Story 1 complete - login screen displays user profile and name

---

## Phase 4: User Story 2 - Enter PIN Code (Priority: P1)

**Goal**: Allow user to enter 4-digit PIN via number pad after tapping profile

**Independent Test**: Tap profile image → PIN entry view appears → enter digits → dots fill → validation occurs

**Depends on**: User Story 1 (LoginView triggers PinEntryView)

### Implementation for User Story 2

- [x] T024 [US2] Create PinEntryView header with interface per contracts in include/views/pages/PinEntryView.h
- [x] T025 [US2] Implement PinEntryView constructor (userId param) in src/views/pages/PinEntryView.cpp
- [x] T026 [US2] Implement drawPinDots() showing 4 indicators in src/views/pages/PinEntryView.cpp
- [x] T027 [US2] Implement drawNumberPad() with circular button layout in src/views/pages/PinEntryView.cpp
- [x] T028 [US2] Implement onDigitPressed() to append digit in src/views/pages/PinEntryView.cpp
- [x] T029 [US2] Implement onDeletePressed() to remove last digit in src/views/pages/PinEntryView.cpp
- [x] T030 [US2] Implement validatePin() using AuthController in src/views/pages/PinEntryView.cpp
- [x] T031 [US2] Implement showError() with shake animation in src/views/pages/PinEntryView.cpp
- [x] T032 [US2] Implement handleTouch() for button detection in src/views/pages/PinEntryView.cpp
- [x] T033 [US2] Add onProfileTapped() to LoginView to navigate to PinEntryView in src/views/pages/LoginView.cpp
- [x] T034 [US2] Implement lockout display when MAX_ATTEMPTS exceeded in src/views/pages/PinEntryView.cpp

**Checkpoint**: User Story 2 complete - PIN entry works with validation and error feedback

---

## Phase 5: User Story 3 - Access Home Menu (Priority: P1)

**Goal**: Display Apple Watch style hexagonal grid with app icons after successful PIN

**Independent Test**: Enter correct PIN → home menu shows → apps in hexagonal grid → tap app navigates

**Depends on**: User Story 2 (PinEntryView triggers HomeMenuView on success)

### Implementation for User Story 3

- [x] T035 [US3] Create HomeMenuView header with interface per contracts in include/views/pages/HomeMenuView.h
- [x] T036 [US3] Implement HomeMenuView constructor and app loading in src/views/pages/HomeMenuView.cpp
- [x] T037 [US3] Implement loadUserApps() from database in src/views/pages/HomeMenuView.cpp
- [x] T038 [US3] Implement loadAppIcons() with SvgLoader and fallback in src/views/pages/HomeMenuView.cpp
- [x] T039 [US3] Implement getAppPosition() with polar coordinate math in src/views/pages/HomeMenuView.cpp
- [x] T040 [US3] Implement drawHexagonalGrid() with center + ring layout in src/views/pages/HomeMenuView.cpp
- [x] T041 [US3] Implement drawAppIcon() with size scaling per ring in src/views/pages/HomeMenuView.cpp
- [x] T042 [US3] Implement getAppAtPosition() for hit testing in src/views/pages/HomeMenuView.cpp
- [x] T043 [US3] Implement onAppTapped() to navigate to app view in src/views/pages/HomeMenuView.cpp
- [x] T044 [US3] Implement handleTouch() for TAP events in src/views/pages/HomeMenuView.cpp
- [x] T045 [US3] Update PinEntryView to navigate to HomeMenuView on success in src/views/pages/PinEntryView.cpp
- [x] T046 [US3] Create placeholder AppView for navigation testing in include/views/pages/AppView.h

**Checkpoint**: User Story 3 complete - home menu displays and app tap navigation works

---

## Phase 6: User Story 4 - Navigate Apps (Priority: P2)

**Goal**: Enable drag/swipe to scroll home menu and shift center app

**Independent Test**: Drag on home menu → apps shift smoothly → different app centers → release snaps to nearest

**Depends on**: User Story 3 (HomeMenuView must exist)

### Implementation for User Story 4

- [x] T047 [US4] Implement handleDrag() for DRAG_START, DRAG_MOVE, DRAG_END in src/views/pages/HomeMenuView.cpp
- [x] T048 [US4] Add scroll offset tracking (m_scrollOffsetX, m_scrollOffsetY) in src/views/pages/HomeMenuView.cpp
- [x] T049 [US4] Implement snapToNearestApp() for smooth snap on drag end in src/views/pages/HomeMenuView.cpp
- [x] T050 [US4] Add momentum scrolling with velocity decay in src/views/pages/HomeMenuView.cpp
- [x] T051 [US4] Update drawHexagonalGrid() to apply scroll offset in src/views/pages/HomeMenuView.cpp
- [x] T052 [US4] Update getAppPosition() to return offset-adjusted positions in src/views/pages/HomeMenuView.cpp
- [x] T053 [US4] Implement update() for animation frames in src/views/pages/HomeMenuView.cpp
- [x] T054 [US4] Add back navigation gesture (swipe right) in src/views/pages/HomeMenuView.cpp

**Checkpoint**: User Story 4 complete - drag/scroll navigation works with smooth animations

---

## Phase 7: Polish & Cross-Cutting Concerns

**Purpose**: Improvements that affect multiple user stories

- [x] T055 Add session timeout returning to LoginView in src/controllers/AuthController.cpp
- [x] T056 [P] Verify all fallback icons load correctly in src/views/pages/LoginView.cpp
- [x] T057 [P] Verify all fallback icons load correctly in src/views/pages/HomeMenuView.cpp
- [x] T058 Optimize icon rendering to minimize heap allocation in src/utils/SvgLoader.cpp
- [x] T059 Add serial logging for debug output across all views in src/views/pages/*.cpp
- [ ] T060 Run build and fix any linter warnings in all source files
- [ ] T061 Run quickstart.md validation on hardware device

---

## Dependencies & Execution Order

### Phase Dependencies

```
Phase 1 (Setup) ─────────────────┐
                                 ↓
Phase 2 (Foundational) ──────────┤ ← BLOCKS all user stories
                                 ↓
                 ┌───────────────┼───────────────┐
                 ↓               ↓               ↓
        Phase 3 (US1)    Phase 4 (US2)    Phase 5 (US3)
        Login Screen     PIN Entry        Home Menu
                 │               │               │
                 └───────────────┼───────────────┘
                                 ↓
                        Phase 6 (US4)
                        Navigate Apps
                                 ↓
                        Phase 7 (Polish)
```

### User Story Dependencies

| Story | Depends On | Why |
|-------|------------|-----|
| US1 (Login Screen) | Phase 2 only | First screen after health check |
| US2 (PIN Entry) | US1 | LoginView triggers PinEntryView on tap |
| US3 (Home Menu) | US2 | PinEntryView navigates to HomeMenuView on success |
| US4 (Navigate Apps) | US3 | Extends HomeMenuView with drag/scroll |

### Within Each User Story

1. Header file before implementation
2. Core rendering before interaction
3. Touch handling after UI renders
4. Navigation integration last

### Parallel Opportunities

**Phase 1 - Setup**:
- T003 and T004 can run in parallel (different files)

**Phase 2 - Foundational**:
- T007 + T008 can run parallel with T011 + T012 (AuthService vs NavigationController)
- T013 + T014 can run parallel (SvgLoader is independent)

**User Stories**:
- US1, US2, US3 headers (T016, T024, T035) could run in parallel
- But implementations have dependencies, so sequential within story

---

## Parallel Example: Phase 2

```bash
# These can run in parallel:
# Worker A: AuthService extension
T007: Extend AuthService header with PIN validation methods
T008: Implement PIN validation in AuthService.cpp

# Worker B: NavigationController extension
T011: Extend NavigationController header with stack operations
T012: Implement NavigationController stack operations

# Worker C: SvgLoader (fully independent)
T013: Create SvgLoader utility header
T014: Implement SvgLoader (load, pre-render to RGB565)
```

---

## Implementation Strategy

### MVP First (User Stories 1-3)

1. Complete Phase 1: Setup (T001-T004)
2. Complete Phase 2: Foundational (T005-T015) - **CRITICAL BLOCKER**
3. Complete Phase 3: User Story 1 - Login Screen (T016-T023)
4. **VALIDATE**: Boot device, see profile and name
5. Complete Phase 4: User Story 2 - PIN Entry (T024-T034)
6. **VALIDATE**: Tap profile, enter PIN, see validation
7. Complete Phase 5: User Story 3 - Home Menu (T035-T046)
8. **VALIDATE**: Enter correct PIN, see hexagonal grid, tap app
9. **MVP COMPLETE** - Full authentication flow works

### Extended Features (User Story 4)

10. Complete Phase 6: User Story 4 - Navigate Apps (T047-T054)
11. **VALIDATE**: Drag menu, apps shift, snap to center
12. Complete Phase 7: Polish (T055-T061)
13. **FEATURE COMPLETE**

### Single Developer Timeline

| Phase | Tasks | Estimate |
|-------|-------|----------|
| Setup | T001-T004 | 1 hour |
| Foundational | T005-T015 | 3 hours |
| US1 - Login | T016-T023 | 2 hours |
| US2 - PIN | T024-T034 | 3 hours |
| US3 - Home Menu | T035-T046 | 4 hours |
| US4 - Navigation | T047-T054 | 3 hours |
| Polish | T055-T061 | 2 hours |
| **Total** | **61 tasks** | **~18 hours** |

---

## Notes

- [P] tasks = different files, no dependencies
- [Story] label maps task to specific user story for traceability
- Each user story should be independently completable and testable
- Commit after each task or logical group
- Stop at any checkpoint to validate story independently
- This is an embedded project - test on actual hardware
- No unit tests per constitution (hardware testing only)
