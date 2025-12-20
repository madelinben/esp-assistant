/**
 * @file DesktopAction.h
 * @brief Desktop launcher action model - MVC Model Layer
 *
 * Data model for customizable desktop actions/commands.
 * Part of MVC architecture - Model layer.
 */

#ifndef DESKTOP_ACTION_H
#define DESKTOP_ACTION_H

#include <Arduino.h>

/**
 * @enum ActionType
 * @brief Type of desktop action
 */
enum class ActionType {
    KEYBOARD_SHORTCUT,  // Send keyboard shortcut (Ctrl+C, etc.)
    LAUNCH_APP,         // Launch application
    EXECUTE_COMMAND,    // Run custom command/script
    MEDIA_CONTROL,      // Media keys (Play, Pause, Volume, etc.)
    CLIPBOARD_ACTION,   // Copy/Paste operations
    CUSTOM_MACRO        // Multi-step macro
};

/**
 * @enum ActionCategory
 * @brief Category for organizing actions
 */
enum class ActionCategory {
    PRODUCTIVITY,   // Copy, Paste, Screenshot
    APPS,           // Chrome, VSCode, Terminal
    MEDIA,          // Play, Pause, Next, Volume
    DEVELOPMENT,    // Build, Run, Deploy
    SYSTEM,         // Lock, Sleep, Shutdown
    CUSTOM          // User-defined
};

/**
 * @class DesktopAction
 * @brief Model for a desktop launcher action
 *
 * Represents a single action that can be triggered from the ESP32
 * and executed on the connected PC via Bluetooth.
 */
class DesktopAction {
public:
    /**
     * @brief Constructor
     */
    DesktopAction();

    /**
     * @brief Constructor with parameters
     */
    DesktopAction(int id, const String& label, const String& icon,
                  ActionType type, ActionCategory category, const String& command);

    // Getters
    int getId() const { return m_id; }
    String getLabel() const { return m_label; }
    String getIcon() const { return m_icon; }
    ActionType getType() const { return m_type; }
    ActionCategory getCategory() const { return m_category; }
    String getCommand() const { return m_command; }
    bool isEnabled() const { return m_enabled; }
    int getSortOrder() const { return m_sortOrder; }

    // Setters
    void setId(int id) { m_id = id; }
    void setLabel(const String& label) { m_label = label; }
    void setIcon(const String& icon) { m_icon = icon; }
    void setType(ActionType type) { m_type = type; }
    void setCategory(ActionCategory category) { m_category = category; }
    void setCommand(const String& command) { m_command = command; }
    void setEnabled(bool enabled) { m_enabled = enabled; }
    void setSortOrder(int order) { m_sortOrder = order; }

    /**
     * @brief Check if action is valid
     */
    bool isValid() const;

    /**
     * @brief Get action type as string
     */
    String getTypeString() const;

    /**
     * @brief Get category as string
     */
    String getCategoryString() const;

private:
    int m_id;                   // Database ID
    String m_label;             // Display label (e.g., "Copy")
    String m_icon;              // Icon path/name
    ActionType m_type;          // Type of action
    ActionCategory m_category;  // Category for organization
    String m_command;           // Command to execute (e.g., "CTRL+C", "chrome.exe")
    bool m_enabled;             // Whether action is active
    int m_sortOrder;            // Display order in grid
};

#endif // DESKTOP_ACTION_H


