/**
 * @file LoginView.cpp
 * @brief Implementation of LoginView
 *
 * Displays user profile image and username, with tap to enter PIN.
 * Uses double-buffered rendering for flicker-free display.
 */

#include "views/pages/LoginView.h"
#include "hardware/display/DisplayDriver.h"
#include "controllers/NavigationController.h"
#include "controllers/TouchController.h"
#include "views/pages/PinEntryView.h"
#include "config/Config.h"
#include <esp_heap_caps.h>

// Profile display constants
static const int PROFILE_RADIUS = 60;
static const int PROFILE_CENTER_Y_OFFSET = -30;  // Above center
static const int USERNAME_Y_OFFSET = 50;         // Below profile

// Simple 5x7 font (same as DisplayDriver)
static const uint8_t font5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // Space
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // !
    {0x00, 0x07, 0x00, 0x07, 0x00}, // "
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // #
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // $
    {0x23, 0x13, 0x08, 0x64, 0x62}, // %
    {0x36, 0x49, 0x55, 0x22, 0x50}, // &
    {0x00, 0x05, 0x03, 0x00, 0x00}, // '
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // (
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // )
    {0x08, 0x2A, 0x1C, 0x2A, 0x08}, // *
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // +
    {0x00, 0x50, 0x30, 0x00, 0x00}, // ,
    {0x08, 0x08, 0x08, 0x08, 0x08}, // -
    {0x00, 0x60, 0x60, 0x00, 0x00}, // .
    {0x20, 0x10, 0x08, 0x04, 0x02}, // /
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
    {0x00, 0x36, 0x36, 0x00, 0x00}, // :
    {0x00, 0x56, 0x36, 0x00, 0x00}, // ;
    {0x08, 0x14, 0x22, 0x41, 0x00}, // <
    {0x14, 0x14, 0x14, 0x14, 0x14}, // =
    {0x00, 0x41, 0x22, 0x14, 0x08}, // >
    {0x02, 0x01, 0x51, 0x09, 0x06}, // ?
    {0x32, 0x49, 0x79, 0x41, 0x3E}, // @
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // A
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // D
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
    {0x7F, 0x02, 0x04, 0x02, 0x7F}, // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
    {0x46, 0x49, 0x49, 0x49, 0x31}, // S
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // W
    {0x63, 0x14, 0x08, 0x14, 0x63}, // X
    {0x07, 0x08, 0x70, 0x08, 0x07}, // Y
    {0x61, 0x51, 0x49, 0x45, 0x43}, // Z
};

LoginView::LoginView()
    : m_user(nullptr)
    , m_profileIcon(nullptr)
    , m_useDefaultIcon(true)
    , m_profileRadius(PROFILE_RADIUS)
    , m_profileCenterX(SCREEN_CENTER_X)
    , m_profileCenterY(SCREEN_CENTER_Y + PROFILE_CENTER_Y_OFFSET)
    , m_frameBuffer(nullptr)
    , m_bufferAllocated(false) {

    m_isActive = false;
    m_isDirty = true;
}

LoginView::~LoginView() {
    if (m_user) {
        delete m_user;
        m_user = nullptr;
    }
    freeFrameBuffer();
}

bool LoginView::allocateFrameBuffer() {
    if (m_bufferAllocated) return true;

    // Try PSRAM first, fall back to regular heap
    size_t bufferSize = SCREEN_WIDTH * SCREEN_HEIGHT * sizeof(uint16_t);

    m_frameBuffer = (uint16_t*)heap_caps_malloc(bufferSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!m_frameBuffer) {
        DEBUG_PRINTLN("[LoginView] PSRAM alloc failed, trying heap...");
        m_frameBuffer = (uint16_t*)malloc(bufferSize);
    }

    if (m_frameBuffer) {
        m_bufferAllocated = true;
        DEBUG_PRINTF("[LoginView] Frame buffer allocated: %d bytes\n", bufferSize);
        return true;
    }

    DEBUG_PRINTLN("[LoginView] ERROR: Failed to allocate frame buffer!");
    return false;
}

void LoginView::freeFrameBuffer() {
    if (m_frameBuffer) {
        heap_caps_free(m_frameBuffer);
        m_frameBuffer = nullptr;
        m_bufferAllocated = false;
        DEBUG_PRINTLN("[LoginView] Frame buffer freed");
    }
}

void LoginView::onEnter() {
    DEBUG_PRINTLN("[LoginView] Entering...");

    m_isActive = true;
    m_isDirty = true;

    // Allocate frame buffer
    if (!allocateFrameBuffer()) {
        DEBUG_PRINTLN("[LoginView] WARNING: No frame buffer, using direct rendering");
    }

    // Load user profile from database
    loadUserProfile();

    DEBUG_PRINTLN("[LoginView] Entered");
}

