# ESP32-S3 Touch LCD Assistant

A personal assistant application for the **Waveshare ESP32-S3-Touch-LCD-1.85C** device featuring a 360×360 circular touchscreen display with app integrations for Slack, Spotify, Home Assistant, and more.

---

## Hardware

| Component | Specification |
|-----------|---------------|
| **Device** | [ESP32-S3-Touch-LCD-1.85C](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.85C) |
| **Processor** | ESP32-S3R8 (Dual-core Xtensa LX7 @ 240MHz) |
| **Display** | 1.85" round LCD, 360×360, ST77916 controller (QSPI) |
| **Touch** | CST816 capacitive touch (I2C) |
| **Memory** | 16MB Flash, 8MB PSRAM |
| **Audio** | PCM5101 DAC, built-in microphone |
| **Storage** | TF/SD card slot (FAT32) |
| **RTC** | PCF85063 real-time clock |
| **GPIO Expander** | TCA9554PWR (controls LCD reset) |
| **Power** | 3.7V lithium battery (MX1.25 connector) |

---

## Prerequisites

### Required Software

- **[PlatformIO](https://platformio.org/)** - VS Code extension or CLI
- **Python 3.x** - Required for PlatformIO
- **SQLite3** - For database seeding (optional)
- **Git** - Version control

### Required Hardware

- ESP32-S3-Touch-LCD-1.85C device
- MicroSD card (FAT32 formatted, 4GB+ recommended)
- USB-C cable (data-capable, not charge-only)
- 3.7V lithium battery (optional, for portable use)

---

## Quick Start

### 1. Clone Repository

```bash
git clone git@github.com:madelinben/esp-assistant.git
cd esp-assistant
```

### 2. Configure Environment

Copy the example environment file and add your credentials:

```bash
cp env.example .env
# Edit .env with your actual values
```

**Required `.env` variables:**
```
WIFI_SSID=YourNetworkName
WIFI_PASSWORD=YourWiFiPassword
```

**Optional app credentials:**
```
SPOTIFY_CLIENT_ID=your_client_id
SPOTIFY_CLIENT_SECRET=your_client_secret
SLACK_BOT_TOKEN=xoxb-your-token
HOME_ASSISTANT_URL=http://homeassistant.local:8123
HOME_ASSISTANT_TOKEN=your-long-lived-token
```

### 3. Build Firmware

```bash
# Build only
python3 -m platformio run

# Clean build (if needed)
python3 -m platformio run --target clean
```

### 4. Flash to Device

```bash
# Put device in boot mode:
# 1. Hold BOOT button
# 2. Press RESET button
# 3. Release RESET, then release BOOT

# Upload firmware
python3 -m platformio run --target upload
```

### 5. Monitor Serial Output

```bash
python3 -m platformio device monitor --baud 115200
```

### 6. Build, Flash & Monitor (Combined)

```bash
python3 -m platformio run --target upload; python3 -m platformio device monitor --baud 115200
```

---

## Environment Configuration

All secrets and credentials are stored in a `.env` file (never committed to Git).

### Setup

1. Copy the example file:
   ```bash
   cp env.example .env
   ```

2. Edit `.env` with your values:
   ```bash
   # WiFi (required)
   WIFI_SSID=YourNetworkName
   WIFI_PASSWORD=YourWiFiPassword
   
   # Spotify API (optional)
   SPOTIFY_CLIENT_ID=your_spotify_client_id
   SPOTIFY_CLIENT_SECRET=your_spotify_client_secret
   
   # Slack API (optional)
   SLACK_BOT_TOKEN=xoxb-your-bot-token
   
   # Home Assistant (optional)
   HOME_ASSISTANT_URL=http://homeassistant.local:8123
   HOME_ASSISTANT_TOKEN=your-long-lived-access-token
   ```

3. Configure WiFi:
   ```powershell
   # Windows PowerShell - reads from .env
   .\scripts\Setup-WiFi.ps1
   ```

4. Configure apps (optional):
   ```bash
   # Linux/macOS - reads from .env
   ./scripts/seed-spotify-app.sh --user-id 1
   ./scripts/seed-slack-app.sh --user-id 1
   ./scripts/seed-homeassistant-app.sh --user-id 1
   ```

### Security Notes

- ⚠️ **NEVER** commit `.env` to version control
- ⚠️ **NEVER** hardcode credentials in source files
- All credentials are encrypted before storage in the database
- The `.env` file is excluded from Git via `.gitignore`

---

## SD Card Setup

### Directory Structure

Create this structure on your FAT32-formatted SD card:

```
SD Card Root/
├── db/
│   └── esp-assistant.db    # SQLite database
└── assets/
    ├── icons/
    │   ├── apps/           # App icons (SVG)
    │   └── actions/        # Action icons (SVG)
    └── images/
        └── user/           # Profile pictures (JPEG)
```

### Database Initialization

```bash
# Copy database to SD card
cp data/database/esp-assistant.db /path/to/sdcard/db/

# Copy assets
cp -r data/assets/* /path/to/sdcard/assets/
```

### Windows PowerShell

```powershell
# Replace E: with your SD card drive letter
New-Item -ItemType Directory -Path E:\db -Force
New-Item -ItemType Directory -Path E:\assets -Force
Copy-Item data\database\esp-assistant.db E:\db\
Copy-Item -Recurse data\assets\* E:\assets\
```

---

## Commands Reference

| Command | Description |
|---------|-------------|
| `python3 -m platformio run` | Build firmware |
| `python3 -m platformio run --target upload` | Build and flash |
| `python3 -m platformio run --target clean` | Clean build files |
| `python3 -m platformio device monitor --baud 115200` | Serial monitor |
| `.\scripts\Setup-WiFi.ps1` | Configure WiFi from .env |
| `./scripts/seed-spotify-app.sh --user-id 1` | Configure Spotify |
| `./scripts/seed-slack-app.sh --user-id 1` | Configure Slack |
| `./scripts/seed-homeassistant-app.sh --user-id 1` | Configure Home Assistant |

### Bash Aliases (Optional)

Add to `~/.bashrc` for convenience:

```bash
alias pio-build='python3 -m platformio run'
alias pio-flash='python3 -m platformio run --target upload; python3 -m platformio device monitor --baud 115200'
alias pio-monitor='python3 -m platformio device monitor --baud 115200'
alias pio-clean='python3 -m platformio run --target clean'
```

---

## Project Structure

```
esp-assistant/
├── .cursor/rules              # Project constitution
├── .specify/memory/           # Consolidated constitution
├── env.example                # Environment template (copy to .env)
├── include/                   # Header files (.h)
│   ├── config/Config.h       # Pin definitions, constants
│   ├── hardware/             # HAL (DisplayDriver, TouchDriver, etc.)
│   ├── health/               # Display health check
│   ├── models/               # Data models (User, Notification, etc.)
│   ├── views/                # UI views (pages, components)
│   ├── controllers/          # Input handlers, navigation
│   ├── services/             # DatabaseService, AuthService
│   └── utils/                # Utilities (AssetManager)
├── src/                       # Source files (.cpp)
│   ├── main.cpp              # Entry point
│   ├── hardware/             # HAL implementations
│   ├── health/               # Health check implementations
│   ├── models/               # Model implementations
│   ├── views/                # View implementations
│   ├── controllers/          # Controller implementations
│   ├── services/             # Service implementations
│   └── utils/                # Utility implementations
├── lib/
│   └── waveshare-drivers/    # ST77916, CST816, TCA9554PWR drivers
├── data/
│   ├── database/             # SQLite database (excluded from Git)
│   ├── assets/               # Icons, images
│   └── schema.sql            # Database schema
├── scripts/                   # Build and seed scripts
├── platformio.ini            # PlatformIO configuration
└── README.md                 # This file
```

---

## Implemented Features

### ✅ Display System
- ST77916 QSPI display driver (custom, not TFT_eSPI)
- Double-buffered frame rendering
- PWM backlight control
- Display health check (color cycling test: RED → GREEN → BLUE → WHITE → BLACK)
- Login screen transition after health check

### ✅ Hardware Abstraction Layer
- `DisplayDriver` - Singleton display interface
- `FrameBuffer` - Double-buffering with dirty region tracking
- WaveshareDrivers library (I2C, GPIO expander, touch)

### ✅ Database System
- SQLite database on SD card
- User authentication with password hashing
- Encrypted credential storage (AES-256-CBC)
- App configuration management

### ✅ Asset Management
- SVG icon support (apps, actions)
- JPEG profile picture support
- Asset validation on startup

### ✅ Security
- All secrets managed via `.env` file
- Scripts read credentials from `.env` or user input
- Database credentials encrypted
- `.env` excluded from version control

### 🚧 In Progress
- Touch controller integration
- Navigation system
- Home screen with hexagonal grid
- App integrations (Slack, Spotify, Home Assistant)

### 📋 Planned
- AI Assistant voice commands
- Weather and calendar integration
- Notification system
- Power management / deep sleep

---

## Pin Configuration

### Display (ST77916 QSPI)

| Signal | GPIO | Function |
|--------|------|----------|
| CLK | 40 | SPI Clock |
| DATA0 | 46 | QSPI Data 0 |
| DATA1 | 45 | QSPI Data 1 |
| DATA2 | 42 | QSPI Data 2 |
| DATA3 | 41 | QSPI Data 3 |
| CS | 21 | Chip Select |
| TE | 18 | Tearing Effect |
| BL | 5 | Backlight PWM |
| RST | EXIO2 | Reset (via TCA9554PWR) |

### I2C Bus (GPIO 10/11)

| Device | Address | Function |
|--------|---------|----------|
| TCA9554PWR | 0x20 | GPIO Expander |
| CST816 | 0x15 | Touch Controller |
| PCF85063 | 0x51 | RTC |

---

## Troubleshooting

### Boot Loop / No Serial Output
- Hold BOOT while pressing RESET to enter bootloader
- Verify USB cable supports data (not charge-only)
- Check COM port in `platformio.ini` (`upload_port = COM3`)

### Display Not Working
- Ensure I2C initialized before display
- Check GPIO expander at address 0x20
- Verify LCD reset sequence (EXIO_PIN2 toggle)

### COM Port Busy
- Close any running serial monitors
- Check for other applications using the port
- On Windows: check Device Manager for COM port

### Build Errors
```bash
# Clean and rebuild
python3 -m platformio run --target clean
python3 -m platformio run
```

---

## Configuration

### platformio.ini Key Settings

```ini
[env:esp32-s3-touch-lcd]
platform = https://github.com/pioarduino/platform-espressif32/releases/download/53.03.10/platform-espressif32.zip
board = esp32-s3-devkitc-1
framework = arduino

board_build.flash_mode = qio
board_build.arduino.memory_type = qio_opi
board_upload.flash_size = 16MB

monitor_speed = 115200
upload_speed = 921600
upload_port = COM3
```

---

## Contributing

1. Follow project constitution in `.cursor/rules`
2. Use MVC architecture pattern
3. Follow naming conventions (see constitution)
4. Check lints before committing
5. Hardware access via HAL only
6. All secrets via `.env` file - NEVER hardcode

---

## License

MIT License

---

## References

- [Waveshare Wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.85C)
- [ESP32-S3 Technical Reference](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf)
- [PlatformIO Documentation](https://docs.platformio.org/)
