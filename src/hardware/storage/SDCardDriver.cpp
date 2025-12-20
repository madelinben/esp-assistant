/**
 * @file SDCardDriver.cpp
 * @brief Implementation of SDCardDriver
 */

#include "hardware/storage/SDCardDriver.h"

SDCardDriver& SDCardDriver::getInstance() {
    static SDCardDriver instance;
    return instance;
}

SDCardDriver::SDCardDriver()
    : m_mounted(false) {
}

SDCardDriver::~SDCardDriver() {
    unmount();
}

bool SDCardDriver::init() {
    if (m_mounted) {
        DEBUG_PRINTLN("[SDCardDriver] Already mounted");
        return true;
    }

    DEBUG_PRINTLN("[SDCardDriver] Initializing SD card (SD_MMC 1-bit mode)...");

    // Configure SD_MMC pins explicitly for ESP32-S3
    // Waveshare ESP32-S3-Touch-LCD-1.85C uses: CLK=14, CMD=17, D0=16
    SD_MMC.setPins(14, 17, 16);  // CLK, CMD, D0

    // Try to mount SD card using SD_MMC in 1-bit mode
    if (!SD_MMC.begin("/sdcard", true)) {  // true = 1-bit mode
        DEBUG_PRINTLN("[SDCardDriver] ERROR: Failed to mount SD card");
        DEBUG_PRINTLN("[SDCardDriver] Check:");
        DEBUG_PRINTLN("[SDCardDriver]   1. SD card is inserted");
        DEBUG_PRINTLN("[SDCardDriver]   2. SD card is formatted as FAT32");
        DEBUG_PRINTLN("[SDCardDriver]   3. Connections: CLK=14, CMD=17, D0=16");
        return false;
    }

    // Get card type
    uint8_t cardType = SD_MMC.cardType();
    if (cardType == CARD_NONE) {
        DEBUG_PRINTLN("[SDCardDriver] ERROR: No SD card detected");
        SD_MMC.end();
        return false;
    }

    // Print card info
    DEBUG_PRINT("[SDCardDriver] Card type: ");
    switch (cardType) {
        case CARD_MMC:
            DEBUG_PRINTLN("MMC");
            break;
        case CARD_SD:
            DEBUG_PRINTLN("SD");
            break;
        case CARD_SDHC:
            DEBUG_PRINTLN("SDHC");
            break;
        default:
            DEBUG_PRINTLN("Unknown");
    }

    // Print card size
    uint64_t cardSize = SD_MMC.cardSize() / (1024 * 1024);
    DEBUG_PRINTF("[SDCardDriver] Card size: %llu MB\n", cardSize);

    // Print volume info
    uint64_t totalBytes = SD_MMC.totalBytes();
    uint64_t usedBytes = SD_MMC.usedBytes();
    DEBUG_PRINTF("[SDCardDriver] Total space: %llu MB\n", totalBytes / (1024 * 1024));
    DEBUG_PRINTF("[SDCardDriver] Used space: %llu MB\n", usedBytes / (1024 * 1024));
    DEBUG_PRINTF("[SDCardDriver] Free space: %llu MB\n", (totalBytes - usedBytes) / (1024 * 1024));

    // Create required directories
    if (!dirExists("/database")) {
        createDir("/database");
        DEBUG_PRINTLN("[SDCardDriver] Created /database directory");
    }
    if (!dirExists("/assets")) {
        createDir("/assets");
        DEBUG_PRINTLN("[SDCardDriver] Created /assets directory");
    }
    if (!dirExists("/config")) {
        createDir("/config");
        DEBUG_PRINTLN("[SDCardDriver] Created /config directory");
    }

    m_mounted = true;
    DEBUG_PRINTLN("[SDCardDriver] SD card mounted successfully");
    return true;
}

void SDCardDriver::unmount() {
    if (m_mounted) {
        SD_MMC.end();
        m_mounted = false;
        DEBUG_PRINTLN("[SDCardDriver] SD card unmounted");
    }
}

uint64_t SDCardDriver::getTotalSpace() {
    if (!m_mounted) return 0;
    return SD_MMC.totalBytes();
}

uint64_t SDCardDriver::getUsedSpace() {
    if (!m_mounted) return 0;
    return SD_MMC.usedBytes();
}

uint64_t SDCardDriver::getFreeSpace() {
    if (!m_mounted) return 0;
    return SD_MMC.totalBytes() - SD_MMC.usedBytes();
}

bool SDCardDriver::fileExists(const char* path) {
    if (!m_mounted) {
        Serial.printf("[SDCardDriver] fileExists(%s): not mounted\n", path);
        return false;
    }
    bool exists = SD_MMC.exists(path);
    Serial.printf("[SDCardDriver] fileExists(%s): %s\n", path, exists ? "YES" : "NO");
    return exists;
}

bool SDCardDriver::dirExists(const char* path) {
    if (!m_mounted) return false;
    File dir = SD_MMC.open(path);
    if (!dir) return false;
    bool isDir = dir.isDirectory();
    dir.close();
    return isDir;
}

bool SDCardDriver::createDir(const char* path) {
    if (!m_mounted) return false;
    return SD_MMC.mkdir(path);
}

bool SDCardDriver::deleteFile(const char* path) {
    if (!m_mounted) return false;
    return SD_MMC.remove(path);
}

bool SDCardDriver::deleteDir(const char* path) {
    if (!m_mounted) return false;
    return SD_MMC.rmdir(path);
}

File SDCardDriver::openFile(const char* path, const char* mode) {
    if (!m_mounted) return File();
    return SD_MMC.open(path, mode);
}

String SDCardDriver::readFile(const char* path) {
    if (!m_mounted) return "";

    File file = SD_MMC.open(path, FILE_READ);
    if (!file) {
        DEBUG_PRINTF("[SDCardDriver] Failed to open file: %s\n", path);
        return "";
    }

    String content = "";
    while (file.available()) {
        content += (char)file.read();
    }
    file.close();

    return content;
}

bool SDCardDriver::writeFile(const char* path, const String& content, bool append) {
    if (!m_mounted) return false;

    const char* mode = append ? FILE_APPEND : FILE_WRITE;
    File file = SD_MMC.open(path, mode);
    if (!file) {
        DEBUG_PRINTF("[SDCardDriver] Failed to open file for writing: %s\n", path);
        return false;
    }

    size_t bytesWritten = file.print(content);
    file.close();

    return bytesWritten == content.length();
}

int SDCardDriver::listFiles(const char* path, String* files, int maxFiles) {
    if (!m_mounted || !files || maxFiles <= 0) return 0;

    File dir = SD_MMC.open(path);
    if (!dir || !dir.isDirectory()) {
        return 0;
    }

    int count = 0;
    File file = dir.openNextFile();
    while (file && count < maxFiles) {
        if (!file.isDirectory()) {
            files[count++] = String(file.name());
        }
        file = dir.openNextFile();
    }

    dir.close();
    return count;
}
