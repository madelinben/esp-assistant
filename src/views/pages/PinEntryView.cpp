/**
 * @file PinEntryView.cpp
 * @brief Implementation of PinEntryView
 * 
 * Handles PIN entry with number pad and validation.
 */

#include "views/pages/PinEntryView.h"
#include "hardware/display/DisplayDriver.h"
#include "controllers/NavigationController.h"
#include "controllers/TouchController.h"
#include "controllers/AuthController.h"
#include "views/pages/HomeMenuView.h"

// Layout constants
static const int DOT_Y = 80;
static const int DOT_SPACING = 30;
static const int DOT_RADIUS = 10;
static const int BUTTON_SIZE = 55;
static const int BUTTON_SPACING = 10;
static const int PAD_START_Y = 140;
static const int ERROR_SHAKE_DURATION = 500;  // ms
static const int ERROR_SHAKE_AMPLITUDE = 10;

PinEntryView::PinEntryView(int userId)
    : m_userId(userId)
    , m_pinLength(0)
    , m_isLocked(false)
    , m_showingError(false)
    , m_errorStartTime(0)
    , m_shakeOffset(0) {
    
    m_isActive = false;
    memset(m_enteredPin, 0, sizeof(m_enteredPin));
    memset(m_buttons, 0, sizeof(m_buttons));
}

PinEntryView::~PinEntryView() {
}

void PinEntryView::onEnter() {
    DEBUG_PRINTF("[PinEntryView] Entering for user %d\n", m_userId);
    
    m_isActive = true;
    m_pinLength = 0;
    m_showingError = false;
    memset(m_enteredPin, 0, sizeof(m_enteredPin));
    
    // Check if locked out
    m_isLocked = AuthController::getInstance().isLocked(m_userId);
    
    // Calculate button positions (3x4 grid)
    // Layout: 1 2 3 / 4 5 6 / 7 8 9 / DEL 0 OK
    int padWidth = 3 * BUTTON_SIZE + 2 * BUTTON_SPACING;
    int startX = (SCREEN_WIDTH - padWidth) / 2;
    
    int buttonIndex = 0;
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 3; col++) {
            int x = startX + col * (BUTTON_SIZE + BUTTON_SPACING);
            int y = PAD_START_Y + row * (BUTTON_SIZE + BUTTON_SPACING);
            
            m_buttons[buttonIndex].x = x;
            m_buttons[buttonIndex].y = y;
            
            if (row < 3) {
                // Digits 1-9
                m_buttons[buttonIndex].value = row * 3 + col + 1;
            } else {
                // Bottom row: DEL, 0, OK
                if (col == 0) m_buttons[buttonIndex].value = -1;  // Delete
                else if (col == 1) m_buttons[buttonIndex].value = 0;
                else m_buttons[buttonIndex].value = -2;  // Confirm
            }
            buttonIndex++;
        }
    }
    
    DEBUG_PRINTLN("[PinEntryView] Entered");
}

void PinEntryView::onExit() {
    DEBUG_PRINTLN("[PinEntryView] Exiting...");
    m_isActive = false;
}

void PinEntryView::update() {
    // Check if lockout has expired
    if (m_isLocked) {
        m_isLocked = AuthController::getInstance().isLocked(m_userId);
    }
    
    // Handle error shake animation
    if (m_showingError) {
        unsigned long elapsed = millis() - m_errorStartTime;
        if (elapsed < ERROR_SHAKE_DURATION) {
            // Oscillate shake offset
            float progress = (float)elapsed / ERROR_SHAKE_DURATION;
            float shake = sin(progress * 6 * PI) * (1.0f - progress);
            m_shakeOffset = (int)(shake * ERROR_SHAKE_AMPLITUDE);
        } else {
            m_showingError = false;
            m_shakeOffset = 0;
            m_pinLength = 0;
            memset(m_enteredPin, 0, sizeof(m_enteredPin));
        }
    }
}

void PinEntryView::render() {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    // Clear screen
    display.fillScreen(COLOR_BACKGROUND);
    
    // Draw border
    display.drawCircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, SCREEN_RADIUS - 2, COLOR_BLUE);
    
    if (m_isLocked) {
        drawLockoutScreen();
        return;
    }
    
    // Draw title
    display.drawCenteredText(40, "ENTER PIN", COLOR_TEXT, 2);
    
    // Draw PIN dots (with shake offset if error)
    drawPinDots();
    
    // Draw number pad
    drawNumberPad();
}

void PinEntryView::drawPinDots() {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    int totalWidth = (PIN_LENGTH - 1) * DOT_SPACING;
    int startX = (SCREEN_WIDTH - totalWidth) / 2 + m_shakeOffset;
    
    for (int i = 0; i < PIN_LENGTH; i++) {
        int x = startX + i * DOT_SPACING;
        
        if (i < m_pinLength) {
            // Filled dot
            display.fillCircle(x, DOT_Y, DOT_RADIUS, 
                              m_showingError ? COLOR_ERROR : COLOR_TEXT);
        } else {
            // Empty dot (ring)
            display.drawCircle(x, DOT_Y, DOT_RADIUS, COLOR_TEXT_DIM);
        }
    }
}

