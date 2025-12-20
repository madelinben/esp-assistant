/**
 * @file PinEntryView.cpp
 * @brief Implementation of PinEntryView with double-buffered rendering
 *
 * Handles PIN entry with number pad and validation.
 * Uses frame buffer for flicker-free display updates.
 */

#include "views/pages/PinEntryView.h"
#include "hardware/display/DisplayDriver.h"
#include "controllers/NavigationController.h"
#include "controllers/TouchController.h"
#include "controllers/AuthController.h"
#include "views/pages/HomeMenuView.h"
#include <esp_heap_caps.h>

// Layout constants - optimized for 360x360 circular display
static const int DOT_Y = 70;
static const int DOT_SPACING = 28;
static const int DOT_RADIUS = 8;
static const int BUTTON_SIZE = 45;       // Smaller buttons to fit
static const int BUTTON_SPACING = 6;     // Tighter spacing
static const int PAD_START_Y = 110;      // Start higher
static const int ERROR_SHAKE_DURATION = 500;  // ms
static const int ERROR_SHAKE_AMPLITUDE = 10;

// Simple 5x7 font for buffer rendering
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

PinEntryView::PinEntryView(int userId)
    : m_userId(userId)
    , m_pinLength(0)
    , m_isLocked(false)
    , m_showingError(false)
    , m_errorStartTime(0)
    , m_shakeOffset(0)
    , m_frameBuffer(nullptr)
    , m_bufferAllocated(false) {

    m_isActive = false;
    m_isDirty = true;
    memset(m_enteredPin, 0, sizeof(m_enteredPin));
    memset(m_buttons, 0, sizeof(m_buttons));
}

PinEntryView::~PinEntryView() {
    freeFrameBuffer();
}

bool PinEntryView::allocateFrameBuffer() {
    if (m_bufferAllocated) return true;

    size_t bufferSize = SCREEN_WIDTH * SCREEN_HEIGHT * sizeof(uint16_t);

    // Try PSRAM first
    m_frameBuffer = (uint16_t*)heap_caps_malloc(bufferSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!m_frameBuffer) {
        DEBUG_PRINTLN("[PinEntryView] PSRAM alloc failed, trying heap...");
        m_frameBuffer = (uint16_t*)malloc(bufferSize);
    }

    if (m_frameBuffer) {
        m_bufferAllocated = true;
        DEBUG_PRINTF("[PinEntryView] Frame buffer allocated: %d bytes\n", bufferSize);
        return true;
    }

    DEBUG_PRINTLN("[PinEntryView] ERROR: Failed to allocate frame buffer!");
    return false;
}

void PinEntryView::freeFrameBuffer() {
    if (m_frameBuffer) {
        heap_caps_free(m_frameBuffer);
        m_frameBuffer = nullptr;
        m_bufferAllocated = false;
        DEBUG_PRINTLN("[PinEntryView] Frame buffer freed");
    }
}

void PinEntryView::onEnter() {
    DEBUG_PRINTF("[PinEntryView] Entering for user %d\n", m_userId);

    m_isActive = true;
    m_isDirty = true;
    m_pinLength = 0;
    m_showingError = false;
    m_isLocked = false;
    memset(m_enteredPin, 0, sizeof(m_enteredPin));

    // Allocate frame buffer
    if (!allocateFrameBuffer()) {
        DEBUG_PRINTLN("[PinEntryView] WARNING: No frame buffer");
    }

    // Calculate button positions (3x4 grid)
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
                m_buttons[buttonIndex].value = row * 3 + col + 1;
            } else {
                if (col == 0) m_buttons[buttonIndex].value = -1;
                else if (col == 1) m_buttons[buttonIndex].value = 0;
                else m_buttons[buttonIndex].value = -2;
            }
            buttonIndex++;
        }
    }

    DEBUG_PRINTLN("[PinEntryView] Entered");
}

void PinEntryView::onExit() {
    DEBUG_PRINTLN("[PinEntryView] Exiting...");
    m_isActive = false;
    freeFrameBuffer();
}

void PinEntryView::update() {
    if (m_showingError) {
        unsigned long elapsed = millis() - m_errorStartTime;
        if (elapsed < ERROR_SHAKE_DURATION) {
            float progress = (float)elapsed / ERROR_SHAKE_DURATION;
            float shake = sin(progress * 6 * PI) * (1.0f - progress);
            m_shakeOffset = (int)(shake * ERROR_SHAKE_AMPLITUDE);
            setDirty();
        } else {
            m_showingError = false;
            m_shakeOffset = 0;
            m_pinLength = 0;
            memset(m_enteredPin, 0, sizeof(m_enteredPin));
            setDirty();
            DEBUG_PRINTLN("[PinEntryView] Error animation complete, PIN cleared");
        }
    }
}

