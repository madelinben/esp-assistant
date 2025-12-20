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
 * 3. Run Display Health Check (RED -> GREEN -> BLUE -> WHITE)
 * 4. Initialize Touch, Auth, Navigation
 * 5. Load Login Screen
 */

#include <Arduino.h>
#include "config/Config.h"
#include "hardware/display/DisplayDriver.h"
#include "hardware/storage/SDCardDriver.h"
#include "health/DisplayHealthCheck.h"
#include "controllers/NavigationController.h"
#include "controllers/TouchController.h"
#include "controllers/AuthController.h"
#include "services/DatabaseService.h"
#include "views/pages/LoginView.h"
#include "views/pages/HomeMenuView.h"
#include "views/pages/PinEntryView.h"

// Application states
enum class AppState {
    BOOTING,
    HEALTH_CHECK,
    INITIALIZING,
    RUNNING,
    ERROR
};

static AppState g_currentState = AppState::BOOTING;
static unsigned long g_lastHeartbeat = 0;

// Forward declarations
void initializeSubsystems();
void registerRoutes();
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
        // Can't show error on display if it failed
        while (1) {
            Serial.println("[ERROR] Display init failed - halted");
            delay(5000);
        }
    }

    Serial.println("[BOOT] Display initialized successfully");

    // ========================================
    // Step 2: Run Display Health Check
    // ========================================
    g_currentState = AppState::HEALTH_CHECK;

    DisplayHealthCheck::printDisplayInfo();

    Serial.println("\n[BOOT] Running Display Health Check...");
    bool healthCheckPassed = DisplayHealthCheck::runColorCycleTest(300);  // 300ms per color

    if (!healthCheckPassed) {
        Serial.println("[BOOT] ERROR: Display health check failed!");
        g_currentState = AppState::ERROR;
        showErrorScreen("Health Check Failed");
        return;
    }

    Serial.println("[BOOT] Display health check PASSED");

    // ========================================
    // Step 3: Initialize Subsystems
    // ========================================
    g_currentState = AppState::INITIALIZING;
    initializeSubsystems();

    // ========================================
    // Step 4: Start Application
    // ========================================
    g_currentState = AppState::RUNNING;

    // Register routes
    registerRoutes();

    // Navigate to login screen
    Serial.println("[BOOT] Navigating to Login screen...");
    NavigationController::getInstance().navigateTo("/login", true);

    Serial.println("\n========================================");
    Serial.println("Boot Complete - Application Running");
    Serial.println("========================================\n");
}

void loop() {
    if (g_currentState != AppState::RUNNING) {
        delay(100);
        return;
    }

    // Update touch input
    #if FEATURE_TOUCH_INIT
    TouchController& touch = TouchController::getInstance();
    touch.update();

    // Pass touch events to navigation
    TouchEvent event = touch.getLastEvent();
    if (event != TOUCH_NONE) {
        TouchPoint pt = touch.getCurrentTouch();

        // Only log significant events (not DRAG_MOVE which fires every frame)
        if (event != DRAG_MOVE) {
            const char* eventNames[] = {"NONE", "TAP", "LONG_PRESS", "DRAG_START", "DRAG_MOVE", "DRAG_END"};
            Serial.printf("[TOUCH] %s at (%d, %d)\n", eventNames[event], pt.x, pt.y);
        }

        NavigationController::getInstance().handleTouch(event);

        // Refresh auth session on any touch
        AuthController::getInstance().refreshSession();
    }
    #endif

    // Update navigation/current page
    NavigationController::getInstance().update();

    // Render current page
    NavigationController::getInstance().render();

    // Check session expiry
    if (AuthController::getInstance().isAuthenticated() &&
        AuthController::getInstance().isSessionExpired()) {
        Serial.println("[MAIN] Session expired - logging out");
        AuthController::getInstance().logout();
        NavigationController::getInstance().navigateTo("/login", true);
    }

    // Heartbeat logging
    if (millis() - g_lastHeartbeat > 10000) {
        g_lastHeartbeat = millis();
        Serial.printf("[HEARTBEAT] %lu ms | Page: %s | Auth: %s\n",
                      millis(),
                      NavigationController::getInstance().getCurrentPage() ?
                          NavigationController::getInstance().getCurrentPage()->getName() : "none",
                      AuthController::getInstance().isAuthenticated() ? "yes" : "no");
    }

    delay(16);  // ~60 FPS frame rate limit
}

