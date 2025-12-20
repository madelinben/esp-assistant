/**
 * @file I2CDriver.cpp
 * @brief I2C driver implementation for ESP32-S3-Touch-LCD-1.85C
 */

#include "I2CDriver.h"

void I2C_Init(void) {
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
}

bool I2C_Read(uint8_t driverAddr, uint8_t regAddr, uint8_t* regData, uint32_t length) {
    Wire.beginTransmission(driverAddr);
    Wire.write(regAddr);
    if (Wire.endTransmission(true)) {
        printf("I2C Read transmission failed\r\n");
        return false;
    }
    Wire.requestFrom(driverAddr, length);
    for (uint32_t i = 0; i < length; i++) {
        *regData++ = Wire.read();
    }
    return true;
}

bool I2C_Write(uint8_t driverAddr, uint8_t regAddr, const uint8_t* regData, uint32_t length) {
    Wire.beginTransmission(driverAddr);
    Wire.write(regAddr);
    for (uint32_t i = 0; i < length; i++) {
        Wire.write(*regData++);
    }
    if (Wire.endTransmission(true)) {
        printf("I2C Write transmission failed\r\n");
        return false;
    }
    return true;
}
