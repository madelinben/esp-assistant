/**
 * @file SvgLoader.cpp
 * @brief Implementation of SvgLoader utility
 */

#include "utils/SvgLoader.h"
#include "hardware/storage/SDCardDriver.h"
#include "hardware/display/DisplayDriver.h"
#include <cstring>
#include <cstdlib>
#include <cmath>

SvgLoader& SvgLoader::getInstance() {
    static SvgLoader instance;
    return instance;
}

SvgLoader::SvgLoader()
    : m_initialized(false) {
}

SvgLoader::~SvgLoader() {
    clearCache();
}

bool SvgLoader::init() {
    if (m_initialized) {
        return true;
    }
    
    DEBUG_PRINTLN("[SvgLoader] Initializing...");
    
    // Verify SD card is available
    if (!SDCardDriver::getInstance().isMounted()) {
        DEBUG_PRINTLN("[SvgLoader] SD card not mounted");
        return false;
    }
    
    m_initialized = true;
    DEBUG_PRINTLN("[SvgLoader] Initialized successfully");
    return true;
}

RenderedIcon* SvgLoader::loadIcon(const char* path, int16_t targetWidth, int16_t targetHeight, 
                                   uint16_t bgColor) {
    if (!m_initialized) {
        DEBUG_PRINTLN("[SvgLoader] Not initialized");
        return nullptr;
    }
    
    // Check cache first
    String cacheKey = generateCacheKey(path, targetWidth, targetHeight);
    if (isCached(cacheKey.c_str())) {
        return getCached(cacheKey.c_str());
    }
    
    DEBUG_PRINTF("[SvgLoader] Loading: %s (%dx%d)\n", path, targetWidth, targetHeight);
    
    // Read SVG file
    String svgContent = SDCardDriver::getInstance().readFile(path);
    if (svgContent.isEmpty()) {
        DEBUG_PRINTF("[SvgLoader] Failed to read file: %s\n", path);
        return nullptr;
    }
    
    // Allocate pixel buffer (prefer PSRAM if available)
    size_t bufferSize = targetWidth * targetHeight * sizeof(uint16_t);
    uint16_t* pixels = nullptr;
    
    #ifdef BOARD_HAS_PSRAM
    pixels = (uint16_t*)ps_malloc(bufferSize);
    #else
    pixels = (uint16_t*)malloc(bufferSize);
    #endif
    
    if (!pixels) {
        DEBUG_PRINTLN("[SvgLoader] Failed to allocate pixel buffer");
        return nullptr;
    }
    
    // Fill with background color
    for (int i = 0; i < targetWidth * targetHeight; i++) {
        pixels[i] = bgColor;
    }
    
    // Parse and render SVG
    if (!parseSvg(svgContent.c_str(), targetWidth, targetHeight, pixels, bgColor)) {
        DEBUG_PRINTLN("[SvgLoader] Failed to parse SVG");
        free(pixels);
        return nullptr;
    }
    
    // Create icon struct
    RenderedIcon* icon = new RenderedIcon();
    icon->pixels = pixels;
    icon->width = targetWidth;
    icon->height = targetHeight;
    icon->hasAlpha = false;
    icon->bgColor = bgColor;
    
    // Add to cache
    m_cache[cacheKey] = icon;
    
    DEBUG_PRINTF("[SvgLoader] Loaded and cached: %s\n", path);
    return icon;
}

RenderedIcon* SvgLoader::loadIconWithFallback(const char* path, const char* fallbackPath,
                                               int16_t targetWidth, int16_t targetHeight,
                                               uint16_t bgColor) {
    // Try primary path first
    RenderedIcon* icon = loadIcon(path, targetWidth, targetHeight, bgColor);
    if (icon) {
        return icon;
    }
    
    // Try fallback
    DEBUG_PRINTF("[SvgLoader] Using fallback: %s\n", fallbackPath);
    return loadIcon(fallbackPath, targetWidth, targetHeight, bgColor);
}

RenderedIcon* SvgLoader::getCached(const char* key) {
    auto it = m_cache.find(String(key));
    if (it != m_cache.end()) {
        return it->second;
    }
    return nullptr;
}

bool SvgLoader::isCached(const char* key) const {
    return m_cache.find(String(key)) != m_cache.end();
}

