/**
 * @file DesktopLauncherController.cpp
 * @brief Desktop launcher controller implementation
 */

#include "controllers/apps/desktop-launcher/DesktopLauncherController.h"
#include "config/Config.h"

DesktopLauncherController& DesktopLauncherController::getInstance() {
    static DesktopLauncherController instance;
    return instance;
}

DesktopLauncherController::DesktopLauncherController()
    : m_connectionMode(ConnectionMode::DISCONNECTED)
    , m_deviceName("ESP32-Assistant")
    , m_connectedPC("")
    , m_initialized(false)
{
}

DesktopLauncherController::~DesktopLauncherController() {
    disconnect();
}

bool DesktopLauncherController::init() {
    if (m_initialized) {
        DEBUG_PRINTLN("[DesktopLauncherController] Already initialized");
        return true;
    }

    DEBUG_PRINTLN("[DesktopLauncherController] Initializing...");

    // Initialize Bluetooth
    if (!initBluetooth()) {
        DEBUG_PRINTLN("[DesktopLauncherController] Bluetooth init failed");
        return false;
    }

    // Load actions from database
    if (!loadActions()) {
        DEBUG_PRINTLN("[DesktopLauncherController] Warning: Could not load actions from database");
        // Continue anyway - actions can be added later
    }

    m_initialized = true;
    DEBUG_PRINTLN("[DesktopLauncherController] Initialized successfully");
    return true;
}

bool DesktopLauncherController::initBluetooth() {
    // Bluetooth Serial is available by default on ESP32
    // Will be initialized when connect() is called
    return true;
}

bool DesktopLauncherController::connect(const String& deviceName, ConnectionMode mode) {
    if (isConnected()) {
        DEBUG_PRINTLN("[DesktopLauncherController] Already connected");
        return true;
    }

    m_deviceName = deviceName;

    if (mode == ConnectionMode::BT_SERIAL) {
        // Initialize Bluetooth Serial
        if (!m_btSerial.begin(m_deviceName.c_str())) {
            DEBUG_PRINTLN("[DesktopLauncherController] BT Serial begin failed");
            return false;
        }
        m_connectionMode = ConnectionMode::BT_SERIAL;
        DEBUG_PRINTF("[DesktopLauncherController] BT Serial started as '%s'\n", m_deviceName.c_str());
        return true;
    } else if (mode == ConnectionMode::BT_HID_KEYBOARD) {
        // TODO: Implement BT HID Keyboard
        DEBUG_PRINTLN("[DesktopLauncherController] BT HID not implemented yet");
        return false;
    }

    return false;
}

void DesktopLauncherController::disconnect() {
    if (m_connectionMode == ConnectionMode::BT_SERIAL) {
        m_btSerial.end();
    }
    m_connectionMode = ConnectionMode::DISCONNECTED;
    m_connectedPC = "";
    DEBUG_PRINTLN("[DesktopLauncherController] Disconnected");
}

bool DesktopLauncherController::executeAction(const DesktopAction& action) {
    if (!action.isValid()) {
        DEBUG_PRINTLN("[DesktopLauncherController] Invalid action");
        return false;
    }

    DEBUG_PRINTF("[DesktopLauncherController] Executing action: %s\n", action.getLabel().c_str());

    switch (action.getType()) {
        case ActionType::KEYBOARD_SHORTCUT:
            return executeKeyboardShortcut(action);
        case ActionType::LAUNCH_APP:
            return executeLaunchApp(action);
        case ActionType::MEDIA_CONTROL:
            return executeMediaControl(action);
        case ActionType::CLIPBOARD_ACTION:
            return executeClipboardAction(action);
        case ActionType::EXECUTE_COMMAND:
        case ActionType::CUSTOM_MACRO:
            return executeCustomCommand(action);
        default:
            DEBUG_PRINTLN("[DesktopLauncherController] Unknown action type");
            return false;
    }
}

bool DesktopLauncherController::executeKeyboardShortcut(const DesktopAction& action) {
    return sendKeyboardShortcut(action.getCommand());
}

bool DesktopLauncherController::executeLaunchApp(const DesktopAction& action) {
    // Send command to launch app
    String command = "LAUNCH:" + action.getCommand();
    return sendCommand(command);
}

bool DesktopLauncherController::executeMediaControl(const DesktopAction& action) {
    return sendMediaKey(action.getCommand());
}

