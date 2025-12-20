/**
 * @file DisplayDriver.cpp
 * @brief Implementation of the DisplayDriver class
 *
 * Wraps the low-level ST77916 QSPI driver from the WaveshareDrivers library.
 */

#include "hardware/display/DisplayDriver.h"
#include <Arduino.h>
#include <esp_log.h>

// Include the Waveshare driver library
#include "I2CDriver.h"
#include "TCA9554PWR.h"
#include "DisplayST77916.h"

// Include esp_lcd for panel handle
extern "C" {
    #include "esp_lcd_panel_ops.h"
}

// Panel handle is defined in DisplayST77916.cpp
extern esp_lcd_panel_handle_t panel_handle;

static const char* TAG = "DisplayDriver";

DisplayDriver::DisplayDriver()
    : m_initialized(false)
    , m_brightness(50)
{
}

DisplayDriver::~DisplayDriver()
{
    // Cleanup if needed
}

DisplayDriver& DisplayDriver::getInstance()
{
    static DisplayDriver instance;
    return instance;
}

bool DisplayDriver::init()
{
    if (m_initialized) {
        ESP_LOGW(TAG, "Display already initialized");
        return true;
    }

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Initializing Display Driver");
    ESP_LOGI(TAG, "========================================");

    // Step 1: Initialize I2C (required for GPIO expander)
    ESP_LOGI(TAG, "Step 1: Initializing I2C...");
    I2C_Init();

    // Step 2: Initialize GPIO expander (controls LCD reset)
    ESP_LOGI(TAG, "Step 2: Initializing GPIO expander...");
    TCA9554PWR_Init(0x00);

    // Step 3: Initialize backlight
    ESP_LOGI(TAG, "Step 3: Initializing backlight...");
    Backlight_Init();

    // Step 4: Initialize ST77916 display (includes QSPI setup and panel init)
    ESP_LOGI(TAG, "Step 4: Initializing ST77916 display...");
    ST77916_Init();

    m_initialized = true;
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Display initialization complete");
    ESP_LOGI(TAG, "========================================");

    return true;
}

void DisplayDriver::fillScreen(uint16_t color)
{
    if (!m_initialized) {
        ESP_LOGE(TAG, "Display not initialized!");
        return;
    }

    LCD_Fill(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, color);
}

void DisplayDriver::fillRect(int x, int y, int width, int height, uint16_t color)
{
    if (!m_initialized) {
        ESP_LOGE(TAG, "Display not initialized!");
        return;
    }

    // Clamp to screen bounds
    if (x < 0) { width += x; x = 0; }
    if (y < 0) { height += y; y = 0; }
    if (x + width > SCREEN_WIDTH) width = SCREEN_WIDTH - x;
    if (y + height > SCREEN_HEIGHT) height = SCREEN_HEIGHT - y;

    if (width <= 0 || height <= 0) return;

    LCD_Fill(x, y, x + width, y + height, color);
}

void DisplayDriver::drawBitmap(int x, int y, int width, int height, const uint16_t* data)
{
    if (!m_initialized || panel_handle == NULL) {
        ESP_LOGE(TAG, "Display not initialized!");
        return;
    }

    // Use esp_lcd panel API for bitmap drawing
    esp_lcd_panel_draw_bitmap(panel_handle, x, y, x + width, y + height, data);
}

void DisplayDriver::setBrightness(uint8_t brightness)
{
    if (brightness > 100) brightness = 100;
    m_brightness = brightness;
    Set_Backlight(brightness);
}

void DisplayDriver::setDisplayOn(bool on)
{
    if (panel_handle != NULL) {
        esp_lcd_panel_disp_on_off(panel_handle, on);
    }
}

void* DisplayDriver::getPanelHandle() const
{
    return (void*)panel_handle;
}
