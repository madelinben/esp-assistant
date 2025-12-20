/**
 * @file TouchDriver.cpp
 * @brief Implementation of TouchDriver using Waveshare CST816 library
 */

#include "hardware/touch/TouchDriver.h"
#include "TouchCST816.h"  // Waveshare library

TouchDriver& TouchDriver::getInstance() {
    static TouchDriver instance;
    return instance;
}

TouchDriver::TouchDriver()
    : m_initialized(false) {
}

TouchDriver::~TouchDriver() {
}

bool TouchDriver::init() {
    if (m_initialized) {
        Serial.println("[TouchDriver] Already initialized");
        return true;
    }

    Serial.println("[TouchDriver] ========================================");
    Serial.println("[TouchDriver] Initializing CST816 touch controller...");
    Serial.printf("[TouchDriver] I2C Address: 0x%02X\n", CST816_ADDR);
    Serial.printf("[TouchDriver] INT Pin: %d\n", CST816_INT_PIN);

    // Use Waveshare library's touch initialization
    // This will reset via EXIO1 and configure interrupt
    Serial.println("[TouchDriver] Calling Touch_Init()...");
    if (!Touch_Init()) {
        Serial.println("[TouchDriver] ERROR: Touch_Init() failed!");
        Serial.println("[TouchDriver] Check I2C connection and power");
        return false;
    }

    m_initialized = true;
    Serial.println("[TouchDriver] Touch controller initialized successfully");
    Serial.println("[TouchDriver] ========================================");
    return true;
}

bool TouchDriver::read(TouchData& data) {
    if (!m_initialized) {
        return false;
    }

    // Use Waveshare library's touch read
    Touch_Read_Data();

    // Copy data from Waveshare's global touch_data struct
    data.touched = (touch_data.points > 0);
    data.x = touch_data.x;
    data.y = touch_data.y;
    data.gesture = (uint8_t)touch_data.gesture;

    return data.touched;
}

bool TouchDriver::hasInterrupt() {
    // Check interrupt pin
    return digitalRead(CST816_INT_PIN) == LOW;
}

bool TouchDriver::readRegister(uint8_t reg, uint8_t* data, uint8_t len) {
    // This is now handled by the Waveshare library
    return true;
}
