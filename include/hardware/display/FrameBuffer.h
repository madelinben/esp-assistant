/**
 * @file FrameBuffer.h
 * @brief Frame buffer with double-buffering support
 *
 * Manages double-buffering for flicker-free display updates.
 * Implements dirty region tracking for optimized rendering.
 * Part of Hardware Abstraction Layer (HAL).
 *
 * Works with DisplayDriver and ST77916 QSPI display.
 */

#ifndef FRAME_BUFFER_H
#define FRAME_BUFFER_H

#include <Arduino.h>
#include "config/Config.h"
#include "hardware/display/DisplayDriver.h"  // For SCREEN_WIDTH, SCREEN_HEIGHT

/**
 * @struct DirtyRegion
 * @brief Region that needs redrawing
 */
struct DirtyRegion {
    int16_t x;
    int16_t y;
    int16_t width;
    int16_t height;
    bool dirty;
};

/**
 * @class FrameBuffer
 * @brief Double-buffering frame buffer manager
 *
 * Features:
 * - Double-buffering (front/back buffers)
 * - Dirty region tracking
 * - Partial screen updates
 * - PSRAM allocation for large buffers
 * - Circular display optimization
 */
class FrameBuffer {
public:
    /**
     * @brief Constructor
     */
    FrameBuffer();

    /**
     * @brief Destructor
     */
    ~FrameBuffer();

    /**
     * @brief Initialize frame buffers
     * @return true if successful
     */
    bool init();

    /**
     * @brief Check if initialized
     * @return true if initialized
     */
    bool isInitialized() const { return m_initialized; }

    /**
     * @brief Begin frame rendering (switch to back buffer)
     */
    void beginFrame();

    /**
     * @brief End frame rendering and swap buffers
     * @param fullUpdate If true, update entire display
     */
    void endFrame(bool fullUpdate = false);

    /**
     * @brief Get current drawing buffer (back buffer)
     * @return Pointer to pixel buffer
     */
    uint16_t* getBuffer() { return m_backBuffer; }

    /**
     * @brief Clear back buffer
     * @param color Fill color
     */
    void clear(uint16_t color = 0x0000);

    /**
     * @brief Set pixel in back buffer
     * @param x X coordinate
     * @param y Y coordinate
     * @param color RGB565 color
     */
    void setPixel(int16_t x, int16_t y, uint16_t color);

    /**
     * @brief Get pixel from back buffer
     * @param x X coordinate
     * @param y Y coordinate
     * @return RGB565 color
     */
    uint16_t getPixel(int16_t x, int16_t y);

    /**
     * @brief Fill rectangle in back buffer
     * @param x X coordinate
     * @param y Y coordinate
     * @param w Width
     * @param h Height
     * @param color RGB565 color
     */
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);

    /**
     * @brief Draw horizontal line
     * @param x X coordinate
     * @param y Y coordinate
     * @param w Width
     * @param color RGB565 color
     */
    void drawHLine(int16_t x, int16_t y, int16_t w, uint16_t color);

    /**
     * @brief Draw vertical line
     * @param x X coordinate
     * @param y Y coordinate
     * @param h Height
     * @param color RGB565 color
     */
    void drawVLine(int16_t x, int16_t y, int16_t h, uint16_t color);

    /**
     * @brief Mark region as dirty (needs redraw)
     * @param x X coordinate
     * @param y Y coordinate
     * @param width Width
     * @param height Height
     */
    void markDirty(int16_t x, int16_t y, int16_t width, int16_t height);

    /**
     * @brief Mark entire screen as dirty
     */
    void markAllDirty();

    /**
     * @brief Check if region is dirty
     * @param x X coordinate
     * @param y Y coordinate
     * @param width Width
     * @param height Height
     * @return true if any part is dirty
     */
    bool isDirty(int16_t x, int16_t y, int16_t width, int16_t height);

    /**
     * @brief Clear dirty flags
     */
    void clearDirtyFlags();

    /**
     * @brief Enable/disable dirty region tracking
     * @param enabled true to enable
     */
    void setDirtyTracking(bool enabled) { m_dirtyTracking = enabled; }

    /**
     * @brief Get frame count
     * @return Number of frames rendered
     */
    uint32_t getFrameCount() const { return m_frameCount; }

    /**
     * @brief Get last frame time in ms
     * @return Frame time
     */
    uint32_t getFrameTime() const { return m_frameTime; }

    /**
     * @brief Get FPS (frames per second)
     * @return Current FPS
     */
    float getFPS() const;

    // Screen dimensions
    static const int WIDTH = SCREEN_WIDTH;
    static const int HEIGHT = SCREEN_HEIGHT;

private:
    void swapBuffers();
    void pushToDisplay();

    uint16_t* m_frontBuffer;
    uint16_t* m_backBuffer;

    DirtyRegion m_dirtyRegion;
    bool m_dirtyTracking;

    uint32_t m_frameCount;
    uint32_t m_frameTime;
    uint32_t m_lastFrameTime;

    bool m_initialized;
};

#endif // FRAME_BUFFER_H
