/**
 * @file SvgLoader.h
 * @brief SVG icon loading and rendering utility
 * 
 * Loads SVG icons from SD card and pre-renders them to RGB565 bitmaps
 * for fast display on the ESP32 screen.
 */

#ifndef SVG_LOADER_H
#define SVG_LOADER_H

#include <Arduino.h>
#include <map>
#include "config/Config.h"

/**
 * @struct RenderedIcon
 * @brief Pre-rendered icon bitmap data
 */
struct RenderedIcon {
    uint16_t* pixels;      // RGB565 pixel data
    int16_t width;         // Icon width
    int16_t height;        // Icon height
    bool hasAlpha;         // Whether icon has transparency
    uint16_t bgColor;      // Background color used for rendering
};

/**
 * @class SvgLoader
 * @brief Singleton utility for loading and rendering SVG icons
 * 
 * Features:
 * - Load SVG files from SD card
 * - Pre-render to RGB565 bitmaps at specified size
 * - Cache rendered icons in memory (PSRAM)
 * - Support for fallback icons when file not found
 * - Simple SVG parsing (circles, rects, paths)
 */
class SvgLoader {
public:
    /**
     * @brief Get singleton instance
     */
    static SvgLoader& getInstance();

    /**
     * @brief Initialize the SVG loader
     * @return true if successful
     */
    bool init();

    /**
     * @brief Load and render an SVG icon
     * @param path Path to SVG file on SD card
     * @param targetWidth Target render width
     * @param targetHeight Target render height
     * @param bgColor Background color for transparency
     * @return Pointer to rendered icon or nullptr on failure
     */
    RenderedIcon* loadIcon(const char* path, int16_t targetWidth, int16_t targetHeight, 
                           uint16_t bgColor = COLOR_BACKGROUND);

    /**
     * @brief Load icon with fallback if not found
     * @param path Primary path to SVG file
     * @param fallbackPath Fallback path if primary not found
     * @param targetWidth Target render width
     * @param targetHeight Target render height
     * @param bgColor Background color
     * @return Pointer to rendered icon
     */
    RenderedIcon* loadIconWithFallback(const char* path, const char* fallbackPath,
                                        int16_t targetWidth, int16_t targetHeight,
                                        uint16_t bgColor = COLOR_BACKGROUND);

    /**
     * @brief Get cached icon by key
     * @param key Cache key (usually file path)
     * @return Pointer to cached icon or nullptr
     */
    RenderedIcon* getCached(const char* key);

    /**
     * @brief Check if icon is cached
     * @param key Cache key
     * @return true if cached
     */
    bool isCached(const char* key) const;

    /**
     * @brief Clear all cached icons
     */
    void clearCache();

    /**
     * @brief Clear specific cached icon
     * @param key Cache key to remove
     */
    void removeFromCache(const char* key);

    /**
     * @brief Get cache size
     * @return Number of cached icons
     */
    size_t getCacheSize() const { return m_cache.size(); }

    /**
     * @brief Estimate memory usage of cache
     * @return Bytes used by cache
     */
    size_t getCacheMemoryUsage() const;

    /**
     * @brief Draw rendered icon to display at position
     * @param icon Rendered icon to draw
     * @param x X position
     * @param y Y position
     */
    void drawIcon(const RenderedIcon* icon, int16_t x, int16_t y);

    /**
     * @brief Draw icon as circular (apply circular mask)
     * @param icon Rendered icon to draw
     * @param x X position (center)
     * @param y Y position (center)
     * @param radius Circle radius
     */
    void drawIconCircular(const RenderedIcon* icon, int16_t x, int16_t y, int16_t radius);

    /**
     * @brief Free a rendered icon's memory
     * @param icon Icon to free
     */
    void freeIcon(RenderedIcon* icon);

private:
    SvgLoader();
    ~SvgLoader();
    SvgLoader(const SvgLoader&) = delete;
    SvgLoader& operator=(const SvgLoader&) = delete;

    // SVG parsing helpers
    bool parseSvg(const char* svgContent, int16_t targetWidth, int16_t targetHeight, 
                  uint16_t* outputBuffer, uint16_t bgColor);
    void parseCircle(const char* attrs, uint16_t* buffer, int16_t w, int16_t h, 
                     uint16_t color, float scale);
    void parseRect(const char* attrs, uint16_t* buffer, int16_t w, int16_t h, 
                   uint16_t color, float scale);
    void parsePath(const char* attrs, uint16_t* buffer, int16_t w, int16_t h, 
                   uint16_t color, float scale);
    
    // Color conversion
    uint16_t colorToRgb565(const char* colorStr);
    uint16_t hexToRgb565(const char* hex);

    // Rendering helpers
    void fillCircle(uint16_t* buffer, int16_t w, int16_t h, 
                    int16_t cx, int16_t cy, int16_t r, uint16_t color);
    void fillRect(uint16_t* buffer, int16_t w, int16_t h,
                  int16_t x, int16_t y, int16_t rw, int16_t rh, uint16_t color);
    void drawLine(uint16_t* buffer, int16_t w, int16_t h,
                  int16_t x0, int16_t y0, int16_t x1, int16_t y1, 
                  uint16_t color, int16_t thickness);

    // Generate cache key
    String generateCacheKey(const char* path, int16_t width, int16_t height);

    std::map<String, RenderedIcon*> m_cache;
    bool m_initialized;
};

#endif // SVG_LOADER_H

