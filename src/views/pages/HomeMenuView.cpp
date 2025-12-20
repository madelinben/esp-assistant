/**
 * @file HomeMenuView.cpp
 * @brief Implementation of HomeMenuView
 * 
 * Apple Watch style hexagonal grid menu with drag navigation.
 */

#include "views/pages/HomeMenuView.h"
#include "hardware/display/DisplayDriver.h"
#include "controllers/NavigationController.h"
#include "controllers/TouchController.h"
#include "services/AuthService.h"
#include <cmath>

// Layout constants
static const float MOMENTUM_DECAY = 0.92f;
static const float SNAP_SPEED = 0.15f;
static const float MIN_VELOCITY = 0.5f;

HomeMenuView::HomeMenuView()
    : m_centerAppIndex(0)
    , m_scrollOffsetX(0)
    , m_scrollOffsetY(0)
    , m_velocityX(0)
    , m_velocityY(0)
    , m_isDragging(false)
    , m_lastUpdateTime(0)
    , m_isSnapping(false)
    , m_snapTargetX(0)
    , m_snapTargetY(0) {
    
    m_isActive = false;
    m_dragStart = {0, 0, false, 0};
    m_lastDragPoint = {0, 0, false, 0};
}

HomeMenuView::~HomeMenuView() {
    // Icons are cached in SvgLoader, don't delete them
    m_apps.clear();
}

void HomeMenuView::onEnter() {
    DEBUG_PRINTLN("[HomeMenuView] Entering...");
    
    m_isActive = true;
    m_scrollOffsetX = 0;
    m_scrollOffsetY = 0;
    m_velocityX = 0;
    m_velocityY = 0;
    m_centerAppIndex = 0;
    m_lastUpdateTime = millis();
    
    // Load apps for current user
    loadUserApps();
    
    // Load icons
    loadAppIcons();
    
    DEBUG_PRINTLN("[HomeMenuView] Entered");
}

void HomeMenuView::onExit() {
    DEBUG_PRINTLN("[HomeMenuView] Exiting...");
    m_isActive = false;
}

void HomeMenuView::update() {
    unsigned long now = millis();
    float deltaTime = (now - m_lastUpdateTime) / 1000.0f;
    m_lastUpdateTime = now;
    
    if (m_isSnapping) {
        // Animate toward snap target
        float dx = m_snapTargetX - m_scrollOffsetX;
        float dy = m_snapTargetY - m_scrollOffsetY;
        
        m_scrollOffsetX += dx * SNAP_SPEED;
        m_scrollOffsetY += dy * SNAP_SPEED;
        
        if (fabs(dx) < 0.5f && fabs(dy) < 0.5f) {
            m_scrollOffsetX = m_snapTargetX;
            m_scrollOffsetY = m_snapTargetY;
            m_isSnapping = false;
        }
    } else if (!m_isDragging && (fabs(m_velocityX) > MIN_VELOCITY || fabs(m_velocityY) > MIN_VELOCITY)) {
        // Apply momentum
        m_scrollOffsetX += m_velocityX * deltaTime * 100;
        m_scrollOffsetY += m_velocityY * deltaTime * 100;
        
        // Decay velocity
        m_velocityX *= MOMENTUM_DECAY;
        m_velocityY *= MOMENTUM_DECAY;
        
        // Stop when slow enough
        if (fabs(m_velocityX) < MIN_VELOCITY && fabs(m_velocityY) < MIN_VELOCITY) {
            m_velocityX = 0;
            m_velocityY = 0;
            snapToNearestApp();
        }
    }
}

void HomeMenuView::render() {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    // Clear to dark background
    display.fillScreen(COLOR_BACKGROUND);
    
    // Draw hexagonal grid
    drawHexagonalGrid();
    
    // Draw screen border
    display.drawCircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, SCREEN_RADIUS - 2, COLOR_PRIMARY);
}

void HomeMenuView::loadUserApps() {
    DEBUG_PRINTLN("[HomeMenuView] Loading user apps...");
    
    m_apps.clear();
    
    int userId = AuthService::getInstance().getCurrentUserId();
    if (userId < 0) {
        DEBUG_PRINTLN("[HomeMenuView] No user logged in!");
        return;
    }
    
    // Get user's enabled apps
    int appCount = 0;
    AppConfig** configs = DatabaseService::getInstance().getUserAppConfigs(userId, appCount);
    
    if (appCount == 0 || !configs) {
        DEBUG_PRINTLN("[HomeMenuView] No apps configured for user");
        
        // Add default apps
        AppItem settings;
        settings.appId = 0;
        settings.name = "Settings";
        settings.iconPath = String(ASSET_ICONS_APPS_PATH) + "/settings.svg";
        settings.route = "/settings";
        settings.icon = nullptr;
        m_apps.push_back(settings);
        
        return;
    }
    
    for (int i = 0; i < appCount; i++) {
        AppItem item;
        item.appId = configs[i]->id;
        item.name = configs[i]->appName;
        item.iconPath = String(ASSET_ICONS_APPS_PATH) + "/" + configs[i]->appName + ".svg";
        item.route = String("/app/") + configs[i]->appName;
        item.icon = nullptr;
        m_apps.push_back(item);
        
        delete configs[i];
    }
    delete[] configs;
    
    DEBUG_PRINTF("[HomeMenuView] Loaded %d apps\n", m_apps.size());
}

