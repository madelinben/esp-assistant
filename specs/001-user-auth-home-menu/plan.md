# Implementation Plan: User Authentication & Apple Watch Style Home Menu

**Branch**: `001-user-auth-home-menu` | **Date**: 2025-12-20 | **Spec**: [spec.md](./spec.md)  
**Input**: Feature specification from `/specs/001-user-auth-home-menu/spec.md`

## Summary

Implement a complete user authentication flow with PIN entry and an Apple Watch style home menu for the ESP32-S3-Touch-LCD-1.85C device. After the display health check (RED→GREEN→BLUE→WHITE), users see their profile and enter a 4-digit PIN. Upon successful authentication, they access a hexagonal grid menu with app icons arranged around a centered app, enabling navigation to various app views.

## Technical Context

**Language/Version**: C++ (C++11), Arduino-ESP32 v3.x (ESP-IDF 5.x)  
**Primary Dependencies**: WaveshareDrivers (ST77916, CST816, TCA9554PWR), Wire, SPI  
**Storage**: SQLite database on SD card (FAT32), SVG assets  
**Testing**: Hardware testing on device (no unit test framework)  
**Target Platform**: ESP32-S3-Touch-LCD-1.85C (Waveshare)  
**Project Type**: Embedded single project (MVC architecture)  
**Performance Goals**: 30+ FPS, <100ms touch latency, <500ms PIN validation  
**Constraints**: 512KB SRAM + 8MB PSRAM, 360×360 circular display, offline-capable  
**Scale/Scope**: Single user device, 6-10 apps, battery-powered

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status | Notes |
|-----------|--------|-------|
| I. Modular OOD | ✅ Pass | Classes: LoginView, PinEntryView, HomeMenuView, AuthService |
| II. MVC Pattern | ✅ Pass | Model: User, App; View: LoginView, PinView, HomeView; Controller: AuthController, NavigationController |
| III. HAL Usage | ✅ Pass | Use DisplayDriver, TouchDriver from existing HAL |
| IV. Naming Conventions | ✅ Pass | All classes PascalCase, dirs kebab-case, vars camelCase |
| V. Memory Management | ✅ Pass | Stack allocation for views, PSRAM for icon buffers |
| VI. Display Performance | ✅ Pass | Use existing double-buffering, 30+ FPS target |
| VII. Security | ✅ Pass | PIN stored as salted hash, no plaintext storage |
| VIII. Linting | ✅ Pass | Build must compile without warnings |
| IX. Environment Config | ✅ Pass | No secrets in feature (PIN from user, stored in DB) |

## Project Structure

### Documentation (this feature)

```text
specs/001-user-auth-home-menu/
├── plan.md              # This file
├── research.md          # Phase 0 output
├── data-model.md        # Phase 1 output
├── quickstart.md        # Phase 1 output
├── checklists/          # Validation checklists
│   └── requirements.md  # Spec validation
└── tasks.md             # Phase 2 output (created by /speckit.tasks)
```

### Source Code (repository root)

```text
include/
├── views/pages/
│   ├── LoginView.h          # User profile + name display
│   ├── PinEntryView.h       # 4-digit PIN input
│   └── HomeMenuView.h       # Apple Watch style hexagonal grid
├── controllers/
│   ├── AuthController.h     # PIN validation, session management
│   └── NavigationController.h  # View stack management (update existing)
├── models/
│   └── UserSession.h        # Authentication state
├── services/
│   └── AuthService.h        # PIN hashing, validation (update existing)
└── utils/
    └── SvgLoader.h          # SVG icon loading/rendering

src/
├── views/pages/
│   ├── LoginView.cpp
│   ├── PinEntryView.cpp
│   └── HomeMenuView.cpp
├── controllers/
│   ├── AuthController.cpp
│   └── NavigationController.cpp
├── models/
│   └── UserSession.cpp
├── services/
│   └── AuthService.cpp
└── utils/
    └── SvgLoader.cpp

data/assets/icons/apps/
├── user-fallback.svg        # Fallback for missing user image
└── app-fallback.svg         # Fallback for missing app icon
```

**Structure Decision**: Following established MVC structure per constitution. Views in `views/pages/`, controllers in `controllers/`, models in `models/`, services in `services/`. All headers in `include/`, implementations in `src/`.

## Complexity Tracking

No constitution violations requiring justification.
