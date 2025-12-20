/**
 * @file DesktopLauncherView.cpp
 * @brief Desktop launcher view implementation
 */

#include "views/apps/desktop-launcher/DesktopLauncherView.h"
#include <TFT_eSPI.h>
#include "hardware/display/DisplayDriver.h"
#include "controllers/NavigationController.h"
#include "config/Config.h"

DesktopLauncherView::DesktopLauncherView()
    : m_grid(nullptr)
    , m_currentTab(LauncherTab::ALL_ACTIONS)
    , m_lastUpdate(0)
    , m_gridNeedsUpdate(true)
    , m_selectedActionIndex(-1)
    , m_showingDetails(false)
    , m_showingAddDialog(false)
{
    m_grid = new HexagonalGrid(SCREEN_WIDTH, SCREEN_HEIGHT);
}

DesktopLauncherView::~DesktopLauncherView() {
    if (m_grid) {
        delete m_grid;
        m_grid = nullptr;
    }
}

void DesktopLauncherView::onEnter() {
    DEBUG_PRINTLN("[DesktopLauncherView] Entering view");

    // Load actions based on current tab
    updateActionButtons();

    m_lastUpdate = millis();
}

void DesktopLauncherView::onExit() {
    DEBUG_PRINTLN("[DesktopLauncherView] Exiting view");
}

void DesktopLauncherView::update() {
    // Update every 100ms
    uint32_t now = millis();
    if (now - m_lastUpdate > 100) {
        m_lastUpdate = now;

        // Check if grid needs update
        if (m_gridNeedsUpdate) {
            updateActionButtons();
            m_gridNeedsUpdate = false;
        }
    }
}

void DesktopLauncherView::render() {
    TFT_eSPI& tft = DisplayDriver::getInstance().getTFT();

    // Clear screen
    tft.fillScreen(TFT_BLACK);

    // Render components
    renderHeader();
    renderConnectionStatus();
    renderTabBar();
    renderActionGrid();
    renderAddButton();

    // Show dialogs if active
    if (m_showingDetails) {
        // TODO: Render action details dialog
    }

    if (m_showingAddDialog) {
        // TODO: Render add action dialog
    }
}

void DesktopLauncherView::renderHeader() {
    TFT_eSPI& tft = DisplayDriver::getInstance().getTFT();

    // Title
    tft.setTextColor(TFT_WHITE);
    tft.setTextDatum(TC_DATUM);
    tft.setTextSize(2);
    tft.drawString("Desktop Launcher", SCREEN_WIDTH / 2, 10);
}

void DesktopLauncherView::renderConnectionStatus() {
    TFT_eSPI& tft = DisplayDriver::getInstance().getTFT();

    DesktopLauncherController& controller = DesktopLauncherController::getInstance();

    // Connection status
    bool connected = controller.isConnected();
    uint16_t color = connected ? TFT_GREEN : TFT_RED;
    String status = connected ? "Connected: " + controller.getConnectedPC() : "Disconnected";

    tft.setTextColor(color);
    tft.setTextDatum(TC_DATUM);
    tft.setTextSize(1);
    tft.drawString(status, SCREEN_WIDTH / 2, 40);
}

void DesktopLauncherView::renderTabBar() {
    // TODO: Render tab bar for switching categories
    // For now, just show current tab name
    TFT_eSPI& tft = DisplayDriver::getInstance().getTFT();

    String tabName = "All Actions";
    switch (m_currentTab) {
        case LauncherTab::PRODUCTIVITY: tabName = "Productivity"; break;
        case LauncherTab::MEDIA: tabName = "Media"; break;
        case LauncherTab::APPS: tabName = "Apps"; break;
        case LauncherTab::DEVELOPMENT: tabName = "Development"; break;
        case LauncherTab::CUSTOM: tabName = "Custom"; break;
        default: break;
    }

    tft.setTextColor(TFT_CYAN);
    tft.setTextDatum(TC_DATUM);
    tft.setTextSize(1);
    tft.drawString(tabName, SCREEN_WIDTH / 2, 60);
}

void DesktopLauncherView::renderActionGrid() {
    if (!m_grid) return;

    TFT_eSPI& tft = DisplayDriver::getInstance().getTFT();

    // Render grid starting at y=80 to leave space for header
    m_grid->render(tft, 0, 80);
}

void DesktopLauncherView::renderAddButton() {
    TFT_eSPI& tft = DisplayDriver::getInstance().getTFT();

    // Draw "+" button in bottom right corner
    int buttonX = SCREEN_WIDTH - 40;
    int buttonY = SCREEN_HEIGHT - 40;
    int buttonRadius = 20;

    tft.fillCircle(buttonX, buttonY, buttonRadius, TFT_GREEN);
    tft.setTextColor(TFT_WHITE);
    tft.setTextDatum(MC_DATUM);
    tft.setTextSize(3);
    tft.drawString("+", buttonX, buttonY);
}