void HomeMenuView::loadAppIcons() {
    DEBUG_PRINTLN("[HomeMenuView] Loading app icons...");
    
    for (auto& app : m_apps) {
        // Determine icon size based on potential position
        int iconSize = CENTER_ICON_SIZE;  // Use largest for caching
        
        app.icon = SvgLoader::getInstance().loadIconWithFallback(
            app.iconPath.c_str(),
            ASSET_ICONS_APPS_PATH "/app-fallback.svg",
            iconSize,
            iconSize,
            COLOR_BACKGROUND
        );
        
        DEBUG_PRINTF("[HomeMenuView] Icon for %s: %s\n", 
                     app.name.c_str(), 
                     app.icon ? "loaded" : "failed");
    }
}

void HomeMenuView::drawHexagonalGrid() {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    // Draw each app at its position
    for (size_t i = 0; i < m_apps.size(); i++) {
        Point pos = getAppPosition(i);
        
        // Apply scroll offset
        int x = (int)(pos.x + m_scrollOffsetX);
        int y = (int)(pos.y + m_scrollOffsetY);
        
        // Skip if completely off screen
        int ring = getRingForIndex(i);
        int size = getIconSizeForRing(ring);
        
        if (x + size < 0 || x - size > SCREEN_WIDTH ||
            y + size < 0 || y - size > SCREEN_HEIGHT) {
            continue;
        }
        
        drawAppIcon(i, x, y, size);
    }
}

void HomeMenuView::drawAppIcon(int index, int x, int y, int size) {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    if (index < 0 || index >= (int)m_apps.size()) return;
    
    AppItem& app = m_apps[index];
    int radius = size / 2;
    
    // Draw icon background circle
    display.fillCircle(x, y, radius, COLOR_PRIMARY);
    
    // Draw icon border
    display.drawCircle(x, y, radius, COLOR_CYAN);
    
    // Draw icon if loaded
    if (app.icon) {
        SvgLoader::getInstance().drawIconCircular(app.icon, x, y, radius - 5);
    }
    
    // Draw app name below (only for center and ring 1)
    int ring = getRingForIndex(index);
    if (ring <= 1) {
        // Draw name below icon
        const char* name = app.name.c_str();
        int textLen = strlen(name);
        int textX = x - (textLen * 3);  // Approximate centering
        display.drawText(textX, y + radius + 5, name, COLOR_TEXT, 1);
    }
}

Point HomeMenuView::getAppPosition(int index) {
    Point pos;
    
    if (index == 0) {
        // Center app
        pos.x = SCREEN_CENTER_X;
        pos.y = SCREEN_CENTER_Y;
        return pos;
    }
    
    // Calculate ring and position within ring
    int ring = getRingForIndex(index);
    int indexInRing = index;
    int countBefore = 0;
    
    if (ring == 1) {
        indexInRing = index - 1;  // First ring starts at index 1
        countBefore = 1;
    } else if (ring == 2) {
        indexInRing = index - 1 - RING1_COUNT;
        countBefore = 1 + RING1_COUNT;
    }
    
    int countInRing = (ring == 1) ? RING1_COUNT : RING2_COUNT;
    int ringRadius = (ring == 1) ? RING1_RADIUS : RING2_RADIUS;
    
    // Calculate angle (evenly distributed around the circle)
    float angle = (2.0f * PI * indexInRing) / countInRing;
    angle -= PI / 2;  // Start from top
    
    pos.x = SCREEN_CENTER_X + cos(angle) * ringRadius;
    pos.y = SCREEN_CENTER_Y + sin(angle) * ringRadius;
    
    return pos;
}

int HomeMenuView::getAppAtPosition(int x, int y) {
    // Check each app position
    for (size_t i = 0; i < m_apps.size(); i++) {
        Point pos = getAppPosition(i);
        pos.x += m_scrollOffsetX;
        pos.y += m_scrollOffsetY;
        
        int ring = getRingForIndex(i);
        int size = getIconSizeForRing(ring);
        int radius = size / 2;
        
        float dx = x - pos.x;
        float dy = y - pos.y;
        
        if (dx * dx + dy * dy <= radius * radius) {
            return i;
        }
    }
    
    return -1;
}

