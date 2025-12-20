/**
 * @file BootScreen.cpp
 * @brief Simplified boot test - draws directly without PSRAM buffer
 *
 * This version uses line-by-line rendering to avoid PSRAM allocation
 * issues during early boot. Tests display with solid colors.
 */

#include "views/BootScreen.h"
#include "hardware/gpio-expander/TCA9554PWR.h"
#include "config/Config.h"
#include <driver/spi_master.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include "hardware/display/esp_lcd_st77916.h"

// Display configuration
#define LCD_WIDTH                   360
#define LCD_HEIGHT                  360
#define LCD_SPI_HOST                SPI2_HOST
#define LCD_SPI_SCK                 40
#define LCD_SPI_DATA0               46
#define LCD_SPI_DATA1               45
#define LCD_SPI_DATA2               42
#define LCD_SPI_DATA3               41
#define LCD_SPI_CS                  21
#define LCD_TE                      18
#define LCD_BACKLIGHT_PIN           5
#define LCD_BL_PWM_CHANNEL          1
#define LCD_BL_PWM_FREQ             20000
#define LCD_BL_PWM_RESOLUTION       10
#define LCD_BL_PWM_DUTY             800  // 78% brightness

// Global panel handle
static esp_lcd_panel_handle_t panel_handle = NULL;

bool initBootScreen() {
    Serial.println("\n=== ESP32-S3 Touch LCD Boot Test ===");
    Serial.println("[Boot] Step 1: Initialize I2C...");

    // 1. Initialize I2C for GPIO expander
    Wire.begin(TOUCH_SDA, TOUCH_SCL);  // I2C: SDA=11, SCL=10
    delay(100);

    Serial.println("[Boot] Step 2: Initialize TCA9554PWR...");

    // 2. Initialize TCA9554PWR (all pins as outputs)
    TCA9554PWR_Init(0x00);
    delay(10);

    Serial.println("[Boot] Step 3: Reset display via EXIO2...");

    // 3. Reset display via I/O expander
    Set_EXIO(TCA9554_LCD_RST, Low);
    delay(10);
    Set_EXIO(TCA9554_LCD_RST, High);
    delay(50);

    Serial.println("[Boot] Step 4: Initialize backlight PWM...");

    // 4. Initialize backlight PWM
    ledcSetup(LCD_BL_PWM_CHANNEL, LCD_BL_PWM_FREQ, LCD_BL_PWM_RESOLUTION);
    ledcAttachPin(LCD_BACKLIGHT_PIN, LCD_BL_PWM_CHANNEL);
    ledcWrite(LCD_BL_PWM_CHANNEL, LCD_BL_PWM_DUTY);

    Serial.println("[Boot] Step 5: Configure TE pin...");

    // 5. Configure TE pin
    pinMode(LCD_TE, OUTPUT);
    digitalWrite(LCD_TE, HIGH);

    Serial.println("[Boot] Step 6: Initialize QSPI bus...");

    // 6. Initialize QSPI bus
    spi_bus_config_t bus_config = {};
    bus_config.data0_io_num = LCD_SPI_DATA0;
    bus_config.data1_io_num = LCD_SPI_DATA1;
    bus_config.sclk_io_num = LCD_SPI_SCK;
    bus_config.data2_io_num = LCD_SPI_DATA2;
    bus_config.data3_io_num = LCD_SPI_DATA3;
    bus_config.data4_io_num = -1;
    bus_config.data5_io_num = -1;
    bus_config.data6_io_num = -1;
    bus_config.data7_io_num = -1;
    bus_config.max_transfer_sz = 2048;
    bus_config.flags = SPICOMMON_BUSFLAG_MASTER;

    esp_err_t ret = spi_bus_initialize(LCD_SPI_HOST, &bus_config, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        Serial.printf("[Boot] ERROR: SPI bus init failed: %d\n", ret);
        return false;
    }
    Serial.println("[Boot] SPI bus initialized OK");

    Serial.println("[Boot] Step 7: Configure panel IO (QSPI mode)...");

    // 7. Configure panel IO (QSPI mode)
    esp_lcd_panel_io_spi_config_t io_config = {};
    io_config.cs_gpio_num = LCD_SPI_CS;
    io_config.dc_gpio_num = -1;
    io_config.spi_mode = 0;
    io_config.pclk_hz = 80 * 1000 * 1000;  // 80MHz
    io_config.trans_queue_depth = 10;
    io_config.on_color_trans_done = NULL;
    io_config.user_ctx = NULL;
    io_config.lcd_cmd_bits = 32;
    io_config.lcd_param_bits = 8;

    esp_lcd_panel_io_handle_t io_handle = NULL;
    ret = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_SPI_HOST, &io_config, &io_handle);
    if (ret != ESP_OK) {
        Serial.printf("[Boot] ERROR: Panel IO init failed: %d\n", ret);
        return false;
    }
    Serial.println("[Boot] Panel IO configured OK");

    Serial.println("[Boot] Step 8: Initialize ST77916 panel...");

    // 8. Configure ST77916 panel
    st77916_vendor_config_t vendor_config = {};
    vendor_config.init_cmds = NULL;
    vendor_config.init_cmds_size = 0;
    vendor_config.flags.use_qspi_interface = 1;

    esp_lcd_panel_dev_config_t panel_config = {};
    panel_config.reset_gpio_num = -1;  // Reset via I/O expander
    panel_config.bits_per_pixel = 16;  // RGB565
    panel_config.vendor_config = &vendor_config;

    ret = esp_lcd_new_panel_st77916(io_handle, &panel_config, &panel_handle);
    if (ret != ESP_OK) {
        Serial.printf("[Boot] ERROR: Panel init failed: %d\n", ret);
        return false;
    }
    Serial.println("[Boot] ST77916 panel created OK");

    Serial.println("[Boot] Step 9: Reset and initialize panel...");

    // 9. Reset, init, and turn on display
    esp_lcd_panel_reset(panel_handle);
    delay(120);

    esp_lcd_panel_init(panel_handle);
    delay(120);

    esp_lcd_panel_disp_off(panel_handle, false);  // Turn ON
    delay(50);

    Serial.println("[Boot] ✓ Display initialized successfully!");
    return true;
}