void DesktopLauncherView::handleTouch(TouchEvent event) {
    TouchController& touchCtrl = TouchController::getInstance();
    TouchPoint currentTouch = touchCtrl.getCurrentTouch();

    if (event == TAP) {
        // Check if tapped on add button
        int addButtonX = SCREEN_WIDTH - 40;
        int addButtonY = SCREEN_HEIGHT - 40;
        int distance = sqrt(pow(currentTouch.x - addButtonX, 2) + pow(currentTouch.y - addButtonY, 2));

        if (distance < 20) {
            showAddActionDialog();
            return;
        }

        // Check if tapped on grid item
        if (m_grid) {
            int itemIndex = m_grid->getTappedItem(currentTouch.x, currentTouch.y - 80); // Offset for header
            if (itemIndex >= 0 && itemIndex < m_displayedActions.size()) {
                executeAction(itemIndex);
            }
        }
    }

    if (event == LONG_PRESS) {
        // Long press to show action details
        if (m_grid) {
            int itemIndex = m_grid->getTappedItem(currentTouch.x, currentTouch.y - 80);
            if (itemIndex >= 0 && itemIndex < m_displayedActions.size()) {
                showActionDetails(itemIndex);
            }
        }
    }

    if (event == SWIPE_LEFT || event == SWIPE_RIGHT) {
        // Swipe to change tabs
        LauncherTab newTab = m_currentTab;

        if (event == SWIPE_LEFT) {
            // Next tab
            int tabIndex = static_cast<int>(m_currentTab);
            tabIndex = (tabIndex + 1) % 6;
            newTab = static_cast<LauncherTab>(tabIndex);
        } else {
            // Previous tab
            int tabIndex = static_cast<int>(m_currentTab);
            tabIndex = (tabIndex - 1 + 6) % 6;
            newTab = static_cast<LauncherTab>(tabIndex);
        }

        switchTab(newTab);
    }
}

void DesktopLauncherView::switchTab(LauncherTab tab) {
    m_currentTab = tab;
    m_gridNeedsUpdate = true;
    DEBUG_PRINTF("[DesktopLauncherView] Switched to tab: %d\n", static_cast<int>(tab));
}

void DesktopLauncherView::executeAction(int actionIndex) {
    if (actionIndex < 0 || actionIndex >= m_displayedActions.size()) {
        return;
    }

    DesktopAction& action = m_displayedActions[actionIndex];
    DEBUG_PRINTF("[DesktopLauncherView] Executing action: %s\n", action.getLabel().c_str());

    DesktopLauncherController& controller = DesktopLauncherController::getInstance();

    if (controller.executeAction(action)) {
        // TODO: Show visual feedback (flash icon, vibration, etc.)
        DEBUG_PRINTLN("[DesktopLauncherView] Action executed successfully");
    } else {
        // TODO: Show error feedback
        DEBUG_PRINTLN("[DesktopLauncherView] Action execution failed");
    }
}

void DesktopLauncherView::showActionDetails(int actionIndex) {
    if (actionIndex < 0 || actionIndex >= m_displayedActions.size()) {
        return;
    }

    m_selectedActionIndex = actionIndex;
    m_showingDetails = true;
    DEBUG_PRINTF("[DesktopLauncherView] Showing details for action: %s\n",
                 m_displayedActions[actionIndex].getLabel().c_str());
}

void DesktopLauncherView::showAddActionDialog() {
    m_showingAddDialog = true;
    DEBUG_PRINTLN("[DesktopLauncherView] Showing add action dialog");
}

void DesktopLauncherView::updateActionButtons() {
    if (!m_grid) return;

    m_grid->clear();
    m_displayedActions.clear();

    DesktopLauncherController& controller = DesktopLauncherController::getInstance();

    // Get actions based on current tab
    if (m_currentTab == LauncherTab::ALL_ACTIONS) {
        m_displayedActions = controller.getActions();
    } else {
        ActionCategory category;
        switch (m_currentTab) {
            case LauncherTab::PRODUCTIVITY: category = ActionCategory::PRODUCTIVITY; break;
            case LauncherTab::MEDIA: category = ActionCategory::MEDIA; break;
            case LauncherTab::APPS: category = ActionCategory::APPS; break;
            case LauncherTab::DEVELOPMENT: category = ActionCategory::DEVELOPMENT; break;
            case LauncherTab::CUSTOM: category = ActionCategory::CUSTOM; break;
            default: category = ActionCategory::CUSTOM; break;
        }
        m_displayedActions = controller.getActionsByCategory(category);
    }

    // Add grid items
    for (const auto& action : m_displayedActions) {
        GridItem item;
        item.label = action.getLabel().c_str();
        item.icon = nullptr; // TODO: Load action icon
        item.backgroundColor = TFT_DARKGREY;
        item.userData = nullptr;
        item.onTap = nullptr; // Handled in handleTouch

        m_grid->addItem(item);
    }

    DEBUG_PRINTF("[DesktopLauncherView] Updated grid with %d actions\n", m_displayedActions.size());
}

// Factory function
PageView* createDesktopLauncherView() {
    return new DesktopLauncherView();
}
