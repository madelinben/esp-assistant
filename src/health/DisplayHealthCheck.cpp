/**
 * @file DisplayHealthCheck.cpp
 * @brief Implementation of display health check utilities
 *
 * Located in health/ directory per project constitution.
 */

#include "health/DisplayHealthCheck.h"
#include "hardware/display/DisplayDriver.h"
#include <Arduino.h>
#include <esp_log.h>

static const char* TAG = "DisplayHealthCheck";

// Test colors for color cycle (RGB565 format)
const uint16_t DisplayHealthCheck::TEST_COLORS[] = {
    COLOR_RED,
    COLOR_GREEN,
    COLOR_BLUE,
    COLOR_WHITE,
    COLOR_BLACK
};

const char* DisplayHealthCheck::TEST_COLOR_NAMES[] = {
    "RED",
    "GREEN",
    "BLUE",
    "WHITE",
    "BLACK"
};

const int DisplayHealthCheck::TEST_COLOR_COUNT = 5;

bool DisplayHealthCheck::runColorCycleTest(uint32_t delayMs)
{
    DisplayDriver& display = DisplayDriver::getInstance();

    if (!display.isInitialized()) {
        ESP_LOGE(TAG, "Display not initialized! Call DisplayDriver::init() first.");
        return false;
    }

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Starting Display Health Check");
    ESP_LOGI(TAG, "Color Cycle Test - %d colors", TEST_COLOR_COUNT);
    ESP_LOGI(TAG, "Delay: %lu ms per color", delayMs);
    ESP_LOGI(TAG, "========================================");

    for (int i = 0; i < TEST_COLOR_COUNT; i++) {
        ESP_LOGI(TAG, ">>> Filling %s (0x%04X) <<<",
                 TEST_COLOR_NAMES[i], TEST_COLORS[i]);

        display.fillScreen(TEST_COLORS[i]);
        vTaskDelay(pdMS_TO_TICKS(delayMs));
    }

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Color Cycle Test Complete - PASSED");
    ESP_LOGI(TAG, "========================================");

    return true;
}

void DisplayHealthCheck::fillTestColor(uint16_t color)
{
    DisplayDriver& display = DisplayDriver::getInstance();

    if (!display.isInitialized()) {
        ESP_LOGE(TAG, "Display not initialized!");
        return;
    }

    ESP_LOGI(TAG, "Filling screen with color 0x%04X", color);
    display.fillScreen(color);
}

void DisplayHealthCheck::drawColorBars()
{
    DisplayDriver& display = DisplayDriver::getInstance();

    if (!display.isInitialized()) {
        ESP_LOGE(TAG, "Display not initialized!");
        return;
    }

    ESP_LOGI(TAG, "Drawing color bars...");

    const uint16_t colors[] = {
        COLOR_BLACK, COLOR_WHITE, COLOR_RED, COLOR_GREEN,
        COLOR_BLUE, COLOR_CYAN, COLOR_MAGENTA, COLOR_YELLOW
    };
    const int numColors = 8;
    const int barWidth = SCREEN_WIDTH / numColors;

    for (int i = 0; i < numColors; i++) {
        display.fillRect(i * barWidth, 0, barWidth, SCREEN_HEIGHT, colors[i]);
    }

    ESP_LOGI(TAG, "Color bars complete");
}

void DisplayHealthCheck::drawGradient()
{
    DisplayDriver& display = DisplayDriver::getInstance();

    if (!display.isInitialized()) {
        ESP_LOGE(TAG, "Display not initialized!");
        return;
    }

    ESP_LOGI(TAG, "Drawing gradient...");

    // Draw horizontal gradient from black to white
    for (int x = 0; x < SCREEN_WIDTH; x++) {
        // Calculate grayscale value (0-255)
        uint8_t gray = (x * 255) / SCREEN_WIDTH;

        // Convert to RGB565: R5G6B5
        // Use the same value for R, G, B (grayscale)
        uint16_t r = (gray >> 3) & 0x1F;  // 5 bits
        uint16_t g = (gray >> 2) & 0x3F;  // 6 bits
        uint16_t b = (gray >> 3) & 0x1F;  // 5 bits
        uint16_t color = (r << 11) | (g << 5) | b;

        // Draw vertical line
        display.fillRect(x, 0, 1, SCREEN_HEIGHT, color);
    }

    ESP_LOGI(TAG, "Gradient complete");
}

void DisplayHealthCheck::drawGrid(int gridSize)
{
    DisplayDriver& display = DisplayDriver::getInstance();

    if (!display.isInitialized()) {
        ESP_LOGE(TAG, "Display not initialized!");
        return;
    }

    ESP_LOGI(TAG, "Drawing grid (size: %d)...", gridSize);

    // Fill with black background
    display.fillScreen(COLOR_BLACK);

    // Draw vertical lines
    for (int x = 0; x < SCREEN_WIDTH; x += gridSize) {
        display.fillRect(x, 0, 1, SCREEN_HEIGHT, COLOR_WHITE);
    }

    // Draw horizontal lines
    for (int y = 0; y < SCREEN_HEIGHT; y += gridSize) {
        display.fillRect(0, y, SCREEN_WIDTH, 1, COLOR_WHITE);
    }

    // Draw center crosshair in red
    display.fillRect(SCREEN_CENTER_X - 1, 0, 2, SCREEN_HEIGHT, COLOR_RED);
    display.fillRect(0, SCREEN_CENTER_Y - 1, SCREEN_WIDTH, 2, COLOR_RED);

    ESP_LOGI(TAG, "Grid complete");
}

void DisplayHealthCheck::drawCircularBorder(uint16_t color, int thickness)
{
    DisplayDriver& display = DisplayDriver::getInstance();

    if (!display.isInitialized()) {
        ESP_LOGE(TAG, "Display not initialized!");
        return;
    }

    ESP_LOGI(TAG, "Drawing circular border (color: 0x%04X, thickness: %d)...",
             color, thickness);

    // Clear screen first
    display.fillScreen(COLOR_BLACK);

    // Fill the entire screen with the border color
    display.fillScreen(color);

    ESP_LOGI(TAG, "Circular border complete (simplified version)");
}

void DisplayHealthCheck::printDisplayInfo()
{
    DisplayDriver& display = DisplayDriver::getInstance();

    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Display Information");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Resolution: %dx%d pixels", SCREEN_WIDTH, SCREEN_HEIGHT);
    ESP_LOGI(TAG, "Center: (%d, %d)", SCREEN_CENTER_X, SCREEN_CENTER_Y);
    ESP_LOGI(TAG, "Radius: %d pixels", SCREEN_RADIUS);
    ESP_LOGI(TAG, "Color depth: 16-bit (RGB565)");
    ESP_LOGI(TAG, "Interface: QSPI (ST77916)");
    ESP_LOGI(TAG, "Initialized: %s", display.isInitialized() ? "Yes" : "No");
    ESP_LOGI(TAG, "Brightness: %d%%", display.getBrightness());
    ESP_LOGI(TAG, "========================================");
}

bool DisplayHealthCheck::isDisplayHealthy()
{
    DisplayDriver& display = DisplayDriver::getInstance();
    return display.isInitialized();
}