void LoginView::onExit() {
    DEBUG_PRINTLN("[LoginView] Exiting...");
    m_isActive = false;
    freeFrameBuffer();
}

void LoginView::update() {
    // No update logic needed for static login screen
}

void LoginView::render() {
    if (!m_isDirty) return;

    DEBUG_PRINTLN("[LoginView] Rendering...");

    if (m_bufferAllocated && m_frameBuffer) {
        // Double-buffered rendering
        renderToBuffer();

        // Blit entire buffer to display in one operation
        DisplayDriver::getInstance().drawBitmap(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, m_frameBuffer);
    } else {
        // Fallback to direct rendering (slower, may flicker)
        DisplayDriver& display = DisplayDriver::getInstance();
        display.fillScreen(COLOR_BACKGROUND);
        display.drawCircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, SCREEN_RADIUS - 2, COLOR_BLUE);

        // Draw profile circle
        display.fillCircle(m_profileCenterX, m_profileCenterY, m_profileRadius, COLOR_PRIMARY);
        display.drawCircle(m_profileCenterX, m_profileCenterY, m_profileRadius, COLOR_CYAN);

        // Draw username/display name
        if (m_user) {
            display.drawCenteredText(m_profileCenterY + m_profileRadius + USERNAME_Y_OFFSET,
                                     m_user->getDisplayName().c_str(), COLOR_TEXT, 2);
        } else {
            display.drawCenteredText(m_profileCenterY + m_profileRadius + USERNAME_Y_OFFSET,
                                     "NO USER", COLOR_WARNING, 2);
        }

        display.drawCenteredText(SCREEN_HEIGHT - 40, "TAP TO LOGIN", COLOR_TEXT_DIM, 1);
    }

    DEBUG_PRINTLN("[LoginView] Render complete");
}

void LoginView::renderToBuffer() {
    if (!m_frameBuffer) return;

    // Fill background
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        m_frameBuffer[i] = COLOR_BACKGROUND;
    }

    // Draw circular border around screen edge
    drawBufferCircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, SCREEN_RADIUS - 2, COLOR_BLUE, false);
    drawBufferCircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, SCREEN_RADIUS - 3, COLOR_BLUE, false);

    // Draw profile circle background
    drawBufferCircle(m_profileCenterX, m_profileCenterY, m_profileRadius, COLOR_PRIMARY, true);

    // Draw profile border
    drawBufferCircle(m_profileCenterX, m_profileCenterY, m_profileRadius, COLOR_CYAN, false);
    drawBufferCircle(m_profileCenterX, m_profileCenterY, m_profileRadius + 1, COLOR_CYAN, false);

    // Draw simple user silhouette as fallback (if no profile icon loaded)
    if (m_useDefaultIcon || !m_profileIcon) {
        // Head
        drawBufferCircle(m_profileCenterX, m_profileCenterY - 15, 18, COLOR_WHITE, true);
        // Body (semicircle at bottom)
        for (int y = 10; y < m_profileRadius - 10; y++) {
            int halfWidth = (int)sqrt((m_profileRadius - 10) * (m_profileRadius - 10) -
                                       (y - 10) * (y - 10));
            if (halfWidth > 0) {
                for (int x = -halfWidth; x < halfWidth; x++) {
                    drawBufferPixel(m_profileCenterX + x, m_profileCenterY + y, COLOR_WHITE);
                }
            }
        }
    }

    // Draw username/display name
    if (m_user) {
        drawBufferCenteredText(m_profileCenterY + m_profileRadius + USERNAME_Y_OFFSET,
                               m_user->getDisplayName().c_str(), COLOR_TEXT, 2);
    } else {
        drawBufferCenteredText(m_profileCenterY + m_profileRadius + USERNAME_Y_OFFSET,
                               "NO USER", COLOR_WARNING, 2);
    }

    // Draw instruction text at bottom
    drawBufferCenteredText(SCREEN_HEIGHT - 40, "TAP TO LOGIN", COLOR_TEXT_DIM, 1);

    // Byte-swap for display (RGB565 endian conversion)
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        uint16_t pixel = m_frameBuffer[i];
        m_frameBuffer[i] = (pixel >> 8) | (pixel << 8);
    }
}

void LoginView::drawBufferPixel(int x, int y, uint16_t color) {
    if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT && m_frameBuffer) {
        m_frameBuffer[y * SCREEN_WIDTH + x] = color;
    }
}