void SvgLoader::clearCache() {
    DEBUG_PRINTF("[SvgLoader] Clearing cache (%d icons)\n", m_cache.size());
    
    for (auto& pair : m_cache) {
        freeIcon(pair.second);
    }
    m_cache.clear();
}

void SvgLoader::removeFromCache(const char* key) {
    auto it = m_cache.find(String(key));
    if (it != m_cache.end()) {
        freeIcon(it->second);
        m_cache.erase(it);
    }
}

size_t SvgLoader::getCacheMemoryUsage() const {
    size_t total = 0;
    for (const auto& pair : m_cache) {
        if (pair.second && pair.second->pixels) {
            total += pair.second->width * pair.second->height * sizeof(uint16_t);
            total += sizeof(RenderedIcon);
        }
    }
    return total;
}

void SvgLoader::drawIcon(const RenderedIcon* icon, int16_t x, int16_t y) {
    if (!icon || !icon->pixels) return;
    
    DisplayDriver& display = DisplayDriver::getInstance();
    display.drawBitmap(x, y, icon->width, icon->height, icon->pixels);
}

void SvgLoader::drawIconCircular(const RenderedIcon* icon, int16_t x, int16_t y, int16_t radius) {
    if (!icon || !icon->pixels) return;
    
    DisplayDriver& display = DisplayDriver::getInstance();
    
    // Draw only pixels within circle
    int16_t startX = x - radius;
    int16_t startY = y - radius;
    int16_t diameter = radius * 2;
    
    // Scale icon to fit circle
    float scaleX = (float)diameter / icon->width;
    float scaleY = (float)diameter / icon->height;
    
    for (int16_t py = 0; py < diameter; py++) {
        for (int16_t px = 0; px < diameter; px++) {
            // Check if point is inside circle
            int16_t dx = px - radius;
            int16_t dy = py - radius;
            if (dx * dx + dy * dy <= radius * radius) {
                // Map to source pixel
                int16_t srcX = (int16_t)(px / scaleX);
                int16_t srcY = (int16_t)(py / scaleY);
                
                if (srcX >= 0 && srcX < icon->width && srcY >= 0 && srcY < icon->height) {
                    uint16_t color = icon->pixels[srcY * icon->width + srcX];
                    display.drawPixel(startX + px, startY + py, color);
                }
            }
        }
    }
}

void SvgLoader::freeIcon(RenderedIcon* icon) {
    if (icon) {
        if (icon->pixels) {
            free(icon->pixels);
        }
        delete icon;
    }
}

String SvgLoader::generateCacheKey(const char* path, int16_t width, int16_t height) {
    return String(path) + "_" + String(width) + "x" + String(height);
}

// ========================================
// SVG Parsing (simplified)
// ========================================

bool SvgLoader::parseSvg(const char* svgContent, int16_t targetWidth, int16_t targetHeight, 
                          uint16_t* outputBuffer, uint16_t bgColor) {
    // Very simplified SVG parser - handles basic shapes
    // For production, consider using a proper SVG library
    
    // Find viewBox to get source dimensions
    const char* viewBoxPtr = strstr(svgContent, "viewBox");
    float srcWidth = 24.0f;  // Default SVG viewBox
    float srcHeight = 24.0f;
    
    if (viewBoxPtr) {
        const char* quote = strchr(viewBoxPtr, '"');
        if (quote) {
            float minX, minY;
            if (sscanf(quote + 1, "%f %f %f %f", &minX, &minY, &srcWidth, &srcHeight) < 4) {
                srcWidth = 24.0f;
                srcHeight = 24.0f;
            }
        }
    }
    
    float scaleX = targetWidth / srcWidth;
    float scaleY = targetHeight / srcHeight;
    float scale = min(scaleX, scaleY);
    
    // Get default stroke/fill color
    uint16_t defaultColor = 0xFFFF;  // White
    const char* strokePtr = strstr(svgContent, "stroke=\"");
    if (strokePtr) {
        strokePtr += 8;
        defaultColor = colorToRgb565(strokePtr);
    }
    
    // Parse circles
    const char* ptr = svgContent;
    while ((ptr = strstr(ptr, "<circle")) != nullptr) {
        const char* end = strchr(ptr, '>');
        if (end) {
            parseCircle(ptr, outputBuffer, targetWidth, targetHeight, defaultColor, scale);
        }
        ptr++;
    }
    
    // Parse rects
    ptr = svgContent;
    while ((ptr = strstr(ptr, "<rect")) != nullptr) {
        const char* end = strchr(ptr, '>');
        if (end) {
            parseRect(ptr, outputBuffer, targetWidth, targetHeight, defaultColor, scale);
        }
        ptr++;
    }
    
    // Parse paths (simplified - just draw lines between points)
    ptr = svgContent;
    while ((ptr = strstr(ptr, "<path")) != nullptr) {
        const char* end = strchr(ptr, '>');
        if (end) {
            parsePath(ptr, outputBuffer, targetWidth, targetHeight, defaultColor, scale);
        }
        ptr++;
    }
    
    return true;
}

