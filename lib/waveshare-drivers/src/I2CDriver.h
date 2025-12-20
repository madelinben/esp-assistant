/**
 * @file I2CDriver.h
 * @brief I2C driver for ESP32-S3-Touch-LCD-1.85C
 * @note Waveshare reference implementation with PascalCase naming
 */
#pragma once

#include <Wire.h>

// I2C pin definitions for ESP32-S3-Touch-LCD-1.85C
#define I2C_SCL_PIN 10
#define I2C_SDA_PIN 11

/**
 * @brief Initialize I2C bus
 */
void I2C_Init(void);

/**
 * @brief Read data from I2C device
 * @param driverAddr I2C device address
 * @param regAddr Register address to read from
 * @param regData Buffer to store read data
 * @param length Number of bytes to read
 * @return true on success, false on failure
 */
bool I2C_Read(uint8_t driverAddr, uint8_t regAddr, uint8_t* regData, uint32_t length);

/**
 * @brief Write data to I2C device
 * @param driverAddr I2C device address
 * @param regAddr Register address to write to
 * @param regData Data to write
 * @param length Number of bytes to write
 * @return true on success, false on failure
 */
bool I2C_Write(uint8_t driverAddr, uint8_t regAddr, const uint8_t* regData, uint32_t length);
