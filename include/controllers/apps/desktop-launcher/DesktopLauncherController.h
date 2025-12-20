/**
 * @file DesktopLauncherController.h
 * @brief Desktop launcher controller - MVC Controller Layer
 *
 * Controller for Bluetooth desktop launcher/macro pad functionality.
 * Sends commands to connected PC via Bluetooth HID or Serial.
 * Part of MVC architecture - Controller layer (app).
 */

#ifndef DESKTOP_LAUNCHER_CONTROLLER_H
#define DESKTOP_LAUNCHER_CONTROLLER_H

#include <Arduino.h>
#include <vector>
#include <BluetoothSerial.h>
#include "models/desktop-launcher/DesktopAction.h"
#include "services/DatabaseService.h"
#include "services/AuthService.h"

/**
 * @enum ConnectionMode
 * @brief Bluetooth connection mode
 */
enum class ConnectionMode {
    DISCONNECTED,      // Not connected
    BT_SERIAL,         // Bluetooth Serial (custom protocol)
    BT_HID_KEYBOARD,   // Bluetooth HID Keyboard emulation
    BT_HID_CONSUMER    // Bluetooth HID Consumer Control (media keys)
};

/**
 * @class DesktopLauncherController
 * @brief Controller for Desktop Launcher app
 *
 * Features:
 * - Bluetooth HID keyboard emulation (no PC software needed!)
 * - Bluetooth Serial for custom commands
 * - Customizable action grid
 * - Database-backed action storage
 * - Media control support
 * - Keyboard shortcut emulation
 */
class DesktopLauncherController {
public:
    /**
     * @brief Get singleton instance
     */
    static DesktopLauncherController& getInstance();

    /**
     * @brief Initialize controller
     * @return true if successful
     */
    bool init();

    /**
     * @brief Connect to desktop via Bluetooth
     * @param deviceName Name for ESP32 Bluetooth device
     * @param mode Connection mode (Serial or HID)
     * @return true if successful
     */
    bool connect(const String& deviceName, ConnectionMode mode = ConnectionMode::BT_SERIAL);

    /**
     * @brief Disconnect from desktop
     */
    void disconnect();

    /**
     * @brief Check if connected
     */
    bool isConnected() const { return m_connectionMode != ConnectionMode::DISCONNECTED; }

    /**
     * @brief Get current connection mode
     */
    ConnectionMode getConnectionMode() const { return m_connectionMode; }

    /**
     * @brief Execute a desktop action
     * @param action Action to execute
     * @return true if successful
     */
    bool executeAction(const DesktopAction& action);

    /**
     * @brief Load actions from database
     * @return true if successful
     */
    bool loadActions();

    /**
     * @brief Get all actions
     */
    const std::vector<DesktopAction>& getActions() const { return m_actions; }

    /**
     * @brief Get actions by category
     */
    std::vector<DesktopAction> getActionsByCategory(ActionCategory category) const;

    /**
     * @brief Add new action
     * @param action Action to add
     * @return Action ID if successful, -1 on failure
     */
    int addAction(const DesktopAction& action);

    /**
     * @brief Update existing action
     * @param action Action to update
     * @return true if successful
     */
    bool updateAction(const DesktopAction& action);

    /**
     * @brief Delete action
     * @param actionId Action ID
     * @return true if successful
     */
    bool deleteAction(int actionId);

    /**
     * @brief Send keyboard shortcut (e.g., "CTRL+C", "ALT+TAB")
     * @param shortcut Shortcut string
     * @return true if successful
     */
    bool sendKeyboardShortcut(const String& shortcut);

    /**
     * @brief Send media key (e.g., play, pause, volume)
     * @param mediaKey Media key code
     * @return true if successful
     */
    bool sendMediaKey(const String& mediaKey);

    /**
     * @brief Send custom command via Serial
     * @param command Command string
     * @return true if successful
     */
    bool sendCommand(const String& command);

    /**
     * @brief Get Bluetooth device name
     */
    String getDeviceName() const { return m_deviceName; }

    /**
     * @brief Get connected PC name
     */
    String getConnectedPC() const { return m_connectedPC; }

private:
    DesktopLauncherController();
    ~DesktopLauncherController();
    DesktopLauncherController(const DesktopLauncherController&) = delete;
    DesktopLauncherController& operator=(const DesktopLauncherController&) = delete;

    bool initBluetooth();
    bool executeKeyboardShortcut(const DesktopAction& action);
    bool executeLaunchApp(const DesktopAction& action);
    bool executeMediaControl(const DesktopAction& action);
    bool executeClipboardAction(const DesktopAction& action);
    bool executeCustomCommand(const DesktopAction& action);

    std::vector<DesktopAction> m_actions;
    BluetoothSerial m_btSerial;
    ConnectionMode m_connectionMode;
    String m_deviceName;
    String m_connectedPC;
    bool m_initialized;
};

#endif // DESKTOP_LAUNCHER_CONTROLLER_H


