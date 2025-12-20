/**
 * @file TCA9554PWR.cpp
 * @brief TCA9554PWR GPIO expander driver implementation
 */

#include "TCA9554PWR.h"

uint8_t Read_REG(uint8_t reg) {
    Wire.beginTransmission(TCA9554_ADDRESS);
    Wire.write(reg);
    uint8_t result = Wire.endTransmission();
    if (result != 0) {
        printf("TCA9554 read transfer failed\r\n");
    }
    Wire.requestFrom(TCA9554_ADDRESS, 1);
    uint8_t bitsStatus = Wire.read();
    return bitsStatus;
}

uint8_t Write_REG(uint8_t reg, uint8_t data) {
    Wire.beginTransmission(TCA9554_ADDRESS);
    Wire.write(reg);
    Wire.write(data);
    uint8_t result = Wire.endTransmission();
    if (result != 0) {
        printf("TCA9554 write failed\r\n");
        return -1;
    }
    return 0;
}

void Mode_EXIO(uint8_t pin, uint8_t state) {
    uint8_t bitsStatus = Read_REG(TCA9554_CONFIG_REG);
    uint8_t data = (0x01 << (pin - 1)) | bitsStatus;
    uint8_t result = Write_REG(TCA9554_CONFIG_REG, data);
    if (result != 0) {
        printf("TCA9554 I/O config failed\r\n");
    }
}

void Mode_EXIOS(uint8_t pinState) {
    uint8_t result = Write_REG(TCA9554_CONFIG_REG, pinState);
    if (result != 0) {
        printf("TCA9554 I/O config failed\r\n");
    }
}

uint8_t Read_EXIO(uint8_t pin) {
    uint8_t inputBits = Read_REG(TCA9554_INPUT_REG);
    uint8_t bitStatus = (inputBits >> (pin - 1)) & 0x01;
    return bitStatus;
}

uint8_t Read_EXIOS(uint8_t reg) {
    uint8_t inputBits = Read_REG(reg);
    return inputBits;
}

void Set_EXIO(uint8_t pin, uint8_t state) {
    if (state < 2 && pin < 9 && pin > 0) {
        uint8_t bitsStatus = Read_EXIOS(TCA9554_OUTPUT_REG);
        uint8_t data;
        if (state == 1) {
            data = (0x01 << (pin - 1)) | bitsStatus;
        } else {
            data = (~(0x01 << (pin - 1))) & bitsStatus;
        }
        uint8_t result = Write_REG(TCA9554_OUTPUT_REG, data);
        if (result != 0) {
            printf("TCA9554 set GPIO failed\r\n");
        }
    } else {
        printf("TCA9554 parameter error\r\n");
    }
}

void Set_EXIOS(uint8_t pinState) {
    uint8_t result = Write_REG(TCA9554_OUTPUT_REG, pinState);
    if (result != 0) {
        printf("TCA9554 set GPIO failed\r\n");
    }
}

void Set_Toggle(uint8_t pin) {
    uint8_t bitsStatus = Read_EXIO(pin);
    Set_EXIO(pin, (bool)!bitsStatus);
}

void TCA9554PWR_Init(uint8_t pinState) {
    Mode_EXIOS(pinState);
}