int HomeMenuView::getRingForIndex(int index) {
    if (index == 0) return 0;  // Center
    if (index <= RING1_COUNT) return 1;
    return 2;
}

int HomeMenuView::getIconSizeForRing(int ring) {
    switch (ring) {
        case 0: return CENTER_ICON_SIZE;
        case 1: return RING1_ICON_SIZE;
        default: return RING2_ICON_SIZE;
    }
}

void HomeMenuView::handleTouch(TouchEvent event) {
    TouchController& touchCtrl = TouchController::getInstance();
    TouchPoint touch = touchCtrl.getCurrentTouch();
    
    switch (event) {
        case TAP: {
            if (!m_isDragging) {
                int appIndex = getAppAtPosition(touch.x, touch.y);
                if (appIndex >= 0) {
                    onAppTapped(appIndex);
                }
            }
            break;
        }
        
        case DRAG_START:
            m_isDragging = true;
            m_dragStart = touch;
            m_lastDragPoint = touch;
            m_velocityX = 0;
            m_velocityY = 0;
            m_isSnapping = false;
            break;
        
        case DRAG_MOVE:
            if (m_isDragging) {
                int16_t deltaX = touch.x - m_lastDragPoint.x;
                int16_t deltaY = touch.y - m_lastDragPoint.y;
                handleDrag(deltaX, deltaY);
                m_lastDragPoint = touch;
            }
            break;
        
        case DRAG_END:
            if (m_isDragging) {
                m_isDragging = false;
                
                // Calculate velocity from last movement
                int16_t deltaX = touch.x - m_lastDragPoint.x;
                int16_t deltaY = touch.y - m_lastDragPoint.y;
                m_velocityX = deltaX * 2;
                m_velocityY = deltaY * 2;
                
                // If velocity is low, snap immediately
                if (fabs(m_velocityX) < MIN_VELOCITY && fabs(m_velocityY) < MIN_VELOCITY) {
                    snapToNearestApp();
                }
            }
            break;
        
        case SWIPE_RIGHT:
            // Navigate back
            if (NavigationController::getInstance().canGoBack()) {
                NavigationController::getInstance().goBack();
            }
            break;
        
        default:
            break;
    }
}

void HomeMenuView::handleDrag(int16_t deltaX, int16_t deltaY) {
    m_scrollOffsetX += deltaX;
    m_scrollOffsetY += deltaY;
    
    // Clamp scroll to reasonable bounds
    float maxOffset = RING2_RADIUS + CENTER_ICON_SIZE;
    m_scrollOffsetX = constrain(m_scrollOffsetX, -maxOffset, maxOffset);
    m_scrollOffsetY = constrain(m_scrollOffsetY, -maxOffset, maxOffset);
}

void HomeMenuView::snapToNearestApp() {
    // Find closest app to center
    int closestIndex = 0;
    float closestDist = 999999;
    
    for (size_t i = 0; i < m_apps.size(); i++) {
        Point pos = getAppPosition(i);
        pos.x += m_scrollOffsetX;
        pos.y += m_scrollOffsetY;
        
        float dx = pos.x - SCREEN_CENTER_X;
        float dy = pos.y - SCREEN_CENTER_Y;
        float dist = dx * dx + dy * dy;
        
        if (dist < closestDist) {
            closestDist = dist;
            closestIndex = i;
        }
    }
    
    // Calculate offset to center this app
    Point targetPos = getAppPosition(closestIndex);
    m_snapTargetX = SCREEN_CENTER_X - targetPos.x;
    m_snapTargetY = SCREEN_CENTER_Y - targetPos.y;
    
    m_centerAppIndex = closestIndex;
    m_isSnapping = true;
    
    DEBUG_PRINTF("[HomeMenuView] Snapping to app %d (%s)\n", 
                 closestIndex, m_apps[closestIndex].name.c_str());
}

void HomeMenuView::onAppTapped(int appIndex) {
    if (appIndex < 0 || appIndex >= (int)m_apps.size()) return;
    
    AppItem& app = m_apps[appIndex];
    DEBUG_PRINTF("[HomeMenuView] App tapped: %s (route: %s)\n", 
                 app.name.c_str(), app.route.c_str());
    
    // Navigate to app route
    NavigationController::getInstance().navigateTo(app.route.c_str(), false);
}

PageView* createHomeMenuView() {
    return new HomeMenuView();
}

