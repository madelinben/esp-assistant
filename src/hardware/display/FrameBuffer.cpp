/**
 * @file FrameBuffer.cpp
 * @brief Frame buffer implementation for double-buffering
 *
 * Manages double-buffering for flicker-free display updates.
 */

#include "hardware/display/FrameBuffer.h"
#include "DisplayST77916.h"
#include "esp_heap_caps.h"

// Debug logging
#define DEBUG_FB 0
#if DEBUG_FB
    #define FB_DEBUG_PRINT(x) Serial.print(x)
    #define FB_DEBUG_PRINTLN(x) Serial.println(x)
    #define FB_DEBUG_PRINTF(...) Serial.printf(__VA_ARGS__)
#else
    #define FB_DEBUG_PRINT(x)
    #define FB_DEBUG_PRINTLN(x)
    #define FB_DEBUG_PRINTF(...)
#endif

FrameBuffer::FrameBuffer()
    : m_frontBuffer(nullptr)
    , m_backBuffer(nullptr)
    , m_dirtyTracking(true)
    , m_frameCount(0)
    , m_frameTime(0)
    , m_lastFrameTime(0)
    , m_initialized(false)
{
    m_dirtyRegion = {0, 0, 0, 0, false};
}

FrameBuffer::~FrameBuffer() {
    if (m_frontBuffer) {
        heap_caps_free(m_frontBuffer);
        m_frontBuffer = nullptr;
    }
    if (m_backBuffer) {
        heap_caps_free(m_backBuffer);
        m_backBuffer = nullptr;
    }
}

bool FrameBuffer::init() {
    if (m_initialized) return true;

    size_t bufferSize = WIDTH * HEIGHT * sizeof(uint16_t);
    FB_DEBUG_PRINTF("[FrameBuffer] Allocating 2x %d bytes for double buffering\n", bufferSize);

    // Try PSRAM first for both buffers
    m_frontBuffer = (uint16_t*)heap_caps_malloc(bufferSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    m_backBuffer = (uint16_t*)heap_caps_malloc(bufferSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    // Fall back to internal RAM if PSRAM not available
    if (!m_frontBuffer || !m_backBuffer) {
        FB_DEBUG_PRINTLN("[FrameBuffer] PSRAM allocation failed, trying internal RAM");

        if (m_frontBuffer) heap_caps_free(m_frontBuffer);
        if (m_backBuffer) heap_caps_free(m_backBuffer);

        m_frontBuffer = (uint16_t*)heap_caps_malloc(bufferSize, MALLOC_CAP_DMA);
        m_backBuffer = (uint16_t*)heap_caps_malloc(bufferSize, MALLOC_CAP_DMA);
    }

    if (!m_frontBuffer || !m_backBuffer) {
        FB_DEBUG_PRINTLN("[FrameBuffer] ERROR: Failed to allocate frame buffers");
        return false;
    }

    // Clear both buffers
    memset(m_frontBuffer, 0, bufferSize);
    memset(m_backBuffer, 0, bufferSize);

    m_initialized = true;
    FB_DEBUG_PRINTLN("[FrameBuffer] Initialized successfully");

    return true;
}

void FrameBuffer::beginFrame() {
    m_lastFrameTime = millis();
    clearDirtyFlags();
}

void FrameBuffer::endFrame(bool fullUpdate) {
    if (!m_initialized) return;

    // Push back buffer to display
    if (fullUpdate || m_dirtyRegion.dirty) {
        pushToDisplay();
    }

    // Swap buffers
    swapBuffers();

    // Update frame stats
    m_frameCount++;
    m_frameTime = millis() - m_lastFrameTime;
}

void FrameBuffer::swapBuffers() {
    uint16_t* temp = m_frontBuffer;
    m_frontBuffer = m_backBuffer;
    m_backBuffer = temp;
}

void FrameBuffer::pushToDisplay() {
    if (!m_backBuffer) return;

    // Send buffer to display in chunks
    const int CHUNK_LINES = 20;
    size_t chunkSize = WIDTH * CHUNK_LINES * sizeof(uint16_t);
    uint16_t* swapBuffer = (uint16_t*)heap_caps_malloc(chunkSize, MALLOC_CAP_DMA);

    if (!swapBuffer) {
        FB_DEBUG_PRINTLN("[FrameBuffer] ERROR: Failed to allocate swap buffer");
        return;
    }

    for (int y = 0; y < HEIGHT; y += CHUNK_LINES) {
        int h = (y + CHUNK_LINES > HEIGHT) ? (HEIGHT - y) : CHUNK_LINES;
        int offset = y * WIDTH;
        int count = WIDTH * h;

        // Swap bytes for big-endian display
        for (int i = 0; i < count; i++) {
            uint16_t c = m_backBuffer[offset + i];
            swapBuffer[i] = ((c >> 8) & 0xFF) | ((c << 8) & 0xFF00);
        }

        LCD_addWindow(0, y, WIDTH - 1, y + h - 1, swapBuffer);
    }

    heap_caps_free(swapBuffer);
}

void FrameBuffer::clear(uint16_t color) {
    if (!m_backBuffer) return;

    size_t pixelCount = WIDTH * HEIGHT;
    for (size_t i = 0; i < pixelCount; i++) {
        m_backBuffer[i] = color;
    }

    markAllDirty();
}

void FrameBuffer::setPixel(int16_t x, int16_t y, uint16_t color) {
    if (!m_backBuffer) return;
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;

    m_backBuffer[y * WIDTH + x] = color;

    if (m_dirtyTracking) {
        markDirty(x, y, 1, 1);
    }
}

uint16_t FrameBuffer::getPixel(int16_t x, int16_t y) {
    if (!m_backBuffer) return 0;
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return 0;

    return m_backBuffer[y * WIDTH + x];
}

void FrameBuffer::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    if (!m_backBuffer) return;

    // Clamp to display bounds
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > WIDTH) w = WIDTH - x;
    if (y + h > HEIGHT) h = HEIGHT - y;
    if (w <= 0 || h <= 0) return;

    for (int16_t j = y; j < y + h; j++) {
        for (int16_t i = x; i < x + w; i++) {
            m_backBuffer[j * WIDTH + i] = color;
        }
    }

    if (m_dirtyTracking) {
        markDirty(x, y, w, h);
    }
}

