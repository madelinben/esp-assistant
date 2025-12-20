/**
 * @file TCA9554PWR.h
 * @brief I/O Expander driver for TCA9554PWR
 *
 * This chip controls the reset pins for display and touch controller
 */

#ifndef TCA9554PWR_H
#define TCA9554PWR_H

#include <Arduino.h>
#include <Wire.h>

// I/O Expander Configuration
#define TCA9554_ADDRESS         0x20

// Registers
#define TCA9554_INPUT_REG       0x00
#define TCA9554_OUTPUT_REG      0x01
#define TCA9554_Polarity_REG    0x02
#define TCA9554_CONFIG_REG      0x03

// Pin definitions
#define EXIO_PIN1   1
#define EXIO_PIN2   2
#define EXIO_PIN3   3
#define EXIO_PIN4   4
#define EXIO_PIN5   5
#define EXIO_PIN6   6
#define EXIO_PIN7   7
#define EXIO_PIN8   8

// Pin assignments
#define TCA9554_TOUCH_RST   EXIO_PIN1
#define TCA9554_LCD_RST     EXIO_PIN2

// Level definitions
#define Low   0
#define High  1

// Function prototypes
void TCA9554PWR_Init(uint8_t PinState = 0x00);
void Set_EXIO(uint8_t Pin, uint8_t State);
void Set_EXIOS(uint8_t PinState);
uint8_t Read_EXIO(uint8_t Pin);
void Mode_EXIO(uint8_t Pin, uint8_t State);

#endif // TCA9554PWR_H