void SvgLoader::parseCircle(const char* attrs, uint16_t* buffer, int16_t w, int16_t h, 
                             uint16_t color, float scale) {
    float cx = 0, cy = 0, r = 0;
    
    const char* cxPtr = strstr(attrs, "cx=\"");
    if (cxPtr) cx = atof(cxPtr + 4);
    
    const char* cyPtr = strstr(attrs, "cy=\"");
    if (cyPtr) cy = atof(cyPtr + 4);
    
    const char* rPtr = strstr(attrs, "r=\"");
    if (rPtr) r = atof(rPtr + 3);
    
    // Scale and render
    fillCircle(buffer, w, h, 
               (int16_t)(cx * scale), (int16_t)(cy * scale), 
               (int16_t)(r * scale), color);
}

void SvgLoader::parseRect(const char* attrs, uint16_t* buffer, int16_t w, int16_t h, 
                           uint16_t color, float scale) {
    float x = 0, y = 0, rw = 0, rh = 0;
    
    const char* xPtr = strstr(attrs, "x=\"");
    if (xPtr) x = atof(xPtr + 3);
    
    const char* yPtr = strstr(attrs, "y=\"");
    if (yPtr) y = atof(yPtr + 3);
    
    const char* wPtr = strstr(attrs, "width=\"");
    if (wPtr) rw = atof(wPtr + 7);
    
    const char* hPtr = strstr(attrs, "height=\"");
    if (hPtr) rh = atof(hPtr + 8);
    
    // Scale and render
    fillRect(buffer, w, h,
             (int16_t)(x * scale), (int16_t)(y * scale),
             (int16_t)(rw * scale), (int16_t)(rh * scale), color);
}

void SvgLoader::parsePath(const char* attrs, uint16_t* buffer, int16_t w, int16_t h, 
                           uint16_t color, float scale) {
    // Simplified path parsing - just look for M (moveto) and L (lineto) commands
    const char* dPtr = strstr(attrs, "d=\"");
    if (!dPtr) return;
    
    dPtr += 3;
    const char* end = strchr(dPtr, '"');
    if (!end) return;
    
    // Very basic path parsing
    float lastX = 0, lastY = 0;
    float startX = 0, startY = 0;
    const char* p = dPtr;
    
    while (p < end) {
        while (p < end && (*p == ' ' || *p == ',')) p++;
        if (p >= end) break;
        
        char cmd = *p;
        if (isalpha(cmd)) {
            p++;
            while (p < end && (*p == ' ' || *p == ',')) p++;
        }
        
        float x, y;
        if (cmd == 'M' || cmd == 'm') {
            x = atof(p);
            while (p < end && *p != ' ' && *p != ',') p++;
            while (p < end && (*p == ' ' || *p == ',')) p++;
            y = atof(p);
            while (p < end && *p != ' ' && *p != ',' && !isalpha(*p)) p++;
            
            if (cmd == 'm') { x += lastX; y += lastY; }
            lastX = startX = x;
            lastY = startY = y;
        }
        else if (cmd == 'L' || cmd == 'l') {
            x = atof(p);
            while (p < end && *p != ' ' && *p != ',') p++;
            while (p < end && (*p == ' ' || *p == ',')) p++;
            y = atof(p);
            while (p < end && *p != ' ' && *p != ',' && !isalpha(*p)) p++;
            
            if (cmd == 'l') { x += lastX; y += lastY; }
            drawLine(buffer, w, h,
                     (int16_t)(lastX * scale), (int16_t)(lastY * scale),
                     (int16_t)(x * scale), (int16_t)(y * scale), color, 2);
            lastX = x;
            lastY = y;
        }
        else if (cmd == 'Z' || cmd == 'z') {
            drawLine(buffer, w, h,
                     (int16_t)(lastX * scale), (int16_t)(lastY * scale),
                     (int16_t)(startX * scale), (int16_t)(startY * scale), color, 2);
            lastX = startX;
            lastY = startY;
            p++;
        }
        else {
            p++;
        }
    }
}

