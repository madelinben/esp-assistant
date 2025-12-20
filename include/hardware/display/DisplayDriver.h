#pragma once
/**
 * @file DisplayDriver.h
 * @brief Hardware abstraction layer for the ST77916 QSPI display
 *
 * This class provides a clean interface for display operations,
 * hiding the low-level ST77916 QSPI driver implementation.
 *
 * Follows the Singleton pattern as there is only one display.
 */

#include <stdint.h>
#include <stdbool.h>

// Display constants
constexpr int SCREEN_WIDTH = 360;
constexpr int SCREEN_HEIGHT = 360;
constexpr int SCREEN_CENTER_X = SCREEN_WIDTH / 2;
constexpr int SCREEN_CENTER_Y = SCREEN_HEIGHT / 2;
constexpr int SCREEN_RADIUS = SCREEN_WIDTH / 2;

// Color definitions (RGB565 format)
constexpr uint16_t COLOR_BLACK = 0x0000;
constexpr uint16_t COLOR_WHITE = 0xFFFF;
constexpr uint16_t COLOR_RED = 0xF800;
constexpr uint16_t COLOR_GREEN = 0x07E0;
constexpr uint16_t COLOR_BLUE = 0x001F;
constexpr uint16_t COLOR_CYAN = 0x07FF;
constexpr uint16_t COLOR_MAGENTA = 0xF81F;
constexpr uint16_t COLOR_YELLOW = 0xFFE0;
constexpr uint16_t COLOR_ORANGE = 0xFB20;

class DisplayDriver {
public:
    /**
     * @brief Get the singleton instance
     * @return Reference to the DisplayDriver instance
     */
    static DisplayDriver& getInstance();

    /**
     * @brief Initialize the display hardware
     * @return true if initialization successful
     */
    bool init();

    /**
     * @brief Check if display is initialized
     * @return true if initialized
     */
    bool isInitialized() const { return m_initialized; }

    /**
     * @brief Fill the entire screen with a solid color
     * @param color RGB565 color value
     */
    void fillScreen(uint16_t color);

    /**
     * @brief Fill a rectangular region with a solid color
     * @param x Start X coordinate
     * @param y Start Y coordinate
     * @param width Width of region
     * @param height Height of region
     * @param color RGB565 color value
     */
    void fillRect(int x, int y, int width, int height, uint16_t color);

    /**
     * @brief Draw a bitmap to the screen
     * @param x Start X coordinate
     * @param y Start Y coordinate
     * @param width Width of bitmap
     * @param height Height of bitmap
     * @param data Pointer to RGB565 pixel data
     */
    void drawBitmap(int x, int y, int width, int height, const uint16_t* data);

    /**
     * @brief Draw a single pixel
     * @param x X coordinate
     * @param y Y coordinate
     * @param color RGB565 color value
     */
    void drawPixel(int x, int y, uint16_t color);

    /**
     * @brief Draw a filled circle
     * @param cx Center X coordinate
     * @param cy Center Y coordinate
     * @param radius Circle radius
     * @param color RGB565 color value
     */
    void fillCircle(int cx, int cy, int radius, uint16_t color);

    /**
     * @brief Draw a circle outline
     * @param cx Center X coordinate
     * @param cy Center Y coordinate
     * @param radius Circle radius
     * @param color RGB565 color value
     */
    void drawCircle(int cx, int cy, int radius, uint16_t color);

    /**
     * @brief Draw text at position
     * @param x X position
     * @param y Y position
     * @param text Text string to draw
     * @param color Text color (RGB565)
     * @param size Text size multiplier (1-4)
     */
    void drawText(int x, int y, const char* text, uint16_t color, uint8_t size = 1);

    /**
     * @brief Draw centered text
     * @param y Y position
     * @param text Text string to draw
     * @param color Text color (RGB565)
     * @param size Text size multiplier (1-4)
     */
    void drawCenteredText(int y, const char* text, uint16_t color, uint8_t size = 1);

    /**
     * @brief Set backlight brightness
     * @param brightness 0-100 (percentage)
     */
    void setBrightness(uint8_t brightness);

    /**
     * @brief Get current backlight brightness
     * @return Current brightness 0-100
     */
    uint8_t getBrightness() const { return m_brightness; }

    /**
     * @brief Turn display on or off
     * @param on true to turn on, false to turn off
     */
    void setDisplayOn(bool on);

    /**
     * @brief Get the esp_lcd panel handle for advanced operations
     * @return Panel handle (opaque pointer)
     */
    void* getPanelHandle() const;

    // Prevent copying
    DisplayDriver(const DisplayDriver&) = delete;
    DisplayDriver& operator=(const DisplayDriver&) = delete;

private:
    DisplayDriver();
    ~DisplayDriver();

    bool m_initialized;
    uint8_t m_brightness;
};
