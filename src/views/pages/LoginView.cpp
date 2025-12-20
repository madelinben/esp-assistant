/**
 * @file LoginView.cpp
 * @brief Implementation of LoginView
 * 
 * Displays user profile image and username, with tap to enter PIN.
 */

#include "views/pages/LoginView.h"
#include "hardware/display/DisplayDriver.h"
#include "controllers/NavigationController.h"
#include "controllers/TouchController.h"
#include "views/pages/PinEntryView.h"
#include "config/Config.h"

// Profile display constants
static const int PROFILE_RADIUS = 60;
static const int PROFILE_CENTER_Y_OFFSET = -30;  // Above center
static const int USERNAME_Y_OFFSET = 50;         // Below profile

LoginView::LoginView()
    : m_user(nullptr)
    , m_profileIcon(nullptr)
    , m_useDefaultIcon(true)
    , m_profileRadius(PROFILE_RADIUS)
    , m_profileCenterX(SCREEN_CENTER_X)
    , m_profileCenterY(SCREEN_CENTER_Y + PROFILE_CENTER_Y_OFFSET) {
    
    m_isActive = false;
}

LoginView::~LoginView() {
    if (m_user) {
        delete m_user;
        m_user = nullptr;
    }
    // Don't delete m_profileIcon - it's cached in SvgLoader
}

void LoginView::onEnter() {
    DEBUG_PRINTLN("[LoginView] Entering...");
    
    m_isActive = true;
    
    // Load user profile from database
    loadUserProfile();
    
    DEBUG_PRINTLN("[LoginView] Entered");
}

void LoginView::onExit() {
    DEBUG_PRINTLN("[LoginView] Exiting...");
    m_isActive = false;
}

void LoginView::update() {
    // No update logic needed for static login screen
}

void LoginView::render() {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    // Clear to dark background
    display.fillScreen(COLOR_BACKGROUND);
    
    // Draw circular border around screen edge
    display.drawCircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, SCREEN_RADIUS - 2, COLOR_BLUE);
    display.drawCircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, SCREEN_RADIUS - 3, COLOR_BLUE);
    
    // Draw profile image
    drawProfileImage();
    
    // Draw username
    drawUsername();
    
    // Draw instruction text at bottom
    display.drawCenteredText(SCREEN_HEIGHT - 40, "TAP TO LOGIN", COLOR_TEXT_DIM, 1);
}

void LoginView::handleTouch(TouchEvent event) {
    if (event == TAP) {
        TouchController& touchCtrl = TouchController::getInstance();
        TouchPoint touch = touchCtrl.getCurrentTouch();
        
        DEBUG_PRINTF("[LoginView] Tap at (%d, %d)\n", touch.x, touch.y);
        
        // Check if tap is on profile
        if (isPointInProfile(touch.x, touch.y)) {
            onProfileTapped();
        }
    }
}

void LoginView::loadUserProfile() {
    DEBUG_PRINTLN("[LoginView] Loading user profile...");
    
    // Clean up previous user
    if (m_user) {
        delete m_user;
        m_user = nullptr;
    }
    
    // Get first active user from database
    int userCount = 0;
    User** users = DatabaseService::getInstance().getAllUsers(userCount);
    
    if (userCount == 0 || !users) {
        DEBUG_PRINTLN("[LoginView] No users found in database!");
        m_useDefaultIcon = true;
        return;
    }
    
    // Use first user (for single-user device)
    m_user = users[0];
    
    // Clean up the rest
    for (int i = 1; i < userCount; i++) {
        delete users[i];
    }
    delete[] users;
    
    DEBUG_PRINTF("[LoginView] Loaded user: %s (ID: %d)\n", 
                 m_user->getUsername().c_str(), m_user->getId());
    
    // Try to load profile image
    String profilePath = m_user->getProfileImagePath();
    if (!profilePath.isEmpty()) {
        m_profileIcon = SvgLoader::getInstance().loadIconWithFallback(
            profilePath.c_str(),
            ASSET_ICONS_APPS_PATH "/user-fallback.svg",
            PROFILE_RADIUS * 2,
            PROFILE_RADIUS * 2,
            COLOR_BACKGROUND
        );
        m_useDefaultIcon = (m_profileIcon == nullptr);
    } else {
        // Load fallback icon
        m_profileIcon = SvgLoader::getInstance().loadIcon(
            ASSET_ICONS_APPS_PATH "/user-fallback.svg",
            PROFILE_RADIUS * 2,
            PROFILE_RADIUS * 2,
            COLOR_BACKGROUND
        );
        m_useDefaultIcon = true;
    }
    
    DEBUG_PRINTF("[LoginView] Profile icon: %s\n", 
                 m_useDefaultIcon ? "using fallback" : "loaded");
}

