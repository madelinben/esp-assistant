/**
 * @file HomeMenuView.h
 * @brief Apple Watch style home menu with hexagonal grid - MVC View Layer
 * 
 * Displays apps in a hexagonal grid with one centered app and rings of
 * apps around it. Supports drag to scroll and tap to launch.
 * Part of MVC architecture - View layer (page).
 */

#ifndef HOME_MENU_VIEW_H
#define HOME_MENU_VIEW_H

#include "controllers/NavigationController.h"
#include "services/DatabaseService.h"
#include "utils/SvgLoader.h"
#include "config/Config.h"
#include <vector>
#include <map>

/**
 * @struct AppItem
 * @brief Represents an app in the menu
 */
struct AppItem {
    int appId;
    String name;
    String iconPath;
    String route;
    RenderedIcon* icon;
};

/**
 * @struct Point
 * @brief 2D point for positioning
 */
struct Point {
    float x;
    float y;
};

/**
 * @class HomeMenuView
 * @brief Apple Watch style home menu
 * 
 * Features:
 * - Hexagonal grid layout with center + rings
 * - Center app is largest, rings get smaller
 * - Drag to scroll/pan the grid
 * - Snap to nearest app on release
 * - Momentum scrolling
 * - Tap to launch app
 */
class HomeMenuView : public PageView {
public:
    /**
     * @brief Constructor
     */
    HomeMenuView();

    /**
     * @brief Destructor
     */
    ~HomeMenuView();

    // PageView interface
    void onEnter() override;
    void onExit() override;
    void update() override;
    void render() override;
    void handleTouch(TouchEvent event) override;
    const char* getName() const override { return "HomeMenu"; }

private:
    // Data loading
    void loadUserApps();
    void loadAppIcons();
    
    // Drawing
    void drawHexagonalGrid();
    void drawAppIcon(int index, int x, int y, int size);
    
    // Position calculations
    Point getAppPosition(int index);
    int getAppAtPosition(int x, int y);
    int getRingForIndex(int index);
    int getIconSizeForRing(int ring);
    
    // Interaction
    void onAppTapped(int appIndex);
    void handleDrag(int16_t deltaX, int16_t deltaY);
    void snapToNearestApp();
    
    // Apps
    std::vector<AppItem> m_apps;
    int m_centerAppIndex;
    
    // Scroll state
    float m_scrollOffsetX;
    float m_scrollOffsetY;
    float m_velocityX;
    float m_velocityY;
    bool m_isDragging;
    TouchPoint m_dragStart;
    TouchPoint m_lastDragPoint;
    unsigned long m_lastUpdateTime;
    
    // Animation
    bool m_isSnapping;
    float m_snapTargetX;
    float m_snapTargetY;
};

/**
 * @brief Factory function for HomeMenuView
 * @return Pointer to new HomeMenuView instance
 */
PageView* createHomeMenuView();

#endif // HOME_MENU_VIEW_H