void PinEntryView::drawNumberPad() {
    for (int i = 0; i < 12; i++) {
        char label[4] = {0};
        uint16_t bgColor = COLOR_PRIMARY;
        uint16_t textColor = COLOR_TEXT;
        
        if (m_buttons[i].value >= 0 && m_buttons[i].value <= 9) {
            snprintf(label, sizeof(label), "%d", m_buttons[i].value);
        } else if (m_buttons[i].value == -1) {
            strcpy(label, "<");  // Delete
            bgColor = COLOR_WARNING;
        } else if (m_buttons[i].value == -2) {
            strcpy(label, "OK");  // Confirm
            bgColor = m_pinLength == PIN_LENGTH ? COLOR_SUCCESS : COLOR_TEXT_DIM;
        }
        
        drawButton(m_buttons[i].x, m_buttons[i].y, label, bgColor, textColor);
    }
}

void PinEntryView::drawButton(int x, int y, const char* label, uint16_t bgColor, uint16_t textColor) {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    int cx = x + BUTTON_SIZE / 2;
    int cy = y + BUTTON_SIZE / 2;
    int radius = BUTTON_SIZE / 2 - 2;
    
    // Draw filled circle button
    display.fillCircle(cx, cy, radius, bgColor);
    
    // Draw button border
    display.drawCircle(cx, cy, radius, COLOR_CYAN);
    
    // Draw label centered
    int textLen = strlen(label);
    int textX = cx - (textLen * 6) / 2;  // Approximate centering
    int textY = cy - 4;  // Center vertically (font is 7px high)
    display.drawText(textX, textY, label, textColor, 1);
}

void PinEntryView::drawLockoutScreen() {
    DisplayDriver& display = DisplayDriver::getInstance();
    
    int remaining = AuthController::getInstance().getRemainingLockSeconds(m_userId);
    
    display.drawCenteredText(SCREEN_CENTER_Y - 40, "LOCKED", COLOR_ERROR, 3);
    
    char msg[32];
    snprintf(msg, sizeof(msg), "TRY AGAIN IN %d S", remaining);
    display.drawCenteredText(SCREEN_CENTER_Y + 20, msg, COLOR_TEXT, 1);
}

void PinEntryView::handleTouch(TouchEvent event) {
    if (m_isLocked || m_showingError) return;
    
    if (event == TAP) {
        TouchController& touchCtrl = TouchController::getInstance();
        TouchPoint touch = touchCtrl.getCurrentTouch();
        
        int button = getButtonAtPosition(touch.x, touch.y);
        
        if (button >= 0 && button <= 9) {
            onDigitPressed(button);
        } else if (button == -1) {
            onDeletePressed();
        } else if (button == -2) {
            onConfirmPressed();
        }
    }
}

int PinEntryView::getButtonAtPosition(int16_t x, int16_t y) {
    for (int i = 0; i < 12; i++) {
        int cx = m_buttons[i].x + BUTTON_SIZE / 2;
        int cy = m_buttons[i].y + BUTTON_SIZE / 2;
        int radius = BUTTON_SIZE / 2;
        
        int dx = x - cx;
        int dy = y - cy;
        
        if (dx * dx + dy * dy <= radius * radius) {
            return m_buttons[i].value;
        }
    }
    return -99;  // No button hit
}

void PinEntryView::onDigitPressed(int digit) {
    DEBUG_PRINTF("[PinEntryView] Digit pressed: %d\n", digit);
    
    if (m_pinLength < PIN_LENGTH) {
        m_enteredPin[m_pinLength] = '0' + digit;
        m_pinLength++;
        
        // Auto-validate when 4 digits entered
        if (m_pinLength == PIN_LENGTH) {
            validatePin();
        }
    }
}

void PinEntryView::onDeletePressed() {
    DEBUG_PRINTLN("[PinEntryView] Delete pressed");
    
    if (m_pinLength > 0) {
        m_pinLength--;
        m_enteredPin[m_pinLength] = 0;
    }
}

void PinEntryView::onConfirmPressed() {
    DEBUG_PRINTLN("[PinEntryView] Confirm pressed");
    
    if (m_pinLength == PIN_LENGTH) {
        validatePin();
    }
}

void PinEntryView::validatePin() {
    DEBUG_PRINTF("[PinEntryView] Validating PIN for user %d\n", m_userId);
    
    if (AuthController::getInstance().validatePin(m_userId, m_enteredPin)) {
        showSuccess();
    } else {
        showError();
    }
}

void PinEntryView::showError() {
    DEBUG_PRINTLN("[PinEntryView] PIN incorrect - showing error");
    
    m_showingError = true;
    m_errorStartTime = millis();
    
    // Check if now locked
    m_isLocked = AuthController::getInstance().isLocked(m_userId);
}

void PinEntryView::showSuccess() {
    DEBUG_PRINTLN("[PinEntryView] PIN correct - navigating to home");
    
    // Navigate to home menu
    HomeMenuView* homeView = new HomeMenuView();
    NavigationController::getInstance().replace(homeView);
}

PageView* createPinEntryView(int userId) {
    return new PinEntryView(userId);
}