bool DesktopLauncherController::executeClipboardAction(const DesktopAction& action) {
    // Send clipboard command (COPY, PASTE, CUT)
    String command = "CLIPBOARD:" + action.getCommand();
    return sendCommand(command);
}

bool DesktopLauncherController::executeCustomCommand(const DesktopAction& action) {
    return sendCommand(action.getCommand());
}

bool DesktopLauncherController::sendKeyboardShortcut(const String& shortcut) {
    if (!isConnected()) {
        DEBUG_PRINTLN("[DesktopLauncherController] Not connected");
        return false;
    }

    String command = "KEY:" + shortcut;
    return sendCommand(command);
}

bool DesktopLauncherController::sendMediaKey(const String& mediaKey) {
    if (!isConnected()) {
        DEBUG_PRINTLN("[DesktopLauncherController] Not connected");
        return false;
    }

    String command = "MEDIA:" + mediaKey;
    return sendCommand(command);
}

bool DesktopLauncherController::sendCommand(const String& command) {
    if (!isConnected()) {
        DEBUG_PRINTLN("[DesktopLauncherController] Not connected");
        return false;
    }

    if (m_connectionMode == ConnectionMode::BT_SERIAL) {
        m_btSerial.println(command);
        DEBUG_PRINTF("[DesktopLauncherController] Sent: %s\n", command.c_str());
        return true;
    }

    return false;
}

bool DesktopLauncherController::loadActions() {
    m_actions.clear();

    // TODO: Load from database
    // For now, add some default actions

    m_actions.push_back(DesktopAction(1, "Copy", "copy",
        ActionType::KEYBOARD_SHORTCUT, ActionCategory::PRODUCTIVITY, "CTRL+C"));

    m_actions.push_back(DesktopAction(2, "Paste", "paste",
        ActionType::KEYBOARD_SHORTCUT, ActionCategory::PRODUCTIVITY, "CTRL+V"));

    m_actions.push_back(DesktopAction(3, "Screenshot", "screenshot",
        ActionType::KEYBOARD_SHORTCUT, ActionCategory::PRODUCTIVITY, "WIN+SHIFT+S"));

    m_actions.push_back(DesktopAction(4, "Play/Pause", "play-pause",
        ActionType::MEDIA_CONTROL, ActionCategory::MEDIA, "PLAY_PAUSE"));

    m_actions.push_back(DesktopAction(5, "Next Track", "next",
        ActionType::MEDIA_CONTROL, ActionCategory::MEDIA, "NEXT"));

    m_actions.push_back(DesktopAction(6, "Volume Up", "volume-up",
        ActionType::MEDIA_CONTROL, ActionCategory::MEDIA, "VOLUME_UP"));

    m_actions.push_back(DesktopAction(7, "VSCode", "vscode",
        ActionType::LAUNCH_APP, ActionCategory::DEVELOPMENT, "code.exe"));

    m_actions.push_back(DesktopAction(8, "Chrome", "chrome",
        ActionType::LAUNCH_APP, ActionCategory::APPS, "chrome.exe"));

    DEBUG_PRINTF("[DesktopLauncherController] Loaded %d actions\n", m_actions.size());
    return true;
}

std::vector<DesktopAction> DesktopLauncherController::getActionsByCategory(ActionCategory category) const {
    std::vector<DesktopAction> filtered;
    for (const auto& action : m_actions) {
        if (action.getCategory() == category) {
            filtered.push_back(action);
        }
    }
    return filtered;
}

int DesktopLauncherController::addAction(const DesktopAction& action) {
    // TODO: Save to database
    // For now, just add to vector
    DesktopAction newAction = action;
    newAction.setId(m_actions.size() + 1);
    m_actions.push_back(newAction);
    return newAction.getId();
}

bool DesktopLauncherController::updateAction(const DesktopAction& action) {
    // TODO: Update in database
    for (size_t i = 0; i < m_actions.size(); i++) {
        if (m_actions[i].getId() == action.getId()) {
            m_actions[i] = action;
            return true;
        }
    }
    return false;
}

bool DesktopLauncherController::deleteAction(int actionId) {
    // TODO: Delete from database
    for (size_t i = 0; i < m_actions.size(); i++) {
        if (m_actions[i].getId() == actionId) {
            m_actions.erase(m_actions.begin() + i);
            return true;
        }
    }
    return false;
}


