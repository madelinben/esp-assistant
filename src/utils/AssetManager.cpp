/**
 * @file AssetManager.cpp
 * @brief Implementation of asset path management
 */

#include "utils/AssetManager.h"
#include "hardware/storage/SDCardDriver.h"
#include <SD.h>

// Asset directory paths
#define ASSET_BASE_PATH         "/assets"
#define ASSET_ICONS_PATH        "/assets/icons"
#define ASSET_ICONS_APPS_PATH   "/assets/icons/apps"
#define ASSET_ICONS_ACTIONS_PATH "/assets/icons/actions"
#define ASSET_IMAGES_PATH       "/assets/images"
#define ASSET_IMAGES_USER_PATH  "/assets/images/user"

// Default icon extension
#define ICON_EXTENSION          ".svg"
#define IMAGE_EXTENSION         ".jpg"

AssetManager& AssetManager::getInstance() {
    static AssetManager instance;
    return instance;
}

AssetManager::AssetManager()
    : m_initialized(false)
    , m_basePath("")  // SD library uses paths relative to SD root (no mount point prefix)
{
}

bool AssetManager::begin() {
    if (m_initialized) {
        return true;
    }

    // Check if SD card is mounted
    if (!SDCardDriver::getInstance().isMounted()) {
        DEBUG_PRINTLN("[AssetManager] SD card not mounted");
        return false;
    }

    // Verify base asset directory exists
    String assetPath = buildPath(ASSET_BASE_PATH);
    if (!SD.exists(assetPath.c_str())) {
        DEBUG_PRINTF("[AssetManager] Asset directory not found: %s\n", assetPath.c_str());
        return false;
    }

    m_initialized = true;
    DEBUG_PRINTLN("[AssetManager] Initialized successfully");

    // Log asset validation results
    if (!validateRequiredAssets()) {
        DEBUG_PRINTLN("[AssetManager] Warning: Some required assets are missing");
    }

    return true;
}

String AssetManager::buildPath(const char* relativePath) {
    // SD library expects paths starting with "/" from SD card root
    // Simply return the relative path as-is since it's already correct
    return String(relativePath);
}

String AssetManager::getAppIconPath(const char* appName) {
    if (!appName || strlen(appName) == 0) {
        return "";
    }

    String path = ASSET_ICONS_APPS_PATH;
    path += "/";
    path += appName;
    path += ICON_EXTENSION;

    return buildPath(path.c_str());
}

String AssetManager::getActionIconPath(const char* actionName) {
    if (!actionName || strlen(actionName) == 0) {
        return "";
    }

    String path = ASSET_ICONS_ACTIONS_PATH;
    path += "/";
    path += actionName;
    path += ICON_EXTENSION;

    return buildPath(path.c_str());
}

String AssetManager::getUserProfilePath(const char* username) {
    if (!username || strlen(username) == 0) {
        return "";
    }

    String path = ASSET_IMAGES_USER_PATH;
    path += "/";
    path += username;
    path += IMAGE_EXTENSION;

    return buildPath(path.c_str());
}

String AssetManager::getImagePath(const char* imagePath) {
    if (!imagePath || strlen(imagePath) == 0) {
        return "";
    }

    // If already full path, return as-is
    if (imagePath[0] == '/') {
        return buildPath(imagePath);
    }

    // Otherwise, prefix with images directory
    String path = ASSET_IMAGES_PATH;
    path += "/";
    path += imagePath;

    return buildPath(path.c_str());
}

bool AssetManager::assetExists(const char* path) {
    if (!m_initialized || !path) {
        return false;
    }

    String fullPath = buildPath(path);
    return SD.exists(fullPath.c_str());
}

uint16_t* AssetManager::loadImage(const char* path, int& width, int& height) {
    // TODO: Implement image loading based on format
    // This is a placeholder for future image loading functionality
    // Will need to support JPEG, PNG, or convert SVG to bitmap

    if (!m_initialized || !path) {
        return nullptr;
    }

    String fullPath = buildPath(path);
    if (!SD.exists(fullPath.c_str())) {
        DEBUG_PRINTF("[AssetManager] Image not found: %s\n", fullPath.c_str());
        return nullptr;
    }

    // Placeholder: Return nullptr until image decoding is implemented
    DEBUG_PRINTF("[AssetManager] Image loading not yet implemented: %s\n", fullPath.c_str());
    width = 0;
    height = 0;
    return nullptr;
}

// List of required app icons
const char** AssetManager::getRequiredAppIcons() {
    static const char* appIcons[] = {
        "slack",
        "spotify",
        "home-assistant",
        "ai-assistant",
        "weather",
        "calendar",
        "settings",
        nullptr  // Null-terminated
    };
    return appIcons;
}

// List of required action icons
const char** AssetManager::getRequiredActionIcons() {
    static const char* actionIcons[] = {
        // Playback controls
        "play",
        "pause",
        "next",
        "previous",
        "stop",

        // Navigation
        "back",
        "forward",
        "home",
        "menu",
        "close",

        // Common actions
        "add",
        "remove",
        "edit",
        "delete",
        "save",
        "cancel",
        "confirm",
        "search",
        "refresh",

        // Media controls
        "volume-up",
        "volume-down",
        "volume-mute",
        "shuffle",
        "repeat",

        // Smart home
        "light-on",
        "light-off",
        "temperature",
        "lock",
        "unlock",

        // Communication
        "send",
        "reply",
        "notification",

        // Settings
        "settings",
        "power",
        "wifi",
        "bluetooth",

        nullptr  // Null-terminated
    };
    return actionIcons;
}

bool AssetManager::validateRequiredAssets() {
    if (!m_initialized) {
        return false;
    }

    bool allPresent = true;
    int missingCount = 0;

    DEBUG_PRINTLN("[AssetManager] Validating required assets...");

    // Check app icons
    DEBUG_PRINTLN("[AssetManager] Checking app icons:");
    const char** appIcons = getRequiredAppIcons();
    for (int i = 0; appIcons[i] != nullptr; i++) {
        String path = getAppIconPath(appIcons[i]);
        bool exists = SD.exists(path.c_str());

        if (!exists) {
            DEBUG_PRINTF("  ❌ Missing: %s\n", path.c_str());
            allPresent = false;
            missingCount++;
        } else {
            DEBUG_PRINTF("  ✓ Found: %s\n", path.c_str());
        }
    }

    // Check action icons (only report summary for actions)
    DEBUG_PRINTLN("[AssetManager] Checking action icons:");
    const char** actionIcons = getRequiredActionIcons();
    int actionMissing = 0;
    int actionFound = 0;

    for (int i = 0; actionIcons[i] != nullptr; i++) {
        String path = getActionIconPath(actionIcons[i]);
        bool exists = SD.exists(path.c_str());

        if (!exists) {
            actionMissing++;
            allPresent = false;
            missingCount++;
        } else {
            actionFound++;
        }
    }

    DEBUG_PRINTF("  Found %d/%d action icons\n", actionFound, actionFound + actionMissing);
    if (actionMissing > 0) {
        DEBUG_PRINTF("  ⚠️  %d action icons missing\n", actionMissing);
    }

    // Summary
    if (allPresent) {
        DEBUG_PRINTLN("[AssetManager] ✓ All required assets present");
    } else {
        DEBUG_PRINTF("[AssetManager] ⚠️  %d assets missing\n", missingCount);
    }

    return allPresent;
}
