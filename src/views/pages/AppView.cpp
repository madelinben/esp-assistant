/**
 * @file AppView.cpp
 * @brief Implementation of AppView placeholder
 */

#include "views/pages/AppView.h"
#include "hardware/display/DisplayDriver.h"
#include "controllers/NavigationController.h"

AppView::AppView(const char* appName) {
    m_isActive = false;
    strncpy(m_appName, appName, sizeof(m_appName) - 1);
    m_appName[sizeof(m_appName) - 1] = '\0';
}

AppView::~AppView() {
}

void AppView::onEnter() {
    DEBUG_PRINTF("[AppView] Entering %s...\n", m_appName);
    m_isActive = true;
}

void AppView::onExit() {
    DEBUG_PRINTF("[AppView] Exiting %s...\n", m_appName);
    m_isActive = false;
}

void AppView::update() {
    // No update logic needed for placeholder
}

void AppView::render() {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    // Clear to app-themed background
    display.fillScreen(COLOR_PRIMARY);
    
    // Draw border
    display.drawCircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, SCREEN_RADIUS - 2, COLOR_CYAN);
    
    // Draw app name
    display.drawCenteredText(SCREEN_CENTER_Y - 40, m_appName, COLOR_TEXT, 2);
    
    // Draw coming soon message
    display.drawCenteredText(SCREEN_CENTER_Y + 20, "COMING SOON", COLOR_TEXT_DIM, 1);
    
    // Draw back instruction
    display.drawCenteredText(SCREEN_HEIGHT - 40, "TAP TO GO BACK", COLOR_TEXT_DIM, 1);
}

void AppView::handleTouch(TouchEvent event) {
    if (event == TAP) {
        DEBUG_PRINTF("[AppView] Navigating back from %s\n", m_appName);
        NavigationController::getInstance().goBack();
    }
    
    if (event == SWIPE_RIGHT) {
        NavigationController::getInstance().goBack();
    }
}

// Factory functions
PageView* createSettingsView() {
    return new AppView("Settings");
}

PageView* createSpotifyView() {
    return new AppView("Spotify");
}

PageView* createSlackView() {
    return new AppView("Slack");
}

PageView* createHomeAssistantView() {
    return new AppView("Home Assistant");
}

