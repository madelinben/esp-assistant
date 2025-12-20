/**
 * @file TCA9554PWR.h
 * @brief TCA9554PWR GPIO expander driver for ESP32-S3-Touch-LCD-1.85C
 * @note Controls LCD reset and other GPIO expansion functions
 */
#pragma once

#include <stdio.h>
#include "I2CDriver.h"

// TCA9554 GPIO pin masks
#define TCA9554_EXIO1 0x01
#define TCA9554_EXIO2 0x02
#define TCA9554_EXIO3 0x03
#define TCA9554_EXIO4 0x04
#define TCA9554_EXIO5 0x05
#define TCA9554_EXIO6 0x06
#define TCA9554_EXIO7 0x07

// TCA9554 I2C configuration
#define TCA9554_ADDRESS      0x20
#define TCA9554_INPUT_REG    0x00
#define TCA9554_OUTPUT_REG   0x01
#define TCA9554_POLARITY_REG 0x02
#define TCA9554_CONFIG_REG   0x03

// Pin state definitions
#define Low      0
#define High     1
#define EXIO_PIN1 1
#define EXIO_PIN2 2  // LCD Reset
#define EXIO_PIN3 3
#define EXIO_PIN4 4
#define EXIO_PIN5 5
#define EXIO_PIN6 6
#define EXIO_PIN7 7
#define EXIO_PIN8 8

/**
 * @brief Read a TCA9554 register
 */
uint8_t Read_REG(uint8_t reg);

/**
 * @brief Write a TCA9554 register
 */
uint8_t Write_REG(uint8_t reg, uint8_t data);

/**
 * @brief Configure a single GPIO pin mode
 */
void Mode_EXIO(uint8_t pin, uint8_t state);

/**
 * @brief Configure all GPIO pins mode
 */
void Mode_EXIOS(uint8_t pinState);

/**
 * @brief Read a single GPIO pin state
 */
uint8_t Read_EXIO(uint8_t pin);

/**
 * @brief Read all GPIO pins state
 */
uint8_t Read_EXIOS(uint8_t reg = TCA9554_INPUT_REG);

/**
 * @brief Set a single GPIO pin output
 */
void Set_EXIO(uint8_t pin, uint8_t state);

/**
 * @brief Set all GPIO pins output
 */
void Set_EXIOS(uint8_t pinState);

/**
 * @brief Toggle a GPIO pin
 */
void Set_Toggle(uint8_t pin);

/**
 * @brief Initialize TCA9554PWR GPIO expander
 * @param pinState Initial pin configuration (default all outputs low)
 */
void TCA9554PWR_Init(uint8_t pinState = 0x00);