void PinEntryView::render() {
    if (!m_isDirty) return;

    if (m_bufferAllocated && m_frameBuffer) {
        // Double-buffered rendering
        renderToBuffer();
        DisplayDriver::getInstance().drawBitmap(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, m_frameBuffer);
    } else {
        // Fallback - direct rendering (will flicker)
        DisplayDriver& display = DisplayDriver::getInstance();
        display.fillScreen(COLOR_BACKGROUND);
        display.drawCircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, SCREEN_RADIUS - 2, COLOR_BLUE);

        if (m_isLocked) {
            drawLockoutScreen();
        } else {
            display.drawCenteredText(40, "ENTER PIN", COLOR_TEXT, 2);
            drawPinDots();
            drawNumberPad();
        }
    }

    clearDirty();
}

void PinEntryView::renderToBuffer() {
    if (!m_frameBuffer) return;

    // Fill background
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        m_frameBuffer[i] = COLOR_BACKGROUND;
    }

    // Draw border
    drawBufferCircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, SCREEN_RADIUS - 2, COLOR_BLUE, false);

    if (m_isLocked) {
        drawBufferCenteredText(SCREEN_CENTER_Y - 40, "LOCKED", COLOR_ERROR, 3);
        drawBufferCenteredText(SCREEN_CENTER_Y + 20, "TRY AGAIN LATER", COLOR_TEXT, 1);
    } else {
        // Title
        drawBufferCenteredText(40, "ENTER PIN", COLOR_TEXT, 2);

        // PIN dots
        int totalWidth = (PIN_LENGTH - 1) * DOT_SPACING;
        int startX = (SCREEN_WIDTH - totalWidth) / 2 + m_shakeOffset;

        for (int i = 0; i < PIN_LENGTH; i++) {
            int x = startX + i * DOT_SPACING;
            if (i < m_pinLength) {
                drawBufferCircle(x, DOT_Y, DOT_RADIUS, m_showingError ? COLOR_ERROR : COLOR_TEXT, true);
            } else {
                drawBufferCircle(x, DOT_Y, DOT_RADIUS, COLOR_TEXT_DIM, false);
            }
        }

        // Number pad buttons
        for (int i = 0; i < 12; i++) {
            char label[4] = {0};
            uint16_t bgColor = COLOR_PRIMARY;

            if (m_buttons[i].value >= 0 && m_buttons[i].value <= 9) {
                snprintf(label, sizeof(label), "%d", m_buttons[i].value);
            } else if (m_buttons[i].value == -1) {
                strcpy(label, "X");  // X icon for delete
                bgColor = COLOR_ERROR;  // Red background
            } else if (m_buttons[i].value == -2) {
                strcpy(label, ">");  // Tick/checkmark represented as >
                bgColor = COLOR_SUCCESS;  // Always green
            }

            int cx = m_buttons[i].x + BUTTON_SIZE / 2;
            int cy = m_buttons[i].y + BUTTON_SIZE / 2;
            int radius = BUTTON_SIZE / 2 - 2;

            // Button background
            drawBufferCircle(cx, cy, radius, bgColor, true);
            // Button border
            drawBufferCircle(cx, cy, radius, COLOR_CYAN, false);

            // Button label or icon
            if (m_buttons[i].value == -1) {
                // Draw X icon for delete (same size as tick)
                int iconSize = 7;
                int thickness = 2;
                for (int t = 0; t < thickness; t++) {
                    for (int j = -iconSize; j <= iconSize; j++) {
                        drawBufferPixel(cx + j, cy + j + t, COLOR_TEXT);
                        drawBufferPixel(cx + j, cy - j + t, COLOR_TEXT);
                    }
                }
            } else if (m_buttons[i].value == -2) {
                // Draw tick/checkmark icon for submit (same size as X)
                int iconSize = 7;
                int thickness = 2;
                // Checkmark: short leg goes down-right, long leg goes up-right
                for (int t = 0; t < thickness; t++) {
                    // Short leg (bottom-left to center-bottom)
                    for (int j = 0; j <= iconSize/2; j++) {
                        drawBufferPixel(cx - iconSize/2 + j, cy + t + j, COLOR_TEXT);
                    }
                    // Long leg (center-bottom to top-right)
                    for (int j = 0; j <= iconSize; j++) {
                        drawBufferPixel(cx - iconSize/2 + iconSize/2 + j, cy + t + iconSize/2 - j, COLOR_TEXT);
                    }
                }
            } else {
                // Regular text label for numbers
                int textLen = strlen(label);
                int textX = cx - (textLen * 6) / 2;
                int textY = cy - 3;
                drawBufferText(textX, textY, label, COLOR_TEXT, 1);
            }
        }
    }

    // Byte-swap for display
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        uint16_t pixel = m_frameBuffer[i];
        m_frameBuffer[i] = (pixel >> 8) | (pixel << 8);
    }
}

void PinEntryView::drawBufferPixel(int x, int y, uint16_t color) {
    if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT && m_frameBuffer) {
        m_frameBuffer[y * SCREEN_WIDTH + x] = color;
    }
}