void LoginView::drawProfileImage() {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    // Draw profile circle background
    display.fillCircle(m_profileCenterX, m_profileCenterY, m_profileRadius, COLOR_PRIMARY);
    
    // Draw profile border
    display.drawCircle(m_profileCenterX, m_profileCenterY, m_profileRadius, COLOR_CYAN);
    display.drawCircle(m_profileCenterX, m_profileCenterY, m_profileRadius + 1, COLOR_CYAN);
    
    // Draw profile icon (if loaded)
    if (m_profileIcon) {
        SvgLoader::getInstance().drawIconCircular(
            m_profileIcon, 
            m_profileCenterX, 
            m_profileCenterY, 
            m_profileRadius - 5
        );
    } else if (m_useDefaultIcon) {
        // Draw simple user silhouette as fallback
        // Head
        display.fillCircle(m_profileCenterX, m_profileCenterY - 15, 18, COLOR_WHITE);
        // Body (semicircle at bottom)
        for (int y = 10; y < m_profileRadius - 10; y++) {
            int halfWidth = (int)sqrt((m_profileRadius - 10) * (m_profileRadius - 10) - 
                                       (y - 10) * (y - 10));
            if (halfWidth > 0) {
                display.fillRect(m_profileCenterX - halfWidth, m_profileCenterY + y, 
                               halfWidth * 2, 1, COLOR_WHITE);
            }
        }
    }
}

void LoginView::drawUsername() {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    if (m_user) {
        const char* username = m_user->getUsername().c_str();
        display.drawCenteredText(m_profileCenterY + m_profileRadius + USERNAME_Y_OFFSET, 
                                 username, COLOR_TEXT, 2);
    } else {
        display.drawCenteredText(m_profileCenterY + m_profileRadius + USERNAME_Y_OFFSET, 
                                 "NO USER", COLOR_WARNING, 2);
    }
}

void LoginView::onProfileTapped() {
    DEBUG_PRINTLN("[LoginView] Profile tapped!");
    
    if (!m_user) {
        DEBUG_PRINTLN("[LoginView] No user to authenticate");
        return;
    }
    
    // Check if user has PIN set
    if (!AuthService::getInstance().hasPin(m_user->getId())) {
        DEBUG_PRINTLN("[LoginView] User has no PIN, logging in directly...");
        
        // Login without PIN
        if (AuthService::getInstance().login(m_user->getId())) {
            DEBUG_PRINTLN("[LoginView] Direct login successful, navigating to home...");
            NavigationController::getInstance().navigateTo("/", true);
        } else {
            DEBUG_PRINTLN("[LoginView] Direct login failed!");
        }
        return;
    }
    
    // Navigate to PIN entry view
    DEBUG_PRINTLN("[LoginView] Navigating to PIN entry...");
    PinEntryView* pinView = new PinEntryView(m_user->getId());
    NavigationController::getInstance().push(pinView);
}

bool LoginView::isPointInProfile(int16_t x, int16_t y) const {
    int dx = x - m_profileCenterX;
    int dy = y - m_profileCenterY;
    return (dx * dx + dy * dy) <= (m_profileRadius * m_profileRadius);
}

PageView* createLoginView() {
    return new LoginView();
}
