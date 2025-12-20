/**
 * @file AssetManager.h
 * @brief Asset path management and loading utilities
 *
 * Centralized management of asset paths for icons, images, and other resources.
 * Handles loading from SD card with proper path resolution.
 */

#ifndef ASSET_MANAGER_H
#define ASSET_MANAGER_H

#include <Arduino.h>
#include "config/Config.h"

/**
 * @class AssetManager
 * @brief Manages asset paths and loading
 *
 * Singleton service for loading images, icons, and other assets from SD card.
 * Provides path resolution and caching for efficient asset access.
 */
class AssetManager {
public:
    /**
     * @brief Get singleton instance
     */
    static AssetManager& getInstance();

    /**
     * @brief Initialize asset manager
     * @return True if successful
     */
    bool begin();

    // ========================================================================
    // PATH RESOLUTION
    // ========================================================================

    /**
     * @brief Get full path to app icon
     * @param appName App identifier (e.g., "slack", "spotify")
     * @return Full path to icon file
     */
    String getAppIconPath(const char* appName);

    /**
     * @brief Get full path to action icon
     * @param actionName Action identifier (e.g., "play", "pause", "back")
     * @return Full path to icon file
     */
    String getActionIconPath(const char* actionName);

    /**
     * @brief Get full path to user profile picture
     * @param username Username for profile picture lookup
     * @return Full path to profile picture file
     */
    String getUserProfilePath(const char* username);

    /**
     * @brief Get full path to generic image asset
     * @param imagePath Relative path within images directory
     * @return Full path to image file
     */
    String getImagePath(const char* imagePath);

    // ========================================================================
    // FILE OPERATIONS
    // ========================================================================

    /**
     * @brief Check if asset file exists
     * @param path Full or relative asset path
     * @return True if file exists
     */
    bool assetExists(const char* path);

    /**
     * @brief Load image data from asset file (placeholder)
     * @param path Full path to image file
     * @param width Output: image width
     * @param height Output: image height
     * @return Pointer to image data (caller must free) or nullptr if failed
     * @note Actual implementation depends on image format support
     */
    uint16_t* loadImage(const char* path, int& width, int& height);

    // ========================================================================
    // ICON LISTS
    // ========================================================================

    /**
     * @brief Get list of required app icons
     * @return Array of app icon filenames
     */
    static const char** getRequiredAppIcons();

    /**
     * @brief Get list of required action icons
     * @return Array of action icon filenames
     */
    static const char** getRequiredActionIcons();

    /**
     * @brief Validate that all required icons exist
     * @return True if all required icons are present
     */
    bool validateRequiredAssets();

private:
    AssetManager();
    ~AssetManager() = default;

    // Prevent copying
    AssetManager(const AssetManager&) = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    bool m_initialized;
    String m_basePath;

    // Helper to build full path from base + relative
    String buildPath(const char* relativePath);
};

#endif // ASSET_MANAGER_H