void PinEntryView::drawBufferCircle(int cx, int cy, int radius, uint16_t color, bool filled) {
    if (filled) {
        for (int y = -radius; y <= radius; y++) {
            for (int x = -radius; x <= radius; x++) {
                if (x * x + y * y <= radius * radius) {
                    drawBufferPixel(cx + x, cy + y, color);
                }
            }
        }
    } else {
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

void PinEntryView::drawBufferText(int x, int y, const char* text, uint16_t color, uint8_t size) {
    if (!text) return;

    int cursorX = x;

    while (*text) {
        char c = *text++;

        int idx = -1;
        if (c >= ' ' && c <= 'Z') {
            idx = c - ' ';
        } else if (c >= 'a' && c <= 'z') {
            idx = c - 'a' + ('A' - ' ');
        }

        if (idx >= 0 && idx < 59) {
            for (int col = 0; col < 5; col++) {
                uint8_t line = font5x7[idx][col];
                for (int row = 0; row < 7; row++) {
                    if (line & (1 << row)) {
                        if (size == 1) {
                            drawBufferPixel(cursorX + col, y + row, color);
                        } else {
                            for (int sy = 0; sy < size; sy++) {
                                for (int sx = 0; sx < size; sx++) {
                                    drawBufferPixel(cursorX + col * size + sx, y + row * size + sy, color);
                                }
                            }
                        }
                    }
                }
            }
        }

        cursorX += 6 * size;
    }
}

void PinEntryView::drawBufferCenteredText(int y, const char* text, uint16_t color, uint8_t size) {
    if (!text) return;
    int textWidth = strlen(text) * 6 * size;
    int x = (SCREEN_WIDTH - textWidth) / 2;
    drawBufferText(x, y, text, color, size);
}

void PinEntryView::drawPinDots() {
    // Used only for fallback direct rendering
    DisplayDriver& display = DisplayDriver::getInstance();

    int totalWidth = (PIN_LENGTH - 1) * DOT_SPACING;
    int startX = (SCREEN_WIDTH - totalWidth) / 2 + m_shakeOffset;

    for (int i = 0; i < PIN_LENGTH; i++) {
        int x = startX + i * DOT_SPACING;
        if (i < m_pinLength) {
            display.fillCircle(x, DOT_Y, DOT_RADIUS, m_showingError ? COLOR_ERROR : COLOR_TEXT);
        } else {
            display.drawCircle(x, DOT_Y, DOT_RADIUS, COLOR_TEXT_DIM);
        }
    }
}

void PinEntryView::drawNumberPad() {
    // Used only for fallback direct rendering
    for (int i = 0; i < 12; i++) {
        char label[4] = {0};
        uint16_t bgColor = COLOR_PRIMARY;
        uint16_t textColor = COLOR_TEXT;

        if (m_buttons[i].value >= 0 && m_buttons[i].value <= 9) {
            snprintf(label, sizeof(label), "%d", m_buttons[i].value);
        } else if (m_buttons[i].value == -1) {
            strcpy(label, "X");  // X icon for delete
            bgColor = COLOR_ERROR;  // Red background
        } else if (m_buttons[i].value == -2) {
            strcpy(label, ">");  // Tick/checkmark
            bgColor = COLOR_SUCCESS;  // Always green
        }

        drawButton(m_buttons[i].x, m_buttons[i].y, label, bgColor, textColor);
    }
}

void PinEntryView::drawButton(int x, int y, const char* label, uint16_t bgColor, uint16_t textColor) {
    DisplayDriver& display = DisplayDriver::getInstance();

    int cx = x + BUTTON_SIZE / 2;
    int cy = y + BUTTON_SIZE / 2;
    int radius = BUTTON_SIZE / 2 - 2;

    display.fillCircle(cx, cy, radius, bgColor);
    display.drawCircle(cx, cy, radius, COLOR_CYAN);

    int textLen = strlen(label);
    int textX = cx - (textLen * 6) / 2;
    int textY = cy - 4;
    display.drawText(textX, textY, label, textColor, 1);
}

void PinEntryView::drawLockoutScreen() {
    DisplayDriver& display = DisplayDriver::getInstance();
    display.drawCenteredText(SCREEN_CENTER_Y - 40, "LOCKED", COLOR_ERROR, 3);
    display.drawCenteredText(SCREEN_CENTER_Y + 20, "TRY AGAIN LATER", COLOR_TEXT, 1);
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
    return -99;
}

void PinEntryView::onDigitPressed(int digit) {
    DEBUG_PRINTF("[PinEntryView] Digit pressed: %d, current length: %d\n", digit, m_pinLength);

    if (m_pinLength < PIN_LENGTH) {
        m_enteredPin[m_pinLength] = '0' + digit;
        m_pinLength++;
        setDirty();

        DEBUG_PRINTF("[PinEntryView] PIN now has %d digits\n", m_pinLength);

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
        setDirty();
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
    DEBUG_PRINTLN("[PinEntryView] PIN incorrect - showing error, allowing retry");

    m_showingError = true;
    m_errorStartTime = millis();
    setDirty();

    m_isLocked = false;
}

void PinEntryView::showSuccess() {
    DEBUG_PRINTLN("[PinEntryView] PIN correct - navigating to home");

    HomeMenuView* homeView = new HomeMenuView();
    NavigationController::getInstance().replace(homeView);
}

PageView* createPinEntryView(int userId) {
    return new PinEntryView(userId);
}
