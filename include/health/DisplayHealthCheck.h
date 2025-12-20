#pragma once
/**
 * @file DisplayHealthCheck.h
 * @brief Display health check and test pattern utilities
 *
 * Provides test patterns to verify display functionality including:
 * - Solid color fills (RED, GREEN, BLUE, WHITE, BLACK)
 * - Color bar test pattern
 * - Gradient test pattern
 * - Circular mask verification
 *
 * Located in health/ directory per project constitution.
 */

#include <stdint.h>

/**
 * @brief Display health check test patterns
 *
 * Usage:
 * @code
 * bool passed = DisplayHealthCheck::runColorCycleTest();
 * if (passed) {
 *     // Proceed to login screen
 * }
 * @endcode
 */
class DisplayHealthCheck {
public:
    /**
     * @brief Run a full color cycle test
     *
     * Fills the screen with each color for the specified duration:
     * RED -> GREEN -> BLUE -> WHITE -> BLACK
     *
     * @param delayMs Delay between each color in milliseconds (default 500)
     * @return true if health check passed (display is working)
     */
    static bool runColorCycleTest(uint32_t delayMs = 500);

    /**
     * @brief Fill screen with a single test color
     * @param color RGB565 color value
     */
    static void fillTestColor(uint16_t color);

    /**
     * @brief Draw vertical color bars across the screen
     *
     * Draws 8 vertical bars: Black, White, Red, Green, Blue, Cyan, Magenta, Yellow
     */
    static void drawColorBars();

    /**
     * @brief Draw a gradient test pattern
     *
     * Draws horizontal gradient from black to white
     */
    static void drawGradient();

    /**
     * @brief Draw a grid pattern for alignment testing
     * @param gridSize Size of each grid cell in pixels
     */
    static void drawGrid(int gridSize = 20);

    /**
     * @brief Draw circular border to verify round display masking
     * @param color Border color
     * @param thickness Border thickness in pixels
     */
    static void drawCircularBorder(uint16_t color, int thickness = 5);

    /**
     * @brief Print display info to serial
     */
    static void printDisplayInfo();

    /**
     * @brief Check if display is healthy (initialized and responding)
     * @return true if display is healthy
     */
    static bool isDisplayHealthy();

private:
    // Test colors for color cycle
    static const uint16_t TEST_COLORS[];
    static const char* TEST_COLOR_NAMES[];
    static const int TEST_COLOR_COUNT;
};