void showBootAnimation(uint32_t durationMs) {
    if (!panel_handle) {
        Serial.println("[Boot] ERROR: Panel not initialized!");
        return;
    }

    Serial.println("[Boot] Drawing test pattern...");

    // Allocate small line buffer (1 line only, no PSRAM needed)
    uint16_t* line_buffer = (uint16_t*)malloc(LCD_WIDTH * 2);
    if (!line_buffer) {
        Serial.println("[Boot] ERROR: Failed to allocate line buffer!");
        return;
    }

    // Draw solid color test - RED
    Serial.println("[Boot] Drawing RED screen...");
    for (int i = 0; i < LCD_WIDTH; i++) {
        line_buffer[i] = 0xF800;  // RED in RGB565
    }

    for (int y = 0; y < LCD_HEIGHT; y++) {
        // Byte swap for display
        for (int i = 0; i < LCD_WIDTH; i++) {
            uint16_t pixel = line_buffer[i];
            line_buffer[i] = (pixel >> 8) | (pixel << 8);
        }
        esp_lcd_panel_draw_bitmap(panel_handle, 0, y, LCD_WIDTH, y + 1, line_buffer);
    }

    delay(1000);

    // Draw GREEN
    Serial.println("[Boot] Drawing GREEN screen...");
    for (int i = 0; i < LCD_WIDTH; i++) {
        line_buffer[i] = 0x07E0;  // GREEN in RGB565
    }

    for (int y = 0; y < LCD_HEIGHT; y++) {
        for (int i = 0; i < LCD_WIDTH; i++) {
            uint16_t pixel = line_buffer[i];
            line_buffer[i] = (pixel >> 8) | (pixel << 8);
        }
        esp_lcd_panel_draw_bitmap(panel_handle, 0, y, LCD_WIDTH, y + 1, line_buffer);
    }

    delay(1000);

    // Draw BLUE
    Serial.println("[Boot] Drawing BLUE screen...");
    for (int i = 0; i < LCD_WIDTH; i++) {
        line_buffer[i] = 0x001F;  // BLUE in RGB565
    }

    for (int y = 0; y < LCD_HEIGHT; y++) {
        for (int i = 0; i < LCD_WIDTH; i++) {
            uint16_t pixel = line_buffer[i];
            line_buffer[i] = (pixel >> 8) | (pixel << 8);
        }
        esp_lcd_panel_draw_bitmap(panel_handle, 0, y, LCD_WIDTH, y + 1, line_buffer);
    }

    delay(1000);

    free(line_buffer);
    Serial.println("[Boot] ✓ Test pattern complete!");
}

void clearBootScreen() {
    if (!panel_handle) return;

    Serial.println("[Boot] Clearing screen to BLACK...");

    uint16_t* line_buffer = (uint16_t*)malloc(LCD_WIDTH * 2);
    if (!line_buffer) return;

    memset(line_buffer, 0, LCD_WIDTH * 2);

    for (int y = 0; y < LCD_HEIGHT; y++) {
        esp_lcd_panel_draw_bitmap(panel_handle, 0, y, LCD_WIDTH, y + 1, line_buffer);
    }

    free(line_buffer);
    Serial.println("[Boot] Screen cleared");
}
