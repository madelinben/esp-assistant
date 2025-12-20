/**
 * @file BootScreen.h
 * @brief Boot screen with rainbow wave animation for hardware testing
 */

#ifndef BOOT_SCREEN_H
#define BOOT_SCREEN_H

#include <Arduino.h>

/**
 * @brief Initialize display hardware and show boot animation
 * @return true if display initialized successfully
 */
bool initBootScreen();

/**
 * @brief Show animated rainbow wave on boot
 * @param durationMs How long to show the animation (ms)
 */
void showBootAnimation(uint32_t durationMs = 3000);

/**
 * @brief Clear boot screen and prepare for main app
 */
void clearBootScreen();

#endif // BOOT_SCREEN_H
