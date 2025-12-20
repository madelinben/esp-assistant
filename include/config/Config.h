/**
 * @file Config.h
 * @brief Global configuration for ESP32-S3 Touch LCD Assistant
 *
 * Contains hardware pin definitions, system constants, and configuration
 * parameters for the entire project.
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// DISPLAY CONFIGURATION (ST77916 QSPI)
// ============================================================================
// This project uses the esp_lcd framework with a custom ST77916 driver.
// TFT_eSPI is NOT used - it does not support QSPI displays.
//
// Display: 360x360 circular LCD with ST77916 controller
// Interface: QSPI (4 data lines)
// Driver: src/hardware/display/esp_lcd_st77916.c
// ============================================================================

#include <Arduino.h>

// ============================================================================
// FEATURE FLAGS - Progressively enable/disable features for debugging
// ============================================================================
#define FEATURE_SERIAL_DEBUG        1   // Basic serial output
#define FEATURE_GPIO_INIT           1   // GPIO setup
#define FEATURE_DISPLAY_INIT        1   // Display driver (uses esp_lcd ST77916)
#define FEATURE_TOUCH_INIT          1   // Touch driver (CST816T)
#define FEATURE_AUDIO_INIT          0   // Audio driver
#define FEATURE_STORAGE_INIT        1   // SD card (required for database)
#define FEATURE_DATABASE_INIT       1   // SQLite database
#define FEATURE_WIFI_INIT           0   // WiFi connectivity
#define FEATURE_SERVICES_INIT       0   // App services
#define FEATURE_APP_INIT            0   // Full app

// ============================================================================
// HEALTH CHECK CONFIGURATION
// ============================================================================
#define HEALTH_CHECK_TIMEOUT_MS     5000  // How long to wait before timing out
#define HEALTH_VERBOSE_LOGGING      1     // Enable detailed health check logs

// ============================================================================
// GPIO PIN CONSTANTS - See .cursor/rules for detailed register maps
// ============================================================================

// ---- DISPLAY (ST77916 QSPI) - SPI2 Host ----
#define LCD_SPI_CLK      40    // Clock (SPI2 CLK)
#define LCD_SPI_MOSI     46    // Data Out (SPI2 DATA0 / MOSI)
#define LCD_SPI_MISO     45    // Data In (SPI2 DATA1 / MISO)
#define LCD_SPI_DATA2    42    // Quad SPI Data 2
#define LCD_SPI_DATA3    41    // Quad SPI Data 3
#define LCD_SPI_CS       21    // Chip Select (Active Low)
#define LCD_TE           18    // Tearing Effect (Interrupt)
#define LCD_RST          -1    // Reset via GPIO expander EXIO_PIN2, not direct ESP32 GPIO
#define LCD_BL           5     // Backlight PWM Control
#define LCD_BL_CHANNEL   0     // LEDC Channel for backlight
#define LCD_BL_FREQ      5000  // PWM frequency (5 kHz)
#define LCD_BL_RES       8     // PWM resolution (8-bit = 0-255)

// Deprecated aliases (keep for backward compatibility)
#define LCD_SPI_SCK      LCD_SPI_CLK
#define LCD_SPI_DATA0    LCD_SPI_MOSI
#define LCD_SPI_DATA1    LCD_SPI_MISO
#define LCD_BACKLIGHT    LCD_BL

// ---- I2C0 (TOUCH, RTC, GPIO EXPANDER) - PRIMARY I2C BUS ----
// CRITICAL: Demo uses GPIO 10/11, NOT 0/1!
// The TCA9554PWR GPIO expander is on this bus and controls LCD reset
#define I2C0_SCL         10    // I2C0 Serial Clock (GPIO 10 per Waveshare demo)
#define I2C0_SDA         11    // I2C0 Serial Data (GPIO 11 per Waveshare demo)
#define I2C0_FREQ        400000 // 400 kHz

// Deprecated aliases
#define TOUCH_SCL        I2C0_SCL
#define TOUCH_SDA        I2C0_SDA

// ---- TOUCH CONTROLLER (CST816S) - I2C0 ----
#define TOUCH_I2C_ADDR   0x15  // CST816S 7-bit I2C address
#define TOUCH_INT        17    // Touch interrupt input (GPIO 17)
#define TOUCH_RST        -1    // Touch reset pin (via TCA9554PWR GPIO expander, or -1 if not used)
#define TOUCH_ID_CHIP    0xA7  // CST816S chip ID register address (expects 0xB5)

// CST816S Register Addresses
#define REG_TOUCH_STATUS 0x01  // Touch status
#define REG_TOUCH_X_HIGH 0x02  // X coordinate high byte
#define REG_TOUCH_X_LOW  0x03  // X coordinate low byte
#define REG_TOUCH_Y_HIGH 0x04  // Y coordinate high byte
#define REG_TOUCH_Y_LOW  0x05  // Y coordinate low byte
#define REG_TOUCH_PRESSURE 0x06 // Pressure/Touch ID
#define REG_TOUCH_GESTURE 0x01 // Gesture in bits 4-7 of status
#define REG_TOUCH_CHIP_ID 0xA7 // Chip ID (should read 0xB5)
#define REG_TOUCH_FW_VER 0xA9  // Firmware version

// Touch Constants
#define MAX_TOUCH_POINTS 5     // Max simultaneous touch points
#define TOUCH_THRESHOLD  50    // Pressure threshold for valid touch

// ---- RTC (PCF85063A) - I2C0 ----
#define RTC_I2C_ADDR     0x51  // PCF85063A 7-bit I2C address
#define RTC_INT          13    // RTC interrupt output (optional)

// PCF85063A Register Addresses
#define REG_RTC_CTRL1    0x00  // Control byte 1
#define REG_RTC_CTRL2    0x01  // Control byte 2
#define REG_RTC_OFFSET   0x02  // Clock offset compensation
#define REG_RTC_RAM      0x03  // 1 byte RAM
#define REG_RTC_SECONDS  0x04  // Seconds (BCD: 00-59)
#define REG_RTC_MINUTES  0x05  // Minutes (BCD: 00-59)
#define REG_RTC_HOURS    0x06  // Hours (BCD: 00-23)
#define REG_RTC_DAYS     0x07  // Days of month (BCD: 01-31)
#define REG_RTC_WEEKDAYS 0x08  // Day of week (0=Sun, 6=Sat)
#define REG_RTC_MONTHS   0x09  // Months (BCD: 01-12)
#define REG_RTC_YEARS    0x0A  // Years (BCD: 00-99)
#define REG_RTC_ALARM_SEC  0x0B  // Alarm seconds
#define REG_RTC_ALARM_MIN  0x0C  // Alarm minutes
#define REG_RTC_ALARM_HOUR 0x0D  // Alarm hours
#define REG_RTC_ALARM_DAY  0x0E  // Alarm day

// Deprecated alias
#define RTC_I2C_ADDR_OLD 0x51

// ---- I2C1 - SECONDARY I2C BUS (shares pins with I2S - use carefully) ----
// NOTE: GPIO 6/7 are shared with I2S audio. Only use I2C1 if audio is disabled.
#define I2C1_SCL         7     // I2C1 Serial Clock (shared with I2S_BCK)
#define I2C1_SDA         6     // I2C1 Serial Data (shared with I2S_LRCK)
#define I2C1_FREQ        400000 // 400 kHz

// ---- GPIO EXPANDER (TCA9554PWR) - ON I2C0 BUS (GPIO 10/11) ----
// CRITICAL: GPIO expander controls LCD reset (EXIO_PIN2)!
#define GPIO_EXP_ADDR    0x20  // TCA9554PWR 7-bit I2C address
#define GPIO_EXP_I2C_ADDR GPIO_EXP_ADDR // Alias
#define GPIO_EXP_PORTS   8     // 8 I/O ports (P0-P7)

// GPIO Expander Pin Assignments (from Waveshare schematic)
#define GPIO_EXP_LCD_RST   2   // EXIO_PIN2 controls LCD reset

// TCA9554PWR Register Addresses
#define REG_EXP_INPUT    0x00  // Read input port status
#define REG_EXP_OUTPUT   0x01  // Write output port
#define REG_EXP_POLARITY 0x02  // Input polarity inversion
#define REG_EXP_CONFIG   0x03  // I/O direction (1=input, 0=output)

// GPIO Expander Port Bit Masks
#define GPIO_EXP_P0      (1 << 0) // Port 0
#define GPIO_EXP_P1      (1 << 1) // Port 1
#define GPIO_EXP_P2      (1 << 2) // Port 2
#define GPIO_EXP_P3      (1 << 3) // Port 3
#define GPIO_EXP_P4      (1 << 4) // Port 4
#define GPIO_EXP_P5      (1 << 5) // Port 5
#define GPIO_EXP_P6      (1 << 6) // Port 6
#define GPIO_EXP_P7      (1 << 7) // Port 7

// ---- AUDIO SYSTEM (I2S + PCM5101) - I2S0 ----
#define I2S_BCK          7     // Bit clock (GPIO 7) - NOTE: Shared with I2C1_SCL!
#define I2S_LRCK         6     // Left-Right clock (GPIO 6) - NOTE: Shared with I2C1_SDA!
#define I2S_DOUT         8     // Data out to PCM5101 (GPIO 8)
#define I2S_DIN          -1    // Data in (not used for speaker output)
#define I2S_MCLK         -1    // Master clock (not typically needed for PCM5101)

// I2S Configuration Constants
#define I2S_NUM          I2S_NUM_0
#define I2S_SAMPLE_RATE  44100        // Default 44.1 kHz
#define I2S_BITS_WIDTH   I2S_BITS_PER_SAMPLE_16BIT
#define I2S_CHANNEL      I2S_CHANNEL_STEREO
#define I2S_DMA_BUFFERS  8            // DMA buffer count
#define I2S_DMA_BUF_LEN  64           // Samples per buffer

// Deprecated aliases for backward compatibility
#define I2S_BCLK         I2S_BCK
#define I2S_LRC          I2S_LRCK

// ---- MICROPHONE (I2S Input) ----
#define MIC_DATA         39    // Microphone data input (GPIO 39)
#define MIC_CLK          -1    // TBD - Microphone clock (if separate)

// Deprecated alias
#define MIC_DATA_OLD     39

// ---- IMU SENSOR (QMI8658A) - I2C0 or I2C1 (TBD) ----
#define IMU_I2C_ADDR     0x6B  // QMI8658A primary I2C address (7-bit)
#define IMU_I2C_ALT      0x6A  // Alternative address if addr pin tied to GND
#define IMU_INT1         14    // Interrupt output 1 (GPIO 14, optional)
#define IMU_INT2         15    // Interrupt output 2 (GPIO 15, optional)

// QMI8658A Register Addresses
#define REG_IMU_CHIP_ID  0x00  // Chip ID (should read 0x05)
#define REG_IMU_REVISION 0x01  // Revision ID
#define REG_IMU_CTRL1    0x02  // Control 1 (power mode, accel range)
#define REG_IMU_CTRL2    0x03  // Control 2 (gyro range, output rate)
#define REG_IMU_ACCEL_X_L 0x05 // Accelerometer X low byte
#define REG_IMU_ACCEL_X_H 0x06 // Accelerometer X high byte
#define REG_IMU_ACCEL_Y_L 0x07 // Accelerometer Y low byte
#define REG_IMU_ACCEL_Y_H 0x08 // Accelerometer Y high byte
#define REG_IMU_ACCEL_Z_L 0x09 // Accelerometer Z low byte
#define REG_IMU_ACCEL_Z_H 0x0A // Accelerometer Z high byte
#define REG_IMU_GYRO_X_L 0x0B  // Gyroscope X low byte
#define REG_IMU_GYRO_X_H 0x0C  // Gyroscope X high byte
#define REG_IMU_GYRO_Y_L 0x0D  // Gyroscope Y low byte
#define REG_IMU_GYRO_Y_H 0x0E  // Gyroscope Y high byte
#define REG_IMU_GYRO_Z_L 0x0F  // Gyroscope Z low byte
#define REG_IMU_GYRO_Z_H 0x10  // Gyroscope Z high byte
#define REG_IMU_TEMP_L   0x11  // Temperature low byte
#define REG_IMU_TEMP_H   0x12  // Temperature high byte

// ---- POWER MANAGEMENT & BATTERY ----
#define BAT_ADC          4     // Battery level ADC pin (GPIO 4)
#define BAT_ADC_CHANNEL  ADC1_CHANNEL_3
#define BATTERY_ADC      BAT_ADC // Alias
#define BAT_CHG_STATUS   -1    // Charging status pin (if available)
#define POWER_BUTTON     10    // Power button (GPIO 10, if available)
#define CHARGE_STATUS    15    // Legacy - Charging status pin

// Battery Constants (millivolts)
#define BAT_FULL_MV      4200  // 4.2V when fully charged
#define BAT_EMPTY_MV     3000  // 3.0V when empty
#define BAT_CRITICAL_MV  2800  // Critical low voltage

// Deep Sleep Configuration
#define SLEEP_WAKEUP_EXT0_PIN  0   // GPIO 0 for external wakeup
#define SLEEP_WAKEUP_TIMER_US  300000000  // 5 minutes (300 seconds)

// ---- UART / SERIAL ----
#define UART_NUM         UART_NUM_0
#define UART_TX          43    // UART0 TX pin (GPIO 43)
#define UART_RX          44    // UART0 RX pin (GPIO 44)
#define UART_BAUD        115200
#define UART_BUFFER_SIZE 256

// ---- SD CARD (not currently used via SPI, uses I2C interface) ----
#define SD_CLK           14    // SPI Clock (legacy, not currently used)
#define SD_CMD           17    // SPI Command (legacy, not currently used)
#define SD_D0            16    // SPI Data 0 (legacy, not currently used)
#define SD_CS            -1    // Chip select (not applicable for current design)
#define SD_MOSI          -1    // SPI MOSI (not currently used)
#define SD_MISO          -1    // SPI MISO (not currently used)

// Note: Current device stores data on TF card mounted via I2C interface

// ---- SPIFFS / INTERNAL FLASH ----
#define SPIFFS_MOUNT_PT  "/spiffs"
#define SPIFFS_SIZE      (1 * 1024 * 1024)  // 1MB
#define SPIFFS_PARTITION "spiffs"

// ============================================================================
// BOOT/STRAPPING PINS - DO NOT USE FOR I/O!
// ============================================================================
// These pins control boot mode on power-up. Using them can cause boot issues.
// Available GPIO but NOT RECOMMENDED for normal use:
// GPIO 0 (LOW = download mode), GPIO 2 (reserved), GPIO 8-9 (reserved),
// GPIO 12-13 (reserved for VDD_SPI)

// ============================================================================
// UNUSED GPIO PINS (Available for Future Custom Expansion)
// ============================================================================
// GPIO 11, 12, 16, 19, 20, 22-40 (except listed above), 47-48
// See .cursor/rules GPIO Pinout Reference for complete unused list

// ============================================================================
// SYSTEM CONFIGURATION
// ============================================================================

// Display Dimensions (for circular 360x360 display)
// NOTE: SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_RADIUS, SCREEN_CENTER_X/Y
// are defined as constexpr in DisplayDriver.h - use those instead

// Performance
#define TARGET_FPS          30
#define FRAME_TIME_MS       (1000 / TARGET_FPS)

// UI Configuration (use numeric literals to avoid macro-based color dependencies)
#define BORDER_WIDTH        10
#define BORDER_COLOR        0x001F  // TFT_BLUE as raw hex
#define NOTIFICATION_RADIUS 170

// Hexagonal Grid Configuration
#define HEX_ITEM_RADIUS     40
#define HEX_SPACING         10

// Home Menu Grid (Apple Watch style)
#define CENTER_ICON_SIZE    80   // Center app icon size
#define RING1_ICON_SIZE     60   // First ring icon size
#define RING2_ICON_SIZE     50   // Second ring icon size
#define RING1_RADIUS        90   // Distance from center to ring 1
#define RING2_RADIUS        160  // Distance from center to ring 2
#define RING1_COUNT         6    // Number of icons in ring 1
#define RING2_COUNT         12   // Number of icons in ring 2

// PIN Entry Configuration
#define PIN_LENGTH          4    // 4-digit PIN
#define MAX_PIN_ATTEMPTS    3    // Lockout after 3 failed attempts
#define LOCKOUT_DURATION_MS 30000 // 30 second lockout
#define PIN_DOT_RADIUS      10   // Size of PIN indicator dots
#define PIN_DOT_SPACING     30   // Space between dots
#define NUMBER_BUTTON_SIZE  60   // Size of number pad buttons
#define NUMBER_BUTTON_SPACING 10 // Space between buttons

// Session Configuration
#define SESSION_TIMEOUT_MS  300000  // 5 minutes inactivity timeout

// Touch Sensitivity
#define TOUCH_DEADZONE      5
#define DRAG_THRESHOLD      10
#define SWIPE_THRESHOLD     50
#define TAP_MAX_DURATION    300  // ms

// Database Configuration
#define DB_PATH             "/database/esp-assistant.db"  // Path on SD card (matches data/ folder)
// Note: Encryption key is auto-generated and stored securely in ESP32 NVS (see DatabaseService)

// Asset Configuration
#define ASSET_BASE_PATH         "/assets"
#define ASSET_ICONS_PATH        "/assets/icons"
#define ASSET_ICONS_APPS_PATH   "/assets/icons/apps"
#define ASSET_ICONS_ACTIONS_PATH "/assets/icons/actions"
#define ASSET_IMAGES_PATH       "/assets/images"
#define ASSET_IMAGES_USER_PATH  "/assets/images/user"

// Wi-Fi Configuration
#define WIFI_TIMEOUT_MS     10000

// Debug Configuration
#define DEBUG_ENABLED       1
#define SERIAL_BAUD         115200

#if DEBUG_ENABLED
    #define DEBUG_PRINT(x)    Serial.print(x)
    #define DEBUG_PRINTLN(x)  Serial.println(x)
    #define DEBUG_PRINTF(...) Serial.printf(__VA_ARGS__)
#else
    #define DEBUG_PRINT(x)
    #define DEBUG_PRINTLN(x)
    #define DEBUG_PRINTF(...)
#endif

// ============================================================================
// COLOR DEFINITIONS
// ============================================================================

// Custom color palette (RGB565 format)
#define COLOR_BACKGROUND    0x0000  // Black
#define COLOR_PRIMARY       0x001F  // Blue
#define COLOR_SECONDARY     0x7BEF  // Light Gray
#define COLOR_ACCENT        0xFD20  // Orange
#define COLOR_TEXT          0xFFFF  // White
#define COLOR_TEXT_DIM      0x7BEF  // Gray
#define COLOR_SUCCESS       0x07E0  // Green
#define COLOR_WARNING       0xFFE0  // Yellow
#define COLOR_ERROR         0xF800  // Red

// ============================================================================
// APP IDENTIFIERS
// ============================================================================

enum AppId {
    APP_NONE = 0,
    APP_SLACK,
    APP_SPOTIFY,
    APP_HOME_ASSISTANT,
    APP_AI_ASSISTANT,
    APP_WEATHER,
    APP_CALENDAR,
    APP_SETTINGS
};

// ============================================================================
// TOUCH EVENT HANDLING
// ============================================================================

/**
 * @struct TouchEventData
 * @brief Complete touch event with coordinates and type information
 */
struct TouchEventData {
    enum Type {
        NONE,
        TAP,
        LONG_PRESS,
        DRAG,
        SWIPE_LEFT,
        SWIPE_RIGHT,
        SWIPE_UP,
        SWIPE_DOWN
    };

    Type type;              ///< Event type
    int16_t x;              ///< Touch X coordinate
    int16_t y;              ///< Touch Y coordinate
    uint32_t timestamp;     ///< When event occurred (milliseconds)
};

// Legacy: Simple touch event enum (for basic detection)
enum TouchEvent {
    TOUCH_NONE = 0,
    TAP,
    LONG_PRESS,
    DRAG_START,
    DRAG_MOVE,
    DRAG_END,
    DOUBLE_TAP,
    SWIPE_UP,
    SWIPE_DOWN,
    SWIPE_LEFT,
    SWIPE_RIGHT
};

// ============================================================================
// SYSTEM LIMITS
// ============================================================================

#define MAX_USERS           5
#define MAX_APPS_PER_USER   10
#define MAX_NOTIFICATIONS   20
#define MAX_GRID_ITEMS      19  // 1 center + 6 + 12 in hexagonal pattern

#endif // CONFIG_H
