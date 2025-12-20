<!--
Sync Impact Report
==================
Version change: 1.0.1 → 1.0.2
Modified: Added environment configuration principle, updated security requirements
Added sections: IX. Environment Configuration
Removed sections: None
Templates status:
  ✅ .specify/templates/plan-template.md - Generic, no updates needed
  ✅ .specify/templates/spec-template.md - Generic, no updates needed
  ✅ .specify/templates/tasks-template.md - Generic, no updates needed
  ✅ README.md - Updated with .env documentation
  ✅ env.example - Created with all configuration options
Documentation status:
  ✅ Only 1 MD file exists (README.md)
  ✅ .cursor/rules contains full project constitution
  ✅ All secrets managed via .env file
Follow-up TODOs: None
-->

# ESP32-S3 Touch LCD Assistant Constitution

## Project Overview

This is an embedded systems project for the **Waveshare ESP32-S3-Touch-LCD-1.85C** device, creating a personal assistant with a 360×360 circular touchscreen display, microphone, speakers, and various app integrations.

**Target Device**: ESP32-S3-Touch-LCD-1.85C by Waveshare  
**Framework**: PlatformIO with Arduino-ESP32 v3.x (ESP-IDF 5.x)  
**Language**: C++ (C++11 or later)

---

## Core Principles

### I. Modular Object-Oriented Design

All code MUST follow object-oriented design principles with clear class hierarchies. Components MUST be:
- **Reusable**: Designed for use across multiple features
- **Self-contained**: No implicit dependencies on global state
- **Testable**: Public interfaces clearly defined
- **Documented**: Header comments describing purpose and usage

**Rationale**: Embedded systems require maintainable, memory-efficient code. OOD enables reuse and reduces bugs.

### II. MVC Architecture Pattern

All features MUST follow the Model-View-Controller pattern adapted for embedded systems:
- **Model** (`src/models/`, `include/models/`): Data structures, state management, business logic
- **View** (`src/views/`, `include/views/`): UI rendering, display output, visual components
- **Controller** (`src/controllers/`, `include/controllers/`): Input handling, coordination between Model and View

**Rationale**: Separation of concerns improves testability and allows UI changes without affecting business logic.

### III. Hardware Abstraction Layer (HAL)

All hardware access MUST go through abstraction layers in `hardware/`:
- **DisplayDriver**: Wraps ST77916 QSPI display
- **TouchDriver**: Wraps CST816 touch controller
- **AudioDriver**: Wraps PCM5101 audio DAC
- **StorageDriver**: Wraps SD card/file system access

Hardware drivers MUST use the Singleton pattern (one instance per hardware resource).

**Rationale**: HAL enables hardware-agnostic business logic and simplifies porting to new devices.

### IV. Naming Conventions (MANDATORY)

| Element | Convention | Example |
|---------|------------|---------|
| Directories | `kebab-case` | `home-assistant/`, `ai-assistant/` |
| Class Files | `PascalCase.h/.cpp` | `DisplayDriver.h`, `DisplayDriver.cpp` |
| Classes | `PascalCase` | `DisplayDriver`, `TouchController` |
| Functions/Variables | `camelCase` | `getTouchPoint`, `updateDisplay` |
| Constants | `UPPER_SNAKE_CASE` | `SCREEN_WIDTH`, `MAX_USERS` |
| Private Members | `m_` prefix | `m_buffer`, `m_isInitialized` |
| Enums | `PascalCase` type, `UPPER_CASE` values | `enum TouchEvent { NONE, TAP }` |

**Rationale**: Consistent naming improves code readability and reduces cognitive load during code review.

### V. Memory Management

Embedded systems have constrained memory. All code MUST:
- **Prefer stack allocation** when possible
- **Use PSRAM** for large buffers (display frames, audio)
- **Pre-allocate buffers** to avoid heap fragmentation
- **Always free resources** in destructors
- **Never block** the main loop with memory-intensive operations

**Rationale**: ESP32-S3 has 512KB SRAM + 8MB PSRAM. Poor memory management causes crashes and undefined behavior.

### VI. Display Performance Requirements

The display system MUST achieve:
- **30+ FPS** minimum frame rate
- **Double-buffering** to prevent flickering
- **Partial updates** when possible (dirty region tracking)
- **QSPI interface** (TFT_eSPI is NOT compatible with ST77916)

**Rationale**: Smooth UI is essential for user experience. The circular 360×360 display requires ~253KB per frame buffer.

### VII. Security Requirements

All sensitive data MUST be:
- **Encrypted** using AES-256-CBC before storage
- **Never hardcoded** in source files or scripts
- **Stored locally** on the device SD card
- **Transmitted** only via HTTPS

API tokens, passwords, and credentials MUST use the encrypted `app_credentials` table.

**Rationale**: Wearable devices contain sensitive user data. Security prevents unauthorized access.

### VIII. Linting and Formatting

Before any feature is considered complete:
- All code MUST compile without errors
- All linter warnings MUST be addressed or explicitly justified
- Code formatting MUST be consistent with project conventions

**Rationale**: Linting catches bugs early and maintains code quality.

### IX. Environment Configuration

All secrets, credentials, and environment-specific configuration MUST be managed via `.env` file:

**Required configuration:**
- `WIFI_SSID` - WiFi network name
- `WIFI_PASSWORD` - WiFi password

**Optional app credentials:**
- `SPOTIFY_CLIENT_ID`, `SPOTIFY_CLIENT_SECRET`
- `SLACK_BOT_TOKEN`, `SLACK_USER_TOKEN`, `SLACK_APP_TOKEN`
- `HOME_ASSISTANT_URL`, `HOME_ASSISTANT_TOKEN`
- `WEATHER_API_KEY`

