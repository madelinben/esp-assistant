/**
 * @file TouchCST816.h
 * @brief CST816 touch controller driver for ESP32-S3-Touch-LCD-1.85C
 * @note Capacitive touch with gesture support
 */
#pragma once

#include <Arduino.h>
#include <Wire.h>
#include "TCA9554PWR.h"

// CST816 I2C configuration
#define CST816_ADDR            0x15
#define CST816_INT_PIN         4
#define CST816_RST_PIN         -1  // Controlled via EXIO1
#define I2C_MASTER_FREQ_HZ     400000

// Maximum touch points supported
#define CST816_LCD_TOUCH_MAX_POINTS 1

/**
 * @brief Touch gesture types (prefixed to avoid conflicts)
 */
enum CST816_Gesture {
    CST816_GESTURE_NONE = 0x00,
    CST816_GESTURE_SWIPE_UP = 0x01,
    CST816_GESTURE_SWIPE_DOWN = 0x02,
    CST816_GESTURE_SWIPE_LEFT = 0x03,
    CST816_GESTURE_SWIPE_RIGHT = 0x04,
    CST816_GESTURE_SINGLE_CLICK = 0x05,
    CST816_GESTURE_DOUBLE_CLICK = 0x0B,
    CST816_GESTURE_LONG_PRESS = 0x0C
};

// CST816 register addresses
#define CST816_REG_GESTURE_ID     0x01
#define CST816_REG_VERSION        0x15
#define CST816_REG_CHIP_ID        0xA7
#define CST816_REG_PROJ_ID        0xA8
#define CST816_REG_FW_VERSION     0xA9
#define CST816_REG_AUTO_SLEEP_TIME 0xF9
#define CST816_REG_DIS_AUTO_SLEEP 0xFE

/**
 * @brief Touch data structure
 */
struct CST816_Touch {
    uint8_t points;          ///< Number of touch points
    CST816_Gesture gesture;  ///< Detected gesture
    uint16_t x;              ///< X coordinate
    uint16_t y;              ///< Y coordinate
};

extern struct CST816_Touch touch_data;

/**
 * @brief Initialize touch controller
 * @return 1 on success
 */
uint8_t Touch_Init();

/**
 * @brief Process touch events (call in main loop)
 */
void Touch_Loop(void);

/**
 * @brief Reset touch controller via GPIO expander
 */
uint8_t CST816_Touch_Reset(void);

/**
 * @brief Configure auto-sleep mode
 * @param sleepState true to enable auto-sleep
 */
void CST816_AutoSleep(bool sleepState);

/**
 * @brief Read touch controller configuration
 */
uint16_t CST816_Read_cfg(void);

/**
 * @brief Get gesture name as string
 */
String Touch_GestureName(void);

/**
 * @brief Read touch data from controller
 */
uint8_t Touch_Read_Data(void);

/**
 * @brief Example touchpad read function
 */
void example_touchpad_read(void);

/**
 * @brief Touch interrupt service routine
 */
void IRAM_ATTR Touch_CST816_ISR(void);