void FrameBuffer::drawHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
    fillRect(x, y, w, 1, color);
}

void FrameBuffer::drawVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
    fillRect(x, y, 1, h, color);
}

void FrameBuffer::markDirty(int16_t x, int16_t y, int16_t width, int16_t height) {
    if (!m_dirtyRegion.dirty) {
        m_dirtyRegion.x = x;
        m_dirtyRegion.y = y;
        m_dirtyRegion.width = width;
        m_dirtyRegion.height = height;
        m_dirtyRegion.dirty = true;
    } else {
        // Expand dirty region to include new area
        int16_t oldRight = m_dirtyRegion.x + m_dirtyRegion.width;
        int16_t oldBottom = m_dirtyRegion.y + m_dirtyRegion.height;
        int16_t newRight = x + width;
        int16_t newBottom = y + height;

        int16_t x2 = (oldRight > newRight) ? oldRight : newRight;
        int16_t y2 = (oldBottom > newBottom) ? oldBottom : newBottom;
        m_dirtyRegion.x = (m_dirtyRegion.x < x) ? m_dirtyRegion.x : x;
        m_dirtyRegion.y = (m_dirtyRegion.y < y) ? m_dirtyRegion.y : y;
        m_dirtyRegion.width = x2 - m_dirtyRegion.x;
        m_dirtyRegion.height = y2 - m_dirtyRegion.y;
    }
}

void FrameBuffer::markAllDirty() {
    m_dirtyRegion.x = 0;
    m_dirtyRegion.y = 0;
    m_dirtyRegion.width = WIDTH;
    m_dirtyRegion.height = HEIGHT;
    m_dirtyRegion.dirty = true;
}

bool FrameBuffer::isDirty(int16_t x, int16_t y, int16_t width, int16_t height) {
    if (!m_dirtyRegion.dirty) return false;

    // Check if regions overlap
    return !(x + width < m_dirtyRegion.x ||
             x > m_dirtyRegion.x + m_dirtyRegion.width ||
             y + height < m_dirtyRegion.y ||
             y > m_dirtyRegion.y + m_dirtyRegion.height);
}

void FrameBuffer::clearDirtyFlags() {
    m_dirtyRegion.dirty = false;
}

float FrameBuffer::getFPS() const {
    if (m_frameTime == 0) return 0.0f;
    return 1000.0f / m_frameTime;
}
