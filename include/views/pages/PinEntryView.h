/**
 * @file PinEntryView.h
 * @brief PIN entry page view for user authentication - MVC View Layer
 *
 * Displays a number pad for 4-digit PIN entry with visual feedback.
 * Part of MVC architecture - View layer (page).
 */

#ifndef PIN_ENTRY_VIEW_H
#define PIN_ENTRY_VIEW_H

#include "controllers/NavigationController.h"
#include "controllers/AuthController.h"
#include "config/Config.h"

/**
 * @class PinEntryView
 * @brief PIN entry page with number pad
 *
 * Features:
 * - Circular number pad (0-9, delete, confirm)
 * - 4 indicator dots showing progress
 * - Masked input (dots instead of numbers)
 * - Error shake animation on wrong PIN
 * - Lockout display after max attempts
 */
class PinEntryView : public PageView {
public:
    /**
     * @brief Constructor
     * @param userId User ID to authenticate
     */
    explicit PinEntryView(int userId);

    /**
     * @brief Destructor
     */
    ~PinEntryView();

    // PageView interface
    void onEnter() override;
    void onExit() override;
    void update() override;
    void render() override;
    void handleTouch(TouchEvent event) override;
    const char* getName() const override { return "PinEntry"; }

private:
    // Drawing methods
    void drawPinDots();
    void drawNumberPad();
    void drawButton(int x, int y, const char* label, uint16_t bgColor, uint16_t textColor);
    void drawLockoutScreen();

    // Input handlers
    void onDigitPressed(int digit);
    void onDeletePressed();
    void onConfirmPressed();

    // Validation
    void validatePin();
    void showError();
    void showSuccess();

    // Button hit testing
    int getButtonAtPosition(int16_t x, int16_t y);

    // Double buffering
    bool allocateFrameBuffer();
    void freeFrameBuffer();
    void renderToBuffer();
    void drawBufferPixel(int x, int y, uint16_t color);
    void drawBufferCircle(int cx, int cy, int radius, uint16_t color, bool filled);
    void drawBufferText(int x, int y, const char* text, uint16_t color, uint8_t size);
    void drawBufferCenteredText(int y, const char* text, uint16_t color, uint8_t size);

    // Member variables
    int m_userId;
    char m_enteredPin[PIN_LENGTH + 1];  // 4 digits + null
    int m_pinLength;
    bool m_isLocked;
    bool m_showingError;
    unsigned long m_errorStartTime;
    int m_shakeOffset;

    // Button layout (calculated in onEnter)
    struct ButtonPos {
        int x, y;
        int value;  // 0-9, or -1 for delete, -2 for confirm
    };
    ButtonPos m_buttons[12];  // 0-9, delete, confirm

    // Frame buffer for double buffering
    uint16_t* m_frameBuffer;
    bool m_bufferAllocated;
};

/**
 * @brief Factory function for PinEntryView
 * @param userId User ID to authenticate
 * @return Pointer to new PinEntryView instance
 */
PageView* createPinEntryView(int userId);

#endif // PIN_ENTRY_VIEW_H
