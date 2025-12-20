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

void DisplayDriver::drawPixel(int x, int y, uint16_t color)
{
    if (!m_initialized) return;
    if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) return;
    
    LCD_Fill(x, y, x + 1, y + 1, color);
}

void DisplayDriver::fillCircle(int cx, int cy, int radius, uint16_t color)
{
    if (!m_initialized) return;
    
    for (int y = -radius; y <= radius; y++) {
        for (int x = -radius; x <= radius; x++) {
            if (x * x + y * y <= radius * radius) {
                int px = cx + x;
                int py = cy + y;
                if (px >= 0 && px < SCREEN_WIDTH && py >= 0 && py < SCREEN_HEIGHT) {
                    LCD_Fill(px, py, px + 1, py + 1, color);
                }
            }
        }
    }
}

void DisplayDriver::drawCircle(int cx, int cy, int radius, uint16_t color)
{
    if (!m_initialized) return;
    
    int x = radius;
    int y = 0;
    int err = 0;
    
    while (x >= y) {
        drawPixel(cx + x, cy + y, color);
        drawPixel(cx + y, cy + x, color);
        drawPixel(cx - y, cy + x, color);
        drawPixel(cx - x, cy + y, color);
        drawPixel(cx - x, cy - y, color);
        drawPixel(cx - y, cy - x, color);
        drawPixel(cx + y, cy - x, color);
        drawPixel(cx + x, cy - y, color);
        
        if (err <= 0) {
            y += 1;
            err += 2 * y + 1;
        }
        if (err > 0) {
            x -= 1;
            err -= 2 * x + 1;
        }
    }
}

// Simple 5x7 font for basic text rendering
static const uint8_t font5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // Space
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // !
    {0x00, 0x07, 0x00, 0x07, 0x00}, // "
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // #
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // $
    {0x23, 0x13, 0x08, 0x64, 0x62}, // %
    {0x36, 0x49, 0x55, 0x22, 0x50}, // &
    {0x00, 0x05, 0x03, 0x00, 0x00}, // '
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // (
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // )
    {0x08, 0x2A, 0x1C, 0x2A, 0x08}, // *
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // +
    {0x00, 0x50, 0x30, 0x00, 0x00}, // ,
    {0x08, 0x08, 0x08, 0x08, 0x08}, // -
    {0x00, 0x60, 0x60, 0x00, 0x00}, // .
    {0x20, 0x10, 0x08, 0x04, 0x02}, // /
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
    {0x00, 0x36, 0x36, 0x00, 0x00}, // :
    {0x00, 0x56, 0x36, 0x00, 0x00}, // ;
    {0x08, 0x14, 0x22, 0x41, 0x00}, // <
    {0x14, 0x14, 0x14, 0x14, 0x14}, // =
    {0x00, 0x41, 0x22, 0x14, 0x08}, // >
    {0x02, 0x01, 0x51, 0x09, 0x06}, // ?
    {0x32, 0x49, 0x79, 0x41, 0x3E}, // @
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // A
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // D
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
    {0x7F, 0x02, 0x04, 0x02, 0x7F}, // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
    {0x46, 0x49, 0x49, 0x49, 0x31}, // S
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // W
    {0x63, 0x14, 0x08, 0x14, 0x63}, // X
    {0x07, 0x08, 0x70, 0x08, 0x07}, // Y
    {0x61, 0x51, 0x49, 0x45, 0x43}, // Z
};

void DisplayDriver::drawText(int x, int y, const char* text, uint16_t color, uint8_t size)
{
    if (!m_initialized || !text) return;
    
    int cursorX = x;
    
    while (*text) {
        char c = *text++;
        
        // Map character to font index
        int idx = -1;
        if (c >= ' ' && c <= 'Z') {
            idx = c - ' ';
        } else if (c >= 'a' && c <= 'z') {
            idx = c - 'a' + ('A' - ' '); // Map lowercase to uppercase
        }
        
        if (idx >= 0 && idx < 59) {
            // Draw character
            for (int col = 0; col < 5; col++) {
                uint8_t line = font5x7[idx][col];
                for (int row = 0; row < 7; row++) {
                    if (line & (1 << row)) {
                        if (size == 1) {
                            drawPixel(cursorX + col, y + row, color);
                        } else {
                            fillRect(cursorX + col * size, y + row * size, size, size, color);
                        }
                    }
                }
            }
        }
        
        cursorX += 6 * size; // 5 pixels + 1 space
    }
}

void DisplayDriver::drawCenteredText(int y, const char* text, uint16_t color, uint8_t size)
{
    if (!text) return;
    
    int textWidth = strlen(text) * 6 * size;
    int x = (SCREEN_WIDTH - textWidth) / 2;
    drawText(x, y, text, color, size);
}
