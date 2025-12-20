/**
 * @file DesktopLauncherView.h
 * @brief Desktop launcher app view - MVC View Layer
 *
 * View for desktop launcher/macro pad with action grid.
 * Part of MVC architecture - View layer (app).
 */

#ifndef DESKTOP_LAUNCHER_VIEW_H
#define DESKTOP_LAUNCHER_VIEW_H

#include "controllers/NavigationController.h"
#include "controllers/apps/desktop-launcher/DesktopLauncherController.h"
#include "views/layouts/HexagonalGrid.h"

/**
 * @enum LauncherTab
 * @brief Desktop launcher view tabs
 */
enum class LauncherTab {
    ALL_ACTIONS,     // All available actions
    PRODUCTIVITY,    // Productivity actions (Copy, Paste, etc.)
    MEDIA,           // Media controls (Play, Pause, Volume, etc.)
    APPS,            // App launchers (Chrome, VSCode, etc.)
    DEVELOPMENT,     // Dev tools (Build, Run, etc.)
    CUSTOM           // Custom/user-defined actions
};

/**
 * @class DesktopLauncherView
 * @brief Desktop launcher app page
 *
 * Features:
 * - Hexagonal grid of action buttons
 * - Category tabs for filtering
 * - Bluetooth connection status
 * - Add/Edit/Delete actions
 * - Customizable quick actions
 */
class DesktopLauncherView : public PageView {
public:
    /**
     * @brief Constructor
     */
    DesktopLauncherView();

    /**
     * @brief Destructor
     */
    ~DesktopLauncherView();

    // PageView interface
    void onEnter() override;
    void onExit() override;
    void update() override;
    void render() override;
    void handleTouch(TouchEvent event) override;
    const char* getName() const override { return "Desktop Launcher"; }

private:
    void renderHeader();
    void renderConnectionStatus();
    void renderActionGrid();
    void renderTabBar();
    void renderAddButton();

    void switchTab(LauncherTab tab);
    void executeAction(int actionIndex);
    void showActionDetails(int actionIndex);
    void showAddActionDialog();

    void createActionButtons();
    void updateActionButtons();

    HexagonalGrid* m_grid;
    LauncherTab m_currentTab;
    std::vector<DesktopAction> m_displayedActions;
    uint32_t m_lastUpdate;
    bool m_gridNeedsUpdate;

    // UI state
    int m_selectedActionIndex;
    bool m_showingDetails;
    bool m_showingAddDialog;
};

/**
 * @brief Create Desktop Launcher view
 * Factory function for navigation system
 */
PageView* createDesktopLauncherView();

#endif // DESKTOP_LAUNCHER_VIEW_H


