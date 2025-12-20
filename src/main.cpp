/**
 * @file main.cpp
 * @brief ESP32-S3-Touch-LCD-1.85C Main Application Entry Point
 *
 * This is the main entry point following the project constitution.
 * Hardware initialization is delegated to the appropriate HAL classes.
 *
 * Boot sequence:
 * 1. Initialize Serial for debugging
 * 2. Initialize Display HAL
 * 3. Run Display Health Check (RED -> GREEN -> BLUE -> WHITE -> BLACK)
 * 4. Load Login Screen (user selection)
 */

#include <Arduino.h>
#include "hardware/display/DisplayDriver.h"
#include "health/DisplayHealthCheck.h"

// Application states
enum class AppState {
    BOOTING,
    HEALTH_CHECK,
    LOGIN_SCREEN,
    HOME_SCREEN,
    ERROR
};

static AppState g_currentState = AppState::BOOTING;

// Forward declarations
void showLoginScreen();
void showErrorScreen(const char* message);

void setup() {
    // Initialize Serial first for debugging
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n========================================");
    Serial.println("ESP32-S3-Touch-LCD-1.85C Starting...");
    Serial.println("========================================");

    // ========================================
    // Step 1: Initialize Display HAL
    // ========================================
    Serial.println("\n[BOOT] Initializing Display...");

    DisplayDriver& display = DisplayDriver::getInstance();

    if (!display.init()) {
        Serial.println("[BOOT] ERROR: Display initialization failed!");
        g_currentState = AppState::ERROR;
        showErrorScreen("Display Init Failed");
        return;
    }

    Serial.println("[BOOT] Display initialized successfully");

    // ========================================
    // Step 2: Run Display Health Check
    // ========================================
    g_currentState = AppState::HEALTH_CHECK;

    // Print display info
    DisplayHealthCheck::printDisplayInfo();

    // Run the color cycle health check (500ms per color for faster boot)
    Serial.println("\n[BOOT] Running Display Health Check...");

    bool healthCheckPassed = DisplayHealthCheck::runColorCycleTest(500);

    if (!healthCheckPassed) {
        Serial.println("[BOOT] ERROR: Display health check failed!");
        g_currentState = AppState::ERROR;
        showErrorScreen("Health Check Failed");
        return;
    }

    Serial.println("[BOOT] Display health check PASSED");

    // ========================================
    // Step 3: Load Login Screen
    // ========================================
    g_currentState = AppState::LOGIN_SCREEN;
    showLoginScreen();

    Serial.println("\n========================================");
    Serial.println("Boot Complete - Ready for Input");
    Serial.println("========================================\n");
}

void loop() {
    // Handle different application states
    switch (g_currentState) {
        case AppState::LOGIN_SCREEN:
            // TODO: Handle touch input for login
            // TODO: Poll touch controller for user selection
            break;

        case AppState::HOME_SCREEN:
            // TODO: Handle home screen interactions
            break;

        case AppState::ERROR:
            // Stay in error state - device needs attention
            break;

        default:
            break;
    }

    // Simple heartbeat for monitoring
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 5000) {
        lastPrint = millis();
        Serial.printf("[HEARTBEAT] %lu ms | State: %d\n",
                      millis(), static_cast<int>(g_currentState));
    }

    delay(100);
}

/**
 * @brief Display the login screen
 *
 * Shows a placeholder login screen with "SELECT USER" text.
 * This is a simplified version until full LoginView is integrated.
 */
void showLoginScreen() {
    Serial.println("\n[UI] Showing Login Screen...");

    DisplayDriver& display = DisplayDriver::getInstance();

    // Clear to dark blue background
    display.fillScreen(0x000A);  // Very dark blue

    // Draw a simple placeholder UI
    // Center area for user icons (lighter blue)
    int centerBoxSize = 200;
    int centerX = (SCREEN_WIDTH - centerBoxSize) / 2;
    int centerY = (SCREEN_HEIGHT - centerBoxSize) / 2;
    display.fillRect(centerX, centerY, centerBoxSize, centerBoxSize, 0x0015);  // Dark blue

    // Draw border around center area
    display.fillRect(centerX, centerY, centerBoxSize, 2, COLOR_BLUE);  // Top
    display.fillRect(centerX, centerY + centerBoxSize - 2, centerBoxSize, 2, COLOR_BLUE);  // Bottom
    display.fillRect(centerX, centerY, 2, centerBoxSize, COLOR_BLUE);  // Left
    display.fillRect(centerX + centerBoxSize - 2, centerY, 2, centerBoxSize, COLOR_BLUE);  // Right

    // Draw a simple user icon placeholder (circle)
    int iconRadius = 40;
    int iconCenterX = SCREEN_CENTER_X;
    int iconCenterY = SCREEN_CENTER_Y - 20;

    // Draw circular placeholder for user icon (using filled rect approximation)
    for (int y = -iconRadius; y <= iconRadius; y++) {
        int halfWidth = (int)sqrt(iconRadius * iconRadius - y * y);
        display.fillRect(iconCenterX - halfWidth, iconCenterY + y, halfWidth * 2, 1, COLOR_CYAN);
    }

    Serial.println("[UI] Login Screen Ready - Waiting for user selection");
    Serial.println("[UI] (Touch integration pending)");
}

/**
 * @brief Display an error screen
 * @param message Error message to display
 */
void showErrorScreen(const char* message) {
    Serial.printf("\n[ERROR] %s\n", message);

    DisplayDriver& display = DisplayDriver::getInstance();

    if (display.isInitialized()) {
        // Fill screen with dark red
        display.fillScreen(0x4000);  // Dark red

        // TODO: Draw error icon and text when text rendering is available
    }

    // Halt with error indication
    while (1) {
        Serial.printf("[ERROR] Device halted: %s\n", message);
        delay(5000);
    }
}
