/**
 * @file TCA9554PWR.cpp
 * @brief Implementation of TCA9554PWR I/O Expander driver
 *
 * CRITICAL: This driver controls LCD reset via EXIO_PIN2
 * Must be initialized before display driver!
 */

#include "hardware/gpio-expander/TCA9554PWR.h"
#include "config/Config.h"

static bool g_initialized = false;

static uint8_t Read_REG(uint8_t REG) {
    Wire.beginTransmission(TCA9554_ADDRESS);
    Wire.write(REG);
    uint8_t result = Wire.endTransmission();
    if (result != 0) {
        Serial.printf("[TCA9554] ERROR: Read transfer failed! Error: %d\n", result);
        return 0xFF;
    }
    Wire.requestFrom((uint8_t)TCA9554_ADDRESS, (uint8_t)1);
    if (Wire.available()) {
        return Wire.read();
    }
    Serial.println("[TCA9554] ERROR: No data available after requestFrom!");
    return 0xFF;
}

static uint8_t Write_REG(uint8_t REG, uint8_t Data) {
    Wire.beginTransmission(TCA9554_ADDRESS);
    Wire.write(REG);
    Wire.write(Data);
    uint8_t result = Wire.endTransmission();
    if (result != 0) {
        Serial.printf("[TCA9554] ERROR: Write transfer failed! Error: %d, REG: 0x%02X, Data: 0x%02X\n",
                      result, REG, Data);
        return 0xFF;
    }
    Serial.printf("[TCA9554] Write OK: REG=0x%02X, Data=0x%02X\n", REG, Data);
    return 0;
}

void TCA9554PWR_Init(uint8_t PinState) {
    Serial.println("[TCA9554] ========================================");
    Serial.println("[TCA9554] Initializing GPIO Expander...");
    Serial.printf("[TCA9554] I2C Address: 0x%02X\n", TCA9554_ADDRESS);

    // Set all pins as output (PinState = 0x00 means all outputs)
    uint8_t result = Write_REG(TCA9554_CONFIG_REG, PinState);
    if (result == 0xFF) {
        Serial.println("[TCA9554] ERROR: Failed to configure pins!");
        Serial.println("[TCA9554] Check I2C wiring: SDA=GPIO11, SCL=GPIO10");
        return;
    }

    // Set initial output state (all low)
    Write_REG(TCA9554_OUTPUT_REG, 0x00);

    // Verify communication by reading back config
    uint8_t readBack = Read_REG(TCA9554_CONFIG_REG);
    if (readBack == PinState) {
        Serial.printf("[TCA9554] Config verified: 0x%02X\n", readBack);
        g_initialized = true;
    } else {
        Serial.printf("[TCA9554] WARNING: Config mismatch! Expected: 0x%02X, Got: 0x%02X\n",
                      PinState, readBack);
    }

    Serial.printf("[TCA9554] Initialized with mode: 0x%02X\n", PinState);
    Serial.println("[TCA9554] ========================================");
}

void Set_EXIO(uint8_t Pin, uint8_t State) {
    if (State > 1 || Pin < 1 || Pin > 8) {
        Serial.printf("[TCA9554] ERROR: Invalid pin (%d) or state (%d)!\n", Pin, State);
        return;
    }

    uint8_t bitsStatus = Read_REG(TCA9554_OUTPUT_REG);
    if (bitsStatus == 0xFF) {
        Serial.println("[TCA9554] ERROR: Failed to read current state!");
        return;
    }

    uint8_t Data;

    if (State == 1) {
        Data = (0x01 << (Pin - 1)) | bitsStatus;
    } else {
        Data = (~(0x01 << (Pin - 1))) & bitsStatus;
    }

    // Special logging for LCD reset pin
    if (Pin == TCA9554_LCD_RST) {
        Serial.printf("[TCA9554] LCD_RST (EXIO%d) = %s\n", Pin, State ? "HIGH" : "LOW");
    }

    Write_REG(TCA9554_OUTPUT_REG, Data);
}

void Set_EXIOS(uint8_t PinState) {
    Write_REG(TCA9554_OUTPUT_REG, PinState);
}

uint8_t Read_EXIO(uint8_t Pin) {
    uint8_t inputBits = Read_REG(TCA9554_INPUT_REG);
    return (inputBits >> (Pin - 1)) & 0x01;
}

void Mode_EXIO(uint8_t Pin, uint8_t State) {
    uint8_t bitsStatus = Read_REG(TCA9554_CONFIG_REG);
    uint8_t Data;

    if (State == 1) {
        Data = (0x01 << (Pin - 1)) | bitsStatus;
    } else {
        Data = (~(0x01 << (Pin - 1))) & bitsStatus;
    }

    Write_REG(TCA9554_CONFIG_REG, Data);
}