uint16_t SvgLoader::colorToRgb565(const char* colorStr) {
    if (!colorStr) return 0xFFFF;
    
    // Handle "currentColor" - use white
    if (strncmp(colorStr, "currentColor", 12) == 0) {
        return 0xFFFF;
    }
    
    // Handle hex colors
    if (colorStr[0] == '#') {
        return hexToRgb565(colorStr + 1);
    }
    
    // Handle named colors
    if (strncmp(colorStr, "white", 5) == 0) return 0xFFFF;
    if (strncmp(colorStr, "black", 5) == 0) return 0x0000;
    if (strncmp(colorStr, "red", 3) == 0) return 0xF800;
    if (strncmp(colorStr, "green", 5) == 0) return 0x07E0;
    if (strncmp(colorStr, "blue", 4) == 0) return 0x001F;
    if (strncmp(colorStr, "cyan", 4) == 0) return 0x07FF;
    if (strncmp(colorStr, "magenta", 7) == 0) return 0xF81F;
    if (strncmp(colorStr, "yellow", 6) == 0) return 0xFFE0;
    if (strncmp(colorStr, "gray", 4) == 0 || strncmp(colorStr, "grey", 4) == 0) return 0x7BEF;
    
    return 0xFFFF;  // Default white
}

uint16_t SvgLoader::hexToRgb565(const char* hex) {
    uint32_t rgb = 0;
    int len = strlen(hex);
    
    // Find end of hex value (quote or end)
    len = 0;
    while (hex[len] && isxdigit(hex[len])) len++;
    
    if (len == 3) {
        // Short form: #RGB -> #RRGGBB
        char r = hex[0], g = hex[1], b = hex[2];
        char fullHex[7] = {r, r, g, g, b, b, 0};
        rgb = strtoul(fullHex, nullptr, 16);
    } else if (len >= 6) {
        char temp[7] = {0};
        strncpy(temp, hex, 6);
        rgb = strtoul(temp, nullptr, 16);
    }
    
    uint8_t r = (rgb >> 16) & 0xFF;
    uint8_t g = (rgb >> 8) & 0xFF;
    uint8_t b = rgb & 0xFF;
    
    // Convert to RGB565
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

void SvgLoader::fillCircle(uint16_t* buffer, int16_t w, int16_t h, 
                            int16_t cx, int16_t cy, int16_t r, uint16_t color) {
    for (int16_t y = -r; y <= r; y++) {
        for (int16_t x = -r; x <= r; x++) {
            if (x * x + y * y <= r * r) {
                int16_t px = cx + x;
                int16_t py = cy + y;
                if (px >= 0 && px < w && py >= 0 && py < h) {
                    buffer[py * w + px] = color;
                }
            }
        }
    }
}

void SvgLoader::fillRect(uint16_t* buffer, int16_t w, int16_t h,
                          int16_t x, int16_t y, int16_t rw, int16_t rh, uint16_t color) {
    for (int16_t py = y; py < y + rh && py < h; py++) {
        for (int16_t px = x; px < x + rw && px < w; px++) {
            if (px >= 0 && py >= 0) {
                buffer[py * w + px] = color;
            }
        }
    }
}

void SvgLoader::drawLine(uint16_t* buffer, int16_t w, int16_t h,
                          int16_t x0, int16_t y0, int16_t x1, int16_t y1, 
                          uint16_t color, int16_t thickness) {
    // Bresenham's line algorithm with thickness
    int16_t dx = abs(x1 - x0);
    int16_t dy = abs(y1 - y0);
    int16_t sx = x0 < x1 ? 1 : -1;
    int16_t sy = y0 < y1 ? 1 : -1;
    int16_t err = dx - dy;
    
    while (true) {
        // Draw thick point
        for (int16_t ty = -thickness/2; ty <= thickness/2; ty++) {
            for (int16_t tx = -thickness/2; tx <= thickness/2; tx++) {
                int16_t px = x0 + tx;
                int16_t py = y0 + ty;
                if (px >= 0 && px < w && py >= 0 && py < h) {
                    buffer[py * w + px] = color;
                }
            }
        }
        
        if (x0 == x1 && y0 == y1) break;
        
        int16_t e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