void LoginView::drawBufferCircle(int cx, int cy, int radius, uint16_t color, bool filled) {
    if (filled) {
        for (int y = -radius; y <= radius; y++) {
            for (int x = -radius; x <= radius; x++) {
                if (x * x + y * y <= radius * radius) {
                    drawBufferPixel(cx + x, cy + y, color);
                }
            }
        }
    } else {
        // Bresenham's circle algorithm
        int x = radius;
        int y = 0;
        int err = 0;

        while (x >= y) {
            drawBufferPixel(cx + x, cy + y, color);
            drawBufferPixel(cx + y, cy + x, color);
            drawBufferPixel(cx - y, cy + x, color);
            drawBufferPixel(cx - x, cy + y, color);
            drawBufferPixel(cx - x, cy - y, color);
            drawBufferPixel(cx - y, cy - x, color);
            drawBufferPixel(cx + y, cy - x, color);
            drawBufferPixel(cx + x, cy - y, color);

            if (err <= 0) {
                y += 1;
                err += 2 * y + 1;
            }
            if (err > 0) {
                x -= 1;
                err -= 2 * x + 1;
            }
        }
    }
}

void LoginView::drawBufferText(int x, int y, const char* text, uint16_t color, uint8_t size) {
    if (!text) return;

    int cursorX = x;

    while (*text) {
        char c = *text++;

        // Map character to font index
        int idx = -1;
        if (c >= ' ' && c <= 'Z') {
            idx = c - ' ';
        } else if (c >= 'a' && c <= 'z') {
            idx = c - 'a' + ('A' - ' '); // Map lowercase to uppercase
        }

        if (idx >= 0 && idx < 59) {
            // Draw character
            for (int col = 0; col < 5; col++) {
                uint8_t line = font5x7[idx][col];
                for (int row = 0; row < 7; row++) {
                    if (line & (1 << row)) {
                        if (size == 1) {
                            drawBufferPixel(cursorX + col, y + row, color);
                        } else {
                            // Draw scaled pixel
                            for (int sy = 0; sy < size; sy++) {
                                for (int sx = 0; sx < size; sx++) {
                                    drawBufferPixel(cursorX + col * size + sx,
                                                   y + row * size + sy, color);
                                }
                            }
                        }
                    }
                }
            }
        }

        cursorX += 6 * size; // 5 pixels + 1 space
    }
}

void LoginView::drawBufferCenteredText(int y, const char* text, uint16_t color, uint8_t size) {
    if (!text) return;
    int textWidth = strlen(text) * 6 * size;
    int x = (SCREEN_WIDTH - textWidth) / 2;
    drawBufferText(x, y, text, color, size);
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
    Serial.println("[LoginView] ========================================");
    Serial.println("[LoginView] Loading user profile...");

    // Clean up previous user
    if (m_user) {
        delete m_user;
        m_user = nullptr;
    }

#if FEATURE_DATABASE_INIT
    Serial.println("[LoginView] Database feature enabled, querying users...");

    // Check if database is initialized
    if (!DatabaseService::getInstance().isInitialized()) {
        Serial.println("[LoginView] ERROR: Database not initialized!");
        m_useDefaultIcon = true;
        return;
    }

    // Get first active user from database
    int userCount = 0;
    User** users = DatabaseService::getInstance().getAllUsers(userCount);

    Serial.printf("[LoginView] getAllUsers returned: %d users\n", userCount);

    if (userCount == 0 || !users) {
        Serial.println("[LoginView] No users found in database!");
        Serial.println("[LoginView] Check: Did you run Seed-Database.ps1?");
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

    Serial.printf("[LoginView] Loaded user: '%s' (ID: %d)\n",
                 m_user->getUsername().c_str(), m_user->getId());
    Serial.printf("[LoginView] Display name: '%s'\n",
                 m_user->getDisplayName().c_str());

    // Try to load profile image
    String profilePath = m_user->getProfileImagePath();
    Serial.printf("[LoginView] Profile image path: '%s'\n", profilePath.c_str());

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
        m_useDefaultIcon = true;
    }

    Serial.printf("[LoginView] Using fallback icon: %s\n",
                 m_useDefaultIcon ? "YES" : "NO");
    Serial.println("[LoginView] ========================================");
#else
    Serial.println("[LoginView] Database feature DISABLED - no user to load");
    m_useDefaultIcon = true;
#endif
}

void LoginView::onProfileTapped() {
    DEBUG_PRINTLN("[LoginView] Profile tapped!");

    if (!m_user) {
        DEBUG_PRINTLN("[LoginView] No user to authenticate");
        return;
    }

#if FEATURE_DATABASE_INIT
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
#else
    DEBUG_PRINTLN("[LoginView] Database disabled - cannot authenticate");
#endif
}

bool LoginView::isPointInProfile(int16_t x, int16_t y) const {
    int dx = x - m_profileCenterX;
    int dy = y - m_profileCenterY;
    return (dx * dx + dy * dy) <= (m_profileRadius * m_profileRadius);
}

PageView* createLoginView() {
    return new LoginView();
}