**Rules:**
- `.env` file MUST be in `.gitignore` (never committed)
- `env.example` MUST document all available options with placeholder values
- Scripts MUST read from `.env` file OR accept user input
- Scripts MUST NOT contain hardcoded secrets, SSIDs, URLs, or API keys

**Rationale**: Environment-based configuration enables secure, portable deployments and prevents credential leaks.

---

## Hardware Specifications

### ESP32-S3-Touch-LCD-1.85C

| Component | Specification |
|-----------|---------------|
| Processor | ESP32-S3R8, Dual-core Xtensa LX7 @ 240MHz |
| Flash | 16MB (QIO mode) |
| PSRAM | 8MB (Octal PSRAM) |
| Display | 1.85" round, 360×360, ST77916 controller (QSPI) |
| Touch | CST816 capacitive controller (I2C @ 0x15) |
| Audio | PCM5101 DAC (I2S), onboard microphone |
| Storage | TF card slot (FAT32) |
| RTC | PCF85063 (I2C @ 0x51) |
| GPIO Expander | TCA9554PWR (I2C @ 0x20) |
| Power | 3.7V lithium battery, MX1.25 connector |

### Critical Pin Configuration

**I2C Bus (GPIO 10/11)**:
- TCA9554PWR @ 0x20 (GPIO expander, controls LCD reset)
- CST816 @ 0x15 (Touch controller)
- PCF85063 @ 0x51 (RTC)

**Display (QSPI)**:
- CLK: GPIO 40
- DATA0-3: GPIO 46, 45, 42, 41
- CS: GPIO 21
- Backlight: GPIO 5 (PWM)
- Reset: EXIO_PIN2 (via TCA9554PWR)

---

## Project Structure

```
esp-assistant/
├── .cursor/rules              # Project constitution source (detailed)
├── .specify/memory/           # Consolidated constitution (this file)
├── env.example                # Environment template (copy to .env)
├── include/                   # All header files (.h)
│   ├── config/Config.h       # Global configuration & pin definitions
│   ├── hardware/             # Hardware Abstraction Layer
│   ├── health/               # Display health check
│   ├── models/               # MVC: Data models
│   ├── views/                # MVC: UI presentation
│   ├── controllers/          # MVC: Input & coordination
│   ├── services/             # System services (DB, Auth, Network)
│   └── utils/                # Utility functions
├── src/                       # All implementation files (.cpp)
│   ├── main.cpp              # Application entry point
│   ├── hardware/             # HAL implementations
│   ├── health/               # Health check implementations
│   ├── models/               # Model implementations
│   ├── views/                # View implementations
│   ├── controllers/          # Controller implementations
│   ├── services/             # Service implementations
│   └── utils/                # Utility implementations
├── lib/                       # External/custom libraries
│   └── waveshare-drivers/    # ST77916, CST816, TCA9554PWR drivers
├── data/                      # Filesystem data (TF card)
│   ├── database/             # SQLite database (excluded from Git)
│   │   └── esp-assistant.db  # Main database file
│   └── assets/               # Images, fonts, icons (SVG)
│       ├── icons/apps/       # Application icons
│       ├── icons/actions/    # Action button icons
│       └── images/user/      # User profile pictures
├── scripts/                   # Build and seed scripts
├── platformio.ini            # PlatformIO configuration
└── README.md                 # Project documentation (ONLY MD file)
```

---

## Data Management

### Local SQLite Database

All user and app data is stored in `/data/database/esp-assistant.db` on the SD card:

| Table | Purpose |
|-------|---------|
| `users` | User accounts with hashed passwords |
| `apps` | Available applications |
| `user_apps` | User-enabled apps (many-to-many) |
| `app_credentials` | Encrypted API tokens/keys |
| `app_config` | App-specific configuration |
| `notifications` | System and app notifications |
| `device_settings` | Device-wide settings |
| `desktop_actions` | Desktop launcher shortcuts |

### Asset Management

Assets are stored in `/data/assets/` on the SD card:
- **App icons**: SVG format, 24×24 viewBox
- **Action icons**: SVG format, 24×24 viewBox
- **User profiles**: JPEG, 100×100 pixels

The `AssetManager` utility validates and loads assets at runtime.

---

## Development Standards

### Adding New Features

1. **Consult constitution**: Check `.cursor/rules` for patterns
2. **Create files in proper structure**: Header in `include/`, source in `src/`
3. **Follow MVC pattern**: Separate model, view, controller logic
4. **Use HAL for hardware**: Access display/touch via `DisplayDriver`/`TouchDriver`
5. **Check lints**: Run build and resolve all warnings
6. **Update navigation**: Register new pages/apps in NavigationController

### Prohibited Practices

❌ Global object initialization with I/O (causes boot loop)  
❌ Hardcoded credentials, SSIDs, URLs, or API keys in source files  
❌ Hardcoded secrets in scripts (use .env or user input)  
❌ Blocking calls in main loop  
❌ TFT_eSPI library (incompatible with ST77916 QSPI)  
❌ Creating files outside established structure  
❌ Modifying constitution without explicit approval  
❌ Creating additional MD files (only README.md allowed)  
❌ Committing .env file to version control

---

## Governance

1. This constitution supersedes all other development practices
2. All code changes MUST verify compliance with these principles
3. Amendments require:
   - Clear rationale and documentation
   - Version increment following semantic versioning
   - Update to `.cursor/rules` and `.specify/memory/constitution.md`
4. Documentation policy:
   - Only `README.md` in project root is permitted
   - All other documentation consolidated into README.md or constitution
5. Security policy:
   - All secrets via `.env` file
   - `env.example` documents all options

**Version**: 1.0.2 | **Ratified**: 2024-10-04 | **Last Amended**: 2025-12-20