void initializeSubsystems() {
    Serial.println("\n[INIT] Initializing subsystems...");
    Serial.println("[INIT] ========================================");

    // Initialize SD card storage FIRST (required before database)
    #if FEATURE_STORAGE_INIT
    Serial.println("[INIT] Step 1: SD Card storage...");
    if (!SDCardDriver::getInstance().init()) {
        Serial.println("[INIT] ERROR: SD Card init failed!");
        Serial.println("[INIT] Check: SD card inserted? FAT32 format?");
    } else {
        Serial.println("[INIT] SD Card: OK");
        // List database directory to verify
        if (SDCardDriver::getInstance().fileExists("/database/esp-assistant.db")) {
            Serial.println("[INIT] Database file found: /database/esp-assistant.db");
        } else {
            Serial.println("[INIT] WARNING: Database file NOT found!");
            Serial.println("[INIT] Expected: /database/esp-assistant.db on SD card");
        }
    }
    #else
    Serial.println("[INIT] SD Card disabled (FEATURE_STORAGE_INIT=0)");
    #endif

    // Initialize database
    #if FEATURE_DATABASE_INIT
    Serial.println("[INIT] Step 2: Database service...");
    if (!DatabaseService::getInstance().init()) {
        Serial.println("[INIT] ERROR: Database init failed!");
    } else {
        Serial.println("[INIT] Database: OK");
    }
    #else
    Serial.println("[INIT] Database disabled (FEATURE_DATABASE_INIT=0)");
    #endif

    // Initialize touch controller (I2C already initialized by display driver)
    #if FEATURE_TOUCH_INIT
    Serial.println("[INIT] Step 3: Touch controller...");
    Serial.println("[INIT] Touch I2C addr: 0x15, INT pin: 4");
    if (!TouchController::getInstance().init()) {
        Serial.println("[INIT] ERROR: Touch init failed!");
    } else {
        Serial.println("[INIT] Touch: OK");
    }
    #else
    Serial.println("[INIT] Touch disabled (FEATURE_TOUCH_INIT=0)");
    #endif

    // Initialize auth controller
    Serial.println("[INIT] Step 4: Auth controller...");
    if (!AuthController::getInstance().init()) {
        Serial.println("[INIT] WARNING: Auth init failed");
    } else {
        Serial.println("[INIT] Auth: OK");
    }

    Serial.println("[INIT] ========================================");
    Serial.println("[INIT] Subsystems initialization complete");
}

void registerRoutes() {
    Serial.println("\n[ROUTES] Registering routes...");

    NavigationController& nav = NavigationController::getInstance();

    // Login screen (no auth required)
    Route loginRoute = {
        "/login",
        "Login",
        createLoginView,
        nullptr,
        false,
        nullptr
    };
    nav.registerRoute(loginRoute);

    // Home menu (auth required)
    Route homeRoute = {
        "/",
        "Home",
        createHomeMenuView,
        nullptr,
        true,
        nullptr
    };
    nav.registerRoute(homeRoute);

    // TODO: Register app routes when implemented
    // Route spotifyRoute = {"/app/spotify", "Spotify", createSpotifyView, nullptr, true, nullptr};
    // Route slackRoute = {"/app/slack", "Slack", createSlackView, nullptr, true, nullptr};
    // Route settingsRoute = {"/settings", "Settings", createSettingsView, nullptr, true, nullptr};

    Serial.println("[ROUTES] Routes registered");
}

void showErrorScreen(const char* message) {
    Serial.printf("\n[ERROR] %s\n", message);

    DisplayDriver& display = DisplayDriver::getInstance();

    if (display.isInitialized()) {
        // Fill screen with dark red
        display.fillScreen(0x4000);

        // Draw error message
        display.drawCenteredText(SCREEN_CENTER_Y - 20, "ERROR", COLOR_RED, 3);
        display.drawCenteredText(SCREEN_CENTER_Y + 30, message, COLOR_WHITE, 1);
    }

    // Halt
    while (1) {
        Serial.printf("[ERROR] Device halted: %s\n", message);
        delay(5000);
    }
}
