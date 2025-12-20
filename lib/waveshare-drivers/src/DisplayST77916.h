/**
 * @file DisplayST77916.h
 * @brief ST77916 QSPI display driver for ESP32-S3-Touch-LCD-1.85C
 * @note 360x360 round LCD with QSPI interface
 */
#pragma once

#include "TCA9554PWR.h"
#include "TouchCST816.h"

// Backlight configuration
#define LCD_BACKLIGHT_PIN   5
#define PWM_CHANNEL         1       // PWM Channel
#define PWM_FREQUENCY       20000   // PWM frequency in Hz
#define PWM_RESOLUTION      10      // PWM resolution (10-bit = 0-1023)
#define PWM_DUTY_FACTOR     500     // Initial duty cycle
#define BACKLIGHT_MAX       100     // Maximum brightness percentage

// Display dimensions
#define LCD_WIDTH           360
#define LCD_HEIGHT          360
#define LCD_COLOR_BITS      16

// SPI configuration
#define ESP_PANEL_HOST_SPI_ID_DEFAULT      (SPI2_HOST)
#define ESP_PANEL_LCD_SPI_MODE             0
#define ESP_PANEL_LCD_SPI_CLK_HZ           (80 * 1000 * 1000)
#define ESP_PANEL_LCD_SPI_TRANS_QUEUE_SZ   10
#define ESP_PANEL_LCD_SPI_CMD_BITS         32
#define ESP_PANEL_LCD_SPI_PARAM_BITS       8

// QSPI pin definitions
#define ESP_PANEL_LCD_SPI_IO_TE            18
#define ESP_PANEL_LCD_SPI_IO_SCK           40
#define ESP_PANEL_LCD_SPI_IO_DATA0         46
#define ESP_PANEL_LCD_SPI_IO_DATA1         45
#define ESP_PANEL_LCD_SPI_IO_DATA2         42
#define ESP_PANEL_LCD_SPI_IO_DATA3         41
#define ESP_PANEL_LCD_SPI_IO_CS            21
#define LCD_PIN_NUM_RST                    (-1)  // Controlled via EXIO2
#define LCD_PIN_NUM_BK_LIGHT               (-1)

#define LCD_BK_LIGHT_ON_LEVEL              1
#define LCD_BK_LIGHT_OFF_LEVEL             (!LCD_BK_LIGHT_ON_LEVEL)

#define ESP_PANEL_HOST_SPI_MAX_TRANSFER_SIZE 2048

// Legacy macro compatibility
#define EXAMPLE_LCD_WIDTH      LCD_WIDTH
#define EXAMPLE_LCD_HEIGHT     LCD_HEIGHT
#define EXAMPLE_LCD_COLOR_BITS LCD_COLOR_BITS

extern uint8_t LCD_Backlight;

/**
 * @brief Initialize ST77916 display controller
 */
void ST77916_Init();

/**
 * @brief Initialize LCD (display + touch)
 */
void LCD_Init();

/**
 * @brief Draw bitmap to display window
 * @param xStart Start X coordinate
 * @param yStart Start Y coordinate
 * @param xEnd End X coordinate (inclusive)
 * @param yEnd End Y coordinate (inclusive)
 * @param color Pointer to pixel data (RGB565)
 */
void LCD_addWindow(uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t* color);

/**
 * @brief Fill rectangle with solid color
 * @param xStart Start X coordinate
 * @param yStart Start Y coordinate
 * @param xEnd End X coordinate
 * @param yEnd End Y coordinate
 * @param color RGB565 color value
 */
void LCD_Fill(uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t color);

/**
 * @brief Run display test pattern (color cycling)
 */
void LCD_TestPattern();

/**
 * @brief Initialize PWM backlight control
 */
void Backlight_Init();

/**
 * @brief Set display backlight brightness
 * @param brightness Brightness level 0-100
 */
void Set_Backlight(uint8_t brightness);
