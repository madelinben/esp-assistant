/**
 * @file DesktopAction.cpp
 * @brief Desktop action model implementation
 */

#include "models/desktop-launcher/DesktopAction.h"

DesktopAction::DesktopAction()
    : m_id(0)
    , m_label("")
    , m_icon("")
    , m_type(ActionType::KEYBOARD_SHORTCUT)
    , m_category(ActionCategory::CUSTOM)
    , m_command("")
    , m_enabled(true)
    , m_sortOrder(0)
{
}

DesktopAction::DesktopAction(int id, const String& label, const String& icon,
                             ActionType type, ActionCategory category, const String& command)
    : m_id(id)
    , m_label(label)
    , m_icon(icon)
    , m_type(type)
    , m_category(category)
    , m_command(command)
    , m_enabled(true)
    , m_sortOrder(0)
{
}

bool DesktopAction::isValid() const {
    return !m_label.isEmpty() && !m_command.isEmpty();
}

String DesktopAction::getTypeString() const {
    switch (m_type) {
        case ActionType::KEYBOARD_SHORTCUT: return "Keyboard Shortcut";
        case ActionType::LAUNCH_APP: return "Launch App";
        case ActionType::EXECUTE_COMMAND: return "Execute Command";
        case ActionType::MEDIA_CONTROL: return "Media Control";
        case ActionType::CLIPBOARD_ACTION: return "Clipboard";
        case ActionType::CUSTOM_MACRO: return "Custom Macro";
        default: return "Unknown";
    }
}

String DesktopAction::getCategoryString() const {
    switch (m_category) {
        case ActionCategory::PRODUCTIVITY: return "Productivity";
        case ActionCategory::APPS: return "Applications";
        case ActionCategory::MEDIA: return "Media";
        case ActionCategory::DEVELOPMENT: return "Development";
        case ActionCategory::SYSTEM: return "System";
        case ActionCategory::CUSTOM: return "Custom";
        default: return "Unknown";
    }
}


